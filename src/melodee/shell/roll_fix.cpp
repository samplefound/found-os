// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.24, Fix on Roll (shell/roll_fix.h): K3 PITCH and SHIFT + K3 SEMITONE, the catch, a note heard on
// landing. Each pot turn is one undo (Context::apply's gesture, shell/undo_scope.cpp).
#include "melodee/shell/roll_fix.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/note_edits.h"
#include "melodee/model/scene_links.h"
#include "melodee/shell/chord_tones.h"
#include "melodee/shell/context.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/roll_rows.h"
#include "melodee/shell/step_edit.h"
#include "melodee/shell/undo_scope.h"
#include <algorithm>
#include <string>
#include <vector>

namespace melodee {
namespace {
// A note of the pattern on that tick, key and pitch already.
bool taken(const Pattern& pattern, const Event& e) {
    for (size_t n = pattern.lower(e.tick); n < pattern.events.size() && pattern.events[n].tick == e.tick; ++n)
        if (pattern.events[n].key == e.key && pattern.events[n].pitch == e.pitch) return true;
    return false;
}
} // namespace

void roll_pitch_turn(Context& c, int place, bool in_key) {
    auto& ui = c.ui;
    const auto& track = c.track();
    if (ui.page != PageId::Roll || !melody_roll(track)) return;
    auto& pattern = c.pattern();
    const unsigned edited = track.pattern;
    const KeyLock lock = key_lock(c.project, track);
    const bool marks = window_marks(ui, edited);
    const auto notes = window_notes(pattern, track, ui);
    if (notes.empty()) return;
    // Found OS 0.10.25: a chord in focus whole moves as marked notes do, each from its own pitch, all or none
    const bool group = marks || notes.size() > 1;
    const int at = roll_focus(pattern, ui, -1);
    const bool inside = !group && at >= 0 && roll_inside_on(ui, edited, pattern.events[size_t(at)]); // a chord's first note taken alone
    const auto anchors = window_anchors(pattern, ui, edited, notes, in_key);
    const int center = in_key ? pitch_center : semitone_center;
    place = std::clamp(place, 0, (in_key ? pitch_places : semitone_places) - 1);
    // Where each goes: the note in focus stops at the last pitch in 0..127; marked notes go the whole way or none does.
    std::vector<Event> moved;
    bool changed = false;
    for (size_t i = 0; i < notes.size(); ++i) {
        Event e = pattern.events[notes[i]];
        int key = window_key(in_key, lock, anchors[i], place);
        if (group) {
            key = in_key ? key_steps(lock, anchors[i], place - center) : anchors[i] + place - center;
            if (key < 0 || key > 127) { c.notice("No room to move the notes"); return; }
        }
        changed |= key != e.key;
        e.key = uint8_t(key);
        moved.push_back(e);
    }
    if (!changed) return;
    // Out of the pattern, then back at their new pitches, unless a note staying put (or another of them) holds a place.
    const int focus = roll_focus(pattern, ui, -1);
    const Event focused = focus >= 0 ? pattern.events[size_t(focus)] : Event {};
    // `was` in the order of `notes`, as `moved` is; they leave the pattern by place (take_events sorts them), since a
    // chord's notes are listed low to high, not in the pattern's order. Found OS 0.10.26: 0.10.25-test erased them in
    // the list's reverse, which took the wrong notes, then a place past the end, on a chord whose lowest note isn't its
    // earliest (Worn PK's crash, 2026-12-07; fix_check.cpp 11b).
    std::vector<Event> was;
    for (auto n : notes) was.push_back(pattern.events[n]);
    take_events(pattern, notes);
    bool room = true;
    for (size_t i = 0; i < moved.size() && room; ++i) {
        room = !taken(pattern, moved[i]);
        for (size_t j = 0; j < i && room; ++j) room = moved[j].tick != moved[i].tick || moved[j].key != moved[i].key || moved[j].pitch != moved[i].pitch;
    }
    if (!room) { // as they were; the window stays, so the next place may well be free
        for (const auto& e : was) pattern.add(e);
        if (group) c.notice("No room to move the notes");
        return;
    }
    for (const auto& e : moved) pattern.add(e);
    c.sync_pattern(ui.track, edited);
    // The window stays where it is: these notes as they are now, each with its anchor.
    ui.roll_anchored = uint8_t(moved.size());
    ui.roll_anchor_track = ui.track;
    ui.roll_anchor_pattern = uint16_t(edited);
    ui.roll_anchor_pitch = in_key;
    ui.roll_anchor_marks = marks;
    for (size_t i = 0; i < moved.size(); ++i) ui.roll_anchors[i] = {moved[i].tick, moved[i].key, uint8_t(anchors[i])};
    if (marks) roll_remark(ui, moved);
    for (size_t i = 0; i < was.size() && focus >= 0; ++i) // the cursor with the note it was on, so it stays in focus
        if (was[i].tick == focused.tick && was[i].key == focused.key) ui.roll_key = moved[i].key;
    if (inside) roll_inside_set(ui, edited, moved.front()); // still taken alone at its new pitch
    roll_follow(pattern, ui);
    roll_select(pattern, ui, -1);
    if (marks) { roll_hear_marks(c, true); return; } // at their new pitch, once the knob rests
    std::vector<Event> heard = moved; // a chord: all of it at once
    for (auto& e : heard) e.tick = moved.front().tick;
    c.preview_notes(heard, true);
}

void roll_catch_press(Context& c) {
    auto& ui = c.ui;
    ui.roll_catch = -1;
    if (ui.page != PageId::Roll || !c.host.playing()) return;
    const int at = c.host.position_of(ui.track);
    if (at >= 0) ui.roll_catch = at;
}

bool roll_catch(Context& c) {
    auto& ui = c.ui;
    const int32_t place = ui.roll_catch;
    ui.roll_catch = -1;
    if (place < 0) return false;
    c.stop(false);
    ui.roll_caught_at = std::max<uint32_t>(c.now, 1); // Follow leaves the cursor here while the stop lands
    const auto& track = c.track();
    const auto& pattern = c.pattern();
    const int lane = roll_lane(track); // 16 Levels: that pad's notes alone, as Roll shows them
    const uint32_t at = pattern.length ? uint32_t(place) % pattern.length : 0;
    int last = -1, started = -1;       // the pattern's last note; the last at or before the place (events by tick)
    for (size_t n = 0; n < pattern.events.size(); ++n) {
        const auto& e = pattern.events[n];
        if (e.tick >= pattern.length) break;
        if ((e.flags & step_mute) || roll_row(e, lane) < 0) continue; // a muted note plays nothing to catch
        last = int(n);
        if (e.tick <= at) started = int(n);
    }
    roll_unanchor(ui); // the window centers afresh on the caught note
    const int pick = started >= 0 ? started : last; // none yet in this pass: the pass before's last
    if (pick < 0) { c.notice("No notes to catch"); return true; }
    // Found OS 0.10.25: a chord's note caught, the whole chord in focus, on its first note
    const auto chord = chord_notes(pattern, size_t(pick), melody_roll(track) && lane < 0);
    const auto& e = pattern.events[chord.empty() ? size_t(pick) : chord_first(pattern, chord)];
    const unsigned q = std::max(pattern.q(), 1u), step = e.tick / q, view = roll_first(pattern, ui);
    ui.sheet_open = false;
    ui.step_cursor = int16_t(std::min(step, 0x7fffu));
    ui.steps_bar = uint8_t(std::min(step / bar_steps, 255u));
    ui.roll_key = uint8_t(roll_row(e, lane));
    roll_follow(pattern, ui);
    if (melody_roll(track)) { // Found OS 0.10.27 (shell/roll_rows.h): new steps in view, the rows fit their notes; a chord, centered
        if (roll_first(pattern, ui) != view) roll_fit_view(pattern, ui);
        roll_fit_chord(pattern, ui);
    }
    roll_select(pattern, ui, lane);
    const std::string name = !chord.empty() ? std::string("chord") : lane >= 0 ? note_name(roll_row(e, lane) + levels_root_shift(c.project, track)) : key_label(track, e.key);
    c.notice("Caught " + name + " at " + roll_position(e.tick, c.project.bar_ticks(), c.project.beat_ticks(), q));
    return true;
}

void roll_hear_landing(Context& c) {
    if (c.host.playing()) return;
    const auto& pattern = c.pattern();
    if (const auto chord = roll_chord(pattern, c.track(), c.ui); !chord.empty()) { c.preview_notes(chord_heard(pattern, chord), true); return; }
    const int at = roll_focus(pattern, c.ui, roll_lane(c.track()));
    if (at < 0) return;
    c.preview_notes({pattern.events[size_t(at)]}, true);
}

void roll_follow_undo(Context& c, const Pattern& left) {
    auto& ui = c.ui;
    if (ui.page != PageId::Roll) return;
    const int lane = roll_lane(c.track());
    const auto& now = c.pattern();
    if (now.events.empty() || roll_focus(now, ui, lane) >= 0) return; // still on a note: it stays
    const int was = roll_focus(left, ui, lane);                         // the note it was on a moment ago
    if (was < 0) return;
    const Event& from = left.events[size_t(was)];
    auto in_left = [&](const Event& e) {
        for (size_t n = left.lower(e.tick); n < left.events.size() && left.events[n].tick == e.tick; ++n)
            if (left.events[n] == e) return true;
        return false;
    };
    int best = -1;
    int64_t nearest = INT64_MAX;
    for (size_t n = 0; n < now.events.size(); ++n) { // the notes that came back: in time first, then in pitch
        const Event& e = now.events[n];
        if (e.tick >= now.length || roll_row(e, lane) < 0 || in_left(e)) continue;
        const int64_t d = std::abs(int64_t(e.tick) - int64_t(from.tick)) * 256 + std::abs(roll_row(e, lane) - roll_row(from, lane));
        if (d < nearest) { nearest = d; best = int(n); }
    }
    if (best < 0) return;
    const Event& to = now.events[size_t(best)];
    const unsigned step = to.tick / std::max(now.q(), 1u);
    ui.step_cursor = int16_t(std::min<unsigned>(step, 0x7fff));
    ui.steps_bar = uint8_t(std::min<unsigned>(step / bar_steps, 255));
    ui.roll_key = uint8_t(roll_row(to, lane));
    roll_follow(now, ui);
    roll_select(now, ui, lane);
}

// Found OS 0.10.27 (shell/roll_rows.h): while it plays, the rows onto a chord as it starts, when part of it is off them.
void chord_tones_follow(Context& c) {
    const bool playing = c.host.playing();
    int best_track = -1;
    size_t best_note = 0;
    uint32_t newest = UINT32_MAX;
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& track = c.project.tracks[t];
        const int at = playing && render_pads(track) ? c.host.position_of(t) : -1;
        const unsigned pattern = c.host.pattern_of(t) % pattern_count;
        const int was = c.tones_at[t] && c.tones_pattern[t] == pattern ? c.tones_at[t] - 1 : -1;
        c.tones_at[t] = at >= 0 ? at + 1 : 0;
        c.tones_pattern[t] = uint16_t(pattern);
        if (at < 0 || at == was || scene_muted(track, pattern)) continue;
        const auto& p = c.patterns.at[t][pattern];
        if (!p.length) continue;
        // Since the last look, or (just started) only what starts where it starts.
        const int from = was >= 0 ? was : at - 1;
        auto started = [&](uint32_t tick) {
            const int k = int(tick);
            return from < at ? k > from && k <= at : k > from || k <= at; // past the end: the wrap
        };
        for (size_t n = 0; n < p.events.size(); ++n) {
            const auto& e = p.events[n];
            if (e.tick >= p.length) break;
            if (!started(e.tick) || (e.flags & step_mute)) continue;
            const auto chord = chord_notes(p, n);
            if (chord.empty() || chord_first(p, chord) != n) continue;
            const uint32_t ago = (uint32_t(at) + p.length - e.tick) % p.length;
            if (ago < newest) { newest = ago; best_track = int(t); best_note = n; }
        }
    }
    if (best_track < 0) return;
    const auto& p = c.patterns.at[size_t(best_track)][c.host.pattern_of(unsigned(best_track)) % pattern_count];
    uint8_t keys[32];
    unsigned count = 0;
    for (auto n : chord_notes(p, best_note)) if (count < 32 && !(p.events[n].flags & step_mute)) keys[count++] = uint8_t(p.events[n].key);
    chord_tones_heard(c.ui.chord_tones, unsigned(best_track), keys, count, nullptr);
}

