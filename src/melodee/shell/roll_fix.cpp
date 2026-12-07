// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.24, Fix on Roll (shell/roll_fix.h): K3 PITCH and SHIFT + K3 SEMITONE, the catch, a note heard on
// landing. Each pot turn is one undo (Context::apply's gesture, shell/undo_scope.cpp).
#include "melodee/shell/roll_fix.h"
#include "melodee/engine/engine_host.h"
#include "melodee/shell/context.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/step_edit.h"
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
    const auto notes = window_notes(pattern, ui, edited);
    if (notes.empty()) return;
    const auto anchors = window_anchors(pattern, ui, edited, notes, in_key);
    const int center = in_key ? pitch_center : semitone_center;
    place = std::clamp(place, 0, (in_key ? pitch_places : semitone_places) - 1);
    // Where each goes: the note in focus stops at the last pitch in 0..127; marked notes go the whole way or none does.
    std::vector<Event> moved;
    bool changed = false;
    for (size_t i = 0; i < notes.size(); ++i) {
        Event e = pattern.events[notes[i]];
        int key = window_key(in_key, lock, anchors[i], place);
        if (marks) {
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
    std::vector<Event> was;
    for (auto n = notes.rbegin(); n != notes.rend(); ++n) {
        was.insert(was.begin(), pattern.events[*n]);
        pattern.events.erase(pattern.events.begin() + long(*n));
    }
    bool room = true;
    for (size_t i = 0; i < moved.size() && room; ++i) {
        room = !taken(pattern, moved[i]);
        for (size_t j = 0; j < i && room; ++j) room = moved[j].tick != moved[i].tick || moved[j].key != moved[i].key || moved[j].pitch != moved[i].pitch;
    }
    if (!room) { // as they were; the window stays, so the next place may well be free
        for (const auto& e : was) pattern.add(e);
        if (marks) c.notice("No room to move the notes");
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
    roll_follow(pattern, ui);
    roll_select(pattern, ui, -1);
    if (marks) roll_hear_marks(c, true); // at their new pitch, once the knob rests
    else c.preview_notes({moved.front()}, true);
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
    const auto& e = pattern.events[size_t(pick)];
    const unsigned q = std::max(pattern.q(), 1u), step = e.tick / q;
    ui.sheet_open = false;
    ui.step_cursor = int16_t(std::min(step, 0x7fffu));
    ui.steps_bar = uint8_t(std::min(step / bar_steps, 255u));
    ui.roll_key = uint8_t(roll_row(e, lane));
    roll_follow(pattern, ui);
    roll_select(pattern, ui, lane);
    const std::string name = lane >= 0 ? note_name(roll_row(e, lane) + levels_root_shift(c.project, track)) : key_label(track, e.key);
    c.notice("Caught " + name + " at " + roll_position(e.tick, c.project.bar_ticks(), c.project.beat_ticks(), q));
    return true;
}

void roll_hear_landing(Context& c) {
    if (c.host.playing()) return;
    const auto& pattern = c.pattern();
    const int at = roll_focus(pattern, c.ui, roll_lane(c.track()));
    if (at < 0) return;
    c.preview_notes({pattern.events[size_t(at)]}, true);
}

} // namespace melodee
