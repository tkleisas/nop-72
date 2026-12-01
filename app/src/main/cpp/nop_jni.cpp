// Small JNI surface. Create/destroy, audio start/stop, draw a 640x320
// bitmap, note events and encoder values. All musical and UI logic is in
// nop_core.

#include <android/bitmap.h>
#include <jni.h>

#include <algorithm>
#include <chrono>
#include <string>

#include "AudioOut.h"
#include "nop/engine.hpp"
#include "nop/ui/canvas.hpp"
#include "nop/ui/screen.hpp"

namespace {

struct NativeState {
    nop::Engine engine;
    nop::ui::Screen screen;
    nop::ui::Canvas canvas{640, 320};
    nop::AudioOut audio;
    bool started = false;
};

uint64_t nowMs() {
    using namespace std::chrono;
    return uint64_t(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
            .count());
}

NativeState* state(jlong handle) {
    return reinterpret_cast<NativeState*>(handle);
}

std::string jstringToStd(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    std::string out = chars ? chars : "";
    if (chars) env->ReleaseStringUTFChars(value, chars);
    return out;
}

}  // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeCreate(JNIEnv*, jobject) {
    auto* s = new NativeState();
    s->engine.prepare(48000.0, 360.0);
    s->screen.begin(nowMs());
    return reinterpret_cast<jlong>(s);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeDestroy(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    auto* s = state(handle);
    s->audio.stop();
    delete s;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeStart(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    if (!s || s->started) return;
    s->started = s->audio.start(&s->engine) == oboe::Result::OK;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeStop(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    if (!s) return;
    s->engine.allNotesOff();
    s->audio.stop();
    s->started = false;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeDraw(JNIEnv* env, jobject, jlong handle,
                                          jobject bitmap) {
    auto* s = state(handle);
    if (!s || !bitmap) return;

    AndroidBitmapInfo info;
    if (AndroidBitmap_getInfo(env, bitmap, &info) != 0) return;
    if (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 ||
        info.width != 640 || info.height != 320) {
        return;
    }

    s->screen.draw(s->canvas, s->engine, nowMs());

    void* pixels = nullptr;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != 0) return;
    s->canvas.copyToRgba8888(static_cast<uint32_t*>(pixels),
                             int(info.stride / 4));
    AndroidBitmap_unlockPixels(env, bitmap);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeNoteOn(JNIEnv*, jobject, jlong handle,
                                            jint note, jfloat velocity) {
    if (auto* s = state(handle)) s->engine.noteOn(note, velocity);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeNoteOff(JNIEnv*, jobject, jlong handle,
                                             jint note) {
    if (auto* s = state(handle)) s->engine.noteOff(note);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeAllNotesOff(JNIEnv*, jobject,
                                                 jlong handle) {
    if (auto* s = state(handle)) s->engine.allNotesOff();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetParam(JNIEnv*, jobject, jlong handle,
                                              jint index, jfloat value) {
    if (auto* s = state(handle)) s->engine.setParam(index, value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeActualParam(JNIEnv*, jobject, jlong handle,
                                                 jint index) {
    auto* s = state(handle);
    return s ? s->engine.actual(index) : 0.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetInstrument(JNIEnv*, jobject,
                                                   jlong handle,
                                                   jint instrument) {
    if (auto* s = state(handle)) {
        s->engine.setInstrument(nop::Instrument(
            std::clamp(instrument, 0, int(nop::Instrument::Drum))));
    }
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetFxType(JNIEnv*, jobject, jlong handle,
                                               jint type) {
    if (auto* s = state(handle)) s->engine.setFxType(type);
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeFxType(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.fxType() : 0;
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSynthEngine(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.synthEngine() : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetDrumParam(JNIEnv*, jobject,
                                                  jlong handle, jint index,
                                                  jfloat value) {
    if (auto* s = state(handle)) s->engine.setDrumParam(index, value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeDrumParam(JNIEnv*, jobject, jlong handle,
                                               jint index) {
    auto* s = state(handle);
    return s ? s->engine.drumParam(index) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeDrumActual(JNIEnv*, jobject, jlong handle,
                                                jint index) {
    auto* s = state(handle);
    return s ? s->engine.drumActual(index) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeParam(JNIEnv*, jobject, jlong handle,
                                           jint index) {
    auto* s = state(handle);
    return s ? s->engine.param(index) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackLevel(JNIEnv*, jobject, jlong handle,
                                                jint track) {
    auto* s = state(handle);
    return s ? s->engine.trackLevel(track) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackPan(JNIEnv*, jobject, jlong handle,
                                              jint track) {
    auto* s = state(handle);
    return s ? s->engine.trackPan(track) : 0.0f;
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeArmedTrack(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.armedTrack() : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetMode(JNIEnv*, jobject, jlong handle,
                                             jint mode) {
    if (auto* s = state(handle)) {
        s->screen.setMode(nop::ui::Mode(std::clamp(mode, 0, 4)));
    }
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetPage(JNIEnv*, jobject, jlong handle,
                                             jint page) {
    if (auto* s = state(handle)) {
        s->screen.setPage(nop::ui::SynthPage(std::clamp(page, 0, 3)));
    }
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetDrumPad(JNIEnv*, jobject, jlong handle,
                                                jint pad) {
    if (auto* s = state(handle)) s->screen.setDrumPad(pad);
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeLoadDrumSample(JNIEnv* env, jobject,
                                                    jlong handle, jint pad,
                                                    jstring path) {
    auto* s = state(handle);
    if (!s || !path) return JNI_FALSE;
    const std::string file = jstringToStd(env, path);
    return s->engine.loadDrumSample(pad, file) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeClearDrumSample(JNIEnv*, jobject,
                                                     jlong handle, jint pad) {
    if (auto* s = state(handle)) s->engine.clearDrumSample(pad);
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeDrumSampleLoaded(JNIEnv*, jobject,
                                                      jlong handle, jint pad) {
    auto* s = state(handle);
    return (s && s->engine.drumSampleLoaded(pad)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_com_tkleisas_nop72_Native_nativeDrumSampleName(JNIEnv* env, jobject,
                                                    jlong handle, jint pad) {
    auto* s = state(handle);
    const std::string name = s ? s->engine.drumSampleName(pad) : std::string();
    return env->NewStringUTF(name.c_str());
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetEnabled(JNIEnv*, jobject,
                                                   jlong handle,
                                                   jboolean enabled) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setEnabled(enabled == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqEnabled(JNIEnv*, jobject,
                                                jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.sequencer().enabled()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetType(JNIEnv*, jobject, jlong handle,
                                                jint type) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setType(
            nop::SeqType(std::clamp(type, 0, 3)));
    }
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqType(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? int(s->engine.sequencer().type()) : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetParam(JNIEnv*, jobject,
                                                 jlong handle, jint index,
                                                 jfloat value) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setParam(index, value);
    }
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqParam(JNIEnv*, jobject, jlong handle,
                                              jint index) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().param(index) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqBpm(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().bpm() : 120.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetBpm(JNIEnv*, jobject, jlong handle,
                                               jfloat bpm) {
    if (auto* s = state(handle)) s->engine.sequencer().setBpm(bpm);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetStep(JNIEnv*, jobject, jlong handle,
                                                jint track, jint step,
                                                jint note) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setStepNote(track, step, note);
    }
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqStep(JNIEnv*, jobject, jlong handle,
                                             jint track, jint step) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().stepNote(track, step) : -1;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSelectStep(JNIEnv*, jobject,
                                                   jlong handle, jint step) {
    if (auto* s = state(handle)) s->engine.sequencer().selectStep(step);
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSelectedStep(JNIEnv*, jobject,
                                                     jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().selectedStep() : 0;
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqCurrentStep(JNIEnv*, jobject,
                                                    jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().currentStep() : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetEndlessNote(JNIEnv*, jobject,
                                                       jlong handle,
                                                       jint step, jint note) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setEndlessNote(step, note);
    }
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqEndlessNote(JNIEnv*, jobject,
                                                    jlong handle, jint step) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().endlessNote(step) : -1;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSelectEndlessStep(JNIEnv*, jobject,
                                                          jlong handle,
                                                          jint step) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().selectEndlessStep(step);
    }
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqEndlessSelectedStep(JNIEnv*, jobject,
                                                            jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().endlessSelectedStep() : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqClearPattern(JNIEnv*, jobject,
                                                     jlong handle,
                                                     jint track) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().clearPattern(track);
    }
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqSetRecording(JNIEnv*, jobject,
                                                     jlong handle,
                                                     jboolean recording) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().setRecording(recording == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqRecording(JNIEnv*, jobject,
                                                  jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.sequencer().recording()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqClearEndless(JNIEnv*, jobject,
                                                     jlong handle) {
    if (auto* s = state(handle)) {
        s->engine.sequencer().clearEndless();
    }
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqHeldCount(JNIEnv*, jobject,
                                                  jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().heldCount() : 0;
}

JNIEXPORT jint JNICALL
Java_com_tkleisas_nop72_Native_nativeSeqHeldNote(JNIEnv*, jobject,
                                                 jlong handle, jint index) {
    auto* s = state(handle);
    return s ? s->engine.sequencer().heldNote(index) : -1;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTrackLevel(JNIEnv*, jobject,
                                                   jlong handle, jint track,
                                                   jfloat value) {
    if (auto* s = state(handle)) s->engine.setTrackLevel(track, value);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTrackPan(JNIEnv*, jobject, jlong handle,
                                                 jint track, jfloat value) {
    if (auto* s = state(handle)) s->engine.setTrackPan(track, value);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetLiveLevel(JNIEnv*, jobject, jlong handle,
                                                  jfloat value) {
    if (auto* s = state(handle)) s->engine.setLiveLevel(value);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTrackSolo(JNIEnv*, jobject,
                                                  jlong handle, jint track,
                                                  jboolean solo) {
    if (auto* s = state(handle)) {
        s->engine.setTrackSolo(track, solo == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackSolo(JNIEnv*, jobject, jlong handle,
                                               jint track) {
    auto* s = state(handle);
    return (s && s->engine.trackSolo(track)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackAudible(JNIEnv*, jobject,
                                                  jlong handle, jint track) {
    auto* s = state(handle);
    return (s && s->engine.trackAudible(track)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTrackEq(JNIEnv*, jobject,
                                                jlong handle, jint track,
                                                jfloat value) {
    if (auto* s = state(handle)) s->engine.setTrackEq(track, value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackEq(JNIEnv*, jobject, jlong handle,
                                             jint track) {
    auto* s = state(handle);
    return s ? s->engine.trackEq(track) : 0.5f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetMasterDrive(JNIEnv*, jobject,
                                                    jlong handle,
                                                    jfloat value) {
    if (auto* s = state(handle)) s->engine.setMasterDrive(value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeMasterDrive(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.masterDrive() : 0.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetCompressorThreshold(JNIEnv*, jobject,
                                                            jlong handle,
                                                            jfloat value) {
    if (auto* s = state(handle)) {
        s->engine.setCompressorThreshold(value);
    }
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeCompressorThreshold(JNIEnv*, jobject,
                                                         jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.compressorThreshold() : 1.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetCompressorRatio(JNIEnv*, jobject,
                                                        jlong handle,
                                                        jfloat value) {
    if (auto* s = state(handle)) s->engine.setCompressorRatio(value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeCompressorRatio(JNIEnv*, jobject,
                                                     jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.compressorRatio() : 0.14f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeGainReduction(JNIEnv*, jobject,
                                                   jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.gainReduction() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackMeter(JNIEnv*, jobject,
                                                jlong handle, jint track) {
    auto* s = state(handle);
    return s ? s->engine.trackMeter(track) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeMasterMeter(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.masterMeter() : 0.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetMasterLevel(JNIEnv*, jobject,
                                                    jlong handle,
                                                    jfloat value) {
    if (auto* s = state(handle)) s->engine.setMasterLevel(value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeMasterLevel(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.masterLevel() : 0.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetArmedTrack(JNIEnv*, jobject,
                                                   jlong handle, jint track) {
    if (auto* s = state(handle)) s->engine.setArmedTrack(track);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativePlay(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.setPlaying(true);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeTransportStop(JNIEnv*, jobject,
                                                   jlong handle) {
    if (auto* s = state(handle)) s->engine.setPlaying(false);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeRecord(JNIEnv*, jobject, jlong handle,
                                            jboolean on) {
    if (auto* s = state(handle)) s->engine.setRecording(on == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeRewind(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.rewind();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeUndo(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.undoTape();
}

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeTapePosition(JNIEnv*, jobject,
                                                  jlong handle) {
    auto* s = state(handle);
    return s ? jlong(s->engine.tapePosition()) : 0;
}

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeUsed(JNIEnv*, jobject, jlong handle,
                                              jint track) {
    auto* s = state(handle);
    return s ? jlong(s->engine.tapeUsedLength(track)) : 0;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapePlaying(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.playing()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeRecording(JNIEnv*, jobject,
                                                   jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.recording()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeSpeed(JNIEnv*, jobject,
                                                  jlong handle, jfloat value) {
    if (auto* s = state(handle)) s->engine.setTapeSpeed(value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeSpeed(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.tapeSpeed() : 1.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeReverse(JNIEnv*, jobject,
                                                    jlong handle,
                                                    jboolean value) {
    if (auto* s = state(handle)) {
        s->engine.setTapeReverse(value == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeReverse(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.tapeReverse()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeLoop(JNIEnv*, jobject,
                                                 jlong handle,
                                                 jboolean value) {
    if (auto* s = state(handle)) s->engine.setTapeLoop(value == JNI_TRUE);
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeLoop(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.tapeLoop()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeLoopIn(JNIEnv*, jobject,
                                                   jlong handle,
                                                   jlong value) {
    if (auto* s = state(handle)) s->engine.setTapeLoopIn(value);
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeLoopOut(JNIEnv*, jobject,
                                                    jlong handle,
                                                    jlong value) {
    if (auto* s = state(handle)) s->engine.setTapeLoopOut(value);
}

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeLoopIn(JNIEnv*, jobject,
                                                jlong handle) {
    auto* s = state(handle);
    return s ? jlong(s->engine.tapeLoopIn()) : 0;
}

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeLoopOut(JNIEnv*, jobject,
                                                 jlong handle) {
    auto* s = state(handle);
    return s ? jlong(s->engine.tapeLoopOut()) : 0;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeBits(JNIEnv*, jobject,
                                                 jlong handle, jfloat value) {
    if (auto* s = state(handle)) s->engine.setTapeBits(value);
}

JNIEXPORT jfloat JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeBits(JNIEnv*, jobject, jlong handle) {
    auto* s = state(handle);
    return s ? s->engine.tapeBits() : 0.0f;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTapeBreak(JNIEnv*, jobject,
                                                  jlong handle,
                                                  jboolean enabled) {
    if (auto* s = state(handle)) {
        s->engine.setTapeBreak(enabled == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeBreak(JNIEnv*, jobject,
                                               jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.tapeBreak()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeStop(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.tapeStop();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeLift(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.liftTape();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeDrop(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.dropTape();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSplit(JNIEnv*, jobject, jlong handle) {
    if (auto* s = state(handle)) s->engine.splitTape();
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetTrackMute(JNIEnv*, jobject, jlong handle,
                                                  jint track, jboolean mute) {
    if (auto* s = state(handle)) {
        s->engine.setTrackMute(track, mute == JNI_TRUE);
    }
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTrackMute(JNIEnv*, jobject, jlong handle,
                                               jint track) {
    auto* s = state(handle);
    return (s && s->engine.trackMute(track)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeTapeHasClipboard(JNIEnv*, jobject,
                                                      jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.tapeHasClipboard()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeSaveProject(JNIEnv* env, jobject,
                                                 jlong handle, jstring path) {
    auto* s = state(handle);
    if (!s) return JNI_FALSE;
    const std::string dir = jstringToStd(env, path);
    return s->engine.saveProject(dir) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeLoadProject(JNIEnv* env, jobject,
                                                 jlong handle, jstring path) {
    auto* s = state(handle);
    if (!s) return JNI_FALSE;
    const std::string dir = jstringToStd(env, path);
    return s->engine.loadProject(dir) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_tkleisas_nop72_Native_nativeJournalRecovered(JNIEnv*, jobject,
                                                      jlong handle) {
    auto* s = state(handle);
    return (s && s->engine.journalRecovered()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetMasterGain(JNIEnv*, jobject,
                                                   jlong handle,
                                                   jfloat value) {
    if (auto* s = state(handle)) s->engine.setMasterLevel(value);
}

}  // extern "C"
