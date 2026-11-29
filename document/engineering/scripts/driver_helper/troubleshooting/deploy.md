---
title: 驱动排错 · 部署与加载错误
---

# 驱动排错 · 部署与加载错误


> 这是从 [驱动排错手册](../troubleshooting.md) 拆出来的子页。

## 部署错误

### 错误类型1：目标目录不存在

**错误现象**：
```bash
[ERROR] 目录不存在: /srv/tftp
```

**可能原因**：
- TFTP服务器未配置
- NFS目录未创建
- 配置文件中的路径不正确

**解决步骤**：

1. **检查配置文件**
```bash
cat scripts/driver_helper/driver_helper.conf

# 查看路径配置
# TFTP_DIR="${HOME}/tftp"
# NFS_DIR="rootfs/nfs"
```

2. **创建目标目录**
```bash
# 创建TFTP目录
mkdir -p ~/tftp

# 创建NFS目录
mkdir -p rootfs/nfs
```

3. **更新配置文件**
```bash
# 编辑配置文件
vim scripts/driver_helper/driver_helper.conf

# 修改路径
TFTP_DIR="/你的实际/tftp/路径"
NFS_DIR="/你的实际/nfs/路径"
```

4. **配置TFTP服务器（如果需要）**
```bash
# 安装TFTP服务器
sudo apt-get install tftpd-hpa

# 配置TFTP
sudo vim /etc/default/tftpd-hpa
# 修改TFTP_DIRECTORY为你的路径

# 重启服务
sudo systemctl restart tftpd-hpa
```

**预防措施**：
- ✅ 首次使用前，先配置好部署目标
- ✅ 在项目README中明确说明部署路径要求
- ✅ 提供自动化配置脚本

---

### 错误类型2：权限不足

**错误现象**：
```bash
cp: 无法创建普通文件'/srv/tftp/imx6ull-aes.dtb': 权限不够
```

**可能原因**：
- 目标目录需要root权限
- 当前用户不在正确的组中
- 文件系统权限设置不当

**解决步骤**：

1. **使用sudo部署**
```bash
# 方法1：使用sudo
sudo ./scripts/driver_helper/deploy_driver.sh \
  out/driver_artifacts/example-driver/alpha-board \
  --target=tftp
```

2. **修改目录权限**
```bash
# 修改目录所有者
sudo chown -R $USER:$USER ~/tftp
sudo chown -R $USER:$USER rootfs/nfs

# 或者添加写权限
chmod o+w /srv/tftp
```

3. **将用户添加到正确的组**
```bash
# 将用户添加到tftp组（如果存在）
sudo usermod -a -G tftp $USER

# 重新登录以使组权限生效
```

**预防措施**：
- ✅ 在用户目录下创建部署目录（避免权限问题）
- ✅ 使用适当的组权限设置
- ✅ 在配置脚本中检查并设置权限

---

### 错误类型3：SSH连接失败

**错误现象**：
```bash
[ERROR] 无法连接到 user@remote-host
ssh: connect to host remote-host port 22: Connection refused
```

**可能原因**：
- 远程主机未启动
- SSH服务未运行
- 网络连接问题
- 主机名或端口配置错误

**解决步骤**：

1. **测试网络连接**
```bash
# 测试主机是否可达
ping remote-host

# 测试SSH端口
telnet remote-host 22
nc -zv remote-host 22
```

2. **检查SSH配置**
```bash
# 检查本地SSH配置
cat ~/.ssh/config

# 测试SSH连接
ssh -v user@remote-host
```

3. **配置SSH密钥认证**
```bash
# 生成SSH密钥（如果还没有）
ssh-keygen -t rsa -b 4096

# 复制公钥到远程主机
ssh-copy-id user@remote-host

# 测试免密登录
ssh user@remote-host
```

4. **检查远程主机SSH服务**
```bash
# 在远程主机上
sudo systemctl status ssh
sudo systemctl start ssh
```

**预防措施**：
- ✅ 使用SSH配置文件管理主机信息
- ✅ 配置SSH密钥认证，避免密码输入
- ✅ 在部署脚本中添加连接超时和重试机制

