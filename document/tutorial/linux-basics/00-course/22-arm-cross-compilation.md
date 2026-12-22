---
title: 第 22 章　为什么电脑编译的程序不能直接给开发板运行？
---

# 第 22 章　为什么电脑编译的程序不能直接给开发板运行？

第 1 章的串口记录里写着 `armv7l`。如果您在自己的 Ubuntu 终端运行 `uname -m`，看到的却是 `x86_64`，那就有了两个不同的编译目标。这一章用同一份光照源码各编一遍，不连接板子也能看出两个文件有什么不同。

## 处理器架构与运行环境

电脑上的 x86_64 和许多开发板上的 ARM 使用不同指令集。普通电脑编译器生成的 x86_64 指令，ARM 处理器不能直接执行。同为 ARM 也要确认位数、指令集版本和处理器支持的功能。

架构一致还不够。应用二进制接口，简称 ABI，规定函数参数如何传递、数据如何布局以及程序与系统如何协作等。例如硬浮点 ABI 使用特定规则传递浮点参数，库与程序必须兼容。Linux 应用还依赖内核接口，动态链接程序通常需要目标系统提供匹配的动态加载器和库。编译成功或文件标有 ARM，都不能单独证明它能在某块板上运行。

## 裸机工具链与 Linux 工具链

单片机裸机程序通常从启动代码开始，链接到固件映像，不依赖 Linux 进程环境。常见前缀 `arm-none-eabi` 面向裸机。`arm-none-linux-gnueabihf` 则面向 32 位 ARM Linux 用户程序，包含适用的编译器、链接器和目标库。不要因为名字都有 `arm` 就互换使用。

工具名称里的目标三元组描述编译目标，实际字段数量可能多于三个。在 `arm-none-linux-gnueabihf` 中，`arm` 指 ARM 目标，`none` 表示未指定厂商，`linux` 表示目标系统，`gnueabihf` 表示 GNU 环境和硬浮点 ABI。它不包含开发电脑的架构，所以下载时还要另选能在 x86_64 Linux 上运行的工具链包。

本章所用包面向 ARMv7-A 和硬浮点 Linux 环境。您的板子还要支持工具链生成的具体指令和浮点特性，目标根文件系统也要与工具链兼容。如果板子使用其他架构或 ABI，请改用匹配板子的工具链和系统库。

## 获取并校验工具链

以下安装在家目录，不需要管理员权限。已按[仓库工具链安装指南](../../start/01_start_from_toolchain.md)安装到 `/opt/arm-gnu-toolchain` 的读者，可以跳过下载和解压，把本节最后的 `PATH` 改成该目录的 `bin`。下载前确认 `uname -m` 显示 `x86_64`。WSL2 用户也在 Linux 终端执行以下命令。

从 Arm 官方地址下载 15.2.Rel1 的 x86_64 到 ARM Linux 包：

```bash
mkdir -p "$HOME/toolchains"
cd "$HOME/toolchains"
archive=arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf.tar.xz
url=https://developer.arm.com/-/media/Files/downloads/gnu/15.2.rel1/binrel
wget -c "$url/$archive"
```

