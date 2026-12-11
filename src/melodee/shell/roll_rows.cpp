// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.27, Roll's rows on a melody track (shell/roll_rows.h): the rows fitted to a chord or to the notes in
// view. Pure, with no Context, so the unit tests link it (tests/test_melodee.py SOURCES); the job in
// playback, roll_follow_play(), is in shell/roll_fix.cpp.
#include "melodee/shell/roll_rows.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/roll_fix.h"
#include <algorithm>
#include <cstdint>

namespace melodee {
namespace {
constexpr int rows = int(roll_rows);

// Each note drawn in view, as the page draws them: any part of it in the steps in view, before the pattern's end.
template <class Each> void each_in_view(const Pattern& p, const UiState& ui, Each&& each) {
    const unsigned q = std::max(p.q(), 1u);
    const uint32_t from = roll_first(p, ui) * q, to = from + roll_columns * q;
    for (const auto& e : p.events) {
        if (e.tick >= p.length) break;
        const uint32_t end = std::min<uint32_t>(e.tick + e.length, p.length);
        if (end <= from || e.tick >= to) continue;
        each(e);
    }
}
} // namespace

int RollRows::row_of(int key) const {
    if (keys.empty()) return -1;
    const int r = keys.front() - key;
    return r >= 0 && r < int(keys.size()) ? r : -1;
}

bool roll_view_span(const Pattern& p, const UiState& ui, int& low, int& high) {
    low = 128; high = -1;
    each_in_view(p, ui, [&](const Event& e) { low = std::min<int>(low, e.key); high = std::max<int>(high, e.key); });
    return high >= 0;
}

RollRows roll_rows_of(const UiState& ui, bool pads) {
    RollRows out;
    const int top = pads ? int(ui.roll_pad_top) : int(ui.roll_top), count = pads ? int(roll_pad_rows) : rows;
    for (int r = 0; r < count; ++r) out.keys.push_back(top - r);
    return out;
}

void roll_center(UiState& ui, int low, int high, bool toward_cursor) {
    const int extra = rows - (high - low + 1), key = ui.roll_key;
    int top = high + (extra >= 0 ? extra / 2 : -((1 - extra) / 2)); // the odd row below
    if (toward_cursor && extra >= 0) {
        if (key > top) top = std::min(key, low + rows - 1);
        if (key < top - (rows - 1)) top = std::max(key + rows - 1, high);
    }
    top = std::clamp(top, rows - 1, 127);
    ui.roll_top = uint8_t(top);
    ui.roll_key = uint8_t(std::clamp(key, top - (rows - 1), top));
    ui.roll_fitted = true;
}

void roll_fit_view(const Pattern& p, UiState& ui) {
    int low = 0, high = 0;
    if (!roll_view_span(p, ui, low, high) || high - low + 1 > rows) return; // none, or taller than the rows: they stay
    const int top = ui.roll_top;
    if (low >= top - (rows - 1) && high <= top) return; // all on the rows: they hold still
    roll_center(ui, low, high, true);
}

void roll_fit_chord(const Pattern& p, UiState& ui) {
    const int at = roll_focus(p, ui, -1);
    if (at < 0 || ui.roll_inside) return;
    const auto chord = chord_notes(p, size_t(at));
    if (chord.empty() || chord_first(p, chord) != size_t(at)) return; // a note alone, or a chord's note taken alone
    const int low = p.events[chord.front()].key, high = p.events[chord.back()].key; // low to high
    if (high - low + 1 > rows) { roll_fit_tall(ui, low, high, ui.roll_key); return; } // its first note is the cursor's
    roll_center(ui, low, high, false);
}

void roll_fit_most(UiState& ui, std::vector<int> keys) {
    if (keys.empty()) return;
    std::sort(keys.begin(), keys.end());
    size_t best = 0, count = 0, b = 0; // the 12-row window holding the most of them; on a tie, the higher one (the voicing over its bass)
    for (size_t a = 0; a < keys.size(); ++a) {
        while (b + 1 < keys.size() && keys[b + 1] - keys[a] < rows) ++b;
        if (b - a + 1 >= count) { count = b - a + 1; best = a; }
    }
    size_t last = best;
    while (last + 1 < keys.size() && keys[last + 1] - keys[best] < rows) ++last;
    roll_center(ui, keys[best], keys[last], false); // centered on them, the cursor's row moved onto the rows if it must
}

void roll_fit_tall(UiState& ui, int low, int high, int first) {
    const int middle = high - (high - low + 1 - rows) / 2;
    const int top = std::clamp(std::clamp(middle, first, first + rows - 1), rows - 1, 127);
    ui.roll_top = uint8_t(top);
    ui.roll_key = uint8_t(std::clamp(int(ui.roll_key), top - (rows - 1), top)); // the cursor's row on them
    ui.roll_fitted = true; // the cursor's row may sit on the top or bottom row
}

} // namespace melodee
