#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/motorola/ctwo

# Project AVB signing applies to both vanilla and GMS builds.
BOARD_AVB_KEY_PATH := $(DEVICE_PATH)/avb/ctwo-project-key.pem
ifeq ($(shell test -f "$(BOARD_AVB_KEY_PATH)" && test -r "$(BOARD_AVB_KEY_PATH)" && echo true),)
$(error CTWO AVB private key is missing or unreadable: $(BOARD_AVB_KEY_PATH))
endif
BOARD_AVB_ALGORITHM := SHA256_RSA4096
BOARD_AVB_VBMETA_SYSTEM_KEY_PATH := $(BOARD_AVB_KEY_PATH)
BOARD_AVB_VBMETA_SYSTEM_ALGORITHM := $(BOARD_AVB_ALGORITHM)

# Inherit from motorola sm8635-common
include device/motorola/sm8635-common/BoardConfigCommon.mk

BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/vendor
SYSTEM_EXT_PRIVATE_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy/system_ext/private
include device/lineage/sepolicy/libperfmgr/sepolicy.mk

# Bootloader identity
TARGET_BOOTLOADER_BOARD_NAME := ctwo

# Device fragment applied by the integrated kernel's build.config.msm.ctwo.
TARGET_KERNEL_CONFIG += vendor/ctwo.config

BOARD_BOOTCONFIG += androidboot.load_modules_parallel=true

# Recovery loads touch modules after ueventd is running.
BOARD_RECOVERY_KERNEL_MODULES += $(addprefix $(SM8635_KERNEL_PREBUILT_DIR)/vendor_dlkm/, \
    mmi_annotate.ko \
    mmi_info.ko \
    mmi_relay.ko \
    sensors_class.ko \
    touchscreen_mmi.ko \
    goodix_brl_mmi.ko)

ifeq ($(TARGET_BUILD_VARIANT),userdebug)
# Keep the kernel ring buffer available to minidump and configure the dump mode early.
CTWO_EARLY_MINIDUMP_MODULES := qcom_logbuf_vendor_hooks.ko qcom-dload-mode.ko
BOARD_VENDOR_RAMDISK_KERNEL_MODULES_LOAD += $(CTWO_EARLY_MINIDUMP_MODULES)
BOARD_VENDOR_KERNEL_MODULES_LOAD := \
    $(filter-out $(CTWO_EARLY_MINIDUMP_MODULES),$(BOARD_VENDOR_KERNEL_MODULES_LOAD))
SYSTEM_EXT_PRIVATE_SEPOLICY_DIRS += device/lineage/sepolicy/common/private/adbroot_debug
endif

# Physical partition capacities from the device.
BOARD_BOOTIMAGE_PARTITION_SIZE := 100663296
BOARD_INIT_BOOT_IMAGE_PARTITION_SIZE := 8388608
BOARD_VENDOR_BOOTIMAGE_PARTITION_SIZE := 100663296
BOARD_DTBOIMG_PARTITION_SIZE := 25165824
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 134217728

# Recovery
TARGET_RECOVERY_PIXEL_FORMAT := RGBX_8888
TARGET_RECOVERY_UI_MARGIN_HEIGHT := 110

# Match the Motorola rollback indexes at locations 0 and 2.
BOARD_AVB_ROLLBACK_INDEX := 31
BOARD_AVB_VBMETA_SYSTEM_ROLLBACK_INDEX := 31
BOARD_AVB_MAKE_VBMETA_IMAGE_ARGS += --include_descriptors_from_image device/motorola/ctwo/avb/ctwo-stock-pvmfw.avb

# Stock boot AVB properties and vendor build metadata (A171SUVH.42-20-1).
# These stock dates do not establish the security level of a source-built ROM.
BOOT_SECURITY_PATCH := 2026-10-01
VENDOR_SECURITY_PATCH := 2026-10-01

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
DEVICE_MANIFEST_FILE += $(DEVICE_PATH)/vintf/ctwo_stock_hals.xml

DEVICE_FRAMEWORK_COMPATIBILITY_MATRIX_FILE += $(DEVICE_PATH)/vintf/framework_matrix.xml

# Stock ODM hardware SKU variants
ODM_MANIFEST_SKUS += dne dneu ne neu
ODM_MANIFEST_DNE_FILES += $(DEVICE_PATH)/vintf/manifest_dne.xml
ODM_MANIFEST_DNEU_FILES += $(DEVICE_PATH)/vintf/manifest_dneu.xml
ODM_MANIFEST_NE_FILES += $(DEVICE_PATH)/vintf/manifest_ne.xml
ODM_MANIFEST_NEU_FILES += $(DEVICE_PATH)/vintf/manifest_neu.xml

# Generated vendor board configuration
include vendor/motorola/ctwo/BoardConfigVendor.mk
