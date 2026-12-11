// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.28, Fix's TAKE and REDO BAR on Roll (shell/roll_take.h): what TAKE puts where, REDO BAR's bars, the
// cards and the pictures' rows. Pure, with no Context, so the unit tests link it (tests/test_melodee.py SOURCES); the
// jobs are in roll_take_jobs.cpp.
#include "melodee/shell/roll_take.h"
#include "melodee/model/note_edits.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/roll_fix.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace melodee {

std::vector<size_t> take_notes(const Pattern& p, const UiState& ui, unsigned pattern_index) {
    if (roll_selected(ui, pattern_index)) return roll_marked_events(p, ui);
    std::vector<size_t> out;
    for (size_t n = 0; n < p.events.size() && p.events[n].tick < p.length; ++n) out.push_back(n);
    return out;
}

std::vector<Event> take_moves(const Pattern& p, const Track& track, const UiState& ui, const std::vector<size_t>& at) {
    std::vector<Event> moved;
    const int tighten = std::clamp<int>(ui.take_tighten, 0, 100), even = std::clamp<int>(ui.take_even, 0, 100);
    const int length = std::clamp<int>(ui.take_length, 0, take_length_most) * 5;
    for (auto n : at) moved.push_back(p.events[n]);
    if (at.empty() || (!tighten && !even && length == 100)) return moved;
    moved.clear();
    const int64_t q = std::max(p.q(), 1u);
    const bool melody = melody_roll(track);
    // Each covered note's lead (its place in `at`): a chord's first note when the whole chord is covered, so its notes
    // move by as much and its strum stays; else the note itself. Each chord is looked up once, through its first note
    // met (shell/roll_chord.h chord_notes()).
    std::vector<size_t> lead(at.size());
    std::vector<bool> chorded(at.size(), false), seen(at.size(), false);
    auto place = [&](size_t n) { const auto it = std::lower_bound(at.begin(), at.end(), n); return it != at.end() && *it == n ? size_t(it - at.begin()) : at.size(); };
    for (size_t i = 0; i < at.size(); ++i) {
        if (seen[i]) continue;
        seen[i] = true;
        lead[i] = i;
        if (!melody) continue;
        const auto chord = chord_notes(p, at[i]);
        if (chord.empty()) continue;
        std::vector<size_t> places;
        for (auto n : chord) places.push_back(place(n));
        if (std::any_of(places.begin(), places.end(), [&](size_t k) { return k >= at.size(); })) continue; // not all of it covered: each alone
        const size_t first = place(chord_first(p, chord));
        for (auto k : places) { seen[k] = true; lead[k] = first; chorded[k] = true; }
    }
    // Each lead's move: TIGHTEN of the way to its nearest step of Q, held inside its loop (a kit lane's own length, else
    // the pattern's), a chord's so that every one of its notes stays inside.
    auto loop_of = [&](const Event& e) { return int64_t(std::max<uint32_t>(p.lane_length(e.key), 1)); };
    std::vector<int64_t> low(at.size(), INT64_MIN), high(at.size(), INT64_MAX);
    for (size_t i = 0; i < at.size(); ++i) {
        const auto& e = p.events[at[i]];
        low[lead[i]] = std::max(low[lead[i]], -int64_t(e.tick));
        high[lead[i]] = std::min(high[lead[i]], loop_of(e) - 1 - int64_t(e.tick));
    }
    std::vector<int64_t> by(at.size(), 0);
    for (size_t i = 0; i < at.size(); ++i) {
        if (lead[i] != i) continue;
        const auto& e = p.events[at[i]];
        const int64_t grid = (int64_t(e.tick) + q / 2) / q * q;
        const int64_t move = std::llround(double(grid - int64_t(e.tick)) * tighten / 100.0);
        by[i] = low[i] > high[i] ? 0 : std::clamp(move, low[i], high[i]);
    }
    double sum = 0;
    for (auto n : at) sum += std::clamp<int>(p.events[n].velocity, 1, 127);
    const double average = sum / double(at.size());
    moved.reserve(at.size());
    for (size_t i = 0; i < at.size(); ++i) {
        Event e = p.events[at[i]];
        e.tick = uint32_t(int64_t(e.tick) + by[lead[i]]);
        const double v = std::clamp<int>(e.velocity, 1, 127);
        e.velocity = uint8_t(std::clamp<long>(std::lround(v + (average - v) * even / 100.0), 1, 127));
        e.length = uint16_t(std::clamp<long>(std::lround(double(e.length) * length / 100.0), 1, 65535));
        moved.push_back(e);
    }
    // A keyboard's chord (no number) moved in time: one number for its notes, so it stays one chord (as Roll's pull).
    uint16_t number = highest_chord(p.events);
    for (size_t i = 0; i < at.size(); ++i) {
        if (lead[i] != i || !chorded[i] || !by[i] || p.events[at[i]].chord || number == 0xffff) continue;
        ++number;
        for (size_t k = 0; k < at.size(); ++k) if (lead[k] == i) moved[k].chord = number;
    }
    return moved;
}

