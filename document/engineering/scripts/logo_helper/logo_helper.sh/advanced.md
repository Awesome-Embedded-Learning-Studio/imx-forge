---
title: logo_helper.sh · 扩展与最佳实践
---

# logo_helper.sh · 扩展与最佳实践

> 这是从 [logo_helper.sh](../logo_helper.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加水印

如果需要在Logo上添加水印：

```bash
# 修改convert命令
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -depth 8 \
    -pointsize 20 \
    -fill white \
    -gravity southeast \
    -annotate 0 'Build: $(date +%Y%m%d)' \
    bmp3:"$TEMP_PATH"
```

### 添加边框

如果需要添加边框：

```bash
convert "$INPUT_PATH" \
    -resize $((WIDTH-20))x$((HEIGHT-20))! \
    -bordercolor black \
    -border 10 \
    -alpha off \
    -depth 8 \
    bmp3:"$TEMP_PATH"
```

### 批量处理多个Logo

创建批量处理脚本：

```bash
#!/bin/bash
# batch_logo_convert.sh

SIZES=(
    "800x480"
    "1024x600"
    "480x272"
)

for size in "${SIZES[@]}"; do
    echo "Converting for $size..."
    ./scripts/logo_helper/logo_helper.sh "$size" \
        assets/logo/logo.png \
        "output/logo_$size.bmp"
done
```

### 自动验证颜色数量

```bash
# 转换后验证
COLORS=$(identify -format %k "$TARGET_PATH")
if [ "$COLORS" -gt 256 ]; then
    echo "Warning: Image has $COLORS colors, more than 256"
fi
```

### 集成到CI/CD

在GitHub Actions或GitLab CI中使用：

```yaml
# .github/workflows/build.yml
- name: Prepare Logo
  run: |
    sudo apt install -y imagemagick
    ./scripts/logo_helper/logo_helper.sh
```

## 相关文档

- [logo_helper.sh](../logo_helper.sh.md) — 回主页:概述、参数、用法
- [logo_helper.sh · 执行流程与设计](./execution.md)
- [logo_helper.sh · 故障排除](./troubleshooting.md)
