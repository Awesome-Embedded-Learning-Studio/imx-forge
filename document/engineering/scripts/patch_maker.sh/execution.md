---
title: patch_maker.sh · 执行流程与设计
---

# patch_maker.sh · 执行流程与设计

> 这是从 [patch_maker.sh](../patch_maker.sh.md) 拆出来的子页。脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。

## 执行流程

### 总体架构

::: steps patch_maker.sh 从进到出
- 解析参数 | --submodule_path 必填，下划线连字符都认
- 验子模块 | 目录在不在，是不是 git 仓库
- 找分支 | origin/HEAD 当默认分支，当前分支是它就不生成
- 生成 | git format-patch，按 子模块-分支-日期 命名
- 报告 | 文件名和大小
:::
### 函数详解

#### 参数解析

**作用**：解析和验证命令行参数。

**处理流程**：

```bash
while [[ $# -gt 0 ]]; do
    case "$1" in
        --submodule_path=*)
            SUBMODULE_PATH="${1#*=}"
            shift
            ;;
        --output=*)
            OUTPUT_DIR="${1#*=}"
            shift
            ;;
        -h|--help)
            usage
            ;;
        *)
            echo -e "${RED}Error: Unknown option '$1'${NC}"
            usage
            ;;
    esac
done
```

**参数验证**：

1. `--submodule_path` 是必需的
2. 未提供时显示错误和用法
3. 未知选项时显示错误和用法

#### 子模块名称规范化

**作用**：将用户输入的子模块名称转换为标准格式。

**处理步骤**：

```bash
# 1. 移除 third_party/ 前缀
SUBMODULE_NAME="${SUBMODULE_PATH#third_party/}"

# 2. 构造完整路径（先按原名找）
SUBMODULE_FULL_PATH="$REPO_BASE_DIR/third_party/$SUBMODULE_NAME"

# 3. 找不到时把下划线转连字符再试一次（兼容连字符目录）
if [[ ! -d "$SUBMODULE_FULL_PATH" ]]; then
    SUBMODULE_NAME_HYPHEN="${SUBMODULE_NAME//_/-}"
    ...
fi
```

**示例**：

| 输入 | SUBMODULE_NAME | SUBMODULE_FULL_PATH |
|------|----------------|---------------------|
| `linux_mainline` | `linux_mainline` | `PROJECT_ROOT/third_party/linux_mainline` |
| `third_party/linux_mainline` | `linux_mainline` | `PROJECT_ROOT/third_party/linux_mainline` |
| `third_party/uboot-mainline` | `uboot-mainline` | `PROJECT_ROOT/third_party/uboot-mainline` |

**为什么需要规范化**：

1. 用户可能使用不同的命名约定
2. 统一格式避免路径问题
3. 支持从项目根目录或脚本目录的相对路径

#### 默认分支检测

**作用**：检测子模块的默认分支。

**检测方法**：

```bash
# 优先从 origin/HEAD 获取
DEFAULT_BRANCH=$(git symbolic-ref refs/remotes/origin/HEAD 2>/dev/null | sed 's@^refs/remotes/origin/@@')

# 失败时尝试常见的默认分支名
if [[ -z "$DEFAULT_BRANCH" ]]; then
    echo -e "${YELLOW}Warning: Could not detect default branch from origin/HEAD${NC}"
    echo -e "${YELLOW}Trying 'main' or 'master'...${NC}"
    if git rev-parse --verify origin/main >/dev/null 2>&1; then
        DEFAULT_BRANCH="main"
    elif git rev-parse --verify origin/master >/dev/null 2>&1; then
        DEFAULT_BRANCH="master"
    else
        echo -e "${RED}Error: Could not determine default branch${NC}"
        exit 1
    fi
fi
```

**检测顺序**：

1. `origin/HEAD` 符号引用（推荐）
2. `origin/main`（现代标准）
3. `origin/master`（传统标准）

**为什么 origin/HEAD 是首选**：

`origin/HEAD` 是远程仓库的默认分支指针，它指向实际的默认分支（main 或 master）。这是最可靠的检测方式。

#### 当前分支验证

**作用**：获取并验证当前所在的分支。

**检查内容**：

```bash
# 获取当前分支
CURRENT_BRANCH=$(git branch --show-current)

# 检查是否在分支上（不是 detached HEAD）
if [[ -z "$CURRENT_BRANCH" ]]; then
    echo -e "${RED}Error: Not on any branch (detached HEAD state)${NC}"
    exit 1
fi

# 检查是否与默认分支相同
if [[ "$CURRENT_BRANCH" == "$DEFAULT_BRANCH" ]]; then
    echo -e "${YELLOW}Warning: Current branch '$CURRENT_BRANCH' is the same as default branch${NC}"
    echo -e "${YELLOW}No patches will be generated${NC}"
    exit 0
fi
```

