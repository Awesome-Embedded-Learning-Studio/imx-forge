---
title: THE 接缝:运行时切后端
---

# THE 接缝:设备层单独成库,后端在运行时切换

::: info 本节你将学到
- 设备层怎么从 light-meter 里拎出来,单独编成一个静态库 `imx_forge_devices`,light-meter 用 `add_subdirectory` 两行接进来
- 后端为什么从编译期开关挪到运行时:`backend_from_args` 读 `--mock` / `--real`,`make_light_sensor(Backend)` 工厂按后端造对象,`DeviceHandle::resolved` 告诉界面实际用的是哪个
- 平台守卫还在,但换了位置:`if(NOT WIN32)` 藏在库的 CMakeLists 里,Windows 不编真机后端,那边 `--real` 退回 Mock
- 为什么 Mock 的注入口从接口上撤了下来,只留在 `MockLightSensor` 上,界面拿 `resolved` 判断后再 `static_cast`
:::

::: tip 前置知识
- 第 03 章的 `ILightSensor` 契约、第 04 章的 `MockLightSensor`,这是被切换的两个后端
- 第 01 章的 CMake 基础,`add_library`、`target_link_libraries`、`add_subdirectory` 各自是什么意思
- 第 02 章的 `std::expected`,工厂造出来的设备,`open()` 和 `read()` 都用它返回
:::

## 这一章是整个桌面阶段的收口

前面六章我们做的事,可以一句话总结:在桌面上用 Mock 把 light-meter 整条软件链路调到完美。UI、状态机、自绘折线、CSV 导出,全跑在一个假数据后端上,一行真硬件代码都没碰。您心里大概一直有个疑问:既然桌面跑的是假数据,那真机呢,接上真机是不是要把这一堆代码重写一遍。

这一章就是回答这个问题的。答案说出来也很朴素,您接上真机,不改 UI 一行代码、不改状态机一行代码、不改折线绘制一行代码,连 CMake 都不用重新配,程序启动的时候看一眼 `/dev/ap3216c` 在不在,在就用真机,不在就用 Mock。这个"启动时自己定"听着像魔法,但它不是凭空来的,它是第 03 章我们花一整章定下来的 `ILightSensor` 契约,加上这一章要讲的那个工厂,在这一刻结出来的果子。

这里要先交代一个转向。light-meter 最早的版本是把 `Sensor` 抽象类和两个后端放在自己的 `sensor/` 目录里的,后端靠一个 CMake 选项 `USE_REAL_SENSOR` 在编译期切。后来咱们要在同一个仓库里接着做触摸画板、电子水平仪这些项目,它们也要读传感器、也要在电脑上跑 Mock,再在每个项目里复制一份 `Sensor` 就不像话了。所以设备层被整体拎出来放到 `examples/common/`,成了所有 example 共用的一层,light-meter 是它的第一个用户。第 03 章开篇讲的也是这件事。

## 先看目录:设备层搬去了哪里

```text
examples/
├── common/                      # 共用的设备层,编成静态库 imx_forge_devices
│   ├── CMakeLists.txt
│   ├── device/
│   │   ├── device.h             # DeviceError
│   │   ├── backend.h            # Backend 枚举 + --mock/--real 解析
│   │   ├── light_sensor.h       # ILightSensor + LightSample
│   │   ├── imu.h                # IImu + ImuSample
│   │   ├── beeper.h             # IBeeper
│   │   ├── factory.h            # make_light_sensor / make_imu / make_beeper
│   │   ├── mock/                # 三个 Mock
│   │   └── real/                # 三个真机后端, Windows 不编
│   └── tests/mock_smoke.cpp
└── light-meter/
    ├── CMakeLists.txt           # add_subdirectory(../common) + 链接 imx_forge_devices
    ├── main.cpp                 # 解析 --mock/--real, 建 MainWindow
    ├── mainwindow.{h,cpp}
    └── ui/
```

您对照第 03、04 章看,`ILightSensor` 在 `device/light_sensor.h`,`MockLightSensor` 在 `device/mock/`,`Ap3216cSensor` 在 `device/real/`,全在 `imxforge` 这个命名空间底下。light-meter 自己的目录里已经没有 `sensor/` 了,它只剩下界面和程序入口。

