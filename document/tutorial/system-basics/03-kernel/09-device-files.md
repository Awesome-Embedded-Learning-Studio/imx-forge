# Linux 为什么把设备表示成文件

咱们在[观察 `printf` 的实验](03-syscall.md)里把输出重定向到了 `/dev/null`。`write` 返回写进去了四个字节，您再把它打开能读回来吗？这次只在开发电脑的 Linux 终端里试，咱们不用接任何外设。

## 读到零和读到零个字节

```bash
printf 'abcd' > /dev/null
head -c 4 /dev/null | wc -c
head -c 4 /dev/zero | wc -c
head -c 4 /dev/zero | od -An -tx1
```

`head -c 4` 咱们最多读它四个字节。`wc -c` 报告接到的字节数，`od` 则把收到的每个字节按十六进制打印出来。笔者在开发电脑上得到的是：

```text
0
4
 00 00 00 00
```

请您把前两行对照着看。`/dev/null` 这边没有交给咱们任何数据。`/dev/zero` 却给了四个字节，每个字节的值恰好都是零。咱们用 `head` 限制了长度，别让没有长度限制的程序一直读 `/dev/zero`。

## 根据设备号找处理函数

```bash
ls -l /dev/null /dev/zero
```

您看权限最左边的字母 `c`，它表示的是字符设备。原来显示普通文件长度的位置出现了两个数字，咱们把它们分别叫作主设备号和次设备号。咱们打开 [Linux 设备编号清单](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/admin-guide/devices.txt#L5-L11)，从下面的字段里找对应关系：

| 设备节点 | 主设备号 | 次设备号 | 文档里的用途 |
|---|---|---|---|
| `/dev/null` | 1 | 3 | `Null device` |
| `/dev/zero` | 1 | 5 | `Null byte source` |

两个设备的主设备号相同，读出来的结果却不同。您到[内存字符设备的操作表](https://github.com/gregkh/linux/blob/v7.2.9/drivers/char/mem.c#L690-L704)里看看索引 `3` 和 `5`，它们分别选中了 `null_fops` 和 `zero_fops`。这里的 `fops` 是文件操作的意思。您写过 C 语言的函数指针表，就可以把它理解成给读、写等操作准备的一组回调。

咱们沿着 `null_fops` 里的读写回调往回找，[里面的读写函数](https://github.com/gregkh/linux/blob/v7.2.9/drivers/char/mem.c#L409-L419)短到咱们直接就能看完：

```c
static ssize_t read_null(struct file *file, char __user *buf,
                         size_t count, loff_t *ppos)
{
    return 0;
}

static ssize_t write_null(struct file *file, const char __user *buf,
                          size_t count, loff_t *ppos)
{
    return count;
}
```

您找不到把 `buf` 里的内容保存起来的动作。`write_null` 直接返回请求的长度，`read_null` 报出来的则是零字节。咱们再看向量读写等其他入口，驱动也提供了相应的回调。开头的观察和这里的实现相符，至于某个版本的工具具体走了哪个入口，还得看它实际用的系统调用。

## 用同一段代码读不同的设备

您刚才只改了交给 `head` 的路径，工具本身并不需要知道零字节是怎么来的。咱们也能在应用里用 `open`、`read`、`write` 操作串口。这样做的好处是，原来用来处理文件内容的代码常常能继续用。

不过您要给串口设置波特率，光知道 `read` 的用法就不够了。串口有自己的控制接口和等待条件。设备节点的存在也只能让您找到一个入口，并不保证它已经初始化成功了。比如[上次的串口中断](08-interrupts.md)要能正常工作，内核还得找到合适的驱动。

请您试着在 Linux 的 [PL011 驱动](https://github.com/gregkh/linux/blob/v7.2.9/drivers/tty/serial/amba-pl011.c#L45-L50)里找 `SERIAL_AMBA_MAJOR`。您读到的 `204` 跟上次的中断编号 `28` 有什么关系？一个是标识设备的，一个是分派中断的。咱们要把它们对应到同一个串口，还得看[内核如何认识板子上的硬件](10-devicetree.md)。
