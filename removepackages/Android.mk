LOCAL_PATH := $(call my-dir)

# Stock TB-X304L is a data-only tablet and ships no dialer. The telephony
# product list (needed for mobile data and SMS) adds Dialer; drop it here.
# AudioFX: stock uses Dolby as its only audio effects app, and any per-app
# effect AudioFX enables makes AudioFlinger suspend the Dolby global effect.
include $(CLEAR_VARS)
LOCAL_MODULE := RemovePackages
LOCAL_MODULE_CLASS := APPS
LOCAL_MODULE_TAGS := optional
LOCAL_OVERRIDES_PACKAGES := Dialer AudioFX
LOCAL_UNINSTALLABLE_MODULE := true
LOCAL_CERTIFICATE := PRESIGNED
LOCAL_SRC_FILES := /dev/null
include $(BUILD_PREBUILT)
