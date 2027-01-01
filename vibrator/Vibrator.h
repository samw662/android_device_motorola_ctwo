/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/vibrator/BnVibrator.h>
#include <android-base/unique_fd.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace aidl::android::hardware::vibrator {

// One pulse stored in the device tree, or one waveform synthesized at the motor resonance.
struct Step {
    enum class Kind { SILENCE, CONSTANT, PATTERN, WAVEFORM };
    Kind kind = Kind::SILENCE;
    int32_t delayMs = 0;     // Silence before the step.
    int32_t durationMs = 0;  // Filled from the driver for PATTERN.
    int16_t patternId = 0;
    float scale = 1.0f;
    // Envelope of WAVEFORM: start, middle and end amplitude.
    float envelope[3] = {0.0f, 0.0f, 0.0f};
};

class Vibrator : public BnVibrator {
  public:
    Vibrator();
    bool isReady() const { return mFd.ok(); }

    ndk::ScopedAStatus getCapabilities(int32_t* _aidl_return) override;
    ndk::ScopedAStatus off() override;
    ndk::ScopedAStatus on(int32_t timeoutMs,
                          const std::shared_ptr<IVibratorCallback>& callback) override;
    ndk::ScopedAStatus perform(Effect effect, EffectStrength strength,
                               const std::shared_ptr<IVibratorCallback>& callback,
                               int32_t* _aidl_return) override;
    ndk::ScopedAStatus getSupportedEffects(std::vector<Effect>* _aidl_return) override;
    ndk::ScopedAStatus setAmplitude(float amplitude) override;
    ndk::ScopedAStatus setExternalControl(bool enabled) override;
    ndk::ScopedAStatus getCompositionDelayMax(int32_t* maxDelayMs) override;
    ndk::ScopedAStatus getCompositionSizeMax(int32_t* maxSize) override;
    ndk::ScopedAStatus getSupportedPrimitives(std::vector<CompositePrimitive>* supported) override;
    ndk::ScopedAStatus getPrimitiveDuration(CompositePrimitive primitive,
                                            int32_t* durationMs) override;
    ndk::ScopedAStatus compose(const std::vector<CompositeEffect>& composite,
                               const std::shared_ptr<IVibratorCallback>& callback) override;
    ndk::ScopedAStatus getSupportedAlwaysOnEffects(std::vector<Effect>* _aidl_return) override;
    ndk::ScopedAStatus alwaysOnEnable(int32_t id, Effect effect, EffectStrength strength) override;
    ndk::ScopedAStatus alwaysOnDisable(int32_t id) override;
    ndk::ScopedAStatus getResonantFrequency(float* resonantFreqHz) override;
    ndk::ScopedAStatus getQFactor(float* qFactor) override;
    ndk::ScopedAStatus getFrequencyResolution(float* freqResolutionHz) override;
    ndk::ScopedAStatus getFrequencyMinimum(float* freqMinimumHz) override;
    ndk::ScopedAStatus getBandwidthAmplitudeMap(std::vector<float>* _aidl_return) override;
    ndk::ScopedAStatus getPwlePrimitiveDurationMax(int32_t* durationMs) override;
    ndk::ScopedAStatus getPwleCompositionSizeMax(int32_t* maxSize) override;
    ndk::ScopedAStatus getSupportedBraking(std::vector<Braking>* supported) override;
    ndk::ScopedAStatus composePwle(const std::vector<PrimitivePwle>& composite,
                                   const std::shared_ptr<IVibratorCallback>& callback) override;

  private:
    struct Job {
        std::vector<Step> steps;
        std::shared_ptr<IVibratorCallback> callback;
        uint64_t id = 0;
    };

    // Starts the first step before returning, so that failures reach the framework.
    bool start(std::vector<Step> steps, const std::shared_ptr<IVibratorCallback>& callback,
               int32_t* totalMs);
    bool playLocked(Step& step);
    bool stopLocked();
    void worker();

    ::android::base::unique_fd mFd;
    float mResonanceHz;
    std::mutex mLock;
    std::condition_variable mWake;
    Job mJob;
    bool mPending = false;
    uint64_t mCurrentId = 0;
    int16_t mEffectSlot = -1;
    float mAmplitude = 1.0f;
    bool mExternalControl = false;
    std::thread mWorker;
};

}  // namespace aidl::android::hardware::vibrator
