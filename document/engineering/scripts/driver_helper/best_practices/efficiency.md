---
title: 驱动最佳实践 · 工作效率技巧
---

# 驱动最佳实践 · 工作效率技巧


> 这是从 [驱动开发最佳实践](../best_practices.md) 拆出来的子页。

## 工作效率技巧

### 1. 脚本自动化

#### 创建快速构建脚本

```bash
#!/bin/bash
# ~/bin/quick-build.sh
# 快速构建和部署脚本

DRIVER_NAME="${1:?Usage: $0 <driver-name>}"
BOARD="${2:-alpha-board}"

set -e

# 构建
echo "🔨 Building $DRIVER_NAME..."
./scripts/driver_helper/build_driver.sh "$DRIVER_NAME" "$BOARD"

# 部署到TFTP
echo "📦 Deploying to TFTP..."
./scripts/driver_helper/deploy_driver.sh \
  "out/driver_artifacts/$DRIVER_NAME/$BOARD" \
  --target=tftp

echo "✅ Done!"
```

#### 使用别名加速常用操作

```bash
# 添加到 ~/.bashrc 或 ~/.zshrc

# 快速构建
alias bd='f() { ./scripts/driver_helper/build_driver.sh $@; }; f'

# 快速部署
alias dd='f() { ./scripts/driver_helper/deploy_driver.sh $@; }; f'

# 快速查看日志
alias dlog='dmesg | tail -50'

# 快速重载驱动
alias reload='f() { sudo rmmod $1; sudo insmod $1.ko; dmesg | tail -10; }; f'

# 快速查看模块
alias lsmod='lsmod | grep -i'

# 快速查看模块信息
alias modinfo='modinfo'
```

---

### 2. IDE配置

#### VSCode配置

创建 `.vscode/settings.json`:

```json
{
  "files.associations": {
    "*.dts": "c",
    "*.dtsi": "c"
  },
  "C_Cpp.default.configurationProvider": "ms-vscode.Makefile",
  "files.exclude": {
    "**/*.o": true,
    "**/*.ko": true,
    "**/*.mod.c": true,
    "**/.tmp_versions": true
  },
  "editor.formatOnSave": true,
  "editor.tabSize": 8,
  "editor.insertSpaces": false,
  "files.encoding": "utf8"
}
```

创建 `.vscode/tasks.json`:

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "Build Driver",
      "type": "shell",
      "command": "./scripts/driver_helper/build_driver.sh",
      "args": ["${input:driverName}", "alpha-board"],
      "problemMatcher": [],
      "presentation": {
        "reveal": "always",
        "panel": "new"
      }
    },
    {
      "label": "Deploy to TFTP",
      "type": "shell",
      "command": "./scripts/driver_helper/deploy_driver.sh",
      "args": [
        "out/driver_artifacts/${input:driverName}/alpha-board",
        "--target=tftp"
      ],
      "problemMatcher": []
    }
  ],
  "inputs": [
    {
      "id": "driverName",
      "description": "Driver name",
      "default": "example-driver",
      "type": "promptString"
    }
  ]
}
```

---

### 3. 快速验证技巧

#### 一键验证脚本

```bash
#!/bin/bash
# ~/bin/verify-driver.sh
# 快速验证驱动是否正常工作

DRIVER="${1:?Usage: $0 <driver.ko>}"

set -e

echo "🔍 Verifying $DRIVER..."

# 检查文件
echo "1️⃣ Checking file..."
if [ ! -f "$DRIVER" ]; then
    echo "❌ File not found: $DRIVER"
    exit 1
fi
echo "✅ File exists"

# 检查模块信息
echo "2️⃣ Checking module info..."
modinfo "$DRIVER" > /dev/null
echo "✅ Module info OK"

# 尝试加载
echo "3️⃣ Loading module..."
sudo insmod "$DRIVER"
echo "✅ Module loaded"

# 检查日志
echo "4️⃣ Checking kernel log..."
dmesg | tail -5
echo "✅ Check log above"

# 卸载
echo "5️⃣ Unloading module..."
sudo rmmod "${DRIVER%.ko}"
echo "✅ Module unloaded"

echo "🎉 All checks passed!"
```

---

### 4. 批量操作技巧

#### 批量编译多个驱动

```bash
# 编译所有驱动
./scripts/driver_helper/build_driver.sh --all

# 只编译alpha板的驱动
./scripts/driver_helper/build_driver.sh --all --board=alpha-board

# 使用特定内核编译所有驱动
./scripts/driver_helper/build_driver.sh --all
```

#### 批量清理

```bash
# 清理所有驱动
./scripts/driver_helper/build_driver.sh --clean --all

# 清理特定驱动
./scripts/driver_helper/build_driver.sh --clean my-driver
```

---
