// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// PAD FX (Pad FX; parity phase 7b, as on the MPC). Found OS 0.9.2 (Worn PK, 2026-11-29; the Pad FX mockup's picks,
//   all accepted): two banks of twelve punch-ins, TIME and TONE (Pad Bank or Minus / Plus; a new project opens on
//   TIME), on pads 1-12 by job, the top row (13-16) dark; the header names the bank after the PAD FX chip. Hold pads
//   to punch, up to four at once; a fifth bypasses the one engaged first until a newer one lets go. Pad pressure
//   never touches a punch-in (settled 2026-11-29): K3 alone is its amount. B1 LATCH keeps the punch pressed last
//   on (B1 again on it lets go; Push does the same). B2 aims them at the master or the selected track. Shift + B3
//   QUANTIZE (on at first): while playing, a punch-in starts on the next 16th; off, at once, the header's magnet
//   saying OFF. Each lets go its own way: Echo, Delay and Reverb ring on, the rest are back at once. K1-K3 are the
//   punch-in in hand's own (pressed last, held or not; the wheel picks another without playing it), the amount on
//   K3 (MIX; SEND on Echo, Delay and Reverb, WEAR on Cassette; Tape stop has none), kept in the project for each one, and a
//   kept punch keeps what it played with. Round 2, pad-fx C "punches you can keep": over the
//   named pads, the bar the selected track's pattern is in, a row per punch
//   (named at its left, and its pad in its colour), each drawn where it
//   sounds in the pass it is played. The punches of one pass are a take; a
//   punch in a later pass begins a new one. Until B3 KEEP only the live
//   punches sound (its LED lit while a take waits); KEEP lays the take in
//   the pattern, looping with it like Motion (drawn quieter), quiet while a
//   live punch sounds; Erase + KEEP takes them out.
//
// Found OS 0.9 (Worn PK, 2026-11-28; the mockup's screen 5): on a Generate kit the first bank is GENERATE, Generate's
//   punch-ins where Generate for MPC 1.3 has them (A01 Hold, A02 Drop, A03 Cut, A05 Half-time, A06 and A07 the
//   Repeats, A09 to A11 the Fills, A12 Strip, A13 to A16 the Rolls and Flam; A04 and A08 dark), held to play, as
//   while PAD FX is held on such a kit (pages/overlays.cpp draws draw_generate_punch_sheet() then, Found OS 0.9.1, the
//   pads alone and larger). They have no settings: no cards.
//   KEEP records them into the pattern like any punch, and they play with it while Generate plays it live.
#include "melodee/engine/pad_fx_info.h"
#include "melodee/engine/punch.h"
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/pages/sampler_common.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/generate_source.h"
#include "melodee/shell/pad_context.h"
#include "melodee/model/scales.h"
#include "melodee/ui/widgets.h"
#include <algorithm>
#include <cstdio>
#include <vector>

