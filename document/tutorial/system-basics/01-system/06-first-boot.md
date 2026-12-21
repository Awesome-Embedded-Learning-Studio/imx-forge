# 第一次用 QEMU 启动 Linux

您在[单片机工程](01-firmware.md)里给输入 `120` 算过两次结果。现在咱们把同一个问题交给一块虚拟的 ARM 板。等 Linux 运行了咱们写的 C 程序，您就能在电脑上看到它的进程号和亮灭决定。接下来咱们只改阈值：到底换掉哪个文件才能让结果跟着变？

## 开一个 Linux 终端

请您在开发电脑的 Linux 或 WSL2 里动手。笔者用的是 `qemu-system-arm` 11.1.4、Arm GNU Toolchain 14.3.Rel1 和仓库配套的 Linux 7.2.9。您不需要开发板、Docker 或现成的 SD 卡镜像。下面给的是 Ubuntu 或 Debian 上的依赖安装命令，其他发行版的包名可能有差别。

```bash
sudo apt update
sudo apt install git build-essential bc bison flex libssl-dev libelf-dev \
    gzip cpio gcc-arm-linux-gnueabihf libc6-dev-armhf-cross qemu-system-arm
```

咱们要编译的是给 ARM Linux 用的程序。通过上面的软件包安装时，请您在同一个终端指定工具名前缀。末尾的短横线也得保留，因为脚本会在前缀的后面接上 `gcc` 等工具名。

```bash
export CROSS_COMPILE=arm-linux-gnueabihf-
```

如果您装的是 Arm 官方工具链，可以改用下面的设置。[工具链教程](../../start/01_start_from_toolchain.md)演示的是 15.2，笔者在这里实测的是 14.3，两者用的安装路径和命令前缀相同。单片机工程里常用的 `arm-none-eabi-gcc` 不带这里要用的 Linux 运行库。

```bash
export PATH=/opt/arm-gnu-toolchain/bin:$PATH
export CROSS_COMPILE=arm-none-linux-gnueabihf-
```

准备源码之前请您确认编译器和模拟器都能显示版本。如果您需要新开终端，记得恢复上面选好的环境变量。

```bash
"${CROSS_COMPILE}gcc" --version
qemu-system-arm --version
```

## 把内核和自己的程序分开准备

如果您还没下载仓库，就在自己的家目录里执行下面两行。已经有源码的读者请在终端进入自己的 `imx-forge` 根目录，直接从下载内核的命令开始。

```bash
git clone https://github.com/Awesome-Embedded-Learning-Studio/imx-forge.git
cd imx-forge
```

这次咱们只取内核子模块，也就是主仓指定的那版 Linux 源码。您可以用 `git submodule status` 对照版本，笔者这次的提交号以 `5fce161649b4` 开头。请您给源码和编译结果留出足够的磁盘空间。

```bash
git submodule update --init --depth 1 third_party/linux_mainline
git submodule status third_party/linux_mainline
export LAB_OUT="$HOME/imx-virt-lab"
bash examples/system-basics/lab.sh kernel
```

`kernel` 步骤会重写 `LAB_OUT` 下面的 `linux/.config`，所以请您使用专门的实验目录，选一个不含空格的路径。咱们在 [virt.config](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/virt.config) 里选用了虚拟板和它的串口驱动，其余的配置由内核构建系统补全。这样就不用改动您原来给 i.MX6ULL 编的内核。编译完成的标志是实验目录里有了 `zImage`。

```bash
ls -lh "$LAB_OUT/zImage"
bash examples/system-basics/lab.sh pack
gzip -dc "$LAB_OUT/initramfs.cpio.gz" | cpio -it
```

`pack` 做的是另一件事。咱们把 [init.c](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/init.c) 编成了一个 ARM 程序。这里用了静态链接，程序需要的 C 库代码已经跟它放在一起了。咱们用 `gzip` 解压文件包，竖线把解压的结果送给 `cpio` 列出里面的名字。您应该能在清单里找到以下内容：

