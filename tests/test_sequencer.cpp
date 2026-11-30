#include "doctest.h"

#include "nop/engine.hpp"
#include "nop/sequencer.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <vector>

namespace {

struct Trigger {
    int frame = 0;
    int note = -1;
    float velocity = 0.0f;
};

std::vector<Trigger> runClock(nop::Sequencer& seq, int frames,
                              int track = 0) {
    std::vector<Trigger> triggers;
    for (int i = 0; i < frames; ++i) {
        const auto event = seq.tick(track);
        if (event.trigger >= 0) {
            triggers.push_back({i, event.trigger, event.velocity});
        }
    }
    return triggers;
}

int rmsFrames(const std::vector<float>& buffer) {
    double sum = 0.0;
    for (float value : buffer) sum += double(value) * value;
    return buffer.empty()
               ? 0
               : int(std::sqrt(sum / double(buffer.size())) * 1000000.0);
}

}  // namespace

TEST_CASE("sequencer: tempo and page mappings") {
    nop::Sequencer seq;
    CHECK(seq.bpm() == doctest::Approx(120.0f));
    CHECK(seq.bars() == 4);
    CHECK(seq.octaves() == 1);

    seq.setParam(3, 0.0f);
    CHECK(seq.bpm() == doctest::Approx(40.0f));
    seq.setParam(7, 1.0f);
    CHECK(seq.bpm() == doctest::Approx(240.0f));
    CHECK(seq.param(3) == doctest::Approx(1.0f));
    CHECK(seq.param(7) == doctest::Approx(1.0f));

    seq.setParam(6, 0.0f);
    CHECK(seq.bars() == 1);
    seq.setParam(6, 1.0f);
    CHECK(seq.bars() == 4);

    seq.setParam(10, 0.0f);
    CHECK(seq.octaves() == 1);
    seq.setParam(10, 1.0f);
    CHECK(seq.octaves() == 4);
}

TEST_CASE("sequencer: pattern editing") {
    nop::Sequencer seq;
    CHECK(seq.stepNote(0, 0) == -1);
    seq.setStepNote(0, 0, 60);
    seq.setStepNote(0, 15, 72);
    seq.setStepNote(3, 4, 48);
    seq.setStepVelocity(0, 0, 0.5f);
    CHECK(seq.stepNote(0, 0) == 60);
    CHECK(seq.stepNote(0, 15) == 72);
    CHECK(seq.stepNote(3, 4) == 48);
    CHECK(seq.stepVelocity(0, 0) == doctest::Approx(0.5f));

    seq.selectStep(9);
    CHECK(seq.selectedStep() == 9);
    seq.setStepNote(0, 0, -1);
    CHECK(seq.stepNote(0, 0) == -1);

    seq.clearPattern(0);
    CHECK(seq.stepNote(0, 15) == -1);
    CHECK(seq.stepNote(3, 4) == 48);
}

TEST_CASE("sequencer: pattern clock, gate and swing") {
    nop::Sequencer seq;
    seq.prepare(48000.0);
    seq.setBpm(120.0f);
    seq.setType(nop::SeqType::Pattern);
    seq.setEnabled(true);
    seq.setParam(1, 0.5f);
    seq.setStepNote(0, 0, 60);
    seq.setStepNote(0, 4, 64);
    seq.setStepNote(0, 8, 67);
    seq.start();

    const auto triggers = runClock(seq, 50000);
    REQUIRE(triggers.size() >= 3);
    CHECK(triggers[0].note == 60);
    CHECK(triggers[0].frame == 0);
    CHECK(triggers[1].note == 64);
    CHECK(triggers[1].frame > 23500);
    CHECK(triggers[1].frame < 24500);
    CHECK(triggers[2].note == 67);

    nop::Sequencer swung;
    swung.prepare(48000.0);
    swung.setBpm(120.0f);
    swung.setType(nop::SeqType::Pattern);
    swung.setEnabled(true);
    swung.setParam(2, 1.0f);
    for (int i = 0; i < 6; ++i) swung.setStepNote(0, i, 60 + i);
    swung.start();
    const auto swungTriggers = runClock(swung, 20000);
    REQUIRE(swungTriggers.size() >= 3);
    const int firstGap = swungTriggers[1].frame - swungTriggers[0].frame;
    const int secondGap = swungTriggers[2].frame - swungTriggers[1].frame;
    CHECK(firstGap > secondGap);
    CHECK(firstGap > 7000);
}

TEST_CASE("sequencer: gate releases the active note") {
    nop::Sequencer seq;
    seq.prepare(48000.0);
    seq.setBpm(120.0f);
    seq.setType(nop::SeqType::Pattern);
    seq.setEnabled(true);
    seq.setParam(1, 0.5f);
    seq.setStepNote(0, 0, 72);
    seq.start();

    int releaseFrame = -1;
    int triggerFrame = -1;
    for (int i = 0; i < 5000; ++i) {
        const auto event = seq.tick(0);
        if (event.trigger >= 0) triggerFrame = i;
        if (event.release >= 0) {
            releaseFrame = i;
            break;
        }
    }
    CHECK(triggerFrame == 0);
    CHECK(releaseFrame > 2500);
    CHECK(releaseFrame < 3500);
}

