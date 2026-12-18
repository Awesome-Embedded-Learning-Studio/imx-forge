---
title: 主窗口：接线、状态栏与 Mock 接管
---

# 主窗口：接线、状态栏与 Mock 接管

::: info 本节您将学到
- 构造函数怎么用 `make_imu()` 和 `make_beeper()` 拿到设备，`resolved` 字段怎么告诉您实际用的是哪个后端，Mock 时为什么要把指针转成 `MockImu *` 存起来。
- `buildUi()` 的左右分栏是怎么搭的，状态栏的文字从哪来、`[MOCK]` 角标怎么挂上去。
- `onSampleTick()` 每 50ms 做的事：读一帧、推给算法层、喂给圆盘、格式化读数、报警变了就动蜂鸣器和灯。
- 写蜂鸣器失败时为什么要把原因亮出来，这个设计是今天在板子上换来的。
- `takeOverMock()` 怎么从自动晃动切到手动而倾角不跳，方向键一步 0.5° 是怎么加的。
:::

::: tip 前置知识
- 读过 [气泡圆盘](05_bubble_view.md)，知道 `BubbleView` 的五个 setter 和它发出来的 `tiltDragged` 信号。
- 读过 [算法层](04_level_logic.md)，知道 `LevelLogic::push()` 要一帧 `ImuSample`，`tilt()` 和 `alarming()` 各返回什么。
- 记得 [IImu 接口与 MockImu](03_imu_mock.md) 里设备工厂返回的 `DeviceHandle`，一个 `device` 指针加一个 `resolved`。
- 知道 `QTimer` 到点会发 `timeout` 信号，`connect()` 把信号接到槽上，这两件事就行。
:::

## 构造函数：拿设备、认后端、开定时器

`main.cpp` 一共二十来行。它还没建 `QApplication` 就用 `backend_from_args()` 把 `--mock` 和 `--real` 解析好了，解析结果是一个 `Backend` 枚举，原样传给 `MainWindow` 的构造函数。您翻一下 `backend.cpp` 的实现，两个开关同时给才返回空，`main` 这时往标准错误打一行用法然后退出。一个都不给就是 `Backend::Auto`，交给工厂按设备节点在不在自己选。别的参数它不认也不管，原样留给 Qt。您再往下看两行 `setOrganizationName` 和 `setApplicationName`，组织名设成 AELS、应用名设成 level-tool，两个名字决定了 `QSettings` 把校准零点存到哪个文件，第 08 章细讲。

构造函数开头是拿设备，您看注释里就分了主次，IMU 是主传感器，蜂鸣器是配角：

```cpp
    auto imu = imxforge::make_imu(backend);
    m_imu = std::move(imu.device);
    if (imu.resolved == imxforge::Backend::Mock) {
        m_imuMock = static_cast<imxforge::MockImu *>(m_imu.get());
        m_backendTag = QStringLiteral(" [MOCK]");
    }
    if (auto r = m_imu->open(); !r)
        m_openError = QString::fromLatin1(imxforge::to_string(r.error()));
```

`make_imu()` 住在设备层的 `factory.h`，它返回一个 `DeviceHandle`，您在 03 章见过，一个按接口类型持有的 `device` 指针，加一个 `resolved`。`resolved` 的意思是“最后真正用的是哪个后端”。您传 `Backend::Auto` 进去，工厂去看 `/dev/icm20608` 在不在，在就用板端后端，不在退回 Mock，`resolved` 如实写结果。所以主窗口不看命令行参数，看 `resolved`。

`resolved` 是 Mock 时，`static_cast<MockImu *>(m_imu.get())` 把接口指针转回具体类型存进 `m_imuMock`，留着手动注倾角用。您看这个转换，它是安全的，因为工厂在 `resolved` 写 `Mock` 的时候放进去的一定是 `MockImu`，两边在 `factory.h` 里是一起保证的。03 章讲过 `resolved` 和实际类型配套，这里就是它落地的地方。Mock 时还把 `m_backendTag` 设成带一个前导空格的 `[MOCK]`，后面挂到标题和状态栏上。

`open()` 失败不致命，错误码用 `to_string()` 转成文字存进 `m_openError`，等界面搭好再显示。您看蜂鸣器的初始化，写法一样，只是多了一个 `m_beeperAvailable`：`open()` 成功它就是 `true`，失败就把原因存进 `m_beeperError`。

