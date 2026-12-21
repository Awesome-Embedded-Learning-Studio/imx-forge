# 阅读自己的第一份启动日志

这次笔者故意把[上次启动的程序](06-first-boot.md)在命令行里的路径写错了，QEMU 的串口末尾却报了个看起来跟程序无关的错误：

```text
Kernel panic - not syncing: VFS: Unable to mount root fs on unknown-block(0,0)
```

咱们明明没给虚拟机接磁盘，怎么会在挂载根文件系统的时候停下来？请您保留上次编好的 `zImage` 和 `initramfs.cpio.gz`，在开发电脑的 Linux 终端里再开两次虚拟机。咱们只动命令行里的一个路径。

## 给两次启动各留一份记录

如果您用的是上一课默认的实验目录，下面的命令可以直接运行。要是您给 `LAB_OUT` 选了别的目录，请把第一行的路径换成自己的。咱们用 Bash 函数把相同的选项放到一起，函数里的 `$1` 就是每次传进来的路径。

```bash
export LAB_OUT="$HOME/imx-virt-lab"
boot_once() {
    qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
        -kernel "$LAB_OUT/zImage" -initrd "$LAB_OUT/initramfs.cpio.gz" \
        -append "console=ttyAMA0 panic=1 rdinit=$1 -- 99"
}
boot_once /init 2>&1 | tee "$LAB_OUT/ok.log"
boot_once /missing 2>&1 | tee "$LAB_OUT/missing.log"
```

`tee` 让您一边读串口一边保存输出。为了让故意出错的实验自己结束，咱们让内核遇到无法继续的错误（panic）时等一秒再重启。QEMU 的 `-no-reboot` 会把重启变成退出。您可以在[内核参数手册的 panic= 条目](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/admin-guide/kernel-parameters.txt#L4813-L4817)里对照正数、零和负数的区别。

咱们不用从头比每个字符。时间戳的差别跟程序有没有运行无关，您可以在两份记录里只挑下面几种消息：

```bash
grep -E 'Kernel command line:|Unpacking initramfs|check access|Run /|pid=1 |Cannot open root|Kernel panic|Power down' \
    "$LAB_OUT/ok.log" "$LAB_OUT/missing.log"
```

## 谁能证明 main 已经执行了

下面是笔者用 Linux 7.2.9、QEMU 11.1.4 得到的正常启动片段。为了方便您对照，咱们只看消息本身，省去了 `grep` 加在前面的文件名。

```text
Kernel command line: console=ttyAMA0 panic=1 rdinit=/init -- 99
Unpacking initramfs...
Run /init as init process
/init: pid=1 sample=99 light=on
reboot: Power down
```

请您用纸遮住最后两行。只看到 `Run /init as init process` 就能确定咱们的 C 程序跑了吗？内核的 [run_init_process 函数](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L1462-L1475)里有两行值得放在一起看。中间打印调试信息的部分笔者略去了。

```c
pr_info("Run %s as init process\n", init_filename);
/* ... */
return kernel_execve(init_filename, argv_init, envp_init);
```

`pr_info` 把消息写到了内核日志里。您顺着源码往下看，到了 `kernel_execve` 才是内核尝试执行指定程序的地方。如果文件的格式不对，或者程序需要的加载器缺了，前面的消息仍然可能出现。

现在请您挪开纸。`/init: pid=1 sample=99 light=on` 是咱们在 `main` 里面打印的。程序已经读到了 `99`，还算出了亮灯的结果。要验证自己的代码执行到了哪里，您得找到只有它才会产生的输出。

## 文件名写错了，怎么会去找磁盘

再读一遍笔者从失败记录里摘出的几行。您试试从上往下找，最早哪一行给出了可以动手检查的错误？

```text
Kernel command line: console=ttyAMA0 panic=1 rdinit=/missing -- 99
Unpacking initramfs...
check access for rdinit=/missing failed: -2, ignoring
VFS: Cannot open root device "" or unknown-block(0,0): error -6
Kernel panic - not syncing: VFS: Unable to mount root fs on unknown-block(0,0)
```

请您找 `Unpacking initramfs` 后面的 `check access`。它指出了出错的路径，错误码 `-2` 的意思是找不到文件或目录。咱们可以查包里的清单，不需要猜是不是压缩文件损坏了。

```bash
gzip -dc "$LAB_OUT/initramfs.cpio.gz" | cpio -it
```

您能找到的程序只有 `init`。那么 `ignoring` 的意思是忽略这个路径，退回去找包里的 `/init` 吗？咱们翻到[内核检查早期用户程序的地方](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L1670-L1682)，顺着检查失败的分支往下读：

```c
ramdisk_command_access = init_eaccess(ramdisk_execute_command);
if (ramdisk_command_access != 0) {
    if (ramdisk_execute_command_set)
        pr_warn("check access for rdinit=%s failed: %i, ignoring\n",
                ramdisk_execute_command, ramdisk_command_access);
    ramdisk_execute_command = NULL;
    prepare_namespace();
}
```

| 您刚读到的代码 | 放回本次启动里看 |
|---|---|
| `init_eaccess(...)` | 检查指定的 `/missing`，返回值不是零 |
| `pr_warn(...)` | 咱们显式传了 `rdinit=`，因此能看到带路径的警告 |
| `ramdisk_execute_command = NULL` | 清掉准备执行的路径，没有在这里重新赋值为 `/init` |
| `prepare_namespace()` | 转去准备根设备并尝试挂载根文件系统 |

您可以接着看 [prepare_namespace 的末尾](https://github.com/gregkh/linux/blob/v7.2.9/init/do_mounts.c#L457-L484)。内核走到了 `mount_root`。可是咱们只提供了一个内存文件包，既没接能用的虚拟磁盘，也没指定磁盘上的根设备。于是负责文件系统的内核代码（日志里写作 `VFS`）报出了开头的错误。

## 只恢复一处，检查判断对不对

请您在定义过 `boot_once` 的终端里把路径改回来。咱们沿用原来的内核和程序包。

```bash
boot_once /init
```

您应该又能看到 `pid=1 sample=99 light=on` 和正常关机的记录。假如您只看到了最后一行挂载失败，手里没有前面的日志，能断定是 `rdinit` 写错了吗？想想前面做过的分区实验：如果根设备指向了一个不存在的分区，最后也可能报出相同的错误。

下次您读串口时，笔者建议您留两行原文：最后确认成功的动作和最早能核对的错误。咱们刚才用 `-kernel` 把文件交给了 QEMU。换成从卡启动的板子，您到哪里去看是谁选了这个内核？接着读[为什么需要 Bootloader](../02-uboot/01-bootloader.md)。
