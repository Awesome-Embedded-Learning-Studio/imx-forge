---
title: 收束：数据流全图与方法论回顾
---

# 收束：数据流全图与方法论回顾

::: info 本节您将学到
- 一张从重力到蜂鸣器的数据流全图，每个方框您都能对上本系列的某一章和某个源码文件。
- 图里哪些住在 examples/common，哪些是 light-meter 留下来的、哪些是给水平仪新加进设备层的，哪些住在 examples/level-tool、是这个项目新写的。
- light-meter 教的接口早定、Mock 走在板端前面、运行时切后端，在 level-tool 里各落在哪几行代码上，哪些做法是新添的。
- 校准按钮、触摸拖动、locale 警告、报警区和内圈的不一致、触摸屏校准库 tslib 的校准、模拟器上 icm20608 读出来的数据不对，这些没做完的事各自停在哪。
- #94 里排在后面的 B2 敲击开关和 C3 传感仪表盘，要的零件哪些已经现成，各自还要多做什么。
:::

::: tip 前置知识
- 读过本系列第 01 到 08 章，这是收束章，不引入新代码。把程序放到板子上（NFS 挂根，也就是根文件系统放在电脑上通过网络挂，还有设备树、驱动、交叉编译、Qt 运行时）本系列不单独成章，板上验过什么、还有什么没验记在 [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md) 里，启动脚本在 [board/level-tool.sh](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/board/level-tool.sh)。
- 电脑上 `examples/level-tool/build/` 还在，是您按第 01 章和第 04 章编出来的，上手要跑的 `ctest` 和 `--mock` 都从它来。
:::

## 一张图：从重力到蜂鸣器

走完八章，您手里有一个放到板子上会响的水平仪。这一章咱们退一步，把数据从芯片到蜂鸣器的整条路画成一张图，每个方框旁边标着它对应哪一章。您要是能把图在纸上画出来，每个箭头都说得出名字，这个项目就算学到了手。哪个箭头讲不出来，您就回对应章节再看一眼。

