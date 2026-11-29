---
title: 驱动工作流 · 从零创建新驱动
---

# 驱动工作流 · 从零创建新驱动


> 这是从 [驱动开发工作流程](../workflow.md) 拆出来的子页。

## 工作流程概览

### 完整开发周期

::: steps 从零创建新驱动的十步
- 编写代码 | 骨架由 template_creator.sh 生成，往里填
- 编写 DTS | 板级设备树加节点
- 本地测试 | 先在开发机上看能不能编过
- 构建驱动 | build_driver.sh
- 编译 DTB | 一并出
- 生成产物 | .ko 和 .dtb 落到 out/driver_artifacts/
- 审查产物 | review_driver.sh 过一遍
- 部署驱动 | deploy_driver.sh 推到板子
- 功能验证 | 板上跑
- 性能测试 | 看有没有明显问题 | output
:::

### 工作流程阶段

| 阶段 | 任务 | 脚本/工具 | 难度 |
|-----|------|----------|-----|
| **开发** | 编写驱动代码、设备树 | 编辑器 | 🟢 |
| **构建** | 编译驱动模块、设备树 | `build_driver.sh` | 🟢 |
| **审查** | 验证产物完整性 | `review_driver.sh` | 🟡 |
| **部署** | 上传到目标设备 | `deploy_driver.sh` | 🟢 |
| **验证** | 功能测试、调试 | `show_device_tree.sh` | 🟡 |

---

## 场景1：从零创建新驱动

> **难度**：🟢 初级 | **预计时间**：30-45分钟

### 前置条件

确保已完成以下准备工作：
- ✅ 内核已编译（`out/linux/.config`存在）
- ✅ 交叉编译工具链已安装
- ✅ 项目结构已初始化

### 步骤1：创建驱动目录结构

#### 1.1 创建驱动源码目录

```bash
# 创建驱动目录
mkdir -p driver/my-driver/alpha-board

# 进入目录
cd driver/my-driver/alpha-board
```

#### 1.2 编写驱动代码

创建`my-driver.c`：

```c
// driver/my-driver/alpha-board/my-driver.c
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>

// 驱动信息
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("My Custom Driver");
MODULE_VERSION("1.0");

// Probe函数
static int my_driver_probe(struct platform_device *pdev)
{
    pr_info("my-driver: Probe function called\n");

    // 读取设备树属性
    struct device_node *np = pdev->dev.of_node;
    const char *compatible;
    of_property_read_string(np, "compatible", &compatible);
    pr_info("my-driver: compatible = %s\n", compatible);

    return 0;
}

// Remove函数
static int my_driver_remove(struct platform_device *pdev)
{
    pr_info("my-driver: Remove function called\n");
    return 0;
}

// 设备树匹配表
static const struct of_device_id my_driver_of_match[] = {
    { .compatible = "imx,my-driver", },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, my_driver_of_match);

// 平台驱动结构
static struct platform_driver my_driver = {
    .probe = my_driver_probe,
    .remove = my_driver_remove,
    .driver = {
        .name = "my_driver",
        .of_match_table = my_driver_of_match,
    },
};
module_platform_driver(my_driver);
```

#### 1.3 创建Makefile

创建`Makefile`：

```makefile
# driver/my-driver/alpha-board/Makefile
obj-m += my-driver.o

# 内核构建目录
KERNEL_SRC := $(HOME)/imx-forge/third_party/linux_mainline
BUILD_DIR := $(HOME)/imx-forge/out/linux

# 构建目标
all:
	$(MAKE) ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
	      -C $(KERNEL_SRC) M=$(PWD) O=$(BUILD_DIR) modules

clean:
	$(MAKE) ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
	      -C $(KERNEL_SRC) M=$(PWD) O=$(BUILD_DIR) clean
```

### 步骤2：创建设备树文件

#### 2.1 创建设备树目录

