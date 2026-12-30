#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# Native display
TARGET_SCREEN_WIDTH := 1220
TARGET_SCREEN_HEIGHT := 2712
TARGET_SCREEN_DENSITY := 450

# Resource density selection
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := 450dpi
PRODUCT_AAPT_PREBUILT_DPI := xxxhdpi xxhdpi xhdpi hdpi

# Original shipping API level (Android 14)
BOARD_SHIPPING_API_LEVEL := 34
PRODUCT_SHIPPING_API_LEVEL := $(BOARD_SHIPPING_API_LEVEL)

# Inherit from motorola sm8635-common
$(call inherit-product, device/motorola/sm8635-common/common.mk)

# Sensors exposed by the CTWO sensor HAL.
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.sensor.gyroscope.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.gyroscope.xml \
    frameworks/native/data/etc/android.hardware.sensor.light.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.light.xml \
    frameworks/native/data/etc/android.hardware.sensor.proximity.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.proximity.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepcounter.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.stepcounter.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepdetector.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.stepdetector.xml

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += device/motorola/ctwo

# The stock SDM extension uses the raw-pointer CWB layout.
$(call soong_config_set_bool,qtidisplay,legacy_cwb_config,true)

# Verified stock boot SKU variant
PRODUCT_PACKAGES += sku.uw.prop

# UWB is present only on these stock ODM hardware SKUs.
$(foreach sku,dneu neu,\
    $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.uwb.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_$(sku)/android.hardware.uwb.xml))

# Stock ST embedded secure element features for each ODM hardware SKU.
$(foreach sku,dne dneu ne neu,\
    $(foreach feature,android.hardware.nfc.ese android.hardware.se.omapi.ese,\
        $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/$(feature).xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_$(sku)/$(feature).xml)))

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.se.omapi.uicc.xml

# Stock fingerprint and NFC feature permissions. The eSE and UWB permissions
# are selected separately through the ODM SKU.
$(foreach feature,android.hardware.fingerprint android.hardware.nfc android.hardware.nfc.hce android.hardware.nfc.hcef android.hardware.nfc.uicc com.android.nfc_extras,\
    $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/$(feature).xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/$(feature).xml))

# The ODM SKU directory is only the mount point for the selected feature XML.
# Actual eUICC support comes from the factory UTAG, independent of the ODM SKU.
$(foreach sku,dne dneu ne neu,\
    $(eval PRODUCT_COPY_FILES += \
        device/motorola/ctwo/configs/euicc/empty.xml:$(TARGET_COPY_OUT_ODM)/etc/sysconfig/sku_$(sku)/ctwo-euicc.xml))

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/euicc/empty.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-euicc/false-false/ctwo-euicc.xml \
    device/motorola/ctwo/configs/euicc/empty.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-euicc/false-true/ctwo-euicc.xml \
    frameworks/native/data/etc/android.hardware.telephony.euicc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-euicc/true-false/ctwo-euicc.xml \
    frameworks/native/data/etc/android.hardware.telephony.euicc.mep.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-euicc/true-true/ctwo-euicc.xml \
    device/motorola/ctwo/props/product-sku.uw.prop:$(TARGET_COPY_OUT_PRODUCT)/etc/motorola/props/sku.uw.prop

# AIDL provider wrapping the stock HIDL sensor sub-HALs.
PRODUCT_PACKAGES += \
    android.hardware.sensors-service.multihal \
    sensors.dynamic_sensor_hal

# Curved edge touch rejection
PRODUCT_PACKAGES += EdgeTouch

# Device initialization
PRODUCT_PACKAGES += init.ctwo.rc init.ctwo.euicc.sh init.ctwo.cpufreq.sh

ifeq ($(TARGET_BUILD_VARIANT),userdebug)
PRODUCT_PACKAGES += adb_root
# Local public key for authenticated userdebug ADB.
PRODUCT_ADB_KEYS := $(wildcard device/motorola/ctwo/adbkey.local.pub)

PRODUCT_PRODUCT_PROPERTIES += \
    dalvik.vm.heapgrowthlimit=256m \
    dalvik.vm.heapsize=512m

PRODUCT_SYSTEM_PROPERTIES += \
    persist.sys.usb.config?=adb \
    ro.logd.kernel=true
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/init.ctwo.usb-role.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.ctwo.usb-role.rc \
    device/motorola/ctwo/init/init.ctwo.early-usb.rc:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/init/init.ctwo.early-usb.rc
endif

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/ueventd.ctwo.rc:$(TARGET_COPY_OUT_ODM)/etc/ueventd.rc \
    device/motorola/ctwo/init/qspa_ctwo.rc:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/init/qspa_ctwo.rc

# Health HAL and off-mode charging assets.
PRODUCT_PACKAGES += \
    android.hardware.health-service.qti \
    charger_res_images_vendor

PRODUCT_PACKAGES += \
    android.hardware.light-service.lineage \
    android.hardware.power-service.lineage-libperfmgr \
    android.hardware.thermal-service.qti \
    libperfmgr.vendor \
    pixel-power-ext-V1-ndk.vendor \
    vendor.qti.hardware.memtrack-service

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/powerhint.json:$(TARGET_COPY_OUT_VENDOR)/etc/powerhint.json
PRODUCT_SOONG_NAMESPACES += \
    hardware/google/interfaces \
    hardware/google/pixel/power-libperfmgr \
    hardware/lineage/interfaces/power-libperfmgr

