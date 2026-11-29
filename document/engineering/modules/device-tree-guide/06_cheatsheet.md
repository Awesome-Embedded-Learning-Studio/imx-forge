---
title: 设备树速查表
---

# 设备树速查表

常用 dtc 命令、宏定义、属性、调试命令。

### 附录A：参考资源

#### 设备树规范
- [Devicetree Specification](https://www.devicetree.org/) - 官方设备树规范
- [Linux Device Tree](https://www.kernel.org/doc/Documentation/devicetree/) - Linux内核设备树文档

#### i.MX6ULL资源
- [i.MX6ULL Reference Manual](https://www.nxp.com/docs/en/reference-manual/IMX6ULLRM.pdf) - NXP官方参考手册
- [i.MX6ULL Datasheet](https://www.nxp.com/docs/en/data-sheet/IMX6ULLCEC.pdf) - 芯片数据手册

#### 开发工具
- [Device Tree Compiler](https://github.com/dgibson/dtc) - DTC工具源码
- [dtc](https://elinux.org/Device_Tree_Compiler) - ELinux上的DTC介绍

#### 社区资源
- [Linux Kernel Device Tree](https://www.kernel.org/doc/Documentation/devicetree/bindings/) - 设备树绑定文档
- [U-Boot Device Tree](https://www.denx.de/wiki/U-Boot/DeviceTree) - U-Boot设备树文档

---

### 附录B：快速参考

#### B.1 常用DTC命令

```bash
# 编译
dtc -I dts -O dtb -o output.dtb input.dts

# 反编译
dtc -I dtb -O dts -o output.dts input.dtb

# 语法检查
dtc -I dts -O dtb -o /dev/null input.dts

# 包含依赖
dtc -I dts -O dtb -o output.dtb input.dts -i include_path
```

#### B.2 常用宏定义

```dts
// GPIO_ACTIVE flags
GPIO_ACTIVE_HIGH = 0
GPIO_ACTIVE_LOW  = 1

// 常用compatible
"fsl,imx6ull-uart"
"fsl,imx6ul-i2c"
"fsl,imx6ull-fec"
"simple-bus"
"gpio-leds"
"gpio-keys"
"fixed-regulator"
```

#### B.3 常用属性速查

| 属性 | 用途 | 示例 |
|------|------|------|
| compatible | 设备匹配 | "fsl,imx6ull-uart" |
| reg | 地址范围 | <0x02020000 0x4000> |
| status | 设备状态 | "okay" / "disabled" |
| #address-cells | 地址cell数 | <1> |
| #size-cells | 大小cell数 | <1> |
| interrupts | 中断号 | <26 2 0> |
| gpios | GPIO配置 | <&gpio1 3 GPIO_ACTIVE_LOW> |
| clocks | 时钟引用 | <&clks IMX6UL_CLK_UART1_IPG> |

#### B.4 调试命令速查

```bash
# 查看设备树
cat /sys/firmware/devicetree/base/model
cat /proc/device-tree/compatible

# 查看设备
ls /sys/devices/platform/
ls /sys/class/net/
ls /dev/fb*

# I2C调试
i2cdetect -y 0
i2cget -y 0 0x50 0x00

# SPI调试
ls /dev/spidev*
spi-config

# 网络调试
ip link show
ethtool eth0

# 日志查看
dmesg | grep device
dmesg | grep fec
```

---

**文档版本**：v1.0
**最后更新**：2026-03-15
**维护者**：IMX-Forge Project

## 相关文档

- [设备树指南总览](./index.md)
- [设备树基础](./01_basics.md)
- [Alpha 板设备树](./02_alpha_board.md)
- [外设配置](./index.md#外设配置)
- [自定义板卡移植](./04_porting.md)
- [设备树调试](./05_debugging.md)
- [速查表](./06_cheatsheet.md)
