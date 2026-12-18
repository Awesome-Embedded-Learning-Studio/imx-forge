#include "device/mock/mock_light_sensor.h"

#include <algorithm>

namespace imxforge {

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

void MockLightSensor::set_phase(double phase) { m_phase = phase; }

void MockLightSensor::set_near(bool near) { m_near = near; }

int MockLightSensor::rand_range(int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(m_rng);
}

} // namespace imxforge
