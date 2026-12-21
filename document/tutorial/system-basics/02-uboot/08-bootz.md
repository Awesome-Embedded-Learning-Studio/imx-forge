# U-Boot 怎样启动 Linux

咱们已经知道内存里 `0x42000000` 开始的是 [ARM 的 zImage](07-images.md)。请您暂时别执行启动命令。笔者想请您把内核、程序包、设备树的地址分别写下来，顺便在程序包的地址旁边留一格，写它的长度。

## 用实际的内存布局读命令手册

如果您已经退出了虚拟机，您可以到[完整引导实验](10-manual-boot.md)里重新装入文件。咱们继续使用[读取文件](05-load.md)时的地址，在 `=>` 后面核对手边的变量。

```text
env print rdsize fdt_addr bootargs
help bootz
```

请您对照 [bootz 文档的用法和参数说明](https://github.com/u-boot/u-boot/blob/v2026.10/doc/usage/cmd/bootz.rst#L14-L34)，把方括号理解成可省略的部分。实际输入的时候，咱们不用敲尖括号和方括号。

```text
bootz [<addr> [<initrd>[:<size>]] [<fdt>]]
```

| 位置 | 本次实验填什么 | 从哪里得到 |
|---|---|---|
| `addr` | `42000000` | 读 `zImage` 时指定的目标地址 |
| `initrd` | `46000000` | 读 `initramfs.cpio.gz` 时指定的目标地址 |
| `size` | `${rdsize}` | 读完程序包就保存下来的十六进制字节数 |
| `fdt` | `${fdt_addr}` | QEMU 交给 U-Boot 的设备树地址 |

您可能会问，既然里外写的都是方括号，干脆不写长度行不行呢？请读 `size` 下面的原文：

```text
This parameter must be specified for raw initial RAM disks.
```

咱们直接拿 gzip 压缩的 cpio 文件包给 U-Boot，没有另外给它加上标明长度的 U-Boot 镜像头。这就是这里要按 `raw` 处理的情形。地址只告诉它文件从哪里开始，您还得告诉它应该把多少字节交给内核。可选的语法遇到具体的文件格式，长度就有了明确的要求。

## 不带程序包的时候怎么写

假定您换了一套已经在磁盘里装好根文件系统的实验，内核是可以直接挂载它的，可咱们仍然需要传设备树。手册对 `initrd` 有一句专门的说明：

```text
Use '-' to boot a kernel with a device tree but without an initial RAM disk.
```

如果您只给两个地址，程序就会把第二个地址按 `initrd` 的位置解释。写成 `bootz 42000000 - ${fdt_addr}` 才保留了设备树的位置。咱们这次的 `/init` 还在程序包里，所以不用这个变式。

## 哪些地址会变

这次真正要用的命令如下。您如果还想对照源码，可以把命令留到[手动引导](10-manual-boot.md)的时候再执行。启动成功后就不会回到现在的提示符了。

```text
bootz 42000000 46000000:${rdsize} ${fdt_addr}
```

在笔者的串口记录里，咱们看到开头指定的地址与最后显示出来的地址并不完全相同：

```text
Kernel image @ 0x42000000 [ 0x000000 - 0x26bf58 ]
## Flattened Device Tree blob at 40000000
   Booting using the fdt blob at 0x40000000
Working FDT set to 40000000
   Loading Ramdisk to 4d43c000, end 4d560028 ... OK
   Loading Device Tree to 4d339000, end 4d43bfff ... OK
Working FDT set to 4d339000
```

`Loading Device Tree to` 说明 U-Boot 又挪了一次设备树。咱们给 `bootz` 的是原来的位置，真正交给内核时要用移动后的地址。您可以再算一次 `0x4d560028 - 0x4d43c000`，结果是 `0x124028`，正好对应笔者读完程序包时保存的 `rdsize`。换了编译版本，您就用自己日志里的数字算。

等到处理器开始执行内核的指令，谁把最后的设备树地址装进了 `r2`？咱们到[交接代码](09-handoff.md)里看看。
