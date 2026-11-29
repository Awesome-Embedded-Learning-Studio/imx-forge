---
title: 补丁排错
---

# 补丁排错

补丁打不上，终端会看到这样的输出：

```
应用: charlies_board.patch (共 1 个补丁，仅应用最新)
error: patch failed: arch/arm/dts/imx6ull-aes.dts:1
error: arch/arm/dts/imx6ull-aes.dts: does not exist
  ✗ 失败: charlies_board.patch

补丁没有打上，后续构建会缺补丁引入的项目自有文件。
常见原因：
  a) 子模块不在仓库锁定的 commit 上（patch 基准漂移）；
  b) 此前用旧方式打过补丁（文件只在工作区、未进暂存区），--3way 会拒绝重打。
```

两种原因对应两种修法。

## 子模块偏离了锁定的 commit

补丁是基于主仓库 gitlink 指向的那个 tag 生成的。子模块被 checkout 到别的 commit，文件内容对不上，补丁就打不上。

```bash
git submodule status third_party/uboot-mainline
#  +7e2b5c0... 第三方  前缀 + 表示偏离了
#   7e2b5c0... 第三方  前缀空格表示一致
```

前缀是 `+` 就回到锁定 commit：

```bash
git submodule update third_party/uboot-mainline
./scripts/apply_patches.sh uboot-mainline
```

## 工作区有打了一半的补丁

上次打补丁中途失败，或者手动改过源码树。`git apply --3way` 看到目标文件已经存在但没在暂存区，拒绝重打。

```bash
git -C third_party/uboot-mainline status --short
#  ?? arch/arm/dts/imx6ull-aes.dts      ← 补丁要新建的文件已经在工作区
```

清掉重来：

```bash
git -C third_party/uboot-mainline checkout -- .
git -C third_party/uboot-mainline clean -fdx
./scripts/apply_patches.sh uboot-mainline
```

`clean -fdx` 会删源码树里所有未跟踪的文件，包括你自己放进去的。先确认没有要留的。

## 补丁本身要更新

上游 tag 升了，或者 `driver/device_tree/` 里的板级文件改了，补丁内容跟着变。在子模块里基于新 tag 重做改动，再跑 `patch_maker.sh` 生成新补丁：

```bash
cd third_party/uboot-mainline
git checkout -b feat-board-v2 v2026.10       # 新 tag
git cherry-pick <老分支的 commit>              # 或者手动重做
cd ../..
./scripts/patch_maker.sh --submodule_path=uboot-mainline
ls patches/uboot-mainline/
#  uboot-mainline-feat-board-v2-20261129.patch  ← 新的
#  charlies_board.patch                        ← 老的,手动维护的
```

`apply_patches.sh` 按文件名排序取最新。`charlies_board.patch` 排在 `uboot-mainline-...` 前面，所以新的会生效。确认没问题后把老的删了，别让目录里堆两份。

## release 模式下的补丁失败

`build-*.sh --release` 走 `release.sh`，reset 之后打补丁失败会直接退出。看前面的日志找 `Applying patch:` 那行，确认是哪个文件。修法同上，但注意 reset 已经跑过了，源码树已经是干净的，直接修补丁或子模块指针就行。

## 相关文档

- [补丁工作流](./01_workflow.md) — 怎么生成和更新补丁
- [构建中的补丁流程](./02_in_build.md) — release 模式的 reset 逻辑
