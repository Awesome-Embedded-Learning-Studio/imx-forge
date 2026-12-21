# U-Boot 也是一个程序

如果您以前写过串口命令行，多半在 `while` 循环里收过用户敲的字符。而在您按下回车以后，程序就根据输入的字符串决定调用哪个函数。U-Boot 也能在串口上等您输入命令，可它有时根本不等您敲回车，自己就开始读卡了。这两类执行路径在源码里是怎么分开的呢？

## 从熟悉的 C 函数开始

请您打开 U-Boot v2026.10 的 [common/main.c](https://github.com/u-boot/u-boot/blob/v2026.10/common/main.c#L42-L89)，找到 `main_loop` 上面的注释：

```text
We come here after U-Boot is initialised and ready to process commands
```

咱们读到 `after` 就能排除一种猜测：这个函数并非复位时执行的第一段代码。到了这里，U-Boot 已经有了处理命令的条件。至于早期的汇编入口和栈是怎么准备的，您可以留到看[板级启动过程](../../uboot/boot-chain/)时再追。

下面咱们只保留函数里和问题有关的四处调用。请您一边看一边猜：假如自动启动成功了，处理器还会走到最下面吗？

```c
cli_init();
/* ... */
s = bootdelay_process();
/* ... */
autoboot_command(s);
/* ... */
cli_loop();
```

| 读到的调用 | 对照串口现象 |
|---|---|
| `cli_init()` | 准备命令行解释器。准备好不等于已经在等输入 |
| `bootdelay_process()` | 处理自动启动的延时设置，取得接下来要执行的命令 |
| `autoboot_command(s)` | 根据是否中断自动启动等条件，决定要不要执行命令 |
| `cli_loop()` | 有机会走到这里时，进入交互命令行 |

请您再往下读一层 [autoboot_command](https://github.com/u-boot/u-boot/blob/v2026.10/common/autoboot.c)。您在函数里搜 `abortboot`，能看见中断倒计时的判断和运行命令的调用挨得很近。您按键打断了自动启动，程序就有机会走到交互命令行里去了。而反过来，如果它已经把控制权交给了 Linux，您等再久也等不到这个循环重新显示 `=>`。

## 还没进入 Linux，串口为什么就能用

咱们用第一卷的虚拟板举个例子。`virt` 上的串口控制器叫 PL011。您在 Linux 的串口记录里能找到它：

```text
Serial: AMBA PL011 UART driver
9000000.pl011: ttyAMA0 at MMIO 0x9000000 (irq = 28, base_baud = 0) is a PL011 rev1
```

可是您按键中断倒计时的时候，内核这时还没有开始执行的呢。咱们去 U-Boot 的 [qemu_arm_defconfig](https://github.com/u-boot/u-boot/blob/v2026.10/configs/qemu_arm_defconfig#L9-L20) 里找地址，会读到 `CONFIG_DEBUG_UART_BASE=0x9000000` 的定义。再打开 [U-Boot 的 PL01x 串口驱动](https://github.com/u-boot/u-boot/blob/v2026.10/drivers/serial/serial_pl01x.c)，查找 `PL011` 的字样。这里已经有一套能操作串口的代码，根本用不到 Linux 的设备文件。

您比较两处的 `0x9000000`，就能认出同一个外设了。可它们属于两个分别编译出来的程序。如果只改动了 Linux 的串口驱动，下次复位时 U-Boot 怎么输出还由自己的代码决定。而反过来，改了 U-Boot 的调试串口地址，也不会替您改掉内核命令行中的 `console=`。

## 做一次排查选择

假如您还能在 `=>` 下输入命令，启动内核之后却看不见新的消息，应该马上去改 U-Boot 的串口驱动吗？

笔者会把刚才成功输入命令的记录留好，接着检查选中的内核有没有对应的驱动，以及交给它的参数和设备树。因为已经成功的是 U-Boot 的收发，后面的安静既可能来自 Linux 输出位置的变化，也可能是内核根本没执行到初始化串口的地方。没有输出的记录本身说明不了这些，咱们凭它还分不清这两类情形。

现在咱们知道在 `main_loop` 里能做什么了。回到更早的时候，QEMU 要把 U-Boot 放在哪里才能让处理器取到它的第一条指令？请您接着做[从复位到 U-Boot 的实验](03-boot-media.md)。
