---
title: imx-forge 教程目录与编写进度
outline: [2, 3]
---

# imx-forge 教程目录与编写进度

会用 C 写单片机程序，第一次接触 Linux，可以从[一份串口记录](../tutorial/start/00_roadmap.md)开始。先让自己的程序跑起来，再把键盘输入换成光照传感器，让板载 LED 根据读数亮灭。最后换一张新卡，看看程序能不能自己启动。

[按条件浏览目录](catalog.md) · [教学规划](curriculum.md) · [待办总表](todo.md#首批教学待办) · [现有教程](../tutorial/)

| 篇 | 从这里接着做 | 做完留下什么 |
|---|---|---|
| 一 | [看懂串口并登录](#看懂串口并登录) | 记有内核版本和处理器架构的启动记录 |
| 二 | [运行第一个 C 程序](#运行第一个-c-程序) | 同一次启动中替换程序前后的输出 |
| 三 | [嵌入式 Linux 系统基础](#嵌入式-linux-系统基础) | 在通用虚拟板上修改一个条件，解释日志为什么改变 |
| 四 | [沿着日志看系统启动](#沿着日志看系统启动) | 能标出引导程序、内核和用户进程的日志 |
| 五 | [从源码复建基础系统](#从源码复建基础系统) | 同版 SD 卡镜像和模拟器直启文件 |
| 六 | [让应用处理真实输入](#让应用处理真实输入) | 可回放的光照样本和启动诊断工具 |
| 七 | [写驱动做一盏小夜灯](#写驱动做一盏小夜灯) | 读数、亮灭决定与实际灯态的对照记录 |
| 八 | [把项目装进镜像](#把项目装进镜像) | 可复建的项目镜像与结课复验记录 |
| 九 | [外设与图形项目选读](#外设与图形项目选读) | 按已有器材选一项实验，保留设备配置和测试结果 |
| 附录 | [随用随查](#随用随查) | 查完回到刚才的操作，不计入编写进度 |

**怎么读**：只做应用可以从第二篇接[处理真实输入](#让应用处理真实输入)。想写驱动，可以从系统基础读到复建系统，补完文件读写后接[小夜灯驱动](#写驱动做一盏小夜灯)。没有板子可以跟「共读」「电脑」章节，有配套文件后再做「QEMU」和「目标系统」章节。后者可用开发板或模拟器，真实接线和外设反应单独验证。

**怎么更新**：本页是小节编写进度的唯一来源。每行写一个小节，写好后把 `- [ ]` 改为 `- [x]` 并在该行链接正文。仅有相关材料、还需改写或补步骤的保留空框。网站重新构建时按勾选数统计，不依靠手填百分比。每章的「动手检查」是读者要做的事，实验复验与整项验收留在链接的待办页，写完不代表已测。

## 看懂串口并登录

[编写待办：第一次登录](001-first-session.md)

### 共读 · 还没写 main，谁在往串口打印？

- [x] [从单片机复位后运行的程序，看到 Linux 怎样启动一个应用](../tutorial/start/00_roadmap.md)
- [x] [辨认引导提示符、登录提示和命令行，判断这时能输入什么](../tutorial/start/00_roadmap.md#轮到您试一次)
- [x] [用 uname 记下内核版本和处理器架构，说明命令在哪台机器执行](../tutorial/start/00_roadmap.md#轮到您试一次)

动手检查：在带有外设报错的记录里圈出 `login:`，再找一条命令及其输出。哪一行能证明已经登录？

**进展**：第一课用的是旧版模拟器记录。后面要用到的是判断方法，不要求版本号和示例相同。

### 开发板 · 保留出厂系统，第一次接上调试串口

**器材**：正点原子阿尔法 i.MX6ULL 开发板、配套电源、数据线和电脑。先核对底板版本与调试口。

- [ ] 对着底板照片辨认供电口、调试串口和启动选择开关
- [ ] 在所用的操作系统里找到串口，设置通信参数并开启日志保存
- [ ] 区分出厂系统和课程镜像的登录方法，记录当前启动介质

动手检查：保存从通电到登录后执行命令的连续记录。介质不明时写下还缺哪条信息，不凭提示符猜。

**进展**：[接口表](../tutorial/start/03_hardware_quick_reference.md)、[串口工具](../tutorial/start/04_serial_tools_minicom.md)和[首启检查](../tutorial/start/05_first_boot_check.md)已有材料，需要按同一块板核对接线与输出。

### 电脑 · 板子还没到，用两份日志练习判断

- [ ] 打开正常启动和中途停止的记录，找到最后一个相同的阶段
- [ ] 把内核报错、登录程序的提示和用户输入分别标出来
- [ ] 从记录中提取下一篇要用的处理器架构，标注这是示例数据

动手检查：用日志里的两处原文解释哪次启动可以继续登录，哪次需要先排查系统。

**进展**：可对照 [Linux 7.1 的失败记录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/document/tutorial/emu/assets/qemu3.log#L155-L163)和[交互登录记录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/document/tutorial/emu/assets/session-login.log#L217-L240)。

### QEMU · 拿到同版试跑文件后登录模拟系统

- [ ] 核对模拟器版本和试跑包校验值，找齐内核、设备树与根文件系统镜像
- [ ] 指定这批文件，直接启动内核，解释为什么不等 U-Boot 提示符
- [ ] 登录后检查架构和启动参数，正常关机后再启动一次

动手检查：在空目录复做，交出启动命令及登录后执行 `uname -m` 的回显。

**进展**：[交互启动](../tutorial/emu/05_toolchain.md)已有示例。[配套试跑包](002-rebuild-system.md)尚待整理，自动检查到登录提示不能替代交互记录。

## 运行第一个 C 程序

[编写待办：编译、传输与替换程序](001-first-session.md)

### 电脑 · 在开发电脑上找到源码和编译结果

- [ ] 用原生 Linux 或 Windows 下的 WSL2 打开终端，用 pwd 确认当前位置
- [ ] 新建工作目录，保存一份 C 源码，换到别处再找到它
- [ ] 选用容器时，核对容器内外同一份文件的路径和写权限

动手检查：在编译环境里改一行文字，回到编辑器确认改动仍在。能做到就继续，不必通读 Linux 基础卷。

**进展**：按需取用 [WSL2](../tutorial/linux-basics/01-environment/ch01-wsl2.md)、[目录操作](../tutorial/linux-basics/02-commandline/ch07-navigate.md)和 [Docker 开发指南](../tutorial/start/07_imx_forge_docker_guide.md)。

### 电脑 · 一份 hello，为什么要编译两次？

- [ ] 用开发电脑的编译器生成本地版本，运行后留下输出
- [x] [安装 ARM 交叉编译器，生成给 i.MX6ULL 运行的 hello](../tutorial/start/01_start_from_toolchain.md)
- [x] [将 file hello 的结果与上次记下的 armv7l 对照](../tutorial/start/01_start_from_toolchain.md#验证)
- [ ] 给两份程序分别命名，查出各自需要的动态加载器

动手检查：拿到两个可执行文件，不看文件名也能指出哪一个适合目标系统，并说明还缺哪项运行验证。

**进展**：现有工具链课验证到文件架构。编译成功和运行成功分开记录。

### 目标系统 · 程序送到了，为什么还不能运行？

- [ ] 分别给出开发板和模拟系统可用的传输方法，标明在哪一端输入命令
- [ ] 确认目标文件路径和执行权限，辨认权限不足、架构不符和缺少加载器
- [ ] 运行原版后只改一行输出，重新编译并替换应用

动手检查：同一次登录中先看到 `hello from arm`，再看到 `hello again`。解释为什么不用重新写卡。

**进展**：[文件传输](../tutorial/workflow/06_host_board_transfer.md)有多种做法，入门实验还要分别选定并复做一条。

### 电脑 · 小夜灯的第一版只接键盘

- [ ] 把「低于阈值就亮」写成一个 C 函数，输入数字，打印亮灭决定
- [ ] 用 99、100 和 120 测试阈值 100，明确刚好相等时怎么办
- [ ] 保留判断函数和测试输入，在后面的文件回放和硬件实验中复用

动手检查：解释输入 120 时为什么输出「灭」。结课时还用这个数，届时只改配置。

**进展**：[无屏小夜灯](003-nightlight.md)是拟写项目，测试输入是为了检查代码，不能当作实测照度。

## 嵌入式 Linux 系统基础

[系统基础课入口](../tutorial/system-basics/) · [教学待办](todo.md#首批教学待办)。在 QEMU 通用 ARM 虚拟板上理解系统的组成，再回到 i.MX6ULL 对照板级实验。

### 共读 · 认识嵌入式 Linux 系统

- [x] [从一个单片机工程说起](../tutorial/system-basics/01-system/01-firmware.md)
- [x] [一块运行 Linux 的板子有什么不同](../tutorial/system-basics/01-system/02-hardware.md)
- [x] [谁在 CPU 复位后运行](../tutorial/system-basics/01-system/03-reset.md)
- [x] [认识 Linux 系统的组成](../tutorial/system-basics/01-system/04-components.md)
- [x] [这些东西存在哪里](../tutorial/system-basics/01-system/05-storage.md)

动手检查：读一份镜像头，区分文件偏移和内存地址。给一份整卡镜像和一个文件系统，指出根设备名的差别。

**进展**：概念和日志可直接读。亲手导出设备树需安装 QEMU，检查分区只用电脑上的普通文件。

### QEMU · 认识系统：启动自己的第一个进程

- [x] [第一次用 QEMU 启动 Linux](../tutorial/system-basics/01-system/06-first-boot.md)
- [x] [阅读自己的第一份启动日志](../tutorial/system-basics/01-system/07-boot-log.md)

动手检查：只改阈值，输入 120 验证程序包已经更新。故意写错启动路径，再从串口找出最早出现的错误。

**进展**：用 ARM32 `virt` 和内存文件包直启。这里不运行 U-Boot，也没有登录程序。

### QEMU · U-Boot 基础

- [x] [为什么需要 Bootloader](../tutorial/system-basics/02-uboot/01-bootloader.md)
- [x] [U-Boot 也是一个程序](../tutorial/system-basics/02-uboot/02-program.md)
- [x] [从复位到 U-Boot](../tutorial/system-basics/02-uboot/03-boot-media.md)
- [x] [认识 U-Boot 命令行](../tutorial/system-basics/02-uboot/04-console.md)
- [x] [从存储介质读取文件](../tutorial/system-basics/02-uboot/05-load.md)
- [x] [U-Boot 环境变量](../tutorial/system-basics/02-uboot/06-environment.md)
- [x] [内核镜像到底是什么](../tutorial/system-basics/02-uboot/07-images.md)
- [x] [U-Boot 怎样启动 Linux](../tutorial/system-basics/02-uboot/08-bootz.md)
- [x] [U-Boot 和 Linux 如何交接](../tutorial/system-basics/02-uboot/09-handoff.md)
- [x] [手动引导一次 Linux](../tutorial/system-basics/02-uboot/10-manual-boot.md)

动手检查：在引导提示符下找出内核和设备树的地址，解释启动参数怎样交给内核。

**进展**：与[板级 U-Boot 移植](../tutorial/uboot/)分开，使用通用虚拟板练习。

### 电脑 · Linux 内核基础：程序与内存

- [x] [Linux 内核究竟是什么](../tutorial/system-basics/03-kernel/01-kernel.md)
- [x] [为什么需要区分内核空间和用户空间](../tutorial/system-basics/03-kernel/02-privilege.md)
- [x] [从一个 C 程序认识系统调用](../tutorial/system-basics/03-kernel/03-syscall.md)
- [x] [程序是怎样运行起来的](../tutorial/system-basics/03-kernel/04-process.md)
- [x] [为什么多个程序能同时运行](../tutorial/system-basics/03-kernel/05-scheduling.md)
- [x] [程序看到的地址是真的吗](../tutorial/system-basics/03-kernel/06-address.md)
- [x] [Linux 怎样管理内存](../tutorial/system-basics/03-kernel/07-memory.md)

动手检查：对照程序打印的地址、进程号和运行记录，验证两个进程如何分别使用自己的变量。

**进展**：把内核管理资源的行为与单片机程序对照，板级配置见[内核移植](../tutorial/kernel/)。

### QEMU · Linux 内核基础：设备和内核启动

- [x] [Linux 怎样处理硬件中断](../tutorial/system-basics/03-kernel/08-interrupts.md)
- [x] [Linux 为什么把设备表示成文件](../tutorial/system-basics/03-kernel/09-device-files.md)
- [x] [内核如何认识板子上的硬件](../tutorial/system-basics/03-kernel/10-devicetree.md)
- [x] [内核模块是什么](../tutorial/system-basics/03-kernel/11-modules.md)
- [x] [Linux 内核怎样启动](../tutorial/system-basics/03-kernel/12-startup.md)
- [x] [从哪里观察正在运行的内核](../tutorial/system-basics/03-kernel/13-observe.md)

动手检查：对照 PL011 节点与串口记录，区分硬件中断号、Linux 逻辑中断号和字符设备号。

**进展**：模块练习止于交叉编译和读取模块信息，不需要加载到开发电脑或板子。

### 电脑 · 根文件系统基础：从目录看挂载

- [x] [什么是根文件系统](../tutorial/system-basics/04-rootfs/01-root.md)
- [x] [Linux 的目录是怎样组织的](../tutorial/system-basics/04-rootfs/02-directories.md)
- [x] [文件系统和存储设备](../tutorial/system-basics/04-rootfs/03-mount.md)

动手检查：给镜像里的一份文件换内容，分清当前挂载的文件系统与镜像内部的目录。

**进展**：离线查看 ext4 和查询当前挂载都不要求插卡。

### QEMU · 根文件系统基础：从根设备到用户程序

- [x] [Linux 怎样找到根文件系统](../tutorial/system-basics/04-rootfs/04-root-device.md)
- [x] [为什么需要 init](../tutorial/system-basics/04-rootfs/05-init.md)
- [x] [Shell 从哪里来](../tutorial/system-basics/04-rootfs/06-shell.md)
- [x] [BusyBox 为什么这么小](../tutorial/system-basics/04-rootfs/07-busybox.md)
- [x] [一个 C 程序运行需要什么](../tutorial/system-basics/04-rootfs/08-runtime.md)
- [x] [`/proc`、`/sys`、`/dev` 为什么特殊](../tutorial/system-basics/04-rootfs/09-virtual-fs.md)
- [x] [initramfs 是什么](../tutorial/system-basics/04-rootfs/10-initramfs.md)
- [x] [从零制作一个最小根文件系统](../tutorial/system-basics/04-rootfs/11-minimal.md)
- [x] [从最小系统走向 Buildroot](../tutorial/system-basics/04-rootfs/12-buildroot.md)

动手检查：用同一内核分别从内存和虚拟磁盘启动，找到两次启动的第一个进程和根目录来源。

**进展**：手工准备的系统只用于理解原理，板级项目沿用 [Buildroot](../tutorial/buildroot/)。

### QEMU · 把整个系统串起来

- [x] [保留根文件系统，只换内核](../tutorial/system-basics/05-labs/01-swap-kernel.md)
- [x] [保留内核，只换根文件系统](../tutorial/system-basics/05-labs/02-swap-root.md)
- [x] [让根设备指向一个不存在的分区](../tutorial/system-basics/05-labs/03-wrong-root.md)
- [x] [文件明明存在，缺的是谁](../tutorial/system-basics/05-labs/04-loader.md)
- [x] [让 init 在开机时启动应用](../tutorial/system-basics/05-labs/05-service.md)
- [x] [从 U-Boot 启动自己做的根文件系统](../tutorial/system-basics/05-labs/06-boot.md)

动手检查：给另一位读者保留正常和失败记录各一份，请他只改出错的条件恢复启动。

**进展**：综合实验只计通用虚拟板结果，实际启动介质和外设留给后面的板级实验。

## 沿着日志看系统启动

[编写待办：基础系统与启动记录](002-rebuild-system.md)

### 共读 · 从第一行输出找到 Linux 接手的位置

- [ ] 从复位到 U-Boot，分清芯片内置程序和可替换的引导程序
- [ ] 对照板端和模拟器日志，解释 `Starting kernel` 后还需找哪一行
- [x] [从内核版本、根目录挂载和 init 的记录定位启动阶段](../tutorial/debug/03_serial_log_reading.md)

动手检查：遮住日志的最后一屏，仅凭已有输出写下已确认的阶段和还无法判断的部分。

**进展**：可从 [U-Boot 概览](../tutorial/uboot/01_what_is_uboot.md)开始。想追源码再进[启动过程详解](../tutorial/uboot/boot-chain/)。

### 开发板 · 板子停在引导提示符，下一条命令是什么？

- [ ] 检查倒计时、启动命令和内核参数，区分默认设置与保存的环境
- [ ] 查看 SD 卡分区，找到内核与二进制设备树，核对实际加载地址
- [ ] 通过 bootz 启动 Linux，登录后把命令行参数与引导记录对照

动手检查：不永久改写引导环境，复做一次手动引导。指出哪项参数决定串口，哪项决定根设备。

**进展**：[环境变量](../tutorial/uboot/11_env_bootcmd.md)和[启动 Linux](../tutorial/uboot/12_boot_linux.md)有讲解，加载变量与介质编号按实测环境核对。

### 共读 · 为什么模拟器的根设备名少了 p2？

- [ ] 用镜像布局区分整张卡、分区和分区里的文件系统
- [ ] 对照 SD 卡、eMMC、QEMU 的启动参数和分区记录
- [ ] 比较直接挂载最终根目录和由早期用户程序接手的启动方式，辨认 initrd 与 initramfs

动手检查：给出一份启动参数和分区清单，指出内核会找哪个设备。如果找不到，说明应改镜像还是参数。

**进展**：结合[镜像布局](../tutorial/flash/06_image_layout_design.md)和[模拟器根文件系统镜像](../tutorial/emu/03_rootfs_image.md)编排。早期用户空间对照实验仍需记录。

### 目标系统 · 内核起来以后，谁在串口上等登录？

- [ ] 从进程号 1 找到 init，沿启动配置找到串口登录服务
- [ ] 在根目录中找到程序、配置和共享库，对照一次服务启动记录
- [ ] 区分根目录没挂上、init 无法执行、服务启动失败三种现象

动手检查：保存 `/proc/1/exe` 指向的程序和一项服务的启动依据，留给诊断工具使用。

**进展**：沿用 [init 与启动配置](../tutorial/buildroot/08_init_system.md)。[手工组装根文件系统](../tutorial/rootfs/)只解释原理。

## 从源码复建基础系统

[编写待办：从干净目录复建](002-rebuild-system.md)

### 电脑 · 先让两个人拿到同一套源码

- [ ] 记录主仓、子模块、工具链和构建配置，区分源码版本和容器版本
- [ ] 认识分步构建与完整构建的输出目录，核对脚本实际读取哪一个
- [ ] 生成产物清单和校验值，说明缺依赖或中断后从哪里恢复

动手检查：换到没有旧构建结果的目录，按清单找齐本次产物。

**进展**：[快速开始](../QUICK_START.md)仍有旧版命令，逐条对照[完整构建脚本说明](../engineering/scripts/release-all.sh.md)后再写示例。

### 电脑 · 从参考板配置找到阿尔法板的改动

- [ ] 对照上游 U-Boot 与仓库板级修改，识别配置、设备树和启动环境
- [ ] 构建引导镜像，检查镜像头与预期加载位置
- [ ] 将 NXP 历史版本留作迁移对照，标注哪些命令只适用于旧版

动手检查：把这次生成的引导文件对应到源码版本和板级配置。实际从卡启动留到后面单独验证。

**进展**：现有[板级移植](../tutorial/uboot/07_board_porting.md)和[引导镜像头](../tutorial/uboot/09_ddr_imxheader.md)可供选读。

### 目标系统 · 新内核真的运行了吗？

- [ ] 给配置模板里的内核版本加后缀，确认重新生成的配置保留改动
- [ ] 只替换内核，比较首次登录和这一次的版本输出
- [ ] 恢复内核后只替换设备树，核对 model 与运行中的硬件描述

动手检查：交出原版、只换内核、只换设备树三轮记录，指出每轮哪一项应该保持不变。

**进展**：结合[内核配置](../tutorial/kernel/06_defconfig_customize.md)和[设备树编译](../tutorial/kernel/08_dts_build_boot.md)。主课沿用仓库目录，不在中途改用另一棵源码树。

### 电脑 · 用 Buildroot 做出第一份根文件系统

- [ ] 找到板级配置和扩展目录，确认哪些文件由本仓提供
- [ ] 分清 BusyBox 提供的命令与 Buildroot 负责安装的程序和库
- [ ] 把键盘版小夜灯加入一次本地构建，检查目标目录和最终镜像是否都含有它

动手检查：移除手动传入的文件，从构建结果中找到程序和它需要的库。正式软件包放到交付篇再做。

**进展**：已有[首次构建](../tutorial/buildroot/02_first_build.md)与[目录定制](../tutorial/buildroot/06_rootfs_customization.md)，小夜灯尚需样例源码。

### 开发板 · 从一张备用 SD 卡启动自己的系统

**器材**：已确认可覆盖的备用卡和读卡器，保留能恢复的原系统。

- [ ] 选用 SD 卡构建选项，辨认引导文件和两个分区的用途
- [ ] 核对目标设备与校验值，写入后从串口确认实际引导介质
- [ ] 断电后重新启动，不传文件直接运行键盘版程序

动手检查：提交从通电到应用输出的记录，写明是否手动执行了引导命令。

**进展**：有 [SD 卡实验](../tutorial/flash/09_sd_card_flashing.md)。旧镜像的记录不能替代本次复建。

### QEMU · 让模拟器从同一批产物启动

- [ ] 从完整构建目录取内核、生成配套设备树和模拟用文件系统镜像
- [ ] 显式传入三个路径，对照交互登录与自动检查的区别
- [ ] 用带版本后缀的内核重试，发现误用旧文件时回查实际路径

动手检查：让两份内核同时存在，证明这一次加载了哪一份。记录模拟器没有验证的引导步骤。

**进展**：[模拟工具说明](../tutorial/emu/05_toolchain.md)与[自动构建示例](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/.github/workflows/ci-full.yml#L351-L360)取文件的方式不同，需补同版复做记录。

## 让应用处理真实输入

[编写待办：小夜灯的判断函数与样本](003-nightlight.md) · [启动诊断工具](004-project-image.md)

### 电脑 · 读数从键盘换成文件

- [ ] 把第二篇的判断函数与输入、输出分开，逐行回放一份带时间标记的样本
- [ ] 让空行、非法字符、超范围数值和输入结束得到不同处理
- [ ] 保留触发亮灭的那一条样本和所用阈值，给测试程序返回明确的退出码

动手检查：同一份样本跑两次，比较每一行的决定。坏数据不能被当成天黑。

**进展**：这组样本供板端和模拟器共用，格式与期望结果随示例一起交付。

### 目标系统 · 把第一次登录的检查写成诊断工具

- [ ] 用 C 读取内核版本、启动参数和第一个用户进程的信息
- [ ] 区分启动参数指定的根设备与正在使用的挂载点
- [ ] 增加可选的服务检查，能报告设备缺失或最后一条样本过旧

动手检查：用第一篇的命令逐项核对报告。没有安装小夜灯时，基础系统检查仍应独立工作。

**进展**：现有[系统检查命令](../tutorial/commands/)可供对照，诊断程序待写。

### 电脑 · 一次 read 没读全，能不能更新显示？

- [x] [在光照计客户端中辨认六字节一帧的数据和短读错误](../tutorial/project/light-meter/09_ap3216c_client.md)
- [ ] 给 C 程序分别送入四字节和六字节样本，保持上一条有效结果
- [ ] 比较普通文件、连续字节流和本仓按次采样的设备，判断何时能接着拼数据

动手检查：解释为什么从设备重新读取的两帧不能随意拼成一帧，给出触发错误的输入。

**进展**：参考稿第 61 章的旧示例和[现有 C 程序](../tutorial/driver/08_i2c_ap3216c_driver/06_build_and_test.md)对返回值的判断不同，以当前驱动接口为准。

### 开发板 · 用串口接收另一块单片机的数据

**器材**：空闲的非控制台串口、匹配电平的通信接口和发送端。没有外接设备可先用文件样本。

- [ ] 用 termios 设置速率和帧格式，不占用当前登录口
- [ ] 模拟一行数据分两次到达、两行一起到达和中途超时
- [ ] 记录断开与重连时丢失的序号，恢复后再送一条有效数据

动手检查：从一份分段输入还原完整记录，分别说明读取超时与设备断开的表现。

**进展**：参考稿第 63 章仅供选题。[调试终端设置](../tutorial/workflow/03_serial_terminal.md)不等于应用收发实验。

## 写驱动做一盏小夜灯

[编写待办：从键盘输入到光控小夜灯](003-nightlight.md)

### 目标系统 · 应用打开设备文件之后，内核做什么？

- [ ] 从正在运行的内核版本找到配套构建目录，编译最小练习模块
- [ ] 用内存保存一个开关状态，实现打开、读写和释放操作
- [ ] 观察加载和卸载前后的设备节点，比较版本不匹配与驱动未接手的日志

动手检查：程序能改写并读回状态。卸载模块后再次打开，确认应用能报告错误。

**进展**：已有[字符设备](../tutorial/driver/00_chardev_base/)与[模块开发](../tutorial/driver/modules/)材料。用模拟器练习时需另备匹配的模块。

### 共读 · 从原理图找出驱动应该接管的引脚

- [ ] 从 LED 的接线查到引脚复用、GPIO 编号和有效电平
- [ ] 沿设备树 compatible 找到匹配表，区分生成设备、匹配成功与初始化成功
- [ ] 对比教学驱动与内核已有的灯和按键驱动，避免两个驱动争用同一引脚

动手检查：从一段节点配置和日志判断该查设备树、驱动匹配，还是用户程序的路径。

**进展**：参考稿第 40 至 58 章可与[设备树](../tutorial/driver/01_device_tree_base/)、[引脚配置](../tutorial/driver/02_pinctrl_gpio/)及[蜂鸣器匹配问题](../community/qa/qa_51.md)对读。

### 开发板 · 先换输出，让板载 LED 响应键盘输入

**器材**：板载用户 LED 和配套驱动，先与电源指示灯区分。

- [x] [向 /dev/AES_LED 写一个字符，解释为什么多写换行会失败](../tutorial/driver/03_platform_led_driver/06_build_and_test.md#测试驱动)
- [ ] 从应用跟到 write 回调，检查引脚的逻辑状态与物理电平
- [ ] 保留键盘输入，只把打印结果换成控制 LED，退出时恢复灯态

动手检查：按第二篇的顺序输入三次，对照屏幕文字和实际灯态。恢复原输出方法再测一遍。

**进展**：[平台 LED 驱动](../tutorial/driver/03_platform_led_driver/)已有单独实验，接入小夜灯还要复做。

### 开发板 · 再换输入，从 AP3216C 读取环境光

**器材**：带 AP3216C 的底板和可控遮光条件，接线与地址以本板为准。

- [ ] 从 I²C 控制器找到地址 0x1e，沿 probe 检查设备初始化和字符设备注册
- [x] [用 C 程序核对红外、环境光、接近值的顺序和读取长度](../tutorial/driver/08_i2c_ap3216c_driver/06_build_and_test.md)
- [ ] 让采样失败和短读返回错误，保留最后一次有效的灯态
- [ ] 只取环境光原始值交给判断函数，记录遮光和移开时的数值与灯态

动手检查：灯不亮时切回键盘输入，再单独读传感器，判定故障出在哪一端。

**进展**：[传感器驱动](../tutorial/driver/08_i2c_ap3216c_driver/)有采样示例。读取长度正确也不能证明总线上的数据有效，需要观察光线变化。

### QEMU · 能读一个模拟寄存器，离控制灯还有多远？

- [ ] 对照模型注入值和总线读取结果，指出自动测试直接读了什么
- [ ] 区分驱动注册、应用拿到完整样本和控制逻辑回放三种检查
- [ ] 复用[文件回放](#让应用处理真实输入)的异常样本，核对退出码和最后一次有效决定

动手检查：分别标出哪一步使用文件、哪一步使用模型、哪一步必须在板端观察，不把回放结果记为实物亮灭。

**进展**：[外设模型](../tutorial/emu/06_peripheral_models.md)与[自动检查脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/qemu_helper/e2e-test.sh#L117-L121)可作起点，设备文件到控灯的测试尚未覆盖。

## 把项目装进镜像

[编写待办：应用选装、自动启动与结课复验](004-project-image.md)

### 电脑 · 从临时复制过渡到 Buildroot 可选包

- [ ] 把小夜灯的独立编译方法接入扩展目录，分别定义选项、依赖和安装规则
- [ ] 将启动诊断工具做成独立软件包，只有组合安装时才检查小夜灯
- [ ] 从干净目录各做一次单选和双选，检查未选的软件有没有残留

动手检查：交出三种配置和对应的文件清单，指出程序、默认配置与启动脚本各由谁安装。

**进展**：[软件包教程](../tutorial/buildroot/07_custom_package.md)已有示例，本仓[扩展目录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/tree/ac5b3bd/rootfs/buildroot)仍需接入项目。

### 目标系统 · 谁替我在开机时启动程序？

- [ ] 从 init 的启动顺序找到应用脚本，明确驱动和设备文件什么时候就绪
- [ ] 从启动日志找出配置来源、样本来源和第一次有效读数
- [ ] 停掉小夜灯，检查诊断工具能否发现服务中断，再恢复服务

动手检查：重新启动后不手动执行应用。区分 Linux 自动启动服务和 U-Boot 自动引导 Linux。

**进展**：可参考[模块自动加载](../tutorial/rootfs/07_module_autoload.md)，实际顺序按当前 Buildroot 镜像复验。

### QEMU · 只改阈值，重建后哪一条结果应该变？

- [ ] 在原版镜像中回放 80、120、150，记录阈值 100 下的三次决定
- [ ] 把源码树里的默认阈值改成 150，重建软件包、根文件系统和镜像
- [ ] 不传文件也不临时覆盖参数，用同一份输入再次测试，换回旧镜像做反例

动手检查：预期只有 120 从灭变亮。若三条都不变，查出本次启动加载了哪个镜像和哪份配置。

**进展**：见[结课测试设计](curriculum.md#从单独运行到随系统启动)。这些数字是测试样本，尚无配套镜像实测结果。

### 开发板 · 把系统交给另一个人

**器材**：阿尔法板、备用 SD 卡、串口和板载光照传感器。

- [ ] 让另一位读者按同版资料从空目录构建，核对产物和实际启动介质
- [ ] 断电后重新启动，从日志找到服务的第一条采样，遮光并移开，核对灯态
- [ ] 记录缺少设备时的表现，交付配置差异、镜像校验值和恢复原版的办法

动手检查：接手的人能说明修改了什么、为何生效，以及哪些外设和存储介质没有测过。

**进展**：与[模拟器验收](004-project-image.md#acceptance)分开留记录，课程 PDF 和系统版本由发布流程另验。

## 外设与图形项目选读

[选题与工程待办](todo.md#三、工程交接) · [查完专题回到原实验](005-reading-paths.md)

### 开发板 · 给小夜灯加一个手动开关

**器材**：板载用户按键和 LED，先核对引脚占用情况。

- [ ] 比较轮询和中断，记录按键抖动与长按重复的区别
- [ ] 用延迟工作消抖，核对一次按下和松开的输入事件
- [ ] 让应用切换自动和手动模式，再恢复原来的光控逻辑

动手检查：短按只改变一次模式，长按和松开不产生意外切换。

**进展**：已有[按键采样](../tutorial/driver/05_gpio_key_driver/)、[消抖](../tutorial/driver/06_debounced_key_driver/)和[输入事件](../tutorial/driver/07_input_subsystem_key/)分篇材料。

### 电脑 · 先用模拟数据调试 Qt 光照计

- [x] [用模拟传感器给界面提供可重复变化的读数](../tutorial/project/light-meter/04_mocked_backend.md)
- [x] [在运行、告警和息屏之间切换，观察图表和阈值](../tutorial/project/light-meter/05_three_state_ui.md)
- [ ] 复用小夜灯的回放样本，对照原始计数和标定后的照度，明确单位

动手检查：换一次输入来源，说明判断逻辑和图形界面各自需要改哪里。

**进展**：[光照计项目](../tutorial/project/light-meter/)需要 Qt 和 C++，不作为主课 C 程序的前置。

### 开发板 · 接上屏幕和触摸，显示真实光照

**器材**：与底板相配的触摸屏和 AP3216C，先核对屏幕型号和触摸芯片地址。

- [ ] 用背光接口调节亮度，追到设备树中的 PWM 控制器
- [ ] 对照 X11、Wayland 与板端实际显示方式，选对 Qt 后端
- [ ] 从触摸事件追到界面坐标，再从六字节读数追到照度曲线

动手检查：触摸按下、移开和松开都有相应事件。改变环境光时，界面显示和独立采样工具的变化方向一致。

**进展**：参考[触摸驱动](../tutorial/driver/11_goodix_touchscreen_driver/)和[部署实验](../tutorial/project/light-meter/10_board_deploy.md)。[板端与模拟器的地址差异](curriculum.md#备课时需要重新核对的地方)仍需分别复核。

### 开发板 · SPI 能识别 ICM-20608，读数也可靠吗？

**器材**：带 ICM-20608 的底板，可重复摆放的平面。

- [ ] 核对片选、总线参数和器件标识，区分识别成功与连续采样
- [ ] 比较静止和翻转时各轴原始值，检查字节顺序、符号和量程
- [ ] 对照内核的 IIO 采样接口，再决定是否继续做水平仪

动手检查：保存两种姿态下可比较的样本，不能只交驱动初始化成功的日志。

**进展**：[SPI 驱动教程](../tutorial/driver/09_spi_icm20608_driver/)已有材料。模拟器的数据传输问题见[待办总表](todo.md)，暂不把水平仪列为结课要求。

### 开发板 · 断网以后，采样时间还准吗？

**器材**：板载实时时钟。测试断电计时时先核对备用电源。

- [ ] 分清开机时长、系统时间和实时时钟读数
- [ ] 关闭网络校时后记录断电前后的差异，再恢复设置
- [ ] 给小夜灯日志加上时间，查出时钟没有初始化时怎样标记样本

动手检查：指出哪一份记录能证明断电期间仍在计时，缺备用电源时只验证本次启动。

**进展**：可从 [SNVS 实时时钟驱动](../tutorial/driver/10_rtc_snvs_driver/)开始。

### 开发板 · 网口亮了，为什么程序还是连不上？

**器材**：网线、开发电脑和能单独测试的网口。

- [ ] 从网口插座找到 Linux 接口名，观察插拔时的链路变化
- [ ] 分别检查物理链路、地址、路由和应用端口
- [ ] 在传输数据时断开再接回，核对程序是否报告中断并恢复

动手检查：结合收发计数和应用日志，判断数据最后到达了哪一端。

**进展**：参考[双网口配置](../tutorial/kernel/11_network_dual_phy.md)，其他底板必须另查原理图和 PHY 型号。

### 开发板 · 声卡出现了，录音和播放是否可用？

**器材**：带 WM8960 的底板、配套音频输入和耳机，开始前调低音量。

- [ ] 沿设备树核对音频接口、时钟和固件加载结果
- [ ] 检查声卡和混音器路径，先播放一段已知音频
- [ ] 独立录一段声音再回放，比较采样参数和文件长度

动手检查：分别记录声卡注册、播放和录音结果。没有输入设备就保留录音未验的说明。

**进展**：已有 [WM8960 驱动分析](../tutorial/driver/12_wm8960_audio_driver/)和[固件加载说明](../tutorial/driver/firmware_apply/)。模拟器中的器件响应不能证明有声音。

## 随用随查

[查阅入口与返回路径](005-reading-paths.md)

### 开发环境和传输

1. [Linux 命令](../tutorial/linux-basics/)：查当前目录、文件权限、进程和网络，回到出错的命令重试。
2. [开发环境配置](../tutorial/workflow/)：查 WSL2、串口、编辑器和文件传输。社区补充见[来稿](../tutorial/contrib/)。
3. [构建目录](../tutorial/build/01_out_directory_structure.md)、[补丁](../tutorial/build/02_patch_workflow_practice.md)与[脚本手册](../engineering/scripts/)：先确认脚本读了哪份源码、写了哪些文件。

### 启动、存储和恢复

1. [串口日志](../tutorial/debug/03_serial_log_reading.md)与[启动排错](../tutorial/kernel/17_kernel_boot_debug.md)：从最后一次成功的输出定位阶段。
2. [镜像检查命令](../tutorial/commands/02_image_inspection_commands.md)与 [eMMC 恢复](../tutorial/flash/10_uuu_ums_emmc_flashing.md)：先核对介质和备份，首次实验不要求覆盖板载存储。
3. [网络加载内核](../tutorial/uboot/13_tftp_netboot.md)和[网络根目录排查](../tutorial/rootfs/05_nfs_wsl_troubleshoot.md)：分清从哪里取内核、从哪里挂根目录。

### 应用和外设排错

1. [远程调试](../tutorial/debug/01_gdbserver_remote_debug.md)和[系统调用跟踪](../tutorial/debug/02_strace_log_coredump.md)：先确定应用在哪次打开或读写时出错。
2. [驱动实验](../tutorial/driver/)、[芯片资料](../tutorial/third_party/)与[模拟器模型](../tutorial/emu/06_peripheral_models.md)：核对板型和器件，再选实物或模型验证。
3. [编写与验收范围](curriculum.md#哪些内容进入主课)：旧资料有出处，新课程是否能跟完要看各专题的复验记录。