接下来几行是 Mock 专属的，您看 `if (m_imuMock)` 里做了什么。`set_demo_dt(kSampleMs / 1000.0)` 告诉 Mock 两次 `read()` 之间隔多少秒，自动晃动的脚本按这个推进时间，和采样周期一致脚本才走得准。`set_demo_motion(true)` 开脚本，一开屏气泡就游。`m_demoOn` 记下“现在在自动晃”。

再往下是算法层的阈值和零点，零点从 `QSettings` 读。您看构造函数接着设标题、定 1024×600 的窗口大小、搭界面。有错误它就把状态栏刷红，再刷一次蜂鸣器灯，最后开定时器。

定时器的四行代码您看一遍：`new QTimer(this)`、`setTimerType(Qt::PreciseTimer)`、把 `timeout` 信号接到 `onSampleTick`、`start(kSampleMs)`，`kSampleMs` 是 50。`PreciseTimer` 让 Qt 尽量按毫秒准时触发，默认的 `CoarseTimer` 允许 5% 上下的误差。气泡要跟手，这里用精的。

## buildUi：左右分栏

`buildUi()` 有一百多行，咱们看骨架。最外层是一个横向的 `QSplitter`，`setChildrenCollapsible(false)` 不让哪一边被拖到看不见。左边一个面板装 `BubbleView`，满量程 15°、阈值 5°、能不能拖看有没有 Mock 指针，圆盘的 `tiltDragged` 信号接到 `onBubbleDragged` 槽。您注意 `addWidget(m_bubble, 1)` 的第二个参数 1 是伸展因子，窗口拉大时圆盘跟着长。

右边是一个固定 300 像素宽的面板，从上到下依次是：俯仰的标签加大号读数，横滚的标签加大号读数，一条横线，阈值的标签、滑杆和数值，校准按钮，蜂鸣器的灯加文字。Mock 模式下再多一个自动晃动的复选框。最底下一段小字提示，Mock 下写的是“拖气泡 = 倾斜板子, 拖了就停自动晃”，板端后端写的是“数据源: 板上 ICM-20608 + 蜂鸣器”。笔者省略了右栏里逐个控件的创建代码，您对照源码从 `rightPanel` 往下看就行，都是 `new` 完加进 `QVBoxLayout`。

状态栏只放了一个 `QLabel`，`statusBar()->addWidget(m_statusLine)`，您之后看到的状态文字都往它上面写。

## onSampleTick：每 50ms 一帧

定时器每 50ms 调一次 `onSampleTick()`，这是整个程序的心跳，咱们把它整个拿出来：

```cpp
void MainWindow::onSampleTick() {
    auto res = m_imu->read();
    if (!res) {
        // 板上驱动掉线时重开一次再读
        m_imu->open();
        res = m_imu->read();
        if (!res) return;
    }

    m_logic.push(*res);
    const level::Tilt t = m_logic.tilt();
    m_bubble->set_tilt(t.pitch, t.roll);
    m_pitchValue->setText(fmt_deg(t.pitch));
    m_rollValue->setText(fmt_deg(t.roll));

    const bool alarm = m_logic.alarming();
    m_bubble->set_alarming(alarm);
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
        if (m_openError.isEmpty())
            setStatus(alarm ? QStringLiteral("● 报警") : QStringLiteral("● 运行"),
                      alarm ? QStringLiteral("#e74c3c") : QStringLiteral("#a6e3a1"));
    }
}
```

您跟着走一遍。读一帧，读失败就重开一次再读，还失败这一拍就跳过，等下一个 50ms 再来。读到就把帧交给 `m_logic.push()`，算法层第 04 章讲过的四件事在里头跑完，然后 `tilt()` 拿回一对校正后的角度，喂给圆盘，再用 `fmt_deg()` 格式化成带符号的字串写进两个大号标签。`fmt_deg()` 用 `QString::number` 的定点一位小数，符号永远带，所以您在界面上看到的是 `+0.0°` 和 `−0.2°`，没有符号的裸数字不出现。

后半段是报警，您看那个 `if (alarm != m_beepOn)`。`m_logic.alarming()` 拿到算法层带回差的决定，喂给圆盘让它变红或者变回去。`m_beepOn` 记的是“蜂鸣器现在是不是开着”，只有决定和现状不一样才动蜂鸣器和灯，一样就什么都不做，省得每 50ms 都往 `/dev/beep` 写一次。

### 写蜂鸣器失败时把原因亮出来

