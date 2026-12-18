---
title: 气泡圆盘：用 QPainter 自绘
---

# 气泡圆盘：用 QPainter 自绘

::: info 本节您将学到
- `BubbleView` 这个 `QWidget` 子类只负责画和发信号，它不知道 Mock 和板端后端的存在。
- `paintEvent` 里从底盘到高光一共画了哪几层，报警时哪两样东西变红。
- `bubble_center()` 怎么把倾角映射成屏幕坐标，为什么横滚为正气泡往右、俯仰为正气泡往上，出圈以后怎么贴边。
- 鼠标拖动怎么反过来从坐标算出倾角，`set_draggable()` 决定了什么。
- 为什么每个 setter 调的是 `update()`，没有立刻重画，这在 50ms 一帧的刷新里省了什么。
:::

::: tip 前置知识
- 读过 [算法层](04_level_logic.md)，知道主窗口每个采样周期会算出一对校正后的倾角。
- 知道 `QWidget` 是 Qt 里所有能显示的控件的基类，`paintEvent` 是它留给子类画自己的那个虚函数。没写过自绘控件也不要紧，这一章从 `QPainter` 的基本用法讲起。
- [light-meter 讲自绘折线图的一章](../light-meter/06_self_painted_chart.md) 用的是同一套办法，您可以对照着看。
:::

## 只管画和发信号的控件

`ui/bubble_view.h` 一共四十来行，咱们从类的声明看起：

```cpp
class BubbleView : public QWidget {
    Q_OBJECT

  public:
    explicit BubbleView(QWidget *parent = nullptr);

    void set_full_scale_deg(double deg);      // 外圈对应多少度
    void set_threshold_deg(double deg);       // 内圈对应多少度
    void set_tilt(double pitch_deg, double roll_deg);
    void set_alarming(bool on);
    void set_draggable(bool on);              // Mock 下 true

  signals:
    void tiltDragged(double pitch_deg, double roll_deg);

  protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
```

您从接口就能看出它认识什么。五个 setter 进来的全是数字和开关：外圈对应多少度，内圈对应多少度，当前的俯仰和横滚，是不是在报警，能不能拖。一个信号出去，带着一对倾角。它不知道 `IImu`，不知道 `MockImu`，不知道 `DeviceError`，数据从哪个后端来、有没有校准过，全是主窗口的事。主窗口把算好的倾角喂给它，它画。用户拖了，它把拖出来的倾角发出去，主窗口再去处理。

成员变量只有六个，您翻到头文件末尾能看到：满量程默认 15°，阈值默认 5°，俯仰和横滚默认 0，报警和可拖两个布尔默认 `false`。构造函数做三件事：`setMinimumSize(320, 320)` 保证圆盘在小窗口里也画得开，`setMouseTracking(true)` 让控件在不按按键移动鼠标时也收到移动事件，`setCursor(Qt::ArrowCursor)` 把光标设成普通箭头。等下讲拖动的时候您会看到处理函数里仍然查了左键，所以 `setMouseTracking` 不改变行为，能不能拖由 `set_draggable()` 决定。

## paintEvent：从底盘到高光的六层

自绘控件要做的就是重写 `paintEvent`，Qt 觉得这个控件该重画的时候会调它，您在里面用 `QPainter` 画。咱们把 `paintEvent` 整个拿出来，一段一段看：

```cpp
void BubbleView::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double r = disc_radius();
    const QPointF c = rect().center();
    const QColor alarming("#e74c3c");
    const QColor calm("#a6e3a1");

    // 底盘 + 外圈 (满量程)
    p.setPen(QPen(QColor("#313244"), 1));
    p.setBrush(QColor("#181825"));
    p.drawEllipse(c, r, r);

    // 十字线
    p.setPen(QPen(QColor("#45475a"), 1));
    p.setBrush(Qt::NoBrush);
    p.drawLine(QPointF(c.x() - r, c.y()), QPointF(c.x() + r, c.y()));
    p.drawLine(QPointF(c.x(), c.y() - r), QPointF(c.x(), c.y() + r));

    // 内圈 = 报警线
    const double thr_r = r * (m_threshold / m_full_scale);
    p.setPen(QPen(m_alarming ? alarming : calm, 2));
    p.drawEllipse(c, thr_r, thr_r);

    // 中心点
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#7f8c8d"));
    p.drawEllipse(c, 3.0, 3.0);

    // 气泡: 平时暖黄, 报警变红, 左上一个高光
    const QPointF bp = bubble_center();
    const double br = bubble_radius();
    const QColor fill = m_alarming ? alarming : QColor("#f9e2af");
    p.setBrush(fill);
    p.setPen(QPen(fill.darker(140), 1));
    p.drawEllipse(bp, br, br);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 110));
    p.drawEllipse(bp + QPointF(-br * 0.32, -br * 0.32), br * 0.3, br * 0.3);
}
```