| 包里的路径 | 用途 |
|---|---|
| `dev` | 存放设备文件的目录 |
| `dev/console` | 内核给第一个进程准备标准输入输出时用的控制台设备 |
| `init` | 咱们刚编好的程序 |

请您留意清单里缺了什么。连解释命令的 `sh` 都没有，咱们怎么把 `120` 交给程序？

## 用内核命令行给程序送一个数

```bash
bash examples/system-basics/lab.sh run 120
```

咱们用的是 QEMU 的通用 ARM 虚拟板 `virt`。笔者从串口记录里摘了下面几行，中间省略了其他驱动的输出。

```text
OF: fdt: Machine model: linux,dummy-virt
Kernel command line: console=ttyAMA0 rdinit=/init -- 120
Unpacking initramfs...
Run /init as init process
/init: pid=1 sample=120 light=off
reboot: Power down
```

您现在应该已经回到了电脑的命令行。如果想知道 `120` 走的是哪条路，可以在同一个终端直接运行下面的命令。它和[实验脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/lab.sh)的 `run 120` 用相同的启动参数。

```bash
qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
    -kernel "$LAB_OUT/zImage" -initrd "$LAB_OUT/initramfs.cpio.gz" \
    -append 'console=ttyAMA0 rdinit=/init -- 120'
```

`-kernel` 和 `-initrd` 后面跟的是开发电脑上的文件名。`-append` 后面整串文字才是咱们交给内核的启动参数。`console=ttyAMA0` 选了虚拟板的串口，`rdinit=/init` 指定了要从内存文件系统里运行的程序。您看最后的 `--`，它把 `120` 留给了谁？

请您翻到内核文档 [The kernel’s command-line parameters](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/admin-guide/kernel-parameters.rst#L14-L18) 开头，咱们读原文的最后一句：

```text
Everything after "``--``" is passed as an argument to init.
```

文档里成对的反引号是排版标记。您在命令里只需要写两个短横线。`after` 指的是短横线后面的部分，`argument to init` 说的是程序的命令行参数。咱们让内核启动了 `/init`，所以 C 程序从 `argv[1]` 读到的是字符串 `120`。程序用 `strtoul` 把它转成了数字，才交给咱们写的 `light_on` 去比较。

如果您把命令末尾的 `120` 换成 `99`，哪一行的结果应该跟着变？不想反复敲长命令的话，咱们也可以用配套的检查脚本。脚本用不同的数字启动三次虚拟机，每次都要找到程序自己打印的结果和关机记录。

```bash
bash examples/system-basics/check.sh
```

```text
/init: pid=1 sample=99 light=on
/init: pid=1 sample=100 light=off
/init: pid=1 sample=120 light=off
```

## 改了源码却没换包

现在请您打开 `examples/system-basics/init.c`，把函数里的 `sample < 100` 改成 `sample < 150`。保存后咱们故意省略编译步骤，直接运行原来的包。您能从输出里看出它还在用哪个阈值吗？

```bash
bash examples/system-basics/lab.sh run 120
```

源码变了，但虚拟机读到的还是旧包。接下来咱们只重新编译程序并打包，继续用刚才的内核和同一个输入。

```bash
bash examples/system-basics/lab.sh pack
bash examples/system-basics/lab.sh run 120
```

笔者换包后看到的结果是：

```text
/init: pid=1 sample=120 light=on
```

您可以把阈值改回 `100`，再运行 `pack` 和 `check.sh` 恢复原来的实验。这里咱们验证的只是 C 程序的决定，虚拟机没接开发板上的光照传感器或 LED。

如果您需要手动退出虚拟机，按了 `Ctrl+A` 并松开后再按 `X`。把退出前的串口内容留好，下一篇咱们就拿一次失败的启动来[读自己的第一份启动日志](07-boot-log.md)。
