# 这些东西存在哪里

看过[启动参数](04-components.md)的读者可能已经发现了：模拟启动时写的是 `root=/dev/mmcblk1`，而本仓的 eMMC 整盘镜像用的是 `root=/dev/mmcblk1p2`。两处只差一个 `p2` 的后缀，咱们能不能把同一个文件拿给两边用？

这次请您在开发电脑的 Linux 终端里，做一张只有 64 MiB 的“卡”。咱们只操作自己创建的普通文件，读卡器与管理员权限都是用不上的。您需要 `sfdisk`、`mke2fs` 和 `od`，在 Debian 或 Ubuntu 上对应的软件包是 `fdisk`、`e2fsprogs` 和 `coreutils`。

## 从卡上的字节到目录里的文件

在单片机上您可能用指针读过映射在地址空间里的 Flash，换到 SD 卡的时候，咱们就得通过控制器去读写指定编号的数据块。Linux 把按块访问的设备叫作块设备，给它起一个类似 `/dev/mmcblk1` 的名字。

咱们把卡上单独划出来的一段空间叫作**分区**。分区表里记着它的起点和长度。至于分区里有哪些文件、文件名叫什么、内容放在哪里，那是**文件系统**负责记录的事。哪怕您已经划好了分区，里面仍然可以是空的。

咱们用下面的布局做实验。表里的起点是相对整张卡开头的偏移，扇区号是从零开始数的，每个扇区的长度取 512 字节。

| 区域 | 起始扇区 | 起点 | 长度 | 咱们实际放进去的东西 |
|---|---|---|---|---|
| 分区之前 | 0 | 0 | 16 MiB | 只写 MBR 分区表，不装引导程序 |
| 第一个分区 | 32768 | 16 MiB | 8 MiB | 留空 |
| 第二个分区 | 49152 | 24 MiB | 16 MiB | 一份 ext4 文件系统 |
| 剩余空间 | 81920 | 40 MiB | 24 MiB | 不分配 |

本仓的[板级镜像脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/scripts/image_builder/build_imx6ull_image.sh#L38-L39)也让第一个分区从 16 MiB 开始。您还记得 U-Boot 镜像写在卡的什么位置吗？它从 1 KiB 开始，所以您在第一个分区的文件目录里找不到它。咱们缩小了实验里的分区，也省略了引导镜像，做出来的文件不能拿去启动开发板。

## 在普通文件里划分区

请您在同一个终端里运行下面的命令。`mktemp` 创建一个全新的临时目录，咱们用变量 `D` 保存它的路径。`truncate` 把文件的长度设成了 64 MiB。`sfdisk` 从竖线左边读入分区表的描述，`label: dos` 选的是传统的 MBR 分区表格式。

```bash
D=$(mktemp -d) || exit 1
truncate -s 64M "$D/disk.img"
printf 'label: dos\nunit: sectors\nstart=32768,size=16384,type=83\nstart=49152,size=32768,type=83\n' | sfdisk -q "$D/disk.img"
sfdisk -d "$D/disk.img"
```

笔者从最后一条命令的输出里摘出两行，您的临时目录名会不同。`start` 和 `size` 的单位都是扇区。

```text
/tmp/tmp.rUOqaKaXtt/disk.img1 : start=       32768, size=       16384, type=83
/tmp/tmp.rUOqaKaXtt/disk.img2 : start=       49152, size=       32768, type=83
```

如果您在临时目录里找不到 `disk.img2`，您不用另外创建它。`sfdisk` 给您显示的是同一个文件里的两个范围。`type=83` 只表明咱们把分区的用途标成了 Linux，刚才咱们还没做出 ext4。

## 把同一个文件系统放在两个位置

请您继续在原来的终端里执行。`mke2fs` 在一个独立的 16 MiB 文件中创建 ext4。随后 `dd` 从整盘文件的第 49152 号扇区开始写，把刚才的文件系统复制进去。`conv=notrunc` 让输出文件保留原来的长度。咱们这里的 `of=` 只指向临时目录里的普通文件。

```bash
truncate -s 16M "$D/rootfs.ext4"
mke2fs -q -t ext4 -F "$D/rootfs.ext4"
dd if="$D/rootfs.ext4" of="$D/disk.img" bs=512 seek=49152 conv=notrunc status=none
```

怎么检查复制的位置？请您打开内核文档[关于 ext4 超级块的字段表](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/filesystems/ext4/super.rst#L92-L95)并搜 `s_magic` 这个字段。超级块记录的是整个文件系统的基本信息。原文给这个字段的描述是：

```text
0x38
__le16
s_magic
Magic signature, 0xEF53
```

笔者第一次看这类表格的时候，就漏看了“从哪里开始算”的问题。`0x38` 是相对超级块开头的偏移。主超级块从文件系统的第 1024 字节处开始，咱们要找的标记离文件系统起点还有 `0x400 + 0x38 = 0x438` 字节。`__le16` 表示低字节在前的 16 位整数，所以咱们要找的是 `53 ef`。这个标记在 ext2 与 ext3 上也是一样的，单凭它是不能判定格式一定为 ext4 的。

```bash
od -An -tx1 -j $((0x438)) -N 2 "$D/rootfs.ext4"
od -An -tx1 -j $((49152*512+0x438)) -N 2 "$D/disk.img"
od -An -tx1 -j $((0x438)) -N 2 "$D/disk.img"
```

`-j` 指定跳过的字节数，`-N 2` 的意思是只取两个字节。笔者读到的结果依次是：

```text
 53 ef
 53 ef
 00 00
```

前两次咱们读到的是同一个字段，第三次却把整张卡的开头当成了文件系统的开头。您可以再算一次：如果改了分区表里的起点，却没有把文件系统的内容搬到新位置，您在哪个偏移还能找到原来的 `53 ef`？

## 读懂根设备名里的 p2

请您翻到内核的[设备编号清单](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/admin-guide/devices.txt#L2435-L2443)，把同一张卡对应的名字放在一起读：

```text
0 = /dev/mmcblk0      First SD/MMC card
1 = /dev/mmcblk0p1    First partition on first MMC card
8 = /dev/mmcblk1      Second SD/MMC card
```

描述里从 `card` 变到了 `partition on ... card`，咱们看到的是从整张卡换成了卡里的一段。`mmcblk1p2` 的 `1` 属于设备名，末尾的 `2` 才是第二个分区。左边的设备次编号还有配置差异，您不用根据它反推卡槽。

拿今天的实验来对照，假如咱们把 `disk.img` 当作整张 `mmcblk1`，就得去 `mmcblk1p2` 找刚才做的文件系统。如果交给模拟器的是 `rootfs.ext4` 本身，咱们从整张卡的起点就能找到它。两个文件里都有相同的 ext4 数据，区别是您从哪里开始读。这里的文件系统还没装入启动程序，认出了它也不等于能登录。

再换一个条件：咱们连卡都不给虚拟机，只给内核一包能在内存里展开的文件。到哪里去找第一个程序？带着您在开篇算过的输入 `120`，咱们接下来就到[第一次用 QEMU 启动 Linux](06-first-boot.md)里见。
