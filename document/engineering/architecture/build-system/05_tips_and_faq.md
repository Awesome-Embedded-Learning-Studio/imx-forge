---
title: 构建技巧与排错
---

# 构建技巧与排错

## 增量编译

只有内核支持 `--fast-build`，跳过 distclean 只编改过的文件：

```bash
./scripts/build_helper/build-linux.sh --fast-build
```

U-Boot 和 Buildroot 没有这个选项。U-Boot 每次 distclean；Buildroot 本身就是增量的，`.config` 在就直接 `make`，要重套 defconfig 加 `--reconfigure`。

## 改了配置之后

改内核或 U-Boot 的 `.config`，在输出目录里开 menuconfig 再增量编：

```bash
# 内核
cd out/linux
make ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- menuconfig
cd -
./scripts/build_helper/build-linux.sh --fast-build
```

```bash
# U-Boot
cd out/uboot
make ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- menuconfig
cd -
./scripts/build_helper/build-uboot.sh   # 会 distclean,.config 会丢,改完记得备份
```

U-Boot 那条要留意：distclean 会删 `.config`，所以 menuconfig 改完的结果得先存到 `third_party/uboot-mainline/configs/` 的 defconfig 里，否则下次构建就回去了。

Buildroot 的配置用专门的脚本：

```bash
./scripts/build_helper/buildroot_menuconfig.sh   # 开 menuconfig,存回 defconfig
```

## 单独编译设备树

```bash
# 内核设备树
make -C third_party/linux_mainline \
    ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
    O=../../out/linux dtbs

# U-Boot 设备树
make -C third_party/uboot-mainline \
    ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
    O=../../out/uboot dtbs
```

外挂驱动的设备树用 `scripts/driver_helper/build_driver.sh`，见 [driver_helper 手册](../../scripts/driver_helper/build_driver.sh.md)。

## 清理

```bash
# 单独清某个组件
rm -rf out/linux
rm -rf out/uboot
./scripts/build_helper/clean_buildroot.sh          # 保留 dl/ 与 .config
./scripts/build_helper/clean_buildroot.sh --all    # 连 dl/、.config 一起删

# 清 rootfs 同步目录
rm -rf out/release-latest/rootfs

# 归档现有产物,从头来
./scripts/release-all.sh    # 不带 --continue 会自动把 release-latest 挪到 release-<时间戳>/
```

## 常见报错

### arm-none-linux-gnueabihf-gcc: command not found

工具链没装或不在 PATH。先确认装了没：

```bash
ls /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-gcc
```

装了就加 PATH，见 [环境变量](./04_environment_and_outputs.md#path)。没装见 [工具链教程](../../../tutorial/start/01_start_from_toolchain.md)。

### check_host_dependencies 报缺包

```bash
sudo apt install \
    build-essential gcc make bc bison flex device-tree-compiler \
    python3 swig libssl-dev libgnutls28-dev libncurses-dev \
    python3-pyelftools imagemagick
```

`imagemagick` 是 logo 转换用的，脚本会单独检查。

### 编译到一半报错

先看完整错误，终端滚过去了去 `out/<组件>/` 下找日志。内核和 U-Boot 的日志直接在终端，Buildroot 有完整日志在 `out/release-latest/buildroot/buildmeter-full.log`。确认工具链版本（`arm-none-linux-gnueabihf-gcc --version`，项目在 GNU 15.2 上验证过），清掉 `out/<组件>` 重来。

### verify_build_artifacts 报文件缺失或架构不对

```bash
ls -la out/<组件>/
file out/<组件>/u-boot            # 或 vmlinux
readelf -h out/<组件>/u-boot | grep Machine   # 应该是 ARM
```

架构不对说明 `CROSS_COMPILE` 没生效，检查 PATH 里是不是混进了别的 `gcc`。

### Stage 3 过了但 rootfs 没更新

`--continue` 看 `rootfs/bin/busybox` 在不在就跳过 Stage 3。`clean_buildroot.sh` 不删这个文件，所以清完 buildroot 再 `--continue --stage 3` 会被跳。解决办法见 [构建流水线](./01_pipeline.md#continue-的跳过逻辑)。

### Logo 转换失败

```bash
convert --version                                      # ImageMagick 装了没
ls -la assets/logo/logo.png                            # 源文件在不在
convert assets/logo/logo.png -resize 800x480! -alpha off -depth 8 bmp3:test.bmp   # 手动跑一遍
```

Logo 源文件 2026-11 从 `document/logo/` 搬到了 `assets/logo/`，老脚本或老文档里的路径要改。

### Buildroot 报 duplicate filename 'xxx.patch'

上一次构建中断留下了乱的 stamp（`.stamp_patched` 比 `.stamp_extracted` 旧），make 认为要重新打补丁，补丁列表里已经有了。`clean_buildroot.sh` 后重来。

## 相关文档

- [构建流水线](./01_pipeline.md) — `--continue` 和输出目录的处理
- [环境变量与产物](./04_environment_and_outputs.md) — `out/` 里每个目录是什么
- [Buildroot 教程](../../../tutorial/buildroot/) — rootfs 构建的原理篇
