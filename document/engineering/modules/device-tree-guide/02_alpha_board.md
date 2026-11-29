---
title: Alpha 板设备树详解
---

# Alpha 板设备树详解

`imx6ull-aes.dts` 和 `imx6ull-aes.dtsi` 怎么组织、pinctrl、时钟、电源域怎么配。

### 第二部分：Alpha板设备树详解

#### 2.1 主设备树文件

Alpha板的主设备树文件位于：
- U-Boot：`driver/device_tree/alpha-board/uboot/imx6ull-aes.dts`
- Linux：`driver/device_tree/alpha-board/linux/imx6ull-aes.dts`

文件结构如下：

```dts
// SPDX-License-Identifier: (GPL-2.0 OR MIT)
//
// Copyright (C) 2016 Freescale Semiconductor, Inc.

/dts-v1/;

#include "imx6ull.dtsi"
#include "imx6ull-aes.dtsi"
#include "imx6ull-14x14-evk-u-boot.dtsi"

/ {
    model = "Awesome Embedded Studio IMX6ULL (i.mx NXP)";
    compatible = "fsl,imx6ull-14x14-evk", "fsl,imx6ull";
};

&clks {
    assigned-clocks = <&clks IMX6UL_CLK_PLL3_PFD2>,
                      <&clks IMX6UL_CLK_PLL4_AUDIO_DIV>;
    assigned-clock-rates = <320000000>, <786432000>;
};

&csi {
    status = "okay";
};

&ov5640 {
    status = "okay";
};

/delete-node/ &sim2;

&usdhc2 {
    pinctrl-names = "default", "state_100mhz", "state_200mhz";
    pinctrl-0 = <&pinctrl_usdhc2_8bit>;
    pinctrl-1 = <&pinctrl_usdhc2_8bit_100mhz>;
    pinctrl-2 = <&pinctrl_usdhc2_8bit_200mhz>;
    bus-width = <8>;
    non-removable;
    status = "okay";
};
```

**文件说明**：

1. **版本声明**：`/dts-v1/;`声明使用设备树语法版本1
2. **包含文件**：
   - `imx6ull.dtsi`：i.MX6ULL芯片的基础定义
   - `imx6ull-aes.dtsi`：Alpha板特定的硬件配置
   - `imx6ull-14x14-evk-u-boot.dtsi`：U-Boot特定配置

3. **根节点**：定义板子的model和compatible信息
4. **节点引用**：使用`&`符号引用并修改已定义的节点

#### 2.2 设备树包含文件

##### 2.2.1 imx6ull-aes.dtsi结构

这是Alpha板的主要配置文件，包含所有外设的配置：

```dts
/ {
    aliases {
        spi5 = &{/spi-4};
    };

    chosen {
        stdout-path = &uart1;
    };

    memory@80000000 {
        device_type = "memory";
        reg = <0x80000000 0x20000000>;
    };

    reg_sd1_vmmc: regulator-sd1-vmmc {
        compatible = "regulator-fixed";
        regulator-name = "VSD_3V3";
        regulator-min-microvolt = <3300000>;
        regulator-max-microvolt = <3300000>;
        gpio = <&gpio1 9 GPIO_ACTIVE_HIGH>;
        off-on-delay-us = <20000>;
        enable-active-high;
    };

    reg_peri_3v3: regulator-peri-3v3 {
        compatible = "regulator-fixed";
        pinctrl-names = "default";
        pinctrl-0 = <&pinctrl_peri_3v3>;
        regulator-name = "VPERI_3V3";
        regulator-min-microvolt = <3300000>;
        regulator-max-microvolt = <3300000>;
        gpio = <&gpio5 2 GPIO_ACTIVE_LOW>;
        regulator-always-on;
    };

    reg_can_3v3: regulator-can-3v3 {
        compatible = "regulator-fixed";
        regulator-name = "can-3v3";
        regulator-min-microvolt = <3300000>;
        regulator-max-microvolt = <3300000>;
        gpios = <&gpio_spi 3 GPIO_ACTIVE_LOW>;
    };
    // ... 更多设备定义
};
```

**重要节点说明**：

- **aliases**：定义设备别名
- **chosen**：启动参数配置，`stdout-path`设置控制台输出设备
- **memory**：内存配置，起始地址0x80000000，大小512MB
- **regulator**：电源管理配置，为SD卡、外设、CAN等提供电源描述

##### 2.2.2 外设节点配置

**I2C设备配置示例**：

```dts
&i2c2 {
    clock-frequency = <100000>;
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_i2c2>;
    status = "okay";

    codec: wm8960@1a {
        #sound-dai-cells = <0>;
        compatible = "wlf,wm8960";
        reg = <0x1a>;
        wlf,shared-lrclk;
        wlf,hp-cfg = <3 2 3>;
        wlf,gpio-cfg = <1 3>;
        clocks = <&clks IMX6UL_CLK_SAI2>;
        clock-names = "mclk";
    };

    ov5640: ov5640@3c {
        compatible = "ovti,ov5640";
        reg = <0x3c>;
        pinctrl-names = "default";
        pinctrl-0 = <&pinctrl_csi1 &pinctrl_camera_clock>;
        clocks = <&clks IMX6UL_CLK_CSI>;
        clock-names = "csi_mclk";
        pwn-gpios = <&gpio_spi 6 1>;
        rst-gpios = <&gpio_spi 5 0>;
        csi_id = <0>;
        mclk = <24000000>;
        mclk_source = <0>;
        status = "disabled";
        port {
            ov5640_ep: endpoint {
                remote-endpoint = <&csi1_ep>;
            };
        };
    };
};
```

