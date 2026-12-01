#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

# Dolby DAX2 (Dolby Atmos) from stock TB-X304L S001018. The blobs and DaxUI are
# in vendor/lenovo/TBX304L; libswdap is listed in configs/audio/audio_effects.xml.
PRODUCT_PACKAGES += \
    daxenabler

PRODUCT_COPY_FILES += \
    device/lenovo/TBX304L/dolby/dolby-sysconfig.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/sysconfig/dolby.xml
