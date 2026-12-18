// AP3216C 真机后端, 桥接 /dev/ap3216c 字符设备 (教程 08 章)。
//
// 驱动 read 的契约: 每次同步读 IR / ALS / PS 三路, 填 unsigned short[3] = {ir, als, ps},
// 立即返回, 没有等待队列。
#pragma once

#include <string>

#include "device/light_sensor.h"

namespace imxforge {

class Ap3216cSensor final : public ILightSensor {
  public:
    explicit Ap3216cSensor(std::string dev, double lux_coeff = 1.0);
    ~Ap3216cSensor() override;

    std::expected<void, DeviceError> open() override;
    std::expected<LightSample, DeviceError> read() override;

  private:
    std::string m_dev;
    double m_lux_coeff;
    int m_fd = -1;
};

} // namespace imxforge
