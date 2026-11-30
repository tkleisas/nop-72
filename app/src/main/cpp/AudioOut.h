#pragma once

#include <oboe/Oboe.h>

#include <memory>

namespace nop {

class Engine;

// Oboe output. The data callback is implemented in C++, so Kotlin never
// touches the audio thread and no JNI happens per buffer. Low-latency +
// exclusive first, shared fallback.
class AudioOut : public oboe::AudioStreamDataCallback {
public:
    oboe::Result start(Engine* engine);
    void stop();

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream* stream,
                                          void* audioData,
                                          int32_t numFrames) override;

private:
    Engine* mEngine = nullptr;
    std::shared_ptr<oboe::AudioStream> mStream;
    float mScratch[4096 * 2] = {};
    int mCallbacks = 0;
    double mSumSq = 0.0;
    int mSumFrames = 0;
    bool mFpConfigured = false;
};

}  // namespace nop
