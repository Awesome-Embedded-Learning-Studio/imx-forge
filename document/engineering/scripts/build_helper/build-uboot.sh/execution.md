---
title: build-uboot.sh · 执行流程与设计
---

# build-uboot.sh · 执行流程与设计

> 这是从 [build-uboot.sh](../build-uboot.sh.md) 拆出来的子页。脚本内部每个函数做什么、为什么这么设计。想改脚本的人看这页，只用脚本的不用。

## 执行流程

### 总体架构

::: steps build-uboot.sh 从进到出
- 初始化 | 定位脚本和项目根，加载日志库
- 预检查 | 主机依赖、工具链、设备树、defconfig 四道关
- Logo 准备 | logo_helper.sh 把 PNG 转成 BMP 塞进源码树
- 构建 | distclean → defconfig → make -j
- 验证 | 四个产物逐个查，架构、大小、格式
:::
### 函数详解

#### check_host_dependencies()

**作用**：检查主机系统是否安装了所有必需的构建工具。

**实现方式**：

通过导入 `scripts/init/env-init.sh`，调用 `check_uboot_dependencies()` 函数实现依赖检查：

```bash
source "${SCRIPT_DIR}/../init/env-init.sh"
check_uboot_dependencies || exit 1
```

**U-Boot 特有依赖**：

与 Linux 内核构建脚本相比，U-Boot 构建需要额外的工具：

| 工具/库 | 用途 | U-Boot 特有 |
|---------|------|-------------|
| `swig` | C/C++ 到其他语言的接口生成器 | 是 |
| `python3-pyelftools` | ELF 文件解析库 | 是 |
| `libssl-dev` | 加密库（FIT Image 签名） | 是 |
| `libgnutls28-dev` | 加密库 | 是 |
| `imagemagick` | Logo 图片转换 | 是 |

**检查项目**：

```bash
# 基础工具
gcc, make, bc, bison, flex, dtc, python3

# U-Boot 特有工具
swig, imagemagick

# Python 模块检查
python3-pyelftools (通过 python3 -c "import elftools" 检查)

# 库文件
libssl-dev, libgnutls28-dev, libncurses-dev
```

**输出示例**：

```
[INFO] 检查 U-Boot 依赖包...
[INFO]   ✓ build-essential
[INFO]   ✓ bc
[INFO]   ✓ bison
[INFO]   ✓ flex
[INFO]   ✓ device-tree-compiler
[INFO]   ✓ python3
[INFO]   ✓ swig
[INFO]   ✓ libssl-dev
[INFO]   ✓ libgnutls28-dev
[INFO]   ✓ libncurses-dev
[INFO]   ✓ python3-pyelftools
[INFO]   ✓ imagemagick
[INFO] All U-Boot dependencies found
```

**详细的依赖检查逻辑**：

请参考以下文档：
- env-init.sh 源码
- 环境初始化指南

#### check_toolchain()

**作用**：验证交叉编译工具链是否正确安装。

**检查流程**：

1. 检查 `${CROSS_COMPILE}gcc` 是否存在
2. 显示工具链版本信息
3. 检查 `objcopy`、`objdump`、`strip` 等配套工具

**输出示例**：

```
[INFO] Checking toolchain...
[INFO] Toolchain found: arm-none-linux-gnueabihf-gcc (Ubuntu 11.4.0-1ubuntu1~22.04) 11.4.0
[INFO] All required toolchain components found
```

#### check_device_tree()

**作用**：验证目标设备树源文件是否存在。

**检查路径**：

```
${UBOOT_SRC_DIR}/arch/arm/dts/${DEFAULT_DEVICE_TREE}.dts
```

对于默认配置，完整路径是：

```
third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dts
```

**同时检查基础设备树**：

脚本还会检查基础设备树 `.dtsi` 文件 `${DEFAULT_DEVICE_TREE}.dtsi`(即 `imx6ull-aes.dtsi`)是否存在,因为板级 dts 通常 `.include` 它。

**输出示例**：

```
[INFO] Checking device tree...
[INFO] Device tree found: third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dts
[INFO] Base device tree found: third_party/uboot-mainline/arch/arm/dts/imx6ull-aes.dtsi
```

#### check_defconfig()

**作用**：验证指定的 defconfig 文件是否存在。

**检查路径**：

```
${UBOOT_SRC_DIR}/configs/${DEFCONFIG}
```

对于默认配置，完整路径是：

```
third_party/uboot-mainline/configs/mx6ull_aes_emmc_defconfig
```

#### do_distclean()

**作用**：清理旧的编译产物，确保干净的构建环境。

**实现方式**：

```bash
rm -rf "${OUTPUT_DIR}"
mkdir -p "${OUTPUT_DIR}"
```

与 Linux 内核脚本相同，直接删除输出目录而不是运行 `make distclean`。

#### do_configure()

**作用**：使用 defconfig 配置 U-Boot。

**执行的命令**：

```bash
make -C ${UBOOT_SRC_DIR} \
    ARCH=${ARCH} \
    CROSS_COMPILE=${CROSS_COMPILE} \
    O=${OUTPUT_DIR} \
    ${DEFCONFIG}
```

**输出结果**：

在 `${OUTPUT_DIR}` 目录生成 `.config` 文件。

#### do_build()

**作用**：编译 U-Boot。

**基础命令**：

```bash
make -C ${UBOOT_SRC_DIR} \
    ARCH=${ARCH} \
    CROSS_COMPILE=${CROSS_COMPILE} \
    O=${OUTPUT_DIR} \
    -j${NPROC}
```

**buildmeter 进度条接入**(U-Boot 也是 kbuild,与 Linux 内核同形 `  CC`/`  LD`/`  AR` 输出):

