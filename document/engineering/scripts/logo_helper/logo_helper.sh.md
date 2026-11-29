# logo_helper.sh - Logo转换工具详解

## 这一页和子页

- 本页：概述、参数、用法、配置。
- [执行流程与设计](./logo_helper.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./logo_helper.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./logo_helper.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`logo_helper.sh` 是 IMX-Forge 项目中用于将 PNG 格式的 Logo 图片转换为 U-Boot 可用的 BMP 格式的辅助脚本。它简化了 Logo 图片的准备流程，自动化了图片格式转换、尺寸调整和文件部署等操作。

### 核心功能

- **自动格式转换**：将 PNG 图片转换为 BMP 格式（BMP3，8位深度）
- **尺寸调整**：强制调整图片到指定尺寸（不保持宽高比）
- **Alpha通道处理**：自动去除透明通道，确保BMP兼容性
- **自动部署**：将转换后的BMP文件直接复制到U-Boot源码的logos目录
- **参数验证**：检查依赖工具和输入文件是否存在
- **路径解析**：自动查找项目根目录，支持从任意位置调用

### 设计理念

这个脚本遵循"简单即美"的设计原则。它只做一件事：将PNG图片转换为U-Boot可以使用的BMP格式。

**为什么需要这个脚本**：

1. **U-Boot的Logo要求特殊**：U-Boot的 `bmp_logo` 工具对输入BMP格式有严格要求（必须是无压缩、特定位深的BMP）
2. **手动转换繁琐**：使用ImageMagick手动转换需要记住多个参数，容易出错
3. **自动化部署**：转换后直接放到U-Boot源码目录，省去手动复制的步骤
4. **开发效率**：开发阶段需要频繁调整Logo，自动化工具大大提高效率

### 在构建流程中的位置

::: steps logo 在构建里的位置
- 准备 | logo_helper.sh 把 assets/logo/logo.png 转成 denx.bmp
- 编译 | U-Boot 的 bmp_logo 工具把 BMP 变成 C 头文件，编进 u-boot.bin
- 运行 | U-Boot 启动时显示 logo
:::
### 依赖关系

`logo_helper.sh` 依赖三样：

- ImageMagick（`convert` 命令）
- Git（找项目根目录）
- Bash 4 以上

被调用方：`build-uboot.sh` 在构建 U-Boot 时自动调用；开发者调试 logo 时也可以手动跑。

## 使用方法

### 基本用法

```bash
# 使用默认参数（推荐）
./scripts/logo_helper/logo_helper.sh

# 指定输出尺寸
./scripts/logo_helper/logo_helper.sh 1024x600

# 完整自定义参数
./scripts/logo_helper/logo_helper.sh <尺寸> <输入PNG> <输出BMP>
./scripts/logo_helper/logo_helper.sh 800x480 custom/logo.png custom/output.bmp
```

### 命令行参数

| 位置参数 | 说明 | 默认值 | 示例 |
|---------|------|--------|------|
| `$1` | 目标BMP尺寸（宽x高） | `800x480` | `1024x600` |
| `$2` | 输入PNG文件路径（相对于项目根目录） | `assets/logo/logo.png` | `custom/mylogo.png` |
| `$3` | 输出BMP文件路径（相对于项目根目录） | `third_party/uboot-mainline/tools/logos/denx.bmp` | `custom/output.bmp` |

**注意**：
- 尺寸参数使用 `!` 强制调整，不保持宽高比
- 如果Logo比例与目标尺寸不符，图片会变形

### 环境变量

此脚本不使用环境变量配置。所有参数通过命令行传递。

## 配置选项

### 硬编码配置

脚本开头定义了默认配置：

```bash
TEMP_BMP=".tmp.logo.bmp"
TARGET_SIZE="${1:-800x480}"
INPUT_PNG="${2:-assets/logo/logo.png}"
TARGET_BMP="${3:-third_party/uboot-mainline/tools/logos/denx.bmp}"
```

### 默认路径说明

| 配置项 | 默认值 | 说明 |
|--------|--------|------|
| 临时文件 | `.tmp.logo.bmp` | 项目根目录的隐藏文件 |
| 目标尺寸 | `800x480` | 常见的7寸LCD分辨率 |
| 输入PNG | `assets/logo/logo.png` | 项目Logo目录 |
| 输出BMP | `third_party/uboot-mainline/tools/logos/denx.bmp` | U-Boot默认Logo位置 |

### 目录结构

::: dir-tree PROJECT_ROOT/
- `document/`
  - `logo/`
    - `logo.png` — 输入：源PNG文件
- `third_party/`
  - `uboot-mainline/`
    - `tools/`
      - `logos/`
        - `denx.bmp` — 输出：U-Boot Logo
- `scripts/`
  - `logo_helper/`
    - `logo_helper.sh` — 本脚本
- `.tmp.logo.bmp` — 临时文件（转换后删除）
:::

## 使用示例

### 基本用法

```bash
# 使用默认参数（800x480）
./scripts/logo_helper/logo_helper.sh
```

### 自定义尺寸

```bash
# 适配1024x600的10寸屏
./scripts/logo_helper/logo_helper.sh 1024x600

# 适配480x272的小屏
./scripts/logo_helper/logo_helper.sh 480x272
```

### 自定义输入输出

```bash
# 使用自定义PNG文件
./scripts/logo_helper/logo_helper.sh 800x480 my_custom_logo.png

# 完全自定义
./scripts/logo_helper/logo_helper.sh 800x480 assets/logo.png output/mylogo.bmp
```

### 在U-Boot构建中使用

```bash
# build-uboot.sh会自动调用此脚本
./scripts/build_helper/build-uboot.sh

# 输出示例
[INFO] Preparing logo...
==================== Logo Helper Parameters ====================
Parameter            Value
---------            -----
Target Size          800x480
Input PNG            /home/user/imx-forge/assets/logo/logo.png
Target BMP           /home/user/imx-forge/third_party/uboot-mainline/tools/logos/denx.bmp
==============================================================

Found PNG: /home/user/imx-forge/assets/logo/logo.png
Generated temporary BMP: .tmp.logo.bmp
Creating target directory: third_party/uboot-mainline/tools/logos
Copied to: third_party/uboot-mainline/tools/logos/denx.bmp
Cleaned up temporary file
third_party/uboot-mainline/tools/logos/denx.bmp: PC bitmap, Windows 3.x format, 800 x 480 x 8

==================== Convert Success! ====================
See third_party/uboot-mainline/tools/logos/denx.bmp to check!
==========================================================
```

### 输出示例

**成功执行**：

```
==================== Logo Helper Parameters ====================
Parameter            Value
---------            -----
Target Size          800x480
Input PNG            /home/charliechen/imx-forge/assets/logo/logo.png
Target BMP           /home/charliechen/imx-forge/third_party/uboot-mainline/tools/logos/denx.bmp
==============================================================

Found PNG: /home/charliechen/imx-forge/assets/logo/logo.png
Generated temporary BMP: .tmp.logo.bmp
Copied to: /home/charliechen/imx-forge/third_party/uboot-mainline/tools/logos/denx.bmp
Cleaned up temporary file
third_party/uboot-mainline/tools/logos/denx.bmp: PC bitmap, Windows 3.x format, 800 x 480 x 8

==================== Convert Success! ====================
See third_party/uboot-mainline/tools/logos/denx.bmp to check!
==========================================================
```

## BMP格式详解

### BMP文件结构

标准BMP文件由以下部分组成：
**BMP文件结构**

| 段 | 字段 | 说明 |
|----|------|------|
| 文件头（14 字节） | Magic Number | `'BM'`（0x4D42） |
| | File Size | 文件总大小 |
| | Reserved | 保留字段 |
| | Data Offset | 像素数据偏移 |
| 信息头（40 字节） | Header Size | 信息头大小 |
| | Width / Height | 图片宽高 |
| | Planes | 颜色平面数，总是 1 |
| | Bit Count | 每像素位数，8/16/24/32 |
| | Compression | 压缩方式，0 表示无压缩 |
| | Image Size | 像素数据大小 |
| | X/Y Pixels Per Meter | 分辨率 |
| | Colors Used | 使用的颜色数 |
| | Important Colors | 重要颜色数 |
| 调色板（仅 8 位） | 256 个 RGBQUAD | 每项 4 字节，索引到像素值 |
| 像素数据 | 从下到上存储 | BMP 是倒置的，每行 4 字节对齐 |

### 8位BMP的特点

1. **调色板**：256色的RGB值
2. **像素数据**：每个像素1字节，索引到调色板
3. **行对齐**：每行数据填充到4字节边界

### 验证BMP格式

```bash
# 检查文件头
hexdump -C third_party/uboot-mainline/tools/logos/denx.bmp | head -n 5

# 应该看到
# 00000000  42 4d ...                           <- BM魔数
```

## 与U-Boot的集成

### U-Boot Logo处理流程

```
denx.bmp
    ↓
tools/bmp_logo --gen-info
    ↓
include/bmp_logo.h (尺寸信息)
    ↓
tools/bmp_logo --gen-data
    ↓
include/bmp_logo_data.h (调色板和像素数据)
    ↓
编译进 common/bmp_logo.c
    ↓
链接进 u-boot.bin
    ↓
运行时显示在LCD上
```

### 相关配置选项

```kconfig
CONFIG_VIDEO=y
CONFIG_VIDEO_LOGO=y
CONFIG_BMP_8BPP=y
CONFIG_SPLASH_SCREEN=y
```

### 运行时显示

U-Boot启动时自动显示Logo：

```c
// common/lcd.c
static int lcd_display_bitmap(ulong bmp_image, int x, int y)
{
    // 读取BMP信息
    // 显示到LCD
}
```

## 相关文档

- [U-Boot构建脚本](../build_helper/build-uboot.sh.md) - 调用此脚本的构建脚本
- Logo和启动画面教程 - Logo配置详解
- LCD移植指南 - LCD显示配置
- U-Boot环境变量配置 - 环境变量设置
