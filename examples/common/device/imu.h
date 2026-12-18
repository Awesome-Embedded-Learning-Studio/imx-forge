// 六轴惯性传感器。板上是 ICM-20608, 挂 SPI, 驱动在教程 09 章。
#pragma once

#include <cmath>
#include <expected>
#include <string>

#include "device/device.h"

namespace imxforge {

struct ImuSample {
    float ax, ay, az;  // 加速度 (g)。静止水平放, 重力全落在 z 轴, az 约 ±1
    float gx, gy, gz;  // 角速度 (deg/s)。静止时接近 0, MEMS 零偏几度以内正常
    float temp;        // 芯片温度 (°C)
};

struct Tilt {
    // 轴名按芯片在板上的安装方向会变, 这里用重力分量定义, 不用"绕哪根轴":
    double pitch_deg;  // 俯仰: 重力在 x、z 之间转移的那一维。正数 = 板子上沿(屏幕上方)翘起
    double roll_deg;   // 横滚: 重力在 y、z 之间转移的那一维。正数 = 板子右边翘起
};

// 造真机后端时的选项。Mock 不看这些。
struct ImuOptions {
    std::string dev = "/dev/icm20608";  // 设备节点
};

// 静止时从加速度算倾角:
//   pitch = atan2(-ax, √(ay² + az²)),  roll = atan2(ay, az)
// 板子动起来就不准了, 那是陀螺仪融合的活, 这里不做。轴向和正负号按板子的安装方向定,
// 上板后发现反了, 在界面层翻符号, 别改这里。
inline Tilt tilt_from(const ImuSample &s) {
    constexpr double kDegPerRad = 57.29577951308232;
    const double ay = s.ay, az = s.az;
    return {
        .pitch_deg = std::atan2(-double(s.ax), std::sqrt(ay * ay + az * az)) * kDegPerRad,
        .roll_deg = std::atan2(ay, az) * kDegPerRad,
    };
}

class IImu {
  public:
    virtual ~IImu() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<ImuSample, DeviceError> read() = 0;
};

} // namespace imxforge
