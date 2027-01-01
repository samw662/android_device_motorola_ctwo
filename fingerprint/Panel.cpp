/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "fingerprint.ctwo"

#include "Panel.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android/binder_auto_utils.h>
#include <android/binder_ibinder.h>
#include <android/binder_manager.h>

namespace {

constexpr char kPanelState[] = "/sys/class/drm/card0-DSI-1/dpms";

// The service only ships as a prebuilt, without its AIDL. setMode is its transaction 5: it takes
// an int64 mode and returns an int32 result.
constexpr char kDescriptor[] = "com.motorola.hardware.display.panel.IDisplayPanel";
constexpr char kInstance[] = "com.motorola.hardware.display.panel.IDisplayPanel/default";
constexpr transaction_code_t kSetMode = 5;
constexpr int64_t kModeNormal = 0;
constexpr int64_t kModeFingerprint = 4;

// Used only to talk to the service. Nothing is ever served from this side.
AIBinder_Class* panelClass() {
    static AIBinder_Class* clazz = AIBinder_Class_define(
            kDescriptor, [](void*) -> void* { return nullptr; }, [](void*) {},
            [](AIBinder*, transaction_code_t, const AParcel*, AParcel*) -> binder_status_t {
                return STATUS_UNKNOWN_TRANSACTION;
            });
    return clazz;
}

}  // namespace

bool CtwoPanel::isOn() {
    std::string state;
    if (!android::base::ReadFileToString(kPanelState, &state)) {
        PLOG(ERROR) << "Cannot read " << kPanelState;
        return true;
    }
    return state.rfind("Off", 0) != 0;
}

bool CtwoPanel::light(bool on) {
    ndk::SpAIBinder panel(AServiceManager_checkService(kInstance));
    if (panel.get() == nullptr || !AIBinder_associateClass(panel.get(), panelClass())) {
        LOG(ERROR) << "Display panel service not available";
        return false;
    }
    ndk::ScopedAParcel in, out;
    binder_status_t status = AIBinder_prepareTransaction(panel.get(), in.getR());
    if (status == STATUS_OK) {
        status = AParcel_writeInt64(in.get(), on ? kModeFingerprint : kModeNormal);
    }
    if (status == STATUS_OK) {
        status = AIBinder_transact(panel.get(), kSetMode, in.getR(), out.getR(), 0);
    }
    ndk::ScopedAStatus reply;
    if (status == STATUS_OK) status = AParcel_readStatusHeader(out.get(), reply.getR());
    int32_t result = -1;
    if (status == STATUS_OK && reply.isOk()) status = AParcel_readInt32(out.get(), &result);
    if (status != STATUS_OK || !reply.isOk() || result != 0) {
        LOG(ERROR) << "Local HBM " << on << " failed: status " << status << ", result " << result;
        return false;
    }
    return true;
}
