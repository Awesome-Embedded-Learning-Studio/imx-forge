# 程序看到的地址是真的吗

[刚才的两个进程](05-scheduling.md)轮流使用同一个 CPU。现在咱们把问题换成内存：如果它们打印出来的指针完全相同，其中一个进程改了变量，另一个会读到新值吗？

## 把同一个全局变量打印两遍

请您在开发电脑的 Linux 终端里把下面的程序存成 `forkiso.c`。咱们仍然用 `waitpid` 保证子进程改完了变量，然后咱们才让父进程打印。

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

unsigned counter = 0x12345678u;

int main(void)
{
    pid_t child = fork();
    if (child < 0) { perror("fork"); return 1; }
    if (child == 0) {
        counter = 0xdeadbeefu;
        printf("child  &counter = %p, sees  %#x\n", (void *)&counter, counter);
        return 0;
    }
    if (waitpid(child, NULL, 0) < 0) { perror("waitpid"); return 1; }
    printf("parent &counter = %p, still %#x\n", (void *)&counter, counter);
    return 0;
}
```

```bash
gcc -O2 -Wall -o forkiso forkiso.c
./forkiso
```

笔者得到的输出如下。请您比较一次运行里的父子进程，不用跟笔者的地址对号。

```text
child  &counter = 0x602451a5b030, sees  0xdeadbeef
parent &counter = 0x602451a5b030, still 0x12345678
```

地址相同的原因是 `fork` 让子进程继承了父进程的地址布局。咱们在两个进程里访问相同的虚拟地址，却可以有两份不同的内容。您如果再运行一次 `./forkiso`，系统可能给整个程序安排了新的地址。这个变化不影响同一次 `fork` 里的比较。

## 内核什么时候才需要复制数据

请您读 [fork(2) 的 NOTES](https://man7.org/linux/man-pages/man2/fork.2.html) 里这句的开头：

```text
Under Linux, fork() is implemented using copy-on-write pages
```

`copy-on-write` 的名字叫写时复制。拿咱们放全局变量的私有内存页举例，父子进程开始时可以共享同一个只读的物理页。子进程准备写的时候，处理器发现当前的映射不准写，就会触发一个缺页的异常。内核知道这里是允许修改的私有映射，如果原来的页仍要留给别人用，就给写入者复制一页并更新它的映射。返回以后处理器再执行刚才的写入。

您在代码里只改了一个整数，内核处理的单位却可能是一整页。这也解释了为什么 `fork` 不必立刻把整个进程的数据复制一遍。显式建立的共享映射另有共享语义，咱们不能把普通全局变量的结果推广到所有内存。

页表记着虚拟页和物理页的对应关系。您可以把地址的低位看成在页内的偏移。处理器还有地址转换缓存（TLB），命中时就能复用已有的转换结果，就不必每次都重新查页表了。更详细的图解可以对照[内核的页表文档](https://docs.kernel.org/mm/page_tables.html)。

## 看一看第一次写入的代价

缺页异常还有一种常见的来路。咱们向内核申请了地址空间，但某一页直到第一次的写入才需要实际分配。只要访问权限允许而且资源足够，内核就有机会把映射补好了。如果您写的是根本没有写权限的区域，内核也可能给这个进程发送一个 `SIGSEGV` 的信号，通常会在终端的输出里显示为段错误。

请您把下面的程序存成 `fault.c`。它按系统报告的页大小跨步写入，在分配前和写入后分别读取当前进程的资源计数。`volatile` 让编译器保留咱们要观察的写操作。

```c
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>

int main(void)
{
    long page = sysconf(_SC_PAGESIZE);
    if (page <= 0) return 1;
    struct rusage before, after;
    if (getrusage(RUSAGE_SELF, &before) != 0) return 1;
    size_t n = 64UL << 20;
    char *p = malloc(n);
    if (!p) return 1;
    for (size_t i = 0; i < n; i += (size_t)page)
        ((volatile char *)p)[i] = 1;
    if (getrusage(RUSAGE_SELF, &after) != 0) return 1;
    printf("page size = %ld, pages written = %zu\n", page, n / (size_t)page);
    printf("ru_minflt %ld -> %ld\n", before.ru_minflt, after.ru_minflt);
    free(p);
    return 0;
}
```

```bash
gcc -O2 -Wall -o fault fault.c
./fault
```

笔者读到的 `ru_minflt` 从 56 增加到了 16440。按照 [getrusage(2)](https://man7.org/linux/man-pages/man2/getrusage.2.html) 的定义，这个字段记录的是不需要从存储设备读入页面就能处理的轻微缺页次数。咱们算一下 `16440 - 56`，刚好是 64 MiB 除以 4096 字节的结果。

您那边不一定正好相等。计数覆盖了整个进程在两次采样之间的活动，分配器可能复用已经存在的页，系统也可能用更大的页。您可以只去掉逐页写入的循环再做一次对比。请留意编译器还可能删掉根本没被用到的内存申请，所以这个对照不能直接给出 `malloc` 本身的耗时。

如果这些页里装的是文件内容，程序把文件关了以后内核还会留着它们吗？接下来咱们看[内存和页缓存](07-memory.md)。
