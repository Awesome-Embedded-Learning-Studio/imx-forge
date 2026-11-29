---
title: 环境变量与构建产物
---

# 环境变量与构建产物

## 环境变量

### 构建脚本硬编码的

| 变量 | 值 | 说明 |
|------|-----|------|
| `ARCH` | `arm` | 目标架构 |
| `CROSS_COMPILE` | `arm-none-linux-gnueabihf-` | 交叉工具链前缀 |

两个都在脚本里写死，不用手动设。

### 可选的

| 变量 | 作用 | 用法 |
|------|------|------|
| `DEBUG=1` | 打开 `log_debug` 输出 | `DEBUG=1 ./scripts/build_helper/build-linux.sh` |
| `SOURCE_DATE_EPOCH` | 可重现构建的时间戳。Linux 默认固定 2021-01-01 UTC，U-Boot 默认取当前时间 | `SOURCE_DATE_EPOCH=1740988800 ./scripts/build_helper/build-uboot.sh --release` |
| `OUTPUT_DIR` | 覆盖输出目录。`release-all.sh` 给每个 Stage 注入 `out/release-latest/<组件>` | `OUTPUT_DIR=out/linux-test ./scripts/build_helper/build-linux.sh` |
| `DEFAULT_DEVICE_TREE` | 设备树名，影响 dtb 校验、镜像命名和软链 | `DEFAULT_DEVICE_TREE=imx6ull-aes ./scripts/release-all.sh` |
| `DEFAULT_BOOT_MEDIA` | Stage 5 默认介质 | `DEFAULT_BOOT_MEDIA=sd ./scripts/release-all.sh --stage 5` |
| `DEFAULT_BUILDROOT_DEFCONFIG` | Stage 3 用的 buildroot defconfig | `DEFAULT_BUILDROOT_DEFCONFIG=xxx ./scripts/build_helper/build-buildroot.sh` |
| `BUILDROOT_QT6` | 等于 1 时 Stage 3 合入 Qt6 fragment | `BUILDROOT_QT6=1 ./scripts/release-all.sh --continue --stage 3` |

并行任务数由脚本 `NPROC=$(nproc)` 自动检测，环境变量 `NPROC` 不起作用。

### PATH

交叉工具链要在 PATH 里，脚本只按 `arm-none-linux-gnueabihf-gcc` 这个名字找：

```bash
# 临时（当前会话）
export PATH="/opt/arm-gnu-toolchain/bin:$PATH"

# 永久
echo 'export PATH="/opt/arm-gnu-toolchain/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc

# 验证
which arm-none-linux-gnueabihf-gcc
```

## out/ 目录

单独跑某个构建脚本时产物在 `out/<组件>/`，走 `release-all.sh` 时全在 `out/release-latest/`。下面的树以流水线产物为准。

::: dir-tree out/release-latest/
- `uboot/` — U-Boot 构建输出
  - `.config`
  - `u-boot` — ELF 格式
  - `u-boot.bin` — 纯二进制
  - `u-boot.dtb`
  - `u-boot-dtb.imx` — i.MX 镜像格式，烧录用这个
  - `build_info.txt` — release 模式才有
- `linux/` — 内核构建输出（`O=` 目录，结构与源码树同形）
  - `.config`
  - `vmlinux` — ELF 格式内核
  - `System.map` — 符号表
  - `Module.symvers` — 模块版本信息
  - `arch/arm/boot/`
    - `zImage` — 压缩内核镜像，烧录用这个
    - `dts/nxp/imx/imx6ull-aes.dtb` — 板级设备树
  - `build_info.txt`
- `buildroot/` — Buildroot 的 `O=` 目录
  - `.config`
  - `build/` — 各包构建树
  - `host/` — 构建用的主机工具
  - `target/` — rootfs 原件，会被同步到上一级
  - `dl/` — 源码包缓存（实际在 `third_party/buildroot/dl/`，这里是软链或配置指向）
  - `buildmeter-full.log` — 完整构建日志
- `rootfs/` — 从 `buildroot/target/` 同步来的根文件系统，Stage 4 校验的对象
- `images/` — 软链加镜像
  - `u-boot-dtb.imx` → `../uboot/u-boot-dtb.imx`
  - `zImage` → `../linux/arch/arm/boot/zImage`
  - `imx6ull-aes.dtb` → `../linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb`
  - `imx6ull-aes-emmc.img` — Stage 5 产出
  - `imx6ull-aes-emmc.img.manifest` — 镜像里每个分区的来源
  - `imx6ull-aes-emmc.img.sha256`
:::

`out/` 下还有 `firmwares/`（wireless-regdb 法规库）和 `third_party/`（Qt6 等第三方库的构建产物），不在流水线五个 Stage 的范围内，由各自的脚本单独产出。

## 烧录文件

| 文件 | 用途 | 烧到哪 |
|------|------|--------|
| `images/u-boot-dtb.imx` | 引导程序 | SD 卡偏移 1KB，或 eMMC boot 分区 |
| `images/zImage` | 内核镜像 | boot 分区，或放 TFTP 网络加载 |
| `images/imx6ull-aes.dtb` | 设备树二进制 | boot 分区，或 TFTP |
| `images/imx6ull-aes-emmc.img` | 整盘镜像 | `dd` 到 eMMC 或 SD |

具体烧录步骤见 [烧录卷](../../../tutorial/flash/)。

## 相关文档

- [out/ 目录结构教程](../../../tutorial/build/01_out_directory_structure.md) — 面向使用者的说明
- [构建技巧与排错](./05_tips_and_faq.md) — 怎么清理这些目录
