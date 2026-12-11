// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.28, Fix's TAKE and REDO BAR on Roll (shell/roll_take.h): the jobs, with the Context.
#include "melodee/engine/command.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/note_edits.h"
#include "melodee/shell/context.h"
#include "melodee/shell/note_jobs.h"
#include "melodee/shell/record_place.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_fix.h"
#include "melodee/shell/roll_take.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace melodee {
namespace {
// TAKE or REDO BAR closed: TAKE's notes back as played (the audio thread gets the pattern again), "Take not kept";
// a redo running finished, kept.
void fix_close(Context& c) {
    auto& ui = c.ui;
    const auto which = RollFix(ui.roll_fix);
    const unsigned t = ui.roll_fix_track, p = ui.roll_fix_pattern;
    if (which == RollFix::Redo) redo_finish(c);
    ui.roll_fix = uint8_t(RollFix::None);
    if (which == RollFix::Take) {
        c.sync_pattern(t, p);
        c.notice("Take not kept"); // Claude's pick, open to Worn PK's review
    }
}

void fix_open(Context& c, RollFix which) {
    auto& ui = c.ui;
    ui.roll_fix = uint8_t(which);
    ui.roll_fix_track = ui.track;
    ui.roll_fix_pattern = uint16_t(c.track().pattern % pattern_count);
    ui.sheet_open = false;
    ui.trig_cards = false;
}

// TAKE again: the pattern as TAKE puts it, one undo; the marked notes stay marked where they went.
void take_keep(Context& c) {
    auto& ui = c.ui;
    const auto& track = c.track();
    const unsigned t = ui.track, index = track.pattern % pattern_count;
    const auto& p = c.pattern();
    const bool marks = roll_selected(ui, index);
    std::vector<Event> marked;
    if (marks) marked = take_moves(p, track, ui, take_notes(p, ui, index));
    Pattern kept = take_result(p, track, ui);
    ui.roll_fix = uint8_t(RollFix::None); // closed first, so the audio thread gets the pattern itself
    c.edit_pattern(t, index, "Take", [&] {
        c.pattern() = std::move(kept);
        c.sync_pattern(t, index);
    });
    if (marks) roll_remark(ui, marked);
    roll_select(c.pattern(), ui, roll_lane(c.track()));
    c.notice("Take kept");
}

// Every track of the sequence loops the redo's bars from `anchor` on (none: their loops off).
void loops(Context& c, const RedoSpan* span, uint32_t anchor) {
    for (unsigned t = 0; t < track_count; ++t) {
        const uint32_t ticks = span ? span->ticks : 0;
        Command loop {Command::Type::EditLoop, uint8_t(t), 0, uint16_t(ticks & 0xffff), int16_t(uint16_t(ticks >> 16))};
        loop.position = span ? span->from : 0;
        loop.micros = span ? anchor : 0;
        c.send(loop);
    }
}
} // namespace

void take_press(Context& c) {
    auto& ui = c.ui;
    if (ui.page != PageId::Roll) return;
    if (take_open(ui, c.track())) { take_keep(c); return; }
    if (ui.roll_fix) fix_close(c); // REDO BAR ended first
    fix_open(c, RollFix::Take);
    ui.take_tighten = 0; ui.take_even = 0; ui.take_length = uint8_t(take_length_played);
}

void redo_press(Context& c) {
    auto& ui = c.ui;
    if (ui.page != PageId::Roll) return;
    if (redo_open(ui, c.track())) { fix_close(c); return; } // REDO BAR again: ended
    if (ui.roll_fix) fix_close(c); // TAKE left: its notes back, not kept
    const auto& p = c.pattern();
    const uint32_t bar = std::max(c.project.bar_ticks(), 1u);
    fix_open(c, RollFix::Redo);
    ui.redo_bar = uint16_t(std::min<uint32_t>(roll_cursor(p, ui) * std::max(p.q(), 1u) / bar, 0xffff)); // the cursor's bar
    ui.redo_bars = 0;
    ui.redo_running = false;
    ui.redo_before_count = 0;
}

