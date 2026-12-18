// 蜂鸣器。板上是 GPIO 直推的有源蜂鸣器, 驱动在教程 04 章。
#pragma once

#include <expected>
#include <string>

#include "device/device.h"

namespace imxforge {

// 造真机后端时的选项。Mock 不看这些。
struct BeeperOptions {
    std::string dev = "/dev/beep";  // 设备节点
};

class IBeeper {
  public:
    virtual ~IBeeper() = default;

    virtual std::expected<void, DeviceError> open() = 0;
    virtual std::expected<void, DeviceError> set_on(bool on) = 0;
};

} // namespace imxforge
