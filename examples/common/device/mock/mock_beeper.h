// 蜂鸣器的 Mock。不出声, 只记开关状态。level-tool 的指示灯用的是主窗口自己记的命令值,
// 没有读这里的 is_on(), 想让灯直接反映 Mock 状态的界面可以用它。
#pragma once

#include "device/beeper.h"

namespace imxforge {

class MockBeeper final : public IBeeper {
  public:
    std::expected<void, DeviceError> open() override;
    std::expected<void, DeviceError> set_on(bool on) override;

    bool is_on() const { return m_on; }

  private:
    bool m_open = false;
    bool m_on = false;
};

} // namespace imxforge