解压前，把下载的文件和 [Arm 发布的 SHA-256 校验值](https://developer.arm.com/-/media/Files/downloads/gnu/15.2.rel1/binrel/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf.tar.xz.sha256asc)比一比。下面的值只适用于上面这个文件名和版本：

```bash
printf '%s  %s\n' \
  3c65d820a6b8f677f8f6fbfc749fe00a4f16dde12341436c9df5b7092a47c0fb \
  "$archive" | sha256sum -c -
```

确认输出以 `OK` 结束，再执行解压。若下载中断，重试 `wget -c "$url/$archive"`。若校验失败，不要解压或运行，重新从官方来源下载并核对文件名与校验值。哈希比对能发现内容变化，校验值的可信来源同样重要。如果需要验证发布者身份，还应按 Arm 官方说明核验签名及其密钥指纹。

```bash
tar -xf "$archive"
export PATH="$HOME/toolchains/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf/bin:$PATH"
command -v arm-none-linux-gnueabihf-gcc
arm-none-linux-gnueabihf-gcc --version
arm-none-linux-gnueabihf-gcc -dumpmachine
```

预期最后一条输出 `arm-none-linux-gnueabihf`，版本信息包含 15.2.Rel1。`export` 只影响当前终端及其子进程，打开新终端后需重新执行。若找不到命令，检查解压目录和 `PATH` 中的 `bin`。解压前请确认目标目录不存在同名的重要文件，避免覆盖。

## sysroot 是什么

交叉编译器需要目标系统使用的头文件和库，不能随意使用电脑上的 x86_64 库。sysroot 是编译器查找目标文件时使用的根目录。查看这套工具链的默认设置：

```bash
arm-none-linux-gnueabihf-gcc --print-sysroot
arm-none-linux-gnueabihf-gcc -print-file-name=libc.so
```

第一条显示默认 sysroot 路径，第二条显示编译器找到的目标 C 库链接文件路径。如果第二条只输出 `libc.so` 而没有路径，说明没有找到它，需要检查工具链是否解压完整。编译器自带的 sysroot 适合其目标环境，但目标板的加载器、库版本和内核也必须兼容。为特定发行版构建时，通常应使用发行版或 SDK 提供、与板端系统匹配的 sysroot，并按其说明设置 `--sysroot`。不要把电脑的 `/usr/include` 或 `/usr/lib` 当作 ARM 目标库使用。

## 同一份源码，两套输出

如果还没有光照示例，请按[卷首准备说明](./index.md#light-lab)准备 `~/linux-lab/light`。为避免把旧的不同架构目标文件混进结果，本次先清理工作副本中示例的两套构建产物，再分别编译：

```bash
cd ~/linux-lab/light
make clean
make
./build/light 120 < samples.txt
make BUILD=build-arm CC=arm-none-linux-gnueabihf-gcc
```

电脑程序预期输出 `99 ON`、`100 ON`、`120 OFF`。第一条构建命令生成 `build/light`，交叉编译命令生成 `build-arm/light`。Makefile 不会因为编译器改变而自动重编已有目标文件，所以为不同目标使用不同的 `BUILD` 目录。切换编译选项后也要确认需要的文件重新构建。`make clean` 会删除这两个目录内 Makefile 列出的示例产物，不会删除目录本身。

如果交叉编译提示找不到编译器，回到上一节检查当前终端的 `PATH`。如果缺少头文件或链接库，检查工具链及 sysroot，不要用 x86_64 的库凑过去。ARM 结果不应直接当作 x86_64 程序运行。某些电脑配置了模拟器时运行结果可能不同，不能据此证明它已在开发板上运行。

## 检查文件并完成练习

```bash
file build/light build-arm/light
readelf -h build/light
readelf -h build-arm/light
readelf -l build-arm/light
readelf -d build-arm/light
```

如果想把两个文件头放在一起比较，可以用 `grep` 只留下描述位数和架构的两行：

```bash
readelf -h build/light | grep -E 'Class:|Machine:'
readelf -h build-arm/light | grep -E 'Class:|Machine:'
```

![在 x86-64 电脑上编译的本机文件为 ELF64、X86-64，面向 i.MX6ULL 的文件为 ELF32、ARM](./assets/22-arm-cross-compilation/elf-header.png)

`file` 给出文件类型，`readelf -h` 展开 ELF 文件头。先看 `Class` 区分 32 位和 64 位，再读 `Machine` 确认目标架构。图中开发电脑是 x86-64，目标是 32 位 ARM。如果您的电脑使用另一种架构，上半部分可能不同。

`readelf -l` 可查看动态程序请求的解释器路径，`readelf -d` 的 `NEEDED` 项显示需要的共享库。具体路径和库随工具链与构建方式变化。若 `readelf` 找不到，请按卷首的环境准备说明检查 binutils。

1. 记录两份文件的 `Class`、`Machine`。说明同一份 C 代码为何产生了不同的机器码。
2. 找出 ARM 文件请求的解释器和共享库。在有对应开发板及授权访问时，再与板端根文件系统比较。缺少加载器或库时，即使文件存在也可能无法启动。
3. 运行两个编译器各自的 `-dumpmachine`，比较输出。说明目标名称、文件架构和板端实际运行验证分别能证明什么。
