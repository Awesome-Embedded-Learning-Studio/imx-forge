---
title: 蜂鸣器：从 GPIO 到 /dev/beep，一个字节的教训
---

# 蜂鸣器：从 GPIO 到 /dev/beep，一个字节的教训

::: info 本节您将学到
- `IBeeper` 接口只有 `open()` 和 `set_on()`，`BeeperOptions` 里只有一个设备节点路径，您一眼就能看完。
- `MockBeeper` 不出声，只把开关状态记在成员里，主窗口画灯用的是它自己的报警标志。
- 板端后端 `Beep` 用 `O_WRONLY` 打开 `/dev/beep`，每次只写一个字节，析构时写一次静音。
- 驱动按数值比较那个字节，`0x00` 响、`0x01` 停，字符 `0` 会被当成非法值回 `-EINVAL`，`echo` 多带的换行也会被回。
- “灯红没声”的排查记录走了三步，您以后写设备节点没反应可以照着走：第一步看到灯红没声的现象，第二步发现当时没检查 `set_on()` 的返回值，第三步对照驱动源码看到 `BEEP_ON` 是数值 0。
:::

::: tip 前置知识
- 读过 [主窗口](06_mainwindow.md)，知道 `onSampleTick()` 里报警状态变了才调 `set_on()`，写失败时把蜂鸣器标成不可用。
- 读过 [IImu 接口与 MockImu](03_imu_mock.md)，知道设备工厂返回的 `DeviceHandle`，以及 `std::expected` 怎么把错误带回来。
- 板子上要有已经加载的蜂鸣器驱动和 `/dev/beep` 节点。驱动怎么写、怎么编，在 [蜂鸣器驱动教程](../../driver/04_beep_driver/) 里，这一章不重讲。
:::

## IBeeper：接口和它的 Mock

蜂鸣器是设备层里最简单的一个设备，咱们从接口看起。`examples/common/device/beeper.h` 一共二十四行，去掉 `#include` 和注释，剩下的就是全部：

```cpp
namespace imxforge {

struct BeeperOptions {
    std::string dev = "/dev/beep";  // 设备节点
};

class IBeeper {
  public:
    virtual ~IBeeper() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<void, DeviceError> set_on(bool on) = 0;
};

} // namespace imxforge
```

`open()` 和您在 IMU 那边见过的是同一个约定，用之前打开一次，可以反复调。`set_on()` 传 `true` 响、传 `false` 停，返回的 `std::expected` 里不带值，只有成功或者一个 `DeviceError`。错误码在 `device.h` 里一共三种，`to_string()` 把它们转成界面要显示的文字，您看：

- `NotOpen` 是没打开就写，您在界面上看到的是 `not open`。
- `Unavailable` 是节点不存在或者打不开，您在界面上看到的是 `device unavailable`。
- `Io` 是写的字节数不对，您在界面上看到的是 `io error`。

您在界面上看到的“蜂鸣器不可用: io error”，最后那几个字就是从 `Io` 来的。

`BeeperOptions` 只有一个字段 `dev`，默认 `/dev/beep`。您看 `factory.cpp` 里的 `make_beeper()`，它拿这个字段决定造哪个后端，`Backend::Auto` 时用 `access()` 看节点在不在，在就造 `Beep`，不在退回 `MockBeeper`。主窗口调它没传选项，用的就是默认节点。

Mock 的实现在 `device/mock/` 下的两个文件里，加起来不到四十行，`.cpp` 部分您整个看：

```cpp
std::expected<void, DeviceError> MockBeeper::open() {
    m_open = true;
    m_on = false;
    return {};
}

std::expected<void, DeviceError> MockBeeper::set_on(bool on) {
    if (!m_open) return std::unexpected{DeviceError::NotOpen};
    m_on = on;
    return {};
}
```

它不碰任何硬件。`open()` 把 `m_open` 置真、`m_on` 清零，`set_on()` 把布尔值抄进 `m_on`，没打开就写会回 `NotOpen`，和板端后端守同一个约定。头文件留着 `is_on()`，注释写明 level-tool 的指示灯用的是主窗口自己记的命令值，没有读它。您翻 `mainwindow.cpp` 会发现主窗口没有调 `is_on()`，画灯用的是它自己的 `m_beepOn`，也就是上一章讲的“报警决定变了才动蜂鸣器”那个标志。所以 `MockBeeper` 现在的用处是让接口在电脑上有一个能打开、能写入不报错的对象，状态记了，但没人读。

## 板端后端 Beep：打开、写一个字节、退出时静音

`device/real/beep.cpp` 是这一章的主角，整个文件您看一遍，省略了 `#include` 和 `namespace` 那几行：

