// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <cstdint>

namespace melodee::ui {

// The boot animation, screen thread only. Found OS (Worn PK, 2026-11-27: "I want FOUND OS with the sample FOUND logo
// pop"; the intro "works the way his Render and Generate intros do on the FM-1"), in outline lettering on two lines since
// 0.10.45 (Worn PK, 2027-01-01, from mpc-dev mockups/found-os-restyle, launch B): on the palette's ground a cursor
// blinks at the line's start, types Found OS a letter every 110 ms, returns to where the mark goes, then pops into
// Sample Found's mark (55 %, 112 %, then whole, 40 ms each); along the foot, in gray, what it is built on and by whom;
// one credit screen in Worn PK's FM-1 words; then the whole frame fades out over the app. Timed from the first draw,
// drawn in the palette in use (ui::use_palette() first). A touch (skip()) cuts it short: the frame as it stands fades out.
class BootAnimation {
public:
    static constexpr uint32_t cursor_ms = 400, blink_off_ms = 800, blink_on_ms = 1100, type_ms = 1300, letter_ms = 110;
    static constexpr uint32_t letters = 8; // "Found OS", its space the turn to the second line
    static constexpr uint32_t return_ms = type_ms + letter_ms * letters; // 2,180: the cursor back where the mark goes
    static constexpr uint32_t return_off_ms = return_ms + 300, pop_ms = return_ms + 500, pop_frame_ms = 40;
    static constexpr uint32_t credit_ms = return_ms + 1720; // 3,900
    static constexpr uint32_t out_at = return_ms + 3720;    // 5,900: the credit screen ends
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
    juce::Image canvas;
    int64_t composed = -1;                  // the elapsed time `canvas` shows
    unsigned composed_palette = ~0u;        // and the palette it was drawn in

    uint32_t elapsed(uint32_t now);
    void compose(uint32_t at);
};

} // namespace melodee::ui
