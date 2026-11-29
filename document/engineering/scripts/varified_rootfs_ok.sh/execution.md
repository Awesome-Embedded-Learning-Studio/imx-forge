---
title: varified_rootfs_ok.sh · 执行流程与设计
---

# varified_rootfs_ok.sh · 执行流程与设计

> 这是从 [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) 拆出来的子页。脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。

## 执行流程

### 总体架构

脚本的执行流程分为六个阶段：

::: steps varified_rootfs_ok.sh 从进到出
- 解析参数 | --rootfs-dir 指向要校验的目录
- 安全检查 | 目录不能是 / 或它的解析结果
- 必需目录 | bin、sbin、usr 得在，缺了报错退出
- 完整性校验 | 逐项查文件和目录，缺了记一笔
- Qt 产物 | rootfs 里有 Qt 时查 libQt6Core 和 linuxfb 插件，没有就跳过
:::
### 函数详解

#### check_directory_safe()

**作用**：防止脚本误操作系统根目录。

**安全机制**：

```bash
# 检查 1：路径是否恰好是 "/"
if [[ "$dir" == "/" ]]; then
    log_error "Rootfs directory cannot be '/'"
    return 1
fi

# 检查 2：解析后的绝对路径是否是 "/"
abs_dir="$(cd "$dir" 2>/dev/null && pwd)"
if [[ "$abs_dir" == "/" ]]; then
    log_error "Rootfs directory resolves to '/' (unsafe)"
    return 1
fi
```

**为什么需要这个检查**：

Rootfs 验证脚本会创建目录、修改文件。如果误将 rootfs 目录指定为系统根目录，会破坏主机系统。这个检查提供了基本的安全保护。

#### check_required_dirs()

**作用**：验证 Rootfs 是否具备基本条件。

**必需目录**：

```bash
REQUIRED_DIRS=("bin" "sbin" "usr")
```

**检查逻辑**：

```bash
for dir in "${REQUIRED_DIRS[@]}"; do
    if [[ -d "${rootfs}/${dir}" ]]; then
        found+=("$dir")
    else
        missing+=("$dir")
    fi
done

if [[ ${#missing[@]} -gt 0 ]]; then
    log_error "Missing required directories: ${missing[*]}"
    return 1
fi
```

**为什么检查这三个目录**：

- `/bin`：存放基本命令（BusyBox 链接）
- `/sbin`：存放系统管理命令
- `/usr`：存放用户程序和库

如果这三个目录不存在，说明 BusyBox 没有正确安装，Rootfs 无法使用。

#### create_rootfs_structure()

**作用**：创建标准的 Rootfs 目录结构。

**创建的目录**：

```bash
ROOTFS_DIRS=("bin" "dev" "etc" "lib" "mnt" "proc" "root" "sbin" "sys" "tmp" "usr" "home")
```

**目录用途对照**：

| 目录 | 用途 | 创建时机 |
|------|------|----------|
| `bin` | 基本命令 | BusyBox 安装时创建 |
| `sbin` | 系统命令 | BusyBox 安装时创建 |
| `usr` | 用户程序 | BusyBox 安装时创建 |
| `dev` | 设备文件 | 脚本创建 |
| `etc` | 配置文件 | 脚本创建 |
| `lib` | 共享库 | 脚本创建 |
| `proc` | 进程信息（虚拟） | 脚本创建 |
| `sys` | 内核信息（虚拟） | 脚本创建 |
| `tmp` | 临时文件 | 脚本创建 |
| `mnt` | 挂载点 | 脚本创建 |
| `root` | root 用户主目录 | 脚本创建 |
| `home` | 普通用户主目录 | 脚本创建 |

**linuxrc 链接创建**：

```bash
if [[ ! -e "$linuxrc" ]]; then
    log_info "Creating linuxrc -> bin/busybox symlink"
    ln -sf bin/busybox "$linuxrc"
fi
```

`linuxrc` 是传统 Linux 的初始化程序路径。内核在启动时如果找不到 `/sbin/init`，会尝试执行 `/linuxrc`。通过创建这个符号链接，确保系统能够找到 BusyBox 的 init。

#### create_fstab()

**作用**：创建文件系统挂载表。

**生成内容**：

```bash
#<file system>  <mount point>   <type>  <options>   <dump>  <pass>
proc            /proc           proc    defaults    0       0
tmpfs           /tmp            tmpfs   defaults    0       0
sysfs           /sys            sysfs   defaults    0       0
```

**各字段含义**：

- `proc /proc proc`：挂载 proc 虚拟文件系统（进程信息）
- `tmpfs /tmp tmpfs`：挂载 tmpfs 到 /tmp（内存文件系统，减少 Flash 写入）
- `sysfs /sys sysfs`：挂载 sysfs 虚拟文件系统（内核设备信息）

**为什么使用 tmpfs**：

嵌入式系统通常使用 Flash 存储。频繁写入会缩短 Flash 寿命。将 `/tmp` 挂载为 tmpfs 可以：

1. 减少对 Flash 的写入
2. 提高临时文件访问速度
3. 重启后自动清理

#### create_rcs()

**作用**：创建系统初始化脚本。

**生成内容**：

```bash
#!/bin/sh
#
# System initialization script
#

PATH=/sbin:/bin:/usr/sbin:/usr/bin:$PATH
LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/lib:/usr/lib
export LD_LIBRARY_PATH

# Mount all filesystems specified in fstab
mount -a

# Create and mount devpts for pseudo-terminal support
mkdir -p /dev/pts
mount -t devpts devpts /dev/pts

# Populate /dev with device nodes
mdev -s
```

**脚本逐行解析**：

