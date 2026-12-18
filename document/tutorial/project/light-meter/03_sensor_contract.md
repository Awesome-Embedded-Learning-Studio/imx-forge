---
title: ILightSensor 抽象契约
---

# ILightSensor 抽象契约:为什么先把接口定下来,再写任何 UI

::: info 本节你将学到
- 为什么 light-meter 第一份动笔的代码不是 UI,而是一个什么都不干、只定义接口的抽象类,而且这份接口如今住在 `examples/common`,不只服务 light-meter 一个项目
- C++ 的虚函数、纯虚函数、抽象类到底解决了什么,以及为什么多态基类的析构函数必须是虚的
- `enum class` 比 C 的 `enum` 安全在哪,设备层为什么把两套错误枚举合成一个 `DeviceError`
- 逐行读懂 `device/light_sensor.h` 和 `device/device.h`
- 拉模型(应用主动 read)为什么比推模型(回调)更适合 Qt 的事件循环
:::

::: tip 前置知识
- 第 02 章的 `std::expected`,这一章的 `light_sensor.h` 返回类型全是它
- 听说过"面向对象"和"继承"这两个词就行,虚函数咱们从零讲
:::

## 为什么先写一个什么都不干的抽象类

您可能以为,做一个照度摆件,第一份代码应该是那个 lux 大数字或者那条折线。light-meter 不是。它第一份动笔的代码是一个**不能被实例化、不带任何实现、只声明"一个光照传感器该长什么样"**的抽象类。这顺序听着反直觉,但它会在第 07 章"运行时翻一个参数就换后端"那一招里给您回报。咱们慢慢说为什么。

先想个反例。假设您不写这个抽象基类,直接在 `MainWindow` 里 `#include "device/real/ap3216c.h"`,直接 `Ap3216cSensor sensor;` 然后 `sensor.read()`。看起来省事,可您立刻背上两个负担。一是 UI 代码跟真机驱动后端绑死了,想在桌面上跑(没有 `/dev/ap3216c`)调试 UI 根本不可能,每次都得插板子;二是哪天想换一颗传感器、或者想喂假数据做测试,得把 UI 里所有调 `sensor` 的地方挨个翻一遍。

抽象基类 `ILightSensor` 就是来解这件事的。它定义一个**契约**:任何一个想被 UI 当作数据源用的东西,都得提供 `open` 和 `read` 这两个操作,签名就是这样。UI 只持有一个 `ILightSensor*` 指针,它不关心底下到底是 MockLightSensor 还是 Ap3216cSensor。这么一来,您写的 UI 代码只跟契约打交道,后端是可插拔的,桌面调试时咱们插 Mock、到板子上插真机。

还有一件事得先交代清楚,因为它跟您翻 git 历史时看到的会对不上。这份契约最早是 light-meter 自己的,住在 `examples/light-meter/sensor/sensor.h`,类名就叫 `Sensor`。后来咱们发现后面好几个项目(电子水平仪、敲击开关、仪表盘)都要读同一批板载外设,与其每个项目各抄一份接口,不如拎出来做成一层共用的设备层,放在 `examples/common/`。于是 `Sensor` 改名 `ILightSensor`,搬进了 `common/device/light_sensor.h`,light-meter 成了这一层的第一个用户。本系列后文讲的都是 `examples/common` 里这份新代码,您跟读的时候直接去那里找文件。

要把这个契约在 C++ 里落地,咱们得先把虚函数这个 C++ 基础从零讲清楚。

## 从 C 到 C++:虚函数到底解决了什么

假设您在 C 里想做"同一类东西有不同实现"这件事。比如您有几种传感器,都想叫 `sensor_read`,但每种读法不一样。C 的做法是函数指针:定义一个结构体,里面塞一个 `int (*read)(void*, int*)` 函数指针,不同的传感器给这个指针赋不同的函数。能用,但啰嗦,而且调用的时候您得手动传那个 `void*` 上下文。

