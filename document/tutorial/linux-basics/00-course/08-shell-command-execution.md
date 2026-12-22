---
title: 第 8 章　敲下一条命令之后发生了什么？
---

# 第 8 章　敲下一条命令之后发生了什么？

在终端输入 `ls` 并按下回车后，Shell 会读取这一行，解析命令和参数，再执行相应操作。理解这个过程，遇到找不到命令、输出去了哪里等问题时，就能逐步检查。本章示例以 Ubuntu 24.04 和 WSL2 中常用的 Bash 为准。

## Shell 怎样找到命令

终端窗口负责接收输入和显示输出，Shell 是读取并解释命令的程序。Bash 有一些自己实现的内建命令，例如 `cd`，因为改变当前目录需要影响当前 Shell。外部命令则是独立的可执行文件，例如系统中的 `ls`。查看当前 Bash 对名字的解释：

```bash
type cd
type ls
type -a ls
```

`type` 的结果可能受别名和系统配置影响，`type -a` 会列出 Bash 能找到的同名定义和程序。执行简单的外部命令时，Shell 通常创建子进程运行程序，并在前台命令结束后再次显示提示符。参数交给程序解释，例如 `ls -l` 中的 `-l`。

## PATH 和当前目录

输入不含斜杠的外部命令名时，Bash 会在环境变量 `PATH` 所列的目录中查找程序。目录之间用冒号分隔：

```bash
printf '%s\n' "$PATH"
command -v ls
```

`command -v` 显示当前 Shell 找到的命令。名字含有斜杠时，Shell 按给出的路径查找，不再通过 `PATH` 搜索。`./tool` 指当前目录下的 `tool`，并不表示当前目录默认就在 `PATH` 中。

在自己的实验目录创建一个小脚本，无需编译：

```bash
mkdir -p ~/linux-lab/command-lab
cd ~/linux-lab/command-lab
printf '#!/bin/bash\nprintf "hello from lab\\n"\n' > hello-lab
chmod u+x hello-lab
./hello-lab
```

脚本开头的 `#!/bin/bash` 告诉系统用 Bash 解释它。最后一条命令应显示 `hello from lab`。如果出现 `Permission denied`，检查 `ls -l hello-lab` 中所有者是否有执行权限。若显示找不到文件，先用 `pwd` 和 `ls` 检查当前目录和文件名。

![当前目录不在 PATH 中时，直接输入 hello-lab 找不到命令，指定 ./hello-lab 后脚本输出 hello from lab](./assets/08-shell-command-execution/path.png)

图中的两次尝试都在同一个目录。第一次，Bash 只去 `PATH` 列出的目录里找。第二次，多了 `./`，Bash 就到当前目录找这个脚本。不要为了少打这两个字符把 `.` 加进 `PATH`，以免意外运行同名程序。

## 环境变量怎样传给程序

变量可以给 Shell 保存值。用 `export` 标记后的环境变量会传给之后启动的子进程，子进程对自己环境的修改不会反过来改变父 Shell。观察下面的过程：

```bash
LAB_NAME='first lab'
printf '%s\n' "$LAB_NAME"
export LAB_NAME
bash -c 'printf "child: %s\n" "$LAB_NAME"'
```

`$LAB_NAME` 取变量的值，双引号使带空格的值作为一个参数传递。单引号中的内容由新启动的 Bash 解释。关闭当前终端后，本次设置通常就消失了。

也可以只给一条命令设置环境变量，而不改变当前 Shell 里的值：

```bash
LAB_NAME='temporary' bash -c 'printf "%s\n" "$LAB_NAME"'
printf '%s\n' "$LAB_NAME"
```

第一条显示 `temporary`，第二条仍显示 `first lab`。如果希望以后打开交互式 Bash 时设置变量，可以用您熟悉的编辑器在 `~/.bashrc` 末尾添加一行：

```bash
export LAB_NAME='first lab'
```

保存后打开新的 Bash 终端检查 `printf '%s\n' "$LAB_NAME"`，也可在当前 Bash 中执行 `source ~/.bashrc` 重新读取配置。`.bashrc` 可能还有其他设置，修改前请保留原内容。若修改后终端报错，检查新增行的引号和等号，修正后重新读取。不同 Shell 或非交互式会话使用的启动文件可能不同。

## 标准输入和输出

许多命令使用三条标准数据流。标准输入通常来自键盘，标准输出通常显示正常结果，标准错误通常显示错误信息。它们默认都可能出现在终端中，但可以分别改变去向。

在实验目录试试：

```bash
printf 'alpha\nbeta\n' > input.txt
cat < input.txt
ls input.txt missing-file > output.txt 2> errors.txt
cat output.txt
cat errors.txt
```

`<` 把文件接到命令的标准输入，`>` 把标准输出写入文件，`2>` 把标准错误写入另一个文件。`ls` 能列出 `input.txt`，也会报告找不到 `missing-file`。两个文件分别保存了输出和错误，具体报错文字取决于系统语言。

注意 `>` 和 `2>` 会覆盖目标文件的原内容，执行前请确认路径。`>>` 追加标准输出，`2>>` 追加标准错误。这里使用实验目录中的专用文件，请勿把重定向目标写成需要保留的文件。如果误覆盖了文件，停止继续写入，并从您已有的备份恢复。

## 管道把输出交给下一条命令

管道符 `|` 把左侧命令的标准输出接到右侧命令的标准输入。用刚才的文件练习：

```bash
cat input.txt | grep 'beta'
printf 'beta\n' >> input.txt
cat input.txt | grep 'beta' | wc -l
```

第一条显示匹配 `beta` 的行。追加一行后，第二条数出匹配行数，应得到 `2`。这里 `grep` 查找包含指定文字的行，`wc -l` 统计收到的行数。管道默认传递标准输出，不会自动把标准错误交给下一条命令。

如果没有匹配结果，检查文字大小写、文件内容和当前目录。管道中的每个命令各做一件事，您可以先单独运行左侧命令，确认输出后再加上下一段。

## 退出码和错误检查

命令结束后会返回一个退出码。通常 `0` 表示成功，非零表示出现错误或特定条件。Bash 的 `$?` 保存上一条命令的退出码，请紧接着查看，因为下一条命令也会更新它：

```bash
grep 'alpha' input.txt
echo $?
grep 'not-present' input.txt
echo $?
```

第一条找到匹配行，退出码通常为 `0`。第二条没有匹配行，`grep` 返回 `1`，这与读取文件出错不同。具体含义应查看相应命令的说明，不要把所有非零值都理解成同一种故障。

对于管道，Bash 默认报告最后一条命令的退出码。例如 `grep 'not-present' input.txt | wc -l` 中，即使 `grep` 没找到内容，`wc` 仍可能成功输出 `0`。紧接着执行 `echo "${PIPESTATUS[@]}"`，您会看到 `1 0`，分别对应 `grep` 和 `wc`。

## 练习

1. 用 `type` 比较 `cd` 和 `cat`，再用 `command -v` 查看 `cat` 的位置。系统显示的实际路径可能不同。
2. 在实验目录创建一份包含三行文字的文件，用管道筛选其中一类文字并统计行数。把筛选结果保存到一个新文件，确认原文件仍在。
3. 分别查找存在和不存在的文字，每次紧接着查看 `$?`。再尝试读取一个不存在的文件，观察标准错误和退出码。
4. 在当前终端设置一个您自己命名的环境变量，让子 Bash 显示它。关闭终端前确认哪些设置只是临时的，哪些已写进您的 Bash 配置文件。
