---
title: 教程
---

<PageHeader title="教程目录" description="按手头的问题查资料。各个分区不需要从头读到尾。" />

会用 C 写单片机程序，第一次接触 Linux？从[第一卷：从单片机开发者到 Linux 开发者](linux-basics/00-course/)开始。只有电脑也能跟着练。已经会用 Linux，想直接试板子，可以从[一段串口记录](start/00_roadmap.md)开始。

下方按专题列出现有文章。想按学习顺序选课，或只看暂时不需要开发板的章节，请看[教材目录与编写进度](../todo/catalog.md)。

## 学习分区

<ChapterNav>
  <ChapterLink num="1" href="start/00_roadmap">快速上手：从单片机到嵌入式 Linux</ChapterLink>
  <ChapterLink num="2" href="linux-basics/">环境与基础：查 Linux 命令和开发工具</ChapterLink>
  <ChapterLink num="3" href="system-basics/">系统基础：从上电到运行自己的 C 程序</ChapterLink>
  <ChapterLink num="4" href="../QUICK_START">系统构建：从源码生成启动镜像</ChapterLink>
  <ChapterLink num="5" href="driver/">驱动与实战：从字符设备到板级外设和应用</ChapterLink>
  <ChapterLink num="6" href="emu/">模拟与调试：没有板子怎么跑，跑不通怎么查</ChapterLink>
  <ChapterLink num="7" href="flash/">烧录与进阶：把镜像写进卡或 eMMC</ChapterLink>
  <ChapterLink num="8" href="commands/">速查与参考：查命令、脚本、参数，不按顺序读</ChapterLink>
</ChapterNav>

## 怎么选

| 你的状态 | 直接去 |
| --- | --- |
| 会写 C，还没用过 Linux 终端 | [准备 Ubuntu 环境](linux-basics/00-course/02-ubuntu-setup.md)和[第一次打开终端](linux-basics/00-course/03-terminal-basics.md) |
| 已经能登录，想编一个给板子运行的程序 | [安装交叉编译工具链](start/01_start_from_toolchain.md) |
| 会写单片机程序，想弄清楚谁调用了我的 main | [嵌入式 Linux 系统基础](system-basics/) |
| 想从源码做出一个能开机的镜像 | [快速开始](../QUICK_START.md) |
| 已经能开机,想写驱动 | [驱动与实战](driver/) |
| 板子还没到 / 卡住查不出来 | [模拟与调试](emu/) |
| 要烧到板子上 / 想改构建流程 | [烧录与进阶](flash/) |

## 分区详情

### 快速上手

第一次实验只需要分清谁在接收命令。记录内核版本和处理器架构，后面换内核、编程序时用来核对。

<ChapterNav variant="sub">
  <ChapterLink href="start/00_roadmap">手边还没有板子，先读示例日志</ChapterLink>
  <ChapterLink href="start/03_hardware_quick_reference">拿到开发板，找调试串口</ChapterLink>
  <ChapterLink href="start/05_first_boot_check">接好串口，检查启动输出</ChapterLink>
  <ChapterLink href="emu/05_toolchain">准备好了内核、设备树和根文件系统，试用 QEMU 交互登录</ChapterLink>
  <ChapterLink href="start/01_start_from_toolchain">知道了目标架构，给 ARM 编译程序</ChapterLink>
</ChapterNav>

### 环境与基础

需要找文件、查权限或传程序时再翻对应的章节。能完成眼前的操作就可以回到原来的实验。

<ChapterNav variant="sub">
  <ChapterLink href="linux-basics/00-course/">第一卷：从单片机开发者到 Linux 开发者</ChapterLink>
  <ChapterLink href="linux-basics/">Linux 基础：按任务查命令</ChapterLink>
  <ChapterLink href="start/06_docker_basics">Docker 教程 —— ARM GNU Toolchain 15.2 一条命令起环境</ChapterLink>
  <ChapterLink href="workflow/">开发环境配置 —— WSL2 / Remote-SSH / 串口 / clangd / 传文件</ChapterLink>
</ChapterNav>

### 系统基础

原来改完一行 C 就重新下载固件，现在该换哪一个文件？从[一份单片机工程](system-basics/01-system/01-firmware.md)开始，沿着上电次序读 ARM 启动规范。进入[系统基础课](system-basics/)后，可以在电脑上用 QEMU 模拟一块通用 ARM 板，让自己的程序成为 Linux 启动的第一个用户进程。

### 系统构建