```mermaid
flowchart TD
    G["物理世界<br/>重力竖直向下, 板子一歪<br/>重力在三根轴上的分量就挪"]
    -- "ECSPI3 总线 · driver/21<br/>(驱动卷 ICM-20608 那一章)" --> DEV["/dev/icm20608<br/>一次 read() 读 7 个 int32<br/>{gx, gy, gz, ax, ay, az, temp}"]

    DEV -- "POSIX open / read" --> MAKE_IMU

    subgraph COMMON["examples/common · imx_forge_devices — light-meter 留下的设备层"]
        direction TB
        MAKE_IMU["make_imu(Backend)<br/>--mock / --real / 不给参数<br/>按 /dev/icm20608 在不在选"]
        REAL_IMU["Icm20608::read()<br/>raw ÷ 16384 → g, ÷ 16.4 → °/s<br/>(02 章, 新加进设备层)"]
        MOCK_IMU["MockImu::read()<br/>set_tilt 注入姿态, 或走自动晃动脚本<br/>按正推公式造 ax ay az, 叠 ±0.02 g 噪声<br/>(03 章, 新加进设备层)"]
        SAMPLE["ImuSample<br/>7 个 float"]
        MAKE_BEEP["make_beeper(Backend)<br/>同一个 Backend, 同样的分法"]
        REAL_BEEP["Beep::set_on(bool)<br/>往 /dev/beep 写 1 字节<br/>0x00 响 0x01 停, 驱动按数值比较<br/>(07 章)"]
        MOCK_BEEP["MockBeeper::set_on(bool)<br/>只记 m_on, 不出声<br/>主窗口的灯没读它"]
    end

    MAKE_IMU -- Real --> REAL_IMU --> SAMPLE
    MAKE_IMU -- Mock --> MOCK_IMU --> SAMPLE

    SAMPLE -- "unique_ptr&lt;IImu&gt; + resolved<br/>QTimer 每 50 ms 调一次 (06 章)" --> TICK

    subgraph APP["examples/level-tool — 这个项目新写的"]
        direction TB
        TICK["MainWindow::onSampleTick()<br/>m_imu.read(), 失败就重开一次再读<br/>再失败跳过这一拍"]
        LOGIC["LevelLogic::push(sample) (04 章, 不依赖 Qt)<br/>① tilt_from() 用 atan2 算俯仰和横滚 (02 章)<br/>② 指数平滑 α = 0.3, 第一帧直接到位<br/>③ 减校准零点, 零点开机从 QSettings 读 (08 章)<br/>④ 回差 0.5° 判报警, mag = max(|pitch|, |roll|)"]
        BUBBLE["BubbleView::set_tilt() (05 章, QPainter 自绘)<br/>倾角 ÷ 15° × 半径 = 气泡位置, 出圈贴边"]
        LCD["linuxfb → /dev/fb0 → LCD<br/>(板端)"]
        NUM["fmt_deg() → 两个大数字 QLabel<br/>“+2.4°” “−0.2°”"]
        ALARM["alarming() → set_alarming()<br/>内圈和气泡变红"]
        BEEPW["m_beeper.set_on(alarm)<br/>报警状态变了才写<br/>写失败 → “蜂鸣器不可用: 原因” 亮在右栏"]
        STATUS["setStatus(“● 报警” / “● 运行”)<br/>Mock 时加 “ [MOCK]”"]
        DRAG["回流, 只在 Mock 下<br/>tiltDragged(pitch, roll) → onBubbleDragged()<br/>→ takeOverMock(): 停脚本, 倾角停在脚本最后的位置<br/>→ MockImu.set_tilt(), 下一次 read() 按新姿态造数据"]
    end

    TICK --> LOGIC
    LOGIC -- "tilt()" --> BUBBLE --> LCD
    LOGIC -- "tilt()" --> NUM
    LOGIC -- "alarming()" --> ALARM
    ALARM --> BEEPW
    ALARM --> STATUS
    BEEPW -- Real --> REAL_BEEP
    BEEPW -- Mock --> MOCK_BEEP
    BUBBLE -. "拖气泡 (Mock)" .-> DRAG
    DRAG -.-> MOCK_IMU
```


咱们从上往下读。最上面是物理世界，您把板子一歪，重力在三根轴上的分量就挪，这是第 02 章推公式的出发点。往下经过 ECSPI3 和驱动（[驱动卷 ICM-20608 那一章](../../driver/09_spi_icm20608_driver/)细讲），`/dev/icm20608` 一次 `read()` 交回 7 个 int32 原始值，这是笔者装驱动时串口里看到的东西，`icm20608 spi2.0: icm20608 probe success` 就是它。

中间那个大框是 `examples/common`，编成静态库 `imx_forge_devices`。您注意框里有两类东西。一类是 light-meter 留下的机制，`DeviceError` 加 `std::expected` 的出错约定，`Backend` 枚举和 `--mock`、`--real` 的解析，`DeviceHandle` 把设备指针和 `resolved` 装在一起，注入口只放在 Mock 类上。这些机制咱们一行没改。另一类是给水平仪新加进去的两组文件，`IImu` 一组（`ImuSample`、`tilt_from()`、`MockImu`、`Icm20608`）和 `IBeeper` 一组（`MockBeeper`、`Beep`）。它们住在设备层，是为了后面的 B2 和 C3 也能直接拿。

`make_imu()` 那个分叉是第 03 章讲的内容。您传进去的 `Backend` 是 `Auto`，它用 `access()` 看 `/dev/icm20608` 在不在，在就把 `Icm20608` 装进 `unique_ptr<IImu>`，不在装 `MockImu`，`resolved` 如实写结果。两条路出来的都是同一个 `ImuSample`，所以下面那个框里的代码一行都不用知道数据从哪来。蜂鸣器那边 `make_beeper()` 是同样的分法，只是接口换成了 `open()` 和 `set_on()`。

