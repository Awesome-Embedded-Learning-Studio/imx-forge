---
title: 驱动工作流 · 已知问题与 FAQ
---

# 驱动工作流 · 已知问题与 FAQ


> 这是从 [驱动开发工作流程](../workflow.md) 拆出来的子页。

## 已知问题
- 版本1.0: 无
```

### 性能优化

#### 1. 并行构建

```bash
# 使用多核编译
export MAKEFLAGS="-j$(nproc)"
./scripts/driver_helper/build_driver.sh --all
```

#### 2. 增量编译

```bash
# 只编译修改的文件
./scripts/driver_helper/build_driver.sh my-driver
```

#### 3. 缓存产物

```bash
# 保留常用版本的产物
mkdir -p out/artifacts_cache
cp -r out/driver_artifacts/my-driver/alpha-board \
      out/artifacts_cache/my-driver-stable
```

### 安全建议

#### 1. 备份重要文件

```bash
# 部署前备份
cp ~/tftp/imx6ull-aes.dtb ~/tftp/imx6ull-aes.dtb.backup
```

#### 2. 测试环境隔离

```bash
# 使用单独的测试目录
./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/my-driver/alpha-board \
  --target=local \
  --local-dir=/tmp/test-env
```

#### 3. 逐步验证

```bash
# 先在本地测试
# 再部署到开发板
# 最后部署到生产环境
```

---

## 常见问题

<details>
<summary><b>❓ 如何切换内核类型？</b></summary>

使用`--kernel`参数：
```bash
# 使用mainline内核
./scripts/driver_helper/build_driver.sh my-driver --kernel=mainline

# 使用imx内核
./scripts/driver_helper/build_driver.sh my-driver
```

</details>

<details>
<summary><b>❓ 如何清理构建产物？</b></summary>

```bash
# 清理特定驱动
./scripts/driver_helper/build_driver.sh --clean my-driver

# 清理所有驱动
./scripts/driver_helper/build_driver.sh --clean --all

# 手动清理产物目录
rm -rf out/driver_artifacts/
```

</details>

<details>
<summary><b>❓ 如何查看可用驱动？</b></summary>

```bash
# 列出所有驱动
./scripts/driver_helper/build_driver.sh --list
```

</details>

<details>
<summary><b>❓ 部署后如何回滚？</b></summary>

```bash
# TFTP部署会自动备份旧文件
# 在~/tftp/目录中查找带时间戳的备份文件
ls -lh ~/tftp/imx6ull-aes-*.dtb

# 恢复备份
cp ~/tftp/imx6ull-aes-20240301120000.dtb ~/tftp/imx6ull-aes.dtb
```

</details>

<details>
<summary><b>❓ 如何调试设备树问题？</b></summary>

```bash
# 1. 查看设备树结构
./scripts/driver_helper/show_device_tree.sh output.dtb --all

# 2. 搜索特定节点
./scripts/driver_helper/show_device_tree.sh output.dtb --search "compatible"

# 3. 在目标板上查看加载的设备树
cat /sys/firmware/devicetree/base/my-driver/compatible
```

</details>

---

## 附录

### 快速参考卡

#### 构建命令
```bash
# 单个驱动
./scripts/driver_helper/build_driver.sh <驱动> [板卡]

# 所有驱动
./scripts/driver_helper/build_driver.sh --all

# 列出驱动
./scripts/driver_helper/build_driver.sh --list

# 清理产物
./scripts/driver_helper/build_driver.sh --clean <驱动>
```

#### 部署命令
```bash
# 交互式部署
./scripts/driver_helper/deploy_driver.sh <产物目录>

# 直接部署
./scripts/driver_helper/deploy_driver.sh <产物目录> --target=<类型>
```

#### 审查命令
```bash
# 审查产物
./scripts/driver_helper/review_driver.sh <驱动> [板卡]
```

#### 设备树命令
```bash
# 查看设备树
./scripts/driver_helper/show_device_tree.sh <设备树文件>

# 搜索节点
./scripts/driver_helper/show_device_tree.sh <设备树文件> --search "<关键词>"

# 完整显示
./scripts/driver_helper/show_device_tree.sh <设备树文件> --all
```

### 产物目录结构

::: dir-tree out/driver_artifacts/<驱动>/<板卡>/
- `<驱动>.ko` — 驱动模块
- `<板卡>-<驱动>.dtb` — 设备树文件
- `build_info.txt` — 构建信息
:::

### 相关文档

- **[系统总览](../overview.md)** - 了解系统概况
- **[架构设计](../architecture/)** - 深入理解系统原理
- **[脚本参考](../overview.md)** - 详细脚本文档
- **[错误排查指南](../troubleshooting.md)** - 常见问题解决

---

**返回目录** → [README](../README.md)
**继续学习** → [架构设计文档](../architecture/)
