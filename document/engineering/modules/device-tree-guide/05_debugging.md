---
title: 设备树调试
---

# 设备树调试

语法检查、编译验证、运行时在 `/proc/device-tree` 和 `/sys` 里查。

### 第五部分：设备树调试

#### 5.1 语法检查

##### 5.1.1 编译时检查

```bash
# 基本语法检查
dtc -I dts -O dtb -o output.dtb input.dts

# 详细检查（显示所有信息）
dtc -I dts -O dtb -o output.dtb input.dts -f

# 检查但不输出
dtc -I dts -O dtb -o /dev/null input.dts

# 检查包含文件
dtc -I dts -O dtb -o output.dtb input.dts \
    -i arch/arm/boot/dts \
    -I dts -O dtb
```

##### 5.1.2 常见语法错误

**错误1：缺少分号**

```dts
// 错误
&uart1 {
    status = "okay"
}

// 正确
&uart1 {
    status = "okay";
};
```

**错误2：括号不匹配**

```dts
// 错误
&uart1 {
    status = "okay";
// 缺少闭合};

// 正确
&uart1 {
    status = "okay";
};
```

**错误3：引用不存在**

```dts
// 错误
pinctrl-0 = <&pinctrl_nonexistent>;

// 确保引用的节点已定义
```

#### 5.2 编译验证

##### 5.2.1 U-Boot设备树编译

```bash
# 方法1：使用U-Boot Makefile
cd third_party/uboot-mainline
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- \
    imx6ull-myboard.dtb

# 方法2：直接使用dtc
dtc -I dts -O dtb \
    -i arch/arm/dts \
    -o imx6ull-myboard.dtb \
    arch/arm/dts/imx6ull-myboard.dts
```

##### 5.2.2 Linux设备树编译

```bash
# 方法1：使用Linux Makefile
cd third_party/linux_mainline
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- dtbs

# 方法2：直接编译单个文件
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- \
    nxp/imx/imx6ull-myboard.dtb
```

##### 5.2.3 验证编译结果

```bash
# 检查DTB文件
file imx6ull-myboard.dtb

# 应该输出：
# imx6ull-myboard.dtb: Device Tree Blob version 17

# 反编译检查
dtc -I dtb -O dts -o output.dts imx6ull-myboard.dts
less output.dts
```

#### 5.3 运行时调试

##### 5.3.1 查看运行时设备树

```bash
# 方法1：通过sysfs
ls /sys/firmware/devicetree/base/

# 方法2：通过procfs
ls /proc/device-tree/

# 查看特定节点
cat /sys/firmware/devicetree/base/model
cat /proc/device-tree/compatible
```

##### 5.3.2 设备树反编译

```bash
# 从运行中的系统获取DTB
cat /sys/firmware/devicetree/base/ > /tmp/running.dtb

# 反编译
dtc -I dtb -O dts -o /tmp/running.dts /tmp/running.dtb

# 对比原始DTS和运行时DTS
diff imx6ull-myboard.dts /tmp/running.dts
```

##### 5.3.3 设备匹配调试

```bash
# 查看设备是否创建
ls /sys/devices/platform/

# 查看驱动是否加载
lsmod | grep driver_name

# 查看驱动绑定情况
ls -l /sys/bus/platform/devices/*/driver

# 查看设备的modalias
cat /sys/devices/platform/serial@02020000/modalias
```

##### 5.3.4 日志分析

```bash
# 设备树相关日志
dmesg | grep of:
dmesg | grep fdt
dmesg | grep devicetree

# 特定设备日志
dmesg | grep fec
dmesg | grep uart
dmesg | grep i2c

# 启用详细日志
echo 0x8 > /sys/module/driver/parameters/debug
dmesg | grep -v "^[[:space:]]*$" | tail -100
```

##### 5.3.5 动态设备树修改（Linux）

```bash
# 挂载configfs（用于设备树叠加）
mount -t configfs none /sys/kernel/config/

# 创建叠加目录
mkdir /sys/kernel/config/device-tree/overlays/myoverlay

# 加载叠加DTB
cat myoverlay.dtbo > /sys/kernel/config/device-tree/overlays/myoverlay/dtbo

# 查看叠加
ls /sys/kernel/config/device-tree/overlays/

# 删除叠加
rmdir /sys/kernel/config/device-tree/overlays/myoverlay
```

##### 5.3.6 设备树验证工具

```bash
# 检查设备树完整性
dtc -I dtb -O dts /sys/firmware/devicetree/base/ | less

# 使用fdtvalidate（如果可用）
fdtvalidate input.dts

# 检查compatible字符串
grep -r "compatible" /sys/firmware/devicetree/base/
```

##### 5.3.7 性能分析

```bash
# 设备树解析时间
dmesg | grep "Device Tree"

# 设备probe时间
dmesg | grep "probe"

# 总体启动时间分析
systemd-analyze blame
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
