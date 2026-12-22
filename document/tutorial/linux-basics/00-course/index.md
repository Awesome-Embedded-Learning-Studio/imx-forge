---
title: 第一卷　从单片机开发者到 Linux 开发者
description: 用一台电脑学习 Linux，在终端编译、调试一个读取光照样本的 C 程序，再为 i.MX6ULL 准备 ARM Linux 版本。
---

# 第一卷　从单片机开发者到 Linux 开发者

您以前写完 `main()`，点一下下载，按下复位键，板子就开始执行您的程序。现在手里换成了一块运行 Linux 的板子。它已经启动了，串口也在打印消息。要试试刚改过的那行 C 代码，接下来该做什么？

**第一次读，请打开[第 1 章](01-from-mcu-to-linux.md)。** 您只需要读一段串口记录，不用装软件，也不用买板。后面的练习用一台电脑就能做，Windows 读者可以用 WSL2 运行 Ubuntu。

到第 15 章，您会让一个 C 程序根据光照读数判断是否开灯。图里第一条命令显示模拟读数，第二条命令把它们交给程序。试着改一行判断条件，让读数恰好为 100 时也亮灯，您觉得哪几行输出会变？[综合实验](24-arm-linux-delivery.md)会带您验证。

![光照程序在默认阈值 100 下把 99 判为 ON，把 100 和 120 判为 OFF](./assets/index/sample-run.png)

本卷用 Ubuntu 24.04 讲解安装和软件包管理。Linux 终端截图来自 WSL2 中的 Arch Linux，运行的是 Bash。提示符、工具版本和设备名可能与您的不同。跟着练习时，请复制正文里的命令，保留自己运行的结果。

