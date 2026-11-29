---
title: driver_helper · driver_helper 各子系统设计
---

# driver_helper 各子系统设计

设备树编译、错误处理与日志、扩展点、性能策略、监控调试。想改脚本的人看。

## 设备树编译系统设计

### 两阶段编译机制

#### 为什么需要两阶段编译？

**单阶段编译的问题**：
```bash
# 直接编译不支持C预处理器宏
dtc -I dts -O dtb input.dts output.dtb

# 无法处理以下情况：
#define GPIO_BASE 0x02000000
reg = <GPIO_BASE 0x4000>;
```

**两阶段编译的优势**：
1. ✅ 支持C预处理器宏定义
2. ✅ 完全兼容内核设备树编译方式
3. ✅ 支持复杂的include逻辑
4. ✅ 更好的错误信息

#### 编译流程

::: steps 设备树怎么从 .dts 变成 .dtb
- 输入 | input.dts
- 预处理 | gcc -E 展开 #include 和宏，出纯文本
- 编译 | dtc 把纯文本变成二进制
- 输出 | output.dtb | output
:::

### 实现细节

#### 1. 预处理阶段

```bash
build_device_tree() {
    # ... 前置处理

    # gcc预处理参数
    local gcc_args=(
        -E -nostdinc -P -x assembler-with-cpp
        -I "${kdir}/arch/arm/boot/dts"
        -I "${kdir}/arch/arm/boot/dts/nxp/imx"
        -I "${kdir}/include"
        -I "$board_dts_dir"
        -undef -D__DTS__
    )

    # 执行预处理
    gcc "${gcc_args[@]}" -o "$dtc_tmp" "$dts_file"
}
```

**参数说明**：
- `-E`：只进行预处理，不编译
- `-nostdinc`：不使用标准include路径
- `-P`：不生成行号信息
- `-x assembler-with-cpp`：使用汇编器模式
- `-I`：指定include路径
- `-undef`：不预定义任何宏
- `-D__DTS__`：定义__DTS__宏

#### 2. 编译阶段

```bash
# dtc编译参数
local include_args_array=()
for inc_dir in $dts_include_dirs; do
    include_args_array+=("-i" "$inc_dir")
done

# 执行编译
dtc -I dts -O dtb "${include_args_array[@]}" \
    -o "$dtb_file" "$dtc_tmp"
```

**参数说明**：
- `-I dts`：输入格式为DTS
- `-O dtb`：输出格式为DTB
- `-i`：指定include路径
- `-o`：指定输出文件

#### 3. Include路径策略

```bash
# Include路径优先级
1. 内核arch/arm/boot/dts
2. 内核arch/arm/boot/dts/nxp/imx (如果存在)
3. 内核include目录
4. 主板设备树目录 driver/device_tree/<board>/linux/
```

### 目录结构设计

#### 新旧位置兼容

::: dir-tree driver/device_tree/<board>/<driver>/
- `imx6ull-aes-<driver>.dts`
- `imx6ull-aes-<driver>.dts`
:::

---

## 错误处理和日志机制

### 日志系统设计

#### 日志级别

```bash
log_info()  # ✅ 信息 - 绿色
log_error() # ❌ 错误 - 红色
log_warn()  # ⚠️  警告 - 黄色
log_debug() # 🔍 调试 - 蓝色 (需要DEBUG=1)
```

#### 日志格式

```bash
# 标准格式
[LEVEL] message

# 示例
[INFO] 构建驱动: example-driver/alpha-board
[ERROR] 内核源码目录不存在
[WARN] 设备树文件不存在
[DEBUG] 检查内核编译状态
```

### 错误处理策略

#### 1. 非致命错误处理

```bash
# 不使用 set -e，手动处理错误
build_device_tree() {
    # ... 编译逻辑

    if [[ $dtc_status -ne 0 ]]; then
        log_warn "设备树编译失败（非致命）"
        return 1  # 返回错误但不退出
    fi
}
```

#### 2. 致命错误处理

```bash
check_kernel_built() {
    if [[ ! -f "${kobj}/.config" ]]; then
        log_error "========================================"
        log_error "❌ 内核未正确编译"
        log_error "========================================"
        log_error "缺少以下文件："
        for file in "${missing_files[@]}"; do
            log_error "  - $file"
        done
        log_error ""
        log_error "💡 解决方案："
        log_error "   cd $kdir"
        log_error "   make O=$kobj ARCH=$ARCH modules_prepare"
        log_error ""
        log_error "========================================"
        return 1  # 返回致命错误
    fi
}
```

#### 3. 用户友好的错误信息

```bash
# 不好的错误信息
echo "Error: kernel not built"

# 好的错误信息
log_error "========================================"
log_error "❌ 内核未正确编译"
log_error "========================================"
log_error "内核类型: $kernel_desc"
log_error "内核目录: $kdir"
log_error ""
log_error "缺少以下文件："
log_error "  - 内核配置文件: .config"
log_error "  - autoconf.h"
log_error "  - Module.symvers"
log_error ""
log_error "💡 解决方案："
log_error "   cd $kdir"
log_error "   make O=$kobj modules_prepare"
log_error "========================================"
```