```cpp
Beep::Beep(std::string dev) : m_dev(std::move(dev)) {}

Beep::~Beep() {
    if (m_fd >= 0) {
        const char off = '\x01';
        const ssize_t n = ::write(m_fd, &off, 1);  // 退出前静音, 别让蜂鸣器一直响
        (void)n;
        ::close(m_fd);
    }
}

std::expected<void, DeviceError> Beep::open() {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
    m_fd = ::open(m_dev.c_str(), O_WRONLY);
    if (m_fd < 0) return std::unexpected{DeviceError::Unavailable};
    return {};
}

std::expected<void, DeviceError> Beep::set_on(bool on) {
    if (m_fd < 0) return std::unexpected{DeviceError::NotOpen};

    // 驱动 (15_tutorial_beep) 比的是字节值: BEEP_ON = 0, BEEP_OFF = 1, 是数字不是字符。
    // 写 '0' (0x30) 会被当成非法值回 -EINVAL。教程 04 章的测试说明曾经写成字符, 2026-12-18 按源码改正。
    const char cmd = on ? '\x00' : '\x01';
    if (::write(m_fd, &cmd, 1) != 1) return std::unexpected{DeviceError::Io};
    return {};
}
```

您看 `open()` 用的是 `O_WRONLY`，因为驱动的 `file_operations` 里只有 `open`、`release`、`write` 三个函数，没有 `read`，打开成只读或者读写都没有意义。打开失败 `m_fd` 小于 0，回 `Unavailable`，界面上就是“蜂鸣器不可用: device unavailable”。已经打开过再调 `open()`，它把旧的 fd 关掉重开，和 IMU 后端一样的做法。

`set_on()` 是整章的要紧处。它准备一个 `char`，`on` 为真取 `'\x00'`，否则取 `'\x01'`，然后 `::write()` 一次，只写一个字节。`write` 的返回值是实际写进去的字节数，驱动成功时返回 1，所以这里拿 `!= 1` 判失败，失败回 `Io`。您注意写的是 `'\x00'`，转义序列对应的是数值为零的那个字节。写成 `'0'` 的话进去的是字符零的编码 0x30，这是后面排查记录的主角。

析构函数您单独看一眼。只要 `m_fd` 有效，它就往节点写一个 `'\x01'` 让蜂鸣器停下，再关 fd。返回值用 `(void)n` 丢掉了，程序都在退出了，没有地方再报这个错。为什么要在这里写一次，您想一下正在响的时候关窗口。蜂鸣器是 GPIO 直推的，驱动只认写进来的字节，没有人写停它就一直响，程序退出了也没人管。上一章讲过主窗口析构时也会调一次 `set_on(false)`，`Beep` 这里是第二道保险。

## 驱动另一头收的是什么

蜂鸣器驱动在 `driver/15_tutorial_beep/alpha-board/beep_driver.c`，这是仓库里驱动源码的目录，序号和教程卷号（driver/04）不是一回事。咱们只看和那个字节有关的两个地方。头文件下面的定义：

```c
static const u8  BEEP_ON  = 0;
static const u8  BEEP_OFF = 1;
```

`write` 的实现，咱们看它怎么比：

```c
static ssize_t beep_write(struct file *filp, const char __user *buf,
                          size_t count, loff_t *ppos)
{
    struct beep_dev *dev = filp->private_data;

    if (!dev) {
        return -ENODEV;
    }

    if (count != 1) {
        return -EINVAL;
    }

    u8 val;
    if (copy_from_user(&val, buf, 1)) {
        return -EFAULT;
    }

    if (val == BEEP_ON) {
        gpiod_set_value(dev->gpio, 0);
        pr_info("beep: ON (GPIO set to LOW)\n");
    } else if (val == BEEP_OFF) {
        gpiod_set_value(dev->gpio, 1);
        pr_info("beep: OFF (GPIO set to HIGH)\n");
    } else {
        return -EINVAL;
    }

    return 1;
}
```

您跟着函数走。`count != 1` 直接回 `-EINVAL`，所以一次必须正好写一个字节，这就是 `echo` 不能用的原因，`echo` 会在末尾多带一个换行，变成两个字节。然后 `copy_from_user` 从 `buf` 抄一个字节进 `val`，类型是 `u8`。接下来的两个 `if` 比的是数值，`val` 等于 0 走响的分支，等于 1 走停的分支，别的值一律 `-EINVAL`。字符 `0` 的编码是十六进制 0x30，和 0、1 都不相等，所以驱动回绝。

极性也在这个函数里。响的那个分支调的是 `gpiod_set_value(dev->gpio, 0)`，日志写的是 `GPIO set to LOW`，也就是说蜂鸣器在引脚拉低的时候响，拉高的时候停。设备树里 `beep-gpios` 标的是 `GPIO_ACTIVE_HIGH`，逻辑值和物理电平一致，写 0 就是物理低电平。`probe` 函数里拿 GPIO 用的是 `GPIOD_OUT_HIGH`，开机默认拉高，所以驱动一加载蜂鸣器是静音的，`remove` 函数卸载时也写一次 `OFF`。极性和设备树怎么对应，驱动教程里专门有一章，您点参考资料里讲 GPIO 极性的一篇。

