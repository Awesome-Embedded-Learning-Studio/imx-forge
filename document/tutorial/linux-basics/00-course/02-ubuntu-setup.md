---
title: 第 2 章　给自己准备一套 Linux 环境
---

# 第 2 章　给自己准备一套 Linux 环境

## 选一条适合自己的路

后面的练习需要一个能运行 Linux 命令、保存文件并编译 C 程序的环境。您不需要开发板，也不用为了入门格式化电脑。

如果您的电脑已经安装 Ubuntu，可以直接打开终端，从本章「确认当前用户」开始。原生 Linux 直接运行在电脑硬件上。双系统让 Windows 和 Linux 分别安装，开机时选择其中一个，但需要处理磁盘分区和启动设置。本章不带您修改分区。

想用完整的 Ubuntu 桌面，又不想切换系统，可以在现有系统中创建一台虚拟机。按[虚拟机安装 Ubuntu](../01-environment/ch02-vm.md)准备虚拟磁盘、内存和 Ubuntu 24.04 安装镜像。安装完从虚拟磁盘启动，打开 Ubuntu 桌面里的终端，回到本章「确认当前用户」。USB 设备和网络共享等用到时再配。

如果您使用 Windows 10 或 Windows 11，本章以 WSL2 安装 Ubuntu 24.04 为主线。WSL 是 Windows 提供的 Linux 运行环境，WSL2 使用 Linux 内核运行发行版，您可以在 Windows 中打开 Ubuntu 终端。它适合本卷的命令行和编译练习，但以后连接 USB 设备或让开发板访问 Linux 服务时，还要按实际场景检查连接方式。

## 在 Windows 安装 Ubuntu