`set_on()` 返回的是 `std::expected`，写失败会带一个 `DeviceError` 回来。您看函数里判断返回值的位置，失败的时候把 `m_beeperAvailable` 翻成 `false`，把原因存进 `m_beeperError`，紧接着 `updateBeepLamp()` 就会把灯画成灰色，把文字换成“蜂鸣器不可用: io error”。从下一拍起 `m_beeperAvailable` 已经是 `false`，不会再往蜂鸣器写。

这个设计是今天在板子上换来的，笔者把经过说一下。当时的现象是界面右栏蜂鸣器灯变红、写着“响”，但没有声音，因为那版代码没看 `set_on()` 的返回值，驱动把错误报回来没人理。后来改成现在这样，检查 `set_on()` 的返回值，写不进去就把蜂鸣器标成不可用，原因亮在界面上。您看到的水平仪显示和报警状态不受影响，只是少了一个会响的蜂鸣器。驱动为什么会拒绝，第 07 章从 GPIO 那头讲起。

## 状态栏与 [MOCK] 角标

状态栏的文字只从 `setStatus()` 一个口进，咱们看：

```cpp
void MainWindow::setStatus(const QString &text, const QString &color) {
    m_statusLine->setText(text + m_backendTag);
    if (!color.isEmpty()) m_statusLine->setStyleSheet(QStringLiteral("color:%1;").arg(color));
}
```

您注意每次都把 `m_backendTag` 接在文字后面。Mock 下这个标签是带一个前导空格的 `[MOCK]`，板端后端下是空串，所以状态栏只会出现几种样子：“● 运行 [MOCK]”绿字、“● 报警 [MOCK]”红字，板端后端则没有方括号。窗口标题用的是同一个标签，`电子水平仪 · level-tool [MOCK]`。两处都挂角标是为了让您一眼分清眼前的是演示还是真实测量，截屏给别人看也不会认错。

IMU 打不开的时候状态栏是另一种样子，红字“● 设备打不开: device unavailable”，后面照旧接角标。这个文字只在构造函数里设一次，`onSampleTick()` 里 `m_openError` 非空就不再碰状态栏，免得把您看到的错误提示冲掉。

蜂鸣器的灯和文字由 `updateBeepLamp()` 管，您看它画的三种状态：

| 蜂鸣器状态 | 灯的颜色 | 文字 |
|---|---|---|
| 不可用，`m_beeperAvailable` 为 `false` | 灰 `#585b70` | “蜂鸣器不可用: 原因” |
| 可用且正在响 | 红 `#e74c3c` | Mock 下“蜂鸣器 (Mock) 响”，板端后端“蜂鸣器 响” |
| 可用且没响 | 灰 `#585b70` | Mock 下“蜂鸣器 (Mock)”，板端后端“蜂鸣器” |

灯是一个 16×16 的 `QLabel`，靠样式表上色加圆角画成圆点。您在下面的记录里能看到“响”和“没响”两种文字轮着出现。

## Mock 接管：takeOverMock 与方向键

Mock 的自动晃动是一条按时间推进的脚本，开了之后每次 `read()` 倾角都由脚本给，`set_tilt()` 不起作用。您拖气泡或者按方向键，主窗口要做的第一件事是把脚本停掉，不然下一次 `read()` 会把拖出来的倾角冲掉。这件事由 `takeOverMock()` 做：

```cpp
// 从自动晃动切到手动: 停脚本, 倾角停在脚本最后的位置, 不会跳
void MainWindow::takeOverMock() {
    if (!m_imuMock || !m_demoOn) return;
    m_imuMock->set_demo_motion(false);
    m_demoOn = false;
    if (m_demoCheck) m_demoCheck->setChecked(false);
    m_mockTilt = {m_logic.raw().pitch, m_logic.raw().roll};
}
```

为什么倾角不跳。脚本停掉以后 Mock 内部那对俯仰横滚就停在脚本最后算出来的值上，下一次 `read()` 返回的还是那个姿态加噪声，所以您看到屏幕上的读数稳稳地停在原地。`m_demoOn` 翻成 `false`，复选框同步取消勾选，这一步会触发 `onDemoToggled(false)`，它再调 `takeOverMock()`，但 `m_demoOn` 已经是 `false`，第一行就返回了，不会来回递归。最后一行把算法层的 `raw()` 记进 `m_mockTilt`，也就是手动模式的“当前姿态”，用的是减零点以前的值，因为要告诉 Mock 的是绝对姿态。

