// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// GENERATE (Found OS 0.9, Worn PK 2026-11-28; the mockup's screen 2, mockups/generate): a Generate kit's groove, the
// page a SAMPLE tap opens on a kit whose layout is Generate (from any page; a second tap stays). Over its two bars,
// four lanes, KICK, SNARE, HATS and GHOSTS, each hit as Generate plays it now (its takes, densities, Feel and Timing)
// as tall as it is loud, a beat's cells on one ground and the next's on another, the bar line a gap, and the playhead on
// the track's clock. The title row: the groove's number in the track's color, its name as Generate writes it, and
// LIVE · 2 BARS, or PRINTED where Generate is quiet on this pattern (Found OS 0.10.3: OFF where it holds no notes).
// The header: GENERATE in the track's color, Feel's word in a pill.
//
// Keys B (Worn PK's test line): B1 GROOVE (this page; Generate on or off in the sequence in hand, one undo step, its
// notes staying: Found OS 0.10.3), B2 KIT (the kit's own Stage, TRIM; a SAMPLE tap comes back), B3 PRINT (the groove
// as notes, the pattern printed, one undo step). Option A (the kit's TRIM, PLAY, MIX here, PRINT on SHIFT + B3) is not
// built: it is named in the test steps to weigh.
//
// K1-K3 the Kick, Snare and Hats take; SHIFT their densities. The wheel the Groove (1-100), a new one starting clean;
// + held, the wheel and K1 Feel, K2 TIMING (-40 to +40 ms, every drum but the kick) and B3 JOLT, another groove at
// random (Found OS 1.0, Worn PK, 2027-01-01); - held, the Ghosts take, its card alone (as Render's Deviation and Humanize on
// Keys). A tap of - or + steps the kit's bank, as on the kit's pads. The pads play the kit.
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/generate_source.h"
#include "melodee/shell/stage_map.h"
#include <algorithm>

namespace melodee {
namespace {
using namespace ui;

// The mockup's geometry (mockups/generate/make/gen.swift): the lanes' labels in a column, the two bars from x 64.
// Found OS 0.10.45 (the restyle's mockup): the lanes from edge to edge, a hairline between them and at every beat, the
// stronger one at each bar; a hit 5 px wide on its lane's foot.
constexpr float lane_x = 60, lane_w = zone::width - lane_x, lane_top = zone::picture_y + 38, lane_h = 26;
constexpr float step_w = lane_w / 32;

void draw(Paint& p, const Snapshot& s) {
    const auto& track = s.track();
    const auto& g = s.generate;
    const auto c = colour_of(s);
    const unsigned here = track.pattern % pattern_count;
    const bool printed = track.generate.printed.test(here);
    Header h = header_of(s);
    h.left.push_back(chip("Frank", c));
    h.left.push_back(pill(generate_feel_word(track.generate.stop)));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, SoftKeys {{"GROOVE", "KIT", s.ui.render_nudge > 0 ? "JOLT" : "PRINT"}, 0, c}, h);

    // The title row: the number, the name, and LIVE, PRINTED or OFF at the right.
    const float top = zone::picture_y, px = zone::pad, pw = zone::width - 2 * zone::pad;
    const auto number_style = named(c, 32);
    const juce::String number(int(track.generate.groove) + 1);
    const float nw = p.width(number, number_style);
    p.text(number, px + 2, top + 2, nw + 2, 36, number_style);
    // Found OS 0.10.3: off with notes in this sequence PRINTED, off with none OFF.
    const juce::String right = printed ? juce::String(s.sketches[s.ui.track % track_count][here].notes ? "PRINTED" : "OFF")
                                       : juce::String::fromUTF8("LIVE \xc2\xb7 2 BARS");
    const auto right_style = caps_text(colour::sec);
    const float rw = p.width(right, right_style);
    p.text(right, zone::width - zone::pad - rw - 1, top + 2, rw + 1, 36, right_style);
    if (g.shown) {
        const juce::String name = juce::String::fromUTF8(g.name.data()).replaceCharacter('_', ' '); // as the web's Frank writes it
        const float x = px + 2 + nw + 9, w = pw - 2 - nw - 9 - rw - 8;
        p.text(name, x, top + 2, w, 36, p.fit(name, named(printed ? colour::mid : colour::text, 32), w, type::floor));
    }

    // The lanes: their grounds, a beat a cell of four 16ths, the bar line a gap.
    for (unsigned d = 0; d < 4; ++d) {
        const float y = lane_top + d * lane_h;
        p.across(0, y, zone::width);
        p.text(generate_drum_name(d), px, y + 1, lane_x - px - 2, lane_h - 1, caps_text(drum_ink(d)));
        for (unsigned beat = 0; beat < 8; ++beat) p.down(std::floor(lane_x + beat * 4 * step_w), y + 1, lane_h - 1, beat % 4 != 0);
    }
    p.across(0, lane_top + 4 * lane_h, zone::width);
    // The hits as Generate plays them now, where Feel puts them, as tall as they are loud; printed: quieter, the
    // pattern's notes play them now.
    for (unsigned k = 0; k < g.count && g.shown; ++k) {
        const auto& hit = g.hits[k];
        const unsigned d = hit.drum % 4;
        const float y = lane_top + d * lane_h;
        const float hh = hit.level == 1 ? 7 : hit.level == 2 ? 14 : 22;
        const float x = lane_x + hit.at * 4 * step_w + 2;
        const auto ink = drum_shade(d);
        p.fill(x, y + lane_h - hh, 5, hh, printed ? ink.withAlpha(0.45f) : ink, 1);
    }
    if (g.clock >= 0 && !printed) { // the playhead, on the track's clock
        const float x = lane_x + std::clamp(g.clock, 0.0f, float(generate_loop)) / float(generate_loop) * lane_w;
        p.fill(x - 0.5f, lane_top, 1, 4 * lane_h, colour::text);
    }
}

void wheel(Context& c, int delta) { c.generate_wheel(delta); }
void soft(Context& c, int key) {
    if (!generate_pads(c.track())) return;
    switch (key) {
    case 0: c.generate_live(); break; // GROOVE: here already; Generate on or off in the sequence in hand (Found OS 0.10.3)
    case 1: stage_go(c.ui, 0, 0); c.open(PageId::Stage); break; // KIT: the kit's own Stage, TRIM (a SAMPLE tap comes back)
    case 2: if (c.ui.render_nudge > 0) c.generate_jolt(); else c.generate_print(); break; // Found OS 1.0: + held, JOLT
    default: break;
    }
}
void bank(Context& c, int way) { c.track().bank = uint8_t((c.track().bank + sampler_banks + way) % sampler_banks); } // as the kit's Pads
} // namespace

const PageSpec generate_page {draw, play_pad, wheel, no_push, soft, bank};

} // namespace melodee
