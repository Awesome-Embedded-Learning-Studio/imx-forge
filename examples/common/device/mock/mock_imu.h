// 六轴的 Mock。界面用 set_tilt 告诉它板子现在歪成什么样, read() 按重力分量算出
// 三轴加速度, 倾角公式反着推一遍:
//
//   pitch = atan2(-ax, √(ay² + az²)),  roll = atan2(ay, az)
//
// 所以给定 pitch / roll, 加速度就是
//
//   ax = -sin(pitch),  ay = sin(roll)·cos(pitch),  az = cos(roll)·cos(pitch)
//
// 两边互逆, 界面拿 read() 的结果算回倾角, 得到的就是 set_tilt 设的值。
//
// 还有一样: 自动晃动。开了之后每次 read() 按一段脚本推进时间, 倾角像有人拿着板子
// 慢慢摇, 周期性地歪过报警线。电脑上一开屏就能看到气泡在游、蜂鸣器在响, 不用先去拖。
#pragma once

#include <random>

#include "device/imu.h"

namespace imxforge {

class MockImu final : public IImu {
  public:
    std::expected<void, DeviceError> open() override;
    std::expected<ImuSample, DeviceError> read() override;

    // 注入口, 只在 Mock 下有意义
    void set_tilt(double pitch_deg, double roll_deg);  // 板子此刻的俯仰 / 横滚
    void set_shake(bool shake);                        // 开了就在读数上叠抖动, 试滤波和去抖

    // 自动晃动: 开了倾角由脚本给, set_tilt 不生效。界面想接管时关掉它,
    // 倾角停在脚本最后的位置, 不会跳。
    void set_demo_motion(bool on) { m_demo = on; }
    void set_demo_dt(double seconds) { m_demo_dt = seconds; }  // 两次 read() 的间隔, 默认 50ms

  private:
    float noise(float amp);
    void advance_demo();

    bool m_open = false;
    double m_pitch = 0.0;
    double m_roll = 0.0;
    bool m_shake = false;
    bool m_demo = false;
    double m_demo_t = 0.0;
    double m_demo_dt = 0.05;
    std::mt19937 m_rng{std::random_device{}()};
    std::uniform_real_distribution<float> m_unit{-1.0f, 1.0f};
};

} // namespace imxforge
