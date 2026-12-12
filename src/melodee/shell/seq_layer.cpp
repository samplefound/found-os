// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/shell/seq_layer.h"
#include "melodee/engine/engine_host.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/context.h"
#include "melodee/shell/erase_copy.h"
#include "melodee/shell/features.h"
#include "melodee/shell/page_stack.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/sequences.h"
#include <algorithm>
#include <string>

namespace melodee {
namespace {
using B = SurfaceButton;

std::string name_of(unsigned pattern) { return "P" + std::to_string(pattern % pattern_count + 1); }

// Found OS 0.10.34 (Worn PK, 2026-12-12: "Let's remove the Shift+SEQ combo to access step edit and make this the way you
// access Overview"): Shift + Seq opens the mixer's OVERVIEW; again, back to where it was opened from, as a page opened by
// its own button goes back. The panel prints STEP EDIT under SEQ: this one Shift job differs from its print, his call.
// Step Edit stays on the Menu's GO (pad 7); PAD FX + KNOB FX still opens the OVERVIEW.
void overview_toggle(Context& c) {
    auto& ui = c.ui;
    ui.shift_used = true;
    if (ui.page == PageId::Overview) { c.back(); return; }
    c.open(PageId::Overview);
}
} // namespace

void seq_press(Context& c, bool pressed) {
    auto& ui = c.ui;
    if (pressed) {
        if (ui.shift) { overview_toggle(c); return; }
        ui.seq_held = true; ui.seq_used = false; ui.seq_left = false;
        ui.seq_down = c.now;
        ui.chain_building = false; // the first pad tapped in this hold starts a chain
        return;
    }
    if (!ui.seq_held) return;
    if (ui.seq_print) { // freeze plan F2c: Seq let go after Sample Record: the patterns frozen as they stand
        ui.seq_held = false; ui.seq_left = false;
        c.seq_print_end();
        return;
    }
    bool tap = !ui.seq_used && c.now - ui.seq_down < seq_sheet_ms;
    ui.seq_held = false; ui.seq_left = false;
    // A COPY armed under SEQ waits for SEQ's pads: let go of SEQ away from Sequences, and it is off.
    if (ui.copying == UiState::Copying::Scenes && ui.page != PageId::Scenes) { ui.stop_copying(); c.notice("Copy off"); }
    if (!tap) return;
    if (ui.shift) overview_toggle(c); // Shift came down during the tap
    else c.open(seq_tap_page(ui));
}

// Found OS 0.10 (the mockup's screen 2, settled 2026-11-29): with SEQ held the pads are the sequences, as on Sequences:
// a press picks that sequence (it plays when the one playing ends; stopped, at once), Erase + pad clears it (asked
// first), and after Shift + Erase a pad is where the sequence in hand is copied. Seq held + Sample Record still
// freezes the selected track's patterns pad by pad.
bool seq_pad(Context& c, unsigned pad, bool down) {
    auto& ui = c.ui;
    const uint16_t bit = uint16_t(1u << (pad % 16));
    if (!down) { // a pad pressed under SEQ: its release is the layer's too
        if (!(ui.seq_pads & bit)) return false;
        ui.seq_pads = uint16_t(ui.seq_pads & ~bit);
        return true;
    }
    if (!ui.seq_held) return false;
    ui.seq_pads = uint16_t(ui.seq_pads | bit);
    const unsigned n = ui.pad_pattern(pad); // the sequence under it, in the bank in view (Seq held + Pad Bank)
    if (ui.seq_held) ui.seq_used = true;
    if (ui.seq_print) { c.seq_print_pad(pad); return true; } // freeze plan F2c: that pattern frozen or thawed
    if (ui.copying == UiState::Copying::Scenes) { scene_copy_pad(c, pad); return true; } // Shift + Erase: where it goes
    if (ui.erase) { c.clear_scene(n); return true; }
    if (ui.shift) ui.shift_used = true;
    c.pick_sequence(n);
    return true;
}

bool seq_button(Context& c, SurfaceButton button) {
    auto& ui = c.ui;
    if (!ui.seq_held || button == B::Seq || button == B::Shift) return false;
    ui.seq_used = true; // whatever it does, letting go of Seq then goes nowhere
    switch (button) {
    case B::TopLeft: case B::TopMiddle: case B::TopRight: {
        if (ui.copying == UiState::Copying::Scenes) { // COPY waits for its pad (the mockup's screen 4): B1 CANCEL, B2 and B3 none
            if (button == B::TopLeft) { ui.stop_copying(); c.notice("Copy off"); }
            return true;
        }
        static const PageId editors[] {seq_home, PageId::Roll, PageId::Motion};
        if (button == B::TopRight && !motion_shown(ui, c.pattern())) return true; // Basic: no MOTION key
        ui.seq_left = true; // the sheet stays away: the editor is what was asked for
        c.open(editors[button == B::TopLeft ? 0 : button == B::TopMiddle ? 1 : 2]);
        return true;
    }
    case B::Minus: case B::Plus: { // Found OS 0.10: the sequence before or after the one in hand, picked
        if (ui.shift) return false; // undo / redo, as printed
        int from = int(c.project.scene % pattern_count), way = button == B::Plus ? 1 : -1;
        int to = std::clamp(from + way, 0, int(pattern_count) - 1);
        if (to == from) { c.notice(way > 0 ? "SEQ " + std::to_string(pattern_count) + " is the last" : std::string("SEQ 1 is the first")); return true; }
        c.pick_sequence(unsigned(to));
        return true;
    }
    case B::SampleRecord: // freeze plan F2c: the pattern pads freeze or thaw their patterns until Seq is let go
        if (ui.shift) return false; // Audio Recall, as printed
        if (!ui.seq_print) c.seq_print_start();
        return true;
    case B::WheelPush:
        ui.bpm_tenths = !ui.bpm_tenths;
        c.notice(ui.bpm_tenths ? "Tempo by tenths" : "Tempo by whole BPM");
        return true;
    default: return false; // the transport and the rest keep their jobs
    }
}

bool seq_wheel(Context& c, int delta) {
    auto& ui = c.ui;
    if (!ui.seq_held) return false;
    ui.seq_used = true;
    c.set_tempo(int(c.tempo_now()) + delta * (ui.bpm_tenths ? 1 : 10));
    return true;
}

bool pattern_copy_pad(Context& c, unsigned pad) {
    auto& ui = c.ui;
    if (ui.copying != UiState::Copying::Patterns) return false;
    pad = ui.pad_pattern(pad); // in the bank in view: Seq held + Pad Bank between the two takes it to another
    if (ui.seq_held) ui.seq_used = true;
    if (ui.copy_from < 0) { // first the pattern to copy (this track), then where (this or another track)
        if (c.patterns.at[ui.track][pad].empty()) { c.notice(name_of(pad) + " is empty"); return true; }
        ui.copy_from = int8_t(pad); ui.copy_track = ui.track;
        return true;
    }
    if (ui.copy_track == ui.track && unsigned(ui.copy_from) == pad) return true;
    std::string what = "Copy " + name_of(unsigned(ui.copy_from)) + " to " + name_of(pad);
    c.edit_pattern(ui.track, pad, what.c_str(), [&] { c.copy_pattern(ui.track, unsigned(ui.copy_from), pad, ui.copy_track); });
    c.notice(what);
    ui.stop_copying();
    return true;
}

} // namespace melodee
