---
title: GPIO配置的设备树配置
---

# GPIO配置的设备树配置

## 第三部分：常用外设配置

本页讲 GPIO配置。


##### 3.4.1 GPIO基础配置

```dts
// 定义LED GPIO
led {
    compatible = "gpio-leds";
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_led>;

    status-led {
        label = "status";
        gpios = <&gpio1 3 GPIO_ACTIVE_HIGH>;
        default-state = "on";
    };
};

// 引脚配置
pinctrl_led: ledgrp {
    fsl,pins = <
        MX6UL_PAD_GPIO1_IO03__GPIO1_IO03 0x17059
    >;
};
```

##### 3.4.2 GPIO按键配置

```dts
gpio-keys {
    compatible = "gpio-keys";
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_gpio_keys>;

    button-user {
        label = "User Button";
        gpios = <&gpio1 5 GPIO_ACTIVE_LOW>;
        linux,code = <KEY_POWER>;
        wakeup-source;
    };
};

pinctrl_gpio_keys: gpio_keysgrp {
    fsl,pins = <
        MX6UL_PAD_GPIO1_IO05__GPIO1_IO05 0x80000000
    >;
};
```

##### 3.4.3 GPIO调试

```bash
# 查看GPIO信息
cat /sys/kernel/debug/gpio

# 导出GPIO（用户空间控制）
echo 4 > /sys/class/gpio/export
echo out > /sys/class/gpio/gpio4/direction
echo 1 > /sys/class/gpio/gpio4/value

# 读取GPIO值
cat /sys/class/gpio/gpio4/value

# 设置GPIO边沿触发
echo rising > /sys/class/gpio/gpio4/edge
```

## 相关文档

- [设备树指南总览](./index.md)
- [设备树基础](./01_basics.md)
- [Alpha 板设备树](./02_alpha_board.md)
- [外设配置](./index.md#外设配置)
- [自定义板卡移植](./04_porting.md)
- [设备树调试](./05_debugging.md)
- [速查表](./06_cheatsheet.md)
