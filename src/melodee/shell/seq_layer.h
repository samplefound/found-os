// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/shell/ui_state.h"
#include "surface/controls.h"

// Seq (docs/MELODEE.md, Sequencing): tap to open the SEQUENCE hub (Sequences, Roll, Motion: the one last
// open; inside it home, Sequences; on Step Edit back to the page under it, shell/page_stack.h), hold to steer,
// Shift + Seq for the OVERVIEW (Found OS 0.10.34; Step Edit before). Found OS 0.10 (the Sequences and Song mockup, settled 2026-11-29): held, on any page, the
// pads are the sequences, as on Sequences:
//   pad              picks that sequence: it plays when the one playing ends (stopped, at once); a blank one is made
//                    4 bars at the project's tempo, key and scale (Context::pick_sequence)
//   Erase + pad      clears that sequence, asked first when it holds notes
//   Shift + Erase    then a pad: the sequence in hand copied there (shell/erase_copy.h), asked first when it is in use;
//                    B1 CANCEL or Erase stops it, and so does letting go of Seq away from Sequences
//   Minus / Plus     the sequence before / after the one in hand
//   wheel            the tempo (Push: whole BPM or tenths), the sequence in hand's
//   K1-K3            K1 BARS and K2 TEMPO of the sequence in hand, as on Sequences (shell/bindings.cpp)
//   B1-B3            Sequences, Roll, Motion
//   Sample Record    the pads freeze or thaw the selected track's patterns until Seq is let go (freeze plan F2c)
// After seq_sheet_ms the screen shows the Sequences picture (pages/seq_sheet.cpp); a release
// that quick with nothing touched is a tap. Shift + Seq: the mixer's OVERVIEW, again back (Found OS 0.10.34; Step Edit
// on the MENU's GO). MIDI thread.
namespace melodee {

class Context;
constexpr uint32_t seq_sheet_ms = 300;

void seq_press(Context& c, bool pressed);
// A pad while Seq is held, or the release of a pad pressed then: the layer's. False when not.
bool seq_pad(Context& c, unsigned pad, bool down);
// A button while Seq is held (B1-B3, Minus / Plus, Seq Record, Push): the layer's. False when not.
bool seq_button(Context& c, SurfaceButton button);
// The wheel while Seq is held: the tempo. False when not held.
bool seq_wheel(Context& c, int delta);
// A pad while a pattern copy (Shift + Erase with Seq held) waits: the pattern to copy, then where.
bool pattern_copy_pad(Context& c, unsigned pad);

// Whether the screen shows the Sequence sheet now.
inline bool seq_sheet_shown(const UiState& ui, uint32_t now) {
    return ui.seq_held && !ui.seq_left && now - ui.seq_down >= seq_sheet_ms && !ui.name.open() && !ui.exit_open;
}
// Whether the pads are the selected track's patterns now (and light as such).
inline bool patterns_on_pads(const UiState& ui) { return ui.seq_held || ui.copying == UiState::Copying::Patterns; }

} // namespace melodee
