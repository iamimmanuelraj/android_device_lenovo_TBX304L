#
# Copyright (C) 2019 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

# Boot animation
TARGET_SCREEN_HEIGHT := 800
TARGET_SCREEN_WIDTH := 1280

# Android Go (2 GB RAM). PRODUCT_TYPE has to be set before the LineageOS
# common config so it picks the Go launcher; device.mk also uses it for the
# Go heap and the Go core hardware features.
PRODUCT_TYPE := go
$(call inherit-product, $(SRC_TARGET_DIR)/product/go_defaults.mk)

# Inherit 64-bit configs
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Product API level
$(call inherit-product, $(SRC_TARGET_DIR)/product/product_launched_with_n_mr1.mk)

# Inherit some common LineageOS stuff.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Inherit device configuration
$(call inherit-product, device/lenovo/TBX304L/device.mk)

# Google apps (MindTheGapps, vendor/gapps), only for GApps builds: WITH_GMS=true
ifeq ($(WITH_GMS),true)
$(call inherit-product, vendor/gapps/arm64/arm64-vendor.mk)
endif

# Updater: our own OTA feed (aosp.immanuelraj.dev), one per variant so a GApps tablet is never
# offered the Vanilla zip. Non-ro properties are capped at 91 bytes; this one is 74.
TBX304L_OTA_VARIANT := $(if $(filter true,$(WITH_GMS)),gapps,vanilla)
PRODUCT_SYSTEM_EXT_PROPERTIES += \
    lineage.updater.uri=https://aosp.immanuelraj.dev/ota/{device}/lineageos-18/{type}-$(TBX304L_OTA_VARIANT).json

# Device identifier. This must come after all inclusions
PRODUCT_NAME := lineage_TBX304L
PRODUCT_DEVICE := TBX304L
PRODUCT_BRAND := Lenovo
PRODUCT_MODEL := Lenovo TB-X304L
PRODUCT_MANUFACTURER := Lenovo

PRODUCT_GMS_CLIENTID_BASE := android-lenovo

PRODUCT_BUILD_PROP_OVERRIDES += \
    PRIVATE_BUILD_DESC="hq_msm8917-user 8.1.0 OPM1.171019.026 27 release-keys" \
    TARGET_DEVICE="TB-X304L"

BUILD_FINGERPRINT := Lenovo/LenovoTB-X304L/X304L:8.1.0/OPM1.171019.026/S001018_221025_ROW:user/release-keys
