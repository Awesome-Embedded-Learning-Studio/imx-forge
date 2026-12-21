# Linux 内核究竟是什么

请您找出[手动引导](../02-uboot/10-manual-boot.md)最后三行串口记录。咱们放进文件包里的程序只有一个，下面的文字都是它打印的吗？

```text
Run /init as init process
/init: pid=1 sample=120 light=off
reboot: Power down
```

## 沿着一行输出找分工

咱们已经[查过第一行的源码](../01-system/07-boot-log.md)，它来自内核准备执行程序时的 `pr_info`。第二行是咱们自己的 `printf`。您看最末尾的 `Power down`，咱们在[应用源码](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/init.c)里却搜不到它。请您去 Linux 源码的 [kernel_power_off](https://github.com/gregkh/linux/blob/v7.2.9/kernel/reboot.c#L706-L716) 里找：

```c
pr_emerg("Power down\n");
```

应用提出的是关机的请求，负责协调系统关闭的是内核。打印这句话的时候，内核还要继续执行跟具体机器有关的断电操作。所以咱们在实验里既要看关机记录，也要看虚拟机是不是真的退出了。请您只在源码里观察这部分，不要在自己的电脑上尝试调用关机接口。

再回到程序亲自打印的第二行。`light=off` 是咱们比较数字得出的结果。可是 `pid=1` 的数字从哪里来？咱们在 [kernel/sys.c](https://github.com/gregkh/linux/blob/v7.2.9/kernel/sys.c#L999-L1002) 里能读到：

```c
SYSCALL_DEFINE0(getpid)
{
    return task_tgid_vnr(current);
}
```

`SYSCALL_DEFINE0` 末尾的 `0` 表示这个系统调用不需要参数。`current` 指向正在执行的任务，内核能从任务记录中找到调用者看到的进程号。您不必给 `getpid()` 传一个程序名，两份同名程序各自调用它也能拿到自己的编号。

决定灯亮不亮的是谁，决定进程号的又是谁？咱们改一个阈值就能改变前者，而进程号由内核管理。内核还要在不同的任务之间分配处理器时间和内存，并且给程序提供使用设备的接口。

## 同一台电脑里能看到几个 Linux 版本

在开发电脑的 Linux 终端里，您可以运行下面的命令。这里咱们不用启动 QEMU。

```bash
uname -sr
cat /proc/version
ps -p 1 -o pid,comm
```

笔者的 `uname -sr` 输出是 `Linux 6.18.33.2-microsoft-standard-WSL2`。您如果用其他发行版，看到的版本可能不同。`/proc/version` 还给出了构建内核时用的编译器信息。咱们回到上一卷的虚拟机记录里看 `Linux version`，那边跑的却是 `7.2.9+`。

为什么您在电脑上编出了 7.2.9，再执行 `uname` 却仍然看到旧版本？编译只是在目录里多了一个文件。咱们让 QEMU 装入它，换掉的是虚拟机运行的内核。电脑的终端还在跟原来的内核打交道。

再看 `ps` 列出的进程号 1。您可能看到 `systemd`、`init` 或其他名字。在容器里的时候，它甚至可能只是当前进程编号空间里的第一个程序。咱们在虚拟板上让小夜灯程序占了这个位置，环境里连 Shell 的影子都没有，内核照样把任务交给了它。

如果您想判断某个行为属于内核还是应用，可以像刚才一样查调用的位置和生成输出的代码。比如您把程序改成永远打印 `pid=1`，就不需要问内核了，但打印出来的数字也就不能当作当前进程号的依据了。

您可能想直接从应用里读 `current` 指向的内存。可编译器就算知道了地址，处理器会允许访问吗？咱们接着看[内核空间和用户空间](02-privilege.md)。
