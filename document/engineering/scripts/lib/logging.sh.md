# logging.sh - 日志工具库详解

## 这一页和子页

- 本页：概述、参数、用法、配置。
- [执行流程与设计](./logging.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./logging.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./logging.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`logging.sh` 是 IMX-Forge 项目的共享日志工具库，为所有构建脚本提供统一的日志输出格式和颜色支持。它是一个轻量级的日志抽象层，使脚本输出更加一致和易读。

### 核心功能

- **彩色输出**：支持不同日志级别的颜色显示
- **统一格式**：所有脚本使用相同的日志格式
- **调试支持**：可选的调试日志级别
- **向后兼容**：提供带 `LOG_` 前缀和不带前缀的两种颜色变量
- **命令记录**：专门用于记录执行的命令

### 设计理念

这个库遵循"简单即美"的设计原则。它只做一件事：格式化日志输出。不涉及日志文件、日志轮转等复杂功能，保持脚本轻量和易于理解。

**为什么需要统一的日志库**：

1. **一致性**：所有脚本的输出风格统一
2. **可读性**：颜色和格式让输出更易读
3. **可维护性**：修改日志格式只需改一个文件
4. **可复用**：所有构建脚本都可以使用

### 依赖关系

`logging.sh` 不依赖任何其他脚本。

使用方：几乎所有构建脚本都 `source` 它，包括 `build-uboot.sh`、`build-linux.sh`、`build-buildroot.sh`、`release-all.sh`、`varified_rootfs_ok.sh`、`build_imx6ull_image.sh`。

## 使用方法

### 基本用法

```bash
#!/bin/bash

# 获取脚本目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCRIPT_LIB_DIR="${SCRIPT_DIR}/../lib"

# 加载日志库
if [[ -f "${SCRIPT_LIB_DIR}/logging.sh" ]]; then
    source "${SCRIPT_LIB_DIR}/logging.sh"
else
    echo "Error: logging.sh not found"
    exit 1
fi

# 使用日志函数
log_info "Starting build process..."
log_warn "This is a warning"
log_error "This is an error"
log_debug "This is debug info"
log_cmd "make -j8"
```

### 后备模式

如果 `logging.sh` 不可用，构建脚本会使用内嵌的备用定义：

```bash
if [[ -f "${SCRIPT_LIB_DIR}/logging.sh" ]]; then
    source "${SCRIPT_LIB_DIR}/logging.sh"
else
    # 后备定义
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    NC='\033[0m'
    log_info() { echo -e "${GREEN}[INFO]${NC} $1"; }
    log_error() { echo -e "${RED}[ERROR]${NC} $1"; }
    log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
    log_debug() { if [[ "${DEBUG:-0}" == "1" ]]; then echo -e "${BLUE}[DEBUG]${NC} $1"; fi; }
    log_cmd() { echo -e "${YELLOW}[CMD]${NC} $1"; }
fi
```

这种设计确保即使日志库缺失，脚本也能正常工作。

## API 参考

### 颜色常量

#### 导出的颜色变量

| 变量名 | ANSI 转义序列 | 颜色 | 用途 |
|--------|--------------|------|------|
| `LOG_RED` | `\033[0;31m` | 红色 | 错误信息 |
| `LOG_GREEN` | `\033[0;32m` | 绿色 | 一般信息 |
| `LOG_YELLOW` | `\033[1;33m` | 黄色 | 警告信息 |
| `LOG_BLUE` | `\033[0;34m` | 蓝色 | 调试信息 |
| `LOG_NC` | `\033[0m` | 无颜色 | 重置颜色 |

#### 向后兼容的别名

为了向后兼容，同时导出不带 `LOG_` 前缀的版本：

| 别名 | 指向 |
|------|------|
| `RED` | `LOG_RED` |
| `GREEN` | `LOG_GREEN` |
| `YELLOW` | `LOG_YELLOW` |
| `BLUE` | `LOG_BLUE` |
| `NC` | `LOG_NC` |

**为什么需要两套变量**：

- `LOG_*` 前缀：避免与脚本中可能定义的同名变量冲突
- 无前缀版本：保持与旧代码的兼容性

### 日志函数

#### log_info()

**作用**：输出一般信息（绿色）。

**语法**：

```bash
log_info "message"
```

**参数**：

- `$1`：要输出的消息字符串

**输出格式**：

```
[INFO] message
```

**颜色**：绿色

**使用场景**：

- 构建步骤的开始和完成
- 检查通过的信息
- 一般性进度信息

**示例**：

```bash
log_info "Starting U-Boot build..."
log_info "All dependencies found"
log_info "Build completed successfully"
```

#### log_error()

**作用**：输出错误信息（红色），重定向到 stderr。

**语法**：

```bash
log_error "message"
```

**参数**：

- `$1`：要输出的错误消息字符串

**输出格式**：

```
[ERROR] message
```

**颜色**：红色

**输出流**：stderr (`>&2`)

**使用场景**：

- 致命错误
- 检查失败
- 构建失败

**示例**：

```bash
log_error "Cross compiler not found"
log_error "Defconfig file not found"
log_error "Build failed"

# 通常后跟 exit 1
log_error "Cannot continue"
exit 1
```

**为什么重定向到 stderr**：

按照 Unix 惯例，正常输出到 stdout，错误信息到 stderr。这样用户可以分别捕获：

```bash
# 只捕获正常输出
./script.sh 2>/dev/null

# 分别保存
./script.sh > output.log 2> error.log
```

#### log_warn()

**作用**：输出警告信息（黄色）。

**语法**：

```bash
log_warn "message"
```

**参数**：

- `$1`：要输出的警告消息字符串

**输出格式**：

```
[WARN] message
```

**颜色**：黄色

**使用场景**：

- 非致命问题
- 可选依赖缺失
- 配置建议

**示例**：

```bash
log_warn "Optional package not found: ccache"
log_warn "Using existing configuration"
log_warn "This operation may take a while"
```

#### log_debug()

**作用**：输出调试信息（蓝色），仅在启用调试模式时输出。

**语法**：

```bash
log_debug "message"
```

**参数**：

- `$1`：要输出的调试消息字符串

**输出格式**：

```
[DEBUG] message
```

**颜色**：蓝色

**触发条件**：`DEBUG` 环境变量设置为 `"1"`

**使用场景**：

- 详细的执行流程
- 变量值输出
- 跟踪复杂逻辑

**示例**：

```bash
log_debug "Configuration file: ${CONFIG_FILE}"
log_debug "Toolchain version: ${GCC_VERSION}"
log_debug "Skipping distclean (fast build mode)"
```

**启用调试模式**：

```bash
# 方法1：环境变量
DEBUG=1 ./scripts/build_helper/build-linux.sh

# 方法2：在脚本中设置
export DEBUG=1
./scripts/build_helper/build-linux.sh
```

#### log_cmd()

**作用**：输出将要执行的命令（黄色）。

**语法**：

```bash
log_cmd "command"
```

**参数**：

- `$1`：要显示的命令字符串

**输出格式**：

```
[CMD] command
```

**颜色**：黄色

**使用场景**：

- 显示即将执行的 make 命令
- 显示复杂的命令行
- 调试构建问题

**示例**：

```bash
local cmd="make -C ${SRC_DIR} ARCH=arm -j8"
log_cmd "${cmd}"
${cmd}
```

**设计考虑**：

为什么需要单独的 `log_cmd()` 而不是用 `log_info()`？

1. **视觉区分**：命令输出与普通信息有视觉区别
2. **可复制性**：用户可以直接复制命令执行
3. **一致性**：所有脚本使用相同格式显示命令

## 颜色设计

### 颜色选择理由

| 级别 | 颜色 | ANSI | 理由 |
|------|------|------|------|
| INFO | 绿色 | `0;32` | 表示正常、成功 |
| ERROR | 红色 | `0;31m` | 表示错误、停止（通用约定） |
| WARN | 黄色 | `1;33m` | 表示注意（高亮黄更醒目） |
| DEBUG | 蓝色 | `0;34m` | 表示信息性、技术性 |
| CMD | 黄色 | `1;33m` | 与 WARN 相同，表示"注意这个" |

**颜色心理学**：

- **绿色**：安全、成功、继续
- **红色**：危险、错误、停止
- **黄色**：注意、警告、重要
- **蓝色**：信息、技术、中性

### 颜色对比度

所有颜色都经过选择，确保在深色和浅色终端背景上都有良好的对比度：

```bash
# 绿色 - 深色背景
LOG_GREEN='\033[0;32m'

# 红色 - 深色背景
LOG_RED='\033[0;31m'

# 黄色 - 使用粗体增强对比
LOG_YELLOW='\033[1;33m'
```

**无颜色模式**：

如果需要禁用所有颜色，可以设置：

```bash
export LOG_RED=''
export LOG_GREEN=''
export LOG_YELLOW=''
export LOG_BLUE=''
export LOG_NC=''
```

这在某些情况下很有用：

1. 日志文件
2. CI/CD 环境
3. 不支持颜色的终端

## 相关文档

- [build-linux.sh](../build_helper/build-linux.sh.md) - 使用 logging.sh 的脚本示例
- [build-uboot.sh](../build_helper/build-uboot.sh.md) - 使用 logging.sh 的脚本示例
- [build-buildroot.sh](../build_helper/build-buildroot.sh.md) - 使用 logging.sh 的脚本示例
