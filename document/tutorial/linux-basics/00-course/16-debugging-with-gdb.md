---
title: 第 16 章　程序出错了，怎么调试？
---

# 第 16 章　程序出错了，怎么调试？

程序能编译通过，并不保证运行结果符合预期。您可能在单片机上用串口打印变量，或者在调试器里暂停 CPU。Linux 上同样可以打印、设置断点和查看内存，还可以观察程序向内核发出的系统调用。本章从 `light` 示例出发，再用一个独立小程序练习段错误。

## 准备调试版本

如果您还没有工作副本，请按[卷首的准备说明](./index.md#light-lab)准备 `~/linux-lab/light`。本章在工作副本中操作，不改仓库中的示例。

```bash
cd ~/linux-lab/light
command -v gcc
command -v make
command -v gdb
command -v strace
make clean
make CFLAGS='-O0 -g'
printf '99\n100\n' | ./build/light
```

预期结果是 `99 ON` 和 `100 OFF`，各占一行。`-g` 在编译产物中加入调试信息，帮助 GDB 对应源代码和变量。`-O0` 关闭优化，让单步执行更接近源码顺序。更改选项前使用 `make clean`，因为 Make 不一定能发现编译选项变化。

如果 `gdb` 或 `strace` 的路径没有显示，请按卷首的环境准备说明检查工具。若执行 `make` 失败，先确认当前目录含有 `Makefile`，再看第一条报错。以下 GDB 命令输入在 `(gdb)` 提示符后，Shell 命令则输入在普通终端提示符后。

## 用打印检查输入和判断

调试时先构造小而明确的输入。这里直接比较阈值两侧：

```bash
printf '99\n100\n101\n' | ./build/light
printf '99\n100\n101\n' | ./build/light 101
```

默认阈值下，99 应为 `ON`，100 和 101 应为 `OFF`。阈值为 101 时，99 和 100 应为 `ON`，101 应为 `OFF`。这些输出可以帮助您确认程序的外部行为，不能单独说明内部哪一步算错了。

如果要观察内部值，可以在工作副本中适当位置加入调试打印，例如在能访问这两个参数的函数中使用：

```c
fprintf(stderr, "value=%d threshold=%d\n", value, threshold);
```

这个示例适用于 `light_is_on(int value, int threshold)` 的函数体，需要包含 `<stdio.h>`。打印到标准错误 `stderr`，就不会混进标准输出的数据流。重新运行 `make` 后比较打印值和预期，再删除调试语句并重新构建。不要在函数体外直接使用这两个局部参数。打印也会改变程序的执行时间，缓存可能使输出在崩溃前没有及时显示，所以没有看到一行信息不能证明程序从未执行到那里。

## GDB 断点和单步

用下面的命令启动 GDB，并在公开函数 `light_is_on` 处设置断点：

```bash
gdb ./build/light
```

```text
break light_is_on
run 100 < samples.txt
```

`run` 后面的 `100` 是程序的阈值参数，`< samples.txt` 让程序从文件读取标准输入。命中断点后，GDB 会显示函数位置。文件中每个有效输入可能使函数再次被调用，具体参数取决于文件内容。检查参数，再向前执行：

```text
print value
print threshold
next
backtrace
continue
```

`print` 查看表达式的值，`next` 推进到下一条源码行，通常不进入该行调用的函数。`step` 遇到有调试信息的函数调用时尝试进入函数。`continue` 继续运行到下一个断点或程序结束，`backtrace` 可以缩写为 `bt`，显示当前调用栈。想看 `step` 与 `next` 的区别，可以用 `break main`、`run 100 < samples.txt` 再逐行执行到一次函数调用处。

GDB 显示的源码行表示接下来要执行的位置，具体停在哪一行会受编译器和生成的调试信息影响。如果断点没有命中，检查输入文件是否存在且含有有效数据，确认您调试的是刚重新构建的 `build/light`。按 `Ctrl+C` 可以中断正在运行的程序，输入 `quit` 退出 GDB。程序仍在运行时，GDB 可能要求确认结束它。

## 看调用栈和内存

第一次停下时，`value` 是 99，`threshold` 是 100。输入 `continue` 后又回到同一行，程序是不是没往前走？比较两次 `Breakpoint 1` 后面的参数：

![GDB 在 light_is_on 两次命中同一断点，value 从 99 变为 100，threshold 一直是 100](./assets/16-debugging-with-gdb/breakpoint.png)

第二次的 `value` 已经是 100，说明程序读到了下一行样本。图里的 `$1` 和 `$2` 是 GDB 给两次 `print` 结果编的号。要查这次调用是从哪一行发起的，请在第二次停下时执行：

```text
backtrace
frame 0
info args
print &value
x/wd &value
up
```

调用栈由一层层栈帧组成，`backtrace` 通常把当前函数放在 `#0`，下方是调用者。`frame 0` 选择当前函数，`info args` 查看该帧的参数。`print &value` 查看参数的地址，`x/wd &value` 从该地址读取一个四字节单位并按有符号十进制显示。地址每次运行都可能不同，查看地址时不必和别人的结果相同。`up` 选择上一层调用者，可继续用 `list` 看附近源码。

查看内存前请确认地址有效、大小和类型合适。GDB 能读到某个地址，并不代表 C 程序可以合法地通过任意指针访问它。优化版本可能显示变量已被优化掉，回到终端清理并用 `-O0 -g` 重建后再试。

## 用独立程序观察段错误

段错误通常表示进程访问了不允许访问的内存。下面的实验单独放在家目录，不修改 `light`。空指针解引用属于 C 的未定义行为，下面的崩溃现象常见，但语言本身不保证每次都以相同方式表现。

```bash
mkdir -p ~/linux-lab/debug-demo
cd ~/linux-lab/debug-demo
cat > crash.c <<'EOF'
#include <stddef.h>

static void set_value(int *p)
{
    *p = 42;
}

int main(void)
{
    int *p = NULL;
    set_value(p);
    return 0;
}
EOF
gcc -O0 -g -Wall -Wextra crash.c -o crash
gdb ./crash
```

在 GDB 中运行：

```text
run
backtrace
frame 0
print p
up
list
quit
```

如果程序收到 `SIGSEGV`，GDB 会停在出错位置或相关调用处。`backtrace` 帮您找到调用者，`print p` 可检查当前帧的指针。此例中 `p` 被设为 `NULL`，不能通过它写入整数。可以把 `main` 中的 `int *p = NULL` 改为 `int value = 0`，再将调用改成 `set_value(&value)`，重新编译并运行，检查程序能否正常结束。

其他段错误还可能来自越界、已经释放的内存或错误指针。停止位置是排查起点，错误也可能更早发生。如果环境禁止调试器启动进程，请记录 GDB 的完整报错，检查 WSL 或容器的调试权限，不要直接关闭系统安全限制。

## 用 strace 查看系统调用

GDB 关注程序内部，`strace` 则记录进程向内核请求的操作及返回值，例如打开文件和读写数据。回到 `light` 工作副本：

```bash
cd ~/linux-lab/light
strace -o trace.log -e trace=openat,read,write ./build/light < samples.txt
less trace.log
```

程序的正常输出仍在终端，系统调用记录写入 `trace.log`。在记录中寻找 `read` 和 `write`，具体调用次数、文件描述符和缓冲长度依赖运行环境，不能假设一行输入必然对应一次 `read`。Shell 在启动 `strace` 之前打开重定向文件，所以追踪记录不一定包含打开 `samples.txt` 的调用。

例如程序提示某文件找不到时，可在记录里查找失败的 `openat` 及其错误码 `ENOENT`，再检查路径与当前目录。`strace` 看不到普通 C 函数的所有内部计算，也不能单凭一次失败调用就断定程序最终失败。如果提示 `Operation not permitted`，检查当前环境是否允许追踪进程。日志可能包含路径和输入数据，分享前请检查敏感信息。

## 练习与错误报告

1. 用 GDB 在 `light_is_on` 断下，记录一组 `value` 和 `threshold`，再用 `next` 和 `continue` 观察下一次调用。说明阈值相等时预期输出是什么。
2. 运行独立的 `crash.c`，记录调用栈和指针值，修复后重新编译。解释为什么修复后的指针有可写的目标。
3. 用 `strace` 记录一次 `light` 的执行，找出至少一条 `read` 或 `write`。说明这条记录反映的是系统调用，而不是源代码里的全部运算。

提交错误报告时，写明 Ubuntu 或 WSL 环境、构建命令、程序参数和输入、预期结果、实际结果，以及能够复现问题的最短步骤。附上相关报错和调用栈，并注明是否使用 `-O0 -g` 重新构建。删除日志里的密码、个人路径和其他敏感信息，保留分析问题所需的上下文。