C++ 给了一个更顺滑的机制,虚函数。您在基类里把一个函数标成 `virtual`,派生类可以重写它,然后您通过基类指针调用时,**实际跑的是派生类那个版本**,不是基类的。这就是多态。它的底层实现是一张函数指针表,叫 vtable,每个有多态对象的类一张,每个对象头部藏一个指针指向它。您通过基类指针调虚函数时,编译器生成的代码是"读对象的 vptr、查表、调对应的函数指针",所以运行时能找到正确的派生实现。这些细节您不用记,有个心智模型就够:虚函数是"通过基类指针调用、运行时决定跑哪个版本"的函数,这就是它能模拟"同一接口、不同实现"的根。

把虚函数推到极致,就是**纯虚函数**。在声明后面加 `= 0`,这个函数在基类里就没有实现,派生类必须提供实现。一个有纯虚函数的类叫**抽象类**,它自己**不能被实例化**,您写 `ILightSensor s;` 直接编译报错。抽象类的意义就是当契约用:接口规定了长这样,实现交给派生类。设备层的 `ILightSensor` 就是抽象类,它的 `open` 和 `read` 都是纯虚的。

### 虚析构:多态基类不可省的一行

这里有一个 C++ 经典问题,所有讲虚函数的教程都会强调,咱们也强调。一个类如果打算被当作多态基类用,也就是您会通过基类指针 `delete` 一个派生类对象,那它的**析构函数必须是虚的**。看个反例:

```cpp
class Bad {
public:
    ~Bad() {}            // 不是虚的
    virtual void f() = 0;
};

class Derived : public Bad {
    int* data;
public:
    Derived() : data(new int[100]) {}
    ~Derived() { delete[] data; }   // 有资源要释放
};

Bad* p = new Derived;
delete p;   // 未定义行为:只调用了 Bad::~Bad(),Derived 的析构没跑,data 泄漏
```

这里 `delete p` 出事,是因为 `p` 的静态类型是 `Bad*`,而 `Bad` 的析构不是虚的,编译器就只生成"调用 `Bad::~Bad()`"的代码,`Derived` 的析构函数被跳过,那 100 个 int 泄漏了。更糟的情况是基类没析构、派生类有需要释放的资源时,直接是未定义行为,您的程序可能崩。

解法就一行,把析构标成虚的:

```cpp
class Good {
public:
    virtual ~Good() = default;   // 虚析构,=default 让编译器生成默认实现
    virtual void f() = 0;
};
```

`virtual ~ILightSensor() = default;` 这一行,`virtual` 保证您 `delete` 基类指针时析构链能正确走到派生类,`= default` 表示"不要自定义析构逻辑,编译器给生成默认的就行"。设备层的 `light_sensor.h` 就有这一行,任何一个想被多态使用的基类咱们都不能省它,这一步不改一定炸。

### enum class:比 C 的 enum 安全在哪

`device.h` 里有一个枚举 `DeviceError`,它用的是 `enum class` 而不是 C 里那种 `enum`。区别值得花两句讲。C 的 `enum`(`enum Color { RED, GREEN, BLUE };`)的值会污染外层命名空间,您能直接写 `RED`,而且它会隐式转成 `int`,您拿一个 `Color` 去当整数用、拿一个整数去当 `Color` 用,编译器都不拦您,bug 就藏在里面。

`enum class`(`enum class Color { Red, Green, Blue };`)是 C++11 引入的作用域枚举。它的值必须带前缀用,`Color::Red`,不会跟别的 `Red` 撞;而且它不会隐式转成 int,您想转得显式 `static_cast<int>(Color::Red)`,编译器能在编译期挡掉一堆类型混用的错误。设备层的错误类型用 `enum class`,所以 `DeviceError::Unavailable` 这种写法既清楚又不会跟别的枚举撞名。

## 逐行读 light_sensor.h 和 device.h

概念讲够了,咱们来读真东西。先看 `examples/common/device/device.h`,它是整个设备层共用的错误类型:

```cpp
#pragma once

#include <expected>

namespace imxforge {

enum class DeviceError {
    NotOpen,      // 没先 open() 就 read / write
    Unavailable,  // 设备节点不存在或打不开: 板上驱动没加载, 或者电脑上根本没这设备
    Io,           // read / write 返回的字节数不对
};

inline const char *to_string(DeviceError e) {
    switch (e) {
    case DeviceError::NotOpen: return "not open";
    case DeviceError::Unavailable: return "device unavailable";
    case DeviceError::Io: return "io error";
    }
    return "unknown";
}

} // namespace imxforge
```

三种错误,刚好对应您用设备时会撞上的三种情形。`NotOpen` 是顺序错了,还没 `open()` 就 `read()`。`Unavailable` 是设备不在,板子上驱动没加载、或者您在电脑上根本没这个节点。`Io` 是设备在、也打开了,但一次读写的字节数和契约对不上。`to_string` 把枚举翻成一行英文,界面要提示的时候直接拿来用。

这里是 light-meter 旧版和现在的一个差别,值得说一句。旧版有两套枚举 `InitError` 和 `QueryError`,各自带一个 `Ok`,原因是当时想把"成功"也塞进枚举里。可咱们返回类型已经是 `std::expected` 了,成功走的是 `expected` 的值那一侧,枚举里的 `Ok` 从来没被用过。搬进共用层的时候咱们把两套合成一套 `DeviceError`,只留失败那一侧的值,三个枚举项对三种失败,不再有"成功但要选哪套枚举"的纠结。这也是 `enum class` 的一个实际好处:三种错误是一个类型,接口上写 `std::expected<LightSample, DeviceError>` 一处就够。

接着是 `examples/common/device/light_sensor.h`,这就是契约本体:

```cpp
#pragma once

#include <expected>

#include "device/device.h"

namespace imxforge {

struct LightSample {
    double lux;  // 照度 (lux), 由 als 原始值乘标定系数得到
    int ps;      // 接近度原始值, 越大越近。AP3216C 范围 0~1023, 大于 500 当作"手靠近"
};

class ILightSensor {
  public:
    virtual ~ILightSensor() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<LightSample, DeviceError> read() = 0;
};

} // namespace imxforge
```

先是 `LightSample`,一个普通的结构体,装一次采样的结果。两个字段,照度 `lux` 和接近度 `ps`。旧版这个字段叫 `luxury`,是 `lux` 的手滑,当时已经全项目都在用、改不动了,教程还专门写过一段"接口发布出去拼错了也得维持稳定"。这次搬进共用层是一次重发,趁机改对了,所以您在旧 commit 里看到 `luxury` 别愣,它就是 `lux`。

然后是 `ILightSensor` 类本体,一共七行。虚析构上一节讲过,不可省。`open` 和 `read` 两行就是契约的核心,咱们一行行看。`open` 是纯虚函数,返回 `std::expected<void, DeviceError>`,第 02 章讲过,值类型是 `void` 表示"成功不带值,失败带一个 DeviceError"。它不带参数,而且约定可以反复调:真机会关掉旧句柄重开,Mock 会重置内部状态。旧版这里叫 `init(bool force_reinit = false)`,那个 `force_reinit` 参数现在不需要了,因为 `open()` 本身就是"重开一次"的意思。`read` 也是纯虚,返回 `std::expected<LightSample, DeviceError>`,成功带一个采样数据,失败带一个 DeviceError。这两个 `= 0` 让 `ILightSensor` 成了抽象类,谁想当数据源,就得实现这两个操作。