您看最下面那个框，是 `examples/level-tool` 自己的代码，全部是这个项目新写的。定时器每 50 ms 调一次 `onSampleTick()`，读一帧就交给 `LevelLogic::push()`，算法层在里头算倾角、平滑、减零点、判报警，第 04 章逐个讲过。它出来两样东西，一对角度和一个布尔值，主窗口拿着它们分三路用：喂给 `BubbleView` 画气泡，格式化成两个大数字，报警变了才去动蜂鸣器和状态栏。

框底下的回流只在 Mock 下存在。您拖一下气泡，`BubbleView` 把鼠标位置反算成倾角发 `tiltDragged` 信号，主窗口调 `takeOverMock()` 停掉脚本，再把倾角交给 `MockImu::set_tilt()`，下一次 `read()` 就按新姿态造数据。板端后端没有回流，`set_tilt()` 只在 `MockImu` 上，第 03 章说过为什么。

您再看图里两个跨界的地方。一处是 `/dev/icm20608` 和 `/dev/beep` 两个节点，驱动和应用两头必须对同一份字节布局，7 个 int32 的顺序，一个字节的数值，第 02 章的 16384 和第 07 章的 0x00 都是在这里对上的，第 07 章讲的“灯红没声”就出在这里。另一处是 `examples/common` 和 `examples/level-tool` 中间的连线，线以上的设备层不知道 Qt 是什么，线以下的 level-tool 是 Qt 程序。`LevelLogic` 放在线以下却也不依赖 Qt，这是刻意的，下一节说为什么。

## 回头看：light-meter 的方法，哪些原样用了

light-meter 十一章教的是造工程的方法：接口为什么要早于界面定下来，Mock 怎么把物理世界假装出来，后端怎么在运行时切换。咱们逐个对，看它们在 level-tool 里落在哪。

接口早定，light-meter 用 `ILightSensor` 论证过：接口要在任何界面代码之前定下来。level-tool 把它直接用上了，`IImu` 和 `IBeeper` 两个接口，第 03 章和第 07 章您都见过，界面只拿基类指针调 `open()` 和 `read()`。回报是同一个二进制，`--mock` 和 `--real` 换的是工厂造的对象，主窗口一行没动，板上的[启动脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/board/level-tool.sh)也只是把参数转给程序。

Mock 走在板端前面，light-meter 的 `MockLightSensor` 用正弦假装昼夜，level-tool 的 `MockImu` 用两根正弦假装有人摇板子，思路一样。您回想第 01 到 06 章，倾角公式、算法层、圆盘、主窗口全是在电脑上调到能看的，板子一次没插。

运行时切后端，咱们照着 `make_light_sensor()` 的样子加了 `make_imu()` 和 `make_beeper()`，`DeviceHandle`、`resolve()`、Windows 上 `IMXFORGE_HAS_REAL` 没定义一律给 Mock，这些机制一行没改。注入口只放在 Mock 类上，界面看 `resolved` 再 `static_cast`，第 06 章讲构造函数时，您能看到它落地的样子。

三样之外，咱们在 level-tool 里多做了三样，light-meter 里没有或者只做了一半。

纯算法层不依赖 Qt 可测，light-meter 的三态逻辑（运行、告警、息屏）住在 `mainwindow.cpp` 里，和 `QTimer` 混在一起，没有单独的测试。level-tool 把平滑、校准、回差抽成 `level_logic.h`，只包含 `<algorithm>`、`<cmath>` 和 `device/imu.h`，`level_logic_smoke` 不链任何 Qt 库，22 项检查瞬间跑完。您以后换一种平滑办法，改完跑一下它就知道有没有把别的东西弄坏，不用把界面拉起来。

错误上屏，您在 light-meter 里见过 `open()` 失败时把“● 设备打不开”亮在状态栏，level-tool 照搬了。新加的是运行中的写失败，主窗口检查 `set_on()` 的返回值，写不进去就把蜂鸣器标成“蜂鸣器不可用: io error”，灯不再白白变红。第 06 章说过，这是今天在板上用一次“灯红没声”换来的。