脚本开头顶着 `set -eo pipefail`,`source` 进 `scripts/lib/progress.sh`,构建时把 make 输出 pipe 给 buildmeter:

```bash
if forge_progress_enabled; then
    # dry-run 预扫描出 % 分母(binman 在尾部会吐 'Error 103'/'images are invalid',
    # 那是已知噪音非真错,--ignore-errors 过滤免误报)
    local total=$(${cmd} -n -k 2>/dev/null \
        | python3 "$FORGE_PROGRESS_PY" uboot --count-only || true)
    if [[ -n "${total}" ]]; then
        ${cmd} 2>&1 | python3 "$FORGE_PROGRESS_PY" uboot --total "${total}" \
            --tail "$FORGE_PROGRESS_TAIL" --ignore-errors 'Error 103|images are invalid'
    else
        ${cmd} 2>&1 | python3 "$FORGE_PROGRESS_PY" uboot \
            --tail "$FORGE_PROGRESS_TAIL" --ignore-errors 'Error 103|images are invalid'
    fi
else
    ${cmd}   # buildmeter 缺失/被禁 → 回退裸 make
fi
```

要点:

- `--count-only` 预扫描只数单元数不渲染,dry-run 非零退出由 `2>/dev/null` + `|| true` 兜
- `--total` 有则显百分比,无则 indeterminate(count + rate + ETA)
- `--ignore-errors 'Error 103|images are invalid'`:binman 打包阶段的已知噪音,过滤掉不触发错误转储(构建实际是成功的)
- `pipefail`:make 失败不被 buildmeter 的 exit-0 吞掉,`set -e` 才抓得到
- 详见 [progress.sh](../../lib/progress.sh.md)

**编译过程**：

1. 编译 U-Boot 源文件 → 生成 `.o` 目标文件
2. 链接生成 `u-boot` ELF 文件
3. 用 objcopy 转换格式生成 `u-boot.bin`
4. 编译设备树生成 `u-boot.dtb`
5. 使用 mkimage 打包生成 `u-boot-dtb.imx`

#### verify_build_artifacts()

**作用**：验证编译产物是否正确。

**验证项目**：

| 产物 | 验证方法 | 期望结果 |
|------|----------|----------|
| `u-boot` | `readelf -h \| grep Machine` | `ARM` |
| `u-boot` | `readelf -h \| grep Entry point` | `0x87800000` |
| `u-boot.bin` | 文件存在性 + 大小检查 | 存在 |
| `u-boot.dtb` | `dtc -I dtb -O dts` + 内容检查 | 包含 `fsl,imx6ull` |
| `u-boot-dtb.imx` | `mkimage -l` 格式检查 | i.MX Image |

**输出示例**：

```
[INFO] Verifying build artifacts in out/uboot...
[INFO]   ✓ u-boot: ARM
[INFO]     Entry: 0x87800000
[INFO]   ✓ u-boot.bin: 613888 bytes
[INFO]   ✓ u-boot.dtb: i.MX6ULL device tree detected
[INFO]   ✓ u-boot-dtb.imx: Image Type: ARM Linux Firmware Image (uncompressed)
[INFO] All build artifacts verified successfully
```

### U-Boot 产物说明

#### u-boot

ELF 格式的可执行文件，带调试信息，大约 6MB。主要用于调试，不能直接烧录。

#### u-boot.bin

纯二进制格式，去掉了 ELF 头和调试信息，大约 600KB。可以直接烧录到板子上。

#### u-boot-nodtb.bin

不带设备树的二进制文件。U-Boot 支持运行时加载设备树。

#### u-boot.dtb

设备树 blob，编译后的二进制格式设备树，大约 30KB。

#### u-boot-dtb.bin

`u-boot-nodtb.bin` 和 `u-boot.dtb` 的简单拼接。

#### u-boot-dtb.imx

**NXP i.MX 专用格式**，在 `u-boot-dtb.bin` 的基础上加了 IVT（Image Vector Table）头。

NXP i.MX 系列芯片的 Boot ROM 有特殊要求，它要求镜像开头有一个 IVT 头，里面包含：

- 镜像的入口地址
- DCD（Device Configuration Data）
- Boot 参数

没有这个头，Boot ROM 不识别镜像，启动会失败。

`tools/mkimage` 工具用于生成这种格式。

## 设计决策说明

### 为什么需要设备树验证

U-Boot 的设备树配置非常关键。如果设备树选错了，可能导致：

1. 无法启动
2. 外设无法识别
3. 内存配置错误

脚本在编译前检查设备树文件是否存在，可以避免编译后发现选错了。

### 为什么特别验证 u-boot-dtb.imx

NXP i.MX 系列芯片的 Boot ROM 要求特定的镜像格式。普通的 u-boot.bin 无法直接启动，必须经过 mkimage 处理添加 IVT 头。

脚本特别验证这个文件，确保最终产物可以直接烧录到板子上。

### Logo 准备的时机

Logo 准备在 distclean 之后、configure 之前进行。这样做的理由：

1. Logo 文件需要被编译进 U-Boot
2. distclean 会删除旧的产物
3. 在 configure 之前准备好，确保编译时能找到

### 与 Linux 内核构建脚本的区别

| 特性 | build-linux.sh | build-uboot.sh |
|------|----------------|----------------|
| 设备树验证 | 无 | 有 |
| Logo 准备 | 无 | 有 |
| 验证产物数量 | 3 个 | 4+ 个 |
| 特殊格式验证 | 无 | u-boot-dtb.imx |
| 快速构建模式 | 支持 | 不支持 |

## 相关文档

- [build-uboot.sh](../build-uboot.sh.md) — 回主页:概述、参数、用法
- [build-uboot.sh · 故障排除](./troubleshooting.md)
- [build-uboot.sh · 扩展与最佳实践](./advanced.md)
