// 蜂鸣器真机后端, 桥接 /dev/beep 字符设备 (教程 04 章的驱动, driver/15_tutorial_beep)。
//
// 驱动 write 的契约: 只收 1 个字节, 按数值比较, 0x00 响、0x01 停, 其他值回 -EINVAL。
// 是数字 0 / 1 不是字符 '0' / '1'。echo 会多带一个换行变成 2 字节, 驱动也回 -EINVAL,
// 所以这里用 ::write 写单字节。ON 是拉低、OFF 是拉高, 板上蜂鸣器是低电平有效。
#pragma once

#include <string>

#include "device/beeper.h"

namespace imxforge {

class Beep final : public IBeeper {
  public:
    explicit Beep(std::string dev);
    ~Beep() override;

    std::expected<void, DeviceError> open() override;
    std::expected<void, DeviceError> set_on(bool on) override;

  private:
    std::string m_dev;
    int m_fd = -1;
};

} // namespace imxforge
