---
title: 构建中的补丁流程
---

# 构建中的补丁流程

`build-uboot.sh --release` 和 `build-linux.sh --release` 走 `lib/release.sh` 的编排：先把源码树恢复到干净的上游状态，再打补丁，再编译。这样每次 release 构建的起点都可复现。

## release_prepare 做的五步

```mermaid
flowchart TD
    S(["release_prepare 组件 源码目录 补丁参数"]) --> E["设 SOURCE_DATE_EPOCH<br/>U-Boot 取当前时间 / Linux 固定 2021-01-01"]
    E --> R["_release_reset_to_gitlink<br/>git reset --hard 到主仓库锁定的 commit<br/>git clean -fdx"]
    R --> M["记元数据<br/>commit / describe / branch"]
    M --> B["_release_create_branch<br/>建 release-<日期时间> 分支"]
    B --> P["_release_apply_patch"]
    P --> D{"组件是?"}
    D -- uboot --> U["补丁参数是文件路径<br/>必须存在,否则 exit 1"]
    D -- linux --> L["补丁参数是目录<br/>目录不存在或为空就跳过,不报错"]
    U --> A["git apply --check<br/>失败试 --3way"]
    L --> A
    A --> F(["源码树 = 上游 tag + 补丁"])
```

`reset --hard` 加 `clean -fdx` 会**丢掉源码树里所有未提交的改动**。脚本会先打一行 `log_warn` 提醒。要留的改动先在子模块里 commit。

## 为什么 U-Boot 和 Linux 不一样

| 组件 | 补丁参数 | 缺补丁时 |
|------|---------|---------|
| U-Boot | 文件路径 | 报错退出。没有补丁的 U-Boot 编出来没有板级文件，没意义 |
| Linux | 目录路径 | 跳过，继续构建。内核本来就零补丁 |

Linux 那个分支现在永远走“跳过”，`patches/linux_mainline/` 不存在。留着这段逻辑是历史原因，以后内核真要加补丁不用改脚本。

## 和手动打补丁的区别

| | `apply_patches.sh` | `release.sh` 的 `_release_apply_patch` |
|---|---|---|
| 触发 | 手动或 CI | `build-*.sh --release` |
| 先 reset 吗 | 不 reset，在当前工作区打 | 先 reset 到 gitlink 再打 |
| 选哪个补丁 | 目录里最新的 | 同左 |
| 应用失败 | `--3way`，再失败给排查提示退出 | `--check`，失败试 `--3way`，再失败退出 |

手动打完补丁的源码树，再跑 `--release` 会被 reset 掉重打一遍。所以**改源码调试的时候用不带 `--release` 的构建**，验证完再用 `--release` 出正式产物。

## 流水线里的位置

`release-all.sh` 的 Stage 1 和 Stage 2 都带 `--release`：

```bash
bash "${SCRIPT_DIR}/build_helper/build-uboot.sh" --release
bash "${SCRIPT_DIR}/build_helper/build-linux.sh" --release    # 可加 --fast-build
```

所以走流水线时补丁一定是自动打的，不用提前手动 `apply_patches.sh`。

## CI 里

CI 的 `ci-full` 和 `ci-build` 在构建前 `git submodule update --init --recursive`，然后直接跑 `release-all.sh` 或单个 `build-*.sh --release`。补丁在这一步自动打。详见 [CI/CD 卷](../../ci/)。

## 相关文档

- [lib/release.sh 手册](../../scripts/lib/release.sh.md) — 每个函数的源码级说明
- [补丁排错](./03_troubleshooting.md)
- [构建流水线](../build-system/01_pipeline.md) — Stage 1、2 在哪
