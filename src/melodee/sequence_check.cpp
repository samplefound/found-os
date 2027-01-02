// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-sequence-check: Found OS 0.10, Stage 1, a sequence owns its notes (model/sequence_columns.h,
// shell/scene_jobs.cpp, shell/chain_jobs.cpp), through the shell and listening to the engine. A new project at the
// last answers' home tempo, key and scale, its first sequence 4 bars; a blank sequence picked: 4 bars at the home
// tempo and key; Double and Half Seq on every track, one undo each; K1 BARS lowered cutting the bars past the new end
// on every track with a notice, a turn's cuts one undo that brings them back; a pick while playing waiting for the
// sequence playing to END (not the next bar), its tempo and its own key going live on the bar it takes over, the
// project's key back with the next; picking the playing one taking a wait back; SEQ held making the pads the
// sequences; a whole sequence copied (an empty one at once, one in use asked), one undo; Recall written into the
// sequence in hand as if recorded, one undo (Found OS 0.10.4: over two passes, the newest alone); START (Shift + K1)
// making a bar the top on every track, once the turning stops, one undo, refused while playing and with an audio take; the Tempo page's SHIFT row the project's home values. The screens' side
// (the mockup's screens 1 to 4 and 7): Patterns gone, Sequences in its place; SEQ held's cards Sequences' (K1 BARS, K2
// TEMPO, K3 none, the Shift row SPEED alone); COPY under SEQ held on another page waiting for its pad, B1 CANCEL and
// letting go of SEQ stopping it, a pad copying; BPM per pattern gone from the Tempo page's Push; the new project
// sheet after New project's question, on the last answers, CANCEL leaving the project as it was, START making it.
// Found OS 0.10.5, Copy Tracks (SHIFT + B2): lit tracks FROM one sequence INTO another, repeated to fill a longer one
// and cut at a shorter one's end, Generate's on or off with them, INTO's mutes, key and tempo its own; a blank INTO made
// at FROM's length; one undo each; no track or the same sequence refused; another page closing it.
// Run by tests/test_found.py.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/pages/page.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include <array>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace melodee {
namespace {

class SequenceCheck {
public:
    unsigned run() {
        shell = std::make_unique<Shell>(host);
        shell->load_engine();
        auto& c = shell->context();
        auto& ui = shell->ui();
        const uint32_t bar = c.project.bar_ticks();

        // A new project: the home tempo, key and scale the last answers (Settings), sequence 1 blank at them, 4 bars.
        ui.settings.new_tempo = 900; ui.settings.new_root = 9; ui.settings.new_scale = 1;
        c.new_project();
        settle();
        expect(c.project.home_tempo == 900 && c.project.home_root == 9 && c.project.home_scale == 1, "a new project's home values: the last answers");
        expect(c.project.tempo == 900 && c.project.root == 9 && c.project.scale == 1 && c.project.scenes[0].tempo == 900, "live: sequence 1's, the home ones");
        expect(c.seq_ticks(0) == 4 * bar && all_tracks(0, 4 * bar), "sequence 1: 4 bars on every track");
        c.start_new_project_at(false, 1000, 2, 0); // the sheet's START
        settle();
        expect(c.project.home_tempo == 1000 && c.project.home_root == 2 && c.project.home_scale == 0 && c.project.tempo == 1000 &&
                   ui.settings.new_tempo == 1000 && ui.settings.new_root == 2 && ui.settings.new_scale == 0,
               "START: a new project at the sheet's tempo, key and scale, kept for the next sheet");
        load_sound(c.project.tracks[0], EngineKind::Sampler, 0);
        load_sound(c.project.tracks[1], EngineKind::Sampler, 0);
        c.select_track(0);
        shell->load_engine();

        // Notes: track 1 a note on bars 1 and 3, track 2 on bar 2 (4 bars).
        note(0, 0, 0, 36); note(0, 0, 2 * bar, 37); note(1, 0, bar + 96, 38);

        // Found OS 1.0.1: NOW beside the sequences. Notes and no name is not "Empty"; a blank sequence is.
        {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, 1000);
            expect(!c.project.scenes[0].name[0] && std::string(unnamed_sequence(*snap, 0)) == "No name", "SEQ 1, notes and no name: No name");
            expect(std::string(unnamed_sequence(*snap, 5)) == "Empty", "SEQ 6, nothing in it: Empty");
            auto& track = c.project.tracks[0];
            const auto layout = track.layout;
            const auto printed = track.generate.printed;
            track.layout = PadLayout::Generate; track.generate.printed.set(); track.generate.printed.reset(5);
            shell->snapshot(*snap, 1001);
            expect(std::string(unnamed_sequence(*snap, 5)) == "No name" && std::string(unnamed_sequence(*snap, 6)) == "Empty", "SEQ 6 with Frank live: No name; SEQ 7, where Frank is off: Empty");
            track.layout = layout; track.generate.printed = printed;
        }

