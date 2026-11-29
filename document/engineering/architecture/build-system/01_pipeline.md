---
title: 构建流水线
---

# 构建流水线

`release-all.sh` 把整条链分成五个串行 Stage，前一个的产物是后一个的输入。本文讲每个 Stage 做什么、产物去哪、`--continue` 怎么判断跳过。

## 五个 Stage

::: steps release-all.sh 的五个 Stage
- U-Boot | 编出 u-boot-dtb.imx
- Linux 内核 | 编出 zImage 和板级 dtb
- RootFS | buildroot 出用户空间
- RootFS 校验 | 缺文件即中止
- 镜像打包 | 出可烧录的 .img | output
:::

每个 Stage 调哪个脚本、完成标记是什么，见下面的表格。

| Stage | 调用脚本 | 完成标记（`--continue` 据此跳过） |
|-------|---------|--------------------------------|
| 1 | `build-uboot.sh --release` | `out/release-latest/uboot/u-boot-dtb.imx` |
| 2 | `build-linux.sh --release` | `out/release-latest/linux/arch/arm/boot/zImage` 与对应 `.dtb` |
| 3 | `build-buildroot.sh` | `out/release-latest/rootfs/bin/busybox` 可执行 |
| 4 | `varified_rootfs_ok.sh --rootfs-dir=…` | rootfs 完整性校验通过（失败即中止） |
| 5 | `build_imx6ull_image.sh` | `out/release-latest/images/imx6ull-aes-{emmc,sd}.img` |

## 命令行参数

| 参数 | 作用 | 默认 |
|------|------|------|
| `--fast-build` | 传给 Stage 2 的 `build-linux.sh`，跳过 distclean | 关 |
| `--boot-media M` | Stage 5 的镜像介质：`emmc`、`sd` 或 `both` | `emmc`（或环境变量 `DEFAULT_BOOT_MEDIA`） |
| `--continue` | 接着现有 `out/release-latest` 跑，已完成的 Stage 跳过 | 关 |
| `--stage N` | 只跑 Stage N（1 到 5） | 全部 |
| `--help` | 打印用法 | |

环境变量 `DEFAULT_DEVICE_TREE` 决定设备树名（默认 `imx6ull-aes`），影响 Stage 2 的 `.dtb` 路径校验、Stage 5 的镜像文件名和 `images/` 下的软链。

## 输出目录怎么处理

`release-all.sh` 启动时看 `out/release-latest/` 在不在：

- 不带 `--continue`，也不是只跑 Stage 4 或 5：把现有目录整个挪到 `out/release-<时间戳>/`，再新建空的
- 带 `--continue`：原地接着跑
- 只跑 Stage 4 或 5：不动目录，因为它们依赖前面的产物

## `--continue` 的跳过逻辑

每个 Stage 跑之前先查上表“完成标记”那一列。标记在就跳过，不在就跑。两个要注意的地方：

- Stage 3 的标记是 `rootfs/bin/busybox`。`clean_buildroot.sh` 只清 `buildroot/` 目录不动 `rootfs/`，所以清完直接 `--continue --stage 3` 会被跳过。这时要么不带 `--continue`，要么删掉 `rootfs/bin/busybox` 这个标记，要么直接调 `build-buildroot.sh` 绕开流水线
- Stage 5 的标记按 `--boot-media` 分别查，`both` 要两个镜像都在才算完成

## 子模块检查

启动时会检查本次要跑的 Stage 对应的 git 子模块是否初始化（U-Boot、Linux、Buildroot 三个在 `third_party/` 下），没初始化就报错退出，提示 `git submodule update --init --recursive <路径>`。

## 跑完之后

`images/` 下会建一组软链方便找文件：`u-boot-dtb.imx`、`zImage`、`<设备树>.dtb`，加上 Stage 5 产出的 `.img`、`.img.manifest` 和 `.img.sha256`。

要上板，NFS 挂 rootfs 用 `scripts/manual_mount_nfs.sh`，烧镜像见 [烧录卷](../../../tutorial/flash/)。

## 相关文档

- [release-all.sh 手册](../../scripts/release-all.sh.md) — 源码级说明
- [构建脚本一览](./02_scripts.md) — 每个 Stage 调用的脚本
- [脚本内部流程](./03_build_flows.md) — 三个构建脚本逐步做什么
