# 内核如何认识板子上的硬件

您在[中断实验](08-interrupts.md)里找到了串口的中断线，又在[设备文件](09-device-files.md)里读到了驱动的主设备号。可内核怎么知道该把 `0x09000000` 交给 PL011 驱动？如果您在源码里只搜 `arm,pl011`，很容易找到一条跟正式驱动注册不同的路径。

## 把同一个节点读三遍

在开发电脑的 Linux 终端里，咱们仍然让 QEMU 导出 `virt` 的设备树。要是您没装过 `fdtget`，安装方法在[读虚拟板内存的实验](../01-system/02-hardware.md)里。

```bash
D=$(mktemp -d) || exit 1
qemu-system-arm -M virt,dumpdtb="$D/virt.dtb" -cpu cortex-a15 -m 256M -display none
fdtget "$D/virt.dtb" /pl011@9000000 compatible
fdtget -t x "$D/virt.dtb" /pl011@9000000 reg
fdtget "$D/virt.dtb" /pl011@9000000 interrupts
```

笔者在 QEMU 11.1.4 上读到的是：

```text
arm,pl011 arm,primecell
0 9000000 0 1000
0 1 4
```

咱们从中间的 `reg` 读起。它跟内存节点是一样的读法，这里的地址和长度各占两个 32 位单元。咱们读到的串口寄存器范围从 `0x09000000` 开始，它的长度是 `0x1000` 字节。最后一行的 `0 1 4` 则告诉咱们它怎样接入中断控制器。至于操作这组寄存器应该用什么程序，咱们还得看第一行。

## compatible 为什么有两个名字

请您在 [Linux 的设备树使用说明](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/devicetree/usage-model.rst#L90-L107)里找到这几行：

```text
Linux uses DT data for three major purposes:

1) platform identification,
2) runtime configuration, and
3) device population.
```

您可以从咱们已经读过的字段理解它。根节点的 `compatible` 描述平台，内存范围和启动参数提供了本次启动的配置。最后的 `device population` 则是让内核根据节点建立相应的设备对象。寄存器地址只是对象需要的信息之一。

现在咱们只追串口节点。`arm,pl011` 指明了具体的串口型号，`arm,primecell` 表明它属于 Arm 的 PrimeCell 外设。请您沿着下面的顺序读源码，留意每一步实际比较了什么。

| 去哪里读 | 找哪个判断 | 结果用在哪里 |
|---|---|---|
| [设备树创建设备的分支](https://github.com/gregkh/linux/blob/v7.2.9/drivers/of/platform.c#L354-L371) | `of_device_is_compatible(bus, "arm,primecell")` | 进入 `of_amba_device_create`，建立 AMBA 总线上的设备对象 |
| [AMBA 总线的匹配函数](https://github.com/gregkh/linux/blob/v7.2.9/drivers/amba/bus.c#L180-L211) | `amba_match` 在缺少外设编号时尝试读出编号 | 交给 `amba_lookup` 查驱动支持的型号 |
| [PL011 驱动的编号表](https://github.com/gregkh/linux/blob/v7.2.9/drivers/tty/serial/amba-pl011.c#L3247-L3296) | `pl011_ids` 的 `id` 和 `mask` | 匹配成功后才有机会调用 `pl011_probe` 初始化串口 |

咱们到[总线查询函数](https://github.com/gregkh/linux/blob/v7.2.9/drivers/amba/bus.c#L51-L60)里看，您会见到这样的比较：

```c
(dev->periphid & table->mask) == table->id
```

咱们挑 `pl011_ids` 的第一项做道计算题。它的 `id` 是 `0x00041011`，而 `mask` 是 `0x000fffff`。假设您读到的外设编号是 `0x00141011`，按位与以后上面的比较能通过吗？如果把低位改成 `0x00141010` 呢？前一个差别被掩码滤掉了，而后一个却留在参与比较的位里。这里的数字是咱们为练习挑的，您不能据此推断自己的外设编号。

## 搜到了字符串，也得看它在哪个入口

您在驱动里搜 `arm,pl011` 还会看到 [OF_EARLYCON_DECLARE](https://github.com/gregkh/linux/blob/v7.2.9/drivers/tty/serial/amba-pl011.c#L2845)。名字里的 `EARLYCON` 指启动早期的控制台。它解释的就是早期输出如何找到初始化函数，却代替不了刚才追过的 AMBA 总线匹配流程。

现在咱们再查两个路径：

```bash
fdtget "$D/virt.dtb" /aliases serial0
fdtget "$D/virt.dtb" /chosen stdout-path
```

笔者这次两行都读到了 `/pl011@9000000`。前者给节点起了别名，后者指定了输出路径。您还得核对内核命令行里的 `console=` 和驱动的实际注册结果，不能只看到别名就认定串口能用了。

咱们换到 i.MX6ULL 时，需要的是板子的设备树和支持对应硬件的内核。咱们给 `virt` 编的配置不保证带了板子需要的驱动。驱动代码是随内核一起进来的，还是系统启动之后另外装进去的？咱们接着看[内核模块是什么](11-modules.md)。
