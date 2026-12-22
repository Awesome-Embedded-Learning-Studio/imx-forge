---
title: 第 20 章　远程登录与文件传输
---

# 第 20 章　远程登录与文件传输

SSH 让您在加密连接中登录另一台 Linux，`scp` 和 `sftp` 可以通过 SSH 传文件。本章把本机 `~/linux-lab/light` 的源码与输入文件送到您自己的另一套 Linux，在远端编译、运行，再取回输出。两端不必访问公网，也不要关闭防火墙或跳过主机身份检查。

## 确认两端和连接条件

本机是您输入 `ssh` 和 `scp` 的 Linux，远端是您拥有或获准使用的另一套 Linux。远端需要已有 SSH 服务、可登录的普通用户、`make` 和 C 编译器，且现有网络与防火墙策略允许本机访问 SSH。远端输入 `ip -br address` 可查看地址，`ss -ltn` 可查看监听端口。地址和端口以实际环境为准，不要把回环地址当成远端地址。

本机确认练习文件和客户端：

```bash
cd ~/linux-lab/light
ls Makefile main.c light.c light.h samples.txt build/light
command -v ssh
command -v scp
command -v sftp
```

如果工作副本还没有准备好，请按卷首说明复制仓库的 `examples/linux-lab/`。如果缺少客户端、远端服务或编译工具，先记录缺少的部分，并由您按环境说明准备。本章不要求安装软件或改变系统服务。WSL2 的地址和 Windows 地址可能不同，能从 WSL 发起连接也不代表另一台设备能主动访问 WSL。

## 核对主机身份并登录

SSH 首次连接会显示远端主机密钥指纹。请在远端的本地终端或可信串口上查看公钥指纹，例如远端使用 Ed25519 主机密钥时：

```bash
ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub -E sha256
```

如果文件不存在，请按远端 SSH 服务的实际配置查找正在使用的主机公钥，或向管理员核实。指纹必须通过可信的独立途径取得，不能只凭首次连接时的网络提示判断身份。

本机把下面的 `远端用户名`、`远端地址` 和端口替换为自己的实际值。示例端口 `22` 是 SSH 的常见默认值，您的环境可能不同：

```bash
ssh -p 22 远端用户名@远端地址
```

首次提示时，比较提示中的密钥类型和完整指纹，确认与可信途径获得的一致后才输入 `yes`。不一致或无法核实就输入 `no` 停止。SSH 通常把已接受的主机密钥记录在本机的 `~/.ssh/known_hosts`。以后若出现主机身份变化警告，先停止连接，通过可信途径确认设备和密钥变化的原因，不要直接删除记录或关闭检查。

随后按远端已有的密码或密钥认证方式登录。主机密钥用来核对远端身份，用户认证则决定您能否登录，两者不是一回事。登录后运行 `whoami` 和 `hostname`，确认当前用户和机器，再输入 `exit` 回到本机。不要把密码或私钥发给别人。

## 传源码，在远端重编译

![从本机发送源码和样本到远端，远端编译运行后把 result.txt 送回本机并保存为 remote-result.txt](./assets/20-remote-login-and-file-transfer/copy-directions.png)

两次 `scp` 都在本机执行。读命令时，找出带 `用户名@地址:` 的那一项。它在目的地的位置就是上传，在来源的位置就是下载。

本机创建本次使用的远端目录。命令中的 `-p` 指 SSH 端口，路径相对于远端用户家目录。为避免覆盖已有文件，请先确认远端没有名为 `light-transfer` 的目录，再执行创建命令。只有创建成功后，才执行传输命令：

```bash
ssh -p 22 远端用户名@远端地址 'mkdir light-transfer' &&
scp -P 22 Makefile main.c light.c light.h samples.txt 远端用户名@远端地址:light-transfer/
```

`scp` 的端口选项是大写 `-P`，与 `ssh` 不同。如果创建目录失败，检查是否已经存在，不要直接覆盖其中的文件。这里传送源码和输入文件，不传本机的 `build/light`。不同电脑的处理器架构、系统库可能不同，即使文件能复制，二进制程序也未必能在远端运行。

