// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/project.h"
#include "melodee/shell/features.h"
#include "melodee/model/scales.h"
#include "melodee/shell/sequences.h"
#include "melodee/shell/ui_state.h"

// The pads chip. When the pads do not play the selected track's sound as it is, the header's first chip names
// what they do (TRACKS, PATTERNS, SEQUENCES, STEPS, PAD FX, LOOPS, LEVELS, ARP), and the button of that job is bright
// (shell/lights.cpp). It is a sign only: no button gets a new press. Sample opens the sound's page, where the
// pads play. "" while they play, while a sheet draws its own pads (the MENU, a question, a name, Exit), while a
// copy, a move or a capture asks for its pads (its prompt has the header), and in mute mode, whose own chip says
// pads or tracks (pages/overlays.cpp). Pure, for the header and the tests.
namespace melodee {

inline const char* pad_job(const Project& project, const UiState& ui) {
    if (ui.menu || ui.ask != UiState::Ask::None || ui.name.open() || ui.exit_open) return "";
    if (ui.copying != UiState::Copying::Off) return ""; // a copy or a move: its prompt says what to pick (Sequences' COPY: the page's own)
    if (ui.pad_bank) return "TRACKS";                                           // Pad Bank held
    if (loop_grid_held(ui)) return "LOOPS";                                     // Loop held: the loop grid
    if (ui.seq_held) return "SEQUENCES";                                         // Found OS 0.10: Seq held, the sequences (0.10.7: freezing them too, the FREEZE pill beside it)
    if (ui.mute_mode()) return "";
    // Found OS 0.9: Pad FX held on a Generate kit, the pads its punch-ins (shell/pad_context.h generate_punch_held()).
    if (const auto& t = project.tracks[ui.track % track_count]; ui.pad_fx_down && !ui.knob_fx_down && !ui.shift && generate_pads(t)) return "PAD FX";
    switch (ui.page) {
    case PageId::Scenes: return ui.track_copy_open() ? "TRACKS" : "SEQUENCES"; // Found OS 0.10.5: Copy Tracks' pads are the tracks
    case PageId::Song: return ui.song_export ? "" : "SEQUENCES"; // Found OS 0.10.10: a pad puts its sequence on the picked block
    case PageId::StepEdit: if (ui.step_pads) return "STEPS"; break;
    case PageId::Punch: return "PAD FX";
    case PageId::Looper: return "LOOPS";
    case PageId::Overview: return ""; // Found OS 0.10: the pads pick tracks there, and the header shows nothing more
    default: break;
    }
    const auto& t = project.tracks[ui.track % track_count];
    if (t.levels || (t.engine != EngineKind::Sampler && t.layout == PadLayout::Levels)) return "LEVELS"; // 16 Levels on
    // Found OS: the arp on changes what a pad plays, so it is named (Worn PK, 2026-11-27), on Render's pads too, whose
    // chords go into it (shell/render_jobs.cpp), but not where Note Repeat takes the pads first (Context::key()).
    if (t.used() && t.arp && !t.repeat) return "ARP";
    return "";
}

} // namespace melodee