void roll_follow_play(Context& c) {
    auto& ui = c.ui;
    const auto& track = c.track();
    const int at = ui.page == PageId::Roll && c.host.playing() && melody_roll(track) ? c.host.position_of(ui.track) : -1;
    const int32_t was = ui.roll_play_track == ui.track ? ui.roll_play_at : -1;
    ui.roll_play_at = at;
    ui.roll_play_track = uint8_t(ui.track);
    if (at < 0 || was < 0 || at == was) return;
    if (ui.held_note >= 0 || ui.sheet_open) return; // in the middle of an edit: the view stays, as Follow's does
    const auto& p = c.pattern();
    if (!p.length) return;
    const uint32_t from = uint32_t(was), to = uint32_t(at);
    auto started = [&](uint32_t t) { return from < to ? t > from && t <= to : t > from || t <= to; }; // past the end: the wrap
    int pick = -1; // the chord that started last since the last look: its first note
    uint32_t newest = UINT32_MAX;
    for (size_t n = 0; n < p.events.size(); ++n) {
        const auto& e = p.events[n];
        if (e.tick >= p.length) break;
        if (!started(e.tick) || (e.flags & step_mute)) continue; // a muted chord plays nothing
        const auto chord = chord_notes(p, n);
        if (chord.empty() || chord_first(p, chord) != n) continue;
        const uint32_t ago = (to + p.length - e.tick) % p.length;
        if (ago < newest) { newest = ago; pick = int(n); }
    }
    if (pick < 0) return;
    roll_follow(p, ui); // the view as the page draws it
    const unsigned q = std::max(p.q(), 1u), first = roll_first(p, ui), step = p.events[size_t(pick)].tick / q;
    if (step < first || step >= first + roll_columns) return; // it started off the steps in view
    const auto chord = chord_notes(p, size_t(pick));
    const int low = p.events[chord.front()].key, high = p.events[chord.back()].key, top = ui.roll_top;
    if (low >= top - (int(roll_rows) - 1) && high <= top) return; // it fits: the grid holds still
    if (high - low + 1 > int(roll_rows)) { // taller than the rows: as the encoder shows it, its first note on them (Worn PK, 0.10.28 step 4)
        std::vector<int> keys; // Found OS 0.10.30: where most of it is (Worn PK, 0.10.29 step 1: "the largest concentration of notes")
        for (auto n : chord) keys.push_back(p.events[n].key);
        roll_fit_most(ui, keys);
        roll_select(p, ui, -1);
        return;
    }
    roll_center(ui, low, high, false);
    roll_select(p, ui, -1);
}

