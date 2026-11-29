---
title: varified_rootfs_ok.sh · 故障排除
---

# varified_rootfs_ok.sh · 故障排除

> 这是从 [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 故障排除

### 常见错误

#### 错误 1：Rootfs directory cannot be '/'

```
[ERROR] Rootfs directory cannot be '/'
```

**原因**：错误地将 rootfs 目录指定为系统根目录。

**解决方法**：

检查命令参数：

```bash
# 错误示例
./scripts/varified_rootfs_ok.sh --rootfs-dir=/

# 正确示例
./scripts/varified_rootfs_ok.sh --rootfs-dir=rootfs/nfs
```

#### 错误 2：Missing required directories

```
[ERROR] Missing required directories: bin sbin usr
```

**原因**：BusyBox 未正确安装到 Rootfs。

**解决方法**：

1. 确认 BusyBox 已编译：

```bash
ls -l out/busybox/busybox
```

2. 重新安装 BusyBox：

```bash
./scripts/build_helper/build-busybox.sh --install-only
```

3. 或者手动检查目录：

```bash
ls -la rootfs/nfs/
```

#### 错误 3：Cannot access directory

```
[ERROR] Cannot access directory: /path/to/rootfs
```

**原因**：指定的目录不存在或没有访问权限。

**解决方法**：

1. 创建目录：

```bash
mkdir -p /path/to/rootfs
```

2. 检查权限：

```bash
ls -ld /path/to/rootfs
```

#### 错误 4：配置文件已存在

脚本会覆盖现有的配置文件。如果需要保留自定义配置，可以：

1. 备份现有配置：

```bash
cp rootfs/nfs/etc/inittab rootfs/nfs/etc/inittab.bak
```

2. 执行脚本后恢复备份：

```bash
cp rootfs/nfs/etc/inittab.bak rootfs/nfs/etc/inittab
```

3. 或者修改脚本，添加检查逻辑：

```bash
create_inittab() {
    local rootfs="$1"
    local inittab_file="${rootfs}/etc/inittab"

    if [[ -f "$inittab_file" ]]; then
        log_info "Preserving existing inittab"
        return 0
    fi

    # ... 原有创建逻辑
}
```

#### 错误 5：第三方安装脚本失败

```
[WARN]     install_libc.sh failed (continuing anyway)
```

**原因**：第三方脚本执行失败，但不影响主流程。

**解决方法**：

1. 手动运行脚本查看详细错误：

```bash
cd scripts/third_party_install
ROOTFS_DIR=../../rootfs/nfs PROJECT_ROOT=../../ ./install_libc.sh
```

2. 检查脚本依赖是否满足：

```bash
# 检查工具链
which arm-none-linux-gnueabihf-gcc

# 检查库目录
ls /usr/arm-none-linux-gnueabihf/lib
```

#### 错误 6：验证失败

```
[ERROR]   bin/ missing
[ERROR] Rootfs verification failed
```

**原因**：验证阶段发现目录或文件缺失。

**解决方法**：

1. 检查目录是否被意外删除：

```bash
ls -la rootfs/nfs/
```

2. 重新执行脚本创建缺失部分：

```bash
./scripts/varified_rootfs_ok.sh
```

3. 如果问题持续，检查磁盘空间：

```bash
df -h
```

### 调试技巧

#### 启用调试输出

```bash
DEBUG=1 ./scripts/varified_rootfs_ok.sh
```

#### 手动验证 Rootfs

```bash
# 检查目录结构
find rootfs/nfs/ -type d | sort

# 检查配置文件
cat rootfs/nfs/etc/fstab
cat rootfs/nfs/etc/inittab

# 检查脚本权限
ls -l rootfs/nfs/etc/init.d/rcS

# 检查设备文件
ls -l rootfs/nfs/dev/
```

#### 在板子上测试

将 Rootfs 通过 NFS 挂载后，检查：

```bash
# 在板子上执行
ls /
cat /etc/inittab
cat /proc/mounts
```

## 相关文档

- [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) — 回主页:概述、参数、用法
- [varified_rootfs_ok.sh · 执行流程与设计](./execution.md)
- [varified_rootfs_ok.sh · 扩展与最佳实践](./advanced.md)