两个 `pr_info` 都在成功的分支里，回 `-EINVAL` 的路径上一行日志都没有。以后您写设备节点没反应，`dmesg` 里没有 `beep: ON`，也没有 `beep: OFF`，就说明数据根本没走到分支里，问题出在字节数或者字节值上。

## 灯红没声：一个字节的排查记录

笔者把今天在板子上查这个问题的经过写下来，您以后遇到“写设备节点没反应”可以照着走。

现象是这样的。您把水平仪用 `--real` 跑起来，把板子歪过 5°，右栏蜂鸣器灯变红、文字写着“响”，状态栏也是“● 报警”，但是没有声音。读数和报警都对，说明算法层和界面没问题，问题在从 `set_on()` 到蜂鸣器之间的某一段。

当时那版代码没看 `set_on()` 的返回值，驱动把错误报回来没人理，灯照样变红。改法有两处，咱们分开说。第一处是在 `onSampleTick()` 里检查 `set_on()` 的返回值，上一章贴过完整的函数，这里只看接错误的几行：

```cpp
    if (alarm != m_beepOn) {
        m_beepOn = alarm;
        if (m_beeperAvailable) {
            // 写不进去就把蜂鸣器标成不可用, 原因亮在界面上, 别让灯白白变红
            if (auto r = m_beeper->set_on(alarm); !r) {
                m_beeperAvailable = false;
                m_beeperError = QString::fromLatin1(imxforge::to_string(r.error()));
            }
        }
        updateBeepLamp();
```

后面设置状态栏的几行省略了。您注意改完以后灯不再白白变红，文字变成“蜂鸣器不可用: io error”。`io error` 是 `DeviceError::Io` 转出来的，对应 `set_on()` 里 `write` 返回值不等于 1 的分支，也就是说驱动回绝了写入。

然后笔者打开驱动源码对着看，`BEEP_ON` 和 `BEEP_OFF` 是 `u8` 常量 0 和 1，`beep_write` 比的是数值。那版后端照着蜂鸣器驱动教程的[编译测试与调试](../../driver/04_beep_driver/04_build_and_test.md)一篇写，送进去的是字符 `0`，也就是 0x30。那篇教程里当时把方向写反了，说送字符才对、送数字不对，和驱动源码正好相反。第二处改法就是后端 `set_on()` 改成写 `'\x00'` 和 `'\x01'`，也就是您在上面看到的 `beep.cpp`。同一篇教程里的测试命令也改成了 `printf '\x00' > /dev/beep`，背后的说明也一起改了。改完以后板子上再试，歪过 5° 蜂鸣器响，放平停。写设备节点一定要看返回值，不然驱动回绝了您都不知道。文档也会写错，驱动源码才是对照的依据，查到以后文档也要跟着改。

## 上手:在板子上听 /dev/beep

动手之前要有板子，而且蜂鸣器驱动已经加载。您在串口终端里确认节点在：

```bash
ls -l /dev/beep
```

笔者今天在板子上看到的是：

```
crw-------    1 0        0         241,   0 Jan  1 00:34 /dev/beep
```

开头的 `c` 是字符设备，`241` 是主设备号，驱动里 `alloc_chrdev_region` 动态分配的，您板子上的数字可能不一样。权限只有 root 能读写，咱们在板子上就是 root，不用管。

接下来您把排查记录里的两种写法各试一次。送字符：

```bash
printf '0' > /dev/beep
```

您会看到蜂鸣器不动，shell 里报一句 `write error: Invalid argument`。再送数值 0：

```bash
printf '\x00' > /dev/beep
```

蜂鸣器响了。`\x00` 是 `printf` 的转义写法，它往标准输出写的是一个值为 0 的字节，没有别的字符。您看一下内核日志 `dmesg | tail`，笔者今天的记录里能看到 `beep: ON (GPIO set to LOW)`。再送数值 1 让它停，`printf '\x01' > /dev/beep`，驱动的另一个分支把引脚拉高，按源码日志里会多一行 `beep: OFF (GPIO set to HIGH)`，`beep: OFF` 的日志笔者今天没有单独记，您看一眼就行。

最后跑程序。板上的启动脚本 `/root/level-tool.sh` 会加载驱动、设好 `linuxfb` 的环境变量再起程序，您直接跑它。把板子横滚歪过 5°，蜂鸣器响、灯红、状态栏“● 报警”，放平就停。笔者今天录了一段 15.5 秒的视频，下面的 GIF 截的是 3.0 到 6.2 秒：

![您会看到横滚 −13° 时报警、蜂鸣器响，放平后恢复](board-beep.gif)