Pattern take_result(const Pattern& p, const Track& track, const UiState& ui) {
    Pattern out = p;
    const auto at = take_notes(p, ui, track.pattern);
    if (at.empty() || (!ui.take_tighten && !ui.take_even && ui.take_length == take_length_played)) return out;
    const auto moved = take_moves(p, track, ui, at);
    take_events(out, at);
    put_events(out, moved); // a note landing on another of its key and tick takes its place, as a pull does
    return out;
}

std::array<Binding, 3> take_cards(const UiState& ui) {
    using Kind = Binding::Kind;
    return {Binding {Kind::TakeTighten, 0, 0, 100, ui.take_tighten}, Binding {Kind::TakeEven, 0, 0, 100, ui.take_even},
            Binding {Kind::TakeLength, 0, 0, take_length_most, ui.take_length}};
}

unsigned redo_choices(const Project& project, const Pattern& p, unsigned first) {
    const unsigned total = pattern_bars(project, p), left = total > first ? total - first : 1;
    return left >= 4 ? 3 : left >= 2 ? 2 : 1;
}

RedoSpan redo_span(const Project& project, const Pattern& p, const UiState& ui) {
    RedoSpan s;
    const uint32_t bar = std::max(project.bar_ticks(), 1u), length = std::max<uint32_t>(p.length, 1);
    const unsigned total = std::max(1u, unsigned((length + bar - 1) / bar));
    s.first = std::min<unsigned>(ui.redo_bar, total - 1);
    s.bars = 1u << std::min<unsigned>(ui.redo_bars, redo_choices(project, p, s.first) - 1);
    s.from = s.first * bar;
    s.ticks = std::min<uint32_t>(s.bars * bar, length - s.from);
    s.count_in = (s.first ? s.first - 1 : total - 1) * bar; // from bar 1: the sequence's last (Claude's call)
    s.count_ticks = std::min<uint32_t>(bar, length - s.count_in);
    return s;
}

std::array<Binding, 3> redo_cards(const Project& project, const Pattern& p, const UiState& ui) {
    if (ui.redo_running) return {}; // BARS is set while it is armed: a running loop keeps its bars until STOP
    const auto span = redo_span(project, p, ui);
    const int choices = int(redo_choices(project, p, span.first));
    return {Binding {Binding::Kind::RedoBars, 0, 0, choices - 1, std::min(int(ui.redo_bars), choices - 1)}, Binding {}, Binding {}};
}

std::string redo_name(const RedoSpan& span) {
    const unsigned first = span.first + 1, last = span.first + std::max(span.bars, 1u);
    return first == last ? "REDO BAR " + std::to_string(first) : "REDO BARS " + std::to_string(first) + "-" + std::to_string(last);
}

std::vector<int> fix_rows(std::vector<int> keys, const UiState& ui, bool kit) {
    constexpr int most = int(roll_rows), least = 4;
    int top = ui.roll_top, count = most;
    if (!keys.empty()) {
        const auto [lo, hi] = std::minmax_element(keys.begin(), keys.end());
        const int low = *lo, high = *hi, span = high - low + 1;
        if (span > most) top = high - (span - most + 1) / 2; // round their middle, as Roll centers a chord (shell/roll_rows.cpp)
        else if (span < least) { top = kit ? low + least - 1 : high + (least - span) / 2; count = least; } // a kit's pads up from its lowest
        else { top = high; count = span; }
    }
    top = std::max(top, count - 1);
    std::vector<int> out;
    for (int r = 0; r < count; ++r) out.push_back(top - r);
    return out;
}

} // namespace melodee
