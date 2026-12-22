# 一块运行 Linux 的板子有什么不同

您在[实验程序](01-firmware.md)里用过一个阈值。假如您把它改成一个全局变量，调试时您把它从 100 改成 150，断电重启后读到的会是哪一个数？上一课咱们看到 `Reset_Handler` 会把 `.data` 的初值搬进 SRAM，这一课就从这里看处理器在哪里取数据，再拿 QEMU 生成的硬件描述算一算内存有多大。

## 变量和它的初值

```c
unsigned int threshold = 100;
```

假定您用的是常见的 STM32 裸机工程，代码放在片内的 Flash 里，变量在运行时放在片内的 SRAM 里。Flash 断电后仍能保留写入的数据。而 SRAM 是静态随机存储器，断电之后就指望不上它保留原来的值了。

咱们在调试器里改变量，改的是 SRAM 里的内容。只要您没有另写保存配置的代码，Flash 里存的初值仍然是 100。那上电以后谁把 100 写回了变量？

如果您手边有用 GNU 工具链编译的单片机工程，就能在链接脚本里搜 `.data` 了。它通常收纳有非零初值的可写全局变量。GNU 链接器的[基本概念](https://sourceware.org/binutils/docs/ld/Basic-Script-Concepts.html)里有一对很容易混的名字：

| 链接器的叫法 | 拿 `threshold` 来看 |
|---|---|
| VMA，运行地址 | 程序在运行时访问变量的地址，例子里落在 SRAM |
| LMA，装载地址 | 初始化数据存放的地址，例子里落在 Flash |

请您在启动文件里找一下给 `.data` 复制初值的循环。也有工程把工作交给了 C 运行库，汇编里只能看到调用的入口。无论工程用的是哪种写法，等您在 `main` 停下来时，初值已经在变量里了。咱们只需要一份长期保存的初值，改的只是变量，您并不用反复擦写 Flash。

## 板子上的 DDR 何时能用

把视线移到 i.MX6ULL 的板子上。您看芯片旁边单独的内存颗粒，那是给系统运行时用的 DDR 内存。DDR 的表现也一样，断电后数据就丢了。所以咱们的系统镜像得保存在别处，SD 卡或板载的 eMMC 这类非易失存储器都行。

还有一处差别：即便您知道 DDR 的物理地址，刚上电的时候也未必能成功读写。处理器通过内存控制器访问外面的芯片，控制器得按板上器件的要求配好时序。那用来配时序的代码又从哪里运行？

咱们翻到 [ARM Linux 启动规范的内存准备部分](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/arch/arm/booting.rst#L27-L40)，里面写的是：

```text
The boot loader is expected to find and initialise all RAM that the
kernel will use for volatile data storage in the system.  It performs
this in a machine dependent manner.
```

咱们把 `find` 和 `initialise` 分开来理解。您知道地址范围，只解决了“去哪里访问”的问题。等控制器准备好了，读写才真的有意义。而 `machine dependent` 说的又是另一回事，内核要求的是交接时内存可用，不过没有指定必须由哪个程序写哪组寄存器。咱们下一篇就看 i.MX6ULL 在内存还不能用的时候怎么做。

## 不启动内核，读出虚拟板的内存范围

您可以把 QEMU 看成一台能自己选配硬件的模拟器。咱们选用它的 [ARM 通用虚拟板 virt](https://www.qemu.org/docs/master/system/arm/virt.html)，让它把硬件的清单写进设备树文件 `virt.dtb` 里。设备树是按层次描述硬件的，里面的一项设备描述叫节点。这个实验您不用准备内核文件。

在开发电脑的 Linux 终端里，您需要 `qemu-system-arm` 和查看设备树的 `fdtget`。Ubuntu 或 Debian 上您可以这样装：`sudo apt install qemu-system-arm device-tree-compiler`。咱们用临时目录保存结果，当前的工作目录不会改变。

```bash
lab=$(mktemp -d) || exit 1
qemu-system-arm -M virt,dumpdtb="$lab/virt.dtb" -cpu cortex-a15 -m 256M -display none
fdtget "$lab/virt.dtb" / '#address-cells'
fdtget "$lab/virt.dtb" / '#size-cells'
fdtget -t x "$lab/virt.dtb" /memory@40000000 reg
```

笔者在 QEMU 11.1.4 上读到了下面的值。`-t x` 的意思是要求最后一行用十六进制显示。

```text
2
2
0 40000000 0 10000000
```

如果您直接把最后一行看成四个地址，就用不上前面的两个 `2` 了。设备树的 `reg` 属性在这里用 32 位整数作为一个单元。根节点的 `#address-cells` 说地址占两个单元，`#size-cells` 说的则是长度也占两个。每一对里左边的那个是高 32 位，咱们这次读到的高位恰好都是零。

| 字段 | 高位和低位 | 合起来的值 |
|---|---|---|
| 物理起点 | `0 40000000` | `0x40000000` |
| 字节数 | `0 10000000` | `0x10000000`，即 256 MiB |

咱们从起点加上字节数得到 `0x50000000`。这个地址已经越过了范围，最后一个字节的地址要减一，得到的是 `0x4fffffff`。请您把命令里的 `256M` 改成 `128M` 重做一次。笔者读到的是 `0 40000000 0 8000000`，您算出的最后一个地址是 `0x47ffffff` 吗？

## 用 C 打印的指针能和这个范围直接比吗

刚才咱们算的是硬件的**物理地址**。在这次使用的 Linux 系统里，您在普通程序里打印 `&threshold` 看到的是进程的**虚拟地址**。内核给进程准备了记录映射关系的页表，处理器里的内存管理单元（MMU）靠它做地址转换。只看指针的数值，您还不知道变量实际用的是哪一页内存。

现在再读[启动规范对处理器状态的要求](https://docs.kernel.org/arch/arm/booting.html#calling-the-kernel-image)，您会看见一句很短的话：

```text
The MMU must be off.
```

这个 `must` 限定的是 32 位 ARM 引导程序把控制权交给内核的时刻。咱们交出去的是物理地址，内核接手后再建立自己的映射。等您的应用真正开始运行，情况已经变了。

可咱们还没回答刚才的问题：DDR 还不能用的时候，处理器从哪里取来初始化它的指令？接着看[谁在 CPU 复位后运行](03-reset.md)。
