# 从零制作一个最小根文件系统

咱们这次只沿用[第一卷编出的内核](../01-system/06-first-boot.md)和它配套的打包工具。请您新写一个 C 程序，把它和控制台的设备节点一起打包，再让 QEMU 把包交给咱们编好的内核。您不用准备磁盘镜像，也用不着管理员的权限。

## 留一个只有您的程序才会打印的标记

在开发电脑的 Linux 终端里，请您恢复原来的 `LAB_OUT` 和交叉编译器前缀。咱们要用的 `gen_init_cpio` 是编内核时给开发电脑生成的工具，跟马上要写的 ARM 程序运行在不同的地方。

```bash
ls -l "$LAB_OUT/zImage" "$LAB_OUT/linux/usr/gen_init_cpio"
"${CROSS_COMPILE}gcc" --version
D=$(mktemp -d) || exit 1
printf '%s\n' "$D"
```

请您把下面的源码保存到刚才打印的目录里，文件名取的是 `init.c`。它只供实验虚拟机的 PID 1 使用，不要把它安装到开发电脑或开发板的启动目录。咱们在打印进程号之后就请求虚拟机关机。关机的请求如果失败了，咱们就会看到程序报告原因并等着，为的是不让 PID 1 直接退出去。

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/reboot.h>

int main(void)
{
    if (getpid() != 1)
        return 1;
    printf("hello from /init, pid=%ld\n", (long)getpid());
    fflush(stdout);
    reboot(RB_POWER_OFF);
    perror("poweroff");
    for (;;)
        pause();
}
```

```bash
"${CROSS_COMPILE}gcc" -static -O2 -Wall "$D/init.c" -o "$D/init"
file "$D/init"
```

请您在 `file` 的输出里找 `ARM` 和 `statically linked`。如果看见的是 `x86-64`，就得回头查刚才用的编译器。即便是 ARM 的程序，动态链接的版本还需要配上[加载器和运行库](08-runtime.md)。咱们这里选择的是不用单独准备它们的静态版本。

## 生成一份新的归档

下面的括号让咱们只在子 Shell 里切换目录。这样 `file /init init` 右边的 `init` 指的就是刚编好的文件。命令结束后您仍在原来的工作目录。

```bash
(
    set -eu
    cd "$D"
    printf '%s\n' 'dir /dev 755 0 0' 'nod /dev/console 600 0 0 c 5 1' \
        'file /init init 755 0 0' > contents
    "$LAB_OUT/linux/usr/gen_init_cpio" contents > root.cpio
    gzip -nc root.cpio > my.cpio.gz
    cpio -it < root.cpio
)
```

您可以拿结果跟[归档描述](10-initramfs.md)逐行核对。目录、设备节点和程序的名字应该分别是 `dev`、`dev/console`、`init`。咱们还保留了未压缩的 `root.cpio`，想看文件的权限可以用 `cpio -itv < "$D/root.cpio"`。

## 让 Linux 找到它

```bash
qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
    -kernel "$LAB_OUT/zImage" -initrd "$D/my.cpio.gz" \
    -append 'console=ttyAMA0 rdinit=/init'
```

请您从最后几行里找自己写的那句话。笔者的串口记录中有下面的片段：

```text
Run /init as init process
hello from /init, pid=1
reboot: Power down
```

如果您看到的是 `sample=99`，实际启动用的很可能还是第一卷的包。请对照 `-initrd` 后面的路径，再确认打包时的 `init` 来自哪个目录。您也可以换一句有自己名字的问候语，重新编译与打包的工作只落在这个程序上，再用同一份的 `zImage` 验证。

手里只有一个程序的时候，咱们很容易把清单写全。再加上 Shell、多个工具和共享库的时候，换一次配置要跟着换哪些文件呢？接着看看[从最小系统走向 Buildroot](12-buildroot.md)。
