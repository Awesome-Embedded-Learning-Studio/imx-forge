// examples 共用的设备层: 板载外设的接口、Mock 和真机实现。
//
// 契约: 每个设备先 open() 一次, 之后反复 read() / set_xxx()。出错不抛异常,
// 用 std::expected 把 DeviceError 带回来, 界面层决定重试还是提示。
// open() 可以反复调, 真机会关掉旧句柄重开, Mock 会重置内部状态。
#pragma once

#include <expected>

namespace imxforge {

enum class DeviceError {
    NotOpen,      // 没先 open() 就 read / write
    Unavailable,  // 设备节点不存在或打不开: 板上驱动没加载, 或者电脑上根本没这设备
    Io,           // read / write 返回的字节数不对
};

inline const char *to_string(DeviceError e) {
    switch (e) {
    case DeviceError::NotOpen: return "not open";
    case DeviceError::Unavailable: return "device unavailable";
    case DeviceError::Io: return "io error";
    }
    return "unknown";
}

} // namespace imxforge
