// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/ui/boot.h"
#include "melodee/ui/glyphs.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include <algorithm>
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

// The launch: two lines of outline letters 1.5 px under the edge, the mark in the corner the second line leaves, and
// the gray line under both.
constexpr float word_size = 139, word_stroke = 2, word_tracking = 0.012f, word_x = 10;
constexpr float line_base[2] {107, 216};
constexpr float cap = 99, mark_size = 108, mark_cx = 228, mark_cy = line_base[1] - cap / 2;
constexpr float cursor_w = 14, credit_y = 222;
const char* const line_text[2] {"Found", "OS"};
constexpr unsigned first_line = 5; // letters on it; the space after them is the turn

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

// The frame `at` ms in, into `canvas`, in the palette in use: its ground, then what the beat shows.
void BootAnimation::compose(uint32_t at) {
    if (composed == int64_t(at) && composed_palette == palette_in_use) return;
    if (!canvas.isValid()) canvas = juce::Image(juce::Image::ARGB, zone::width, zone::height, false);
    composed = at;
    composed_palette = palette_in_use;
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
    const unsigned typed = at < type_ms ? 0 : std::min(letters, (at - type_ms) / letter_ms + 1);
    const unsigned on_first = std::min(typed, first_line), on_second = typed > first_line + 1 ? typed - first_line - 1 : 0;
    if (on_first) p.outline(line_text[0], word_x, line_base[0], word_size, colour::text, word_stroke, word_tracking, int(on_first));
    if (on_second) p.outline(line_text[1], word_x, line_base[1], word_size, colour::text, word_stroke, word_tracking, int(on_second));
    // The cursor: blinking at the start, after the last letter as they come, then where the mark goes.
    auto cursor = [&](float x, unsigned line) { p.fill(x, line_base[line] - cap, cursor_w, cap, colour::text, 1); };
    auto after = [&](unsigned line, unsigned n) { // past the first n letters of a line
        juce::GlyphArrangement letters_set;
        letters_set.addLineOfText(font(word_size, Weight::Title), line_text[line], word_x, 0);
        return n ? letters_set.getGlyph(int(n) - 1).getRight() + float(n) * word_tracking * word_size + 2 : word_x + 4;
    };
    if (at >= cursor_ms && at < type_ms) { if (at < blink_off_ms || at >= blink_on_ms) cursor(word_x + 4, 0); }
    else if (at >= type_ms && typed < letters) typed < first_line ? cursor(after(0, typed), 0) : cursor(after(1, on_second), 1);
    else if (at >= return_ms && at < return_off_ms) cursor(mark_cx - cursor_w / 2, 1);
    if (at >= pop_ms) // the pop: 55 %, 112 %, then whole, round the mark's center
        mark(g, mark_cx, mark_cy, mark_size * (at < pop_ms + pop_frame_ms ? 0.55f : at < pop_ms + 2 * pop_frame_ms ? 1.12f : 1.0f), colour::text);
    // What Found OS is built on, in gray along the foot (Worn PK, 2027-01-01: "a quick call out to Melodee on the launch
    // page. it could be the bottom line grayed out").
    if (at >= type_ms) p.text(juce::String::fromUTF8("BUILT ON MELODEE BY KEREM KILI\xc3\x87"), 12, credit_y, 296, 14, caps_text(colour::mid));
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