TEST_CASE("sequencer: endless selection and note clearing") {
    nop::Sequencer seq;
    seq.setEndlessNote(5, 61);
    seq.setEndlessNote(6, 62);
    CHECK(seq.endlessNote(5) == 61);
    seq.selectEndlessStep(70);
    CHECK(seq.endlessSelectedStep() == 63);
    seq.selectEndlessStep(5);
    CHECK(seq.endlessSelectedStep() == 5);
    seq.setEndlessNote(5, -1);
    CHECK(seq.endlessNote(5) == -1);
    CHECK(seq.endlessNote(6) == 62);
}

TEST_CASE("sequencer: endless loop records and plays") {
    nop::Sequencer seq;
    seq.prepare(48000.0);
    seq.setBpm(120.0f);
    seq.setType(nop::SeqType::Endless);
    seq.setEnabled(true);
    seq.setParam(6, 0.0f);  // one bar
    seq.endlessNote(0);

    seq.setRecording(true);
    CHECK(seq.recording());
    CHECK(seq.endlessNote(0) == -1);

    seq.start();
    for (int i = 0; i < 16; ++i) {
        int guard = 0;
        while (seq.currentStep() != i && guard < 7000) {
            seq.tick(0);
            ++guard;
        }
        CHECK(seq.currentStep() == i);
        seq.recordEndless(60 + i, 0.7f);
    }
    for (int i = 0; i < 16; ++i) {
        CHECK(seq.endlessNote(i) == 60 + i);
    }
    seq.setRecording(false);

    seq.stop();
    seq.start();
    const auto triggers = runClock(seq, 20000);
    REQUIRE(triggers.size() >= 4);
    CHECK(triggers[0].note == 60);
    CHECK(triggers[1].note == 61);
    CHECK(triggers[3].note == 63);
}

TEST_CASE("sequencer: arpeggiator walks held notes and octaves") {
    nop::Sequencer seq;
    seq.prepare(48000.0);
    seq.setBpm(120.0f);
    seq.setType(nop::SeqType::Arp);
    seq.setEnabled(true);
    seq.setParam(8, 1.0f / 3.0f);  // 1/16
    seq.setParam(9, 0.0f);         // up
    seq.setParam(10, 1.0f / 3.0f); // two octaves
    seq.addHeld(60);
    seq.addHeld(64);
    seq.addHeld(67);
    CHECK(seq.heldCount() == 3);
    CHECK(seq.heldNote(0) == 60);
    CHECK(seq.heldNote(2) == 67);
    seq.start();

    const auto triggers = runClock(seq, 50000);
    REQUIRE(triggers.size() >= 6);
    CHECK(triggers[0].note == 60);
    CHECK(triggers[1].note == 64);
    CHECK(triggers[2].note == 67);
    CHECK(triggers[3].note == 72);
    CHECK(triggers[4].note == 76);
    CHECK(triggers[5].note == 79);
    CHECK(triggers[1].frame > 5500);

    seq.stop();
    seq.removeHeld(64);
    CHECK(seq.heldCount() == 2);
    CHECK(seq.heldNote(0) == 60);
    CHECK(seq.heldNote(1) == 67);
    seq.clearHeld();
    CHECK(seq.heldCount() == 0);
}

TEST_CASE("sequencer: arp down and up-down modes") {
    nop::Sequencer down;
    down.prepare(48000.0);
    down.setType(nop::SeqType::Arp);
    down.setEnabled(true);
    down.setParam(9, 1.0f / 3.0f);
    down.addHeld(60);
    down.addHeld(64);
    down.addHeld(67);
    down.start();
    auto triggers = runClock(down, 20000);
    REQUIRE(triggers.size() >= 3);
    CHECK(triggers[0].note == 67);
    CHECK(triggers[1].note == 64);
    CHECK(triggers[2].note == 60);

    nop::Sequencer updown;
    updown.prepare(48000.0);
    updown.setType(nop::SeqType::Arp);
    updown.setEnabled(true);
    updown.setParam(9, 2.0f / 3.0f);
    updown.addHeld(60);
    updown.addHeld(64);
    updown.addHeld(67);
    updown.start();
    triggers = runClock(updown, 30000);
    REQUIRE(triggers.size() >= 5);
    CHECK(triggers[0].note == 60);
    CHECK(triggers[1].note == 64);
    CHECK(triggers[2].note == 67);
    CHECK(triggers[3].note == 64);
    CHECK(triggers[4].note == 60);
}

