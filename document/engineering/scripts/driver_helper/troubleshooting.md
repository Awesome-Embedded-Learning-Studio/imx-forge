---
title: 驱动排错手册
---

# 驱动排错手册

> **目标读者**：所有用户　　**难度**：🟡 中级
>
> **包含内容**：常见错误、解决方案、调试技巧、日志分析

驱动开发中碰到的错误按阶段分四类，每类一页。

## 按错误阶段查

- [编译错误](./troubleshooting/compile.md) — `build_driver.sh` 阶段：内核没配、工具链找不到、源码语法、设备树编译
- [部署与加载错误](./troubleshooting/deploy.md) — `deploy_driver.sh` 阶段和板端 `insmod`：目录不存在、权限、SSH、内核版本不匹配、缺符号
- [运行时错误](./troubleshooting/runtime.md) — 驱动跑了但不对：设备节点没建、驱动崩溃
- [调试技巧](./troubleshooting/debugging.md) — 详细日志、ftrace、日志分析方法

## 提 issue 时带上这些

- 发行版和内核版本（`uname -a`）
- 工具链版本（`arm-none-linux-gnueabihf-gcc --version`）
- 完整的报错输出
- `dmesg` 里相关的行
- 已经试过什么

## 相关文档

- [工作流程](./workflow.md) — 正常情况下怎么走
- [driver_helper 架构](./architecture/)
