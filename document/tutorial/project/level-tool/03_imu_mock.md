---
title: IImu 接口与 MockImu：在电脑上假装板子歪了
---

# IImu 接口与 MockImu：在电脑上假装板子歪了

::: info 本节您将学到
- `IImu` 接口长什么样，`open()` 和 `read()` 各自约定什么，`ImuSample` 里七个字段各是什么单位。
- `DeviceError` 的三种错误各对应什么情形，`to_string()` 怎么把它翻成界面能显示的文字。
- `MockImu` 怎么用上一章的正推公式造数据：`set_tilt()` 定倾角，`set_shake()` 把噪声放大十倍。
- 自动晃动是什么：两个不成整数比的正弦叠在一起，峰值约 ±9.5° 和 ±7.5°，对 5° 报警线每十来秒出圈一次，关掉后倾角停在原位。
- `make_imu()` 工厂和 `Backend` 枚举怎么按设备节点在不在选后端，`mock_smoke` 测试里那些断言各在防什么。
:::

::: tip 前置知识
- 读过本系列第 02 章，知道倾角公式和它的正推公式。
- 知道 C++ 的虚函数和 `std::expected` 是什么。虚函数在 light-meter 讲传感器接口的那一章（[ILightSensor 与拉模型](../light-meter/03_sensor_contract.md)）从零讲过，`std::expected` 在它前一章（[C++23、中文源码与 std::expected](../light-meter/02_cpp23_utf8_expected.md)）。
- 电脑上已经按第 01 章把 level-tool 编起来过，`build/` 目录还在。
:::

## IImu：接口只管两件事

light-meter 那一系列把设备的接口收进了 examples/common，六轴传感器的接口叫 `IImu`，咱们在 `examples/common/device/imu.h` 里能同时找到它和 `ImuSample`。咱们把接口本体抄出来：

```cpp
class IImu {
  public:
    virtual ~IImu() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<ImuSample, DeviceError> read() = 0;
};
```

`ImuSample` 您在第 02 章见过，里面的数值是七个 float，三轴加速度的单位是 g，三轴角速度的单位是 °/s，另一个是温度的读数。`IImu` 的接口声明是抽象类，虚析构加上两个纯虚函数的写法，类体的长度一共七行。`open()` 成功的一侧不带值，失败的一侧带一个 `DeviceError`，您可以反复调。`read()` 成功的一侧带一个 `ImuSample`，失败的一侧带一个 `DeviceError`。真正去读 `/dev/icm20608` 的 `Icm20608` 和这一章的 `MockImu` 都实现这个接口，界面里的代码只拿一个 `IImu *` 调 `open()` 和 `read()` 两个函数，而不用知道底下是谁。

您注意接口上没有 `set_tilt()` 这些注入口，它们只在 `MockImu` 上。为什么接口这么瘦、注入口为什么不放在接口上，light-meter 讲接口的那一章用光照传感器论证过同样的取舍，咱们不重复。用法记一条就够：界面拿到设备后看 `resolved` 是不是 `Backend::Mock`，是就 `static_cast` 成 `MockImu *` 再调注入口，板端后端模式下跳过这一步。`resolved` 是设备句柄里记着最后用的是哪个后端的字段，咱们下面在工厂一节细说。

`IImu` 是应用主动去 `read()` 的拉模型，采样节奏由界面层的 QTimer 决定，Mock 不知道也不关心界面多久读一次。为什么选拉模型、不选推模型，light-meter 讲接口的那一章有完整的论证。咱们这里只说它对 Mock 的一个影响：自动晃动的脚本按“每次 `read()` 推进多少秒”来走，不按墙上的钟，所以脚本的快慢和界面的采样周期绑在一起，下面讲自动晃动时您会看到这个设计落在哪一行。

## DeviceError：三种失败，三种文字

整个设备层共用的错误类型只有一份，咱们打开 `examples/common/device/device.h` 看：

```cpp
enum class DeviceError {
    NotOpen,      // 没先 open() 就 read / write
    Unavailable,  // 设备节点不存在或打不开: 板上驱动没加载, 或者电脑上根本没这设备
    Io,           // read / write 返回的字节数不对
};
```
- 您没 `open()` 就 `read()`，拿到的是 `NotOpen`。Mock 也遵守这一点，所以电脑上能试到界面的重试路径。
- `Unavailable` 是设备不在，板上驱动没加载，或者您在电脑上根本没有这个节点。第 01 章您在电脑上跑 `--real`，看到的“device unavailable”就是它经过 `to_string()` 之后的样子。
- `Io` 是设备在、也打开了，但您一次读回来的字节数和约定对不上。

