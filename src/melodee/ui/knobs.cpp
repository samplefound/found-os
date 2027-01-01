// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/ui/knobs.h"
#include "melodee/ui/glyphs.h"
#include <algorithm>

namespace melodee::ui {

// The Shift icon: an up arrow 7 px wide, hollow, or filled while Shift is held.
void shift_mark(Paint& p, float x, float y, juce::Colour c, bool filled) {
    juce::Path arrow;
    arrow.startNewSubPath(x + 3.5f, y + 0.5f);
    arrow.lineTo(x + 7, y + 4); arrow.lineTo(x + 5, y + 4); arrow.lineTo(x + 5, y + 7.5f);
    arrow.lineTo(x + 2, y + 7.5f); arrow.lineTo(x + 2, y + 4); arrow.lineTo(x, y + 4);
    arrow.closeSubPath();
    p.g.setColour(c);
    if (filled) p.g.fillPath(arrow);
    else p.g.strokePath(arrow, juce::PathStrokeType(1));
}

void knob_strip(Paint& p, const std::array<KnobCard, 3>& cards, bool over) {
    if (auto* seen = controls_sink()) { // the preview's controls audit: a pot with no job here has no label
        seen->knobs_drawn = true;
        for (size_t k = 0; k < 3; ++k) seen->knobs[k] = cards[k].state == KnobCard::State::Idle ? juce::String() : cards[k].label;
    }
    // Found OS 0.10.45 (Worn PK, 2027-01-01, mpc-dev mockups/found-os-restyle): three columns the width of the screen
    // under a hairline, hairlines between them, each pot's gauge 3 px along the foot; the one in hand is filled. A pot
    // with no job draws nothing, and its column is hatched while another has one.
    constexpr float top = zone::knobs_y, h = zone::knobs_h, gauge_h = 3, inset = 7;
    constexpr std::array<float, 4> edges {0, 107, 213, 320};
    using State = KnobCard::State;
    if (std::all_of(cards.begin(), cards.end(), [](const KnobCard& c) { return c.state == State::Idle; })) return;
    p.across(0, top, zone::width);
    for (size_t n = 0; n < cards.size(); ++n) {
        const auto& c = cards[n];
        const float left = edges[n], x = n ? left + 1 : left, w = edges[n + 1] - x;
        if (over && c.state == State::Idle) continue;
        if (n) p.down(left, top, h);
        p.fill(x, top + 1, w, h - 1, colour::bg);
        if (c.state == State::Idle) { p.nothing(x, top + 1, w, h - 1); continue; }
        if (c.state == State::Turning) {
            p.fill(x, top + 1, w, h - 1, colour::raised);
            p.fill(x, top + 1, w, h - 1, c.track.withAlpha(0x28 / 255.0f));
        } else if (c.focus && c.state == State::Rest) p.fill(x, top + 1, w, h - 1, colour::raised); // the wheel's
        float inner = left + inset, iw = edges[n + 1] - left - 2 * inset + (n == 2 ? 1 : 0);
        float lw = iw - (c.shift ? 9 : 0) - (c.knob_fx ? 12 : 0) - (c.fader ? 12 : 0);
        // A plug-in's own name: capitals where they fit, else mixed case (narrower, as on Stage), else mixed case over
        // two lines with the value a size smaller beneath, so no name is cut.
        const auto ink = c.ink.isTransparent() ? c.shade : c.ink;
        auto mixed = plain(ink, type::small, Weight::SemiBold);
        juce::StringArray two;
        if (c.label_mixed.isNotEmpty() && p.width(c.label, caps_text(ink)) > lw && p.width(c.label_mixed, mixed) > lw) {
            auto style = mixed;
            two = p.wrap(c.label_mixed, style, lw, 2);
        }
        if (two.size() == 2) {
            p.text(two[0], inner, top + 3, lw, 12, mixed);
            p.text(two[1], inner, top + 15, lw, 12, mixed);
        } else if (c.label_mixed.isNotEmpty() && p.width(c.label, caps_text(ink)) > lw) {
            p.text(c.label_mixed, inner, top + 4, lw, 13, mixed);
        } else {
            p.text(c.label, inner, top + 4, lw, 13, caps_text(ink));
        }
        if (c.shift) shift_mark(p, x + w - 12, top + 5, c.shift == 2 ? c.shade : colour::mid, c.shift == 2);
        if (c.knob_fx) icon(p, Icon::Knob, x + w - (c.shift ? 24 : 15), top + 4, 10, colour::text, 1.4f);
        if (c.fader) // left of the Shift icon and the knob glyph; mid until the fader reaches the value (takeover)
            icon(p, Icon::Fader, x + w - 15 - (c.shift ? 9 : 0) - (c.knob_fx ? 12 : 0), top + 4, 10,
                 c.state == State::Pickup ? colour::mid : c.shade, 1.4f);
        bool low = two.size() == 2; // under a two-line name the value sits lower and a size smaller
        auto value = plain(c.state == State::Pickup ? colour::dim : colour::text, low ? type::list : type::value, Weight::Medium);
        auto unit = plain(colour::mid, type::body);
        float room = iw - (c.unit.isNotEmpty() ? p.width(c.unit, unit) + 3 : 0.0f);
        auto shown = p.fit(c.value, value, room, type::floor); // a long name shrinks to fit
        float vw = p.text(c.value, inner, low ? top + 27 : top + 19, room, low ? 18 : 26, shown);
        if (c.unit.isNotEmpty())
            p.text(c.unit, inner + vw + 3, low ? top + 28 : top + 22, iw - vw - 3, low ? 17 : 24, unit);
        // The gauge: the column's foot, the value filled in the knob's shade.
        float gy = top + h - gauge_h - (place_at_foot ? 3 : 0), fill = std::clamp(c.fill, 0.0f, 1.0f);
        p.fill(x, gy, w, gauge_h, colour::line);
        if (c.bipolar) {
            float from = std::min(0.5f, fill), to = std::max(0.5f, fill);
            if (to > from) p.fill(x + from * w, gy, (to - from) * w, gauge_h, c.shade, 1);
            p.fill(x + std::floor(w / 2), gy - 2, 1, gauge_h + 2, colour::mid);
        } else if (fill > 0) {
            p.fill(x, gy, fill * w, gauge_h, c.shade, 1);
        }
        if (c.state == State::Pickup && c.pot >= 0) { // where the pot stands until it reaches the value
            float cx = std::clamp(std::round(x + std::clamp(c.pot, 0.0f, 1.0f) * w), x + 1, x + w - 2);
            p.fill(cx - 2, gy - 4, 5, gauge_h + 4, colour::bg);
            p.fill(cx - 1, gy - 3, 3, gauge_h + 3, colour::text);
        }
        if (c.frozen) { // freeze plan F2c: held by a print; turning it asks to unfreeze first
            p.fill(x, top + 1, w, h - 1, colour::bg.withAlpha(0.55f));
            icon(p, Icon::Snow, x + w - 16 - (c.shift ? 10 : 0), top + 4.5f, 10, colour::ice, 1.4f);
        }
    }
}

} // namespace melodee::ui
