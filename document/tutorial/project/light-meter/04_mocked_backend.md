---
title: MockLightSensor 与它的数据物理
---

# MockLightSensor:把物理世界假装出来

::: info 本节你将学到
- 一个 Mock 怎么"假装"出可信的传感器数据:正弦 lux 模拟昼夜起伏,二值 ps 模拟手靠近
- C++ 的 `<random>`:为什么用 `std::mt19937` 而不是 C 的 `rand()`,随机引擎怎么复用
- 一个 C++ 专题:旧版 Mock 用过 `unique_ptr` 配自定义 deleter 管理不完整类型,也就是轻量版 pImpl。它是什么、当时为什么要它、搬进共用层后为什么去掉了
- 逐行读懂 `mock_light_sensor.h` 和 `mock_light_sensor.cpp`
:::

::: tip 前置知识
- 第 03 章的 `ILightSensor` 抽象契约,这一章实现的就是它的第一个派生类
- 知道 `std::unique_ptr` 是个独占所有权的智能指针就行,自定义 deleter 咱们从零讲
:::

## 这一章我们造一个假传感器

第 03 章咱们把 `ILightSensor` 那份契约定下来了,但它还是个抽象类,没法直接 new 出来用。这一章要做的就是它的第一个派生类 `MockLightSensor`,一个在桌面上"假装有硬件"的后端。它不碰 `/dev/ap3216c`,也不依赖任何外设,Windows 和 Linux 都能跑,数据全是它自己算出来的。它住在 `examples/common/device/mock/`,和第 03 章那两个头文件一样,是共用设备层的一部分。

这里有个诱惑很容易把人带歪。既然是假的,为什么不直接返回个固定值,比如永远 `lux=300, ps=0`?能,但那样 UI 调起来没意思,折线是一条直线,告警和唤醒这些状态永远触发不了,您等于没法在桌面验证逻辑。一个好的 Mock 得"像"真硬件,数据得有合理的起伏,这样 UI 才能真的跑起来、状态机才能真的流转。所以 `MockLightSensor` 花了点心思,让 lux 按正弦曲线模拟一天的昼夜起伏,让 ps 在"手靠近"和"手离开"两个状态下分别给出合理的量级。咱们先看它的数据物理,再看支撑这套数据的 C++ 技巧。

## 先看数据物理:lux 怎么假装,ps 怎么假装

照度 lux 这一侧,真实世界里桌面照度一天是会起伏的,白天亮、晚上暗。`MockLightSensor` 拿一条正弦曲线来模拟这个起伏,公式是 `400 + 350*sin(phase)`,中心在 400 lux、振幅 350,于是 lux 就在 50 到 750 之间来回摆。再叠一个 -30 到 +30 的随机抖动,模拟环境光的随机波动。最后用 `std::clamp` 把结果钳在 50 到 800 的区间里,防止抖动把它推出您 UI 的 Y 轴范围。`phase` 这个相位由 UI 那边的采样定时器每个 tick 推进一小步(`set_phase`),lux 就跟着正弦曲线慢慢起伏,周期大概是 25 秒,这是个适合调试的节奏,不用真等一天。

接近度 ps 这一侧,真实硬件里手越靠近传感器 ps 越大。但您桌面调试时没人伸手,light-meter 的办法是让 `MockLightSensor` 暴露一个 `set_near` 注入口,UI 上按住空格就调 `set_near(true)` 表示"手靠近",松开调 `set_near(false)`。"手靠近"时 ps 给 800 到 840 这个量级,"手离开"时给 0 到 40。为什么挑这两个量级?因为 UI 里有个阈值 `kPsWakeThreshold=500`,`ps > 500` 就认为有接近,所以"靠近"得明显高于 500,"离开"得明显低于 500,这两个状态才能可靠区分开。

这套数据物理从 light-meter 旧版一路搬过来,一个数都没改。旧版的注入口叫 `set_held`,这次改名 `set_near`,因为 near 和 UI 里 `ps > 500` 那个判断用的是同一个词,读起来更顺。公式、量级、钳位区间,您拿旧代码对照,全是原样。

