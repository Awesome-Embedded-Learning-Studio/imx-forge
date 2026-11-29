---
title: copy_to_tftp.sh · 故障排除
---

# copy_to_tftp.sh · 故障排除

> 这是从 [copy_to_tftp.sh](../copy_to_tftp.sh.md) 拆出来的子页。常见报错、WSL 特有问题、调试技巧。

## 故障排除

### 常见错误

#### 错误 1：内核文件不存在

**现象**：

```
Error: Kernel not found at 'out/linux/arch/arm/boot/zImage'
```

**原因**：

- 内核尚未编译
- 编译失败
- 使用了错误的输出路径

**解决方法**：

1. 确认内核已编译：

```bash
ls -la out/linux/arch/arm/boot/zImage
```

2. 如果不存在，执行编译：

```bash
./scripts/build_helper/build-linux.sh
```

3. 检查编译是否成功：

```bash
ls -la out/linux/
```

应该能看到 `zImage`、`.config`、`System.map` 等文件。

#### 错误 2：设备树文件不存在

**现象**：

```
Error: DTB not found at 'out/linux/arch/arm/boot/dts/nxp/imx/imx6ull-aes.dtb'
```

**原因**：

- 设备树未编译
- 设备树名称不匹配
- 内核配置未启用该设备树

**解决方法**：

1. 检查已编译的设备树：

```bash
find out/linux -name "*.dtb" -type f
```

2. 查找正确的设备树名称：

```bash
ls out/linux/arch/arm/boot/dts/nxp/imx/
```

3. 使用实际的设备树路径：

```bash
./scripts/server_helper/copy_to_tftp.sh \
    --dts=out/linux/arch/arm/boot/dts/nxp/imx/实际名称.dtb
```

#### 错误 3：TFTP目录权限不足

**现象**：

```
Error: Failed to copy Kernel
```

或在 TFTP 日志中看到：

```
tftp: permission denied
```

**原因**：

- TFTP 目录权限不足
- 文件权限不足
- TFTP 服务用户无法访问

**解决方法**：

1. 修改目录权限：

```bash
chmod 777 ~/tftp
```

2. 确保用户 home 目录可进入：

```bash
sudo chmod o+x /home/$(whoami)
```

3. 修改已复制文件的权限：

```bash
chmod 777 ~/tftp/*
```

#### 错误 4：rsync 未安装

**现象**：

脚本仍然工作，但使用 `cp` 而不是 `rsync`。

**影响**：

- 每次都复制整个文件
- 无进度显示

**解决方法**：

安装 rsync：

```bash
sudo apt install rsync
```

**验证安装**：

```bash
which rsync
```

#### 错误 5：相对路径问题

**现象**：

```
Error: Kernel not found at 'out/linux/arch/arm/boot/zImage'
```

但文件确实存在。

**原因**：

- 从非项目根目录执行脚本
- 工作目录不正确

**解决方法**：

1. 确保从项目根目录执行：

```bash
cd /home/charliechen/imx-forge
./scripts/server_helper/copy_to_tftp.sh
```

2. 或使用绝对路径：

```bash
./scripts/server_helper/copy_to_tftp.sh \
    --kernel=$(pwd)/out/linux/arch/arm/boot/zImage
```

### WSL 特定问题

#### 问题 1：Windows 防火墙阻止 TFTP

**现象**：

U-Boot 中 TFTP 超时：

```
Loading: T T T T T T T T
Retry count exceeded; starting again
```

**原因**：

Windows 防火墙阻止 UDP 69 入站流量。

**解决方法**：

1. 在管理员 PowerShell 中添加规则：

```powershell
New-NetFirewallRule -DisplayName "WSL TFTP" `
                    -Direction Inbound `
                    -Protocol UDP `
                    -LocalPort 69 `
                    -Action Allow
```

2. 验证规则：

```powershell
Get-NetFirewallRule -DisplayName "WSL TFTP"
```

#### 问题 2：WSL2 NAT 模式网络隔离

**现象**：

- WSL 内部 TFTP 正常
- 开发板无法连接

**原因**：

WSL2 NAT 模式下，WSL 在独立网段。

**解决方法**：

1. 切换到 mirrored 模式

编辑 `C:\Users\<用户名>\.wslconfig`：

```ini
[wsl2]
networkingMode=mirrored
```

2. 重启 WSL：

```powershell
wsl --shutdown
wsl
```

3. 验证网络模式：

```bash
ip addr show | grep 192.168.60.1
```

应该能看到开发板网段的 IP。

#### 问题 3：TFTP 服务未启动

**现象**：

```
Error: Failed to copy Kernel
```

或连接被拒绝。

**解决方法**：

1. 检查服务状态：

```bash
sudo service tftpd-hpa status
```

2. 启动服务：

```bash
sudo service tftpd-hpa start
```

3. 验证监听端口：

```bash
sudo ss -ulnp | grep 69
```

应该看到：

```
UNCONN 0 0 192.168.60.1:69  0.0.0.0:*  users:(("in.tftpd",pid=xxx,fd=xxx))
```

### 调试技巧

#### 启用详细输出

使用 `cp -v`（rsync 不可用时自动启用）：

```bash
# 卸载 rsync 临时使用 cp
sudo apt remove rsync

# 执行脚本，会显示详细输出
./scripts/server_helper/copy_to_tftp.sh
```

#### 手动验证复制

```bash
# 手动复制内核
cp -v out/linux/arch/arm/boot/zImage ~/tftp/

# 验证文件存在
ls -la ~/tftp/zImage

# 验证文件大小
du -h out/linux/arch/arm/boot/zImage
du -h ~/tftp/zImage
```

#### 测试 TFTP 连接

**从WSL内部测试**：

```bash
# 安装客户端
sudo apt install tftp-hpa

# 测试
echo "get zImage" | tftp 192.168.60.1
ls -la zImage
```

**从开发板测试**：

```bash
=> tftp 0x80800000 zImage
```

#### 检查路径解析

```bash
# 在脚本中添加调试输出
echo "Kernel source: ${KERNEL}"
echo "Kernel dest: ${KERNEL_DST}"
echo "Working dir: $(pwd)"
echo "Home: ${HOME}"
```

## 相关文档

- [copy_to_tftp.sh](../copy_to_tftp.sh.md) — 回主页:概述、参数、用法
- [copy_to_tftp.sh · 执行流程与设计](./execution.md)
- [copy_to_tftp.sh · 扩展与最佳实践](./advanced.md)
