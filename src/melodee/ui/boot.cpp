// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/ui/boot.h"
#include "melodee/ui/boot_art.h"
#include "melodee/ui/tokens.h"
#include <algorithm>
#include <cmath>

namespace melodee::ui {
namespace {

// Sample Found's mark: three bars and the sun, as x, y, width and height in its 35 x 32 grid (the FM-1's credit,
// ~/_FM1/app/screen.c sample_found(); the bars in the palette's text, the sun Sample Found's pink on every palette).
constexpr int mark_parts[6][4] {{0, 15, 4, 12}, {8, 6, 4, 26}, {16, 18, 4, 10}, {24, 0, 10, 1}, {23, 1, 12, 10}, {24, 11, 10, 1}};
const juce::Colour sun {0xffec5c80};

juce::Image decode(const char* base64) {
    juce::MemoryOutputStream png;
    if (!juce::Base64::convertFromBase64(png, base64)) return {};
    auto image = juce::ImageFileFormat::loadFrom(png.getData(), png.getDataSize());
    if (!image.isValid() || image.getWidth() != 320 || image.getHeight() != 240) return {};
    return image.convertedToFormat(juce::Image::ARGB);
}

float smooth(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

int js_round(float v) { return int(std::floor(v + 0.5f)); } // the mockup's Math.round, so every edge lands where it did

// The mark at grid unit `k` from (x, y), each part on whole pixels as the mockup rounds them.
void mark(juce::Graphics& g, float x, float y, float k, juce::Colour ink) {
    for (int n = 0; n < 6; ++n) {
        const auto& p = mark_parts[n];
        const int x0 = js_round(x + p[0] * k), y0 = js_round(y + p[1] * k);
        const int w = std::max(1, js_round(x + (p[0] + p[2]) * k) - x0), h = std::max(1, js_round(y + (p[1] + p[3]) * k) - y0);
        g.setColour(n < 3 ? ink : sun);
        g.fillRect(x0, y0, w, h);
    }
}

} // namespace

uint32_t BootAnimation::elapsed(uint32_t now) {
    if (!started) { started = true; start = now; }
    return now - start;
}

bool BootAnimation::finished(uint32_t now) {
    if (!loaded) load();
    return broken || elapsed(now) >= fade_from + out_ms;
}

bool BootAnimation::covers(uint32_t now) { return !finished(now) && elapsed(now) < fade_from; }

void BootAnimation::skip(uint32_t now) { fade_from = std::min(fade_from, elapsed(now)); }

void BootAnimation::load() {
    loaded = true;
    word = decode(boot_word_png);
    cursor = decode(boot_cursor_png);
    credit = decode(boot_credit_png);
    broken = !word.isValid() || !cursor.isValid() || !credit.isValid();
    if (!broken) canvas = juce::Image(juce::Image::ARGB, 320, 240, false);
}

// The frame `at` ms in, into `canvas`, in the palette in use: its ground, then what the beat shows (logo.js
// drawIntro()). The pictures are white on transparency, so each is drawn as a mask in the text color.
void BootAnimation::compose(uint32_t at) {
    if (composed == int64_t(at) && composed_palette == palette_in_use) return;
    composed = at;
    composed_palette = palette_in_use;
    const auto& L = boot_layout;
    juce::Graphics g(canvas);
    g.fillAll(colour::bg);
    g.setColour(colour::text);
    if (at >= credit_ms) { // the credit screen: the mark at 2x, the lines under it
        g.drawImageAt(credit, 0, 0, true);
        mark(g, (320 - 70) / 2.0f, float(L.credit_mark_y), 2, colour::text);
        return;
    }
    const uint32_t typed = at < type_ms ? 0 : std::min(letters, (at - type_ms) / letter_ms + 1);
    if (typed) { // the first `typed` letters: the word left of their reveal
        g.saveState();
        g.reduceClipRegion(0, 0, L.reveal[typed], 240);
        g.drawImageAt(word, 0, 0, true);
        g.restoreState();
    }
    int at_x = -1; // the cursor: blinking at the start, after the last letter as they come, then where the mark goes
    if (at >= cursor_ms && at < type_ms) { if (at < blink_off_ms || at >= blink_on_ms) at_x = L.x0; }
    else if (at >= type_ms && typed < letters) at_x = L.cursor[typed];
    else if (at >= return_ms && at < return_off_ms) at_x = L.return_x;
    if (at_x >= 0) g.drawImageAt(cursor, at_x - L.x0, 0, true);
    if (at >= pop_ms) { // the pop: 55 %, 112 %, then whole, round the mark's center
        const float f = at < pop_ms + pop_frame_ms ? 0.55f : at < pop_ms + 2 * pop_frame_ms ? 1.12f : 1.0f, k = L.k * f;
        const float cx = float(L.mark_x) + L.mark_w / 2, cy = float(L.mark_y) + 16 * L.k;
        mark(g, cx - 17.5f * k, cy - 16 * k, k, colour::text);
    }
}

const juce::Image& BootAnimation::frame_at(uint32_t at) {
    if (!loaded) load();
    if (!broken) compose(at);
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
