# 从复位到 U-Boot

如果您把第一卷的 `zImage` 换成 `u-boot.bin`，仍用原来的 `-kernel` 命令启动，会得到跟开发板相同的上电过程吗？咱们要弄清 QEMU 把引导程序放在哪儿，还得把板子上的存储偏移和处理器看到的地址分清楚。

## 同一个零，两个起点

请您打开 U-Boot 的 [QEMU ARM 说明](https://github.com/u-boot/u-boot/blob/v2026.10/doc/board/emulation/qemu-arm.rst#L11-L20)。文档对 `virt` 的描述里有两行紧挨在一起：

```text
- U-Boot loaded and executing in the emulated flash at address 0x0
- A generated device tree blob placed at the start of RAM
```

第一行里笔者要请您留意 `executing`。处理器能从模拟的 Flash 里取指令，`0x0` 是它看到的地址。第二行的 `start of RAM` 又在哪里？咱们[读内存范围](../01-system/02-hardware.md)时得到的起点是 `0x40000000`。在咱们用的虚拟板上，U-Boot 的入口和描述机器的设备树分开存放，您不必把设备树接在引导程序的末尾。

再回头看 [i.MX6ULL 的 SD 卡布局](../../uboot/boot-chain/04_flash_offset_layout.md)。您在写卡命令里见过 `0x400`，那是相对卡开头的字节数。把 `0x400` 写成处理器的跳转地址，处理器并不会因此去读 SD 卡的第 1024 个字节。

## 用一条指令检查虚拟板的入口

咱们做个小实验，暂时把 U-Boot 换成最短的测试程序。它只做一次向自身的跳转，处理器因此会停留在原来的位置。您在开发电脑上需要 Python 3、GNU `timeout` 和第一卷装好的 QEMU，磁盘是不用接的。

```bash
work=$(mktemp -d) || exit 1
python3 - "$work/entry.bin" <<'PY'
from pathlib import Path
import sys
image = bytearray(2048)
image[:4] = bytes.fromhex('fe ff ff ea')
image[1024:1028] = bytes.fromhex('d1 00 20 40')
Path(sys.argv[1]).write_bytes(image)
PY
```

开头四个字节按小端的顺序读是 `0xeafffffe`。咱们用的是 ARM 指令集里的 `b .`，它的含义是跳回当前指令。偏移 `1024` 的地方只放了第一卷读过的 IVT 头四字节，您别把这个练习文件拿去写卡。它没有能用的启动镜像头。

```bash
timeout 2 qemu-system-arm -M virt -cpu cortex-a15 -m 256M -nographic \
    -bios "$work/entry.bin" -d in_asm -D "$work/entry.log"
```

您不用等串口输出，因为唯一的指令只负责跳转。`timeout` 到了两秒就会结束 QEMU，正常触发超时的退出码是 `124`。`-d in_asm` 让模拟器记录翻译过的指令块，您可以用下面的命令检查入口。

```bash
grep -m1 'eafffffe' "$work/entry.log"
```

请您核对日志里的地址是不是 `0x00000000`，再看看对应的指令是不是跳回了相同地址。咱们能据此判断处理器在哪里执行了测试指令，但不能靠指令记录证明它从没读过其他位置的数据。`in_asm` 也不会给循环每跑一次就添出新的一行。

## 换成能处理命令的引导程序

您刚才让 QEMU 把测试文件当成了固件。接下来咱们用相同的 `-bios` 选项装入 `u-boot.bin`。U-Boot 自己要读的内核镜像和程序包则放在另一块虚拟磁盘上。咱们把两者分开，才能在内核文件缺失的时候仍然进到引导程序里检查磁盘。

请您回到第一卷用过的仓库根目录，接着[认识 U-Boot 的命令行](04-console.md)。