void take_turn(Context& c, Binding::Kind kind, int value) {
    auto& ui = c.ui;
    if (ui.page != PageId::Roll || !take_open(ui, c.track())) return;
    switch (kind) {
    case Binding::Kind::TakeTighten: ui.take_tighten = uint8_t(std::clamp(value, 0, 100)); break;
    case Binding::Kind::TakeEven: ui.take_even = uint8_t(std::clamp(value, 0, 100)); break;
    case Binding::Kind::TakeLength: ui.take_length = uint8_t(std::clamp(value, 0, take_length_most)); break;
    default: return;
    }
    c.sync_pattern(ui.track, c.track().pattern); // heard as it turns: the audio thread plays TAKE's result
}

void redo_bars_turn(Context& c, int value) {
    auto& ui = c.ui;
    if (ui.page != PageId::Roll || !redo_open(ui, c.track()) || ui.redo_running) return;
    const auto span = redo_span(c.project, c.pattern(), ui);
    ui.redo_bars = uint8_t(std::clamp(value, 0, int(redo_choices(c.project, c.pattern(), span.first)) - 1));
}

bool redo_play(Context& c) {
    auto& ui = c.ui;
    const auto& track = c.track();
    if (ui.page != PageId::Roll || !redo_open(ui, track) || ui.redo_running || c.host.playing()) return false;
    const auto& p = c.pattern();
    const auto span = redo_span(c.project, p, ui);
    if (!span.ticks) return false;
    edit_loop_off(c); // Roll's own LOOP gives way to the redo's
    c.played_song = false;
    ui.span_count = 0;
    ui.rec_armed = false;
    // Played from the count-in's bar (as a track at another speed plays it), the loop from a bar on.
    const unsigned speed = track.speed;
    ui.redo_play_at = uint32_t(played_ticks(span.count_in, speed));
    ui.redo_anchor = ui.redo_play_at + uint32_t(played_ticks(span.count_ticks, speed));
    ui.redo_span = uint32_t(std::max<uint64_t>(played_ticks(span.ticks, speed), 1));
    ui.redo_pass = -1;
    ui.redo_keys = {};
    ui.redo_before_count = 0; // its bars' notes as it begins, drawn hollow once a pass replaces them
    for (const auto& e : p.events) {
        if (e.tick >= p.length || ui.redo_before_count >= UiState::redo_before_max) break;
        if (e.tick >= span.from && e.tick < span.from + span.ticks) ui.redo_before[ui.redo_before_count++] = {e.tick, e.length, e.key, e.velocity};
    }
    loops(c, &span, ui.redo_anchor);
    // One take for the whole redo, one undo (Seq Record's own: Rec Quantize as in any take, a Render chord as played).
    // Not set_recording(): its Free length would grow an empty pattern under the loop.
    ui.recording = true;
    c.send({Command::Type::SongRecord, 0, 0, 0, 1});
    if (ui.settings.click == 2) c.send_click(); // the Rec metronome follows Seq Record
    c.take_track = int(ui.track);
    c.take_pattern = int(track.pattern % pattern_count);
    c.take_edit = std::make_unique<Edit>(c.begin_edit("Redo", ui.track, int(track.pattern), false));
    std::string what = redo_name(span); // "Redo bar 2", as the undo names it
    std::transform(what.begin() + 1, what.end(), what.begin() + 1, [](unsigned char ch) { return char(std::tolower(ch)); });
    c.take_edit->what = what;
    ui.redo_running = true;
    ui.redo_heard = false; // until the audio thread has its Play
    Command play {Command::Type::Play};
    play.position = ui.redo_play_at;
    c.send(play);
    return true;
}

void redo_finish(Context& c) {
    auto& ui = c.ui;
    if (!ui.redo_running) return;
    ui.redo_running = false;
    loops(c, nullptr, 0);
    if (ui.recording) c.set_recording(false); // the whole redo kept as one undo
    ui.redo_pass = -1;
    ui.redo_keys = {};
}