namespace {
// The chord in focus whole on Roll, low to high; empty with none.
std::vector<size_t> focused_chord(Context& c) {
    if (c.ui.page != PageId::Roll) return {};
    return roll_chord(c.pattern(), c.track(), c.ui);
}
// A keyboard's chord (no number) about to move in time: one number for all its notes, so it stays one chord when
// they no longer start in one step.
void number_chord(Pattern& p, const std::vector<size_t>& notes) {
    if (notes.empty() || p.events[notes.front()].chord) return;
    const uint16_t number = next_chord(p);
    for (auto n : notes) p.events[n].chord = number;
}
// The cursor onto the first of `notes` (the earliest, the lowest on that tick), so the chord stays in focus whole.
void focus_first(Context& c, const std::vector<Event>& notes) {
    if (notes.empty()) return;
    const Event* first = &notes.front();
    for (const auto& e : notes) if (e.tick < first->tick || (e.tick == first->tick && e.key < first->key)) first = &e;
    auto& ui = c.ui;
    const auto& p = c.pattern();
    const unsigned step = first->tick / std::max(p.q(), 1u);
    ui.step_cursor = int16_t(std::min(step, 0x7fffu));
    ui.steps_bar = uint8_t(std::min(step / bar_steps, 255u));
    ui.roll_key = first->key;
    roll_follow(p, ui);
    roll_select(p, ui, -1);
}
// ROLL again's chord as played (UiState::roll_played) is chord `number` of the selected track's pattern `pattern`.
bool played_for(const UiState& ui, unsigned pattern, uint16_t number) {
    return ui.roll_played_count && number && ui.roll_played_track == ui.track && ui.roll_played_pattern == pattern && ui.roll_played_chord == number;
}
// The chord's notes `by` ticks later (earlier), as they are; false when one would leave the pattern. ROLL again's
// chord as played goes with them, so STRUM and DIRECTION still re-time it from where it starts.
bool move_chord(Context& c, const std::vector<size_t>& notes, int64_t by) {
    auto& p = c.pattern();
    for (auto n : notes) {
        const int64_t tick = int64_t(p.events[n].tick) + by;
        if (tick < 0 || tick >= int64_t(p.length)) return false;
    }
    number_chord(p, notes);
    auto& ui = c.ui;
    if (played_for(ui, c.track().pattern, p.events[notes.front()].chord))
        for (unsigned k = 0; k < ui.roll_played_count; ++k) ui.roll_played[k].tick = uint32_t(std::max<int64_t>(0, int64_t(ui.roll_played[k].tick) + by));
    auto moved = take_events(p, notes);
    for (auto& e : moved) e.tick = uint32_t(int64_t(e.tick) + by);
    put_events(p, moved); // a note of the same key on its new tick is replaced, as a nudge does
    c.sync_pattern(c.ui.track, c.track().pattern);
    focus_first(c, moved);
    return true;
}
} // namespace

