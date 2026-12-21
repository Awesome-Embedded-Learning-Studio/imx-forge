---
title: i.MX6ULL 教学内容规划（草案）
---

# i.MX6ULL 教学内容规划（草案）

[按篇章浏览教材目录](catalog.md) · [更新小节编写进度](imx-forge-教程目录.md) · [专题验收与任务状态](todo.md#首批教学待办)

建议把 imx-forge 的入门课编成一本可以顺着读的实验书。读者从第一份串口记录开始，在电脑上写一个判断天色明暗的 C 程序。以后每换一个系统部件，都用这个程序试一次。到最后，给开发板接上电，Linux 启动后就能根据光照控制板载 LED。

主要读者与学习目标见[项目定位](roadmap.md)。本草案讨论具体的排课方法，小夜灯是拟建项目。按照 [AELS 第二年规划][year]，到 **2027 年 12 月 8 日**，imx-forge 要交付可从源码复建的基础系统和一组能单独练习、也能一起装进镜像的项目。备课依据是本仓提交 `6bddf1a`，任务执行状态只在[仓内待办](todo.md)维护。

## 先给谁写

**主课写给会用 C 做单片机开发、第一次接触 Linux 的读者。** 拿一位平时在 Windows 上用集成开发环境、写过串口收发的读者为例。以前点一次下载，复位就能看到自己的 `main()` 运行。现在面前有一块正点原子阿尔法 i.MX6ULL 开发板，或者板子还没到。我们从他熟悉的操作问起：我写的程序交给谁运行，以后每改一行，都得重新做一张卡吗？

这位读者能看懂 `if` 和函数调用，但我们不假设他会用 Linux 终端，更不假设他能分清开发电脑、编译容器和板端各自的文件系统。首次出现一条命令时，要写清在哪里执行，执行后去哪儿找结果。第一次只读串口，不要求装编译器。等他想改程序了，再教他准备开发环境。

同样是第一次来，其他读者可以从自己已经做成的事接着读：

| 读者现在能做什么 | 从哪里接上 | 哪些可以跳过 |
|---|---|---|
| 会在电脑上编译 Linux 程序，没用过开发板 | 从[辨认串口里的提示符](../tutorial/start/00_roadmap.md)开始。登录后，比较电脑和目标系统的处理器架构。 | 不用重学命令行和编译 C 程序。别跳过确认程序在哪台机器上运行。 |
| 板子能进出厂系统，想换成自己编的系统 | 先记下 `uname -r`、`/proc/cmdline` 和启动介质。从[换掉正在运行的系统](#换掉正在运行的系统)开始，保留原系统作为对照。 | 可跳过接线。到打包实验时，取用前一节提供的小夜灯源码和样本。驱动模块按目标内核重新编译。 |
| 已经构建过本仓系统，只想让光照计显示实测值 | 从[光照计项目](../tutorial/project/light-meter/)进入。先检查 C 测试程序能否读到一帧，缺哪一步就补哪一步。 | 不必顺读引导和所有驱动。能读到完整样本就回到项目的传感器客户端。 |
| 通过搜索进来，只想排查某个错误 | 从最后一条成功的日志找位置。例如已经看到 Linux 输出，却挂不上根目录，就查[内核启动排错](../tutorial/kernel/17_kernel_boot_debug.md)。 | 页面给出复验办法。问题解决就能离开，不要求加入主课。 |

有无开发板只决定某次实验怎么做。比如已经会在电脑上编译 Linux 程序的人也可能没有板子，买了板子的人也可能从没见过 Linux 命令行。读者中途拿到板子，只补硬件首启和略过的实物检查，沿用已有的程序与配置。

## 哪些内容进入主课

备课时先问：如果暂时不讲这段，读者还能做完眼前的实验、检查结果并继续下一步吗？如果能，就把这段保留为选读。比如第一次碰到 `=>`，要解释现在谁在等输入，给出适用这份镜像的引导方法。读者此时不需要先看懂引导程序怎样把自己搬进内存。

| 现有材料 | 主课第一次用到它的地方 | 做到这里就能继续 | 深入时再读 |
|---|---|---|---|
| [Linux 基础](../tutorial/linux-basics/)与开发环境 | 登录后辨认终端，编译前找到源码和工具 | 能在正确的机器和目录运行命令，能找回刚生成的程序 | Shell 脚本、系统管理、编辑器配置 |
| [U-Boot](../tutorial/uboot/) | 板子停在 `=>`，或读者想换内核 | 会核对介质与启动参数，能用现有配置重建引导程序，能看出 Linux 何时接手 | 从官方参考板移植、内存初始化和启动源码 |
| [内核](../tutorial/kernel/)与设备树 | 要证明新内核运行了，或描述板载硬件 | 能改配置、替换内核和设备树，分别验证变化。能给正在运行的内核编模块 | 从头配置一棵独立源码树、调度和内存管理、其他板型的适配 |
| [根文件系统](../tutorial/rootfs/)与 [Buildroot](../tutorial/buildroot/) | 程序手动运行成功，想把它交给另一位读者 | 能解释根目录和第一个进程从哪里来，能打包应用并查启动日志 | 手工搭建 BusyBox 系统、历史构建流程和网络挂载 |
| [驱动](../tutorial/driver/)与[应用](../tutorial/project/) | 要把键盘输入和屏幕文字换成传感器和灯 | 能判断驱动有没有认出设备，能从应用读写设备并排查错误 | 其他总线、音频和图形界面按项目选学 |
| [模拟](../tutorial/emu/)与[调试](../tutorial/debug/) | 没有板子或实验结果与预期不同 | 能说明实际验证了什么，能从最后一条成功记录接着查 | 模拟器选型、外设模型实现和疑难故障复盘 |

## 读者在网站上看到什么

首页主按钮「第一次学嵌入式 Linux」指向[入门第一页](../tutorial/start/00_roadmap.md)。读完串口示例，想弄清系统怎样运行程序，可以进入[嵌入式 Linux 系统基础](../tutorial/system-basics/)。这门课在通用 ARM 虚拟机上做实验，学习怎样把上游文档和启动现象联系起来。会构建的读者可以从[教程分区](../tutorial/)直达板级移植，或查[快速开始](../QUICK_START.md)里的命令。

后续调整侧栏时，建议只展开当前正在做的实验。每一节开头说明上次留下了什么，允许中途加入的人取用同版起始材料。正文中遇到可选的原理解释，就在原处展开。页末只给一个「接着做」，写清下次会用到今天的哪份结果。排错入口留在容易出错的步骤旁边，标明补完后从哪一行继续。

下面记录的是调整入口前的走读结果（`6bddf1a`）。读者想做的事是假设，页面的去向可在该版本复查。

| 读者正在做什么 | 当时接着读会去哪儿 | 建议怎样接续 |
|---|---|---|
| 刚从单片机转来，想看一次 Linux 启动 | [旧学习路线图][old-start]建议先补完[预计 40 至 60 小时的基础课](../tutorial/linux-basics/)。 | 先读一段串口记录。直到要找文件、查权限时，才在操作旁边补相应命令。 |
| 手头没板子，想启动模拟器 | [模拟卷开篇](../tutorial/emu/01_why_emulation.md)先讨论选型，[卷首](../tutorial/emu/)假设已有内核、设备树和根文件系统。 | 把运行所需的文件和启动方法放在同一页，选型与外设模型移到「为什么能这样运行」里。 |
| 已经用 Docker 准备好编译环境 | [开发指南](../tutorial/start/07_imx_forge_docker_guide.md)正文推荐 Buildroot，页脚却按侧栏顺序转到 U-Boot。 | 从小夜灯编译步骤来，就回到编译步骤，检查 ARM 编译器能否工作。指南本身不替所有使用它的课程指定下一课。 |
| 为了做光照计，刚修好传感器 | [驱动测试页](../tutorial/driver/08_i2c_ap3216c_driver/06_build_and_test.md)让读者接着学 SPI。光照计需要的却是刚读到的数据。 | 在[客户端读取处](../tutorial/project/light-meter/09_ap3216c_client.md)给出六字节测试。失败才去驱动页，成功就把第二个数交给显示程序。SPI 保留为另一项总线实验。 |

同一篇驱动文章可能被几门课引用。比如从小夜灯来，读完光照数据要决定 LED 是否点亮。从光照计来，读完要换算照度。具体的下一步由各自的项目页给出。共用文章只说明测试怎样算通过，提供带项目名称的返回链接。这样从搜索结果直接进来也知道怎么选。

## 主课怎样连续读

下面按实验进展安排正文。链接给备课者定位现有材料。写给读者时，把完成这一步必需的操作和解释写在当前页，不能要求他另开几卷教程自己拼出步骤。

### 在自己的系统里运行第一条命令

读完[第一页的串口记录](../tutorial/start/00_roadmap.md)，这里按设备条件分两种做法。两边都回到同一个问题：现在是谁在执行 `uname -r`？

- **开发板。** 有能启动的出厂系统，就用它做第一次观察，不急着写卡。没有系统则用经过验证的配套 SD 卡镜像，核对目标卡，保留原有板载存储。把[硬件接线](../tutorial/start/03_hardware_quick_reference.md)、[串口设置](../tutorial/start/04_serial_tools_minicom.md)和[首启检查](../tutorial/start/05_first_boot_check.md)里第一次登录必需的几步放在一起。若停在 `=>`，现在接收命令的是引导程序 U-Boot，须先按该镜像的说明启动 Linux。
- **没有板。** 配套试跑包应提供带本仓补丁的 QEMU 模拟器获取方式，以及同版内核、硬件描述和根文件系统镜像。用 `mcimx6ul-evk` 机型[交互启动](../tutorial/emu/05_toolchain.md)，明确这条路径跳过了 U-Boot。模拟器为什么选这个机型，留到能登录以后再讲。

**汇合处。** 登录后，在目标系统执行 `uname -r`、`uname -m` 和 `cat /proc/cmdline`。把输出连同启动介质保存为第一次启动记录。下一节要给这台机器编程序，先从 `uname -m` 认出它使用的处理器架构。

试跑包尚未验证时，入口要注明哪些材料能直接拿到。只有示例日志的读者可以先在电脑上做下一节的明暗判断，等有了可运行的系统再回来完成登录。不要让第一次读日志的人为找一个缺失的镜像，在内核卷和模拟器卷之间反复翻找。

### 让目标系统运行自己写的程序

现有[工具链安装教程](../tutorial/start/01_start_from_toolchain.md)用 `hello` 检查目标架构。下一步建议接着用同一个编译器写小夜灯的第一版。程序先不碰硬件，只从键盘读一个数字，小于 100 就打印「亮」，否则打印「灭」。第一次输入 120，记住这次的输出。后面调阈值时还用这个数。

这时再给 Windows 读者补 [WSL2](../tutorial/linux-basics/01-environment/ch01-wsl2.md) 和[目录操作](../tutorial/linux-basics/02-commandline/ch07-navigate.md)。直接使用 Linux 的读者跳过安装。先用电脑上的编译器生成本地程序，再用[交叉工具链](../tutorial/start/01_start_from_toolchain.md)编一份给 ARM 运行的程序。用 `readelf -h` 对比两份文件，和上一节的 `uname -m` 对应起来。

把 ARM 程序送到目标系统，仍然输入 120。能看到同样的结果后，改一处输出文字，只替换程序再试。读者现在就能回答最初那个问题：改应用不必每次重做整张卡。接下来换个要求，另一位同学拿到全新的镜像，也要能运行这个程序。

### 换掉正在运行的系统

沿用第一次启动记录，从正在运行的系统往回查。主课始终在同一份 imx-forge 源码和同一个构建目录里操作。[独立获取内核源码](../tutorial/kernel/03_source_fetch.md)留给想自己移植板卡的读者，不在中途要求所有人重建开发环境。

1. **谁选中了这份内核？** 从 `/proc/cmdline` 回到 [U-Boot 环境变量](../tutorial/uboot/11_env_bootcmd.md)。核对本仓 [SD 卡分区](../tutorial/flash/09_sd_card_flashing.md)，用 `ext4load` 装载内核和设备树，再用 [bootz](../tutorial/uboot/12_boot_linux.md) 启动。按[板级配置](../tutorial/uboot/07_board_porting.md)重建引导程序，有板时换备用卡验证。无板时对照板端记录，不把编译成功算作引导成功。
2. **怎样认出自己编的内核？** 在[配置模板][config]里给 `CONFIG_LOCALVERSION` 加一个后缀，重建并替换内核。用首次登录时的 `uname -r` 作对照。如果版本没变，回查上一节实际加载了哪个文件。
3. **换了硬件描述，内核版本也要变吗？** 设备树告诉内核板上有哪些硬件。改[板级源文件][board]里的 `model`，重新生成二进制设备树（DTB）。只换 DTB，比较 `/proc/device-tree/model` 和 `uname -r`。以后修改外设节点时，也先确认系统读到了新的 DTB。

现在再看 `root=`。为什么[开发板镜像][image]的根设备名带 `p2`，[模拟器直启][qemu]却没有？前者把根文件系统放在第二分区，后者把没有分区表的文件系统镜像当成整张卡。核对 `/proc/partitions` 和 `/proc/mounts` 后，下一节就知道该往哪份文件系统里装程序了。

### 让别人拿到镜像就能运行小夜灯

从刚才的根挂载记录找到 Linux 启动后使用的目录、程序和库，这就是[根文件系统](../tutorial/rootfs/01_rootfs_overview.md)。沿着[第一个用户进程 init](../tutorial/buildroot/08_init_system.md)查到串口登录服务。把「根设备没找到」与「根目录已经挂好，但启动不了用户程序」两段日志放在一起，请读者判断下一步该查哪里。

这里插入一次启动日志对读。旧式 initrd 是装进内存的块设备镜像，initramfs 是解到初始根文件系统的归档。对照内核直接挂载最终根目录的情况，看看归档中的 `/init` 怎样以进程号 1（PID 1）接手，切换根目录后用 `exec` 执行正式的 `init`。进程号仍为 1。读完回到串口登录服务，判断手头系统走了哪条路径。

用 [Buildroot](../tutorial/buildroot/02_first_build.md) 生成根文件系统，把手动传过去的程序做成[可选软件包](../tutorial/buildroot/07_custom_package.md)。从[干净目录重新构建](../engineering/scripts/release-all.sh.md)，开发板选 `--boot-media sd`，QEMU 取同次构建的直启产物。启动后不传文件，直接运行小夜灯，再输入 120。若程序存在却不能执行，就用 `readelf -h` 检查架构，再查权限和动态加载器。

读者已经能把程序交给别人了，可每次判断明暗还得有人敲数字。下一节要让传感器替他输入，让 LED 替屏幕上的文字显示结果。

### 让板载 LED 随光照变化

先保留键盘输入，只换输出。用与当前内核配套的构建目录[编译并加载模块](../tutorial/kernel/14_kernel_modules.md)，从[点灯实验](../tutorial/driver/03_platform_led_driver/06_build_and_test.md)引入[字符设备](../tutorial/driver/00_chardev_base/)，也就是程序能像读写文件那样操作的设备接口。补写 `write` 回调，解释为什么向 `/dev/AES_LED` 写字符 `1` 可以，连换行一起写却报参数无效。输入已知数字，确认灯按原来的判断亮灭。

再换输入。沿 [AP3216C 光照传感器](../tutorial/driver/08_i2c_ap3216c_driver/)找到总线地址 `0x1e`，核对设备树和驱动如何匹配。读到完整的一帧后，把环境光原始值交给原来的判断函数。遮住传感器再移开，同时记录数值和灯态。无板时用样本文件回放，注明哪些驱动和物理现象没有验证。

到这里，随系统启动还差一步：谁来替读者启动程序？回到前面读过的 `init` 启动过程，给应用包加启动脚本，完成下面的结课作业。想增加手动开关，再选读[按键消抖](../tutorial/driver/06_debounced_key_driver/)和[输入事件](../tutorial/driver/07_input_subsystem_key/)。

## 项目怎么单练，怎么一起交付

建议把**无屏小夜灯**做成第一个正式应用包。已有的 [LED 写入接口][led] 和[光照采样程序][sensor-app]可以分别练习。新增应用只需先做一件事：读环境光原始值（ALS），低于阈值就点亮 LED。原始值还没有换算成照度，配置里不用勒克斯作单位。

| 项目 | 可以独立从哪里开始 | 选进镜像后验证什么 |
|---|---|---|
| 无屏小夜灯 `nightlight`（拟新增） | 没有板时从文件逐条读样本，把亮灭决定写到标准输出。有板时换成传感器和 LED 的设备文件。两种输入共用同一个判断函数。 | 系统启动后自动运行。检查加载了哪份配置、第一次采样和亮灭结果。设备未就绪时要给出明确错误，不能把读取失败当作天黑。 |
| 启动诊断工具（拟新增） | 从第一次登录记下的命令出发，写一个输出内核版本、根设备参数和 PID 1 信息的命令行工具。无需外设或 Qt。 | 单独安装时能诊断基础系统。和小夜灯一起安装时，增加对小夜灯进程及最近一次采样记录的检查。停掉服务后应能报出差异。 |
| [光照计 light-meter](../tutorial/project/light-meter/)（已有示例） | 在电脑上用模拟数据调告警，再让 Qt 图形界面读取同一个传感器。对照 X11 和 Wayland 如何提交画面、分发输入，解释板端如何选择显示后端。 | 另选带 Qt 的配置，在开发板验证显示、触摸和告警。先独立运行，不要求两个程序同时读传感器，也不要求安装 X11 或 Wayland。 |

### 从单独运行到随系统启动

现有的[自定义包教程](../tutorial/buildroot/07_custom_package.md)用 `hello` 演示写法，[Buildroot 扩展目录][packages]里的 `Config.in` 和 `external.mk` 还只是占位。项目课要让读者亲自把小夜灯和诊断工具做成两个可选包。先分别构建单选的镜像，再用一份配置同时选中两个包，确认关闭其中一个不会影响另一个独立运行。

小夜灯随包安装默认配置和启动脚本。读者要在登录后查到自动启动的进程，能从日志找到它第一次采样的结果，还要试一次缺少设备文件时怎样报错。无板练习可以让程序从样本文件循环读取，日志中注明数据来源。

**结课作业：让同一次采样产生不同的决定。** 下面是给小夜灯设计的测试数据和预期结果，尚未实测。每次从镜像内的默认配置读取阈值，不能在启动命令里临时覆盖它。

| 输入的 ALS 原始值 | 原版阈值 100 | 新版阈值 150 | 检查什么 |
|---|---|---|---|
| 80 | 亮 | 亮 | 两次都低于阈值 |
| 120 | 灭 | 亮 | 只有这次决定应该变化 |
| 150 | 灭 | 灭 | 等于阈值时不亮 |

读者先用原版镜像跑一次，再改源码树里的默认配置，重建软件包、根文件系统和目标镜像。重启后，用原来的输入再跑一次。提交配置差异、两份镜像的校验值和两次运行记录。如果启动后还得手动复制配置才能看到变化，这次打包就没有完成。

无板时由 QEMU 运行镜像里的程序，检查上述判断和错误返回值。开发板另外验证驱动模块随镜像安装并先于服务就绪，遮住再移开传感器，记录原始值和实际灯态。**Linux 启动后服务自动运行**与**通电后 U-Boot 无人操作便引导 Linux**分开验收，手动引导的实验要写明这一点。

## 参考章节怎么取舍

备课用的 i.MX6U 参考稿共 314 份 Markdown，章号从 1 到 76，缺第 10 章。以下按主题引用，读者不需要下载参考稿。旧版的命令和接口按本仓代码重新验证，图、日志和实验结果用本仓材料。

| 参考稿 | 在本仓怎么讲 |
|---|---|
| 第 1 至 5 章，开发环境、编译和板卡 | 保留交叉编译、文件传输和查原理图的练习。用阿尔法板和本仓支持的开发环境，通用命令按需查 [Linux 基础](../tutorial/linux-basics/)或 EmbedBox。 |
| 第 6 至 29 章，裸机与外设 | 不安排整套裸机前置课。讲中断时回看按键电路，讲采样时查传感器寄存器，讲背光时读波形。 |
| 第 30 至 37 章，引导与内核 | 采用从介质装载内核、配置板卡的实验。第 30 章的 FAT 分区例子改为本仓的 ext4。NXP 版 U-Boot 2016.03 和 Linux 4.1.15 留作[上游迁移对照](../tutorial/kernel/04_bsp_vs_mainline.md)，可试做历史复建，不另发一套系统。 |
| 第 38、39 章，根文件系统与烧录 | 用手工组装 BusyBox 解释目录和启动过程，正式构建由 Buildroot 负责用户空间。先练 SD 卡，板载存储 eMMC 另用 [UUU 与 UMS](../tutorial/flash/10_uuu_ums_emmc_flashing.md) 实验，不沿用旧烧录工具。 |
| 第 40 至 58 章，字符设备到输入事件 | 把设备树和引脚配置放进点灯实验，把中断、并发与阻塞读取放进按键实验。再对比内核已有的 `gpio-leds` 和 `gpio-keys`，不让两套驱动同时占用同一引脚。 |
| 第 59 至 65 章，显示、时钟、总线和音频 | 光照采样进入主课。串口扩展用 `termios` 配置非控制台串口并验证收发。触摸画板接输入事件，其余按项目选读。 |
| 第 66 至 76 章，通信、存储和传感器扩展 | 优先做有线网络故障定位和屏幕背光调节。第 73 章选用 PWM3，本仓[屏幕背光][backlight]接 PWM1，改用系统已有的背光接口。传感器统一接口 IIO、模数转换和寄存器访问放进具体器件实验。 |

第 61 章适合出一道迁移题。旧示例用 `read()` 返回 0 判断成功，本仓[驱动][sensor-driver]返回实际复制的字节数。这里一帧依次是红外、环境光和接近值，各占两个字节。让读者故意只请求四个字节，再请求六个字节，对照 [C 程序][sensor-app]和 [Qt 客户端][sensor-qt]判断哪次可以更新读数。读够六个字节也只说明传输长度符合约定，传感器是否正常还得另验。

引导源码、通用内核机制和设备树语法分别接 bootflint、PenguinLab 和 devtree-journey。rk-forge 是并列入口。CFDesktop 小桌面等新版在板端跑通后单独评估，不影响基础系统与应用交付。

## 建议按什么顺序备课

先试排从「读懂串口里的报错」到「在目标系统运行自己的程序」这一段。请一位只做过单片机的读者从首页开始，不由作者口头指路。请他在第一次登录后停下来，隔天凭自己的记录继续。观察他能否找回上次的环境、选对编译目标，遇到权限错误时能否补完再回到刚才的命令。记下第一次需要问路的地方，优先修那一页。

再请一位已经能做光照计桌面演示的读者，从「设备文件不存在」开始查。看他能否找到驱动检查步骤，随后回到光照计读数。两个试读过程都不需要绕回总目录重新选课，才把相同的组织方式推广到后面的章节。

| 批次 | 先整理哪些材料 | 什么时候可以换掉旧入口 |
|---|---|---|
| 第一次运行自己的程序 | 给试跑包配版本、校验值、登录方式和排查入口。补齐小夜灯的键盘输入版和传输步骤。 | 两条路线的读者各自能登录目标系统，在正确的终端输入 120 并解释输出。 |
| 从源码复建 | 按同一版本重采引导、内核和根文件系统日志。补早期用户空间对照实验，把手工构建旧流程移到选读。 | 读者能分别换掉内核和 DTB，再从干净目录重做整套系统。板端和模拟器各有独立的复做步骤。 |
| 驱动与应用 | 接通 LED 和光照计的 C 接口，补小夜灯回放模式及启动诊断工具。将可选软件包接入 [Buildroot 扩展目录][packages]。 | 两个项目各自能运行，也能一起装进一份镜像。自动检查能发现阈值改了却仍在用旧配置的情况。 |
| 同版发布 | 由另一位读者重做结课作业。按源码版本归档构建配置、镜像校验值、教程与课程 PDF，分别附开发板和 QEMU 记录。 | 读者能按发布材料重现改动前后的差异，未测试的介质和外设明确列出。 |

### 备课时需要重新核对的地方

- [v1.0.0 的开发板记录][stable]覆盖 SD 卡和 eMMC。当前备课用的主分支采用上游 U-Boot v2026.10、主线 Linux 7.2.9 和 Buildroot。[这次自动构建][ci]在 QEMU 中检查到了登录提示符，没有验证交互登录或开发板上的引导和外设。
- [快速开始](../QUICK_START.md)的示例仍显示 U-Boot 2025.04 和 Linux 6.12.3，不能拿来验收新构建。可以在[已有的 QEMU 记录][log]里练习找挂载和启动 `init` 的位置，发布前再采集同版记录。
- [模拟器脚本][qemu]默认从 `out/linux` 取内核，完整构建则放在 `out/release-latest/linux`。试跑包应参照[自动构建的启动方式][ci-command]显式指定同批产物，交互登录时去掉 `--smoke`。
- 现有[外设脚本][e2e]直接读取光照寄存器，还没有覆盖应用经 `/dev/ap3216c` 控灯的过程。要给小夜灯单独加一次输入回放检查。
- 触摸画板适合留到扩展课。[板级设备树][touch-board]写的是 `0x14`，[QEMU 触摸模型][touch-qemu]使用 `0x5d`。授课前分别核对两边实际加载的设备树和触摸事件，不能用旧日志证明当前配置可用。

[year]: https://github.com/Awesome-Embedded-Learning-Studio/Awesome-Embedded/blob/871b101/document/plans/imx-forge.md
[old-start]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/document/tutorial/start/00_roadmap.md#L7-L12
[stable]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/releases/tag/v1.0.0
[ci]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/actions/runs/46277829666
[board]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/device_tree/alpha-board/linux/imx6ull-aes.dts#L10-L13
[config]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/build_helper/build-linux.sh#L235-L250
[led]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/16_tutorial_platform_led/alpha-board/platform_led_13_driver_main.c#L62-L78
[sensor-app]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/application/ap3216c/ap3216c_app.c#L38-L49
[sensor-driver]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/20_tutorial_ap3216c_iic/alpha-board/20_tutorial_ap3216c_iic_driver_main.c#L45-L64
[sensor-qt]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/examples/light-meter/sensor/ap3216c/ap3216c_sensor.cpp#L21-L34
[backlight]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/device_tree/alpha-board/linux/imx6ull-aes.dtsi#L30-L36
[packages]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/tree/6bddf1a/rootfs/buildroot
[image]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/image_builder/build_imx6ull_image.sh#L200-L209
[qemu]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/qemu_helper/run-qemu.sh
[ci-command]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/.github/workflows/ci-full.yml#L351-L360
[e2e]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/qemu_helper/e2e-test.sh#L117-L121
[log]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/document/tutorial/debug/assets/qemu-e2e.log#L220-L248
[touch-board]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/driver/device_tree/alpha-board/linux/imx6ull-aes.dtsi#L214-L232
[touch-qemu]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/patches/qemu/0008-hw-input-audio-GT911-touchscreen-and-WM8960-codec-mo.patch#L129-L137
