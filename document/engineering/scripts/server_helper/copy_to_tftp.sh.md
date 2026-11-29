# copy_to_tftp.sh - TFTP文件复制脚本详解

## 这一页和子页

- 本页：概述、参数、用法。
- [环境配置](./copy_to_tftp.sh/setup.md)：TFTP 服务安装、`copy_to_tftp.conf` 字段全表、WSL2 网络注意事项。
- 本页：概述、参数、用法、配置。
- [执行流程与设计](./copy_to_tftp.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./copy_to_tftp.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./copy_to_tftp.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`copy_to_tftp.sh` 是 IMX-Forge 项目中用于自动化复制编译产物到 TFTP 目录的辅助脚本。在网络启动开发流程中，每次编译内核或设备树后，都需要将产物复制到 TFTP 服务器目录才能被开发板下载。这个脚本简化了这个过程，支持灵活的路径配置，并提供文件验证功能。

### 核心功能

- **自动文件复制**：将编译好的内核镜像(zImage)和设备树文件(DTB)复制到TFTP目录
- **配置文件系统**：支持 `.conf` 配置文件，灵活管理不同板子的路径配置
- **多板子支持**：通过 `tftp-<BOARD>.conf` 支持多种开发板配置
- **源文件验证**：复制前检查源文件是否存在，避免复制失败
- **目录自动创建**：目标目录不存在时自动创建
- **工具链适配**：优先使用 rsync，回退到 cp 命令
- **摘要信息显示**：复制完成后显示内核版本、设备树信息和文件大小
- **Release 集成**：默认从 `out/release-latest` 获取预编译文件

### 设计理念

这个脚本遵循"简单即美"的设计原则，专注于解决一个具体问题：快速将编译产物部署到 TFTP 目录。

**为什么需要这个脚本**：

1. **提高效率**：手动复制文件容易出错，路径容易写错
2. **减少重复**：开发过程中频繁修改代码、编译、部署，自动化复制能节省时间
3. **统一路径**：项目中所有开发者使用相同的 TFTP 路径配置
4. **验证机制**：复制前验证源文件存在，提前发现问题

### 在开发工作流中的位置

::: steps copy_to_tftp.sh 在开发流程里的位置
- 改代码 | 内核或设备树
- 编译 | build-linux.sh 出 zImage 和 dtb
- 部署 | copy_to_tftp.sh 拷到 TFTP 目录
- 启动 | U-Boot tftp 拉下来，bootz 跑
:::
### 依赖关系

::: dir-tree copy_to_tftp.sh
- `rsync` — 首选，可选
- `cp` — rsync不可用时的回退选项
:::

**被集成到**：
- 构建脚本的后处理步骤
- 手动开发工作流
- CI/CD 流水线（可选）

## 参数说明

### 命令行参数

```bash
./scripts/server_helper/copy_to_tftp.sh [OPTIONS]
```

| 参数 | 说明 | 默认值 | 必需/可选 |
|------|------|--------|-----------|
| `--config=PATH` | 指定配置文件路径 | 自动搜索 `tftp-*.conf` | 可选 |
| `--kernel=PATH` | 内核镜像文件路径（覆盖配置） | 从配置文件读取 | 可选 |
| `--dtb=PATH` | 设备树文件路径（覆盖配置） | 从配置文件读取 | 可选 |
| `--rootfs=PATH` | 根文件系统镜像路径 | 从配置文件读取 | 可选 |
| `--uboot=PATH` | U-Boot 镜像路径 | 从配置文件读取 | 可选 |
| `--tftp-path=PATH` | TFTP服务器目录路径 | `~/tftp` | 可选 |
| `--list-configs` | 列出可用的配置文件 | - | 可选 |
| `-h, --help` | 显示帮助信息 | - | 可选 |

### 环境变量

| 变量 | 说明 | 默认值 |
|------|------|--------|
| `BOARD_NAME` | 板子名称，用于搜索配置文件 | `imx6ull-aes` |
| `PROJECT_ROOT` | 项目根目录 | 自动检测 |

## 使用示例

### 基本用法（使用默认配置）

```bash
# 使用默认配置（tftp-imx6ull-aes.conf）
./scripts/server_helper/copy_to_tftp.sh
```

**输出示例**：

```
Loading config: /home/charliechen/imx-forge/scripts/server_helper/tftp-imx6ull-aes.conf
========================================
TFTP Copy Helper
========================================
Project: /home/charliechen/imx-forge

Source files:
  Kernel:  /home/charliechen/imx-forge/out/release-latest/linux/arch/arm/boot/zImage
  DTB:     /home/charliechen/imx-forge/out/release-latest/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb

Destination:
  TFTP dir: /home/charliechen/tftp

Copying Kernel (9.5M)...
  ✓ Copied to: /home/charliechen/tftp/zImage
Copying DTB (36K)...
  ✓ Copied to: /home/charliechen/tftp/imx6ull-aes.dtb

========================================
✓ All files copied successfully!
========================================

Summary:
--------
Kernel:
  Version: 6.12.49-gdf24f9428e38-dirty
  Built: 2026-06-08 12:22:07
  Size: 9.5M
  Path: /home/charliechen/tftp/zImage

Device Tree:
  Model: Awesome Embedded Studio IMX6ULL (i.mx NXP)
  Built: 2026-06-08 12:16:14
  Size: 36K
  Path: /home/charliechen/tftp/imx6ull-aes.dtb

Ready for network boot. In U-Boot: tftp 0x80800000 zImage; tftp 0x83000000 imx6ull-aes.dtb; bootz 0x80800000 - 0x83000000
```

### 列出可用配置

```bash
# 列出所有可用的配置文件
./scripts/server_helper/copy_to_tftp.sh --list-configs
```

**输出示例**：

```
Available TFTP config files:
============================
  - scripts/server_helper/tftp-imx6ull-aes.conf (board: imx6ull-aes)
  - scripts/server_helper/tftp.conf (default)
```

### 使用特定板子配置

```bash
# 方法 1：通过 BOARD_NAME 环境变量
BOARD_NAME=imx6ull-aes ./scripts/server_helper/copy_to_tftp.sh

# 方法 2：通过 --config 参数
./scripts/server_helper/copy_to_tftp.sh --config=scripts/server_helper/tftp-imx6ull-aes.conf
```

**适用场景**：

- 多板子开发
- 不同板子使用不同的内核或设备树
- 团队协作时统一配置

### 覆盖配置文件中的路径

```bash
# 覆盖内核路径（临时使用开发版本）
./scripts/server_helper/copy_to_tftp.sh --kernel=out/linux/arch/arm/boot/zImage

# 覆盖设备树路径
./scripts/server_helper/copy_to_tftp.sh --dtb=out/linux/arch/arm/boot/dts/nxp/imx/imx6ull-14x14-evk.dtb

# 覆盖 TFTP 目录
./scripts/server_helper/copy_to_tftp.sh --tftp-path=/var/lib/tftpboot
```

**适用场景**：

- 临时测试不同的内核或设备树
- 使用系统级 TFTP 服务
- 多项目共享 TFTP 目录

### 组合使用

```bash
# 完整自定义（覆盖所有路径）
./scripts/server_helper/copy_to_tftp.sh \
    --kernel=build/output/zImage \
    --dtb=build/output/custom.dtb \
    --tftp-path=/srv/tftp
```

### 查看帮助

```bash
./scripts/server_helper/copy_to_tftp.sh --help
```

### 在U-Boot中使用

复制完成后，在U-Boot中下载：

```bash
# 下载内核
=> tftp 0x80800000 zImage
Using ethernet@20b4000 device
TFTP from server 192.168.60.1; our IP address is 192.168.60.200
Filename 'zImage'.
Load address: 0x80800000
Loading: #################################################################
         2.1 MiB/s
Bytes transferred = 6543210 (63d00a hex)

# 下载设备树
=> tftp 0x83000000 imx6ull-aes.dtb
Using ethernet@20b4000 device
TFTP from server 192.168.60.1; our IP address is 192.168.60.200
Filename 'imx6ull-aes.dtb'.
Load address: 0x83000000
Loading: #
         456 KiB/s
Bytes transferred = 45678 (b26e hex)

# 启动
=> bootz 0x80800000 - 0x83000000
```

### 集成到构建流程

**在build-linux.sh后自动调用**：

```bash
# 编译内核
./scripts/build_helper/build-linux.sh

# 自动复制到TFTP
./scripts/server_helper/copy_to_tftp.sh
```

**创建别名**（在 `~/.bashrc` 中）：

```bash
alias deploy-kernel='./scripts/server_helper/copy_to_tftp.sh'
```

使用：

```bash
deploy-kernel
```

## 相关文档

- WSL2 + TFTP 网络启动踩坑记 - WSL2 环境下 TFTP 配置详解
- [build-linux.sh](../build_helper/build-linux.sh.md) - 内核编译脚本
- [logging.sh](../lib/logging.sh.md) - 日志工具库

---

> **文档版本**: 1.0
> **最后更新**: 2026-03-15
> **脚本路径**: `scripts/server_helper/copy_to_tftp.sh`
