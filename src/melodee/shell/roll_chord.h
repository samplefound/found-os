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

// Found OS 0.10.25, Fix's second build (mockups/fix-roll c1 to c4, settled by Worn PK 2026-12-06): a chord is one
// element on a melody track's Roll.
// - Which notes are one chord: the notes one Render press recorded share a number (Event::chord, kept as CHRD), all
//   starting within a beat (chord_reach) of the first of them; and two or more notes with no number starting in the
//   same step of the pattern's Q (a MIDI keyboard's, Scaler's, two pads at once), worked out here, never saved. Kits
//   have none: their rows are pads.
// - A chord's first note is its earliest (on one tick, the lowest). With the cursor on it the whole chord is in focus:
//   one outline round its notes, "CHORD 4" in the header, the controls acting on all of it. On any other of its
//   notes, or on the first after Minus / Plus stepped inside onto it (UiState::roll_inside), that note alone is in
//   focus, "N OF M" counting it among the chord's notes low to high.
// - The wheel walks elements, landing once on a chord (roll_walk); Minus / Plus step inside a chord low to high, and
//   past either end do what they did (roll_inside_step, then roll_pitch()).
// Pure, on the pattern and the UI state (tests/melodee.cpp); the jobs that change notes take the Context
// (shell/roll_fix.cpp).
namespace melodee {

constexpr uint32_t chord_reach = ticks_per_quarter; // a chord's notes all start within a beat of its first
constexpr int32_t chord_card = 1;                   // Binding::id of K1 LENGTH, K2 VELOCITY, Shift + K1 NUDGE on a chord

// The chord note `n` of `p` is one of on a melody track (`melody`): its notes' indexes, low to high (on one key, the
// earlier first); empty when it stands alone (or is past the pattern's end).
std::vector<size_t> chord_notes(const Pattern& p, size_t n, bool melody = true);
// A chord's first note: its earliest, the lowest on that tick.
size_t chord_first(const Pattern& p, const std::vector<size_t>& notes);
// Copies of `notes` all on the first one's tick: Note preview plays the notes that start first, so the whole chord is
// heard once.
std::vector<Event> chord_heard(const Pattern& p, const std::vector<size_t>& notes);

// What Roll's cursor is on, on a melody track: the chord the note in focus is one of (`notes` low to high, `first`),
// in focus whole (`whole`) or that note alone (`place`, its index in `notes`). False when the note in focus stands
// alone, there is none, or the track is a kit.
struct RollChord {
    std::vector<size_t> notes;
    size_t first = 0;
    unsigned place = 0;
    bool whole = false;
};
bool roll_chord_at(const Pattern& p, const Track& track, const UiState& ui, RollChord& out);
// The chord in focus whole, its notes low to high; empty when none is.
std::vector<size_t> roll_chord(const Pattern& p, const Track& track, const UiState& ui);

// Minus / Plus onto note `e` of the selected track's pattern `pattern` inside its chord; whether that holds now.
void roll_inside_set(UiState& ui, unsigned pattern, const Event& e);
bool roll_inside_on(const UiState& ui, unsigned pattern, const Event& e);

// The wheel on a melody track's Roll, `way` detents: each to the next element (a note alone, or a chord once, on its
// first note) starting in the cursor's step, by their lowest notes, up going on and down going back; past the last,
// to the next step of Q, onto its lowest element going on and its highest going back. A step where only a chord's
// later notes start is passed over; an empty one keeps the pitch. From inside a chord it goes on from the chord;
// landing on a chord lands on it whole. Stops at the pattern's ends. Found OS 0.10.27: new steps in view, the rows fit
// their notes; landing on a chord, the rows center on it (shell/roll_rows.h).
void roll_walk(const Pattern& p, UiState& ui, int way);
// Minus / Plus on a melody track's Roll with `chord` (roll_chord_at(), as it was before the press): whole, inside onto
// its lowest note (Plus) or its highest (Minus); inside, the next note up or down. False past either end and with no
// chord: roll_pitch() goes on as ever.
bool roll_inside_step(const Pattern& p, UiState& ui, unsigned pattern, const RollChord& chord, int way);

// Roll's cards on the chord in focus whole (c1): K1 LENGTH (the first note's, in steps; every note changed by as
// much), K2 VELOCITY (lowest to highest, together), K3 PITCH (shell/roll_fix.h window_card(), the lowest note). On
// ROLL again's row (c4): K1 empty, K2 STRUM and K3 DIRECTION, each "As played" (0) until turned. And the Shift row:
// Shift + K1 NUDGE (the whole chord, off the first note's grid line), Shift + K3 SEMITONE; none on ROLL again's.
std::array<Binding, 3> roll_chord_cards(const Project& project, const Track& track, const Pattern& p, const UiState& ui,
                                        const std::vector<size_t>& chord);
std::array<Binding, 3> roll_chord_shift_cards(const Project& project, const Track& track, const Pattern& p, const UiState& ui,
                                              const std::vector<size_t>& chord);
// ROLL again's cards: STRUM (id 0) and DIRECTION (id 1), 0 As played, 1.. Render's Off .. Roll and Up .. Random.
constexpr unsigned chord_strum_id = 0, chord_direction_id = 1;
// What ROLL again has turned on chord `number` of the selected track's pattern `pattern` (UiState::roll_played),
// -1 As played.
int roll_strum_of(const UiState& ui, unsigned pattern, uint16_t number, bool direction);

// ROLL again on a chord, re-timed from where it starts (Worn PK, 2026-12-06: "re-timing it from where it starts with
// its velocities kept"): the chord as played (`played`, low to high: key, tick, length), STRUM `strum` and DIRECTION
// `direction` (-1 As played), into each note's new tick and length, in `played`'s order.
// - Its earliest tick stays. STRUM's onsets are Render's (render_chords.h strum_timing(), the sweep's "harder is
//   shorter" at `velocity`, the chord's highest), from seconds to ticks at `ticks_a_second` (the sequence's tempo and
//   the track's speed); As played, the onsets it was played with.
// - DIRECTION hands the onsets out in Render's order over the notes low to high; As played, in the order they were
//   played (earlier first, on one tick the lower). STRUM Off puts every note on the first tick.
// - Each note's end stays where it was played; a note that would start at or after it keeps its length.
// - The random draws (Direction's Random, the sweep and its gaps) start from `seed` each time, so a card value always
//   gives the same timing. At most UiState::roll_played_max notes.
struct StrumNote { uint32_t tick = 0; uint16_t length = 0; };
std::vector<StrumNote> roll_strum_times(const std::vector<UiState::RollPlayed>& played, int strum, int direction, int velocity,
                                        double ticks_a_second, uint32_t seed);
// The seed for chord `number` on track `track`'s pattern `pattern`: never 0.
uint32_t roll_strum_seed(unsigned track, unsigned pattern, uint16_t number);

} // namespace melodee
