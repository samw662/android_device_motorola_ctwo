// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <sstream>
#include <string>

namespace ctwo {
using Limits = std::array<int, 3>;
constexpr int kUncapped = 2147483647;
constexpr Limits kDefault = {kUncapped, kUncapped, kUncapped};
constexpr Limits kStock = {1708800, 2707200, kUncapped};
constexpr Limits kSmart = {1708800, 2361600, 2457600};
constexpr Limits kExtreme = {1478400, 1920000, 2150400};

// WALT reads up to MAX_CLUSTERS but expects exactly three values on ctwo.
inline bool parse(const std::string& text, Limits& out) {
    std::istringstream in(text);
    for (auto& n : out) {
        if (!(in >> n) || n <= 0) return false;
    }
    std::string extra;
    if (!(in >> extra)) return true;
    return extra == "2147483647" && !(in >> extra);
}

inline std::string format(const Limits& values) {
    return std::to_string(values[0]) + " " + std::to_string(values[1]) + " " +
           std::to_string(values[2]);
}

template <typename Device>
bool apply(Device& device, const std::string& mode) {
    if (mode != "0" && mode != "1" && mode != "2") return false;
    Limits before;
    if (!device.read(before)) return false;
    const bool normal = before == kDefault || before == kStock;
    if (!normal && before != kSmart && before != kExtreme) return false;
    if (mode == "0" && normal) return true;
    if (mode != "0" && !device.waltActive()) return false;

    // Keep the boot-specific baseline only in a volatile vendor property.
    // Do not claim another writer's limits when there is no saved baseline.
    Limits baseline = before;
    if (normal) {
        if (!device.save(format(before))) return false;
    } else if (!parse(device.saved(), baseline) ||
               (baseline != kDefault && baseline != kStock)) {
        return false;
    }
    const auto& target = mode == "0" ? baseline : mode == "1" ? kSmart : kExtreme;
    if (before == target) return true;
    Limits current;
    return device.read(current) && current == before && device.write(format(target)) &&
           device.read(current) && current == target;
}
}  // namespace ctwo
