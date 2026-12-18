#include "device/real/icm20608.h"

#include <fcntl.h>
#include <unistd.h>

namespace imxforge {

namespace {
constexpr float kGyroPerDegS = 16.4f;    // ±2000 °/s 量程
constexpr float kAccelPerG = 16384.0f;   // ±2 g 量程 (板上实际生效的)
} // namespace

Icm20608::Icm20608(std::string dev) : m_dev(std::move(dev)) {}

Icm20608::~Icm20608() {
    if (m_fd >= 0) ::close(m_fd);
}

std::expected<void, DeviceError> Icm20608::open() {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
    m_fd = ::open(m_dev.c_str(), O_RDWR);
    if (m_fd < 0) return std::unexpected{DeviceError::Unavailable};
    return {};
}

std::expected<ImuSample, DeviceError> Icm20608::read() {
    if (m_fd < 0) return std::unexpected{DeviceError::NotOpen};

    int32_t raw[7] = {};
    const ssize_t n = ::read(m_fd, raw, sizeof(raw));
    if (n != static_cast<ssize_t>(sizeof(raw))) return std::unexpected{DeviceError::Io};

    const auto gyro = [&](int i) { return float(raw[i]) / kGyroPerDegS; };
    const auto acc = [&](int i) { return float(raw[i]) / kAccelPerG; };
    return ImuSample{
        .ax = acc(3),
        .ay = acc(4),
        .az = acc(5),
        .gx = gyro(0),
        .gy = gyro(1),
        .gz = gyro(2),
        .temp = (float(raw[6]) - 25.0f) / 326.8f + 25.0f,
    };
}

} // namespace imxforge
