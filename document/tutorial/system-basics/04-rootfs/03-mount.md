# 文件系统和存储设备

上一课您查了 `/etc/hostname` 和 `/dev`。它们都在根目录的下面，怎么还能来自不同的文件系统呢？请您在电脑上打开 Linux 终端，咱们只查看现有的挂载，不改变系统的目录布局。

## 一个目录能接入另一个文件系统

在 [mount(8)](https://man7.org/linux/man-pages/man8/mount.8.html) 手册的说明里，您会看到 `attach` 这个词。挂载的意思就是把一个文件系统接到目录树里的某个位置。咱们从根目录开始找文件，走到挂载点的时候，就进入了接在这里的文件系统。

假如您原来在 `/data` 里放了一个文件，后来又把 SD 卡上的文件系统挂到了 `/data`，此时列出的会是卡里的内容。原来目录的内容并没有因此被删除，只是在挂载生效期间从这个位置看不见了。咱们在板子上排查数据丢失的时候，就值得查一下挂载的记录有没有变过。

```bash
findmnt -T / -o TARGET,SOURCE,FSTYPE,OPTIONS
findmnt -T /etc -o TARGET,SOURCE,FSTYPE,OPTIONS
findmnt -T /dev -o TARGET,SOURCE,FSTYPE,OPTIONS
```

您可以把结果按 `TARGET` 来分组。`-T` 给出要查的路径，`TARGET` 才是负责这个路径的挂载点。比如您查 `/etc` 得到的 `TARGET` 如果是 `/`，就表示您访问 `/etc` 时还在根挂载的范围里。`SOURCE` 给出的是来源，`FSTYPE` 指的是文件系统的类型。`OPTIONS` 里的 `ro` 与 `rw` 分别指只读和可读写，具体文件的访问还要看权限。

## 沿着父挂载找回根目录

咱们再翻到 [proc_pid_mountinfo(5)](https://man7.org/linux/man-pages/man5/proc_pid_mountinfo.5.html)，看看 `findmnt` 背后的挂载信息。下面的命令只保留挂载点是 `/` 或 `/dev` 的行，您机器上的编号和设备名很可能不同。

```bash
awk '$5 == "/" || $5 == "/dev"' /proc/self/mountinfo
```

笔者从一次记录里选了两个有父子关系的挂载。您可以把目光从左边的数字移到单独的短横线，暂时略过后面的长串选项。

```text
691 535 8:48 / / ro,nosuid,nodev,relatime - ext4 /dev/sdd rw,discard,errors=remount-ro,data=ordered
693 691 0:6 / /dev ro,nosuid,nodev,relatime master:13 - devtmpfs none rw,size=8098520k,nr_inodes=2024630,mode=755
```

| 字段 | 从第二行读出的内容 |
|---|---|
| 第 1、2 列 | 本次挂载编号 `693`，父挂载编号 `691`，可以回到第一行 |
| 第 3 列 | `0:6` 是文件系统的设备号，不能直接把它当作一块物理磁盘 |
| 第 4、5 列 | 把这个文件系统里的 `/` 接到了进程看到的 `/dev` |
| 第 6 列 | 当前挂载带有 `ro` 等选项 |
| 单独的 `-` 后面 | 文件系统类型、来源和超级块选项 |

您会发现第一行里既有 `ro` 又有 `rw`。短横线左边的 `ro` 约束的是这次挂载，右边的 `rw` 描述的是底下文件系统的状态。即使底下的文件系统可写，咱们经由一个只读挂载访问它时也不能写入。中间还可能有 `master:13` 这样的可选字段，所以请您按分隔符找文件系统的类型，而不是固定取第八列。

## 镜像里的 ext4 为什么没出现在挂载表里

请您取出[制作镜像](01-root.md)时留下的变量 `D`，咱们把同一个文件名交给两个程序。

```bash
findmnt -T "$D/rootfs.ext4" -o TARGET,FSTYPE
debugfs -R 'cat /etc/motd' "$D/rootfs.ext4"
```

笔者用的临时目录位于 `tmpfs`，第一条命令告诉咱们存放镜像文件的目录由谁提供。第二条命令却能读到里面的 `hello-imx`，因为 `debugfs` 自己认识 ext4 的数据结构。整个实验中咱们都没有把这个镜像挂进电脑的目录树。

那么第一次启动时，根目录都还没准备好的内核怎么知道该挂哪一个设备？请您接着读[内核怎样找到根文件系统](04-root-device.md)。
