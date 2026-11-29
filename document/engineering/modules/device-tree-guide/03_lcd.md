---
title: LCD移植的设备树配置
---

# LCD移植的设备树配置

## 第三部分：常用外设配置

本页讲 LCD移植。


##### 3.1.1 LCD设备树结构

```dts
&lcdif {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_lcdif_dat &pinctrl_lcdif_ctrl>;
    display = <&display0>;
    status = "okay";

    display0: display@0 {
        bits-per-pixel = <24>;
        bus-width = <24>;

        display-timings {
            native-mode = <&timing0>;

            timing0: timing0 {
                clock-frequency = <51200000>;
                hactive = <1024>;
                vactive = <600>;
                hfront-porch = <160>;
                hback-porch = <140>;
                hsync-len = <20>;
                vback-porch = <20>;
                vfront-porch = <12>;
                vsync-len = <3>;
                hsync-active = <0>;
                vsync-active = <0>;
                de-active = <1>;
                pixelclk-active = <0>;
            };
        };
    };
};
```

##### 3.1.2 引脚配置

```dts
pinctrl_lcdif_dat: lcdifdatgrp {
    fsl,pins = <
        MX6UL_PAD_LCD_DATA00__LCDIF_DATA00  0x49
        MX6UL_PAD_LCD_DATA01__LCDIF_DATA01  0x49
        MX6UL_PAD_LCD_DATA02__LCDIF_DATA02  0x49
        MX6UL_PAD_LCD_DATA03__LCDIF_DATA03  0x49
        MX6UL_PAD_LCD_DATA04__LCDIF_DATA04  0x49
        MX6UL_PAD_LCD_DATA05__LCDIF_DATA05  0x49
        MX6UL_PAD_LCD_DATA06__LCDIF_DATA06  0x49
        MX6UL_PAD_LCD_DATA07__LCDIF_DATA07  0x49
        MX6UL_PAD_LCD_DATA08__LCDIF_DATA08  0x49
        MX6UL_PAD_LCD_DATA09__LCDIF_DATA09  0x49
        MX6UL_PAD_LCD_DATA10__LCDIF_DATA10  0x49
        MX6UL_PAD_LCD_DATA11__LCDIF_DATA11  0x49
        MX6UL_PAD_LCD_DATA12__LCDIF_DATA12  0x49
        MX6UL_PAD_LCD_DATA13__LCDIF_DATA13  0x49
        MX6UL_PAD_LCD_DATA14__LCDIF_DATA14  0x49
        MX6UL_PAD_LCD_DATA15__LCDIF_DATA15  0x49
        MX6UL_PAD_LCD_DATA16__LCDIF_DATA16  0x49
        MX6UL_PAD_LCD_DATA17__LCDIF_DATA17  0x49
        MX6UL_PAD_LCD_DATA18__LCDIF_DATA18  0x49
        MX6UL_PAD_LCD_DATA19__LCDIF_DATA19  0x49
        MX6UL_PAD_LCD_DATA20__LCDIF_DATA20  0x49
        MX6UL_PAD_LCD_DATA21__LCDIF_DATA21  0x49
        MX6UL_PAD_LCD_DATA22__LCDIF_DATA22  0x49
        MX6UL_PAD_LCD_DATA23__LCDIF_DATA23  0x49
    >;
};

pinctrl_lcdif_ctrl: lcdifctrlgrp {
    fsl,pins = <
        MX6UL_PAD_LCD_CLK__LCDIF_CLK        0x49
        MX6UL_PAD_LCD_ENABLE__LCDIF_ENABLE  0x49
        MX6UL_PAD_LCD_HSYNC__LCDIF_HSYNC    0x49
        MX6UL_PAD_LCD_VSYNC__LCDIF_VSYNC    0x49
    >;
};
```

##### 3.1.3 LCD移植步骤

**1. 获取LCD规格书**

从LCD厂商获取以下参数：
- 分辨率（hactive x vactive）
- 像素时钟（clock-frequency）
- 时序参数（hfront-porch, hback-porch, hsync-len等）
- 接口类型（RGB888/RGB666等）

**2. 修改display-timings**

```dts
timing0: timing0 {
    clock-frequency = <90000000>;     // 根据LCD规格修改
    hactive = <800>;                   // 宽度
    vactive = <480>;                   // 高度
    hfront-porch = <40>;               // 前肩
    hback-porch = <88>;                // 后肩
    hsync-len = <48>;                  // 同步长度
    vback-porch = <32>;
    vfront-porch = <13>;
    vsync-len = <3>;
    hsync-active = <0>;                // 极性
    vsync-active = <0>;
    de-active = <1>;
    pixelclk-active = <0>;
};
```

**3. 计算像素时钟**

像素时钟计算公式：

```
PCLK = (hactive + hfront-porch + hback-porch + hsync-len) *
       (vactive + vfront-porch + vback-porch + vsync-len) *
       刷新率
```

例如，800x480@60Hz：
```
PCLK = (800 + 40 + 88 + 48) * (480 + 13 + 32 + 3) * 60
     = 976 * 528 * 60
     ≈ 30 MHz
```

**4. 调整引脚配置**

根据实际连接的LCD数据线数量调整：

```dts
// 16位色
bus-width = <16>;
bits-per-pixel = <16>;

// 24位色
bus-width = <24>;
bits-per-pixel = <24>;
```

**5. 背光控制**

添加背光PWM配置：

```dts
&pwm1 {
    #pwm-cells = <2>;
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_pwm1>;
    status = "okay";
};

pinctrl_pwm1: pwm1grp {
    fsl,pins = <
        MX6UL_PAD_GPIO1_IO08__PWM1_OUT 0x110b0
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
