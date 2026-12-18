---
title: 校准：零点是什么，QSettings 怎么存下来
---

# 校准：零点是什么，QSettings 怎么存下来

::: info 本节您将学到
- 零点的物理含义：板子放的面和传感器的焊装都有偏差，校准就是把当前姿态记成基准，之后显示的是相对它的偏差。
- `LevelLogic` 里 `calibrate()`、`set_zero()`、`zero()`、`clear_calibration()` 各动什么，哪个给按钮用、哪个给加载用。
- `main.cpp` 设的组织名 `AELS` 和应用名 `level-tool` 怎么决定配置文件落在 `~/.config/AELS/level-tool.conf`。
- 构造时 `loadCalibration()` 读零点、`onCalibrate()` 存零点，重新校准就是覆盖，没有历史记录。
- 为什么每次开机不用重校，什么情况下该重校。
- 怎么在板子上验证校准。这一步笔者没有在板子上做过，留给您。
:::

::: tip 前置知识
- 读过 [算法层](04_level_logic.md)，知道 `calibrate()` 抄的是平滑值，`tilt()` 返回的是减过零点的偏差。
- 读过 [主窗口](06_mainwindow.md)，知道构造函数会从 `QSettings` 读零点，右栏有校准按钮。
- 听说过 `QSettings` 就行，它是 Qt 存配置的类，笔者会说它把文件放在哪。
:::

## 零点是什么

您把板子往桌上一放，读数就多半不是零了。原因一半在桌面的不平上、一半在板子里面。您觉得平的桌子跟地球的重力方向比，歪个一两度是很常见的事。焊在 PCB 上的传感器芯片，芯片的敏感轴和板子的边缘也不一定严格对齐。您把板子放得再平，读出来的俯仰和横滚也带着一个固定的偏角。两处偏差加起来就是您在屏幕上看到的那个数。

校准做的事很简单。您把板子放到一个您愿意叫它“水平”的姿态上，您按一下“校准置零”，程序把此刻平滑后的倾角记下来，咱们把它叫作零点。按钮上的提示文字就是源码里的那句“把板子放到认为水平的位置, 按一下, 当前姿态记为零点”。之后屏幕上显示的，是当前倾角减去零点，也就是相对您按下时那个姿态的偏差。板子回到那个姿态时显示的就是 0°，您往哪边歪就往哪边出数。您的桌面歪两度也没关系，因为零点里已经把那两度算进去了。

严格算相对姿态，咱们就得用旋转。零点姿态和当前姿态对应的是两个旋转，相对姿态是两个旋转的复合再取逆，俯仰和横滚在里面是耦合的，横滚会影响俯仰的读数。咱们的 `LevelLogic` 没有这么做，`tilt()` 里用的就是两个减法。在几度的范围内，旋转耦合带来的误差和两个角度的乘积同量级，笔者按三度乘三度估了一下，误差在 0.2° 以内了。水平仪的满量程是 15°，显示的精度是一位小数，您看不出来这个误差。您要是哪天把零点定在几十度的斜坡上，减法就会开始不准了，咱们那时候再考虑旋转。

## 零点在 LevelLogic 里怎么存

`level_logic.h` 里和零点有关的只有下面几行，咱们一次看完，省略了中间的 `push()`：

```cpp
    void set_zero(Tilt zero) { m_zero = zero; }
    Tilt zero() const { return m_zero; }

    // 校准: 把当前平滑后的倾角记成零点。之后 tilt() 就是相对这个姿态的偏差。
    void calibrate() { m_zero = m_smoothed; }
    void clear_calibration() { m_zero = {0.0, 0.0}; }

    Tilt raw() const { return m_smoothed; }                  // 平滑后、减零点前
    Tilt tilt() const { return {m_smoothed.pitch - m_zero.pitch, m_smoothed.roll - m_zero.roll}; }
```

