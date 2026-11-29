---
title: 安装依赖与工具链
---

# 安装依赖与工具链

Ubuntu/Debian 上装齐 IMX-Forge 要的主机依赖和 Arm 交叉工具链。

### 系统要求

#### 支持的开发环境

| 环境 | 最低版本 | 推荐版本 | 说明 |
|------|---------|---------|------|
| Ubuntu | 20.04 LTS | 24.04 LTS | 原生支持，配置最简单 |
| Debian | 11 | 12 (Bookworm) | 与 Ubuntu 类似 |
| WSL2 | Ubuntu 20.04 | Ubuntu 24.04 | 需要额外的网络配置 |
| macOS | 12 (Monterey) | 14 (Sonoma) | 需要使用 Docker 或虚拟机 |

#### 硬件要求

| 组件 | 最低配置 | 推荐配置 |
|------|---------|---------|
| CPU | 4 核 x86_64 | 8 核 x86_64 |
| 内存 | 8 GB | 16 GB 或更多 |
| 磁盘空间 | 30 GB 可用空间 | 50 GB 或更多 SSD |
| 网络 | - | 以太网连接（用于 TFTP/NFS 调试） |

#### 目标平台

| 平台 | 架构 | 处理器 |
|------|------|--------|
| i.MX6ULL | ARMv7 | Cortex-A7 |
| i.MX6UL | ARMv7 | Cortex-A7 |
| i.MX8M Mini | ARMv8 | Cortex-A53 |

---

### 完整依赖清单

#### Ubuntu/Debian 系统依赖

安装所有必要的系统包：

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    git git-lfs \
    bc bison flex \
    device-tree-compiler \
    libssl-dev libgnutls28-dev \
    libncurses-dev \
    python3 python3-pip python3-pyelftools \
    swig \
    zip unzip \
    wget curl \
    rsync \
    udev-tools \
    kmod \
    parted \
    dosfstools \
    e2fsprogs \
    mtd-utils \
    xorriso \
    qemu-user-static \
    binfmt-support
```
PS: 截止到2026年3月15日还能下到，下载之前建议跑一下

```bash
apt-cache policy build-essential git git-lfs bc bison flex device-tree-compiler libssl-dev libgnutls28-dev libncurses-dev python3 python3-pip python3-pyelftools swig zip unzip wget curl rsync udev-tools kmod parted dosfstools e2fsprogs mtd-utils xorriso qemu-user-static binfmt-support 2>&1 | grep -v "Candidate:" | grep -q "Unable to locate package" && echo "有包下载不到" || echo "所有包都能下载"
```

#### 依赖说明

| 包名 | 用途 | 组件 |
|------|------|------|
| build-essential | GCC 编译器基础工具链 | 全部 |
| git | 版本控制 | 全部 |
| git-lfs | Git 大文件支持 | 全部 |
| bc | 内核配置计算工具 | Kernel |
| bison | 语法分析器生成器 | Kernel/U-Boot |
| flex | 词法分析器生成器 | Kernel/U-Boot |
| device-tree-compiler | 设备树编译器 (dtc) | Kernel/U-Boot |
| libssl-dev | OpenSSL 开发库 | U-Boot/Kernel |
| libgnutls28-dev | GnuTLS 开发库 | U-Boot |
| libncurses-dev | ncurses 开发库 | Kernel/BusyBox menuconfig |
| python3 | Python 3 解释器 | Kernel |
| python3-pyelftools | ELF 文件解析工具 | U-Boot |
| swig | 简化包装接口生成器 | U-Boot |
| zip/unzip | 压缩工具 | 各种 |
| wget/curl | 下载工具 | 各种 |
| rsync | 文件同步工具 | Rootfs |
| udev-tools | 设备管理 | 各种 |
| kmod | 内核模块管理 | 各种 |
| parted | 分区工具 | SD 卡镜像 |
| dosfstools | FAT 文件系统工具 | SD 卡镜像 |
| e2fsprogs | ext2/3/4 文件系统工具 | SD 卡镜像 |
| mtd-utils | MTD 设备工具 | Flash 操作 |
| xorriso | ISO 镜像工具 | 各种 |
| qemu-user-static | 用户空间 QEMU | 各种 |
| binfmt-support | 二进制格式支持 | 各种 |

#### 网络调试工具（可选）

如果需要使用 TFTP/NFS 进行网络调试：

```bash
# TFTP 服务器
sudo apt install tftpd-hpa

# NFS 服务器
sudo apt install nfs-kernel-server

# 串口通信工具
sudo apt install picocom minicom screen

