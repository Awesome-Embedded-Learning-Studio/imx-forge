# Linux 怎样找到根文件系统

您在[挂载实验](03-mount.md)里可以用 `findmnt` 查到 `/` 来自哪个设备。现在咱们把时间往前推：内核还没挂上磁盘里的根目录，连里面的 `/dev` 都看不见，怎么能读懂 `root=/dev/vda` 呢？

## 从文档里找负责解释名字的函数

请您打开 Linux 7.2.9 的[内核参数手册](https://github.com/gregkh/linux/blob/v7.2.9/Documentation/admin-guide/kernel-parameters.txt#L6642-L6671)，在 `root=` 下面能找到这样的提示：

```text
Usually this is a block device specifier of some kind,
see the early_lookup_bdev comment in
block/early-lookup.c for details.
```

笔者会把 `specifier` 读成“用来指定设备的描述”。至于它能写成什么样，文档直接把咱们带到了 [early_lookup_bdev](https://github.com/gregkh/linux/blob/v7.2.9/block/early-lookup.c#L213-L253)。咱们只看跟这次实验有关的分支：

```c
if (strncmp(name, "/dev/", 5) == 0)
    return devt_from_devname(name + 5, devt);
```

如果您写过解析串口命令的程序，`name + 5` 您应该觉得很眼熟。它跳过了 `/dev/` 的五个字符，留下的就是 `vda`。咱们接着读 [devt_from_devname](https://github.com/gregkh/linux/blob/v7.2.9/block/early-lookup.c#L153-L198)，您就能看到 `blk_lookup_devt(s, 0)` 这一行。它查的是内核已经登记的块设备。即使这段文字看起来像路径的名字，咱们也没有从磁盘的根目录里打开一个叫 `vda` 的文件。

如果整个名字没有直接匹配上的话，函数还会尝试分离末尾的分区号。咱们拿 `vda2` 来举例，它能被理解成 `vda` 上的第二个分区。算出一个候选的设备号，而把那个分区真正打开是另一回事，两个问题咱们分开看。

## 设备还没准备好，等多久

请您回到参数手册，`rootdelay=`、`rootwait` 与 `rootwait=` 的差别请您比较一遍。相差了一个等号，等待的条件就变了。

| 参数 | 实际请求 |
|---|---|
| `rootdelay=3` | 在尝试挂载之前额外暂停三秒 |
| `rootwait` | 对可等待的根设备一直等下去，适用于设备可能稍后才被探测到的情况 |
| `rootwait=3` | 给等待根设备的循环设三秒上限，设备已经就绪就不用等满 |

咱们把手册和 [prepare_namespace](https://github.com/gregkh/linux/blob/v7.2.9/init/do_mounts.c#L457-L484) 对照。函数开头的 `ssleep(root_delay)` 对应固定的暂停。靠近结尾的位置才有条件等待：

```c
if (root_wait)
    wait_for_root(saved_root_name);
mount_root(saved_root_name);
```

[wait_for_root](https://github.com/gregkh/linux/blob/v7.2.9/init/do_mounts.c#L405-L426) 里有个容易忽略的判断：`ROOT_DEV` 已经有值就直接返回。您把 `rootwait=3` 写进命令行，咱们不能据此预测从通电到报错恰好要三秒。内核还有别的初始化步骤，等到一个设备号的时刻，也不能保证文件系统就顺利地挂上。

## 给虚拟机接一块磁盘

请您沿用[第一卷的 `LAB_OUT`](../01-system/06-first-boot.md)，咱们确认里面有 `zImage` 和 `init` 两个文件。咱们单独准备一个临时目录，不去改原来的实验文件。`mke2fs -d` 把指定目录里的内容装进新的 ext4 镜像，`/dev` 目录的用途是留给内核挂载设备文件系统。

```bash
D=$(mktemp -d) || exit 1
mkdir -p "$D/root/dev"
cp "$LAB_OUT/init" "$D/root/init" || exit 1
truncate -s 16M "$D/test.ext4"
mke2fs -q -t ext4 -F -d "$D/root" "$D/test.ext4"
qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic -no-reboot \
  -kernel "$LAB_OUT/zImage" \
  -drive if=none,file="$D/test.ext4",format=raw,id=hd \
  -device virtio-blk-device,drive=hd \
  -append 'console=ttyAMA0 root=/dev/vda rootwait=3 rw init=/init panic=1 -- 120'
```

您会发现这次没有 `-initrd`。`-drive` 给镜像起了一个 QEMU 内部用的名字 `hd`，`-device` 再把它接成一台虚拟的块设备。Linux 的驱动给它取名 `vda`。咱们在 `root=` 里写的是 Linux 认识的名字，而 `init=/init` 指向挂好根目录以后要运行的程序。

笔者在 QEMU 11.1.4 上摘到了这些记录：

```text
virtio_blk virtio0: [vda] 32768 512-byte logical blocks (16.8 MB/16.0 MiB)
VFS: Mounted root (ext4 filesystem) on device 254:0.
/init: pid=1 sample=120 light=off
```

请您把这几行跟[内存文件包启动](../01-system/07-boot-log.md)的记录对照。咱们在程序里仍然能读到 `120`，变化的是内核从哪里找到程序。现在您可以接着问：内核为什么要让它成为第一个用户进程？下一篇咱们看看 [init 的职责](05-init.md)。
