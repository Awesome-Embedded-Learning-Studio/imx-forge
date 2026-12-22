---
title: 第 21 章　用 Shell 脚本简化每天的工作
---

# 第 21 章　用 Shell 脚本简化每天的工作

每次修改 C 程序后，您可能都要进入目录、运行 `make`，再用样本文件检查结果。Shell 脚本把这些命令写进文件，按顺序执行。本章使用 Ubuntu 24.04 或 WSL2 的 Bash，在电脑上构建并部署光照示例，不需要连接开发板。

## 第一个脚本和执行权限

如果还没有光照示例，请按[卷首准备说明](./index.md#light-lab)准备 `~/linux-lab/light`。进入工作副本，新建脚本：

```bash
cd ~/linux-lab/light
nano hello.sh
```

输入下面的内容，保存并退出编辑器：

```bash
#!/usr/bin/env bash
printf '工作目录：%s\n' "$PWD"
printf '准备编译 light\n'
```

第一行称为 shebang，系统直接执行脚本时据此选择解释器。`printf` 的 `%s` 接收后面的字符串，`\n` 表示换行。运行它有两种方式：

```bash
bash hello.sh
chmod u+x hello.sh
./hello.sh
```

两次都应显示当前工作目录和准备编译的提示。`bash hello.sh` 让 Bash 读取文件，不要求脚本有执行权限。`chmod u+x` 给文件所有者增加执行权限，之后 `./hello.sh` 才能直接执行。`./` 指当前目录，Shell 通常不会在当前目录自动搜索命令。

若出现 `Permission denied`，用 `ls -l hello.sh` 检查权限。若提示解释器不存在，确认首行准确且文件使用 Linux 换行符。不要为了运行自己的脚本使用 `sudo`，也不要执行来源不明的脚本。

## 参数、变量和引号

Shell 变量赋值时，等号两侧不能有空格。把 `hello.sh` 改成：

```bash
#!/usr/bin/env bash
name=${1:-light}
printf '程序名：%s\n' "$name"
printf '参数个数：%s\n' "$#"
```

运行 `./hello.sh`，程序名应为 `light`，参数个数为 0。运行 `./hello.sh 'my light'`，程序名是一整个 `my light`，参数个数为 1。`$1` 是第一个位置参数，`$#` 是参数个数，`${1:-light}` 在第一个参数不存在或为空时使用默认值。

双引号允许 `$name` 展开，同时保留其中的空格，使它仍是一个参数。单引号里的 `$name` 则作为普通文字。路径和变量展开通常都要加双引号，例如 `"$HOME/linux-lab/light"`。直接输入 `name = light` 会让 Shell 把 `name` 当成命令，而不是赋值。

## 条件判断与退出状态

Linux 命令结束时返回退出状态，0 表示成功，非 0 表示失败。`$?` 保存上一条命令的状态，所以要在其他命令运行前读取：

```bash
./build/light 70000 < samples.txt
echo "$?"
```

如果还没有 `build/light`，先在工作副本运行 `make`。阈值超出 0 到 65535 时，程序应显示用法并返回 2。接着执行的 `echo` 本身也有退出状态，不能再用后面的 `$?` 读取程序的状态。

脚本可直接用 `if` 判断命令是否成功。下面这段和下一节的循环都写在脚本里试，例如把它们依次加到 `hello.sh` 末尾，再执行 `./hello.sh`。别直接粘贴到交互终端，失败时 `exit` 会退出当前 Shell：

```bash
if make; then
    printf '构建成功\n'
else
    printf '构建失败，请检查前面的报错\n' >&2
    exit 1
fi
```

`then` 开始成功分支，`else` 处理失败，`fi` 结束判断。`>&2` 把提示写到标准错误。`exit 1` 立即结束脚本，并向调用者报告失败。对于文件条件，`[ -f "$file" ]` 检查普通文件是否存在，方括号内外的空格都不可省略。

## 循环与函数

循环适合用不同阈值重复同一个检查。函数可以给一组命令起名字，函数内的 `$1` 是调用函数时传入的第一个参数：

```bash
show_result() {
    local threshold=$1
    printf '阈值 %s：\n' "$threshold"
    ./build/light "$threshold" < samples.txt
}

for threshold in 100 120; do
    show_result "$threshold" || exit 1
done
```

`local` 使变量属于函数。`for` 依次取两个阈值，`|| exit 1` 在函数返回非零状态时结束脚本。默认样本是 99、100、120，当阈值为 100 时只有 99 对应 `ON`。阈值为 120 时，99 和 100 对应 `ON`，120 仍为 `OFF`，因为程序使用严格小于判断。

## 编写本地部署脚本

部署在这里指复制到您自己家目录的运行目录，不涉及开发板。下面的脚本可以从任何当前目录运行，它先找到自身所在的项目目录。用 `nano deploy.sh` 创建文件并写入：

```bash
#!/usr/bin/env bash
set -u

if [ "$#" -gt 1 ]; then
    printf '用法：%s [部署目录]\n' "$0" >&2
    exit 2
fi

project_dir=$(cd -- "$(dirname -- "$0")" && pwd) || exit 1
destination=${1:-"$HOME/linux-lab/deploy"}
cd -- "$project_dir" || exit 1

if ! make; then
    printf '构建失败，停止部署\n' >&2
    exit 1
fi

if ! ./build/light 120 < samples.txt; then
    printf '样本检查失败，停止部署\n' >&2
    exit 1
fi

if ! mkdir -p -- "$destination"; then
    printf '无法创建部署目录\n' >&2
    exit 1
fi
if ! cp -- build/light samples.txt "$destination/"; then
    printf '复制失败，请检查部署目录\n' >&2
    exit 1
fi
printf '已复制到 %s\n' "$destination"
```

`$(...)` 取命令的标准输出，`set -u` 让未设置的变量展开时报错。每次构建都显式检查 `make` 的状态，失败时在复制之前退出，所以不会因为旧的 `build/light` 仍然存在就继续部署。样本检查仅确认程序成功处理输入，不会自动比对输出是否正确。目标目录已有同名 `light` 或 `samples.txt` 时，`cp` 会覆盖它们，请使用专门的练习目录。

```bash
chmod u+x deploy.sh
./deploy.sh
cd ~/linux-lab/deploy
./light 120 < samples.txt
```

预期最后三行为 `99 ON`、`100 ON`、`120 OFF`。也可在项目目录运行 `./deploy.sh "$HOME/linux-lab/my deploy"`，检查含空格的路径。若报 `make: command not found`，检查卷首的环境准备。若复制失败，检查目录权限及剩余空间。修正问题后重新运行脚本。

## 练习：确认失败时停下

回到项目目录，故意多给脚本一个参数：

```bash
cd ~/linux-lab/light
./deploy.sh one two
echo "$?"
```

![deploy.sh 收到两个参数时显示用法，紧接着查询退出状态得到 2，终端没有编译和复制消息](./assets/21-shell-scripting/argument-error.png)

1. 找出脚本中返回 `2` 的那一行。执行到那里时，脚本有没有运行过 `make`？
2. 在项目目录执行 `make -B CC=false`，它会模拟编译器失败。再临时把脚本中的 `make` 改为 `make -B CC=false`，使用新的空部署目录运行脚本，确认返回非零且没有创建该目录。完成后把脚本改回 `make`。不要删除已有成果来模拟失败。
3. 给脚本增加阈值循环，分别运行 100 和 120。让每次程序失败时退出，并比较两组输出。用 `bash -n deploy.sh` 检查语法，再实际执行，因为语法检查不会验证路径或构建结果。
