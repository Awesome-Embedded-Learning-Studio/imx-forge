---
title: logging.sh · 故障排除
---

# logging.sh · 故障排除

> 这是从 [logging.sh](../logging.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 常见问题

### Q: 为什么我的终端没有颜色？

A: 可能的原因：

1. 终端不支持 ANSI 颜色
2. 使用了管道或重定向
3. 环境变量禁用了颜色

解决方案：

```bash
# 检查终端类型
echo $TERM

# 强制启用颜色（某些情况）
export TERM=xterm-256color
```

### Q: 如何完全禁用颜色？

A: 设置环境变量：

```bash
export NO_COLOR=1
# 或者
export TERM=dumb
```

然后修改 logging.sh 检查这些变量：

```bash
if [[ -n "${NO_COLOR}" || "${TERM}" == "dumb" ]]; then
    LOG_RED=''
    LOG_GREEN=''
    LOG_YELLOW=''
    LOG_BLUE=''
    LOG_NC=''
fi
```

### Q: 为什么 log_error() 输出到 stderr？

A: 这是 Unix 标准做法，便于：

```bash
# 分离正常输出和错误
./script.sh > output.txt 2> error.txt

# 只看错误
./script.sh 2>&1 >/dev/null
```

### Q: 可以在非脚本环境中使用吗？

A: 可以，在交互式 shell 中：

```bash
source /path/to/imx-forge/scripts/lib/logging.sh
log_info "Hello from interactive shell!"
```

## 相关文档

- [logging.sh](../logging.sh.md) — 回主页:概述、参数、用法
- [logging.sh · 执行流程与设计](./execution.md)
- [logging.sh · 扩展与最佳实践](./advanced.md)
