---
title: 驱动最佳实践 · 性能与代码质量
---

# 驱动最佳实践 · 性能与代码质量


> 这是从 [驱动开发最佳实践](../best_practices.md) 拆出来的子页。

## 性能优化建议

### 1. 中断处理优化

#### 不好的做法

```c
// 在中断处理中执行耗时操作
irqreturn_t my_isr(int irq, void *dev_id)
{
    // 耗时的数据处理
    for (i = 0; i < 1000000; i++) {
        process_data();
    }

    return IRQ_HANDLED;
}
```

#### 好的做法

```c
// 使用下半部（Bottom Half）
irqreturn_t my_isr(int irq, void *dev_id)
{
    // 快速处理：只读取数据
    read_hardware_register();

    // 调度下半部处理
    tasklet_schedule(&my_tasklet);

    return IRQ_HANDLED;
}

// 在下半部中进行耗时处理
void my_tasklet_func(unsigned long data)
{
    // 耗时处理在这里进行
    for (i = 0; i < 1000000; i++) {
        process_data();
    }
}
```

---

### 2. 内存访问优化

#### 使用缓存对齐

```c
// 缓存行对齐的数据结构
struct my_data {
    u32 field1;
    u32 field2;
    u32 field3;
    u32 field4;
} __aligned(64);  // 对齐到缓存行大小
```

#### 减少内存拷贝

```c
// ❌ 不好：多次拷贝
void process_data(void) {
    char buffer1[1024];
    char buffer2[1024];

    copy_from_user(buffer1, user_buf, 1024);
    memcpy(buffer2, buffer1, 1024);  // 不必要的拷贝
    process(buffer2);
}

// ✅ 好：减少拷贝
void process_data(void) {
    char buffer[1024];

    copy_from_user(buffer, user_buf, 1024);
    process(buffer);  // 直接处理
}
```

---

### 3. 锁策略优化

#### 选择合适的锁类型

```c
// 场景1：短时间临界区 - spinlock
spin_lock(&lock);
// 快速操作（微秒级）
critical_section_fast();
spin_unlock(&lock);

// 场景2：可能睡眠的操作 - mutex
mutex_lock(&mutex);
// 可能睡眠的操作（毫秒级）
critical_section_slow();
mutex_unlock(&mutex);

// 场景3：读多写少 - rwlock
read_lock(&rwlock);
// 读取操作
read_data();
read_unlock(&rwlock);

write_lock(&rwlock);
// 写入操作
write_data();
write_unlock(&rwlock);
```

---

### 4. DMA使用优化

```c
// ✅ 使用DMA减少CPU负担

// 1. 一致性DMA映射（简单但性能较低）
void *buf = dma_alloc_coherent(dev, size, &dma_handle, GFP_KERNEL);

// 2. 流式DMA映射（高性能但需要同步）
void *buf = kmalloc(size, GFP_KERNEL);
dma_handle = dma_map_single(dev, buf, size, DMA_TO_DEVICE);

// 执行DMA传输
start_dma_transfer(dma_handle, size);

// 完成后同步
dma_unmap_single(dev, dma_handle, size, DMA_TO_DEVICE);
```

---

## 代码质量保证

### 1. 使用内核检查工具

#### checkpatch.pl

```bash
# 检查代码风格
./scripts/checkpatch.pl -f driver/my-driver/my_driver.c

# 修复建议
./scripts/checkpatch.pl --fix -f driver/my-driver/my_driver.c
```

#### sparse

```bash
# 静态分析
cd third_party/linux-mainline/
make C=2 CF="-D__CHECK_ENDIAN__" \
  O=../../out/linux \
  ARCH=arm \
  CROSS_COMPILE=arm-none-linux-gnueabihf- \
  M=../../driver/my-driver/alpha-board/ modules
```

#### smatch

```bash
# 更深入的静态分析
cd driver/my-driver/alpha-board/
smatch my_driver.c
```

---

### 2. 测试策略

#### 单元测试

```bash
# 使用内核测试框架（KUnit）
# 在驱动中添加测试代码

#include <kunit/test.h>

static void test_basic_function(struct kunit *test)
{
    int result = my_function();
    KUNIT_EXPECT_EQ(test, result, expected_value);
}

static struct kunit_case my_test_cases[] = {
    KUNIT_CASE(test_basic_function),
    {},
};

static struct kunit_suite my_test_suite = {
    .name = "my_driver",
    .test_cases = my_test_cases,
};

kunit_test_suite(my_test_suite);
```

#### 集成测试

```bash
# 编写测试脚本
#!/bin/bash
# test/my_driver_test.sh

set -e

# 加载驱动
insmod my_driver.ko

# 运行测试
python3 test/run_tests.py

# 卸载驱动
rmmod my_driver

echo "All tests passed!"
```

---

### 3. 内存泄漏检测

```bash
# 启用kmemleak
echo scan > /sys/kernel/debug/kmemleak

# 运行测试
insmod my_driver.ko
# 执行操作
rmmod my_driver

# 检查泄漏
cat /sys/kernel/debug/kmemleak

# 清除标记
echo clear > /sys/kernel/debug/kmemleak
```

---

### 4. 性能分析

```bash
# 使用ftrace
echo function > /sys/kernel/debug/tracing/current_tracer
echo my_driver > /sys/kernel/debug/tracing/set_ftrace_filter
cat /sys/kernel/debug/tracing/trace > trace.log

# 使用perf
perf record -g -a ./test_program
perf report

# 使用uptime统计
time insmod my_driver.ko
```

---

## 总结

### 核心原则

1. **渐进式开发** - 小步快跑，频繁测试
2. **自动化** - 使用脚本减少重复工作
3. **代码审查** - 保证代码质量
4. **文档完善** - 方便他人维护
5. **性能意识** - 优化关键路径
6. **团队协作** - 遵循统一的规范

### 快速参考

```bash
# 标准开发流程
git checkout -b feat/my-driver
mkdir -p driver/my-driver/alpha-board
# ... 编写代码 ...
./scripts/driver_helper/build_driver.sh my-driver
./scripts/driver_helper/deploy_driver.sh out/...
git add driver/my-driver/
git commit -m "feat: add my driver"
git push origin feat/my-driver

# 快速验证
./scripts/driver_helper/build_driver.sh example-driver
./scripts/driver_helper/deploy_driver.sh out/...
insmod fake_driver.ko
dmesg | tail
rmmod fake_driver

# 代码检查
./scripts/checkpatch.pl -f driver/my-driver/my_driver.c
make C=2 M=driver/my-driver/alpha-board/ modules
```

### 相关文档

- **[系统总览](../overview.md)** - 了解系统架构
- **[example_driver验证](../../examples/example_driver.md)** - 学习基础流程
- **[错误排查指南](../troubleshooting.md)** - 解决常见问题
- **[工作流程](../workflow.md)** - 完整的开发流程

---

**开始开发？** → [系统总览](../overview.md) 或 [example_driver验证](../../examples/example_driver.md)
