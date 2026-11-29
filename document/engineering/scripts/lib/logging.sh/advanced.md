---
title: logging.sh · 扩展与最佳实践
---

# logging.sh · 扩展与最佳实践

> 这是从 [logging.sh](../logging.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加新的日志级别

如果需要添加新的日志级别（如 TRACE）：

```bash
# 编辑 logging.sh
# 添加颜色
export LOG_CYAN='\033[0;36m'

# 添加函数
log_trace() {
    if [[ "${DEBUG:-0}" == "1" ]]; then
        echo -e "${LOG_CYAN}[TRACE]${LOG_NC} $1"
    fi
}
```

### 添加时间戳

如果需要日志带时间戳：

```bash
# 修改 log_info 等函数
log_info() {
    local timestamp=$(date '+%Y-%m-%d %H:%M:%S')
    echo -e "${LOG_GREEN}[${timestamp}][INFO]${LOG_NC} $1"
}
```

### 添加文件输出

如果需要同时输出到文件：

```bash
# 添加日志文件变量
export LOG_FILE="${PROJECT_ROOT}/build.log"

# 修改 log_info 等函数
log_info() {
    local msg="[INFO] $1"
    echo -e "${LOG_GREEN}${msg}${LOG_NC}"
    echo "${msg}" >> "${LOG_FILE}"
}
```

### 格式化输出

如果需要结构化输出（如 JSON）：

```bash
log_json() {
    local level=$1
    local message=$2
    echo "{\"level\":\"${level}\",\"message\":\"${message}\",\"timestamp\":\"$(date -Iseconds)\"}"
}
```

## 最佳实践

### 何时使用 log_info()

- 构建步骤的开始和结束
- 检查通过的信息
- 进度信息
- 成功操作的确认

### 何时使用 log_error()

- 致命错误（会导致脚本退出）
- 必需的依赖缺失
- 无法恢复的失败

**最佳实践**：log_error() 后通常跟 exit 1

### 何时使用 log_warn()

- 非致命问题
- 可选依赖缺失
- 使用默认值
- 可能的注意事项

### 何时使用 log_debug()

- 开发调试信息
- 变量值输出
- 详细执行流程
- 复杂逻辑跟踪

**不要在正常输出中使用 log_debug()**，保持正常输出的简洁。

### 何时使用 log_cmd()

- 显示即将执行的命令
- 复杂的构建命令
- 调试命令执行问题

**最佳实践**：在执行命令前调用 log_cmd() 显示命令

```bash
local cmd="make -j8"
log_cmd "${cmd}"
${cmd}
```

## 相关文档

- [logging.sh](../logging.sh.md) — 回主页:概述、参数、用法
- [logging.sh · 执行流程与设计](./execution.md)
- [logging.sh · 故障排除](./troubleshooting.md)
