LOCAL_PATH := $(call my-dir)

# Stock TB-X304L is a data-only tablet and ships no dialer. The telephony
# product list (needed for mobile data and SMS) adds Dialer; drop it here.
include $(CLEAR_VARS)
LOCAL_MODULE := RemovePackages
LOCAL_MODULE_CLASS := APPS
LOCAL_MODULE_TAGS := optional
LOCAL_OVERRIDES_PACKAGES := Dialer
LOCAL_UNINSTALLABLE_MODULE := true
LOCAL_CERTIFICATE := PRESIGNED
LOCAL_SRC_FILES := /dev/null
include $(BUILD_PREBUILT)
