---
title: 算法层：平滑、校准与回差，不依赖 Qt
---

# 算法层：平滑、校准与回差，不依赖 Qt

::: info 本节您将学到
- `LevelLogic` 这个类为什么一个 Qt 头文件都不包含，这样做换来了什么。
- 指数平滑的系数 0.3 怎么把传感器噪声平滑掉，第一帧又为什么直接到位、不从零往上爬。
- 校准就是把当前姿态记成零点再减掉，`clear_calibration()` 和 `reset()` 各自清掉什么、留下什么。
- 回差 0.5° 怎么让蜂鸣器在阈值附近不来回叫，咱们拿测试里 4.9、5.1、4.8、4.4 四个数走一遍。
- 怎么在电脑上编出并跑过 `level_logic_smoke` 的 22 项检查。
:::

::: tip 前置知识
- 读过 [IImu 接口与 MockImu](03_imu_mock.md)，知道 `read()` 返回的 `ImuSample` 里装了什么。
- 读过 [倾角从哪来](02_tilt_from_gravity.md)，`tilt_from()` 是这一章的输入。
- 会看 C++ 的类和成员函数就行，`std::clamp` 和 `std::max` 碰到时笔者会说一句它是干什么的。
:::

## 一个不认识 Qt 的类

打开 `examples/level-tool/level_logic.h`，您翻到文件头，包含的头文件只有三行：标准库的 `<algorithm>` 和 `<cmath>`，再加设备层的 `device/imu.h`。Qt 的任何头文件都没出现，`QObject` 不在，信号槽也不在。文件开头的四行注释把这个类的职责说得很直白：

```cpp
// 水平仪的核心算法, 不依赖 Qt, 可以单独测。
//
// 一帧进来做四件事: 加速度算倾角 → 指数平滑 → 减校准零点 → 带回差判报警。
// 界面每个采样周期 push 一次, 然后读 tilt() 和 alarming()。
```

您可以把 `LevelLogic` 看成一条小流水线，入口是 `push()`，塞进去一帧加速度，出口是 `tilt()` 和 `alarming()`，一个是校正后的倾角，一个是“现在该不该响”。流水线本身不知道数据从哪来，也不知道结果要画到哪块屏幕上。

这样做换来的东西，您在 `CMakeLists.txt` 的末尾能看到：

```cmake
# 算法层冒烟测试, 不依赖 Qt: 倾角反推、平滑起步、校准归零、回差不抖
enable_testing()
add_executable(level_logic_smoke tests/level_logic_smoke.cpp)
target_include_directories(level_logic_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(level_logic_smoke PRIVATE imx_forge_devices)
add_test(NAME level_logic_smoke COMMAND level_logic_smoke)
```

您看链接列表，只有设备层的静态库 `imx_forge_devices`，没有 `Qt::Core`，也没有 `Qt::Widgets`。意思是它在没有图形环境的机器上也能编、也能跑，一眨眼就结束。以后您想换一种平滑办法，或者让回差跟着阈值缩放，改完跑一下这个测试就知道有没有把别的东西弄坏，不用把界面拉起来、不用等 Mock 晃到报警。

接口和实现的分工也跟着清楚了。`MainWindow` 每个采样周期调一次 `push()`，然后读结果去刷界面，它不关心平滑是怎么算的。`LevelLogic` 不关心屏幕长什么样，它连 Qt 是什么都不需要知道。您以后翻代码，两边只隔着一个头文件说话，哪边出了问题，另一边就不用翻。

## 一帧进来做的四件事

主体就是 `push()` 函数，咱们把它整个拿出来看：

```cpp
    // 喂一帧。第一次 push 直接以它起步, 不从 0 慢慢爬。
    void push(const imxforge::ImuSample &s) {
        const imxforge::Tilt raw = imxforge::tilt_from(s);
        if (!m_primed) {
            m_smoothed = {raw.pitch_deg, raw.roll_deg};
            m_primed = true;
        } else {
            m_smoothed.pitch = m_alpha * raw.pitch_deg + (1.0 - m_alpha) * m_smoothed.pitch;
            m_smoothed.roll = m_alpha * raw.roll_deg + (1.0 - m_alpha) * m_smoothed.roll;
        }
        update_alarm();
    }
```

