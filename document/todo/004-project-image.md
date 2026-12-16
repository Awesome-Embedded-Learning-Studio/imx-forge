---
id: "004"
title: "用 Buildroot 选装项目，重建镜像并验证改动"
category: content
priority: P1
status: draft
created: 2026-12-15
assignee: null
depends_on: ["002", "003"]
blocks: []
estimated_effort: epic
---

# 用 Buildroot 选装项目，重建镜像并验证改动

[回到教学待办](todo.md#首批教学待办) · [结课实验设计](curriculum.md#从单独运行到随系统启动) · [镜像交付的编写进度](imx-forge-教程目录.md#把项目装进镜像)

交给另一位读者一份新镜像，不再临时传程序和配置。他能查出运行的是哪一版应用，并用同一组输入证明自己的修改已经生效。

## Current Assets

[自定义软件包教程](../tutorial/buildroot/07_custom_package.md)用 `hello` 讲打包方法。[扩展目录][packages]已经接入 Buildroot，但 `Config.in` 只有占位选项，`external.mk` 尚未引入项目包。[启动流程教程](../tutorial/buildroot/08_init_system.md)可用于说明谁启动应用。

## Gaps

手动复制程序后能跑，不能证明换一张新卡仍能运行。现有 QEMU 开机检查只等登录提示符，[光照检查][als]直接读寄存器，两者都没有检查镜像里的小夜灯用了哪份配置。

## Scope

本草案选小夜灯作首包，再补一个可以单独运行的启动诊断工具。诊断工具显示内核版本、根设备参数和第一个用户进程。两个包同时安装时，另查小夜灯服务和最近一次采样。触摸画板保留为其他项目，不要求 Qt 或 CFDesktop 就绪。

## 交付顺序

1. 写《怎样把自己的应用装进系统镜像》。给小夜灯提供软件包选项、编译安装规则和默认配置。保留独立构建方法。
2. 加入启动脚本，交代设备未就绪时如何处理。回放模式必须标明样本来源。分别记录 Linux 启动后的服务行为和 U-Boot 是否需要人工引导。
3. 加入诊断工具。分别从干净目录构建只选小夜灯、只选诊断工具、同时选两个包的镜像。单选时还要查没有勾选的应用是否残留。
4. 改源码树里的默认阈值，重新构建软件包、根文件系统和镜像。禁止靠启动参数或启动后临时复制文件替代重建。

## Dependencies

依赖[可复建的基础系统](002-rebuild-system.md)和[能独立运行的小夜灯](003-nightlight.md)。诊断工具可先单独编写。正式版本号、发布流程和课程 PDF 仍在[原发布任务](todo.md#release-卫生)维护。

## Acceptance

- [ ] 交付三种选包配置、构建命令和各自的运行记录。两个项目都能单独使用，组合镜像中停掉服务后，诊断工具能报告变化。
- [ ] QEMU 里从镜像运行同一份样本 `80、120、150`。阈值从 100 改为 150 后，预期只有 120 的决定从灭变亮。换回旧配置，自动检查能识别结果不符。
- [ ] 板端从新镜像启动后不用手动启动应用。记录驱动就绪、服务首次采样和实际亮灭。缺设备时报错，不悄悄切换到模拟读数。
- [ ] 未参与实现的读者按同版教程复做，留下源码版本、配置差异、两份镜像校验值和改动前后的记录，分别写明模拟器和板端未覆盖的行为。

[packages]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/tree/6bddf1a/rootfs/buildroot
[als]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/qemu_helper/e2e-test.sh#L117-L121
