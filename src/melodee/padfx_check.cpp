// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-padfx-check: Found OS 0.9.2's Pad FX through the shell, as a hand plays it (Worn PK, 2026-11-29: "I want to
// ensure that pad pressure will not be involved with Mix at all and that it is strictly done by the Mix setting").
//   1. Pressure: a held punch-in pressed hard, then soft, sounds exactly as before, K3's MIX alone its amount, and its
//      pad's pressure goes nowhere (no command at all, so not to the track's notes either); its strike's velocity sets
//      nothing either. A note held on Stage still sends its pressure, so the count is watching.
//   2. The banks: TIME and TONE as the mockup has them, a new project on TIME, the top row dark, the wheel picking a
//      punch-in's cards without playing it, GENERATE first on a Generate kit.
//   3. The project: settings turned and a punch kept with them come back from the file the same; an older project,
//      written by Found OS 0.9.1's own code (core/tests/fixtures/pad-fx-0.9.1.mlp), opens on TIME at the start
//      values, its kept punches all still in the pattern (Gate, Melodee's Echo and Half Speed no longer on the pads),
//      the page drawing it, and saved again with them as they were.
//   5. Text: every one of the 24's name on the pads and in the bar's name column, every label and every value a card
//      can show (each choice; a range's ends and start), and the held punch-in sheet: none cut or under the floor; the
//      header names the bank.
// (4, the runaway stress, is core's: core/tests/runaway_tests.cpp.) --melodee-padfx-table prints the 24's knobs as the
// cards show them, for tests/test_found.py to hold against the mockup's knobs.json. Run by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/pad_fx_info.h"
#include "melodee/engine/sampler.h"
#include "melodee/model/project_file.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/app.h"
#include "runtime/screen.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;

