# 从 U-Boot 启动自己做的根文件系统

请您回到第二卷的[手动引导记录](../02-uboot/10-manual-boot.md)。当时 U-Boot 从磁盘里读走了 `initramfs.cpio.gz`，Linux 在内存里找到了第一个程序。这次咱们撤掉文件包，只让 U-Boot 自己去第一个分区里读出它的内核，而让 Linux 自己到第二个分区里去找 `/init`。

## 给磁盘加一个分区

咱们需要用到您[编好的 U-Boot](../02-uboot/04-console.md) 和[上一课的服务镜像](05-service.md)。请在开发电脑的仓库根目录恢复第一卷的 `LAB_OUT`。`disk service` 会重新生成实验用的 `boot.img`，不会更改原来的 `service.ext4`。

```bash
ls -lh "$LAB_OUT/uboot/u-boot.bin" "$LAB_OUT/zImage" "$LAB_OUT/service.ext4"
bash examples/system-basics/uboot.sh disk service
sfdisk -d "$LAB_OUT/boot.img"
```

请您拿分区表跟[制盘脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/uboot.sh)对照。咱们每个扇区按 512 字节算，您可以用起点加长度检查它们有没有重叠。

| 分区 | 起始扇区 | 长度 | 谁来读 |
|---|---|---|---|
| 第一个 | 2048 | 65536 个扇区，即 32 MiB | U-Boot 从里面找 `zImage` |
| 第二个 | 73728 | 32768 个扇区，即 16 MiB | Linux 挂载里面的 ext4，运行 `/init` |

这时请您停一下，想想此刻的 U-Boot 自己又在哪里。它仍由 QEMU 的 `-bios` 选项提供，设备树也仍然是由 `virt` 来生成的。咱们没有给这块虚拟盘写过 i.MX6ULL 的引导镜像头，所以哪怕全部实验都成功了，您也别拿它去给阿尔法板写卡。

## 从两个不同的目录读文件

```bash
bash examples/system-basics/uboot.sh console
```

请您在倒计时里按空格，看到 `=>` 后逐条输入下面的命令：

```text
virtio scan
ext4ls virtio 0:1 /
ext4ls virtio 0:2 /
env print fdt_addr
```

您应该能在头一个分区里找到内核文件，而咱们编出的 `init` 和 `sample` 两个文件，则要请您到第二个分区里去找。如果您看见了程序包，却看不到第二个分区的身影，有可能这一次用的是第二卷的 `disk` 模式。请您回到电脑核对 `sfdisk -d` 的结果，而不要在 U-Boot 里去尝试修改分区表。

```text
load virtio 0:1 42000000 /zImage
md.b 42000024 4
```

请您确认 `load` 成功并且读出的标记是 `18 28 6f 01`。这次咱们不再加载第二个文件，所以也用不到 `rdsize`。

```text
env set bootargs console=ttyAMA0 root=/dev/vda2 rootwait=3 ro init=/init panic=1
env print bootargs
bootz 42000000 - ${fdt_addr}
```

## 为什么一个地方写 0:2，另一个写 vda2

您可以把 `virtio 0:2` 和 `/dev/vda2` 都指回表里的第二行。前者由 U-Boot 的命令解释器读取，后者由这次启动的 Linux 内核解析。两边恰好用了相同的分区号，设备本身的名字却跟各自的驱动有关。`ro` 的意思是要求只读挂载，`init=/init` 则指定了根目录下要执行的程序。`bootz` 中间的 `-` 给省略的内存文件包留了位置。

请您在串口里按下面的次序查找。哪一步没有对应的记录，咱们就把排查范围缩小到上一次确认成功之后。

| 要确认的事 | 找什么 |
|---|---|
| 内核是否接收了新的参数 | `Kernel command line` 里有 `root=/dev/vda2`，没有沿用 `rdinit=/init` |
| 两个分区是否都出现了 | `vda: vda1 vda2` |
| 根目录有没有挂上 | `VFS: Mounted root` 和 `readonly` |
| `/sample` 真的启动了吗 | `/sample:` 自己报告的 `parent=1` |
| 谁确认应用已经结束 | `/init: sample exit=0`，随后正常关机 |

您也可以在虚拟机退出后用同一份磁盘自动复做。脚本会进入 U-Boot 的命令行，并检查 Linux 的挂载记录、子进程的输出与退出状态。

```bash
python3 examples/system-basics/check-uboot.py --service
```

如果您要回到第二卷的内存包实验，就请您执行 `bash examples/system-basics/uboot.sh disk` 来重新制作单分区的磁盘。想把这套检查方法用到开发板上的话，可以从[阿尔法板的镜像布局](../../flash/06_image_layout_design.md)接着读。请您重新核对板子的存储控制器和启动介质，别把虚拟机里的 `vda2` 直接搬过去。
