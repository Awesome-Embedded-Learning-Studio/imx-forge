#include "device/real/ap3216c.h"

#include <fcntl.h>
#include <unistd.h>

namespace imxforge {

Ap3216cSensor::Ap3216cSensor(std::string dev, double lux_coeff)
    : m_dev(std::move(dev)), m_lux_coeff(lux_coeff) {}
Ap3216cSensor::~Ap3216cSensor() {
    if (m_fd >= 0) ::close(m_fd);
}

std::expected<void, DeviceError> Ap3216cSensor::open() {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
    m_fd = ::open(m_dev.c_str(), O_RDWR);
    if (m_fd < 0) return std::unexpected{DeviceError::Unavailable};
    return {};
}

std::expected<LightSample, DeviceError> Ap3216cSensor::read() {
    if (m_fd < 0) return std::unexpected{DeviceError::NotOpen};

    unsigned short db[3] = {0, 0, 0};  // {ir, als, ps}, 与驱动 copy_to_user 顺序一致
    const ssize_t n = ::read(m_fd, db, sizeof(db));
    if (n != static_cast<ssize_t>(sizeof(db))) return std::unexpected{DeviceError::Io};

    return LightSample{
        .lux = db[1] * m_lux_coeff,       // als → lux
        .ps = static_cast<int>(db[2]),    // ps 原始值直传, 不换算
    };
}

} // namespace imxforge
