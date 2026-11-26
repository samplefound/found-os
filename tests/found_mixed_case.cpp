// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#include "melodee/ui/mixed_case.h"
#include <cstdio>
using namespace melodee::ui;
static int failed = 0;
static void is(const char* in, const char* want) {
    auto got = mixed_case(in);
    if (got != want) { std::fprintf(stderr, "FAIL %s -> %s, wanted %s\n", in, got.c_str(), want); ++failed; }
}
static void words(const char* in, bool want) {
    if (only_label_words(in) != want) { std::fprintf(stderr, "FAIL only_label_words(%s)\n", in); ++failed; }
}
int main() {
    is("REDO BAR", "Redo Bar"); is("LENGTH", "Length"); is("BAR 25 \xc2\xb7 0:46", "Bar 25 \xc2\xb7 0:46"); is("PLUG-IN", "Plug-In");
    is("TIME OF DAY", "Time of Day"); is("OF", "Of"); is("TO PADS", "To Pads"); is("SEND TO THE CARD", "Send to the Card");
    is("PAD FX", "Pad FX"); is("MIDI OUT", "MIDI Out"); is("-3 DB", "-3 dB"); is("20 MS", "20 ms"); is("HOLD SHIFT", "Hold SHIFT");
    is("COLOR", "Color"); is("LICENSE", "License"); is("Am7", "Am7"); is("C#m", "C#m"); is("Bm7(b5)", "Bm7(b5)"); is("LPF2", "LPF2"); is("A01", "A01");
    is("A", "A"); is("VII", "VII"); is("IV", "IV"); is("1/16T", "1/16T"); is("", ""); is("DON'T", "Don't");
    words("TRACKS", true); words("NEXT 75%", true); words("2 BARS \xc2\xb7 TAKE 3", true); words("108.0 BPM \xc2\xb7 FITS THE TEMPO", true);
    words("SEQ 2 VERSE", false); words("VERSE", false); words("PLUCK", false); words("Pluck", false); words("BUS A", false); words("BPM", false);
    words("KICK 01", false); words("NEXT Verse", false); words("", false);
    if (!failed) std::puts("mixed case ok");
    return failed ? 1 : 0;
}
