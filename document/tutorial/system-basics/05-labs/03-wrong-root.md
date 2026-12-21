# 让根设备指向一个不存在的分区

请您在[换根文件系统](02-swap-root.md)时用过的终端里检查一下 `static.ext4`。这个文件从开头起就是 ext4 的内容，咱们没有给它划分过区。假如让内核到第二个分区里去找它的根目录，它会在哪里停下呢？

## 只换设备名

```bash
bash examples/system-basics/rootfs.sh run static vda2
```

`vda2` 是咱们故意选错的名字。脚本仍然把原来的镜像接成一整块虚拟磁盘，只在内核命令行里写了 `root=/dev/vda2`。您在下面能看到笔者记录的几个关键位置：

```text
virtio_blk virtio0: [vda] 32768 512-byte logical blocks (16.8 MB/16.0 MiB)
VFS: Cannot open root device "/dev/vda2" or unknown-block(254,2): error -6
Kernel panic - not syncing: VFS: Unable to mount root fs on unknown-block(254,2)
```

您看 `vda` 的容量，32768 个扇区对应的大小正好是 16 MiB。内核已经认出了磁盘，报错时尝试打开的却是 `vda2`。`unknown-block(254,2)` 是这次尝试所用的设备号，您不能据此断定第二个分区已经存在。咱们在[划分区的实验](../01-system/05-storage.md)里实际做过分区表，那个实验里的 `disk.img` 和这里的单个文件系统有区别。

## 等一会儿分区就会出现吗

咱们启动时传了 `rootwait=3`。请您回到[查找根设备](../04-rootfs/04-root-device.md)读一遍 `rootwait` 和 `rootdelay`。前者限制的是等待设备出现的时间，而这并不等于承诺恰好满三秒之后才报错。内核能从设备名解析出一个候选的设备号，这样的解析成功了，也不代表打开那个设备的操作就会成功。就算您给它更多时间，缺失的分区表也仍然是缺失的。

```bash
bash examples/system-basics/rootfs.sh run static vda
```

恢复整盘的名字后，笔者读到了下面的挂载记录。您还应该能看到小夜灯的输出。

```text
VFS: Mounted root (ext4 filesystem) readonly on device 254:0.
Run /init as init process
/init: pid=1 sample=120 light=off
```

请您把成功记录里的 `Mounted root` 圈出来。下一次咱们会保留这行消息，却让[一个明明存在的程序无法启动](04-loader.md)。
