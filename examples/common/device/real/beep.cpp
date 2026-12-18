#include "device/real/beep.h"

#include <fcntl.h>
#include <unistd.h>

namespace imxforge {

Beep::Beep(std::string dev) : m_dev(std::move(dev)) {}

Beep::~Beep() {
    if (m_fd >= 0) {
        const char off = '\x01';
        const ssize_t n = ::write(m_fd, &off, 1);  // 退出前静音, 别让蜂鸣器一直响
        (void)n;
        ::close(m_fd);
    }
}

std::expected<void, DeviceError> Beep::open() {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
    m_fd = ::open(m_dev.c_str(), O_WRONLY);
    if (m_fd < 0) return std::unexpected{DeviceError::Unavailable};
    return {};
}

std::expected<void, DeviceError> Beep::set_on(bool on) {
    if (m_fd < 0) return std::unexpected{DeviceError::NotOpen};

    // 驱动 (15_tutorial_beep) 比的是字节值: BEEP_ON = 0, BEEP_OFF = 1, 是数字不是字符。
    // 写 '0' (0x30) 会被当成非法值回 -EINVAL。教程 04 章的测试说明曾经写成字符, 2026-12-18 按源码改正。
    const char cmd = on ? '\x00' : '\x01';
    if (::write(m_fd, &cmd, 1) != 1) return std::unexpected{DeviceError::Io};
    return {};
}

} // namespace imxforge