`set_zero()` 和 `zero()` 是咱们的一对存取。`set_zero()` 把您给的一对角度原样抄进 `m_zero`，`zero()` 把 `m_zero` 原样交还给您，一个是给加载用的，一个是给保存用的，您下面看 `mainwindow.cpp` 时对得上。`calibrate()` 是给按钮用的，它不看外面给了什么，只把此刻的平滑值抄进 `m_zero`。咱们的 `clear_calibration()` 把零点归成 {0, 0}，归零以后 `tilt()` 就等于 `raw()` 了，显示回到传感器的绝对倾角。

这些函数碰的都只有 `m_zero`，平滑值和报警标志它们不动。您注意 `update_alarm()` 是在 `push()` 末尾调的，所以按了校准以后 `tilt()` 立刻变了，报警状态要等下一帧的 `push()` 进来才重算，中间的间隔最多 50ms。界面上的两个大数字和气泡也是同一个节奏，`onCalibrate()` 里没有直接刷它们的代码，界面要等下一次 `onSampleTick()` 来了才刷新。

## QSettings 把文件放在哪

咱们把零点存在 `QSettings` 里。`QSettings` 是 Qt 给程序存配置的类，它的用法是用 `value(键, 默认值)` 读、用 `setValue(键, 值)` 写，文件的路径由组织名和应用名决定。咱们在 `main.cpp` 里设好组织名和应用名，您看建完 `QApplication` 之后的三行：

```cpp
    QApplication a(argc, argv);
    // 校准零点存在 QSettings 里, 组织名和应用名决定它落在哪个文件
    QCoreApplication::setOrganizationName(QStringLiteral("AELS"));
    QCoreApplication::setApplicationName(QStringLiteral("level-tool"));
```

您按 Qt 文档的规则看，Linux 上 `QSettings` 用的是 INI 文本文件，它的路径是 `~/.config/<组织名>/<应用名>.conf`。组织名 `AELS`、应用名 `level-tool` 对应的文件就是 `~/.config/AELS/level-tool.conf`。板上的启动脚本以 root 身份跑程序，`~` 就是 `/root` 的意思，所以文件就落在 `/root/.config/AELS/level-tool.conf` 了。脚本里设的是 `LANG` 和两个 `QT_QPA_` 开头的变量，没有设 `XDG_CONFIG_HOME`，设了的话 Qt 会换目录，您知道就行。

您注意名字的设置位置有讲究。您用默认构造函数建 `QSettings` 时，它取来的是 `QCoreApplication` 里存的组织名和应用名，取的时机是构造的时候，所以您得在第一个 `QSettings` 对象出现以前把名字设好。`MainWindow` 的构造函数会调 `loadCalibration()`，那里就有第一个 `QSettings` 对象了，您把两个 `set` 放在建 `MainWindow` 之前正合适。

## 读和存：loadCalibration 与 onCalibrate

`mainwindow.cpp` 末尾的两个函数加起来十行，您整个看：

```cpp
level::Tilt MainWindow::loadCalibration() {
    QSettings s;
    return {s.value(QStringLiteral("calibration/pitch"), 0.0).toDouble(),
            s.value(QStringLiteral("calibration/roll"), 0.0).toDouble()};
}

void MainWindow::saveCalibration() {
    QSettings s;
    s.setValue(QStringLiteral("calibration/pitch"), m_logic.zero().pitch);
    s.setValue(QStringLiteral("calibration/roll"), m_logic.zero().roll);
}
```

`QSettings` 里的键是 `calibration/pitch` 和 `calibration/roll` 两个。斜杠在 `QSettings` 里是分组的符号，按它的规则文件里应该有一个 `calibration` 小节，里面的两个值具体长什么样留给您在板子上 `cat` 出来看。`value()` 的第二个参数是默认值，文件不存在或者键不存在时返回的是 `0.0`，所以您第一次跑程序零点就是 {0, 0}，您不用特殊处理。

构造函数里调了 `loadCalibration()` 一次，您看它紧跟在阈值后面：

```cpp
    m_logic.set_threshold_deg(kDefaultThreshold);
    m_logic.set_zero(loadCalibration());
```

存零点走的是按钮的槽，您看 `onCalibrate()`：