直接构建本仓系统请看[快速开始](../QUICK_START.md)。想弄清各部分如何配合，可以从下面对应的卷进入。手工组装根文件系统用于解释原理，当前构建用 Buildroot。

<ChapterNav variant="sub">
  <ChapterLink href="start/">01 入门准备 —— 路线图、工具链、硬件速查、首启检查</ChapterLink>
  <ChapterLink href="uboot/">02 U-Boot 移植 —— 先把屏幕点亮、把网络拉起来</ChapterLink>
  <ChapterLink href="kernel/">03 内核移植 —— 主线单轨，取源码、写设备树、自定义配置</ChapterLink>
  <ChapterLink href="rootfs/">04 根文件系统原理：目录和启动过程，手工组装供选读</ChapterLink>
  <ChapterLink href="buildroot/">05 Buildroot 构建 —— br2-external 树与自定义包的工程化方案</ChapterLink>
  <ChapterLink href="build/04_full_system_build">06 完整系统构建 —— 把前面所有产物装配成一次完整启动</ChapterLink>
</ChapterNav>

### 驱动与实战

光照计可以先在电脑上用模拟数据运行。要接入板载传感器，再检查[光照传感器驱动](driver/08_i2c_ap3216c_driver/06_build_and_test.md)能否读到完整样本。编译驱动模块时要用与目标系统内核匹配的构建目录。

<ChapterNav variant="sub">
  <ChapterLink href="driver/">驱动开发 —— 基础段 / 子系统段 / 板级外设段十四组章节</ChapterLink>
  <ChapterLink href="project/light-meter/">光照计：从电脑上的模拟数据到板载传感器</ChapterLink>
</ChapterNav>

### 模拟与调试

QEMU 模拟器可以直接启动 Linux 内核。它跳过了 U-Boot，不能用直启结果证明开发板能从 SD 卡或 eMMC 启动。

<ChapterNav variant="sub">
  <ChapterLink href="emu/">QEMU 板级模拟 —— 同一份设备树、同一个 mainline 内核、同一套 rootfs</ChapterLink>
  <ChapterLink href="debug/">调试与排错 —— gdbserver / strace / core dump / 串口日志读法</ChapterLink>
</ChapterNav>

| 症状 | 去哪 |
| --- | --- |
| 板子还没到，想先动手 | [读一段串口记录](start/00_roadmap.md)，已有构建产物可试 [QEMU 交互启动](emu/05_toolchain.md) |
| 内核启动卡在某个阶段 | [启动调试](kernel/17_kernel_boot_debug) |
| 驱动 `insmod` 后无反应 | [gdbserver 远程调试](debug/01_gdbserver_remote_debug) |
| 进程莫名退出 / 段错误 | [strace 与 core dump](debug/02_strace_log_coredump) |
| 串口一堆乱码或刷屏 | [串口日志读法](debug/03_serial_log_reading) |

### 烧录与进阶

把产物变成能开机的卡或 eMMC，再把手工流程变成可信的构建工程。

<ChapterNav variant="sub">
  <ChapterLink href="flash/">镜像与烧录 —— 介质、分区、启动偏移、整包镜像、SD 与 UUU 烧录</ChapterLink>
  <ChapterLink href="build/">构建进阶 —— 产出目录、patch 工作流、rootfs overlay</ChapterLink>
</ChapterNav>

### 速查与参考

不按教程顺序读的那一类，用浏览器搜索（Ctrl K）直接搜命令名或函数名，命中率比翻侧栏高。

<ChapterNav variant="sub">
  <ChapterLink href="commands/">命令速查 —— 构建 / 检查 / 存储 / 烧录四组,每条配真实输出</ChapterLink>
  <ChapterLink href="third_party/">第三方支持 —— 芯片手册与设备树规范</ChapterLink>
  <ChapterLink href="../engineering/scripts/">脚本手册 —— 每个构建脚本的逐篇说明</ChapterLink>
  <ChapterLink href="../reference/">参考手册 —— 配置项、参数与接口索引</ChapterLink>
</ChapterNav>

## 其他

<ChapterNav variant="sub">
  <ChapterLink href="contrib/">来稿 —— 社区贡献的环境与工具稿</ChapterLink>
  <ChapterLink href="../community/notes/">技术笔记 —— 排查记录与临时结论</ChapterLink>
  <ChapterLink href="../community/qa/">问答</ChapterLink>
  <ChapterLink href="../community/team/">贡献者</ChapterLink>
</ChapterNav>
