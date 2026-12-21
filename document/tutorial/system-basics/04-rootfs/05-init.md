# 为什么需要 init

您在[磁盘启动实验](04-root-device.md)里写了 `init=/init`。如果把这个文件换成一个只会打印一行字就 `return 0` 的 C 程序，Linux 会自动再给您开一个命令行吗？咱们从内核的选择过程往下读，看看为什么课程程序在最后请求关机。

## 一个进程号，几种可能的程序

[内核启动过程](../03-kernel/12-startup.md)里咱们读过 `rest_init()`。编号 1 已经分配给了执行 `kernel_init` 的任务。接下来选的是它要运行的用户程序。请您打开 [Linux 7.2.9 的 kernel_init](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L1578-L1632)，沿着几次 `run_init_process` 的调用往下看。

| 咱们在哪一步 | 对应的选择 |
|---|---|
| 早期文件包里有可用的程序 | 尝试 `rdinit=` 指定的路径，默认是 `/init`。成功后不再继续下面的选择 |
| 已经到了处理显式 `init=` 的分支 | 如果执行失败，直接报告 `Requested init ... failed` 并触发 panic |
| 没有指定 `init=`，前面的尝试也没有成功 | 还要看编译时的 `CONFIG_DEFAULT_INIT`，随后才轮到常见的候选路径 |

咱们把最后的候选路径放在一起读。您熟悉的 `||` 在 C 里有短路行为，左侧为真的时候，就不再执行右侧了。

```c
if (!try_to_run_init_process("/sbin/init") ||
    !try_to_run_init_process("/etc/init") ||
    !try_to_run_init_process("/bin/init") ||
    !try_to_run_init_process("/bin/sh"))
    return 0;
```

这里用了逻辑非。尝试成功时返回的是零，取反之后条件就成立了。您如果在上一课的磁盘命令中显式写错了 `init=`，程序就根本走不到这个列表了，不能指望最后的 `/bin/sh` 来补救。咱们的实验盘里也没有安装它。

## 为什么第一个进程不能像普通应用一样退出

咱们打开 [kernel/exit.c](https://github.com/gregkh/linux/blob/v7.2.9/kernel/exit.c#L963-L977)，请您找内核作者写的注释：

```text
If the last thread of global init has exited, panic
immediately to get a useable coredump.
```

`last thread` 限定了线程组里最后一个线程，`global init` 指整个系统的初始进程。您在普通终端里运行 `hello`，它正常退出并不会触发这里的处理。咱们第一卷的程序却承担了全局 PID 1 的角色，即使它从 `main` 返回的值是零，最后一个线程退出仍会触发内核的致命错误。

所以咱们在[课程程序](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/init.c)里让虚拟机在做完一次判断后关机。如果关机请求失败了，程序会打印出错的原因，再调用 `pause()` 等待信号的到来。日常用的 init 通常需要长期运行，咱们不能照着这个一次性的实验去管理服务。

## 父进程结束后，谁来接管子进程

咱们回想一下 `waitpid` 的用途。子进程退出的时候，系统可能还需要保留它的退出状态，留到父进程读取的那一步。如果父进程反而更早结束了，该由谁继续负责？咱们去读 [find_new_reaper 前的注释](https://github.com/gregkh/linux/blob/v7.2.9/kernel/exit.c#L672-L685)：

```text
1. give them to another thread in our thread group, if such a member exists
2. give it to the first ancestor process which prctl'd itself as a
   child_subreaper for its children (like a service manager)
3. give it to the init process (PID 1) in our pid namespace
```

第一项提醒咱们退出的可能只是父进程里的一个线程。如果整个线程组都退出了，内核还会沿着祖辈的进程往上找有没有主动登记为子进程接管者的程序。最后才是当前进程编号空间的 PID 1。您在容器里观察到的编号可能跟电脑外层系统看到的不同。

请您在开发电脑的 Bash 终端做一次短实验。咱们只查自己启动的 `sleep`，您不用清理，它几秒之后就会自行结束了。

```bash
child=$(bash -c 'sleep 5 </dev/null >/dev/null 2>&1 & echo $!')
ps -p "$child" -o pid,ppid,stat,comm
```

`PPID` 是您查询时系统记录的父进程号。原来创建 `sleep` 的内层 Bash 已经退出了，您看到的可能是 1，也可能是别的接管进程。这个观察只说明当前的父子关系，不能证明稍后一定有人调用了 `wait`。咱们在[开机启动应用的实验](../05-labs/05-service.md)里会让父进程亲自打印退出状态。

现在虚拟机已经能运行第一个进程了，为什么还没有一个能输入命令的提示符？请您接着看 [Shell 从哪里来](06-shell.md)。