登录远端后，在远端终端执行：

```bash
cd ~/light-transfer
make
./build/light < samples.txt > result.txt
cat result.txt
```

对于仓库原始样本和默认阈值，预期依次是 `99 ON`、`100 OFF`、`120 OFF`。程序从标准输入读数，并把结果写入 `result.txt`。如果 `make` 失败，检查工具是否可用、文件是否都已传到远端，以及第一条报错。如果远端样本被修改，输出也会随之变化。

输入 `exit` 返回本机，再取回并比较：

```bash
scp -P 22 远端用户名@远端地址:light-transfer/result.txt ./remote-result.txt
./build/light < samples.txt > local-result.txt
diff -u local-result.txt remote-result.txt
```

`scp` 会覆盖同名目标文件，执行前先确认本机没有需要保留的 `remote-result.txt` 和 `local-result.txt`。`diff` 没有输出且退出状态为 0，表示这两份文本相同。它只比较结果，不能证明两边所有环境都相同。

## 用 sftp 交互传输

`sftp` 使用 SSH，适合先浏览目录再选择文件。本机连接时同样使用大写 `-P` 指定端口：

```bash
sftp -P 22 远端用户名@远端地址
```

连接后，在 `sftp>` 提示符输入：

```text
pwd
cd light-transfer
ls
lpwd
get result.txt sftp-result.txt
exit
```

`pwd` 和 `ls` 查看远端目录，`lpwd` 查看本机目录。`get` 把远端文件取到本机，`put` 则上传本机文件。取回前先确认本机目录没有需要保留的同名文件。连接时若主机身份警告或认证失败，按 SSH 的方式核对，不要绕过检查。

## 编辑器、TFTP 和 NFS 的位置

如果您已有 VS Code 和 Remote - SSH 扩展，可以通过扩展连接同一个已核实的 SSH 主机，再打开远端的 `~/light-transfer`。编辑器里的终端通常运行在远端，保存的文件也在远端。连接前仍需核对主机指纹，扩展可能需要远端具备相应组件，受网络和环境限制时不必强行完成。本章不要求安装扩展。

TFTP 是简单文件传输协议，某些开发板的 U-Boot 可以在 Linux 启动前用它下载镜像。它通常没有加密和用户认证，只适合受控的隔离环境。NFS 是网络文件系统，允许客户端挂载并访问远端共享目录，常用于开发环境共享文件或某些网络根文件系统。两者用途不同，也不能自动继承 SSH 的身份核对和加密保护。本章只认识用途，不架设服务或开放端口。

## 串口、SSH 和本地替代练习

串口可以在网络尚未配置、甚至 Linux 尚未启动时提供启动日志或控制台，具体取决于板端配置。SSH 需要目标系统的网络和 SSH 服务可用。两者可以互相配合，例如从可信串口查看地址和主机公钥指纹，再用 SSH 登录。

没有第二套 Linux 时，可以只在本机练习复制、编译与比较，不需要启动 SSH 服务：

```bash
cd ~/linux-lab/light
mkdir ~/linux-lab/light-local-copy &&
  cp Makefile main.c light.c light.h samples.txt ~/linux-lab/light-local-copy/ &&
  cd ~/linux-lab/light-local-copy &&
  make && ./build/light < samples.txt > result.txt && cat result.txt
```

如果创建目录失败，请停下来检查。如果目录已经存在，先检查其中内容并选择一个新目录，避免覆盖文件。这个练习能验证文件清单、编译和输入输出流程，不能验证远端主机身份、SSH 认证、网络传输、防火墙或不同架构上的运行情况。

1. 解释第一次连接时，为什么要从可信的独立途径核对主机指纹。遇到身份变化警告时应做什么？
2. 在自己的两套环境完成传输和结果比较，或者完成本地替代练习。记录您实际完成了哪一种，以及哪些环节没有验证。
3. 用自己的话比较 `scp`、`sftp`、TFTP、NFS 的用途，并说明在网络未配置时串口能提供什么帮助。
