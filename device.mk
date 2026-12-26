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

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += device/motorola/ctwo

# Verified stock boot SKU variant
PRODUCT_PACKAGES += sku.uw.prop
PRODUCT_PACKAGES += hardware.dne.prop hardware.dneu.prop hardware.ne.prop hardware.neu.prop

# UWB is present only on these stock ODM hardware SKUs.
$(foreach sku,dneu neu,\
    $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.uwb.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_$(sku)/android.hardware.uwb.xml))

# Stock ST embedded secure element features for each ODM hardware SKU.
$(foreach sku,dne dneu ne neu,\
    $(foreach feature,android.hardware.nfc.ese android.hardware.se.omapi.ese,\
        $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/$(feature).xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/sku_$(sku)/$(feature).xml)))

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.se.omapi.uicc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.se.omapi.uicc.xml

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

# Device initialization
PRODUCT_PACKAGES += init.ctwo.rc init.ctwo.euicc.sh

# USB tethering uses Qualcomm GSI RNDIS and kernel NCM.
PRODUCT_PACKAGES += \
    android.hardware.usb-service.qti \
    android.hardware.usb.gadget-service.qti

PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/init.ctwo.usb.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.ctwo.usb.rc \
    device/motorola/ctwo/configs/usb/usb_compositions.conf:$(TARGET_COPY_OUT_VENDOR)/etc/usb_compositions.conf

# Thales VINTF and feature XML share a single factory-selected mount.
PRODUCT_PACKAGES += ctwo_thales_vintf ctwo_thales_permissions_link \
    ctwo_nfc_config_link ctwo_nfc_st_config_link ctwo_nfc_felica_config_link
PRODUCT_COPY_FILES += \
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

# Camera features advertised by stock CTWO.
$(foreach feature,concurrent flash-autofocus front full raw,\
    $(eval PRODUCT_COPY_FILES += frameworks/native/data/etc/android.hardware.camera.$(feature).xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.$(feature).xml))

# Goodix fingerprint touch events
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/keylayout/goodix_ts.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/goodix_ts.kl

# Dolby Vision decoder capabilities for Cliffs.
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/configs/media_codecs_c2.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_c2.xml

# Generated proprietary files
$(call inherit-product, vendor/motorola/ctwo/ctwo-vendor.mk)

# Use the USB compositions and IPA config supplied by this device.
$(call soong_config_set,motorola_ctwo,device_configs,true)

# Curved edge touch rejection (on a table / in the hand), Settings > Display
PRODUCT_PACKAGES += EdgeTouch

# Stock features in vendor/etc/permissions (without them Android disables NFC and fingerprint)
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.fingerprint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.fingerprint.xml \
    frameworks/native/data/etc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.xml \
    frameworks/native/data/etc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hce.xml \
    frameworks/native/data/etc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hcef.xml \
    frameworks/native/data/etc/android.hardware.nfc.uicc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.uicc.xml \
    frameworks/native/data/etc/com.android.nfc_extras.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/com.android.nfc_extras.xml

# Moto gestures (chop chop flashlight, lift/flip to silence, pocket)
PRODUCT_PACKAGES += MotoActions

# QSPA: enables the Qualcomm modem/IMS and location packages (see init/qspa_ctwo.rc).
PRODUCT_COPY_FILES += \
    device/motorola/ctwo/init/qspa_ctwo.rc:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/init/qspa_ctwo.rc