namespace melodee {
namespace {
using namespace ui;

// ---------- Pad FX ----------
// Found OS 0.9: Pad FX on its GENERATE bank (a Generate kit's first; its pads Generate's punch-ins), or Pad FX held there.
bool generate_bank(const UiState& ui, const Track& track) { return generate_pads(track) && (ui.punch_generate || generate_punch_held(ui, track)); }
// The punch a pad plays on the bank in view (a punch-in: live_punch_base + its pad), -1 none; and a punch's name.
int kind_on(bool generate, unsigned bank, unsigned pad) {
    if (generate) return generate_punch_name(pad) ? int(live_punch_base + pad % 16) : -1;
    return punch_on_pad(bank, pad);
}
juce::String kind_title(int kind) {
    if (is_live_punch(uint8_t(kind))) return generate_punch_name(unsigned(kind - live_punch_base));
    return punch_title(PunchKind(unsigned(kind) % punch_count));
}
// What the bar draws of a pattern's kept punches: Generate's punch-ins and Pad FX's 24. Found OS 0.9.2: one of a kind
// no longer on the banks (an older project's) stays in the pattern but is not played, so it is not drawn either.
bool drawn_kept(uint8_t kind) { return is_live_punch(kind) || pad_fx_slot(kind) >= 0; }

// A punch in the bar drawn (pad-fx C): where it sounds, in the pattern's ticks, and whether the pattern keeps it.
struct BarPunch { uint32_t tick = 0, length = 0; uint8_t kind = 0; bool kept = false; };

} // namespace

// The page's header: the PAD FX chip (header_of(), shell/pad_job.h), then the bank's name (Found OS 0.9.2: the page
// no longer adds a PAD FX pill of its own, which left no room for the name: two chips at most on the left).
Header pad_fx_header(const Snapshot& s) {
    const bool master = s.project.punch_target == 0, gen = generate_bank(s.ui, s.track());
    Header h = header_of(s);
    h.left.push_back(pill(gen ? "Frank" : punch_bank_name(s.project.pad_fx_bank)));
    // Shift + B3 quantize off: the magnet says OFF (as Patterns' Rec Quantize), on the right (two chips at most on the left).
    if (!s.project.punch_quantize) h.right.push_back(pill(Icon::Magnet, "OFF", colour::dim));
    if (master && !gen) h.right.push_back(pill("MASTER", colour::text));
    else h.right.push_back(tag_of(s, s.ui.track));
    return h;
}

namespace {
void punch_draw(Paint& p, const Snapshot& s) {
    bool master = s.project.punch_target == 0;
    juce::Colour c = master ? colour::text : colour_of(s);
    unsigned bank = s.project.pad_fx_bank % punch_banks;
    const bool gen = generate_bank(s.ui, s.track());
    if (gen) c = colour_of(s); // Generate's punch-ins are the track's
    int selected = gen ? -1 : punch_in_hand(s.project, s.ui), at = selected >= 0 ? s.ui.engaged_at(selected) : -1;
    bool latched = at >= 0 && s.ui.engaged[size_t(at)].latched;
    Header h = pad_fx_header(s);
    // The pattern the selected track plays, where it is, and the take waiting for KEEP (pad-fx C): its punches as the
    // pattern's ticks at the track's speed. Until KEEP only the live punches sound, and the bar draws the take only in
    // the pass it is played; the key's LED says one waits.
    const auto& pattern = s.pattern;
    uint32_t length = std::max<uint32_t>(pattern.length, 1), bar = std::max(1u, s.project.bar_ticks());
    int pos = s.playing ? s.positions[s.ui.track % track_count] : -1;
    uint32_t b0 = pos >= 0 ? uint32_t(pos) / bar * bar : 0;
    Speed sp = speed_of(s.track().speed);
    auto written = [&](uint64_t ticks) { return ticks * sp.num / sp.den; };
    std::array<PunchSpan, UiState::span_capacity> spans;
    for (unsigned k = 0; k < s.ui.span_count; ++k) {
        spans[k] = s.ui.spans[k];
        spans[k].from = written(spans[k].from);
        if (spans[k].until) spans[k].until = written(spans[k].until);
    }
    bool waiting = pos >= 0 && !heard_punches(spans.data(), s.ui.span_count, written(s.ticks), uint32_t(pos), length).empty();
    SoftKeys keys {{"LATCH", master && !gen ? "MASTER" : "TRACK", "KEEP"}, -1, c};
    keys.toggles = 1 | 4;
    keys.lit = uint8_t((latched ? 1 : 0) | (waiting ? 4 : 0));
    keys.glyphs = {Icon::None, Icon::None, Icon::Check};
    if (s.ui.shift && !gen) { // Shift + B3: quantize, as Flex Beat's B3 (its LED says which; Generate's start on 16ths)
        keys = SoftKeys {{"", "", "QUANTIZE"}, -1, c};
        keys.toggles = 4;
        keys.lit = s.project.punch_quantize ? 4 : 0;
    }
    frame(p, s, keys, h);

    // Across the top, the bar the selected track's pattern is in: what was punched in this pass of it, as it is
    // played, and what the pattern keeps; a row per punch named at the left.
    std::vector<BarPunch> all;
    for (const auto& e : pattern.punches) if (drawn_kept(e.kind)) all.push_back({e.tick, e.length, e.kind, true});
    if (pos >= 0 && s.ui.span_count) {
        uint64_t pass = written(s.ticks) >= uint32_t(pos) ? written(s.ticks) - uint32_t(pos) : 0; // where this pass began
        unsigned live = 0;
        for (unsigned k = 0; k < s.ui.span_count; ++k) {
            if (spans[k].until && spans[k].until <= pass) continue; // a pass ago: not drawn again until it is kept
            spans[live] = spans[k];
            spans[live].from = std::max(spans[live].from, pass);
            ++live;
        }
        for (const auto& e : heard_punches(spans.data(), live, written(s.ticks), uint32_t(pos), length))
            all.push_back({e.tick, e.length, e.kind, false});
    }
    // Each one's part in this bar, as it sounds: up to the pattern's end at most (one held across the loop point is
    // two, the second from the start).
    struct Piece { float from, to; uint8_t kind; bool kept; };
    std::vector<Piece> pieces;
    for (const auto& e : all) {
        uint64_t from = std::max<uint64_t>(e.tick, b0), to = std::min<uint64_t>({uint64_t(e.tick) + e.length, uint64_t(length), uint64_t(b0) + bar});
        if (to > from) pieces.push_back({float(from - b0) / bar, float(to - b0) / bar, e.kind, e.kept});
    }
    std::stable_sort(pieces.begin(), pieces.end(), [](const Piece& x, const Piece& y) { return x.from < y.from; });
    std::vector<uint8_t> rows; // a row per punch, as they come in the bar, four at most
    for (const auto& piece : pieces)
        if (std::find(rows.begin(), rows.end(), piece.kind) == rows.end() && rows.size() < 4) rows.push_back(piece.kind);
    auto row_of = [&](int kind) { auto it = std::find(rows.begin(), rows.end(), uint8_t(kind)); return it == rows.end() ? -1 : int(it - rows.begin()); };

    // The name column (pages.h pad_fx_name_column, Found OS 0.9.2: 72 px, so "Sweep down" is drawn as written).
    constexpr float sx = zone::pad, sy = zone::picture_y + 3, sw = zone::width - 2 * zone::pad, sh = 50, lw = pad_fx_name_column;
    constexpr float bx = sx + lw, bw = sw - lw;
    p.fill(bx, sy, bw, sh, colour::quiet, 3);
    unsigned beats = std::max(1u, bar / std::max(1u, s.project.beat_ticks()));
    for (unsigned k = 1; k < beats; ++k) p.fill(bx + bw * k / beats - 0.75f, sy, 1.5f, sh, colour::bg);
    if (b0 + bar > length) { float end = bx + bw * float(length - b0) / bar; p.fill(end, sy, bx + bw - end, sh, colour::bg.withAlpha(0.5f), 3); } // past the end
    float rh = sh / float(std::max<size_t>(3, rows.size())), span_h = std::max(6.0f, rh - 7);
    juce::StringArray row_names; // one case for the rows
    for (size_t r = 0; r < rows.size(); ++r) row_names.add(kind_title(rows[r]));
    bool row_capitals = cells_in_capitals(p, row_names, plain(colour::text, type::small, Weight::SemiBold), lw - 6);
    for (size_t r = 0; r < rows.size(); ++r) {
        auto style = plain(knob_shade(s.ui.track, unsigned(r)), type::small, Weight::SemiBold);
        juce::String name = cell_name(row_names[int(r)], row_capitals);
        p.text(name, sx, sy + r * rh, lw - 6, rh, p.fit(name, style, lw - 6, type::floor));
    }
    for (const auto& piece : pieces) {
        int row = row_of(piece.kind);
        if (row < 0) continue;
        auto shade = knob_shade(s.ui.track, unsigned(row));
        float x = bx + piece.from * bw, pw = std::max(3.0f, (piece.to - piece.from) * bw - 2), y = sy + row * rh + (rh - span_h) / 2;
        p.fill(x + 1, y, pw, span_h, piece.kept ? shade.withAlpha(0.45f) : shade, 3); // kept with the pattern: quieter
    }
    if (pos >= 0) p.fill(bx + bw * float(uint32_t(pos) - b0) / bar - 0.5f, sy, 1, sh, colour::text.withAlpha(0.7f)); // the playhead

    // Below, the pads as they sit on the MPC: each punch by name, in its row's colour while it is in the bar; the
    // ones sounding lit, the ones waiting raised, a latched one underlined, the one in hand ringed. Erase held: the
    // ones the pattern keeps red (Erase + pad takes them out), the rest dim.
    constexpr float pitch_w = zone::width / 4, pitch_h = 21, gy = zone::knobs_y - 4 * pitch_h, ch = pitch_h - 1, cw = pitch_w - 1;
    static_assert(gy > sy + sh + 1, "the bar ends over the pads");
    p.across(0, gy - 1, zone::width);
    grid_lines(p, 0, gy, pitch_w, pitch_h);
    juce::StringArray pad_names; // one case for the sixteen
    for (unsigned n = 0; n < 16; ++n) if (kind_on(gen, bank, n) >= 0) pad_names.add(kind_title(kind_on(gen, bank, n)));
    bool pad_capitals = cells_in_capitals(p, pad_names, plain(colour::text, type::small, Weight::SemiBold), cw - 8);
    for (unsigned n = 0; n < 16; ++n) {
        int kind = kind_on(gen, bank, n);
        float x = (n % 4) * pitch_w, y = gy + (3 - n / 4) * pitch_h;
        if (kind < 0) { p.fill(x, y, cw, ch, colour::quiet, 3); continue; }
        int e = gen ? -1 : s.ui.engaged_at(kind), row = row_of(kind);
        bool on = gen ? bool(s.ui.generate_held >> n & 1) : s.ui.punch_sounding(kind), waiting = e >= 0 && !on, latch = e >= 0 && s.ui.engaged[size_t(e)].latched;
        p.fill(x, y, cw, ch, on ? c : waiting ? colour::raised : colour::surf, 3);
        if (kind == selected || (gen && on)) { // Generate's: held, ringed (the mockup's); a lit one's ring sits inside its fill
            const float in = on ? 2 : 0;
            p.ring(x + in, y + in, cw - 2 * in, ch - 2 * in, on ? colour::bg : c, 3, 1);
        }
        if (latch) p.fill(x + 5, y + ch - 3, cw - 10, 1.5f, on ? colour::bg : c, 0.75f);
        bool kept = std::any_of(pattern.punches.begin(), pattern.punches.end(), [&](const PatternPunch& k) { return k.kind == uint8_t(kind); });
        auto ink = s.ui.erase ? (kept ? colour::rec : colour::dim) : on ? colour::bg : row >= 0 ? knob_shade(s.ui.track, unsigned(row)) : colour::text;
        auto style = plain(ink, type::small, Weight::SemiBold);
        juce::String name = cell_name(kind_title(kind), pad_capitals);
        p.text(name, x + 5, y - 0.5f, cw - 8, ch, p.fit(name, style, cw - 8, type::floor));
    }
    if (gen) no_pots(p); // Frank's punch-ins have no settings
}

} // namespace

// Found OS 0.9.1 (Worn PK, 2026-11-28, of the punch-ins under held PAD FX: "I'd like it if they took up more screen
// space"): while PAD FX is held on a Generate kit, the sixteen pads alone fill the screen below the header, the picture
// and the card strip both (the punch-ins have no settings), each in two lines, its name and its option as Generate for
// MPC 1.3 names them (generate_punch_words()); A04 and A08 dark. A held one lit and ringed, Erase's kept ones red, as on
// the tapped page, which keeps its bar and grid. B1-B3 are the page's beneath, not the sheet's: their row is blank.
void draw_generate_punch_sheet(ui::Paint& p, const Snapshot& s) {
    using namespace ui;
    const juce::Colour c = colour_of(s);
    Header h = header_of(s); // the PAD FX chip (shell/pad_job.h)
    h.left.push_back(pill("Frank"));
    if (!s.project.punch_quantize) h.right.push_back(pill(Icon::Magnet, "OFF", colour::dim));
    h.right.push_back(tag_of(s, s.ui.track));
    frame_keys(p, s, SoftKeys {{"", "", ""}, -1, c});
    ui::header(p, h);
    p.fill(0, zone::picture_y, zone::width, zone::height - zone::picture_y, colour::bg);
    constexpr float pitch_w = zone::width / 4, pitch_h = (zone::height - zone::picture_y) / 4, gy = zone::picture_y, cw = pitch_w - 1, ch = pitch_h - 1;
    grid_lines(p, 0, gy, pitch_w, pitch_h);
    const auto& pattern = s.pattern;
    for (unsigned n = 0; n < 16; ++n) {
        const auto words = generate_punch_words(n);
        const float x = (n % 4) * pitch_w, y = gy + (3 - n / 4) * pitch_h;
        if (!words.name) { p.fill(x, y, cw, ch, colour::quiet, 3); continue; }
        const int kind = int(live_punch_base + n);
        const bool on = s.ui.generate_held >> n & 1;
        const bool kept = std::any_of(pattern.punches.begin(), pattern.punches.end(), [&](const PatternPunch& k) { return k.kind == uint8_t(kind); });
        p.fill(x, y, cw, ch, on ? c : colour::surf, 3);
        if (on) p.ring(x, y, cw, ch, colour::bg, 3, 1.5f);
        const auto ink = s.ui.erase ? (kept ? colour::rec : colour::dim) : on ? colour::bg : colour::text;
        const auto soft = s.ui.erase ? ink : on ? colour::bg : colour::sec;
        const juce::String name(words.name), option(words.option);
        const auto name_style = plain(ink, type::body, Weight::SemiBold), option_style = plain(soft, type::small);
        const float tw = cw - 10;
        if (option.isEmpty()) {
            p.text(name, x + 5, y, tw, ch, p.fit(name, name_style, tw, type::floor));
            continue;
        }
        const float top_y = y + (ch - 30) / 2;
        p.text(name, x + 5, top_y, tw, 16, p.fit(name, name_style, tw, type::floor));
        p.text(option, x + 5, top_y + 16, tw, 14, p.fit(option, option_style, tw, type::floor));
    }
}

namespace {
void punch_pad(Context& c, unsigned pad, uint8_t, bool down) {
    if (down && c.ui.erase) { c.erase_kept_punch(pad); return; } // Erase + pad: its kept punches go (a release still lets go)
    if (generate_bank(c.ui, c.track())) { c.generate_punch(pad, down); return; } // Found OS 0.9: a punch-in
    c.punch_pad(pad, down);
}
void punch_soft(Context& c, int key) {
    if (c.ui.shift) { // Shift + B3: quantize on or off; B1 and B2 have no Shift job
        c.ui.shift_used = true;
        if (key == 2) c.toggle_punch_quantize();
        return;
    }
    const bool gen = generate_bank(c.ui, c.track());
    if (key == 0) { if (gen) c.notice("Frank: A01 Hold latches"); else c.latch_punch(); return; }
    if (key == 1) { if (!gen) c.set_punch_target(c.project.punch_target ? 0 : 1); return; } // Generate's are the track's
    if (c.ui.erase) { // Erase + KEEP: the kept punches go, once B3 says so
        c.ui.erase_used = true;
        if (!c.pattern().punches.empty()) ask(c, UiState::Ask::ErasePunches, 0);
        return;
    }
    c.keep_punches(); // KEEP (pad-fx C)
}
void punch_bank(Context& c, int way) { c.step_punch_bank(way); }
// Found OS 0.9.2: the wheel picks the punch-in whose cards show, without playing it (none on GENERATE's).
void punch_wheel(Context& c, int delta) { if (!generate_bank(c.ui, c.track())) c.punch_wheel(delta); }

} // namespace

const PageSpec punch_page {punch_draw, punch_pad, punch_wheel, [](Context& c) { if (!generate_bank(c.ui, c.track())) c.latch_punch(); }, punch_soft, punch_bank};

} // namespace melodee