拖气泡走的槽是 `onBubbleDragged()`，它调完 `takeOverMock()` 就把拖出来的倾角记进 `m_mockTilt`、交给 `set_tilt()`。方向键走的是 `keyPressEvent()`，您看关键几行，函数开头四行是“非 Mock 就交给 `QMainWindow`”，这里省掉了：

```cpp
    double dp = 0, dr = 0;
    switch (event->key()) {
    case Qt::Key_Up: dp = +kArrowStepDeg; break;
    case Qt::Key_Down: dp = -kArrowStepDeg; break;
    case Qt::Key_Right: dr = +kArrowStepDeg; break;
    case Qt::Key_Left: dr = -kArrowStepDeg; break;
    default: QMainWindow::keyPressEvent(event); return;
    }
    takeOverMock();
    m_mockTilt.pitch = std::clamp(m_mockTilt.pitch + dp, -kFullScaleDeg, kFullScaleDeg);
    m_mockTilt.roll = std::clamp(m_mockTilt.roll + dr, -kFullScaleDeg, kFullScaleDeg);
    m_imuMock->set_tilt(m_mockTilt.pitch, m_mockTilt.roll);
    event->accept();
```

`kArrowStepDeg` 是 0.5，上键俯仰加、下键减、右键横滚加、左键减，方向跟上一章圆盘的映射一致，上沿翘气泡往上，右边翘气泡往右。加完用 `std::clamp` 限制在 ±15° 以内，跟圆盘的满量程对得上。您注意到 `default` 分支把别的键原样交回去，板子上按方向键什么都不会发生，因为板子模式下开头四行就把它交回 `QMainWindow` 了。

复选框取消勾选也走 `onDemoToggled()`，重新勾上时把 `set_demo_motion(true)` 打开、`m_demoOn` 翻回 `true`。您要知道脚本接着它自己的时间走，倾角会跳到脚本在那个时刻的值，跟您手动拖到的姿态接不上。

## 析构：把蜂鸣器关掉

析构函数只有一行，`if (m_beepOn && m_beeperAvailable) m_beeper->set_on(false)`。您想想正在响的时候关窗口。蜂鸣器是 GPIO 直推的，驱动只认写进去的字节，没人写“停”它就一直响，程序退出了也没人管。所以析构时要是蜂鸣器还开着、而且它可用，就写一次 `set_on(false)`。板端后端 `Beep` 自己的析构函数里也会写一次停，两道保险。

## 上手:电脑上的 --mock 与 --real

您在 `examples/level-tool` 下编好以后，跑两条命令，`--mock` 一条，`--real` 一条：

```bash
./build/level-tool --mock
./build/level-tool --real
```

`--mock` 起来以后您会看到标题是 `电子水平仪 · level-tool [MOCK]`，状态栏带 `[MOCK]`，右栏两个大数字每秒都在变，每十来秒出圈一次，状态栏在“● 运行”和“● 报警”之间翻，蜂鸣器的灯和文字来回翻，一会儿是“蜂鸣器 (Mock)”，一会儿是“蜂鸣器 (Mock) 响”。然后您按住气泡往右半边拖一下，自动晃动停下，数字定住。笔者今天用一个离屏的小脚本做了同样的事，每秒把界面文字抠出来，记录是：

```
title: 电子水平仪 · level-tool [MOCK]
t=1s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   +5.3°  +6.3°
t=2s  蜂鸣器 (Mock)     ● 运行 [MOCK]   +4.0°  +0.8°
t=3s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   +8.4°  -3.2°
t=4s  蜂鸣器 (Mock)     ● 运行 [MOCK]   +2.4°  -2.0°
t=5s  蜂鸣器 (Mock)     ● 运行 [MOCK]   -4.3°  -2.9°
>>> dragged bubble to right half
t=6s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.6°
t=7s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.5°
t=8s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.8°
t=9s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.4°  +7.0°
after drag, held (|Δ|<1°): YES  (pitch -0.2→-0.4, roll 7.5→7.0)
moved during demo: YES
alarm fired during demo: YES
```

您对照这一章的代码看记录的每一行。前五秒数字在变，是自动晃动的脚本在推。t=1s 和 t=3s 报警，是俯仰或者横滚过了 5°，蜂鸣器的文字跟着变“响”，灯变红。拖动之后数字定在 7.5° 附近，是 `onBubbleDragged()` 把拖出来的倾角交给了 `set_tilt()`，横滚 7.5° 还在阈值以上，所以一直是“● 报警”。

`--real` 在电脑上没有 `/dev/icm20608`，您会看到界面照常起来，但状态栏变红，笔者今天的记录是：