`to_string()` 是同一个文件里的内联函数，咱们把三个枚举值依次翻成 `not open`、`device unavailable`、`io error` 三行英文，界面的代码再直接把结果拼进状态栏。出错的时候不抛异常，全部走 `std::expected` 的返回值，成功的一侧走值，失败的一侧走错误，界面的代码拿到结果之后自己决定重试还是提示。

## MockImu：按正推公式反着造数据

`examples/common/device/mock/mock_imu.h`，咱们把类的公开部分抄出来，私有部分咱们下面用正文说：

```cpp
class MockImu final : public IImu {
  public:
    std::expected<void, DeviceError> open() override;
    std::expected<ImuSample, DeviceError> read() override;

    // 注入口, 只在 Mock 下有意义
    void set_tilt(double pitch_deg, double roll_deg);  // 板子此刻的俯仰 / 横滚
    void set_shake(bool shake);                        // 开了就在读数上叠抖动, 试滤波和去抖

    // 自动晃动: 开了倾角由脚本给, set_tilt 不生效。界面想接管时关掉它,
    // 倾角停在脚本最后的位置, 不会跳。
    void set_demo_motion(bool on) { m_demo = on; }
    void set_demo_dt(double seconds) { m_demo_dt = seconds; }  // 两次 read() 的间隔, 默认 50ms
```

`final` 说明不再往下派生。您看私有部分的状态，咱们按名字过一遍：`m_open` 一个标志，`m_pitch`、`m_roll` 是此刻的倾角（度），`m_shake` 和 `m_demo` 两个开关，`m_demo_t` 是脚本走过的时间，`m_demo_dt` 是每次推进的秒数，默认 0.05，最后是一个 `mt19937` 随机数发生器和一个落在 [−1, 1] 的均匀分布。`open()` 只做两件事，置标志、给随机数发生器换一个种子，倾角和脚本时间都不归零，所以反复 `open()` 之后板子“歪”的角度不变。`set_tilt(pitch, roll)` 把两个度数存进 `m_pitch`、`m_roll`，`set_shake(bool)` 翻一下开关，各一行，咱们不贴了。`read()` 是正事，在 `mock_imu.cpp`：

```cpp
std::expected<ImuSample, DeviceError> MockImu::read() {
    if (!m_open) return std::unexpected{DeviceError::NotOpen};
    if (m_demo) advance_demo();

    const double p = m_pitch * kRadPerDeg;
    const double r = m_roll * kRadPerDeg;
    // 抖动幅度: 静止时加速度 ±0.02 g、角速度 ±2 deg/s, 开了 shake 各放大十倍
    const float acc_a = m_shake ? 0.2f : 0.02f;
    const float gyr_a = m_shake ? 20.0f : 2.0f;

    return ImuSample{
        .ax = float(-std::sin(p)) + noise(acc_a),
        .ay = float(std::sin(r) * std::cos(p)) + noise(acc_a),
        .az = float(std::cos(r) * std::cos(p)) + noise(acc_a),
        .gx = noise(gyr_a),
        .gy = noise(gyr_a),
        .gz = noise(gyr_a),
        .temp = 25.0f + noise(0.5f),
    };
}
```

咱们跟着 `read()` 走一遍。第一行查标志，没 `open()` 就返回 `NotOpen`。第二行，自动晃动开着就推进脚本，下一节讲。接着把倾角从度换成弧度，然后您会认出第 02 章的正推公式：`-std::sin(p)`、`std::sin(r) * std::cos(p)`、`std::cos(r) * std::cos(p)`，三个加速度各加一个 `noise()`。`noise(amp)` 就是让 `m_unit` 抽一个 [−amp, amp] 的随机数。角速度三轴不按脚本算，直接给噪声，因为水平仪不用它们。温度在 25 °C 上下抖 0.5。

噪声的幅度您算一下就知道是照着板上定的：±0.02 g 折成角度是 arctan(0.02) ≈ ±1.15°，和第 02 章板上平放时算出来的 0.6°、1.7° 是一个量级。`set_shake(true)` 把两个幅度各放大十倍，加速度 ±0.2 g 折成 ±11.5°，角速度 ±20 °/s，这是留给您试滤波和去抖用的。

