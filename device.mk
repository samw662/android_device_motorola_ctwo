#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# Native display
TARGET_SCREEN_WIDTH := 1220
TARGET_SCREEN_HEIGHT := 2712
TARGET_SCREEN_DENSITY := 450

# Original shipping API level (Android 14)
PRODUCT_SHIPPING_API_LEVEL := 34

# Inherit from motorola sm8635-common
$(call inherit-product, device/motorola/sm8635-common/common.mk)

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += device/motorola/ctwo

# Device resource overlays
PRODUCT_PACKAGES += \
    FrameworksResDevice \
    ProductFrameworksResDevice
