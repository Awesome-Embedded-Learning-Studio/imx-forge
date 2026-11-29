---
title: build-uboot.sh · 扩展与最佳实践
---

# build-uboot.sh · 扩展与最佳实践

> 这是从 [build-uboot.sh](../build-uboot.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加新的板型支持

要支持新的板型：

1. 在 U-Boot 源码中创建新的 defconfig 和设备树
2. 修改脚本中的配置变量

```bash
# 编辑脚本
vim scripts/build_helper/build-uboot.sh

# 修改这些行
DEFCONFIG=my_board_defconfig
DEFAULT_DEVICE_TREE="imx6ull-my-board"
```

### 修改 Logo 尺寸

如果需要不同的 Logo 尺寸：

```bash
# 编辑脚本，找到这一行
"${SCRIPT_DIR}/../logo_helper/logo_helper.sh" 800x480 assets/logo/logo.png third_party/uboot-mainline/tools/logos/denx.bmp

# 修改尺寸参数
"${SCRIPT_DIR}/../logo_helper/logo_helper.sh" 1024x600 assets/logo/logo.png third_party/uboot-mainline/tools/logos/denx.bmp
```

### 禁用 Logo

如果不需要 Logo，可以注释掉 Logo 准备部分：

```bash
# 准备 logo before build
# log_info "Preparing logo..."
# "${SCRIPT_DIR}/../logo_helper/logo_helper.sh" 800x480 assets/logo/logo.png third_party/uboot-mainline/tools/logos/denx.bmp
```

## 相关文档

- [build-uboot.sh](../build-uboot.sh.md) — 回主页:概述、参数、用法
- [build-uboot.sh · 执行流程与设计](./execution.md)
- [build-uboot.sh · 故障排除](./troubleshooting.md)
