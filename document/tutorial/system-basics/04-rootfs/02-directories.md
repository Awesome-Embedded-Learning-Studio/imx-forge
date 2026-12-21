# Linux 的目录是怎样组织的

请您在[制作 ext4 镜像](01-root.md)的终端里继续。假如咱们把小夜灯的开灯阈值改成可配置的，下次就不用再改 C 了。那阈值、程序本身和昨天采集的光照记录要不要放在同一个目录里？

## 带着三样文件读目录标准

咱们查的是文件系统层级标准 FHS 3.0。请您打开[根目录的要求](https://refspecs.linuxfoundation.org/FHS_3.0/fhs/ch03s02.html)，咱们挑出下面几个目录来读，注意它们各自的用途：

| 目录 | FHS 的用语 | 用小夜灯举例 |
|---|---|---|
| `/etc` | Host-specific system configuration | 这块板子选用的开灯阈值 |
| `/usr` | Secondary hierarchy | 安装普通应用时可以选用 `/usr/bin` |
| `/var` | Variable data | 运行过程中逐渐增加的日志可以放在 `/var/log` |
| `/run` | Data relevant to running processes | 只打算在本次运行期间保留的状态 |
| `/dev` | Device files | 连接传感器或 LED 驱动的设备节点 |

笔者会把 `Host-specific` 单独拿出来读。两块板子用的程序可以一模一样，但安装地点的光线不同，您可能希望它们分别读取自己的配置。而光照日志是程序运行以后产生的内容，不能每次升级程序就顺便把日志覆盖了。

如果您的系统把根文件系统挂成只读，选好了 `/var/log` 也不代表程序能在那里创建文件。咱们还得给它可写的存储空间，并且确认重启以后有没有保留数据的需要。目录名说明的是预期用途，实际的挂载方式还得由您来定。

## 目录名相同，内容不一定相同

请您用 `debugfs` 看离线镜像，再看开发电脑当前的目录。咱们只列出名字，不去改系统的配置。

```bash
debugfs -R 'ls -l /etc' "$D/rootfs.ext4"
ls -ld /bin /usr/bin /etc /dev /proc /sys
readlink -f /bin
```

您在镜像里可以找到上次写进去的 `motd`，却找不到大多数发行版附带的配置文件。再看看电脑上的 `/bin`，它是一个目录还是指向 `/usr/bin` 的符号链接，两种形态咱们都见过。请您回到 FHS 表格前面的原文，找一找 `symbolic links to directories` 的原句。标准允许用指向目录的符号链接提供相应的路径。

咱们也别反过来把 FHS 当成内核开机时要逐项检查的清单。第一卷用的文件包连 `/usr` 都没有，照样能启动特意静态链接的 `/init`。能启动极简程序和满足通用发行版的目录约定，是不同的要求。

## 挑一个路径查它由谁提供

```bash
findmnt -T /etc/hostname
findmnt -T /dev
```

如果您的系统没有 `/etc/hostname`，那就改查 `/etc` 层的内容。笔者这里第一个路径属于根挂载，第二个却有自己的挂载记录。您在容器里甚至可能看见 `/etc/hostname` 单独挂载。怎样从输出里区分这几种情况？咱们接着看[文件系统和存储设备](03-mount.md)。