light-meter 的部署章讲的是步骤，环境变量怎么设、字体往哪放。level-tool 放到板子上时，笔者在排查上多走了一层：Qt 报的错只是起点。查蜂鸣器的时候，笔者检查 `set_on()` 的返回值，再对着驱动源码看它比的是什么，第 07 章写了。您以后在板上遇到“文件明明在却说找不到”，也别停在报错上，顺着依赖和查找路径往下追。

## 没做的，如实列在这里

收束章不该只报好消息。下面这些是今天没做完或者没验过的，您接着做的时候心里有数。

- 校准按钮和触摸拖动没在板上按过。板子上的触摸走 Qt 自己读内核输入事件的接口，也就是 evdev，没经过校准库，goodix 驱动内建在内核里。放平时不校准读数就是 −0.1° 和 −0.3°，但按钮按下去以后归零、存进 `/root/.config/AELS/level-tool.conf`、重开还在，这些步骤都留给您在板上验，第 08 章写了步骤。拖气泡只在 Mock 下有，板上同样没拖过。
- locale 警告没解决。板上设了 `LANG=C.UTF-8`，您启动 Qt 还是能看到 `Detected locale "C" with character encoding "ANSI_X3.4-1968"`，glibc 是 2.42，原因没查清。它只是警告，程序和中文显示都正常。
- 报警判的是两轴绝对值里大的那个，圆盘上画的报警线却是一个圆。您斜着歪，俯仰和横滚各 4.5°，气泡已经出了 5° 的圈，蜂鸣器不响。改法一行，把 `update_alarm()` 里的 `mag` 换成 `std::hypot(t.pitch, t.roll)`，圆盘那边不用动，内圈本来就是圆。要跟着改的还有测试 `test_alarm_on_either_axis` 最后一行，两轴各 −4° 不响的断言会反过来。改不改留给您按自己的用法决定，正方形判法是现在源码里的设计。
- 触摸屏的校准库 tslib 没有校准。它的库文件 `libts.so.0` 被笔者拷进板子的根文件系统，只是因为 Qt 的 linuxfb 插件链着它，程序里的触摸没走 tslib。您要做 C3 靠触摸旋转和切页的界面，校准这一步绕不过去。
- 模拟器上 icm20608 读出来的数据不对，没修。您在 [todo.md](../../../todo/todo.md) 里能看到一条 SPI FIFO 字打包的记录，修通之后 B2 和 C3 可以在模拟器上验。A2 走的是真正的板子，不受它影响。

还有一处咱们要交代，是设计上就不做的，陀螺仪融合。`tilt_from()` 只在板子静止时准，0.1 g 的线加速度就折成 5.7°，第 02 章算过。想在动的时候也准，得把角速度积分进来和加速度融合，MEMS 几 °/s 的零偏要一起处理，README 里写明了这个项目不做。

## 下一站：B2 敲击开关和 C3 传感仪表盘

