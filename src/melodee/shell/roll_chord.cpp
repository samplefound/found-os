// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.25, a chord as one element on Roll (shell/roll_chord.h): pure, on the pattern and the UI state.
#include "melodee/shell/roll_chord.h"
#include "melodee/render/render_chords.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_fix.h"
#include "melodee/shell/roll_rows.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numeric>

namespace melodee {
namespace {
bool shown(const Pattern& p, size_t n) { return n < p.events.size() && p.events[n].tick < p.length; }

void step_to(UiState& ui, unsigned step) {
    ui.step_cursor = int16_t(std::min(step, 0x7fffu));
    ui.steps_bar = uint8_t(std::min(step / bar_steps, 255u));
}
void cursor_to(const Pattern& p, UiState& ui, const Event& e) {
    step_to(ui, e.tick / std::max(p.q(), 1u));
    ui.roll_key = e.key;
}

// An element of the walk: a note alone, or a chord by its first note; `low` its lowest key.
struct Element { size_t first = 0; int low = 0; };
// The elements starting in step `s`, by their lowest notes. `later`: notes start there, but each is a later note of a
// chord that started in an earlier step.
std::vector<Element> elements_in(const Pattern& p, unsigned s, bool& later) {
    std::vector<Element> out;
    bool any = false;
    const auto in = step_events(p, s);
    for (unsigned k = 0; k < in.count; ++k) {
        const size_t n = in.first + k;
        if (!shown(p, n)) continue;
        any = true;
        const auto chord = chord_notes(p, n);
        if (chord.empty()) out.push_back({n, p.events[n].key});
        else if (chord_first(p, chord) == n) out.push_back({n, p.events[chord.front()].key});
    }
    std::sort(out.begin(), out.end(), [](const Element& a, const Element& b) { return a.low != b.low ? a.low < b.low : a.first < b.first; });
    later = any && out.empty();
    return out;
}
} // namespace

std::vector<size_t> chord_notes(const Pattern& p, size_t n, bool melody) {
    std::vector<size_t> out;
    if (!melody || !shown(p, n)) return out;
    const auto& e = p.events[n];
    if (e.chord) { // one Render press's: its number, within a beat of the first of them
        uint32_t first = e.tick;
        for (const auto& o : p.events) {
            if (o.tick >= p.length) break;
            if (o.chord == e.chord) first = std::min(first, o.tick);
        }
        if (e.tick - first >= chord_reach) return out; // a beat or more past its first: it stands alone
        for (size_t k = 0; k < p.events.size(); ++k) {
            const auto& o = p.events[k];
            if (o.tick >= p.length) break;
            if (o.chord == e.chord && o.tick - first < chord_reach) out.push_back(k);
        }
    } else { // a keyboard's: the notes with no number starting in its step of Q
        const auto in = step_events(p, e.tick / std::max(p.q(), 1u));
        for (unsigned k = 0; k < in.count; ++k)
            if (shown(p, in.first + k) && !p.events[in.first + k].chord) out.push_back(in.first + k);
    }
    if (out.size() < 2) return {};
    std::sort(out.begin(), out.end(), [&](size_t a, size_t b) {
        const auto& x = p.events[a];
        const auto& y = p.events[b];
        return x.key != y.key ? x.key < y.key : x.tick != y.tick ? x.tick < y.tick : a < b;
    });
    return out;
}

size_t chord_first(const Pattern& p, const std::vector<size_t>& notes) {
    size_t best = notes.front();
    for (auto n : notes) {
        const auto& e = p.events[n];
        const auto& b = p.events[best];
        if (e.tick < b.tick || (e.tick == b.tick && e.key < b.key)) best = n;
    }
    return best;
}

std::vector<Event> chord_heard(const Pattern& p, const std::vector<size_t>& notes) {
    std::vector<Event> out;
    if (notes.empty()) return out;
    const uint32_t at = p.events[chord_first(p, notes)].tick;
    for (auto n : notes) { Event e = p.events[n]; e.tick = at; out.push_back(e); }
    return out;
}

bool roll_chord_at(const Pattern& p, const Track& track, const UiState& ui, RollChord& out) {
    out = RollChord {};
    if (!melody_roll(track)) return false;
    const int at = roll_focus(p, ui, -1);
    if (at < 0) return false;
    out.notes = chord_notes(p, size_t(at));
    if (out.notes.empty()) return false;
    out.first = chord_first(p, out.notes);
    out.place = unsigned(std::find(out.notes.begin(), out.notes.end(), size_t(at)) - out.notes.begin());
    out.whole = size_t(at) == out.first && !roll_inside_on(ui, track.pattern, p.events[size_t(at)]);
    return true;
}

std::vector<size_t> roll_chord(const Pattern& p, const Track& track, const UiState& ui) {
    RollChord chord;
    if (!roll_chord_at(p, track, ui, chord) || !chord.whole) return {};
    return chord.notes;
}

void roll_inside_set(UiState& ui, unsigned pattern, const Event& e) {
    ui.roll_inside = true;
    ui.roll_inside_track = ui.track;
    ui.roll_inside_pattern = uint16_t(pattern);
    ui.roll_inside_tick = e.tick;
    ui.roll_inside_key = e.key;
}

bool roll_inside_on(const UiState& ui, unsigned pattern, const Event& e) {
    return ui.roll_inside && ui.roll_inside_track == ui.track && ui.roll_inside_pattern == pattern && ui.roll_inside_tick == e.tick
        && ui.roll_inside_key == e.key;
}

void roll_walk(const Pattern& p, UiState& ui, int way) {
    const unsigned view = roll_first(p, ui); // Found OS 0.10.27: the steps in view before it moves
    const int dir = way > 0 ? 1 : -1, last = int(p.steps()) - 1;
    const unsigned q = std::max(p.q(), 1u);
    for (int n = std::abs(way); n > 0; --n) {
        int step = int(roll_cursor(p, ui));
        // The element the cursor is on: a chord's by its first note, which may start in an earlier step.
        const int at = roll_focus(p, ui, -1);
        size_t on = 0;
        if (at >= 0) {
            const auto chord = chord_notes(p, size_t(at));
            on = chord.empty() ? size_t(at) : chord_first(p, chord);
            step = int(p.events[on].tick / q);
        }
        bool later = false;
        const auto here = elements_in(p, unsigned(step), later);
        int pos = -1, next = -1;
        for (size_t i = 0; at >= 0 && i < here.size(); ++i) if (here[i].first == on) pos = int(i);
        if (pos >= 0) next = pos + dir;
        else if (dir > 0) { for (size_t i = 0; i < here.size() && next < 0; ++i) if (here[i].low > int(ui.roll_key)) next = int(i); }
        else { for (size_t i = here.size(); i-- > 0 && next < 0;) if (here[i].low < int(ui.roll_key)) next = int(i); }
        if (next >= 0 && next < int(here.size())) { cursor_to(p, ui, p.events[here[size_t(next)].first]); continue; }
        // The next step, past those where only a chord's later notes start.
        int to = step + dir;
        for (; to >= 0 && to <= last; to += dir) {
            bool passed = false;
            elements_in(p, unsigned(to), passed);
            if (!passed) break;
        }
        if (to < 0 || to > last) break;
        step_to(ui, unsigned(to));
        const auto there = elements_in(p, unsigned(to), later);
        if (!there.empty()) cursor_to(p, ui, p.events[(dir > 0 ? there.front() : there.back()).first]);
    }
    ui.roll_inside = false; // onto a chord, the chord whole
    roll_follow(p, ui);
    // Found OS 0.10.27 (shell/roll_rows.h): new steps in view, the rows fit their notes; onto a chord, centered on it
    if (roll_first(p, ui) != view) roll_fit_view(p, ui);
    roll_fit_chord(p, ui);
    roll_select(p, ui, -1);
}

bool roll_inside_step(const Pattern& p, UiState& ui, unsigned pattern, const RollChord& chord, int way) {
    if (chord.notes.empty() || !way) return false;
    const int count = int(chord.notes.size());
    const int to = chord.whole ? (way > 0 ? 0 : count - 1) : int(chord.place) + (way > 0 ? 1 : -1);
    if (to < 0 || to >= count) return false;
    const auto& e = p.events[chord.notes[size_t(to)]];
    cursor_to(p, ui, e);
    roll_inside_set(ui, pattern, e);
    roll_follow(p, ui);
    roll_select(p, ui, -1);
    return true;
}

int roll_strum_of(const UiState& ui, unsigned pattern, uint16_t number, bool direction) {
    if (!ui.roll_played_count || !number || ui.roll_played_track != ui.track || ui.roll_played_pattern != pattern || ui.roll_played_chord != number)
        return -1;
    return direction ? ui.roll_direction : ui.roll_strum;
}

std::array<Binding, 3> roll_chord_cards(const Project& project, const Track& track, const Pattern& p, const UiState& ui,
                                        const std::vector<size_t>& chord) {
    using Kind = Binding::Kind;
    const auto& e = p.events[chord_first(p, chord)];
    if (ui.trig_cards) { // ROLL again (c4): Render's Strum and Direction, As played until turned
        if (chord.size() > UiState::roll_played_max) return {};
        return {Binding {}, Binding {Kind::ChordRoll, int32_t(chord_strum_id), 0, 5, roll_strum_of(ui, track.pattern, e.chord, false) + 1},
                Binding {Kind::ChordRoll, int32_t(chord_direction_id), 0, 5, roll_strum_of(ui, track.pattern, e.chord, true) + 1}};
    }
    const int q = int(std::max(p.q(), 1u));
    int shortest = e.length, longest = e.length, low = 127, high = 1;
    for (auto n : chord) {
        const auto& o = p.events[n];
        shortest = std::min<int>(shortest, o.length);
        longest = std::max<int>(longest, o.length);
        low = std::min(low, std::clamp<int>(o.velocity, 1, 127));
        high = std::max(high, std::clamp<int>(o.velocity, 1, 127));
    }
    // K1: the first note's length in steps; every note's changes by as much, so the card stops where the shortest
    // would go under a tick or the longest past 65535.
    const int least = std::max(1, (int(e.length) - shortest + q) / q), most = std::max(least, std::min(64, (65535 - (longest - int(e.length))) / q));
    const int steps = std::clamp((int(e.length) + q / 2) / q, least, most);
    return {Binding {Kind::EventLength, chord_card, least, most, steps}, Binding {Kind::MarksVelocity, chord_card, 1, 127 - (high - low), low},
            window_card(project, track, p, ui, true)};
}

std::array<Binding, 3> roll_chord_shift_cards(const Project& project, const Track& track, const Pattern& p, const UiState& ui,
                                              const std::vector<size_t>& chord) {
    if (ui.trig_cards) return {};
    Binding nudge = nudge_card(p, p.events[chord_first(p, chord)]);
    nudge.id = chord_card;
    return {nudge, Binding {}, window_card(project, track, p, ui, false)};
}

uint32_t roll_strum_seed(unsigned track, unsigned pattern, uint16_t number) {
    uint32_t x = (uint32_t(number) + 1u) * 0x9e3779b1u ^ (uint32_t(track % 256) << 24 | uint32_t(pattern % 256) << 16) ^ 0x46726f6cu;
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x ? x : 1;
}

std::vector<StrumNote> roll_strum_times(const std::vector<UiState::RollPlayed>& played, int strum, int direction, int velocity,
                                        double ticks_a_second, uint32_t seed) {
    std::vector<StrumNote> out;
    for (const auto& n : played) out.push_back({n.tick, n.length});
    const int n = int(std::min<size_t>(played.size(), UiState::roll_played_max));
    if (n < 1 || (strum < 0 && direction < 0)) return out; // as played
    uint32_t start = UINT32_MAX;
    for (int k = 0; k < n; ++k) start = std::min(start, played[size_t(k)].tick);
    // The order it was played in: earlier first, on one tick the lower (`played` is low to high).
    std::array<int, UiState::roll_played_max> as_played {};
    std::iota(as_played.begin(), as_played.begin() + n, 0);
    std::stable_sort(as_played.begin(), as_played.begin() + n, [&](int a, int b) { return played[size_t(a)].tick < played[size_t(b)].tick; });
    std::array<int, render::strum_notes> order {};
    std::array<double, render::strum_notes> seconds {};
    std::array<uint32_t, UiState::roll_played_max> onset {}; // ticks after the start, for the k-th note to start
    uint32_t draws = seed ? seed : 1u;
    auto rand01 = [&draws] { return render::draw01(draws); };
    if (strum >= 0) { // Render's onsets, in its order for the direction (As played: the order it was played in)
        render::strum_timing(n, std::clamp(strum, 0, 4), direction >= 0 ? std::clamp(direction, 0, 4) : int(render::dir_up),
                             std::clamp(velocity, 1, 127), order.data(), seconds.data(), rand01);
        for (int k = 0; k < n; ++k) onset[size_t(k)] = uint32_t(std::max<long long>(0, std::llround(seconds[size_t(k)] * ticks_a_second)));
        if (direction < 0) for (int k = 0; k < n; ++k) order[size_t(k)] = as_played[size_t(k)];
    } else { // the onsets it was played with, handed out in Render's order for the direction
        for (int k = 0; k < n; ++k) onset[size_t(k)] = played[size_t(as_played[size_t(k)])].tick - start;
        render::strum_order(n, std::clamp(direction, 0, 4), order.data(), rand01);
    }
    for (int k = 0; k < n; ++k) {
        const size_t i = size_t(order[size_t(k)]);
        const uint32_t tick = start + onset[size_t(k)], end = played[i].tick + played[i].length;
        out[i].tick = tick;
        out[i].length = end > tick ? uint16_t(std::min<uint32_t>(end - tick, 0xffff)) : played[i].length;
    }
    return out;
}

} // namespace melodee
