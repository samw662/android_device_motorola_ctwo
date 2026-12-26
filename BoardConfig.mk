#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/motorola/ctwo

# Inherit from motorola sm8635-common
include device/motorola/sm8635-common/BoardConfigCommon.mk

BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/vendor

# Bootloader identity
TARGET_BOOTLOADER_BOARD_NAME := ctwo

# Device fragment applied by the integrated kernel's build.config.msm.ctwo.
TARGET_KERNEL_CONFIG += vendor/ctwo.config

# Physical partition capacities from the device.
BOARD_BOOTIMAGE_PARTITION_SIZE := 100663296
BOARD_INIT_BOOT_IMAGE_PARTITION_SIZE := 8388608
BOARD_VENDOR_BOOTIMAGE_PARTITION_SIZE := 100663296
BOARD_DTBOIMG_PARTITION_SIZE := 25165824
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 134217728

# Stock boot AVB properties and vendor build metadata (A171SUVH.42-20-1).
# These stock dates do not establish the security level of a source-built ROM.
BOOT_SECURITY_PATCH := 2026-10-01
# Match the stock 42-20-3 vendor security patch level.
VENDOR_SECURITY_PATCH := 2026-12-01

# Stock virtual A/B super metadata.
BOARD_SUPER_PARTITION_SIZE := 26616004608
BOARD_SUPER_PARTITION_GROUPS := mot_dp_group
BOARD_MOT_DP_GROUP_SIZE := 26611810304
BOARD_MOT_DP_GROUP_PARTITION_LIST := product system system_dlkm system_ext vendor vendor_dlkm

# Device properties
TARGET_PRODUCT_PROP += $(DEVICE_PATH)/product.prop
TARGET_VENDOR_PROP += $(DEVICE_PATH)/vendor.prop

ifneq ($(RELEASE_NATIVE_OMAPI),true)
DEVICE_FRAMEWORK_MANIFEST_FILE += packages/apps/SecureElement/secure_element-service.xml
endif

DEVICE_MANIFEST_FILE += $(DEVICE_PATH)/vintf/nfc_security_manifest.xml
# Stock HALs registered by the blobs (Goodix fingerprint, IMS).
DEVICE_MANIFEST_FILE += $(DEVICE_PATH)/vintf/ctwo_stock_hals.xml

# Stock ODM hardware SKU variants
ODM_MANIFEST_SKUS += dne dneu ne neu
ODM_MANIFEST_DNE_FILES += $(DEVICE_PATH)/vintf/manifest_dne.xml
ODM_MANIFEST_DNEU_FILES += $(DEVICE_PATH)/vintf/manifest_dneu.xml
ODM_MANIFEST_NE_FILES += $(DEVICE_PATH)/vintf/manifest_ne.xml
ODM_MANIFEST_NEU_FILES += $(DEVICE_PATH)/vintf/manifest_neu.xml

# Generated vendor board configuration
include vendor/motorola/ctwo/BoardConfigVendor.mk
