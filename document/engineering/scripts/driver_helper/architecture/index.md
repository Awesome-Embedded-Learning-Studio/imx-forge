---
title: driver_helper · driver_helper 架构
---

# driver_helper 架构

驱动工具链（`build_driver.sh`、`deploy_driver.sh`、`review_driver.sh` 等）怎么分层、每个脚本管什么、配置怎么加载。

## 架构设计原则

### 核心设计理念

IMX-Forge驱动开发基建系统遵循以下设计原则：

#### 1. 单一职责原则 (SRP)

每个脚本和函数只负责一个明确的功能：

- `build_driver.sh` - 构建流程控制
- `driver_buildlib.sh` - 核心构建逻辑
- `deploy_driver.sh` - 部署流程管理
- `review_driver.sh` - 产物验证审查

#### 2. 开闭原则 (OCP)

系统对扩展开放，对修改关闭：

- **扩展**：通过配置文件添加新内核类型、新板卡支持
- **封闭**：核心构建逻辑不需要修改

```bash
# 添加新内核类型只需修改配置
KERNEL_CONFIGS[newkernel]="name|output|defconfig|description"
```

#### 3. 依赖倒置原则 (DIP)

高层模块不依赖低层模块，都依赖于抽象：

- 高层脚本（`build_driver.sh`）依赖抽象接口（`driver_buildlib.sh`）
- 具体实现（内核编译、设备树编译）在底层库中

#### 4. 接口隔离原则 (ISP)

客户端不应依赖它不需要的接口：

- 每个脚本提供独立的命令行接口
- 用户可以单独使用任何一个脚本

### 架构目标

| 目标 | 实现方式 | 收益 |
|-----|---------|-----|
| **可维护性** | 清晰的模块划分、统一的代码风格 | 易于理解和修改 |
| **可扩展性** | 配置化设计、插件化架构 | 支持新内核、新板卡 |
| **可测试性** | 独立的功能模块、清晰的输入输出 | 易于单元测试 |
| **用户友好** | 统一的接口、丰富的提示信息 | 降低学习成本 |

---

## 整体架构

### 系统分层架构

```mermaid
flowchart TD
    subgraph CLI["用户接口层 (CLI)"]
        B["build_driver.sh"]
        D["deploy_driver.sh"]
        R["review_driver.sh"]
    end
    subgraph LIB["业务逻辑层 scripts/lib/driver_buildlib.sh"]
        L["driver_build()<br/>build_driver_module()<br/>build_device_tree()<br/>ensure_kernel_configured()<br/>check_kernel_built()<br/>generate_build_info()"]
    end
    subgraph CFG["配置层 driver_helper.conf"]
        C["DEFAULT_BOARD · DEFAULT_KERNEL_TYPE<br/>TFTP_DIR · NFS_DIR<br/>REMOTE_HOST · REMOTE_PATH"]
    end
    subgraph TOOL["系统工具层"]
        T["make · gcc · dtc · modinfo"]
    end
    subgraph RES["底层资源层"]
        K["内核源码<br/>third_party/linux_mainline"]
        S["驱动源码<br/>driver/*/"]
        F["设备树文件<br/>driver/device_tree/"]
    end
    B & D & R --> L
    L --> C
    L --> T
    T --> RES
```

### 数据流架构

::: steps 一次 driver_build() 的数据流
- 用户输入 | 驱动名、板卡名、内核类型
- 加载配置 | 读 driver_helper.conf
- 检查内核 | 配置过没、编过没
- 编译驱动 | build_driver_module() 出 .ko
- 编译设备树 | build_device_tree() 出 .dtb
- 生成信息 | generate_build_info() 写构建记录
- 输出 | .ko、.dtb、build_info.txt | output
:::

---

## 脚本分工和职责

### 顶层脚本 (CLI Layer)

#### 1. build_driver.sh - 构建流程控制器

**职责**：
- 解析命令行参数
- 提供用户交互界面
- 调用底层构建库
- 显示构建进度和结果

**关键函数**：
```bash
# 主要功能
list_drivers()           # 列出可用驱动
build_specific_driver()  # 构建单个驱动
build_all_drivers()      # 批量构建
clean_specific_driver()  # 清理产物

# 参数解析
--list                   # 列出驱动
--all                    # 构建所有
--board=NAME            # 指定板卡
```

**设计特点**：
- ✅ 不包含实际构建逻辑
- ✅ 只负责参数处理和流程控制
- ✅ 所有构建工作委托给`driver_buildlib.sh`

#### 2. deploy_driver.sh - 部署管理器

**职责**：
- 支持4种部署模式（TFTP/NFS/Local/Remote）
- 提供交互式和命令行两种接口
- 处理文件传输和目录创建
- 提供部署反馈和错误处理

**部署模式**：
```bash
deploy_tftp()    # TFTP部署 - 只拷贝设备树
deploy_nfs()     # NFS部署 - 拷贝ko和dtb
deploy_local()   # 本地部署 - 拷贝所有文件
deploy_remote()  # 远程部署 - 通过scp传输
```