        // Double Seq: every track 8 bars, the notes again in the new half; one undo.
        c.double_length();
        expect(all_tracks(0, 8 * bar) && c.patterns.at[0][0].events.size() == 4 && c.patterns.at[1][0].events.size() == 2 &&
                   has(1, 0, 5 * bar + 96), "Double Seq: every track 8 bars, its notes twice");
        c.undo();
        expect(all_tracks(0, 4 * bar) && c.patterns.at[0][0].events.size() == 2 && c.patterns.at[1][0].events.size() == 1, "one undo: back to 4 bars on every track");
        // Half Seq: every track 2 bars, track 1's bar-3 note cut; one undo.
        c.half_length();
        expect(all_tracks(0, 2 * bar) && c.patterns.at[0][0].events.size() == 1 && has(1, 0, bar + 96), "Half Seq: every track 2 bars, what lay past cut");
        c.undo();
        expect(all_tracks(0, 4 * bar) && c.patterns.at[0][0].events.size() == 2, "one undo: Half Seq's bars back");

        // K1 BARS lowered: the bars past the new end cut on every track, named; a turn (4, 2, 1) one undo that brings them back.
        const size_t depth = c.edits.size();
        c.set_length(2 * bar);
        expect(all_tracks(0, 2 * bar) && c.patterns.at[0][0].events.size() == 1 && std::string(ui.notice) == "Bars 3-4 cut",
               "BARS down to 2: bars 3-4 cut on every track (" + std::string(ui.notice) + ")");
        c.now += 300;
        c.set_length(bar);
        expect(all_tracks(0, bar) && c.patterns.at[1][0].empty() && std::string(ui.notice) == "Bars 2-4 cut" && c.edits.size() == depth + 1,
               "BARS down to 1 in the same turn: one edit, bars 2-4 (" + std::string(ui.notice) + ")");
        c.set_length(4 * bar);
        expect(all_tracks(0, 4 * bar) && c.patterns.at[0][0].events.size() == 1 && c.edits.size() == depth + 1, "BARS up: empty bars added, nothing to undo");
        c.undo();
        expect(all_tracks(0, 4 * bar) && c.patterns.at[0][0].events.size() == 2 && has(1, 0, bar + 96), "one undo: every note cut is back");

        // A blank sequence picked (stopped): 4 bars at the home tempo and key, in hand at once.
        c.set_key(5, 2); // sequence 1's own key and scale: not the project's
        expect(c.project.scenes[0].root == 5 && c.project.scenes[0].scale == 2 && c.project.root == 5, "SAMPLE held K1 KEY and K2 SCALE: live and the sequence's own");
        c.pick_sequence(2);
        pump();
        expect(c.project.scene == 2 && all_tracks(2, 4 * bar) && c.project.scenes[2].tempo == 1000 && c.project.tempo == 1000,
               "SEQ 3, blank: in hand at once, 4 bars at the home tempo");
        expect(c.project.root == 2 && c.project.scale == 0 && c.project.scenes[2].root == scene_home, "a blank sequence on the project's key");
        c.set_tempo(1100); // TAP TEMPO, K1 on Tempo, the wheel: live and the sequence in hand's
        expect(c.project.scenes[2].tempo == 1100 && c.project.scenes[0].tempo == 1000 && c.project.tempo == 1100, "the tempo: the sequence in hand's");
        c.pick_sequence(0);
        pump();
        expect(c.project.root == 5 && c.project.scale == 2 && c.project.tempo == 1000, "SEQ 1 again: its own key and tempo live");
        // The Tempo page's SHIFT row: the project's home key, scale and tempo; a sequence on the project's key follows.
        ui.page = PageId::Tempo;
        const Pattern pattern;
        const auto home = page_bindings(c.project, ui, pattern, true);
        expect(home[0].kind == Binding::Kind::HomeRoot && home[1].kind == Binding::Kind::HomeScale && home[2].kind == Binding::Kind::HomeTempo &&
                   home[2].value == 100, "the Tempo page's SHIFT + K1 to K3: the home key, scale and tempo");
        c.apply(home[2], 95);
        expect(c.project.home_tempo == 950 && c.project.tempo == 1000, "SHIFT + K3: the home tempo (sequences made from now on), the live one stays");
        ui.page = PageId::Stage;

