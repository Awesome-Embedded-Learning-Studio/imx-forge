---
title: 驱动工作流 · 日常开发迭代
---

# 驱动工作流 · 日常开发迭代


> 这是从 [驱动开发工作流程](../workflow.md) 拆出来的子页。

## 场景2：日常开发迭代

> **难度**：🟢 初级 | **预计时间**：10-15分钟

### 迭代开发流程

#### 步骤1：修改代码

```bash
# 编辑驱动代码
vim driver/my-driver/alpha-board/my-driver.c

# 或编辑设备树
vim driver/device_tree/alpha-board/my-driver/imx6ull-aes-my-driver.dts
```

#### 步骤2：快速重新构建

```bash
# 增量构建（只编译修改的文件）
./scripts/driver_helper/build_driver.sh my-driver alpha-board
```

**提示**：系统会自动检测修改，只重新编译必要的文件。

#### 步骤3：快速审查

```bash
# 快速审查产物
./scripts/driver_helper/review_driver.sh my-driver
```

#### 步骤4：快速部署

```bash
# 使用历史命令快速部署
./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/my-driver/alpha-board \
  --target=tftp
```

#### 步骤5：验证修改

```bash
# 在目标板上
rmmod my_driver           # 卸载旧版本
insmod my-driver.ko       # 加载新版本
dmesg | tail -20          # 查看日志
```

### 批量开发场景

#### 同时开发多个驱动

```bash
# 构建所有驱动
./scripts/driver_helper/build_driver.sh --all

# 只构建特定板卡的驱动
./scripts/driver_helper/build_driver.sh --all --board=alpha-board
```

#### 批量部署

```bash
# 部署所有驱动（脚本循环）
for driver in driver/*/; do
    name=$(basename "$driver")
    ./scripts/driver_helper/deploy_driver.sh \
      "out/driver_artifacts/${name}/alpha-board" \
      --target=nfs
done
```

### 版本管理建议

#### 修改前的准备工作

```bash
# 1. 备份当前工作版本
./scripts/driver_helper/build_driver.sh my-driver alpha-board
cp -r out/driver_artifacts/my-driver/alpha-board \
      out/driver_artifacts/my-driver/alpha-board.backup

# 2. 创建Git分支
git checkout -b dev/my-new-feature

# 3. 记录当前状态
./scripts/driver_helper/review_driver.sh my-driver > \
  out/review_before.txt
```

#### 修改后的验证

```bash
# 1. 构建新版本
./scripts/driver_helper/build_driver.sh my-driver alpha-board

# 2. 对比产物
./scripts/driver_helper/review_driver.sh my-driver > \
  out/review_after.txt
diff out/review_before.txt out/review_after.txt

# 3. 保留两个版本用于回滚
# out/driver_artifacts/my-driver/alpha-board/      # 新版本
# out/driver_artifacts/my-driver/alpha-board.backup/ # 旧版本
```

---

## 最佳实践

### 开发习惯

#### 1. 代码组织

```bash
# 推荐的目录结构
driver/my-driver/
├── alpha-board/               # 板卡特定代码
│   ├── Makefile              # 板卡Makefile
│   ├── my-driver.c           # 驱动源码
│   └── my-driver.h           # 头文件
└── beta-board/               # 其他板卡
    ├── Makefile
    └── my-driver.c

driver/device_tree/
└── alpha-board/              # 板卡设备树
    └── my-driver/
        └── imx6ull-aes-my-driver.dts
```

#### 2. 版本控制

```bash
# 提交前检查
./scripts/driver_helper/build_driver.sh my-driver
./scripts/driver_helper/review_driver.sh my-driver

# 提交产物信息
git add out/driver_artifacts/my-driver/*/build_info.txt
```

#### 3. 文档记录

在驱动目录中创建`README.md`：

```markdown
# My Driver
