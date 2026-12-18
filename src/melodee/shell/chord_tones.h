// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/chords.h"
#include "melodee/model/project.h"
#include "melodee/model/scales.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

// Found OS 0.10.38, chord tones on the melody pads (roadmap item 12; borrowed #1, from the Plinky 12; settled by Worn PK
// 2026-12-10, "I only want to add #1 - items 1 thru 4", from ~/_MPCdev/mockups/borrowed/): the last Render chord heard,
// on any track, live or from the sequence, lights its notes on a keygroup or plug-in track's Scale or Chromatic pads in
// the chord track's color at Mid, a root in the chord taking that color too and the rest as before; on the Keys page a
// stripe in that color on each of them and the chord named in the header. It stays lit until the next chord. On by
// itself while the chord's track is on Render, with Settings > PADS > Chord tones to turn it off; in Chromatic a chord
// note out of the key lights too. Lights only: one pad still plays one note.
// Pure here (the tests call it); the live press sets it in Context::render_press(), playback in chord_tones_follow()
// (shell/roll_fix.cpp), each from the MIDI thread's light pass or its press.
namespace melodee {

// The chord heard last: its track (-1 none), its pitch classes (a bit each, C the lowest) and its name ("" unknown).
// Plain data: UiState holds it, and UiState is copied byte for byte.
struct ChordTones {
    int8_t track = -1;
    uint16_t mask = 0;
    char name[16] {};
};

// The chord `keys` (`count` of them) on `track` heard: what lights. `name`: Render's own for a press, as the Chords page
// shows it (render_shown_name()), or null to name the notes (model/chords.h name_chord(), else the lowest note's letter).
inline void chord_tones_heard(ChordTones& tones, unsigned track, const uint8_t* keys, unsigned count, const char* name) {
    if (!count) return;
    ChordTones made;
    made.track = int8_t(track % track_count);
    int sorted[32];
    unsigned n = 0;
    for (unsigned k = 0; k < count && n < 32; ++k) { made.mask = uint16_t(made.mask | 1u << (keys[k] % 12)); sorted[n++] = keys[k]; }
    std::sort(sorted, sorted + n);
    std::string text;
    if (name && *name) {
        text = name;
    } else {
        text = name_chord(sorted, n);
        if (text.empty()) text = note_letter(unsigned(sorted[0]) % 12);
    }
    std::snprintf(made.name, sizeof(made.name), "%s", text.c_str());
    tones = made;
}

// Whether track `t` shows the chord now: Chord tones on, a chord heard on a track still on Render, and `t` a keygroup
// or plug-in track whose pads are its notes in Scale or Chromatic (not Render, Drums or 16 Levels).
inline bool chord_tones_shown(const Project& project, const ChordTones& tones, bool on, const Track& t) {
    if (!on || tones.track < 0 || !tones.mask) return false;
    if (!render_pads(project.tracks[size_t(tones.track) % track_count])) return false;
    if (t.engine != EngineKind::Keygroup && t.engine != EngineKind::Plugin) return false;
    if (t.levels || render_pads(t) || drum_pads(t)) return false;
    return t.layout == PadLayout::Scale || t.layout == PadLayout::Chromatic;
}

// Whether `key` is one of the chord's notes, in any octave.
inline bool chord_tone(const ChordTones& tones, int key) { return key >= 0 && ((tones.mask >> (key % 12)) & 1); }

} // namespace melodee
