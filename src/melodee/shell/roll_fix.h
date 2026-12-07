// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/project.h"
#include "melodee/model/scales.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/ui_state.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

// Found OS 0.10.24, Fix's first build (mockups/fix-roll, settled by Worn PK 2026-12-06): finding and fixing one note on
// Roll.
// - Key lock on a melody track (melody_roll()): the key is the key and scale of the sequence Roll edits (the track's
//   pattern: Project::scene_root(), scene_scale()). Rows out of it are shaded RAISED, a note out of it is filled in its
//   track's opposite (ui::colour::opposite()) and hatched, and K3 PITCH steps the note in focus, or every marked note,
//   through the key (SHIFT + K3 SEMITONE by semitones). A sequence in a scale of all 12 notes keeps the black keys'
//   shade. Kits are as they were: their rows are pads.
// - Catch: while the sequence plays, a push of the encoder stops it and puts the cursor on the last note the track
//   started at or before the place playing when the encoder went down (the push's job waits for the release, since a
//   hold opens the MENU); none started yet in this pass, the pass before's last.
// - Each note the wheel walks onto is heard once it rests (Settings > SEQ > Note preview), not while playing.
// The key helpers here are pure (tests/melodee.cpp); the jobs take the Context (shell/roll_fix.cpp).
namespace melodee {

class Context;

// A melody track's Roll, where the key locks: not a kit (a Sampler track's pads, 16 Levels' lane among them, or Drums
// pads), whose rows are pads.
inline bool melody_roll(const Track& t) { return t.engine != EngineKind::Sampler && !drum_pads(t); }

// A key and scale as pitch classes: bit n of `mask` is n semitones over `root` (model/scales.h Scale::mask).
struct KeyLock {
    unsigned root = 0;
    uint16_t mask = 0xFFF;
    bool in(int key) const { return key >= 0 && ((mask >> unsigned((key - int(root % 12) + 120) % 12)) & 1u); }
};
constexpr KeyLock chromatic_lock {}; // every semitone: SHIFT + K3 SEMITONE

// The key of the sequence track `track` edits on Roll.
inline KeyLock key_lock(const Project& project, const Track& track) {
    const unsigned sequence = track.pattern % pattern_count;
    KeyLock k;
    k.root = project.scene_root(sequence) % 12;
    k.mask = uint16_t(scales()[project.scene_scale(sequence) % scales().size()].mask & 0xFFF);
    if (!k.mask) k.mask = 0xFFF;
    return k;
}
// The next pitch in the key from `key`, up (`way` > 0) or down; from a pitch out of the key, the nearest in it that way.
// -1 past 0 or 127.
inline int key_step(const KeyLock& k, int key, int way) {
    const int dir = way < 0 ? -1 : 1;
    for (int at = key + dir; at >= 0 && at <= 127; at += dir) if (k.in(at)) return at;
    return -1;
}
// `steps` steps in the key (negative: down); -1 when that leaves 0..127.
inline int key_steps(const KeyLock& k, int key, int steps) {
    for (int n = std::abs(steps); n > 0 && key >= 0; --n) key = key_step(k, key, steps);
    return key;
}
// K3 turned from the note's `from` to `asked` (0..127, a semitone a place): the pitch in the key at or past `asked` that
// way, else the last in the key short of it (it stops at 0 and 127), else `from`.
inline int key_toward(const KeyLock& k, int from, int asked) {
    if (asked == from) return from;
    const int way = asked > from ? 1 : -1;
    for (int at = asked; at >= 0 && at <= 127; at += way) if (k.in(at)) return at;
    for (int at = asked - way; at != from; at -= way) if (k.in(at)) return at;
    return from;
}
// How many steps in the key from `from` to `to` (`to` in the key; 0 when the same).
inline int key_distance(const KeyLock& k, int from, int to) {
    const int way = to > from ? 1 : -1;
    int n = 0, at = from;
    while (at != to && at >= 0) { at = key_step(k, at, way); ++n; }
    return at == to ? n : 0;
}

// How long after a catch Follow leaves the cursor alone: the stop lands in the engine's next block.
constexpr uint32_t roll_catch_hold_ms = 500;

// K3 PITCH's and SHIFT + K3 SEMITONE's windows (the coordinator's review of 0.10.24-test: K1-K3 are pots under Scaled
// takeover, and over 0..127 a semitone is two degrees of travel, so a pot's jitter flipped notes). PITCH is a card of 15
// places, a step in the key each, with the note's pitch when the window was centered (its anchor) at place 7; SEMITONE
// 25 places, a semitone each, the anchor at place 12. A place past 0..127 stays at the last pitch there was.
constexpr int pitch_places = 15, pitch_center = 7, semitone_places = 25, semitone_center = 12;
inline int pitch_at(const KeyLock& k, int anchor, int place) {
    int key = anchor;
    const int steps = place - pitch_center;
    for (int n = std::abs(steps); n > 0; --n) {
        const int next = key_step(k, key, steps);
        if (next < 0) break;
        key = next;
    }
    return key;
}
inline int semitone_at(int anchor, int place) { return std::clamp(anchor + place - semitone_center, 0, 127); }
inline int window_key(bool in_key, const KeyLock& k, int anchor, int place) { return in_key ? pitch_at(k, anchor, place) : semitone_at(anchor, place); }
// The place showing `key` in the window on `anchor`: of those that do, the nearest the center; none, the center.
inline int window_place(bool in_key, const KeyLock& k, int anchor, int key) {
    const int center = in_key ? pitch_center : semitone_center;
    for (int d = 0; d <= center; ++d)
        for (int p : {center - d, center + d})
            if (window_key(in_key, k, anchor, p) == key) return p;
    return center;
}
// The notes the window moves, as indexes in `p`: the marked ones (Shift + wheel's, let go) in order, else the chord in
// focus whole, low to high (Found OS 0.10.25, shell/roll_chord.h), else the note in focus; none, empty.
inline bool window_marks(const UiState& ui, unsigned pattern_index) { return roll_selected(ui, pattern_index) && ui.held_note < 0; }
inline std::vector<size_t> window_notes(const Pattern& p, const Track& track, const UiState& ui) {
    if (window_marks(ui, track.pattern)) return roll_marked_events(p, ui);
    if (auto chord = roll_chord(p, track, ui); !chord.empty()) return chord;
    const int at = roll_focus(p, ui, -1);
    return at < 0 ? std::vector<size_t> {} : std::vector<size_t> {size_t(at)};
}
// Each of `notes`' anchor: kept while UiState's window (PITCH's when `in_key`) is still on exactly these notes of this
// track's pattern as they are now; else every note's pitch now, a window centered afresh.
inline std::vector<int> window_anchors(const Pattern& p, const UiState& ui, unsigned pattern_index, const std::vector<size_t>& notes, bool in_key) {
    std::vector<int> out;
    bool kept = !notes.empty() && ui.roll_anchored == notes.size() && ui.roll_anchor_track == ui.track && ui.roll_anchor_pattern == pattern_index
                && ui.roll_anchor_pitch == in_key && ui.roll_anchor_marks == window_marks(ui, pattern_index);
    for (size_t n = 0; kept && n < notes.size(); ++n) {
        const auto& e = p.events[notes[n]];
        int anchor = -1;
        for (unsigned i = 0; i < ui.roll_anchored && anchor < 0; ++i)
            if (ui.roll_anchors[i].tick == e.tick && ui.roll_anchors[i].key == e.key) anchor = ui.roll_anchors[i].anchor;
        if (anchor < 0) kept = false;
        else out.push_back(anchor);
    }
    if (!kept) { out.clear(); for (auto n : notes) out.push_back(p.events[n].key); }
    return out;
}
// The cursor or the marks moved some other way than a turn: the next card centers afresh. Found OS 0.10.25: and a
// chord's first note taken alone, or ROLL again's STRUM and DIRECTION, are let go (shell/roll_chord.h).
inline void roll_unanchor(UiState& ui) {
    ui.roll_anchored = 0;
    ui.roll_inside = false;
    ui.roll_played_count = 0;
    ui.roll_strum = ui.roll_direction = -1;
}
// K3 PITCH's card (`in_key`) or Shift + K3 SEMITONE's on a melody track's Roll: its anchor in `id`, the place of the
// note in focus (or the first marked, or a chord's lowest) in the window; none without a note.
inline Binding window_card(const Project& project, const Track& track, const Pattern& p, const UiState& ui, bool in_key) {
    const auto notes = window_notes(p, track, ui);
    if (notes.empty()) return {};
    const int anchor = window_anchors(p, ui, track.pattern, notes, in_key).front();
    const int place = window_place(in_key, key_lock(project, track), anchor, p.events[notes.front()].key);
    return {in_key ? Binding::Kind::EventPitch : Binding::Kind::EventSemitone, anchor, 0, (in_key ? pitch_places : semitone_places) - 1, place};
}

// K3 PITCH (`in_key`) and Shift + K3 SEMITONE on a melody track's Roll, turned to window place `place`: the marked notes,
// each from its own anchor by as many steps (or semitones) as the first, all the way or not at all (with a notice when
// one would leave 0..127), else the note in focus, the cursor going with it. A note not moving that holds a new place
// keeps the notes where they are. Heard once with Note preview on.
void roll_pitch_turn(Context& c, int place, bool in_key);
// The encoder going down: on Roll while the sequence plays, the place the selected track plays now (UiState::roll_catch),
// else none.
void roll_catch_press(Context& c);
// Roll's Push after a press that took a place: the transport stops and the cursor goes onto the last note started at or
// before it, "Caught B3 at 2.3.1" ("No notes to catch" with none). False when the press took no place.
bool roll_catch(Context& c);
// The wheel walked the cursor onto a note: heard once it rests (Note preview), not while playing. Found OS 0.10.25:
// onto a chord, the whole chord at once.
void roll_hear_landing(Context& c);
// Found OS 0.10.26: an undo or redo on Roll, the selected track's pattern just put back from `left` (the edit's other
// side). Undo put the notes back but left the cursor where its note had gone (K3's new pitch), so nothing was in focus
// and the next control had nothing to act on (Worn PK's test step 3 on 0.10.25-test, 2026-12-07). When the cursor's
// note is gone, the cursor goes to the nearest note that came back, in time and then in pitch; still on a note, it stays.
void roll_follow_undo(Context& c, const Pattern& left);

// Found OS 0.10.25, the chord in focus whole on a melody track's Roll (shell/roll_chord.h), each a pot's gesture or a
// press, one undo:
// - K1 LENGTH to `steps` of Q for its first note, every note's length changed by as much;
// - K2 VELOCITY: every velocity moved by as much, its lowest to `low`, stopping at 1 and 127 (as marked notes' K2);
// - Shift + K1 NUDGE: the whole chord moved so its first note sits `offset` ticks off its grid line;
// - ERASE + the encoder: its first note `way` clicks toward the grid, a quarter of the way each, every note moved by
//   as much, so the strum's spread stays (false with no chord in focus);
// - ROLL again's STRUM (`which` 0) or DIRECTION (1) to card `value` (0 As played): re-timed from where it starts by
//   Render's own strum, its velocities kept (shell/roll_chord.h roll_strum_times()).
// A chord from a keyboard (no number) moved in time is given a number first, so it stays one chord.
void roll_chord_length(Context& c, int steps);
void roll_chord_velocity(Context& c, int low);
void roll_chord_nudge(Context& c, int offset);
bool roll_chord_pull(Context& c, int way);
void roll_chord_strum(Context& c, unsigned which, int value);
// Shift + K1 NUDGE on the note in focus alone: as Step Edit's set_event_nudge(), and a chord's first note taken alone
// stays taken alone where it lands.
void roll_note_nudge(Context& c, int offset);

} // namespace melodee