这套数据物理看起来平平无奇,但它是一个"能用的 Mock"能不能成立的关键:数据得落在合理的物理量级上,UI 状态机的所有分支都得能被它打到。Mock 要像真硬件,这是个咱们该养成习惯的判断。

## C++ 基础:`<random>` 比 `rand()` 强在哪

抖动那一项需要一个随机数。C 程序员的本能是 `rand() % 61 - 30`,但 C++ 有更好的工具,咱们共用设备层用的是 `<random>` 这套。先把这套讲清楚,因为它和 C 的 `rand()` 不在一个档次。

C 的 `rand()` 有几个老问题。它的随机性差,在很多平台上低位明显有规律,`rand() % N` 这种取模写法还会放大这个毛病,分布不均匀。它的状态是全局的,多线程下您得自己加锁。它的种子是 `srand(time(nullptr))`,分辨率到秒,同一秒启动的两个程序拿到一样的序列,debug 起来想骂人。

C++11 的 `<random>` 把这件事重做了,拆成两个独立的概念。一个是**随机引擎**,负责生成原始的随机比特,`std::mt19937` 是最常用的一个,基于梅森旋转算法,周期长、分布好。另一个是**分布**,负责把引擎的原始比特映射成您要的分布,`std::uniform_int_distribution<int>(min, max)` 给您指定区间里的均匀整数。两者组合用,先拿一个引擎、拿一个分布,然后 `dist(engine)` 就出一个您想要的随机数。

`MockLightSensor` 把这套用得很直接,咱们看它的私有成员和一个辅助函数,一个引擎当成员,一个函数把分布现建现用:

```cpp
class MockLightSensor final : public ILightSensor {
  public:
    // ...
  private:
    int rand_range(int lo, int hi);

    bool m_open = false;
    double m_phase = 0.0;
    bool m_near = false;
    std::mt19937 m_rng{std::random_device{}()};
};
```

```cpp
int MockLightSensor::rand_range(int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(m_rng);
}
```

这里有几点值得您停一下。`std::random_device{}()` 是用系统的真随机源(比如 Linux 的 `/dev/urandom`)给 `mt19937` 提供种子,比 `time(nullptr)` 靠谱得多。`m_rng` 作为成员一直留着,每次 `rand_range` 复用同一个引擎,这很重要,因为引擎的初始化不便宜,而且一个引擎跑起来后状态才是"热"的,您每次要随机数都新建一个引擎既慢又没意义。`uniform_int_distribution` 倒是每次调用现建,它是个轻量的无状态映射,这没问题。引擎留着复用、分布现建现用,记住这个分工,这就是 `<random>` 的标准用法。

旧版 light-meter 把这两行包进了一个叫 `Random` 的小类,再让两个数据源各自持有一个 `unique_ptr<Random>`。搬到共用层后咱们把壳去掉了,引擎直接当成员,因为 Mock 一共就四个成员变量,再套一层 `Random` 类没有藏住任何东西。

## C++ 专题:旧版 Mock 用过的 unique_ptr 配自定义 deleter

接下来这一段讲的东西,您在现在的 `mock_light_sensor.h` 里找不到,得先说清楚。light-meter 旧版的 Mock 叫 `MockedSensor`,它用了两个前向声明的结构体 `LuxSource` 和 `PsSource` 分别管 lux 和 ps 两路数据,完整定义藏在 `.cpp` 里,然后用带自定义 deleter 的 `unique_ptr` 持有它们。那套写法是轻量版 pImpl,是个值得单独认识的 C++ 模式,所以咱们留着讲。但搬进 `examples/common` 的时候它被去掉了,新代码就是上面那四个普通成员。这一节讲它是什么、当时为什么要它、共用层为什么不要它,以后您写库、写需要隐藏实现的类,这招照样能用。旧代码在 git 历史里,`git show HEAD~1:examples/light-meter/sensor/mocked/mockedsensor.h` 之类能看到。

先说一个直接的问题。假设您不懂这套,想当然地在头文件里写:

```cpp
// 旧版 mockedsensor.h(错误示范)
class MockedSensor : public Sensor {
    std::unique_ptr<LuxSource> lux_source;   // LuxSource 在头文件里只前向声明,不完整
    // ...
};
```