```bash
# 创建设备树目录
mkdir -p driver/device_tree/alpha-board/my-driver
```

#### 2.2 编写设备树源文件

创建`imx6ull-aes-my-driver.dts`：

```dts
// driver/device_tree/alpha-board/my-driver/imx6ull-aes-my-driver.dts
/dts-v1/;

#include "imx6ull-aes.dtsi"  // 主板设备树

/ {
    model = "Alpha Board with My Driver";
    compatible = "fsl,imx6ull-14x14-evk", "fsl,imx6ull";

    // 自定义节点
    my_driver: my-driver {
        compatible = "imx,my-driver";
        status = "okay";

        // 自定义属性
        clock-frequency = <50000000>;
        gpio-count = <4>;
    };
};
```

### 步骤3：构建驱动

```bash
# 回到项目根目录
cd /path/to/imx-forge

# 构建驱动
./scripts/driver_helper/build_driver.sh my-driver alpha-board
```

**预期输出**：
```
========================================
构建驱动: my-driver/alpha-board
内核: mainline
========================================

[INFO] 检查内核配置...
[INFO] ✓ 内核已配置
[INFO] 编译驱动模块...
[INFO] ✓ 编译完成 (1 个模块)
[INFO] 编译设备树...
[INFO] ✓ 编译完成 (1 个设备树)
[INFO] ✓ 构建完成

📦 产物位置: out/driver_artifacts/my-driver/alpha-board/
========================================
```

### 步骤4：审查构建产物

```bash
# 审查产物
./scripts/driver_helper/review_driver.sh my-driver alpha-board
```

**检查项目**：
- ✅ 驱动模块架构（ARM）
- ✅ init/exit函数存在
- ✅ 设备树格式正确
- ✅ 符号表完整

### 步骤5：查看设备树

```bash
# 查看设备树结构
./scripts/driver_helper/show_device_tree.sh \
  out/driver_artifacts/my-driver/alpha-board/imx6ull-aes-my-driver.dtb
```

**预期输出**：
```
🌳 设备树节点结构
═════════════════════════════════════════════════════

🌲 节点树结构
│  ├──my_driver
│     ✦ compatible = "imx,my-driver"
│     ✦ status = "okay"
│     ✦ clock-frequency = "50000000"
│     ✦ gpio-count = "4"
```

### 步骤6：部署驱动

#### 6.1 选择部署方式

**方式1：TFTP部署（推荐用于开发）**
```bash
./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/my-driver/alpha-board \
  --target=tftp
```

**方式2：NFS部署（推荐用于测试）**
```bash
./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/my-driver/alpha-board \
  --target=nfs
```

#### 6.2 验证部署

```bash
# 检查TFTP目录
ls -lh ~/tftp/imx6ull-aes.dtb

# 检查NFS目录
ls -lh rootfs/nfs/lib/modules/
ls -lh rootfs/nfs/boot/
```

### 步骤7：在目标板上验证

#### 7.1 加载驱动模块

```bash
# 在目标板上执行
insmod my-driver.ko

# 检查日志
dmesg | tail -20
```

**预期输出**：
```
[ 123.456789] my-driver: Probe function called
[ 123.456890] my-driver: compatible = imx,my-driver
```

#### 7.2 检查设备节点

```bash
# 检查设备是否注册
ls -l /sys/devices/platform/my-driver/

# 检查驱动绑定
ls -l /sys/bus/platform/drivers/my_driver/
```

#### 7.3 卸载驱动

```bash
# 卸载驱动
rmmod my_driver

# 检查日志
dmesg | tail -10
```

**预期输出**：
```
[ 234.567890] my-driver: Remove function called
```

### 完成检查清单

- [ ] 驱动代码编译通过
- [ ] 设备树编译通过
- [ ] 产物审查通过
- [ ] 部署成功
- [ ] 驱动加载成功
- [ ] 功能验证通过
- [ ] 卸载无错误

---
