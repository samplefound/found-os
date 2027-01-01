// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10: the Mixer's OVERVIEW, the page Found OS opens on. Worn PK, 2026-11-30: "I think I want a new page that is
// part of the Mixer. It shows all the tracks and what type of track it is and what is loaded on it. On the right side
// are the first 16 sequences that you can scroll through and see what tracks are active in the sequences. I'll never
// use more than 8 sequences so it can even be limited to 8 for spacing." Settled the same day as the mockup's layout B
// (mockups/mixer-overview, overviewB in make/overview.swift, whose geometry this keeps): a grid, the tracks down and
// sequences 1 to 8 across, eight tracks at a time.
//
// A row a track: its number in its color, its type's icon (the new-track chooser's), its name (Track::name, so a name
// given on the Name sheet shows) fitted down to 12 px and then shortened as the app shortens names; an empty track its
// number dim and "Empty" (Found OS 0.10.32: a template track its name, dim). A column a sequence: its number on top (the sequence in hand bold, a used one mid, a blank
// one dim), the one in hand on a band; a square a cell, filled in the track's color where the track's pattern n holds
// anything (model/sequence_columns.h pattern_holds), a ring where not; a blank sequence's column has none. Found OS
// 0.10.3: where a Generate kit plays live, a ring in the track's color with a dot in it. Found OS 0.10.21 (Worn PK,
// 2026-12-06, the Stage 3b mockup's 2B: "B"): a track muted in a sequence (model/scene_links.h scene_muted), in that
// sequence's cell only, a ring in the track's color with a red slash (the record red); nothing else on the row changes.
// The selected track's row raised and ringed.
//
// The header: OVERVIEW, the tracks in view and the project's name, nothing more. B1-B3 are the mixer's SENDS, EQ and
// COMP, none lit: each opens the strips on that block (Claude's call, open to Worn PK's review). The pads pick the
// track, as the mixer's do (an empty one: its new-track cards), and a track in the other half flips the view to it;
// PAD BANK flips it (shell/pad_bank.cpp). Found OS 0.10.35: COPY (SHIFT + ERASE) and ERASE held make the pads the
// sequences, for the selected track's part of one (shell/erase_copy.h). The encoder turned picks the next track,
// pushed opens it (Found OS 0.10.2: the page a SAMPLE tap opens; an empty one, its cards). The plain knobs do nothing
// here; SHIFT + K1 KEY, K2 SCALE, K3 TEMPO set the sequence in hand's (Found OS 0.10.35, shell/bindings.cpp); the fader
// is the selected track's level, as on the mixer. Minus / Plus tapped pick the sequence before or after (Found OS
// 0.10.36); Plus held: the strips; on them, Minus held comes back here (shell/mixer_channels.h MixerLadder).
#include "melodee/model/scales.h"
#include "melodee/model/scene_links.h"
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/erase_copy.h"
#include "melodee/shell/features.h"
#include "melodee/shell/mixer_channels.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/sample_mode.h"
#include <algorithm>
#include <string>

