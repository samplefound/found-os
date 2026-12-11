// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <array>
#include <cstdint>

// The colours Melodee gives its tracks and loops, as 0xRRGGBB: the screen's
// (ui/tokens.h) and the pads' (shell/pad_light.h). No JUCE here, so the
// pad lights build in the host tests too.
namespace melodee::ui {

// Track colours 1-16 with the three knob shades: knob 1 is the track's own
// color, knobs 2 and 3 turn 28 degrees each way around its OKLCH hue, lightness and chroma kept (lowered where sRGB
// can't show it). Found OS 0.10.32 (Worn PK, 2026-12-11: "Yes, all three"): tracks 1 to 14 are his Logic template's
// colors, read from his screenshot of it (Display P3, taken to sRGB), so a track looks the same on the Sample, the
// Live 3 and in Logic; 1 and 2 the same red on purpose ("Keep them identical as indicated", 2026-11-26). 15 is the
// old Pink and 16 the old Gray, hues the template doesn't use. This REVERSES the 11-25 five (drums red, chords teal,
// sample orange, bass purple, melody green on tracks 1 to 5). The same on the screen (each palette fits the
// lightness) and the pads (as here).
constexpr std::array<std::array<uint32_t, 3>, 16> track_shades {{
    {0xDB2900, 0xD62069, 0xB06303}, {0xDB2900, 0xD62069, 0xB06303}, {0xDA5200, 0xDC4761, 0xB67300},
    {0xD77700, 0xE36854, 0xB68D05}, {0xDD00D1, 0xA84DFE, 0xF10382}, {0x00CE00, 0xA9B508, 0x02C79D},
    {0x00CD79, 0x8CC126, 0x04C7B5}, {0x00CECC, 0x4FCFA0, 0x30C6F0}, {0x008AA6, 0x078E8A, 0x4281B7},
    {0x4543E1, 0x0166A6, 0x7E26CB}, {0x633FDE, 0x0260CC, 0x9224BE}, {0x64CC00, 0xB9B502, 0x02CD93},
    {0xC9C900, 0xF6B403, 0x84DA63}, {0x9D23D9, 0x6644FA, 0xBF009E}, {0xFF6FA8, 0xFF6FEB, 0xFF796F},
    {0xB8C2D6, 0xB8D0D6, 0xBCB8D6},
}};
// The sixteen by name, as Stage's COLOR offers them to a kit pad (shell/pad_colour.h). Tracks 1 and 2 share a
// color, so the list has Red twice and a pad set to it reads as track 1's (Claude's call, 2026-12-11).
constexpr std::array<const char*, 16> track_colour_names {
    "Red", "Red", "Rust", "Orange", "Magenta", "Green", "Seafoam", "Aqua", "Teal", "Blue", "Indigo", "Lime", "Yellow", "Purple", "Pink", "Gray",
};
// The sixteen as the nearest of Ableton Live's clip and track colours (its palette's index), for the Live Set export
// (shell/live_export.h). Not refitted to the 0.10.32 colors: Song's Export no longer offers a Live Set (cut by Worn PK
// 2026-11-27, off the wheel in 0.10.32), so these are only for the code that is still there.
constexpr std::array<uint8_t, 16> track_live_colours {28, 20, 15, 10, 18, 12, 4, 11, 21, 17, 0, 18, 9, 1, 26, 37};
// The Looper's tracks L1-L4 (docs/LOOPER.md): colours of their own, apart from the sixteen, shaded the same way.
constexpr std::array<std::array<uint32_t, 3>, 4> loop_shades {{
    {0x6FD3FF, 0x6FA6FF, 0x6FFFE5}, {0xFFA36F, 0xFF7A6F, 0xFFD06F}, {0xC09CFF, 0x9C9EFF, 0xE69CFF}, {0x7DEBA6, 0x7DEBD9, 0xA4EB7D},
}};

// The mixer's submixes S1-S8 (docs/MIXER_PLAN.md, decision 6): colours of their own, softer than the sixteen and
// the loops' (OKLCH lightness 0.80, chroma 0.085, hues 45 degrees apart from 20), shaded the same way.
constexpr std::array<std::array<uint32_t, 3>, 8> sub_shades {{
    {0xF0A8A7, 0xECAE8E, 0xE9A7C3}, {0xE4B383, 0xD0BD7E, 0xEFAB97}, {0xC1C382, 0xA3CB96, 0xD9B97E}, {0x91CEA6, 0x7BD0C3, 0xAFC88D},
    {0x77CFD3, 0x81C9E9, 0x82D0B7}, {0x8FC4F1, 0xABBBF5, 0x7BCCE1}, {0xBCB5F1, 0xD5ADE2, 0xA0BEF5}, {0xE1A9D4, 0xEDA7B8, 0xCCB0E9},
}};

} // namespace melodee::ui
