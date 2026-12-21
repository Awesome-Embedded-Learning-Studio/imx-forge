# 什么是根文件系统

在[上一卷的实验](../03-kernel/13-observe.md)里，您在开发电脑上读了 `/proc/version`。如果您把一份 ext4 镜像放进当前目录，再执行相同的命令，读到的会是镜像里的内核版本吗？咱们做一份带有特殊标记的镜像，试着分清两个 `/` 的来历。

## 把一行字放进镜像

咱们用开发电脑上的 Linux 终端，不需要 ARM 的工具链。咱们要用的 `mke2fs`、`debugfs`，都来自 `e2fsprogs` 软件包的仓库。下面的命令只在新建的临时目录中创建文件，您不用连接 SD 卡。

```bash
D=$(mktemp -d) || exit 1
mkdir -p "$D/content/etc"
printf 'hello-imx\n' > "$D/content/etc/motd"
truncate -s 16M "$D/rootfs.ext4"
mke2fs -q -t ext4 -F -d "$D/content" "$D/rootfs.ext4"
debugfs -R 'ls -l /' "$D/rootfs.ext4"
debugfs -R 'cat /etc/motd' "$D/rootfs.ext4"
```

笔者在最后一次输出里读到了 `hello-imx`。请您留意命令里的路径。`-d` 指定的是要复制进去的目录，`content` 里面的 `etc` 才会出现在镜像根目录。咱们在镜像里查的是 `/etc/motd`，`content` 这一级就不用再写了。

[debugfs(8)](https://man7.org/linux/man-pages/man8/debugfs.8.html) 里的 `-R` 表示执行指定请求后退出。这里的 `cat` 是 `debugfs` 自己的命令，您把镜像文件作为最后一个参数交给它，开头的 `/` 于是指向镜像内部的根目录。咱们没有给 `debugfs` 加 `-w`，它以只读方式打开了文件系统。

## 改了原文件，哪里还能读到旧内容

请您留在同一个终端里，修改刚才提供给 `mke2fs` 的源目录。

```bash
printf 'changed\n' > "$D/content/etc/motd"
cat "$D/content/etc/motd"
debugfs -R 'cat /etc/motd' "$D/rootfs.ext4"
```

您会在源目录里看到 `changed`，镜像里读到的却还是 `hello-imx`。制作文件系统时已经复制了内容，两个文件是不会自动同步的。咱们以前只改了 C 源码却忘了重新打包时，遇到的也是相似的问题。

## 什么条件下它才是运行中系统的根

Linux 从进程看到的根目录 `/` 开始解析绝对路径。给这个起点提供文件和目录的文件系统，咱们通常就叫它**根文件系统**。您能把一个 ext4 挂载在 `/data` 当数据盘，也能在启动时把准备好系统文件的 ext4 用作根目录。只看格式名分不出它在系统里的用途。

第一卷咱们让内核把 [initramfs 文件包](../01-system/06-first-boot.md) 展开到内存里，运行的是里面的 `/init`。这次镜像里只有问候语和文件系统自己创建的目录，哪怕内核把它挂上了，里面也还缺可执行的第一个用户程序。您如果在电脑终端直接查 `/proc/version`，读到的仍然是当前运行的内核提供的信息。

请您保留 `D`，下一篇咱们从刚才建的 `/etc` 出发，看看 [Linux 的目录是怎样组织的](02-directories.md)。
