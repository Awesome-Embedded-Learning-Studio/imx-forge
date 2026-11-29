---
title: 启动链
---

# 启动链

一块 i.MX6ULL 从上电到 shell 提示符，中间经过五站。这篇讲每一站做什么、我们用的哪个版本、镜像在存储介质上怎么摆。

## 五站

::: steps 从上电到 shell
- 上电复位 | 芯片上电，硬件把 BootROM 映射到执行入口
- BootROM | 按 boot 引脚选介质，读偏移 1KB 处 | locked
- SPL | 初始化 DDR，把完整 U-Boot 搬进内存
- U-Boot v2026.10 | `ext4load` 加载 zImage 和 dtb，设 bootargs
- Linux 内核 v7.2.9 | 解压，初始化，挂 rootfs，起第一个进程
- rootfs | Buildroot 2026.02 出的 busybox 用户空间
- /sbin/init | 跑完 inittab 里的启动脚本，落到 shell | output
:::

| 站 | 是什么 | 从哪来 | 在仓库里 |
|----|-------|-------|---------|
| BootROM | 芯片出厂固化的第一段代码 | 芯片内 | 不在仓库 |
| SPL | Secondary Program Loader，U-Boot 的前半截，负责 DDR | U-Boot 源码编译 | `third_party/uboot-mainline` |
| U-Boot | 完整引导加载器，提供命令行、加载内核 | 同上 | 同上，加 `patches/uboot-mainline/` |
| 内核 | Linux 本体 | 上游 stable 树 | `third_party/linux_mainline`，零补丁 |
| rootfs | 用户空间：busybox、配置、启动脚本 | Buildroot | `third_party/buildroot` 加 `rootfs/buildroot/` |

SPL 和 U-Boot 合在一个文件 `u-boot-dtb.imx` 里，前段是 SPL，后段是 U-Boot 本体加设备树。烧录时整个文件 `dd` 到介质偏移 1KB，BootROM 从那里开始读。

## 组件版本

| 组件 | pin | 为什么是这个 |
|------|-----|------------|
| U-Boot | v2026.10 | 上游 tag，`patches/uboot-mainline/` 一份板级补丁 |
| Linux | v7.2.9 | 上游 stable tag，真板实测启动，零补丁 |
| Buildroot | 2026.02 | 上游 tag，`rootfs/buildroot/` 是 BR2_EXTERNAL 树 |
| 工具链 | arm-none-linux-gnueabihf GCC 15.2 | Arm 官方发行版，装在 `/opt/arm-gnu-toolchain` |

## 存储布局

镜像由 `build_imx6ull_image.sh` 打包，默认布局：

| 位置 | 大小 | 内容 |
|------|------|------|
| 偏移 1KB | 约 1MB | `u-boot-dtb.imx`，裸写，没有文件系统 |
| 16MB 起 | 64MB（可调） | boot 分区，ext4，放 `zImage` 和 `.dtb` |
| 80MB 起 | 剩余全部 | rootfs 分区，ext4 |

```bash
./scripts/image_builder/build_imx6ull_image.sh \
    --release-dir=out/release-latest \
    --device-tree=imx6ull-aes \
    --boot-media=emmc \
    --boot-size-mb=64 \
    --image-size-mb=512
```

前 16MB 留给 U-Boot 和以后的 SPL 环境，boot 分区从 16MB 开始对齐。rootfs 大小默认按实际用量算，`--image-size-mb` 固定整盘大小时剩余空间全给 rootfs。

U-Boot 侧的启动命令（脚本生成的 `bootcmd`）：

```bash
ext4load mmc 0:1 ${loadaddr} /zImage
ext4load mmc 0:1 ${fdt_addr_r} /imx6ull-aes.dtb
bootz ${loadaddr} - ${fdt_addr_r}
```

## 板子不在手边

QEMU 能跑通前四站，`third_party/qemu` 打了十来个补丁把 i.MX6UL 的外设模型补齐（AIPS 地址、FlexCAN、PWM、AP3216C、ICM20608、GT911 触摸、WM8960 音频）。见 [QEMU 板级模拟](../../../tutorial/emu/) 教程卷。

## 相关文档

- [仓库目录布局](./01_repository_layout.md) — 每个组件在仓库的哪里
- [内核与补丁](./03_kernel_and_patches.md) — 为什么内核零补丁
- [U-Boot 教程卷](../../../tutorial/uboot/) — 启动链每一站的原理篇
- [镜像构建脚本](../../scripts/image_builder/build_imx6ull_image.sh.md) — 分区参数全表