void roll_chord_length(Context& c, int steps) {
    const auto notes = focused_chord(c);
    if (notes.empty()) return;
    auto& p = c.pattern();
    const int64_t q = p.q(), by = int64_t(std::max(steps, 1)) * q - int64_t(p.events[chord_first(p, notes)].length);
    if (!by) return;
    for (auto n : notes) p.events[n].length = uint16_t(std::clamp<int64_t>(int64_t(p.events[n].length) + by, 1, 0xffff));
    auto& ui = c.ui; // ROLL again's chord as played ends as much later (earlier)
    if (played_for(ui, c.track().pattern, p.events[notes.front()].chord))
        for (unsigned k = 0; k < ui.roll_played_count; ++k)
            ui.roll_played[k].length = uint16_t(std::clamp<int64_t>(int64_t(ui.roll_played[k].length) + by, 1, 0xffff));
    c.sync_pattern(c.ui.track, c.track().pattern);
}

void roll_chord_velocity(Context& c, int low) {
    const auto notes = focused_chord(c);
    if (notes.empty()) return;
    auto& p = c.pattern();
    int now = 127, high = 1;
    for (auto n : notes) {
        const int v = std::clamp<int>(p.events[n].velocity, 1, 127);
        now = std::min(now, v); high = std::max(high, v);
    }
    const int by = std::clamp(low, 1, 127 - (high - now)) - now;
    if (!by) return;
    for (auto n : notes) p.events[n].velocity = uint8_t(std::clamp(int(p.events[n].velocity) + by, 1, 127));
    c.sync_pattern(c.ui.track, c.track().pattern);
}

