// 光照 + 接近度传感器。板上是 AP3216C, 挂 I2C, 驱动在教程 08 章。
#pragma once

#include <expected>
#include <string>

#include "device/device.h"

namespace imxforge {

struct LightSample {
    double lux;  // 照度 (lux), 由 als 原始值乘标定系数得到
    int ps;      // 接近度原始值, 越大越近。AP3216C 范围 0~1023, 大于 500 当作"手靠近"
};

// 造真机后端时的选项。Mock 不看这些。
struct LightSensorOptions {
    std::string dev = "/dev/ap3216c";  // 设备节点
    double lux_coeff = 1.0;            // als 原始值 → lux 的标定系数, 上板标定后回填
};

class ILightSensor {
  public:
    virtual ~ILightSensor() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<LightSample, DeviceError> read() = 0;
};

} // namespace imxforge
