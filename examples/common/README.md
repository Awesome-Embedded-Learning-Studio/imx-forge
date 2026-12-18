# examples/common —— examples 共用的设备层

板上每种外设一个接口，配 Mock 和真机两个实现。项目接进来之后，电脑上不用接板子就能跑界面和逻辑，板子上同一个二进制直接读真设备。

## 怎么接

```cmake
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common common)
target_link_libraries(your_app PRIVATE imx_forge_devices)
```

```cpp
#include "device/factory.h"

int main(int argc, char *argv[]) {
    auto backend = imxforge::backend_from_args(argc, argv);  // --mock / --real
    if (!backend) { /* 用法报错退出 */ }

    // 第二个参数只影响真机后端: 设备节点和标定系数。Mock 不看。不传就用默认值。
    auto handle = imxforge::make_light_sensor(*backend, {.lux_coeff = 0.37});
    handle.device->open();
    handle.resolved;   // Auto 解析之后真正用的后端, 界面据此画 MOCK 角标

    auto sample = handle.device->read();   // std::expected<LightSample, DeviceError>
}
```

## 后端怎么选

| 参数 | 行为 |
|---|---|
| 不给 | Auto：设备节点在就用真机，不在退回 Mock |
| `--mock` | 强制 Mock，电脑上验证界面和逻辑用 |
| `--real` | 强制真机。节点不在时 `open()` 返回 `Unavailable`，界面自己决定怎么提示 |
| 两个都给 | `backend_from_args` 返回空，调用方报用法 |

Windows 没有真机后端，`--real` 退回 Mock，`resolved` 如实写 `Mock`。

## 真机选项

每个 `make_xxx` 第二个参数是选项结构，只影响真机后端，Mock 不看，不传用默认值：

| 结构 | 字段 | 默认 |
|---|---|---|
| `LightSensorOptions` | `dev`、`lux_coeff` | `/dev/ap3216c`、`1.0` |
| `ImuOptions` | `dev` | `/dev/icm20608` |
| `BeeperOptions` | `dev` | `/dev/beep` |

`lux_coeff` 是 als 原始值到 lux 的标定系数，上板拿照度计对一次回填。

## 设备清单

| 设备 | 接口 | 真机节点 | Mock 注入口 | 真机验证状态 |
|---|---|---|---|---|
| AP3216C 光照 + 接近 | `ILightSensor` | `/dev/ap3216c` | `set_phase(double)` 昼夜相位、`set_near(bool)` 手靠近 | 教程 08 章上板读过，本层接口经 light-meter 迁移，电脑上编译通过 |
| ICM-20608 六轴 | `IImu` | `/dev/icm20608` | `set_tilt(pitch, roll)`、`set_shake(bool)`| 上板验过（2026-12-18）：probe success，7 个 int 换算成 g 和 °/s 和教程 09 章的实测对得上 |
| 蜂鸣器 | `IBeeper` | `/dev/beep` | `set_on(bool)`；`is_on()` 留给想直接读 Mock 状态的界面，level-tool 的灯没用它 | 上板验过：驱动收的是数字字节 0x00 响 0x01 停，不是字符 |

## 契约

- 每个设备先 `open()` 一次，之后反复 `read()` / `set_on()`。`open()` 之前读返回 `DeviceError::NotOpen`，Mock 也遵守这条，电脑上能试到界面的重试路径。
- 出错不抛异常，全部走 `std::expected`。错误码三种：`NotOpen`、`Unavailable`（节点不在或打不开）、`Io`（读写字节数不对）。
- Mock 的注入口只在 Mock 类上，不在接口上。界面层拿 `resolved == Backend::Mock` 判断后 `static_cast` 到 Mock 类型再注入，真机模式下跳过。
- `open()` 可以反复调，真机关旧句柄重开。Mock 的 `open()` 只做两件事：标记已打开、重播种随机数，之前 `set_tilt` / `set_phase` 注入的值不归零。

## 冒烟测试

不依赖 Qt，查 Mock 数据落在契约区间、倾角正反推互逆、参数解析、电脑上 Auto 退回 Mock：

```bash
cmake -S examples/common -B build && ctest --test-dir build
# 接了 common 的项目里: ctest --test-dir <项目 build>/common
```

## 目录

```
common/
├── CMakeLists.txt
├── device/
│   ├── device.h          # DeviceError
│   ├── backend.h         # Backend 枚举 + --mock/--real 解析
│   ├── light_sensor.h    # ILightSensor + LightSample
│   ├── imu.h             # IImu + ImuSample
│   ├── beeper.h          # IBeeper
│   ├── factory.h         # make_light_sensor / make_imu / make_beeper
│   ├── mock/             # 三个 Mock
│   └── real/             # 三个真机后端, Windows 不编
└── tests/mock_smoke.cpp
```
