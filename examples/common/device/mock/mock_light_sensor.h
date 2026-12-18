// 光照传感器的 Mock。数据是合成的, 界面通过 set_phase / set_near 两个口"演"传感器。
//
// 契约跟真机一致: open() 之前 read() 返回 NotOpen, 这样电脑上也能试界面的重试路径。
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