        // Switching: SEQ 1 (4 bars) plays; SEQ 2 picked in its first bar waits for its END, not the next bar.
        c.select_track(0);
        c.pick_sequence(1);
        pump();
        c.set_key(7, 0); // SEQ 2's own key
        c.set_tempo(1200);
        c.pick_sequence(0);
        pump();
        expect(c.project.scene == 0 && c.project.root == 5, "SEQ 1 in hand (stopped: at once)");
        c.play();
        const uint64_t start = frame; // the transport's first frame (within a block)
        blocks(8);
        expect(host.playing() && host.pattern_of(0) == 0, "playing SEQ 1");
        const uint32_t frames_bar = uint32_t(44100.0 * 60.0 / 100.0 * 4); // a bar at SEQ 1's 100 BPM
        until(start + frames_bar / 2);
        expect(host.tempo_now() == 1000, "SEQ 1 plays at its 100 BPM (" + std::to_string(host.tempo_now()) + ")");
        c.pick_sequence(1);
        pump();
        expect(ui.seq_next == 1 && ui.seq_now == 0 && host.pattern_of(0) == 0, "picked in bar 1: NEXT is SEQ 2, SEQ 1 plays on");
        until(start + frames_bar + frames_bar / 2); // bar 2: the next bar line passed
        expect(host.ticks() >= bar + bar / 2 - 8 && host.ticks() <= bar + bar / 2 + 8, "bar 2 and a half (" + std::to_string(host.ticks()) + ")");
        expect(host.pattern_of(0) == 0 && host.pattern_of(1) == 0 && c.project.root == 5, "at bar 2 SEQ 1 still plays (not the next bar)");
        int switched = -1, sent = -1;
        while (frame < start + 3 * frames_bar + frames_bar / 2) { // its last bar: launched for the bar line, not taken over
            blocks(1);
            if (sent < 0 && c.takeover.scene >= 0) sent = int(host.ticks());
            if (switched < 0 && host.pattern_of(0) == 1) switched = int(host.ticks());
        }
        expect(switched < 0 && sent >= int(3 * bar), "launched in the last bar (sent at tick " + std::to_string(sent) + ", switched at " + std::to_string(switched) + ")");
        expect(host.pattern_of(0) == 0 && ui.seq_next == 1 && c.project.root == 5 && host.tempo_now() == 1000,
               "its last bar: SEQ 1 still, its tempo and key (pattern " + std::to_string(host.pattern_of(0)) + ", next " + std::to_string(ui.seq_next) +
                   ", key " + std::to_string(c.project.root) + ", " + std::to_string(host.tempo_now()) + ")");
        until(start + 4 * frames_bar + 2048); // the end of SEQ 1's 4 bars
        expect(host.pattern_of(0) == 1 && host.pattern_of(1) == 1 && ui.seq_next == -1 && ui.seq_now == 1, "at its end SEQ 2 takes over, every track");
        expect(c.project.root == 7 && c.project.scale == 0 && host.tempo_now() == 1200, "SEQ 2's own key and tempo live as it takes over");
        // Back to SEQ 3 (on the project's key): the home key back as it takes over; picking the one playing takes a wait back.
        c.pick_sequence(2);
        pump();
        expect(ui.seq_next == 2, "SEQ 3 waits");
        c.pick_sequence(1);
        pump();
        expect(ui.seq_next == -1 && c.scene_waiting < 0, "the one playing picked again: the wait taken back");
        c.pick_sequence(2);
        until(start + 4 * frames_bar + 4 * 88200 + 4096); // the end of SEQ 2's 4 bars at 120 BPM
        expect(host.pattern_of(0) == 2 && c.project.root == 2 && c.project.scale == 0 && c.project.scene == 2,
               "SEQ 3 takes over at SEQ 2's end: the project's key back");
        // SEQ held: the pads are the sequences; a pad picks one (it waits).
        button(SurfaceButton::Seq, true);
        expect(ui.seq_held, "SEQ held");
        pad(0, true); pad(0, false);
        expect(ui.seq_next == 0, "SEQ held + pad 1: SEQ 1 picked, waiting (next " + std::to_string(ui.seq_next) + ", " + ui.notice + ")");
        button(SurfaceButton::Seq, false);
        c.stop();
        blocks(4); // the Stop heard, the waiting pick launched at once
        blocks(2); // and taken
        expect(!host.playing() && c.project.scene == 0 && host.pattern_of(0) == 0, "stopped: the waiting pick in hand at once");