**Detached HEAD 状态**：

当 HEAD 直接指向提交而不是分支时，称为 "detached HEAD"。这种状态下：

- 无法生成有意义的补丁（没有分支名）
- 补丁应用后没有分支上下文

脚本会拒绝在这种状态下生成补丁。

#### 补丁生成

**作用**：使用 git format-patch 生成补丁文件。

**执行的命令**：

```bash
git format-patch "origin/$DEFAULT_BRANCH..$CURRENT_BRANCH" --stdout > "$PATCH_FULL_PATH"
```

**命令解释**：

- `format-patch`：git 的补丁生成命令
- `origin/$DEFAULT_BRANCH..$CURRENT_BRANCH`：提交范围（从默认分支到当前分支）
- `--stdout`：输出到标准输出（用于合并到单个文件）
- `> "$PATCH_FULL_PATH"`：重定向到文件

**为什么使用 --stdout**：

默认的 `format-patch` 会为每个提交生成一个单独的文件：

```
0001-first-commit.patch
0002-second-commit.patch
0003-third-commit.patch
```

使用 `--stdout` 将所有合并到一个文件，更易于管理：

```
linux_mainline-feature-branch-20250315.patch
```

#### 补丁文件命名

**作用**：生成包含信息的补丁文件名。

**命名格式**：

```bash
PATCH_FILENAME="${SUBMODULE_NAME}-${CURRENT_BRANCH}-${DATE}.patch"
```

**格式说明**：

```
<子模块名>-<分支名>-<日期>.patch
```

**示例**：

| 子模块 | 分支 | 日期 | 文件名 |
|--------|------|------|--------|
| `linux_mainline` | `feature-uart` | `20250315` | `linux_mainline-feature-uart-20250315.patch` |
| `uboot-mainline` | `fix-emmc` | `20250315` | `uboot-mainline-fix-emmc-20250315.patch` |

**为什么这种命名格式**：

1. **包含子模块名**：明确补丁适用于哪个项目
2. **包含分支名**：描述补丁的功能或用途
3. **包含日期**：区分不同时间生成的补丁

## 设计决策说明

### 为什么使用 git format-patch 而不是 git diff

`git format-patch` 和 `git diff` 都可以生成补丁，但 `format-patch` 更适合这个场景：

| 特性 | git format-patch | git diff |
|------|------------------|----------|
| 包含提交信息 | 是 | 否 |
| 保留作者信息 | 是 | 否 |
| 可用 git am 应用 | 是 | 否 |
| 适合邮件提交 | 是 | 否 |
| 文件大小 | 较大 | 较小 |

`format-patch` 保留了完整的提交历史和元数据，更适合版本控制和代码审查。

### 为什么检测 origin/HEAD

`origin/HEAD` 是远程仓库的默认分支指针，它始终指向实际的默认分支：

```bash
$ git symbolic-ref refs/remotes/origin/HEAD
refs/remotes/origin/main
```

这种方法：

1. **不假设分支名**：不假设是 main 还是 master
2. **跟随上游**：上游改变默认分支时自动适应
3. **符合 Git 惯例**：这是 Git 推荐的方式

### 为什么在当前分支与默认分支相同时退出

如果当前分支与默认分支相同，生成的补丁没有意义：

1. **补丁为空**：没有差异
2. **应用会失败**：会导致冲突
3. **表明工作流错误**：应该在功能分支上工作

脚本会检测这种情况并优雅退出，而不是生成无用的补丁。

### 为什么合并所有提交到一个文件

有两种选择：

1. **每个提交一个文件**：`0001-xxx.patch`, `0002-yyy.patch`
2. **所有提交一个文件**：`feature-xxx.patch`

脚本选择第二种，因为：

1. **易于管理**：一个文件包含整个功能
2. **易于应用**：一次性应用所有更改
3. **易于分享**：只需要分享一个文件

如果需要单独的补丁文件，可以不使用 `--stdout`：

```bash
# 生成多个文件
git format-patch origin/master..HEAD
```

## 相关文档

- [patch_maker.sh](../patch_maker.sh.md) — 回主页:概述、参数、用法
- [patch_maker.sh · 故障排除](./troubleshooting.md)
- [patch_maker.sh · 扩展与最佳实践](./advanced.md)
