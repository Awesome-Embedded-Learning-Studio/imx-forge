---
title: 补丁工作流
---

# 补丁工作流

从改子模块源码到补丁进仓库，再到构建时打回去，一圈是这样：

::: steps 从改源码到补丁进仓库
- 改源码 | 在 third_party/uboot-mainline/ 里改
- 提交到分支 | 子模块里 commit 到 feat-xxx
- 生成补丁 | patch_maker.sh 对比 origin/HEAD 出 .patch
- 主仓库提交 | 补丁文件进 git，子模块 gitlink 不动
- 打补丁 | apply_patches.sh 手动，或 release 模式自动
- 编译 | 构建脚本编打完补丁的源码
:::

注意最后一步：主仓库提交的是补丁文件，**子模块的 gitlink 指针不动**，还是指向上游 tag。源码树里你的 commit 只存在于本地分支，补丁文件才是进入版本控制的载体。

## 改源码

```bash
cd third_party/uboot-mainline
git checkout -b feat-my-board        # 从锁定的 tag 拉分支
# 改文件...
git add -A
git commit -m "board: add my board support"
```

分支名会进补丁文件名，起个有意义的。

## 生成补丁

```bash
./scripts/patch_maker.sh --submodule_path=uboot-mainline
```

脚本做的事：

1. 找到子模块目录，确认是 git 仓库
2. 找默认分支（`origin/HEAD`，找不到试 `main` 或 `master`）
3. 对比当前分支和默认分支，`git format-patch` 生成补丁
4. 写到 `patches/<子模块名>/<子模块名>-<分支名>-<日期>.patch`

当前分支等于默认分支时什么都不生成。补丁内容是 `git format-patch` 的标准格式，带 `From:`、`Subject:`、`Signed-off-by:` 这些头，可以直接拿去向上游提。

## 应用补丁

手动：

```bash
./scripts/apply_patches.sh uboot-mainline
```

脚本按文件名排序，**只应用最新的一个** `*.patch`。用 `git apply --3way`，失败时给出排查提示（见 [排错](./03_troubleshooting.md)）。

自动：`build-uboot.sh --release` 会调 `release.sh`，reset 到 gitlink 之后自动打，见 [构建中的补丁流程](./02_in_build.md)。

## 补丁目录

::: dir-tree patches/
- `uboot-mainline/` — U-Boot 板级补丁
  - `charlies_board.patch` — 加 imx6ull-aes.dts、imx6ull-aes.dtsi、mx6ull_aes_emmc_defconfig 三个文件
- `qemu/` — QEMU 外设模型补丁
  - `0001-hw-arm-fsl-imx6ul-stub-the-remaining-AIPS-address-ho.patch`
  - `0002-...` 到 `0010-...` — FlexCAN、PWM、AP3216C、ICM20608、GT911、WM8960 等
- `buildroot/` — buildroot 包级修补
  - `buildroot-qt6shadertools-qt-host-path-20261129.patch` — 给 qt6shadertools 补 QT_HOST_PATH
- `uboot/` — 预留，当前空
:::

## 命名

`patch_maker.sh` 生成的是 `<子模块名>-<分支名>-<日期>.patch`，自动的，不用管。

手工维护的补丁（QEMU 的 series、buildroot 的包修补）按各自约定：

| 目录 | 约定 | 原因 |
|------|------|------|
| `qemu/` | `NNNN-<描述>.patch`，四位序号 | `build-qemu.sh` 按序号顺序打，有依赖关系 |
| `buildroot/` | `buildroot-<包名>-<描述>-<日期>.patch` | 一个包一个文件，描述里带包名好找 |

## 多个补丁怎么办

`apply_patches.sh` 只取最新一个，所以**一个组件同时只能有一份补丁生效**。U-Boot 现在就是这样，所有板级改动合成一份。

QEMU 是例外：`build-qemu.sh` 自己按序号打 series，不走 `apply_patches.sh`。

如果以后 U-Boot 补丁也要拆多份，得给 `apply_patches.sh` 加 series 支持。这是 [系统架构 · 设计决策](../system-architecture/05_design_decisions.md) 里提过的待办。

## 相关文档

- [构建中的补丁流程](./02_in_build.md) — `--release` 模式怎么自动打
- [补丁排错](./03_troubleshooting.md)
- [patch_maker.sh 手册](../../scripts/patch_maker.sh.md) — 参数全表
