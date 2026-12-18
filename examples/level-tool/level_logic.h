// 水平仪的核心算法, 不依赖 Qt, 可以单独测。
//
// 一帧进来做四件事: 加速度算倾角 → 指数平滑 → 减校准零点 → 带回差判报警。
// 界面每个采样周期 push 一次, 然后读 tilt() 和 alarming()。
#pragma once

#include <algorithm>
#include <cmath>

#include "device/imu.h"

namespace level {

struct Tilt {
    double pitch;  // 度
    double roll;   // 度
};

class LevelLogic {
  public:
    // alpha 越大越跟手、越抖。0.3 配 50ms 采样, 手抖压掉大半, 气泡还是跟着走。
    void set_smoothing(double alpha) { m_alpha = std::clamp(alpha, 0.0, 1.0); }
    void set_threshold_deg(double deg) { m_threshold = std::max(deg, 0.1); }
    // 回差: 过线开始响, 要回到线下这么多才停, 临界点不会滴滴答答。
    void set_hysteresis_deg(double deg) { m_hysteresis = std::clamp(deg, 0.0, 5.0); }
    void set_zero(Tilt zero) { m_zero = zero; }
    Tilt zero() const { return m_zero; }

    // 喂一帧。第一次 push 直接以它起步, 不从 0 慢慢爬。
    void push(const imxforge::ImuSample &s) {
        const imxforge::Tilt raw = imxforge::tilt_from(s);
        if (!m_primed) {
            m_smoothed = {raw.pitch_deg, raw.roll_deg};
            m_primed = true;
        } else {
            m_smoothed.pitch = m_alpha * raw.pitch_deg + (1.0 - m_alpha) * m_smoothed.pitch;
            m_smoothed.roll = m_alpha * raw.roll_deg + (1.0 - m_alpha) * m_smoothed.roll;
        }
        update_alarm();
    }

    // 校准: 把当前平滑后的倾角记成零点。之后 tilt() 就是相对这个姿态的偏差。
    void calibrate() { m_zero = m_smoothed; }
    void clear_calibration() { m_zero = {0.0, 0.0}; }

    Tilt raw() const { return m_smoothed; }                  // 平滑后、减零点前
    Tilt tilt() const { return {m_smoothed.pitch - m_zero.pitch, m_smoothed.roll - m_zero.roll}; }
    bool alarming() const { return m_alarming; }
    double threshold_deg() const { return m_threshold; }

    // 清掉平滑状态和报警, 零点留着。换设备或重开后端之后调。
    void reset() {
        m_primed = false;
        m_alarming = false;
    }

  private:
    void update_alarm() {
        const Tilt t = tilt();
        const double mag = std::max(std::abs(t.pitch), std::abs(t.roll));
        if (!m_alarming && mag > m_threshold) {
            m_alarming = true;
        } else if (m_alarming && mag < m_threshold - m_hysteresis) {
            m_alarming = false;
        }
    }

    double m_alpha = 0.3;
    double m_threshold = 5.0;
    double m_hysteresis = 0.5;
    Tilt m_zero{0.0, 0.0};
    Tilt m_smoothed{0.0, 0.0};
    bool m_primed = false;
    bool m_alarming = false;
};

} // namespace level
