# 保留根文件系统，只换内核

假如您拿到两份名字都叫 `zImage` 的文件，启动成功后怎么知道用的是哪一份？咱们给内核的版本名加一个后缀，程序和它所在的磁盘都不动。这样就算两次看见的应用输出相同，您也能认出换的是哪个部件。

## 留下原版

请您在开发电脑的 Linux 终端里回到仓库根目录，恢复[第一次启动时的交叉编译器和实验目录](../01-system/06-first-boot.md)。咱们要用原来的 `zImage` 和静态编译的 `init`。如果您改过小夜灯的阈值，就请您把它恢复成 `100`，再请您重新执行一次 `pack`。

```bash
export LAB_OUT="$HOME/imx-virt-lab"
ls -l "$LAB_OUT/zImage" "$LAB_OUT/init"
cp "$LAB_OUT/zImage" "$LAB_OUT/zImage-original"
bash examples/system-basics/rootfs.sh build static
sha256sum "$LAB_OUT/static.ext4" > "$LAB_OUT/disk.sha256"
bash examples/system-basics/rootfs.sh run static
```

咱们用 [rootfs.sh](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/system-basics/rootfs.sh) 把程序放进独立的 ext4 文件系统。QEMU 把咱们刚做的 ext4 接成了只读的磁盘，内核用 `root=/dev/vda` 把它挂载了，再按 `init=/init` 去启动里面的程序。这一次咱们没有传 `-initrd`。请您在串口找 `Linux version` 和 `sample=120`，请您把版本名和程序输出分别记下来。

## 给新内核加一个能认出来的名字

请您在同一个终端里构建一次带版本后缀的内核。咱们只给本次构建设置 `LOCALVERSION`，您下次在终端里敲命令的时候，这个值是不会被沿用的。

```bash
LOCALVERSION=-lesson bash examples/system-basics/lab.sh kernel
cp "$LAB_OUT/zImage" "$LAB_OUT/zImage-lesson"
cp "$LAB_OUT/zImage-original" "$LAB_OUT/zImage"
sha256sum -c "$LAB_OUT/disk.sha256"
LAB_KERNEL="$LAB_OUT/zImage-lesson" bash examples/system-basics/rootfs.sh run static
```

`lab.sh kernel` 会更新实验目录的 `zImage`，所以咱们给新版另取了名字，然后把默认文件恢复成了原版。`LAB_KERNEL` 让您明确指定本次加载的内核。`sha256sum -c` 则拿刚才记下的校验值检查磁盘文件的内容。它能证明的只有文件和刚才相同，却不能告诉您虚拟机里装进的是哪一个内核。

笔者第一次的版本名是 `7.2.9+`，第二次的版本名是 `7.2.9-lesson`。您原来的版本是否带 `+` 跟源码目录的版本信息有关。请把新后缀跟串口里的 `Linux version` 对照，别只对着编译目录的文件名判断。

您可以顺着内核的 [scripts/setlocalversion](https://github.com/gregkh/linux/blob/v7.2.9/scripts/setlocalversion) 查 `LOCALVERSION`，再看 [Linux 版本横幅](https://github.com/gregkh/linux/blob/v7.2.9/init/version-timestamp.c) 使用的 `UTS_RELEASE`。构建时拼出的版本名进入了内核本身，所以哪怕您把两份文件都改了名，启动的时候仍然能从横幅把它们区分开。

## 不指定新文件，再启动一次

```bash
bash examples/system-basics/rootfs.sh run static
```

您应该又能读到原来的版本名。要是两次的版本都带 `-lesson`，请核对当前终端是否还设置了 `LAB_KERNEL`，以及默认的 `zImage` 是否已经恢复。这里还原的只是用来启动的文件，`$LAB_OUT/linux` 构建目录仍然来自后一次的编译。咱们若要回去做[模块实验](../03-kernel/11-modules.md)，就请您按原配置重新执行一次 `lab.sh kernel`。

下一次咱们保留内核，换成[含有动态程序的根文件系统](02-swap-root.md)。
