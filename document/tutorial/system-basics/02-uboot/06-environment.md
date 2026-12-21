# U-Boot 环境变量

在[读取文件](05-load.md)的时候，咱们多敲了一行 `env set rdsize ${filesize}`。假如就用 `filesize` 这个现成的名字，不另外记一个行不行呢？请您保留上次的 `=>` 提示符。咱们再读一次内核，看看哪个数会变的。

## 一个保存了长度，一个还会变

如果您关掉了 QEMU，请回到[读文件的实验](05-load.md)重新加载两个文件，直到 `env print rdsize` 能显示程序包的字节数。下面的命令都在 U-Boot 提示符里执行。

```text
env print rdsize filesize
load virtio 0:1 42000000 /zImage
env print rdsize filesize
```

`env set` 当时保存的是变量展开后的文字。第一次打印时咱们看到相同的两个数，再读一次内核之后的变化是，`filesize` 变成了内核镜像的长度，`rdsize` 仍然是程序包的长度。您可以把十六进制的 `filesize` 换算成十进制，对照 `load` 打印出来的字节数。

这也解释了为什么咱们不能在开发电脑的 Bash 里运行上述命令。Bash 也认识 `${filesize}` 这样的写法，可它读的是电脑上那个 Shell 的变量。它并不知道您在虚拟板上刚刚读了哪个文件。

## 设置和保存的区别

请您翻到 [U-Boot 环境变量文档](https://github.com/u-boot/u-boot/blob/v2026.10/doc/usage/environment.rst#L10-L16)开头，注意两个动词的区别：

```text
Using "env set" without a value can be used to delete a variable from the
environment. As long as you don't save the environment, you are
working with an in-memory copy.
```

`set` 改的是内存里的副本。您给它名字和值，它会把值记下来的。只给名字而不带值呢，含义其实是删除这个变量。咱们用一个不参与启动的名字试试：

```text
env set trial 120
env print trial
env set trial
env print trial
```

您第二次查询时看到变量没有定义，恰好说明删除起了作用。`save` 才涉及把环境写到能长期保存它的介质里，而且具体保存到哪里还得看板级配置。咱们在这次实验里不用 `env save`。等您退出虚拟机重新启动之后，还得重新装入文件并设置长度的。

## 哪个变量决定自动启动，哪个给 Linux 看

```text
env print bootdelay bootcmd fdt_addr
```

笔者用 `qemu_arm_defconfig` 得到的值如下。您如果换了配置，请以实际打印的结果为准。

```text
bootdelay=2
bootcmd=bootflow scan -lb
fdt_addr=0x40000000
```

`bootdelay` 对应您打断过的倒计时。`bootcmd` 是倒计时结束后自动运行的命令。这次默认要扫描可能的启动来源，咱们用空格打断它，由咱们自己来选择文件。`fdt_addr` 指向 QEMU 生成的设备树，跟您在[复位实验](03-boot-media.md)里找到的 RAM 起点相同。

请您再设置一个变量，好把 Linux 要用的启动参数准备好：

```text
env set bootargs console=ttyAMA0 rdinit=/init -- 120
env print bootargs
```

`rdinit=/init` 让内核去找内存文件包里的程序，`--` 后的 `120` 则是交给程序的输入。您可以跟[直启时的参数](../01-system/06-first-boot.md)对照。这里咱们还没有执行 `bootz`，所以仍然停在 U-Boot 的命令行。请您保留当前的终端，接下来咱们拿 `42000024` 处的四个字节[认出内核镜像](07-images.md)。