安装需要联网、管理员权限、足够的磁盘空间，以及支持并启用虚拟化的电脑。保存手头工作，因为启用 Windows 功能后可能需要重启。按 `Win + R`，输入 `winver` 查看系统版本。微软的 [WSL 安装说明](https://learn.microsoft.com/zh-cn/windows/wsl/install)列出了支持的 Windows 版本和安装条件。如果是受单位管理的电脑，请先确认您有安装权限。

在开始菜单中找到 Windows 终端或 PowerShell，选择「以管理员身份运行」。在 **Windows 的 PowerShell** 中查看可安装的发行版：

```powershell
wsl --list --online
```

![PowerShell 的在线发行版列表中，NAME 列有 Ubuntu-24.04，右边的完整名称是 Ubuntu 24.04 LTS](../../contrib/image/wsl_list_online.png)

看左边的 `NAME` 列，找到 `Ubuntu-24.04`。右边的 `Ubuntu 24.04 LTS` 是给人读的全名。安装命令用左边的名字：

```powershell
wsl --install -d Ubuntu-24.04
```

如果提示重启，保存工作后重启，再从开始菜单打开 Ubuntu 24.04，按提示完成初始化。若该发行版已经安装，无需再次安装，可以直接打开它。

如果 `wsl` 命令不可用或安装报错，请记下完整错误，核对 Windows 版本、联网和管理员权限，并按微软安装说明检查虚拟机平台与固件中的虚拟化设置。固件设置界面因电脑而异，不要照着其他机型随意更改。下载失败时先检查网络或单位策略，再重试，别删除已有的发行版来解决安装问题。

## 确认当前用户

第一次打开 Ubuntu 时，按提示创建 Linux 用户名和密码。用户名可用容易识别的小写英文字母，例如 `dev`。Linux 用户名不必和 Windows 用户名相同。输入密码时屏幕通常不显示字符或星号，这是正常现象，输入完按回车，再按提示输入一次。

进入 Ubuntu 后会看到一行等待输入的提示符。以下命令在 **Ubuntu 终端**中执行，不要输入提示符中的 `$`：

```sh
whoami
pwd
cat /etc/os-release
```

`whoami` 显示当前用户名，`pwd` 显示当前所在目录。刚登录时通常在个人目录，路径一般是 `/home/用户名`。最后一条显示发行版信息，请确认其中的 `VERSION_ID` 是 `24.04`。您的用户名和显示内容会与别人不同。若版本不是 24.04，先检查打开的是不是刚才安装的发行版，不要直接修改版本文件。

以后可以从开始菜单打开 Ubuntu，或者在 PowerShell 中输入 `wsl -d Ubuntu-24.04`。在 Ubuntu 中输入 `exit` 可退出当前终端会话。忘记密码时，请参考微软 WSL 文档中的密码重置步骤，先确认发行版和用户名，避免操作错环境。

## 准备基础软件

Ubuntu 使用 APT 管理软件包。先更新软件包列表，再安装编译工具和 Git。依次在 Ubuntu 终端执行：

```sh
sudo apt update
sudo apt install build-essential git nano file less wget xz-utils
```

`sudo` 会临时以管理员权限运行后面的命令，通常要求输入刚创建的 **Linux 用户密码**，输入时同样不显示字符。`build-essential` 包含 GCC、`make` 等常用编译工具，Git 用于管理源码版本。安装时若询问是否继续，请检查列出的操作，再输入 `y` 并回车。

这里安装的 GCC 默认面向当前 Ubuntu 的运行环境。它适合在电脑上练习 C，但不代表生成的程序就能在开发板上运行。后面需要为板子编译时，再按目标处理器和系统准备对应的工具链。

接着检查程序能否启动：

```sh
gcc --version
make --version
git --version
```

![在 Bash 中检查 GCC、Make 和 Git，三条命令都显示了版本号](./assets/02-ubuntu-setup/tool-versions.png)

截图里给前两条命令加了 `| head -n 1`，只看第一行。您直接运行上面的命令，还会看到版权说明。截图来自 Arch Linux，Ubuntu 的 GCC 版本行通常还带有 `Ubuntu` 字样。

每条命令都应显示版本信息，具体版本号可能不同。如果出现 `command not found`，检查刚才的安装是否成功结束。如果 `apt update` 报下载或域名解析错误，先检查 Windows 和 Ubuntu 的网络连接，记下报错，再重试。不要因为下载慢就随意复制来历不明的换源命令。密码不对时重新输入 Linux 密码，确认大小写和键盘布局，不要把密码发给他人。

## 在两个系统之间找到文件

先在 Ubuntu 的个人目录下准备一个练习目录：

```sh
mkdir -p ~/linux-lab
cd ~/linux-lab
pwd
```

`~` 代表当前用户的个人目录，`mkdir -p` 在目录不存在时创建它，`cd` 切换目录。最后一行应显示以 `/home/您的用户名/linux-lab` 结尾的路径。在 Ubuntu 中编译的项目，建议放在个人目录下，避免大量文件操作跨越 Windows 文件系统时可能出现的性能损耗。

WSL 通常会把 Windows 的 C 盘提供在 `/mnt/c`。在 Ubuntu 中输入 `ls /mnt/c`，可以查看 C 盘根目录。如果这里不存在，可能是自动挂载设置不同，请检查 WSL 配置，不要自行创建目录后就以为它已经连接到 C 盘。

反过来，在 WSL 的 Ubuntu 终端中输入 `explorer.exe .`，Windows 文件资源管理器会尝试打开当前 Linux 目录。这里的点表示当前目录。也可在资源管理器地址栏输入 `\\wsl.localhost`，再选择实际的发行版。用户名可能不同，别把 Linux 的用户名直接当作 Windows 用户目录名。跨系统复制文件前先确认源和目的地，避免覆盖已有文件。

## 最后做一次自查

使用 WSL 的读者要核对两个版本号。Ubuntu 里的 `VERSION_ID` 表示发行版本，例如 `24.04`。PowerShell 中接下来要查的 `VERSION` 则说明 Ubuntu 在哪一代 WSL 上运行。使用原生 Ubuntu 或虚拟机的读者可以跳过 PowerShell 这一步。

在 Windows 的 PowerShell 中执行 `wsl --list --verbose`，找到 `Ubuntu-24.04`，确认 `VERSION` 列为 `2`。如果是 `1`，请先备份重要数据并参考微软文档转换该发行版，不要把设置默认版本误认为已经转换了现有发行版。

![PowerShell 中 wsl -l -v 显示 Ubuntu-24.04 已停止运行，VERSION 为 2](../../contrib/image/wsl_l_v.png)

图里用的是简写 `wsl -l -v`。星号标出默认发行版，这台电脑上是 `Ubuntu-26.04`。往下找 `Ubuntu-24.04`，这一行的 `Stopped` 只表示它当前没有运行。两张 PowerShell 截图取自[WSL2 加 VS Code 环境搭建](../../contrib/01-wsl2-environment.md)。

回到 Ubuntu，依次运行 `whoami`、`pwd` 和 `gcc --version`。请记下用户名、工作目录和编译器版本，也标明这些命令是在 Ubuntu 中执行的。如果找不到刚才创建的目录，可以输入 `cd ~/linux-lab` 再运行 `pwd`。若提示目录不存在，确认当前登录用户，再重新执行前面的 `mkdir -p`。

动手题：在 `~/linux-lab` 下创建名为 `notes` 的目录，进入它，用 `pwd` 检查位置，再用 `explorer.exe .` 在 Windows 中查看。如果您使用原生 Linux 或虚拟机，完成目录操作即可。第 4 章还会回到这个目录。
