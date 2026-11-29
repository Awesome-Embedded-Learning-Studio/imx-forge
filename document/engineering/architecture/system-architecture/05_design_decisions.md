---
title: 设计决策
---

# 设计决策

几个影响仓库形态的决定，记下背景和理由，免得以后再问一遍为什么。

## 为什么用 Git 子模块管第三方源码

**背景**：内核 1GB+、U-Boot 几百 MB，还有 buildroot、QEMU、busybox。

| 方案 | 优点 | 缺点 |
|------|------|------|
| 直接复制进仓库 | 简单 | 仓库巨大，更新要手工搬 |
| 下载脚本 | 灵活 | 没有版本锁定，构建不可重现 |
| Git 子模块 | 精确锁 commit，各上游独立更新 | 学习成本，`git status` 会显示脏 |

**决定**：子模块，`.gitmodules` 里 `shallow = true` 省空间，`ignore = dirty` 让打完补丁后主仓库不显示脏。

**代价**：新人第一次 clone 完得记得 `git submodule update --init`，`release-all.sh` 启动时会检查并提示。

## 为什么输出目录独立在 out/

源码和产物分开，`out/` 整个 `.gitignore`。好处：

- 随时 `rm -rf out/<组件>` 从头来，不影响源码
- 不同组件输出到不同子目录，可以并行编
- 单独构建和流水线各有一套目录，互不干扰

## 为什么 rootfs 交给 Buildroot

**背景**：2026-10 之前是 `build-busybox.sh` 加 `varified_rootfs_ok.sh` 手搓 rootfs：编译 busybox、建目录骨架、写 fstab/inittab/rcS、`third_party_install/` 脚本装第三方库。

**问题**：

- 加一个库要手写安装脚本，`third_party_install/` 下每个 `.sh` 各管各的，出了问题没人知道哪个脚本动的手
- busybox 的配置和构建没锁版本，换个机器编出来的 rootfs 不一样
- 想加 Qt6 这种带依赖链的大件，手搓不动

**决定**：Buildroot 接管。`rootfs/buildroot/` 是 BR2_EXTERNAL 树，defconfig 锁所有包版本，`fragments/` 放可选功能（Qt6），`overlay/` 放要覆盖进 target 的文件，`post-build.sh` 做收尾。`varified_rootfs_ok.sh` 保留为 Stage 4 的校验闸门，不再负责构建。

**代价**：全量 buildroot 编一次要几分钟到几十分钟（带 Qt6 两到四小时），比手搓 busybox 慢。换来的可重现和可扩展值这个价。

## 为什么内核零补丁

见 [内核与补丁](./03_kernel_and_patches.md)。一句话：板级差异全在设备树和 defconfig，这两个文件能在构建时拷进去，不用动内核源码。

## 为什么 U-Boot 还留着补丁

U-Boot 的板级 defconfig 和 dts 是上游没有的文件，而且 U-Boot 的构建系统要求它们在源码树里。所以 `patches/uboot-mainline/charlies_board.patch` 把这两个文件加进去。

方向是向上游提 board support，合进去之后补丁就能删。

## 为什么 PDF 不走 VitePress

VitePress 能出站点但出不了排版好的 PDF。`build-pdf.sh` 用 pandoc 加 WeasyPrint 直接从 Markdown 渲染，带目录和章节分页。代价是 VitePress 的 Vue 组件在 PDF 里要剥壳，`build_pdf.py` 的预处理负责这件事，详见该脚本的注释。

## 相关文档

- [构建系统卷](../build-system/) — 流水线和脚本
- [补丁系统](../patch-system/) — 补丁机制的完整说明
- [Buildroot 教程卷](../../../tutorial/buildroot/) — rootfs 构建原理