## 自动晃动：两根正弦叠出来的脚本

```cpp
// 脚本: 每个轴两个不成整数比的正弦叠起来, 看着不像机械循环。
// 俯仰峰值约 ±9.5°, 横滚约 ±7.5°, 对 5° 的默认报警线来说每十来秒会出圈一两次。
void MockImu::advance_demo() {
    m_demo_t += m_demo_dt;
    const double t = m_demo_t;
    m_pitch = 7.0 * std::sin(kTwoPi * t / 9.0) + 2.5 * std::sin(kTwoPi * t / 2.9 + 0.8);
    m_roll = 5.0 * std::sin(kTwoPi * t / 13.0 + 1.9) + 2.5 * std::sin(kTwoPi * t / 3.7);
}
```

您看 `advance_demo()`：每次 `read()` 把脚本时间往前推 `m_demo_dt`，默认 0.05 秒，界面 50 ms 采一次时刚好按真实时间走。俯仰是周期 9 秒、幅度 7° 的正弦，叠一个周期 2.9 秒、幅度 2.5° 的，峰值最多 9.5°。横滚是周期 13 秒、幅度 5° 的，叠周期 3.7 秒、幅度 2.5° 的，峰值最多 7.5°。两个周期不成整数比，叠出来的曲线要很久才重复一次，看着就像有人拿着板子慢慢摇。对 5° 的默认报警线来说，俯仰的读数每十来秒出圈一两次，所以蜂鸣器就会响。

`set_demo_dt()` 就是给采样周期配的。脚本按 `read()` 的次数推进，不按墙上的真实时间来，您要是把界面改成 100 ms 采一次，但是没把 `set_demo_dt` 改成 0.1，脚本就会慢了一倍。第 06 章接主窗口的时候，咱们会看到这个值和 QTimer 的间隔是一起设的。

关掉自动晃动的操作，您看 `set_demo_motion(false)` 只翻 `m_demo`，不会清掉 `m_pitch`、`m_roll` 的值，所以下一次 `read()` 不再推进脚本，倾角停在脚本最后停的位置，不会跳回到 0 的位置。界面拖气泡时就是这么接管的：关掉自动晃动，再把 `set_tilt()` 设到手指的位置。

## 工厂和后端：make_imu 怎么决定用谁

后端的枚举和参数解析，咱们放在 `examples/common/device/backend.h` 里。枚举 `Backend` 的取值只有三个，`Auto`、`Mock`、`Real`，`backend_name()` 的结果是 `auto`、`mock`、`real` 三个字符串。

`backend_from_args()` 的实现放在 `backend.cpp` 里，您打开看就是一个十来行的循环：扫描从 `argv[1]` 的位置开始，碰到 `--mock` 的参数记 `Mock`，碰到 `--real` 的参数记 `Real`，其余的参数直接跳过。两个都出现的时候就返回 `nullopt`，`main.cpp` 的代码据此打印用法并退出。都没有的时候返回 `Auto`。它不动 `argv` 的内容，所以 Qt 自己的 `-platform offscreen` 也能照样往下传。工厂的声明在 `factory.h`：

```cpp
template <typename Interface>
struct DeviceHandle {
    std::unique_ptr<Interface> device;
    Backend resolved;
};

DeviceHandle<ILightSensor> make_light_sensor(Backend b, const LightSensorOptions &opt = {});
DeviceHandle<IImu> make_imu(Backend b, const ImuOptions &opt = {});
DeviceHandle<IBeeper> make_beeper(Backend b, const BeeperOptions &opt = {});
```

`DeviceHandle` 把设备的指针和“最后真正用的是哪个后端”装在一起了。`resolved` 是给界面画角标用的：您传的是 `Auto`，工厂替您选了一个，界面得知道选的是谁。`make_imu` 的实现在 `factory.cpp` 里：

```cpp
DeviceHandle<IImu> make_imu(Backend b, const ImuOptions &opt) {
    const Backend r = resolve(b, opt.dev.c_str());
#ifdef IMXFORGE_HAS_REAL
    if (r == Backend::Real) return {std::make_unique<Icm20608>(opt.dev), r};
#else
    (void)opt;
#endif
    return {std::make_unique<MockImu>(), Backend::Mock};
}
```

