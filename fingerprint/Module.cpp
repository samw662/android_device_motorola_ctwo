/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Sits between the fingerprint service of Goodix and its library, to light the sensor.
 *
 * The service opens "fingerprint.goodix" with hw_get_module(), so ro.hardware.fingerprint.goodix
 * selects this module. It opens the original one and hands out its device with a few functions
 * replaced. Everything else, security included, stays in the original.
 */

#define LOG_TAG "fingerprint.ctwo"

#include <android-base/logging.h>
#include <dlfcn.h>
#include <hardware/fingerprint.h>
#include <hardware/hardware.h>

#include <cerrno>
#include <cstddef>
#include <memory>

#include "Panel.h"
#include "Touch.h"

namespace {

constexpr char kLibrary[] = "/vendor/lib64/hw/fingerprint.goodix.pineapple.so";

// Goodix keeps a function of its own in the first reserved slot of the standard device.
using Event = int (*)(fingerprint_device_t* dev, int event, int value);
static_assert(offsetof(fingerprint_device_t, reserved) == 0xd0 &&
                      sizeof(fingerprint_device_t) == 0xf0,
              "Does not match fingerprint.goodix");

constexpr int kFingerDown = 1;
constexpr int kFingerUp = 2;

CtwoPanel gPanel;
std::unique_ptr<Touch> gTouch;
fingerprint_device_t gOriginal;
Event gOriginalEvent;
fingerprint_notify_t gNotify;

void notify(const fingerprint_msg_t* msg) {
    if (msg->type == FINGERPRINT_ERROR) {
        gTouch->finished();
    } else if (msg->type == FINGERPRINT_AUTHENTICATED) {
        if (msg->data.authenticated.finger.fid != 0) {
            gTouch->finished();
        } else {
            gTouch->rejected();
        }
    }
    if (gNotify) gNotify(msg);
}

int setNotify(fingerprint_device_t* dev, fingerprint_notify_t callback) {
    gNotify = callback;
    return gOriginal.set_notify(dev, notify);
}

int event(fingerprint_device_t* dev, int event, int value) {
    if (event == kFingerDown) {
        gTouch->down();
    } else if (event == kFingerUp) {
        gTouch->up();
    } else {
        return gOriginalEvent(dev, event, value);
    }
    return 0;
}

int cancel(fingerprint_device_t* dev) {
    gTouch->finished();
    return gOriginal.cancel(dev);
}

int close(hw_device_t* dev) {
    gTouch.reset();
    return gOriginal.common.close(dev);
}

int open(const hw_module_t* /*module*/, const char* id, hw_device_t** out) {
    if (out == nullptr || gTouch) return -EINVAL;
    void* library = dlopen(kLibrary, RTLD_NOW);
    if (library == nullptr) {
        LOG(ERROR) << "Cannot load the Goodix library: " << dlerror();
        return -ENOENT;
    }
    auto* original = static_cast<hw_module_t*>(dlsym(library, HAL_MODULE_INFO_SYM_AS_STR));
    if (original == nullptr) {
        LOG(ERROR) << kLibrary << " is not a hardware module";
        return -EINVAL;
    }
    hw_device_t* opened = nullptr;
    if (int err = original->methods->open(original, id, &opened); err != 0) return err;

    auto* dev = reinterpret_cast<fingerprint_device_t*>(opened);
    gOriginal = *dev;
    gOriginalEvent = reinterpret_cast<Event>(dev->reserved[0]);
    if (gOriginalEvent == nullptr) {
        LOG(ERROR) << "The Goodix library does not take finger events";
        opened->close(opened);
        return -EINVAL;
    }
    gTouch = std::make_unique<Touch>(gPanel, [dev](bool down) {
        gOriginalEvent(dev, down ? kFingerDown : kFingerUp, 0);
    });
    dev->common.close = close;
    dev->set_notify = setNotify;
    dev->cancel = cancel;
    dev->reserved[0] = reinterpret_cast<void*>(event);
    *out = opened;
    return 0;
}

hw_module_methods_t gMethods = {.open = open};

}  // namespace

__attribute__((visibility("default"))) fingerprint_module_t HAL_MODULE_INFO_SYM = {
        .common =
                {
                        .tag = HARDWARE_MODULE_TAG,
                        .module_api_version = FINGERPRINT_MODULE_API_VERSION_2_1,
                        .hal_api_version = HARDWARE_HAL_API_VERSION,
                        .id = FINGERPRINT_HARDWARE_MODULE_ID,
                        .name = "ctwo fingerprint",
                        .author = "The LineageOS Project",
                        .methods = &gMethods,
                },
};