bool redo_records(const Context& c) {
    const auto& ui = c.ui;
    return ui.redo_running && ui.recording && ui.roll_fix == uint8_t(RollFix::Redo) && ui.roll_fix_track == ui.track
        && ui.roll_fix_pattern == c.project.tracks[ui.track % track_count].pattern % pattern_count;
}

RedoHit redo_hit(Context& c, uint32_t ticks, bool quantize) {
    const auto& ui = c.ui;
    RedoHit out;
    const auto& p = c.pattern();
    const auto span = redo_span(c.project, p, ui);
    if (!span.ticks) return out;
    const unsigned speed = c.track().speed;
    const int64_t heard = int64_t(ticks) - 1, anchor = ui.redo_anchor, loop = std::max<uint32_t>(ui.redo_span, 1);
    int64_t local = 0, pass = 0; // ticks into the bars as written (below 0: the count-in), and the loop's pass
    if (heard >= anchor) {
        pass = (heard - anchor) / loop;
        local = int64_t(written_ticks(uint64_t((heard - anchor) % loop), speed));
    } else {
        local = -int64_t(written_ticks(uint64_t(anchor - heard), speed));
    }
    int64_t at = local;
    if (quantize) {
        const double q = double(std::max(p.q(), 1u));
        at = int64_t(std::floor((double(local) + q / 2) / q) * q);
        if (at >= int64_t(span.ticks)) { at = 0; ++pass; } // the bars' end: the next pass's first tick
        if (at < 0) return out;                             // the count-in's, short of the bars' first step
        if (heard < anchor) out.ahead = int64_t(c.host.ticks()) <= anchor; // the loop's first tick still to come
        else {
            const int position = c.host.position_of(ui.track);
            const int playhead = position >= int(span.from) && position < int(span.from + span.ticks) ? position - int(span.from) : -1;
            out.ahead = still_ahead(uint32_t(local), uint32_t(at), playhead, span.ticks);
        }
    } else if (at < 0) {
        return out; // the count-in's
    }
    out.keep = true;
    out.at = span.from + uint32_t(at);
    out.pass = int32_t(pass);
    return out;
}

bool redo_replace(Context& c, const Event& e, int32_t pass) {
    auto& ui = c.ui;
    if (pass < ui.redo_pass) return false; // an older pass's, heard after a newer one's notes: the newest pass wins
    auto& p = c.pattern();
    const auto span = redo_span(c.project, p, ui);
    const bool kit = !melody_roll(c.track());
    auto in_bars = [&](const Event& o) { return o.tick >= span.from && o.tick < span.from + span.ticks; };
    auto drop = [&](auto&& gone) { p.events.erase(std::remove_if(p.events.begin(), p.events.end(), gone), p.events.end()); };
    if (pass > ui.redo_pass) { // the first note of a newer pass: the bars' notes go (on a kit, as each pad is played)
        ui.redo_pass = pass;
        ui.redo_keys = {};
        if (!kit) drop([&](const Event& o) { return in_bars(o); });
    }
    if (kit) {
        auto& bits = ui.redo_keys[(e.key >> 6) & 3u];
        const uint64_t bit = uint64_t(1) << (e.key & 63u);
        if (!(bits & bit)) { // the first of its pad in this pass: that pad's notes in the bars go, the other pads' stay
            bits |= bit;
            drop([&](const Event& o) { return in_bars(o) && o.key == e.key; });
        }
    }
    return true;
}

void roll_fix_tick(Context& c) {
    auto& ui = c.ui;
    if (!ui.roll_fix) return;
    if (ui.redo_running) { // stopped (once its Play was heard), or its recording ended (an undo): finished
        if (c.host.playing()) ui.redo_heard = true;
        if ((ui.redo_heard && !c.host.playing()) || !ui.recording) redo_finish(c);
    }
    const auto& t = c.project.tracks[ui.roll_fix_track % track_count];
    if (ui.page == PageId::Roll && ui.track == ui.roll_fix_track && t.pattern % pattern_count == ui.roll_fix_pattern) return;
    fix_close(c); // left: another page, track or sequence
}

} // namespace melodee
