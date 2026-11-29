---
title: 环境验证 · 排错
---

# 环境验证 · 排错

装完跑验证脚本报错、工具链找不到、依赖冲突，这里查。

## 常见问题排查

#### 工具链问题

##### 问题：`arm-none-linux-gnueabihf-gcc: command not found`

**原因**：工具链未安装或未添加到 PATH

**解决方法**：

1. 确认工具链已安装：
   ```bash
   ls /opt/arm-toolchain/
   ```

2. 检查 PATH：
   ```bash
   echo $PATH | grep arm-toolchain
   ```

3. 重新加载环境变量：
   ```bash
   source ~/.bashrc
   ```

4. 如果仍然失败，手动添加到 PATH：
   ```bash
   export PATH="/opt/arm-toolchain/arm-15.2-rel1/bin:$PATH"
   ```

##### 问题：编译时出现 `/usr/bin/ld: cannot find -lxxx`

**原因**：缺少链接库

**解决方法**：

1. 检查库是否存在：
   ```bash
   arm-none-linux-gnueabihf-gcc --print-search-dirs
   ```

2. 安装缺少的库：
   ```bash
   sudo apt install libxxx-dev
   ```

#### 编译问题

##### 问题：U-Boot 编译失败 `error: implicit declaration of function 'xxx'`

**原因**：头文件路径问题或配置不正确

**解决方法**：

1. 清理并重新配置：
   ```bash
   make distclean
   make mx6ull_aes_emmc_defconfig
   make -j$(nproc)
   ```

2. 检查 defconfig 是否正确

##### 问题：内核编译失败 `make: dtc: Command not found`

**原因**：缺少设备树编译器

**解决方法**：

```bash
sudo apt install device-tree-compiler
```

#### 网络调试问题

##### 问题：TFTP 传输超时 `T T T T T`

**原因**：防火墙拦截或网络不通

**解决方法**：

1. 检查 TFTP 服务状态：
   ```bash
   sudo systemctl status tftpd-hpa
   ```

2. 检查端口监听：
   ```bash
   sudo ss -ulnp | grep 69
   ```

3. 配置防火墙规则（见前文）

4. 检查网络连通性：
   ```bash
   ping <开发板IP>
   ```

##### 问题：NFS 挂载失败

**原因**：配置错误或权限问题

**解决方法**：

1. 检查 exports 配置：
   ```bash
   sudo exportfs -v
   ```

2. 检查端口是否固定：
   ```bash
   rpcinfo -p localhost
   ```

3. 测试本地挂载：
   ```bash
   sudo mount -t nfs 127.0.0.1:/path/to/nfs /mnt
   ```

#### WSL2 问题

##### 问题：WSL2 无法访问开发板网络

**原因**：NAT 模式网络隔离

**解决方法**：

切换到 mirrored 模式（见前文 WSL2 Mirrored 模式配置）

##### 问题：WSL2 中 TFTP/NFS 端口不通

**原因**：Windows 防火墙拦截

**解决方法**：

添加 Windows 防火墙规则（见前文 Windows 防火墙配置）

---

## 附录

#### 完整依赖安装命令

```bash
#!/bin/bash
#
# IMX-Forge 完整依赖安装脚本
#

set -e

echo "Installing IMX-Forge dependencies..."

# 基础工具
sudo apt update
sudo apt install -y \
    build-essential \
    git git-lfs \
    bc bison flex \
    device-tree-compiler \
    libssl-dev libgnutls28-dev \
    libncurses-dev \
    python3 python3-pip python3-pyelftools \
    swig \
    zip unzip \
    wget curl \
    rsync

# 调试工具
sudo apt install -y \
    picocom minicom screen \
    tftpd-hpa \
    nfs-kernel-server

# 其他工具
sudo apt install -y \
    qemu-system-arm qemu-user-static \
    cscope global \
    gdb gdbserver \
    perf-tools-linux strace \
    hexedit

echo "Dependencies installed successfully!"
```

> 注：这里的 `gdb` 是宿主原生版本，只用于调试本机 x86 程序；交叉调试用的是工具链自带的 `arm-none-linux-gnueabihf-gdb` 与 rootfs 里的 `gdbserver`，见教程 [debug/01](../../../tutorial/debug/01_gdbserver_remote_debug.md)。

#### 环境变量模板

`~/.bashrc` 添加内容：

```bash
# IMX-Forge Environment
export IMX_FORGE_ROOT="$HOME/imx-forge"

# ARM Toolchain
export ARM_TOOLCHAIN_ROOT="/opt/arm-toolchain"
export ARM_TOOLCHAIN_VERSION="arm-15.2-rel1"
export PATH="${ARM_TOOLCHAIN_ROOT}/${ARM_TOOLCHAIN_VERSION}/bin:${PATH}"

# Cross Compile
export CROSS_COMPILE="arm-none-linux-gnueabihf-"
export ARCH="arm"

# Project Shortcuts
export UBOOT_SRC="$IMX_FORGE_ROOT/third_party/uboot-mainline"
export LINUX_SRC="$IMX_FORGE_ROOT/third_party/linux_mainline"
export BUSYBOX_SRC="$IMX_FORGE_ROOT/third_party/busybox"

# Aliases
alias uboot='cd $UBOOT_SRC'
alias linux='cd $LINUX_SRC'
alias busybox='cd $BUSYBOX_SRC'
alias tftp='cd ~/tftp'
alias nfs='cd $IMX_FORGE_ROOT/rootfs/nfs'
```

#### VSCode 快捷键

| 快捷键 | 功能 |
|--------|------|
| `Ctrl + Shift + B` | 运行构建任务 |
| `Ctrl + P` | 快速打开文件 |
| `Ctrl + G` | 跳转到行 |
| `Ctrl + Shift + F` | 全局搜索 |
| `F5` | 启动调试 |
| `Ctrl + `` ` | 打开终端 |

#### 参考资源

- [ARM 官方工具链下载](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads)
- [U-Boot 官方文档](https://www.denx.de/wiki/U-Boot)
- [Linux 内核文档](https://www.kernel.org/doc/html/latest/)
- [Device Tree 规范](https://www.devicetree.org/)
- [BusyBox 官方网站](https://busybox.net/)

---

**文档版本**：v1.0
**最后更新**：2026-03-15
**维护者**：IMX-Forge 项目团队

## 相关文档

- [环境搭建总览](./index.md)
- [环境验证](./03_verify.md) — 验证脚本本身
