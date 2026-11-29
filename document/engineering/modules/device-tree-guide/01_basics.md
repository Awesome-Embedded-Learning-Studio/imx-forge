---
title: 设备树基础
---

# 设备树基础

什么是设备树、DTS/DTC/DTB 的关系、基本语法、编译工具。已经会的跳过。

### 第一部分：设备树基础回顾

#### 1.1 什么是设备树

设备树（Device Tree）是一种用于描述硬件配置的数据结构，它将硬件的详细信息和操作系统内核分离，使得同一个内核镜像可以运行在不同的硬件平台上。

在设备树出现之前，硬件配置信息是硬编码在内核源码中的。每开发一块新板子，就需要修改内核代码并重新编译。这种方式带来了诸多问题：

- 代码维护困难：同一款芯片的不同板型需要维护多份代码
- 移植效率低：硬件改动需要重新编译整个内核
- 社区协作差：厂商的硬件配置难以合并到主线内核

设备树通过独立的配置文件（DTS）来描述硬件，解决了这些问题：

- 硬件配置独立于内核代码
- 同一内核可运行在不同板子上
- 硬件改动只需修改设备树文件

#### 1.2 DTS/DTC/DTB关系

设备树涉及三种文件格式，它们之间有明确的转换关系：

```mermaid
flowchart LR
    DTSI["DTSI 包含文件<br/>.dtsi<br/>公共定义"]
    DTS["DTS 源文件<br/>.dts<br/>可读文本"]
    DTB["DTB 二进制<br/>.dtb<br/>机器可读"]
    DTSI -- "#include" --> DTS
    DTS -- "dtc 编译" --> DTB
    DTB -- "dtc 反编译" --> DTS
```

**DTS (Device Tree Source)**：设备树源文件，人类可读的文本格式，包含具体的硬件配置。文件名通常格式为`<芯片名>-<板型名>.dts`，如`imx6ull-aes.dts`。

**DTSI (Device Tree Source Include)**：设备树包含文件，类似于C语言的头文件，包含公共的硬件定义。如`imx6ull.dtsi`包含i.MX6ULL芯片的基础定义。

**DTB (Device Tree Blob)**：设备树二进制文件，由DTC编译器生成，是内核和U-Boot实际使用的格式。

**DTC (Device Tree Compiler)**：设备树编译器，用于DTS和DTB之间的转换。

#### 1.3 基本语法

##### 1.3.1 节点定义

设备树的基本结构是节点（node），节点可以包含属性（property）和子节点。

```dts
/ {
    node1 {
        property1 = "value";
        property2 = <0x12345678>;
        child-node {
            child-property = <1>;
        };
    };
};
```

- `/`：根节点，所有其他节点都是根节点的子孙
- `node1`：节点名称，可以是任意合法的标识符
- `property`：属性，包含属性名和属性值
- `child-node`：子节点

##### 1.3.2 节点引用

使用`&`符号引用已定义的节点，然后添加或覆盖属性：

```dts
// 包含文件中定义
&uart1 {
    status = "okay";
};

// 或者引用完整路径
&{/soc/aips-bus@02000000/spba-bus@02000000/uart@02020000} {
    status = "okay";
};
```

##### 1.3.3 常用属性

**compatible**：设备兼容性字符串，用于驱动匹配

```dts
compatible = "fsl,imx6ull-uart", "fsl,imx6q-uart";
```

驱动程序会按照从左到右的顺序尝试匹配，先查找最具体的，找不到再用更通用的。

**reg**：地址和大小信息

```dts
memory@80000000 {
    device_type = "memory";
    reg = <0x80000000 0x20000000>;  // 起始地址 大小
};
```

**status**：设备状态

```dts
status = "okay";      // 启用设备
status = "disabled";  // 禁用设备
```

**#address-cells 和 #size-cells**：地址和长度配置

```dts
/ {
    #address-cells = <1>;  // 子节点reg中地址占1个cell
    #size-cells = <1>;     // 子节点reg中大小占1个cell
};
```

##### 1.3.4 pinctrl子系统

引脚复用配置是设备树中最复杂的部分之一：

```dts
pinctrl_uart1: uart1grp {
    fsl,pins = <
        MX6UL_PAD_UART1_TX_DATA__UART1_DCE_TX 0x1b0b1
        MX6UL_PAD_UART1_RX_DATA__UART1_DCE_RX 0x1b0b1
    >;
};
```

每行配置包含两部分：
- 引脚复用宏（如`MX6UL_PAD_UART1_TX_DATA__UART1_DCE_TX`）
- 电气特性配置值（如`0x1b0b1`）

#### 1.4 设备树编译工具

##### 1.4.1 编译DTS到DTB

```bash
# 基本编译
dtc -I dts -O dtb -o output.dtb input.dts

# 包含依赖目录
dtc -I dts -O dtb -o output.dtb input.dts \
    -i arch/arm/boot/dts

# 添加版本信息
dtc -I dts -O dtb -o output.dtb input.dts \
    -i arch/arm/boot/dts \
    -d output.dtb.d
```

##### 1.4.2 反编译DTB到DTS

```bash
# 反编译DTB
dtc -I dtb -O dts -o output.dts input.dtb

# 查看DTB内容
dtc -I dtb -O dts /boot/imx6ull-14x14-evk.dtb | less
```

##### 1.4.3 语法检查

```bash
# 只检查语法，不生成输出
dtc -I dts -O dtb -o /dev/null input.dts

# 检查并显示详细错误信息
dtc -I dts -O dtb -o output.dtb input.dts -f
```

---

## 相关文档

- [设备树指南总览](./index.md)
- [设备树基础](./01_basics.md)
- [Alpha 板设备树](./02_alpha_board.md)
- [外设配置](./index.md#外设配置)
- [自定义板卡移植](./04_porting.md)
- [设备树调试](./05_debugging.md)
- [速查表](./06_cheatsheet.md)
