# patch_maker.sh - 补丁生成工具详解

## 这一页和子页

- 本页：概述、参数、用法、配置。
- [执行流程与设计](./patch_maker.sh/execution.md)：脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。
- [故障排除](./patch_maker.sh/troubleshooting.md)：常见报错、WSL 特有问题、调试技巧。
- [扩展与最佳实践](./patch_maker.sh/advanced.md)：怎么扩展脚本、使用上的建议。

## 脚本概述

`patch_maker.sh` 是 IMX-Forge 项目中用于从子模块更改生成补丁文件的工具。它自动检测子模块的当前分支与默认分支的差异，并生成可应用的补丁文件。

### 核心功能

- **自动分支检测**：自动检测子模块的默认分支
- **差异生成**：基于当前分支与默认分支的差异生成补丁
- **灵活的输出位置**：支持自定义补丁输出目录
- **友好的命名**：自动生成包含子模块名、分支名和日期的补丁文件名
- **提交统计**：显示补丁中包含的提交数量

### 设计理念

这个工具的核心设计思想是"从分支到补丁"的工作流：

1. 开发者在子模块中创建功能分支
2. 进行修改和提交
3. 使用 `patch_maker.sh` 将分支的更改导出为补丁文件
4. 补丁文件可以被版本控制和共享

这种工作流的好处：

- **版本控制友好**：补丁文件可以被 git 管理
- **可追溯**：补丁文件名包含日期和分支信息
- **可复现**：补丁可以应用到相同的上游版本
- **可审查**：补丁内容可以被审查和评论

### 依赖关系

::: dir-tree patch_maker.sh
- `git` — 版本控制工具
- `子模块目录` — third_party/linux_mainline, uboot-mainline, busybox
:::

## 参数说明

### 命令行参数

```bash
./scripts/patch_maker.sh --submodule_path=<name> [--output=<dir>]
```

| 参数 | 必需 | 说明 | 默认值 |
|------|------|------|--------|
| `--submodule_path=<name>` | 是 | 子模块名称或路径 | 无 |
| `--output=<dir>` | 否 | 补丁输出目录 | `patches/<submodule>/` |
| `-h, --help` | 否 | 显示帮助信息 | 无 |

### 子模块名称格式

支持以下格式：

| 输入格式 | 解析结果 |
|----------|----------|
| `linux_mainline` | `linux_mainline` |
| `third_party/linux_mainline` | `linux_mainline` (移除前缀) |
| `uboot-mainline` | `uboot-mainline` |
| `busybox` | `busybox` |

脚本先按输入的原始名字找 `third_party/` 下的目录；找不到时才尝试把下划线换成连字符再找一次（兼容 `uboot-mainline` 这类连字符目录）。`linux_mainline` 目录本身就是下划线命名，保持原名不动。脚本 usage 列出的子模块只有 `linux_mainline`、`uboot-mainline`、`busybox` 三个。

### 输出目录规则

| 指定方式 | 结果 |
|----------|------|
| 未指定 | `patches/<submodule>/` |
| 相对路径 | `PROJECT_ROOT/<relative_path>/` |
| 绝对路径 | `<absolute_path>` |

## 使用示例

### 基本用法

```bash
# 为 linux_mainline 子模块的当前分支生成补丁
./scripts/patch_maker.sh --submodule_path=linux_mainline
```

### 指定输出目录

```bash
# 输出到自定义目录
./scripts/patch_maker.sh --submodule_path=linux_mainline --output=my_patches/
```

### 使用不同的名称格式

```bash
# 使用完整路径（自动去除前缀）
./scripts/patch_maker.sh --submodule_path=third_party/linux_mainline

# 连字符目录（如 uboot-mainline）直接用连字符名
./scripts/patch_maker.sh --submodule_path=uboot-mainline
```

### 输出示例

```
=== Patch Generation Summary ===
Submodule:     linux_mainline
Default branch: master
Current branch: feature-custom-driver
Commits:        3
Output:         /home/user/imx-forge/patches/linux_mainline/linux_mainline-feature-custom-driver-20250315.patch

Generating patch...
✓ Patch generated successfully!
  File: /home/user/imx-forge/patches/linux_mainline/linux_mainline-feature-custom-driver-20250315.patch
  Size: 15K
```

## 工作流程示例

### 典型使用场景

**场景**：为 Linux 内核添加自定义驱动

```bash
# 1. 进入子模块目录
cd third_party/linux_mainline

# 2. 创建功能分支
git checkout -b feature-custom-driver

# 3. 进行修改和提交
vim drivers/mydriver.c
git add drivers/mydriver.c
git commit -m "Add custom driver"

# 4. 回到项目根目录
cd ../..

# 5. 生成补丁
./scripts/patch_maker.sh --submodule_path=linux_mainline

# 6. 补丁现在在 patches/linux_mainline/ 目录
ls patches/linux_mainline/
# linux_mainline-feature-custom-driver-20250315.patch
```

### 应用补丁

**场景**：在其他地方应用生成的补丁

```bash
# 1. 确保子模块在正确的基准版本
cd third_party/linux_mainline
git checkout master
git pull

# 2. 应用补丁
git am ../../patches/linux_mainline/linux_mainline-feature-custom-driver-20250315.patch

# 3. 如果有冲突，解决后继续
git add .
git am --continue
```

## 配置选项

### 默认目录结构

::: dir-tree PROJECT_ROOT/
- `patches/`
  - `linux_mainline/`
    - `linux_mainline-feature-xxx-20250315.patch`
    - `linux_mainline-fix-yyy-20250316.patch`
  - `uboot-mainline/`
    - `uboot-mainline-feature-zzz-20250315.patch`
  - `busybox/`
    - `busybox-config-20250315.patch`
- `third_party/`
  - `linux_mainline/` — 子模块
  - `uboot-mainline/` — 子模块
  - `busybox/` — 子模块
:::

### 支持的子模块

| 名称 | 说明 |
|------|------|
| `linux_mainline` | 上游主线 Linux 内核 |
| `uboot-mainline` | NXP U-Boot |
| `busybox` | BusyBox 工具集 |

## 相关文档

- [Linux 内核补丁工作流](https://www.kernel.org/doc/html/latest/process/submitting-patches.html) - 内核补丁提交规范
- [git format-patch 文档](https://git-scm.com/docs/git-format-patch) - Git 补丁生成命令
- [git am 文档](https://git-scm.com/docs/git-am) - Git 补丁应用命令
