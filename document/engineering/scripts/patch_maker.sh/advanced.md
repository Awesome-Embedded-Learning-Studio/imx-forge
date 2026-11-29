---
title: patch_maker.sh · 扩展与最佳实践
---

# patch_maker.sh · 扩展与最佳实践

> 这是从 [patch_maker.sh](../patch_maker.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加补丁头部信息

如果需要在补丁中添加额外的头部信息：

```bash
# 在生成补丁后，添加自定义头部
cat > "$PATCH_FULL_PATH.tmp" << EOF
From: $(git config user.name) <$(git config user.email)>
Subject: [PATCH] Custom patch header
Date: $(date -R)

EOF

cat "$PATCH_FULL_PATH" >> "$PATCH_FULL_PATH.tmp"
mv "$PATCH_FULL_PATH.tmp" "$PATCH_FULL_PATH"
```

### 压缩补丁文件

如果补丁文件较大，可以压缩：

```bash
# 在脚本最后添加
gzip "$PATCH_FULL_PATH"
echo "Compressed patch: ${PATCH_FULL_PATH}.gz"
```

### 生成补丁统计信息

```bash
# 添加补丁统计
git diff --stat "origin/$DEFAULT_BRANCH..$CURRENT_BRANCH" >> "${PATCH_FULL_PATH}.stat"
```

### 支持其他版本控制系统

虽然脚本当前只支持 git，但可以扩展：

```bash
# 检测 VCS 类型
if [[ -d "${SUBMODULE_FULL_PATH}/.git" ]]; then
    # git
elif [[ -d "${SUBMODULE_FULL_PATH}/.hg" ]]; then
    # mercurial
elif [[ -d "${SUBMODULE_FULL_PATH}/.svn" ]]; then
    # subversion
fi
```

## 相关文档

- [patch_maker.sh](../patch_maker.sh.md) — 回主页:概述、参数、用法
- [patch_maker.sh · 执行流程与设计](./execution.md)
- [patch_maker.sh · 故障排除](./troubleshooting.md)
