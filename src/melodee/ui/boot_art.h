// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include <array>

// Found OS's boot intro art (boot_art.cpp, written by tools/boot_art.swift): three 320 x 240 pictures, white on
// transparency where the screen shows them, as Base64 PNG, and where the intro places things (the mockup's layout,
// mockups/found-os-logo/make/logo.js). The screen tints them in the palette in use (ui/boot.cpp).
namespace melodee::ui {

struct BootLayout {
    int size, cap;           // Bricolage's size in pixels and its capitals' height
    float k;                 // the mark's grid unit: its 35 x 32 grid at the capitals' height less 2
    int mark_x, mark_y;      // the mark's top left, beside the word
    int x0, base;            // where FOUND OS starts, and its baseline
    float mark_w;            // the mark's width, 35 k
    std::array<int, 9> reveal; // n letters typed: the word shows left of this column (8: all of it)
    std::array<int, 9> cursor; // n letters typed: where the cursor stands (the word's start plus their advance)
    int return_x;            // the cursor returned: centered where the mark pops
    int credit_top, credit_mark_y; // the credit screen's first line, and the mark at 2x on it
};
extern const BootLayout boot_layout;
extern const char boot_word_png[];   // FOUND OS, at x0 on base
extern const char boot_cursor_png[]; // the cursor, at x0 on base
extern const char boot_credit_png[]; // SAMPLE FOUND / CREATED BY WORN PK / FOLLOW ME ON IG / @WORNPK AND @SMPLFND
}