这段在很多编译器上会编译失败,或者至少在您析构 `MockedSensor` 的地方失败。原因是 `std::unique_ptr<LuxSource>` 的默认 deleter 在销毁对象时要 `delete` 那个指针,而 `delete` 一个指向不完整类型的指针是未定义行为,编译器需要在 `delete` 的位置看到 `LuxSource` 的完整定义。问题是 `MockedSensor` 的析构函数(编译器默认生成的)就在头文件里,而头文件里 `LuxSource` 只有前向声明、不完整,于是析构函数没法正确生成 `delete`。

"头文件里不想暴露类的完整定义"这个需求其实很常见。您想把实现细节藏在 `.cpp` 里,头文件只暴露一个最小的接口,这样拿到头文件的人不用看见 `LuxSource` 内部长什么样,编译依赖也小(改 `LuxSource` 的成员不用重编所有 include 了这个头文件的地方)。这个套路有个名字,pImpl,pointer to implementation,指针指向实现。

要让 `unique_ptr` 持有一个不完整类型,有两条路。第一条,在头文件里声明析构函数,在 `.cpp` 里定义它,这样析构的位置(`.cpp` 里)`LuxSource` 已经完整了,默认 deleter 就能正常工作。第二条是旧版 light-meter 用的,给 `unique_ptr` 配一个自定义 deleter,这个 deleter 的实现也放在 `.cpp` 里,同样把 `delete` 推迟到类型完整的地方。两条路都成立,咱们跟着旧版选的第二条讲。

它的写法是这样,头文件:

```cpp
// 旧版 mockedsensor.h
struct LuxSource;                          // 只前向声明,不完整

struct LuxSourceDeleter {
    void operator()(LuxSource* p) const;   // 只声明,实现放 .cpp
};

class MockedSensor : public Sensor {
    std::unique_ptr<LuxSource, LuxSourceDeleter> lux_source;   // 带自定义 deleter
    // ...
};
```

`.cpp` 里:

```cpp
// 旧版 mockedsensor.cpp
struct LuxSource {
    // 完整定义,只在 .cpp 里可见
    double phase {0.0};
    std::unique_ptr<Random> random_source;
    double fetch_lux() const { /* ... */ }
};

void LuxSourceDeleter::operator()(LuxSource* p) const {
    delete p;                               // 这里 LuxSource 已完整,delete 安全
}
```

关键在 `LuxSourceDeleter::operator()`,它是在 `.cpp` 里定义的,而 `.cpp` 里 `LuxSource` 的完整定义就在上面,所以这里的 `delete p` 是安全的。您看 `unique_ptr<LuxSource, LuxSourceDeleter>` 在析构时调用的就是这个 deleter,而不是默认的 `delete`,于是"销毁时类型要完整"这个要求被推迟到了 `.cpp` 里满足,头文件那侧只靠前向声明就能过编译。

这套写法的好处,您在头文件里 grep 不到 `LuxSource` 的任何成员细节,它对一个 include 它的文件来说就是一个不透明的名字,改 `LuxSource` 的实现只重编 `mockedsensor.cpp`,不动其他地方。这就是轻量版 pImpl。

那共用层为什么把它去掉了?您看新代码就知道:`LuxSource` 里就一个 `double phase`、一个 `std::mt19937`,`PsSource` 里就一个 `bool`。为了藏这两个成员,旧版付出了两个前向声明、两个 deleter 结构体、两个 deleter 的 `.cpp` 定义,三十行的头文件有十行在伺候 pImpl。而 `MockLightSensor` 根本不是要发给别人的库,它是 `examples/common` 里一个三十行的测试后端,没有任何实现细节值得对外藏。pImpl 的价值在"实现复杂、要藏、要稳 ABI"的场景,拿它套一个 Mock 是为了模式而模式。所以搬进共用层时咱们把壳去掉了,数据源变成四个普通成员,头文件一眼看完。

这里有个判断给您带走:pImpl 是工具,不是品味的证明。类的实现真的复杂到需要藏,或者您在写一个 ABI 要稳定的库,用它。一个 Mock、一个内部辅助类,直接写成员更诚实。

## 逐行读 mock_light_sensor.h 和 mock_light_sensor.cpp

专题讲完,咱们回到现在的代码。`examples/common/device/mock/mock_light_sensor.h` 全文如下:

```cpp
#pragma once

#include <random>

#include "device/light_sensor.h"

namespace imxforge {

class MockLightSensor final : public ILightSensor {
  public:
    std::expected<void, DeviceError> open() override;
    std::expected<LightSample, DeviceError> read() override;

    // 注入口, 只在 Mock 下有意义
    void set_phase(double phase);  // 昼夜相位。lux = 400 + 350·sin(phase) ± 30, 夹到 [50, 800]
    void set_near(bool near);      // 手靠近: ps 800~840。手离开: ps 0~40

  private:
    int rand_range(int lo, int hi);

    bool m_open = false;
    double m_phase = 0.0;
    bool m_near = false;
    std::mt19937 m_rng{std::random_device{}()};
};

} // namespace imxforge
```

它 `public ILightSensor` 继承第 03 章那份契约,标了 `final`,意思是这个 Mock 不打算再被继承。override 了两个纯虚函数 `open`/`read`,这是契约要求的。然后是两个注入口 `set_phase` 和 `set_near`,它们没有 override 任何基类方法,接口里没这两个,是 Mock 自己加的,第 03 章讲过为什么。四个私有成员,`m_open` 记有没有 open 过,`m_phase` 和 `m_near` 存注入的相位和靠近状态,`m_rng` 是随机引擎。您看头文件里没有任何前向声明、没有任何 deleter,和旧版对比一下,就能看出上一节说的"壳去掉了"是什么意思。

`.cpp` 在 `mock_light_sensor.cpp`,先看 `open` 和 `read`:

```cpp
std::expected<void, DeviceError> MockLightSensor::open() {
    m_open = true;
    m_rng.seed(std::random_device{}());
    return {};
}

std::expected<LightSample, DeviceError> MockLightSensor::read() {
    if (!m_open) return std::unexpected{DeviceError::NotOpen};

    // 契约: lux ∈ [50, 800]。正弦波 + 抖动, clamp 到契约区间。
    const double lux = std::clamp(400.0 + 350.0 * std::sin(m_phase) + rand_range(-30, 30),
                                  50.0, 800.0);
    // 契约: ps 0~1023, >500 视为"有接近"。
    const int ps = m_near ? 800 + rand_range(0, 40) : rand_range(0, 40);
    return LightSample{.lux = lux, .ps = ps};
}
```

`open` 干的事很简单,把 `m_open` 置真,重新给引擎播种。第 03 章说 `open()` 可以反复调,咱们 Mock 这边的"重开"就是重置这两样。`read` 第一行先查 `m_open`,没 open 过就返回 `NotOpen`,这是第 02 章讲的 `std::unexpected` 的用法,也是契约里"Mock 也遵守 NotOpen"那条的落地。接着两行就是前面那套数据物理的代码形态:`400.0 + 350.0 * std::sin(m_phase)` 是正弦基线,`rand_range(-30, 30)` 是抖动,`std::clamp(..., 50.0, 800.0)` 是钳位。`std::clamp` 是 C++17 加进 `<algorithm>` 的,三参数版本 `clamp(v, lo, hi)`,比手写 `std::max(lo, std::min(v, hi))` 清楚得多。ps 那行是一个三目,`m_near` 为真给 800 到 840,假给 0 到 40。

最后两个注入口和一个私有函数,咱们一起看,都是一行:

```cpp
void MockLightSensor::set_phase(double phase) { m_phase = phase; }

void MockLightSensor::set_near(bool near) { m_near = near; }

int MockLightSensor::rand_range(int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(m_rng);
}
```

`set_phase` 和 `set_near` 就是把您 UI 传进来的相位和"靠近"状态存进成员,等下一次 `read` 来取。`rand_range` 上一节讲过,分布现建、引擎复用。

`MockLightSensor` 到这里咱们就全读完了,整个类 63 行,头加源。它不长,但每一行都有讲究:正弦数据物理、`<random>` 复用、`NotOpen` 契约,这套东西凑在一起,撑起了一个能在桌面上假模假样跑起来的传感器。

## 上手:把两条数据通路分别验证

光读没手感,咱们把两条数据通路单独验证一下,确认 lux 和 ps 是独立可注入的。这次不用拷文件,直接拿 `examples/common` 当头文件路径,在任意目录写一个 `test.cpp`:

