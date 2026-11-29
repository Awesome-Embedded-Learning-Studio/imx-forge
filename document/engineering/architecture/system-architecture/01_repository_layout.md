---
title: 仓库目录布局
---

# 仓库目录布局

## 顶层目录树

::: dir-tree imx-forge/
- `assets/` — 项目图片资源（logo、首页截图、横幅）
- `changelog/` — 变更日志
- `develop/` — 开发辅助脚本（文档检查等）
- `docker/` — Docker 构建环境（Dockerfile、国内镜像配置）
- `document/` — 文档站源文件，VitePress 从这里生成站点
  - `tutorial/` — 教程 13 卷
  - `engineering/` — 工程文档（架构、CI、脚本手册）
  - `community/` — 社区（技术笔记、问答、贡献者）
  - `reference/` — 参考手册索引
  - `todo/` — 路线图与待办
- `driver/` — 自研驱动与板级配置
  - `01_tutorial_chardev_base/` 到 `23_tutorial_rtc_snvs/` — 教程配套的 23 个驱动
  - `base_driver/` — 基础驱动框架
  - `device_tree/alpha-board/` — Alpha 板的设备树（`linux/` 和 `uboot/` 各一份）
  - `firmwares/` — 固件与法规库
  - `application/` — 板端应用
- `examples/` — 示例工程（light-meter、qemu-hello、qt 等）
- `host/` — 主机侧工具
- `out/` — 构建产物，`.gitignore` 排除
- `patches/` — 对子模块源码的补丁，按组件分目录
- `rootfs/` — 根文件系统配置
  - `buildroot/` — BR2_EXTERNAL 树：defconfig、fragment、overlay、post-build
  - `overlay/` — 旧版 rootfs overlay（buildroot 接管前的）
  - `nfs/` — NFS 调试用的 rootfs 目录，内容脚本生成
  - `src/` — 旧版 rootfs 源文件
- `scripts/` — 构建与工具脚本，详见构建系统卷
- `site/` — VitePress 站点配置与主题
- `third_party/` — Git 子模块
- `tools/` — 第三方工具
:::

## 各目录的维护方式

| 目录 | 谁维护 | 进不进 git |
|------|-------|-----------|
| `scripts/`、`patches/`、`driver/`、`document/` | 项目维护 | 进 |
| `rootfs/buildroot/` | 项目维护 | 进 |
| `rootfs/nfs/` | 脚本生成 | 目录进，内容不进 |
| `third_party/` | 各上游 | 只进 gitlink（子模块指针） |
| `out/` | 脚本生成 | 不进 |

## Git 子模块

`.gitmodules` 里登记了六个，都是 `shallow = true` 加 `ignore = dirty`：

| 子模块 | 当前 pin | 用途 |
|-------|---------|------|
| `uboot-mainline` | v2026.10 | 引导加载器，上游 u-boot/u-boot |
| `linux_mainline` | v7.2.9 | 内核，唯一一条轨，上游 stable 树 |
| `buildroot` | 2026.02 | 根文件系统构建 |
| `busybox` | 跟随 buildroot | 由 buildroot 拉起，不再单独构建 |
| `qemu` | 见 `.gitmodules` | 板级模拟器 |
| `buildmeter` | 见 `.gitmodules` | 构建进度条工具，本组织的仓库 |

都在 `third_party/` 下，上游地址见 `.gitmodules`。

`shallow = true` 是浅克隆，不拉全部历史，内核这种仓库能省很多空间。`ignore = dirty` 是打完补丁后 `git status` 不显示子模块脏，主仓库不会被噪声干扰。

初始化：

```bash
git submodule update --init --recursive third_party/uboot-mainline third_party/linux_mainline
```

`release-all.sh` 启动时会检查本次要用的子模块有没有初始化，没初始化就报错。

## out/ 里有什么

::: dir-tree out/
- `release-latest/` — 走流水线时的产物，详见构建系统卷
- `linux/`、`uboot/` — 单独跑构建脚本时的产物
- `firmwares/` — wireless-regdb 法规库
- `third_party/` — Qt6 等第三方库的构建产物
- `driver_artifacts/` — 外挂驱动编译产物
- `release-<时间戳>/` — 流水线归档的旧产物
:::

每个子目录的详细内容见 [环境变量与构建产物](../build-system/04_environment_and_outputs.md)。

## 相关文档

- [构建系统 · 脚本一览](../build-system/02_scripts.md) — `scripts/` 下每个脚本干什么
- [补丁系统](../patch-system/) — `patches/` 的组织方式
