# Linux 内核怎样启动

请您找出[手动引导那次的记录](../02-uboot/10-manual-boot.md)。从串口里的 `Starting kernel ...` 一路看到 `Run /init as init process`，咱们能观察到的只是其中的一部分工作。可是用户程序拿到的进程号是 1，它是在什么时候分到这个编号的？这次咱们沿着 Linux 7.2.9 的源码找答案。

## 从 zImage 到第一段通用的 C 代码

如果您熟悉单片机启动文件，不妨把 ARM 的汇编入口和 C 入口分开读。咱们用的是带 MMU 的 32 位 ARM，下面的跳转顺序对应课程内核配置。

| 从哪里读 | 在源码里找什么 | 做完以后有什么不同 |
|---|---|---|
| [自解压入口](https://github.com/gregkh/linux/blob/v7.2.9/arch/arm/boot/compressed/head.S#L630-L656) | `bl decompress_kernel` 和 `__enter_kernel` | 压缩的内容已经展开，可以转入解压出的内核 |
| [ARM 内核入口](https://github.com/gregkh/linux/blob/v7.2.9/arch/arm/kernel/head.S#L93-L173) | `ENTRY(stext)`、`__create_page_tables`、`__enable_mmu` | 建立早期页表，准备启用地址转换 |
| [切换映射之后](https://github.com/gregkh/linux/blob/v7.2.9/arch/arm/kernel/head-common.S#L77-L122) | `__mmap_switched` 末尾的 `b start_kernel` | 汇编准备工作告一段落，进入通用的 C 初始化代码 |

您在[交接规范](../02-uboot/09-handoff.md)里读过 `The MMU must be off.`，这里却能观察到一个叫 `__enable_mmu` 的符号。时间顺序正好解释了两者的关系：引导程序交接时关闭了地址转换，内核准备好自己的映射以后才重新开启。到 `start_kernel` 的时候，咱们已经过了最初的物理地址阶段。

## 把启动消息和函数位置对起来

请您打开 [start_kernel](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L985-L1181)，您不必把每个函数都读完。咱们沿着下面几个名字往下找：

- `pr_notice("%s", linux_banner)` 记录内核版本。您在串口上看到的 `Linux version` 就来自这个横幅。
- `setup_arch` 进入架构相关的准备工作。咱们传给内核的硬件描述在这个阶段已经派上用场了。
- `sched_init` 准备调度器的数据结构。您在多进程实验里见过的任务切换离不开这部分工作。
- `console_init` 初始化控制台。内核可以把消息记在日志缓冲区里，等控制台注册以后再输出，您不能根据屏幕显示时间倒推每个驱动初始化的时刻。

如果您只打算追一个调用，请从末尾的 `rest_init()` 继续。这里能看到内核给后面的工作分配任务的次序。

## 谁取得了进程号 1

咱们在 [rest_init](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L676-L718) 里取出两行代码来看。请您尤其留意两个函数名的不同。

```c
pid = user_mode_thread(kernel_init, NULL, CLONE_FS);
/* ... */
pid = kernel_thread(kthreadd, NULL, NULL, CLONE_FS | CLONE_FILES);
```

第一行创建了执行 `kernel_init` 的任务，它拿到了编号 1。第二行创建的是负责内核线程相关工作的 `kthreadd`。您在这里还找不到小夜灯的文件名，因为这时 PID 1 正在执行内核里的初始化代码，连最后要用的哪一个用户程序都还没有选定呢。

咱们再沿着 [kernel_init_freeable](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L1634-L1682) 往下看，咱们能在里面找到 `do_basic_setup()` 这个调用，后面的工作要等内存文件包展开了才行，也要进行控制台的准备，并检查早期程序的路径。假如路径的检查失败了，您在[故障实验](../01-system/07-boot-log.md)里看到的 `prepare_namespace()` 就会出现。

等这些工作都完成了，这之后 `kernel_init` 才会去尝试执行用户态的程序。咱们在串口里读到的 `Run /init as init process` 出自 `run_init_process()`。回想[程序替换实验](04-process.md)：执行新程序可以保留原来的进程号。所以 `/init` 的 `main` 开始执行时，您能从 `getpid()` 读到 1。

请您用自己的话解释一下：如果 `/init` 还没成功装入，系统里有没有可能已经有了 PID 1？带着这个问题，咱们去[观察运行中的内核](13-observe.md)。
