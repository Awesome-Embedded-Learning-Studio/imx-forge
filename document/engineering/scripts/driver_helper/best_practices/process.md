---
title: 驱动最佳实践 · 开发流程
---

# 驱动最佳实践 · 开发流程


> 这是从 [驱动开发最佳实践](../best_practices.md) 拆出来的子页。

## 开发流程最佳实践

### 1. 标准开发流程

#### 推荐的工作流程

```bash
# 1. 创建功能分支
git checkout -b feat/my-new-driver

# 2. 创建驱动目录结构
mkdir -p driver/my-driver/alpha-board
cd driver/my-driver/alpha-board

# 3. 编写驱动代码和Makefile
vim my_driver.c
vim Makefile

# 4. 创建设备树文件
mkdir -p ../../device_tree/alpha-board/my-driver
vim ../../device_tree/alpha-board/my-driver/imx6ull-aes-my-driver.dts

# 5. 本地测试编译
cd /home/charliechen/imx-forge
./scripts/driver_helper/build_driver.sh my-driver

# 6. 修复编译错误和警告
# (迭代过程)

# 7. 板上验证
./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/my-driver/alpha-board \
  --target=tftp

# 8. 提交代码
git add driver/my-driver/
git commit -m "feat: add my driver for XYZ device"

# 9. 推送并创建PR
git push origin feat/my-new-driver
```

#### 不推荐的做法

```bash
# 直接在main分支开发
# 没有测试就提交
# 一次性提交大量代码
# 没有写commit message
# 跳过设备树创建
```

#### 推荐的做法

```bash
# 每个功能一个分支
# 小步提交，频繁测试
# 详细的commit message
# 包含驱动代码和设备树
# 在文档中记录使用方法
```

---

### 2. 驱动开发检查清单

在提交代码前，确保完成以下检查：

#### 代码质量
- [ ] 代码符合内核编码风格（使用checkpatch.pl检查）
- [ ] 没有编译警告
- [ ] 没有静态分析工具报告的问题
- [ ] 所有函数都有注释
- [ ] 错误处理完善

#### 功能完整性
- [ ] 驱动可以成功加载
- [ ] 驱动可以正确卸载
- [ ] 设备节点正确创建
- [ ] 基本功能测试通过
- [ ] 错误场景测试通过

#### 设备树
- [ ] 设备树文件语法正确
- [ ] 设备树文件编译成功
- [ ] compatible字符串匹配
- [ ] 资源配置合理

#### 文档
- [ ] 驱动有README说明
- [ ] 关键API有注释
- [ ] 使用示例清晰
- [ ] 依赖关系说明

---

### 3. 渐进式开发方法

#### 阶段1：基础框架（第1天）

```c
// 最简单的驱动框架
static int __init my_init(void)
{
    pr_info("Driver init\n");
    return 0;
}

static void __exit my_exit(void)
{
    pr_info("Driver exit\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
```

**目标**：
- ✅ 验证构建环境
- ✅ 验证加载/卸载流程
- ✅ 确保基本框架工作

#### 阶段2：设备注册（第2天）

```c
// 添加设备注册
static int major;

static int __init my_init(void)
{
    major = register_chrdev(0, "mydev", &fops);
    if (major < 0)
        return major;

    pr_info("Driver registered with major %d\n", major);
    return 0;
}

static void __exit my_exit(void)
{
    unregister_chrdev(major, "mydev");
    pr_info("Driver unregistered\n");
}
```

**目标**：
- ✅ 创建设备节点
- ✅ 实现基本文件操作
- ✅ 测试open/close

#### 阶段3：核心功能（第3-N天）

```c
// 实现具体功能
static ssize_t my_read(struct file *filp, char __user *buf,
                       size_t len, loff_t *off)
{
    // 实现读取逻辑
    return 0;
}

static ssize_t my_write(struct file *filp, const char __user *buf,
                        size_t len, loff_t *off)
{
    // 实现写入逻辑
    return len;
}
```

**目标**：
- ✅ 实现核心功能
- ✅ 处理错误情况
- ✅ 性能优化

---
