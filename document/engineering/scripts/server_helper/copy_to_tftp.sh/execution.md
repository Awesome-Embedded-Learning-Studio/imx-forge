---
title: copy_to_tftp.sh · 执行流程与设计
---

# copy_to_tftp.sh · 执行流程与设计

> 这是从 [copy_to_tftp.sh](../copy_to_tftp.sh.md) 拆出来的子页。脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。

## 执行流程

### 总体架构

::: steps copy_to_tftp.sh 从进到出
- 初始化 | 默认路径、参数、挑 rsync 还是 cp
- 预处理 | 切到项目根，展开路径里的 ~
- 复制内核 | check_and_copy：验源文件、建目标目录、复制
- 复制设备树 | 同上
- 完成 | 打成功消息
:::
### 函数详解

#### usage()

**作用**：显示帮助信息并退出。

**实现方式**：

```bash
usage() {
    sed -n '/^# Usage:/,/^$/p' "$0" | sed 's/^# //g' | sed 's/^#//g'
    exit 0
}
```

**实现原理**：

1. 使用 `sed` 提取脚本文件自身的注释部分
2. 从 `# Usage:` 行开始，到空行结束
3. 去除 `#` 前缀和空格
4. 显示提取的帮助文本

**好处**：

- 帮助信息就在脚本文件中，单文件维护
- 代码即文档，不会不同步
- 符合 Unix 工具的传统

**输出示例**：

```
Usage: copy_to_tftp.sh [OPTIONS]

Options:
  --kernel=PATH      Path to zImage kernel file
                     (default: out/linux/zImage)
  --dts=PATH         Path to DTB file
                     (default: out/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb)
  --tftp-path=PATH   Path to TFTP directory
                     (default: ~/tftp)
  -h, --help         Show this help message
```

#### 参数解析逻辑

**代码片段**：

```bash
while [[ $# -gt 0 ]]; do
    case "$1" in
        --kernel=*)
            KERNEL="${1#*=}"
            ;;
        --dts=*)
            DTS="${1#*=}"
            ;;
        --tftp-path=*)
            TFTP_PATH="${1#*=}"
            ;;
        -h|--help)
            usage
            ;;
        *)
            echo "Error: Unknown option '$1'"
            usage
            ;;
    esac
    shift
done
```

**解析原理**：

- `${1#*=}`：bash 参数扩展，删除 `=` 及其之前的内容，保留等号后的值
- 示例：`--kernel=/path/to/kernel` → 提取 `/path/to/kernel`

**参数展开示例**：

| 输入 | 变量 | 值 |
|------|------|-----|
| `--kernel=/tmp/test.zImage` | `KERNEL` | `/tmp/test.zImage` |
| `--dts=custom.dtb` | `DTS` | `custom.dtb` |
| `--tftp-path=/var/tftp` | `TFTP_PATH` | `/var/tftp` |

#### 复制命令选择逻辑

**代码片段**：

```bash
if command -v rsync &> /dev/null; then
    COPY_CMD="rsync -ah --progress"
else
    COPY_CMD="cp -v"
fi
```

**检测方式**：

- `command -v rsync`：检查命令是否存在
- `&> /dev/null`：隐藏输出（包括 stdout 和 stderr）
- 存在则使用 rsync，否则回退到 cp

**为什么优先使用 rsync**：

| 特性 | rsync | cp |
|------|-------|-----|
| 增量传输（只传变化部分） | ✓ | ✗ |
| 传输进度显示 | ✓ | ✗ |
| 权限保留 | ✓ | ✓ |
| 速度（小文件） | 相当 | 相当 |
| 速度（大文件） | 更快 | - |
| 可用性 | 需安装 | 内置 |

**命令参数说明**：

- `rsync -ah --progress`：
  - `-a`：归档模式，保留权限、时间戳等
  - `-h`：人类可读的输出格式
  - `--progress`：显示传输进度

- `cp -v`：
  - `-v`：verbose 模式，显示复制的文件

#### check_and_copy()

**作用**：验证源文件存在并执行复制操作。

**函数签名**：

```bash
check_and_copy() {
    local src="$1"    # 源文件路径
    local dst="$2"    # 目标文件路径
    local desc="$3"   # 描述文字（用于输出）
}
```

**执行流程**：