## 库这边:CMake 三件套换了一副样子

接缝的机制分两半,咱们先看库这一半。`examples/common/CMakeLists.txt` 里管编译产物的就这么几行:

```cmake
add_library(imx_forge_devices STATIC
    device/backend.cpp
    device/factory.cpp
    device/mock/mock_light_sensor.cpp
    device/mock/mock_imu.cpp
    device/mock/mock_beeper.cpp
)

target_include_directories(imx_forge_devices PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(imx_forge_devices PUBLIC cxx_std_23)
```

咱们逐行拆。`add_library(imx_forge_devices STATIC ...)` 把五个源文件编成一个静态库,目标名叫 `imx_forge_devices`。您注意编进去的是 `backend.cpp`、`factory.cpp` 和三个 Mock,真机后端一个都不在这份列表里,这是故意的,下面马上讲。

`target_include_directories(... PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})` 把 `examples/common/` 这个目录加进头文件搜索路径,而且是 `PUBLIC`:不光编这个库自己能用,谁来链接这个库,谁的 `#include "device/factory.h"` 也能找到。前缀 `device/` 就是从这儿来的,您写 `#include` 的时候不需要知道 `mock/`、`real/` 这些子目录在磁盘上怎么摆。

`target_compile_features(... PUBLIC cxx_std_23)` 的意思是这个库要 C++23,而且谁链接它谁也得开 C++23,因为它的头文件里有 `std::expected`。这和第 01 章讲的 `set(CMAKE_CXX_STANDARD 23)` 是一回事,只是写成了跟着目标走的形态,别的项目接进来您就不用再自己记一遍。

真机后端在文件的下半截:

```cmake
if(NOT WIN32)
    target_sources(imx_forge_devices PRIVATE
        device/real/ap3216c.cpp
        device/real/icm20608.cpp
        device/real/beep.cpp
    )
    target_compile_definitions(imx_forge_devices PUBLIC IMXFORGE_HAS_REAL=1)
endif()
```

`if(NOT WIN32)` 是平台守卫。真机后端用的是 POSIX 的 `open`/`read`/`write`,Windows 没有这套,Linux 和板子上都有。所以守卫的意思是"不是 Windows 就把三个真机源文件加进编译列表,再往编译命令里塞一个 `IMXFORGE_HAS_REAL=1` 宏"。`factory.cpp` 靠这个宏决定 `Real` 这个分支里到底造真机对象还是退回 Mock,您下一节会看到。

这里要和旧版对照一下。旧版 light-meter 的 CMakeLists 里也有一条平台守卫,长这样:`option(USE_REAL_SENSOR ...)` 让用户自己决定开不开真机,开了之后 `if(WIN32 OR NOT UNIX)` 直接 `FATAL_ERROR` 把配置拦下来。新版把这两步合成了一步:平台判断还在,但它不再问用户,而是库自己看 `WIN32`。用户能做的只剩运行时敲 `--real`,Windows 上敲了也不会炸,安安静静退回 Mock。守卫从"拦住您"变成了"替您兜底"。

## light-meter 这边:两行接进来

再看 light-meter 这一侧,您翻它的 `CMakeLists.txt`,跟设备层有关的只有这几行:

```cmake
# 共享设备层: 光照传感器的接口 + Mock + 真机 (/dev/ap3216c)。
# 后端在运行时用 --mock / --real 切, 不给就按设备节点在不在自动选。
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common common)
```

以及链接列表里多了一个名字:

```cmake
target_link_libraries(light-meter
    PRIVATE
        Qt::Core
        Qt::Widgets
        imx_forge_devices
)
```

`add_subdirectory` 的第一个参数是 `../common` 的绝对路径。您可能会问为什么不直接写 `../common`,是因为 CMake 对当前源码目录之外的路径要求给绝对路径,而且第二个参数不能省,`common` 这个就是它在构建目录里对应的二进制目录名,`build/common/` 里的 `libimx_forge_devices.a` 就落在那儿。接进来之后 `target_link_libraries` 里加一行 `imx_forge_devices`,头文件搜索路径和 C++23 要求都会顺着 `PUBLIC` 传过来,light-meter 自己的 CMakeLists 一行都不用多写。