`QPainter p(this)` 在这个控件上开一支画笔，离开作用域时自动结束绘制。`Antialiasing` 是抗锯齿，圆的边缘不出现阶梯。您看接下来几个常量：`r` 是圆盘半径，`c` 是控件中心，两个颜色一个是报警红 `#e74c3c`，一个是平静绿 `#a6e3a1`。

底盘是一个深色填充的圆，边线一圈，这就是外圈，对应满量程 15°。您看 `setPen` 设的是边线，`setBrush` 设的是填充，`drawEllipse(c, r, r)` 以 `c` 为圆心、横纵半径都是 `r` 画一个圆。十字线横竖各一条，从圆的一端穿到另一端，颜色比底盘边线略亮。画线以前把 `brush` 设成 `Qt::NoBrush`，不然上一段设的填充色会跟着用。

内圈的半径按阈值占满量程的比例算，阈值 5°、满量程 15° 时内圈半径是外圈的三分之一。边线 2 像素，平时绿，报警时红。中心点是一个半径 3 像素的灰点，标出完全水平的位置。您在下面的板子照片里看到的报警线就是内圈。

气泡的位置由 `bubble_center()` 算，半径 `bubble_radius()` 是圆盘半径的 9%，最小 12 像素。平时暖黄 `#f9e2af`，报警时用和内圈一样的红，边线是填充色加深 40%。最后一层是高光，一个半径为气泡 30% 的白色半透明小圆，画在气泡中心左上各偏移 32% 的地方，`QColor` 的第四个参数 110 是不透明度，满值 255。您把高光对应的两行代码注释掉再跑，气泡就成了一个扁平的黄圆，少了一点鼓起来的感觉。

您数一下，报警时变红的只有两样，内圈的边线和气泡的填充。底盘、十字线、中心点、高光都不动。

这是板子上跑 `--real` 的照片，您看到俯仰 +2.4°、横滚 −0.2°，气泡往上挪了一点，内圈是绿的：

![您看到的 7 寸屏上 level-tool 以 --real 模式运行，俯仰 +2.4° 时气泡往上浮](board.jpg)

## bubble_center：倾角到坐标

气泡往哪挪由这个函数决定，咱们看：

```cpp
// 气泡往高处跑, 和真水平仪一致: 俯仰正 = 上沿翘 = 气泡往上 (y 减小),
// 横滚正 = 右边翘 = 气泡往右 (x 加大)。出圈就贴在圈边上。
QPointF BubbleView::bubble_center() const {
    const double r = disc_radius();
    const QPointF c = rect().center();
    double dx = (m_roll / m_full_scale) * r;
    double dy = -(m_pitch / m_full_scale) * r;
    const double d = std::hypot(dx, dy);
    const double max_d = r - bubble_radius();
    if (d > max_d && d > 0) {
        dx *= max_d / d;
        dy *= max_d / d;
    }
    return c + QPointF(dx, dy);
}
```

咱们分三步看。横滚除以满量程再乘半径，得到水平偏移 `dx`，横滚 15° 时 `dx` 正好等于 `r`，再经下面第三步贴边，气泡外缘贴到外圈。俯仰同样算，但前面多了一个负号，因为 Qt 的 y 轴朝下，屏幕上的“往上”是 y 减小。

方向为什么这么定，您对照设备层 `imu.h` 里的注释看：横滚为正是板子右边翘起。真正的水平仪里气泡往高处跑，右边高气泡就往右，所以 `dx` 用正号。俯仰为正是板子上沿翘起，气泡往上，`dy` 取负。上面板子照片里俯仰 +2.4°、气泡在中心上方，跟这个映射对得上。

第三步是贴边。`std::hypot(dx, dy)` 是偏移量的直线距离，`max_d` 是气泡中心离中心最多能到多远，也就是圆盘半径减气泡半径，保证整个气泡还在圈内。距离超过 `max_d` 就把 `dx`、`dy` 按比例缩小，方向不变，气泡外缘贴到外圈上。您把板子歪到 20°，读数会是 20°，气泡停在 15° 那个位置。

这个映射是线性的，也没有零点的概念。零点在算法层减过了，到这里的已经是偏差。您以后放到板子上要是发现气泡方向反了，[level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md) 里说得很清楚，在这个函数里翻符号，别改 `tilt_from()`。原因是轴向跟板子的安装方向有关，传感器那边的公式只管物理，装反了在显示层翻最省事。

## 鼠标拖动：从坐标反算倾角

Mock 模式下圆盘能拖，拖到的位置反过来变成倾角发给主窗口。咱们把三个函数放在一起看：

