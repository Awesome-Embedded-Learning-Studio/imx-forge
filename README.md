
<div align="center">

<img src="assets/README/imx-forge-banner.png" alt="IMX-FORGE — i.MX6ULL 嵌入式 Linux 开发工坊，钢蓝电路板与橙色锻造火光芯片横幅" width="100%">

**一个正在持续演进和维护的NXP imx6ull的学习仓库！**

[![CI](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/actions/workflows/ci-build.yml/badge.svg)](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/actions/workflows/ci-build.yml)
[![Tag](https://img.shields.io/github/v/tag/Awesome-Embedded-Learning-Studio/imx-forge?sort=semver&style=flat-square&label=Tag&color=blue)](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/tags)
[![Latest Stable](https://img.shields.io/github/v/release/Awesome-Embedded-Learning-Studio/imx-forge?style=flat-square&label=latest%20stable&color=blue)](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/releases/latest)
[![License](https://img.shields.io/badge/License-MIT-orange?style=flat-square)](LICENSE)
[![Contributors](https://img.shields.io/github/contributors/Awesome-Embedded-Learning-Studio/imx-forge?style=flat-square)](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/graphs/contributors)
[![Docker](https://img.shields.io/badge/Docker-supported%20%EF%83%8B-blue?style=flat-square)](docker/README.md)
[![WSL2](https://img.shields.io/badge/WSL2-Tested%20%26%20OK-brightgreen?style=flat-square)](document/QUICK_START.md)
[![QQ](https://img.shields.io/badge/QQ-645248275-12B7F5?style=flat-square&logo=qq&logoColor=white)](https://qm.qq.com/q/tEsFhL8eB2)

</div>

---

## 💬 有问题？这里请

<div align="center">

<img src="site/.vitepress/public/qq-group.svg" alt="IMX-Forge 技术交流 QQ 群二维码" width="180">

**QQ 交流群：[645248275](https://qm.qq.com/q/tEsFhL8eB2)**

搭建环境卡住、内核跑不起来、驱动写了没反应……欢迎进群与作者和同学们一起踩坑。

[💬 点击加入群聊](https://qm.qq.com/q/tEsFhL8eB2) · 或手机 QQ 扫描上方二维码

</div>

---

## ✨ 这啥玩意 / Man, What's this

这是 AELS 的，面向nxp i.mx6ull的嵌入式Linux学习仓库。目前，参照的开发板是正点原子的imx6ull开发板！

### 🔧 有啥呢这里 / Any Interesting Features

- 🐳 **开箱即用的开发环境**：环境配置永远是一座大山，所以我们提供Docker来让您少踩坑~；以及教程支持WSL环境的开发，再也不用安装VMWare来回切换自己的开发环境了~
- 🐧 **最新的内核支持**：是的，目前我们正在使用的是几乎最新的内核版本！因为我们时不时会更新一下，这里的话就麻烦您前往 `third_party/linux_mainline` 看一下对应的commit~
- 📚 **持续完善的路线**：嵌入式的学习我们也在探索，我们尝试覆盖从工具链与环境配置，uboot到Kernel，再到根文件系统常识，再到驱动，最后尝试做一些小玩具。。。我们仍然再努力！

看起来还行？点击一下下面的图片呢？

<p align="center">
  <a href="https://awesome-embedded-learning-studio.github.io/imx-forge/">
    <img src="assets/README/home.png" alt="在线文档站首页预览 · 点击进入" width="860">
  </a>
</p>

---

## 🚀 启动启动 / Bootstrap from Here

```bash
git clone --recurse-submodules https://github.com/Awesome-Embedded-Learning-Studio/imx-forge.git
cd imx-forge

# 拉取预构建镜像（Ubuntu 24.04 + 工具链 + 全部依赖，约 2GB）
docker pull ghcr.io/awesome-embedded-learning-studio/imx-forge:latest
docker run -it --rm -v $(pwd):/workspace ghcr.io/awesome-embedded-learning-studio/imx-forge:latest

# 一键构建完整系统（默认 eMMC 镜像）
./scripts/release-all.sh
```

<details>
<summary><b>更多选项</b></summary>

- **锁定版本**：`docker pull ghcr.io/awesome-embedded-learning-studio/imx-forge:v1.0.0`（首个轻量可用版；历史 `v0.5` 仅作路线图里程碑）。
- **SD/eMMC 双介质**：`./scripts/release-all.sh --boot-media both`。
- **Qt6 rootfs**（默认不含，增量补不浪费前面的编译）：
  ```bash
  ./scripts/build_helper/build-buildroot.sh --with-qt6    # 增量补 Qt6 到 out/release-latest/rootfs
  ./scripts/release-all.sh --continue --stage 5           # 用带 Qt6 的 rootfs 重打包镜像
  ```
  详见 [release-all.sh 文档](document/engineering/scripts/release-all.sh.md)。
- **本地构建镜像 / 国内加速**：`cd docker && docker build -t imx-forge:latest .`（国内可用 `Dockerfile.cn`）；ghcr.io 拉取慢见 [Docker 镜像加速](docker/README.md#国内用户加速)。

</details>

不是自己想要的？或者感觉有点发懵？看看下面的**详细配置**！

- [QUICK_START.md](document/QUICK_START.md) 
- [Docker 指南](docker/README.md) 
- [WSL2 教程](document/tutorial/start/06_docker_basics.md#wsl2-安装)

---

## 🤝 贡献 / Contributing

我们仍然在努力！因为一部分内容出于时间原因维护吃力，可能会有部分的LLM参与教程，所以，我们热烈的欢迎任何朋友在QQ群，或者是issue中汇报发现的任何大大小小的问题，或者是干脆提出疑问！不管是[报告 Bug](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues)，还是[提出功能](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues)！

或者您已经有自己的想法，我们仍然欢迎您提交代码[提交代码](CONTRIBUTING.md)

## ❤ 感谢各位朋友们 / Thanks Friends

感谢 [所有的贡献者](CONTRIBUTORS.md)！你们的到来让这个项目变得更加优秀！

---

## 📄 开源协议

MIT —— 详见 [LICENSE](LICENSE)。若补丁源自 GPL 授权的上游 U-Boot，则保留其原始 GPL-2.0 许可证。

所以，随便Fork，随便改，随便用，Anyway╮(╯▽╰)╭！

---

<div align="center">

**用 🔥 和无数串口终端堆出来的工程。希望我们可以更方便地自定义自己的 i.MX6ULL 系统。**

[⭐ Star](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge) · [🍴 Fork](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/fork) · [💬 QQ 群](https://qm.qq.com/q/tEsFhL8eB2) · [📢 Issues](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues)

</div>
