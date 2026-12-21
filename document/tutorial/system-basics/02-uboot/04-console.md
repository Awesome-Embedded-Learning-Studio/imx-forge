# 认识 U-Boot 命令行

您刚才在[入口实验](03-boot-media.md)里运行的程序只会原地跳转。咱们把它换成 U-Boot，看看咱们能不能在 Linux 启动之前停下来，查到虚拟板的内存和串口地址。

## 给虚拟板编一个 U-Boot

请您在开发电脑上打开[第一卷的实验目录说明](../01-system/06-first-boot.md)，核对一下 `LAB_OUT` 和 `CROSS_COMPILE` 的值。下面假定您还在仓库根目录，并且已经有了 `zImage` 和 `initramfs.cpio.gz`。如果重新开了终端，请恢复您当时的工具链设置。

```bash
ls -lh "$LAB_OUT/zImage" "$LAB_OUT/initramfs.cpio.gz"
"${CROSS_COMPILE}gcc" --version
```

Ubuntu 或 Debian 上除了第一卷的依赖，您还可以用下面的命令补齐编译工具和磁盘工具。笔者在开发电脑上用的是 OpenSSL 3 的开发库。如果您的发行版同时装有 OpenSSL 4 和 3，脚本会在 `/usr/lib/openssl-3/pkgconfig` 存在时改用它来找构建所需的库。

```bash
sudo apt install pkg-config libgnutls28-dev python3-dev python3-setuptools \
    python3-pyelftools swig device-tree-compiler uuid-dev fdisk e2fsprogs
git submodule update --init --depth 1 third_party/uboot-mainline
git submodule status third_party/uboot-mainline
bash examples/system-basics/uboot.sh build
```

咱们用的 U-Boot 是 v2026.10，提交号开头的几位是 `5508406582f6`。您在[上游构建说明](https://github.com/u-boot/u-boot/blob/v2026.10/doc/board/emulation/qemu-arm.rst#L94-L111)里会看到名字很接近的两个目标：

```text
For ARM:     make qemu_arm_defconfig
For AArch64: make qemu_arm64_defconfig
```

上一卷咱们选的是 32 位 Cortex-A15，所以脚本用 `qemu_arm_defconfig` 生成初始配置。`make` 的 `O=` 指定了输出目录，您可以在 `$LAB_OUT/uboot` 里找到 `u-boot.bin`。它跟给 i.MX6ULL 做的带 IVT 头的文件不能互换。

## 在倒计时里按一下空格

```bash
bash examples/system-basics/uboot.sh disk
bash examples/system-basics/uboot.sh console
```

`disk` 把内核和程序包复制到了新建的虚拟磁盘里，下次执行会替换实验目录里的 `boot.img`。`console` 启动的是 QEMU，用 `-bios` 装入咱们编的 U-Boot。磁盘是按只读方式接入的，您不需要写任何实际的存储设备。

请您看到 `Hit any key to stop autoboot` 时按一下空格。笔者把串口里能辨认启动阶段的几行摘了出来：

```text
DRAM:  256 MiB
*** Warning - bad CRC, using default environment
Hit any key to stop autoboot: 2
=>
```

咱们启动时没有给虚拟 Flash 准备保存过的环境变量。`using default environment` 表明这次使用了默认配置。这样的警告跟 Linux 能不能读到磁盘上的文件是两回事。如果错过了倒计时，您可以按 `Ctrl+A` 再松开，接着用 `X` 退出当前的虚拟机，重新运行一遍 `console` 的命令。

## 用两处地址认出虚拟板

下面的命令请您在 `=>` 后面逐条输入。您不要连提示符一起复制，也不用回到电脑的终端。

```text
version
bdinfo
help bootz
```

`version` 能告诉您当前运行的 U-Boot 是哪一版。`bdinfo` 显示了引导程序知道的板级信息。请您在输出中找内存那一组和串口地址，笔者摘出的字段如下：

```text
DRAM bank   = 0x00000000
-> start    = 0x40000000
-> size     = 0x10000000
Build       = 32-bit
serial addr = 0x09000000
```

如果您把 `size` 当成内存的结束地址，看到的就会是一个比起点还小的数。咱们把它当字节数算一遍，正好是第一卷从设备树中读到的 256 MiB。串口的 `0x09000000` 也跟 [Linux 的 PL011 记录](02-program.md)对上了。现在连内核的影子都还没进内存，您却已经能从串口读到硬件信息了。

`help bootz` 是问当前程序是否提供启动 `zImage` 的命令。笔者看到的第一行是 `bootz - boot Linux zImage image from memory`。其中的 `from memory` 给咱们留了下一步：让 U-Boot [从虚拟磁盘把文件读进内存](05-load.md)。请您保留现在的 `=>` 提示符。