您对照 GIF 看。4 秒的画面横滚 −13.1°、俯仰 −2.5°，气泡顶到圆盘左边缘，内圈红，蜂鸣器灯红写着“响”。6 秒的画面俯仰 −0.1°、横滚 −0.3°，气泡归中，圈绿，蜂鸣器灭。音轨按每 0.5 秒算一次响度，3.5 到 5.5 秒比底噪高出三十分贝上下，就是蜂鸣器。

您的完成检查：您送字符 `0`，看到 `Invalid argument`。送 `\x00`，听到响，`dmesg` 里有 `beep: ON (GPIO set to LOW)`。程序里歪过阈值会响，放平会停。

## 这一章容易出错的地方

往节点里写了字符。现象是您在 shell 里看到 `write error: Invalid argument`，程序里蜂鸣器一行写着“蜂鸣器不可用: io error”，`dmesg` 里没有 `beep: ON`，也没有 `beep: OFF`。原因是驱动按 `u8` 数值比较，字符 `0` 是 0x30，字符 `1` 是 0x31，两个分支都对不上。改法是用 `printf '\x00'` 和 `printf '\x01'`，C 代码里写 `'\x00'` 和 `'\x01'`。

用 `echo` 写节点。现象是您 `echo 0 > /dev/beep` 报 `Invalid argument`。原因是驱动要求 `count` 等于 1，`echo` 带换行是两个字节。换成 `echo -n 0` 少了换行，送的还是字符 0x30，按源码驱动还是回绝。改法是 `printf '\x00' > /dev/beep`，一个字节，数值 0。

程序被强杀，蜂鸣器一直响。现象是响着的时候 `kill -9` 或者程序崩了，声音不停，这个现象是按代码推的，笔者没有故意试。原因是静音写在 `Beep` 的析构函数里，强制结束进程不会跑析构。改法是往节点写一次 `printf '\x01' > /dev/beep`，或者等驱动卸载时 `remove` 函数关它。

蜂鸣器响和停反了。现象是您送 0 不响、送 1 响。原因是 GPIO 极性和设备树的声明对不上，蜂鸣器是低电平响。改法是对照设备树里 `beep-gpios` 的 `GPIO_ACTIVE_*` 标志和驱动里 `gpiod_set_value` 的值，驱动教程的极性章节讲得细。

## 小结

这一章咱们从设备层这头看到了 `/dev/beep` 另一头。`IBeeper` 只有 `open()` 和 `set_on()`，`MockBeeper` 记状态不出声，板端后端 `Beep` 用 `O_WRONLY` 打开节点，每次只写一个字节，析构时写一次静音。驱动那头 `count` 必须等于 1，字节按 `u8` 数值比较，0 响 1 停，开机默认拉高静音。

排查记录您可以照着走。灯红没声，根因有两个：后端送了字符 `0`，驱动比的是数值。教程里的测试说明把方向写反了，后端照着写就错了。查的顺序是：看到灯红没声的现象，发现当时没检查 `set_on()` 的返回值，再对着驱动源码看它比的是什么。改法有两处，后端改送字节 `0x00` 和 `0x01`，主窗口把错误亮成“蜂鸣器不可用: 原因”，教程也改了过来。

到这儿为止，电脑上的 Mock 和板子上的蜂鸣器都通了。下一章咱们回到算法层，讲校准：零点到底是什么，按一下“校准置零”存了什么，`QSettings` 又把它放在哪个文件里。

## 参考资料

- [examples/common 设备层说明](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/common/README.md)：`IBeeper`、`BeeperOptions` 和后端选择的规则，设备清单里写着蜂鸣器在板上验过的字节。
- [驱动教程里讲 GPIO 极性的一章](../../driver/04_beep_driver/02_gpio_polarity.md)：`GPIOD_OUT_HIGH` 和设备树 `GPIO_ACTIVE_*` 怎么对应。
- [write(2) 手册](https://man7.org/linux/man-pages/man2/write.2.html)：返回值是实际写入的字节数，出错返回 -1 并设置 errno。
- [printf(1) 手册](https://man7.org/linux/man-pages/man1/printf.1.html)：`\xHH` 转义序列的说明，`'\x00'` 写的就是一个零字节。
- [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md)：蜂鸣器按数字字节比较的说明，还有 `board-beep.gif` 的出处。
- [light-meter 讲字符设备客户端的一章](../light-meter/09_ap3216c_client.md)：同样是打开 `/dev` 下的节点，读的是固定长度的字节。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="06_mainwindow.md" variant="sub">← 06 主窗口：接线、状态栏与 Mock 接管</ChapterLink>
  <ChapterLink href="08_calibration.md" variant="sub">08 校准：零点是什么，QSettings 怎么存下来 →</ChapterLink>
</ChapterNav>
