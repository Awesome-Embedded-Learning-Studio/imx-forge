---
title: 第 17 章　获取和管理工程源码
---

# 第 17 章　获取和管理工程源码

开发板的软件通常由许多文件组成，光有一个能编译的 `main.c` 还不够。您需要知道源码从哪里来、当前使用哪个版本，以及自己改了什么。Git 可以记录项目文件的版本历史。本章使用 `~/linux-lab/light` 的独立副本练习，所有提交只写入这个练习仓库，不修改或提交 imx-forge 上游仓库。

## Git 仓库和源码从哪里来

Git 仓库包括工作目录中的文件和 `.git` 中的版本数据。工作目录供您编辑和编译，提交（commit）记录一次选定的文件状态，并带有作者、时间和说明。分支是指向某个提交的可移动名称，标签通常给特定版本起名字。提交 ID 用于区分提交，它不是源码版本的简短文字说明。

获取开源工程时，先阅读项目提供的仓库地址、许可证、构建说明和依赖要求。联网后可按项目文档提供的实际地址执行 `git clone`，例如命令形式为 `git clone 仓库地址 目标目录`。克隆会下载仓库历史并创建本地工作目录，默认远程名通常为 `origin`。克隆本身不会给您上游的写权限，您也不需要推送才能在本地阅读和编译。下载压缩包也能得到文件，但通常没有 Git 历史。

本章不要求联网。下面把已经复制的 `light` 文件放进新目录，作为练习的起点。先检查 Git 和原副本：

```bash
git --version
ls -la ~/linux-lab/light
```

如果 Git 不存在，请按课程环境准备说明处理，本章不安装软件。如果原目录不存在，请先按照课程准备说明复制示例。后面的命令都在新建的隔离目录里执行，不在 `~/linux-lab/light` 或 imx-forge 仓库中初始化 Git。

## 建立可重复的隔离练习

请在同一个终端连续执行本章命令。`mktemp` 为每次练习创建不同的目录。这里只复制卷首的五个文件，不带上原来的构建结果或 Git 历史。

```bash
lab=$(mktemp -d "$HOME/linux-lab/git-practice.XXXXXXXX")
printf '练习目录：%s\n' "$lab"
cp ~/linux-lab/light/{Makefile,light.c,light.h,main.c,samples.txt} "${lab:?练习目录创建失败}/" && cd "$lab"
pwd
ls -a
```

确认 `pwd` 与刚才打印的目录相同，五个文件都在，而且没有 `.git` 目录，才继续执行。下面先告诉 Git 忽略本机和 ARM 的构建目录，再把五个文件和这份忽略规则一起保存下来。

```bash
printf '/build/\n/build-arm/\n' > .gitignore
git init -b main
git config --local user.name 'Lab Learner'
git config --local user.email 'learner@example.invalid'
git add .gitignore Makefile light.c light.h main.c samples.txt
git status --short
git commit -m 'Record light baseline'
git status --short
```

`git config --local` 只修改这个练习仓库的配置。示例身份仅用于本地练习，正式协作时请遵循项目要求。第一次 `status` 应列出待提交文件，提交后第二次通常没有输出。若 `mktemp` 报父目录不存在，先确认 `~/linux-lab/light` 已按课程准备好。若复制时报文件不存在，核对源目录，不要继续提交不完整的副本。

检查所在位置和仓库范围：

```bash
pwd
git rev-parse --show-toplevel
git remote -v
```

前两条应指向刚打印的练习目录，最后一条应无输出，说明它没有配置远程仓库。如果不符合，请停下并重新进入打印出的目录。不要对不认识的仓库执行提交或恢复命令。练习结束后可以保留目录，重做时再运行上述准备步骤创建新目录，无需删除旧文件。

## 查看版本与切换

```bash
git log --oneline --decorate
git rev-parse HEAD
git branch --show-current
git tag
```

第一行显示简短历史，第二条显示当前完整提交 ID，第三条应显示 `main`。新仓库还没有标签，因此 `git tag` 通常没有输出。实际项目可能提供发布标签，例如 `v1.2`，也可能要求使用具体提交 ID。版本名应以项目发布说明为准，不要假设每个仓库都有同名标签。

在练习仓库给基线建标签，再创建实验分支：

```bash
git tag lab-baseline
git switch -c experiment
git branch --show-current
```

