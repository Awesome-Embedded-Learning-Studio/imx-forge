---
title: 第 12 章　Linux 启动以后，谁在管理系统？
---

# 第 12 章　Linux 启动以后，谁在管理系统？

## 从开机到登录

一台普通电脑加电后，固件完成初始检查并找到启动程序。启动程序加载 Linux 内核以及可能需要的初始内存文件系统，内核初始化硬件、挂载根文件系统，然后启动第一个用户空间进程。这个进程通常是 init 系统，负责按系统配置启动其他进程和服务，最终让您获得图形登录界面或终端登录提示。

实际流程会随平台变化。WSL2 中，Windows 负责启动 WSL 环境，您打开终端不等于经历了一次电脑加电。开发板的固件和启动程序也可能不同，但内核启动后仍需要用户空间程序完成后续初始化。

服务是长期运行或按需执行的后台程序及其管理配置。网络、日志和远程登录都可能由服务提供。不过，一个进程在后台运行，并不自动意味着它已经配置成开机服务。

## 看看 PID 1 是谁

进入实验目录，查看进程号为 1 的进程及当前 Shell：

```bash
cd ~/linux-lab
ps -p 1 -o pid,ppid,comm,args
ps -p $$ -o pid,ppid,comm,args
```

![第一条 ps 命令显示 PID 1 的进程名为 systemd，第二条显示当前 Shell 为 bash](./assets/12-system-startup-and-services/pid-one.png)

`PID` 是进程号，`PPID` 是父进程号，`$$` 展开为当前 Shell 的进程号。第一条 `ps` 命令的表头可能有两列都叫 `COMMAND`。看靠左的那列，它对应 `comm`，显示进程名。即使右边写着 `/sbin/init`，左边也可能是 `systemd`。

