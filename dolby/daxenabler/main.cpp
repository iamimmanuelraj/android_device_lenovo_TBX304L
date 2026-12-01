/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Holds the Dolby DAX2 effect (libswdap, stock TB-X304L S001018) enabled on the
 * global output mix. On stock this was done by Lenovo's
 * com.android.server.audio.DolbyServiceClient inside system_server:
 *   new AudioEffect(EFFECT_TYPE_NULL, DAP_UUID, 0, 0).setEnabled(true)
 * and recreated when audioserver restarts. The Dolby on/off state, profile and
 * tunings live in the Dolby service (vendor.dolby.hardware.dms) and are changed
 * by DaxUI. Like DolbyServiceClient it first registers with the Dolby service
 * as client type 3: only that registration runs DsManager::init(), which loads
 * /system/etc/dolby/dax-default.xml into /data/misc/media/dax_sqlite3.db and so
 * gives the effect its speaker tuning. There is no .hal for the service, so the
 * call is sent as a raw hwbinder transaction with the stock proxy's layout
 * (vendor.dolby.hardware.dms@1.0.so BpHwDms::_hidl_registerClient: code 1,
 * interface token, callbacks binder, int32 type, uint32 client id).
 */

#define LOG_TAG "daxenabler"

#include <binder/ProcessState.h>
#include <android/hidl/manager/1.0/IServiceManager.h>
#include <hidl/HidlBinderSupport.h>
#include <hidl/HidlTransportSupport.h>
#include <hidl/ServiceManagement.h>
#include <hwbinder/Binder.h>
#include <hwbinder/Parcel.h>
#include <hwbinder/ProcessState.h>
#include <cutils/properties.h>
#include <log/log.h>
#include <media/AudioEffect.h>
#include <time.h>
#include <unistd.h>
#include <utils/Condition.h>
#include <utils/Mutex.h>

using namespace android;

