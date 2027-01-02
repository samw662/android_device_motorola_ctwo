/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "health-ctwo"

#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#include "ChargingControl.h"

using aidl::vendor::lineage::health::ChargingControl;

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    auto control = ndk::SharedRefBase::make<ChargingControl>();
    const std::string instance = std::string(ChargingControl::descriptor) + "/default";
    CHECK_EQ(STATUS_OK, AServiceManager_addService(control->asBinder().get(), instance.c_str()));
    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
