# 从哪里观察正在运行的内核

您收到一份别人发来的启动记录，怎么知道它跟眼前正在运行的系统是不是同一版？这次咱们用开发电脑的 Linux 终端实际查一次。第一卷的 `/init` 打印完就关机了，不能在那里敲下面的命令。

## 给记录补上出处

```bash
uname -r
cat /proc/version
cat /proc/cmdline
ps -p 1 -o pid,comm
```

`uname -r` 给您正在运行的内核版本。`/proc/version` 里还多带了编译时的信息，您可以跟开机时的 `Linux version` 比较。`/proc/cmdline` 显示的是本次启动用的内核参数。您可以在本地对照，分享记录之前请检查里面有没有不便公开的路径、标识符和参数值。

如果您在容器里做实验，`ps` 看到的是当前进程编号空间里的 PID 1，内核却可能跟外面的系统共用。所以咱们还得记下执行命令的是哪台电脑、哪个终端。即便版本号是相同的，您也不能证明两边用的是同一个内核文件。

## 从一个设备文件查到内核对象

咱们在[字符设备实验](09-device-files.md)里读到 `/dev/null` 的主设备号是 1，而次设备号是 3。请您试着把这个编号交给 `/sys`：

```bash
ls -l /dev/null
readlink -f /sys/dev/char/1:3
cat /sys/dev/char/1:3/dev
```

您看到的路径可能包含 `virtual/mem/null`。请对照[内核的 sysfs 说明](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/filesystems/sysfs.rst)里关于 `dev/` 的部分。`char` 与 `block` 两个子目录把字符设备和块设备分了家，`1:3` 就是咱们拿来查找对象的那个编号。最后的 `dev` 属性又能把编号读回来。如果容器没有开放对应的目录，您就可以改到完整的 Linux 环境里去试。

## 模块名能在哪些地方找到

```bash
head -n 3 /proc/modules
ls /sys/module | head -n 5
```

`/proc/modules` 列的是当前加载的模块。`/sys/module` 里还可能有编进内核的组件，比如有可见参数的内建驱动。您在后者的目录里看到了名字，可它并不等于有人真的执行过名为 `insmod` 的动作。而反过来，如果您正在查的驱动没有出现在 `lsmod` 里，咱们也不能直接认定是驱动缺失了。

想核对运行中内核的配置，您可以查有没有 `/proc/config.gz`。它需要内核启用对应的配置选项才拿得到，有的发行版则把构建配置另放在 `/boot` 里。咱们课程的 `virt.config` 只列了指定的选项，构建之后真正生效的配置要看 `$LAB_OUT/linux/.config`。请您别拿虚拟板的配置去解释电脑上的模块列表。

## 日志读不到时还能看什么

```bash
dmesg | head -n 8
cat /proc/sys/kernel/dmesg_restrict
```

`dmesg` 读取的是内核的环形日志缓冲区。消息多了，最早的记录可能已经被覆盖。您若看到 `Operation not permitted`，可以对照 [dmesg_restrict 的说明](https://docs.kernel.org/admin-guide/sysctl/kernel.html#dmesg-restrict)。在有 systemd 日志并且当前用户有读取权限的系统里，也可以试着改用 `journalctl -k -b` 来读系统的日志。假如这两边的日志都读不到，咱们仍然能用前面的版本信息和已有的串口记录来做对照，不必修改系统的权限设置。

现在请您留下一份最短的记录，写清执行环境、运行版本和 PID 1 的名字。还有个问题留给下一卷：既然咱们能像读文件一样读 `/proc`，为什么在镜像里却找不到这些内容？从[什么是根文件系统](../04-rootfs/01-root.md)接着看。
