---
title: 内核与补丁
---

# 内核与补丁

## 内核只有一条轨

2026-09 之前项目同时维护 NXP 的 linux-imx 厂商树和上游主线两条轨。v7.2.9 在真板跑通、外设逐个验证之后，厂商轨“兜底”的意义没了，维护成本还在，于是删了。

现在：

- 内核源码只有 `third_party/linux_mainline`，pin 在 v7.2.9，**零补丁**
- 板级设备树在 `driver/device_tree/alpha-board/linux/`，构建时由 `copy_board_dts()` 拷进内核树的 `arch/arm/boot/dts/nxp/imx/`
- defconfig 从 `driver/device_tree/alpha-board/linux/imx6ull_mainline_defconfig.template` 生成，`prepare_defconfig()` 替换 `${FIRMWARE_DIR}` 等变量后写进 `arch/arm/configs/`

升级内核就是改子模块 gitlink 到新 tag，重跑流水线验证。没有补丁要重做。

## 补丁在哪

::: dir-tree patches/
- `uboot-mainline/` — U-Boot 板级补丁，`charlies_board.patch`
- `qemu/` — QEMU 外设模型补丁，编号 0001 到 0010 的 series
- `buildroot/` — buildroot 的包级修补，如 qt6shadertools 补 QT_HOST_PATH
- `uboot/` — 预留
:::

::: tip 内核没有补丁目录
`patches/` 下没有 `linux_mainline/`。看到老文档提 `patches/linux_mainline/` 的，那是 2026-10 之前的历史。
:::

## 改了源码之后怎么流转

改了源码之后的完整流程见 [补丁工作流](../patch-system/01_workflow.md)。一句话：子模块里 commit 到分支，`patch_maker.sh` 生成补丁，主仓库提交补丁文件，构建时打回去。

生成补丁用项目脚本，它按子模块当前分支和 `origin/HEAD` 的差异生成，自动命名：

```bash
./scripts/patch_maker.sh --submodule_path=uboot-mainline
# 产出 patches/uboot-mainline/uboot-mainline-<分支名>-<日期>.patch
```

应用补丁有两种触发方式：

| 方式 | 谁触发 | 行为 |
|------|-------|------|
| `apply_patches.sh <组件>` | 手动，或 CI 在 reset 之后 | 按**文件名排序只应用最新一个** `*.patch` |
| `release.sh` 的 `_release_apply_patch()` | `build-*.sh --release` | 同上，reset 到 gitlink 之后打 |

当前没有 `series` 机制。一个组件多个补丁要靠文件名排序，`apply_patches.sh` 只取最新的。QEMU 是例外，它的补丁按 `0001-` 到 `0010-` 编号，但走的是 `build-qemu.sh` 自己的逻辑，不是 `apply_patches.sh`。

## 为什么 U-Boot 有补丁内核没有

U-Boot 的板级支持（`imx6ull-14x14-evk-emmc.dts`、`mx6ull_aes_emmc_defconfig`）是上游没有的，必须改源码树。内核的板级差异全在设备树和 defconfig 里，这两个文件可以放在仓库外面构建时拷进去，不用动内核源码。所以内核能做到零补丁，U-Boot 做不到。

## 相关文档

- [补丁系统](../patch-system/) — 补丁命名、应用顺序、CI 里的处理
- [patch_maker.sh 手册](../../scripts/patch_maker.sh.md)
- [apply_patches.sh 手册](../../scripts/apply_patches.sh.md)
- [设备树指南](../../modules/device-tree-guide/) — 板级设备树怎么写
