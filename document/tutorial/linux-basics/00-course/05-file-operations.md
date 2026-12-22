---
title: 第 5 章　文件与目录的日常操作
---

# 第 5 章　文件与目录的日常操作

您已经有一个 `~/linux-lab` 练习目录。本章在里面准备一份小项目，整理文件、查找内容，再把它打包。所有例子都不需要开发板，也不需要管理员权限。

终端中的删除通常不会经过桌面回收站。执行带有 `rm` 的命令前，请确认当前目录和要删除的名字。练习中若看到“文件已存在”，先查看它，别急着覆盖。

## 准备一份练习项目

先进入已有的练习目录，检查位置，再创建本章专用目录。`mkdir` 不带 `-p` 时，如果目录已经存在会报错，这样可以避免悄悄复用上次的练习。

```bash
cd ~/linux-lab
pwd
mkdir file-practice
cd file-practice
mkdir src notes archive
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > src/main.c
printf 'board=demo\nport=115200\n' > notes/config.txt
touch notes/todo.txt
ls -l src notes
```

`printf` 把示例文字写入文件，`>` 会覆盖已有文件，所以这里先创建了全新的目录。`touch` 对不存在的文件会创建空文件，对已有文件则更新修改时间，并不清空内容。`ls -l` 显示文件名、大小和其他属性，检查 `src` 里是否有 `main.c`，`notes` 里是否有两个文本文件。

如果 `cd ~/linux-lab` 失败，请先确认之前的练习目录在哪里，不要改用系统目录。若 `mkdir file-practice` 提示目录已存在，检查其中内容后，可以选择一个尚不存在的名字重新练习，后续命令中的目录名也随之更换。

## 复制、改名与删除

确认当前位置是 `file-practice` 后，执行下面的命令。

```bash
pwd
cp -i notes/config.txt notes/config.backup.txt
mv -i notes/todo.txt notes/tasks.txt
ls -l notes
```

`cp` 复制文件，`mv` 在这里更改文件名。两个命令的 `-i` 选项会在目标已存在时询问是否覆盖，拿不准就输入 `n`。`mv` 也能把文件移到另一个目录，例如 `mv -i notes/tasks.txt archive/`。检查 `ls -l archive`，文件应在新位置，原位置不再有它。要恢复则运行 `mv -i archive/tasks.txt notes/`。

现在删除刚才创建的空练习文件，再检查目录。

```bash
rm -i notes/tasks.txt
ls -l notes
```

`rm -i` 会逐项询问，确认目标后输入 `y`。如果要试试怎样删除空目录，可以执行 `mkdir empty-test`，再执行 `rmdir empty-test`。目录里还有文件时，`rmdir` 会拒绝删除。请把 `archive` 留给后面的打包练习。

## 空格和通配符

文件名里可以有空格，但 shell 默认用空格分隔参数。用引号把整个路径括起来，或者用反斜杠转义空格。

```bash
cp -i notes/config.txt 'notes/board config.txt'
ls -l 'notes/board config.txt'
ls -l notes/board\ config.txt
```

单引号中的空格和 `*` 都按普通字符处理。未加引号的 `*` 则由 shell 在运行命令前展开，匹配当前位置相应的名字。先用 `ls` 看清匹配结果，不要直接拿不熟悉的通配符删除文件。

```bash
ls -l notes/*.txt
ls -l 'notes/*.txt'
```

第一行列出 `notes` 中以 `.txt` 结尾的文件。第二行寻找字面上名为 `*.txt` 的文件，通常会提示找不到，这个提示是预期结果。默认情况下，`*` 不会匹配以点开头的隐藏文件，也不会跨目录分隔符。按 Tab 补全文件名时，终端通常会替您处理空格，补全后仍要核对路径。

通配符展开后的结果会成为命令的参数。比如 `notes/*.txt` 匹配三个文件时，命令实际上会收到三个路径。没有匹配项时，默认 Bash 通常保留原样交给命令，因此报错中可能出现星号。您还可以用 `ls -ld notes` 看目录自身，而用 `ls -l notes` 看目录内的文件。

## 阅读和搜索

小文件可以直接显示，大文件可用分页器查看。`less` 打开后按方向键或空格向下看，按 `q` 返回终端。

```bash
cat notes/config.txt
less src/main.c
head -n 1 src/main.c
tail -n 1 src/main.c
```

`head` 和 `tail` 分别显示开头与结尾，这里的 `-n 1` 表示一行。查文件名和查文件内容是两件事。

```bash
find . -name '*.c'
grep -n 'port' notes/config.txt
grep -rn 'board' notes
```

