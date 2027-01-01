// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/ui/widgets.h"
#include "melodee/ui/mixed_case.h"
#include <algorithm>
#include <cmath>

namespace melodee::ui {

float page_dots(Paint& p, float x, float cy, int count, int at, juce::Colour c, bool right) {
    float total = 0;
    for (int n = 0; n < count; ++n) total += (n == at ? 7 : 3) + (n ? 2.5f : 0);
    float cursor = right ? x - total : x;
    for (int n = 0; n < count; ++n) {
        float w = n == at ? 7 : 3;
        p.fill(cursor, cy - 1.5f, w, 3, n == at ? c : colour::line, 1.5f);
        cursor += w + 2.5f;
    }
    return total;
}

void grid_lines(Paint& p, float x, float y, float w, float h, unsigned columns, unsigned rows, bool closed) {
    for (unsigned n = 1; n < columns + (closed ? 1u : 0u); ++n) p.down(x + n * w - 1, y, rows * h);
    for (unsigned n = 1; n < rows; ++n) p.across(x, y + n * h - 1, columns * w);
    p.across(x, y + rows * h, columns * w); // where the knob strip's own line runs, when there is one
}

void no_pots(Paint& p) {
    p.across(0, zone::knobs_y, zone::width);
    p.nothing(0, zone::knobs_y + 1, zone::width, zone::knobs_h - 1);
}

// A word written in capitals as a title says it: "SAVE AS" is "Save As".
juce::String titled(const juce::String& word) { return juce::String::fromUTF8(mixed_case(word.toStdString()).c_str()); }

void list_row(Paint& p, float x, float y, float w, const ListRow& row) {
    p.across(x, y + list_row_h, w, true); // Found OS 0.10.45: a hairline under each row, in the pixel between two
    if (row.current) {
        p.fill(x, y, w, list_row_h, colour::raised, 4);
        if (row.played >= 0) { // inside the row: the part heard, then its head
            float to = w * std::clamp(row.played, 0.0f, 1.0f);
            p.g.saveState();
            p.g.reduceClipRegion(juce::Rectangle<int>(int(x), int(y), int(std::lround(to)), int(list_row_h)));
            p.fill(x, y, w, list_row_h, row.accent.withAlpha(0.2f * std::clamp(row.played_wake, 0.0f, 1.0f)), 4);
            p.g.restoreState();
            if (row.played_head > 0)
                p.fill(std::clamp(x + to - 1, x, x + w - 1.5f), y, 1.5f, list_row_h, colour::text.withAlpha(0.8f * std::min(1.0f, row.played_head)));
        }
        p.fill(x, y, 3, list_row_h, row.accent, 1);
    }
    auto number = plain(colour::dim, type::small, Weight::Medium);
    float nx = x + 9, nw = row.number.isEmpty() ? 0 : std::max(16.0f, p.width(row.number, number));
    p.text(row.number, nx, y, nw, list_row_h, number);
    float cy = y + list_row_h / 2, right = x + w - 7;
    if (row.badge.isNotEmpty()) { // a track's number on its colour
        auto style = plain(colour::bg, type::small, Weight::SemiBold);
        float bw = std::max(15.0f, p.width(row.badge, style) + 8);
        p.fill(right - bw, cy - 7.5f, bw, 15, row.dim ? row.accent.withAlpha(0.45f) : row.accent, 3);
        p.text(row.badge, right - bw, cy - 7.5f, bw, 15, style, juce::Justification::centred);
        right -= bw + 6;
    }
    if (row.starred) { star(p, right - 5.5f, cy, 5.5f, row.accent); right -= 19; }
    if (row.chevron) { icon(p, Icon::ChevronRight, right - 10, cy - 5, 10, colour::dim, 1.6f); right -= 14; }
    if (row.fact.isNotEmpty()) {
        auto style = plain(row.dim ? colour::dim : row.current ? colour::sec : colour::mid, type::small, Weight::SemiBold);
        float fw = p.width(row.fact, style);
        p.text(row.fact, right - fw, y, fw + 1, list_row_h, style);
        right -= fw + 6;
    }
    if (row.chip.isNotEmpty()) { // a word on a light chip
        auto style = caps_text(colour::bg);
        float cw = p.width(row.chip, style) + 10;
        p.fill(right - cw, cy - 7.5f, cw, 15, colour::text, 3);
        p.text(row.chip, right - cw, cy - 7.5f, cw, 15, style, juce::Justification::centred);
        right -= cw + 6;
    }
    if (row.fact_icon != Icon::None) { icon(p, row.fact_icon, right - 12, cy - 6, 12, row.accent, 1.6f); right -= 18; }
    if (row.pad.isNotEmpty()) { // the pad it is on: a raised chip with the pads glyph
        auto style = caps_text(row.accent);
        float cw = 4 + 10 + 3 + p.width(row.pad, style) + 5;
        p.fill(right - cw, cy - 7.5f, cw, 15, colour::raised, 3);
        icon(p, Icon::Pads, right - cw + 4, cy - 5, 10, row.accent, 1.5f);
        p.text(row.pad, right - cw + 17, cy - 7.5f, cw - 17, 15, style);
        right -= cw + 6;
    }
    if (row.tag_lead.isNotEmpty()) { // "1.2 / 3.1 s": the lead in the accent, the rest in mid
        auto lead = plain(row.accent, type::small, Weight::SemiBold), rest = plain(colour::mid, type::small, Weight::SemiBold);
        float lw = p.width(row.tag_lead, lead), tw = p.width(row.tag, rest);
        p.text(row.tag, right - tw, y, tw + 1, list_row_h, rest);
        p.text(row.tag_lead, right - tw - lw, y, lw + 1, list_row_h, lead);
        right -= lw + tw + 8;
    } else if (row.tag.isNotEmpty()) {
        auto style = caps_text(row.accent);
        float tw = p.width(row.tag, style);
        p.text(row.tag, right - tw, y, tw + 1, list_row_h, style);
        right -= tw + 8;
    }
    float name_x = nx + (nw > 0 ? nw + 6 : 0);
    if (row.icon != Icon::None) {
        icon(p, row.icon, name_x, cy - 6, 12, row.current ? row.accent : row.dim ? colour::dim : colour::mid, 1.4f);
        name_x += 18;
    }
    auto name = plain(row.current ? colour::text : row.dim ? colour::dim : colour::sec, type::list, row.current ? Weight::Medium : Weight::Regular);
    p.text(row.name, name_x, y, right - name_x, list_row_h, p.fit(row.name, name, right - name_x, type::floor));
}

void gauge(Paint& p, float x, float y, float w, float fill, juce::Colour c, float thickness) {
    p.fill(x, y, w, thickness, colour::line, thickness / 2);
    fill = std::clamp(fill, 0.0f, 1.0f);
    if (fill > 0) p.fill(x, y, w * fill, thickness, c, thickness / 2);
}

void sheet(Paint& p, const Sheet& s) {
    // A card 260 wide, centred over the picture, the body wrapping to three lines.
    constexpr float w = 260, x = (zone::width - w) / 2, pad = 12;
    auto body = plain(colour::sec, type::body);
    auto title = named(colour::text, type::title + 4);
    float line = body.size * 1.25f, text_w = w - 2 * pad;
    // The body wraps at the card's width, never cut: past three lines the
    // audit hears of it.
    auto body_font = font(body.size, body.weight);
    juce::GlyphArrangement wrapped;
    wrapped.addJustifiedText(body_font, s.body, 0, body_font.getAscent(), text_w, juce::Justification::topLeft,
                             line - body_font.getHeight());
    float body_h = wrapped.getNumGlyphs() > 0 ? wrapped.getBoundingBox(0, -1, true).getBottom() : 0;
    int lines = int(std::ceil((body_h - 1) / line));
    if (lines > 3) report_text_issue({s.body, body.size, body_h, 3 * line});
    float h = pad + (s.power_icon ? 22 : 0) + 24 + lines * line + pad;
    float y = std::max(float(zone::header_y), zone::picture_y + (zone::picture_h - h) / 2);
    p.fill(x - 3, y - 3, w + 6, h + 6, colour::bg, 1); // the ground round it, then its outline (Found OS 0.10.45: no shadow)
    p.fill(x, y, w, h, colour::surf, 6);
    p.ring(x, y, w, h, colour::text, 6);
    float at = y + pad;
    if (s.power_icon) {
        juce::Path icon;
        float cx = x + pad + 8.5f, cy = at + 8.5f;
        icon.addCentredArc(cx, cy, 6.25f, 6.25f, 0, juce::MathConstants<float>::pi * 0.25f,
                           juce::MathConstants<float>::pi * 1.75f, true);
        icon.startNewSubPath(cx, cy - 7.5f); icon.lineTo(cx, cy - 1.5f);
        p.g.setColour(colour::text);
        p.g.strokePath(icon, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        at += 22;
    }
    p.text(s.title, x + pad, at, text_w, 22, p.fit(s.title, title, text_w, type::body));
    at += 24;
    p.g.setColour(body.colour);
    wrapped.draw(p.g, juce::AffineTransform::translation(x + pad, at));
}

void wide_sheet(Paint& p, const MenuSheet& m, const juce::String& chip_text, juce::Colour chip_colour) {
    constexpr float x = zone::pad, y = zone::header_y + 2, w = zone::width - 2 * zone::pad, h = zone::knobs_y - 2 - y;
    p.fill(x - 3, y - 2, w + 6, h + 4, colour::bg, 1);
    p.fill(x, y, w, h, colour::surf, 6);
    p.ring(x, y, w, h, colour::text, 6);
    auto chip = caps_text(colour::bg);
    float cw = p.width(chip_text, chip) + 10;
    p.fill(x + 10, y + 8, cw, 15, chip_colour, 3);
    p.text(chip_text, x + 10, y + 8, cw, 15, chip, juce::Justification::centred);
    auto title = plain(colour::text, type::body, Weight::SemiBold), detail = caps_text(m.detail_colour);
    float tx = x + 10 + cw + 6, dw = m.detail.isEmpty() ? 0 : p.width(m.detail, detail);
    float tw = p.text(m.title, tx, y + 7, x + w - 10 - tx - (dw > 0 ? dw + 6 : 0), 17, title);
    if (dw > 0) p.text(m.detail, tx + tw + 6, y + 7, dw + 1, 17, detail);
    float column = (w - 14) / 2, row_h = 30;
    for (unsigned n = 0; n < m.count; ++n) {
        const auto& r = m.rows[n];
        float rx = x + 7 + (n / 4) * column, ry = y + 29 + (n % 4) * row_h;
        bool current = n == m.current;
        if (current) {
            p.fill(rx, ry, column - 6, row_h - 3, colour::raised, 4);
            p.fill(rx + 6, ry + 7, 2, row_h - 17, m.accent, 1);
        }
        auto colour = r.off ? colour::dim : r.danger ? colour::rec : current ? colour::text : colour::sec;
        auto name = plain(colour, type::body, Weight::Medium), value = plain(colour::mid, type::body);
        float vw = r.value.isEmpty() ? 0 : p.width(r.value, value);
        float nw = column - 26 - (vw > 0 ? vw + 6 : 0);
        p.text(r.name, rx + 14, ry, nw, row_h - 3, p.fit(r.name, name, nw, type::floor));
        if (vw > 0) p.text(r.value, rx + column - 12 - vw, ry, vw + 1, row_h - 3, value);
    }
}

void star(Paint& p, float cx, float cy, float r, juce::Colour c) {
    juce::Path path;
    path.addStar({cx, cy}, 5, r * 0.45f, r, 0);
    p.g.setColour(c); p.g.fillPath(path);
}

void key_tiles(Paint& p, const std::array<KeyTile, 3>& tiles, float y, float h) {
    // Found OS 0.10.45 (mpc-dev mockups/found-os-restyle, Project): a column under each key, a hairline between them,
    // the likely one filled with a 3 px line under it; a key with no tile is hatched.
    constexpr std::array<float, 4> edges {0, 107, 213, 320};
    constexpr float inset = 11;
    p.fill(0, y, zone::width, h + 1, colour::bg);
    float size = 30; // one size for the words that take a single line, the longest's
    for (size_t n = 0; n < tiles.size(); ++n) {
        const auto& t = tiles[n];
        if (t.icon == Icon::None) continue;
        const float tw = edges[n + 1] - edges[n] - inset - 5;
        const auto& word = t.big.isNotEmpty() ? t.big : titled(t.word);
        const auto one = p.fit(word, named(colour::text, 30), tw, 24);
        if (p.width(word, one) <= tw) size = std::min(size, one.size);
    }
    for (size_t n = 0; n < tiles.size(); ++n) {
        const auto& t = tiles[n];
        const float x = edges[n], left = n ? x + 1 : x, w = edges[n + 1] - left, tw = edges[n + 1] - x - inset - 5;
        if (t.icon == Icon::None) p.nothing(left, y, w, h);
        else {
            const bool lit = t.primary && !t.off;
            auto ink = t.off ? colour::dim : t.danger ? colour::rec : t.primary ? t.colour : colour::sec;
            if (lit) { p.fill(left, y, w, h, colour::raised); p.fill(left, y + h - 3, w, 3, ink); }
            icon(p, t.icon, x + inset, y + 12, 26, ink, 1.4f);
            const auto& word = t.big.isNotEmpty() ? t.big : titled(t.word);
            auto name = named(t.off || t.danger || !t.primary ? ink : colour::text, size);
            auto one = p.fit(word, name, tw, std::min(size, 24.0f));
            if (p.width(word, one) <= tw) p.text(word, x + inset, y + 60, tw, 38, one);
            else { // two words, one over the other
                auto two = named(name.colour, 26);
                auto lines = p.wrap(word, two, tw, 2);
                for (int k = 0; k < lines.size(); ++k) p.text(lines[k], x + inset, y + 46 + k * 26.0f, tw, 26, two);
            }
            if (t.sub.isNotEmpty()) p.text(t.sub, x + inset, y + h - 27, tw, 14, p.fit(t.sub, caps_text(t.off ? colour::dim : lit ? colour::sec : colour::mid), tw, type::floor));
        }
        if (n) p.down(x, y, h);
    }
    p.across(0, y + h, zone::width);
}

void carousel(Paint& p, const std::vector<CarouselCard>& cards, float position, juce::Colour accent, float y, float h, const juce::String& number) {
    if (cards.empty()) return;
    // Found OS 0.10.45 (the same mockups, a new track): the cards side by side with hairlines between them, 142 px
    // each, the one in hand in the middle, filled, a 3 px line under it; before the first, the track's number in
    // outline over hatching.
    constexpr float dots_h = 20, card_w = 142, step = card_w + 1, middle = 101;
    const float card_h = h - dots_h, last = float(cards.size() - 1);
    p.fill(0, y, zone::width, h, colour::bg);
    const float first_x = middle - std::clamp(position, -1.0f, last + 1) * step;
    if (first_x > 1) { // what is left of the first card
        juce::Graphics::ScopedSaveState keep(p.g);
        p.g.reduceClipRegion(juce::Rectangle<int>(0, int(y), int(std::round(first_x)) - 1, int(card_h)));
        p.nothing(0, y + 128, zone::width, card_h - 128);
        p.across(0, y + 128, zone::width);
        if (number.isNotEmpty()) p.outline(number, 7, y + 88, 82, accent, 1.5f);
    }
    for (unsigned n = 0; n < cards.size(); ++n) {
        const float x = std::round(first_x + float(n) * step), lit = std::clamp(1 - std::abs(float(n) - position), 0.0f, 1.0f);
        if (x >= zone::width || x + card_w < 0) continue;
        const auto& it = cards[n];
        juce::Graphics::ScopedSaveState keep(p.g);
        p.g.reduceClipRegion(juce::Rectangle<int>(int(x) - 1, int(y), int(card_w) + 2, int(card_h)));
        p.fill(x, y, card_w, card_h, colour::raised.withAlpha(lit));
        p.fill(x, y + card_h - 3, card_w, 3, accent.withAlpha(lit));
        p.down(x - 1, y, card_h);
        p.down(x + card_w, y, card_h);
        auto mix = [&](juce::Colour side, juce::Colour mid) { return side.interpolatedWith(mid, lit); };
        icon(p, it.icon, x + 12, y + 14, 30, mix(colour::sec, accent), 1.5f);
        if (it.kind.isNotEmpty()) p.text(it.kind, x + 50, y + 22, card_w - 56, 14, caps_text(mix(colour::mid, colour::sec)));
        auto word = named(mix(colour::mid, colour::text), 44);
        p.text(it.word, x + 12, y + 84, card_w - 18, 52, p.fit(it.word, word, card_w - 18, 20));
        if (it.sub.isNotEmpty()) p.text(it.sub, x + 13, y + 140, card_w - 18, 14, p.fit(it.sub, caps_text(mix(colour::dim, colour::sec)), card_w - 18, type::floor));
    }
    const float end = std::round(first_x + float(cards.size()) * step); // past the last card, nothing
    if (end < zone::width) p.nothing(end, y, zone::width - end, card_h);
    p.across(0, y + card_h, zone::width);
    // A square a card, the one in hand filled.
    constexpr float dot = 7, pitch = 13;
    const float dx = zone::width / 2.0f - (float(cards.size()) * pitch - (pitch - dot)) / 2;
    const int at = int(std::lround(std::clamp(position, 0.0f, last)));
    for (unsigned n = 0; n < cards.size(); ++n) {
        if (int(n) == at) p.fill(dx + n * pitch, y + card_h + 7, dot, dot, accent, 1);
        else p.ring(dx + n * pitch, y + card_h + 7, dot, dot, colour::line, 1);
    }
}

void card_sheet(Paint& p, const CardSheet& m) {
    // The page behind goes: the header becomes the sheet's, the picture and knob zones its cards.
    p.fill(0, zone::header_y, zone::width, zone::height - zone::header_y, colour::bg);
    float x = zone::pad, mid_y = zone::header_y + zone::header_h / 2.0f;
    if (m.chip.isNotEmpty()) {
        auto chip = caps_text(colour::bg);
        float cw = p.width(m.chip, chip) + 10;
        p.fill(x, mid_y - 7.5f, cw, 15, m.chip_colour, 3);
        p.text(m.chip, x, mid_y - 7.5f, cw, 15, chip, juce::Justification::centred);
        x += cw + 6;
    }
    auto detail = caps_text(m.detail_colour);
    float dw = m.detail.isEmpty() ? 0 : p.width(m.detail, detail);
    float room = zone::width - zone::pad - x - (dw > 0 ? dw + 6 : 0);
    float tw = p.text(m.title, x, zone::header_y, room, zone::header_h, p.fit(m.title, plain(colour::text, type::body, Weight::SemiBold), room, type::floor));
    if (dw > 0) p.text(m.detail, x + tw + 6, zone::header_y, dw + 1, zone::header_h, detail);

    // Found OS 0.10.45: two columns of cells with hairlines between them, the one lit filled with a 3 px line under it.
    p.across(0, zone::picture_y - 1, zone::width);
    constexpr float top_y = zone::picture_y, cell_h = 65, half = zone::width / 2.0f;
    unsigned rows = (m.count + 1) / 2, first = card_sheet_top(m.current, m.count);
    for (unsigned r = 0; r < card_sheet_rows; ++r) {
        float cy = top_y + r * (cell_h + 1);
        for (unsigned c = 0; c < 2; ++c) {
            unsigned n = (first + r) * 2 + c;
            float cx = c * half, cw = half - (c ? 0 : 1);
            const float ch = r + 1 == card_sheet_rows ? zone::height - cy : cell_h;
            if (n >= m.count) { p.nothing(cx, cy, cw, ch); continue; }
            const auto& it = m.items[n];
            bool lit = n == m.current;
            if (lit) {
                p.fill(cx, cy, cw, ch, colour::raised);
                p.fill(cx, cy + ch - 3, cw, 3, it.danger ? colour::rec : m.accent);
            }
            auto ink = it.off ? colour::dim : it.danger ? colour::rec : lit ? colour::text : colour::sec;
            icon(p, it.icon, cx + 11, cy + cell_h / 2 - 10, 20, ink, 1.4f);
            float tx = cx + 40, tw2 = cw - 40 - 8;
            auto word = caps_text(ink, type::body);
            auto lines = p.wrap(it.word, word, tw2, 2);
            auto sub = caps_text(it.off ? colour::dim : it.danger && lit ? colour::rec : it.on ? m.accent : lit ? colour::sec : colour::mid);
            // The line under the word: over two lines where it is too long for one and the word left room (the
            // MENU's shortcuts, "PAD BANK + ERASE + PAD").
            juce::StringArray subs;
            if (it.sub.isNotEmpty()) subs = lines.size() == 1 && p.width(it.sub, sub) > tw2 ? p.wrap(it.sub, sub, tw2, 2) : juce::StringArray {it.sub};
            float line_h = word.size + 3, block = lines.size() * line_h + (subs.isEmpty() ? 0 : 2 + 13 * subs.size());
            float ty = cy + (cell_h - block) / 2;
            for (const auto& line : lines) { p.text(line, tx, ty, tw2, line_h, word); ty += line_h; }
            ty += 2;
            for (const auto& line : subs) { p.text(line, tx, ty, tw2, 13, p.fit(line, sub, tw2, type::floor)); ty += 13; }
        }
        if (r) p.across(0, cy - 1, zone::width);
    }
    p.down(half - 1, top_y, zone::height - top_y);
    if (rows > card_sheet_rows) { // where the rows in view sit among all of them
        float bar_h = zone::height - top_y;
        p.fill(zone::width - 2, top_y, 2, bar_h, colour::line, 1);
        p.fill(zone::width - 2, top_y + bar_h * first / rows, 2, bar_h * card_sheet_rows / rows, colour::sec, 1);
    }
}

void confirm_sheet(Paint& p, const ConfirmSheet& s) {
    bool foot = s.chip.isNotEmpty() || s.name.isNotEmpty() || s.undo;
    constexpr float w = 272, x = (zone::width - w) / 2, y = zone::picture_y + (zone::picture_h - 116) / 2; // the top stays put
    float h = foot ? 116 : s.lines[1].isEmpty() ? 70 : 86;
    p.fill(x - 3, y - 3, w + 6, h + 6, colour::bg, 1); // the ground round it, then its outline (Found OS 0.10.45: no shadow)
    p.fill(x, y, w, h, colour::panel, 6);
    p.ring(x, y, w, h, s.accent, 6, 1.2f);
    p.fill(x, y + h - 3, w, 3, s.accent, 1);
    icon(p, s.icon, x + 14, y + 12, 20, s.accent, 1.6f);
    auto title = named(colour::text, 24);
    p.text(s.title, x + 44, y + 9, w - 58, 27, p.fit(s.title, title, w - 58, type::floor));
    auto line = plain(colour::sec, type::small, Weight::Regular);
    for (size_t n = 0; n < s.lines.size(); ++n)
        if (s.lines[n].isNotEmpty()) p.text(s.lines[n], x + 16, y + 44 + n * 16, w - 32, 14, p.fit(s.lines[n], line, w - 32, type::floor));
    // The foot: what it is about, and the keys that bring it back.
    float by = y + h - 27, at = x + 16;
    if (s.chip.isNotEmpty()) {
        auto style = caps_text(colour::bg);
        float cw = p.width(s.chip, style) + 10;
        p.fill(at, by, cw, 15, s.chip_colour, 3);
        p.text(s.chip, at, by, cw, 15, style, juce::Justification::centred);
        at += cw + 8;
    }
    if (s.name.isNotEmpty()) p.text(s.name, at, by, x + w - 90 - at, 15, p.fit(s.name, caps_text(colour::sec), x + w - 90 - at, type::floor));
    if (s.undo) { // Shift, Minus, then the undo glyph
        float ux = x + w - 16 - 14;
        icon(p, Icon::Undo, ux, by + 1, 13, colour::mid, 1.5f);
        ux -= 21;
        p.fill(ux, by - 1, 17, 17, colour::raised, 3);
        icon(p, Icon::Minus, ux + 3.5f, by + 2.5f, 10, colour::sec, 1.8f);
        ux -= 21;
        p.fill(ux, by - 1, 17, 17, colour::raised, 3);
        icon(p, Icon::Shift, ux + 3.5f, by + 2.5f, 10, colour::sec, 1.4f);
    }
}

} // namespace melodee::ui