        // COPY: the sequence in hand into an empty one at once, into one in use asked first; one undo each.
        c.copy_scene(0, 6);
        expect(same_column(0, 6) && std::string(c.project.scenes[6].name) == std::string(c.project.scenes[0].name) &&
                   c.project.scenes[6].tempo == c.project.scenes[0].tempo && c.project.scenes[6].root == 5, "COPY into an empty SEQ 7: at once, notes, tempo, key");
        c.undo();
        expect(!sequence_holds(c.patterns, 6) && c.project.scenes[6].plain(), "one undo: SEQ 7 empty again");
        c.copy_scene(0, 1);
        expect(ui.ask == UiState::Ask::CopySequence && !same_column(0, 1), "COPY into SEQ 2, in use: asked first");
        ask_button(c, SurfaceButton::TopRight);
        expect(same_column(0, 1) && c.project.scenes[1].root == 5, "Do it: SEQ 2 a copy of SEQ 1");
        c.undo();
        expect(!same_column(0, 1) && c.project.scenes[1].root == 7, "one undo: SEQ 2 as it was");

        // Found OS 0.10.5, Copy Tracks (SHIFT + B2 on Sequences, the mockup's screen 5).
        {
            // SEQ 2 made 8 bars, a note of its own on tracks 1 and 2; track 1 muted there; Generate live in SEQ 1 and off
            // in SEQ 2. None of it is an edit, so it is put back by hand at the end.
            std::array<Pattern, track_count> seq2;
            for (unsigned t = 0; t < track_count; ++t) seq2[t] = c.patterns.at[t][1];
            const auto mutes = c.project.tracks[0].scene_mutes;
            const auto generate = c.project.tracks[0].generate;
            c.pick_sequence(1);
            pump();
            c.set_length(8 * bar);
            note(0, 1, 5 * bar, 40); note(1, 1, 6 * bar, 41); note(1, 1, bar, 42);
            set_scene_muted(c.project.tracks[0], 1, true);
            c.project.tracks[0].generate.printed.set(0, false);
            c.project.tracks[0].generate.printed.set(1, true);
            c.pick_sequence(0);
            pump();
            ui.page = PageId::Scenes;
            button(SurfaceButton::Shift, true); button(SurfaceButton::TopMiddle, true); button(SurfaceButton::TopMiddle, false); button(SurfaceButton::Shift, false);
            expect(ui.track_copy_open() && ui.track_copy.from == 0 && ui.track_copy.into == 1 && ui.track_copy.picked == 0,
                   "SHIFT + B2: Copy Tracks, FROM the sequence in hand, INTO the next, no track lit");
            const Pattern any;
            const auto cards = page_bindings(c.project, ui, any, false);
            expect(cards[0].kind == Binding::Kind::CopyFrom && cards[1].kind == Binding::Kind::CopyInto && cards[0].min == 0 &&
                       cards[0].max == 15 && cards[0].value == 0 && cards[1].value == 1 && cards[2].kind == Binding::Kind::None,
                   "K1 FROM, K2 INTO through the bank's sixteen, K3 none");
            expect(page_bindings(c.project, ui, any, true)[0].kind == Binding::Kind::CopyFrom, "SHIFT held: K1 stays FROM (no START while it is open)");
            button(SurfaceButton::TopRight, true); button(SurfaceButton::TopRight, false);
            expect(ui.track_copy_open() && std::string(ui.notice) == "Pick the tracks to copy", "B3 COPY with no track lit: refused, still open");
            pad(14, true); pad(14, false);
            expect(ui.track_copy.picked == 0, "a track with no sound stays dark (" + std::string(ui.notice) + ")");
            copy_press_held();
            expect(ui.copying == UiState::Copying::Off && ui.track_copy_open(), "SHIFT + ERASE arms nothing while it is open");
            pad(0, true); pad(0, false);
            expect(ui.track_copy.picked == 1, "pad 1 lights track 1");
            const size_t depth = c.edits.size();
            button(SurfaceButton::TopRight, true); button(SurfaceButton::TopRight, false);
            const auto& in2 = c.patterns.at[0][1];
            expect(!ui.track_copy.open && c.edits.size() == depth + 1 && std::string(ui.notice) == "Track 1 to SEQ 2",
                   "B3 COPY: one edit, the sheet closed (" + std::string(ui.notice) + ")");
            expect(in2.length == 8 * bar && in2.events.size() == 4 && has(0, 1, 0) && has(0, 1, 2 * bar) && has(0, 1, 4 * bar) && has(0, 1, 6 * bar) &&
                       !has(0, 1, 5 * bar), "track 1 into the longer SEQ 2: SEQ 1's notes repeated to fill 8 bars, its own gone");
            expect(all_tracks(1, 8 * bar) && c.patterns.at[1][1].events.size() == 2 && has(1, 1, 6 * bar),
                   "SEQ 2 still 8 bars on every track; track 2, not lit, as it was");
            expect(!c.project.tracks[0].generate.printed.test(1), "Generate's on in SEQ 1 comes with the track");
            expect(scene_muted(c.project.tracks[0], 1) && c.project.scenes[1].root == 7 && c.project.scenes[1].tempo == 1200 && in2.events.front().key == 36,
                   "SEQ 2's mute, key and tempo stay its own; no note moved to its key");
            c.undo();
            expect(c.patterns.at[0][1].events.size() == 1 && has(0, 1, 5 * bar) && c.project.tracks[0].generate.printed.test(1),
                   "one undo: track 1's own SEQ 2 back, Generate off there again");

            // FROM SEQ 2 (8 bars) INTO SEQ 1 (4): track 2's notes past bar 4 cut; K1 and K2 set the sheet.
            c.open_track_copy();
            c.apply(cards[0], 1); c.apply(cards[1], 0);
            ui.track_copy.picked = 1u << 1;
            expect(c.copy_tracks() && c.patterns.at[1][0].length == 4 * bar && c.patterns.at[1][0].events.size() == 1 && has(1, 0, bar) &&
                       all_tracks(0, 4 * bar), "track 2 into the shorter SEQ 1: cut at its end, SEQ 1 still 4 bars");
            c.undo();
            expect(c.patterns.at[1][0].events.size() == 1 && has(1, 0, bar + 96), "one undo: SEQ 1's track 2 as it was");

            // A lit track with nothing in FROM clears it in INTO: track 2 from SEQ 3 (empty) into SEQ 1.
            c.open_track_copy();
            ui.track_copy.from = 2; ui.track_copy.into = 0; ui.track_copy.picked = 1u << 1;
            expect(c.copy_tracks() && c.patterns.at[1][0].empty() && c.patterns.at[1][0].length == 4 * bar, "nothing in FROM: track 2 cleared in SEQ 1");
            c.undo();
            expect(has(1, 0, bar + 96), "one undo: its note back");

            // INTO never made (SEQ 9): made at FROM's length, on the project's tempo; one undo leaves it blank again.
            c.open_track_copy();
            ui.track_copy.from = 1; ui.track_copy.into = 8; ui.track_copy.picked = 1u << 1;
            expect(c.copy_tracks() && all_tracks(8, 8 * bar) && c.patterns.at[1][8] == c.patterns.at[1][1] &&
                       c.project.scenes[8].tempo == c.project.home_tempo, "into a blank SEQ 9: made at SEQ 2's 8 bars, the home tempo");
            c.undo();
            expect(sequence_blank(c.project, c.patterns, 8), "one undo: SEQ 9 blank again");

            // FROM and INTO the same: refused; another page closes the sheet.
            c.open_track_copy();
            ui.track_copy.into = ui.track_copy.from; ui.track_copy.picked = 1;
            expect(!c.copy_tracks() && std::string(ui.notice) == "Copy: pick another sequence" && ui.track_copy_open(), "FROM and INTO the same: refused");
            c.open(PageId::Stage);
            expect(!ui.track_copy.open, "another page closes it");
            ui.page = PageId::Stage;
            for (unsigned t = 0; t < track_count; ++t) c.restore_pattern(t, 1, seq2[t]); // the setup put back
            c.project.tracks[0].scene_mutes = mutes;
            c.project.tracks[0].generate = generate;
            c.generate_tick();
        }