# USB tethering uses Qualcomm GSI RNDIS and kernel NCM.
PRODUCT_PACKAGES += \
    android.hardware.usb-service.qti \
    android.hardware.usb.gadget-service.qti

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/init.ctwo.usb.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.ctwo.usb.rc \
    device/motorola/ctwo/configs/usb/usb_compositions.conf:$(TARGET_COPY_OUT_ODM)/etc/usb_compositions.conf

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/init.recovery.qcom.rc:recovery/root/init.recovery.qcom.rc

PRODUCT_PACKAGES += android.hardware.fastboot-service.example_recovery

# Thales VINTF and feature XML share a single factory-selected mount.
PRODUCT_PACKAGES += ctwo_thales_vintf ctwo_thales_permissions_link \
    ctwo_nfc_st_config_link ctwo_nfc_felica_config_link
PRODUCT_COPY_FILES += \
    vendor/motorola/ctwo/proprietary/vendor/etc/ctwo-thales/false/nfc.conf:$(TARGET_COPY_OUT_VENDOR)/etc/libnfc-nci.conf \
    device/motorola/ctwo/configs/thales/manifest.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/false/manifest.xml \
    device/motorola/ctwo/configs/thales/permissions.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/false/permissions.xml \
    device/motorola/ctwo/configs/thales/empty-manifest.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/true/manifest.xml \
    device/motorola/ctwo/configs/thales/../euicc/empty.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/true/permissions.xml \
    device/motorola/ctwo/configs/thales/empty-manifest.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/active/manifest.xml \
    device/motorola/ctwo/configs/thales/../euicc/empty.xml:$(TARGET_COPY_OUT_VENDOR)/etc/ctwo-thales/active/permissions.xml

# The Java OMAPI backend needs a resource overlay and a framework manifest.
# Native OMAPI ships its own manifest and is selected by base_system.mk.
ifneq ($(RELEASE_NATIVE_OMAPI),true)
PRODUCT_PACKAGE_OVERLAYS += device/motorola/ctwo/resource-overlay/omapi
PRODUCT_ENFORCE_RRO_EXCLUDED_OVERLAYS += device/motorola/ctwo/resource-overlay/omapi
endif

# Device resource overlays
PRODUCT_PACKAGES += \
    FrameworksResDevice \
    ProductFrameworksResDevice \
    CtwoTetheringOverlay \
    CtwoWifiOverlay \
    SettingsResDevice \
    SystemUIResDevice \
    LineageSystemUIResDevice

# Telecom resolves resources from the active implementation.
ifeq ($(RELEASE_TELECOM_MAINLINE_MODULE),true)
PRODUCT_PACKAGES += CtwoTelecomMainlineOverlay
else
PRODUCT_PACKAGES += CtwoTelecomOverlay
endif

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.wifi.passpoint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.passpoint.xml \
    frameworks/native/data/etc/android.hardware.wifi.rtt.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.rtt.xml

# Audio
PRODUCT_PACKAGES += ctwo_speaker_calibration

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/audio/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_cliffs/audio_effects.xml \
    device/motorola/ctwo/configs/audio/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_cliffs/audio_policy_configuration.xml \
    device/motorola/ctwo/configs/audio/mixer_paths_cliffs_mtp.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_cliffs/mixer_paths_cliffs_mtp.xml \
    device/motorola/ctwo/configs/audio/resourcemanager_cliffs_mtp.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio/sku_cliffs/resourcemanager_cliffs_mtp.xml \
    device/motorola/ctwo/configs/audio/microphone_characteristics.xml:$(TARGET_COPY_OUT_VENDOR)/etc/microphone_characteristics.xml \
    device/motorola/ctwo/configs/audio/usecaseKvManager.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usecaseKvManager.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/r_submix_audio_policy_configuration.xml

# Audio fallback paths when the bootloader does not publish a vendor SKU.
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/audio/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_effects.xml \
    device/motorola/ctwo/configs/audio/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    device/motorola/ctwo/configs/audio/mixer_paths_cliffs_mtp.xml:$(TARGET_COPY_OUT_VENDOR)/etc/mixer_paths_cliffs_mtp.xml \
    device/motorola/ctwo/configs/audio/resourcemanager_cliffs_mtp.xml:$(TARGET_COPY_OUT_VENDOR)/etc/resourcemanager_cliffs_mtp.xml

# Camera features advertised by stock CTWO.
$(foreach feature,concurrent flash-autofocus front full raw,\
    $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.camera.$(feature).xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.$(feature).xml))

# Goodix fingerprint touch events
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/keylayout/goodix_ts.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/goodix_ts.kl

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/init.ctwo.recovery.touch.rc:recovery/root/system/etc/init/init.ctwo.recovery.touch.rc

# Dolby Vision decoder capabilities for Cliffs.
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/media_codecs_c2.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_c2.xml

# Generated proprietary files
$(call inherit-product, vendor/motorola/ctwo/ctwo-vendor.mk)

# Fingerprint and NFC feature permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.fingerprint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.fingerprint.xml \
    frameworks/native/data/etc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hce.xml \
    frameworks/native/data/etc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hcef.xml \
    frameworks/native/data/etc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.xml
