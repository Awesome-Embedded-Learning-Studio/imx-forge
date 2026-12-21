# Linux 怎样处理硬件中断

请您打开[第二卷串口驱动的记录](../02-uboot/02-program.md)。咱们的 PL011 串口在启动时打印了 `irq = 28`。如果您打开同一块虚拟板的设备树，咱们在 `interrupts` 里却找不到 28。是设备树写错了吗？

## 用同一套参数导出设备树

咱们在开发电脑上重复[读内存范围](../01-system/02-hardware.md)时用过的命令。这次您要找的是串口节点和它接入的中断控制器，后者负责把设备的中断请求送给处理器。

```bash
D=$(mktemp -d) || exit 1
qemu-system-arm -M virt,dumpdtb="$D/virt.dtb" -cpu cortex-a15 -m 256M -display none
fdtget "$D/virt.dtb" /pl011@9000000 interrupts
fdtget "$D/virt.dtb" /intc@8000000 compatible
```

笔者在 QEMU 11.1.4 的串口节点读到了 `0 1 4`。中断控制器的类型是 `arm,cortex-a15-gic`，GIC 就是这里用的通用中断控制器。如果您换了机型或控制器版本，您可以 `fdtget -l "$D/virt.dtb" /` 列出实际的节点，别把下文的计算直接套过去。

## 从 1 到 33

咱们翻到内核的 [GIC 设备树绑定文档](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/devicetree/bindings/interrupt-controller/arm%2Cgic.yaml#L73-L87)。绑定文档约定了这个控制器的属性应该怎样填写。笔者摘了其中两处：

```text
The 2nd cell contains the interrupt number for the interrupt type.
4 = active high level-sensitive
```

请您留意 `for the interrupt type`。第二个数是同类中断里的编号，咱们得配合第一个数才读得出它的意义。第三个数的低四位说明触发方式。咱们把串口的三个数放回去：

| 读数 | 含义 |
|---|---|
| `0` | SPI，共享外设中断。这里的 SPI 跟单片机上用来传数据的串行总线同名，含义不同 |
| `1` | 这类中断中的编号 1 |
| `4` | 高电平有效，按电平触发 |

这类 GIC 的共享外设中断从硬件编号 32 开始。咱们对照 [GIC 驱动的翻译函数](https://github.com/gregkh/linux/blob/v7.2.9/drivers/irqchip/irq-gic.c#L1092-L1107)，它在 `case 0` 分支里的计算只有一行：

```c
*hwirq = fwspec->param[1] + 32;
```

咱们把 `1` 代进去，就得到了硬件中断号 `33`。如果您读到的是专用外设中断 PPI，源码里走的会是另一个分支，偏移量也换成了 16。

## 从硬件编号到处理函数

现在您手里有了 `33`，而串口日志写着的是 `28`。Linux 其实允许系统里有多个中断控制器，每个控制器都有自己的编号范围。内核用[中断域](https://docs.kernel.org/core-api/irq/irq-domain.html)维护硬件编号与 Linux 逻辑编号之间的映射。驱动申请中断时用的是后者。笔者这次看到的 `28` 来自运行中的内核，不能靠对 `33` 加减一个固定的数来推算。

您可以用第一卷保存的记录核对本次分到的逻辑编号。如果已经关掉了终端，请把 `LAB_OUT` 恢复成原来的路径。

```bash
grep 'ttyAMA0 at MMIO' "$LAB_OUT/ok.log"
```

咱们在单片机工程里，您可能会沿着中断向量表找处理函数。咱们现在改查 [PL011 驱动申请中断的位置](https://github.com/gregkh/linux/blob/v7.2.9/drivers/tty/serial/amba-pl011.c#L1909)。

```c
return request_irq(uap->port.irq, pl011_int, IRQF_SHARED, "uart-pl011", uap);
```

`uap->port.irq` 是驱动拿到的逻辑编号。第二个参数 `pl011_int` 就是咱们要找的函数。最后的 `uap` 让处理函数能找到对应的串口。您在[函数开头](https://github.com/gregkh/linux/blob/v7.2.9/drivers/tty/serial/amba-pl011.c#L1667-L1704)会看到它把 `dev_id` 取回来使用。

## 串口收到一个字符之后

请您在函数中找 `REG_RIS`。驱动在那里读出原始的中断状态，再和启用的中断掩码按位与。即便您已经知道是串口发出的请求，咱们也得弄清楚是接收、发送还是其他状态变化。

```c
if (status & (UART011_RTIS | UART011_RXIS)) {
    if (pl011_dma_rx_running(uap))
        pl011_dma_rx_irq(uap);
    else
        pl011_rx_chars(uap);
}
```

您要跟踪接收数据的路径，就查接收超时与接收中断的标志了。如果没有启用 DMA 接收的话，驱动就走到 `pl011_rx_chars` 去了。DMA 是让硬件在设备和内存之间搬运数据的办法，用了它就有另一条接收路径。您看同一个处理函数后面还有发送分支，所以一次中断并不等于收到了一个字符。

咱们读到的是驱动在这类条件下会做什么。启动时的 `irq = 28` 只说明串口拿到了编号，咱们并没有证明接收分支执行过。普通应用也不需要咱们自己安装这个处理函数。它怎样把读取请求送给驱动？接着看 [Linux 为什么把设备表示成文件](09-device-files.md)。
