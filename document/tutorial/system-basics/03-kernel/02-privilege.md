# 为什么需要区分内核空间和用户空间

您写单片机程序时可能根据手册填过寄存器地址。第一卷咱们也从虚拟板的设备树里读出了 RAM 的起点 `0x40000000`。您把这个数强制转换成 C 指针，应用就能读写那块物理内存了吗？

咱们暂时不碰不明地址。请您在开发电脑的 Linux 终端里跟着做一个更容易观察的实验：向内核申请一页内存，保留地址不变，只改变它的访问权限。

## 已经有地址，为什么还不能用

咱们要用 [mmap(2)](https://man7.org/linux/man-pages/man2/mmap.2.html) 给进程增加一段地址映射。手册里对 `PROT_NONE` 的说明只有一句：

```text
Pages may not be accessed.
```

`Pages` 指的是页，也就是内核管理内存时用的一种单位。您可以把 `PROT_NONE` 理解成一个限制：进程可以拥有一段虚拟地址范围，但当前并没有读写它的许可。您不用故意触发程序崩溃，只要看内核公布的权限就能做一次对照。

把下面的程序存成 `maps.c`。您在开发电脑上用本地的 `gcc` 编译。`show` 做的事情可以留到第二遍再看，咱们从 `main` 开始读就好。

```c
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

static int show(void *p)
{
    FILE *f = fopen("/proc/self/maps", "r");
    if (!f)
        return 1;
    char line[512], perms[5];
    unsigned long start, end;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%lx-%lx %4s", &start, &end, perms) == 3 &&
            start <= (uintptr_t)p && (uintptr_t)p < end) {
            puts(perms);
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    return 1;
}

int main(void)
{
    long n = sysconf(_SC_PAGESIZE);
    if (n <= 0)
        return 1;
    char *p = mmap(NULL, n, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (p == MAP_FAILED || show(p))
        return 1;
    if (mprotect(p, n, PROT_READ | PROT_WRITE) || show(p))
        return 1;
    p[0] = 42;
    printf("value=%d\n", p[0]);
    return munmap(p, n) != 0;
}
```

```bash
gcc -Wall -Wextra -o maps maps.c
./maps
```

笔者在开发电脑上得到的输出是：

```text
---p
rw-p
value=42
```

`mmap` 的第一个参数给的是 `NULL`，咱们让内核来挑地址。`MAP_ANONYMOUS` 表示这里的映射不需要磁盘文件做底子，`MAP_PRIVATE` 选的是私有映射。`mprotect` 修改的是 `p` 指向的那一页的权限。只有它成功了，咱们才会往第一个字节里写入 42。

## 怎么读出一页的权限

请您再回到 `show`。`/proc/self/maps` 里的 `self` 指打开它的那个进程。程序逐行读出地址区间，找到包含 `p` 的那一行。请您注意判断条件的右端是 `< end`，因为结束地址本身已经不在范围里了。

咱们对照 [proc_pid_maps(5) 的字段说明](https://man7.org/linux/man-pages/man5/proc_pid_maps.5.html) 来读。前三个位置分别表示的是能否读、写和执行。第一次打印的三个短横线表明这些权限都没给，第二次才有了 `r` 和 `w`。最后的 `p` 表示私有映射，跟处理器的特权等级无关。

如果您在另一个终端运行 `cat /proc/self/maps`，看到的是谁的映射？这次打开文件的是 `cat` 自己，当然就查不到刚才已经结束的 `maps` 进程了。

## 用户身份和处理器状态

| 您要判断的事情 | 去哪里找依据 |
|---|---|
| 当前进程以谁的身份访问文件 | 用 `id` 看用户和组，结合文件权限及系统的其他访问控制判断 |
| 一段虚拟地址是否可以写 | 看当前进程的地址映射和权限，刚才的 `rw-p` 属于这一类 |
| 当前指令能否修改处理器的特权寄存器 | 由处理器架构和执行这条指令时的特权状态决定 |

`root` 是 Linux 里的用户身份。您用这个身份运行一个普通应用，它的代码仍在用户态执行。需要修改地址映射的时候，咱们调用 `mprotect` 向内核提出请求，由内核检查条件并修改相应的映射。应用并没有因此取得任意修改页表的权限。

回到开头的 `0x40000000`。它在设备树里描述的是虚拟板的物理地址。在 C 程序里给指针赋相同的数值，处理器仍会按进程的虚拟地址去解释。就算碰巧有一页是可以写的，也不能说明它对应您想找的那段物理内存。

刚才咱们从程序里请内核改权限，用到了系统调用。那每次 `printf` 也要进内核吗？接着用 [strace 观察系统调用](03-syscall.md)。
