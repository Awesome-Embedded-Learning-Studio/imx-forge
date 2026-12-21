# U-Boot 和 Linux 如何交接

在[上次的启动记录](08-bootz.md)里，咱们给 `bootz` 的设备树地址是 `0x40000000`，最后一次 `Working FDT set to` 打印的却是 `0x4d339000`。如果让您在交接的瞬间检查 `r2`，您会拿哪一个数去比？

## 从入口地址找到一次函数调用

请您打开 U-Boot v2026.10 的 [boot_jump_linux](https://github.com/u-boot/u-boot/blob/v2026.10/arch/arm/lib/bootm.c#L300-L359)。同一个文件里还有别的处理器路径，咱们找的是形参叫 `zero`、`arch` 和 `params` 的函数指针。

```c
void (*kernel_entry)(int zero, int arch, uint params);
unsigned long r2;
kernel_entry = (void (*)(int, int, uint))images->ep;
```

您如果写过中断回调，您可以从 `(*kernel_entry)` 读起。变量里存的是一个函数的入口地址。`images->ep` 是之前准备好的入口，类型转换告诉编译器咱们打算按什么形式调用它。赋值做完的时候，控制权还没有交到内核的手里。

请您把目光移到函数末尾。源码里有经过其他固件的分支，咱们取直接调用的分支来看：

```c
kernel_entry(0, machid, r2);
```

怎么不见给寄存器赋值的汇编？这里用到了 [Arm 32 位过程调用标准](https://github.com/ARM-software/abi-aa/blob/main/aapcs32/aapcs32.rst)里的传参规则。对于咱们看到的三个整数参数，编译器会按顺序把三个参数分别装进 `r0`、`r1`、`r2` 里去的。即便您把名叫 `r2` 的 C 变量改名，第三个实参仍然放在同一个寄存器里的。

## 那个地址到底从哪里来

`machid` 的初值来自 `gd->bd->bi_arch_number`。在函数中间您还能看到对 `machid` 环境变量的检查。咱们这次用设备树来描述硬件，不需要自己设置机器编号的。更值得追的是第三个参数：

```c
if (CONFIG_IS_ENABLED(OF_LIBFDT) && images->ft_len)
    r2 = (unsigned long)images->ft_addr;
else
    r2 = gd->bd->bi_boot_params;
```

启用了设备树支持并且有设备树数据时，您应该读 `images->ft_addr` 这一分支。这里取的是交接时记录的设备树位置，没有重新去读命令行里的 `fdt_addr`。所以咱们对照上次的记录，应该拿调整后的 `0x4d339000` 去核对。这个数是从源码和日志推出来的，笔者没有用调试器停在入口读取寄存器。您自己的地址请从自己的串口记录中找。

## 地址都对，处理器就能跳过去了吗

请您把 [ARM Linux 启动规范](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/arch/arm/booting.rst#L197-L219) 翻到寄存器表后面的部分。下面的三行很适合一起读：

```text
The MMU must be off.
Instruction cache may be on or off.
Data cache must be off.
```

`must` 和 `may` 的区别就在中间。交接时必须把内存管理单元和数据缓存都关掉的，而指令缓存的状态可以自行选择。同一节还提出了关中断的要求。为什么咱们不能只准备好几个数就跳？如果 U-Boot 的地址转换仍然生效，内核一开始按物理地址读数据的时候，处理器就可能把它翻译到别的地址去。

咱们再回到 U-Boot，您在 `boot_jump_linux()` 中还能看到 `cleanup_before_linux()`。请沿着 [ARMv7 的实现](https://github.com/u-boot/u-boot/blob/v2026.10/arch/arm/cpu/armv7/cpu.c#L30-L84) 找 `disable_interrupts()` 和 `dcache_disable()`。后者旁边的注释专门提到了刷新缓存和关闭 MMU。咱们希望内核从内存读到的是刚准备好的内容，不能把还没写回的数据留在已经停用的缓存里。

## 怎样判断 U-Boot 有没有回来

从 C 的写法看，这里看起来像是一次普通的函数调用。可您看 [bootz 的返回值说明](https://github.com/u-boot/u-boot/blob/v2026.10/doc/usage/cmd/bootz.rst#L64-L69)，开头就是 `Normally this command does not return.` 这一句话的。 内核成功启动了之后，咱们就不会回到 U-Boot 命令循环里继续敲命令了。这也不代表跳转时内存里的 U-Boot 字节立即全部消失了。程序是不是还在执行的，那些字节还能不能被重新利用的，这是两个不同的问题。

如果您执行 `bootz` 后又看见了 `=>`，请找提示符前面的报错。如果只看见了 `Starting kernel ...`，也别急着认定 Linux 已经正常地运行起来了。咱们接下来[手动引导一次 Linux](10-manual-boot.md)，找一行只有内核才能打印的消息，再找一行来自自己的程序的消息。
