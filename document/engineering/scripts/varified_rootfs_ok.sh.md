# varified_rootfs_ok.sh - RootFS 校验闸门详解

::: warning 职责已收窄（2026-11 更新）
Buildroot 接管 rootfs 后，本脚本**只做校验**，不再构造 rootfs：目录骨架、fstab/inittab/rcS、package 安装、overlay 合并全部由 Buildroot 完成（`BR2_ROOTFS_OVERLAY` + packages + post-build），`third_party_install/` 目录已不存在。本页下半部分仍有旧「构造」流程的描述，属历史记录；现行行为以本节为准。
:::

## 这一页和子页

- 本页：概述、参数、用法、配置。
- [执行流程与设计](./varified_rootfs_ok.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./varified_rootfs_ok.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./varified_rootfs_ok.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`varified_rootfs_ok.sh` 是 IMX-Forge 项目中 rootfs 的**校验闸门**：在一份已经构建好的 rootfs 上逐项检查目录结构、关键配置文件、设备节点与库依赖，任一致命项不过就非零退出——它是 buildroot post-build 与 `release-all.sh` 的守门人，绝不让残缺 rootfs 流进最终镜像（issue #76 的教训）。

### 核心功能

- **目录结构校验**：检查 bin、dev、etc、lib、usr 等必需目录是否齐全
- **配置文件校验**：确认 fstab、inittab、启动脚本等关键文件在位
- **设备节点与链接校验**：检查 console、null 等基础节点
- **库依赖校验**：确认动态链接器与关键库存在
- **闸门语义**：任一致命检查失败即退出非零，阻止后续打包

### 设计理念

Rootfs 是嵌入式 Linux 系统的"最后一公里"。即使内核成功编译并启动，如果 Rootfs 不完整，系统也无法正常运行。常见问题包括：

- 缺少必需的目录导致程序找不到路径
- 缺少配置文件导致 init 无法启动
- 缺少库文件导致动态链接程序无法运行
- 设备节点缺失导致硬件访问失败

这个脚本的设计遵循"先验证，后补全"的原则。它首先检查 Rootfs 是否具备基本条件，然后自动补全缺失的部分，最后验证完整性。这种设计确保开发者在早期就能发现问题，而不是等到板子启动失败时才排查。

### 在构建流程中的位置

```
build-buildroot.sh (Buildroot 构建 rootfs：packages + overlay + post-build)
         ↓
out/release-latest/rootfs/
         ↓
varified_rootfs_ok.sh (校验闸门，只读检查)
         ↓
   整盘镜像打包 / NFS 启动
```

脚本在 Buildroot 构建完成后由 `release-all.sh` 调用，也可以手动对任意 rootfs 目录跑一遍校验。

### 依赖关系

::: dir-tree varified_rootfs_ok.sh
- `scripts/lib/logging.sh` — 日志工具库
- `out/release-latest/rootfs/` — 被校验的目标目录，可用 --rootfs-dir 指定
:::

## 参数说明

### 命令行参数

```bash
./scripts/varified_rootfs_ok.sh [OPTIONS]
```

| 参数 | 说明 | 必需/可选 |
|------|------|-----------|
| `--rootfs-dir=PATH` | 指定 Rootfs 目录路径 | 可选（默认：out/release-latest/rootfs） |
| `--rootfs-dir PATH` | 指定 Rootfs 目录路径（空格分隔） | 可选 |
| `--help, -h` | 显示帮助信息 | 可选 |

### 环境变量

| 变量 | 说明 | 默认值 |
|------|------|--------|
| `ROOTFS_DIR` | Rootfs 目录路径 | `PROJECT_ROOT/out/release-latest/rootfs` |
| `DEBUG` | 启用调试输出 | `0` |
| `CROSS_COMPILE` | 交叉编译器前缀 | `arm-none-linux-gnueabihf-` |

## 使用方法

### 基本用法

```bash
# 使用默认 out/release-latest/rootfs 目录
./scripts/varified_rootfs_ok.sh

# 指定自定义 Rootfs 目录
./scripts/varified_rootfs_ok.sh --rootfs-dir=/path/to/rootfs

# 使用相对路径
./scripts/varified_rootfs_ok.sh --rootfs-dir=rootfs/custom
```

### 典型使用场景

#### 场景 1：BusyBox 编译后自动执行

在 `build-busybox.sh` 完成后，脚本自动补全 Rootfs：

```bash
# 编译 BusyBox（包含安装步骤）
./scripts/build_helper/build-busybox.sh

# 手动执行验证（或集成到构建脚本）
./scripts/varified_rootfs_ok.sh
```

#### 场景 2：修改 Rootfs 后重新验证

```bash
# 添加自定义文件到 rootfs
cp my_app rootfs/nfs/usr/bin/

# 验证 Rootfs 仍然完整
./scripts/varified_rootfs_ok.sh
```

#### 场景 3：使用不同的 Rootfs 目录

```bash
# 为测试创建独立的 Rootfs
mkdir -p rootfs/test
cp -r rootfs/nfs/* rootfs/test/

# 验证测试版本
./scripts/varified_rootfs_ok.sh --rootfs-dir=rootfs/test
```

### 输出示例

```
[INFO] ========================================
[INFO] RootFS Verification and Completion
[INFO] ========================================
[INFO] Rootfs directory: /home/user/imx-forge/rootfs/nfs
[INFO] Cross compiler:   arm-none-linux-gnueabihf-gcc
[INFO]
[INFO] Step 1: Safety checks...
[INFO]   Directory is safe
[INFO]
[INFO] Step 2: Verifying required directories...
[INFO] Found required directories: bin sbin usr
[INFO]   All required directories present
[INFO]
[INFO] Step 3: Creating directory structure...
[INFO] Creating rootfs directory structure...
[DEBUG]   Exists: bin
[DEBUG]   Creating: dev
[DEBUG]   Exists: etc
[DEBUG]   Creating: lib
[INFO] Creating linuxrc -> bin/busybox symlink
[INFO] Rootfs directory structure created
[INFO]
[INFO] Step 4: Creating configuration files...
[INFO] Creating etc/fstab...
[INFO]   Created: /home/user/imx-forge/rootfs/nfs/etc/fstab
[INFO] Creating etc/init.d/rcS...
[INFO]   Created: /home/user/imx-forge/rootfs/nfs/etc/init.d/rcS (executable)
[INFO] Creating etc/inittab...
[INFO]   Created: /home/user/imx-forge/rootfs/nfs/etc/inittab
[INFO]
[INFO] Step 5: Running third-party installations...
[INFO]   Executing: install_libc.sh
[INFO]     Found toolchain library directory: /usr/arm-none-linux-gnueabihf/lib
[INFO]     Copied 45 library files to lib/
[INFO]     Copied 12 library files to usr/lib/
[INFO]     install_libc.sh completed
[INFO] Third-party installations completed
[INFO]
[INFO] Step 6: Verifying completion...
[DEBUG]   bin/ exists
[DEBUG]   dev/ exists
[DEBUG]   etc/ exists
...
[INFO]   etc/fstab exists
[INFO]   etc/init.d/rcS exists
[INFO]   etc/inittab exists
[INFO] Rootfs verification passed
[INFO]
[INFO] ========================================
[INFO] RootFS completed successfully!
[INFO] ========================================
[INFO]
[INFO] Your rootfs is ready at: /home/user/imx-forge/rootfs/nfs
[INFO]
[INFO] To use this rootfs:
[INFO]   1. Export via NFS: /home/user/imx-forge/rootfs/nfs
[INFO]   2. Set bootargs to mount NFS root
[INFO]   3. Boot your board
```

## Rootfs 完整性标准

### 必需的目录结构

一个最小但完整的 Rootfs 必须具备以下目录：

::: dir-tree rootfs/nfs/
- `bin/` — 基本命令（BusyBox 及符号链接）
- `sbin/` — 系统管理命令
- `usr/` — 用户程序和库
  - `lib/` — 用户库文件
- `lib/` — 共享库文件
- `etc/` — 配置文件
  - `fstab` — 文件系统挂载表
  - `inittab` — init 配置
  - `init.d/` — 启动脚本目录
    - `rcS` — 系统初始化脚本
  - `profile` — Shell 环境配置
  - `passwd` — 用户数据库
  - `group` — 用户组数据库
- `dev/` — 设备文件（mdev 创建）
- `proc/` — proc 文件系统挂载点
- `sys/` — sysfs 文件系统挂载点
- `tmp/` — 临时文件（tmpfs）
- `mnt/` — 临时挂载点
- `root/` — root 用户主目录
- `home/` — 普通用户主目录
:::

### 必需的配置文件

#### /etc/fstab

```bash
#<file system>  <mount point>   <type>  <options>   <dump>  <pass>
proc            /proc           proc    defaults    0       0
tmpfs           /tmp            tmpfs   defaults    0       0
sysfs           /sys            sysfs   defaults    0       0
devpts          /dev/pts        devpts  defaults    0       0
```

#### /etc/inittab

```bash
# System initialization
::sysinit:/etc/init.d/rcS

# Console getty
console::askfirst:-/bin/sh

# Restart handling
::restart:/sbin/init

# Ctrl+Alt+Del handling
::ctrlaltdel:/sbin/reboot

# Shutdown actions
::shutdown:/bin/umount -a -r
::shutdown:/sbin/swapoff -a
```

#### /etc/init.d/rcS

```bash
#!/bin/sh
PATH=/sbin:/bin:/usr/sbin:/usr/bin:$PATH
LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/lib:/usr/lib
export LD_LIBRARY_PATH

mount -a
mkdir -p /dev/pts
mount -t devpts devpts /dev/pts
mdev -s
```

### 设备文件说明

对于支持 `devtmpfs` 的内核（2.6.32+），内核会自动创建大部分设备文件。对于最小化配置的内核，可能需要手动创建基础设备节点：

| 设备 | 主设备号 | 次设备号 | 用途 |
|------|----------|----------|------|
| /dev/console | 5 | 1 | 系统控制台 |
| /dev/null | 1 | 3 | 空设备 |
| /dev/zero | 1 | 5 | 零设备 |
| /dev/random | 1 | 8 | 随机数发生器 |
| /dev/urandom | 1 | 9 | 非阻塞随机数 |
| /dev/tty | 5 | 0 | 控制终端 |
| /dev/tty0 | 4 | 0 | 虚拟终端 0 |

使用 `mdev -s` 可以自动创建这些设备节点。

## 配置选项

### 硬编码配置

```bash
# 交叉编译器
CROSS_COMPILE=arm-none-linux-gnueabihf-

# 必需目录
REQUIRED_DIRS=("bin" "sbin" "usr")

# 所有目录
ROOTFS_DIRS=("bin" "dev" "etc" "lib" "mnt" "proc" "root" "sbin" "sys" "tmp" "usr" "home")

# 默认 rootfs 目录
ROOTFS_DIR="${PROJECT_ROOT}/rootfs/nfs"

# 第三方安装脚本目录
THIRD_PARTY_INSTALL_DIR="${SCRIPT_DIR}/third_party_install"
```

### 自定义配置

#### 修改默认 Rootfs 目录

编辑脚本中的默认值：

```bash
# 修改这一行
: "${ROOTFS_DIR:=${PROJECT_ROOT}/rootfs/nfs}"

# 改为
: "${ROOTFS_DIR:=${PROJECT_ROOT}/rootfs/custom}"
```

#### 添加更多目录

修改 `ROOTFS_DIRS` 数组：

```bash
ROOTFS_DIRS=("bin" "dev" "etc" "lib" "mnt" "proc" "root" "sbin" "sys" "tmp" "usr" "home" "opt" "var")
```

#### 修改配置模板

编辑 `create_fstab()`、`create_rcS()` 或 `create_inittab()` 函数中的内容。

## 相关文档

- Rootfs 概述 - Rootfs 的基本概念
- BusyBox 编译 - BusyBox 编译安装
- inittab 与 init 系统 - init 系统详解
- Rootfs 目录结构 - 目录结构详解
- 应用集成 - 如何添加自定义应用
- [build-buildroot.sh](build_helper/build-buildroot.sh.md) - buildroot rootfs 构建
- install_libc.sh - libc 安装脚本
