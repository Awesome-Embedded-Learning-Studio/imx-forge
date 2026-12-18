// ICM-20608 真机后端, 桥接 /dev/icm20608 字符设备 (教程 09 章)。
//
// 驱动 read 的契约: 一次读 7 个 signed int = {gx, gy, gz, ax, ay, az, temp}, 全是原始值。
// 换算除数由芯片实际生效的量程决定, 这块板上陀螺仪 ±2000°/s 对应 16.4,
// 加速度停在默认 ±2g 对应 16384 (驱动 reginit 写的 ±16g 没生效, 教程 09 章有记录)。
#pragma once

#include <string>

#include "device/imu.h"

namespace imxforge {

class Icm20608 final : public IImu {
  public:
    explicit Icm20608(std::string dev);
    ~Icm20608() override;

    std::expected<void, DeviceError> open() override;
    std::expected<ImuSample, DeviceError> read() override;

  private:
    std::string m_dev;
    int m_fd = -1;
};

} // namespace imxforge