```cpp
#include "device/mock/mock_light_sensor.h"

#include <iostream>

int main() {
    imxforge::MockLightSensor s;
    s.open();

    // 推进相位,看 lux 起伏
    for (double phase = 0.0; phase < 6.28; phase += 0.5) {
        s.set_phase(phase);
        auto d = s.read();
        if (d) std::cout << "phase=" << phase << " lux=" << d->lux << '\n';
    }

    // 看 ps 在靠近 / 离开两个状态的切换
    s.set_near(false);
    std::cout << "离开 ps=" << s.read()->ps << '\n';
    s.set_near(true);
    std::cout << "靠近 ps=" << s.read()->ps << '\n';
}
```

您编译跑一下,记得带上 `mock_light_sensor.cpp` 一起编,`-I` 指到 `examples/common`:

```bash
g++ -std=c++23 -I <您的 examples/common 路径> test.cpp <您的 examples/common 路径>/device/mock/mock_light_sensor.cpp -o test && ./test
```

笔者这次跑出来的 lux 一路是 380、541、680、738、743、633、438、299、143、50、82、123、288,相位 2 附近到顶,相位 4.5 附近钳在 50 的下界,然后再爬回来。ps 在"离开"时是 11,在"靠近"时是 824。抖动是随机的,您跑出来数字会差几个,但形状该一样:一条正弦,谷底贴着 50 的钳位线,ps 两档一低一高、离 500 这个阈值都远远的。两组数对得上,就说明这两条数据通路确实各走各的,都能被外部注入控制。

## 这一章的坑

第一个坑,`read()` 之前忘了 `open()`。新版 Mock 严格遵守契约,没 open 就读返回 `NotOpen`,您的测试程序要是不检查 `expected` 直接 `->ps`,行为是未定义的。上面那个 `test.cpp` 里笔者第一行就是 `s.open()`,别漏。

第二个坑,每次要随机数都新建一个 `mt19937`。这既慢,又让序列失去意义(每次都从同一个种子重新跑,如果种子还是固定的,您每次拿到一样的"随机"数)。引擎作为成员留着复用,这是 `<random>` 的基本规矩。

第三个坑,把"手靠近"和"手离开"的 ps 量级设得太接近阈值。比如您 near 给 520、不 near 给 480,中间就差 40,而抖动可能有 ±40,于是状态会在阈值附近来回抖,UI 跟着反复唤醒息屏。共用层给的是 800+ 对 0-40,两边离 500 这个阈值都远远的,留足裕量。您做任何带阈值的系统,裕量这个意识都得绷着。

第四个坑,为了模式而模式。这一节讲的 pImpl 是好东西,但旧版把它套在一个两个成员的 Mock 上,代价是一半的头文件在伺候它。您写代码的时候先问一句"这段实现真的需要藏吗",答不上来就直接写成员。

## 小结

`MockLightSensor` 这个"假传感器"的核心就两件事:让数据落在合理的物理量级上,让 UI 的状态机所有分支都能被它打到。围绕这两件事,咱们把 `<random>` 的引擎复用、分布现建这套标准用法捡了起来,再把旧版用过的 `unique_ptr` 配自定义 deleter 管不完整类型的轻量 pImpl 走了一遍,以及它为什么在共用层里被拆掉。后面那个判断,pImpl 是工具不是品味的证明,笔者觉得是这一章最值得单独记一笔的东西。

到这里,light-meter 的桌面数据源就齐了,`ILightSensor` 契约有了第一个能跑的实现,而且这个实现住在 `examples/common`,下一个项目要假数据的时候直接拿。下一章是这套教程体量最大的一章,咱们把 `MockLightSensor` 接到 Qt 的 UI 上,造出 light-meter 的三态界面,运行、告警、息屏,顺便把 Qt 的信号槽、事件循环、QTimer 这些从零讲一遍。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="03_sensor_contract.md" variant="sub">← 03 ILightSensor 抽象契约</ChapterLink>
  <ChapterLink href="05_three_state_ui.md" variant="sub">05 三态 UI + 状态机 + 定时器编排 →</ChapterLink>
</ChapterNav>
