// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/ui/boot.h"
#include "melodee/ui/glyphs.h"
#include "melodee/ui/house_art.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace melodee::ui {
namespace {

// Sample Found's mark in a 100-unit square (sample-found mockups/site-icon-2): three bars in the palette's text color
// and the pad in Sample Found's pink on every palette.
constexpr const char* bars_path =
    "M32.2 22.7L31.7 22.8L31.1 23L30.5 23.5L30.1 23.9L29.8 24.4L29.7 25L29.6 25.6L29.6 90.4L29.8 91.2L30.3 91.9L30.9 92.5L31.7 92.9L32.5 93L39.7 93L40.5 92.8L41 92.5L41.4 92.1L41.8 91.7L42.1 91.2L42.2 90.6L42.3 90.1L42.3 25.3L42.1 24.4L41.6 23.7L41 23.1L40.2 22.8L39.4 22.6Z"
    "M9.5 46.1L8.9 46.3L8.4 46.6L7.8 47.2L7.3 47.9L7.1 48.7L7.1 74.4L7.2 75.3L7.6 76.1L8.2 76.7L8.9 77.1L9.5 77.3L10.1 77.4L16.9 77.4L17.7 77.2L18.5 76.9L19.2 76.3L19.6 75.6L19.8 74.7L19.8 49L19.7 48.2L19.3 47.4L18.8 46.8L18 46.3L17.5 46.1L16.9 46.1L10.1 46.1Z"
    "M54.4 55.9L53.6 56.2L52.9 56.7L52.4 57.4L52.2 57.9L52.1 58.5L52.1 80.3L52.2 81.1L52.6 81.9L53.1 82.6L53.9 83L54.4 83.2L55 83.2L61.8 83.2L62.7 83.1L63.5 82.7L64.1 82.2L64.6 81.4L64.8 80.6L64.8 58.8L64.7 57.9L64.3 57.2L63.9 56.7L63.2 56.2L62.4 55.9L61.8 55.9L55 55.9Z";
constexpr const char* pad_path =
    "M68.4 7L67.1 7.1L65.8 7.5L64.6 8.2L64.1 8.6L63.2 9.5L62.8 10L62.1 11.2L61.7 12.5L61.6 13.8L61.6 31.4L61.7 32.8L61.9 33.4L62.1 34L62.8 35.2L63.6 36.3L64.6 37.1L65.2 37.5L66.5 38L67.8 38.2L86.7 38.2L88 38L88.7 37.8L89.8 37.1L90.4 36.7L91.3 35.8L92.1 34.7L92.6 33.4L92.8 32.1L92.8 13.2L92.7 12.5L92.4 11.2L91.7 10L90.9 9L90.4 8.6L89.3 7.8L88 7.3L86.7 7Z";
const juce::Colour pink {0xffff87b9};

// The launch: two lines of outline letters on the left, the house on the right, and the gray line under the ground's.
constexpr float word_size = 82, word_stroke = 2, word_x = 10;
constexpr float line_base[2] {92, 178};
constexpr float credit_y = 222;
const char* const line_text[2] {"Found", "OS"};

// The house's shapes as filled paths, its lines turned into outlines so that a part squashed squashes its lines too.
const juce::Path& shape_path(size_t n) {
    static const auto all = [] {
        std::array<juce::Path, std::size(house::shapes)> out;
        for (size_t i = 0; i < out.size(); ++i) {
            const auto& s = house::shapes[i];
            out[i] = svg_path(s.d);
            if (s.stroke > 0) {
                juce::Path line;
                juce::PathStrokeType(s.stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(line, out[i], {}, 4.0f);
                out[i] = line;
            } else out[i].setUsingNonZeroWinding(!s.even_odd);
        }
        return out;
    }();
    return all[n];
}

// An ink in the palette in use. The house, its lit windows and its dark openings are the same on all four.
juce::Colour ink_of(const house::Shape& s) {
    switch (s.ink) {
    case house::Ink::GROUND: return colour::bg;
    case house::Ink::KB: return drum_shade(0);
    case house::Ink::WREN: return drum_shade(1);
    case house::Ink::LINE: return colour::line;
    default: return juce::Colour(s.argb);
    }
}

void part(juce::Graphics& g, house::Part which, const juce::AffineTransform& place = {}) {
    for (size_t n = 0; n < std::size(house::shapes); ++n) {
        if (house::shapes[n].part != which) continue;
        g.setColour(ink_of(house::shapes[n]));
        g.fillPath(shape_path(n), place);
    }
}

// Between rows {when, value...}, straight from one to the next; the ends hold.
template <size_t rows, size_t columns>
std::array<float, columns> along(const float (&table)[rows][columns], float t) {
    std::array<float, columns> out;
    size_t n = 1;
    while (n < rows - 1 && t > table[n][0]) ++n;
    const float *a = table[n - 1], *b = table[n], f = std::clamp((t - a[0]) / (b[0] - a[0]), 0.0f, 1.0f);
    for (size_t c = 0; c < columns; ++c) out[c] = a[c] + (b[c] - a[c]) * f;
    return out;
}

// cubic-bezier(.3, .5, .3, 1): quick in, and slow to her place.
float glide(float x) {
    if (x <= 0 || x >= 1) return std::clamp(x, 0.0f, 1.0f);
    auto at = [](float t, float a, float b) { const float u = 1 - t; return 3 * u * u * t * a + 3 * u * t * t * b + t * t * t; };
    float low = 0, high = 1;
    for (int n = 0; n < 16; ++n) { const float mid = (low + high) / 2; (at(mid, 0.3f, 0.3f) < x ? low : high) = mid; }
    return at(low, 0.5f, 1);
}

// The wren `at` ms in: from the right, beating her wing, she steps up and down in the air, puts her legs down, gives a
// little as she lands, and folds the wing.
void wren(juce::Graphics& g, uint32_t at) {
    using B = BootAnimation;
    if (at < B::fly_ms) return;
    const float t = std::min(1.0f, float(at - B::fly_ms) / float(B::landed_ms - B::fly_ms));
    static constexpr float poses[][5] {{0, 6, 0, 1, 1}, {0.16f, 9, -2.25f, 1, 1}, {0.32f, 5, 0, 1, 1}, {0.48f, 9, -2.25f, 1, 1}, {0.64f, 6, 0, 1, 1},
        {0.80f, 10, -2.25f, 1, 1}, {0.90f, 0, 0, 1.06f, 0.9f}, {1, 0, 0, 1, 1}}; // when, turn, up, width, height
    static constexpr float legs_down[][2] {{0, 0}, {0.76f, 0}, {0.88f, 1}, {1, 1}};
    static constexpr float beat[][2] {{0, -70}, {100, -12}, {200, -70}};
    const auto pose = along(poses, t);
    const float away = 1 - glide(t), fx = house::wren_feet[0], fy = house::wren_feet[1];
    const auto place = juce::AffineTransform::rotation(juce::degreesToRadians(pose[1]), fx, fy).scaled(pose[3], pose[4], fx, fy)
                           .translated(112 * away, pose[2] - 6 * away);
    const float legs = along(legs_down, t)[1];
    if (legs > 0) part(g, house::Part::WREN_LEGS, juce::AffineTransform::scale(1, legs, 0, house::wren_hip_y).followedBy(place));
    if (at < B::folded_ms) {
        const float turn = along(beat, float((at - B::fly_ms) % 200))[1];
        part(g, house::Part::WREN_WING, juce::AffineTransform::rotation(juce::degreesToRadians(turn), house::wren_wing[0], house::wren_wing[1]).followedBy(place));
    }
    part(g, house::Part::WREN_BODY, place);
    if (at >= B::folded_ms) part(g, house::Part::WREN_FOLD, place);
}

// One window that turns: the window narrows to its middle, whoever is behind it widens, and back. What shows is cut to
// the opening, since the drawing runs on below it.
void turning(juce::Graphics& g, uint32_t at, uint32_t from, house::Part window, house::Part head, const house::Box& box) {
    static constexpr float front[][2] {{0, 1}, {0.09f, 0}, {0.91f, 0}, {1, 1}}, behind[][2] {{0, 0}, {0.09f, 0}, {0.18f, 1}, {0.82f, 1}, {0.91f, 0}, {1, 0}};
    const float t = at <= from ? 0 : std::min(1.0f, float(at - from) / float(BootAnimation::turn_ms));
    auto across = [&](float w) { return juce::AffineTransform::scale(w, 1, box.x + box.w / 2, 0); };
    if (const float w = along(front, t)[1]; w > 0.01f) part(g, window, across(w));
    if (const float w = along(behind, t)[1]; w > 0.01f) {
        juce::Graphics::ScopedSaveState cut(g);
        juce::Path opening;
        opening.addRectangle(box.x, box.y, box.w, box.h);
        g.reduceClipRegion(opening);
        part(g, head, across(w));
    }
}

float smooth(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

// The mark, `size` square, centered on (cx, cy).
void mark(juce::Graphics& g, float cx, float cy, float size, juce::Colour ink) {
    static const juce::Path bars = svg_path(bars_path), pad = svg_path(pad_path);
    const auto place = juce::AffineTransform::scale(size / 100).translated(cx - size / 2, cy - size / 2);
    g.setColour(ink);
    g.fillPath(bars, place);
    g.setColour(pink);
    g.fillPath(pad, place);
}

} // namespace

uint32_t BootAnimation::elapsed(uint32_t now) {
    if (!started) { started = true; start = now; }
    return now - start;
}

bool BootAnimation::finished(uint32_t now) {
    return elapsed(now) >= fade_from + out_ms;
}

bool BootAnimation::covers(uint32_t now) { return !finished(now) && elapsed(now) < fade_from; }

void BootAnimation::skip(uint32_t now) { fade_from = std::min(fade_from, elapsed(now)); }

// What stands still: the ground, the words, and the house with the two dark openings its turning windows sit in.
void BootAnimation::compose_still() {
    if (still.isValid() && still_palette == palette_in_use) return;
    if (!still.isValid()) still = juce::Image(juce::Image::ARGB, zone::width, zone::height, false);
    still_palette = palette_in_use;
    juce::Graphics g(still);
    Paint p(g);
    g.fillAll(colour::bg);
    for (unsigned line = 0; line < 2; ++line) p.outline(line_text[line], word_x, line_base[line], word_size, colour::text, word_stroke);
    part(g, house::Part::HOUSE);
    part(g, house::Part::BOARD);
    // What Found OS is built on, in gray along the foot (Worn PK, 2027-01-01: "a quick call out to Melodee on the launch
    // page. it could be the bottom line grayed out").
    p.text(juce::String::fromUTF8("BUILT ON MELODEE BY KEREM KILI\xc3\x87"), 12, credit_y, 296, 14, caps_text(colour::mid));
}

// The frame `at` ms in, into `canvas`, in the palette in use.
void BootAnimation::compose(uint32_t at) {
    if (composed == int64_t(at) && composed_palette == palette_in_use) return;
    if (!canvas.isValid()) canvas = juce::Image(juce::Image::ARGB, zone::width, zone::height, false);
    composed = at;
    composed_palette = palette_in_use;
    if (at < credit_ms) compose_still();
    juce::Graphics g(canvas);
    Paint p(g);
    g.fillAll(colour::bg);
    if (at >= credit_ms) { // the credit screen, in Worn PK's words
        mark(g, 48, 50, 72, colour::text);
        p.down(107, 0, 100);
        p.text("Sample Found", 122, 30, 190, 40, named(colour::text, 34));
        p.across(0, 100, zone::width);
        p.text("CREATED BY WORN PK", 12, 101, 296, 43, caps_text(colour::text, type::body));
        p.across(0, 144, zone::width);
        p.text("FOLLOW ME ON IG", 12, 158, 296, 14, caps_text(colour::mid));
        p.text("@WORNPK AND @SMPLFND", 12, 177, 296, 18, caps_text(colour::text, type::body));
        p.across(0, 208, zone::width);
        p.nothing(0, 209, zone::width, zone::height - 209);
        return;
    }
    g.drawImageAt(still, 0, 0);
    turning(g, at, frank_ms, house::Part::FRANK_WINDOW, house::Part::FRANK, house::frank_opening);
    turning(g, at, jackie_ms, house::Part::JACKIE_WINDOW, house::Part::JACKIE, house::jackie_opening);
    wren(g, at);
}

const juce::Image& BootAnimation::frame_at(uint32_t at) {
    compose(at);
    return canvas;
}

void BootAnimation::draw(juce::Graphics& g, uint32_t now) {
    if (finished(now)) return;
    uint32_t at = elapsed(now);
    compose(std::min(at, fade_from));
    float opacity = at < fade_from ? 1.0f : 1.0f - smooth(float(at - fade_from) / float(out_ms));
    g.setOpacity(opacity);
    g.drawImageAt(canvas, 0, 0);
    g.setOpacity(1.0f);
}

} // namespace melodee::ui
