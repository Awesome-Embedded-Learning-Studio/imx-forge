# BusyBox 为什么这么小

假如您已经有了一个能执行命令的 [Shell](06-shell.md)，却在运行 `ls` 时收到找不到命令的提示，应该再放进去几个程序？咱们做个实验，咱们只编译一次 BusyBox，让它既能答应 `ls` 的名字，也能答应 `cat` 的名字。

## 在电脑上做一个能认名字的程序

请您读 [BusyBox 官方说明](https://busybox.net/about.html)的开头：

```text
BusyBox combines tiny versions of many common UNIX utilities into a single small executable.
```

`a single small executable` 说的是一个可执行文件，`tiny versions` 还提醒咱们里面的命令可能只实现了常用功能。BusyBox 把各条命令的实现叫作 `applet`。您可以把它看作程序里能够单独选用的一个小工具。

咱们在开发电脑的 Linux 终端里编译本地版本，暂时不用 ARM 的工具链。下面咱们用子 Shell 隔离编译环境，括号结束以后您原来设置的变量仍然保留。请确认已经安装 `curl`、`bzip2`、`perl`、`make`、`gcc` 和开发用的 C 库头文件。

```bash
D=$(mktemp -d) || exit 1
(
    set -eu
    unset ARCH CROSS_COMPILE
    curl -fLsS https://busybox.net/downloads/busybox-1.36.1.tar.bz2 -o "$D/bb.tar.bz2"
    echo "b8cc24c9574d809e7279c3be349795c5d5ceb6fdf19ca709f80cde50e47de314  $D/bb.tar.bz2" | sha256sum -c -
    tar -C "$D" -xjf "$D/bb.tar.bz2"
    src="$D/busybox-1.36.1"
    make -C "$src" defconfig
    perl -pi -e 's/^CONFIG_TC=y$/# CONFIG_TC is not set/' "$src/.config"
    make -C "$src" -j4
)
```

笔者选用的是 1.36.1 的源码。为了避免旧版 `tc` 网络流量控制工具与新系统头文件的兼容问题，咱们只在临时配置里关掉了这个不参与实验的工具。如果下载的校验或编译失败了，请您停在出错的那一步，您不要继续创建链接。

## 换一个名字，程序会做什么

```bash
bb="$D/busybox-1.36.1/busybox"
"$bb" --list | wc -l
ln -s "$bb" "$D/ls"
ln -s "$bb" "$D/cat"
printf 'one binary\n' > "$D/message"
"$D/ls" "$D"
"$D/cat" "$D/message"
"$bb" cat "$D/message"
```

笔者编出的清单有 401 项，您的数字取决于具体配置。`ln -s` 只创建了指向原文件的符号链接。请您看最后两条命令：一个用 `cat` 这个名字启动，另一个的做法是直接运行 `busybox`，再把 `cat` 当成它的参数。两条路径都能选到显示文件内容的实现。

如果您想找实际分派代码，请打开刚解压的 `$D/busybox-1.36.1/libbb/appletlib.c`，咱们搜索 `run_applet_and_exit`。对照[第三卷的程序替换实验](../03-kernel/04-process.md)，`argv[0]` 通常带有调用程序时用的名字，BusyBox 可以拿名字去找对应的入口。您还可以试 `"$bb" ls --help`，看看这个版本的 `ls` 支持哪些参数。

## 哪些空间省下来了

咱们不用把各个工具共用的代码重复放进许多独立的静态程序里。构建时又可以省掉不需要的命令和选项。不过您如果只看 `busybox` 自己的文件大小，就会漏掉可能还得放进系统的共享库。

```bash
readelf -l "$bb" | grep interpreter
readelf -d "$bb" | grep NEEDED
```

笔者编出的 x86-64 版本请求 `/lib64/ld-linux-x86-64.so.2`，还列出了 `libm.so.6`、`libresolv.so.2` 和 `libc.so.6`。所以咱们不能直接把这个文件丢进第一卷的 ARM 文件包里，两边的处理器架构不同，配套的运行库也不一样。下一篇请您保留这个终端，拿[同一份 C 程序的两种编译结果](08-runtime.md)做对照。