1. **PATH 设置**：确保系统能找到常用命令
2. **LD_LIBRARY_PATH**：指定动态库搜索路径
3. **mount -a**：读取 /etc/fstab，挂载所有文件系统
4. **mkdir -p /dev/pts && mount -t devpts**：挂载伪终端（SSH 等需要）
5. **mdev -s**：扫描 /sys 目录并创建设备节点

**关于 mdev**：

`mdev` 是 BusyBox 的设备管理器，相当于精简版的 udev。`-s` 选项表示"扫描"模式，在系统启动时创建所有已检测到的设备节点。

#### create_inittab()

**作用**：创建 init 进程配置文件。

**生成内容**：

```bash
# /etc/inittab - init process configuration

# System initialization
::sysinit:/etc/init.d/rcS

# Console getty (askfirst = prompt before starting shell)
console::askfirst:-/bin/sh

# Restart handling
::restart:/sbin/init

# Ctrl+Alt+Del handling
::ctrlaltdel:/sbin/reboot

# Shutdown actions
::shutdown:/bin/umount -a -r
::shutdown:/sbin/swapoff -a
```

**inittab 格式**：

```
<id>:<runlevels>:<action>:<process>
```

**各行解析**：

| 行 | action | process | 说明 |
|----|--------|---------|------|
| sysinit | sysinit | /etc/init.d/rcS | 启动时首先执行 |
| console | askfirst | -/bin/sh | 控制台 shell，启动前提示用户 |
| restart | restart | /sbin/init | init 重启时执行 |
| ctrlaltdel | ctrlaltdel | /sbin/reboot | Ctrl+Alt+Del 时重启 |
| shutdown | shutdown | umount/swapoff | 关机时卸载文件系统 |

**askfirst 的作用**：

`askfirst` 会在启动 shell 前显示 "Please press Enter to activate this console."，让用户有时间看到启动信息，避免日志被登录提示淹没。

#### run_third_party_installs()

**作用**：执行第三方安装脚本，扩展 Rootfs 功能。

**查找脚本**：

```bash
find "$THIRD_PARTY_INSTALL_DIR" -maxdepth 1 -name "*.sh" -type f -print0 | sort -z
```

**执行环境**：

```bash
export ROOTFS_DIR="$rootfs"
export PROJECT_ROOT="$PROJECT_ROOT"

bash "$script"
```

**错误处理**：

```bash
if bash "$script"; then
    log_info "    $name completed"
else
    log_warn "    $name failed (continuing anyway)"
fi
```

即使某个脚本失败，也会继续执行其他脚本。这种设计允许部分功能失败而不影响整体流程。

**典型第三方脚本**：

1. **install_libc.sh**：复制工具链的库文件到 Rootfs
2. **install_openssl.sh**：安装 OpenSSL 库（可能存在）
3. **custom_app.sh**：安装自定义应用

#### verify_rootfs()

**作用**：最终验证 Rootfs 完整性。

**验证项目**：

```bash
# 1. 检查目录
for dir in "${ROOTFS_DIRS[@]}"; do
    if [[ -d "${rootfs}/${dir}" ]]; then
        log_debug "  ${dir}/ exists"
    else
        log_error "  ${dir}/ missing"
        all_ok=0
    fi
done

# 2. 检查 linuxrc
if [[ -e "${rootfs}/linuxrc" ]]; then
    log_debug "  linuxrc exists"
fi

# 3. 检查配置文件
config_files=("etc/fstab" "etc/init.d/rcS" "etc/inittab")
for file in "${config_files[@]}"; do
    if [[ -f "${rootfs}/${file}" ]]; then
        log_debug "  ${file} exists"
    else
        log_error "  ${file} missing"
        all_ok=0
    fi
done
```

**验证标准**：

| 类别 | 项目 | 必需性 |
|------|------|--------|
| 目录 | bin, sbin, usr, dev, etc, lib, proc, sys, tmp, mnt, root, home | 必需 |
| 链接 | linuxrc | 推荐 |
| 配置 | etc/fstab | 必需 |
| 配置 | etc/init.d/rcS | 必需 |
| 配置 | etc/inittab | 必需 |

## 设计决策说明

### 为什么需要验证 Rootfs

Rootfs 的完整性直接影响系统能否启动。常见问题包括：

1. **目录缺失**：程序找不到路径
2. **配置缺失**：init 无法启动
3. **库文件缺失**：动态链接程序无法运行
4. **设备节点缺失**：硬件访问失败

通过验证和补全，可以在开发阶段就发现问题，避免到板子上调试。

### 为什么不使用 Buildroot

Buildroot 是完整的 Rootfs 构建系统，但它：

1. 编译时间长（首次几小时）
2. 配置复杂（1000+ 选项）
3. 不适合学习和调试

IMX-Forge 的方案是：

1. 使用 BusyBox 构建最小系统
2. 使用脚本验证和补全
3. 按需添加第三方组件

这种方式更透明、更可控，适合学习和理解原理。

### 为什么自动生成配置文件

手动创建配置文件容易出错，而且不同项目需要调整。自动生成的优点：

1. 一致性：每次生成的配置相同
2. 可维护：修改脚本即可更新所有配置
3. 可定制：通过修改模板快速调整

### 为什么支持第三方安装脚本

不同的项目有不同的需求：

1. 某些项目需要 OpenSSL
2. 某些项目需要特定的库
3. 某些项目需要自定义应用

通过 third_party_install 机制，可以在不修改主脚本的情况下扩展功能。

## 相关文档

- [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) — 回主页:概述、参数、用法
- [varified_rootfs_ok.sh · 故障排除](./troubleshooting.md)
- [varified_rootfs_ok.sh · 扩展与最佳实践](./advanced.md)
