// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/shell/pad_bank.h"
#include "melodee/model/scales.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/context.h"
#include "melodee/shell/mixer_channels.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/track_copy.h"
#include "melodee/model/slice_banks.h"
#include "melodee/model/sequence_columns.h"
#include <algorithm>

namespace melodee {
namespace {
void say_bank(Context& c) {
    const auto& t = c.track();
    c.notice(std::string("Bank ") + char('A' + t.bank % sampler_banks));
}

// Seq held, or Sequences: the bank of sequences in view, A-H round, and what it holds. Found OS 0.10.7: named as the
// sequences they are ("Bank B: SEQ 17-32"), empty when no sequence there is made; freezing, when the selected track has
// nothing there (Worn PK, 2026-12-01: the unit's pattern leftovers go).
void step_pattern_bank(Context& c, int way) {
    auto& ui = c.ui;
    ui.seq_used = true; // letting go of Seq then opens nothing
    int banks = int(pattern_banks);
    ui.pattern_bank = uint8_t((int(ui.pattern_bank % banks) + way % banks + banks) % banks);
    unsigned t = ui.track % track_count, with = 0;
    for (unsigned n = 0; n < pattern_pads; ++n)
        with += ui.seq_print ? !c.patterns.at[t][ui.pad_pattern(n)].empty() : !sequence_blank(c.project, c.patterns, ui.pad_pattern(n));
    unsigned first = ui.pattern_bank * pattern_pads + 1;
    c.notice(std::string("Bank ") + char('A' + ui.pattern_bank) + ": SEQ " + std::to_string(first) + "-" + std::to_string(first + 15) +
             (with ? "" : ", empty"));
}

// Chop: the next sixteen slices on the pads, round (A 1-16, B 17-32 ...), the bank's first slice in hand. The
// track's own bank stays as it was.
void step_slice_bank(Context& c, int way) {
    auto& ui = c.ui;
    const unsigned count = ui.slices.count;
    if (!count) { c.notice("No slices"); return; }
    const int banks = int(slice_banks(count)), was = int(slice_bank(ui.chop_slice));
    const int bank = (was + way % banks + banks) % banks;
    if (bank != was) { ui.chop_slice = uint8_t(bank * 16); ui.chop_fine = false; } // the wheel picks slices again
    const unsigned first = unsigned(bank) * 16 + 1, last = std::min(count, first + 15);
    c.notice(std::string("Bank ") + char('A' + bank) + ": slices " + std::to_string(first) + "-" + std::to_string(last));
}

// Roll on a MIDI track: the pads an octave up or down, and the notes they now play.
void step_octave(Context& c, int way) {
    auto& t = c.track();
    t.octave = int8_t(std::clamp(t.octave + way, 0, 7));
    c.notice(std::string("Pads ") + note_name(pad_note(c.project, t, 0).key) + "\xe2\x80\x93" + note_name(pad_note(c.project, t, 15).key));
}

// Found OS: an instrument's octave bank, A-H round as a kit's banks (model/scales.h octave_banks()), and the notes its
// pads now play; on Render's pads nothing is heard to change (Render's chords keep their own octave).
void step_octave_bank(Context& c, int way) {
    auto& t = c.track();
    constexpr int banks = 8;
    t.octave = int8_t((int(octave_bank(t)) + way % banks + banks) % banks);
    const std::string bank = std::string("Bank ") + char('A' + octave_bank(t));
    if (render_pads(t)) { c.notice(bank + ": Render chords stay"); return; }
    int last = -1;
    for (unsigned n = 0; n < 16; ++n) if (pad_note(c.project, t, n).key >= 0) last = pad_note(c.project, t, n).key;
    c.notice(bank + ": " + note_name(pad_note(c.project, t, 0).key) + "\xe2\x80\x93" + note_name(last));
}
} // namespace

void step_bank(Context& c, int way) {
    auto& t = c.track();
    int banks = drum_pads(t) ? int(drum_banks) : int(sampler_banks); // Drums pads: A-D, MIDI's notes 36-99
    t.bank = uint8_t((int(t.bank % banks) + way % banks + banks) % banks);
    // Found OS 0.10.42 (Worn PK, 2026-12-17: "Expectation is Bank C shows C01 by default"): the bank's first pad is
    // the one in hand, so Stage shows it, empty or not, until another is hit (Stage's minus and plus too, sampler_bank()).
    t.last_pad = uint8_t(t.bank * 16);
}

void pad_bank_button(Context& c, bool pressed) {
    auto& ui = c.ui;
    if (pressed) { ui.pad_bank = true; ui.pad_bank_used = false; ui.pad_bank_down = c.now; return; }
    if (!ui.pad_bank) return; // its press went elsewhere (a question took it): no step
    ui.pad_bank = false;
    if (!pad_bank_tap(ui, c.now)) return; // held (for a track, a jump, a copy, or just long): no step; only a tap steps
    if (ui.shift) ui.shift_used = true;
    if (ui.seq_held || ui.page == PageId::Scenes || ui.page == PageId::Song) { step_pattern_bank(c, ui.shift ? -1 : 1); return; } // the sequences' bank (Seq's layer; Song's pads, Found OS 0.10.10)
    if (ui.page == PageId::Punch) { c.step_punch_bank(ui.shift ? -1 : 1); return; } // the next bank of punches
    if (ui.page == PageId::Mixer) { ui.mixer_bank = ui.mixer_bank ? 0 : 1; return; } // the tracks, or the submixes, buses, input and master
    if (ui.page == PageId::Overview) { ui.overview_half = ui.overview_half ? 0 : 1; return; } // Found OS 0.10: tracks 1-8, or 9-16
    if (ui.page == PageId::Chop) { step_slice_bank(c, ui.shift ? -1 : 1); return; } // the next sixteen slices
    if (c.track().engine == EngineKind::Sampler || drum_pads(c.track())) { step_bank(c, ui.shift ? -1 : 1); say_bank(c); return; }
    if (octave_banks(c.track())) { step_octave_bank(c, ui.shift ? -1 : 1); return; } // Found OS: an instrument's octave, on any page
    if (ui.page == PageId::Roll) step_octave(c, ui.shift ? -1 : 1); // Roll on a MIDI track: −/+ are its pitch
}

bool pad_bank_move(Context& c, int way) {
    auto& ui = c.ui;
    if (!ui.pad_bank || !way) return false;
    ui.pad_bank_used = true;
    if (ui.seq_held || ui.page == PageId::Scenes || ui.page == PageId::Song) step_pattern_bank(c, way);
    else if (ui.page == PageId::Punch) c.step_punch_bank(way);
    else if (ui.page == PageId::Mixer) ui.mixer_bank = way > 0 ? 1 : 0;
    else if (ui.page == PageId::Overview) ui.overview_half = way > 0 ? 1 : 0; // Found OS 0.10: tracks 9-16, or 1-8
    else if (ui.page == PageId::Chop) step_slice_bank(c, way);
    else if (c.track().engine == EngineKind::Sampler || drum_pads(c.track())) { step_bank(c, way); say_bank(c); }
    else if (octave_banks(c.track())) step_octave_bank(c, way); // Found OS: an instrument's octave
    else c.notice("Banks: kit, Drums, instruments");
    return true;
}

bool track_pad(Context& c, unsigned pad) {
    auto& ui = c.ui;
    if (!tracks_on_pads(ui)) return false;
    pad %= track_count;
    if (ui.pad_bank) ui.pad_bank_used = true;
    if (ui.page == PageId::Mixer) ui.mixer_bank = 0; // the mixer shows the track picked
    if (ui.erase && ui.copying != UiState::Copying::Tracks) { // Erase + pad: that track cleared, once B3 says so
        c.select_track(pad);
        if (ui.recording) c.notice("Clear track: not in a take");
        else if (!track_clearable(c.project.tracks[pad], c.patterns.at[pad])) c.notice("Track " + std::to_string(pad + 1) + " is empty");
        else ask(c, UiState::Ask::ClearTrack, int(pad));
        return true;
    }
    if (ui.copying != UiState::Copying::Tracks) { c.select_track(pad); offer_new_track(c); return true; }
    if (ui.copy_from < 0) { // the track to move or copy
        if (!track_clearable(c.project.tracks[pad], c.patterns.at[pad])) { c.notice("Track " + std::to_string(pad + 1) + " is empty"); return true; }
        ui.copy_from = int8_t(pad);
        c.select_track(pad);
        return true;
    }
    if (unsigned(ui.copy_from) == pad) return true; // then where it goes
    if (ui.moving) move_track(c, unsigned(ui.copy_from), pad); // the track in hand goes with it
    else copy_track(c, unsigned(ui.copy_from), pad);
    c.select_track(pad);
    ui.stop_copying();
    return true;
}

bool track_soft(Context& c, int key) {
    bool moving = c.ui.moving;
    auto did = track_key(c.ui, key);
    if (did == TrackKey::Ended) c.notice(moving ? "Move off" : "Copy off");
    if (did == TrackKey::Tracks && !mixer_ladder_page(c.ui.page)) c.open(PageId::Overview); // B1 TRACKS: the mixer, on its OVERVIEW (Found OS 0.10)
    return did != TrackKey::Ignored;
}

} // namespace melodee
