// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/pattern.h"
#include "melodee/model/project.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/ui_state.h"
#include <array>
#include <cstdint>
#include <vector>

// Found OS 0.10.28, Fix's third build (mockups/fix-roll m5, m7, m8, d3, d4; settled by Worn PK 2026-12-06 and 12-07):
// TAKE and REDO BAR, held on Roll's SHIFT row: SHIFT + B1 TAKE, SHIFT + B3 REDO BAR (B2 empty while NOTE is skipped).
// Letting go of SHIFT after either never clears the marks.
// - TAKE moves the selected track's notes for real, so what is seen is what plays and a later nudge starts from there
//   (Time Correct stays as it is, so no saved project changes). It covers the whole sequence, or only the marked notes
//   when notes are marked. K1 TIGHTEN moves each note partway to its nearest step of the track's Q, K2 EVEN each
//   velocity partway to their average, K3 LENGTH each length (100 % as played). A kit lane's notes stay inside the
//   lane; a chord (shell/roll_chord.h) moves on its first note, so its strum is kept. The notes as played show as
//   outlines; the header says NOT KEPT YET and the hint PUSH TAKE (Worn PK's words). The pattern keeps the notes as
//   played until then: the audio thread plays TAKE's result (Context::sync_pattern), so it is heard as the knobs turn.
//   TAKE again keeps it, one undo; leaving any other way puts the notes back, "Take not kept" (Claude's pick).
// - REDO BAR arms on the cursor's bar; K1 BARS 1, 2 or 4 bars (as many as fit before the sequence's end). PLAY starts a
//   bar before them (a redo from bar 1 counts in on the sequence's last bar, Claude's call), then loops them: every
//   track of the sequence, through the engine's editor loop with an anchor (EngineHost::loop_place()). A pass replaces
//   the bars only once a note is played in it, so a silent pass erases nothing; on a melody track all their notes, on a
//   kit only the pads played in that pass. The newest pass with notes wins. It records as Seq Record does (Rec Quantize
//   as in any take, a Render chord as played), and the whole redo is one undo: STOP keeps it and leaves it armed again;
//   REDO BAR again, or leaving, ends it, kept, the sequence playing on.
// The pictures, the rows and the cards are pure (here, roll_take.cpp; tests/melodee.cpp links it); the jobs take the
// Context (roll_take_jobs.cpp), checked through the panel by src/melodee/fix_check.cpp 15 and 16.
namespace melodee {

class Context;

enum class RollFix : uint8_t { None, Take, Redo };

// TAKE or REDO BAR open on track `t`'s pattern, the selected track's (UiState::roll_fix).
inline bool fix_on(const UiState& ui, RollFix which, unsigned track, unsigned pattern) {
    return ui.roll_fix == uint8_t(which) && ui.roll_fix_track == track && ui.roll_fix_pattern == pattern % pattern_count;
}
inline bool take_open(const UiState& ui, const Track& t) { return fix_on(ui, RollFix::Take, ui.track, t.pattern); }
inline bool redo_open(const UiState& ui, const Track& t) { return fix_on(ui, RollFix::Redo, ui.track, t.pattern); }
// TAKE or REDO BAR is Roll's screen: the cursor's jobs (the wheel, Minus / Plus, Push, a pad's note, the printed note
// buttons) wait.
inline bool fix_screen(const UiState& ui) { return ui.roll_fix && ui.page == PageId::Roll; }

// TAKE's K3 LENGTH: steps of 5 percent, 0 to 200; 20 is 100, as played.
constexpr int take_length_most = 40, take_length_played = 20;
// The notes TAKE covers, as indexes in `p`: the marked ones (of this pattern, Shift let go), else every note before
// the pattern's end; in order.
std::vector<size_t> take_notes(const Pattern& p, const UiState& ui, unsigned pattern_index);
// The pattern as TAKE puts it, its three cards as `ui` holds them. Each note TIGHTEN percent of the way to its nearest
// step of Q (a chord's notes all by as much as its first note's), inside its loop (a kit lane's own length, else the
// pattern's); each velocity EVEN percent of the way to the covered notes' average; each length LENGTH percent of what
// it was, a tick at least. A keyboard's chord (no number) moved in time is given one, so it stays one chord.
Pattern take_result(const Pattern& p, const Track& track, const UiState& ui);
// The notes at `at` (take_notes()) as TAKE moves them, in that order.
std::vector<Event> take_moves(const Pattern& p, const Track& track, const UiState& ui, const std::vector<size_t>& at);
std::array<Binding, 3> take_cards(const UiState& ui);

// REDO BAR's bars in `p`: the first (0-based, UiState::redo_bar) and how many, their ticks as written, and the bar
// counted in before them (the one before, or the last when they start on bar 1) with its length.
struct RedoSpan {
    unsigned first = 0, bars = 1;
    uint32_t from = 0, ticks = 0, count_in = 0, count_ticks = 0;
};
unsigned redo_choices(const Project& project, const Pattern& p, unsigned first); // of 1, 2, 4 bars, how many fit: 1..3
RedoSpan redo_span(const Project& project, const Pattern& p, const UiState& ui);
std::array<Binding, 3> redo_cards(const Project& project, const Pattern& p, const UiState& ui);
// REDO BAR's header chip: "REDO BAR 2", "REDO BARS 2-3".
std::string redo_name(const RedoSpan& span);

// The rows TAKE's and REDO BAR's pictures show, top to bottom: every key (a kit's: every pad) from the lowest of `keys`
// to the highest, at least 4 and at most 12 (Roll's); more than 12, the 12 round their middle, as Roll centers a
// chord. None: Roll's own 12. Never folded (Worn PK, 2026-12-07, Roll's fold taken out).
std::vector<int> fix_rows(std::vector<int> keys, const UiState& ui, bool kit);

// The jobs (roll_take_jobs.cpp). SHIFT + B1 on Roll, or B1 on TAKE or REDO BAR: TAKE opens (REDO BAR ended first), or
// TAKE again keeps it. SHIFT + B3, or B3: REDO BAR arms on the cursor's bar (TAKE left, not kept), or REDO BAR again
// ends it.
void take_press(Context& c);
void redo_press(Context& c);
void take_turn(Context& c, Binding::Kind kind, int value); // K1-K3 on TAKE
void redo_bars_turn(Context& c, int value);                 // K1 on REDO BAR, armed
// PLAY with REDO BAR armed on Roll: its count-in and loop, recording; false when it is not REDO BAR's to start.
bool redo_play(Context& c);
// A redo running ends (STOP, REDO BAR again, leaving, its recording ended): the loops off on every track, the take
// kept as one undo, REDO BAR armed again if it is still open.
void redo_finish(Context& c);
// Seq Record's note while a redo runs on the selected track's pattern (Context::record): placed from the engine tick
// it was heard on (`ticks`, as ticks() reads just after it), Rec Quantize (`quantize`) snapping it in the bars (the
// bars' end is the next pass's first tick); keep false for one the count-in heard, past the bars. `ahead`: the step
// it snapped to is still to come, so the audio thread skips it once.
struct RedoHit { bool keep = false, ahead = false; uint32_t at = 0; int32_t pass = -1; };
bool redo_records(const Context& c);
RedoHit redo_hit(Context& c, uint32_t ticks, bool quantize);
// A note of pass `pass` about to go in at `e`: the first of a newer pass takes the bars' notes out (a melody all of
// them, a kit its key's), and on a kit the first of its key in the pass its key's. False for a pass older than the
// newest with notes: it is not kept.
bool redo_replace(Context& c, const Event& e, int32_t pass);
// Each frame: a redo whose transport or recording stopped finishes; TAKE or REDO BAR left (another page, track or
// sequence) ends: TAKE not kept, REDO BAR finished.
void roll_fix_tick(Context& c);

} // namespace melodee
