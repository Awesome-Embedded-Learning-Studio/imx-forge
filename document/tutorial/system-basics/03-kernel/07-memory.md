# Linux 怎样管理内存

[前面的实验](06-address.md)里，咱们申请了 64 MiB 内存并逐页写入。换成一个问题：如果您写的是 64 MiB 的文件，关掉了文件之后再打开，内核还得去卡上把每个字节重新读回来吗？

## 文件已经关了，数据还在吗

请您翻到内核[内存管理概念里的 Page cache](https://docs.kernel.org/admin-guide/mm/concepts.html#page-cache)。开头讲的是普通文件的缓冲读写，咱们读其中一句：

```text
Similarly, when one writes to a file, the data is placed in the page
cache and eventually gets into the backing storage device.
```

您可以把 `page cache` 理解成内核保留在内存中的文件数据。程序通过普通的缓冲写入更新了内容，内核可以稍后再把这些更改的内容写回存储设备。已经被修改但尚未同步到存储设备的页叫脏页。文件被关闭了以后，只要内核还保留着所需的内容，下一次读取就有机会直接用上它的内容。

## 查页是否还在内存中

咱们用 [mincore(2)](https://man7.org/linux/man-pages/man2/mincore.2.html) 查某段映射里哪些页当前还在内存中。手册里的 `resident in core (RAM)` 只讲驻留状态，您看不到这些页是不是脏页，也不能用它证明存储设备已经收到了数据。

请您在开发电脑上把程序保存成 `pgcache.c`。它会在当前目录创建一个独有的临时文件。为了不让内存占用得太多，咱们每次只写 4096 字节，重复写到 64 MiB 的大小为止。请您选一个有足够空间的目录。

```c
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

int main(void)
{
    char name[] = "pgcache.XXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) { perror("mkstemp"); return 1; }
    const size_t len = 64UL << 20;
    const char buf[4096] = { 7 };
    for (size_t n = 0; n < len; ) {
        size_t count = len - n < sizeof buf ? len - n : sizeof buf;
        ssize_t done = write(fd, buf, count);
        if (done <= 0) { perror("write"); return 1; }
        n += (size_t)done;
    }
    if (close(fd)) return 1;
    fd = open(name, O_RDONLY);
    if (fd < 0 || unlink(name)) return 1;
    void *m = mmap(NULL, len, PROT_READ, MAP_SHARED, fd, 0);
    if (m == MAP_FAILED) { perror("mmap"); return 1; }
    long page = sysconf(_SC_PAGESIZE);
    if (page <= 0) return 1;
    size_t pages = (len + page - 1) / page;
    unsigned char *vec = calloc(pages, 1);
    if (!vec || mincore(m, len, vec)) { perror("mincore"); return 1; }
    size_t resident = 0;
    for (size_t i = 0; i < pages; ++i)
        resident += vec[i] & 1;
    printf("resident=%zu total=%zu\n", resident, pages);
    free(vec);
    munmap(m, len);
    return close(fd) != 0;
}
```

```bash
findmnt -T . -o TARGET,FSTYPE
gcc -O2 -Wall -o pgcache pgcache.c
./pgcache
```

请您留意程序里第二次 `open` 后面的 `unlink`。咱们去掉了刚创建的文件名，但打开的文件描述符还在，映射还能继续使用的。等最后的引用释放以后，文件占用的空间才能被回收。`mincore` 给每一页返回的都是一个字节，咱们只取最低位统计驻留的页数。

如果您的页大小是 4096 字节，打印出的 `total` 就是 16384。请您把 `resident` 跟自己的挂载类型一起记录。笔者在临时目录里用的是 `tmpfs`，它是以虚拟内存为后备的，里面的数据还可能被换出。您要观察普通磁盘文件的缓存，应该选一个落在 ext4 等文件系统上的目录。不管咱们用的 tmpfs 还是普通磁盘，驻留数量都只是查询那一刻的记录。

## 打印完日志就可以断电吗

咱们前面用 `strace` 看过 C 库怎样攒下几次 `printf`。如果您用 `fwrite` 写采样日志，`fflush` 可以把 C 库缓冲中的字节交给内核。对普通的磁盘文件，应用还可以调用 [fsync](https://man7.org/linux/man-pages/man2/fsync.2.html) 请求同步文件的数据和相关的元数据，同时您要检查它的返回值。新建文件的时候，目录项的持久化还涉及它所在的目录。咱们只凭 `write` 成功或者内存里还能读到内容，是断定不了断电后能恢复全部数据的。

现在假设新的采样值来自串口。处理器正忙着执行其他程序的时候，谁通知它串口有了数据？咱们顺着[硬件中断](08-interrupts.md)继续看。