第一步是 `tilt_from(s)`，第 02 章讲过的那个公式，把三轴加速度换成俯仰和横滚两个角度，单位是度。这里有一个容易看混的地方，您注意类型名：设备层有一个 `imxforge::Tilt`，字段叫 `pitch_deg` 和 `roll_deg`，`level_logic.h` 自己又定义了一个 `level::Tilt`，字段叫 `pitch` 和 `roll`。两个都是“一对角度”，只是字段名不同，`push()` 里做的就是把前者的值抄给后者。

第二步看 `m_primed` 这个标志。咱们把它理解成“有没有过数据”。第一次 `push()` 时它还是 `false`，`push()` 直接把平滑值设成当前帧的原始角度，然后标志翻成 `true`。从第二帧起走 `else` 分支，也就是真正的指数平滑。

第三步藏在 `tilt()` 里，减掉零点，咱们放到校准一节讲。第四步是 `update_alarm()`，带回差地判断要不要报警，放到回差一节。

## 平滑：系数 0.3 意味着什么

指数平滑的式子就一行：新的平滑值等于新样本乘 α，加上旧的平滑值乘 1 减 α。`LevelLogic` 里 α 默认是 0.3，意思是每一帧里新样本只占三成，前面积累的占七成。源码里对 α 的注释是“越大越跟手、越抖”，这句话两个方向都说到了，咱们分开看。

一头是平滑掉噪声。Mock 的每一帧都在三轴加速度上叠了一个 ±0.02g 以内的均匀随机数，`mock_imu.cpp` 里写着这个幅度。板子静止放平时重力全在 z 轴，x 轴和 y 轴上只剩噪声，所以 `tilt_from()` 算出来的角度就是噪声本身除以 1g，0.02 弧度换算过来大约 1.15°。您要是把平滑关掉，会看到读数在 ±1° 多的范围里乱跳。

平滑之后跳得多小，咱们按一级指数平滑的方差公式算一下。均匀噪声的标准差是幅度除以根号三，0.02g 对应的角度标准差大约 0.66°。平滑输出的标准差再乘一个 `√(α / (2 − α))`，α 取 0.3 时这个系数大约 0.42，于是标准差缩到 0.28° 左右。大部分时候读数离真值不到半度，偶尔会窜出去一点。板子上传感器的噪声分布跟 Mock 不一样，实际能衰减到多少，这一步留给您在板子上观察。

另一头是跟手。假设板子原本是平的，您一下把它歪到 10°，平滑值要多久才追得上？每一帧过后，平滑值和真值之间的差距都留下一部分，留的比例是 1 减 α，也就是 0.7。追一帧剩 70%，追八帧剩 0.7 的八次方，大约 5.7%。按 50ms 一帧算，八帧就是 0.4 秒，这时候 10° 的差距只剩下 0.57°。测试里 `test_calibrate_zeros_current_pose` 用的是 2° 的差距，八帧之后剩 0.11°，在它要求的 0.3° 以内。

α 调到 1.0 就是关掉平滑，新样本直接当输出。您在测试里能看到，看回差和看单轴报警的两段都这么设，为的是不让平滑干扰判断。α 调到 0 的话输出永远不变。`set_smoothing()` 用 `std::clamp` 把它限制在 0 到 1 之间，这个函数的意思是“小于下界按下界、大于上界按上界，中间的照原样”。

回到第一帧。没有 `m_primed` 的话，平滑值会从 0 起步，板子明明歪着 10°，第一帧只显示 3°，第二帧 5.1°，要七八帧才爬到 9° 以上。开屏的时候您会看到气泡从中心慢慢滑出去，像卡了一下。`test_first_push_does_not_ramp` 查的就是这件事，推一帧 10° 进去，输出必须就是 10°。

