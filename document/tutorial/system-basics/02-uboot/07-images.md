# 内核镜像到底是什么

您刚才在 U-Boot 里把文件读到了 `0x42000000`，笔者却让您从 `0x42000024` 看四个字节。假如把磁盘上的 `zImage` 改名为 `uImage`，咱们在 `0x42000024` 读到的字节会变吗？咱们去读负责识别格式的 U-Boot 代码，再判断咱们要不要换启动命令。

## 从结构体算出要看的偏移

请您翻到 U-Boot v2026.10 的 [arch/arm/lib/zimage.c](https://github.com/u-boot/u-boot/blob/v2026.10/arch/arm/lib/zimage.c#L11-L33)。咱们用到的常量和结构体是：

```c
#define LINUX_ARM_ZIMAGE_MAGIC 0x016f2818

struct arm_z_header {
    uint32_t code[9];
    uint32_t zi_magic;
    uint32_t zi_start;
    uint32_t zi_end;
} __attribute__ ((__packed__));
```

`uint32_t` 占的是四个字节。您数一数 `zi_magic` 前面的数组，九个元素占了 36 字节，咱们换算成十六进制就是 `0x24`。这就是咱们从加载地址再往后读 36 字节的原因。咱们接着看 `bootz_setup()`，它把传进来的内存地址看成指向这个结构体的指针，然后才检查 `zi_magic` 的值。

```text
42000024: 18 28 6f 01                                      .(o.
```

咱们在[内存里读到的四个字节](05-load.md)是低字节在前。把它还原成 32 位的整数，您就得到了 `0x016f2818`，正好和上面的 Linux 标记相同。您还会看见源码里有 `BAREBOX_IMAGE_MAGIC`，那是同一个函数接受的另一种标记。这里咱们只追自己编出的 Linux 镜像。

## 再往后读八个字节

下面换到开发电脑的终端。请您恢复第一卷用的 `LAB_OUT`，然后用 Python 3 读出其中的三个字段。`<` 的意思是小端序，`III` 对应的是三个 32 位无符号整数。您保留着 U-Boot 的串口也没关系，这里只读电脑上的文件。

```bash
python3 - "$LAB_OUT/zImage" <<'PY'
import struct, sys
from pathlib import Path
image = Path(sys.argv[1]).read_bytes()
magic, start, end = struct.unpack_from('<III', image, 0x24)
print(hex(magic), hex(start), hex(end))
print('span:', end - start, 'file:', len(image))
PY
```

笔者在启动时看到 U-Boot 打印的头部信息是 `Kernel image @ 0x42000000 [ 0x000000 - 0x26bf58 ]`。您把括号里的结束值减去起始值，得到的跨度是 `2539352` 字节。跟当时 `load` 报出来的字节数正好相同。您用别的配置重编了内核，请用自己的数值比较。若在镜像后面追加了其他数据，整个文件的长度也还会变得更长。

这里有个容易看错的零。`zi_start` 在笔者的样本里是零，U-Boot 却把内核放在了 `0x42000000`。前者来自镜像的文件头，后者是咱们选的内存位置。您不能把括号里的零直接当成这次装入内存的物理地址。

## 从哪里看出压缩和封装的区别

咱们编 ARM32 内核的时候，`$LAB_OUT/linux/arch/arm/boot/` 里还有一个叫 `Image` 的文件。请您在电脑上比较文件大小和开头的字节：

```bash
ls -l "$LAB_OUT/linux/arch/arm/boot/"{Image,zImage}
od -An -tx1 -j 36 -N 4 "$LAB_OUT/linux/arch/arm/boot/Image"
od -An -tx1 -j 36 -N 4 "$LAB_OUT/zImage"
```

`Image` 是这个 ARM32 构建产生的未压缩内核映像。`zImage` 里另有负责解压的启动代码。您可以在[内核构建规则](https://github.com/gregkh/linux/blob/v7.2.9/arch/arm/boot/Makefile)里分别搜 `Image` 和 `zImage`，再沿着 `compressed` 目录找解压部分的来源。给文件改名不会替您加上解压程序。

再看 [U-Boot 的传统镜像头](https://github.com/u-boot/u-boot/blob/v2026.10/include/image.h#L315-L338)。`legacy_img_hdr` 里有装载地址、入口地址、数据长度和压缩类型等字段。您看到的传统 `uImage` 在内容外面还加了 64 字节的头，开头的标记按大端序读是 `0x27051956`。压缩方式有自己的字段，所以给内核加封装和压缩内核是可以分别选择的操作。

| 手里的文件 | 您要查的依据 | 本课的选择 |
|---|---|---|
| ARM32 `Image` | 是未压缩的内核，不能套用 `arm_z_header` | 从内核构建目录取对应的 `zImage` |
| ARM32 `zImage` | 在 `0x24` 处核对标记，再读起止字段 | 用 `bootz` |
| 传统 `uImage` | 读传统镜像头及其声明的数据类型 | 查 `bootm` 对传统格式的支持 |
| FIT 镜像 | 查包含哪些部件，哪一个配置引用了它们 | 按配置选择 `bootm` 的参数 |

最后一行的 FIT 是 U-Boot 用来把多个镜像组织在一起的格式。请您打开[上游的 FIT 示例](https://github.com/u-boot/u-boot/blob/v2026.10/doc/usage/fit/howto.rst#L82-L132)。`images` 下面列的是各个部件，`configurations` 再用名字引用它们中的某一个。FIT 也使用设备树的二进制格式，所以只见到 `d0 0d fe ed` 开头的四个字节，咱们还分不清它是硬件描述还是一个镜像包。

您现在可以回答开头的问题了。给文件换名字只改变了查找路径，内存里可供 `bootz_setup` 判断的内容没有变化。下一步咱们就把核对过的地址交给 [bootz 命令](08-bootz.md)。