旧版这一段有 `option(USE_REAL_SENSOR ...)`、`target_sources(light-meter PRIVATE sensor/ap3216c/ap3216c_sensor.cpp ...)`、`target_compile_definitions(light-meter PRIVATE USE_REAL_SENSOR=1)` 三件套,现在全没了。后端的选择不归 CMake 管了,您不用再在配置命令里选。

## 后端在启动时才定:backend_from_args 和工厂

后端什么时候定?咱们看 `main.cpp`,`QApplication` 建起来之前:

```cpp
int main(int argc, char *argv[]) {
    // --mock / --real 在建 QApplication 之前就解析, 不动 argv, Qt 自己的参数照传
    const auto backend = imxforge::backend_from_args(argc, argv);
    if (!backend) {
        std::fprintf(stderr, "usage: light-meter [--mock | --real]\n");
        return 1;
    }

    QApplication a(argc, argv);
    MainWindow w(*backend);
    w.show();
    return QApplication::exec();
}
```

`backend_from_args` 在 `device/backend.h` 里声明,返回 `std::optional<Backend>`。`Backend` 是个三个值的枚举:`Auto`、`Mock`、`Real`。命令行里给了 `--mock` 就返回 `Mock`,给了 `--real` 就返回 `Real`,两个都没给返回 `Auto`,两个都给了返回空,`main` 看到空就打一行用法退出。您留意它不动 `argv`,所以 `-platform offscreen` 这种 Qt 自己的参数照样往下传。为什么要在 `QApplication` 之前解析?因为建 `MainWindow` 要用到这个值,而 `MainWindow` 在 `QApplication` 之后建,顺序只能是先解析、再建应用、再建窗口。

`MainWindow` 拿到 `Backend` 之后,去工厂领设备。咱们看工厂的声明,在 `device/factory.h`:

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

`make_light_sensor` 返回的是一个 `DeviceHandle<ILightSensor>`,里面两样东西:`device` 是造好的设备,`resolved` 是**实际**用的后端。为什么要把 `resolved` 带出来,因为传进去的可能是 `Auto`,`Auto` 进去、出来的是 `Mock` 还是 `Real`,调用方得知道,不然您没法决定界面要不要挂 `[MOCK]` 角标。

工厂的实现 `device/factory.cpp` 里,三种设备各有一个 `make_xxx`,Auto 探测那段共用。咱们先看共用的 `resolve`:

```cpp
// Auto 在这里解析: 节点在就真机, 不在 Mock。显式 Real 不探测, 交给 open() 报 Unavailable。
// 没有真机后端的平台 (Windows) 一律 Mock。
Backend resolve(Backend b, const char *dev) {
#ifdef IMXFORGE_HAS_REAL
    if (b == Backend::Auto) return ::access(dev, F_OK) == 0 ? Backend::Real : Backend::Mock;
    return b;
#else
    (void)dev;
    return Backend::Mock;
#endif
}
```

进来一个 `Backend` 和一个设备节点路径。如果它是 `Auto`,就拿 `dev` 去 `access()` 一下,文件存在返回 `Real`,不存在返回 `Mock`。您留意一个细节:显式传 `Real` 进来,它**不**探测,原样返回。所以您在开发机上敲 `--real`,拿到的确实是真机后端,`resolved` 也如实是 `Real`,只是等到 `open()` 的时候才会报 `Unavailable`。这是故意的,您说了要真机,工厂就给您真机,不替您偷偷换掉;打不开是打不开的事,由界面如实告诉您。`#ifdef` 的另一个分支是给 Windows 的,没有 `IMXFORGE_HAS_REAL` 这个宏,不管传什么都返回 `Mock`。

光照这一支的 `make_light_sensor` 长这样:

```cpp
DeviceHandle<ILightSensor> make_light_sensor(Backend b, const LightSensorOptions &opt) {
    const Backend r = resolve(b, opt.dev.c_str());
#ifdef IMXFORGE_HAS_REAL
    if (r == Backend::Real) return {std::make_unique<Ap3216cSensor>(opt.dev, opt.lux_coeff), r};
#else
    (void)opt;
#endif
    return {std::make_unique<MockLightSensor>(), Backend::Mock};
}
```