## 校准：把当前姿态记成零点

校准的两个函数只有两行，咱们直接看：

```cpp
    // 校准: 把当前平滑后的倾角记成零点。之后 tilt() 就是相对这个姿态的偏差。
    void calibrate() { m_zero = m_smoothed; }
    void clear_calibration() { m_zero = {0.0, 0.0}; }
```

`calibrate()` 做的事是把此刻的平滑值原封不动抄进 `m_zero`，之后 `tilt()` 返回的就是平滑值减零点。板子放在一个您认为水平的面上按一下校准，之后它相对这个面的偏差就是读数，桌面本身歪两度也显示 0°。

```cpp
    Tilt raw() const { return m_smoothed; }                  // 平滑后、减零点前
    Tilt tilt() const { return {m_smoothed.pitch - m_zero.pitch, m_smoothed.roll - m_zero.roll}; }
```

这里有两个读法，您要分清。`raw()` 是平滑之后、减零点以前的值，`tilt()` 是减过零点的。主窗口从自动晃动切到手动时用的是 `raw()`，因为 Mock 要的是板子的绝对姿态，减过零点的偏差对它没意义。

`calibrate()` 抄的是平滑值，平滑值比原始读数慢几拍，所以您按校准的时候板子要已经稳住一小会儿，不然记下来的零点是还在追的那个中间值。

零点相关的还有 `reset()`，咱们把它和 `clear_calibration()` 放在一起看：

```cpp
    // 清掉平滑状态和报警, 零点留着。换设备或重开后端之后调。
    void reset() {
        m_primed = false;
        m_alarming = false;
    }
```

三个函数各动什么，咱们列成一张表：

| 函数 | 零点 `m_zero` | 平滑状态 `m_smoothed`、`m_primed` | 报警 `m_alarming` |
|---|---|---|---|
| `calibrate()` | 记成当前平滑值 | 不动 | 不动 |
| `clear_calibration()` | 归零 | 不动 | 不动 |
| `reset()` | 不动 | 清掉，下一帧重新起步 | 清掉 |

`reset()` 的用意是换数据源。板子上驱动掉线、重新打开以后，新一帧和上一帧中间隔了不知道多久，旧的平滑值不该再往后传，所以让下一帧重新当第一帧。零点是板子的安装偏差，跟数据源没关系，留着。您翻 `mainwindow.cpp` 会发现它目前没调 `reset()`，这个函数只在测试里用，`test_reset_keeps_zero` 查的就是“reset 之后零点还在，再推一帧同样的姿态，读数还是 0”。

`test_calibrate_zeros_current_pose` 把校准的整套走了一遍，咱们跟着它看。推两帧 3.2° 和 −1.7°，`raw()` 就是 3.2 和 −1.7，校准后 `tilt()` 归零、`zero().pitch` 是 3.2°。接着它把俯仰改成 5.2°，也就是校准面以上歪 2°，第一帧输出 0.6°，方向对但没到，八帧之后到 1.9° 附近，在 2° 的 0.3° 以内。最后 `clear_calibration()`，零点回 0。

## 回差：阈值下面留 0.5° 的缓冲

报警的判断在私有函数 `update_alarm()` 里，每次 `push()` 末尾调一次，咱们看它怎么写：

```cpp
    void update_alarm() {
        const Tilt t = tilt();
        const double mag = std::max(std::abs(t.pitch), std::abs(t.roll));
        if (!m_alarming && mag > m_threshold) {
            m_alarming = true;
        } else if (m_alarming && mag < m_threshold - m_hysteresis) {
            m_alarming = false;
        }
    }
```

`mag` 取的是俯仰和横滚绝对值里大的那个，所以只要一个轴过线就报警。您注意开和关的条件不一样。没在响的时候，`mag` 超过阈值就开。正在响的时候，要 `mag` 掉到阈值减回差以下才关。阈值默认 5°，回差默认 0.5°，关线就是 4.5°。

