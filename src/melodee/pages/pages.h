// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/pages/page.h"
#include "melodee/ui/chrome.h"

// Each page file defines one of these; pages.cpp maps PageId to them.
namespace melodee {
// Song's export sheet (SHIFT + B1 on Song; Melodee's, pages/song_export_sheet.cpp): B1 CANCEL, the wheel and B2 what it
// makes (a mixdown, stems, a MIDI file, an MPC 3 project, a Live Set), B3 the song as a new pattern; `h` its header.
// (Found OS 0.10.21, Stage 3b: Melodee's clip-lane Song page and its jobs, markers, Chop, Erase, Copy, Repeat and Loop on
// a clip, went; Song is blocks, pages/song_blocks_page.cpp.)
void draw_song_export(ui::Paint& p, const Snapshot& s, const ui::Header& h);
// Sequence n as the Song page lays a block of it out (pages/song_blocks_page.cpp), from the screen's copy (Snapshot's
// sketches), as model/song_blocks.h sequence_facts() works it out from the patterns; the previews lay songs out by it.
struct SequenceFacts;
SequenceFacts song_facts(const Snapshot& s, unsigned n);
// Erase tapped and Shift + Erase on the page in view (shell/erase_copy.h): a chain's effect in focus out, or again
// after itself; the project under Project's cursor deleted (tapped twice) or duplicated. False with nothing there.
bool chain_erase(Context& c);
bool chain_copy(Context& c);
bool project_erase(Context& c);
bool project_copy(Context& c);
// The Project list's folder listed: the cursor onto the entry it was to land on (Context::project_row_path).
void project_listed(Context& c);
// Project's list up a folder (BACK, Shift + Push), on the folder it came out of: from the list's top to the card's
// own top (":card"); false at the card's top or the internal drive's, where BACK leaves the list.
bool project_folder_up(Context& c);
extern const PageSpec stage_page, keys_page, sounds_page, edit_page, roll_page, motion_page, song_page, input_config_page,
    rack_page, bus_page, master_page,
    pads_page, samples_page, chop_page,
    record_page, project_page, tempo_page,
    pad_edit_page, play_edit_page, envelope_page, filter_page, follow_page, cloud_page, layers_page, mod_page, scenes_page,
    punch_page, settings_page, about_page, pad_fx_page, time_correct_page, step_edit_page,
    pad_mix_page, pad_filter_page, filter_env_page, knob_fx_page, compressor_page, flex_beat_page,
    fader_page, midi_config_page, card_access_page, looper_page, plugins_page,
    plugin_presets_page, print_page, auto_sample_page,
    mixer_page, generate_page, new_project_page, overview_page;
// Found OS 0.10 (the Sequences and Song mockup, screens 1 to 4 and 8): the Sequences picture, the page's and SEQ held's
// alike (pages/scenes_page.cpp): `keys` on B1-B3, the header, the bank's sixteen sequences as the pads sit, NOW and
// NEXT (or where a copy goes) beside them, a dot a track, and the knob strip.
void draw_sequences(ui::Paint& p, const Snapshot& s, const ui::SoftKeys& keys);
// Found OS 1.0.1: what NOW says of a sequence with no name: "No name" with anything in it or Frank live there, else "Empty".
const char* unnamed_sequence(const Snapshot& s, unsigned n);
// Sequence n's key as it shows: "A Minor" (its own, else the project's).
juce::String sequence_key_text(const Project& project, unsigned n);
// Found OS 0.9.1: PAD FX held on a Generate kit, its punch-ins filling the screen below the header (punch_page.cpp).
void draw_generate_punch_sheet(ui::Paint& p, const Snapshot& s);
// Found OS 0.9.2: Pad FX's header, the PAD FX chip and the bank's name (pages/punch_page.cpp).
ui::Header pad_fx_header(const Snapshot& s);
// Found OS 0.9.2: the bar's name column on Pad FX, px (68 before: "Sweep down" needs 65.3 of its 66 in IBM Plex).
constexpr float pad_fx_name_column = 72;
// Shift + pad on Samples: the file under the cursor onto the next empty pad (false elsewhere).
bool samples_shift_pad(Context& c);
// The sampler's ten pages share their soft keys: B1 / B2 / B3 their groups, as the MPC (sampler_common.cpp, shell/sampler_map.h).
ui::SoftKeys sampler_keys(PageId page, juce::Colour colour);
void sampler_soft(Context& c, int key);
}