先调 `resolve` 定后端,再把 `r` 和造好的对象一起塞进 `DeviceHandle` 返回。您把这段对照上面的 `DeviceHandle` 看,`resolved` 填的就是 `r`。第二个参数 `opt` 是 `LightSensorOptions`,里面两样东西,设备节点和 `lux_coeff`,只有真机分支用得上,Mock 那行看都不看它。`make_imu` 和 `make_beeper` 是同一个形状,只是选项结构换成 `ImuOptions`、`BeeperOptions`,各带一个设备节点。上一节 CMake 里那条 `if(NOT WIN32)` 给库加的 `IMXFORGE_HAS_REAL`,落到 C++ 里就是 `resolve` 和每个 `make_xxx` 里的这两处 `#ifdef`,您对照着看。

## MainWindow 怎么接这个把手

工厂的产出在 `mainwindow.cpp` 构造函数的开头被接住:

```cpp
MainWindow::MainWindow(imxforge::Backend backend, QWidget *parent)
    : QMainWindow(parent) {
    // 数据源(pull 模型): 先 open, 之后由 200ms 定时器 read。
    // 后端运行时定: Auto 按设备节点探测, Mock 在电脑上合成数据, 真机走 /dev/ap3216c。
    auto handle = imxforge::make_light_sensor(backend);
    m_sensor = std::move(handle.device);
    m_mock = handle.resolved == imxforge::Backend::Mock
                 ? static_cast<imxforge::MockLightSensor *>(m_sensor.get())
                 : nullptr;
    m_backendTag = m_mock ? QStringLiteral(" [MOCK]") : QString();
    if (auto r = m_sensor->open(); !r)
        m_openError = QString::fromLatin1(imxforge::to_string(r.error()));
```

`make_light_sensor(backend)` 这里第二个参数没传,走默认的 `LightSensorOptions{}`,节点 `/dev/ap3216c`、系数 1.0,第 08 章标定时会用到它。`m_sensor` 的类型是 `std::unique_ptr<imxforge::ILightSensor>`,基类指针,第 03 章讲过,您应该已经熟悉这种写法。往后所有代码,`processSample`、状态机、定时器、CSV 导出,全都只通过这个指针跟后端打交道,对底下到底是谁一无所知。这一点和旧版一模一样,是接缝能砍得深的根。

和旧版不一样的是接下来三行,咱们逐行看。`m_mock` 是一个 `MockLightSensor*` 裸指针,只在 `resolved == Mock` 时指向 `m_sensor` 里那个对象,否则是 `nullptr`。`m_backendTag` 顺着它定:Mock 时是 `" [MOCK]"`,拼进窗口标题和状态栏;真机时是空串。为什么界面要拿一个 Mock 类型的指针,这就是下一节的事。

`open()` 的返回值在这儿被看了一眼,失败的话把 `to_string` 出来的原因存进 `m_openError`。`buildUi()` 之后,如果 `m_openError` 非空,状态栏会显示"● 设备打不开: device unavailable",大数字停在 `— lux`。开发机上您敲 `--real` 走的就是这条:界面照常起来,但不装作在采样。

## 为什么从编译期挪到运行时

旧版这一章论证过"为什么是编译期开关不是运行期",论据是 Mock 跑在开发机、真机跑在板子上,两边指令集不一样,不可能编出一份两边都跑的二进制,既然横竖要编两份,后端选择放编译期最自然。这个论据本身没变,x86 和 ARM 今天还是两份二进制。但它从来不是"后端必须在编译期选"的理由,它说的是"要为两个目标各编一份",和"每份里编进哪个后端"是两件事,咱们下面把它们分开说。

真正逼着旧版走编译期的只有一件事:Windows 编不了 POSIX。旧版把这件事交给用户用 `-DUSE_REAL_SENSOR=ON` 处理,还得在 CMake 里 `FATAL_ERROR` 拦着。新版把它收回库内部,`if(NOT WIN32)` 一句话,用户不用知道。而在 Linux 开发机上,两套后端都编得进去,Mock 是纯 C++,真机是 POSIX,Linux 都有。既然两套都在二进制里,再让用户在 `cmake` 命令行里选一遍,就是多此一举,您只要想一下每换一次后端都要重新 `cmake -B` 就明白了。

