# 程序是怎样运行起来的

您在[系统调用实验](03-syscall.md)里编出了 `nl`。如果您把它运行两次，磁盘里的文件还是同一个，为什么系统里可以有两个进程？反过来，咱们能不能保留一个进程的编号，换掉它正在运行的程序？

## 从文件里找启动需要的东西

请您继续在开发电脑上用上次的临时目录。咱们用 `file` 看程序类型，再让 `readelf` 列出装载程序需要的信息。Ubuntu 或 Debian 上请确认已经装了 `file` 和 `binutils`。

```bash
file nl
readelf -l nl | grep interpreter
readelf -d nl | grep NEEDED
```

笔者的 `file` 输出里有 `ELF 64-bit`、`x86-64` 和 `dynamically linked`。ELF 是记录代码、数据及其装载方式的一种文件格式。您在单片机工程里也可能见过 `.elf` 文件，格式相同并不代表里面的指令适合相同的处理器。

咱们这次用的是动态链接。`interpreter` 指出了程序启动时需要的动态加载器，`NEEDED` 列出它要找的共享库。正常的情况下，内核把加载器也映射到进程的地址空间里，加载器找到需要的库以后才把控制权交给程序的入口。上次您在 `strace` 里看见的 `libc.so.6` 就是其中之一。

## 一次 fork，谁走哪个分支

请您把下面的程序保存为 `fk.c`。咱们在 `fork()` 之前没有做任何打印，免得把还没写出去的文字也一起复制了。

```c
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t p = fork();
    if (p < 0) {
        perror("fork");
        return 1;
    }
    if (p == 0) {
        printf("child pid=%ld ppid=%ld\n", (long)getpid(), (long)getppid());
        return 0;
    }
    int status;
    if (waitpid(p, &status, 0) < 0) {
        perror("waitpid");
        return 1;
    }
    printf("parent pid=%ld child=%ld\n", (long)getpid(), (long)p);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
```

```bash
gcc -Wall -o fk fk.c
./fk
```

您读 [fork(2)](https://man7.org/linux/man-pages/man2/fork.2.html) 时可以直接从 `RETURN VALUE` 开始：

```text
On success, the PID of the child process is returned in the parent,
and 0 is returned in the child.
```

`in the parent` 是原来的进程，它得到的是新进程的编号。`in the child` 是新创建的进程，得到的是零。于是同一个调用点之后的两条路，咱们按返回值分别走。您可以把输出里的 `ppid` 和 `parent pid` 对起来，再把 `child pid` 和父进程打印的 `child` 对起来。编号是不是连续的并不重要。

`waitpid` 让父进程等到指定的子进程结束，同时取回它的退出状态。您现在知道为什么这次子进程的那行总在前面了。这里有明确的等待关系，拿它判断调度器总让谁跑在前头是不行的。

## 换个程序，哪行字会消失

请您把下面的程序保存成 `ex.c`。它打算运行同一目录里的 `nl`。咱们用 `execl` 传入路径和参数，最后用空指针标记参数列表的结束。

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("before\n");
    execl("./nl", "nl", (char *)NULL);
    perror("execl");
    return 1;
}
```

```bash
gcc -Wall -o ex ex.c
strace -o ex.str -e trace=execve ./ex | cat
cat ex.str
stdbuf -oL ./ex | cat
```

笔者第一次只看到了 `a` 和 `b`。加上行缓冲的做法以后，才在它们前面看见了 `before`。您可以把 `ex.str` 里的两个 `execve` 找出来：一个是启动 `ex`，另一个对应 `execl` 要求换成的 `nl`。为什么没有替换前的文字？

[execve(2)](https://man7.org/linux/man-pages/man2/execve.2.html) 里有两个容易忽略的词：`on success`。调用成功的时刻，原来程序的代码、栈和数据都换了，进程号却保留了下来。上次咱们见过 `printf` 的缓冲区还在应用的内存里。如果字节没有交到内核的手里，换掉程序时也不会有人替您把它写出去。咱们想让文字一定在替换之前送出去，就可以检查 `fflush(stdout)` 的返回值再继续。

您在跟踪里看到的 `execve(...) = 0` 表示执行成功。原来程序里的 `perror` 只有在 `execl` 失败返回之后才有机会运行。要造一个反例的话，咱们可以只把源码的 `./nl` 换成不存在的 `./absent`，重新编译了 `ex.c` 再试一遍。

## 同一个进程里还能有几个执行位置

进程有自己的地址空间，**线程**是其中能独立调度的执行单元。咱们把下面的例子存成 `th.c`。新线程与主线程都会调用的正是 `getpid()`，您还可以从外面查到它们各自的线程号。

```c
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static void *worker(void *unused)
{
    (void)unused;
    printf("worker pid=%ld\n", (long)getpid());
    sleep(2);
    return NULL;
}

int main(void)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL) != 0)
        return 1;
    printf("main pid=%ld\n", (long)getpid());
    return pthread_join(thread, NULL) != 0;
}
```

```bash
gcc -Wall -pthread -o th th.c
./th &
job=$!
sleep 0.2
ps -L -p "$job" -o pid,tid,comm
wait "$job"
```

咱们用 `&` 把程序放到后台，`$!` 保存刚启动的后台进程号。`ps` 的 `PID` 列里是相同的数字，`TID` 列才是各自的线程编号。您能从两行输出看出它们一定在两颗核上同时运行吗？下一篇咱们把能用的处理器限制到一颗，看看[为什么多个程序能同时运行](05-scheduling.md)。
