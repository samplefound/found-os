// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/pattern.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/ui_state.h"
#include <vector>

// Found OS 0.10.27, Fix: Roll's rows on a melody track (settled by Worn PK 2026-12-07, MPC-WORK-TO-DATE.md). Always 12
// rows, every semitone: the fold to the pitches with notes (mockups/fix-roll t3) was built and taken out the same day
// (Worn PK: "It is not easy to read the condensed chords. I'd rather go back so I can see the whole chromatic scale.
// I'll accept the limitation of the small screen"). Kits are as they were: their rows are pads.
// - The rows fit the chord in focus: when the encoder or a catch lands on a chord, the rows move so the whole chord is
//   on screen, centered (roll_fit_chord). A chord taller than 12 rows: the rows go toward its middle only as far as
//   keeps the cursor's note (its first) on them, the rest dots on the edge (Claude's call, open to review).
// - In playback, as each chord of the selected track starts, the rows center on it only when part of it would be off
//   screen; while chords fit, the grid holds still (roll_follow_play). A chord taller than 12 rows moves the rows onto
//   the 12 that hold the most of its notes, centered on them (on a tie, the higher: the voicing over its bass). Worn PK,
//   2026-12-10, testing 0.10.28 (step 4): "the display didn't move to show the chord when playing like it did when I
//   was scrolling with encoder" (this REVERSES 0.10.27's call to hold the grid still); then testing 0.10.29 (step 1),
//   on 0.10.29's first note on the rows: "the view should have gone to the largest concentration of notes". The encoder
//   landing on a tall chord keeps its first note on the rows, since the cursor is on it.
// Claude's call, open to Worn PK's review: the rows fit the notes in view when the steps in view change (Follow, the
// wheel), and between those Minus / Plus scroll them freely; a chord re-centers in playback only when it starts in the
// steps in view. Pure, on the pattern and the UI state, checked through the panel (src/melodee/fix_check.cpp 14);
// roll_follow_play takes the Context.
namespace melodee {

class Context;

// The rows Roll shows, top to bottom: 12 from UiState::roll_top down. Found OS 0.10.29: on a kit (`pads`,
// roll_pads()), its eight pads from UiState::roll_pad_top down (Worn PK, 2026-12-10, mockups/fix-roll k2 and k3).
struct RollRows {
    std::vector<int> keys;
    // The row of `key`, -1 when it has none.
    int row_of(int key) const;
};
RollRows roll_rows_of(const UiState& ui, bool pads = false);
// The lowest and highest key of the notes in view; false with none.
bool roll_view_span(const Pattern& p, const UiState& ui, int& low, int& high);

// The 12 rows centered on keys `low` to `high`; the cursor's key kept on them (moved onto the nearest row when it
// can't be), on the top or bottom row if it must (UiState::roll_fitted). `toward_cursor`: the rows go as far toward the
// cursor's key as keeps `low` to `high` on them, before it is moved.
void roll_center(UiState& ui, int low, int high, bool toward_cursor);
// The steps in view changed on a melody track: when part of the notes in view is off the rows and they fit 12 rows, the
// rows centered on them (toward the cursor's key); taller than 12 rows, the rows stay where the cursor has them.
void roll_fit_view(const Pattern& p, UiState& ui);
// The encoder or a catch landed on a melody track's note: if it is a chord's first note, the chord in focus whole, the
// rows centered on it (a chord taller than 12 rows: toward its middle as far as keeps the cursor's note on the rows).
void roll_fit_chord(const Pattern& p, UiState& ui);
// A chord from `low` to `high`, taller than the 12 rows, its first note `first`: the rows toward its middle as far as
// keeps `first` on them (the encoder landing on it, or it starting in playback), the cursor's row kept on them.
void roll_fit_tall(UiState& ui, int low, int high, int first);
// Playback: the rows onto the 12 that hold the most of `keys` (a tall chord's), centered on them, the cursor's row
// moved onto them; on a tie, the higher 12.
void roll_fit_most(UiState& ui, std::vector<int> keys);
// Each frame: while the sequence plays on a melody track's Roll, a chord of the selected track that started since the
// last look, in the steps in view, part of it off the rows: the rows centered on it (shell/roll_fix.cpp).
void roll_follow_play(Context& c);
// Found OS 0.10.38, chord tones (shell/chord_tones.h): a chord that started on a Render track the sequence plays, since
// the last look, is the chord heard (the newest of them across the tracks; a muted note or track plays none).
void chord_tones_follow(Context& c);

} // namespace melodee
