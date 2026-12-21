# Shell 从哪里来

咱们的虚拟机能打印内核日志，也能看到 `/init` 计算的结果。串口明明通了，为什么输入 `ls` 却没有人执行？请您把能收发字符与能把字符当成命令这两件事分开来看。

## 从登录提示到命令提示

在带登录功能的系统里，您可能经历这样的过程：`init` 根据启动配置在串口上运行 `getty`，后者的职责是准备终端并等待用户名。登录程序验证了身份之后，再启动用户配置的 Shell。Shell 就是读入命令、解释语法并安排执行的用户程序。嵌入式系统也可以省掉登录的过程，直接启动一个现成的 Shell，具体得看启动的配置。

咱们可以在[本仓的 Buildroot 启动说明](../../buildroot/08_init_system.md)里查串口和启动项的关系。请您把它跟[第一卷的文件清单](../01-system/06-first-boot.md)比较。那里只有 `/init` 和控制台的设备，既没有登录的程序，也没有能读命令的 Shell。`console=ttyAMA0` 选中了串口，可它并不会给您自动安装这些程序。

## 看看是谁在解释命令

请您在开发电脑的 Bash 终端里运行下面几行。`$$` 代表当前 Shell 的进程号，`type` 会告诉咱们，命令的执行是由 Bash 自己处理的，还是需要另一个程序的接手。

```bash
ps -o pid,ppid,comm -p "$$"
type cd
type ls
readlink -f /bin/sh
```

您可能发现 `cd` 是内建命令。假如 Bash 为了切换目录去启动一个普通子进程，子进程改了自己的当前目录，退出后父进程的目录仍然没变。所以要影响当前 Shell 的位置，咱们得让它自己处理 `cd`。

`ls` 的情况就灵活得多。您可能看到一个外部程序的路径，也可能看到的是别名。用 `type -a ls` 可以列出 Bash 能找到的不同定义。`/bin/sh` 在您的发行版上也未必指向 Bash，所以不要把 Bash 特有的选项直接套给所有 Shell。

## 登录和交互是两个问题

请您分别运行下面两条命令。`--noprofile` 暂时跳过了登录配置文件，咱们就能单独观察启动选项的作用。

```bash
bash --noprofile -l -c 'shopt -q login_shell && echo login-shell; echo flags=$-'
bash --noprofile -c 'shopt -q login_shell || echo not-login; echo flags=$-'
```

笔者在开发电脑上看到的结果是：

```text
login-shell
flags=hBc
not-login
flags=hBc
```

第一条加了 `-l`，所以外层命令要求启动一个登录 Shell。可是两次的 `$-` 里都没有 `i`，咱们用 `-c` 让 Bash 执行指定的命令后就退出了。您再回到平常等着自己输入的 Bash 终端敲 `echo "$-"`，看看有没有表示交互模式的 `i`。

如果去掉 `--noprofile` 会多做什么？请您对照 [Bash 的启动文件说明](https://www.gnu.org/software/bash/manual/html_node/Bash-Startup-Files.html)。登录的 Bash 通常会读 `/etc/profile`，然后从 `~/.bash_profile`、`~/.bash_login` 和 `~/.profile` 里选第一个存在且可读的文件。交互式的非登录 Bash 通常读的是 `~/.bashrc`。有些配置文件的读取还会牵连其他文件，所以您在不同终端里看到的 `PATH` 可能不同。

换到资源有限的板子上，咱们还得给 Shell 提供 `ls` 等工具。接下来请您看 [BusyBox 怎样用一个程序提供多条命令](07-busybox.md)。
