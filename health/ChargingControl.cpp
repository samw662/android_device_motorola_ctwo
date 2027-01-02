/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "health-ctwo"

#include "ChargingControl.h"

#include <aidl/vendor/lineage/health/ChargingControlSupportedMode.h>
#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

#include <algorithm>
#include <string>

namespace aidl::vendor::lineage::health {

namespace {

constexpr char kUpperLimit[] = "/sys/module/qpnp_adaptive_charge/parameters/upper_limit";
constexpr char kLowerLimit[] = "/sys/module/qpnp_adaptive_charge/parameters/lower_limit";
constexpr char kCapacity[] = "/sys/class/power_supply/battery/capacity";

constexpr int kOff = -1;
constexpr int kFull = 100;

bool readInt(const char* path, int* value) {
    std::string content;
    return android::base::ReadFileToString(path, &content) &&
           android::base::ParseInt(android::base::Trim(content), value);
}

bool writeInt(const char* path, int value) {
    if (android::base::WriteStringToFile(std::to_string(value), path)) return true;
    PLOG(ERROR) << "Failed to write " << value << " to " << path;
    return false;
}

ndk::ScopedAStatus unsupported() {
    return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

}  // namespace

ChargingControl::ChargingControl() : mLimit(kFull) {
    int upper;
    if (readInt(kUpperLimit, &upper) && upper > 0) mLimit = upper;
}

ndk::ScopedAStatus ChargingControl::getChargingEnabled(bool* /* _aidl_return */) {
    return unsupported();
}

ndk::ScopedAStatus ChargingControl::setChargingEnabled(bool /* enabled */) {
    return unsupported();
}

ndk::ScopedAStatus ChargingControl::setChargingDeadline(int64_t /* deadline */) {
    return unsupported();
}

ndk::ScopedAStatus ChargingControl::getChargingDeadline(int64_t* /* _aidl_return */) {
    return unsupported();
}

ndk::ScopedAStatus ChargingControl::getSupportedMode(int* _aidl_return) {
    *_aidl_return = static_cast<int>(ChargingControlSupportedMode::LIMIT) |
                    static_cast<int>(ChargingControlSupportedMode::BYPASS);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus ChargingControl::getChargingLimit(ChargingLimitInfo* _aidl_return) {
    std::lock_guard lock(mLock);
    _aidl_return->max = mLimit;
    _aidl_return->min = mLimit == kFull ? 0 : mLimit - 1;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus ChargingControl::setChargingLimit(const ChargingLimitInfo& limit) {
    if (limit.max < 1 || limit.max > kFull) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }

    std::lock_guard lock(mLock);

    // Never pass the lower limit on. With both limits set, the module suspends the charger input
    // at the upper one and drains the battery down to the lower one: 0% once the limit is off.
    // Without it, the module holds the battery at the upper limit and runs from the charger.
    if (!writeInt(kLowerLimit, kOff)) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
    }

    int upper = kOff;
    if (limit.max < kFull) {
        upper = limit.max;
        // Above the limit the module also suspends the input, which looks like an unplugged
        // charger and makes the framework start over. Hold the current level instead.
        int capacity;
        if (readInt(kCapacity, &capacity)) upper = std::clamp(capacity, upper, kFull);
    }
    if (!writeInt(kUpperLimit, upper)) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
    }

    mLimit = limit.max;
    LOG(INFO) << "Charge limit " << limit.max << ", module holds at " << upper;
    return ndk::ScopedAStatus::ok();
}

binder_status_t ChargingControl::dump(int fd, const char** /* args */, uint32_t /* numArgs */) {
    std::lock_guard lock(mLock);
    int upper = 0, lower = 0, capacity = 0;
    readInt(kUpperLimit, &upper);
    readInt(kLowerLimit, &lower);
    readInt(kCapacity, &capacity);
    dprintf(fd, "limit: %d\nmodule upper: %d lower: %d\ncapacity: %d\n", mLimit, upper, lower,
            capacity);
    return STATUS_OK;
}

}  // namespace aidl::vendor::lineage::health
