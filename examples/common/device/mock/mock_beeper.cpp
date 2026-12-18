#include "device/mock/mock_beeper.h"

namespace imxforge {

std::expected<void, DeviceError> MockBeeper::open() {
    m_open = true;
    m_on = false;
    return {};
}

std::expected<void, DeviceError> MockBeeper::set_on(bool on) {
    if (!m_open) return std::unexpected{DeviceError::NotOpen};
    m_on = on;
    return {};
}

} // namespace imxforge