如果已经能在 Linux 里找到文件、安装软件，可以从[程序怎样启动](08-shell-command-execution.md)读起。会在电脑上构建和调试 C 工程的读者，可以带着[配套源码](#light-lab)直接去[交叉编译](22-arm-cross-compilation.md)。想查某个命令，可以翻[按工具分类的参考篇](../index.md)。

## 第一篇　第一次认识 Linux

1. [从单片机到 Linux，我们究竟在学什么？](01-from-mcu-to-linux.md)　从串口日志找出一条已经运行过的命令。
2. [给自己准备一套 Linux 环境](02-ubuntu-setup.md)　在原生 Ubuntu、WSL2 和虚拟机中选一条路。
3. [第一次打开终端](03-terminal-basics.md)　记下自己的用户名、发行版、内核版本和处理器架构，和第 1 章的记录比较。

## 第二篇　在 Linux 里生活和工作

4. [Linux 到底把我的文件放在哪里？](04-linux-directory-tree.md)　建好工作目录，关掉终端再把它找回来。
5. [文件与目录的日常操作](05-file-operations.md)　把一份练习材料打包，验证解压后内容还在。
6. [在 Linux 下编辑代码](06-editing-code.md)　确认终端和编辑器打开的是同一份文件。
7. [用户、权限与软件安装](07-users-permissions-and-packages.md)　遇到权限错误时，查出谁对哪个文件缺少什么权限。

## 第三篇　认识正在运行的 Linux

8. [敲下一条命令之后发生了什么？](08-shell-command-execution.md)　解释为什么 `./hello-lab` 能运行，`hello-lab` 却找不到。
9. [程序是怎样运行起来的？](09-linux-processes.md)　启动自己的进程，找到它，再请它退出。
10. [磁盘、分区与文件系统](10-disks-and-filesystems.md)　找到工作目录所在的文件系统。用普通文件练习，不拿电脑硬盘试验。
11. [Linux 怎样表示硬件？](11-linux-device-model.md)　查看设备文件和内核提供的设备信息。
12. [Linux 启动以后，谁在管理系统？](12-system-startup-and-services.md)　找到进程号为 1 的程序，判断当前系统能用哪些服务管理命令。

## 第四篇　脱离单片机 IDE，开始 Linux C 开发

13. [在 Linux 下运行第一个 C 程序](13-first-c-program.md)　让终端接收 `main()` 的返回值。
14. [从 C 源码到可执行文件](14-compiling-and-linking.md)　分别观察编译、链接和加载时的错误。
15. [让 Make 管理我们的工程](15-building-with-make.md)　只改一个源文件，观察哪些文件重新编译了。
16. [程序出错了，怎么调试？](16-debugging-with-gdb.md)　在判断亮灭的函数里暂停，读出传进来的值。
17. [获取和管理工程源码](17-git-basics.md)　留下可供别人找回的版本和改动记录。

## 第五篇　让 Linux 电脑之间通信

18. [嵌入式开发够用的网络基础](18-networking-fundamentals.md)　认清电脑、虚拟机和目标系统各自的网络地址。
19. [Linux 网络配置与排查](19-network-troubleshooting.md)　区分地址不可达和服务没在监听。
20. [远程登录与文件传输](20-remote-login-and-file-transfer.md)　把样本交给另一套环境，取回结果。还没有远端可用时，保留这项练习，继续学习脚本。

## 第六篇　准备进入嵌入式 Linux

21. [用 Shell 脚本简化每天的工作](21-shell-scripting.md)　构建失败时让脚本停下，别把上一次的程序误当成新版。
22. [为什么电脑编译的程序不能直接给开发板运行？](22-arm-cross-compilation.md)　用同一份源码生成两种目标文件，检查它们各自的运行条件。
23. [认识嵌入式 Linux 的开发环境](23-embedded-linux-environments.md)　分清编译容器、开发电脑和目标系统能看到哪些文件。
24. [综合实验：准备交付自己的第一个 ARM Linux 程序](24-arm-linux-delivery.md)　交给同伴一套能核对版本和行为的材料，标出还要在板端验证的部分。

## 第 15 章起用到的光照样本工程 {#light-lab}

读到这里再准备即可。假设您想在光线暗的时候开灯，但板子还没到。可以先给程序几行数字，看看它在亮度刚好等于阈值时会怎样判断。这里的数字是模拟读数，没有照度单位，程序也不会操作硬件。

在 Ubuntu 终端里准备构建和调试工具。第 13 章已经装过的工具不用重复安装。

```bash
sudo apt update
sudo apt install build-essential binutils file gdb strace git
```

**已经有 imx-forge 源码**，请在仓库根目录运行下面的命令。`mkdir` 如果报告 `light` 已经存在，先查看里面有没有自己的修改。后面的复制只在目录创建成功时执行。

```bash
mkdir -p ~/linux-lab
mkdir ~/linux-lab/light && cp examples/linux-lab/{main.c,light.c,light.h,Makefile,samples.txt} ~/linux-lab/light/
```

**只有这本书**，也可以执行 `mkdir -p ~/linux-lab/light`，再用第 6 章的编辑器在这个目录下新建下面五个文件。展开后能看到与本版教材配套的源码。复制 Makefile 时，命令前面要保留 Tab 键输入的制表符。

::: details main.c：检查参数，逐行读取样本
<<< ../../../../examples/linux-lab/main.c
:::

::: details light.h：声明判断函数
<<< ../../../../examples/linux-lab/light.h{c}
:::

::: details light.c：决定灯的状态
<<< ../../../../examples/linux-lab/light.c
:::

::: details Makefile：把两份 C 源码编译成一个程序
<<< ../../../../examples/linux-lab/Makefile{makefile}
:::

::: details samples.txt：三行模拟读数
<<< ../../../../examples/linux-lab/samples.txt
:::

回到 Ubuntu 终端，检查工作副本：

```bash
cd ~/linux-lab/light
ls
make && ./build/light < samples.txt
```

预期在编译命令后面读到 `99 ON`、`100 OFF` 和 `120 OFF`，每个读数占一行。如果结果不同，先检查输入，再去[第 15 章](15-building-with-make.md)检查构建过程，或在[第 16 章](16-debugging-with-gdb.md)给判断函数设一个断点。
