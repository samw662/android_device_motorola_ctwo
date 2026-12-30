// SPDX-License-Identifier: Apache-2.0
#include "Fmax.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android-base/strings.h>
#include <android-base/unique_fd.h>
#include <fcntl.h>
#include <unistd.h>

namespace {
constexpr char kNode[] = "/proc/sys/walt/sched_fmax_cap";
constexpr char kBaseline[] = "vendor.ctwo.fmax.base";

struct WALT {
    bool read(ctwo::Limits& out) {
        std::string text;
        return android::base::ReadFileToString(kNode, &text) && ctwo::parse(text, out);
    }
    bool write(const std::string& value) {
        // One complete sysctl write. Never create, truncate or unlink the node.
        android::base::unique_fd fd(open(kNode, O_WRONLY | O_CLOEXEC | O_NOFOLLOW));
        return fd.ok() && TEMP_FAILURE_RETRY(::write(fd.get(), value.data(), value.size())) ==
                                  static_cast<ssize_t>(value.size());
    }
    bool waltActive() {
        for (const auto* cpu : {"0", "3", "7"}) {
            std::string governor;
            const std::string path = std::string("/sys/devices/system/cpu/cpufreq/policy") +
                                     cpu + "/scaling_governor";
            if (!android::base::ReadFileToString(path, &governor) ||
                android::base::Trim(governor) != "walt") return false;
        }
        return true;
    }
    bool save(const std::string& value) { return android::base::SetProperty(kBaseline, value); }
    std::string saved() { return android::base::GetProperty(kBaseline, ""); }
};
}  // namespace

int main(int argc, char** argv) {
    WALT device;
    if (argc != 2 || !ctwo::apply(device, argv[1])) {
        LOG(WARNING) << "Smart FMAX request skipped or verification failed";
        return 1;
    }
    return 0;
}