**设计特点**：
- ✅ 统一的部署接口
- ✅ 自动备份现有文件（TFTP模式）
- ✅ 详细的部署日志

#### 3. review_driver.sh - 产物审查器

**职责**：
- 验证驱动模块完整性
- 检查设备树格式
- 分析符号表和依赖关系
- 生成审查报告

**审查项目**：
```bash
review_driver_module()    # 驱动模块审查
  ├── 文件信息验证
  ├── modinfo信息提取
  ├── ELF头检查
  ├── 代码段分析
  ├── 符号表验证
  └── 依赖关系检查

review_device_tree()      # 设备树审查
  ├── 格式验证
  ├── 魔数检查
  ├── 节点统计
  └── compatible检查
```

**设计特点**：
- ✅ 多维度验证
- ✅ 彩色输出增强可读性
- ✅ 详细的错误信息

#### 4. show_device_tree.sh - 设备树可视化

**职责**：
- 美化显示设备树结构
- 支持节点搜索
- 显示完整DTS内容
- 提供设备树预览

**核心功能**：
```bash
print_device_tree()       # 树形显示
print_device_tree_detailed()  # 详细统计
search_node()             # 节点搜索
```

**设计特点**：
- ✅ 树形结构可视化
- ✅ 高亮显示重要属性
- ✅ 支持多种显示模式

### 核心库 (Library Layer)

#### driver_buildlib.sh - 构建逻辑核心

**职责**：
- 实现所有核心构建逻辑
- 管理内核配置和编译状态
- 处理设备树两阶段编译
- 生成构建信息

**架构设计**：
```bash
# 配置管理
CONFIG_FILE → driver_helper.conf
KERNEL_CONFIGS → 内核类型映射

# 内核管理
ensure_kernel_configured()  # 自动配置内核
check_kernel_built()        # 检查编译状态

# 构建流程
build_driver_module()       # 驱动模块编译
build_device_tree()         # 设备树编译
generate_build_info()       # 生成构建信息

# 清理流程
clean_driver_artifacts()    # 清理构建产物

# 主入口
driver_build()              # 统一构建接口
```

**关键设计决策**：

1. **配置驱动设计**
```bash
# 内核类型配置（单轨：只有主线内核一条）
declare -A KERNEL_CONFIGS
KERNEL_CONFIGS[mainline]="linux_mainline|out/linux|imx_aes_mainline_defconfig|主线内核"
```

2. **错误处理策略**
```bash
# 不使用 set -e，手动处理错误
check_kernel_built() {
    # ... 检查逻辑
    if [[ ${#missing_files[@]} -gt 0 ]]; then
        log_error "详细错误信息"
        return 1
    fi
    return 0
}
```

3. **目录查找策略**
```bash
# 设备树查找优先级
# 1. driver/device_tree/<board>/<driver>/  (新位置，优先)
# 2. driver/<driver>/<board>/              (旧位置，兼容)
```

---

## 配置系统设计

### 配置文件结构

#### driver_helper.conf

```bash
# 默认板卡名称
DEFAULT_BOARD="alpha-board"

# 默认内核类型
DEFAULT_KERNEL_TYPE="mainline"

# TFTP 部署目录
TFTP_DIR="${HOME}/tftp"

# NFS 目录（相对于项目根目录）
NFS_DIR="rootfs/nfs"

# 远程部署配置
REMOTE_HOST=""
REMOTE_PATH="/lib/modules"
```

### 配置加载流程

::: dir-tree 启动脚本
- `┬──────┘`
- `┬──────┘`
- `┬──────┘`
- `┘`
:::

### 配置优先级

```
命令行参数 > 环境变量 > 配置文件 > 硬编码默认值

示例：DEFAULT_BOARD
1. --board=beta-board      (最高优先级)
2. export DEFAULT_BOARD=beta-board
3. driver_helper.conf: DEFAULT_BOARD="alpha-board"
4. 脚本中的默认值           (最低优先级)
```

### 配置扩展性

#### 添加新配置项

```bash
# 1. 在 driver_helper.conf 中添加
MY_NEW_CONFIG="value"

# 2. 在脚本中使用
MY_NEW_CONFIG="${MY_NEW_CONFIG:-default_value}"
```

#### 添加新内核类型

```bash
# 在 driver_buildlib.sh 中添加
KERNEL_CONFIGS[newkernel]="kernel_name|output_dir|defconfig|description"
```

注意：`--kernel` 参数已随单轨化退役，当前调用 `build_driver.sh` 不需要（也不能）选内核轨，始终走 `mainline` 这一条配置。

---

## 相关文档

- [各子系统设计](./subsystems.md) — 设备树编译、错误处理、扩展性、性能

- [各子系统设计](./subsystems.md)
- [排错手册](../troubleshooting.md)
- [工作流](../workflow.md)
