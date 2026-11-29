---
title: patch_maker.sh · 故障排除
---

# patch_maker.sh · 故障排除

> 这是从 [patch_maker.sh](../patch_maker.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 故障排除

### 常见错误

#### 错误 1：子模块未找到

```
[ERROR] Submodule 'linux_mainline' not found at third_party/linux_mainline
```

**原因**：子模块目录不存在

**解决方法**：

```bash
# 初始化并更新子模块
git submodule update --init --recursive

# 检查子模块列表
ls third_party/
```

#### 错误 2：不是 git 仓库

```
[ERROR] 'third_party/linux_mainline' is not a git repository
```

**原因**：目录存在但不是 git 仓库

**解决方法**：

```bash
# 检查 .git 是否存在
ls -la third_party/linux_mainline/.git

# 如果是文件（子模块），读取内容
cat third_party/linux_mainline/.git

# 重新初始化子模块
git submodule deinit third_party/linux_mainline
git submodule update --init third_party/linux_mainline
```

#### 错误 3：Detached HEAD 状态

```
[ERROR] Not on any branch (detached HEAD state)
```

**原因**：HEAD 不在分支上

**解决方法**：

```bash
# 创建或切换到分支
cd third_party/linux_mainline
git checkout -b my-feature-branch

# 或切换到现有分支
git checkout existing-branch
```

#### 错误 4：当前分支与默认分支相同

```
[WARN] Current branch 'master' is the same as default branch
[WARN] No patches will be generated
```

**原因**：在默认分支上工作

**解决方法**：

```bash
# 创建功能分支
cd third_party/linux_mainline
git checkout -b my-feature-branch

# 进行修改...

# 然后生成补丁
cd ../..
./scripts/patch_maker.sh --submodule_path=linux_mainline
```

#### 错误 5：无提交差异

```
[WARN] No commits found between master and my-branch
```

**原因**：当前分支没有新的提交

**解决方法**：

```bash
# 确保有提交
cd third_party/linux_mainline
git log master..my-branch

# 如果没有输出，说明没有新提交
# 进行一些修改和提交
echo "test" > test.txt
git add test.txt
git commit -m "Test commit"
```

## 相关文档

- [patch_maker.sh](../patch_maker.sh.md) — 回主页:概述、参数、用法
- [patch_maker.sh · 执行流程与设计](./execution.md)
- [patch_maker.sh · 扩展与最佳实践](./advanced.md)
