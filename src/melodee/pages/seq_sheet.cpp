// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// SEQ held a moment (shell/seq_layer.h), over any page. Found OS 0.10 (the Sequences and Song mockup's screen 2, settled
// 2026-11-29: "Sequences and SEQ held are one picture"): the Sequences page's picture (pages/scenes_page.cpp
// draw_sequences()), B1-B3 naming the pages they open with none lit; the pads are the sequences. Seq held + Sample
// Record (freeze plan F2c) still draws the selected track's patterns, the pads freezing or thawing them, beside them how
// many are frozen, what that saves and the tempo.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/sequences.h"
#include "melodee/ui/widgets.h"
#include <cmath>

namespace melodee {
using namespace ui;

namespace {
// A label in capitals over a value with a unit beside it: one of the column's three.
void block(Paint& p, float x, float y, float w, const juce::String& caps, const juce::String& value, const juce::String& unit,
           juce::Colour value_colour) {
    p.text(caps, x, y, w, 12, caps_text(colour::mid));
    float vw = p.text(value, x, y + 13, w, 24, plain(value_colour, type::value, Weight::SemiBold));
    if (unit.isNotEmpty()) p.text(unit, x + vw + 5, y + 21, w - vw - 5, 14, plain(colour::sec, type::body));
}

// Seq held + Sample Record: the selected track's patterns of the bank in view, frozen or to be.
void draw_freeze(Paint& p, const Snapshot& s) {
    auto c = colour_of(s);
    unsigned t = s.ui.track % track_count;
    const auto& track = s.project.tracks[t];
    unsigned live = s.playing ? s.playing_patterns[t] % pattern_count : track.pattern % pattern_count;
    const auto& frozen = s.freeze[t];
    soft_keys(p, {{"SEQUENCES", "ROLL", motion_key(s)}, -1, c});
    Header h = header_of(s);
    h.left.push_back(chip(Icon::Snow, "FREEZE", colour::ice)); // Found OS 0.9: PRINT is Generate's
    h.right.push_back(tag_of(s, t));
    header(p, h);

    constexpr float pitch = zone::picture_h / 4, cell = pitch - 1, grid = 4 * pitch;
    const float gx = 0, gy = zone::picture_y;
    grid_lines(p, gx, gy, pitch, pitch, 4, 4, true);
    for (unsigned k = 0; k < pattern_pads; ++k) {
        unsigned n = s.ui.pad_pattern(k), row = 3 - k / 4, column = k % 4;
        float x = gx + column * pitch, y = gy + row * pitch;
        bool notes = s.sketches[t][n].notes, playing = n == live;
        juce::Colour text = colour::dim;
        bool ice = notes && s.ui.seq_frozen_at(n); // to be frozen
        if (ice && !playing) { p.fill(x, y, cell, cell, colour::ice.withAlpha(0.2f), 5); text = colour::ice; }
        else if (playing) { p.fill(x, y, cell, cell, c, 5); text = colour::bg; }
        else if (notes) { p.fill(x, y, cell, cell, c.withAlpha(0.22f), 5); text = c; }
        else p.fill(x, y, cell, cell, colour::quiet, 5);
        p.text(juce::String(n + 1), x, y, cell, cell, plain(text, type::body, Weight::SemiBold), juce::Justification::centred);
        if (ice) icon(p, Icon::Snow, x + cell - 11.5f, y + 2.5f, 9, playing ? colour::bg : colour::ice, 1.4f);
    }

    float x = gx + grid + 14, w = zone::width - zone::pad - x, y = gy + 2;
    unsigned with = 0, ice = 0;
    for (unsigned n = 0; n < pattern_count; ++n) { with += s.sketches[t][n].notes; ice += s.sketches[t][n].notes && s.ui.seq_frozen_at(n); }
    block(p, x, y, w, "FROZEN", juce::String(ice), "of " + juce::String(with), colour::ice);
    float load = s.machine.track_load[t];
    float saved = frozen.frozen() ? (s.live_load[t] > 0 ? std::max(0.0f, s.live_load[t] - load) : -1) : ice ? load : -1; // live: what freezing saves
    block(p, x, y + 44, w, "CPU", saved < 0 ? juce::String::fromUTF8("\xe2\x80\x94") : juce::String::fromUTF8("\xe2\x88\x92") + juce::String(int(std::lround(saved * 100))),
          saved < 0 ? juce::String() : juce::String("% of a block"), colour::ice);
    juce::String tempo = juce::String(s.tempo / 10) + "." + juce::String(s.tempo % 10);
    block(p, x, y + 88, w, "TEMPO", tempo, "BPM", colour::amber);
    knob_strip(p, cards_of(s));
}
} // namespace

void draw_seq_sheet(Paint& p, const Snapshot& s) {
    p.fill(0, 0, zone::width, zone::height, colour::bg); // the whole screen: K3 has no card here, the page's must not show
    if (s.ui.seq_print) { draw_freeze(p, s); return; }
    SoftKeys keys {{"SEQUENCES", "ROLL", motion_key(s)}, -1, colour_of(s)}; // B1-B3 open them; none is in view
    if (s.ui.copying == UiState::Copying::Scenes) keys = SoftKeys {{"CANCEL", "", ""}, -1, colour_of(s), {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
    draw_sequences(p, s, keys);
}

} // namespace melodee