```cpp
void BubbleView::mousePressEvent(QMouseEvent *event) {
    if (m_draggable && event->button() == Qt::LeftButton) {
        emit_drag_at(event->position());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void BubbleView::mouseMoveEvent(QMouseEvent *event) {
    if (m_draggable && event->buttons() & Qt::LeftButton) {
        emit_drag_at(event->position());
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

// 鼠标位置反算倾角, 和 bubble_center 的正方向对齐
void BubbleView::emit_drag_at(const QPointF &pos) {
    const double r = disc_radius();
    if (r <= 0) return;
    const QPointF d = pos - rect().center();
    const double roll = std::clamp(d.x() / r, -1.0, 1.0) * m_full_scale;
    const double pitch = std::clamp(-d.y() / r, -1.0, 1.0) * m_full_scale;
    emit tiltDragged(pitch, roll);
}
```

按下左键的时候算一次，按着左键移动时每来一个移动事件再算一次。您看两处都查了 `m_draggable`，板端后端模式下这个标志是 `false`，事件原样交给 `QWidget` 处理。`event->accept()` 告诉 Qt 这个事件到这里为止，不再往父控件传。

`emit_drag_at()` 就是 `bubble_center()` 倒过来算。鼠标位置减中心得到 `d`，横坐标除以半径、限制在 −1 到 1 之间、乘满量程，就是横滚。纵坐标一样算，只是符号反过来，跟 `bubble_center()` 里那个负号对应。`std::clamp` 在这儿的作用是把出圈的位置截到圈边上，您把鼠标拖到圆盘外面，倾角最多也就是 15°。

算出来的一对倾角通过 `emit tiltDragged(pitch, roll)` 发出去，主窗口的 `onBubbleDragged` 槽收到它，咱们下一章讲那边怎么处理。

能不能拖由 `set_draggable()` 决定，它只做两件事：把 `m_draggable` 记下来，再把光标换成 `on ? Qt::SizeAllCursor : Qt::ArrowCursor`，能拖时是四向箭头，您看到它就知道圆盘可以抓。主窗口在 `buildUi()` 里调的是 `set_draggable(m_imuMock != nullptr)`，只有 Mock 后端才给拖。

## update()：排队重画，不抢着画

`set_tilt()`、`set_alarming()`、`set_threshold_deg()`、`set_full_scale_deg()` 四个 setter 末尾都调了 `update()`，您翻头文件能看到，`set_draggable()` 没调。

`update()` 是 `QWidget` 的方法，意思是“这个控件需要重画”。它只是往事件循环里排一个重画请求，然后立刻返回，真正的 `paintEvent` 要等控制权回到事件循环时才跑。您在同一个控件上连着调几次 `update()`，Qt 会合并成一次 `paintEvent`。跟它相对的是 `repaint()`，那个是立刻调 `paintEvent`，当场画。

主窗口每 50ms 调一次 `set_tilt()`，`set_alarming()` 也是每拍都调，阈值滑杆动的时候调 `set_threshold_deg()`。您想想一个采样周期里报警刚翻过来的时候，`set_tilt()` 和 `set_alarming()` 挤在一起，用 `update()` 的话圆盘只画一次。圆盘是 `QPainter` 逐笔画出来的，抗锯齿的圆要算的像素不少，板子上没有 GPU，少画一次就省一次。

另一个好处是顺序。`update()` 不在 setter 里直接画，setter 就只管改数据，画的时候数据一定是最新的。您要是把 `update()` 换成 `repaint()`，`set_tilt()` 会当场画一次，用的还是旧的报警颜色，`set_alarming()` 再画一次才对。同一个周期里画两遍，第一遍还是错的。

## 上手:在电脑上拖气泡

您在 `examples/level-tool` 下编好以后，用 `--mock` 启动：

```bash
./build/level-tool --mock
```

您会看到一开屏气泡就在游，右栏的数字每秒都在变，每十来秒出圈一次，内圈和气泡变红，蜂鸣器文字写着“蜂鸣器 (Mock) 响”。这是 Mock 的自动晃动，下一章讲主窗口怎么开它。

然后您用鼠标在圆盘上按住左键往右拖，拖到圆心到右边缘的一半左右松开。自动晃动停下，横滚的读数会定在 +7.5° 附近，±0.1 到 0.3° 的小抖动是 Mock 的噪声。笔者今天用一个离屏的小脚本做了同样的事，它起 `MainWindow(Backend::Mock)`、每秒把界面文字抠出来，拖动以后几秒的记录是：

```
>>> dragged bubble to right half
t=6s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.6°
t=7s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.5°
t=8s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.2°  +7.8°
t=9s  蜂鸣器 (Mock) 响  ● 报警 [MOCK]   -0.4°  +7.0°
after drag, held (|Δ|<1°): YES  (pitch -0.2→-0.4, roll 7.5→7.0)
```

