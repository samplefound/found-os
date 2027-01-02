// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-generate-check: Found OS 0.9's Generate layout on a kit (shell/generate_source.h, shell/generate_jobs.cpp,
// pages/generate_page.cpp) through the shell, as a hand plays it, listening to the engine (Pad MIDI Out: each hit's
// note as it sounds). The held SAMPLE sheet's K3 LAYOUT turns the kit to Generate, SHIFT + K1 its pan (Found OS 0.9.1:
// no key on SHIFT + K2 and K3, nothing on a kit uses it there); a SAMPLE tap opens GENERATE (B2 KIT the kit's own Stage, a tap back); the wheel's groove starts
// its drums clean; K1-K3 takes and SHIFT densities change what plays; + held Feel and - held the Ghosts take; each hit
// lands on the pad the kit's pad note map names (a fitted map moves it), an empty role pad silent; PAD FX held makes
// the pads the punch-ins (Cut silences, Roll snare adds 16ths), a tap opens Pad FX on its GENERATE bank; KEEP replays a
// punch-in with the pattern; PRINT writes the groove as notes and leaves Generate quiet there, undo brings it live and
// B1 GROOVE does too; SEQ RECORD arms a take (REC 1-4), one whole pass is written and printed, a stop mid-take writes
// nothing; Freeze is refused while a pattern plays live; a project's file keeps all of it. Found OS 0.10.3: K3 turns it
// on in the sequence in hand only; B1 GROOVE turns it on or off there; a new sequence starts with it off, and PRINT
// there names B1.
// Run by tests/test_found.py.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/generate_source.h"
#include "melodee/shell/place_bar.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/shell/stage_map.h"
#include "surface/controls.h"
#include "runtime/app.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace melodee {
namespace {

class GenerateCheck {
public:
    unsigned run() {
        shell = std::make_unique<Shell>(host);
        auto& project = shell->project();
        auto& patterns = shell->patterns();
        // Track 1, a kit: every pad of bank A a tone but A09 (the ghost snare's), left empty; patterns 1 and 2 of two and
        // four bars, pattern 3 Free. 120 BPM: a quarter note is 22050 frames.
        load_sound(project.tracks[0], EngineKind::Sampler, 0);
        std::snprintf(project.samples.edit(0).path, sizeof(SampleRef::path), "/media/card/Samples/Tone.wav");
        project.samples.edit(0).frames = 44100;
        for (unsigned pad = 0; pad < 16; ++pad) if (pad != 8) project.tracks[0].pads[pad].sample = 0;
        project.tempo = 1200;
        patterns.at[0][0].length = 8 * ticks_per_quarter; patterns.at[0][0].free = false;
        patterns.at[0][1].length = 16 * ticks_per_quarter; patterns.at[0][1].free = false;
        shell->load_engine();
        tone.frames = 44100; tone.left.assign(tone.frames, 0.2f); tone.right.assign(tone.frames, 0.2f);
        expect(host.offer_sample(0, &tone), "the kit's tone offered");
        host.send({Command::Type::MidiTrack, 0, 0, 1, 1}); // Pad MIDI Out, always: each hit as it sounds
        auto& c = shell->context();
        auto& ui = shell->ui();
        ui.settings.count_in = false;
        c.select_track(0);
        c.open(PageId::Stage);
        blocks(4);

        // The held SAMPLE sheet on a kit (Worn PK, 2026-11-28): K1 PITCH, K2 VOLUME, K3 LAYOUT (Kit or Generate);
        // SHIFT + K1 the pad's pan alone. Found OS 0.9.1 REVERSES the key on SHIFT + K2 and K3 ("I also don't think there's
        // any need to show Root and Scale on the shift screen since there's no function for this on the drum kit").
        button(SurfaceButton::Sample, true, 1000);
        auto cards = page_bindings(project, ui, c.pattern(), false);
        auto shift = page_bindings(project, ui, c.pattern(), true);
        expect(cards[0].kind == Binding::Kind::PadPitch && cards[1].kind == Binding::Kind::PadLevel && cards[2].kind == Binding::Kind::Layout,
               "SAMPLE held on a kit: K1 PITCH, K2 VOLUME, K3 LAYOUT");
        const auto shift_row = shift_bindings(project, ui, c.pattern()); // the Shift row alone: K2 and K3 keep their own cards
        expect(shift_row[0].kind == Binding::Kind::PadPan && !shift_row[1].bound() && !shift_row[2].bound()
                   && shift[1].kind == Binding::Kind::PadLevel && shift[2].kind == Binding::Kind::Layout,
               "SHIFT: K1 pan, no key on K2 and K3 (VOLUME and LAYOUT stay)");
        expect(cards[2].max == 1, "a kit's layouts: Kit and Generate");
        ui::KnobCard shown;
        Snapshot snap;
        shell->snapshot(snap, 1001);
        describe_card(snap, cards[2], shown);
        expect(shown.value == "Kit", "LAYOUT says Kit on a kit, not Scale (" + shown.value.toStdString() + ")");
        c.apply(cards[2], 1);
        expect(generate_pads(project.tracks[0]), "K3 turns the kit to Generate");
        // Found OS 0.10.3 (Worn PK, 2026-11-30): live in the sequence in hand only, off in every other.
        expect(!project.tracks[0].generate.printed.test(project.tracks[0].pattern % pattern_count) && project.tracks[0].generate.printed.test(1) &&
                   project.tracks[0].generate.printed.test(pattern_count - 1) && project.tracks[0].generate.printed.count() == pattern_count - 1,
               "Generate turned on: live in the sequence in hand only, off in every other");
        expect(c.generate_state->made(0), "its groove built at once");
        const auto first = project.tracks[0].generate;
        expect(first.take == GenerateSettings {}.take && first.dens == GenerateSettings {}.dens, "it arrives with its drums clean");
        button(SurfaceButton::Sample, false, 1600); // held: a look, no page opens
        expect(ui.page == PageId::Stage, "SAMPLE let go after a hold: no page opens");
        blocks(2);

        // A SAMPLE tap opens GENERATE from any page, a second stays; B2 KIT opens the kit's own Stage (TRIM), a tap back.
        tap(SurfaceButton::Sample, 2000);
        expect(ui.page == PageId::Generate, "a SAMPLE tap on a Generate kit opens GENERATE");
        tap(SurfaceButton::Sample, 2200);
        expect(ui.page == PageId::Generate, "a second tap stays on it");
        tap(SurfaceButton::TopMiddle, 2400);
        expect(ui.page == PageId::Stage && stage_page_now(ui, project.tracks[0], false).kind == StageKind::Trim, "B2 KIT: the kit's Stage, TRIM");
        tap(SurfaceButton::Sample, 2600);
        expect(ui.page == PageId::Generate, "a SAMPLE tap comes back to GENERATE");
        cards = page_bindings(project, ui, c.pattern(), false);
        shift = page_bindings(project, ui, c.pattern(), true);
        expect(cards[0].kind == Binding::Kind::GenerateTake && cards[0].id == 0 && cards[2].id == 2, "K1-K3: the Kick, Snare and Hats take");
        expect(shift[0].kind == Binding::Kind::GenerateDensity && shift[1].id == 1, "SHIFT: their densities");

        // The wheel's groove; a new one starts clean (takes Original), Feel stays.
        auto& g = project.tracks[0].generate;
        c.apply(cards[0], 4);
        c.apply(Binding {Binding::Kind::GenerateFeel, 0, 0, 4, g.stop}, 2);
        expect(g.take[0] == 4 && g.stop == 2, "K1 set the Kick take, Feel set");
        const unsigned groove = g.groove;
        turn(groove >= 98 ? -1 : 1, 3000);
        expect(g.groove == (groove >= 98 ? groove - 1 : groove + 1), "the wheel turns the groove");
        expect(g.take[0] == 0 && g.stop == 2, "a new groove's takes are Original again, Feel kept");
        c.apply(Binding {Binding::Kind::GenerateFeel, 0, 0, 4, g.stop}, 0); // Mechanical from here: every hit on its 16th
        // A groove with a ghost snare (A09, empty here) for the silence check.
        for (unsigned n = 0; n < 100 && !plays_note(44); ++n) set_groove(n);
        expect(plays_note(44), "a groove with a ghost snare found");
        c.close_gesture();

        // Takes and densities change what plays.
        auto before = plain();
        c.apply(cards[0], 3);
        expect(plain() != before, "K1's Kick take changes what plays");
        before = plain();
        c.apply(shift[2], 6);
        expect(plain() != before, "SHIFT + K3, the Hats density, changes what plays");
        c.apply(shift[2], 3); c.apply(cards[0], 0);
        c.close_gesture();
        expect(c.edits.last() && c.edits.last()->what == "T1 Frank" && c.edits.last()->generate_before, "its turns are undone as T1 Frank");

        // + held: Feel on the big knob and K1, TIMING on K2, B3 JOLT (Found OS 1.0); - held: the Ghosts take. Their taps step the kit's bank.
        button(SurfaceButton::Plus, true, 4000);
        cards = page_bindings(project, ui, c.pattern(), false);
        expect(cards[0].kind == Binding::Kind::GenerateFeel && cards[1].kind == Binding::Kind::GenerateTiming && !cards[2].bound(), "+ held: FEEL and TIMING");
        turn(1, 4100);
        expect(g.stop == 1, "+ held, the wheel turns Feel");
        button(SurfaceButton::Plus, false, 4200);
        expect(ui.render_nudge == 0 && project.tracks[0].bank == 0, "+ let go after turning: no tap job");
        // Found OS 1.0: + and K2 is TIMING; its release steps no bank; a new groove keeps it; one undo step.
        c.close_gesture();
        button(SurfaceButton::Plus, true, 4210);
        c.apply(page_bindings(project, ui, c.pattern(), false)[1], -20);
        snap = {};
        shell->snapshot(snap, 4215);
        describe_card(snap, page_bindings(project, ui, c.pattern(), false)[1], shown);
        expect(g.timing == -20 && shown.label == "TIMING" && shown.value == juce::String::fromUTF8("\xe2\x88\x92" "20 ms"), "+ held, K2: TIMING -20 ms (" + shown.value.toStdString() + ")");
        button(SurfaceButton::Plus, false, 4220);
        expect(project.tracks[0].bank == 0, "+ let go after K2: no tap job");
        c.close_gesture();
        c.undo();
        expect(g.timing == 0, "undo puts TIMING back");
        c.redo();
        expect(g.timing == -20, "redo");
        // + and B3: JOLT, another groove every time, its drums clean, Feel and Timing kept, nothing printed, one undo each.
        {
            c.apply(Binding {Binding::Kind::GenerateTake, 1, 0, 20, g.take[1]}, 5);
            c.close_gesture();
            const auto was = g;
            const size_t steps = c.edits.size();
            button(SurfaceButton::Plus, true, 4230);
            tap(SurfaceButton::TopRight, 4240);
            button(SurfaceButton::Plus, false, 4290);
            expect(g.groove != was.groove && g.take[1] == 0 && g.stop == was.stop && g.timing == was.timing && g.printed == was.printed
                       && project.tracks[0].bank == 0 && c.edits.size() == steps + 1, "+ and B3: JOLT, another groove, one undo step");
            c.undo();
            expect(g == was, "undo brings the groove back whole, its takes too");
            unsigned stayed = 0;
            std::vector<bool> seen(100);
            for (unsigned n = 0; n < 12; ++n) { const unsigned from = g.groove; c.generate_jolt(); stayed += g.groove == from; seen[g.groove] = true; }
            expect(!stayed && std::count(seen.begin(), seen.end(), true) > 8, "12 jolts: never the groove playing, and all over the hundred");
            set_groove(was.groove);
        }
        c.apply(Binding {Binding::Kind::GenerateTiming, 0, -40, 40, g.timing}, 0);
        c.close_gesture();
        if (!plays_note(44)) for (unsigned n = 0; n < 100 && !plays_note(44); ++n) set_groove(n);
        c.close_gesture();
        c.edits.clear(); // the history holds 32: the steps counted below start from none
        button(SurfaceButton::Minus, true, 4300);
        cards = page_bindings(project, ui, c.pattern(), false);
        expect(cards[0].kind == Binding::Kind::GenerateTake && cards[0].id == 3 && !cards[1].bound(), "- held: the GHOSTS take alone");
        turn(2, 4400);
        expect(g.take[3] == 2, "- held, the wheel turns the Ghosts take");
        button(SurfaceButton::Minus, false, 4500);
        c.apply(Binding {Binding::Kind::GenerateFeel, 0, 0, 4, g.stop}, 0);
        c.apply(Binding {Binding::Kind::GenerateTake, 3, 0, 20, g.take[3]}, 0);
        c.close_gesture();
        tap(SurfaceButton::Plus, 4600);
        expect(project.tracks[0].bank == 1, "a + tap steps the kit's bank");
        tap(SurfaceButton::Minus, 4700);

        // The hits land on the pads the kit's map names; an empty role pad is silent.
        auto expected = expected_pass(project.tracks[0]);
        c.play();
        const uint64_t play_at = frame;
        origin = play_at;
        until(play_at + 8 * quarter + 4 * 128);
        auto heard = keys_between(play_at - 2, play_at + 8 * quarter - 64);
        expect(!expected.empty() && heard == expected, "a pass plays each hit on its pad (" + std::to_string(heard.size()) + " of " + std::to_string(expected.size()) + ")");
        expect(std::count(heard.begin(), heard.end(), 44) == 0, "the ghost snare's empty pad (A09) is silent");
        // A fitted map: the kick's note 40 on A11, A05 another note. The kick lands on A11 from the next pass.
        project.tracks[0].pad_notes[10] = 40; project.tracks[0].pad_notes[4] = 100;
        c.generate_tick();
        const uint64_t pass3 = play_at + 16 * quarter; // the map changed in pass 2: pass 3 is all on it
        until(pass3 + 8 * quarter + 4 * 128);
        heard = keys_between(pass3 - 2, pass3 + 8 * quarter - 64);
        expected = expected_pass(project.tracks[0]);
        expect(heard == expected && std::count(heard.begin(), heard.end(), 46) > 0 && std::count(heard.begin(), heard.end(), 40) == 0,
               "a fitted map moves the kick onto A11");
        project.tracks[0].pad_notes = chromatic_pad_notes();
        c.generate_tick();

        // TIMING in the engine (Found OS 1.0): every hit but the kick's 30 ms late, heard so, and by the same 30 ms after
        // the tempo changes with nothing built again.
        {
            const auto straight = plain();
            c.apply(Binding {Binding::Kind::GenerateTiming, 0, -40, 40, g.timing}, 30);
            c.close_gesture();
            const auto late = plain();
            bool right = late.size() == straight.size();
            unsigned moved = 0, kicks = 0;
            for (size_t n = 0; right && n < late.size(); ++n) {
                const double by = (late[n].at - straight[n].at) * 500; // ms, at 120 BPM
                if (late[n].note == 40) { ++kicks; right &= by == 0; }
                else { ++moved; right &= std::fabs(by - 30) < 1e-6; }
            }
            expect(right && moved && kicks, "TIMING +30: every hit but the kick's 30 ms late on the page");
            until(next_pass(play_at));
            const uint64_t from = next_pass(play_at);
            until(from + 8 * quarter + 4 * 128);
            unsigned missed = 0;
            for (const auto& h : late) {
                const int on = pad_of_note(project.tracks[0].pad_notes, h.note);
                if (on < 0 || !project.tracks[0].pads[size_t(on)].used()) continue;
                const double due = double(from) + h.at * quarter;
                missed += std::none_of(ons.begin(), ons.end(), [&](const On& o) { return o.key == int(sampler_first_note) + on && std::fabs(double(o.frame) - due) <= 130; });
            }
            expect(missed == 0, "and heard there (" + std::to_string(missed) + " not within a block)");
            const unsigned built = c.generate_state->builds(0);
            project.tempo = 900;
            double most = 0;
            const auto slower = plain();
            for (size_t n = 0; n < slower.size(); ++n)
                if (slower[n].note != 40) most = std::max(most, std::fabs((slower[n].at - straight[n].at) * 60000 / 90 - 30));
            expect(slower.size() == late.size() && most < 1e-6 && c.generate_state->builds(0) == built, "at 90 BPM still 30 ms, nothing built again");
            project.tempo = 1200;
            // A one-bar sequence: PRINT holds the same hits whatever TIMING says, none of them the next bar's come early.
            auto& g1 = project.tracks[0].generate;
            const auto was = g1;
            unsigned differ = 0;
            for (int groove = 0; groove < GenerateSettings::grooves; ++groove) {
                size_t count[2] {};
                for (const int ms : {0, -40}) {
                    g1.groove = uint8_t(groove);
                    g1.timing = int8_t(ms);
                    c.generate_tick();
                    count[ms != 0] = print_notes(project.tracks[0], 4 * ticks_per_quarter).size();
                }
                differ += count[0] != count[1];
            }
            g1 = was;
            c.generate_tick();
            expect(!differ, "one bar printed at TIMING -40: every groove's own hits, once (" + std::to_string(differ) + " grooves differ)");
        }

        // PAD FX held: the pads are Generate's punch-ins, nothing opens. Cut silences, Roll snare plays the snare on 16ths.
        const PageId page = ui.page;
        uint64_t bar = next_bar();
        until(bar);
        button(SurfaceButton::PadFx, true, 6000);
        pad(2, true, 100, 6010); // A03 Cut
        expect(ui.generate_held == 1u << 2, "PAD FX held: A03 is Cut, held");
        until(bar + 4 * quarter);
        const auto cut = keys_between(bar + quarter / 2, bar + 4 * quarter);
        pad(2, false, 0, 6500);
        expect(cut.empty(), "Cut held: Generate silent (" + std::to_string(cut.size()) + " heard)");
        bar = next_bar();
        until(bar);
        pad(12, true, 100, 7000); // A13 Roll snare
        until(bar + 4 * quarter);
        const auto roll = keys_between(bar + quarter / 2, bar + 4 * quarter);
        pad(12, false, 0, 7500);
        button(SurfaceButton::PadFx, false, 7600);
        expect(std::count(roll.begin(), roll.end(), 41) >= 13, "Roll snare: the snare on every 16th (" + std::to_string(std::count(roll.begin(), roll.end(), 41)) + ")");
        expect(ui.page == page && !ui.generate_held, "a hold opens nothing, every punch-in let go");
        // A tap: Pad FX on its GENERATE bank first; PAD BANK steps on to TIME (Found OS 0.9.2), and back.
        tap(SurfaceButton::PadFx, 8000);
        expect(ui.page == PageId::Punch && ui.punch_generate, "a PAD FX tap: Pad FX on the GENERATE bank");
        tap(SurfaceButton::Plus, 8100);
        expect(!ui.punch_generate && project.pad_fx_bank == 0, "PAD BANK on: TIME");
        tap(SurfaceButton::Minus, 8200);
        expect(ui.punch_generate, "and back: GENERATE");

        // KEEP: a punch-in kept with the pattern plays with it while it is live, on the next pass, with no hand on it.
        const uint64_t keep_pass = next_pass(play_at);
        until(keep_pass);
        until(keep_pass + quarter);
        pad(2, true, 100, 9000);
        until(keep_pass + 2 * quarter);
        pad(2, false, 0, 9500);
        until(keep_pass + 2 * quarter + 256);
        tap(SurfaceButton::TopRight, 9600); // KEEP
        const auto& kept = patterns.at[0][0].punches;
        expect(kept.size() == 1 && kept[0].kind == live_punch_base + 2 && kept[0].length >= 3 * sixteenth_ticks, "KEEP keeps Cut with the pattern");
        if (!kept.empty()) {
            const uint64_t next = keep_pass + 8 * quarter;
            until(next + 8 * quarter);
            const uint64_t from = next + uint64_t(kept[0].tick) * quarter / ticks_per_quarter, to = next + uint64_t(kept[0].tick + kept[0].length) * quarter / ticks_per_quarter;
            const auto silent = keys_between(from + 2, to - 2), around = keys_between(next, next + 8 * quarter);
            unsigned inside = 0; // the groove's hits the kept Cut silences (none would prove nothing)
            for (const auto& h : plain()) {
                const double tick = h.at * ticks_per_quarter;
                inside += tick >= kept[0].tick + 0.5 && tick < kept[0].tick + kept[0].length - 0.5 && pad_of_note(project.tracks[0].pad_notes, h.note) >= 0;
            }
            expect(inside > 0, "the groove has hits where Cut was kept");
            expect(silent.empty() && !around.empty(), "the kept Cut replays: silent where it was kept (" + std::to_string(silent.size()) + " of " + std::to_string(inside)
                   + " heard), heard around it");
        }
        c.stop();
        blocks(8);

        // PRINT: the groove as notes over the pattern, through the map, at Generate's length; Generate quiet there.
        c.open(PageId::Generate);
        expected = expected_pass(project.tracks[0]);
        const auto wanted = print_notes(project.tracks[0], patterns.at[0][0].length);
        const size_t undo_depth = c.edits.size();
        tap(SurfaceButton::TopRight, 10000); // PRINT
        const auto& written = patterns.at[0][0].events;
        bool same = written.size() == wanted.size();
        for (size_t n = 0; same && n < written.size(); ++n)
            same = written[n].tick == wanted[n].tick && written[n].key == wanted[n].key && written[n].velocity == wanted[n].velocity && written[n].length == 12;
        expect(same, "PRINT writes the groove's notes (" + std::to_string(written.size()) + " of " + std::to_string(wanted.size()) + ")");
        expect(g.printed.test(0) && c.edits.size() == undo_depth + 1, "the pattern printed, one undo step");
        c.play();
        uint64_t at = frame;
        until(at + 8 * quarter + 512);
        heard = keys_between(at - 2, at + 8 * quarter - 64);
        expect(heard == expected, "printed: the notes play, Generate quiet (" + std::to_string(heard.size()) + " heard, " + std::to_string(expected.size()) + " written)");
        c.stop();
        blocks(8);
        c.undo();
        expect(!g.printed.test(0) && patterns.at[0][0].events.empty(), "undo: live again, the notes gone");
        c.play();
        at = frame;
        until(at + 2 * quarter);
        expect(!keys_between(at - 2, at + 2 * quarter).empty(), "and Generate plays again");
        c.stop();
        blocks(8);
        c.redo();
        expect(g.printed.test(0) && !patterns.at[0][0].events.empty(), "redo: printed again");
        tap(SurfaceButton::TopLeft, 11000); // B1 GROOVE
        expect(!g.printed.test(0) && patterns.at[0][0].events.size() == wanted.size() && c.edits.last() && c.edits.last()->generate_before,
               "B1 GROOVE: live again, its notes stay, one undo step");
        // Found OS 0.10.3: B1 again turns it off there, its notes staying, one undo step; the undo brings it live.
        const size_t b1_depth = c.edits.size();
        tap(SurfaceButton::TopLeft, 11050);
        expect(g.printed.test(0) && patterns.at[0][0].events.size() == wanted.size() && c.edits.size() == b1_depth + 1 &&
                   std::string(ui.notice) == "SEQ 1: Frank off", "B1 GROOVE on a live sequence: off, its notes stay, one undo step (" + std::string(ui.notice) + ")");
        c.undo();
        expect(!g.printed.test(0) && patterns.at[0][0].events.size() == wanted.size(), "undo: live again");
        snap = {};
        shell->snapshot(snap, 11100);
        expect(snap.generate.shown && snap.generate.count > 0, "the page's groove in the snapshot");

        // Freeze is refused while the pattern plays live (a frozen track plays no Generate).
        Context::PrintAsk ask;
        ask.track = 0; ask.mode = Context::PrintAsk::Freeze;
        c.freeze(ask);
        expect(std::string(ui.notice) == "Freeze: Frank plays live" && !c.frozen(0), "Freeze refused while live");

        // SEQ RECORD on a live pattern (four bars): armed first, REC 1-4; Play counts in; one pass written, printed.
        // Found OS 0.10.3: Generate is off in the second sequence until B1 GROOVE turns it on there.
        c.launch(0, 1);
        expect(g.printed.test(1) && !c.generate_live_here(), "the second sequence: Generate off, never turned on there");
        c.generate_live();
        expect(!g.printed.test(1) && c.generate_live_here(), "B1 GROOVE turns it on there");
        ui.settings.count_in = true;
        const size_t takes_before = c.edits.size();
        tap(SurfaceButton::SeqRecord, 12000);
        snap = {};
        shell->snapshot(snap, 12010);
        expect(c.generate_take.track == 0 && !ui.rec_armed && !ui.recording, "SEQ RECORD on a live pattern arms a Generate take");
        expect(header_text(snap) == "REC 1-4" && place_bar_of(snap).tone == PlaceBar::Tone::Waiting, "armed: REC 1-4 (" + header_text(snap) + "), the place bar waiting");
        c.play();
        blocks(8);
        expect(host.count_in() > 0, "Play with the take armed counts in");
        until(frame + 4 * quarter + 4 * quarter + 256); // the count-in's bar, then a bar of the take
        snap = {};
        shell->snapshot(snap, 13000);
        expect(snap.generate_take.state == 2 && header_text(snap) == "REC 2/4" && place_bar_of(snap).tone == PlaceBar::Tone::Recording,
               "running: REC 2/4 (" + header_text(snap) + "), the place bar recording");
        until(frame + 12 * quarter + 4 * 128);
        expected = expected_pass(project.tracks[0]);
        const auto& take = patterns.at[0][1].events;
        bool both = take.size() == 2 * expected.size();
        for (const auto& e : take) both &= e.tick < 16 * ticks_per_quarter;
        expect(both, "a whole take writes exactly one pass (" + std::to_string(take.size()) + " notes, a pass of 4 bars holds " + std::to_string(2 * expected.size()) + ")");
        { // Timing is +30 ms here: the take writes what PRINT would, each note where it was heard
            const auto as_printed = print_notes(project.tracks[0], patterns.at[0][1].length);
            unsigned off = 0;
            for (const auto& e : take)
                off += std::none_of(as_printed.begin(), as_printed.end(), [&](const auto& w) { return w.key == e.key && std::abs(int(w.tick) - int(e.tick)) <= 1; });
            expect(g.timing == 30 && as_printed.size() == take.size() && off == 0, "the take keeps Timing (" + std::to_string(off) + " notes off PRINT's ticks)");
        }
        expect(g.printed.test(1) && c.generate_take.track < 0 && c.edits.size() == takes_before + 1, "the take printed its pattern, one undo step, the take over");
        c.stop();
        ui.settings.count_in = false;
        blocks(8);
        // A stop mid-take: nothing stays, not the two bars a Free pattern was given for it.
        c.launch(0, 2);
        c.generate_live(); // Found OS 0.10.3: on there first
        const size_t depth = c.edits.size();
        tap(SurfaceButton::SeqRecord, 14000);
        expect(patterns.at[0][2].length == 8 * ticks_per_quarter && !patterns.at[0][2].free, "a Free pattern takes Generate's two bars");
        c.play();
        until(frame + 5 * quarter);
        expect(host.live_take_state() == EngineHost::LiveTakeState::Running, "the take runs");
        c.stop();
        blocks(8);
        expect(patterns.at[0][2].events.empty() && patterns.at[0][2].free && !g.printed.test(2) && c.edits.size() == depth && c.generate_take.track < 0,
               "a stop mid-take writes nothing");

        // Found OS 0.10.3: a sequence made new is off on a Generate kit (here one turned on before 0.10.3, every bit clear
        // but those it printed), and PRINT there says how to turn it on.
        g.printed.reset(9);
        c.pick_sequence(9);
        blocks(4);
        expect(c.project.scene == 9 && g.printed.test(9) && !c.generate_live_here(), "a new sequence: Generate off on the Generate kit");
        c.generate_print();
        expect(std::string(ui.notice) == "Frank off: B1 turns it on" && patterns.at[0][9].events.empty(),
               "PRINT where Generate is off: nothing written, B1 named (" + std::string(ui.notice) + ")");

        // Found OS 1.0.1: one bar, at every Feel. Groove 4's bar 2 opens ahead of its bar line from Rigid up (tests/
        // found_generate.cpp has every groove); PRINT and a take of one bar hold bar 1's own hits and no more.
        {
            project.tracks[0].pad_notes = chromatic_pad_notes();
            for (unsigned k = 0; k < 16; ++k) if (!project.tracks[0].pads[k].used()) project.tracks[0].pads[k] = project.tracks[0].pads[4];
            c.stop(); blocks(8);
            shell->load_engine(); // the engine plays the pads filled just now
            ui.settings.count_in = false;
            unsigned wrong = 0, late = 0;
            const unsigned early_ones[] {4, 11, 41, 48, 57, 60, 64, 69, 85, 86, 91};
            unsigned n = 0;
            for (const unsigned groove : early_ones) {
                c.pick_sequence(10);
                sequence_bar(c, 10);
                set_groove(groove - 1);
                c.apply(Binding {Binding::Kind::GenerateTiming, 0, -40, 40, g.timing}, 0);
                c.apply(Binding {Binding::Kind::GenerateFeel, 0, 0, 4, g.stop}, 0);
                c.close_gesture();
                size_t own = 0;
                for (const auto& h : plain(4)) own += h.at < 4 - 1e-9;
                c.apply(Binding {Binding::Kind::GenerateFeel, 0, 0, 4, g.stop}, int(1 + n++ % 4));
                c.close_gesture();
                if (g.printed.test(10)) c.generate_live();
                c.generate_print();
                wrong += patterns.at[0][10].events.size() != own || !own;
                // And a take: armed, one pass played, the notes it wrote.
                patterns.at[0][10].events.clear(); c.sync_pattern(0, 10);
                c.generate_live();
                expect(c.generate_live_here(), "live again for the take");
                tap(SurfaceButton::SeqRecord, 20000 + n * 100);
                c.play();
                until(frame + 4 * quarter + 8 * 128);
                c.stop(); blocks(8);
                late += patterns.at[0][10].events.size() != own;
                patterns.at[0][10].events.clear(); c.sync_pattern(0, 10);
            }
            expect(wrong == 0, "one bar PRINTed at a looser Feel holds its own hits alone (" + std::to_string(wrong) + " of 11 grooves wrong)");
            expect(late == 0, "and so does a take of one bar (" + std::to_string(late) + " of 11 grooves wrong)");
            project.tracks[0].pad_notes[10] = 40;
        }

        // The project's file keeps it all: the layout, the settings and printed bits, the map, the kept punch-in.
        auto bytes = save_project(project, patterns);
        auto back = std::make_unique<Project>();
        auto back_patterns = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_patterns).empty(), "the project loads back");
        expect(back->tracks[0].layout == PadLayout::Generate && back->tracks[0].generate == project.tracks[0].generate
                   && back->tracks[0].pad_notes == project.tracks[0].pad_notes && back_patterns->at[0][0].punches == patterns.at[0][0].punches,
               "a round trip keeps Generate's layout, settings, map and kept punch-ins");