namespace melodee {
namespace {
using namespace ui;

// The mockup's geometry (overviewB): the sequences' columns from x 186, 16 px apart; the rows from y 60, 22 px apart
// and 20 tall; the name at x 43, 138 px wide; the band of the sequence in hand from under the header to the foot.
constexpr unsigned shown_sequences = 8, shown_tracks = 8;
// Found OS 0.10.45 (the restyle's mockup, mpc-dev mockups/found-os-restyle): hairlines between the rows from edge to
// edge, the cells 11 px and square, the columns of blank sequences past the last used one hatched.
constexpr float grid_x = 185, column_w = 16, grid_top = 61, row_pitch = 22, row_h = row_pitch - 1;
constexpr float numbers_y = 45;
constexpr float number_x = 9, icon_x = 25, name_x = 43;
constexpr float row_w = grid_x - 1, name_w = grid_x - 3 - name_x - 2;
constexpr float cell = 11;

// A track's type as the new-track chooser draws it (pages/stage_page.cpp): Drum the pads, Sample the scissors, Keygroup
// the keyboard, Plugin the plug, Audio the wave; a MIDI track (an older project's) the DIN socket.
Icon type_icon(const Track& t) {
    if (t.engine == EngineKind::Sampler) return t.sample_kit() ? Icon::Scissors : Icon::Pads;
    return engine_icon(t.engine);
}

// Its name as the mixer's card and the header's tag show it (name_case); one with none, its engine's word.
juce::String track_title(const Track& t) { return t.name[0] ? shown_name(t.name) : engine_word(t.engine); }

// The sequence in hand: stopped, the project's; playing, the one playing (as Sequences' NOW, pages/scenes_page.cpp).
unsigned sequence_in_hand(const Snapshot& s) {
    return s.playing ? unsigned(std::max<int>(s.ui.seq_now, 0)) % pattern_count : s.project.scene % pattern_count;
}

// Sequence n in use (model/sequence_columns.h sequence_used): a Scene of its own, or something on a track.
bool sequence_shown(const Snapshot& s, unsigned n) {
    if (!s.project.scenes[n % pattern_count].plain()) return true;
    for (unsigned t = 0; t < track_count; ++t) if (s.sketches[t][n % pattern_count].holds) return true;
    return false;
}

void draw(Paint& p, const Snapshot& s) {
    const bool basic = !full_features(s.ui);
    const unsigned half = s.ui.overview_half % 2, hand = sequence_in_hand(s), selected = s.ui.track % track_count;
    std::array<bool, shown_sequences> used {};
    for (unsigned n = 0; n < shown_sequences; ++n) used[n] = sequence_shown(s, n);

    // The sequence in hand's column, behind the rest; then the columns' numbers.
    unsigned last = hand < shown_sequences ? hand + 1 : 0; // the columns in use, the one in hand among them; the rest have nothing
    for (unsigned n = 0; n < shown_sequences; ++n) if (used[n]) last = std::max(last, n + 1);
    const float blank_x = grid_x + float(last) * column_w + (last < shown_sequences ? 2 : 0);
    if (hand < shown_sequences) p.fill(grid_x + float(hand) * column_w, zone::picture_y, column_w, zone::height - zone::picture_y, colour::surf);
    for (unsigned n = 0; n < shown_sequences; ++n) {
        const auto ink = n == hand ? colour::text : used[n] ? colour::sec : colour::dim;
        p.text(juce::String(n + 1), grid_x + float(n) * column_w, numbers_y, column_w, 13, plain(ink, type::small, Weight::Bold), juce::Justification::centred);
    }

    // A row a track of the eight in view.
    for (unsigned r = 0; r < shown_tracks; ++r) {
        const unsigned t = half * shown_tracks + r;
        const auto& tr = s.project.tracks[t];
        const auto c = track_colour(t);
        const float y = grid_top + float(r) * row_pitch + 1, mid = y + (row_h - 1) / 2; // the row under its hairline
        p.across(0, y - 1, r ? blank_x : float(zone::width), r > 0);
        if (t == selected) {
            p.fill(0, y, row_w, row_h, colour::raised, 4);
            p.ring(0, y, row_w, row_h, colour::text, 4);
        }
        p.text(juce::String(t + 1), number_x, mid - 7, 16, 14, plain(tr.used() ? c : colour::dim, type::small, Weight::Bold));
        if (!tr.used()) { // Found OS 0.10.32: a template track keeps its name, dim, until its type is picked
            if (tr.name[0]) {
                const juce::String waiting = shown_name(tr.name);
                const auto style = p.fit(waiting, plain(colour::dim, type::body, Weight::Medium), name_w, 12);
                p.text(shortened(p, waiting, style, name_w), name_x, mid - 8, name_w, 16, style);
            } else p.text("Empty", name_x, mid - 7, 100, 14, plain(colour::dim, type::small, Weight::Medium));
            continue;
        }
        icon(p, type_icon(tr), icon_x, mid - 6, 13, colour::sec, 1.4f);
        const juce::String title = track_title(tr);
        const auto style = p.fit(title, plain(colour::text, type::body, Weight::Medium), name_w, 12);
        p.text(shortened(p, title, style, name_w), name_x, mid - 8, name_w, 16, style);
        for (unsigned n = 0; n < shown_sequences; ++n) {
            if (!used[n]) continue; // a blank sequence: no cells
            const float cx = grid_x + float(n) * column_w + column_w / 2;
            if (scene_muted(tr, n)) { // Found OS 0.10.21: muted in this sequence, slashed from bottom left to top right
                const float x0 = cx - cell / 2, y0 = mid - cell / 2;
                p.ring(x0, y0, cell, cell, c, 2.5f, 1.5f);
                juce::Path slash;
                slash.startNewSubPath(x0 + 1.5f, y0 + cell - 1.5f);
                slash.lineTo(x0 + cell - 1.5f, y0 + 1.5f);
                p.g.setColour(colour::rec);
                p.g.strokePath(slash, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            } else if (generate_pads(tr) && !tr.generate.printed.test(n)) { // Found OS 0.10.3: Generate plays live here
                p.ring(cx - cell / 2, mid - cell / 2, cell, cell, c, 2.5f, 1.5f);
                p.fill(cx - 2.5f, mid - 2.5f, 5, 5, c, 1);
            } else if (s.sketches[t][n].holds) p.fill(cx - cell / 2, mid - cell / 2, cell, cell, c, 2.5f);
            else p.ring(cx - cell / 2, mid - cell / 2, cell, cell, colour::line, 2.5f, 1);
        }
    }

    if (last < shown_sequences) { // sequences 1 to 8 with nothing in them yet, past the last one used
        p.nothing(blank_x, grid_top + 1, zone::width - blank_x, zone::height - grid_top - 1);
        p.down(blank_x - 1, zone::picture_y, zone::height - zone::picture_y);
    }

    // The header (OVERVIEW, the tracks in view, the project's name) and the mixer's keys, none lit; after the grid, so
    // a held key's cards (PAD BANK's, Knob FX's) sit over its last rows.
    Header h = header_of(s);
    h.left.push_back(chip("OVERVIEW", colour::text));
    // Found OS 0.10.35: while COPY is armed, what it copies (the pads are the sequences it goes to); while ERASE is
    // held, what a pad erases from; else the tracks in view.
    const unsigned in_hand = s.project.scene % pattern_count;
    if (s.ui.copying == UiState::Copying::TrackSeq)
        h.left.push_back(pill("COPY TRACK " + juce::String(selected + 1) + juce::String::fromUTF8(" \xc2\xb7 SEQ ") + juce::String(in_hand + 1), colour::text));
    else if (s.ui.erase && s.project.tracks[selected].used()) h.left.push_back(pill("ERASE TRACK " + juce::String(selected + 1), colour::rec));
    else h.left.push_back(pill(half ? "TRACKS 9-16" : "TRACKS 1-8", colour::mid));
    const juce::String name(s.project.name);
    if (name.isNotEmpty()) h.right.push_back(label(shortened(p, name, plain(colour::text, type::body, Weight::Medium), header_room(p, h)), colour::text));
    SoftKeys keys {{"SENDS", basic ? "" : "EQ", basic ? "" : "COMP"}, -1, colour_of(s)};
    if (!basic) { keys.dots[0] = 2; keys.dots[1] = 3; } // as the mixer's: SENDS and FX, the EQ's three groups
    frame(p, s, keys, h);
}

// A pad: its track, as the mixer's SELECT; an empty one opens its new-track cards (back here once it is made). A track in
// the other half flips the view to it (Context::select_track). Found OS 0.10.35: while COPY is armed, or ERASE held, the
// pads are the sequences (shell/erase_copy.h overview_copy_pad(), overview_erase_pad()); ERASE + pad no longer asks to
// clear the pad's track (PAD BANK held + ERASE + pad still does).
void pad(Context& c, unsigned pad, uint8_t, bool down) {
    if (!down) return;
    if (c.ui.copying == UiState::Copying::TrackSeq) { overview_copy_pad(c, pad); return; }
    if (c.ui.erase) { overview_erase_pad(c, pad); return; }
    c.select_track(pad % track_count);
    offer_new_track(c);
}

// The wheel: the next track, as on the mixer's tracks (Claude's call).
void wheel(Context& c, int delta) { c.select_track(unsigned(std::clamp(int(c.ui.track % track_count) + delta, 0, int(track_count) - 1))); }

// Push: into the selected track, the page a SAMPLE tap opens (Found OS 0.10.2, Worn PK on the unit, 2026-11-30: "Expectation
// is you'd press the big knob to go that track ... I'd prefer the knob"); on an empty track its new-track cards; Shift +
// Push names the selected track (shell/shell.cpp), as on the mixer.
void push(Context& c) {
    if (!c.track().used()) { offer_new_track(c); return; }
    if (c.ui.shift) { c.ui.shift_used = true; c.name_track(c.ui.track); return; }
    open_sample_page(c);
}

// B1 SENDS, B2 EQ, B3 COMP: the strips on that block (Basic: SENDS alone).
void soft(Context& c, int key) {
    if (!full_features(c.ui) && key != 0) return;
    mixer_strips_from_overview(c.ui, key % 3);
    c.open(PageId::Mixer);
}

// Minus / Plus tapped: the sequence before or after the one in hand, picked as with SEQ held (shell/seq_layer.cpp:
// playing, it waits for the one playing to end). Found OS 0.10.36 (Worn PK, 2026-12-12: "+ and - moves through the
// sequences"). Held, Plus the strips (shell/mixer_channels.h); SHIFT + Minus / Plus undo and redo before this.
void nudge(Context& c, int way) {
    const int from = int(c.project.scene % pattern_count);
    const int to = std::clamp(from + (way > 0 ? 1 : -1), 0, int(pattern_count) - 1);
    if (to == from) { c.notice(way > 0 ? "SEQ " + std::to_string(pattern_count) + " is the last" : std::string("SEQ 1 is the first")); return; }
    c.pick_sequence(unsigned(to));
}
} // namespace

const PageSpec overview_page {draw, pad, wheel, push, soft, nudge};

} // namespace melodee
