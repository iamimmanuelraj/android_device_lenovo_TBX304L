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

# Overlay
DEVICE_PACKAGE_OVERLAYS += \
    $(LOCAL_PATH)/overlay \
    $(LOCAL_PATH)/overlay-lineage

# AAPT
PRODUCT_AAPT_PREF_CONFIG := mdpi

# call the proprietary setup
$(call inherit-product-if-exists, vendor/lenovo/TBX304/TBX304-vendor.mk)

# Audio
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/audio/audio_platform_info.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_platform_info.xml \
    $(LOCAL_PATH)/configs/audio/audio_tuning_mixer.txt:$(TARGET_COPY_OUT_VENDOR)/etc/audio_tuning_mixer.txt \
    $(LOCAL_PATH)/configs/audio/mixer_paths_qrd_sku2.xml:$(TARGET_COPY_OUT_VENDOR)/etc/mixer_paths_qrd_sku2.xml \
    $(LOCAL_PATH)/configs/audio/sound_trigger_mixer_paths.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_mixer_paths.xml \
    $(LOCAL_PATH)/configs/audio/sound_trigger_platform_info.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_platform_info.xml

# Init
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/init.tbx304.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.tbx304.rc

# Sensors
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/sensors/sensor_def_qcomdev.conf:$(TARGET_COPY_OUT_VENDOR)/etc/sensors/sensor_def_qcomdev.conf

# Thermal
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/thermal-engine.conf:$(TARGET_COPY_OUT_VENDOR)/etc/thermal-engine.conf

# Vendor properties
-include $(LOCAL_PATH)/vendor_prop.mk

# Sensors: the ADSP only finds the BMA255 accelerometer and the SX9310 SAR
# sensor, plus the GPIO hall switch; no compass, gyroscope, light or proximity
TB_OPTIONAL_SENSORS :=
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/permissions/tbx304-hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/tbx304-hardware.xml

# Camera: neither camera has a flash LED (no qcom,led-flash-src in the sensor
# nodes, the camera HAL reports no flash unit)
TB_CAMERA_FLASH := false

# Inherit from tb-common
$(call inherit-product, device/lenovo/tb-common/tb.mk)