class PadFxCheck {
public:
    unsigned run() {
        start();
        banks();
        pressure();
        stop_twice(); // before files(), which switches to a copy of the project whose tone no card holds
        files();
        text();
        std::printf("MELODEE_PADFX_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds them, so the shell goes first
    std::unique_ptr<SampleLibrary> library;
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    SampleData tone;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    fs::path folder;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    // Track 1 a kit whose pad 1 is ten seconds of a steady 0.2 (it reaches the master steady, so any change in a punch's
    // amount shows).
    void start() {
        folder = fs::temp_directory_path() / ("found-os-padfx-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        for (const auto& f : {folder / "Samples", folder / "Projects", folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        setenv("MELODEE_SAMPLES", (folder / "Samples").c_str(), 1);
        setenv("MELODEE_PROJECTS", (folder / "Projects").c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        library = std::make_unique<SampleLibrary>(host);
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->set_library(library.get());
        auto& project = shell->project();
        load_sound(project.tracks[0], EngineKind::Sampler, 0);
        project.tracks[0].set_name("KIT");
        std::snprintf(project.samples.edit(0).path, sizeof(SampleRef::path), "%s", (folder / "Samples" / "Tone.wav").c_str());
        project.samples.edit(0).frames = 441000;
        project.tracks[0].pads[0].sample = 0;
        shell->load_engine();
        tone.frames = 441000; tone.left.assign(tone.frames, 0.2f); tone.right.assign(tone.frames, 0.2f);
        expect(host.offer_sample(0, &tone), "the kit's tone offered");
        shell->context().select_track(0);
        blocks(4);
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 30) std::printf("MELODEE_PADFX_CHECK failed: %s\n", what.c_str());
    }
    // A project switched to: the MIDI thread's passes and the audio thread's blocks until it is in (the Loading sheet gone).
    void settle() {
        // Its sample (the tone's file is not on a card here) is never read: the sheet gives up after 20 s with nothing in.
        for (int n = 0; n < 1200 && (shell->ui().loading || n < 8); ++n) {
            store->service(*platform);
            now += 25;
            shell->lights(*lights, now);
            blocks(1);
        }
        expect(!shell->ui().loading, "the project loaded");
    }
    // `n` blocks of the engine; the last block's first left sample, as it left the master.
    int32_t blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
        }
        return audio[0];
    }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
    }
    void tap(SurfaceButton b) { button(b, true); button(b, false); }
    void pad(unsigned p, bool down, uint8_t velocity = 100) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? velocity : 0;
        now += 50;
        shell->surface(e, now);
    }
    void press(unsigned p, uint8_t value) { // the pad's pressure (poly aftertouch), as the MPC sends it while it is held
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = 0xa0;
        e.midi.key = uint8_t(p);
        e.midi.value = value;
        now += 50;
        shell->surface(e, now);
    }
    void wheel(int delta) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::Wheel);
        e.input.delta = delta;
        now += 50;
        shell->surface(e, now);
    }
    // A card turned to `value`, as a pot turned there sets it (Context::apply()).
    void turn(unsigned slot, unsigned knob, int value) {
        const auto& pi = pad_fx_at(slot).params[knob];
        shell->context().apply(Binding {Binding::Kind::PadFxParam, int32_t(slot * 4 + knob), pi.min, pi.max, shell->project().pad_fx_settings[slot][knob]}, value);
    }
    // Found OS 0.10.16 and 0.10.17, STOP pressed twice (Worn PK, 2026-12-05: "double pressing stop to kill all sound", as
    // the Live 3's double click; then "a single stop press kills all sounds", which 0.10.16 did on any press while
    // stopped), through the shell. Two presses within half a second ask the engine for Sound Off and MIDI out for its
    // panic (All Sound Off on every channel), post no notice, leave nothing heard and the project unmarked; one press is
    // a stop, or All Notes Off while stopped, never a cut; two presses 600 ms apart are two single ones; a third quick
    // press starts a pair of its own; SHIFT + STOP stays All Notes Off; STOP twice while playing stops, then cuts.
    void stop_twice() {
        auto& c = shell->context();
        if (host.playing()) { tap(SurfaceButton::Stop); blocks(4); }
        auto silent = [&] { for (auto v : audio) if (v) return false; return true; };
        auto offs = host.sound_offs_done();
        auto panics = c.midi_panics;
        const bool dirty = c.dirty;
        auto strike = [&] { c.send({Command::Type::PadNote, 0, 0, 0, 100}); blocks(8); }; // the kit's pad 1, as a hit plays it (the pads play Pad FX here)
        auto cuts = [&] { return host.sound_offs_done() - offs; };
        strike();
        expect(!silent(), "pad 1's tone sounds");
        now += 1000; tap(SurfaceButton::Stop); blocks(8);
        expect(cuts() == 0 && c.midi_panics == panics, "one STOP while stopped: no cut (All Notes Off, as before)");
        now += 1000; button(SurfaceButton::Shift, true); tap(SurfaceButton::Stop); button(SurfaceButton::Shift, false); blocks(8);
        expect(cuts() == 0 && c.midi_panics == panics, "SHIFT + STOP: All Notes Off, not Sound Off");
        now += 1000; tap(SurfaceButton::Stop); now += 600; tap(SurfaceButton::Stop); blocks(8);
        expect(cuts() == 0, "two presses 600 ms apart: two single ones, no cut");
        strike();
        expect(!silent(), "pad 1's tone sounds again");
        const std::string notice_before = shell->ui().notice;
        const auto notice_at = shell->ui().notice_at;
        now += 1000; tap(SurfaceButton::Stop); tap(SurfaceButton::Stop); // 100 ms apart
        blocks(8); // 10 ms of fade and a block either side
        expect(cuts() == 1, "STOP twice quickly: Sound Off done (" + std::to_string(cuts()) + ")");
        expect(c.midi_panics == panics + 1 && c.sound_offs >= 1, "and MIDI out's panic asked");
        expect(std::string(shell->ui().notice) == notice_before && shell->ui().notice_at == notice_at, "and no notice");
        expect(silent() && blocks(20) == 0 && silent(), "and nothing heard after it");
        expect(c.dirty == dirty, "and the project not marked changed by it");
        tap(SurfaceButton::Stop); blocks(4);
        expect(cuts() == 1, "a third quick press: no second cut");
        tap(SurfaceButton::Stop); blocks(8);
        expect(cuts() == 2, "a fourth: a pair of its own, a cut");
        now += 1000; tap(SurfaceButton::Play); blocks(10);
        expect(host.playing(), "PLAY plays");
        now += 1000; tap(SurfaceButton::Stop); blocks(4);
        expect(!host.playing() && cuts() == 2, "STOP while playing only stops");
        now += 1000; tap(SurfaceButton::Play); blocks(10);
        now += 1000; tap(SurfaceButton::Stop); tap(SurfaceButton::Stop); blocks(8);
        expect(!host.playing() && cuts() == 3, "STOP twice quickly while playing: stops, then cuts");
    }
    int pad_of(unsigned bank, PunchKind kind) {
        for (unsigned n = 0; n < 16; ++n) if (punch_on_pad(bank, n) == int(kind)) return int(n);
        return -1;
    }

    // 2. A new project on TIME; TIME and TONE as the mockup has them; the top row dark; the wheel picks without playing.
    void banks() {
        auto& c = shell->context();
        const auto& ui = shell->ui();
        expect(shell->project().pad_fx_bank == 0 && Project {}.pad_fx_bank == 0, "a new project opens on TIME");
        c.open(PageId::Punch);
        expect(ui.page == PageId::Punch, "Pad FX open");
        static const char* const time_names[] {"Loop 1/4", "Loop 1/8", "Loop 1/16", "Stutter", "Trance Gate", "Shuffle", "Reverse", "Spin",
                                               "Tape stop", "Pitch down", "Pitch up", "Echo"};
        static const char* const tone_names[] {"Sweep down", "Sweep up", "Low", "Phone", "Drive", "LoFi", "Bitcrush", "Cassette", "Chorus",
                                               "Phaser", "Reverb", "Delay"}; // Found OS 0.9.3: Reverb in Vinyl's place
        bool names_ok = true, dark = true;
        for (unsigned n = 0; n < 12; ++n) {
            names_ok &= std::string(punch_title(PunchKind(punch_on_pad(0, n)))) == time_names[n] && std::string(pad_fx_at(n).name) == time_names[n];
            names_ok &= std::string(punch_title(PunchKind(punch_on_pad(1, n)))) == tone_names[n] && std::string(pad_fx_at(12 + n).name) == tone_names[n];
        }
        for (unsigned n = 12; n < 16; ++n) dark &= punch_on_pad(0, n) < 0 && punch_on_pad(1, n) < 0;
        expect(names_ok, "TIME's and TONE's twelve in the mockup's order");
        expect(dark, "pads 13-16 dark on both");
        tap(SurfaceButton::Plus);
        expect(shell->project().pad_fx_bank == 1, "Plus: TONE");
        tap(SurfaceButton::Plus);
        expect(shell->project().pad_fx_bank == 0, "Plus again: TIME (two banks off a Generate kit)");
        // The wheel: from pad 1's Loop 1/4 (nothing pressed yet), three on: Stutter's cards, nothing played; at the end it stops.
        expect(punch_in_hand(shell->project(), ui) == int(PunchKind::Loop4), "nothing pressed: pad 1's cards");
        const uint32_t sent = c.sent;
        wheel(3);
        expect(punch_in_hand(shell->project(), ui) == int(PunchKind::Stutter) && c.sent == sent && host.live_punches() == 0,
               "the wheel: Stutter's cards, nothing sent, nothing sounding");
        wheel(40);
        expect(punch_in_hand(shell->project(), ui) == int(PunchKind::PadEcho), "the wheel stops at pad 12");
        wheel(-40);
        expect(punch_in_hand(shell->project(), ui) == int(PunchKind::Loop4), "and at pad 1");
        // The cards are the punch-in's own: Echo's TIME, REPEATS, SEND; Tape stop's LENGTH alone.
        shell->ui().punch_selected = int8_t(PunchKind::PadEcho);
        auto cards = page_bindings(shell->project(), shell->ui(), shell->context().pattern(), false);
        expect(cards[0].kind == Binding::Kind::PadFxParam && cards[0].id == 11 * 4 && cards[1].id == 11 * 4 + 1 && cards[2].id == 11 * 4 + 2,
               "Echo's K1-K3 its own");
        shell->ui().punch_selected = int8_t(PunchKind::TapeStop);
        cards = page_bindings(shell->project(), shell->ui(), shell->context().pattern(), false);
        expect(cards[0].kind == Binding::Kind::PadFxParam && cards[1].kind == Binding::Kind::None && cards[2].kind == Binding::Kind::None,
               "Tape stop: LENGTH alone");
        auto shift = shift_bindings(shell->project(), shell->ui(), shell->context().pattern());
        expect(shift[0].kind == Binding::Kind::None && shift[1].kind == Binding::Kind::None && shift[2].kind == Binding::Kind::None,
               "no Shift row of its own (depth, snap and tail gone)");
    }

    // 1. Pad pressure never touches a punch-in (Worn PK, 2026-11-29).
    void pressure() {
        auto& c = shell->context();
        auto& project = shell->project();
        c.open(PageId::Punch);
        project.punch_target = 0; // the master: the kit's tone goes through it
        while (project.pad_fx_bank != 1) tap(SurfaceButton::Plus);
        host.send({Command::Type::NoteOn, 0, 0, uint16_t(sampler_first_note), 127}); // the kit's tone, held
        const int32_t dry = blocks(40);
        expect(dry != 0, "the tone reaches the master");
        const int crush = pad_of(1, PunchKind::Bitcrush);
        turn(18, 2, 60); // Bitcrush's MIX: 60%
        pad(unsigned(crush), true, 127);
        const int32_t held = blocks(40);
        expect(held != dry, "Bitcrush held at MIX 60 changes the sound (" + std::to_string(held) + " against " + std::to_string(dry) + ")");
        // Hard, then soft: exactly as before, and nothing sent anywhere.
        const uint32_t sent = c.sent;
        press(unsigned(crush), 127);
        const int32_t hard = blocks(40);
        press(unsigned(crush), 3);
        const int32_t soft = blocks(40);
        press(unsigned(crush), 0);
        const int32_t none = blocks(40);
        expect(hard == held && soft == held && none == held,
               "pressed hard, soft, let up: K3's amount exactly (" + std::to_string(hard) + ", " + std::to_string(soft) + ", " + std::to_string(none) +
               " against " + std::to_string(held) + ")");
        expect(c.sent == sent, "a held punch-in's pressure sends nothing: not a depth, not to the track's notes (" + std::to_string(c.sent - sent) + " sent)");
        // Only K3 moves it: MIX 100, then 60 again.
        turn(18, 2, 100);
        const int32_t full = blocks(40);
        turn(18, 2, 60);
        expect(full != held && blocks(40) == held, "K3 alone sets how much is heard");
        pad(unsigned(crush), false);
        blocks(10);
        // The strike: struck softly, it sounds as struck hard.
        pad(unsigned(crush), true, 5);
        const int32_t light = blocks(40);
        expect(light == held, "a soft strike sets nothing (" + std::to_string(light) + " against " + std::to_string(held) + ")");
        pad(unsigned(crush), false);
        blocks(10);
        host.send({Command::Type::NoteOff, 0, 0, uint16_t(sampler_first_note)});
        // The count is watching: on Stage, a kit pad held as a note sends its pressure (Settings > PADS > Pad pressure, On).
        c.open(PageId::Stage);
        expect(shell->ui().settings.pressure, "Pad pressure On, as it starts");
        pad(0, true, 100);
        const uint32_t before = c.sent;
        press(0, 90);
        expect(c.sent > before, "a note's pressure still goes to its note (" + std::to_string(c.sent - before) + " sent)");
        pad(0, false);
        blocks(4);
    }

    // 3. Settings and kept punches through the file; an older project.
    void files() {
        auto& c = shell->context();
        auto& project = shell->project();
        c.open(PageId::Punch);
        project.punch_target = 1;
        turn(23, 1, 1);   // Delay: Dub
        turn(23, 2, 35);  // its SEND
        turn(3, 1, 25);   // Stutter's GAP
        turn(7, 0, 4);    // Spin: 1/64
        turn(18, 2, 45);  // Bitcrush's MIX
        // Play, Bitcrush for a beat, KEEP: the kept punch keeps MIX 45 though K3 turns on after.
        while (project.pad_fx_bank != 1) tap(SurfaceButton::Plus);
        tap(SurfaceButton::Play);
        blocks(200);
        const int crush = pad_of(1, PunchKind::Bitcrush);
        pad(unsigned(crush), true);
        blocks(200);
        pad(unsigned(crush), false);
        blocks(20);
        tap(SurfaceButton::TopRight); // B3 KEEP
        const auto& kept = shell->patterns().at[0][project.tracks[0].pattern].punches;
        expect(kept.size() == 1 && kept[0].kind == uint8_t(PunchKind::Bitcrush) && kept[0].own && kept[0].settings[2] == 45,
               "KEEP: Bitcrush kept with its MIX 45 (" + std::to_string(kept.size()) + " kept)");
        turn(18, 2, 80);
        expect(kept.size() == 1 && kept[0].settings[2] == 45, "turned after: the kept one keeps what it was played with");
        tap(SurfaceButton::Stop);
        blocks(10);
        // Through the file.
        auto bytes = save_project(project, shell->patterns());
        auto back = std::make_unique<Project>();
        auto back_patterns = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_patterns).empty(), "the project reads back");
        expect(back->pad_fx_settings == project.pad_fx_settings && back->pad_fx_bank == 1, "every punch-in's settings and the bank, as saved");
        expect(back->pad_fx_settings[23][1] == 1 && back->pad_fx_settings[23][2] == 35 && back->pad_fx_settings[3][1] == 25 && back->pad_fx_settings[7][0] == 4,
               "Delay Dub at SEND 35, Stutter's GAP 25, Spin 1/64");
        expect(back_patterns->at[0][project.tracks[0].pattern].punches == kept, "the kept punch with its own settings");
        c.switch_to(*back, *back_patterns, {});
        settle();
        expect(shell->project().pad_fx_settings == back->pad_fx_settings && shell->project().pad_fx_bank == 1, "opened: the same");

        // An older project, written by Found OS 0.9.1 (core 2a57b20): Melodee 2 in view, a depth, snap and tail set, and on
        // track 1's first pattern kept Low, Gate, Melodee's Echo and the MPC's Half Speed a beat apart.
        std::ifstream in(fs::path("core/tests/fixtures/pad-fx-0.9.1.mlp"), std::ios::binary);
        std::vector<uint8_t> old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        expect(old.size() == 4956, "the 0.9.1 fixture is there (" + std::to_string(old.size()) + " bytes)");
        auto older = std::make_unique<Project>();
        auto older_patterns = std::make_unique<PatternBank>();
        expect(load_project(old, *older, *older_patterns).empty(), "the 0.9.1 project reads");
        c.switch_to(*older, *older_patterns, {});
        settle();
        const auto& p = shell->project();
        expect(p.pad_fx_bank == 0, "an older project opens on TIME (its Melodee 2 stays in the file as it was)");
        expect(p.pad_fx_settings == pad_fx_starts, "every punch-in at its start values");
        const auto& old_kept = shell->patterns().at[0][0].punches;
        expect(old_kept.size() == 4 && old_kept[1].kind == uint8_t(PunchKind::Gate) && old_kept[2].kind == uint8_t(PunchKind::Echo) &&
               old_kept[3].kind == uint8_t(PunchKind::HalfSpeed), "its kept punches all still in the pattern, the gone kinds too");
        c.select_track(0);
        c.open(PageId::Punch);
        for (bool erase : {false, true}) { // the page draws them (the gone ones not), Erase held too
            shell->ui().erase = erase;
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            snap->pattern = shell->patterns().at[0][0];
            std::vector<ui::TextIssue> issues;
            draw(*snap, issues);
            expect(issues.empty(), std::string("the page with an older project's kept punches") + (erase ? ", Erase held" : ""));
        }
        shell->ui().erase = false;
        auto again = std::make_unique<Project>();
        auto again_patterns = std::make_unique<PatternBank>();
        expect(load_project(save_project(shell->project(), shell->patterns()), *again, *again_patterns).empty() &&
               again_patterns->at[0][0].punches == old_kept && again->punch_bank == 1 && again->punch_depth == 64,
               "saved again: the kept punches and Melodee's old settings as they were");
        // A project written by Found OS 0.9.2-test (core/tests/fixtures/pad-fx-0.9.2.mlp): TONE in view, Cassette at Seasick and
        // WEAR 70 before it had WOBBLE, and kept Vinyl, Cassette and Low. It opens with WOBBLE at its start (67%), the kept
        // Vinyl as it was (Vinyl left TONE: the page doesn't draw it, the engine doesn't play it), and draws.
        {
            std::ifstream in92(fs::path("core/tests/fixtures/pad-fx-0.9.2.mlp"), std::ios::binary);
            std::vector<uint8_t> bytes92((std::istreambuf_iterator<char>(in92)), std::istreambuf_iterator<char>());
            auto p92 = std::make_unique<Project>();
            auto patterns92 = std::make_unique<PatternBank>();
            expect(bytes92.size() == 5155 && load_project(bytes92, *p92, *patterns92).empty(), "the 0.9.2 project reads");
            c.switch_to(*p92, *patterns92, {});
            settle();
            const auto& q = shell->project();
            const auto& cassette = q.pad_fx_settings[size_t(pad_fx_slot(unsigned(PunchKind::Cassette)))];
            expect(q.pad_fx_bank == 1 && cassette[0] == 1 && cassette[1] == 67 && cassette[2] == 70,
                   "0.9.2's Cassette opens with WOBBLE at 67%, its WARBLE and WEAR as saved (" + std::to_string(cassette[1]) + ")");
            const auto& kept92 = shell->patterns().at[0][0].punches;
            expect(kept92.size() == 3 && kept92[0].kind == uint8_t(PunchKind::Vinyl) && kept92[0].settings[0] == 40 && kept92[1].settings[1] == 67,
                   "its kept Vinyl as it was, its kept Cassette at WOBBLE 67%");
            expect(pad_fx_slot(unsigned(PunchKind::Vinyl)) < 0 && punch_on_pad(1, 7) == int(PunchKind::Cassette) && punch_on_pad(1, 10) == int(PunchKind::PadReverb),
                   "TONE: Cassette on pad 8, Reverb on 11, no Vinyl");
            c.select_track(0);
            c.open(PageId::Punch);
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            snap->pattern = shell->patterns().at[0][0];
            std::vector<ui::TextIssue> issues;
            draw(*snap, issues);
            expect(issues.empty(), "the page with 0.9.2's kept punches");
        }
        // Back to a fresh project for the text checks.
        auto fresh = std::make_unique<Project>();
        auto fresh_patterns = std::make_unique<PatternBank>();
        *fresh = Project {};
        load_sound(fresh->tracks[0], EngineKind::Sampler, 0);
        fresh->tracks[0].set_name("KIT");
        c.switch_to(*fresh, *fresh_patterns, {});
        settle();
    }

    void draw(const Snapshot& snap, std::vector<ui::TextIssue>& issues) {
        juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
        juce::Graphics g(image);
        ui::use_palette(snap.ui.settings.palette);
        ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : snap.ui.settings.font);
        ui::Paint p(g);
        ui::audit_text(&issues);
        page_spec(snap.ui.page).draw(p, snap);
        draw_overlays(p, snap);
        ui::audit_text(nullptr);
    }

    // 5. Every string fits; the header names the bank.
    void text() {
        auto& c = shell->context();
        auto& project = shell->project();
        c.select_track(0);
        c.open(PageId::Punch);
        project.punch_target = 1;
        unsigned drawn = 0, wanted = 7; // the six rows' and the held sheet's, and each value below
        std::string why;
        // In IBM Plex, the face Found OS starts in and Worn PK's (Settings {}.font): every string fits or the check fails. The
        // other faces Settings offers are drawn too and what they cut is counted, for the report, not failed.
        std::vector<std::set<std::string>> elsewhere(ui::face_count());
        auto look = [&](const std::string& what) {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            snap->pattern = shell->patterns().at[0][project.tracks[0].pattern];
            for (unsigned face = 0; face < ui::face_count(); ++face) {
                snap->ui.settings.font = uint8_t(face);
                std::vector<ui::TextIssue> issues;
                draw(*snap, issues);
                for (const auto& i : issues) {
                    if (face != Settings {}.font) { elsewhere[face].insert(i.text.toStdString()); continue; }
                    why += " [" + what + ": \"" + i.text.toStdString() + "\" " + std::to_string(int(i.needed)) + " in " + std::to_string(int(i.box)) + "]";
                }
            }
            snap->ui.settings.font = Settings {}.font;
            ++drawn;
            // The header: the PAD FX chip, then the bank's name, within the two it draws.
            const auto h = pad_fx_header(*snap);
            const std::string bank = punch_bank_name(project.pad_fx_bank);
            bool named = false;
            for (size_t k = 0; k < std::min<size_t>(2, h.left.size()); ++k) named |= h.left[k].text.toStdString() == bank;
            if (!named) why += " [" + what + ": the header has no " + bank + "]";
        };
        for (unsigned bank = 0; bank < punch_banks; ++bank) {
            project.pad_fx_bank = uint8_t(bank);
            for (unsigned n = 0; n < 12; ++n) {
                const unsigned slot = bank * 12 + n;
                const auto& info = pad_fx_at(slot);
                shell->ui().punch_selected = int8_t(info.kind);
                // Every value each knob shows: each choice, a range's ends, start and middle.
                for (unsigned k = 0; k < punch_params; ++k) {
                    const auto& pi = info.params[k];
                    if (!pi.label) continue;
                    std::vector<int> values;
                    if (pi.format == Format::Choice) for (int v = pi.min; v <= pi.max; ++v) values.push_back(v);
                    else values = {pi.min, pi.initial, (pi.min + pi.max) / 2, pi.max};
                    wanted += unsigned(values.size());
                    for (int v : values) {
                        project.pad_fx_settings[slot][k] = int16_t(v);
                        look(std::string(info.name) + " " + pi.label + "=" + std::to_string(v));
                    }
                    project.pad_fx_settings[slot][k] = pi.initial;
                }
            }
            // The bar's rows: every one of the bank's names in the name column, four kept at a time.
            auto& pattern = shell->patterns().at[0][project.tracks[0].pattern];
            const uint32_t q = pattern.length / 4;
            for (unsigned first = 0; first < 12; first += 4) {
                pattern.punches.clear();
                for (unsigned n = 0; n < 4; ++n) pattern.punches.push_back({n * q, q / 2, uint8_t(punch_on_pad(bank, first + n)), 0, 100, 2, 0});
                c.sync_pattern(0, project.tracks[0].pattern);
                look(std::string(punch_bank_name(bank)) + " rows from pad " + std::to_string(first + 1));
            }
            pattern.punches.clear();
        }
        // The bar's name column: all 24 as written in IBM Plex (Worn PK's face, the one Found OS starts in) at the type's
        // floor, so none is turned to capitals or drawn narrow (pages/common.cpp cells_in_capitals(), ui/paint.cpp
        // narrow_for()); at 68 px "Sweep down" (65.3 px) did not fit its 62.
        {
            juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
            juce::Graphics g(image);
            ui::Paint p(g);
            ui::use_face(Settings {}.font);
            float widest = 0;
            std::string name;
            for (unsigned slot = 0; slot < pad_fx_count; ++slot) {
                const float w = p.width(pad_fx_at(slot).name, ui::plain(ui::colour::text, ui::type::small, ui::Weight::SemiBold));
                if (w > widest) { widest = w; name = pad_fx_at(slot).name; }
            }
            char text[160];
            std::snprintf(text, sizeof text, "the name column (%.0f px) holds the widest of the 24 as written in %s: %s, %.1f px in %.0f", double(pad_fx_name_column),
                          ui::face_name(Settings {}.font), name.c_str(), double(widest), double(pad_fx_name_column - 6));
            expect(widest <= pad_fx_name_column - 6 + 0.5f, text);
            std::printf("MELODEE_PADFX_CHECK %s\n", text);
        }
        // The held punch-in sheet on a Generate kit.
        project.tracks[0].layout = PadLayout::Generate;
        shell->ui().pad_fx_down = true; shell->ui().pad_fx_used = true; shell->ui().pad_fx_at = now - 1000; shell->ui().generate_held = 1u << 12;
        {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            std::vector<ui::TextIssue> issues;
            draw(*snap, issues);
            ++drawn;
            for (const auto& i : issues) why += " [held sheet: \"" + i.text.toStdString() + "\"]";
        }
        shell->ui().pad_fx_down = false; shell->ui().generate_held = 0;
        project.tracks[0].layout = PadLayout::Scale;
        project.pad_fx_bank = 0;
        expect(drawn == wanted && drawn > 200 && why.empty(),
               "every name, label and value fits, and the header names the bank (" + std::to_string(drawn) + " drawn)" + why.substr(0, 1500));
        std::printf("MELODEE_PADFX_CHECK screens=%u\n", drawn);
        for (unsigned face = 0; face < elsewhere.size(); ++face) {
            if (elsewhere[face].empty()) continue;
            std::string list;
            for (const auto& t : elsewhere[face]) list += (list.empty() ? "" : ", ") + t;
            std::printf("MELODEE_PADFX_CHECK not failed, in %s: cut %s\n", ui::face_name(face), list.c_str());
        }
    }
};

} // namespace

