# U-Boot 基础

上次咱们在电脑上指定 `-kernel` 就能看到 Linux 运行。现在您把内核文件放到一块虚拟磁盘里，改由 U-Boot 来读取它了。等您再次看到小夜灯程序打印进程号，回头就能对照哪几件事原来是 QEMU 替咱们做的。

需要用到[第一卷编出的内核和程序包](../01-system/06-first-boot.md)。请您保留实验目录和当时的交叉编译器设置。咱们用的还是 `virt`，下面的内存地址不适用于 i.MX6ULL。

| 您想查的事 | 从哪里开始 |
|---|---|
| 内核之前有哪些准备工作 | [为什么需要 Bootloader](01-bootloader.md) · [U-Boot 也是一个程序](02-program.md) |
| 处理器在哪里取第一条指令 | [从复位到 U-Boot](03-boot-media.md) |
| 从空目录编译、进入提示符并读磁盘 | [认识 U-Boot 命令行](04-console.md) · [从存储介质读取文件](05-load.md) |
| 怎样临时改变启动方式 | [U-Boot 环境变量](06-environment.md) |
| 应该用哪条命令启动 | [认出内核镜像](07-images.md) · [读懂 bootz 参数](08-bootz.md) |
| 谁给 CPU 里的寄存器赋值 | [U-Boot 和 Linux 如何交接](09-handoff.md) |
| 换一个输入，从头走完实验 | [手动引导一次 Linux](10-manual-boot.md) |