namespace {

constexpr const char* kDapUuid = "9d4921da-8225-4f29-aefa-39537a04bcaa";
constexpr const char* kEnableProp = "persist.audio.dolby.enable";
constexpr int kCreateRetries = 30;
constexpr unsigned kRetryDelaySec = 2;
// If audioserver keeps dying right after the effect is created, assume the
// effect is the cause and leave audio unprocessed instead of looping.
constexpr int kMaxDeaths = 3;
constexpr time_t kDeathWindowSec = 60;

constexpr const char* kDmsDescriptor = "vendor.dolby.hardware.dms@1.0::IDms";
constexpr uint32_t kDmsRegisterClient = 1;  // first method of IDms
constexpr int32_t kDmsClientTypeDaxService = 3;

// Stands in for the IDmsCallbacks object the Dolby service keeps for us; its
// parameter-update callbacks only refreshed the stock UI, so they are ignored.
class DmsCallbacks : public hardware::BHwBinder {
  protected:
    status_t onTransact(uint32_t /* code */, const hardware::Parcel& /* data */,
                        hardware::Parcel* reply, uint32_t flags,
                        TransactCallback callback) override {
        if (!(flags & hardware::IBinder::FLAG_ONEWAY) && reply != nullptr) {
            hardware::writeToParcel(hardware::Status::ok(), reply);
            if (callback) callback(*reply);
        }
        return NO_ERROR;
    }
};

sp<hardware::IBinder> gDms;
sp<hardware::IBinder> gDmsCallbacks;

Mutex gLock;
Condition gCond;
bool gServerDied = false;
bool gDmsAlive = false;  // guarded by gLock

class DmsDeathRecipient : public hardware::IBinder::DeathRecipient {
  public:
    void binderDied(const wp<hardware::IBinder>& /* who */) override {
        ALOGW("Dolby service died, registering again once it is back");
        Mutex::Autolock _l(gLock);
        gDmsAlive = false;
        // DsManager::init() runs again only on a new type-3 registration
        gServerDied = true;
        gCond.signal();
    }
};
sp<DmsDeathRecipient> gDmsDeath;

bool registerWithDms() {
    {
        Mutex::Autolock _l(gLock);
        if (gDms != nullptr && gDmsAlive) return true;
    }
    gDms.clear();

    sp<hidl::manager::V1_0::IServiceManager> sm = hardware::defaultServiceManager();
    if (sm == nullptr) return false;
    hardware::Return<sp<hidl::base::V1_0::IBase>> ret = sm->get(kDmsDescriptor, "default");
    if (!ret.isOk()) return false;
    sp<hidl::base::V1_0::IBase> base = ret;
    if (base == nullptr) {
        ALOGW("Dolby service not found");
        return false;
    }
    sp<hardware::IBinder> dms = hardware::toBinder<hidl::base::V1_0::IBase>(base);
    if (dms == nullptr) return false;

    if (gDmsCallbacks == nullptr) gDmsCallbacks = new DmsCallbacks();
    hardware::Parcel data, reply;
    data.writeInterfaceToken(kDmsDescriptor);
    data.writeStrongBinder(gDmsCallbacks);
    data.writeInt32(kDmsClientTypeDaxService);
    data.writeUint32(static_cast<uint32_t>(getpid()));
    status_t status = dms->transact(kDmsRegisterClient, data, &reply, 0);
    hardware::Status hidlStatus;
    if (status == NO_ERROR) status = hardware::readFromParcel(&hidlStatus, reply);
    if (status != NO_ERROR || !hidlStatus.isOk()) {
        ALOGW("registering with the Dolby service failed: %d", status);
        return false;
    }
    if (gDmsDeath == nullptr) gDmsDeath = new DmsDeathRecipient();
    dms->linkToDeath(gDmsDeath);
    {
        Mutex::Autolock _l(gLock);
        gDms = dms;
        gDmsAlive = true;
    }
    ALOGI("registered with the Dolby service as the DAX client");
    return true;
}


void effectCallback(int32_t event, void* /* user */, void* info) {
    if (event != AudioEffect::EVENT_ERROR) return;
    status_t status = info != nullptr ? *static_cast<status_t*>(info) : UNKNOWN_ERROR;
    ALOGW("audio server died (%d), recreating the Dolby global effect", status);
    Mutex::Autolock _l(gLock);
    gServerDied = true;
    gCond.signal();
}

sp<AudioEffect> createGlobalEffect() {
    effect_uuid_t uuid;
    if (AudioEffect::stringToGuid(kDapUuid, &uuid) != NO_ERROR) {
        ALOGE("bad DAP uuid");
        return nullptr;
    }

    sp<AudioEffect> fx = new AudioEffect(String16("android"));
    status_t status = fx->set(nullptr, &uuid, 0 /* priority */, effectCallback, nullptr,
                              AUDIO_SESSION_OUTPUT_MIX);
    if (status != NO_ERROR) {
        ALOGW("creating the DAP effect failed: %d", status);
        return nullptr;
    }
    status = fx->initCheck();
    if (status != NO_ERROR && status != ALREADY_EXISTS) {
        ALOGW("DAP effect init failed: %d", status);
        return nullptr;
    }
    status = fx->setEnabled(true);
    if (status != NO_ERROR) {
        ALOGW("enabling the DAP effect failed: %d", status);
        return nullptr;
    }
    ALOGI("Dolby global effect created and enabled");
    return fx;
}

}  // namespace

int main() {
    if (!property_get_bool(kEnableProp, true)) {
        ALOGI("%s is false, not enabling Dolby", kEnableProp);
        return 0;
    }

    ProcessState::self()->startThreadPool();
    hardware::ProcessState::self()->startThreadPool();

    time_t deaths[kMaxDeaths] = {};
    int deathCount = 0;

    for (;;) {
        {
            Mutex::Autolock _l(gLock);
            gServerDied = false;
        }

        for (int i = 0; i < kCreateRetries && !registerWithDms(); i++) sleep(kRetryDelaySec);

        sp<AudioEffect> fx;
        for (int i = 0; i < kCreateRetries && fx == nullptr; i++) {
            fx = createGlobalEffect();
            if (fx == nullptr) sleep(kRetryDelaySec);
        }
        if (fx == nullptr) {
            ALOGE("giving up on the Dolby global effect; audio stays unprocessed");
            return 0;
        }

        {
            Mutex::Autolock _l(gLock);
            while (!gServerDied) gCond.wait(gLock);
        }
        fx.clear();

        timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        deaths[deathCount % kMaxDeaths] = now.tv_sec;
        deathCount++;
        if (deathCount >= kMaxDeaths &&
            now.tv_sec - deaths[deathCount % kMaxDeaths] < kDeathWindowSec) {
            ALOGE("audio server died %d times in %ld s with the Dolby effect; not recreating it",
                  kMaxDeaths, static_cast<long>(kDeathWindowSec));
            return 0;
        }
        sleep(1);
    }
}