        std::printf("MELODEE_GENERATE_CHECK checks=%u failed=%u\n", checks, failures);
        return failures;
    }

private:
    static constexpr uint64_t quarter = 22050; // frames, at 120 BPM
    EngineHost host;
    std::unique_ptr<Shell> shell;
    SampleData tone;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    uint64_t frame = 0;
    struct On { uint64_t frame; int key; };
    std::vector<On> ons;
    unsigned checks = 0, failures = 0;

    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 16) std::printf("MELODEE_GENERATE_CHECK failed: %s\n", what.c_str());
    }
    // A block of the engine, then what the MIDI thread does between (a take's hits, the grooves and what it tells).
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            frame += 128;
            MidiOutEvent e;
            while (host.take_midi(e)) if (e.kind == MidiOutEvent::Kind::NoteOn && e.b > 0) ons.push_back({e.frame, int(e.a)});
            auto& c = shell->context();
            c.generate_takes();
            c.generate_tick();
        }
    }
    void until(uint64_t f) { while (frame < f) blocks(1); }
    static void sequence_bar(Context& c, unsigned n) { c.sequence_to(n, 4 * ticks_per_quarter); }
    uint64_t origin = 0; // the frame the transport began on, where the bars are counted from
    uint64_t next_bar() const { const uint64_t bar = 4 * quarter; return origin + ((frame - origin) / bar + 1) * bar; }
    uint64_t next_pass(uint64_t from) const { const uint64_t pass = 8 * quarter; return from + ((frame - from) / pass + 1) * pass; }
    std::vector<int> keys_between(uint64_t from, uint64_t to) const {
        std::vector<int> keys;
        for (const auto& o : ons) if (o.frame >= from && o.frame < to) keys.push_back(o.key);
        std::sort(keys.begin(), keys.end());
        return keys;
    }
    std::vector<GenerateSource::Hit> plain(double length = 0) const { // the sequence's, quarter notes; 0: whole pairs of bars
        std::vector<GenerateSource::Hit> out(512);
        const int n = shell->context().generate_state->hits(0, out.data(), unsigned(out.size()), shell->context().generate_tempo(), length);
        out.resize(size_t(std::max(n, 0)));
        return out;
    }
    bool plays_note(int note) const { for (const auto& h : plain()) if (h.note == note) return true; return false; }
    void set_groove(unsigned n) { shell->context().apply(Binding {Binding::Kind::GenerateGroove, 0, 0, 99, 0}, int(n)); }
    // A pass's hits as the kit plays them: each on the pad the map gives its note, a pad with no sample left out.
    std::vector<int> expected_pass(const Track& t) const {
        std::vector<int> keys;
        for (const auto& h : plain()) {
            const int pad = pad_of_note(t.pad_notes, h.note);
            if (pad >= 0 && t.pads[size_t(pad)].used()) keys.push_back(int(sampler_first_note) + pad);
        }
        std::sort(keys.begin(), keys.end());
        return keys;
    }
    std::vector<Event> print_notes(const Track& t, uint32_t length) const {
        Pattern p;
        p.length = length;
        for (uint32_t base = 0; base < length; base += 8 * ticks_per_quarter)
            for (const auto& h : plain(double(length) / ticks_per_quarter)) {
                const int pad = pad_of_note(t.pad_notes, h.note);
                const uint32_t tick = base + uint32_t(std::lround(h.at * ticks_per_quarter)) % (8 * ticks_per_quarter);
                if (pad < 0 || !t.pads[size_t(pad)].used() || tick >= length) continue;
                Event e;
                e.tick = tick; e.key = uint8_t(sampler_first_note + unsigned(pad)); e.velocity = h.velocity; e.length = 12;
                p.add(e);
            }
        return p.events;
    }
    static std::string header_text(const Snapshot& s) {
        const auto h = header_of(s);
        return h.left.empty() ? std::string() : h.left[0].text.toStdString();
    }
    void pad(unsigned p, bool down, uint8_t velocity, uint32_t ms) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? velocity : 0;
        shell->surface(e, ms);
    }
    void button(SurfaceButton b, bool pressed, uint32_t ms) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        shell->surface(e, ms);
    }
    void tap(SurfaceButton b, uint32_t ms) { button(b, true, ms); button(b, false, ms + 40); }
    void turn(int delta, uint32_t ms) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::Wheel);
        e.input.delta = delta;
        shell->surface(e, ms);
    }
};

} // namespace

int generate_check() {
    auto check = std::make_unique<GenerateCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
