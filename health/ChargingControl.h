/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/vendor/lineage/health/BnChargingControl.h>

#include <mutex>

namespace aidl::vendor::lineage::health {

// Charge limit on top of Motorola's qpnp_adaptive_charge module.
class ChargingControl : public BnChargingControl {
  public:
    ChargingControl();

    ndk::ScopedAStatus getChargingEnabled(bool* _aidl_return) override;
    ndk::ScopedAStatus setChargingEnabled(bool enabled) override;
    ndk::ScopedAStatus setChargingDeadline(int64_t deadline) override;
    ndk::ScopedAStatus getSupportedMode(int* _aidl_return) override;
    ndk::ScopedAStatus getChargingDeadline(int64_t* _aidl_return) override;
    ndk::ScopedAStatus getChargingLimit(ChargingLimitInfo* _aidl_return) override;
    ndk::ScopedAStatus setChargingLimit(const ChargingLimitInfo& limit) override;
    binder_status_t dump(int fd, const char** args, uint32_t numArgs) override;

  private:
    std::mutex mLock;
    int mLimit;
};

}  // namespace aidl::vendor::lineage::health
