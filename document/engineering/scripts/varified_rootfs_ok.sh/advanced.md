---
title: varified_rootfs_ok.sh · 扩展与最佳实践
---

# varified_rootfs_ok.sh · 扩展与最佳实践

> 这是从 [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加自定义配置文件

在脚本中添加新的配置生成函数：

```bash
create_network_config() {
    local rootfs="$1"
    local interfaces_file="${rootfs}/etc/network/interfaces"

    log_info "Creating network configuration..."

    cat > "$interfaces_file" << 'EOF'
auto lo
iface lo inet loopback

auto eth0
iface eth0 inet dhcp
EOF

    log_info "  Created: $interfaces_file"
}

# 在 main() 函数中调用
main() {
    # ...
    create_fstab "$ROOTFS_DIR"
    create_rcs "$ROOTFS_DIR"
    create_inittab "$ROOTFS_DIR"
    create_network_config "$ROOTFS_DIR"  # 新增
    # ...
}
```

### 创建第三方安装脚本

在 `scripts/third_party_install/` 目录创建新脚本：

```bash
#!/bin/bash
#
# install_mylib.sh - Install custom library
#

set -e

GREEN='\033[0;32m'
NC='\033[0m'
log_info() { echo -e "${GREEN}[install_mylib]${NC} $1"; }

# 使用主脚本传递的环境变量
: "${ROOTFS_DIR:=../rootfs/nfs}"
: "${PROJECT_ROOT:=..}"

log_info "Installing mylib to: ${ROOTFS_DIR}"

# 创建目录
mkdir -p "${ROOTFS_DIR}/usr/lib"

# 复制库文件
cp "${PROJECT_ROOT}/build/libmylib.so" "${ROOTFS_DIR}/usr/lib/"

log_info "Installation complete"
```

### 修改 fstab 模板

编辑 `create_fstab()` 函数：

```bash
create_fstab() {
    local rootfs="$1"
    local fstab_file="${rootfs}/etc/fstab"

    cat > "$fstab_file" << 'EOF'
#<file system>  <mount point>   <type>  <options>   <dump>  <pass>
proc            /proc           proc    defaults    0       0
tmpfs           /tmp            tmpfs   defaults    0       0
sysfs           /sys            sysfs   defaults    0       0
devpts          /dev/pts        devpts  mode=0620  0       0
# 添加 NFS 挂载（示例）
192.168.1.100:/share /mnt/nfs nfs defaults  0       0
EOF

    log_info "  Created: $fstab_file"
}
```

### 添加验证项目

编辑 `verify_rootfs()` 函数：

```bash
verify_rootfs() {
    local rootfs="$1"

    log_info "Verifying rootfs completion..."

    local all_ok=1

    # 原有验证...

    # 新增：检查自定义配置
    local custom_configs=("etc/network/interfaces" "etc/hosts")
    for file in "${custom_configs[@]}"; do
        if [[ -f "${rootfs}/${file}" ]]; then
            log_debug "  ${file} exists"
        else
            log_warn "  ${file} missing (optional)"
        fi
    done

    # ...
}
```

## 相关文档

- [varified_rootfs_ok.sh](../varified_rootfs_ok.sh.md) — 回主页:概述、参数、用法
- [varified_rootfs_ok.sh · 执行流程与设计](./execution.md)
- [varified_rootfs_ok.sh · 故障排除](./troubleshooting.md)
