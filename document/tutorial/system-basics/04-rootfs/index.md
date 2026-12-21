# 根文件系统基础

您已经见过不带命令行的 Linux。现在咱们从一个更常见的现象往回找：输入 `ls` 之后列出了目录，究竟是谁读了键盘，又是谁从哪里找到了 `ls`？

| 您手上的问题 | 读哪一段 |
|---|---|
| 镜像文件和开机后的 `/` 有什么关系 | [根文件系统](01-root.md) · [目录布局](02-directories.md) · [挂载和存储设备](03-mount.md) |
| 为什么挂载失败，`root=` 怎样影响启动 | [查找根设备](04-root-device.md) |
| 串口上谁在等待输入 | [第一个进程](05-init.md) · [Shell](06-shell.md) |
| 为什么系统里这么多命令，文件却不多 | [BusyBox](07-busybox.md) · [C 程序的运行依赖](08-runtime.md) |
| 为什么镜像里看不见运行时的文件 | [虚拟文件系统和设备节点](09-virtual-fs.md) |
| 怎样自己做一套能启动的系统 | [initramfs](10-initramfs.md) · [从零制作最小系统](11-minimal.md) · [过渡到 Buildroot](12-buildroot.md) |

只查目录和文件的时候，咱们用开发电脑的 Linux 终端。准备启动虚拟机的时候，请您找出[第一卷的实验目录](../01-system/06-first-boot.md)。其中的 `zImage` 是给 `virt` 用的，跟 i.MX6ULL 移植课里的同名文件不能混用。
