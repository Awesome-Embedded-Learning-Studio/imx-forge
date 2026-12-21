# 手动引导一次 Linux

请您关掉原来的虚拟机，从开发电脑的 Linux 终端重新开始。咱们这次保留第一卷用过的内核和程序包，而不让 QEMU 直接把它们装进去。您要在 U-Boot 提示符下找到文件，等 Linux 接了手，直到咱们的程序打印出进程号来。

## 启动之前核对文件

咱们用的是[第一卷准备的内核和程序包](../01-system/06-first-boot.md)以及[第二卷编好的 U-Boot](04-console.md)。请您在仓库根目录检查文件。下面用的是默认路径，改过 `LAB_OUT` 的读者请沿用原来的目录。

```bash
export LAB_OUT="$HOME/imx-virt-lab"
ls -lh "$LAB_OUT/uboot/u-boot.bin" "$LAB_OUT/zImage" "$LAB_OUT/initramfs.cpio.gz"
bash examples/system-basics/uboot.sh disk
bash examples/system-basics/uboot.sh console
```

看见倒计时请您按空格。咱们从这一步起，就把电脑的命令行留在了一边，下面的输入都交给 `=>`。

## 别急着一口气粘贴

```text
virtio scan
virtio info
ext4ls virtio 0:1 /
env print fdt_addr
```

如果您看到的是 `Device 0`，分区里能找到 `zImage` 和 `initramfs.cpio.gz` 的两个文件，而且 `fdt_addr=0x40000000`，就跟本次实验的配置相符。如果找不到文件的话，请您回到[磁盘读取实验](05-load.md)检查设备号和分区号，别拿空地址去试启动。

```text
load virtio 0:1 42000000 /zImage
md.b 42000024 4
load virtio 0:1 46000000 /initramfs.cpio.gz
env set rdsize ${filesize}
env print rdsize
```

咱们每次 `load` 都要看到读入的字节数。内核头部的标记应当是 `18 28 6f 01`。请您核对 `rdsize` 对应的是第二次读取的字节数。如果命令报了错，您别继续使用上次残留的变量。

```text
env set bootargs console=ttyAMA0 rdinit=/init -- 120
env print bootargs
bootz 42000000 46000000:${rdsize} ${fdt_addr}
```

## 在串口里认出交接的位置

笔者用 U-Boot v2026.10、Linux 7.2.9 和 QEMU 11.1.4 跑了上面的命令。下面从同一次启动里摘录了几行，您可以按顺序找自己串口里的对应位置：

```text
Starting kernel ...
Booting Linux on physical CPU 0x0
Kernel command line: console=ttyAMA0 rdinit=/init -- 120
Run /init as init process
/init: pid=1 sample=120 light=off
reboot: Power down
```

咱们从 `Starting kernel ...` 只能判断 U-Boot 走到了交接前。接下来的 `Booting Linux` 才是内核自己的消息。`Kernel command line` 让您核对参数有没有传到 Linux，最后的 `sample=120` 又说明这个数字确实到了程序里。

请您想一想：这次明明挂了一块虚拟磁盘，为什么 `bootargs` 不需要 `root=/dev/vda1`？因为盘里存放的是内核和文件包。U-Boot 在交接之前已经把它们读进了内存，Linux 从包里找到了 `/init`。您在 Linux 的日志里看到 `vda1`，也不能据此认定它就是挂载到 `/` 的文件系统。

## 只改一个数再来一次

请您再执行一次 `console`，您在 `=>` 提示符下重新读取文件并设置好长度。只把 `bootargs` 末尾的 `120` 换成 `99`。如果用的是阈值 100 的程序，您预计应该看到 `light=on`。这里不必重新制作磁盘的，因为咱们只换了输入。

如果您想在换内核以后重做默认输入的检查，可以在开发电脑上运行下面的 Python 3 脚本。咱们用它自动打断倒计时并发送命令，检查程序的输出和虚拟机的关机。脚本需要已经准备好的 `boot.img`，而且要用默认阈值。

```bash
python3 examples/system-basics/check-uboot.py
```

现在程序已经拿到了进程号。它调用 `getpid()` 的时候，谁能告诉它这个数字？咱们接着看 [Linux 内核究竟是什么](../03-kernel/01-kernel.md)。
