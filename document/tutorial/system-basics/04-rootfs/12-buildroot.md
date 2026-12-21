# 从最小系统走向 Buildroot

[上一课](11-minimal.md)的文件清单只有三行，咱们就能让自己写的 C 程序运行。如果现在请您加上登录功能和常用命令，手工维护的清单就越来越长了。每次换了工具链，还得核对新程序需要的动态加载器和共享库。咱们去看看本仓是怎样把其中一部分工作交给 Buildroot 的。

## 哪些东西由 Buildroot 生成

在 [Buildroot 手册的介绍](https://buildroot.org/downloads/manual/manual.html#_about_buildroot)里，您能看到从工具链到引导程序的构建选项。请您继续读到下面的例子：

```text
you can for example use an existing cross-compilation toolchain, and build
only your root filesystem with Buildroot.
```

`only` 限定的是这个例子。咱们已经有了交叉编译器，就可以只让 Buildroot 准备用户空间的文件。您在别的项目里看到 Buildroot 同时编译内核，也跟手册的说法相符。

请您回到开发电脑的仓库根目录。咱们只查主仓里的配置，即使还没有下载 Buildroot 子模块也能做完下面的练习。

```bash
cfg=rootfs/buildroot/configs/imx6ull_aes_defconfig
grep -E '^BR2_(arm|cortex_a7|TOOLCHAIN_EXTERNAL|TOOLCHAIN_EXTERNAL_GCC_15|INIT_BUSYBOX|TARGET_GENERIC_GETTY_PORT|PACKAGE_BUSYBOX_CONFIG|ROOTFS_OVERLAY)=' "$cfg"
```

咱们从[板级配置](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/rootfs/buildroot/configs/imx6ull_aes_defconfig)里挑几行，跟虚拟机实验的设置对照：

| 配置 | 对板子意味着什么 | 跟本课实验有什么不同 |
|---|---|---|
| `BR2_cortex_a7=y` | 用户程序按 Cortex-A7 目标配置 | `virt` 选用的 CPU 是 Cortex-A15 |
| `BR2_TOOLCHAIN_EXTERNAL=y` | 使用外部工具链 | 板级配置还指定了 GCC 15 等条件，不能拿第一卷的 14.3 实测代替板级验证 |
| `BR2_INIT_BUSYBOX=y` | 让 BusyBox 提供 init | 课程实验用咱们自己写的 `/init` |
| `BR2_TARGET_GENERIC_GETTY_PORT="ttymxc0"` | 指定板级串口登录服务的端口 | 虚拟板用 `ttyAMA0`，最小系统还没装登录程序 |
| `BR2_ROOTFS_OVERLAY` | 提供要补进目标目录的文件 | 手写归档时咱们逐项指定放进去的文件 |

## 只加一个配置文件，应该放在哪里

假设您希望开机后能找到 `/etc/nightlight.conf`。请您查一下仓库的扩展目录，看看它现在装了什么：

```bash
ls -la rootfs/buildroot/overlay
grep -nE 'BR2_EXTERNAL_DIR=|TARGET_DIR=|RELEASE_ROOTFS=|rsync ' scripts/build_helper/build-buildroot.sh
```

笔者检查时这里只放了一份说明。`overlay` 里的目录结构相对于将来的根目录。要增加上面的文件，咱们可以在 `overlay` 里新建 `etc` 目录，再把配置放到里面的 `nightlight.conf`。如果程序没有实现读取配置的逻辑，文件即使进了镜像也不会改变程序里的阈值。您要是希望只有选中应用时才安装配置，最好让应用自己的[软件包安装规则](../../buildroot/07_custom_package.md)负责。

再看[构建脚本同步目标目录的地方](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/scripts/build_helper/build-buildroot.sh#L217-L240)。咱们从 Buildroot 输出的 `target/` 取用户空间文件，再由仓库的脚本准备板级镜像。`target/` 里只有准备装进系统的文件，您在里面找不到分区表。想查各个输出目录的用途，请您翻到[构建原理](../../buildroot/01_how_buildroot_works.md)。准备做板级实验时咱们再读[首次构建](../../buildroot/02_first_build.md)。

## 哪一步能证明您的改动生效了

如果您只改了目标目录里的一个文件，重建时原来的配置可能会覆盖它。您改了源配置也得检查最终镜像里实际装进去的内容。咱们在本篇只核对了配置与脚本，还没有验证板级镜像的启动过程。

接下来请您回到第一卷的实验目录。咱们保留原来的程序和根文件系统，动手[替换内核并核对启动时的版本](../05-labs/01-swap-kernel.md)。