```cpp
void MainWindow::onCalibrate() {
    m_logic.calibrate();
    saveCalibration();
    statusBar()->showMessage(QStringLiteral("已把当前姿态记为零点"), 3000);
}
```

您跟着走一遍。`calibrate()` 把平滑值抄进了零点，`saveCalibration()` 用 `zero()` 把零点取出来写进了文件，然后在状态栏里显示“已把当前姿态记为零点”，显示的时长是 3 秒。`QSettings` 对象 `s` 是局部的，函数结束的时候析构，析构的时候把改动写进文件，您不用显式调 `sync()`。

重新校准的做法就是覆盖。您再按一次按钮，`calibrate()` 用新的平滑值换掉了 `m_zero`，`saveCalibration()` 往同一个键再写了一次，文件里旧值就被换掉了。咱们这里没有历史，也没有撤销的余地，您想回到上一个零点，就只能把板子放回那个姿态再按一次了。这也是咱们按下之前要让板子稳住的原因。`calibrate()` 抄的是平滑值，板子还在动的话记下来的是还在追的中间值，咱们第 04 章说过。

## 为什么开机不用重校，什么时候该重校

零点描述的是板子和您叫它“水平”的那个面之间的关系。它是板子的属性，它跟您哪一次开机都没有关系。它存在了文件里，您每次启动时 `loadCalibration()` 读回来，所以您关机再开，读出来的数还是相对同一个零点。README 里“校准一次之后可以当真水平仪使”说的就是这个。板子的根文件系统是通过网络从开发电脑挂上来的，这个做法的名字是 NFS 挂根，rootfs 指的就是根文件系统。这个文件实际在咱们开发它的电脑上，只要咱们不换 `rootfs`，文件里的零点就一直都在。

该重校的情况，您记下最常见的一种就够：放置基准换了。您在桌子上校的零点拿到窗台上用，窗台和桌子的水平不一样，读数就不对了，您得在窗台上再按一次。您把板子从桌面上拿起来装进支架或者夹具，支架的底面成了新的基准，您也要再校。还有一种是您对“水平”的定义变了。您挂画的时候想以墙沿为准，您就把板子贴着墙沿按一下，之后显示的是相对墙沿的偏差。

您想回到没校准的状态，界面上没有给您用的按钮。`clear_calibration()` 是只在测试里用的，主窗口没有接它的入口。您有两个办法。一个是您把配置文件删掉，下次启动 `value()` 取不到键就回默认的 0.0 了。另一个是您把板子放到您认定真正水平的地方按一次校准，用新零点覆盖旧的。删文件这个办法笔者没有在板子上试过，您试的时候留意一下 Qt 会不会重新把目录建出来。

## 上手:在板子上按一次校准

下面这些步骤笔者没有在板子上跑过。校准按钮您得用触摸来按，板子上的触摸校准没做，Qt 走的是自己的 evdev 路径，按按钮这件事咱们没有验过。这些步骤按代码推下来是成立的，哪些结果已经有记录了、哪些留给您，笔者在旁边标了。

您在板子上起程序，板子放在您要当水平的面上。没按校准时的读数笔者今天记录过一次，板子放平时的俯仰是 −0.1°、横滚是 −0.3°，也就是说板子的焊装偏差本身很小，您按下去读数大概只动零点几度。

然后您按右栏的“校准置零”按钮。咱们按代码推，您应该看到两个大数字跳到 `+0.0°` 附近，状态栏上显示的是“已把当前姿态记为零点”，3 秒后回到的是“● 运行”。读数归零是 `tilt()` 减掉零点的结果，留给您验证。接着您把板子歪一下再放回去，读数应该回到 0° 附近了，过 5° 蜂鸣器就响了。

然后您在串口终端里看文件：

```bash
cat /root/.config/AELS/level-tool.conf
```

您应该看到 `calibration` 小节里 `pitch` 和 `roll` 两个值。第一次校准时数字和您按按钮之前显示的读数一样，因为零点就是那时记下的平滑值。文件的具体样子笔者没有记录，留给您看了以后对照上面说的规则。