---

## 加载错误

### 错误类型1：内核版本不匹配

**错误现象**：
```bash
insmod: ERROR: could not insert module fake_driver.ko: Invalid module format
# 或
dmesg显示: version magic 'X.Y.Z' should be 'A.B.C'
```

**可能原因**：
- 驱动编译时使用的内核与运行时内核不同
- 内核配置不匹配

**解决步骤**：

1. **检查内核版本**
```bash
# 在目标板上检查运行时内核版本
uname -r

# 在开发机上检查驱动编译的内核版本
modinfo fake_driver.ko | grep vermagic
```

2. **使用正确的内核重新编译**
```bash
# 如果目标板使用mainline内核
./scripts/driver_helper/build_driver.sh example-driver --kernel=mainline

# 如果目标板使用imx内核
./scripts/driver_helper/build_driver.sh example-driver
```

3. **确保内核配置一致**
```bash
# 检查目标板的内核配置
zcat /proc/config.gz > /tmp/target.config
# 或
cat /boot/config-$(uname -r) > /tmp/target.config

# 与编译用的配置比较
diff out/linux/.config /tmp/target.config
```

**预防措施**：
- ✅ 文档中明确说明目标板使用的内核类型
- ✅ 在驱动产物中包含内核版本信息
- ✅ 使用版本化的输出目录

---

### 错误类型2：缺少符号依赖

**错误现象**：
```bash
insmod: ERROR: could not insert module fake_driver.ko: Unknown symbol
# dmesg显示: Unknown symbol function_name (err -2)
```

**可能原因**：
- 驱动依赖的内核符号不存在
- 内核配置缺少必要的选项
- 驱动需要的其他模块未加载

**解决步骤**：

1. **查看缺失的符号**
```bash
# 查看模块依赖
modprobe --show-depends fake_driver.ko

# 查看模块需要的符号
nm fake_driver.ko | grep ' U '

# 查看内核提供的符号
cat /proc/kallsyms
```

2. **检查内核配置**
```bash
# 查看当前内核配置
cat out/linux/.config | grep 相关配置项

# 查看目标板内核配置
zcat /proc/config.gz | grep 相关配置项
```

3. **加载依赖模块**
```bash
# 查看需要哪些模块
modprobe --show-depends fake_driver.ko

# 先加载依赖模块
sudo modprobe dependency_module

# 再加载目标模块
sudo insmod fake_driver.ko
```

4. **重新配置内核**
```bash
# 如果缺少内核功能，需要重新配置内核
cd third_party/linux-mainline/
make O=../../out/linux \
  ARCH=arm \
  CROSS_COMPILE=arm-none-linux-gnueabihf- \
  menuconfig

# 找到并启用需要的选项
# 保存后重新编译内核
make O=../../out/linux \
  ARCH=arm \
  CROSS_COMPILE=arm-none-linux-gnueabihf- \
  -j$(nproc)
```

**预防措施**：
- ✅ 驱动文档中说明依赖的内核功能
- ✅ 使用Kconfig标记依赖关系
- ✅ 提供最小内核配置参考

---

### 错误类型3：权限不足

**错误现象**：
```bash
insmod: ERROR: could not insert module fake_driver.ko: Permission denied
```

**可能原因**：
- 当前用户没有root权限
- CAP_SYS_MODULE权限缺失

**解决步骤**：

1. **使用sudo**
```bash
sudo insmod fake_driver.ko
```

2. **检查文件权限**
```bash
# 确保模块文件可读
ls -l fake_driver.ko
# 应该是 -rw-r--r--

# 如果需要，修改权限
chmod 644 fake_driver.ko
```

3. **配置权限（不推荐用于生产环境）**
```bash
# 允许非root用户加载模块（危险！）
# 仅用于开发环境
sudo chmod 666 /dev/mem
sudo setfacl -m u:username:rw /sys/module/
```

**预防措施**：
- ✅ 文档中明确说明需要root权限
- ✅ 在脚本中检查权限并给出提示
- ✅ 提供sudo配置示例

---