**网络配置示例**：

```dts
&fec1 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_enet1>;
    phy-mode = "rmii";
    phy-handle = <&ethphy0>;
    phy-reset-gpios = <&gpio5 7 GPIO_ACTIVE_LOW>;
    phy-reset-duration = <200>;
    phy-reset-post-delay = <200>;
    phy-supply = <&reg_peri_3v3>;
    status = "okay";
};

&fec2 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_enet2>;
    phy-mode = "rmii";
    phy-handle = <&ethphy1>;
    phy-reset-gpios = <&gpio5 8 GPIO_ACTIVE_LOW>;
    phy-reset-duration = <200>;
    phy-reset-post-delay = <200>;
    phy-supply = <&reg_peri_3v3>;
    status = "okay";

    mdio {
        #address-cells = <1>;
        #size-cells = <0>;

        ethphy0: ethernet-phy@2 {
            compatible = "ethernet-phy-id0022.1560";
            reg = <2>;
            micrel,led-mode = <1>;
            clocks = <&clks IMX6UL_CLK_ENET_REF>;
            clock-names = "rmii-ref";
        };

        ethphy1: ethernet-phy@1 {
            compatible = "ethernet-phy-id0022.1560";
            reg = <1>;
            micrel,led-mode = <1>;
            clocks = <&clks IMX6UL_CLK_ENET2_REF>;
            clock-names = "rmii-ref";
        };
    };
};
```

#### 2.3 关键外设配置

##### 2.3.1 pinctrl配置

pinctrl子系统负责引脚复用和电气特性配置：

```dts
&iomuxc {
    pinctrl-names = "default";

    pinctrl_uart1: uart1grp {
        fsl,pins = <
            MX6UL_PAD_UART1_TX_DATA__UART1_DCE_TX 0x1b0b1
            MX6UL_PAD_UART1_RX_DATA__UART1_DCE_RX 0x1b0b1
        >;
    };

    pinctrl_enet1: enet1grp {
        fsl,pins = <
            MX6UL_PAD_ENET1_RX_EN__ENET1_RX_EN    0x1b0b0
            MX6UL_PAD_ENET1_RX_ER__ENET1_RX_ER    0x1b0b0
            MX6UL_PAD_ENET1_RX_DATA0__ENET1_RDATA00 0x1b0b0
            MX6UL_PAD_ENET1_RX_DATA1__ENET1_RDATA01 0x1b0b0
            MX6UL_PAD_ENET1_TX_EN__ENET1_TX_EN    0x1b0b0
            MX6UL_PAD_ENET1_TX_DATA0__ENET1_TDATA00 0x1b0b0
            MX6UL_PAD_ENET1_TX_DATA1__ENET1_TDATA01 0x1b0b0
            MX6UL_PAD_ENET1_TX_CLK__ENET1_REF_CLK1 0x4001b031
        >;
    };

    pinctrl_i2c1: i2c1grp {
        fsl,pins = <
            MX6UL_PAD_UART4_TX_DATA__I2C1_SCL 0x4001b8b0
            MX6UL_PAD_UART4_RX_DATA__I2C1_SDA 0x4001b8b0
        >;
    };
};
```

**引脚配置值说明**：

配置值（如`0x1b0b1`）是一个32位整数，包含以下信息：

```
31    23    15    7     0
+-----+-----+-----+------+
| 保留 | 配置 | 速度 | PAD  |
+-----+-----+-----+------+
```

- 低16位：引脚功能选择
- 高16位：电气特性（上拉、驱动强度、转换速率等）

具体值需要参考芯片数据手册。

##### 2.3.2 时钟配置

i.MX6ULL的时钟系统配置：

```dts
&clks {
    assigned-clocks = <&clks IMX6UL_CLK_PLL4_AUDIO_DIV>;
    assigned-clock-rates = <786432000>;
};

&sai2 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_sai2>;
    assigned-clocks = <&clks IMX6UL_CLK_SAI2_SEL>,
                      <&clks IMX6UL_CLK_SAI2>;
    assigned-clock-parents = <&clks IMX6UL_CLK_PLL4_AUDIO_DIV>;
    assigned-clock-rates = <0>, <12288000>;
    fsl,sai-mclk-direction-output;
    status = "okay";
};
```

**时钟配置要点**：

- `assigned-clocks`：要配置的时钟
- `assigned-clock-rates`：时钟频率（0表示自动选择）
- `assigned-clock-parents`：时钟源选择

##### 2.3.3 电源域配置

```dts
reg_peri_3v3: regulator-peri-3v3 {
    compatible = "regulator-fixed";
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_peri_3v3>;
    regulator-name = "VPERI_3V3";
    regulator-min-microvolt = <3300000>;
    regulator-max-microvolt = <3300000>;
    gpio = <&gpio5 2 GPIO_ACTIVE_LOW>;
    regulator-always-on;
};

&fec1 {
    phy-supply = <&reg_peri_3v3>;
    status = "okay";
};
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
