---
title: copy_to_tftp.sh · 扩展与最佳实践
---

# copy_to_tftp.sh · 扩展与最佳实践

> 这是从 [copy_to_tftp.sh](../copy_to_tftp.sh.md) 拆出来的子页。怎么扩展脚本、使用上的建议。

## 扩展和定制

### 添加环境变量支持

**修改脚本**：

```bash
# 在参数解析前添加
KERNEL="${KERNEL:-${DEFAULT_KERNEL}}"
DTS="${DTS:-${DEFAULT_DTS}}"
TFTP_PATH="${TFTP_PATH:-${DEFAULT_TFTP_PATH}}"
```

**使用方式**：

```bash
export KERNEL_PATH="/custom/path/zImage"
./scripts/server_helper/copy_to_tftp.sh
```

### 添加更多文件类型

**修改脚本添加 U-Boot 支持**：

```bash
# 在默认值中添加
DEFAULT_UBOOT="out/uboot/u-boot.imx"

# 在参数解析中添加
--uboot=*)
    UBOOT="${1#*=}"
    ;;

# 在主执行中添加
if [[ -n "${UBOOT}" ]]; then
    UBOOT_DST="${TFTP_PATH}/$(basename "${UBOOT}")"
    check_and_copy "${UBOOT}" "${UBOOT_DST}" "U-Boot" || exit 1
fi
```

### 添加文件完整性验证

**添加 md5 校验**：

```bash
check_and_copy() {
    local src="$1"
    local dst="$2"
    local desc="$3"

    if [[ ! -f "${src}" ]]; then
        echo "Error: ${desc} not found at '${src}'"
        return 1
    fi

    mkdir -p "$(dirname "${dst}")"

    # 计算源文件 MD5
    local src_md5=$(md5sum "${src}" | cut -d' ' -f1)

    ${COPY_CMD} "${src}" "${dst}"
    if [[ $? -eq 0 ]]; then
        # 验证目标文件 MD5
        local dst_md5=$(md5sum "${dst}" | cut -d' ' -f1)

        if [[ "${src_md5}" == "${dst_md5}" ]]; then
            echo "Success: Copied ${desc} to '${dst}' (verified)"
            return 0
        else
            echo "Error: ${desc} copy verification failed"
            return 1
        fi
    else
        echo "Error: Failed to copy ${desc}"
        return 1
    fi
}
```

### 添加自动编译集成

**创建包装脚本**：

```bash
#!/bin/bash
# build_and_deploy.sh

set -e

echo "Building kernel..."
./scripts/build_helper/build-linux.sh

echo "Deploying to TFTP..."
./scripts/server_helper/copy_to_tftp.sh

echo "Done! Ready to boot from network."
```

**使用**：

```bash
chmod +x build_and_deploy.sh
./build_and_deploy.sh
```

### 添加日志功能

**记录复制历史**：

```bash
# 在脚本开头添加
LOG_FILE="${PROJECT_ROOT}/logs/tftp_deploy.log"
mkdir -p "$(dirname "${LOG_FILE}")"

log_message() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S')] $1" >> "${LOG_FILE}"
}

# 在复制成功后记录
log_message "Copied ${KERNEL} to ${KERNEL_DST}"
log_message "Copied ${DTS} to ${DTB_DST}"
```

## 最佳实践

### 开发工作流

**推荐的开发流程**：

1. 修改代码
2. 编译内核
3. 复制到 TFTP
4. 网络启动测试
5. 重复

**一键化**：

```bash
# 创建别名
alias rebuild='./scripts/build_helper/build-linux.sh && ./scripts/server_helper/copy_to_tftp.sh'

# 使用
rebuild
```

### 版本管理

**建议**：

- 不要将 `~/tftp` 目录加入 git
- TFTP 目录是运行时目录，不是源代码
- 在 `.gitignore` 中添加：

```
/tftp
*.tftpproject
```

### 安全考虑

**生产环境注意事项**：

1. TFTP 无认证，不应暴露在公网
2. 限制 TFTP 服务只监听内网接口
3. 使用防火墙限制访问来源
4. 定期清理 TFTP 目录中的敏感文件

### 性能优化

**频繁开发时**：

1. 使用 rsync 的增量传输
2. 考虑使用 NFS 挂载整个 rootfs
3. 对于大型项目，使用增量编译

**网络优化**：

1. 使用千兆网络
2. 开发板和主机直接连接（避免交换机延迟）
3. 调整 MTU 大小

## 相关文档

- [copy_to_tftp.sh](../copy_to_tftp.sh.md) — 回主页:概述、参数、用法
- [copy_to_tftp.sh · 执行流程与设计](./execution.md)
- [copy_to_tftp.sh · 故障排除](./troubleshooting.md)
