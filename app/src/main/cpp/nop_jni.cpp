// Small JNI surface. Create/destroy, audio start/stop, draw a 640x320
// bitmap, note events and encoder values. All musical and UI logic is in
// nop_core.

#include <android/bitmap.h>
#include <jni.h>

#include <chrono>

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

}  // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_com_tkleisas_nop72_Native_nativeCreate(JNIEnv*, jobject) {
    auto* s = new NativeState();
    s->engine.prepare(48000.0);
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

JNIEXPORT void JNICALL
Java_com_tkleisas_nop72_Native_nativeSetMasterGain(JNIEnv*, jobject,
                                                   jlong handle,
                                                   jfloat value) {
    if (auto* s = state(handle)) s->engine.setMasterGain(value);
}

}  // extern "C"
