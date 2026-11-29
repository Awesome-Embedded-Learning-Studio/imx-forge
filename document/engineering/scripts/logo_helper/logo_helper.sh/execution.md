---
title: logo_helper.sh · 执行流程与设计
---

# logo_helper.sh · 执行流程与设计

> 这是从 [logo_helper.sh](../logo_helper.sh.md) 拆出来的子页。脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。

## 执行流程

### 总体架构

脚本的执行流程可以分为以下几个阶段：

::: steps logo_helper.sh 从进到出
- 解析参数 | 尺寸、输入 PNG、输出 BMP，都有默认值
- 预检查 | ImageMagick 装了没，源文件在不在
- 转换 | convert 缩放到 800x480、去 alpha、8 位、BMP3
- 部署 | 拷到 U-Boot 源码树的 tools/logos/denx.bmp
- 收尾 | 删临时文件，验输出
:::
### 函数详解

#### find_repo_root()

**作用**：自动查找Git仓库根目录。

**实现方式**：

```bash
find_repo_root() {
    local dir="$PWD"
    while [ "$dir" != "/" ]; do
        if [ -f "$dir/.git" ] || [ -d "$dir/.git" ] || git -C "$dir" rev-parse --git-dir >/dev/null 2>&1; then
            echo "$dir"
            return 0
        fi
        dir="$(dirname "$dir")"
    done
    return 1
}
```

**工作原理**：

1. 从当前目录开始
2. 检查当前目录是否是Git仓库根目录（存在 `.git` 文件或目录）
3. 如果不是，向上移动到父目录
4. 重复直到找到根目录或到达文件系统根目录

**为什么需要这个函数**：

- 脚本可以从项目任意位置调用
- 路径参数可以相对于项目根目录，便于使用
- 避免硬编码绝对路径

#### 参数解析

脚本使用位置参数直接获取配置：

```bash
TARGET_SIZE="${1:-800x480}"
INPUT_PNG="${2:-assets/logo/logo.png}"
TARGET_BMP="${3:-third_party/uboot-mainline/tools/logos/denx.bmp}"
```

**参数说明**：

- `${1:-default}`：使用第一个参数，如果为空则使用默认值
- `:-` 语法：Bash参数扩展，提供默认值

#### 参数打印

脚本在开始转换前会打印参数表格：

```
==================== Logo Helper Parameters ====================
Parameter            Value
---------            -----
Target Size          800x480
Input PNG            /path/to/imx-forge/assets/logo/logo.png
Target BMP           /path/to/imx-forge/third_party/uboot-mainline/tools/logos/denx.bmp
==============================================================
```

**好处**：

- 让用户确认参数是否正确
- 便于调试问题
- 清晰显示绝对路径

#### 依赖检查

**ImageMagick检查**：

```bash
if ! command -v convert >/dev/null 2>&1; then
    echo "Error: ImageMagick (convert) not found."
    echo "Install with:"
    echo "  sudo apt install imagemagick"
    exit 1
fi
```

**检查方式**：

- `command -v convert`：检查命令是否存在
- `>/dev/null 2>&1`：丢弃输出
- `!`：取反，不存在时执行then块

**输入文件检查**：

```bash
if [ ! -f "$INPUT_PATH" ]; then
    echo "Error: Input PNG not found: $INPUT_PATH"
    exit 1
fi
```

**检查内容**：

- 文件是否存在
- 是否是普通文件（不是目录）

#### do_convert()

**作用**：使用ImageMagick转换图片格式。

**执行的命令**：

```bash
convert "$INPUT_PATH" \
    -resize ${TARGET_SIZE}! \
    -alpha off \
    -depth 8 \
    bmp3:"$TEMP_PATH"
```

**参数解释**：

| 参数 | 说明 |
|------|------|
| `-resize ${TARGET_SIZE}!` | 调整尺寸到指定大小，`!`表示强制调整，不保持宽高比 |
| `-alpha off` | 去除透明通道（Alpha channel） |
| `-depth 8` | 设置位深为8位（256色） |
| `bmp3:` | 输出为BMP3格式 |

**为什么使用这些参数**：

- `-resize ...!`：确保输出尺寸精确匹配，U-Boot的Logo显示需要精确尺寸
- `-alpha off`：BMP格式不支持透明通道，必须去除
- `-depth 8`：U-Boot的bmp_logo工具支持8位BMP
- `bmp3:`：确保输出标准BMP格式

#### ensure_target_dir()

**作用**：确保目标目录存在。

**实现方式**：

```bash
TARGET_DIR="$(dirname "$TARGET_PATH")"
if [ ! -d "$TARGET_DIR" ]; then
    echo "Creating target directory: $TARGET_DIR"
    mkdir -p "$TARGET_DIR"
fi
```

