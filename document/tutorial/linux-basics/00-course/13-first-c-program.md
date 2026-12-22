---
title: 第 13 章　在 Linux 下运行第一个 C 程序
---

# 第 13 章　在 Linux 下运行第一个 C 程序

您已经会写单片机 C 程序，现在可以在 Ubuntu 终端里完成一次编译和运行。这里使用 Ubuntu 24.04 或 WSL2 中的 Ubuntu，生成的程序运行在当前 Linux 环境中，不会生成开发板固件。

## 安装并检查构建工具

已经做过第 2 章的读者，直接执行最后两行确认工具版本。刚从这里开始的读者，在 Ubuntu 终端安装 `build-essential`。这个软件包会带上 GCC、`make` 等构建工具，安装时需要网络和 sudo 权限。

```bash
sudo apt update
sudo apt install build-essential
gcc --version
make --version
```

看到版本信息即可继续，版本号会随系统更新而变化。如果 `apt update` 提示无法连接软件源，请检查网络和软件源配置后重试。如果提示用户不在 sudoers 中，请联系系统管理员。安装完成后仍提示 `gcc: command not found`，请确认打开的是刚才安装工具的 Ubuntu 环境。

## 编写并运行 hello

创建练习目录，然后用编辑器创建 `hello.c`。也可以直接运行下面的命令，其中 `EOF` 是输入结束标记，不属于 C 代码。

```bash
mkdir -p ~/linux-lab/compile
cd ~/linux-lab/compile
cat > hello.c <<'EOF'
#include <stdio.h>

int main(void)
{
    printf("Hello, Linux!\n");
    return 0;
}
EOF
gcc -std=c11 -Wall -Wextra hello.c -o hello
./hello
```

正常输出为 `Hello, Linux!`。GCC 读取源文件，完成编译和链接，`-o hello` 指定输出文件名。`-std=c11` 选择 C11 语言标准，`-Wall -Wextra` 打开两组常用警告，并不代表打开了所有警告。

`./hello` 中的 `./` 指当前目录。直接输入 `hello` 时，Shell 通常只在 `PATH` 指定的目录查找命令，当前目录不一定在其中。如果提示找不到 `./hello`，先用 `pwd` 和 `ls -l hello` 确认位置与文件是否存在，再检查前面的编译命令是否成功。不要为了执行这个程序给整个目录随意增加权限。

## 命令行参数与退出状态

单片机程序常从外设或固件配置读取参数。Linux 程序还可以从启动命令接收字符串。新建 `args.c`：

```bash
cat > args.c <<'EOF'
#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s NAME\n", argv[0]);
        return 1;
    }
    printf("Hello, %s!\n", argv[1]);
    return 0;
}
EOF
gcc -std=c11 -Wall -Wextra args.c -o args
./args Linux
echo $?
./args
echo $?
```

![传入 Linux 时程序打印问候语并返回 0，不带参数时打印用法并返回 1](./assets/13-first-c-program/exit-status.png)

第一次输入了 `./args Linux`，为什么 `argc` 等于 2？因为程序名本身也占一个位置。`argv[0]` 是 `./args`，`argv[1]` 才是传进来的字符串 `Linux`。第二次只输入了程序名，`argc` 等于 1，程序就走到了打印用法的分支。要把参数当作数值使用，还需转换并检查输入。

两次 `echo $?` 的输出分别对应 `main()` 末尾的 `return 0` 和出错分支的 `return 1`。按惯例，零表示成功，非零表示失败。`$?` 只保存最近一条命令的状态，所以要紧跟程序读取。

## 标准输入、输出与错误

程序启动时通常有三个标准流。标准输入 `stdin` 用于读取数据，标准输出 `stdout` 用于输出结果，标准错误 `stderr` 用于输出诊断。它们默认常连接终端，但可以分别重定向。

创建一个读取一行并回显的小程序：

```bash
cat > echo_line.c <<'EOF'
#include <stdio.h>

int main(void)
{
    char line[128];
    if (fgets(line, sizeof line, stdin) == NULL) {
        fprintf(stderr, "cannot read a line\n");
        return 1;
    }
    printf("input: %s", line);
    return 0;
}
EOF
gcc -std=c11 -Wall -Wextra echo_line.c -o echo_line
printf 'hello\n' > input.txt
./echo_line < input.txt > output.txt 2> error.txt
cat output.txt
cat error.txt
```

`<` 从文件提供标准输入，`>` 把标准输出写入文件，`2>` 单独保存标准错误。成功时 `output.txt` 内容为 `input: hello`，`error.txt` 为空。`>` 和 `2>` 会覆盖已有目标文件，请只在练习目录使用这些文件名。`fgets` 最多读入缓冲区可容纳的字符，本例不负责把超长输入拼成完整的一行。

也可以执行 `./echo_line < /dev/null`，它会因没有输入而向标准错误输出诊断。执行 `echo $?` 可以检查非零退出状态。如果输入重定向本身指向不存在的文件，Shell 会先报错，程序可能根本没有启动。

## 读懂错误与警告

编译器常显示文件名、行号和诊断信息。错误通常使编译失败，警告指出可疑写法，但在没有 `-Werror` 时仍可能生成程序。请从第一条诊断开始检查，再重新编译，后面的错误有时是前面一处语法错误引起的。

例如，把 `hello.c` 中 `printf` 这一行末尾的分号暂时删掉，再执行：

```bash
gcc -std=c11 -Wall -Wextra hello.c -o hello
echo $?
```

GCC 会报告语法错误，具体文字和行号可能因版本而异。恢复分号后重新编译，确认状态为零，再运行 `./hello`。编译失败时，原先成功生成的 `hello` 可能仍然存在，运行它不能证明刚才的源码已经编译成功。

要观察警告，可以在 `main` 内加入 `int unused = 1;` 并重新编译。GCC 通常会提示变量未使用。检查它是否确实多余，然后删除这一行。`-Werror` 可将警告视为错误，但学习阶段更重要的是理解诊断，而不是盲目关闭它。

## 动手练习

1. 修改 `args.c`，让它要求两个用户参数，并依次打印。分别检查参数不足和参数正确时的退出状态。
2. 用输入文件运行 `echo_line`，把标准输出和标准错误分别保存，检查两个文件。再用 `/dev/null` 作为输入，比较结果。
3. 故意在练习副本中删除一个分号，记录第一条编译错误。恢复代码后确认编译状态和程序输出。