# 网络调试工具
sudo apt install tcpdump nmap net-tools iperf3
```

---

### 交叉编译工具链安装

#### 选择工具链版本

IMX-Forge 项目推荐使用 ARM 官方发布的 Arm GNU Toolchain：

| 版本 | 发布时间 | 推荐度 |
|------|---------|--------|
| 15.2.Rel1 | 2025-04 | 推荐（最新稳定版） |
| 13.3.Rel1 | 2024-05 | 稳定 |
| 12.3.Rel1 | 2023-05 | 保守 |

#### 下载工具链

```bash
# 创建工具链目录
sudo mkdir -p /opt/arm-toolchain
cd /opt/arm-toolchain

# 下载 ARM GNU Toolchain 15.2.Rel1 (ARM32 Linux)
wget https://developer.arm.com/downloads/-/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf.tar.xz

# 解压
tar -xf arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf.tar.xz

# 重命名为简短的目录名
sudo mv arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf arm-15.2-rel1
```

#### 配置环境变量

创建或编辑 `~/.bashrc`，添加以下内容：

```bash
# ARM 交叉编译工具链
export ARM_TOOLCHAIN_ROOT=/opt/arm-toolchain
export ARM_TOOLCHAIN_VERSION=arm-15.2-rel1
export PATH="${ARM_TOOLCHAIN_ROOT}/${ARM_TOOLCHAIN_VERSION}/bin:${PATH}"

# 交叉编译前缀（供 Makefile 使用）
export CROSS_COMPILE=arm-none-linux-gnueabihf-
export ARCH=arm
```

刷新环境变量：

```bash
source ~/.bashrc
```

#### 验证工具链安装

```bash
# 检查 GCC 版本
arm-none-linux-gnueabihf-gcc --version

# 预期输出示例：
# arm-none-linux-gnueabihf-gcc (GNU Toolchain for the Arm Architecture 15.2.Rel1) 15.2.1 20250409
# Copyright (C) 2025 Free Software Foundation, Inc.

# 检查其他工具
arm-none-linux-gnueabihf-ld --version
arm-none-linux-gnueabihf-objdump --version
```

#### 工具链目录结构

::: dir-tree /opt/arm-toolchain/arm-15.2-rel1/
- `bin/` — 可执行工具
  - `arm-none-linux-gnueabihf-gcc`
  - `arm-none-linux-gnueabihf-g++`
  - `arm-none-linux-gnueabihf-as`
  - `arm-none-linux-gnueabihf-ld`
  - `arm-none-linux-gnueabihf-objcopy`
  - `arm-none-linux-gnueabihf-objdump`
  - `...`
- `lib/` — 主机库
- `libexec/` — GCC 内部库
- `arm-none-linux-gnueabihf/` — 目标架构库
  - `bin/` — 目标架构工具
  - `include/` — 目标架构头文件
  - `lib/` — 目标架构库（libc, libm 等）
- `share/` — 共享文件
:::

---

### 常用工具安装

#### Git 配置

```bash
# 基本配置
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"

# 更好的差异合并工具
git config --global merge.diffdriver "vimdiff"

# 别名
git config --global alias.co checkout
git config --global alias.br branch
git config --global alias.ci commit
git config --global alias.st status
git config --global alias.unstage 'reset HEAD --'
git config --global alias.last 'log -1 HEAD'
git config --global alias.lg "log --graph --pretty=format:'%Cred%h%Creset -%C(yellow)%d%Creset %s %Cgreen(%cr) %C(bold blue)<%an>%Creset' --abbrev-commit"

# Git LFS（大文件支持）
git lfs install
```

#### build-essential

```bash
sudo apt install build-essential
```

包含：
- gcc
- g++
- make
- libc6-dev
- dpkg-dev

#### 设备树编译器

```bash
sudo apt install device-tree-compiler
```

验证：

```bash
dtc --version
# 预期输出：Version: DTC 1.6.1
```

#### QEMU（用于模拟）

```bash
sudo apt install qemu-system-arm qemu-user-static binfmt-support
```

#### 其他开发工具

```bash
# 代码分析
sudo apt install cscope global

# 调试工具（宿主原生 gdb，只用于调试本机 x86 程序；
# 交叉调试用的是工具链自带的 arm-none-linux-gnueabihf-gdb 与 rootfs 里的 gdbserver，
# 见教程 debug/01）
sudo apt install gdb gdbserver

# 性能分析
sudo apt install perf-tools-linux strace ltrace

# 十六进制编辑器
sudo apt install hexedit bvi ghex

# 二进制工具
sudo apt install binutils

# 压缩工具
sudo apt install xz-utils lzop
```

---

## 相关文档

- [环境搭建总览](./index.md)
- [安装依赖与工具链](./01_install.md) — 装什么、怎么装
- [调试环境](./02_debugging.md) — gdb、VSCode、串口
- [环境验证](./03_verify.md)
- [排错](./04_troubleshooting.md)