最后您把程序关了再起一次，或者您重启板子，您把板子放回同一个面，读出来的数应该还在 0° 附近。您再 `cat` 一次文件，您会看到两个值还在。重启这一步留给您验证。

您的完成检查：您按按钮，读数就归零了。您看状态栏有没有提示，您也看文件里有没有两个值。您重开程序，您看到读数还在。这些都对上了，校准链路就通了。

## 这一章容易出错的地方

板子还在动就按了校准。现象是您看到读数归零以后慢慢往一个方向漂，或者怎么放都不是 0°。原因是 `calibrate()` 抄的是平滑值，平滑值比真实姿态慢几拍，按下去时它还在追。改法是把板子放稳，等一秒左右读数不动了再按，第 04 章提过。

Mock 模式下拖气泡到半径一半，读数却不到 7.5°。现象是您照着第 05 章的办法拖，横滚停在比 7.5° 小一点的地方，差值固定。原因是您之前按过校准，零点存进了 `QSettings`，开机就加载了，界面显示的是减过零点的偏差，而 `set_tilt()` 设的是绝对姿态。改法是按上面的办法清掉零点，第 06 章也提过这个现象。

按了校准，气泡和数字没立刻动。现象是状态栏的提示出来了，读数慢了半拍才变。原因是 `onCalibrate()` 只改零点和存文件，界面刷新在下一帧 `onSampleTick()`，间隔最多 50ms。改法是不用管，等一拍就好。您要是想让它当场刷新，在 `onCalibrate()` 末尾补一次 `set_tilt` 和 `setText` 就行，留给您自己改。

以为有“清除校准”的按钮。现象是您在右栏找不到清零点的入口。原因是 `clear_calibration()` 没有接到任何控件上，源码里只有测试调它。改法是删配置文件，或者在认定水平的面上再校一次把旧值覆盖掉。

## 小结

这一章咱们把零点讲清楚了。板子放的面和传感器焊装都有偏差，校准就是把当前平滑后的倾角记成零点，之后显示的是相对它的偏差。算法层用减法代替旋转，几度量级的偏差下误差在 0.2° 以内，够用。`LevelLogic` 里 `set_zero()` 和 `zero()` 是存取，给加载和保存用，`calibrate()` 给按钮用，`clear_calibration()` 没接界面。

存储走 `QSettings`。您看到的路径由组织名和应用名决定，`main.cpp` 在建 `MainWindow` 之前设了组织名 `AELS` 和应用名 `level-tool`，文件落在 `~/.config/AELS/level-tool.conf`，板上是 `/root/.config/AELS/level-tool.conf`。构造时 `loadCalibration()` 读回来，按按钮时 `calibrate()` 加 `saveCalibration()` 写回去，重新校准就是覆盖。零点是板子和基准面的关系，所以开机不用重校，换了放置基准才要重校。

板上的验证留给您了，按按钮归零、`cat` 文件、重开程序读数还在。下一章咱们去板端，从 NFS 挂根文件系统开始，把设备树和两个驱动配起来，给 Qt 的运行打好底。

## 参考资料

- [QSettings 文档](https://doc.qt.io/qt-6/qsettings.html)：组织名和应用名怎么决定文件位置，键里的斜杠怎么分组，析构时写文件。
- [QCoreApplication 文档](https://doc.qt.io/qt-6/qcoreapplication.html)：`setOrganizationName` 和 `setApplicationName` 的说明。
- [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md)：功能表里“校准置零”那项，还有操作表里按按钮的效果。
- [light-meter 讲按环境标定的章节](../light-meter/08_calibrate_to_your_env.md)：同样是把一次测量记下来当下次的标准，那边记的是阈值。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="07_beeper.md" variant="sub">← 07 蜂鸣器：从 GPIO 到 /dev/beep，一个字节的教训</ChapterLink>
  <ChapterLink href="09_wrap_up.md" variant="sub">09 收束：数据流全图与方法论回顾 →</ChapterLink>
</ChapterNav>
