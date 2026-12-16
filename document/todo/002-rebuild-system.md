---
id: "002"
title: "从源码复建基础系统，提供同版试跑包"
category: content
priority: P1
status: draft
created: 2026-12-15
assignee: null
depends_on: []
blocks: ["001", "004"]
estimated_effort: epic
---

# 从源码复建基础系统，提供同版试跑包

[回到教学待办](todo.md#首批教学待办) · [课程里的系统替换实验](curriculum.md#换掉正在运行的系统) · 编写进度：[启动日志](imx-forge-教程目录.md#沿着日志看系统启动) / [系统复建](imx-forge-教程目录.md#从源码复建基础系统)

维护者先构建一版能启动的系统，初学者拿它试跑。等读者自己学会构建，再用第一次登录时的记录辨认新内核和新设备树。

## Current Assets

- [完整构建脚本说明](../engineering/scripts/release-all.sh.md)和 [SD 卡实验](../tutorial/flash/09_sd_card_flashing.md)已有分步材料。构建脚本默认选择 eMMC，做 SD 卡镜像要显式选择 `--boot-media sd`。
- [自动构建的启动步骤][ci]显式传入内核、设备树和根文件系统镜像。[已有构建记录][run]验证到 QEMU 登录提示符。
- [内核配置](../tutorial/kernel/06_defconfig_customize.md)、[设备树编译](../tutorial/kernel/08_dts_build_boot.md)与 [Buildroot 首次构建](../tutorial/buildroot/02_first_build.md)可供备课。

## Gaps

[快速开始](../QUICK_START.md)的分步示例还引用已移除的 `build-busybox.sh`，启动示例仍有 U-Boot 2025.04 和 Linux 6.12.3。完整构建把内核放在 `out/release-latest/linux`，[模拟器脚本][qemu]默认却从 `out/linux` 取文件。两处都有旧文件时，启动成功也不能说明运行的是刚编的版本。

## Scope

只维护本仓上游 U-Boot、主线 Linux 和 Buildroot 的组合。首批交付阿尔法板 SD 卡镜像和 QEMU 直启文件。eMMC 另记实测情况，历史厂商版本只作对照。应用、桌面和全部外设测试不作为试跑包的前置。

## 准备顺序

1. 从干净目录构建一次。记录主仓与子模块提交、工具链、配置、镜像校验值，逐条核对快速开始的现行命令。把旧版日志移到带版本的对照段。
2. 分别准备 SD 卡整盘镜像和 QEMU 所需的 `zImage`、`imx6ull-aes.dtb`、`rootfs.ext4`。给出配套模拟器的版本、获取方式、校验方法和不依赖临时构建附件的下载入口。
3. 核对 `root=`。板端 SD 镜像用第二分区，模拟器用没有分区表的文件系统镜像。附上实际加载路径与根挂载记录。
4. 保留一份未修改的启动记录。先只替换带版本后缀的内核，恢复后再只替换改过 `model` 的设备树。每轮都说明怎样回到原版。

## Dependencies

这项可独立开工。制作者需要先有同版启动文件，读者可以先用成品，之后再学复建。没有开发板时先核对电脑构建和模拟器，板端验收留空并说明缺什么。

## Acceptance

- [ ] 另一位维护者能按同版说明从源码构建，不需要作者目录里的旧文件。记录实际工具链和配置，区分当前流程与旧版示例。
- [ ] 两套试跑材料各有文件清单、校验值和获取入口。用空目录复做时，启动命令不会隐式使用另一套内核。
- [ ] 阿尔法板 SD 卡完成一次断电后启动，日志可辨认 U-Boot、内核、根挂载和第一个用户进程，写明是否人工引导。
- [ ] QEMU 直启的日志能对应到同批文件，说明它没有经过 U-Boot。能进入登录提示符，不据此推断外设可用。
- [ ] 只换内核时 `uname -r` 显示新后缀。只换设备树时 `/proc/device-tree/model` 改变，内核版本不变。保留每轮对照记录。

[ci]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/.github/workflows/ci-full.yml#L344-L369
[run]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/actions/runs/46277829666
[qemu]: https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/6bddf1a/scripts/qemu_helper/run-qemu.sh#L79-L86
