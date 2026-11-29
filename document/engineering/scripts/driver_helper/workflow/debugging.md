---
title: 驱动工作流 · 调试和排查问题
---

# 驱动工作流 · 调试和排查问题


> 这是从 [驱动开发工作流程](../workflow.md) 拆出来的子页。

## 场景3：调试和排查问题

> **难度**：🟡-🔴 中级 | **预计时间**：15-30分钟

### 常见问题诊断

#### 问题1：构建失败

**症状**：
```
[ERROR] 驱动编译失败
make: *** No rule to make target 'modules'
```

**诊断步骤**：

1. **检查内核编译状态**
```bash
# 检查内核配置
ls -l out/linux/.config

# 检查关键文件
ls -l out/linux/Module.symvers
ls -l out/linux/include/generated/autoconf.h
```

2. **启用调试模式**
```bash
# 启用详细输出
DEBUG=1 ./scripts/driver_helper/build_driver.sh my-driver
```

3. **解决方法**
```bash
# 方案A：完整编译内核
cd third_party/linux_mainline
make O=../../out/linux \
     ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
     -j$(nproc)

# 方案B：快速准备（推荐）
cd third_party/linux_mainline
make O=../../out/linux \
     ARCH=arm CROSS_COMPILE=arm-none-linux-gnueabihf- \
     modules_prepare
```

#### 问题2：设备树编译失败

**症状**：
```
[WARN] device-tree编译失败
Error: /path/to/file.dts:10.1-9 syntax error
```

**诊断步骤**：

1. **手动编译设备树（获取详细错误）**
```bash
# 预处理
gcc -E -nostdinc -P -x assembler-with-cpp \
    -I third_party/linux_mainline/arch/arm/boot/dts \
    -I third_party/linux_mainline/arch/arm/boot/dts/nxp/imx \
    -I third_party/linux_mainline/include \
    -I driver/device_tree/alpha-board/linux \
    -undef -D__DTS__ \
    -o /tmp/preprocessed.dts \
    driver/device_tree/alpha-board/my-driver/imx6ull-aes-my-driver.dts

# 编译
dtc -I dts -O dtb \
    -i third_party/linux_mainline/arch/arm/boot/dts \
    -o /tmp/output.dtb \
    /tmp/preprocessed.dts
```

2. **检查include路径**
```bash
# 查看实际使用的include路径
DEBUG=1 ./scripts/driver_helper/build_driver.sh my-driver | grep Include
```

3. **验证设备树语法**
```bash
# 反编译检查
dtc -I dtb -O dts -o /tmp/check.dts \
    out/driver_artifacts/my-driver/alpha-board/imx6ull-aes-my-driver.dtb
```

#### 问题3：驱动加载失败

**症状**：
```
# insmod: ERROR: could not insert module my-driver.ko: Unknown symbol
```

**诊断步骤**：

1. **检查模块依赖**
```bash
# 查看依赖关系
modinfo out/driver_artifacts/my-driver/alpha-board/my-driver.ko | grep depends

# 检查符号表
readelf -s out/driver_artifacts/my-driver/alpha-board/my-driver.ko | grep UND
```

2. **检查内核版本匹配**
```bash
# 查看模块版本
modinfo my-driver.ko | grep vermagic

# 查看内核版本
uname -r
```

3. **启用详细日志**
```bash
# 在目标板上
insmod my-driver.ko

# 查看详细日志
dmesg | grep -i "my-driver\|error\|symbol"
```

#### 问题4：设备树不生效

**症状**：
```
# 驱动加载但probe函数不被调用
# dmesg中无probe日志
```

**诊断步骤**：

1. **检查设备树是否加载**
```bash
# 在目标板上
# 查看设备树
ls -l /sys/firmware/devicetree/base/

# 查找自定义节点
find /sys/firmware/devicetree/base/ -name "*my*"
```

2. **检查compatible属性**
```bash
# 查看设备树中的compatible
cat /sys/firmware/devicetree/base/my-driver/compatible

# 查看驱动支持的compatible
modprobe my-driver
grep -r "imx,my-driver" /sys/module/my_driver/sections/
```

3. **检查驱动绑定**
```bash
# 查看驱动是否绑定
ls -l /sys/bus/platform/drivers/my_driver/

# 手动绑定（如需要）
echo my-driver > /sys/bus/platform/drivers/my_driver/bind
```

### 调试工具和技巧

#### 1. 使用show_device_tree.sh调试

```bash
# 查看完整设备树
./scripts/driver_helper/show_device_tree.sh \
  out/driver_artifacts/my-driver/alpha-board/imx6ull-aes-my-driver.dtb \
  --all

# 搜索特定节点
./scripts/driver_helper/show_device_tree.sh \
  imx6ull-aes-my-driver.dtb \
  --search "compatible"
```

#### 2. 启用内核调试选项

在内核配置中启用：
```
CONFIG_DYNAMIC_DEBUG=y
CONFIG_DEBUG_FS=y
```

#### 3. 使用动态调试

```bash
# 在目标板上
# 查看可用的调试信息
echo 'module my_driver +p' > /sys/kernel/debug/dynamic_debug/control

# 查看所有调试信息
cat /sys/kernel/debug/dynamic_debug/control | grep my_driver
```

#### 4. 使用strace跟踪系统调用

```bash
# 在目标板上跟踪insmod
strace -o trace.log insmod my-driver.ko

# 查看跟踪结果
cat trace.log
```

### 调试检查清单

#### 构建阶段
- [ ] 内核已正确编译
- [ ] 交叉编译工具链正确
- [ ] 设备树语法正确
- [ ] 源码文件无语法错误

#### 审查阶段
- [ ] 模块架构匹配（ARM）
- [ ] 符号表完整
- [ ] 设备树格式正确
- [ ] 无未解析的符号

#### 部署阶段
- [ ] 文件传输成功
- [ ] 文件权限正确
- [ ] 目标路径正确
- [ ] 设备树文件名匹配

#### 运行阶段
- [ ] 内核版本匹配
- [ ] 依赖模块已加载
- [ ] 设备树已加载
- [ ] compatible属性匹配

---
