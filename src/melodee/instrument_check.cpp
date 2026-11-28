// SPDX-License-Identifier: AGPL-3.0-only
// --melodee-instrument-check: Found OS's instrument rule through the shell, as a hand plays it (Worn PK, 2026-11-27:
// "One pad plays one note, nothing else"). On a keygroup or plug-in track a pad starts one note on Scale and on
// Chromatic, Render still plays its chord, 16 Levels says it is for kits, PAD BANK steps the octave A to H from the
// key's root (Bank A on Akai's octave 0) and Minus and Plus leave it, a project saved with Melodee's chords or 16
// Levels on an instrument opens and plays Scale, a Sample track opens Chop on Manual once its sample is on A01, and
// notes are named the Akai way (C3 is MIDI 60). The monkey test (src/melodee/monkey.cpp) holds the same rule across
// random hands. Run by tests/test_found.py.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include "runtime/app.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace melodee {
namespace {

class InstrumentCheck {
public:
    unsigned run() {
        start();
        auto& c = shell->context();
        auto& project = shell->project();
        project.root = 9; project.scale = 1; // A natural minor
        c.load_sound(0, EngineKind::Keygroup, 0);
        c.load_sound(1, EngineKind::Plugin, 0);
        c.select_track(0);
        c.open(PageId::Keys);

        // Note names, as Akai names them: MIDI 60 is C3, 33 is A0, 0 is C-2.
        expect(note_name(60) == "C3" && note_name(33) == "A0" && note_name(48) == "C2" && note_name(0) == "C-2",
               "note names the Akai way: 60 " + note_name(60) + ", 33 " + note_name(33));

        // A new keygroup track: Bank C, one note a pad, on Scale (A minor) and Chromatic.
        expect(project.tracks[0].octave == 2 && project.tracks[0].layout == PadLayout::Scale, "a new keygroup track: Bank C, Scale");
        expect(notes_of(0) == std::vector<int> {57}, "Scale, pad 1: one note, A (MIDI 57) " + said);
        expect(notes_of(2) == std::vector<int> {60}, "Scale, pad 3: one note, C (MIDI 60) " + said);
        layout(PadLayout::Chromatic);
        expect(notes_of(1) == std::vector<int> {58}, "Chromatic, pad 2: one note, A# (MIDI 58) " + said);
        layout(PadLayout::Scale);
        c.select_track(1);
        expect(notes_of(4) == std::vector<int> {64}, "a plug-in track on Scale, pad 5: one note, E (MIDI 64) " + said);
        c.select_track(0);
        c.open(PageId::Keys);

        // K3 LAYOUT on an instrument: Scale, Chromatic, (Drums on a plug-in track) and Render; no Chords, 16 Levels or Prog.
        {
            std::array<PadLayout, layout_choice_most> list {};
            const unsigned keygroup = layout_choices(project.tracks[0], list);
            bool none = true;
            for (unsigned n = 0; n < keygroup; ++n) none &= list[n] != PadLayout::Chords && list[n] != PadLayout::Prog && list[n] != PadLayout::Levels;
            expect(keygroup == 3 && list[0] == PadLayout::Scale && list[1] == PadLayout::Chromatic && list[2] == PadLayout::Render && none,
                   "a keygroup's LAYOUT: Scale, Chromatic, Render");
            const unsigned plugin = layout_choices(project.tracks[1], list);
            expect(plugin == 4 && list[2] == PadLayout::Drums && list[3] == PadLayout::Render, "a plug-in track's LAYOUT: Scale, Chromatic, Drums, Render");
            const auto cards = page_bindings(project, shell->ui(), c.pattern());
            expect(cards[2].kind == Binding::Kind::Layout && cards[2].max == 2, "Keys K3: LAYOUT over the three");
            const auto shifted = page_bindings(project, shell->ui(), c.pattern(), true);
            expect(shifted[2].kind != Binding::Kind::Transpose, "Keys Shift + K3: no Transpose on an instrument");
        }

        // Render still plays its chord: every note of the pad's chord at once.
        layout(PadLayout::Render);
        {
            const auto& chord = c.render_grid(0).pad[0];
            const auto heard = notes_of(0);
            expect(render_pads(project.tracks[0]) && chord.n >= 3 && heard.size() == chord.n, "Render, pad 1: its chord, " + std::to_string(heard.size()) + " notes");
        }
        layout(PadLayout::Scale);

        // 16 Levels on an instrument: a word, and the pads stay one note each.
        button(SurfaceButton::SixteenLevels, true); button(SurfaceButton::SixteenLevels, false);
        expect(!project.tracks[0].levels && std::string(shell->ui().notice) == "16 Levels: kits only", "16 Levels on a keygroup: " + std::string(shell->ui().notice));
        expect(notes_of(0).size() == 1, "and pad 1 plays one note still");

        // PAD BANK: Shift + PAD BANK twice, Bank C to A (A0, MIDI 33); seven taps up, Bank H (MIDI 117); a pad past MIDI
        // 127 plays nothing. Minus and Plus leave the bank; the bank lights show it.
        for (int n = 0; n < 2; ++n) pad_bank(true);
        expect(project.tracks[0].octave == 0 && notes_of(0) == std::vector<int> {33}, "Bank A, pad 1: A0 (MIDI 33) " + said);
        pad_bank(false); pad_bank(false);
        expect(project.tracks[0].octave == 2 && notes_of(0) == std::vector<int> {57}, "Bank C, pad 1: A2 (MIDI 57) " + said);
        for (int n = 0; n < 5; ++n) pad_bank(false);
        expect(project.tracks[0].octave == 7 && notes_of(0) == std::vector<int> {117}, "Bank H, pad 1: A7 (MIDI 117) " + said);
        expect(notes_of(9).empty() && pad_note(project, project.tracks[0], 9).key < 0, "Bank H, pad 10: past MIDI 127, silent");
        expect(bank_lit() == 7, "the bank lights: H " + std::to_string(bank_lit()));
        pad_bank(false);
        expect(project.tracks[0].octave == 0, "PAD BANK past H: round to A");
        button(SurfaceButton::Plus, true); button(SurfaceButton::Plus, false);
        button(SurfaceButton::Minus, true); button(SurfaceButton::Minus, false);
        expect(project.tracks[0].octave == 0 && project.tracks[0].transpose == 0, "Minus and Plus: the bank stays");
        pad_bank(false); pad_bank(false);

        // A project saved with Melodee's chords, its Chords and Prog layouts, or 16 Levels on an instrument, opens and plays Scale.
        loaded_plays_scale();

        // A Sample track (the carousel's second card): a kit named SAMPLE, the browser, then Chop on A01's sample, Manual.
        sample_track();

        std::printf("MELODEE_INSTRUMENT_CHECK checks=%u failed=%u\n", checks, failures);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SampleLibrary> library;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;
    std::string said;

    void start() {
        library.reset();
        shell = std::make_unique<Shell>(host);
        shell->load_engine();
        now = 1000;
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 16) std::printf("MELODEE_INSTRUMENT_CHECK failed: %s\n", what.c_str());
    }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
    }
    void pad(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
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
    // A tap of PAD BANK (with Shift: down a bank).
    void pad_bank(bool shift) {
        if (shift) button(SurfaceButton::Shift, true);
        button(SurfaceButton::PadBank, true); button(SurfaceButton::PadBank, false);
        if (shift) button(SurfaceButton::Shift, false);
    }
    // The notes a press of pad `p` starts (by Capture's ring, which every note played goes through), then its release.
    std::vector<int> notes_of(unsigned p) {
        auto& ring = *shell->context().capture_ring;
        const uint32_t before = ring.written;
        pad(p, true);
        std::vector<int> out;
        for (uint32_t n = ring.written - before; n > 0; --n) out.push_back(int(ring.newest(n - 1).key));
        pad(p, false);
        said = "(heard";
        for (int k : out) said += " " + std::to_string(k);
        said += ")";
        return out;
    }
    // K3 LAYOUT on Keys, as the card turns it (a place in the track's layouts).
    void layout(PadLayout to) {
        auto& c = shell->context();
        std::array<PadLayout, layout_choice_most> list {};
        const unsigned count = layout_choices(c.track(), list);
        if (shell->ui().page != PageId::Keys) c.open(PageId::Keys);
        const bool render = render_pads(c.track()); // in Render, K3 is DIRECTION: LAYOUT is Sample held's
        if (render) button(SurfaceButton::Sample, true);
        for (unsigned n = 0; n < count; ++n)
            if (list[n] == to) {
                const auto card = page_bindings(shell->project(), shell->ui(), c.pattern())[2];
                expect(card.kind == Binding::Kind::Layout, "Keys K3 is LAYOUT");
                c.apply(card, int(n));
                break;
            }
        if (render) { now += 400; button(SurfaceButton::Sample, false); } // held: a look, no page opens
        if (c.track().layout != to) expect(false, std::string("no ") + layout_name(to) + " on this track's LAYOUT");
    }

    // The bank light lit (A 0 .. H 7), as the lights go out to the MPC; -1 none, 99 more than one.
    int bank_lit() {
        auto lit_now = std::make_unique<SurfaceLights>(); // fresh: every light it is told of goes out
        shell->lights(*lit_now, now);
        int lit = -1;
        lit_now->update([&](const MidiPacket& m) {
            const unsigned cc = m.bytes[1];
            if (m.size == 3 && cc >= surface_bank_light_cc && cc < surface_bank_light_cc + surface_bank_lights && m.bytes[2])
                lit = lit < 0 ? int(cc - surface_bank_light_cc) : 99;
            return true;
        }, 4096);
        return lit;
    }

    void loaded_plays_scale() {
        Project saved;
        PatternBank patterns;
        saved.root = 2; saved.scale = 0; // D major
        load_sound(saved.tracks[0], EngineKind::Keygroup, 0);
        saved.tracks[0].layout = PadLayout::Chords; saved.tracks[0].chord = true; saved.tracks[0].chord_type = 1;
        load_sound(saved.tracks[1], EngineKind::Keygroup, 0);
        saved.tracks[1].layout = PadLayout::Prog;
        load_sound(saved.tracks[2], EngineKind::Keygroup, 0);
        saved.tracks[2].levels = true; saved.tracks[2].levels_kind = uint8_t(LevelsKind::Chords);
        load_sound(saved.tracks[3], EngineKind::Keygroup, 0);
        saved.tracks[3].layout = PadLayout::Levels;
        load_sound(saved.tracks[4], EngineKind::Sampler, 0);
        saved.tracks[4].levels = true; saved.tracks[4].levels_kind = uint8_t(LevelsKind::Chords);
        const auto bytes = save_project(saved, patterns);
        auto opened = std::make_unique<Project>();
        auto opened_patterns = std::make_unique<PatternBank>();
        expect(load_project(bytes, *opened, *opened_patterns).empty(), "the old project opens");
        bool scale = true;
        for (unsigned t = 0; t < 4; ++t) scale &= opened->tracks[t].layout == PadLayout::Scale && !opened->tracks[t].levels && !opened->tracks[t].chord;
        expect(scale, "Chords, Prog, 16 Levels and the one-pad chord on an instrument: Scale, one note a pad");
        expect(opened->tracks[4].levels && opened->tracks[4].levels_kind == uint8_t(LevelsKind::Scale), "a kit keeps 16 Levels, its Chords type as Scale");
        start();
        shell->project() = *opened;
        shell->patterns() = *opened_patterns;
        shell->load_engine();
        auto& c = shell->context();
        for (unsigned t = 0; t < 4; ++t) {
            c.select_track(t);
            expect(notes_of(1) == std::vector<int> {52}, "opened track " + std::to_string(t + 1) + ", pad 2: one note, E (MIDI 52) " + said);
        }
    }

    void sample_track() {
        start();
        library = std::make_unique<SampleLibrary>(host);
        shell->set_library(library.get());
        auto& ui = shell->ui();
        auto& c = shell->context();
        // Pad Bank held and pad 3: track 3, empty, its carousel; the wheel to the second card, Push.
        button(SurfaceButton::PadBank, true); pad(2, true); pad(2, false); button(SurfaceButton::PadBank, false);
        expect(ui.track == 2 && ui.page == PageId::Stage && !c.track().used(), "an empty track: the carousel");
        wheel(1);
        button(SurfaceButton::WheelPush, true); button(SurfaceButton::WheelPush, false);
        expect(ui.page == PageId::Samples && c.track().engine == EngineKind::Sampler && std::string(c.track().name) == "SAMPLE",
               "the Sample card: a kit named SAMPLE, and the browser");
        // A file loaded from the browser (its Push loads it onto the kit's last pad, A01).
        const auto folder = std::filesystem::temp_directory_path() / "found-os-instrument-check";
        std::filesystem::create_directories(folder);
        const auto path = (folder / "BREAK.wav").string();
        write_wav(path);
        c.load_file(path, "BREAK", false);
        expect(c.track().pads[0].used() && c.track().last_pad == 0, "the sample on A01");
        expect(ui.page == PageId::Chop && ui.chop_mode == ChopMode::Manual, "then Chop on it, Manual");
        std::error_code error;
        std::filesystem::remove_all(folder, error);
    }

    // A second of a quiet tone, 44.1 kHz, 16-bit, mono.
    static void write_wav(const std::string& path) {
        constexpr uint32_t frames = 44100;
        std::ofstream out(path, std::ios::binary);
        auto u32 = [&](uint32_t v) { for (int n = 0; n < 4; ++n) out.put(char((v >> (8 * n)) & 255)); };
        auto u16 = [&](uint16_t v) { out.put(char(v & 255)); out.put(char(v >> 8)); };
        out.write("RIFF", 4); u32(36 + frames * 2); out.write("WAVE", 4);
        out.write("fmt ", 4); u32(16); u16(1); u16(1); u32(44100); u32(44100 * 2); u16(2); u16(16);
        out.write("data", 4); u32(frames * 2);
        for (uint32_t n = 0; n < frames; ++n) u16(uint16_t(int16_t((n % 100) * 40 - 2000)));
    }
};

} // namespace

int instrument_check() {
    auto check = std::make_unique<InstrumentCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
