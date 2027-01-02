// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <cstdint>

namespace melodee::ui {

// The boot animation, screen thread only. Since 1.0.1 it is the quiet house (Worn PK, 2027-01-02: "that's the winner!
// build it out and include in the 1.0.1 startup screen", from sample-found mockups/found-os-quiet): Found over OS in
// outline letters beside an SD card with windows and doors, KB's surfboard leaning on it, and along the foot, in gray,
// what Found OS is built on and by whom, all there from the first frame. A wren flies in and lands on the roof; one
// window turns to show Frank and turns back, then another shows Jackie. Then one credit screen in Worn PK's FM-1 words,
// with Sample Found's mark; then the whole frame fades out over the app. Timed from the first draw, each frame worked
// out from the clock alone, drawn in the palette in use (ui::use_palette() first). A touch (skip()) cuts it short: the
// frame as it stands fades out.
class BootAnimation {
public:
    static constexpr uint32_t fly_ms = 100, folded_ms = 1100, landed_ms = 1200; // the wren: in, her wing folded, still
    static constexpr uint32_t frank_ms = 1400, jackie_ms = 3000, turn_ms = 1400;  // each window: its turn there and back
    static constexpr uint32_t credit_ms = 5000;
    static constexpr uint32_t out_at = 7000;                // the credit screen ends
    static constexpr uint32_t out_ms = 350;                 // the fade out over the app (Melodee's)

    // `now` is any millisecond clock; the first call starts the animation.
    // True while the animation covers the whole screen, so the app need not
    // draw underneath; false once it fades out over the app, or has ended.
    bool covers(uint32_t now);
    bool finished(uint32_t now);
    void skip(uint32_t now);
    // Draws the frame for `now` over whatever the screen holds.
    void draw(juce::Graphics& g, uint32_t now);
    // The frame `at` ms in, on its own (the boot frame tool and the tests).
    const juce::Image& frame_at(uint32_t at);

private:
    bool started = false;
    uint32_t start = 0, fade_from = out_at; // the elapsed time the fade out starts at
    juce::Image canvas, still;              // the frame, and what never moves in it
    int64_t composed = -1;                  // the elapsed time `canvas` shows
    unsigned composed_palette = ~0u, still_palette = ~0u; // and the palettes they were drawn in

    uint32_t elapsed(uint32_t now);
    void compose(uint32_t at);
    void compose_still();
};

} // namespace melodee::ui
