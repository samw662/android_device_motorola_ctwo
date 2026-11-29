#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# The stock device supports only 64-bit applications.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

$(call inherit-product, device/motorola/ctwo/device.mk)

# Inherit common crDroid phone configuration.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Device identifier.
PRODUCT_NAME := lineage_ctwo
PRODUCT_DEVICE := ctwo
PRODUCT_BRAND := motorola
PRODUCT_MODEL := motorola edge 50 ultra
PRODUCT_MANUFACTURER := motorola
PRODUCT_CHARACTERISTICS := nosdcard

PRODUCT_BUILD_PROP_OVERRIDES += \
    BuildDesc="ctwo_guw-user 17 A171SUVH.42-20-1 36e2a-a4560 release-keys MW-534" \
    BuildFingerprint=motorola/ctwo_guw/ctwo:17/A171SUVH.42-20-1/36e2a-a4560:user/release-keys \
    DeviceProduct=ctwo_guw