        // Recall: what was played onto the tracks played, in the sequence in hand, added as if recorded; one undo.
        const size_t before = c.patterns.at[1][0].events.size();
        c.now += 5000;
        c.keep_played(1, sampler_first_note + 3, 100, true);
        c.now += 100;
        c.keep_played(1, sampler_first_note + 3, 0, false);
        c.now += 100;
        c.capture();
        expect(c.patterns.at[1][0].events.size() == before + 1 && all_tracks(0, 4 * bar) && c.patterns.at[0][0].events.size() == 2,
               "Recall: the note onto track 2 in SEQ 1, beside its own (" + std::string(ui.notice) + ")");
        c.undo();
        expect(c.patterns.at[1][0].events.size() == before, "one undo: Recall taken back");

        // Found OS 0.10.4 (Worn PK on the unit, 2026-11-30: Recall "saved 2 chords on top of each other"): eight bars
        // played over SEQ 1's four, a note at the top of each bar (key 50 + its bar), Recall at the end: the newest pass
        // alone, each note on its own bar, none of the first pass.
        {
            c.play();
            blocks(8);
            const uint32_t from = host.ticks();
            for (unsigned k = 0; k < 8; ++k) {
                until_tick(from + k * bar + 12);
                c.keep_played(1, 50 + k, 100, true);
                until_tick(from + k * bar + 36);
                c.keep_played(1, 50 + k, 0, false);
            }
            until_tick(from + 8 * bar - 24);
            c.capture();
            unsigned newest = 0, oldest = 0, placed = 0;
            for (const auto& e : c.patterns.at[1][0].events) {
                if (e.key >= 54 && e.key <= 57) { ++newest; placed += e.tick / bar == unsigned(e.key - 54); }
                if (e.key >= 50 && e.key <= 53) ++oldest;
            }
            expect(newest == 4 && placed == 4 && oldest == 0 && all_tracks(0, 4 * bar),
                   "Recall over two passes: the newest pass alone, a note a bar (" + std::to_string(newest) + " newest, " + std::to_string(placed) +
                       " on their bars, " + std::to_string(oldest) + " of the first pass; " + std::string(ui.notice) + ")");
            c.stop();
            blocks(8);
            c.undo();
            expect(c.patterns.at[1][0].events.size() == before, "one undo: that Recall taken back");
        }