挪到运行期之后有三处方便。第一,板子上驱动没加载的时候,直接 `--mock` 就能调界面,不用回开发机重新配一遍 CMake 再交叉编译。第二,开发机上一份二进制,`--real` 能走到"设备打不开"那条路径,界面报错的样子也能在电脑上试到,旧版这条路要放到板子上才看得到。第三,后面触摸画板、电子水平仪接进来,`add_subdirectory` 加一行链接就完事,您不用每个项目再抄一遍 `USE_REAL_SENSOR` 那段 CMake。

代价是二进制里多带一份 Mock 的代码。`MockLightSensor` 就几十行,加上一个 `std::mt19937`,换来的方便值这个价,笔者是这么算的。

## 注入端口为什么从接口上撤了

旧版这一章有一节叫"契约先行的回报",讲的是把 `set_phase`、`set_held` 两个只有 Mock 才用的注入口放在 `Sensor` 基类里给空实现,这样 `MainWindow` 调 `m_sensor->set_phase(...)` 时 Mock 真推进、真机走空实现,UI 一行不用改。现在这个决定反过来了,您对照 `light_sensor.h` 看:接口 `ILightSensor` 只有 `open()` 和 `read()` 两个纯虚函数,注入口 `set_phase`、`set_near` 只在 `MockLightSensor` 上。

为什么反,因为接口不再是 light-meter 一家的了。`examples/common` 里三种设备共用一套写法,每种设备的 Mock 注入口都不一样:光照是 `set_phase` 和 `set_near`,六轴是 `set_tilt` 和 `set_shake`,蜂鸣器是 `set_on` 加一个 `is_on()`。要是全塞进各自的接口,`ILightSensor` 上就会挂着一个只有 Mock 才认识的旋钮,接口"描述设备能做什么"这个意思就混了,您读接口的时候会被一堆不认识的旋钮绊住。

代价是 `MainWindow` 多了一个 `m_mock` 裸指针,三处注入点前面各加一句 `if (m_mock)`:采样 tick 里推相位、空格按下、空格松开。真机模式下 `m_mock` 是空的,这三句直接跳过。第 05 章讲 UI 时会把这三处指给您看,这里只要知道接缝从"两处 `#ifdef`"变成了"构造函数里一次 `static_cast` 加三处判空"。

"契约先行"这件事没变,变的是契约里装什么。接口只放每种后端都真能做的事,Mock 专属的旋钮留在 Mock 类上,UI 想碰 Mock 就得先确认自己手里确实是 Mock。这比"接口上挂一圈空实现"要多写几行,但您读接口的时候不会再被一堆 `set_xxx` 的空壳子迷惑。

## 上手:四条路径

这一章的上手咱们走四条,每条的预期行为都不同。把它当四道关卡,过一遍比看十遍文字都清楚。

先说一句笔者这边的情况。笔者用来验证的这份 Qt(`host/qt6-host`)是按嵌入式配置编的,只有 `linuxfb`、`offscreen` 这些平台插件,没有 `xcb`,真窗口在桌面上起不来。所以下面四条里关于"窗口上显示什么"的描述,是笔者用 `QT_QPA_PLATFORM=offscreen` 跑起来、再写一个小 harness 把 `QLabel` 的文字抠出来对的,不是看着屏幕抄的。窗口布局的代码一个字没动,您在自己有 `xcb` 的桌面上跑,看到的应该和这些文字一致。

第一条,不给参数,开发机上直接跑:

```bash
cmake -B build
cmake --build build
./build/light-meter
```

您开发机上没有 `/dev/ap3216c`,`Auto` 落到 `Mock`。窗口标题是"桌面照度 · light-meter [MOCK]",状态栏"● 运行 [MOCK]",左下角提示"按住 空格 = 手靠近 (Mock 数据)"。折线起伏、能告警、能息屏,和前面几章一样。这是基线。

第二条,强制真机:

```bash
./build/light-meter --real
```

