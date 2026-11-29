---
title: SPI设备的设备树配置
---

# SPI设备的设备树配置

## 第三部分：常用外设配置

本页讲 SPI设备。


##### 3.6.1 硬件SPI配置

```dts
&ecspi1 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_ecspi1>;
    cs-gpios = <&gpio4 26 GPIO_ACTIVE_LOW>;
    status = "okay";

    spidev0: spi@0 {
        compatible = "rohm,dh2228fv";
        reg = <0>;
        spi-max-frequency = <5000000>;
    };
};

pinctrl_ecspi1: ecspi1grp {
    fsl,pins = <
        MX6UL_PAD_CSI_DATA07__ECSPI1_MISO 0x100b1
        MX6UL_PAD_CSI_DATA06__ECSPI1_MOSI 0x100b1
        MX6UL_PAD_CSI_DATA04__ECSPI1_SCLK 0x100b1
        MX6UL_PAD_CSI_DATA05__GPIO4_IO26  0x100b1  // CS
    >;
};
```

##### 3.6.2 GPIO模拟SPI

```dts
spi-4 {
    compatible = "spi-gpio";
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_spi4>;
    status = "okay";
    gpio-sck = <&gpio5 11 0>;
    gpio-mosi = <&gpio5 10 0>;
    num-chipselects = <1>;
    #address-cells = <1>;
    #size-cells = <0>;

    gpio_spi: gpio@0 {
        compatible = "fairchild,74hc595";
        gpio-controller;
        #gpio-cells = <2>;
        reg = <0>;
        registers-number = <1>;
        registers-default = /bits/ 8 <0x57>;
        spi-max-frequency = <100000>;
    };
};

pinctrl_spi4: spi4grp {
    fsl,pins = <
        MX6UL_PAD_BOOT_MODE0__GPIO5_IO10 0x70a1
        MX6UL_PAD_BOOT_MODE1__GPIO5_IO11 0x70a1
    >;
};
```

## 相关文档

- [设备树指南总览](./index.md)
- [设备树基础](./01_basics.md)
- [Alpha 板设备树](./02_alpha_board.md)
- [外设配置](./index.md#外设配置)
- [自定义板卡移植](./04_porting.md)
- [设备树调试](./05_debugging.md)
- [速查表](./06_cheatsheet.md)
