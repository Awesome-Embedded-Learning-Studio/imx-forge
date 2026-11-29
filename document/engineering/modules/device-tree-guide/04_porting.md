---
title: 自定义板卡移植
---

# 自定义板卡移植

从 Alpha 板出发，改出一块自己的板子：改哪些、怎么验证、常遇到什么。

### 第四部分：自定义板卡移植步骤

#### 4.1 从Alpha板开始

移植新板卡的最佳实践是从Alpha板开始，逐步修改。这是因为：

1. Alpha板已经过验证，配置正确
2. 可以减少遗漏重要配置
3. 便于对比差异

##### 4.1.1 创建新板卡目录

```bash
# 在U-Boot设备树目录创建新板卡
cd third_party/uboot-mainline/arch/arm/dts/
cp imx6ull-aes.dts imx6ull-myboard.dts
cp imx6ull-aes.dtsi imx6ull-myboard.dtsi

# 在Linux设备树目录创建新板卡
cd third_party/linux_mainline/arch/arm/boot/dts/nxp/imx/
cp imx6ull-aes.dts imx6ull-myboard.dts
cp imx6ull-aes.dtsi imx6ull-myboard.dtsi
```

##### 4.1.2 修改基本配置

```dts
// 修改model和compatible
/ {
    model = "MyCompany MyBoard i.MX6ULL";
    compatible = "mycompany,myboard", "fsl,imx6ull";
};

// 修改memory配置（如果内存大小不同）
memory@80000000 {
    device_type = "memory";
    reg = <0x80000000 0x10000000>;  // 256MB
};
```

#### 4.2 修改设备树

##### 4.2.1 修改外设配置清单

准备一份外设对比表：

| 外设 | Alpha板 | 新板卡 | 修改内容 |
|------|---------|--------|----------|
| LCD | 1024x600 | 800x480 | 修改display-timings |
| 网络 | KSZ8091 | RTL8201F | 修改PHY配置 |
| 存储 | eMMC | SD | 删除usdhc2配置 |
| I2C | WM8960 | 无 | 删除codec节点 |

##### 4.2.2 分步修改

**步骤1：禁用所有外设**

```dts
// 先禁用所有外设，逐个启用
&fec1 {
    status = "disabled";
};

&fec2 {
    status = "disabled";
};

&lcdif {
    status = "disabled";
};

&i2c1 {
    status = "disabled";
};

&i2c2 {
    status = "disabled";
};
```

**步骤2：启用并配置基础外设**

先配置UART（调试用），再配置其他外设：

```dts
&uart1 {
    pinctrl-names = "default";
    pinctrl-0 = <&pinctrl_uart1>;
    status = "okay";
};
```

**步骤3：逐个添加外设**

每次只添加一个外设，测试通过后再添加下一个：

```dts
// 1. 添加网络
&fec1 {
    status = "okay";
    // 测试通过
};

// 2. 添加LCD
&lcdif {
    status = "okay";
    // 测试通过
};

// 3. 添加I2C
&i2c1 {
    status = "okay";
    // 测试通过
};
```

##### 4.2.3 引脚对照表

创建引脚对照表，方便查找和修改：

| 功能 | Alpha板引脚 | 新板卡引脚 | 宏定义 |
|------|-------------|------------|--------|
| UART1_TX | UART1_TX_DATA | UART1_TX_DATA | MX6UL_PAD_UART1_TX_DATA |
| UART1_RX | UART1_RX_DATA | UART1_RX_DATA | MX6UL_PAD_UART1_RX_DATA |
| ENET1_TX | ENET1_TX_DATA0 | GPIO1_IOxx | MX6UL_PAD_GPIO1_IOxx |

#### 4.3 验证步骤

##### 4.3.1 编译验证

```bash
# 编译U-Boot设备树
cd third_party/uboot-mainline
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- imx6ull-myboard.dtb

# 编译Linux设备树
cd third_party/linux_mainline
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- dtbs
```

##### 4.3.2 语法检查

```bash
# 检查语法错误
dtc -I dts -O dtb -o /dev/null imx6ull-myboard.dts

# 显示警告
dtc -I dts -O dtb -o output.dtb imx6ull-myboard.dts -W
```

##### 4.3.3 功能测试

**1. U-Boot阶段测试**

```bash
# 在U-Boot命令行测试
# 查看设备树
fdt addr $fdt_addr_r
fdt print /

# 测试LCD
bmp display

# 测试网络
dhcp
tftpboot
```

**2. Linux阶段测试**

```bash
# 查看设备树
cat /sys/firmware/devicetree/base/model
cat /proc/device-tree/compatible

# 查看设备
ls /sys/devices/platform/
ls /sys/class/net/

# 测试网络
ip link set eth0 up
udhcpc -i eth0

# 测试LCD
cat /dev/urandom > /dev/fb0

# 测试I2C
i2cdetect -y 0
```

##### 4.3.4 日志分析

```bash
# 查看内核启动日志
dmesg | less

# 过滤设备树相关日志
dmesg | grep of:
dmesg | grep fdt

# 查看特定外设日志
dmesg | grep fec
dmesg | grep lcdif
```

#### 4.4 常见问题

##### 4.4.1 编译错误

**问题：找不到包含文件**

```
imx6ull-myboard.dts:10: could not find include file
```

**解决**：检查包含路径，确保`-i`参数正确：

```bash
dtc -I dts -O dtb -o output.dtb input.dts \
    -i arch/arm/boot/dts \
    -i arch/arm/boot/dts/nxp/imx
```

**问题：语法错误**

```
imx6ull-myboard.dts:100: syntax error
```

**解决**：检查括号匹配、分号、引号等。

##### 4.4.2 启动失败

**问题：内核启动失败，无输出**

**排查步骤**：

1. 检查UART配置（console）
2. 检查chosen节点
3. 检查memory配置

```dts
chosen {
    stdout-path = &uart1;  // 确保正确
};
```

**问题：内核恐慌**

```
Kernel panic - not syncing: No working init found.
```

**解决**：检查根文件系统配置。

##### 4.4.3 外设不工作

**问题：网络不工作**

**排查步骤**：

```bash
# 1. 检查PHY是否被识别
cat /sys/bus/mdio_bus/devices/

# 2. 检查网络接口
ip link show

# 3. 查看网络驱动日志
dmesg | grep fec

# 4. 测试PHY通信
mdio-tool read eth0 0x00 0x02
```

**问题：LCD不显示**

**排查步骤**：

```bash
# 1. 检查帧缓冲设备
ls /dev/fb*

# 2. 查看LCD驱动日志
dmesg | grep lcdif

# 3. 测试显示
cat /dev/urandom > /dev/fb0

# 4. 检查display-timings
dmesg | grep -i timing
```

**问题：I2C设备不响应**

**排查步骤**：

```bash
# 1. 扫描I2C总线
i2cdetect -y 0

# 2. 检查I2C驱动
dmesg | grep i2c

# 3. 测试I2C通信
i2cget -y 0 0x50 0x00
```

##### 4.4.4 引脚冲突

**问题：多个外设使用同一引脚**

**解决**：使用`pinctrl-single`或重新分配引脚：

```dts
// 使用不同引脚
pinctrl_uart2: uart2grp {
    fsl,pins = <
        // 修改为其他可用引脚
        MX6UL_PAD_GPIO1_IO06__UART2_DCE_TX 0x1b0b1
        MX6UL_PAD_GPIO1_IO07__UART2_DCE_RX 0x1b0b1
    >;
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