普通 Ubuntu 24.04 通常由 systemd 担任 PID 1。如果您在 WSL2 里查到 PID 1 的进程名是 `init`，可以直接读[WSL2 没有 systemd 怎么办](#wsl2-没有-systemd-怎么办)。

PID 1 所在的位置很特殊：它负责启动和管理系统初始化所需的用户空间工作。不同 init 的管理功能并不完全相同，也不是所有程序都由 PID 1 直接启动。比如您在终端运行的命令，通常先由当前 Shell 创建，查看 PPID 可以找到它的直接父进程。

进程树可以帮助您观察父子关系：

```bash
ps -eo pid,ppid,comm --forest | less
```

按 `q` 退出。进程会随系统运行而出现或结束，所以两次结果不必一致。在容器或其他隔离环境里，看到的进程范围也可能不同。请不要结束 PID 1，也不要为了本章练习停止系统服务。

## Ubuntu 中的 systemd 服务

如果上一节看到 PID 1 是 systemd，可以查询当前运行的服务：

```bash
systemctl list-units --type=service --state=running --no-pager
systemctl status systemd-journald.service --no-pager
```

第一条列出当前已加载且处于运行状态的服务，第二条查看日志服务的状态。状态页常包含服务是否运行、进程号和最近的部分日志。如果某服务没有安装或没有运行，`status` 会报告对应状态，换用列表中实际存在的服务名即可。

systemd 使用 unit 文件描述服务等管理对象。服务的**当前状态**和**是否配置为开机启用**是不同的信息，您可以只读地比较它们：

```bash
systemctl is-active systemd-journald.service
systemctl is-enabled systemd-journald.service
```

`active` 表示当前处于活动状态。`enabled` 通常表示配置了启动关联，`disabled` 表示没有通过这种方式启用。还可能出现 `static`，它没有可直接启用的安装配置，但仍可能由其他单元按需启动。因此不能根据 `is-enabled` 单独断言服务现在是否运行，也不能把启用理解成保证启动成功。

`systemctl start` 用于请求现在启动服务，`systemctl enable` 用于配置启用，默认不立即启动。这里仅认识两者区别，不执行这类会改变系统状态的命令。

## 查看服务日志

在使用 systemd 的系统上，可以查询本次启动期间的服务日志：

```bash
journalctl -b -u systemd-journald.service -n 20 --no-pager
```

`-b` 选择本次启动，`-u` 指定服务，`-n 20` 最多显示最近 20 条。日志可能少于 20 条或没有内容，时间、内容和服务名称也因系统而异。普通用户有时只能看到自己的日志，或者没有权限查看系统日志。如果命令提示权限不足，记下提示即可，不需要修改用户组或使用管理员权限。

日志是一条线索，不一定直接给出故障原因。阅读时可以先看时间和服务名，再结合状态页确认是否有对应错误。不要把日志中的设备名称、用户名或网络地址当成所有机器都相同的固定值。

## WSL2 没有 systemd 怎么办

如果 `ps -p 1 -o comm=` 显示的不是 `systemd`，即使系统里存在 `systemctl` 命令，它也可能报无法连接系统管理器。不要因此执行启动或启用服务的命令。本章无需修改 WSL 配置，也无需重启。

改用进程和文件系统接口观察当前环境：

```bash
ps -p 1 -o pid,ppid,comm,args
ps -eo pid,ppid,comm --forest | less
cat /proc/uptime
```

`/proc/uptime` 的第一个数字是当前 Linux 环境运行的秒数，第二个数字与 CPU 空闲时间有关。它不等同于 Windows 电脑开机时间。按 `q` 退出进程列表。如果当前环境没有 systemd 日志，或 `journalctl` 无法访问日志，就记录这个限制，不必安装软件或更改配置。

如果确认 PID 1 是 systemd，但 `systemctl` 仍提示连接失败，请记录完整提示，并检查您是否处在容器等隔离环境中。不要仅凭软件包是否存在判断 systemd 是否正在管理当前系统。

## 嵌入式系统也可以使用其他 init

嵌入式 Linux 的资源和启动要求各不相同。Buildroot 可以按配置使用 BusyBox init、systemd 等方案，也可以使用其他自定义方案。BusyBox init 常通过 `/etc/inittab` 和启动脚本安排初始化，具体路径和脚本内容以镜像配置为准。

拿到开发板后，如果已经挂载了 `/proc`，可以用 `cat /proc/1/comm` 看 PID 1 的名字。您也可以试试 `ps`，不过 BusyBox 提供的版本不一定支持 Ubuntu 上的 `-p` 和 `-o` 选项。没找到 `systemctl` 时，先查这套镜像用的 init，再找它读取的启动配置和日志。

## 阶段练习：观察进程、资源和文件系统

在 `~/linux-lab` 执行下面的只读命令，把实际结果记在您自己的笔记里：

```bash
pwd
ps -p 1 -o pid,ppid,comm,args
ps -p $$ -o pid,ppid,comm,args
free -h
df -h .
df -T .
```

`free -h` 展示内存和交换空间概况，`df -h .` 展示当前目录所在文件系统的容量，`df -T .` 还展示文件系统类型。WSL2 显示的是 Linux 环境所见的资源，不必等于 Windows 显示的全部物理资源。

观察内存时，可以对照 `available` 和 `free`。`free` 是当前完全空闲的内存，`available` 是系统估计无需大量使用交换空间即可提供给新程序的内存，它会考虑部分可回收的缓存。不要只因为 `free` 数字较小就判断内存不足。`df` 中的可用空间则属于文件系统，不能拿来当作内存容量。

如果当前目录无法访问，先用 `pwd` 检查位置，再返回 `~/linux-lab` 重试。`df` 只描述查询路径所在的文件系统，不列出所有目录分别占了多少空间。结果中的挂载点也可能是根目录，而不是当前目录本身。

根据输出回答：PID 1 和当前 Shell 分别是什么进程？当前目录所在文件系统还有多少可用空间，类型是什么？如果 `systemctl` 可用，再记录一个服务的当前状态和启用状态。如果不可用，记录 PID 1 的名称以及报错，不必让环境与其他人的结果一致。进程和资源数值会变化，记录时请附上观察时间。