**设计细节**：

- `dirname`：提取路径中的目录部分
- `mkdir -p`：递归创建目录，如果父目录不存在也会创建

#### copy_to_target()

**作用**：将转换后的BMP文件复制到目标位置。

**实现方式**：

```bash
cp "$TEMP_PATH" "$TARGET_PATH"
echo "Copied to: $TARGET_PATH"
```

**为什么需要复制**：

- 临时文件在项目根目录
- 目标文件在U-Boot源码目录
- 使用临时文件是为了避免转换失败时覆盖原有文件

#### cleanup_temp_file()

**作用**：清理临时文件。

**实现方式**：

```bash
rm -f "$TEMP_PATH"
echo "Cleaned up temporary file"
```

**设计考虑**：

- `-f`：强制删除，文件不存在也不报错
- 只清理自己的临时文件，不删除其他文件

#### verify_output()

**作用**：验证输出文件。

**实现方式**：

```bash
file "$TARGET_PATH"
```

**输出示例**：

```
third_party/uboot-mainline/tools/logos/denx.bmp: PC bitmap, Windows 3.x format, 800 x 480 x 8
```

**为什么需要验证**：

- 确认文件确实是BMP格式
- 确认尺寸正确
- 确认位深正确

## 设计决策说明

### 为什么使用BMP格式而不是PNG

U-Boot使用BMP格式的原因：

1. **解析简单**：BMP是简单的位图格式，不需要复杂的解码库
2. **内存效率**：嵌入式系统资源有限，BMP可以直接显示
3. **历史原因**：BMP是Windows标准格式，工具支持成熟

**为什么不直接用PNG**：

- PNG需要zlib解压库
- PNG解码代码量大
- 对于简单的Logo，BMP已经足够

### 为什么强制调整尺寸（使用!）

脚本使用 `-resize ${TARGET_SIZE}!` 强制调整尺寸：

```bash
convert "$INPUT_PATH" -resize ${TARGET_SIZE}! ...
```

**为什么不保持宽高比**：

1. **精确控制**：LCD显示需要精确的像素尺寸
2. **简化处理**：不需要考虑黑边填充
3. **符合预期**：开发者明确知道输出尺寸

**如果希望保持比例**：

可以手动修改脚本，去掉 `!` 或添加背景填充：

```bash
# 保持比例，可能有黑边
convert "$INPUT_PATH" -resize ${TARGET_SIZE} ...

# 保持比例，填充背景
convert "$INPUT_PATH" -resize ${TARGET_SIZE} -background black -gravity center -extent ${TARGET_SIZE} ...
```

### 为什么使用临时文件

转换流程是：PNG → 临时BMP → 目标BMP

**为什么不直接输出到目标位置**：

1. **原子操作**：转换完成才复制，避免产生不完整的文件
2. **权限问题**：目标目录可能不存在或无写权限
3. **错误处理**：转换失败时不会覆盖原有文件

### 为什么去除Alpha通道

PNG支持透明（Alpha通道），但BMP不支持（标准BMP）。

**不去除会怎样**：

- ImageMagick会尝试转换为带Alpha的BMP
- U-Boot的bmp_logo工具可能不支持
- 显示效果不可预测

**处理方式**：

```bash
-alpha off
```

这会使用白色背景填充透明区域。

### 为什么使用8位深度

U-Boot的bmp_logo工具支持多种位深，但8位是最通用的：

| 位深 | 颜色数 | 支持情况 | 文件大小 |
|------|--------|----------|----------|
| 8位 | 256色 | 所有U-Boot版本 | 小 |
| 16位 | 65536色 | 需要CONFIG_BMP_16BPP | 中 |
| 24位 | 1670万色 | 需要CONFIG_BMP_24BPP | 大 |

**使用8位的好处**：

1. **兼容性最好**：所有U-Boot版本都支持
2. **文件最小**：节省Flash空间
3. **Logo足够**：对于简单Logo，256色足够

### 为什么输出到 denx.bmp

`denx.bmp` 是U-Boot的默认Logo文件：

- DENX是U-Boot的维护组织
- 这是U-Boot源码中的传统位置
- 编译时会自动处理这个文件

**如果想用其他文件名**：

需要修改U-Boot的Makefile或配置：

```makefile
# tools/Makefile
LOGO_BMP = $(srctree)/tools/logos/your_logo.bmp
```

## 相关文档

- [logo_helper.sh](../logo_helper.sh.md) — 回主页:概述、参数、用法
- [logo_helper.sh · 故障排除](./troubleshooting.md)
- [logo_helper.sh · 扩展与最佳实践](./advanced.md)
