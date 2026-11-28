// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/scales.h"
#include "melodee/shell/ui_state.h"
#include <array>
#include <cstdint>

// 16 Levels held: B1-B3 are its keys, and they follow the type (K1 still turns every type).
//   any type   B1 SCALE: that type, and 16 Levels on, in one press
// Found OS: Melodee's B2 CHORDS, and Chords' FILE (the card's progression files) and SET (a chord of your own on a
// pad), are gone: Render is the only way to chords (Worn PK, 2026-11-27).
// A track on Drums pads has no keys (another pitch is another drum), nor an audio track (its pads play nothing),
// nor an instrument (a keygroup or plug-in track: no 16 Levels).
// Pure, for the shell, the screen and the tests; the job is shell/levels_keys.cpp's.
namespace melodee {

class Context;

enum class LevelsKey : uint8_t { None, Scale };
inline const char* levels_key_name(LevelsKey k) {
    static const char* const names[] {"", "SCALE"};
    return names[unsigned(k) % 2];
}
struct LevelsKeys {
    std::array<LevelsKey, 3> key {};
    int lit = -1; // the key whose type the pads play now, -1 none
};
inline LevelsKeys levels_keys(const Track& t) {
    LevelsKeys k;
    if (!t.used() || t.is_audio() || drum_pads(t) || render_engine(t)) return k;
    const auto kind = LevelsKind(t.levels_kind % unsigned(LevelsKind::Count));
    k.key[0] = LevelsKey::Scale;
    if (t.levels && kind == LevelsKind::Scale) k.lit = 0;
    return k;
}

// MIDI thread (shell/levels_keys.cpp).
void levels_key(Context& c, unsigned key); // B1-B3 while 16 Levels is held

} // namespace melodee