        // Found OS 0.10.4, START (Sequences' Shift + K1): bar 3 of SEQ 1 made its bar 1 on every track together, one undo.
        // Track 1 has notes on bars 1 and 3 (36, 37), track 2 one on bar 2 (38).
        {
            c.open(PageId::Scenes);
            const auto shifted = page_bindings(c.project, ui, c.pattern(), true);
            expect(shifted[0].kind == Binding::Kind::SeqStart && shifted[0].min == 1 && shifted[0].max == 4 && shifted[0].value == 1,
                   "Sequences, Shift + K1: START, BAR 1 of 4");
            auto at = [&](unsigned t, unsigned key) { for (const auto& e : c.patterns.at[t][0].events) if (e.key == key) return int(e.tick); return -1; };
            const int t36 = at(0, 36), t37 = at(0, 37), t38 = at(1, 38);
            ui.last_pot = 0;
            ui.pots[0].engaged = true;
            c.apply(shifted[0], 3);
            expect(at(0, 36) == t36 && page_bindings(c.project, ui, c.pattern(), true)[0].value == 3, "turned to BAR 3: shown, nothing moved while it turns");
            c.now += 500;
            c.start_tick();
            expect(at(0, 37) == 0 && at(0, 36) == int(2 * bar) && at(1, 38) == t38 + int(2 * bar) && all_tracks(0, 4 * bar) &&
                       std::string(ui.notice) == "Bar 3 is bar 1 now" && !ui.pots[0].engaged,
                   "the turning stopped: bar 3 is bar 1 on every track, the pot to pick up again (" + std::string(ui.notice) + ")");
            expect(page_bindings(c.project, ui, c.pattern(), true)[0].value == 1, "the card back at BAR 1");
            c.undo();
            expect(at(0, 36) == t36 && at(0, 37) == t37 && at(1, 38) == t38, "one undo: the bars where they were");
            c.play();
            blocks(8);
            expect(!c.start_from(0, 3) && std::string(ui.notice) == "START: stop first" && at(0, 36) == t36, "playing: START refused");
            c.stop();
            blocks(8);
            c.patterns.at[5][0].audio.take = 1;
            c.patterns.at[5][0].audio.frames = 100;
            expect(!c.start_from(0, 3) && std::string(ui.notice) == "START: not with an audio take" && at(0, 36) == t36, "an audio take: START refused");
            c.patterns.at[5][0].audio = {};
            // Through the knob itself, with Settings' takeover on Scaled (its default): SHIFT + K1 from the left end to
            // bar 3 moves it; then the pot sits at bar 3 with the card back at BAR 1, and a small touch moves nothing
            // (START always picks up).
            ui.settings.knob_takeover = Takeover::Scaled;
            button(SurfaceButton::Shift, true);
            knob(0, 0);
            knob(0, 96);
            c.now += 500;
            c.start_tick();
            expect(at(0, 37) == 0 && at(0, 36) == int(2 * bar), "SHIFT + K1 from its left end to BAR 3, let go: bar 3 is bar 1");
            knob(0, 104);
            expect(ui.start_pending == 0, "a small touch after: nothing waits to move (START picks up)");
            c.now += 500;
            c.start_tick();
            expect(at(0, 37) == 0 && at(0, 36) == int(2 * bar), "and nothing moved");
            button(SurfaceButton::Shift, false);
            c.undo();
            expect(at(0, 36) == t36 && at(0, 37) == t37, "one undo: back");
        }