还有一处旧版有、现在没了的东西,咱们得说清楚为什么。旧版基类末尾挂着两个带空实现的虚函数 `set_phase` 和 `set_held`,是给 Mock 注入假数据用的,放在基类是为了让 UI 无差别地调、切后端时不用改调用点。现在它们搬到了 `MockLightSensor` 类上,接口里没有了。理由是 `examples/common` 是一层共用的设备层,不止光照一种设备,六轴要注倾角、蜂鸣器要注开关,每种 Mock 都有自己的注入口,全堆到接口上会把"传感器该长什么样"这份契约撑成一锅。新做法是接口只管 `open` 和 `read`,UI 拿到设备后看它是不是 Mock、是就转成 Mock 类型再注入。第 04 章实现 MockLightSensor 时咱们会看到这两个口长什么样,第 05 章接 UI 时会看到那个"看是不是 Mock"的判断怎么写。

## 拉模型 vs 推模型:为什么是 open 加 read

您可能注意到,`ILightSensor` 的接口是"应用主动去 read 一次",而不是"传感器有数据了回调通知应用"。前者叫拉模型,pull,后者叫推模型,push,带回调或者信号。两种都能用,设备层选拉模型是有理由的,这个理由跟 Qt 的事件循环有关。

Qt 的 GUI 程序跑在一个事件循环里,主线程不停地从队列取事件、处理、再取下一个。light-meter 的采样节奏是由一个 200ms 的 `QTimer` 控制的(第 05 章细讲),timer 到点了,主循环就去 `read()` 拉一次数据、刷新 UI。这种"应用主动按自己的节奏拉"的方式,跟事件循环天然咬合,采样频率完全由应用说了算,不依赖传感器那边什么时候主动推。推模型在异步、事件驱动的传感器上有它的价值,但 light-meter 想要的是"5Hz 的等间隔采样",拉模型简单得多,也顺手避开了回调线程跟 UI 线程之间那堆同步麻烦。这件事第 05 章接上 QTimer 之后您会体会得更深,这里先记住"拉模型是设备层主动选的"就行。

## 上手:写一个 FakeLightSensor 验证契约

光读不练,契约到底能不能被满足、满足起来别不别扭,您心里是没底的。咱们来写一个最小的 `FakeLightSensor`,只 override 那两个纯虚函数,返回固定数据,然后通过 `unique_ptr<ILightSensor>` 持有它、调用它。这一段不需要 Qt,纯 C++,您 `g++ -std=c++23` 就能编。

新建一个目录,您把 `examples/common/device/device.h` 和 `examples/common/device/light_sensor.h` 两个文件拷进来(保持 `device/` 这个子目录结构,因为 `light_sensor.h` 里写的是 `#include "device/device.h"`),再写一个 `test.cpp`:

```cpp
#include "device/light_sensor.h"

#include <iostream>
#include <memory>

// 一个假的光照传感器,只为验证 ILightSensor 契约能被满足
class FakeLightSensor : public imxforge::ILightSensor {
public:
    std::expected<void, imxforge::DeviceError> open() override {
        return {};                 // 成功,什么都不干
    }

    std::expected<imxforge::LightSample, imxforge::DeviceError> read() override {
        return imxforge::LightSample{.lux = 300.0, .ps = 0};   // 永远 300 lux、无人靠近
    }
};

int main() {
    std::unique_ptr<imxforge::ILightSensor> sensor = std::make_unique<FakeLightSensor>();
    if (!sensor->open()) {
        std::cout << "open 失败\n";
        return 1;
    }
    auto data = sensor->read();
    if (data) {
        std::cout << "lux=" << data->lux << " ps=" << data->ps << '\n';
    }
}
```

编译运行:

```bash
g++ -std=c++23 -I <您的 examples/common 路径> test.cpp -o test && ./test
# 笔者这次跑出来的: lux=300 ps=0
```

这里有几个值得停一下的点。`std::unique_ptr<ILightSensor>` 持有一个基类指针,实际指向一个 `FakeLightSensor` 对象,这正是上一节讲的多态用法,而因为有虚析构,`unique_ptr` 析构时能正确调到 `FakeLightSensor` 的析构(虽然这里它没资源要释放)。`override` 这个关键字是 C++11 的好东西,它告诉编译器"这个函数是想重写基类的虚函数",您签名要是写错了,比如返回类型对不上,编译器当场就报错。笔者的习惯是永远写 `override`,抓"以为重写了其实没重写"这种 bug,靠它最稳。`LightSample{.lux = 300.0, .ps = 0}` 这种写法叫指定初始化,C++20 起的语法,按字段名赋值,可读性比按位置好。

