# 从存储介质读取文件

请您在[上次停下来的 U-Boot 提示符](04-console.md)前想一想。电脑上有 `zImage` 的文件，虚拟磁盘里也有同名的文件，`bootz` 到底从哪里找它？咱们接下来要在内存里读出镜像头的四个字节，看看文件是不是真的到了指定地址。

## 找到虚拟磁盘的第一个分区

在 `=>` 下请您逐行输入：

```text
virtio scan
virtio info
ext4ls virtio 0:1 /
```

这里的 `virtio` 指的是虚拟机提供的一套设备接口。`scan` 让 U-Boot 去发现板上的新设备，`info` 用来查找到的磁盘。笔者看见的设备信息里有下面几行：

```text
Device 0: QEMU VirtIO Block Device
            Type: Hard Disk
            Capacity: 64.0 MB = 0.0 GB (131072 x 512)
```

您看末尾的 `131072 x 512`，算出来就是 64 MiB 的容量。`0:1` 冒号前的 `0` 是设备号，后面的 `1` 是分区号。`ext4ls` 列出的是分区内根目录的文件。咱们给这块盘只划了一个分区，里面应当有您打包出的 `zImage` 和 `initramfs.cpio.gz`。如果列表里没有您刚改好的程序包，请您回到电脑检查最近一次 `pack` 之后有没有重新执行过 `uboot.sh disk`。

## 给内核挑一段能放得下的内存

请您打开 U-Boot 的 [load 命令文档](https://github.com/u-boot/u-boot/blob/v2026.10/doc/usage/cmd/load.rst#L14-L46)，找一找这样的一行说明：

```text
part, addr, bytes, pos are hexadecimal numbers.
```

这意味着咱们随后输入的 `42000000` 要按十六进制理解。它比内存起点 `0x40000000` 高了 `0x02000000`，也就是 32 MiB 的距离。咱们把第二个文件放在 `0x46000000`，两处相隔了 64 MiB。您可以从上一条目录清单核对文件大小，确认内核镜像没有长到第二个文件的位置。这里用的是课程配置的内存范围和小镜像，您换板子时还要核对 `bdinfo` 里的保留区。

```text
load virtio 0:1 42000000 /zImage
env print fileaddr filesize
md.b 42000024 4
```

`load` 的最后一个参数是磁盘里的路径。它前面的数字指定了要写入的内存地址。您可以用 `md.b` 按字节查看内存。笔者从目标地址再往后走了 `0x24` 字节，读到的是：

```text
42000024: 18 28 6f 01                                      .(o.
```

咱们后面会查清楚为什么选这个偏移。现在请您在开发电脑**另开一个终端**，显式恢复了 `LAB_OUT` 之后检查文件本身，别把下面的命令敲进 U-Boot。

```bash
export LAB_OUT="$HOME/imx-virt-lab"
od -An -tx1 -j 36 -N 4 "$LAB_OUT/zImage"
```

`36` 是 `0x24` 的十进制写法。两边如果读到的都是 `18 28 6f 01`，您就知道文件和内存对应位置的四个字节相同。只对上了四个字节，当然还不能证明整个文件都正确。

## 为什么读第二个文件之前要留个数

咱们把刚才的 `filesize` 记在纸上。请您切回 U-Boot 串口，咱们继续输入：

```text
load virtio 0:1 46000000 /initramfs.cpio.gz
env print fileaddr filesize
env set rdsize ${filesize}
env print rdsize
```

回到 `load` 文档的第二段，您能找到这句话：

```text
The number of transferred bytes is saved in the environment variable filesize.
```

刚才咱们又传了一次文件，`filesize` 已经换成了程序包的大小。咱们把它单独保存在 `rdsize` 里，后面就算您重新读了一次内核，咱们也能找到程序包的准确长度。如果 `load` 报错了，请您不要继续设置 `rdsize`，因为您读到的可能是上次的旧值。

接着咱们就拿刚刚设置的 `rdsize` 来看看 [U-Boot 的环境变量](06-environment.md) 能保留多久。您不用关掉虚拟机。
