#include "device/factory.h"

#include "device/mock/mock_beeper.h"
#include "device/mock/mock_imu.h"
#include "device/mock/mock_light_sensor.h"

#ifdef IMXFORGE_HAS_REAL
#include <unistd.h>

#include "device/real/ap3216c.h"
#include "device/real/beep.h"
#include "device/real/icm20608.h"
#endif

namespace imxforge {

namespace {

// Auto 在这里解析: 节点在就真机, 不在 Mock。显式 Real 不探测, 交给 open() 报 Unavailable。
// 没有真机后端的平台 (Windows) 一律 Mock。
Backend resolve(Backend b, const char *dev) {
#ifdef IMXFORGE_HAS_REAL
    if (b == Backend::Auto) return ::access(dev, F_OK) == 0 ? Backend::Real : Backend::Mock;
    return b;
#else
    (void)dev;
    return Backend::Mock;
#endif
}

} // namespace

DeviceHandle<ILightSensor> make_light_sensor(Backend b, const LightSensorOptions &opt) {
    const Backend r = resolve(b, opt.dev.c_str());
#ifdef IMXFORGE_HAS_REAL
    if (r == Backend::Real) return {std::make_unique<Ap3216cSensor>(opt.dev, opt.lux_coeff), r};
#else
    (void)opt;
#endif
    return {std::make_unique<MockLightSensor>(), Backend::Mock};
}

DeviceHandle<IImu> make_imu(Backend b, const ImuOptions &opt) {
    const Backend r = resolve(b, opt.dev.c_str());
#ifdef IMXFORGE_HAS_REAL
    if (r == Backend::Real) return {std::make_unique<Icm20608>(opt.dev), r};
#else
    (void)opt;
#endif
    return {std::make_unique<MockImu>(), Backend::Mock};
}

DeviceHandle<IBeeper> make_beeper(Backend b, const BeeperOptions &opt) {
    const Backend r = resolve(b, opt.dev.c_str());
#ifdef IMXFORGE_HAS_REAL
    if (r == Backend::Real) return {std::make_unique<Beep>(opt.dev), r};
#else
    (void)opt;
#endif
    return {std::make_unique<MockBeeper>(), Backend::Mock};
}

} // namespace imxforge
