// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// GENERATE (Found OS 0.9, Worn PK 2026-11-28; the mockup's screen 2, mockups/generate): a Generate kit's groove, the
// page a SAMPLE tap opens on a kit whose layout is Generate (from any page; a second tap stays). Over its two bars,
// four lanes, KICK, SNARE, HATS and GHOSTS, each hit as Generate plays it now (its takes, densities and Feel's timing)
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
// + held, the wheel Feel, its card alone; - held, the Ghosts take, its card alone (as Render's Deviation and Humanize on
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
constexpr float lane_x = 64, lane_w = zone::width - zone::pad - lane_x, lane_top = zone::picture_y + 34, lane_h = 22, lane_gap = 4;
constexpr float step_w = lane_w / 32;

// A drum's color: the track's three knob shades for Kick, Snare and Hats, the mid tone for Ghosts.
juce::Colour drum_colour(const Snapshot& s, unsigned drum) { return drum < 3 ? knob_shade(s.ui.track, drum) : colour::mid; }

void draw(Paint& p, const Snapshot& s) {
    const auto& track = s.track();
    const auto& g = s.generate;
    const auto c = colour_of(s);
    const unsigned here = track.pattern % pattern_count;
    const bool printed = track.generate.printed.test(here);
    Header h = header_of(s);
    h.left.push_back(chip("GENERATE", c));
    h.left.push_back(pill(generate_feel_word(track.generate.stop)));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, SoftKeys {{"GROOVE", "KIT", "PRINT"}, 0, c}, h);

    // The title row: the number, the name, and LIVE, PRINTED or OFF at the right.
    const float top = zone::picture_y, px = zone::pad, pw = zone::width - 2 * zone::pad;
    const auto number_style = plain(c, type::value, Weight::Medium);
    const juce::String number(int(track.generate.groove) + 1);
    const float nw = p.width(number, number_style);
    p.text(number, px + 4, top + 3, nw + 1, 28, number_style);
    // Found OS 0.10.3: off with notes in this sequence PRINTED, off with none OFF.
    const juce::String right = printed ? juce::String(s.sketches[s.ui.track % track_count][here].notes ? "PRINTED" : "OFF")
                                       : juce::String::fromUTF8("LIVE \xc2\xb7 2 BARS");
    const auto right_style = caps_text(colour::mid);
    const float rw = p.width(right, right_style);
    p.text(right, zone::width - zone::pad - rw - 1, top + 3, rw + 1, 28, right_style);
    if (g.shown) {
        const juce::String name = juce::String::fromUTF8(g.name.data());
        const float x = px + 4 + nw + 8, w = pw - 8 - nw - 8 - rw - 8;
        p.text(name, x, top + 3, w, 28, p.fit(name, plain(printed ? colour::mid : colour::text, type::title, Weight::SemiBold), w, type::floor));
    }

    // The lanes: their grounds, a beat a cell of four 16ths, the bar line a gap.
    for (unsigned d = 0; d < 4; ++d) {
        const float y = lane_top + d * (lane_h + lane_gap);
        p.text(generate_drum_name(d), px, y, lane_x - px - 4, lane_h, caps_text(drum_colour(s, d)));
        for (unsigned beat = 0; beat < 8; ++beat) {
            const float x = lane_x + beat * 4 * step_w + (beat == 4 ? 1.5f : 0);
            p.fill(x, y, 4 * step_w - (beat == 3 ? 1.5f : 0.5f), lane_h, beat % 2 == 0 ? colour::surf : colour::quiet, 2);
        }
    }
    // The hits as Generate plays them now, where Feel puts them, as tall as they are loud; printed: quieter, the
    // pattern's notes play them now.
    for (unsigned k = 0; k < g.count && g.shown; ++k) {
        const auto& hit = g.hits[k];
        const unsigned d = hit.drum % 4;
        const float y = lane_top + d * (lane_h + lane_gap);
        const float hh = hit.level == 1 ? 7 : hit.level == 2 ? 14 : lane_h;
        const float x = lane_x + hit.at * 4 * step_w + 1 + (hit.at >= 4 ? 1.5f : 0);
        const auto ink = drum_colour(s, d);
        p.fill(x, y + lane_h - hh, step_w - 2.5f, hh, printed ? ink.withAlpha(0.45f) : ink, 1);
    }
    if (g.clock >= 0 && !printed) { // the playhead, on the track's clock
        const float x = lane_x + std::clamp(g.clock, 0.0f, float(generate_loop)) / float(generate_loop) * lane_w;
        p.fill(x - 0.5f, lane_top - 2, 1, 4 * lane_h + 3 * lane_gap + 4, colour::text.withAlpha(0.7f));
    }
}

void wheel(Context& c, int delta) { c.generate_wheel(delta); }
void soft(Context& c, int key) {
    if (!generate_pads(c.track())) return;
    switch (key) {
    case 0: c.generate_live(); break; // GROOVE: here already; Generate on or off in the sequence in hand (Found OS 0.10.3)
    case 1: stage_go(c.ui, 0, 0); c.open(PageId::Stage); break; // KIT: the kit's own Stage, TRIM (a SAMPLE tap comes back)
    case 2: c.generate_print(); break;
    default: break;
    }
}
void bank(Context& c, int way) { c.track().bank = uint8_t((c.track().bank + sampler_banks + way) % sampler_banks); } // as the kit's Pads
} // namespace

const PageSpec generate_page {draw, play_pad, wheel, no_push, soft, bank};

} // namespace melodee
