---
title: 环境搭建
---

# 开发环境配置

> **目标读者**：第一次搭环境的开发者　　**难度**：🟢 入门

四篇，按顺序做：

::: dir-tree engineering/development/environment-setup/ 按顺序
- `01_install.md` — 装依赖与工具链：系统要求、完整依赖清单、Arm 工具链、常用工具
- `02_debugging.md` — 调试环境：gdb 多架构、VSCode、串口
- `03_verify.md` — 环境验证：装完跑一遍确认能用
- `04_troubleshooting.md` — 排错：验证报错、工具链找不到、依赖冲突
:::

## 有 Docker 的话

不想手动装，`docker/` 下有现成的 Dockerfile，`docker/Dockerfile.cn` 配了国内镜像。用法见 [Docker 一键环境](../../../tutorial/start/06_docker_basics.md) 教程。

## 相关文档

- [工具链教程](../../../tutorial/start/01_start_from_toolchain.md) — 工具链是什么、为什么用这个版本
- [Docker 环境](../../../tutorial/start/06_docker_basics.md)
- [构建技巧与排错](../../architecture/build-system/05_tips_and_faq.md) — 构建阶段的报错
