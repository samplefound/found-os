// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/scales.h"
#include "melodee/shell/context.h"

// The MPC's Sample Mode buttons on a kit (parity phase 4): Loop, Shift +
// Chop (Note On), 16 Levels and Shift + 16 Levels (its type), and Sample
// held while a pad picks a kit pad (Found OS 0.9.1: and sounds, but on Step Edit and Roll, shell/shell.cpp). The shell
// hands these buttons here; the Context jobs they call live in sample_mode.cpp.
//
// Sample is the SOUND hub (docs/HUBS_PLAN.md): a tap opens Stage, the
// selected track's sound, from any page, and on Stage goes home (B1's first
// page); it opens no other page. Held: a pad picks a kit pad (Found OS 0.9.1: and sounds, so a kit piece is tuned by
// ear; silent on Step Edit and Roll, as on the MPC), B1-B3 open Stage's sections, and after sample_sheet_ms the screen
// shows the track's pads (Pads on a kit, Keys otherwise) but on Steps and
// Roll, which stay in view with the held sound named in the header.
// Found OS: on a track whose pads are Render's, a tap opens the Chords page (PageId::Keys) instead, its home. Found OS
// 0.9: on a Generate kit, GENERATE (PageId::Generate).
namespace melodee {

constexpr uint32_t sample_sheet_ms = 300;
// Whether the screen shows Sample held's pads now (not on Step Edit and Roll, nor under the Name or Exit sheet).
inline bool sample_sheet_shown(const UiState& ui, uint32_t now) {
    return ui.sample_held && now - ui.sample_down >= sample_sheet_ms && ui.page != PageId::StepEdit && ui.page != PageId::Roll &&
           !ui.name.open() && !ui.exit_open;
}
// Whether Step Edit or Roll name the held sound instead (the editor stays in view).
inline bool sample_held_named(const UiState& ui, uint32_t now) {
    return ui.sample_held && now - ui.sample_down >= sample_sheet_ms && (ui.page == PageId::StepEdit || ui.page == PageId::Roll);
}

// The page whose cards K1-K3 are while Sample is held (Pads on a kit, Keys otherwise: Keys' root, scale and
// layout); PageId::Count when it is not held, on Steps and Roll (their own cards stay) or on an empty track.
inline PageId sample_held_page(const Project& project, const UiState& ui) {
    const auto& t = project.tracks[ui.track % track_count];
    if (!ui.sample_held || ui.page == PageId::StepEdit || ui.page == PageId::Roll || !t.used()) return PageId::Count;
    return t.engine == EngineKind::Sampler ? PageId::Pads : PageId::Keys;
}

// Sample: Shift opens Input Config at once; alone it waits for its release,
// so a pad pressed meanwhile picks a kit pad (and no page opens).
void sample_button(Context& c, bool pressed);
// A SAMPLE tap's page: the selected track's sound (Stage; Render's Chords, GENERATE, an instrument's INFO), as above.
// Found OS 0.10.2: the Mixer's OVERVIEW opens it on an encoder push too (pages/overview_page.cpp).
void open_sample_page(Context& c);
// B1-B3 while Sample is held: Stage on that section. False when Sample is not held.
bool sample_key(Context& c, unsigned key);
// A pad while Sample is held: on a kit it becomes the last pad, silently (Found OS 0.9.1: on Step Edit and Roll; on the
// held sheet the shell plays it as well, shell/shell.cpp). False when Sample is not held there.
bool sample_pad(Context& c, unsigned pad);
void loop_button(Context& c);   // Loop: the last pad loops or not; Shift reverse
void chop_button(Context& c);   // Chop opens Chop; Shift: Note On
// Chop on the last pad, as the Chop button opens it; `manual`: a sample with no chop of its own opens on Manual, not
// the type picked last (Found OS: a Sample track's first sample, shell/new_track.h).
void open_chop(Context& c, bool manual);
void levels_button(Context& c); // 16 Levels on and off (a kit, or a MIDI track); Shift: its type

// 16 Levels held (there is no 16 Levels page): a tap turns it on or off in place, a hold puts its settings on
// K1-K3 of any page (the type, then its two ends, or the key's root and scale) and − / + move its octave or Zones'
// page. Not on an empty track or the Looper. Found OS: nor on an instrument (a keygroup or plug-in track), which has
// no 16 Levels (Worn PK, 2026-11-27: "P3 should only come into play for Drums or Samples").
constexpr uint32_t levels_hold_ms = 300;
inline bool levels_held_cards(const Project& project, const UiState& ui) {
    const auto& t = project.tracks[ui.track % track_count];
    return ui.levels_held && !ui.shift && t.used() && !render_engine(t) && ui.page != PageId::Looper &&
           !ui.name.open() && !ui.exit_open;
}
// − / + while 16 Levels is held: Scale and a kit's Tune an octave, Zones a page of sixteen keys.
void levels_nudge(Context& c, int way);

} // namespace melodee
