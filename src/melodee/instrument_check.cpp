// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-instrument-check: Found OS's instrument rule through the shell, as a hand plays it (Worn PK, 2026-11-27:
// "One pad plays one note, nothing else"). On a keygroup or plug-in track a pad starts one note on Scale and on
// Chromatic, Render still plays its chord, 16 Levels says it is for kits, PAD BANK steps the octave A to H from the
// key's root (Bank A on Akai's octave 0) and Minus and Plus leave it, a project saved with Melodee's chords or 16
// Levels on an instrument opens and plays Scale, a Sample track opens Chop on Manual once its sample is on A01, and
// notes are named the Akai way (C3 is MIDI 60). The monkey test (src/melodee/monkey.cpp) holds the same rule across
// random hands. Found OS 0.8.5, the instrument Stage (Worn PK, 2026-11-27): a keygroup track's B1 INFO, B2 TUNE,
// AMP ENV, FILTER, FILT ENV, B3 ARP and FX, no ZONES or PLAY reached by any button or opener; a SAMPLE tap opens
// the pad page (Keys) on Scale and on Chromatic, from any page, and B1 there INFO (Found OS 0.10.31, Worn PK 2026-12-10;
// it opened INFO before), and Push on INFO the browser; a plug-in track's ARP on B3 beside FX; a kit's first pages (Found OS 0.9.1); and INFO's facts for Book
// of Memories, read from its own file when .local/bom holds it (Worn PK's card, never in the repository). Found OS
// 0.8.6: a plug-in track's layouts are a keygroup's (no Drums), one saved on Drums opens on Scale, and Stage's FX
// moves between its effects by the wheel (stage_fx()). Run by tests/test_found.py.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/instrument_facts.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/stage_map.h"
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

        // K3 LAYOUT on an instrument: Scale, Chromatic and Render, a keygroup and a plug-in track alike (Found OS 0.8.6: no
        // Drums on a plug-in track, Worn PK, 2026-11-27); no Chords, 16 Levels or Prog.
        {
            std::array<PadLayout, layout_choice_most> list {};
            const unsigned keygroup = layout_choices(project.tracks[0], list);
            bool none = true;
            for (unsigned n = 0; n < keygroup; ++n) none &= list[n] != PadLayout::Chords && list[n] != PadLayout::Prog && list[n] != PadLayout::Levels;
            expect(keygroup == 3 && list[0] == PadLayout::Scale && list[1] == PadLayout::Chromatic && list[2] == PadLayout::Render && none,
                   "a keygroup's LAYOUT: Scale, Chromatic, Render");
            const unsigned plugin = layout_choices(project.tracks[1], list);
            bool no_drums = true;
            for (unsigned n = 0; n < plugin; ++n) no_drums &= list[n] != PadLayout::Drums && list[n] != PadLayout::Levels;
            expect(plugin == 3 && list[0] == PadLayout::Scale && list[1] == PadLayout::Chromatic && list[2] == PadLayout::Render && no_drums,
                   "a plug-in track's LAYOUT: Scale, Chromatic, Render, as a keygroup's");
            c.select_track(1);
            c.open(PageId::Keys);
            const auto plugin_cards = page_bindings(project, shell->ui(), c.pattern());
            expect(plugin_cards[2].kind == Binding::Kind::Layout && plugin_cards[2].max == 2, "a plug-in track's Keys K3: LAYOUT over the three");
            c.select_track(0);
            c.open(PageId::Keys);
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

        // Found OS 0.8.5: the instrument Stage, and INFO's facts.
        stage_layout();
        book_of_memories();

        // Found OS 0.8.6: Stage's FX, the wheel between the effects (a keygroup, a plug-in and an audio track; a kit's
        // chain is on its TRACK FX page, as before).
        stage_fx();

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
        // Found OS 0.8.6: a plug-in track saved on Drums (a 0.8.5 build offered it there) opens on Scale; a MIDI track
        // keeps its Drums.
        load_sound(saved.tracks[5], EngineKind::Plugin, 0);
        use_drum_pads(saved.tracks[5]); saved.tracks[5].bank = 2; saved.tracks[5].octave = 2;
        load_sound(saved.tracks[6], EngineKind::Midi, 0);
        use_drum_pads(saved.tracks[6]);
        const auto bytes = save_project(saved, patterns);
        auto opened = std::make_unique<Project>();
        auto opened_patterns = std::make_unique<PatternBank>();
        expect(load_project(bytes, *opened, *opened_patterns).empty(), "the old project opens");
        bool scale = true;
        for (unsigned t = 0; t < 4; ++t) scale &= opened->tracks[t].layout == PadLayout::Scale && !opened->tracks[t].levels && !opened->tracks[t].chord;
        expect(scale, "Chords, Prog, 16 Levels and the one-pad chord on an instrument: Scale, one note a pad");
        expect(opened->tracks[4].levels && opened->tracks[4].levels_kind == uint8_t(LevelsKind::Scale), "a kit keeps 16 Levels, its Chords type as Scale");
        expect(opened->tracks[5].engine == EngineKind::Plugin && opened->tracks[5].layout == PadLayout::Scale && !drum_pads(opened->tracks[5]),
               "a plug-in track saved on Drums opens on Scale (" + std::string(layout_name(opened->tracks[5].layout)) + ")");
        expect(opened->tracks[6].layout == PadLayout::Drums && drum_pads(opened->tracks[6]), "a MIDI track keeps its Drums");
        start();
        shell->project() = *opened;
        shell->patterns() = *opened_patterns;
        shell->load_engine();
        auto& c = shell->context();
        for (unsigned t = 0; t < 4; ++t) {
            c.select_track(t);
            expect(notes_of(1) == std::vector<int> {52}, "opened track " + std::to_string(t + 1) + ", pad 2: one note, E (MIDI 52) " + said);
        }
        c.select_track(5); // the plug-in track that was on Drums: Scale's notes in D major on Bank C, not drum 37
        expect(notes_of(1) == std::vector<int> {52}, "the plug-in track that was on Drums, pad 2: one note, E (MIDI 52) " + said);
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
        expect(ui.page == PageId::Samples && c.track().engine == EngineKind::Sampler && std::string(c.track().name) == "SAMPLE" && c.track().sample_kit(),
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

    StageKind stage_kind() {
        const auto& t = shell->context().track();
        return stage_page_now(shell->ui(), t, stage_skip(shell->project(), shell->ui(), t)).kind;
    }
    void tap(SurfaceButton b) { button(b, true); button(b, false); }

    // The layout Worn PK settled on 2026-11-27, through the buttons: a keygroup's and a plug-in's pages, where a SAMPLE
    // tap and Push on INFO go, what no opener reaches, and a kit's first pages. Found OS 0.10.31 (Worn PK, 2026-12-10: "I
    // only want to click on SAMPLE to see the pads and not have to hold it down"): a SAMPLE tap opens the pad page on any
    // layout, and B1 there is INFO. This REVERSES the tap opening INFO (2026-11-27).
    void stage_layout() {
        start();
        auto& c = shell->context();
        auto& ui = shell->ui();
        c.load_sound(0, EngineKind::Keygroup, 0);
        c.load_sound(1, EngineKind::Plugin, 0);
        c.load_sound(2, EngineKind::Sampler, 0);
        c.select_track(0);
        c.open(PageId::Stage);
        expect(c.track().layout == PadLayout::Scale, "a new keygroup plays Scale");
        tap(SurfaceButton::Sample);
        expect(ui.page == PageId::Keys, "a keygroup on Scale: a SAMPLE tap opens its pads (Keys)");
        tap(SurfaceButton::Sample);
        expect(ui.page == PageId::Keys, "a second tap stays on them");
        tap(SurfaceButton::TopLeft);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Info, "B1 from the pads: INFO");
        // Every page B1-B3 reach, pressed round twice: INFO; TUNE, AMP ENV, FILTER, FILT ENV; ARP, FX.
        std::vector<StageKind> seen;
        for (SurfaceButton b : {SurfaceButton::TopLeft, SurfaceButton::TopMiddle, SurfaceButton::TopRight})
            for (int n = 0; n < 9; ++n) {
                tap(b);
                if (std::find(seen.begin(), seen.end(), stage_kind()) == seen.end()) seen.push_back(stage_kind());
            }
        const std::vector<StageKind> want {StageKind::Info, StageKind::Tune, StageKind::AmpEnv, StageKind::Filter, StageKind::FiltEnv,
                                           StageKind::Arp, StageKind::Fx};
        std::vector<StageKind> sorted = seen, wanted = want;
        std::sort(sorted.begin(), sorted.end()); std::sort(wanted.begin(), wanted.end());
        expect(sorted == wanted, "a keygroup's B1-B3: INFO / TUNE, AMP ENV, FILTER, FILT ENV / ARP, FX (" + std::to_string(seen.size()) + " pages)");
        // Left on TUNE, a tap: the pads again (an instrument's home), on Chromatic as on Scale; B1 there INFO.
        tap(SurfaceButton::TopMiddle);
        expect(stage_kind() == StageKind::Tune, "B2 from ARP: TUNE");
        c.track().layout = PadLayout::Chromatic;
        tap(SurfaceButton::Sample);
        expect(ui.page == PageId::Keys, "left on TUNE, on Chromatic: a SAMPLE tap opens its pads");
        c.track().layout = PadLayout::Scale;
        tap(SurfaceButton::TopLeft);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Info, "and B1 INFO");
        // Push on INFO: the browser, to swap the instrument, as SAMPLE SELECT does.
        tap(SurfaceButton::WheelPush);
        expect(ui.page == PageId::Samples, "Push on INFO opens the sample browser");
        // No opener reaches ZONES (TRIM's place) or PLAY on a keygroup; a sampler page it has lands on its own.
        c.open(PageId::PlayPage);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Info, "PLAY opened on a keygroup: INFO instead");
        c.open(PageId::Trim);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Info, "TRIM opened on a keygroup: INFO instead");
        c.open(PageId::PadPage);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Tune, "Tune opened on a keygroup: its Stage TUNE");
        // A plug-in track: its pads on a tap, INFO on B1 from there, ARP and FX on B3.
        c.select_track(1);
        expect(ui.page == PageId::Stage, "another track from INFO: its Stage");
        tap(SurfaceButton::Sample);
        expect(ui.page == PageId::Keys, "a plug-in track: a SAMPLE tap opens its pads");
        tap(SurfaceButton::TopLeft);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Info, "a plug-in track: B1 from the pads, INFO");
        tap(SurfaceButton::TopMiddle);
        expect(stage_kind() == StageKind::PluginSound, "a plug-in track's B2: PRESETS");
        tap(SurfaceButton::TopRight);
        expect(stage_kind() == StageKind::Arp, "a plug-in track's B3: ARP");
        tap(SurfaceButton::TopRight);
        expect(stage_kind() == StageKind::Fx, "then FX");
        // A kit: B1 TRIM first, B2 the keygroup's TUNE first, B3 PLAYBACK (Found OS 0.9.1, src/melodee/kit_check.cpp holds
        // the rest), and its PLAYBACK page (Melodee's PLAY) still opens.
        c.select_track(2);
        c.open(PageId::Stage);
        stage_go(ui, 0, 0);
        expect(stage_kind() == StageKind::Trim, "a kit's B1: TRIM");
        tap(SurfaceButton::TopMiddle);
        expect(stage_kind() == StageKind::Tune, "a kit's B2: TUNE");
        tap(SurfaceButton::TopRight);
        expect(stage_kind() == StageKind::Play, "a kit's B3: PLAYBACK");
        c.open(PageId::PlayPage);
        expect(ui.page == PageId::PlayPage, "a kit's PLAYBACK page still opens");
    }

    // Found OS 0.8.6, Stage's FX (Worn PK, 2026-11-27: "I reach for the big wheel to jog back and forth and that doesn't
    // work. Then I try to hit the + and - and those don't work either"; asked how, "Wheel only"): the wheel moves the lit
    // slot through the effects and the plus, both ways, and stops at the first and at the plus (at the last effect on a
    // full chain); Minus and Plus leave it; K1-K3 are the lit effect's; Push on an effect opens TRACK FX on it, whose B1
    // BACK lands on Stage's FX on the effect in hand there; Push on the plus opens the picker, and adding one or backing
    // out comes back. On a keygroup, a plug-in and an audio track. A kit's Stage has FX on B3 too since 0.9.1 (the kit
    // check walks it); its chain is also the TRACK FX page (SHIFT + KNOB FX), where the wheel already moves so, and Push
    // there still opens the effect's sheet.
    void stage_fx() {
        start();
        auto& c = shell->context();
        auto& ui = shell->ui();
        c.load_sound(0, EngineKind::Keygroup, 0);
        c.load_sound(1, EngineKind::Plugin, 0);
        c.load_sound(2, EngineKind::Audio, 0);
        c.load_sound(3, EngineKind::Sampler, 0);
        const EffectKind three[] {EffectKind::Chorus, EffectKind::Echo, EffectKind::Reverb};
        for (unsigned t = 0; t < 4; ++t)
            for (unsigned k = 0; k < 3; ++k) c.set_effect(t, k, three[k]);
        for (unsigned t = 0; t < 3; ++t) {
            const std::string name = t == 0 ? "a keygroup" : t == 1 ? "a plug-in track" : "an audio track";
            c.select_track(t);
            c.open(PageId::Stage);
            stage_go(ui, c.track().engine, StageKind::Fx);
            const unsigned at = UiState::cursor_of(t);
            ui.fx_cursor[at] = 0;
            expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx && c.track().fx.count() == 3, name + ": on Stage's FX, three effects");
            const int8_t octave = c.track().octave;
            // The wheel: back from the first stays; on through 2, 3 and the plus; past the plus stays; and back to 1.
            wheel(-1);
            expect(ui.fx_cursor[at] == 0, name + ": the wheel back from the first effect stays on it");
            std::string went;
            for (int n = 0; n < 4; ++n) { wheel(1); went += " " + std::to_string(ui.fx_cursor[at]); }
            expect(went == " 1 2 3 3", name + ": the wheel on, 2, 3, the plus, and stops there (slots" + went + ")");
            went.clear();
            for (int n = 0; n < 4; ++n) { wheel(-1); went += " " + std::to_string(ui.fx_cursor[at]); }
            expect(went == " 2 1 0 0", name + ": the wheel back to the first, and stops there (slots" + went + ")");
            wheel(1);
            // K1-K3 are the lit effect's (the second, Echo); Minus and Plus move nothing.
            const auto cards = page_bindings(shell->project(), ui, c.pattern());
            expect(cards[0].kind == Binding::Kind::FxParam && unsigned(cards[0].id) / 64 == t && unsigned(cards[0].id) % 64 / 8 == 1,
                   name + ": K1 is the lit effect's");
            c.apply(cards[0], cards[0].max);
            expect(c.track().fx.slots[1].params[0] == cards[0].max && c.track().fx.slots[0].params[0] != cards[0].max,
                   name + ": K1 sets the lit effect, the second");
            for (SurfaceButton b : {SurfaceButton::Minus, SurfaceButton::Plus, SurfaceButton::Plus}) tap(b);
            expect(ui.fx_cursor[at] == 1 && stage_kind() == StageKind::Fx, name + ": Minus and Plus leave the lit effect");
            if (t != 2) expect(c.track().octave == octave, name + ": and its octave");
            // Push on an effect: TRACK FX on it; B1 BACK: Stage's FX on the same effect.
            tap(SurfaceButton::WheelPush);
            expect(ui.page == PageId::Rack && ui.fx_from_stage && ui.fx_loop < 0 && ui.fx_sub < 0 && ui.fx_cursor[at] == 1 && !ui.sheet_open,
                   name + ": Push on an effect opens TRACK FX on it");
            tap(SurfaceButton::TopLeft);
            expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx && ui.fx_cursor[at] == 1 && !ui.fx_from_stage,
                   name + ": B1 BACK returns to Stage's FX on the same effect");
            tap(SurfaceButton::WheelPush);
            wheel(1); // TRACK FX's own wheel: the third
            tap(SurfaceButton::TopLeft);
            expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx && ui.fx_cursor[at] == 2, name + ": back on the effect moved to there");
            // Push on the plus: the picker; B1 backs out to Stage's FX; again, and an effect added: Stage's FX on it.
            wheel(1);
            tap(SurfaceButton::WheelPush);
            expect(ui.page == PageId::Rack && ui.picker_open && ui.fx_cursor[at] == 3, name + ": Push on the plus opens the picker");
            tap(SurfaceButton::TopLeft);
            expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx && ui.fx_cursor[at] == 3 && c.track().fx.count() == 3,
                   name + ": backed out of the picker, Stage's FX again");
            tap(SurfaceButton::WheelPush);
            tap(SurfaceButton::WheelPush); // into the family in hand
            tap(SurfaceButton::WheelPush); // its first effect, added
            expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx && c.track().fx.count() == 4 && ui.fx_cursor[at] == 3,
                   name + ": an effect added from the plus, Stage's FX on it (" + std::to_string(c.track().fx.count()) + " effects)");
            // A full chain has no plus: the wheel stops on the last effect.
            for (unsigned k = c.track().fx.count(); k < c.track().fx.size; ++k) c.set_effect(t, k, EffectKind::Drive);
            for (int n = 0; n < 8; ++n) wheel(1);
            expect(ui.fx_cursor[at] == c.track().fx.size - 1, name + ": a full chain, the wheel stops on the last effect");
        }
        // A kit (Found OS 0.9.1: FX on its Stage's B3 too, as a keygroup's; src/melodee/kit_check.cpp); SHIFT + KNOB FX
        // still opens TRACK FX, where the wheel moves and stops at the ends.
        c.select_track(3);
        c.open(PageId::Stage);
        const auto fx_page = stage_find(c.track(), StageKind::Fx);
        expect(fx_page.found && fx_page.at.group == 2, "a kit's Stage has FX on B3");
        button(SurfaceButton::Shift, true); button(SurfaceButton::KnobFx, true); button(SurfaceButton::KnobFx, false); button(SurfaceButton::Shift, false);
        expect(ui.page == PageId::Rack && !ui.fx_from_stage, "a kit: SHIFT + KNOB FX opens TRACK FX");
        const unsigned kit = UiState::cursor_of(3);
        ui.fx_cursor[kit] = 0;
        std::string went;
        for (int n = 0; n < 5; ++n) { wheel(1); went += " " + std::to_string(ui.fx_cursor[kit]); }
        for (int n = 0; n < 5; ++n) { wheel(-1); went += " " + std::to_string(ui.fx_cursor[kit]); }
        expect(went == " 1 2 3 3 3 2 1 0 0 0", "a kit's TRACK FX: the wheel through the effects and the plus, stopping at both ends (slots" + went + ")");
        tap(SurfaceButton::WheelPush);
        expect(ui.page == PageId::Rack && ui.sheet_open, "a kit's TRACK FX: Push on an effect opens its sheet, as before");
    }

    // INFO's facts for Book of Memories, from the file itself: read as the library reads it (its files beside it), laid
    // out as the library lays it out (instrument_outline), then said as INFO says it.
    void book_of_memories() {
        namespace fs = std::filesystem;
        const std::string path = ".local/bom/Keygroups/Book of Memories.xpm";
        if (!fs::exists(path)) {
            std::printf("MELODEE_INSTRUMENT_CHECK note: %s not here, Book of Memories' INFO not checked\n", path.c_str());
            return;
        }
        std::string error;
        SfzRead read = read_instrument(path, &error);
        LoadedSample m;
        m.instrument = true;
        m.path = path;
        instrument_outline(read, m);
        const auto f = instrument_facts(path, "BOOK OF MEMORIES", true, m.shapes, m.layers, m.parts, m.low_key, m.high_key, 60);
        expect(error.empty() && m.zones == 57 && m.left == 0, "Book of Memories reads whole: " + std::to_string(m.zones) + " zones, "
               + std::to_string(m.left) + " left out " + error);
        expect(f.layers == 3, "INFO: 3 LAYERS (" + std::to_string(f.layers) + ")");
        expect(f.files == 57, "INFO: 57 FILES (" + std::to_string(f.files) + ")");
        expect(f.keys == "C-2 to G8", "INFO: KEYS C-2 to G8 (" + f.keys + ")");
        expect(f.sampled == "C2 to C5, every second note", "INFO: SAMPLED C2 to C5, every second note (" + f.sampled + ")");
        expect(f.name == "Book of Memories" && f.format == "XPM" && f.folder == "Keygroups",
               "INFO: Book of Memories, XPM, Keygroups (" + f.name + ", " + f.format + ", " + f.folder + ")");
        // Its filter is wide open: the file's FilterType stays on a kit's ZONES as before, and INFO names nothing.
        expect(m.ignored.find("FilterType") != std::string::npos && m.unheard.empty(), "a filter wide open: no NOT PLAYED chip (" + m.unheard + ")");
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