void roll_chord_nudge(Context& c, int offset) {
    const auto notes = focused_chord(c);
    if (notes.empty()) return;
    const auto& p = c.pattern();
    const auto& e = p.events[chord_first(p, notes)];
    int64_t lowest = INT64_MAX, highest = 0;
    for (auto n : notes) { lowest = std::min<int64_t>(lowest, p.events[n].tick); highest = std::max<int64_t>(highest, p.events[n].tick); }
    const int64_t by = std::clamp<int64_t>(int64_t(nudge_base(p, e)) + offset - int64_t(e.tick), -lowest, int64_t(p.length) - 1 - highest);
    if (by) move_chord(c, notes, by);
}

bool roll_chord_pull(Context& c, int way) {
    if (!way || focused_chord(c).empty()) return false;
    c.touch_scope(pattern_scope(c.project, c.ui), 0x5E1EC7A1u); // the clicks one undo until another control
    const int64_t q = std::max(c.pattern().q(), 1u);
    for (int n = std::abs(way); n > 0; --n) { // as marked notes are pulled (model/note_edits.h quantize_events), by the first note
        const auto notes = focused_chord(c);
        if (notes.empty()) break;
        const auto& e = c.pattern().events[chord_first(c.pattern(), notes)];
        const int64_t grid = (int64_t(e.tick) + q / 2) / q * q, off = grid - int64_t(e.tick);
        if (!off) break;
        int64_t move = off * 25 / 100;
        if (!move) move = off > 0 ? 1 : -1;
        if (!move_chord(c, notes, move)) break;
    }
    c.notice("Quantize");
    return true;
}

