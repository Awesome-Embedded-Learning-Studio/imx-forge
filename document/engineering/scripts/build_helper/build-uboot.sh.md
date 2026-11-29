# build-uboot.sh - U-Boot构建脚本详解

## 这一页和子页

- 本页：概述、参数、用法、配置。
- [执行流程与设计](./build-uboot.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./build-uboot.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./build-uboot.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`build-uboot.sh` 是 IMX-Forge 项目中用于编译 U-Boot 引导加载程序的核心构建脚本。它自动化了从依赖检查、工具链验证、设备树检查到 U-Boot 配置、编译和产物验证的完整流程。

### 核心功能

- **依赖自动检查**：检测并提示缺失的主机构建工具（包括 U-Boot 特有的 swig、pyelftools）
- **工具链验证**：确保交叉编译工具链正确安装且可用
- **设备树验证**：检查目标设备树源文件是否存在
- **Logo 准备**：自动调用 logo_helper 生成启动 Logo
- **配置管理**：基于 defconfig 生成 U-Boot 配置
- **并行编译**：自动利用多核 CPU 加速编译
- **产物验证**：验证 U-Boot 镜像的架构、格式等关键指标

### 设计理念

U-Boot 的构建比 Linux 内核更复杂，因为它需要生成多种格式的镜像文件，每种格式有不同的用途。这个脚本的设计重点是：

1. **全面的检查**：除了常规的构建工具，还检查设备树文件
2. **产物多样性验证**：验证 u-boot、u-boot.bin、u-boot.dtb、u-boot-dtb.imx 等多种产物
3. **Logo 集成**：自动准备启动 Logo
4. **i.MX 特定格式**：特别验证 u-boot-dtb.imx（NXP i.MX 系列要求的格式）

### 依赖关系

::: dir-tree build-uboot.sh
- `scripts/lib/logging.sh` — 日志工具库
- `scripts/lib/progress.sh` — buildmeter 进度条接入
- `scripts/init/env-init.sh` — 依赖检查库
- `scripts/logo_helper/logo_helper.sh` — Logo 生成工具
- `third_party/uboot-mainline` — U-Boot 源码子模块
- `third_party/buildmeter` — 进度条工具子模块,可选
- `arm-none-linux-gnueabihf-gcc` — 交叉编译工具链
:::

如果 `logging.sh` 不可用，脚本会使用内嵌的备用日志函数。

## 参数说明

### 环境变量

| 变量 | 说明 | 默认值 |
|------|------|--------|
| `ARCH` | 目标架构 | `arm` |
| `CROSS_COMPILE` | 交叉编译器前缀 | `arm-none-linux-gnueabihf-` |
| `DEFCONFIG` | U-Boot 配置文件 | `mx6ull_aes_emmc_defconfig` |
| `DEFAULT_DEVICE_TREE` | 默认设备树名称 | `imx6ull-aes` |
| `DEBUG` | 启用调试输出 | `0` |

## 配置选项

### 硬编码配置

```bash
ARCH=arm
CROSS_COMPILE=arm-none-linux-gnueabihf-
DEFCONFIG=mx6ull_aes_emmc_defconfig
DEFAULT_DEVICE_TREE="imx6ull-aes"

UBOOT_SRC_DIR="${PROJECT_ROOT}/third_party/uboot-mainline"
OUTPUT_DIR="${PROJECT_ROOT}/out/uboot"
```

### 目录结构

::: dir-tree PROJECT_ROOT/
- `third_party/`
  - `uboot-mainline/` — U-Boot 源码（子模块）
    - `arch/arm/dts/`
      - `imx6ull-aes.dts`
    - `configs/`
      - `mx6ull_aes_emmc_defconfig`
- `out/`
  - `uboot/` — 编译产物
    - `u-boot` — ELF 文件
    - `u-boot.bin` — 纯二进制
    - `u-boot.dtb` — 设备树
    - `u-boot-dtb.imx` — i.MX 格式镜像
- `document/`
  - `logo/`
    - `logo.png` — 启动 Logo 源文件
- `scripts/`
  - `build_helper/`
    - `build-uboot.sh` — 本脚本
  - `logo_helper/`
    - `logo_helper.sh` — Logo 生成工具
:::

## 使用示例

### 基本用法

```bash
# 完整编译
./scripts/build_helper/build-uboot.sh
```

### 调试模式

```bash
# 启用调试输出
DEBUG=1 ./scripts/build_helper/build-uboot.sh
```

### 输出示例

```
[INFO] Starting U-Boot build for mx6ull_aes_emmc_defconfig
[INFO] ========================================
[INFO] Checking host dependencies...
[INFO]   ✓ build-essential
[INFO]   ✓ bc
[INFO]   ✓ bison
[INFO]   ✓ flex
[INFO]   ✓ device-tree-compiler
[INFO]   ✓ python3
[INFO]   ✓ swig
[INFO]   ✓ libssl-dev
[INFO]   ✓ libgnutls28-dev
[INFO]   ✓ libncurses-dev
[INFO]   ✓ python3-pyelftools
[INFO] All host dependencies found
[INFO] Checking toolchain...
[INFO] Toolchain found: arm-none-linux-gnueabihf-gcc (Ubuntu 11.4.0-1ubuntu1~22.04) 11.4.0
[INFO] All required toolchain components found
[INFO] Checking device tree...
[INFO] Device tree found: third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dts
[INFO] Base device tree found: third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dtsi
[INFO] Checking defconfig...
[INFO] Defconfig found: third_party/uboot-mainline/configs/mx6ull_aes_emmc_defconfig
[INFO] ========================================
[INFO] All checks passed, starting build...
[INFO] ========================================
[INFO] Preparing logo...
[INFO] Running distclean... Using Remove All as to make all clear!
[INFO]   Removing out/uboot
[INFO] Configuring U-Boot with mx6ull_aes_emmc_defconfig...
[CMD] make -C third_party/uboot-mainline ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- O=out/uboot mx6ull_aes_emmc_defconfig
#
# configuration written to out/uboot/.config
#
[INFO] Building U-Boot...
[CMD] make -C third_party/uboot-mainline ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- O=out/uboot -j8
[INFO] Pre-scanning dry-run (make -n -k) for progress total…
buildmeter
:: ▓▓▓▓▓▓░░░░  62% • 1280/2064 units • 1:12 elapsed • CC arch/arm/lib/cache.o
  CC      arch/arm/lib/asm.o
  CC      arch/arm/lib/cache.o
  ...
  LD      u-boot
  OBJCOPY u-boot.bin
  SHIPPED u-boot.dtb
  MKIMAGE u-boot-dtb.imx
[INFO] ========================================
[INFO] Verifying build artifacts in out/uboot...
[INFO]   ✓ u-boot: ARM
[INFO]     Entry: 0x87800000
[INFO]   ✓ u-boot.bin: 613888 bytes
[INFO]   ✓ u-boot.dtb: i.MX6ULL device tree detected
[INFO]   ✓ u-boot-dtb.imx: Image Type: ARM Linux Firmware Image (uncompressed)
[INFO] All build artifacts verified successfully
[INFO] ========================================
[INFO] Build completed successfully!
[INFO] ========================================
[INFO] Flashable artifacts in out/uboot:
[INFO]   ✓ u-boot-dtb.imx (for i.MX boot)
[INFO]   ✓ u-boot-dtb.bin
[INFO]   ✓ u-boot.dtb
[INFO] ========================================
```

## 相关文档

- U-Boot编译教程 - U-Boot 编译的详细原理
- 板级配置基础 - U-Boot 板级配置
- [Linux内核构建脚本](./build-linux.sh.md) - 对比的 Linux 内核构建脚本
- [Logo 处理](../logo_helper/logo_helper.sh.md) - Logo 生成工具文档
