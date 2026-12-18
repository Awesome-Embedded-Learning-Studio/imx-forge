#include "device/backend.h"

#include <cstring>

namespace imxforge {

std::optional<Backend> backend_from_args(int argc, const char *const *argv) {
    std::optional<Backend> found;
    for (int i = 1; i < argc; ++i) {
        Backend b;
        if (std::strcmp(argv[i], "--mock") == 0) {
            b = Backend::Mock;
        } else if (std::strcmp(argv[i], "--real") == 0) {
            b = Backend::Real;
        } else {
            continue;
        }
        if (found && *found != b) return std::nullopt;
        found = b;
    }
    return found.value_or(Backend::Auto);
}

} // namespace imxforge