为什么要留缓冲。您想一下板子正好歪在 5° 附近，噪声让读数在 4.9° 和 5.1° 之间来回，要是开关都用 5° 这个阈值，蜂鸣器就会滴、滴、滴地断续叫，听着像设备坏了。留了 0.5° 的缓冲，一旦响起来，读数得明确回到 4.5° 以下才停，临界点上的小抖动就翻不了状态。

`test_hysteresis` 把开关两条线走了一遍，它把 α 设成 1.0 关掉平滑，这样每一帧的输入就是输出，咱们看得清楚：

```cpp
    lg.push(frame(4.9, 0));
    CHECK(!lg.alarming());
    lg.push(frame(5.1, 0));             // 过线, 响
    CHECK(lg.alarming());
    lg.push(frame(4.8, 0));             // 掉回线下但还在回差里, 继续响
    CHECK(lg.alarming());
    lg.push(frame(4.4, 0));             // 低于 5 − 0.5, 停
    CHECK(!lg.alarming());
    lg.push(frame(4.8, 0));             // 再回 4.8 不会重新响
    CHECK(!lg.alarming());
```

咱们跟着上面四个数走。4.9° 没过 5°，不响。5.1° 过线，就响了。4.8° 已经在 5° 以下了，可它还在 4.5° 以上，所以继续响。4.4° 掉到 4.5° 以下，就停了。最后又回到 4.8°，这时候它没在响，要过 5° 才会重新开，4.8° 不够，所以不响。您注意第三步和第五步都是 4.8°，结果不一样，区别只在于它当时是不是正在响，这就是回差的全部意思。

`mag` 用 `std::max` 取单轴最大值，还有一个您要知道的边界。`test_alarm_on_either_axis` 的最后一行推的是俯仰 −4°、横滚 −4°，两个轴都没过 5°，合起来的矢量长度是 5.66°，也不响。测试里对这一步的说明是“两轴都没过, 合矢量也不管”。这意味着报警区在俯仰横滚平面上是一个正方形，下一章您会看到圆盘上的内圈画的是一个圆，四个角上会有一小块区域气泡在圈外但蜂鸣器不响。这是现在源码里的设计。

## 上手:跑 level_logic_smoke

这一章的算法不用开界面就能验。您在 `examples/level-tool` 目录下配置并编译，Qt 的路径按您电脑上的填：

```bash
cd examples/level-tool
cmake -B build -DCMAKE_PREFIX_PATH="<您的 Qt6 路径>"
cmake --build build --config Release
ctest --test-dir build
```

`ctest` 会跑两个测试，一个是这一章的 `level_logic_smoke`，另一个是 `examples/common` 自带的 `mock_smoke`。笔者今天跑出来的结果是：

```
1/2 Test #1: level_logic_smoke ................   Passed
2/2 Test #2: mock_smoke .......................   Passed
100% tests passed, 0 tests failed out of 2
```

`level_logic_smoke` 一共 22 项检查，覆盖倾角反推、第一帧直接到位、α=0.5 的平滑值、校准归零、回差序列、单轴过阈和 reset 保留零点。您也可以直接跑那个可执行文件 `./build/level_logic_smoke`，它结束时会在标准输出上打印一行，前一个数是检查总数，后一个数是失败数，全过的时候两个数是 22 和 0。

想亲眼看一次失败长什么样，您可以动一下测试。把 `test_hysteresis` 里的 `lg.set_hysteresis_deg(0.5)` 改成 0，重新编译再跑。推 4.8° 的时候回差没了，蜂鸣器状态翻成不响，`CHECK(lg.alarming())` 就会失败。程序在标准错误上打出一行 `FAIL`，带源文件名和行号，退出码变成 1。看完改回去。

您的完成检查：您看到 `ctest` 里两个测试都是 `Passed`，可执行文件直接跑时退出码是 0，上手就算过了。

