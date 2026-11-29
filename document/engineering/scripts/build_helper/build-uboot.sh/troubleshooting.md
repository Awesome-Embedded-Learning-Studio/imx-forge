---
title: build-uboot.sh · 故障排除
---

# build-uboot.sh · 故障排除

> 这是从 [build-uboot.sh](../build-uboot.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 故障排除

### 常见错误

#### 错误 1：缺少 swig

```
[ERROR] Missing dependencies: swig
```

**解决方法**：

```bash
sudo apt install swig
```

**说明**：swig 是 U-Boot 构建所需的工具，用于生成某些语言绑定。

#### 错误 2：缺少 pyelftools

```
[ERROR] Missing dependencies: python3-pyelftools
```

**解决方法**：

```bash
sudo apt install python3-pyelftools
```

**说明**：pyelftools 用于解析 ELF 文件，U-Boot 的某些构建脚本需要它。

#### 错误 3：设备树文件不存在

```
[ERROR] Device tree file not found: third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dts
```

**可能原因**：

1. U-Boot 子模块未初始化
2. 设备树名称不正确

**解决方法**：

```bash
# 初始化子模块
git submodule update --init --recursive

# 检查可用的设备树
ls third_party/uboot-mainline/arch/arm/dts/imx6ull*.dts
```

#### 错误 4：mkimage 格式检查失败

```
[ERROR] Build artifact verification failed
```

**可能原因**：

1. u-boot-dtb.imx 生成失败
2. mkimage 工具问题

**解决方法**：

```bash
# 手动检查 mkimage
./third_party/uboot-mainline/tools/mkimage -l out/uboot/u-boot-dtb.imx

# 手动重新生成
./third_party/uboot-mainline/tools/mkimage -A arm -O linux -T firmware \
    -C none -a 0x87800000 -e 0x87800000 -n "U-Boot" \
    -d out/uboot/u-boot.bin out/uboot/u-boot.imx
```

#### 错误 5：Logo 生成失败

```
[ERROR] Failed to generate logo
```

**解决方法**：

确保 Logo 文件存在：

```bash
ls -la assets/logo/logo.png
```

如果不存在，准备一个 800x480 的 PNG 文件。

## 相关文档

- [build-uboot.sh](../build-uboot.sh.md) — 回主页:概述、参数、用法
- [build-uboot.sh · 执行流程与设计](./execution.md)
- [build-uboot.sh · 扩展与最佳实践](./advanced.md)
