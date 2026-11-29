---
title: 构建系统分层
---

# 构建系统分层

构建系统的每个 Stage 细节在 [构建系统卷](../build-system/)，这篇只讲分层：脚本怎么按职责分三层，层与层怎么调用，环境变量从哪来到哪去。

## 三层

```mermaid
flowchart TD
    RA["入口层<br/>release-all.sh"] --> BU["构建层<br/>build-uboot.sh · build-linux.sh<br/>build-buildroot.sh · build-qemu.sh"]
    BU --> VR["校验与打包<br/>varified_rootfs_ok.sh · build_imx6ull_image.sh"]
    BU -.-> LIB["服务层 scripts/lib/<br/>logging · release · progress"]
    RA -.-> LIB
    VR -.-> LIB
```

构建层每个脚本的具体调用关系（谁 `source` 了什么、调了哪个外部命令）在下面的表格里，图不重复画。

入口层只有一个脚本。构建层每个组件一个脚本，参数统一（`--release`、`--fast-build`），输出目录由 `OUTPUT_DIR` 环境变量控制，入口层按 Stage 注入。服务层是不可执行的 `.sh`，被 `source`。校验与打包是流水线后两个 Stage。

## 脚本依赖表

| 脚本 | source 了什么 | 调了什么外部脚本 |
|------|-------------|---------------|
| `release-all.sh` | `logging.sh` | 五个 Stage 的脚本 |
| `build-uboot.sh` | `logging.sh`、`release.sh`（release 模式）、`env-init.sh` | `logo_helper.sh` |
| `build-linux.sh` | `logging.sh`、`release.sh`（release 模式）、`progress.sh` | 无 |
| `build-buildroot.sh` | `logging.sh`、`progress.sh` | buildroot 的 `make`、`merge_config.sh` |
| `varified_rootfs_ok.sh` | `logging.sh` | 无 |
| `build_imx6ull_image.sh` | `logging.sh` | `dd`、`mke2fs`、`sgdisk` |
| `build-qemu.sh` | `logging.sh` | 自己打 `patches/qemu/` 的 series |
| `driver_helper/*.sh` | `driver_buildlib.sh`（自带日志函数） | `dtc`、内核的 `make modules` |

## 环境变量的流转

```mermaid
flowchart LR
    SH["你的 shell"] -- "PATH 里要有工具链<br/>可选:DEBUG / SOURCE_DATE_EPOCH" --> RA["release-all.sh"]
    RA -- "export OUTPUT_DIR<br/>每个 Stage 不同" --> ST["build-*.sh"]
    RA -- "BUILDROOT_QT6 原样传" --> ST
    ST -- "ARCH / CROSS_COMPILE 写死<br/>NPROC 自动检测" --> MK["make"]
```

两个方向：你给脚本的（PATH、DEBUG、`BUILDROOT_QT6`、`DEFAULT_*`），脚本给子进程的（`OUTPUT_DIR`）。完整表格见 [环境变量](../build-system/04_environment_and_outputs.md)。

## 输出目录的两套

| 怎么跑 | 产物在 |
|-------|-------|
| 直接 `./scripts/build_helper/build-linux.sh` | `out/linux/` |
| 走 `./scripts/release-all.sh` | `out/release-latest/linux/` |

两套目录互不干扰。流水线跑的时候会归档已有的 `release-latest/`，不碰 `out/linux/` 这些单独构建的目录。

## 相关文档

- [构建系统卷](../build-system/) — 每个 Stage、每个脚本的细节
- [脚本手册卷](../../scripts/) — 每个脚本的参数表和输出样例