工厂不探测,如实给 `Ap3216cSensor`,`open()` 失败。标题没有角标,状态栏"● 设备打不开: device unavailable",大数字停在 `— lux`,左下角提示"数据源: 板上 AP3216C"。窗口活着,定时器在跑,每个 tick 读失败、重开、再失败、返回,界面不更新。**这是预期行为**,您在开发机上本来就没有这个设备。

第三条,两个都给:

```bash
./build/light-meter --mock --real
```

`backend_from_args` 返回空,程序打一行 `usage: light-meter [--mock | --real]` 退出,您看到的退出码是 1。

第四条,跑设备层自己的冒烟测试:

```bash
ctest --test-dir build/common
```

一个叫 `mock_smoke` 的测试,不依赖 Qt,查 Mock 的数据落在契约区间、倾角正反推互逆、`--mock`/`--real` 解析、开发机上 `Auto` 退回 Mock。笔者这边跑是 `1/1 tests passed`。注意要带 `--test-dir build/common`,`enable_testing()` 写在 `common` 的 CMakeLists 里,从顶层 `build/` 跑 `ctest` 会说找不到测试。

四条路径您跑下来,接缝的机制就算在自己手上过了一遍。至于真机二进制真正在板子上跑出真实数据,那是后面第 09、10 章的事,这一章只管"启动时怎么定后端"。

## 这一章的坑

第一个坑,`add_subdirectory` 照着旧习惯写 `add_subdirectory(../common)`,不给第二个参数。CMake 会报错,因为 `../common` 不在当前源码目录底下,这种情况下它要求您明说二进制目录放哪。照上面那行写,绝对路径加一个目录名。

第二个坑,改了 `--real` 以为要重新 `cmake`。不用,它是运行时参数,编一次,每次启动的时候现读。这是和旧版 `USE_REAL_SENSOR` 正相反的习惯,旧版改了开关必须重新配置,现在您敲错参数直接重跑就行。

第三个坑,Windows 上敲 `--real` 以为会报错。不报,那边没有真机后端,工厂退回 Mock,`resolved` 如实写 `Mock`,标题照样挂 `[MOCK]`。您看到角标就知道是怎么回事。

第四个坑,`ctest` 在顶层 `build/` 里跑说 `No tests were found`。`enable_testing()` 在子目录里,测试注册在 `build/common/` 下,加 `--test-dir build/common` 就行,笔者在这里卡过一回。

## 小结

设备层单独成库,`examples/common` 编出 `imx_forge_devices`,light-meter 用 `add_subdirectory` 加一行链接接进来,自己的 CMakeLists 里再没有后端两个字。后端在启动时定:`backend_from_args` 读 `--mock`/`--real`,`make_light_sensor(Backend)` 按 `Auto`/`Mock`/`Real` 造对象,`DeviceHandle::resolved` 把实际用的那个带回来给界面。平台守卫从用户选项收进库里,`if(NOT WIN32)` 对应 C++ 里的 `IMXFORGE_HAS_REAL`,Windows 上 `--real` 安静退回 Mock。这一段您回头对照 `examples/common/README.md` 看,那张后端选择的表就是这一章的总结。

从编译期挪到运行期,是因为"两台机器要编两份"和"每份里编哪个后端"本来就是两件事,后者在 Linux 上两套都能编,没必要让用户再选一遍。接口上只剩 `open()` 和 `read()`,Mock 的注入口留在 Mock 类上,UI 拿 `resolved` 判断后 `static_cast`,三处注入点判空。契约先行没变,变的是契约里装什么,这一点您往后加设备时会反复体会到。

真机二进制在板子上的行为和桌面 Mock 并不完全一样,折线量级、告警触发、唤醒阈值,可能都得按您自己的板子重新调。这正是下一章的事,怎么把这些默认占位值,标定到位。

## 继续学习

<ChapterNav variant="sub">
  <ChapterLink href="06_self_painted_chart.md" variant="sub">← 06 自绘 ChartView + 息屏遮罩</ChapterLink>
  <ChapterLink href="08_calibrate_to_your_env.md" variant="sub">08 把阈值调成你的:按环境标定 →</ChapterLink>
</ChapterNav>
