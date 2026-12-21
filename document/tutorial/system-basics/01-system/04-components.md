# 认识 Linux 系统的组成

[上电的例子](03-reset.md)里，咱们在 SD 卡开头找到了 U-Boot 的镜像头。现在给您一份已经在跑的系统，假如把串口接到了另一个控制器，该改哪个文件？咱们拿仓库里一次启动的参数和日志来查，而不必重新编译系统。

## 哪些文件会交给处理器执行

您可以按一个问题来分：装进内存之后，接下来要跳到里面执行指令吗？

| 看到的名字 | 里面装了什么 | 在开发板或模拟器上怎样用 |
|---|---|---|
| U-Boot | 引导程序和启动所需的数据 | Boot ROM 按镜像头找到程序入口，进入 U-Boot |
| `zImage` | 自解压代码和压缩过的 ARM 内核 | U-Boot 装入它并跳到入口，解压代码把内核展开再进入内核 |
| `imx6ull-aes.dtb` | 设备树的二进制表示（DTB） | 引导程序把它放进内存，内核从中读取硬件描述 |
| `rootfs.ext4` | 一份文件系统镜像 | 在板级模拟实验中作为虚拟卡的内容，内核把里面的文件系统挂到根目录 `/` |
| 您编译的应用 | 给 Linux 运行的可执行文件 | 内核按程序的文件格式装入它，程序里的启动代码再调用 `main` |

如果您在 U-Boot 里能看到串口输出，咱们至少能说明引导程序能用这个串口。但到了 Linux 接手的时候，接着干活的是 Linux 自己的串口驱动。两者可能选了不同的串口，或者内核没带上相应的驱动。您在一个地方看到了输出，还不能保证另一个地方也有。

## 把一份硬件描述交给内核

您可以用文本文件 `.dts` 描述板上的硬件，再把它编译成 `.dtb` 格式的二进制。比如串口控制器在什么地址、用哪个中断，都可以写在设备树的描述里。至于怎样配置和访问控制器这样的细节，这活儿就得由驱动程序来做了。您换一份设备树可以告诉内核去找另一个控制器，但没法凭空给内核添出一个新的驱动。

设备树是可以写得很大的，咱们要怎么把它交给内核？请您打开 [Booting ARM Linux 的寄存器要求](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/arch/arm/booting.rst#L190-L195)。这是 32 位 ARM 的约定，进入内核镜像时有几只寄存器的用途已经确定了：

```text
- r0 = 0,
- r1 = machine type number discovered in (3) above.
- r2 = physical address of tagged list in system RAM, or
  physical address of device tree block (dtb) in system RAM
```

咱们从 `r2` 开始读。`physical address` 是[上次读到的物理地址](02-hardware.md)。内存里已经放好了整份数据，寄存器只装它的起始地址。`or` 两边列了两种格式：旧式的启动参数列表和设备树。咱们用的是后者。内核可以到这个地址去看开头有没有 `0xd00dfeed` 这个设备树的格式标记。

`r0` 会在交接的时刻清零。`r1` 那行的 `(3)` 指向同一篇文档里的[检测机器类型](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/arch/arm/booting.rst#L63-L80)。您读到 `DT-only` 就知道有个例外：只靠设备树认机器的平台可以从设备树判断机型。文档建议把 `r1` 的位全置成 1，免得误配了旧编号，但并没有把这个值列为硬性的要求。

## 没有 U-Boot 时谁来放这些文件

咱们看一眼[本仓 i.MX 模拟启动脚本的参数](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/scripts/qemu_helper/run-qemu.sh#L197-L209)。笔者摘了其中与启动文件有关的部分，变量里的路径由脚本在前面填好了。咱们在这里读参数，而不必把这一段单独拿到终端里跑。

```bash
BOOTARGS="console=ttymxc0,115200 root=/dev/mmcblk1 rootwait rw ${EXTRA_APPEND}"
```

```text
-machine mcimx6ul-evk
-m 512M
-kernel "${KERNEL}"
-dtb "${DTB}"
-append "${BOOTARGS}"
-drive "file=${ROOTFS_IMG},if=sd,index=1,format=raw"
```

| 参数 | 您可以从中读到什么 |
|---|---|
| `-machine` 和 `-m` | 选用 i.MX6UL 评估板模型，给它 512 MiB 内存 |
| `-kernel` 和 `-dtb` | QEMU 直接装入内核和设备树，这次没有运行 U-Boot |
| `-append` | 把上面那串启动参数交给内核，`console=` 选用了 `ttymxc0` |
| `-drive` | 把开发电脑上的镜像当作一张虚拟 SD 卡，接到模型的指定位置 |

您在命令里看不见 `r2`，因为直启时 QEMU 已经替咱们按启动协议交出了地址。还有个容易误会的地方：`-drive` 给虚拟机接上了卡，`root=` 才说明内核要到哪里去找它的根文件系统。`index=1` 是模拟器里的连接位置，`mmcblk1` 是 Linux 识别出的设备名。咱们得查一次日志才能确定对应的关系，凭两个数字正好相同就下判断是不行的。

## 读一次旧日志，核对根目录从哪儿来

请您打开仓库保留的 [Linux 7.1 交互记录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/document/tutorial/emu/assets/session-login.log#L29)，在记录里找一找下面这样的几行。咱们用旧记录练习读日志，也不拿它证明新的内核已经跑过。

```text
Kernel command line: console=ttymxc0,115200 root=/dev/mmcblk1 rootwait rw
mmcblk1: mmc1:4567 QEMU! 256 MiB
VFS: Mounted root (ext4 filesystem) on device 179:0.
```

第一行只能告诉您内核收到了什么。`rootwait` 让内核等一等根设备的出现，`rw` 请求按可读写的方式挂载。第二行说明 Linux 发现了卡。第三行才说根文件系统已经挂好了。可是 `179:0` 里面哪里写着 `mmcblk1` 呢？

请您往[挂载记录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/document/tutorial/emu/assets/session-login.log#L192-L197)的上一行看，那里有一行 `EXT4-fs (mmcblk1): mounted filesystem` 的记录。登录后 [`ls /dev/mmc*` 的记录](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/bd1d04c/document/tutorial/emu/assets/session-login.log#L233-L240)只能说明设备节点存在，单靠它还证明不了挂载的来源。

如果您好奇为什么设备名末尾是 `1`，设备号的末尾却是 `0`，可以对照 [Linux 7.2.9 的 MMC 驱动](https://github.com/gregkh/linux/blob/v7.2.9/drivers/mmc/core/block.c#L2546-L2569)。设备名里的数字来自 `card->host->index`，也就是控制器的编号。设备号冒号后面的数是次设备号，它的起始值用另外分配的 `devidx` 乘以每个设备占用的编号数来算。所以咱们不能把设备名里的 `1` 当成次设备号。

咱们第一次自己开机用的是 QEMU 的 `virt` 机型。它会生成自己的设备树，串口的名字叫 `ttyAMA0`，启动用的程序直接装在内存里的文件包中。您做这个实验用不到 `mmcblk1`。不过板级镜像里还有个很像的设备名 `mmcblk1p2`，末尾的 `p2` 是从哪里来的？咱们接着看[这些东西存在哪里](05-storage.md)。
