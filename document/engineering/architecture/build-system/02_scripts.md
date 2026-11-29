---
title: 构建脚本一览
---

# 构建脚本一览

这篇是一张地图：哪个脚本管什么、谁调用谁、细节去哪看。每个脚本自己的参数表、输出样例和排错在 [scripts 卷](../../scripts/)，这里不重复。

## 调用关系

```mermaid
flowchart LR
    RA["release-all.sh"]
    BU["build-uboot.sh"]
    BL["build-linux.sh"]
    BB["build-buildroot.sh"]
    VR["varified_rootfs_ok.sh"]
    IB["build_imx6ull_image.sh"]
    LH["logo_helper.sh"]
    RL["lib/release.sh"]
    LG["lib/logging.sh"]
    PG["lib/progress.sh"]

    RA --> BU & BL & BB & VR & IB
    BU --> LH
    BU -. "--release" .-> RL
    BL -. "--release" .-> RL
    BU & BL & BB & IB --> LG
    BL & BB --> PG
```

实线是直接 `bash` 调用，虚线是只在 `--release` 模式下走。所有脚本都 `source` 日志库，图里省略了 Stage 4、5 对日志库的依赖。

## 入口与构建脚本

| 脚本 | 一句话 | 详细手册 |
|------|--------|---------|
| `scripts/release-all.sh` | 五个 Stage 的编排入口 | [release-all.sh](../../scripts/release-all.sh.md) |
| `scripts/build_helper/build-uboot.sh` | 交叉编译 U-Boot，产出 `u-boot-dtb.imx` | [build-uboot.sh](../../scripts/build_helper/build-uboot.sh.md) |
| `scripts/build_helper/build-linux.sh` | 编译主线内核，产出 `zImage` 与板级 `.dtb` | [build-linux.sh](../../scripts/build_helper/build-linux.sh.md) |
| `scripts/build_helper/build-buildroot.sh` | 用 Buildroot 出 rootfs 用户空间 | [build-buildroot.sh](../../scripts/build_helper/build-buildroot.sh.md) |
| `scripts/build_helper/buildroot_menuconfig.sh` | 对 buildroot 的 `.config` 开 menuconfig | [buildroot_menuconfig.sh](../../scripts/build_helper/buildroot_menuconfig.sh.md) |
| `scripts/build_helper/clean_buildroot.sh` | 清 buildroot 产物，默认保留 `dl/` 和 `.config` | [clean_buildroot.sh](../../scripts/build_helper/clean_buildroot.sh.md) |
| `scripts/build_helper/build-qemu.sh` | 编 QEMU 供 `run-qemu.sh` 用 | [build-qemu.sh](../../scripts/build_helper/build-qemu.sh.md) |
| `scripts/varified_rootfs_ok.sh` | Stage 4 的 rootfs 完整性校验 | [varified_rootfs_ok.sh](../../scripts/varified_rootfs_ok.sh.md) |
| `scripts/image_builder/build_imx6ull_image.sh` | Stage 5 的 SD/eMMC 镜像打包 | [build_imx6ull_image.sh](../../scripts/image_builder/build_imx6ull_image.sh.md) |

## 共享库

`scripts/lib/` 下的四个文件不是可执行脚本，由其他脚本 `source` 进来。

| 文件 | 提供什么 | 谁在用 |
|------|---------|-------|
| `logging.sh` | `log_info`、`log_error`、`log_warn`、`log_debug`、`log_cmd` 五个输出函数，加 `RED`、`GREEN` 等颜色变量。`log_debug` 只在 `DEBUG=1` 时输出 | 几乎所有脚本 |
| `release.sh` | `release_prepare` 和 `release_finalize`：reset 到 gitlink 锁定的 commit、打补丁、建 `release-*` 分支、写 `build_info.txt`。`SOURCE_DATE_EPOCH` 默认值 Linux 固定为 2021-01-01、U-Boot 取当前时间 | `build-uboot.sh`、`build-linux.sh` 的 `--release` 模式 |
| `progress.sh` | `forge_progress_enabled` 判断能不能开 buildmeter 进度条 | `build-linux.sh`、`build-buildroot.sh` |
| `driver_buildlib.sh` | 外挂驱动编译用的函数库：`build_driver_module`、`build_device_tree`、`clean_driver_artifacts` 等。自带一份日志函数，不依赖 `logging.sh` | `scripts/driver_helper/` 下的脚本 |

## 辅助脚本

| 脚本 | 一句话 | 详细手册 |
|------|--------|---------|
| `scripts/logo_helper/logo_helper.sh` | PNG 转 800x480 的 8 位 BMP，放进 U-Boot 源码树当启动 logo | [logo_helper.sh](../../scripts/logo_helper/logo_helper.sh.md) |
| `scripts/apply_patches.sh` | 给 `third_party/<组件>` 打 `patches/<组件>/` 下的补丁 | [apply_patches.sh](../../scripts/apply_patches.sh.md) |
| `scripts/patch_maker.sh` | 从子模块的分支改动生成补丁文件 | [patch_maker.sh](../../scripts/patch_maker.sh.md) |
| `scripts/server_helper/copy_to_tftp.sh` | 把内核、设备树、驱动部署到 TFTP 或 NFS | [copy_to_tftp.sh](../../scripts/server_helper/copy_to_tftp.sh.md) |
| `scripts/manual_mount_nfs.sh` | 板端通过 NFS 挂载开发机目录 | [manual_mount_nfs.sh](../../scripts/manual_mount_nfs.sh.md) |
| `scripts/init/env-init.sh` | 统一的主机依赖检查与环境初始化 | [env-init.sh](../../scripts/init/env-init.sh.md) |
| `scripts/build-pdf.sh` | 把 `document/` 渲染成整本 PDF | [build-pdf.sh](../../scripts/build-pdf.sh.md) |

## 配置文件在哪

| 配置 | 位置 |
|------|------|
| U-Boot defconfig | `third_party/uboot-mainline/configs/mx6ull_aes_emmc_defconfig` |
| U-Boot 设备树 | `third_party/uboot-mainline/arch/arm/dts/imx6ull-14x14-evk-emmc.dts` |
| 内核 defconfig 模板 | `driver/device_tree/alpha-board/linux/imx6ull_mainline_defconfig.template`（脚本替换变量后写进源码树） |
| 内核板级设备树 | `driver/device_tree/alpha-board/linux/`（脚本拷进源码树） |
| Buildroot defconfig | `rootfs/buildroot/configs/imx6ull_aes_defconfig` |
| Buildroot Qt6 fragment | `rootfs/buildroot/fragments/qt6.config` |
| Buildroot overlay | `rootfs/buildroot/overlay/` |

## 相关文档

- [构建流水线](./01_pipeline.md) — 这些脚本怎么被串起来
- [脚本内部流程](./03_build_flows.md) — 三个构建脚本逐步做什么
- [补丁系统](../patch-system/) — `apply_patches.sh` 和 `release.sh` 的补丁逻辑
