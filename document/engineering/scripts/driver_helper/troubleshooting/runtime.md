---
title: 驱动排错 · 运行时错误
---

# 驱动排错 · 运行时错误


> 这是从 [驱动排错手册](../troubleshooting.md) 拆出来的子页。

## 运行时错误

### 错误类型1：设备节点未创建

**错误现象**：
```bash
# 驱动加载成功，但找不到设备节点
ls /dev/mydevice
ls: 无法访问'/dev/mydevice': 没有那个文件或目录
```

**可能原因**：
- 驱动未创建设备节点
- udev规则未正确配置
- 设备注册失败

**解决步骤**：

1. **检查驱动日志**
```bash
dmesg | tail -20

# 查看是否有设备注册相关的信息
# 查找 "device" "register" "major" 等关键词
```

2. **检查设备类**
```bash
# 查看sysfs中的设备信息
ls -la /sys/class/
ls -la /sys/devices/
```

3. **手动创建节点（用于调试）**
```bash
# 查看主设备号
cat /proc/devices | grep mydevice

# 手动创建节点
sudo mknod /dev/mydevice c <major> <minor>
sudo chmod 666 /dev/mydevice
```

4. **修复驱动代码**
```c
// 确保驱动创建了设备节点
// 示例代码
static int __init my_init(void) {
    int major;

    major = register_chrdev(0, "mydevice", &fops);
    if (major < 0)
        return major;

    // 创建设备类
    my_class = class_create(THIS_MODULE, "myclass");
    if (IS_ERR(my_class)) {
        unregister_chrdev(major, "mydevice");
        return PTR_ERR(my_class);
    }

    // 创建设备节点
    device_create(my_class, NULL, MKDEV(major, 0), NULL, "mydevice");

    return 0;
}
```

**预防措施**：
- ✅ 驱动代码中自动创建设备节点
- ✅ 提供udev规则文件
- ✅ 文档中说明如何创建设备节点

---

### 错误类型2：驱动崩溃

**错误现象**：
```bash
# 系统崩溃或重启
# 或在dmesg中看到
BUG: unable to handle kernel NULL pointer dereference
```

**可能原因**：
- 空指针解引用
- 内存访问错误
- 内核API使用错误

**解决步骤**：

1. **查看崩溃信息**
```bash
dmesg | tail -50

# 查看Oops信息
# 记录EIP（指令指针）地址
```

2. **使用addr2line定位错误**
```bash
# 从模块中提取地址信息
addr2line -e fake_driver.ko 0xaddress

# 或使用objdump
objdump -d fake_driver.ko | grep -A 20 <address>
```

3. **分析代码**
```c
// 检查常见的崩溃原因

// 1. 空指针解引用
struct device *dev = NULL;
dev->something = value;  // ← 崩溃

// 修复：添加空指针检查
if (dev) {
    dev->something = value;
}

// 2. 未初始化的指针
struct my_data *data;
data->value = 123;  // ← 崩溃

// 修复：先分配内存
data = kzalloc(sizeof(*data), GFP_KERNEL);
if (!data)
    return -ENOMEM;
data->value = 123;

// 3. 数组越界
int array[10];
array[15] = 123;  // ← 崩溃

// 修复：检查边界
if (index < 10)
    array[index] = 123;
```

4. **使用内核调试工具**
```bash
# 启用内核调试选项
CONFIG_DEBUG_KERNEL=y
CONFIG_DEBUG_INFO=y

# 使用KASAN检测内存错误
CONFIG_KASAN=y

# 使用ftrace追踪函数调用
echo function > /sys/kernel/debug/tracing/current_tracer
echo my_driver > /sys/kernel/debug/tracing/set_ftrace_filter
cat /sys/kernel/debug/tracing/trace
```

**预防措施**：
- ✅ 编写代码时进行空指针检查
- ✅ 使用内核的内存分配函数
- ✅ 进行边界检查
- ✅ 使用静态分析工具（如sparse）检查代码

---