TEST_CASE("sequencer: tombola is deterministic and stays in the chord") {
    auto make = [] {
        auto seq = std::make_unique<nop::Sequencer>();
        seq->prepare(48000.0);
        seq->setType(nop::SeqType::Tombola);
        seq->setEnabled(true);
        seq->setParam(13, 1.0f);
        seq->setParam(10, 0.0f);
        seq->addHeld(60);
        seq->addHeld(67);
        seq->start();
        return seq;
    };
    auto a = make();
    auto b = make();
    const auto ta = runClock(*a, 30000);
    const auto tb = runClock(*b, 30000);
    REQUIRE(!ta.empty());
    REQUIRE(ta.size() == tb.size());
    for (size_t i = 0; i < ta.size(); ++i) {
        CHECK(ta[i].frame == tb[i].frame);
        CHECK(ta[i].note == tb[i].note);
        CHECK((ta[i].note == 60) + (ta[i].note == 67) == 1);
    }
}

TEST_CASE("engine: pattern sequencer plays and records into the tape") {
    nop::Engine engine;
    engine.prepare(48000.0, 360.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.setArmedTrack(0);
    engine.sequencer().setType(nop::SeqType::Pattern);
    engine.sequencer().setEnabled(true);
    engine.sequencer().setStepNote(0, 0, 69);
    engine.sequencer().setStepNote(0, 4, 72);
    engine.sequencer().setBpm(120.0f);

    std::vector<float> buffer(480 * 2);
    engine.setPlaying(true);
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    engine.render(buffer.data(), 480, 2);
    CHECK(rmsFrames(buffer) > 5000);

    engine.setRecording(true);
    for (int block = 0; block < 40; ++block) {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        engine.render(buffer.data(), 480, 2);
    }
    engine.setRecording(false);
    CHECK(engine.tapeUsedLength(0) > 8000);

    engine.setPlaying(false);
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    engine.render(buffer.data(), 480, 2);
    CHECK(engine.sequencer().currentStep() >= 0);
}

TEST_CASE("engine: arp holds notes while transport runs") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.sequencer().setType(nop::SeqType::Arp);
    engine.sequencer().setEnabled(true);
    engine.setPlaying(true);
    engine.noteOn(60, 1.0f);
    engine.noteOn(64, 1.0f);
    std::vector<float> buffer(480 * 2);
    for (int block = 0; block < 10; ++block) {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        engine.render(buffer.data(), 480, 2);
    }
    CHECK(engine.sequencer().heldCount() == 2);
    CHECK(rmsFrames(buffer) > 1000);

    engine.noteOff(60);
    engine.noteOff(64);
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    engine.render(buffer.data(), 480, 2);
    CHECK(engine.sequencer().heldCount() == 0);
}

TEST_CASE("engine: sequencer state round-trips through the project") {
    const auto dir =
        std::filesystem::temp_directory_path() / "nop-seq-project";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    auto& seq = engine.sequencer();
    seq.setType(nop::SeqType::Pattern);
    seq.setEnabled(true);
    seq.setBpm(96.0f);
    seq.setParam(0, 0.9f);
    seq.setParam(2, 0.5f);
    seq.setStepNote(2, 7, 55);
    seq.setStepVelocity(2, 7, 0.4f);
    seq.setEndlessNote(9, 61);
    seq.selectStep(7);
    REQUIRE(engine.saveProject(dir.string()));

    nop::Engine restored;
    restored.prepare(48000.0, 0.0);
    REQUIRE(restored.loadProject(dir.string()));
    const auto& rseq = restored.sequencer();
    CHECK(rseq.type() == nop::SeqType::Pattern);
    CHECK(rseq.enabled());
    CHECK(rseq.bpm() == doctest::Approx(96.0f).epsilon(0.002));
    CHECK(rseq.param(0) == doctest::Approx(0.9f));
    CHECK(rseq.param(2) == doctest::Approx(0.5f));
    CHECK(rseq.stepNote(2, 7) == 55);
    CHECK(rseq.stepVelocity(2, 7) == doctest::Approx(0.4f));
    CHECK(rseq.endlessNote(9) == 61);
    CHECK(rseq.selectedStep() == 7);
}

TEST_CASE("engine: arp runs without the tape transport") {
    nop::Engine engine;
    engine.prepare(48000.0, 0.0);
    engine.setLiveLevel(1.0f);
    engine.setMasterLevel(1.0f);
    engine.sequencer().setType(nop::SeqType::Arp);
    engine.sequencer().setEnabled(true);
    engine.sequencer().setParam(10, 1.0f);  // four octaves
    engine.noteOn(60, 1.0f);

    std::vector<float> buffer(480 * 2);
    for (int block = 0; block < 20; ++block) {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        engine.render(buffer.data(), 480, 2);
    }
    CHECK_FALSE(engine.playing());
    CHECK(engine.sequencer().heldCount() == 1);
    CHECK(engine.sequencer().currentStep() > 0);
    CHECK(rmsFrames(buffer) > 1000);

    engine.noteOff(60);
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    engine.render(buffer.data(), 480, 2);
    CHECK(engine.sequencer().heldCount() == 0);
}
