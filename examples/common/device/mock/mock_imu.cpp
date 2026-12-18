#include "device/mock/mock_imu.h"

#include <cmath>

namespace imxforge {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRadPerDeg = kPi / 180.0;
constexpr double kTwoPi = 2.0 * kPi;
} // namespace

std::expected<void, DeviceError> MockImu::open() {
    m_open = true;
    m_rng.seed(std::random_device{}());
    return {};
}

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

void MockImu::set_tilt(double pitch_deg, double roll_deg) {
    m_pitch = pitch_deg;
    m_roll = roll_deg;
}

void MockImu::set_shake(bool shake) { m_shake = shake; }

// 脚本: 每个轴两个不成整数比的正弦叠起来, 看着不像机械循环。
// 俯仰峰值约 ±9.5°, 横滚约 ±7.5°, 对 5° 的默认报警线来说每十来秒会出圈一两次。
void MockImu::advance_demo() {
    m_demo_t += m_demo_dt;
    const double t = m_demo_t;
    m_pitch = 7.0 * std::sin(kTwoPi * t / 9.0) + 2.5 * std::sin(kTwoPi * t / 2.9 + 0.8);
    m_roll = 5.0 * std::sin(kTwoPi * t / 13.0 + 1.9) + 2.5 * std::sin(kTwoPi * t / 3.7);
}

float MockImu::noise(float amp) { return m_unit(m_rng) * amp; }

} // namespace imxforge
