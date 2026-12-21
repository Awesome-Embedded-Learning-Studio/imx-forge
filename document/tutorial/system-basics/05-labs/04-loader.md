# 文件明明存在，缺的是谁

您已经知道[磁盘上的文件系统挂不上时](03-wrong-root.md)可以查 `root=`。这次笔者保留了正确的根设备和 `/init` 文件，只少装了一份跟它配套的文件。您能根据报错直接猜出缺的是谁吗？

## 做一个缺少加载器的镜像

请您在仓库根目录沿用[动态程序实验](02-swap-root.md)的工具链和 `LAB_OUT`。咱们让构建脚本单独做一份名为 `missing-loader.ext4` 的镜像，原来的 `dynamic.ext4` 留着对照。

```bash
bash examples/system-basics/rootfs.sh build missing-loader
debugfs -R 'stat /init' "$LAB_OUT/missing-loader.ext4"
debugfs -R 'ls -l /lib' "$LAB_OUT/missing-loader.ext4"
bash examples/system-basics/rootfs.sh run missing-loader
```

请您在串口里找根目录挂载和尝试执行程序的消息。笔者在 Linux 7.2.9 上摘到的是：

```text
VFS: Mounted root (ext4 filesystem) readonly on device 254:0.
Run /init as init process
Kernel panic - not syncing: Requested init /init failed (error -2).
```

内核已经挂上了根文件系统，`debugfs` 也能读到 `/init` 的属性。您在[第一卷的错误路径实验](../01-system/07-boot-log.md)里见过 `-2`，当时那包文件里确实没有叫 `missing` 的东西。可是这一次文件就摆在您眼前，内核还打算打开什么呢？

## 读程序头，再读内核

请您把出错的程序从镜像里取出来，咱们不用在开发电脑上运行它。

```bash
inspect=$(mktemp -d) || exit 1
debugfs -R "dump /init $inspect/init" "$LAB_OUT/missing-loader.ext4"
"${CROSS_COMPILE}readelf" -l "$inspect/init" | grep interpreter
```

咱们编译时用的工具链给程序写入了下面的路径：

```text
[Requesting program interpreter: /lib/ld-linux-armhf.so.3]
```

请您打开 Linux 的 [ELF 装载代码](https://github.com/gregkh/linux/blob/v7.2.9/fs/binfmt_elf.c#L878-L918)，咱们沿着 `PT_INTERP` 往下读。内核从程序头中取出了这个字符串，读完了还有下一步的动作：

```c
interpreter = open_exec(elf_interpreter);
```

这个 `open_exec` 打开的是刚才读到的解释器。您在开发电脑的工具链里能找到它也没用，内核找的是虚拟机当前根目录下的 `/lib/ld-linux-armhf.so.3`。咱们制作故障镜像时只放了 C 库，漏掉的正是解释器。

再回到[处理指定 init 的代码](https://github.com/gregkh/linux/blob/v7.2.9/init/main.c#L1585-L1600)，您会发现报错用的是 `execute_command`，也就是当初要求执行的 `/init`。因此这里的 `-2` 并没有告诉您底下究竟是哪次打开失败了。

## 保留动态程序，补回加载器

```bash
bash examples/system-basics/rootfs.sh build dynamic
debugfs -R 'ls -l /lib' "$LAB_OUT/dynamic.ext4"
bash examples/system-basics/rootfs.sh run dynamic
```

笔者补齐之后又看到了 `/init: pid=1 sample=120 light=off`。请您把两次 `/lib` 的清单留下来。如果以后遇到缺的是普通共享库，动态加载器本身已经能运行了，您就有机会看到它报告缺少的库名。别把所有缺库情况都预判成内核的 `-2`。

到这里咱们一直让应用自己担任第一个进程。下次请您让它回到普通程序的位置，改由下一章的 [init 在开机的时候启动它](05-service.md)。
