// 后端选择: --mock 强制模拟, --real 强制真设备, 不给就 Auto。
// Auto 的意思是设备节点在就用真的, 不在退回 Mock, 界面上要画角标提醒。
#pragma once

#include <optional>

namespace imxforge {

enum class Backend { Auto, Mock, Real };

constexpr const char *backend_name(Backend b) {
    switch (b) {
    case Backend::Auto: return "auto";
    case Backend::Mock: return "mock";
    case Backend::Real: return "real";
    }
    return "?";
}

// 从 argv 里找 --mock / --real。两个都给返回 nullopt, 调用方报用法退出。
// 不动 argv, Qt 自己的参数照样往下传。
std::optional<Backend> backend_from_args(int argc, const char *const *argv);

} // namespace imxforge
