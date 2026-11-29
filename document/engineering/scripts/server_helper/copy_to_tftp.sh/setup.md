---
title: copy_to_tftp.sh · 环境配置
---

# copy_to_tftp.sh · 环境配置

> 这是从 [copy_to_tftp.sh](../copy_to_tftp.sh.md) 拆出来的子页。TFTP 服务怎么装、配置文件每个字段什么意思、WSL2 下网络怎么通。

## 配置文件系统

### 配置文件概述

`copy_to_tftp.sh` 支持通过配置文件管理路径配置，特别适合多板子开发场景。配置文件使用 Bash 变量语法，简单灵活。

### 配置文件格式

配置文件示例 (`tftp-imx6ull-aes.conf`)：

```bash
# 项目根目录（自动设置）
export PROJECT_ROOT="${PROJECT_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}"

# Release 目录
RELEASE_DIR="${PROJECT_ROOT}/out/release-latest"

# 文件路径配置
TFTP_KERNEL="${RELEASE_DIR}/linux/arch/arm/boot/zImage"
TFTP_DTB="${RELEASE_DIR}/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb"
TFTP_UBOOT=""
TFTP_ROOTFS=""

# TFTP 服务器配置
TFTP_DEST_DIR="${HOME}/tftp"
TFTP_PRESERVE_NAMES=true
TFTP_VERIFY_CHECKSUM=false
TFTP_COPY_METHOD="auto"
TFTP_POST_MESSAGE="Ready for network boot."
```

### 支持的配置变量

| 变量 | 说明 | 示例 |
|------|------|------|
| `TFTP_KERNEL` | 内核镜像路径 | `${RELEASE_DIR}/linux/zImage` |
| `TFTP_DTB` | 设备树文件路径 | `${RELEASE_DIR}/linux/imx6ull-aes.dtb` |
| `TFTP_ROOTFS` | 根文件系统镜像（可选） | `${RELEASE_DIR}/images/rootfs.ext4` |
| `TFTP_UBOOT` | U-Boot 镜像（可选） | `${RELEASE_DIR}/uboot/u-boot.imx` |
| `TFTP_DEST_DIR` | TFTP 目录 | `${HOME}/tftp` |
| `TFTP_PRESERVE_NAMES` | 是否保留原始文件名 | `true` 或 `false` |
| `TFTP_VERIFY_CHECKSUM` | 是否验证校验和 | `true` 或 `false` |
| `TFTP_COPY_METHOD` | 复制方法 | `auto`、`cp`、`rsync` |
| `TFTP_POST_MESSAGE` | 复制完成后显示的消息 | 任意文本 |

### 配置文件搜索顺序

脚本按以下顺序搜索配置文件：

1. `--config=PATH`（如果指定）
2. `$(dirname $0)/tftp-${BOARD_NAME}.conf`（默认：`tftp-imx6ull-aes.conf`）
3. `$(dirname $0)/tftp.conf`
4. `$PWD/tftp-${BOARD_NAME}.conf`
5. `$PWD/tftp.conf`

**优先级**：命令行参数 > 配置文件 > 脚本默认值

### 创建新板子配置

为新的板子创建配置文件：

```bash
# 复制示例配置
cp scripts/server_helper/tftp.conf.example scripts/server_helper/tftp-myboard.conf

# 编辑配置文件
vim scripts/server_helper/tftp-myboard.conf

# 使用新配置
BOARD_NAME=myboard ./scripts/server_helper/copy_to_tftp.sh
```

### 配置文件位置

配置文件存放在以下位置：

- **项目配置**：`scripts/server_helper/tftp-*.conf`
- **本地配置**：`$PWD/tftp.conf`（当前目录）
- **自定义**：通过 `--config` 指定任意路径

### 列出可用配置

使用 `--list-configs` 查看所有可用配置：

```bash
./scripts/server_helper/copy_to_tftp.sh --list-configs
```

输出示例：

```
Available TFTP config files:
============================
  - scripts/server_helper/tftp-imx6ull-aes.conf (board: imx6ull-aes)
  - scripts/server_helper/tftp.conf (default)
```

### 默认路径详解

#### 从 Release 获取文件（推荐）

默认配置使用 `out/release-latest` 目录，这是通过 `release-all.sh` 生成的预编译产物：

```bash
# 配置文件中的路径
RELEASE_DIR="${PROJECT_ROOT}/out/release-latest"
TFTP_KERNEL="${RELEASE_DIR}/linux/arch/arm/boot/zImage"
TFTP_DTB="${RELEASE_DIR}/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb"
```

**Release 目录结构**：

::: dir-tree out/release-latest/
- `linux/`
  - `arch/arm/boot/zImage`
  - `arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb`
  - `include/config/kernel.release` — 内核版本信息
- `uboot/`
  - `u-boot-dtb.imx`
- `images/`
  - `rootfs.ext4`
:::

**为什么使用 Release 目录**：

