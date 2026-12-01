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
 * by DaxUI; this only keeps the global effect instance alive.
 */

#define LOG_TAG "daxenabler"

#include <binder/ProcessState.h>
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

Mutex gLock;
Condition gCond;
bool gServerDied = false;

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

    time_t deaths[kMaxDeaths] = {};
    int deathCount = 0;

    for (;;) {
        {
            Mutex::Autolock _l(gLock);
            gServerDied = false;
        }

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