::: steps
- Step 1: 检查源文件是否存在 | if [[ ! -f #quot;${src}#quot; ]];→ 输出错误信息;→ return 1
- Step 2: 创建目标目录 | mkdir -p #quot;$(dirname #quot;${dst}#quot;)#quot;
- Step 3: 执行复制 | ${COPY_CMD} #quot;${src}#quot; #quot;${dst}#quot;
- Step 4: 检查执行结果 | if [[ $? -eq 0 ]];→ 输出成功信息;→ return 0;else;→ 输出失败信息;→ return 1
:::
**关键实现细节**：

1. **文件存在性检查**：
```bash
if [[ ! -f "${src}" ]]; then
    echo "Error: ${desc} not found at '${src}'"
    return 1
fi
```
- 使用 `-f` 检查常规文件（排除目录、设备文件等）
- 错误信息包含文件描述和完整路径，便于排查

2. **目录自动创建**：
```bash
mkdir -p "$(dirname "${dst}")"
```
- `dirname` 提取路径的目录部分
- 示例：`/home/user/tftp/zImage` → `/home/user/tftp`
- `-p` 参数确保父目录不存在时递归创建
- 如果目录已存在，不会报错

3. **复制执行**：
```bash
${COPY_CMD} "${src}" "${dst}"
```
- 使用变量存储的命令（rsync 或 cp）
- 路径加引号防止空格问题

#### 主执行流程

**切换项目根目录**：

```bash
MAIN_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${MAIN_DIR}" || exit 1
```

**路径解析**：

```
scripts/server_helper/copy_to_tftp.sh
    dirname → scripts/server_helper
    ../..    → 项目根目录
```

**为什么要切换到项目根目录**：

1. 相对路径（如 `out/linux/...`）基于根目录解析
2. 脚本可以从任何位置执行
3. 保证路径一致性

**波浪号展开**：

```bash
TFTP_PATH="${TFTP_PATH/#\~/$HOME}"
```

**展开原理**：

- `${变量/#模式/替换}`：bash 参数扩展，从开头匹配模式并替换
- 将 `~` 替换为 `$HOME` 的值

**示例**：

| 输入 | 输出 |
|------|------|
| `~/tftp` | `/home/charliechen/tftp` |
| `~user/tftp` | `~user/tftp`（不变，只处理 `~`） |
| `/var/tftp` | `/var/tftp`（不变，无 `~`） |

**为什么不直接使用 `eval`**：

- `eval` 有安全风险（可能执行任意代码）
- 参数扩展更安全、更高效

**复制执行**：

```bash
# 内核
KERNEL_DST="${TFTP_PATH}/$(basename "${KERNEL}")"
check_and_copy "${KERNEL}" "${KERNEL_DST}" "Kernel" || exit 1

# 设备树
DTB_DST="${TFTP_PATH}/$(basename "${DTS}")"
check_and_copy "${DTS}" "${DTB_DST}" "DTB" || exit 1
```

**目标路径构造**：

- `basename`：提取文件名
- 示例：
  - KERNEL: `out/linux/arch/arm/boot/zImage` → `zImage`
  - DTS: `out/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb` → `imx6ull-aes.dtb`

**错误处理**：

- `|| exit 1`：复制失败时立即退出脚本
- 避免继续执行导致状态不一致

## 设计决策说明

### 为什么使用 rsync 而不是 cp

**rsync 的优势**：

1. **增量传输**：只传输文件变化的部分
2. **进度显示**：显示传输进度和速度
3. **断点续传**：支持中断后继续传输
4. **权限保留**：更好地保留文件属性

**为什么有 cp 回退**：

- rsync 可能未安装在最小系统上
- 确保脚本在各种环境都能工作
- cp 是 POSIX 标准，更可移植

### 为什么需要文件验证

**复制前验证的好处**：

1. **提前失败**：在执行复制前发现问题
2. **清晰错误**：明确指出哪个文件找不到
3. **节省时间**：避免复制一半才发现源文件不存在

**示例对比**：

```bash
# 无验证
cp nonexistent.zImage ~/tftp/
cp: cannot stat 'nonexistent.zImage': No such file or directory

# 有验证
Error: Kernel not found at 'nonexistent.zImage'
```

### 为什么自动创建目录

**设计考虑**：

1. **简化使用**：用户不需要手动创建 TFTP 目录
2. **一次配置**：首次运行后目录结构就建立好了
3. **幂等性**：多次运行不会出错

**实现方式**：

```bash
mkdir -p "$(dirname "${dst}")"
```

`-p` 参数确保：
- 父目录不存在时递归创建
- 目录已存在时不报错

### 为什么支持命令行参数

**灵活性考虑**：

1. **不同环境**：开发、测试、生产环境路径可能不同
2. **不同项目**：可以复用脚本到其他项目
3. **特殊需求**：临时使用不同的文件或目录

**默认值优先级**：

1. 硬编码的默认值
2. 环境变量（未来可扩展）
3. 命令行参数（最高优先级）

### 为什么切换到项目根目录

**路径一致性**：

```bash
MAIN_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${MAIN_DIR}" || exit 1
```

**好处**：

1. 相对路径总是从根目录解析
2. 可以从任何位置执行脚本
3. 避免路径混乱

**示例**：

```bash
# 从项目根目录执行
./scripts/server_helper/copy_to_tftp.sh

# 从项目子目录执行
cd out/linux
../../scripts/server_helper/copy_to_tftp.sh  # 仍然工作

# 从其他位置执行
/home/charliechen/imx-forge/scripts/server_helper/copy_to_tftp.sh  # 仍然工作
```

## 相关文档

- [copy_to_tftp.sh](../copy_to_tftp.sh.md) — 回主页:概述、参数、用法
- [copy_to_tftp.sh · 故障排除](./troubleshooting.md)
- [copy_to_tftp.sh · 扩展与最佳实践](./advanced.md)
