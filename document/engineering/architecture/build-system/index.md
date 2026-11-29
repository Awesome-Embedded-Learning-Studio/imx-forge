---
title: 构建系统
---

# 构建系统

IMX-Forge 的构建系统是一组 Bash 脚本，把 U-Boot、Linux 内核、Buildroot 根文件系统和镜像打包串成一条可重复的流水线。这一卷讲它怎么组织、每个脚本管什么、出了问题去哪查。

每篇 300 行上下，按顺序读，也可以直接跳到要看的那篇。

## 这一卷的内容

::: dir-tree architecture/build-system/ 按阅读顺序
- `01_pipeline.md` — 五个 Stage 的串行流程、产物去向、`--continue` 的跳过逻辑
- `02_scripts.md` — 构建脚本一览表与共享库，每个脚本的细节链接到 scripts 卷
- `03_build_flows.md` — U-Boot、Linux、Buildroot 三个脚本的内部流程图
- `04_environment_and_outputs.md` — 环境变量、`out/` 目录结构、烧录文件
- `05_tips_and_faq.md` — 增量编译、单独编设备树、清理，以及常见报错
:::

## 三十秒版本

```bash
./scripts/release-all.sh                    # 全量:U-Boot → 内核 → rootfs → 校验 → 镜像
./scripts/release-all.sh --continue         # 接着上次跑,已完成的 Stage 跳过
./scripts/release-all.sh --stage 3          # 只跑某一个 Stage
BUILDROOT_QT6=1 ./scripts/release-all.sh --continue --stage 3   # rootfs 带 Qt6
```

产物全在 `out/release-latest/`，要烧的文件在它下面的 `images/`。

## 从哪开始

- 第一次接触，先读 [01_pipeline.md](./01_pipeline.md) 知道整条链长什么样
- 要改某个脚本，去 [02_scripts.md](./02_scripts.md) 找到它，再跳到 scripts 卷的详细手册
- 构建报错，直接翻 [05_tips_and_faq.md](./05_tips_and_faq.md)
- 想知道脚本内每一步在干什么，看 [03_build_flows.md](./03_build_flows.md) 的流程图

## 相关文档

- [release-all.sh](../../scripts/release-all.sh.md) — 流水线入口脚本的手册
- [补丁系统](../patch-system/) — `--release` 模式下补丁怎么打
- [构建目录结构教程](../../../tutorial/build/01_out_directory_structure.md) — 面向使用者的 `out/` 说明
