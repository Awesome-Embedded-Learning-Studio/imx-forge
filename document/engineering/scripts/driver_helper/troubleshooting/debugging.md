---
title: 驱动排错 · 调试技巧
---

# 驱动排错 · 调试技巧


> 这是从 [驱动排错手册](../troubleshooting.md) 拆出来的子页。

## 调试技巧

### 1. 启用详细日志

```bash
# 启用内核动态调试
echo 'module fake_driver +p' > /sys/kernel/debug/dynamic_debug/control

# 或在代码中添加
#define DEBUG 1
#include <linux/kernel.h>

// 使用pr_debug输出调试信息
pr_debug("Debug info: value=%d\n", value);
```

### 2. 使用ftrace追踪

```bash
# 查看可用的追踪函数
cat /sys/kernel/debug/tracing/available_filter_functions | grep fake

# 启用函数追踪
echo function > /sys/kernel/debug/tracing/current_tracer
echo fake_driver > /sys/kernel/debug/tracing/set_ftrace_filter

# 查看追踪结果
cat /sys/kernel/debug/tracing/trace

# 停止追踪
echo nop > /sys/kernel/debug/tracing/current_tracer
```

### 3. 使用kprobe动态插桩

```bash
# 插桩到函数
echo 'p:myprobe fake_driver_init' > /sys/kernel/debug/tracing/kprobe_events

# 启用追踪
echo 1 > /sys/kernel/debug/tracing/events/kprobes/myprobe/enable

# 查看结果
cat /sys/kernel/debug/tracing/trace

# 清理
echo 0 > /sys/kernel/debug/tracing/events/kprobes/myprobe/enable
echo '-:myprobe' >> /sys/kernel/debug/tracing/kprobe_events
```

### 4. 内存泄漏检测

```bash
# 启用kmemleak
echo scan > /sys/kernel/debug/kmemleak

# 查看泄漏
cat /sys/kernel/debug/kmemleak

# 清除标记
echo clear > /sys/kernel/debug/kmemleak
```

### 5. 使用crash工具分析崩溃

```bash
# 安装crash工具
sudo apt-get install crash

# 分析vmcore（如果系统生成了）
sudo crash /usr/lib/debug/lib/modules/$(uname -r)/vmlinux \
            /var/crash/vmcore

# 常用命令
bt        # 回溯
ps        # 进程状态
mod -l    # 列出模块
dis -l func  # 反汇编函数
```

---

## 日志分析方法

### 1. 内核日志（dmesg）

```bash
# 查看完整日志
dmesg

# 查看最近的日志
dmesg | tail -50

# 搜索特定内容
dmesg | grep -i error
dmesg | grep -i fake_driver

# 实时监控
dmesg -w

# 清除日志（慎用）
sudo dmesg -c
```

### 2. 系统日志

```bash
# 查看系统日志
sudo journalctl

# 查看内核日志
sudo journalctl -k

# 查看最近的日志
sudo journalctl -n 50

# 实时监控
sudo journalctl -f

# 搜索特定内容
sudo journalctl | grep -i driver
```

### 3. 模块日志

```bash
# 查看模块加载日志
sudo journalctl -k | grep -i module
sudo journalctl -k | grep -i insmod

# 查看特定模块的日志
sudo journalctl -k | grep fake_driver
```

### 4. 用户空间日志

```bash
# 如果驱动使用netlink向用户空间发送日志
# 需要编写用户空间程序接收
```

---

## 获取帮助

### 问题报告模板

提问或报告问题时，请提供以下信息：

```markdown

## 提 issue 时带上这些

- 发行版和内核版本（`uname -a`）
- 工具链版本（`arm-none-linux-gnueabihf-gcc --version`）
- 完整的报错输出
- `dmesg` 里相关的行
- 已经试过什么