您看 `make_imu` 的第一行，`Auto` 在 `resolve()` 里解析，用的是 `::access(dev, F_OK) == 0`，节点在的话就用 `Real`，不在的话就用 `Mock`。显式传 `Real` 的时候不探测，把参数原样返回了，让 `open()` 去报 `Unavailable` 的错误，这样界面就能区分“没选到”和“选到了但打不开”了。没有板端后端的平台，也就是 Windows 上的情况，`IMXFORGE_HAS_REAL` 的宏定义不存在，一律给出 `Mock` 的结果，`resolved` 里如实写的是 `Mock`。`ImuOptions` 里唯一的字段是 `dev`，默认值是 `/dev/icm20608`，Mock 不看它的值。

第 01 章说过 `main.cpp` 在建 QApplication 之前调 `backend_from_args()`，拿到 `Backend` 之后交给 MainWindow，MainWindow 再调 `make_imu` 和 `make_beeper`。这一章您只要能看懂整条链：命令行参数变成 `Backend`，`Backend` 进工厂，出来一个 `DeviceHandle`，里面是设备指针和 `resolved`。

## 上手:跑 mock_smoke，看那些断言

`mock_smoke` 是 examples/common 的冒烟测试，不依赖 Qt。您按第 01 章把 level-tool 编好之后，在 `examples/level-tool` 下跑：

```bash
ctest --test-dir build
```

```
1/2 Test #1: level_logic_smoke ................   Passed
2/2 Test #2: mock_smoke .......................   Passed
100% tests passed, 0 tests failed out of 2
```

这里的两个测试，`level_logic_smoke` 是 level-tool 自己的算法层测试，咱们放到第 04 章讲。`mock_smoke` 是咱们这一章讲的，您直接跑它能看到检查数：

```bash
./build/common/imx_forge_devices_smoke
```

它最后一行打出 `864 checks, 0 failed`。864 是 `CHECK` 宏跑过的次数，`failed` 是其中条件为假的次数，中间没有任何 `FAIL` 行就是全过。咱们看和 `IImu` 有关的两个测试函数各在防什么。`test_mock_imu` 在 `examples/common/tests/mock_smoke.cpp`，省略了后半段设 −20° 横滚和开抖动的两组，前面是这样的：

```cpp
void test_mock_imu() {
    using imxforge::DeviceError;
    imxforge::MockImu imu;
    CHECK(imu.read().error() == DeviceError::NotOpen);
    CHECK(imu.open().has_value());

    // 平放: 重力全在 z 轴, 倾角接近 0
    imu.set_tilt(0, 0);
    auto flat = *imu.read();
    CHECK(std::fabs(flat.az - 1.0f) < 0.05f);
    CHECK(std::fabs(pitch_of(flat)) < 1.5);
    CHECK(std::fabs(roll_of(flat)) < 1.5);

    // 设 30° 俯仰、0 横滚, 算回来要接近 30°
    imu.set_tilt(30, 0);
    auto p30 = *imu.read();
    CHECK(std::fabs(pitch_of(p30) - 30.0) < 2.0);
    CHECK(std::fabs(roll_of(p30)) < 2.0);
```

您顺着断言读。开头两条查顺序，没 `open()` 就 `read()` 错误必须是 `NotOpen`，然后 `open()` 要成功。平放的一组读一次，`az` 离 1.0 不超过 0.05，噪声 ±0.02 g 留了余量，算回来的俯仰横滚都在 1.5° 以内，噪声折成角度最多 ±1.15°。设 30° 俯仰，算回来差不到 2°。省略的两组，一组设 −20° 横滚，要求算回来差不到 2°，另一组开抖动、平放读 50 次，俯仰的最大偏差要超过 1°，不然说明抖动根本没加上。

`test_mock_imu_demo_motion` 查自动晃动。您看它的做法：每 10 个样本取一次平均，噪声的幅度降到 ±0.4° 以内，脚本每步 0.05 秒，一次平均对应 0.5 秒，40 次就是 20 秒。省略了取平均的 lambda 和前面统计峰值的循环，断言部分是这样的：