现在输出应是 `experiment`。切换分支会更新工作目录中的已跟踪文件。切换前用 `git status` 检查未提交的修改，如果修改会被覆盖，Git 通常会拒绝切换。请先检查和保存自己的工作，不要盲目丢弃。

在已有开源仓库中，`git switch --detach 标签或提交ID` 可查看某个提交，此时处于游离 HEAD，新的提交不会自动属于原分支。阅读完成后用 `git switch 分支名` 返回，若要保留实验提交，应先创建分支。本章用分支练习，避免把实验提交留在游离状态。

## 修改、检查和提交

工作目录是您正在编辑的文件。暂存区保存下一次提交准备采用的内容，`git add` 把指定文件当时的内容放进去，之后再编辑并不会自动更新暂存区。

在 `experiment` 分支给 `light.c` 加一行说明，保持程序行为不变：

```bash
printf '\n/* Practice: compare the reading with the threshold. */\n' >> light.c
git status --short
git diff
make
printf '99\n100\n' | ./build/light
```

`git diff` 应显示新增注释，程序应输出 `99 ON` 和 `100 OFF`。`make` 生成的 `build/` 被 `.gitignore` 忽略，通常不会出现在未跟踪文件中。忽略规则不会自动停止跟踪已经加入仓库的文件，也不应被当作保护密码的工具。

```bash
git add light.c
git status --short
git diff --cached
```

![git add 之前 M 出现在第二列，暂存 light.c 之后 M 移到第一列](./assets/17-git-basics/staging.png)

留意 `M` 前面的空格。`git status --short` 的第一列比较暂存区和上一次提交，第二列比较工作区和暂存区。如果暂存后又编辑了文件，您甚至会看到 `MM`。这时分别运行 `git diff --cached` 和 `git diff`，看清哪些内容会进入下一次提交。

确认暂存区里只有刚加的注释和空行，再提交：

```bash
git commit -m 'Document threshold comparison'
git log --oneline --decorate -2
git status --short
```

提交后应能看到两条历史，状态应为空。如果 `make` 失败，先检查当前目录和第一条报错。若提交失败，检查是否仍在练习目录以及本地身份配置，不要改全局配置来完成本实验。

## 对照基线和子模块

实验提交已经保存在 `experiment`，现在可以比较两个版本：

```bash
git diff lab-baseline experiment -- light.c
git switch main
git log --oneline -2
git switch experiment
```

切到 `main` 后，文件回到基线内容，日志只显示基线提交。切回 `experiment` 后，注释重新出现。若您还有自己的未提交修改，请先用 `git status` 和 `git diff` 检查，保存需要的内容后再切换。切换不会清除未跟踪的构建产物，重新编译前要考虑旧产物是否适用。

有些工程用 Git 子模块引用另一个仓库。父仓库记录子模块应使用的特定提交，并在 `.gitmodules` 中记录路径和地址。普通克隆后子模块目录可能尚未填充。项目要求时，可在取得许可和网络后执行 `git submodule update --init --recursive`，它会按记录初始化嵌套子模块并可能联网。请先检查 `.gitmodules` 的地址是否可信，不要盲目执行来源不明工程的构建脚本。练习仓库没有子模块，下面的只读检查通常不输出内容：

```bash
git submodule status
```

如果子模块已初始化，其工作目录仍是单独的仓库。在子模块里切换版本或修改文件后，父仓库可能显示子模块状态改变。提交父仓库的新指针不会自动替您提交或上传子模块里的修改。

## 记录版本和动手题

报告构建结果时，记录仓库来源、完整提交 ID、分支或标签、子模块状态、是否有未提交修改，以及编译选项和工具链版本。同一份源码搭配不同配置或编译器也可能得到不同结果，所以提交 ID 不能单独保证复现。分享前检查输出中是否含个人路径或其他敏感信息。

1. 在练习仓库记录 `git rev-parse HEAD` 的结果，比较 `main` 与 `experiment` 中 `light.c` 的差异。为什么分支名不足以永久标识一次提交？
2. 再给 `light.c` 添加一条注释，执行 `git add light.c` 后继续修改该文件。分别用 `git diff` 和 `git diff --cached` 查看两处差异，说明下一次提交包含哪一部分。
3. 如果收到一个包含 `.gitmodules` 的工程，您会先检查哪些地址和版本信息？解释为什么只复制父仓库的文件可能不能得到子模块源码。
