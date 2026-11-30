// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// NEW PROJECT, Found OS 0.10 (Worn PK, 2026-11-29: "when you start a project a couple of questions pop up. Project
// Tempo? Project Key? Project Scale?"; the Sequences and Song mockup's screen 7). After New project's question (B3,
// or B2 KIT): the new project's tempo, key and scale on one sheet (Claude's call, rather than three questions in a
// row), starting on the last new project's answers (Settings; Context::open_new_project_sheet). Every sequence starts
// on them and can change its own (SAMPLE held, K1 KEY and K2 SCALE; K2 TEMPO on Sequences). K1 TEMPO (the wheel by a
// tenth), K2 KEY, K3 SCALE; B1 CANCEL goes back, B3 START makes the project (Context::start_new_project_at). The
// picture: two octaves of keys from C, the scale's notes tinted, its root filled, their names under them, and the
// notes the pads play named under the keys. The pads play nothing here.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/model/scales.h"
#include <algorithm>

namespace melodee {
using namespace ui;

namespace {
juce::String tempo_text(unsigned tenths) {
    return juce::String(tenths / 10) + (tenths % 10 ? "." + juce::String(tenths % 10) : juce::String());
}

void draw(Paint& p, const Snapshot& s) {
    const auto c = colour_of(s);
    const auto& sheet = s.ui.new_sheet;
    const unsigned root = sheet.root % 12;
    const uint16_t mask = scales()[sheet.scale % scales().size()].mask;
    auto in_scale = [&](unsigned pc) { return (mask >> ((pc + 12 - root) % 12)) & 1u; };

    SoftKeys keys {{"CANCEL", "", "START"}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::Check}};
    Header h;
    h.playing = s.playing;
    h.bpm = tempo_text(sheet.tempo); // the new project's, as it will start
    h.left.push_back(pill("NEW PROJECT", colour::text));
    frame(p, s, keys, h);

    const float x0 = zone::pad, pw = zone::width - 2 * zone::pad, top = zone::picture_y;
    p.text("Tempo, key and scale", x0, top + 3, pw, 18, plain(colour::text, type::list, Weight::SemiBold));
    p.text("Every sequence starts on these and can change its own.", x0, top + 21, pw, 14, plain(colour::sec, type::small));

    // Two octaves from C: the scale's white keys tinted and named, its root filled; then the black keys over them.
    static const unsigned whites[] {0, 2, 4, 5, 7, 9, 11};
    const float kw = pw / 14, ky = top + 44, kh = 64, bkw = 13, bkh = 38;
    for (unsigned n = 0; n < 14; ++n) {
        const unsigned pc = whites[n % 7];
        const float x = x0 + n * kw;
        const bool on = in_scale(pc), is_root = pc == root;
        p.fill(x + 0.5f, ky, kw - 1, kh, is_root ? c : on ? c.withAlpha(0.24f) : colour::surf, 2);
        if (on) p.text(note_letter(pc), x, ky + kh - 16, kw, 14, plain(is_root ? colour::bg : colour::text, type::small, Weight::SemiBold),
                       juce::Justification::centred);
    }
    for (unsigned n = 0; n < 14; ++n) {
        const unsigned pc = whites[n % 7];
        if (pc == 4 || pc == 11) continue; // no black key after E or B
        const unsigned black = pc + 1;
        const float x = x0 + (n + 1) * kw - bkw / 2;
        p.fill(x - 1, ky - 0.5f, bkw + 2, bkh + 1.5f, colour::bg, 2);
        p.fill(x, ky, bkw, bkh, black == root ? c : in_scale(black) ? c.withAlpha(0.7f) : colour::sec, 2);
    }
    // What the pads play: the scale's notes from the root.
    juce::String notes;
    for (unsigned step = 0; step < 12; ++step)
        if ((mask >> step) & 1u) notes += juce::String("  ") + note_letter((root + step) % 12);
    p.text("The pads play" + notes, x0, ky + kh + 6, pw, 14, plain(colour::sec, type::small, Weight::Medium));
}

// The wheel: the tempo by a tenth, as on the Tempo page (K1 by a whole BPM).
void wheel(Context& c, int delta) {
    c.ui.new_sheet.tempo = uint16_t(std::clamp(int(c.ui.new_sheet.tempo) + delta, 300, 3000));
}

void soft(Context& c, int key) {
    if (key == 0) { c.back(); return; } // CANCEL: the page the question was asked on, nothing made
    if (key != 2) return;
    const auto sheet = c.ui.new_sheet; // START
    c.back(); // first off the sheet, so the new project's track types come back to the Project page
    c.start_new_project_at(sheet.kit, sheet.tempo, sheet.root, sheet.scale);
}

void nothing(Context&, unsigned, uint8_t, bool) {}
void no_nudge(Context&, int) {}
} // namespace

const PageSpec new_project_page {draw, nothing, wheel, no_push, soft, no_nudge};

} // namespace melodee