```cpp
    CHECK(crossed_5);                 // 20 秒内至少出圈一次, 蜂鸣器才有的响
    CHECK(max_abs_p > 5.0 && max_abs_p < 11.0);
    CHECK(max_abs_r < 9.0);
    CHECK(max_step < 5.5);            // 每 500ms 一步, 脚本最快约 5°/s, 超了就是有跳变

    // 关掉自动晃动, 倾角停在脚本最后的位置, set_tilt 接管
    imu.set_demo_motion(false);
    const auto last = avg_tilt(imu);
    const auto stay = avg_tilt(imu);
    CHECK(std::fabs(stay.pitch_deg - last.pitch_deg) < 0.5);
    CHECK(std::fabs(stay.roll_deg - last.roll_deg) < 0.5);

    imu.set_tilt(3, -4);
    const auto manual = avg_tilt(imu);
    CHECK(std::fabs(manual.pitch_deg - 3.0) < 0.5 && std::fabs(manual.roll_deg + 4.0) < 0.5);
}
```

您对照着看。`crossed_5` 查的是 20 秒内至少出圈一次，所以蜂鸣器才会响。`max_abs_p` 的上限 11 是为了抓脚本算错、幅度爆掉，下限 5 和 `crossed_5` 是一回事。`max_abs_r` 小于 9，横滚 7.5° 的峰值加余量。`max_step` 查每 500 ms 俯仰最多变 5.5°，脚本本身走不了这么快，超了就是有跳变。关掉自动晃动之后连续取两次平均，差要小于 0.5°，这就是“停在原位不跳”在测试里的样子。最后 `set_tilt(3, -4)` 再取平均，要回到 3 和 −4 的 0.5° 以内，证明接管以后 `set_tilt()` 生效。

您的完成检查：您跑 `ctest`，两项都是 Passed。您直接跑 smoke 二进制，最后一行是 `864 checks, 0 failed`。

## 这一章容易出错的地方

您拿着 `IImu *` 想调 `set_tilt()`，编译器说没有这个成员。原因是注入口只在 `MockImu` 上，不在接口上。改法是看 `handle.resolved == Backend::Mock`，是就 `static_cast<MockImu *>(handle.device.get())` 再调。

您调 `read()` 拿到 `NotOpen`。原因是没 `open()`，Mock 和板端后端都遵守这一点。改法是拿到设备后第一步调 `open()`。

自动晃动比您预期的快或者慢。原因是 `set_demo_dt` 是每次 `read()` 推进的秒数，默认 0.05，和采样周期绑在一起。改法是界面采样周期改了，`set_demo_dt` 跟着改成一样的数。

您在 Windows 上传 `--real`，标题却挂着 `[MOCK]`。原因是 Windows 不编板端后端，`IMXFORGE_HAS_REAL` 没定义，工厂一律给 `Mock`，`resolved` 如实写 `Mock`。改法是不用改，这是设计，要用板端后端只能在 Linux 上。

## 小结

咱们回头看，`IImu` 是一个七行的抽象类，`open()` 和 `read()` 两个纯虚函数，返回 `std::expected`，错误只有 `NotOpen`、`Unavailable`、`Io` 三种，`to_string()` 把它们翻成界面能显示的文字。注入口不在接口上，界面看 `resolved` 再 `static_cast` 到 `MockImu`，这是从 light-meter 延续下来的取舍。

`MockImu` 把第 02 章的正推公式原样搬进 `read()`，`set_tilt()` 定倾角，`set_shake()` 把噪声放大十倍，自动晃动是两根不成整数比的正弦叠出来的脚本，按每次 `read()` 推进 `m_demo_dt` 秒，关掉之后倾角停在原位。工厂 `make_imu()` 用 `access()` 看设备节点在不在，`Auto` 替您选，`Real` 不探测，Windows 一律 `Mock`。您跑过 `mock_smoke`，864 项检查里和 `IImu` 有关的那些断言，现在每一条都能说出门道。

下一章咱们离开设备层，进算法层 `LevelLogic`：倾角进来以后怎么平滑、怎么校准归零、报警怎么加回差，算法层不依赖 Qt，能在电脑上单独测。

## 参考资料

- [examples/common 设备层 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/common/README.md)：接口约定、后端选择表、设备清单和冒烟测试的跑法
- [level-tool 的 README](https://github.com/Awesome-Embedded-Learning-Studio/imx-forge/blob/main/examples/level-tool/README.md)：操作表里 Mock 下的拖气泡、方向键和自动晃动复选框

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="02_tilt_from_gravity.md" variant="sub">← 02 倾角从哪来：用加速度算俯仰和横滚</ChapterLink>
  <ChapterLink href="04_level_logic.md" variant="sub">04 算法层：平滑、校准与回差，不依赖 Qt →</ChapterLink>
</ChapterNav>
