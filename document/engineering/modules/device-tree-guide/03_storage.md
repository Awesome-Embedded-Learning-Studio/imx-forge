---
title: 存储设备（eMMC/SD）的设备树配置
---

# 存储设备（eMMC/SD）的设备树配置

## 第三部分：常用外设配置

本页讲 存储设备（eMMC/SD）。


##### 3.3.1 SD卡配置

```dts
&usdhc1 {
    pinctrl-names = "default", "state_100mhz", "state_200mhz";
    pinctrl-0 = <&pinctrl_usdhc1>;
    pinctrl-1 = <&pinctrl_usdhc1_100mhz>;
    pinctrl-2 = <&pinctrl_usdhc1_200mhz>;
    cd-gpios = <&gpio1 19 GPIO_ACTIVE_LOW>;  // 卡检测GPIO
    keep-power-in-suspend;
    wakeup-source;
    vmmc-supply = <&reg_sd1_vmmc>;           // 电源
    status = "okay";
};
```

**SD卡引脚配置**：

```dts
pinctrl_usdhc1: usdhc1grp {
    fsl,pins = <
        MX6UL_PAD_SD1_CMD__USDHC1_CMD     0x17059
        MX6UL_PAD_SD1_CLK__USDHC1_CLK     0x10071
        MX6UL_PAD_SD1_DATA0__USDHC1_DATA0 0x17059
        MX6UL_PAD_SD1_DATA1__USDHC1_DATA1 0x17059
        MX6UL_PAD_SD1_DATA2__USDHC1_DATA2 0x17059
        MX6UL_PAD_SD1_DATA3__USDHC1_DATA3 0x17059
        MX6UL_PAD_UART1_RTS_B__GPIO1_IO19  0x17059  // CD引脚
        MX6UL_PAD_GPIO1_IO05__USDHC1_VSELECT 0x17059  // 电压选择
    >;
};
```

##### 3.3.2 eMMC配置

```dts
&usdhc2 {
    pinctrl-names = "default", "state_100mhz", "state_200mhz";
    pinctrl-0 = <&pinctrl_usdhc2_8bit>;
    pinctrl-1 = <&pinctrl_usdhc2_8bit_100mhz>;
    pinctrl-2 = <&pinctrl_usdhc2_8bit_200mhz>;
    bus-width = <8>;                    // 8位数据线
    non-removable;                      // 不可移除
    keep-power-in-suspend;
    wakeup-source;
    status = "okay";
};
```

**eMMC引脚配置**：

```dts
pinctrl_usdhc2_8bit: usdhc2grp_8bit {
    fsl,pins = <
        MX6UL_PAD_NAND_RE_B__USDHC2_CLK     0x10069
        MX6UL_PAD_NAND_WE_B__USDHC2_CMD     0x17059
        MX6UL_PAD_NAND_DATA00__USDHC2_DATA0 0x17059
        MX6UL_PAD_NAND_DATA01__USDHC2_DATA1 0x17059
        MX6UL_PAD_NAND_DATA02__USDHC2_DATA2 0x17059
        MX6UL_PAD_NAND_DATA03__USDHC2_DATA3 0x17059
        MX6UL_PAD_NAND_DATA04__USDHC2_DATA4 0x17059
        MX6UL_PAD_NAND_DATA05__USDHC2_DATA5 0x17059
        MX6UL_PAD_NAND_DATA06__USDHC2_DATA6 0x17059
        MX6UL_PAD_NAND_DATA07__USDHC2_DATA7 0x17059
    >;
};
```

##### 3.3.3 存储设备移植要点

**1. 确定数据线宽度**

- SD卡：通常4位
- eMMC：通常8位

**2. 配置卡检测**

```dts
// 有CD引脚
cd-gpios = <&gpioX Y GPIO_ACTIVE_LOW>;

// 无CD引脚（始终认为卡存在）
broken-cd;
no-1-8-v;
```

**3. 配置电源**

```dts
// 使用GPIO控制电源
reg_sd1_vmmc: regulator-sd1-vmmc {
    compatible = "regulator-fixed";
    regulator-name = "VSD_3V3";
    regulator-min-microvolt = <3300000>;
    regulator-max-microvolt = <3300000>;
    gpio = <&gpio1 9 GPIO_ACTIVE_HIGH>;
    enable-active-high;
};

&usdhc1 {
    vmmc-supply = <&reg_sd1_vmmc>;
};
```

**4. 调试存储设备**

```bash
# 查看设备
ls /sys/block/mmcblk*

# 查看详细信息
cat /sys/class/mmc_host/mmc0/mmc0:0001/serial

# 性能测试
dd if=/dev/zero of=/mnt/test bs=1M count=100 oflag=direct
dd if=/mnt/test of=/dev/null bs=1M count=100 iflag=direct
```

## 相关文档

- [设备树指南总览](./index.md)
- [设备树基础](./01_basics.md)
- [Alpha 板设备树](./02_alpha_board.md)
- [外设配置](./index.md#外设配置)
- [自定义板卡移植](./04_porting.md)
- [设备树调试](./05_debugging.md)
- [速查表](./06_cheatsheet.md)
