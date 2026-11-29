---
title: 构建脚本内部流程
---

# 构建脚本内部流程

三个构建脚本各有一套“检查 → 配置 → 编译 → 验证”的骨架，细节不同。图按脚本 `main()` 的真实顺序画，函数名就是源码里的名字，方便对着看。

## U-Boot：build-uboot.sh

::: steps build-uboot.sh 从进到出
- 预检查 | 主机依赖、工具链、设备树、defconfig 四道关
- Logo | logo_helper.sh 转 BMP 塞进源码树
- distclean | 清 out/uboot
- 配置 | make DEFCONFIG 出 .config
- 编译 | make -j
- 验证 | 四个产物逐个查，架构、大小、格式
- 收尾 | 失败就 exit 1；release 模式写 build_info.txt | opt
:::

`--release` 的两个函数来自 [lib/release.sh](../../scripts/lib/release.sh.md)。U-Boot 没有 `--fast-build`，每次都 distclean。

## Linux：build-linux.sh

::: steps build-linux.sh 从进到出
- 预检查 | 主机依赖、工具链
- distclean | 清 out/linux；--fast-build 跳过这步 | opt
- 生成 defconfig | 从模板替换变量后写进源码树
- 拷板级设备树 | 从 driver/device_tree/alpha-board/ 拷进去
- 配置 | make DEFCONFIG
- 编译 | make zImage dtbs -j
- modules_prepare | 给外挂驱动准备符号表，软链 Module.symvers
- 验证 | vmlinux 架构、zImage、板级 dtb、.config
:::

`prepare_defconfig` 和 `copy_board_dts` 放在 distclean 之后，是因为两个动作都往源码树里写文件，reset 之后重拷自愈，所以 release 模式的 reset 不影响它们。`modules_prepare` 是给外挂驱动编译准备的：Linux 6.4 以后只在 `make modules` 时产出 `vmlinux.symvers`，外挂 `.ko` 要的 `Module.symvers` 得靠软链补上。

## Buildroot：build-buildroot.sh

::: steps build-buildroot.sh 从进到出
- 套 defconfig | imx6ull_aes_defconfig；已有 .config 就复用
- 工具链路径 | 按 PATH 里 gcc 的真实位置写进 .config，olddefconfig 规范化
- 合 Qt6 | --with-qt6 时合 fragments/qt6.config | opt
- 编译 | make -j，全量日志 tee 到 buildmeter-full.log
- 同步 | target/ 拷到 out/release-latest/rootfs/ | output
:::

工具链路径那一步是因为 defconfig 里写死了 `/opt/arm-gnu-toolchain`（CI 容器的位置），本地脚本按 PATH 里 `arm-none-linux-gnueabihf-gcc` 的真实位置反推，换机器不用改 defconfig。Kconfig 不认 `make BR2_X=Y` 这种命令行覆盖，所以用 sed 改 `.config` 再 `olddefconfig` 规范化。

Qt6 全模块要编 2 到 4 小时，所以默认不含。`--with-qt6` 和环境变量 `BUILDROOT_QT6=1` 等价，走流水线时用后者，`release-all.sh` 会原样传给 Stage 3。

## 相关文档

- [构建流水线](./01_pipeline.md) — 这三个脚本怎么被 release-all.sh 串起来
- [构建脚本一览](./02_scripts.md) — 每个脚本的参数表链接
