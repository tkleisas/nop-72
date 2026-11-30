#include "AudioOut.h"

#include "nop/engine.hpp"

#include <android/log.h>

#include <algorithm>
#include <cmath>

#define LOG_TAG "NOP72"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)

namespace nop {
namespace {

// Denormals in filter feedback cost a core on ARM. FPCR is per-thread.
void configureFp() {
#if defined(__aarch64__)
    uint64_t fpcr;
    asm volatile("mrs %0, fpcr" : "=r"(fpcr));
    fpcr |= (1ull << 24);  // FZ
    fpcr |= (1ull << 25);  // FZ16
    asm volatile("msr fpcr, %0" : : "r"(fpcr));
#endif
}

}  // namespace

oboe::Result AudioOut::start(Engine* engine) {
    mEngine = engine;

    auto open = [this](oboe::SharingMode sharing) {
        oboe::AudioStreamBuilder builder;
        builder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(sharing)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(2)
            ->setSampleRate(48000)
            ->setUsage(oboe::Usage::Media)
            ->setContentType(oboe::ContentType::Music)
            ->setDataCallback(this);
        std::shared_ptr<oboe::AudioStream> stream;
        const oboe::Result result = builder.openStream(stream);
        if (result != oboe::Result::OK) return result;
        mStream = stream;
        return result;
    };

    oboe::Result result = open(oboe::SharingMode::Exclusive);
    if (result != oboe::Result::OK) {
        LOGW("exclusive open failed (%s), trying shared",
             oboe::convertToText(result));
        result = open(oboe::SharingMode::Shared);
    }
    if (result != oboe::Result::OK || !mStream) {
        LOGW("audio open failed: %s", oboe::convertToText(result));
        mEngine = nullptr;
        return result;
    }

    mEngine->prepareStream(double(mStream->getSampleRate()));
    LOGI("stream: %d Hz, %d ch, %d frames/burst, sharing %d, api %s, "
         "buffer %d, capacity %d",
         mStream->getSampleRate(), mStream->getChannelCount(),
         mStream->getFramesPerBurst(), int(mStream->getSharingMode()),
         oboe::convertToText(mStream->getAudioApi()),
         mStream->getBufferSizeInFrames(), mStream->getBufferCapacityInFrames());

    const int32_t burst = mStream->getFramesPerBurst();
    mStream->setBufferSizeInFrames(burst);
    return mStream->requestStart();
}

void AudioOut::stop() {
    if (mStream) {
        mStream->requestStop();
        mStream->close();
        mStream.reset();
    }
    mEngine = nullptr;
}

oboe::DataCallbackResult AudioOut::onAudioReady(oboe::AudioStream* stream,
                                                void* audioData,
                                                int32_t numFrames) {
    if (!mEngine) return oboe::DataCallbackResult::Continue;
    if (!mFpConfigured) {
        configureFp();
        mFpConfigured = true;
    }

    const int channels = stream->getChannelCount();
    auto* out = static_cast<float*>(audioData);
    if (channels == 2) {
        mEngine->render(out, numFrames, 2);
    } else {
        const int n = std::min<int>(numFrames, 4096);
        mEngine->render(mScratch, n, 2);
        for (int i = 0; i < n; ++i) {
            for (int c = 0; c < channels; ++c) {
                out[i * channels + c] = mScratch[i * 2];
            }
        }
    }

    ++mCallbacks;
    for (int i = 0; i < numFrames * channels; ++i) {
        const double s = double(out[i]);
        mSumSq += s * s;
    }
    mSumFrames += numFrames * channels;
    if (mSumFrames >= 48000 * 2) {
        const auto xr = mStream ? mStream->getXRunCount()
                                : oboe::ResultWithValue<int32_t>(-1);
        LOGI("rms %.4f over %d callbacks, buffer %d, xruns %d",
             std::sqrt(mSumSq / double(mSumFrames)), mCallbacks,
             mStream ? mStream->getBufferSizeInFrames() : -1,
             xr ? xr.value() : -1);
        mCallbacks = 0;
        mSumSq = 0.0;
        mSumFrames = 0;
    }
    return oboe::DataCallbackResult::Continue;
}

}  // namespace nop
