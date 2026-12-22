---
title: 第 14 章　从 C 源码到可执行文件
---

# 第 14 章　从 C 源码到可执行文件

上一章的 `gcc hello.c -o hello` 一条命令完成了多个步骤。您熟悉单片机工程中的源文件、头文件和链接器，这里把同样的过程放到 Linux 终端里观察。例子使用独立的 `~/linux-lab/compile` 目录，不依赖其他示例包。

## 准备多文件程序

在 Ubuntu 终端运行以下命令。若尚未安装 GCC 和 binutils，请先安装 `build-essential`。

```bash
mkdir -p ~/linux-lab/compile
cd ~/linux-lab/compile
cat > light.h <<'EOF'
#ifndef LIGHT_H
#define LIGHT_H

int light_is_on(int value, int threshold);

#endif
EOF
cat > light.c <<'EOF'
#include "light.h"

int light_is_on(int value, int threshold)
{
    return value < threshold;
}
EOF
cat > main.c <<'EOF'
#include <stdio.h>
#include "light.h"

int main(void)
{
    int value = 99;
    printf("%d %s\n", value,
           light_is_on(value, 100) ? "ON" : "OFF");
    return 0;
}
EOF
gcc -std=c11 -Wall -Wextra main.c light.c -o light
./light
```

程序输出 `99 ON`。这里的 `main.c` 为了观察构建过程，只使用固定输入。后续练习包的程序另有从标准输入逐行读取数值的功能，两者不要混淆。

## 预处理、编译、汇编和链接

GCC 是构建过程的入口，可以在每个阶段停下来查看结果：

```bash
gcc -std=c11 -E main.c -o main.i
gcc -std=c11 -Wall -Wextra -S main.i -o main.s
gcc -c main.s -o main.o
gcc -std=c11 -Wall -Wextra -c light.c -o light.o
gcc main.o light.o -o light
./light
```

预处理器处理 `#include`、宏和条件编译，生成的 `main.i` 是展开后的 C 文本。编译阶段将 C 翻译成目标架构的汇编文本 `main.s`。汇编器生成目标文件 `main.o`，其中有机器码和尚待链接处理的信息。链接器将所需目标文件及库组合起来，生成可执行文件。GCC 调用链接器时还会按平台配置提供启动代码和默认库。

用 `less main.i` 和 `less main.s` 可以查看中间文件，按 `q` 退出。汇编内容随架构和编译选项变化，不必与他人的输出逐行一致。`-S` 是大写字母，只编译到汇编文件。`-c` 生成目标文件但不执行链接。直接对 `light.c` 使用 `-c` 时，GCC 会自动完成它前面的阶段。

## 声明、定义和符号

`light.h` 中的声明告诉编译器函数的名字、参数和返回类型，`light.c` 中的定义提供函数体。两个源文件都包含同一头文件，编译器就能检查函数定义及调用是否与声明一致。头文件保护宏避免同一次编译中重复包含该声明。

编译后的文件使用符号记录函数或变量的定义与引用。可以检查：

```bash
nm main.o | grep light_is_on
nm light.o | grep light_is_on
```

![nm 显示同一个 light_is_on 符号在 main.o 中标为 U，在 light.o 中标为 T](./assets/14-compiling-and-linking/symbols.png)

通常 `main.o` 中的 `U` 表示引用了尚未在该目标文件中定义的符号，`light.o` 中的 `T` 表示函数在代码区域定义。链接器处理这些引用时找到对应定义。标准库函数也可能在目标文件里显示为未定义符号，这不必然是错误，后续链接或运行时解析可能提供它。

试着只链接 `main.o`：

```bash
gcc main.o -o light-missing
```

此命令应报告 `undefined reference` 和 `light_is_on`，因为链接时没有提供 `light.o`。使用 `gcc main.o light.o -o light` 恢复。若同一个外部函数在多个目标文件中各有一个定义，则通常会报告重复定义。应保留一个定义，并让需要调用它的源文件包含声明。

## 查看 ELF 文件

Linux 上常用 ELF（可执行与可链接格式）保存目标文件、可执行文件和共享库。使用构建工具中的 `file`、`readelf` 查看本机生成的文件：

```bash
file main.o light
readelf -h main.o
readelf -h light
readelf -l light
```

ELF 头中的 `Machine` 显示目标架构，目标文件通常为 `REL`。Ubuntu 的默认配置通常生成位置无关可执行文件，其类型可能显示为 `DYN`，因此不能仅凭 `DYN` 断定它是共享库。`readelf -l` 显示程序头，其中的 `INTERP` 信息给动态链接程序指定加载器路径。具体架构和路径随环境变化。

如果把当前电脑编译出的程序复制到不同架构的开发板，直接运行可能出现 `Exec format error`。请用 `file` 和 `readelf -h` 对照程序与目标设备的架构，再选择适合目标设备的交叉编译工具链。文件有执行权限也不能改变指令架构。

## 静态库与动态库

静态库通常是 `.a` 文件，保存多个目标文件。链接时，链接器按需要从中取出目标文件。下面用已有的 `light.o` 创建库并链接：

```bash
ar rcs liblight.a light.o
gcc main.o -L. -l:liblight.a -o light-static-lib
./light-static-lib
```

`-L.` 将当前目录加入链接器的库搜索目录，`-l:liblight.a` 指定使用这个确切的文件。这里仅说明 `light` 模块来自静态库，并不保证整个程序都是静态链接，C 标准库仍可能动态链接。

动态库通常是 `.so` 文件。下面在当前目录构建共享库，链接时指定它，运行时再临时提供搜索路径：

```bash
gcc -std=c11 -Wall -Wextra -fPIC -c light.c -o light-pic.o
gcc -shared light-pic.o -o liblight.so
gcc main.o -L. -l:liblight.so -o light-shared
LD_LIBRARY_PATH="$PWD" ./light-shared
readelf -d light-shared | grep NEEDED
```

`-fPIC` 生成适合共享库使用的位置无关代码，`-shared` 创建共享库。`readelf -d` 中的 `NEEDED` 记录程序需要的共享库，输出还可能包含 C 标准库。`LD_LIBRARY_PATH` 在这一条命令运行期间提供库搜索目录，不会修改系统配置。共享库可由多个进程分别加载，具体内存共享情况由系统管理。

## 区分链接错误与加载错误

构建时如果链接器报告 `cannot find -l:liblight.so`，请确认共享库已生成、文件名正确，并检查 `-L.` 是否指向库所在目录。构建成功并不保证以后运行时仍能找到库。

运行动态链接程序时，内核启动程序指定的动态加载器，加载器寻找共享库并处理动态符号。试着去掉刚才的临时搜索路径：

```bash
env -u LD_LIBRARY_PATH ./light-shared
```

若系统其他搜索目录中没有同名库，加载器会报告无法打开 `liblight.so`。重新执行 `LD_LIBRARY_PATH="$PWD" ./light-shared` 即可运行。不要移动或删除系统库来制造错误。若可执行文件明明存在却报找不到文件，也可能是 ELF 指定的加载器路径不存在。可用 `readelf -l light-shared` 查看解释器路径，并在目标环境核对该路径与程序架构。

## 动手练习

1. 将 `main.c` 的 `value` 改为 `100`，分别重新编译 `main.o` 并链接静态库和共享库。确认两个程序输出 `100 OFF`。
2. 用 `nm` 比较两个目标文件中 `light_is_on` 的状态，解释为什么单独链接 `main.o` 会失败。
3. 用 `readelf -h` 比较 `main.o` 和 `light-shared` 的文件类型，再用 `readelf -d` 检查动态依赖。记录您自己环境中的架构与加载器路径。