为什么是 7.5°，您拿 `emit_drag_at()` 的式子算一遍就明白。拖到半径一半，`d.x() / r` 就是 0.5，乘满量程 15° 得 7.5°。横滚 7.5° 超过了 5° 的阈值，所以状态栏是“● 报警”，蜂鸣器文字写着响。俯仰在 −0.2° 到 −0.4° 之间，还在平滑后的噪声范围里。

您拖完再试试方向键，上键让俯仰加 0.5°，气泡往上挪一小步。这一步和拖动一样走的是 Mock 的注入口，圆盘本身不知道按键的事。

您的完成检查：您看到横滚定在 7.5° 左右不再大变，标题栏和状态栏带 `[MOCK]`，气泡停在内圈外、外圈内。板子上的触摸拖动这一步留给您在板子上验证，现在的触摸走的是 Qt 自己的 evdev 路径，没校准过。

## 这一章容易出错的地方

拖动没反应，光标还是箭头。现象是 Mock 模式下您怎么按都没变化。原因是 `set_draggable()` 没被调成 `true`，或者您是在 `--real` 模式下试的。改法是确认启动参数带了 `--mock`，主窗口里 `set_draggable(m_imuMock != nullptr)` 依赖的就是 Mock 指针非空。

板子上气泡方向反了，右边翘气泡往左。原因是传感器的轴向跟板子的安装方向对不上，这是硬件装配决定的。改法是在 `bubble_center()` 里把 `dx` 或 `dy` 的符号翻过来，`emit_drag_at()` 里对应的那个也要一起翻，不然拖动和显示会对不上。您不要动 `tilt_from()`，那个公式是物理，别的项目也在用。

气泡出了内圈但蜂鸣器不响，在斜着 4° 多的地方。原因是上一章讲过的，报警判的是两个轴各自过没过线，是一个正方形区域，内圈画的是圆。这是现在的设计，您想改成一致，要么 `update_alarm()` 改成按 `std::hypot` 算合矢量，要么内圈画成圆角方形。

改了 setter 里的数据屏幕没刷新。现象是数值对了但圆盘不动。原因是您新加的 setter 忘了调 `update()`。改法是每个会改画面的 setter 末尾加一行 `update()`，`set_draggable()` 不改画面所以不用。

## 小结

这一章咱们把 `BubbleView` 从头到尾看了一遍。它是一个只认数字的 `QWidget` 子类，五个 setter 把数字和开关送进来，一个信号把拖出来的倾角送出去，它不知道 Mock 和板端后端的存在。`paintEvent` 用 `QPainter` 从底盘的圆和外圈画起，再画十字线和内圈，然后是中心点，最后画气泡和高光。报警时，内圈的边线和气泡的填充一起变红。

`bubble_center()` 把倾角映射成坐标，横滚为正的时候气泡往右挪，俯仰为正的时候往上挪，和真正的水平仪一致，出圈以后气泡外缘贴到外圈。`emit_drag_at()` 把方向倒过来，从鼠标位置反算出一对倾角发出去，`set_draggable()` 决定这个控件接不接鼠标、显示哪种光标。您以后写自己的自绘控件，setter 末尾也照这个样子调 `update()`，同一周期里多次调用会合并成一次 `paintEvent`。

圆盘画好了，倾角从哪来、拖动以后谁来处理，都是主窗口的事。下一章咱们把 `MainWindow` 接起来：构造函数怎么拿设备、怎么认出 Mock，`onSampleTick()` 每 50ms 干什么，蜂鸣器写不进去的时候怎么把原因亮出来，还有从自动晃动切到手动时怎么让倾角不跳。

## 参考资料

- [QPainter 文档](https://doc.qt.io/qt-6/qpainter.html)：`drawEllipse`、`setPen`、`setBrush` 和抗锯齿的说明，Qt 6 官方文档。
- [Qt 坐标系统](https://doc.qt.io/qt-6/coordsys.html)：原点在左上角、y 轴朝下，`bubble_center()` 里那个负号的来历。
- [QWidget 文档](https://doc.qt.io/qt-6/qwidget.html)：`update()`、`repaint()`、`setMouseTracking` 和 `paintEvent` 的条目。
- [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md)：功能表，还有气泡方向反了在哪翻符号的说明。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="04_level_logic.md" variant="sub">← 04 算法层：平滑、校准与回差，不依赖 Qt</ChapterLink>
  <ChapterLink href="06_mainwindow.md" variant="sub">06 主窗口：接线、状态栏与 Mock 接管 →</ChapterLink>
</ChapterNav>
