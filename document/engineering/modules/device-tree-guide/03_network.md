---
title: 网络移植的设备树配置
---

# 网络移植的设备树配置

## 第三部分：常用外设配置

本页讲 网络移植。


##### 3.2.1 网络设备树结构

```dts
&fec1 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_enet1>;
    phy-mode = "rmii";              // 接口模式：rmii/mii/rgmii
    phy-handle = <&ethphy0>;        // PHY设备引用
    phy-reset-gpios = <&gpio5 7 GPIO_ACTIVE_LOW>;  // PHY复位GPIO
    phy-reset-duration = <200>;     // 复位持续时间（ms）
    phy-reset-post-delay = <200>;   // 复位后延迟（ms）
    phy-supply = <&reg_peri_3v3>;   // PHY电源
    status = "okay";

    mdio {
        #address-cells = <1>;
        #size-cells = <0>;

        ethphy0: ethernet-phy@2 {
            compatible = "ethernet-phy-id0022.1560";  // PHY ID
            reg = <2>;                                  // MDIO地址
            micrel,led-mode = <1>;                      // PHY特定属性
            clocks = <&clks IMX6UL_CLK_ENET_REF>;       // 参考时钟
            clock-names = "rmii-ref";
        };
    };
};
```

##### 3.2.2 PHY ID获取

PHY ID通过MDIO总线读取，格式为`ieee-oui:device-id`：

```bash
# 在Linux系统中读取PHY ID
cat /sys/bus/mdio_bus/devices/phy0/ieee_oui
cat /sys/bus/mdio_bus/devices/phy0/device_id
```

或者使用`mdio-tool`：

```bash
mdio-tool read eth0 0x02 0x02  # 读取PHY ID1
mdio-tool read eth0 0x02 0x03  # 读取PHY ID2
```

##### 3.2.3 网络移植步骤

**1. 确认PHY芯片型号**

查看原理图，确认PHY芯片型号和MDIO地址。

**2. 修改PHY配置**

```dts
ethphy0: ethernet-phy@0 {  // @后面是MDIO地址
    compatible = "ethernet-phy-idaaaa.bbbb";  // 替换为实际PHY ID
    reg = <0>;                                   // 替换为实际MDIO地址
    max-speed = <100>;                           // 最大速度
};
```

**3. 配置PHY复位时序**

```dts
phy-reset-gpios = <&gpioX Y GPIO_ACTIVE_LOW>;  // 替换为实际GPIO
phy-reset-duration = <50>;                      // 根据PHY手册设置
phy-reset-post-delay = <100>;
```

**4. 配置参考时钟**

```dts
// 内部时钟
clocks = <&clks IMX6UL_CLK_ENET_REF>;
clock-names = "rmii-ref";

// 外部时钟（如果使用外部晶振）
// 删除clocks属性，添加：
phy-external-clk;
```

**5. 测试网络**

```bash
# 查看网络接口
ip link show

# 设置IP地址
ip addr add 192.168.1.100/24 dev eth0

# 测试连接
ping 192.168.1.1

# 查看网络统计
ethtool eth0
```

##### 3.2.4 常见PHY芯片配置

**KSZ8081/8091**：

```dts
ethphy0: ethernet-phy@0 {
    compatible = "ethernet-phy-id0022.1560";
    reg = <0>;
    micrel,led-mode = <1>;
};
```

**RTL8201F**：

```dts
ethphy0: ethernet-phy@0 {
    compatible = "ethernet-phy-id0016.8800";
    reg = <0>;
    realtek,led-2-mode = <0x05>;  // LED配置
};
```

**AR8031/8035**：

```dts
ethphy0: ethernet-phy@0 {
    compatible = "ethernet-phy-id004d.d071";
    reg = <0>;
    vddio-supply = <&reg_peri_3v3>;
    vddio: vddio-regulator {
        regulator-name = "vddio";
        regulator-min-microvolt = <1800000>;
        regulator-max-microvolt = <1800000>;
    };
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
