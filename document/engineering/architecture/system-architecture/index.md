---
title: 系统架构
---

# 系统架构

这一卷讲 IMX-Forge 这个仓库是怎么组织的：目录各放什么、启动链从上电到 init 经过哪几步、组件从哪来、改了源码之后补丁怎么流转、构建系统怎么分层。

每篇 300 行上下。按顺序读，也可以直接跳到要看的那篇。

## 这一卷的内容

::: dir-tree architecture/system-architecture/ 按阅读顺序
- `01_repository_layout.md` — 顶层目录树、每个目录放什么、Git 子模块怎么管
- `02_boot_chain.md` — 上电 → BootROM → SPL → U-Boot → 内核 → rootfs，各组件版本与存储布局
- `03_kernel_and_patches.md` — 内核为什么只有主线一条轨，补丁怎么生成和应用
- `04_build_layers.md` — 构建系统的分层、脚本依赖、环境变量
- `05_design_decisions.md` — 几个关键决策的来龙去脉：为什么用子模块、为什么 out/ 独立、为什么 buildroot
:::

## 一张图看全貌

```mermaid
flowchart LR
    DEV["开发环境<br/>工具链 + 主机依赖"]
    SRC["third_party/<br/>子模块源码"]
    PCH["patches/<br/>对源码的改动"]
    DRV["driver/<br/>自研驱动 + 板级设备树"]
    BLD["scripts/<br/>构建流水线"]
    OUT["out/<br/>构建产物"]
    IMG["images/<br/>可烧录镜像"]

    DEV --> BLD
    PCH --> SRC
    SRC --> BLD
    DRV --> BLD
    BLD --> OUT --> IMG
```

源码不改直接提交，改动以补丁形式存在 `patches/`，构建时打回子模块。板级设备树不在补丁里，放 `driver/device_tree/`，构建时拷进内核树。这两条是理解整个仓库的关键。

## 相关文档

- [构建系统](../build-system/) — 流水线每个 Stage 的细节
- [补丁系统](../patch-system/) — 补丁的生成、应用、命名