1. **一致性**：所有开发板使用相同的预编译版本
2. **版本跟踪**：`release-latest` 是最新发布版本的符号链接
3. **快速部署**：无需重新编译即可部署
4. **版本信息**：可以从 `kernel.release` 获取准确的版本号

#### 内核默认路径（开发模式）

如果在开发过程中需要使用刚编译的文件：

```bash
# 命令行指定
./scripts/server_helper/copy_to_tftp.sh --kernel=out/linux/arch/arm/boot/zImage
```

**路径结构解析**：

::: dir-tree out/linux/ 内核编译输出根目录
- `arch/arm/boot/` — ARM架构的启动镜像目录
  - `Image` — 未压缩的内核镜像
  - `zImage` — 压缩的内核镜像（默认使用）
:::

#### 设备树默认路径

```bash
TFTP_DTB="${RELEASE_DIR}/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb"
```

**设备树文件命名规则**：

- `.dts`：设备树源文件（文本格式）
- `.dtb`：编译后的设备树二进制文件（U-Boot使用）
- 名称通常匹配板子型号，如 `imx6ull-14x14-evk.dtb`

#### TFTP目录默认路径

```bash
DEFAULT_TFTP_PATH="$HOME/tftp"
```

**默认值展开**：

- `~` 展开为用户的 home 目录（如 `/home/charliechen`）
- 最终路径：`/home/charliechen/tftp`

**为什么选择 `~/tftp`**：

1. 用户目录有写权限，不需要 sudo
2. 避免系统目录权限问题
3. 符合 Linux 用户目录结构规范

## TFTP配置

### TFTP服务概述

TFTP（Trivial File Transfer Protocol）是一个简单的文件传输协议，主要用于网络启动场景：

- **端口**：UDP 69
- **无认证**：任何客户端都可以访问
- **简单协议**：只支持读写操作，不支持列出目录
- **小文件优化**：适合传输内核、设备树等小文件

### TFTP目录结构

**标准TFTP目录布局**：

::: dir-tree ~/tftp/
- `zImage` — 内核镜像
- `imx6ull-aes.dtb` — 设备树
- `uImage` — U-Boot镜像（可选）
- `boot.scr` — U-Boot脚本（可选）
:::

**权限要求**：

```bash
# 目录权限
drwxrwxrwx  tftp/

# 文件权限
-rwxrwxrwx  zImage
-rwxrwxrwx  imx6ull-aes.dtb
```

**为什么需要 777 权限**：

1. TFTP服务通常以 `tftp` 用户运行
2. `tftp` 用户需要读权限
3. 开发阶段简化权限管理
4. 生产环境应使用更严格的权限

### WSL下的特殊配置

**WSL2网络模式**：

WSL2有两种网络模式，影响TFTP可达性：

| 模式 | 特点 | TFTP可用性 |
|------|------|------------|
| NAT | WSL在独立网段 | 需要端口转发 |
| Mirrored | WSL共享主机网络 | 直接可用（推荐） |

**切换到Mirrored模式**：

编辑 Windows 用户目录下的 `.wslconfig`：

```ini
[wsl2]
networkingMode=mirrored
```

重启WSL：

```powershell
wsl --shutdown
wsl
```

**TFTP服务安装**：

```bash
sudo apt update
sudo apt install tftpd-hpa
```

**TFTP配置文件**：`/etc/default/tftpd-hpa`

```bash
TFTP_USERNAME="tftp"
TFTP_DIRECTORY="/home/charliechen/tftp"
TFTP_ADDRESS="192.168.60.1:69"
TFTP_OPTIONS="--secure"
```

**配置说明**：

- `TFTP_ADDRESS`：必须绑定到开发板可访问的IP地址
- `--secure`：限制访问在TFTP目录内（安全）
- 可选 `--create`：允许上传文件

### Windows防火墙配置

**问题**：WSL2的网络流量经过Windows防火墙，默认阻止UDP 69。

**解决方案**：在管理员PowerShell中执行：

```powershell
New-NetFirewallRule -DisplayName "WSL TFTP" `
                    -Direction Inbound `
                    -Protocol UDP `
                    -LocalPort 69 `
                    -Action Allow
```

**验证规则**：

```powershell
Get-NetFirewallRule -DisplayName "WSL TFTP" | Format-List
```

**测试端口**：

```powershell
Test-NetConnection -ComputerName 192.168.60.1 -Port 69
```

**输出示例**：

```
ComputerName     : 192.168.60.1
RemoteAddress    : 192.168.60.1
RemotePort       : 69
InterfaceAlias   : 网桥
TcpTestSucceeded : False
```

注意：TFTP使用UDP，TcpTestSucceeded为False是正常的。

## 相关文档

- [copy_to_tftp.sh](../copy_to_tftp.sh.md) — 回主页
- [执行流程与设计](./execution.md)
- [故障排除](./troubleshooting.md)