```
title: 电子水平仪 · level-tool
label: ● 设备打不开: device unavailable
label: — (大数字不动)
label: 数据源: 板上 ICM-20608 + 蜂鸣器
```

标题没有 `[MOCK]`，因为 `resolved` 是 `Real`。大数字停在初始的 `+0.0°` 不动，因为 `read()` 一直失败，`onSampleTick()` 每次都在开头就返回了。按代码，蜂鸣器这时候也应该写着“蜂鸣器不可用”加原因，电脑上同样没有 `/dev/beep`。笔者今天的记录里没抠到蜂鸣器的文字，您跑的时候看一眼。

您的完成检查：您在 `--mock` 下拖一下，看数字定住、角标在。您在 `--real` 下看状态栏红字“设备打不开”，界面没崩。

## 这一章容易出错的地方

把 `--real` 当成“一定是板端后端”。现象是您在 Windows 上带 `--real` 跑，标题还是挂着 `[MOCK]`。原因是 Windows 没有板端后端，工厂退回 Mock，`resolved` 如实写 `Mock`。改法是判后端看 `resolved` 和状态栏，别看自己传了什么参数。

拖到半径一半，横滚却不是 7.5°。现象是 Mock 下您按上一章的办法拖，读数比 7.5° 小一点或者大一点，差值固定。原因是您之前按过校准，零点存进了 `QSettings`，开机就加载了，界面显示的是减过零点的偏差，而 `set_tilt()` 设的是绝对姿态。改法是清掉存的零点，第 08 章讲它存在哪、怎么清。

重新勾上自动晃动，气泡猛地跳一下。现象是您拖到某个位置以后勾回复选框，气泡一下跳开。原因是脚本接着它自己的时间走，手动姿态它不接。README 操作表也写明了会跳。您要是想让它接着手动姿态走，得在 `onDemoToggled()` 里把脚本时间对上，这个留给您自己改。

正在响的时候关窗口，蜂鸣器不停。现象是关了程序蜂鸣器还响，直到别的东西往 `/dev/beep` 写一个字节。原因是您把析构函数里的 `if` 删了或者改坏了。改法是留着它，`m_beepOn && m_beeperAvailable` 两个条件都不能省。

## 小结

这一章咱们把 `MainWindow` 接起来了。构造函数用 `make_imu()` 和 `make_beeper()` 拿设备，`resolved` 说哪个后端就信哪个，Mock 时把指针转成 `MockImu *` 留着注入，`open()` 失败不致命、原因存起来等界面显示。`buildUi()` 是一个横向分栏，左边圆盘、右边一列读数和控件，状态栏一个 `QLabel`。`onSampleTick()` 是心跳，每 50ms 读一帧、推给算法层、喂给圆盘、格式化读数，报警状态变了才动蜂鸣器和灯。

您看到了写蜂鸣器失败时把蜂鸣器标成不可用、把原因亮出来的代码，这是今天在板子上用一次“灯红没声”换来的设计。`takeOverMock()` 让您从自动晃动切到手动时倾角不跳，方向键一步 0.5°。关窗口的时候析构函数把蜂鸣器关掉。电脑上的 Mock 已经把整条链路跑通了：Mock 出数据，算法层算倾角，圆盘把它画出来，主窗口把这几样接在一起。下一章咱们去看蜂鸣器的另一头，从 GPIO 到 `/dev/beep`，驱动为什么对一个字节这么挑剔。

## 参考资料

- [examples/common 设备层说明](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/common/README.md)：`DeviceHandle`、`resolved` 和后端选择的规则。
- [QTimer 文档](https://doc.qt.io/qt-6/qtimer.html)：`PreciseTimer` 和 `CoarseTimer` 的精度说明。
- [QSettings 文档](https://doc.qt.io/qt-6/qsettings.html)：组织名和应用名怎么决定配置文件的位置，第 08 章会用。
- [light-meter 讲三态界面的第 05 章](../light-meter/05_three_state_ui.md)：同样是 `QTimer` 驱动的采样和界面刷新。
- [蜂鸣器驱动教程](../../driver/04_beep_driver/)：`/dev/beep` 那一端收的是什么字节。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="05_bubble_view.md" variant="sub">← 05 气泡圆盘：用 QPainter 自绘</ChapterLink>
  <ChapterLink href="07_beeper.md" variant="sub">07 蜂鸣器：从 GPIO 到 /dev/beep，一个字节的教训 →</ChapterLink>
</ChapterNav>