[#94 的项目梯度清单](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/94)里，level-tool 是 A2，排在它后面、同样读 ICM-20608 的有两个，B2 敲击开关 `knock-detector` 和 C3 传感仪表盘 `sensor-dashboard`。它们要的 `IImu`、`MockImu`、`tilt_from()` 咱们已经放进 `examples/common`，设备层那部分您不用再造一遍。

B2 要做的主要是算法。#94 给它的数据流是高频读加速度、滑动方差或峰值检测、事件判定、翻转 LED，界面上滚动显示事件。它要从一串加速度里认出敲了一下，还要把敲和拿起板子区分开，单击双击可切，灵敏度可调。`LevelLogic` 不依赖 Qt 的写法可以直接照搬，您大概要给 `MockImu` 加一个造敲击脉冲的注入口，现在的 `set_shake()` 只是把噪声放大十倍。LED 在设备层里还没有接口，照着 `IBeeper` 的样子加一组就行。硬件和 level-tool 是同一套，只多一个 LED。

C3 要做的主要是广度，您看 #94 给它列的硬件，AP3216C、ICM-20608、LED、按键和触摸屏，一屏集成光照曲线、六轴姿态球、LED 控制和按键状态，多页切换。光照的 `ILightSensor` 从 light-meter 来，也是现成的。姿态球要用到 `ImuSample` 里水平仪没用上的 `gx`、`gy`、`gz`，倾角还是 `tilt_from()` 算。LED 和按键设备层里还没有，触摸要校准。#94 给它的数据流是后端线程轮询各 `/dev` 节点再经信号槽送到界面，采样从主线程的 `QTimer` 挪到后端线程，这是 level-tool 没碰过的结构。

两个项目现在的状态，[todo.md](../../../todo/todo.md) 里记着，B2 的板上链路今天随 level-tool 一起通了，模拟器上 icm20608 的数据还没修好，C3 在梯度上排在 B2 后面。您从哪一个开始，看手边有没有板子。有板子，B2 就能开工。

## 上手:回到电脑上，把整条链路再走一遍

收束章的上手不带新东西，您回到电脑上把图里能走到的方框再跑一遍，当作整个系列的回看。板子不用插，`examples/level-tool/build/` 是第 01 章编的，要是删了就按第 01 章的命令重新配一遍。

第一步跑测试，算法层和设备层两个框各一个，您在 `examples/level-tool` 下：

```bash
ctest --test-dir build
```

笔者今天的输出是：

```
1/2 Test #1: level_logic_smoke ................   Passed
2/2 Test #2: mock_smoke .......................   Passed
100% tests passed, 0 tests failed out of 2
```

`level_logic_smoke` 对应图里 `LevelLogic` 那个框，22 项检查。`mock_smoke` 是 `examples/common` 的，对应 `MockImu` 和 `Icm20608` 换算的那个框，864 项检查。您直接跑两个可执行文件能看到检查数：

```bash
./build/level_logic_smoke
./build/common/imx_forge_devices_smoke
```

您会看到前者末尾打一行 `22 checks, 0 failed`，后者打 `864 checks, 0 failed`。中间没有任何 `FAIL` 行就是全过。

第二步您跑程序，强制 Mock：

```bash
./build/level-tool --mock
```

窗口标题是“电子水平仪 · level-tool [MOCK]”，气泡自己在游，右栏两个大数字每秒在变，每十来秒出圈一次，蜂鸣器一行写着“蜂鸣器 (Mock) 响”，状态栏是“● 报警 [MOCK]”。然后您按住气泡往右拖到半径一半松开，自动晃动停下。笔者今天用离屏脚本做了同样的事，拖动之后几秒的记录是：

```
>>> dragged bubble to right half
t=6s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.6°
t=7s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.5°
t=8s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.8°
t=9s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.4°  +7.0°
after drag, held (|Δ|<1°): YES  (pitch -0.2→-0.4, roll 7.5→7.0)
```

您对照图读上面的记录。拖动走的是框底下的回流，`tiltDragged` 到 `takeOverMock()` 再到 `set_tilt()`。横滚定在 7.5° 左右，是拖到半径一半乘满量程 15° 算出来的，±0.1 到 0.3° 的抖动是 `MockImu` 叠的噪声。横滚 7.5° 过了 5° 的阈值，所以报警状态一直是“● 报警”，蜂鸣器一行一直是“响”。

您的完成检查：`ctest` 两项 Passed，直接跑两个 smoke 末尾都是 0 failed，`--mock` 下拖一下横滚定在 7.5° 左右、标题和状态栏带 `[MOCK]`。都对上，图里电脑上能走到的两个框就都过了一遍。板上的 `/dev/icm20608` 和 `/dev/beep` 两个节点，笔者今天已经走通，您手边有板子的话，驱动装好之后用板上的[启动脚本](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/board/level-tool.sh)，也就是 `/root/level-tool.sh --real`，起程序，看气泡跟着板子走、歪过 5° 蜂鸣器响。

## 这一章容易出错的地方

您把图里 Mock 的回流当成板上也能走，在 `--real` 下拖气泡。现象是光标是普通箭头，按了没反应。原因是 `set_draggable(m_imuMock != nullptr)` 只在 Mock 下给拖，`set_tilt()` 也只在 `MockImu` 上。改法是不用改，板上气泡只跟板子的姿态走，要手动注入就加 `--mock`。

您看到 `ctest` 2/2 Passed，以为三条验收都齐了。原因是测试跑在电脑上，只覆盖算法层和 Mock 数据，校准按钮和触摸要板子，今天没验。改法是按第 08 章的步骤在板上按一次校准，把读数和配置文件的样子记下来。

您准备做 B2，打算在 `tilt_from()` 里加敲击的判断。原因是把倾角和敲击混在一个函数里想了。改法是 `tilt_from()` 不动，敲击检测另写一个不依赖 Qt 的类，输入还是 `ImuSample`，照 `LevelLogic` 的样子配一个 smoke 测试。

您斜着歪板子，气泡出了内圈，蜂鸣器不响，以为 `alarming()` 的输出断了。原因是报警判的是两轴绝对值里大的那个，内圈画的是圆，上面“没做的”一节里说过。改法是改 `update_alarm()` 里 `mag` 的算式，或者接受这个设计。

## 小结

这一章咱们把 level-tool 画成了一张图。重力在三轴上的分量经 `/dev/icm20608` 进来，`examples/common` 按后端把它换成 `ImuSample`，`examples/level-tool` 的 `LevelLogic` 算成一对角度和一个报警标志，主窗口分三路送去画气泡、刷数字、写蜂鸣器。设备层里机制是 light-meter 的，`IImu` 和 `IBeeper` 两组文件是新加的，项目里新写的是算法层、圆盘和主窗口。

方法论上，咱们把接口早定、Mock 走在板端前面、运行时切后端三样原样再用了一遍，一行没改就够用。新添的是三样。算法层抽出来，不依赖 Qt，能在没有图形环境的机器上测。写设备失败时把原因亮在界面上。板上运行时的问题要往下再查一层，Qt 报的错只是起点。

九章到这里。您从 light-meter 留下的骨架开始，换上一颗六轴传感器，做出一个放到 i.MX6ULL 上会随板子倾斜游动、歪过阈值会响的水平仪，中间把倾角公式、Mock、算法层、自绘、校准各走了一遍。板端验过什么、还有什么没验，笔者替您记在 README 里。没做的那些留给您，B2 和 C3 的零件也已经在 `examples/common` 里。下一个项目等您开工。

## 参考资料

- [项目梯度清单 #94](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/issues/94)：A2 level-tool 的定义和三条验收，B2 敲击开关与 C3 传感仪表盘的目标、数据流和功能点。
- [待办清单 todo.md](../../../todo/todo.md)：A2 真板验收记录，B2 和 C3 的现状，模拟器上 icm20608 数据不对的记录。
- [驱动卷 ICM-20608 那一章](../../driver/09_spi_icm20608_driver/)：ICM-20608 的 SPI 驱动和板上读数记录，第 02 章用它的读数验过公式。
- [light-meter 讲接口为什么要早于界面定下来的一章](../light-meter/03_sensor_contract.md)：接口早定的论证。
- [light-meter 讲 Mock 怎么把物理世界假装出来的一章](../light-meter/04_mocked_backend.md)：Mock 走在板端前面的做法。
- [light-meter 讲后端在运行时切换的一章](../light-meter/07_cmake_seam.md)：工厂、`DeviceHandle` 和 `resolved` 的来处。
- [light-meter 的收束章](../light-meter/11_wrap_up.md)：同样的全图加方法论回顾，那边是光照一路。
- [examples/common 设备层 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/common/README.md)：设备清单、后端选择表和冒烟测试的跑法。
- [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md)：板上验过的和还没验的清单。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="08_calibration.md" variant="sub">← 08 校准：零点是什么，QSettings 怎么存下来</ChapterLink>
  <ChapterLink href="../" variant="sub">应用项目 →</ChapterLink>
</ChapterNav>
