---
title: 补丁系统
---

# 补丁系统

子模块源码不改直接提交，改动以补丁形式放在 `patches/`，构建时打回源码树。这一卷讲补丁怎么生成、怎么应用、出了问题怎么查。

每篇 300 行上下。

## 这一卷的内容

::: dir-tree architecture/patch-system/ 按阅读顺序
- `01_workflow.md` — 从改源码到补丁进仓库的完整流程，`patch_maker.sh` 和 `apply_patches.sh` 的用法
- `02_in_build.md` — `--release` 模式下 `release.sh` 怎么 reset、建分支、打补丁，为什么 U-Boot 和 Linux 的处理不同
- `03_troubleshooting.md` — 补丁打不上时的排查步骤
:::

## 现状一句话

| 组件 | 有没有补丁 | 在哪 |
|------|----------|------|
| U-Boot | 有，一份 | `patches/uboot-mainline/charlies_board.patch` |
| QEMU | 有，series 编号 0001 到 0010 | `patches/qemu/` |
| Buildroot | 有，包级修补 | `patches/buildroot/` |
| Linux 内核 | **没有** | 板级设备树和 defconfig 在 `driver/device_tree/`，构建时拷入 |

内核为什么零补丁见 [内核与补丁](../system-architecture/03_kernel_and_patches.md)。

## 三十秒版本

```bash
# 改完子模块源码,在子模块里 commit 到分支后:
./scripts/patch_maker.sh --submodule_path=uboot-mainline

# 生成 patches/uboot-mainline/uboot-mainline-<分支>-<日期>.patch
# 手动打补丁(或让 release 模式自动打):
./scripts/apply_patches.sh uboot-mainline
```

## 相关文档

- [patch_maker.sh 手册](../../scripts/patch_maker.sh.md)
- [apply_patches.sh 手册](../../scripts/apply_patches.sh.md)
- [lib/release.sh 手册](../../scripts/lib/release.sh.md)