## 这一章容易出错的地方

把 α 的方向记反是最常见的一种。现象是读数很抖，气泡一直在颤。原因是您把 `set_smoothing()` 的参数当成了“平滑强度”，设成了 0.8 或者 0.9。实际上 α 是新样本的权重，越大越跟手也越抖，1.0 等于关掉平滑。改法是把 α 调小，50ms 采样下 0.3 是现在源码里的默认值。

板子还在动的时候就按了校准。现象是您校准完读数不是 0°，而且慢慢往一个方向漂。原因是 `calibrate()` 抄的是平滑值，平滑值比真实姿态慢几拍，按下去的时候它还在追。改法是把板子放稳以后等一秒左右，读数不动了再按。

以为 `reset()` 会把零点清掉。现象是您调了 `reset()` 以后校准还在。原因是 `reset()` 只清平滑状态和报警，零点专门留着给换数据源用。要清零点得调 `clear_calibration()`。主窗口目前两个都没接按钮，校准按钮只调 `calibrate()`。

在 4° 多的地方斜着放板子，您看到气泡出了内圈但蜂鸣器不响。原因是报警判的是两个轴各自过没过线，取的是大的那个，合矢量的长度它不看。想改成按合矢量报警，只改 `update_alarm()` 里的 `mag` 就行，内圈本来就是圆，圆盘那边不用动。要跟着改的还有 `test_alarm_on_either_axis` 最后一行，两轴各 −4° 不响的那个断言会反过来。这是现在源码里的设计，改不改留给您按自己的用法决定。

## 小结

这一章咱们把 `level_logic.h` 过了一遍。它一个 Qt 头文件都不包含，入口是 `push()`，一帧进来做四件事：加速度算倾角、指数平滑、减零点、带回差判报警。不认识 Qt 换来的是一个不需要图形环境就能跑的测试，它跑 22 项检查，瞬间就结束。

讲平滑时您看到了 α=0.3 的两面。平滑能把噪声衰减下来，因为每一帧里新样本只占三成，±0.02g 的噪声折成角度大约 ±1.15°，平滑后大部分时候在半度以内。气泡要跟手，靠的是第一帧直接到位，不从零往上爬，之后每帧留 70% 的差距，八帧剩 5.7%。校准把当前平滑值记成零点，`clear_calibration()` 清零点，`reset()` 清平滑状态和报警，两个函数别弄混。回差 0.5° 让蜂鸣器开和关用两条线，5° 开、4.5° 关，临界点上的抖动翻不了状态。

算法层输出的只是一对角度和一个布尔值。下一章咱们给它画界面：`BubbleView`，一个用 `QPainter` 自己画圆盘、画气泡的 `QWidget`。倾角怎么变成屏幕上的位置，鼠标拖动又怎么反过来变成倾角，下一章都会讲。

## 参考资料

- [examples/common 设备层说明](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/common/README.md)：`ImuSample`、`tilt_from()` 的定义和 Mock 的噪声幅度都在设备层。
- [ICM-20608 的 SPI 驱动教程](../../driver/09_spi_icm20608_driver/)：板上那端的数据从哪儿来。
- [指数平滑（Exponential smoothing）](https://en.wikipedia.org/wiki/Exponential_smoothing)：一级指数平滑的方差公式，英文维基百科。
- [施密特触发器（Schmitt trigger）](https://en.wikipedia.org/wiki/Schmitt_trigger)：回差在电子学里的同一个思路，开和关用两个不同的阈值。
- [light-meter 讲抽象基类与接口约定的一章](../light-meter/03_sensor_contract.md)：`DeviceError` 和抽象接口的来龙去脉。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="03_imu_mock.md" variant="sub">← 03 IImu 接口与 MockImu：在电脑上假装板子歪了</ChapterLink>
  <ChapterLink href="05_bubble_view.md" variant="sub">05 气泡圆盘：用 QPainter 自绘 →</ChapterLink>
</ChapterNav>