您跑出来 `lux=300 ps=0`,契约就被一个具体类满足了,而且满足起来不别扭。这意味着,后面不管 MockLightSensor 还是 Ap3216cSensor,只要实现了 `open` 和 `read`,UI 就能无差别地用它们。

## 这一章的坑

第一个坑,基类忘了写虚析构。症状通常是"程序大多数时候正常,偶尔崩在退出的时候",因为 UB 不保证每次都炸,这种偶发崩溃最折磨人。任何要被多态使用的基类,`virtual ~ClassName() = default;` 这一行就是肌肉记忆,您写之前先写它。

第二个坑,override 不继承基类的默认参数。这是 C++ 一个出了名的反直觉点,拿旧版 light-meter 当例子:当时 `Sensor::init` 的声明是 `init(bool force_reinit = false)`,有默认参数,但派生类 override 它时默认参数**不会**继承,而且默认参数是按**静态类型**决定的,跟虚函数的动态派发是两套机制。所以旧版 `mainwindow.cpp` 里 `m_sensor->init(false)` 是显式把 false 传进去的,旁边注释还特意写了"override 不继承基类默认参数, 显式传 false"。新版 `open()` 不带参数,这个坑在 light-meter 里已经没有落脚点了,但您以后写带默认参数的虚函数,这条规则还在,要么显式传,要么确认基类那份默认参数就是您想要的。

第三个坑,`read()` 之前忘了 `open()`。这是新契约特有的一条,返回的错误是 `DeviceError::NotOpen`。设备层的 Mock 也遵守这条,您在电脑上试 UI 的重试路径就靠它。第 05 章会看到 `onSampleTick` 里"读失败就 `open()` 一次再读"的写法,就是给这个错误准备的。

第四个坑,在构造函数或析构函数里调虚函数。这时候虚函数不会表现出多态行为,它只会调当前类(构造/析构正在进行的那一层)的版本,因为派生部分还没构造好或已经销毁了。这个坑 light-meter 没踩到,但您写多态代码大概率会撞上,先记着。

第五个坑,对象切片。如果您把一个派生类对象**按值**赋给一个基类对象,`Derived d; Base b = d;`,派生类特有的部分会被切掉,`b` 就是个纯基类对象,虚函数也派发不到派生版本。这就是为什么多态必须通过**指针或引用**用,设备层用 `unique_ptr<ILightSensor>` 就是这个道理。

## 小结

虚函数、纯虚函数、抽象类的心智模型,加上多态基类必须虚析构这条必须遵守的规则,是这一章第一个落点。`enum class` 比 C 的 enum 安全在哪、两套错误枚举为什么合成一个 `DeviceError`,是顺手带过的第二个。剩下的篇幅都在拆 `light_sensor.h` 那份契约,从 `luxury` 改成 `lux`,到注入口为什么从基类挪到 Mock 类上,再到为什么选拉模型,您都过了一遍。

回头看您手里这份 `light_sensor.h`,它现在不该再是一段陌生代码了,该是一份您能逐行解释、能照着写出新后端的契约。下一章咱们实现第一个后端,`MockLightSensor`,它在桌面上"假装有硬件",让您不插板子也能把数据喂给 UI。顺带会讲一个旧版 Mock 用过的 C++ 模式,用 `unique_ptr` 配自定义 deleter 管理一个不完整类型,也就是轻量版 pImpl,以及共用层里为什么把它去掉了。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="02_cpp23_utf8_expected.md" variant="sub">← 02 C++23 + 中文源码</ChapterLink>
  <ChapterLink href="04_mocked_backend.md" variant="sub">04 MockLightSensor 与它的数据物理 →</ChapterLink>
</ChapterNav>
