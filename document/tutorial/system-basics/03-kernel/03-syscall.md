# 从一个 C 程序认识系统调用

假如您用 `printf` 连续打印两行调试信息，Linux 内核会收到几次写请求？咱们在开发电脑的 Linux 终端上试一次。用到的是电脑自己的 `gcc` 和 `strace`，咱们不用启动虚拟机。在 Ubuntu 或 Debian 的发行版上，您可以用 `sudo apt install build-essential strace coreutils` 安装工具。

## 哪些事需要内核参与

咱们在[用户空间和内核空间](02-privilege.md)里区分过程序的权限。给一个整数排版、把数字写进一段字符数组的事情，您在普通应用里就能完成。要把这些字节交给已经打开的终端，应用得通过内核提供的接口提出请求。咱们把应用进入内核请求服务的操作称为**系统调用**。

您可以同时打开 [printf(3)](https://man7.org/linux/man-pages/man3/printf.3.html) 和 [write(2)](https://man7.org/linux/man-pages/man2/write.2.html)。括号里的数字是手册的章节号。第 3 节讲的是库函数，第 2 节讲的是系统调用接口。您在 C 里写的函数名和内核收到的请求并不总是一一对应。

请您新建一个临时目录，把下面的小程序保存为里面的 `nl.c`。咱们会把编译结果留给下一篇使用。

```bash
work=$(mktemp -d) || exit 1
cd "$work" || exit 1
pwd
```

```c
#include <stdio.h>

int main(void)
{
    printf("a\n");
    printf("b\n");
    return 0;
}
```

```bash
gcc -Wall -O0 -fno-builtin -o nl nl.c
strace -o full.str -e trace=write ./nl > /dev/null
cat full.str
```

`-fno-builtin` 避免了编译器在这里直接把 `printf` 换成别的函数。咱们用 `strace` 记录程序发出的系统调用，`-e trace=write` 只看 write 这一类的请求。`-o` 的作用是指定记录文件，程序本身的输出则交给 `/dev/null` 丢弃。您不会在屏幕上看到 `a` 和 `b`，却能在记录里看到程序试图写出的内容。

```text
write(1, "a\nb\n", 4)                   = 4
+++ exited with 0 +++
```

笔者在 x86-64 的 Linux 加 glibc 环境下做了一遍，只看到了一次写入。第一个参数 `1` 是程序的标准输出编号。`a` 与 `b` 的字节数各占一个，加上两个换行符一共写了四个字节。最后的 `= 4` 才是内核实际接受的字节数。

## 同一个程序，换一种缓冲方式

`printf` 把排好版的字节暂存在 C 库管理的一块内存里，咱们管它叫缓冲区。请您读 [setbuf(3) 对行缓冲的说明](https://man7.org/linux/man-pages/man3/setbuf.3.html)，留意里头的 `newline` 一项，然后只改运行的方式：

```bash
strace -o line.str -e trace=write stdbuf -oL ./nl > /dev/null
cat line.str
```

笔者这次读到的记录变成了：

```text
write(1, "a\n", 2)                      = 2
write(1, "b\n", 2)                      = 2
+++ exited with 0 +++
```

`stdbuf -oL` 把标准输出改成了行缓冲，遇到换行符就会把攒下的文字交出去。原来重定向到 `/dev/null` 的那次采用了全缓冲，两行字没能填满 C 库的缓冲区，直到程序正常退出才一起写了出去。您也可以在第一次 `printf` 后面加一句 `fflush(stdout)`，重新编译后再做原来的实验。

下次您在调试时找不到 `write` 记录，可能是程序还没走到打印的位置，也可能是内容还在 C 库的缓冲区里。咱们可以在打印之后加上显式刷新，再看记录发生了什么变化。

## 读文件时看哪个数

接下来请您仍在刚才的临时目录中运行。咱们让系统自带的 `cat` 读一个只有四个字节的文件，再读一个不存在的名字。第二次的失败是故意安排的。

```bash
printf 'a\nb\n' > note.txt
LC_ALL=C strace -o io.str -e trace=openat,read,close cat note.txt > /dev/null
cat io.str
LC_ALL=C strace -e trace=openat cat no-such
```

您可能会看到程序还没读 `note.txt` 就打开了共享库。咱们从包含 `note.txt` 的那一行向下读，找 `openat` 返回的数字，再找用了相同数字的 `read`。内核给打开的文件分配了一个编号，咱们管它叫文件描述符。文件关掉后这个编号还可以分给别的文件。

请您读 [read(2) 的返回值说明](https://man7.org/linux/man-pages/man2/read.2.html)：

```text
It is not an error if this number is smaller than the number of bytes requested.
```

`requested` 是您允许读入的字节数，`this number` 是实际读到的字节数。笔者看到 `cat` 给出的上限是 `262144`，本次却只读到了 `4`。下一次再请求读取的仍是同一个普通文件，结果就是 `0`，这才读到了文件末尾。换一个版本的 `cat`，您看到的请求长度或调用方式可能不同。

而 `no-such` 这一行请您找 `-1 ENOENT`。连打开文件的这一步都没有成功，咱们自然拿不到新的文件描述符。下一篇还要用到刚编好的 `nl`，请您留在当前目录里，接着看[程序是怎样运行起来的](04-process.md)。