        // The screens (the Sequences and Song mockup, settled 2026-11-29): Patterns is gone; Sequences opens in its place,
        // and its B1 stays there.
        c.open(PageId::Patterns);
        expect(ui.page == PageId::Scenes, "Patterns opened: Sequences in its place");
        button(SurfaceButton::TopLeft, true); button(SurfaceButton::TopLeft, false);
        expect(ui.page == PageId::Scenes, "B1 on Sequences: Sequences still (no second page)");
        // SEQ held over Roll: the Sequences picture's cards, K1 BARS and K2 TEMPO of the sequence in hand, K3 none.
        c.open(PageId::Roll);
        button(SurfaceButton::Seq, true);
        const auto held = page_bindings(c.project, ui, c.pattern(), false);
        expect(held[0].kind == Binding::Kind::PatternLength && held[1].kind == Binding::Kind::SceneTempo && held[1].id == int(c.project.scene) &&
                   !held[2].bound(), "SEQ held over Roll: K1 BARS, K2 TEMPO, K3 none");
        const auto held_shift = page_bindings(c.project, ui, c.pattern(), true);
        expect(held_shift[0].kind == Binding::Kind::SeqStart && held_shift[1].kind == Binding::Kind::SceneTempo &&
                   held_shift[2].kind == Binding::Kind::TrackSpeed, "SEQ held + Shift: START on K1, SPEED on K3 (Found OS 0.10.4)");
        // COPY under SEQ held: waits for its pad (the knobs with it); B1 CANCEL stops it, still on Roll.
        copy_press_held();
        expect(ui.copying == UiState::Copying::Scenes, "SEQ held + SHIFT + ERASE over Roll: COPY waits for its pad");
        bool idle = true;
        for (const auto& b : page_bindings(c.project, ui, c.pattern(), false)) idle &= !b.bound();
        expect(idle, "COPY waiting: no knob has a job");
        button(SurfaceButton::TopLeft, true); button(SurfaceButton::TopLeft, false);
        expect(ui.copying == UiState::Copying::Off && ui.page == PageId::Roll, "B1 CANCEL: the copy off, still on Roll");
        copy_press_held();
        button(SurfaceButton::Seq, false);
        expect(ui.copying == UiState::Copying::Off, "SEQ let go over Roll: the copy off");
        // And a pad copies: the sequence in hand into empty SEQ 8 at once, one undo.
        const unsigned hand = c.project.scene % pattern_count;
        button(SurfaceButton::Seq, true);
        copy_press_held();
        pad(7, true); pad(7, false);
        expect(ui.copying == UiState::Copying::Off && same_column(hand, 7) && sequence_holds(c.patterns, 7), "COPY, then pad 8: the sequence in hand copied there");
        button(SurfaceButton::Seq, false);
        c.undo();
        expect(!sequence_holds(c.patterns, 7), "one undo: SEQ 8 empty again");
        // The Tempo page's Push: BPM per pattern is gone; nothing changes.
        c.open(PageId::Tempo);
        const bool per_pattern = c.project.seq_tempo;
        const unsigned tempo = c.project.tempo;
        page_spec(PageId::Tempo).push(c);
        expect(c.project.seq_tempo == per_pattern && c.project.tempo == tempo, "Push on Tempo: no BPM per pattern");

