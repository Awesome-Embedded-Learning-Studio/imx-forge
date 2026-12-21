# 为什么多个程序能同时运行

您在[线程实验](04-process.md)里看到了不同的线程号，可您的电脑也许有好几颗核。假如咱们只允许两个进程用同一个逻辑 CPU，它们还能在同一段时间里都有进展吗？咱们用开发电脑上的 Linux 做实验，不用改变系统的调度策略。

## 等待跟排队有什么不同

请您在 Bash 里启动一个定时结束的程序，趁它还没退出的时候查一下状态。`$!` 是刚刚启动的后台进程的编号。

```bash
sleep 5 &
ps -o pid,stat,comm -p "$!"
```

笔者在 `STAT` 列里看到了 `S`。您可以在 [ps(1) 的 PROCESS STATE CODES](https://man7.org/linux/man-pages/man1/ps.1.html) 里对照下面的说明：

```text
R    running or runnable (on run queue)
S    interruptible sleep (waiting for an event to complete)
D    uninterruptible sleep (usually I/O)
```

请您留意 `running or runnable` 里的 `or`。正在执行的状态，和已经就绪但还没轮到执行的状态，在这里咱们都用 `R` 表示。`sleep` 等的是定时器到期，它还不需要处理器给它计算的机会。等事件发生了，任务才重新具备被调度的条件。`D` 也是等待的状态，但对信号的响应跟 `S` 不同。

如果您写过单片机的主循环，可以把 `sleep` 跟反复检查计时器的忙等待对照。忙等待的循环仍在执行指令。睡眠的期间处理器可以改做其他任务，唤醒后再恢复原来的执行位置。内核保存和恢复寄存器等运行状态的过程叫上下文切换。

## 两秒钟到底是谁的两秒

咱们让两个进程分别消耗两秒的 CPU 时间。程序使用的 `CLOCK_PROCESS_CPUTIME_ID` 只累计进程实际获得的 CPU 时间。您用秒表看到的则是从开头到结束经过的时间，等别的任务运行也算在里面。

请您把下面的代码存成 `sched2.c`。咱们用 [sched_getaffinity 和 sched_setaffinity](https://man7.org/linux/man-pages/man2/sched_setaffinity.2.html) 这一对调用，把当前线程获准使用的 CPU 查出来、设进去。这个限制对子进程也是同样生效的，所以即使您的电脑有很多核，下面的两个子进程也只能用选中的同一个逻辑 CPU。

```c
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double seconds(clockid_t id)
{
    struct timespec ts;
    if (clock_gettime(id, &ts) != 0) {
        perror("clock_gettime");
        exit(1);
    }
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(void)
{
    cpu_set_t allowed;
    if (sched_getaffinity(0, sizeof allowed, &allowed) != 0) {
        perror("sched_getaffinity");
        return 1;
    }
    int cpu = 0;
    while (cpu < CPU_SETSIZE && !CPU_ISSET(cpu, &allowed))
        ++cpu;
    if (cpu == CPU_SETSIZE)
        return 1;
    CPU_ZERO(&allowed);
    CPU_SET(cpu, &allowed);
    if (sched_setaffinity(0, sizeof allowed, &allowed) != 0) {
        perror("sched_setaffinity");
        return 1;
    }
    double start = seconds(CLOCK_MONOTONIC);
    for (int i = 0; i < 2; ++i) {
        pid_t child = fork();
        if (child < 0) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            double used;
            do {
                used = seconds(CLOCK_PROCESS_CPUTIME_ID);
            } while (used < 2.0);
            printf("worker %d cpu=%d used=%.2f elapsed=%.2f\n",
                   i, cpu, used, seconds(CLOCK_MONOTONIC) - start);
            return 0;
        }
    }
    for (int i = 0; i < 2; ++i) {
        int status;
        if (wait(&status) < 0 || !WIFEXITED(status) || WEXITSTATUS(status))
            return 1;
    }
    return 0;
}
```

```bash
gcc -O2 -Wall -Wextra -o sched2 sched2.c
./sched2
```

笔者在电脑还在编译内核的时候跑了一次，记录里两行的 `elapsed` 都比四秒长：

```text
worker 1 cpu=0 used=2.00 elapsed=6.20
worker 0 cpu=0 used=2.00 elapsed=6.20
```

咱们要比较的是每一行的 `used` 和 `elapsed`。`used` 接近两秒是程序规定的退出条件，它本身并不能证明调度的公平。您再看 `elapsed`，两个进程几乎同时完成了各自的任务。它们只用了同一个逻辑 CPU，加起来实际运行了约四秒。剩下的时间还包括等待其他任务运行的时间，您在空闲电脑上测到的数字很可能不同。

## 不要把实时策略的时间片套给普通程序

在 Linux 的资料里，您可能读到 `sched_rr_timeslice_ms`。它是[实时轮转调度策略 SCHED_RR](https://man7.org/linux/man-pages/man2/sched_rr_get_interval.2.html) 的时间片设置。咱们没有给上面的程序切换到实时策略。普通任务的执行份额会受到负载等因素的影响，从两行计时结果也算不出中间到底切换了几次。

同一个处理器在两个进程之间来回切换的时候，它们访问同一个数值的地址时会读到相同的数据吗？请您接着做[虚拟地址实验](06-address.md)。
