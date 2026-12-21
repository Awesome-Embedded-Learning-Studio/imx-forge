# initramfs 是什么

您在第一卷传给 QEMU 的文件叫 `initramfs.cpio.gz`，命令行里的选项却叫 `-initrd`。到了[第二卷的 bootz](../02-uboot/08-bootz.md)，手册里的参数也写成了 `initrd`。咱们给内核的究竟是一张磁盘，还是一包文件？

## 沿用传递方式，换了里面的内容

请您翻到内核的 [initramfs 缓冲区格式说明](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/driver-api/early-userspace/buffer-format.rst)，读开头的这句话：

```text
The initramfs content is passed using the same memory buffer protocol used
by initrd, but the content is different.
```

咱们从 `same memory buffer protocol` 看出，引导程序仍然需要把数据在内存的哪个位置、占了多少字节告诉内核。`bootz` 的 `地址:长度` 就解决了这个问题。至于 `content is different` 的含义，得看内核拿到数据以后做了什么来理解。

| 交给内核的内容 | 内核接下来怎么用 |
|---|---|
| 传统 initrd 里的文件系统镜像 | 按早期内存盘的方式处理，需要能识别其中的文件系统格式 |
| 本课的 initramfs | 解压 gzip，按 cpio 归档记录在内存里的根文件系统中创建目录、文件和设备节点 |

您在 `-initrd` 后面给了一个文件名，它并没有因此被指定成传统的内存盘。内核文档在 [External initramfs images](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/filesystems/ramfs-rootfs-initramfs.rst#L220-L236) 一节里给了专门的说明，讲的是外部归档的识别和展开过程。

## 看看咱们打进去的字节

请您在开发电脑上恢复[第一卷用的实验目录](../01-system/06-first-boot.md)。咱们把解压的结果写到一个临时文件里，只查看归档的头和清单，不把里面的文件解到电脑的根目录。

```bash
D=$(mktemp -d) || exit 1
gzip -dc "$LAB_OUT/initramfs.cpio.gz" > "$D/root.cpio"
od -An -tc -N 6 "$D/root.cpio"
cpio -itv < "$D/root.cpio"
```

如果您读到开头的字符是 `070701`，就请在格式说明里找 `newc` 的名字。这是 cpio 归档的格式标记。跟[在 ext4 里寻找超级块](../01-system/05-storage.md)时的 `53 ef` 相比，咱们这次用的工具不同，找的偏移和字段也不同。

请您对照[实验脚本的 pack 分支](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/lab.sh)。咱们给内核自带的 `gen_init_cpio` 传了三行描述：

```text
dir /dev 755 0 0
nod /dev/console 600 0 0 c 5 1
file /init init 755 0 0
```

您看最后一行里相邻的 `/init` 和 `init`。带斜线的是归档里的目标路径，不带斜线的是打包工具要从当前目录读取的源文件。`755` 给程序设置了执行权限，最后两个零指定归档里文件的用户和组。`nod` 那行则让咱们不用在电脑上实际创建设备节点就能把它的描述装进归档。

## 内置和外部的文件包能不能一起用

您可以在内核源码的 [usr/Kconfig](https://github.com/gregkh/linux/blob/v7.2.9/usr/Kconfig) 里找 `INITRAMFS_SOURCE`。构建时可以把指定的文件编进内核。启动时如果还有外部的包，展开的活儿内核也可以接着做，同名的文件则会受到覆盖顺序的影响。所以咱们查错版本的时候，还得确认启动命令有没有提供外部的包。

您在第一卷里没有把程序编进 `zImage`。内核展开了外部的包，默认检查的是 `/init`，也可以按 `rdinit=` 指定的路径去检查。检查失败后会不会去找磁盘上的根目录，咱们在[错误路径实验](../01-system/07-boot-log.md)里已经亲自看过。

现在您手上有了文件清单和生成工具。下一篇咱们不用 `pack`，直接[从空目录做一个能启动的系统](11-minimal.md)。