        // The new project sheet (the mockup's screen 7): after New project's question, on the last answers.
        c.open(PageId::Project);
        ui.settings.new_tempo = 950; ui.settings.new_root = 4; ui.settings.new_scale = 3;
        const unsigned home_before = c.project.home_tempo;
        c.ask_new_project();
        expect(ui.ask == UiState::Ask::NewProject, "Project's NEW: the question first");
        button(SurfaceButton::TopRight, true); button(SurfaceButton::TopRight, false);
        expect(ui.ask == UiState::Ask::None && ui.page == PageId::NewProject && ui.new_sheet.tempo == 950 && ui.new_sheet.root == 4 &&
                   ui.new_sheet.scale == 3 && !ui.new_sheet.kit, "the question's NEW: the sheet, on the last answers");
        const auto sheet = page_bindings(c.project, ui, c.pattern(), false);
        expect(sheet[0].kind == Binding::Kind::NewTempo && sheet[0].value == 95 && sheet[1].kind == Binding::Kind::NewRoot &&
                   sheet[2].kind == Binding::Kind::NewScale, "the sheet: K1 TEMPO, K2 KEY, K3 SCALE");
        button(SurfaceButton::TopLeft, true); button(SurfaceButton::TopLeft, false);
        expect(ui.page == PageId::Project && c.project.home_tempo == home_before && ui.settings.new_tempo == 950, "B1 CANCEL: back, nothing made");
        c.ask_new_project();
        button(SurfaceButton::TopMiddle, true); button(SurfaceButton::TopMiddle, false);
        expect(ui.page == PageId::NewProject && ui.new_sheet.kit, "the question's KIT: the sheet, the kit asked for");
        c.apply(sheet[0], 87); c.apply(sheet[1], 9); c.apply(sheet[2], 1);
        page_spec(PageId::NewProject).wheel(c, 5); // the wheel: by a tenth
        expect(ui.new_sheet.tempo == 875 && ui.new_sheet.root == 9 && ui.new_sheet.scale == 1, "K1 to K3 and the wheel set the sheet");
        button(SurfaceButton::TopRight, true); button(SurfaceButton::TopRight, false);
        settle();
        expect(ui.page != PageId::NewProject && c.project.home_tempo == 875 && c.project.home_root == 9 && c.project.home_scale == 1 &&
                   c.project.tempo == 875 && c.project.scenes[0].tempo == 875 && ui.settings.new_tempo == 875 && ui.settings.new_root == 9,
               "B3 START: a new project at 87.5 BPM in A Minor, kept for the next sheet");

        std::printf("MELODEE_SEQUENCE_CHECK checks=%u failed=%u\n", checks, failures);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<Shell> shell;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    uint64_t frame = 0;
    unsigned checks = 0, failures = 0;

    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 24) std::printf("MELODEE_SEQUENCE_CHECK failed: %s\n", what.c_str());
    }
    void pump() { auto& c = shell->context(); c.now += 10; c.reload_tick(); c.sequence_tick(); }
    // A new project: the engine takes it (blocks while it parks), and the Loading sheet goes.
    void settle() {
        auto& c = shell->context();
        for (unsigned n = 0; n < 4000 && (c.ui.loading || c.reloading.pack); ++n) blocks(1);
    }
    // A block of the engine, then the MIDI thread's pass (a waiting pick, a takeover).
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            frame += 128;
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            auto& c = shell->context();
            c.now += 3;
            c.reload_tick();
            c.sequence_tick();
        }
    }
    void until(uint64_t f) { while (frame < f) blocks(1); }
    void until_tick(uint32_t t) { for (unsigned n = 0; n < 200000 && host.ticks() < t; ++n) blocks(1); }
    void knob(unsigned n, uint8_t value) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = value;
        shell->context().now += 20;
        shell->surface(e, shell->context().now);
    }
    void note(unsigned t, unsigned n, uint32_t tick, uint8_t key) {
        auto& c = shell->context();
        Event e;
        e.tick = tick; e.key = key; e.velocity = 100;
        c.patterns.at[t][n].add(e);
        c.sync_pattern(t, n);
    }
    bool has(unsigned t, unsigned n, uint32_t tick) const {
        for (const auto& e : shell->context().patterns.at[t][n].events) if (e.tick == tick) return true;
        return false;
    }
    bool all_tracks(unsigned n, uint32_t length) const {
        for (unsigned t = 0; t < track_count; ++t) if (shell->context().patterns.at[t][n].length != length) return false;
        return true;
    }
    bool same_column(unsigned a, unsigned b) const {
        for (unsigned t = 0; t < track_count; ++t) if (!(shell->context().patterns.at[t][a] == shell->context().patterns.at[t][b])) return false;
        return true;
    }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        shell->context().now += 50;
        shell->surface(e, shell->context().now);
    }
    // SHIFT + ERASE (COPY), SEQ held or not.
    void copy_press_held() {
        button(SurfaceButton::Shift, true); button(SurfaceButton::Erase, true);
        button(SurfaceButton::Erase, false); button(SurfaceButton::Shift, false);
    }
    void pad(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
        shell->context().now += 20;
        shell->surface(e, shell->context().now);
    }
};

} // namespace

int sequence_check() {
    auto check = std::make_unique<SequenceCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
