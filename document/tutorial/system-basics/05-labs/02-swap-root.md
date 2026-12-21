# 保留内核，只换根文件系统

咱们上次靠内核版本认出了加载的文件。现在请您保留它，把原来的静态程序换成依赖共享库的版本。假如串口上看到的打印结果一模一样，您还能证明两套系统确实不一样吗？

## 用同一份源码做出两套目录

请您在仓库根目录继续[只换内核的实验](01-swap-kernel.md)。本篇使用第一卷的 32 位 ARM 硬浮点工具链，程序的解释器路径应当是 `/lib/ld-linux-armhf.so.3`。如果您换了运行库，脚本会在检查解释器的步骤停下。

```bash
unset LAB_KERNEL
sha256sum "$LAB_OUT/zImage" > "$LAB_OUT/kernel.sha256"
bash examples/system-basics/rootfs.sh build static
bash examples/system-basics/rootfs.sh build dynamic
debugfs -R 'ls -l /lib' "$LAB_OUT/static.ext4"
debugfs -R 'ls -l /lib' "$LAB_OUT/dynamic.ext4"
```

咱们对照[制作脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/rootfs.sh)的 `static` 和 `dynamic` 分支来看。前者使用 `lab.sh pack` 编译出来的静态程序。后者重新编译了 `init.c`，这一回的编译没有带 `-static` 选项，还把工具链提供的动态加载器和 C 库复制进了 `/lib`。两边程序的安装路径都是 `/init`。

## 让文件自己说明需要什么

请您把两份镜像里的程序提取到新目录。咱们只用 `readelf` 看里面的装载信息，不在电脑上直接执行 ARM 的 `/init`。

```bash
inspect=$(mktemp -d) || exit 1
debugfs -R "dump /init $inspect/static" "$LAB_OUT/static.ext4"
debugfs -R "dump /init $inspect/dynamic" "$LAB_OUT/dynamic.ext4"
"${CROSS_COMPILE}readelf" -l "$inspect/static"
"${CROSS_COMPILE}readelf" -l "$inspect/dynamic"
"${CROSS_COMPILE}readelf" -d "$inspect/dynamic"
```

您可以把 `INTERP` 段和 `NEEDED` 项分别记下来。笔者编出的动态程序请求了 `/lib/ld-linux-armhf.so.3`。解释器路径是内核装载程序时要打开的文件，`NEEDED` 列出的共享库则由加载器继续查找。静态程序即使没有单独的加载器也能进入 `main`，咱们用它做过第一卷的实验。

```bash
bash examples/system-basics/rootfs.sh run static
bash examples/system-basics/rootfs.sh run dynamic
sha256sum -c "$LAB_OUT/kernel.sha256"
```

笔者两次看到的程序输出都是 `/init: pid=1 sample=120 light=off`。这次换掉的是组织程序和库的方式，没有改动小夜灯的判断条件。您要是只看这一行，是分不出两套镜像的，不过咱们还可以拿文件清单和程序头来对照。

如果您看不到 `sample=120`，您会从哪一层开始查？接下来咱们[把根设备指向一个不存在的分区](03-wrong-root.md)，看看那时的串口上会少掉哪些消息。
