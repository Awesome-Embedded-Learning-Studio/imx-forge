// 设备工厂。项目只跟这个头文件打交道, 不直接 include Mock 或真机类。
//
//   auto h = imxforge::make_light_sensor(backend, {.lux_coeff = 0.37});
//   h.device->open();
//   h.resolved   // Auto 解析之后真正用的后端, 界面据此画 MOCK 角标
//
// Auto: 设备节点在就用真机, 不在退回 Mock。
// Real: 板上没这个平台 (Windows) 时退回 Mock, resolved 如实写 Mock。
// 选项结构只影响真机后端, Mock 不看。
#pragma once

#include <memory>

#include "device/backend.h"
#include "device/beeper.h"
#include "device/imu.h"
#include "device/light_sensor.h"

namespace imxforge {

template <typename Interface>
struct DeviceHandle {
    std::unique_ptr<Interface> device;
    Backend resolved;
};

DeviceHandle<ILightSensor> make_light_sensor(Backend b, const LightSensorOptions &opt = {});
DeviceHandle<IImu> make_imu(Backend b, const ImuOptions &opt = {});
DeviceHandle<IBeeper> make_beeper(Backend b, const BeeperOptions &opt = {});

} // namespace imxforge