### 退出码设计

```bash
# 退出码约定
0  # 成功
1  # 一般错误
2  # 参数错误
3  # 内核未配置
4  # 内核未编译
5  # 驱动编译失败
6  # 设备树编译失败
```

---

## 扩展性设计

### 插件化架构

#### 1. 内核类型扩展

```bash
# 添加新内核类型只需修改配置
KERNEL_CONFIGS[rt-linux]="linux-rt|out/rt/linux|imx_aes_rt_defconfig|实时内核"
```

#### 2. 板卡扩展

```bash
# 添加新板卡只需创建目录
mkdir -p driver/my-driver/new-board
cp driver/my-driver/alpha-board/* driver/my-driver/new-board/

# 构建时指定
./scripts/driver_helper/build_driver.sh my-driver new-board
```

#### 3. 部署方式扩展

```bash
# 在 deploy_driver.sh 中添加新函数
deploy_sftp() {
    local src="$1"
    local host="$2"
    local path="$3"

    # SFTP部署逻辑
}

# 在选择菜单中添加选项
select_target() {
    # ...
    echo "5) SFTP服务器"
    # ...
    case "$choice" in
        5) deploy_sftp "$src" "$host" "$path" ;;
    esac
}
```

### 模块化设计

#### 功能模块独立

每个脚本可以独立使用：

```bash
# 单独构建
./scripts/driver_helper/build_driver.sh driver

# 单独审查
./scripts/driver_helper/review_driver.sh driver

# 单独部署
./scripts/driver_helper/deploy_driver.sh artifacts_dir

# 单独查看设备树
./scripts/driver_helper/show_device_tree.sh device_tree.dtb
```

#### 库函数复用

```bash
# driver_buildlib.sh 中的函数可被多个脚本调用
source scripts/lib/driver_buildlib.sh

# 调用库函数
driver_build "driver" "board" "build" "kernel_type"
```

### 配置化设计

#### 通过配置控制行为

```bash
# 在 driver_helper.conf 中配置
AUTO_CLEAN_BUILD="yes"      # 构建前自动清理
PARALLEL_BUILD="yes"        # 并行构建
VERBOSE_OUTPUT="no"         # 详细输出
KEEP_BACKUP_NUM="5"         # 保留备份数量

# 脚本中读取配置
if [[ "${AUTO_CLEAN_BUILD}" == "yes" ]]; then
    clean_driver_artifacts "$output_dir"
fi
```

---

## 性能优化策略

### 构建性能优化

#### 1. 增量编译

```bash
# 只编译修改的文件
make -C kernel M=driver modules

# Make 自动检测修改
# 只重新编译变化的 .c 文件
```

#### 2. 并行编译

```bash
# 使用多核编译
export MAKEFLAGS="-j$(nproc)"

# 在脚本中应用
make -j$(nproc) ARCH=arm CROSS_COMPILE=arm- M=$PWD modules
```

#### 3. 缓存机制

```bash
# 缓存内核配置
[[ -f "${kobj}/.config" ]] && return 0

# 缓存编译状态
[[ -f "${kobj}/Module.symvers" ]] && return 0
```

### 存储优化

#### 1. 产物目录结构

::: dir-tree out/driver_artifacts/
- `driver1/`
  - `board1/`
  - `board2/`
- `driver2/`
  - `board1/`
  - `board2/`
:::

**优势**：
- 按驱动和板卡隔离
- 便于产物管理
- 支持并行构建

#### 2. 临时文件清理

```bash
# 使用临时文件
local dtc_tmp="/tmp/dtc-$(basename "$dts_file" .dts).tmp"

# 用完立即删除
dtc ... -o "$dtb_file" "$dtc_tmp"
rm -f "$dtc_tmp"
```

### 部署性能优化

#### 1. 增量部署

```bash
# 只拷贝修改的文件
for file in "$src"/*.{ko,dtb}; do
    if [[ "$file" -nt "$dst/$(basename "$file")" ]]; then
        cp "$file" "$dst/"
    fi
done
```

#### 2. 压缩传输

```bash
# 远程部署时使用压缩
tar czf - artifacts | ssh user@host "tar xzf - -C /path"
```

---

## 监控和调试

### 调试模式

#### 启用详细输出

```bash
# 启用调试输出
DEBUG=1 ./scripts/driver_helper/build_driver.sh driver

# 在脚本中
log_debug() {
    [[ "${DEBUG:-0}" == "1" ]] && echo -e "${BLUE}[DEBUG]${NC} $1"
}
```

#### 日志记录

```bash
# 记录构建日志
LOG_FILE="build.log"
exec > >(tee -a "$LOG_FILE")
exec 2>&1

# 所有输出都会记录到文件
```

### 性能分析

#### 计时统计

```bash
# 记录开始时间
start_time=$(date +%s)

# 执行构建
build_driver_module "$driver_dir" "$output_dir" "$kernel_type"

# 计算耗时
end_time=$(date +%s)
duration=$((end_time - start_time))
log_info "构建耗时: ${duration}秒"
```

---

## 相关文档

- [架构总览](./index.md)
- [排错手册](../troubleshooting.md)
- [工作流](../workflow.md)