int padfx_check() {
    auto check = std::make_unique<PadFxCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

// The 24's knobs as their cards show them, one JSON line each, for tests/test_found.py to hold against the mockup's
// knobs.json (tests/fixtures/pad_fx_knobs.json): the bank, pad, name, and each knob's label, its start value and unit,
// its gauge there, its least and most, and every choice a choice knob has.
int padfx_table() {
    auto text = [](const std::string& s) {
        std::string out = "\"";
        for (char ch : s) { if (ch == '"' || ch == '\\') out += '\\'; out += ch; }
        return out + "\"";
    };
    auto shown = [&](PunchKind kind, unsigned k, int v) {
        const auto s = pad_fx_show(kind, k, v);
        return "{\"value\": " + text(s.value) + ", \"unit\": " + text(s.unit) + "}";
    };
    for (unsigned slot = 0; slot < pad_fx_count; ++slot) {
        const unsigned bank = slot / 12, pad = slot % 12;
        const auto& info = pad_fx_at(slot);
        std::string line = "{\"bank\": " + text(punch_bank_name(bank)) + ", \"pad\": " + std::to_string(pad + 1) + ", \"name\": " + text(info.name)
                         + ", \"on_pad\": " + std::to_string(punch_on_pad(bank, pad) == int(info.kind) ? 1 : 0) + ", \"knobs\": [";
        for (unsigned k = 0; k < punch_params; ++k) {
            const auto& pi = info.params[k];
            if (k) line += ", ";
            if (!pi.label) { line += "null"; continue; }
            const auto start = pad_fx_show(info.kind, k, pi.initial);
            char fill[16];
            std::snprintf(fill, sizeof fill, "%.4f", double(gauge_of(pi, pi.initial)));
            line += "{\"label\": " + text(pi.label) + ", \"value\": " + text(start.value) + ", \"unit\": " + text(start.unit) + ", \"fill\": " + fill
                  + ", \"least\": " + shown(info.kind, k, pi.min) + ", \"most\": " + shown(info.kind, k, pi.max) + ", \"choices\": [";
            if (pi.format == Format::Choice)
                for (int v = pi.min; v <= pi.max; ++v) line += (v > pi.min ? ", " : "") + shown(info.kind, k, v);
            line += "]}";
        }
        std::printf("%s]}\n", line.c_str());
    }
    return 0;
}

} // namespace melodee
