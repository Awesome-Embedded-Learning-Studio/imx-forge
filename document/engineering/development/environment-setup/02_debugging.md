---
title: 调试环境
---

# 调试环境

gdb 多架构、gdbserver、VSCode 远程调试、串口工具。

### VSCode 配置

VSCode 的具体配置已拆到教程站的开发环境配置卷维护，这里只给入口：

- 远程开发（Windows 的 VSCode 连 WSL + 串口终端双通道）：[workflow/02](../../../tutorial/workflow/02_vscode_remote_ssh.md)
- 代码索引（clangd + compile_commands.json）：[workflow/04](../../../tutorial/workflow/04_clangd_cross_compile.md)
- 构建任务模板（tasks.json）：[workflow/05](../../../tutorial/workflow/05_tasks_json.md)
- 断点调试（gdbserver + launch.json）：[debug/01](../../../tutorial/debug/01_gdbserver_remote_debug.md)

最小可用组合：VSCode 连进 WSL 后装 clangd 扩展、把 C/C++ 扩展的 IntelliSense 设为 disabled，再拷一份 tasks.json 模板，编译与跳转就能一键化。

### 调试环境配置

#### 串口调试工具

##### minicom

安装：

```bash
sudo apt install minicom
```

配置：

```bash
sudo minicom -s
```

使用方法：

```bash
# 直接连接
minicom -D /dev/ttyUSB0 -b 115200

# 使用配置文件
minicom
```

快捷键：
- `Ctrl + A` 然后 `Z`：显示帮助菜单
- `Ctrl + A` 然后 `Q`：退出
- `Ctrl + A` 然后 `X`：重置并退出

##### USB 串口权限配置

避免每次都需要 sudo：

```bash
# 创建 udev 规则
sudo nano /etc/udev/rules.d/99-usb-serial.rules

# 添加以下内容：
SUBSYSTEM=="tty", ATTRS{idVendor}=="XXXX", ATTRS{idProduct}=="XXXX", MODE="0666"
# 或者简单粗暴：
KERNEL=="ttyUSB*", MODE="0666"
KERNEL=="ttyACM*", MODE="0666"

# 重新加载 udev 规则
sudo udevadm control --reload-rules
sudo udevadm trigger
```

#### TFTP 配置

##### 安装 TFTP 服务器

```bash
sudo apt install tftpd-hpa
```

##### 配置 TFTP

编辑配置文件：

```bash
sudo nano /etc/default/tftpd-hpa
```

修改为：

```
TFTP_USERNAME="tftp"
TFTP_DIRECTORY="/home/<username>/tftp"
TFTP_ADDRESS="0.0.0.0:69"
TFTP_OPTIONS="--secure --create"
```

创建 TFTP 目录：

```bash
mkdir -p ~/tftp
sudo chmod 777 ~/tftp
sudo chmod o+x ~  # 允许 tftp 用户进入你的 home 目录
```

重启 TFTP 服务：

```bash
sudo systemctl restart tftpd-hpa
sudo systemctl status tftpd-hpa
```

测试 TFTP：

```bash
# 创建测试文件
echo "Hello TFTP" > ~/tftp/test.txt

# 在本地测试
echo "get test.txt" | tftp 127.0.0.1
```

#### NFS 配置

##### 安装 NFS 服务器

```bash
sudo apt install nfs-kernel-server
```

##### 配置导出目录

编辑 `/etc/exports`：

```bash
sudo nano /etc/exports
```

添加：

```
/home/<username>/imx-forge/rootfs/nfs 192.168.60.0/24(rw,sync,no_subtree_check,no_root_squash)
```

应用配置：

```bash
sudo exportfs -ra
```

验证导出：

```bash
sudo exportfs -v
```

##### 配置固定端口（WSL2 必需）

编辑 `/etc/nfs.conf`：

```bash
sudo nano /etc/nfs.conf
```

添加：

```ini
[nfsd]
port=2049

[mountd]
port=20048

[lockd]
port=32803
udp-port=32769

[statd]
port=32765
```

重启 NFS 服务：

```bash
sudo systemctl restart nfs-server
```

#### 网络配置

##### WSL2 Mirrored 模式（推荐）

在 Windows 用户目录下创建 `.wslconfig`：

```ini
[wsl2]
networkingMode=mirrored
firewall=true
```

重启 WSL：

```powershell
wsl --shutdown
```

验证网络模式：

```bash
ip addr
# 应该能看到与 Windows 相同的网卡
```

##### Windows 防火墙配置

在管理员 PowerShell 中执行：

```powershell
# TFTP
New-NetFirewallRule -DisplayName "WSL TFTP" `
    -Direction Inbound -Protocol UDP -LocalPort 69 -Action Allow

# NFS
New-NetFirewallRule -DisplayName "NFS-TCP-111" -Direction Inbound -Protocol TCP -LocalPort 111 -Action Allow
New-NetFirewallRule -DisplayName "NFS-TCP-2049" -Direction Inbound -Protocol TCP -LocalPort 2049 -Action Allow
New-NetFirewallRule -DisplayName "NFS-mountd-20048" -Direction Inbound -Protocol TCP -LocalPort 20048 -Action Allow
New-NetFirewallRule -DisplayName "NFS-lockd-32803" -Direction Inbound -Protocol TCP -LocalPort 32803 -Action Allow
New-NetFirewallRule -DisplayName "NFS-statd-32765" -Direction Inbound -Protocol TCP -LocalPort 32765 -Action Allow
```

---

## 相关文档

- [环境搭建总览](./index.md)
- [安装依赖与工具链](./01_install.md) — 装什么、怎么装
- [调试环境](./02_debugging.md) — gdb、VSCode、串口
- [环境验证](./03_verify.md)
- [排错](./04_troubleshooting.md)