void roll_chord_strum(Context& c, unsigned which, int value) {
    auto& ui = c.ui;
    auto notes = focused_chord(c);
    if (notes.empty() || notes.size() > UiState::roll_played_max) return;
    auto& p = c.pattern();
    const auto& track = c.track();
    const unsigned edited = track.pattern;
    number_chord(p, notes); // a keyboard's chord strummed stays one chord
    const uint16_t number = p.events[notes.front()].chord;
    if (!number) return; // every number in use: it can't be kept as one
    if (!played_for(ui, edited, number) || ui.roll_played_count != notes.size()) {
        ui.roll_played_count = uint8_t(notes.size()); // the first turn: the chord as it was played, low to high
        ui.roll_played_track = ui.track;
        ui.roll_played_pattern = uint16_t(edited);
        ui.roll_played_chord = number;
        for (size_t i = 0; i < notes.size(); ++i) {
            const auto& e = p.events[notes[i]];
            ui.roll_played[i] = {e.tick, e.length, e.key};
        }
        ui.roll_strum = ui.roll_direction = -1;
    }
    (which == chord_direction_id ? ui.roll_direction : ui.roll_strum) = int8_t(std::clamp(value, 0, 5) - 1);
    int velocity = 1; // the sweep's "harder is shorter": the chord's highest
    for (auto n : notes) velocity = std::max<int>(velocity, p.events[n].velocity);
    const Speed sp = speed_of(track.speed); // ticks as written at the sequence's tempo and the track's speed
    const double per_second = double(c.project.scene_tempo(edited)) / 10.0 / 60.0 * ticks_per_quarter * sp.num / sp.den;
    const std::vector<UiState::RollPlayed> played(ui.roll_played.begin(), ui.roll_played.begin() + ui.roll_played_count);
    const auto times = roll_strum_times(played, ui.roll_strum, ui.roll_direction, velocity, per_second, roll_strum_seed(ui.track, edited, number));
    // The notes as they are now, low to high as the chord was taken (K3 keeps their order), velocities and the rest kept.
    std::vector<Event> out;
    for (auto n : notes) out.push_back(p.events[n]);
    take_events(p, notes);
    uint32_t start = UINT32_MAX;
    for (const auto& t : times) start = std::min(start, t.tick);
    for (size_t i = 0; i < out.size() && i < times.size(); ++i) {
        auto& e = out[i];
        // Within a beat of its first, so it stays one chord (shell/roll_chord.h chord_reach), and inside the pattern.
        e.tick = std::min({times[i].tick, start + chord_reach - 1, p.length - 1});
        const uint32_t end = played[i].tick + played[i].length; // its end as played stays
        e.length = end > e.tick ? uint16_t(std::min<uint32_t>(end - e.tick, 0xffff)) : played[i].length;
    }
    put_events(p, out);
    c.sync_pattern(ui.track, edited);
    focus_first(c, out);
}

void roll_note_nudge(Context& c, int offset) {
    auto& ui = c.ui;
    RollChord chord;
    const bool inside = ui.page == PageId::Roll && roll_chord_at(c.pattern(), c.track(), ui, chord) && !chord.whole;
    set_event_nudge(c, offset);
    if (!inside) return;
    const int at = roll_focus(c.pattern(), ui, -1);
    if (at >= 0) roll_inside_set(ui, c.track().pattern, c.pattern().events[size_t(at)]);
}

} // namespace melodee
