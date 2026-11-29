---
title: logo_helper.sh · 故障排除
---

# logo_helper.sh · 故障排除

> 这是从 [logo_helper.sh](../logo_helper.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 故障排除

### 常见错误

#### 错误1：ImageMagick未安装

```
Error: ImageMagick (convert) not found.
Install with:
  sudo apt install imagemagick
```

**解决方法**：

```bash
sudo apt install imagemagick
```

**如果已经安装但仍报错**：

```bash
# 检查convert命令
which convert

# 如果没有，可能需要安装legacy工具
sudo apt install imagemagick-6.q16

# 或者检查是否是路径问题
export PATH=$PATH:/usr/local/bin
```

#### 错误2：输入PNG文件不存在

```
Error: Input PNG not found: /path/to/imx-forge/assets/logo/logo.png
```

**可能原因**：

1. Logo文件不存在
2. 路径错误
3. 从项目外调用但路径解析失败

**解决方法**：

```bash
# 检查文件是否存在
ls -la assets/logo/logo.png

# 如果不存在，创建默认Logo
mkdir -p assets/logo
# ... 复制或创建Logo文件

# 使用绝对路径
./scripts/logo_helper/logo_helper.sh 800x480 /absolute/path/to/logo.png
```

#### 错误3：ImageMagick权限限制

```
convert: attempt to perform an operation not allowed by the security policy `PDF' @ error/constitute.c/IsCoderAuthorized/426
```

**原因**：ImageMagick的安全策略限制了某些操作。

**解决方法**：

编辑 `/etc/ImageMagick-6/policy.xml`（或 `/etc/ImageMagick/policy.xml`）：

```xml
<!-- 找到这一行 -->
<policy domain="coder" rights="none" pattern="PDF" />

<!-- 修改为 -->
<policy domain="coder" rights="read|write" pattern="PDF" />

<!-- 或者添加 -->
<policy domain="path" rights="read|write" pattern="*" />
```

#### 错误4：BMP格式不符合U-Boot要求

**现象**：U-Boot编译或运行时Logo显示异常。

**排查方法**：

```bash
# 检查BMP格式
file third_party/uboot-mainline/tools/logos/denx.bmp

# 应该看到类似
# PC bitmap, Windows 3.x format, 800 x 480 x 8

# 检查BMP详细信息
identify third_party/uboot-mainline/tools/logos/denx.bmp
```

**期望输出**：

```
denx.bmp BMP 800x480 800x480+0+0 8-bit sRGB 256c 384KB 0.000u 0:00.000
```

#### 错误5：Logo显示变形

**现象**：Logo在LCD上显示变形。

**原因**：使用了强制尺寸调整（`!`参数）。

**解决方法**：

1. 保持原始比例：

```bash
# 修改脚本，去掉!
convert "$INPUT_PATH" -resize ${TARGET_SIZE} ...
```

2. 或者准备符合比例的源图片：

```bash
# 如果目标尺寸是800x480（5:3）
# 源图片也应该是5:3比例
```

3. 使用填充方式：

```bash
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE} \
    -background black \
    -gravity center \
    -extent ${TARGET_SIZE} \
    bmp3:"$TEMP_PATH"
```

#### 错误6：Logo颜色异常

**现象**：Logo显示但颜色不对。

**可能原因**：

1. **位深问题**：8位色彩不够

**解决方法**：

```bash
# 使用24位BMP
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -depth 24 \
    bmp3:"$TEMP_PATH"
```

2. **RGB顺序问题**：BMP默认是BGR顺序

**解决方法**：

```bash
# 转换时指定RGB顺序
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -depth 8 \
    -set colorspace RGB \
    bmp3:"$TEMP_PATH"
```

3. **调色板问题**：8位BMP使用调色板

**解决方法**：

```bash
# 优化色彩量化
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -colors 256 \
    -dither None \
    bmp3:"$TEMP_PATH"
```

### 调试技巧

#### 查看详细转换信息

```bash
# 添加 -verbose 参数
convert -verbose "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -depth 8 \
    bmp3:"$TEMP_PATH"
```

#### 检查中间结果

```bash
# 不删除临时文件，手动检查
# 注释掉脚本中的 rm -f "$TEMP_PATH"
# 然后检查
file .tmp.logo.bmp
identify .tmp.logo.bmp
```

#### 手动测试转换

```bash
# 测试不同参数
convert assets/logo/logo.png -resize 800x480! -alpha off -depth 8 test.bmp

# 检查结果
file test.bmp
ls -lh test.bmp
```

## 相关文档

- [logo_helper.sh](../logo_helper.sh.md) — 回主页:概述、参数、用法
- [logo_helper.sh · 执行流程与设计](./execution.md)
- [logo_helper.sh · 扩展与最佳实践](./advanced.md)