`find` 从当前目录向下查找文件名，给 `*.c` 加引号是为了让 `find` 自己匹配。`grep -n` 显示匹配行及行号，`-r` 递归搜索目录。找不到匹配时 `grep` 通常没有输出，退出状态为 1，不一定是命令故障。若提示权限不足，检查搜索路径，不要直接加管理员权限。

例如，您记得配置里有串口速度，却忘了具体放在哪个文件，可以先用 `find notes -name '*.txt'` 查看候选文件，再用 `grep -n '115200' notes/*.txt` 查内容。输出中的文件名和行号能帮助您回到原文件检查上下文。搜索结果只是包含指定文字的行，不代表这项配置一定正在被程序使用。

## 软链接和硬链接

在练习目录里创建两种链接，再观察它们。

```bash
ln -s config.txt notes/config-link.txt
ln notes/config.txt notes/config-hard.txt
ls -li notes/config*.txt
cat notes/config-link.txt
```

如果详细列表太宽，可以只看编号和名字，再用 `readlink` 读出软链接保存的路径。`-i1` 的最后一个字符是数字 `1`，表示每行只列一个名字。

```bash
ls -i1 notes/config*.txt
readlink notes/config-link.txt
```

![config-hard.txt 和 config.txt 的编号同为 65791，config-link.txt 的编号为 65792，readlink 显示 config.txt](./assets/05-file-operations/inode.png)

先看最左列。`ls -i` 显示的数字叫索引节点号。在同一个文件系统里，图中两行 `65791` 指向同一个文件。硬链接给它多起了一个名字，改动其中一处，另一处读到的内容也会变。您的编号会不同，只要比较哪两行相同就行。

再看 `readlink` 的输出。软链接保存的是目标路径 `config.txt`，查找起点是链接所在的 `notes` 目录，所以能找到 `notes/config.txt`。

移走或删除原名后，软链接可能找不到目标，硬链接通常仍能访问内容。硬链接一般不能跨文件系统，也不能这样用于目录。如果软链接显示目标不存在，请检查 `ls -l notes/config-link.txt` 中记录的路径。链接创建失败并提示目标名字已存在时，先确认它是什么，不要覆盖已有资料。

## 归档、校验和解压

收到别人提供的压缩包时，应从可信渠道取得文件，再把计算出的摘要与发布者通过可信渠道提供的摘要比较。摘要一致只能说明文件与该摘要对应，摘要本身的来源可靠才有意义。本地也可以练习这个流程，无须下载。

```bash
tar -czf archive/project.tar.gz src notes
sha256sum archive/project.tar.gz > archive/project.tar.gz.sha256
sha256sum -c archive/project.tar.gz.sha256
tar -tzf archive/project.tar.gz
```

`tar -czf` 创建 gzip 压缩归档，`-t` 列出包内路径。校验应显示 `OK`。这里的摘要和压缩包在同一台电脑上生成，只能练习检查文件是否变化，不能证明下载来源可信。校验失败时先停止解压，核对文件和摘要是否对应，必要时重新获取，别修改摘要来迎合文件。

解压前检查包内路径，拒绝包含绝对路径或 `..` 的可疑条目。只处理可信归档，并解压到新建的空目录，避免覆盖已有文件。

```bash
mkdir extracted
tar -xzf archive/project.tar.gz -C extracted
ls -l extracted/src extracted/notes
tar -czf archive/repacked.tar.gz -C extracted src notes
tar -tzf archive/repacked.tar.gz
```

最后一条命令检查重新打包的内容。重新打包后的压缩包字节和摘要不一定与原包相同，这不代表文件内容一定有差异。`tar`、`sha256sum` 或其他命令若提示找不到，请记录提示并检查环境，本章不要求安装软件。

下载归档时，也应先确认保存路径和文件名，避免覆盖本地文件。下载中断或磁盘空间不足都可能造成文件不完整，校验失败后保留错误信息，检查网络和剩余空间，再从可信来源重新获取。解压完成后仍需检查目录内容，归档工具成功退出只能说明它完成了操作，不能替您判断文件是否适合运行。

## 自己动手检查

在 `file-practice` 里，新建 `notes/check.txt`，写入一行包含 `board` 的文字。复制一份到 `archive`，再用 `grep -n` 找出那一行。用 `find` 找到两个同名文件，确认一个在 `notes`，另一个在 `archive`。

然后将这两个目录一起打包到一个**尚不存在的新文件名**，先列出归档内容，再解压到新建的空目录核对。每一步都用 `pwd` 和 `ls` 检查位置与结果，练习资料保留在 `~/linux-lab` 中即可。
