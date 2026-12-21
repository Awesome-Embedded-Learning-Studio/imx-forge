# /proc、/sys、/dev 为什么特殊

如果您想让另一块板子也能读 `/proc/cpuinfo`，需要把电脑上的这个文件复制进去吗？咱们在开发电脑的 Linux 终端里查几处路径，看看哪些内容是在访问时才确定的。

## 谁打开了 /proc/self

```bash
grep '^Name:' /proc/self/status
readlink /proc/self/fd/1
readlink /proc/self/fd/1 | cat
```

`self` 指的是访问这个路径的进程。第一条命令里真正打开文件的是 `grep`，所以您很可能读到名字 `grep`。后两条命令由 `readlink` 查询自己的标准输出。直接在交互的终端里执行时，它可能指向 `/dev/pts/` 下面的终端设备。接上了管道之后，笔者在最后一条命令里读到的是 `pipe:[5149453]`。您的管道编号会不同。

请您看看 [proc 文件系统文档](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/filesystems/proc.rst) 里的 `self` 和 `fd`。这些信息描述的是当前进程的状态。把今天查到的数字写成一个普通文件，明天启动后它也不会自动指向新进程的标准输出。

## 从 /sys 查对象，从 /dev 使用设备

```bash
ls -l /dev/null
readlink -f /sys/dev/char/1:3
cat /sys/dev/char/1:3/dev
printf 'test\n' > /dev/null
```

咱们在[字符设备实验](../03-kernel/09-device-files.md)里认过 `1:3`。`/sys/dev/char/1:3` 帮您找到内核登记的设备对象，`dev` 属性让您读回设备号。而当您把文字写到 `/dev/null` 时，实际请求的是这个字符设备的写操作。

内核的 [sysfs 文档](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/filesystems/sysfs.rst) 对普通属性文件的建议是 `preferably with only one value per file`。请您注意 `preferably`，这是推荐的接口设计，并不是硬性的保证，每个文件都可能承载不止一项的数据。读取属性能帮咱们了解设备，能否修改则取决于属性的实现和权限。

## 开机之前要放什么

在咱们开发用的电脑上，您可以把几个目录都交给 `findmnt`，检查它们实际归属的文件系统：

```bash
findmnt -T /proc -o TARGET,FSTYPE
findmnt -T /sys -o TARGET,FSTYPE
findmnt -T /dev -o TARGET,FSTYPE
```

常见的系统会把 `proc` 挂在 `/proc`，把 `sysfs` 挂在 `/sys` 的位置。设备节点可以由内核提供的 `devtmpfs` 管理，还可能有用户程序参与调整名字和权限的工作。您在容器里也可能看到 `/dev` 来自 `tmpfs`，它的内容取决于容器怎样设置挂载。

再对照咱们的[打包脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/lab.sh)。第一卷的程序还没来得及挂载这些文件系统就要打印结果，所以咱们让生成工具在包里放入了控制台设备：

```text
nod /dev/console 600 0 0 c 5 1
```

您可以在这里认出 `c` 代表字符设备，最后两个数字是主次设备号的分工。咱们没有复制电脑上控制台的内容，也没把开发电脑的进程列表放进包里。咱们打的这个包是怎么在内核启动时变成可用目录的？接着读 [initramfs 是什么](10-initramfs.md)。
