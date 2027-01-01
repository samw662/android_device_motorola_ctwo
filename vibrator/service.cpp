/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vibrator-ctwo"

#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>

#include "Vibrator.h"

using aidl::android::hardware::vibrator::Vibrator;

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    auto vibrator = ndk::SharedRefBase::make<Vibrator>();
    if (!vibrator->isReady()) return EXIT_FAILURE;  // init restarts the service.
    const std::string instance = std::string(Vibrator::descriptor) + "/default";
    CHECK_EQ(STATUS_OK, AServiceManager_addService(vibrator->asBinder().get(), instance.c_str()));
    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
