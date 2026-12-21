# 内核模块是什么

上次[追串口驱动](10-devicetree.md)的时候，您已经看到了负责识别 PL011 的代码。可是咱们给虚拟机的文件包里只有 `/init` 和控制台设备，谁把串口驱动装进去的？

## 驱动可以跟着内核一起启动

请您在开发电脑的仓库根目录里恢复[第一卷的实验设置](../01-system/06-first-boot.md)，查一下实际生成的配置。这里用的是 `LAB_OUT` 里的内核，跟电脑当前运行的内核无关。

```bash
grep -E '^CONFIG_(SERIAL_AMBA_PL011|SERIAL_AMBA_PL011_CONSOLE|MODULES|MODULE_UNLOAD)=' "$LAB_OUT/linux/.config"
```

`CONFIG_SERIAL_AMBA_PL011=y` 说明的，是驱动代码已经编进了内核，咱们不用再给启动文件包加一份驱动。对于允许三态选择的配置项，在依赖条件满足的时候，您还可以选 `m`，把代码编成单独的内核模块文件，它的扩展名是 `.ko`。而关闭选项时，相应的功能就不会被编入。具体能不能选 `m` 要看配置项的定义和依赖关系。

您如果打算让内核直接从磁盘找根目录，读磁盘需要的驱动却只以模块的形式放在那个根目录里，谁能去读它呢？一种做法是让内核自带所需驱动，另一种做法是在能提前访问的内存文件包里放模块和加载它的工具。

## 编一个只有装卸入口的模块

咱们只做交叉编译和文件检查，不在开发电脑的内核里加载模块。请您确认 `CROSS_COMPILE` 仍是第一卷用过的前缀。下面的 `make` 读取课程内核的构建目录，模块自己的文件另放在临时目录里。

```bash
export ARCH=arm
make -C "$LAB_OUT/linux" modules
D=$(mktemp -d) || exit 1
printf 'obj-m := hello.o\n' > "$D/Makefile"
```

请您对照[内核的外部模块构建手册](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/kbuild/modules.rst#L30-L56)看看为什么补了 `modules` 这一步。手册专门提醒过读者，`modules_prepare` 是不会生成 `Module.symvers` 的。这个文件记录着内核导出的符号等信息，咱们编外部模块时需要的就是匹配的构建结果。所以只拿到一份 `zImage` 是不足够的。

接下来请您把代码保存到刚才创建的 `$D/hello.c`。用 `printf '%s\n' "$D"` 就能查到具体的目录。

```c
#include <linux/module.h>
#include <linux/init.h>

static int __init hello_init(void)
{
    pr_info("hello: module loaded\n");
    return 0;
}

static void __exit hello_exit(void)
{
    pr_info("hello: module unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("vermagic lab module");
```

咱们平常写的应用从 C 运行库走到 `main`，这里却由 `module_init` 和 `module_exit` 登记装入和卸载时要调用的函数。`pr_info` 写的是内核日志。您只编译它不会看到 `hello: module loaded`。

```bash
make -C "$LAB_OUT/linux" M="$D" modules
file "$D/hello.ko"
modinfo -F vermagic "$D/hello.ko"
make -s -C "$LAB_OUT/linux" kernelrelease
```

`M` 指定了外部模块所在的目录。`file` 会告诉您目标架构，咱们用的 `modinfo` 命令来自 `kmod` 软件包，它读取的是文件里的模块信息。您如果只装了交叉工具链，也可以用 `"${CROSS_COMPILE}readelf" -p .modinfo "$D/hello.ko"` 这样的命令来找 `vermagic=` 一行。

## 版本相同就一定能加载吗

`vermagic` 记录了编译模块时的内核版本以及部分配置特征。请您对照 [vermagic.h](https://github.com/gregkh/linux/blob/v7.2.9/include/linux/vermagic.h) 里的 `VERMAGIC_STRING`，看看哪些字段受 `CONFIG_SMP` 与 `CONFIG_MODULE_UNLOAD` 的影响。前者的意思是内核支持多处理器，后者的意思则是允许卸载模块。

咱们能在这里查出一些明显的不匹配，比如把 ARM 的模块拿给 x86 内核。哪怕版本字符串看起来是相同的，内核也还可能因为找不到所需的符号等原因而拒绝加载。您手里的证据只到文件检查为止，要验证模块究竟能不能装卸的问题，您就得在运行着配套内核的系统里另外做实验。

内建的驱动是不用再找 `.ko` 的，那么它的初始化函数会在什么时候运行呢？咱们顺着 [Linux 内核的启动次序](12-startup.md) 往下看。
