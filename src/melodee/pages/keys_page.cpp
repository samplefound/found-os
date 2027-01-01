// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// KEYS (Sample's third stop on a synth): what the pads play, the sixteen
// pads filling the picture as they sit: each its note large and its degree
// in the scale small, the roots filled in the track's colour, the pad played
// white. The key and scale are the header's chip (Chromatic, or 16 Levels'
// note, when the layout is that). K1 root, K2 scale, K3 layout. Push opens
// Edit, the engine's every page.
//
// Found OS, an instrument (a keygroup or plug-in track): one note a pad, PAD BANK its octave, banks A-H as on the
// Live 3 (the header's pill says the bank), Minus / Plus nothing; no 16 Levels and no Transpose. A pad past MIDI 127
// is dark. A MIDI track keeps Melodee's: Shift + K3 transposes the pads by semitones, Minus / Plus the octave.
// Melodee's Chords and Prog layouts (and STORE, which made a Prog pad of the notes held) are gone: Render is the
// only way to chords (Worn PK, 2026-11-27).
//
// Drums (K3's layout on a MIDI track; Found OS 0.8.6: no longer a plug-in track's): the pads as a
// kit's, notes 36 up whatever the key, each named by a drum plug-in's voice
// there when one has them (else its note, a pad without a voice dark), the drum hit last in the
// track's colour. The chip says DRUMS, the pill the bank; Minus / Plus (and
// Pad Bank) step the bank, A-D.
//
// Found OS, Render (K3's last layout on a keygroup or synth track, shell/render_pads.h): the Chords page Worn PK
// approved in mockup 1 (option B, Names): each pad one of Render's chords as the pads sit, its name, its numeral in
// its row and a slash bass on the right under it, a stripe in its band's color (the palette's first five track
// colors: major, minor, sus, dominant, aug as tracks 1 to 5); the last pad played ringed, a held pad filled in its
// band's color. The header names the key and scale Render plays in and its genre. K1 the last pad's voicing, K2
// Strum, K3 Direction; Shift: Genre, Size, Bass. The wheel deals all four rows a take on, or with pads held their
// rows; with Minus held it sets Deviation, with Plus held Humanize (Worn PK, 2026-11-27), and a tap of either does
// nothing, as on every instrument's Keys page (shell/shell.cpp).
//
// Found OS 0.10.31, Render versions (Worn PK, 2026-12-08, settled from ~/_MPCdev/mockups/render-versions/, option A):
// while a pad is held, B1 SUS, B2 COLOR and B3 FLIP step it through its versions in place (render/versions.h), each key
// with a dot for each version its family offers, the one playing lit; let go and the pad keeps it, and the keys are
// INFO, PLUG-IN and ARP again. A pad playing a version has a folded corner, and names its notes out of the key on the
// right of its second line in the track's opposite color (Claude's calls on the mockup, taste calls).
//
// Found OS 0.10.38, chord tones (shell/chord_tones.h; settled by Worn PK 2026-12-10 from mockups/borrowed/): on a keygroup
// or plug-in track in Scale or Chromatic, the last Render chord heard is named in the header after the bank, in its
// track's color, and each pad playing one of its notes has a stripe in that color on its left edge.
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/render_pads.h"
#include "melodee/ui/widgets.h"

namespace melodee {
namespace {
using namespace ui;

// Render's chords as the pads sit (Snapshot::render_chords, the MIDI thread's): top row pads 13 to 16.
void draw_render(Paint& p, const Snapshot& s) {
    const auto& track = s.track();
    const auto& r = s.render_chords;
    auto c = colour_of(s);
    Header h = header_of(s);
    const unsigned scale = render_scale(s.project.scale); // what Render plays: the project's scale, or the nearest of its nine
    h.left.push_back(chip(juce::String(note_letter(s.project.root)) + " " + scales()[scale].name, c));
    h.left.push_back(pill(render::genre_word[std::min<unsigned>(track.render.genre, 6)]));
    h.right.push_back(tag_of(s, s.ui.track));
    // Found OS 0.10.31: a pad held, its versions on B1 to B3, the family it plays lit and its dot.
    const int held_pad = r.shown ? render_version_pad(r.held, r.last) : -1;
    if (held_pad >= 0) {
        const unsigned v = r.version[size_t(held_pad)];
        ui::SoftKeys keys {{"SUS", "COLOR", "FLIP"}, v ? int((v - 1) / 4) : -1, c};
        for (size_t f = 0; f < 3; ++f) keys.dots[f] = r.counts[size_t(held_pad)][f];
        if (v) keys.dot_at[size_t((v - 1) / 4)] = uint8_t((v - 1) % 4);
        frame(p, s, keys, h);
    } else {
        frame(p, s, sound_keys(s), h);
    }
    const juce::Colour opposite = colour::opposite(s.ui.track);
    // Render's bands (major, minor, dominant, sus, aug) in tracks 1, 2, 4, 3 and 5's colors: Render x FM-1's order.
    static constexpr unsigned band_track[5] {0, 1, 3, 2, 4};
    constexpr float pitch_w = zone::width / 4, pitch_h = zone::picture_h / 4, top = zone::picture_y, stripe = 3, ch = pitch_h - 1;
    grid_lines(p, 0, top, pitch_w, pitch_h);
    for (unsigned pad = 0; pad < 16; ++pad) {
        unsigned row = 3 - pad / 4, column = pad % 4;
        const float x = column * pitch_w, y = top + row * pitch_h, w = column < 3 ? pitch_w - 1 : pitch_w;
        if (!r.shown) { p.fill(x, y, w, ch, colour::quiet, 3); continue; } // a moment before the chords are made
        const bool held = r.held >> pad & 1, last = pad == r.last;
        const juce::Colour band = track_colour(band_track[r.band[pad] % 5]);
        p.fill(x, y, w, ch, held ? band : colour::surf, 3);
        if (!held) p.fill(x, y, stripe, ch, band, 1.5f);
        if (last && !held) p.ring(x, y, w, ch, colour::text, 3, 1.5f);
        const bool version = r.version[pad] != 0;
        if (version) { // Found OS 0.10.31: a folded corner, this pad plays a version, not the chord Render dealt
            const float fold = 8, in = last && !held ? 1.5f : 0;
            juce::Path corner;
            corner.addTriangle(x + w - in - fold, y + in, x + w - in, y + in, x + w - in, y + in + fold);
            p.g.setColour(held ? colour::bg : band);
            p.g.fillPath(corner);
        }
        const juce::String outside = juce::String::fromUTF8(r.outside[pad].data());
        juce::String name = juce::String::fromUTF8(r.name[pad].data()), bass;
        // A slash bass goes on the second line, unless that line names notes out of the key: then it stays in the name.
        if (int slash = name.indexOfChar('/'); slash > 0 && outside.isEmpty()) { bass = name.substring(slash); name = name.substring(0, slash); }
        const float tx = x + stripe + 5, tw = w - stripe - 9, nw = version ? tw - 7 : tw;
        const auto fg = held ? colour::bg : colour::text, under = held ? colour::bg.withAlpha(0.75f) : colour::mid;
        p.text(name, tx, y + 1, nw, 18, p.fit(name, plain(fg, type::list, Weight::SemiBold), nw, type::floor));
        p.text(juce::String::fromUTF8(r.numeral[pad].data()), tx, y + 17, tw, 14, plain(under, type::small, Weight::Medium));
        if (bass.isNotEmpty()) p.text(bass, tx, y + 17, tw, 14, plain(under, type::small, Weight::Medium), juce::Justification::centredRight);
        if (outside.isNotEmpty())
            p.text(outside, tx, y + 17, tw, 14, plain(held ? colour::bg : opposite, type::small, Weight::Bold), juce::Justification::centredRight);
    }
}

void draw(Paint& p, const Snapshot& s) {
    const auto& track = s.track();
    if (render_pads(track)) { draw_render(p, s); return; } // Found OS
    auto c = colour_of(s);
    Header h = header_of(s);
    bool drums = drum_pads(track);
    if (drums) {
        h.left.push_back(chip("DRUMS", c));
        h.left.push_back(pill(juce::String("BANK ") + juce::String::charToString(juce::juce_wchar('A' + drum_bank(track)))));
    } else { // the key the pads play in: the root and the scale (or Chromatic, or 16 Levels' note)
        juce::String key = track.layout == PadLayout::Levels ? juce::String(note_name(track.last_note)) + " LEVELS"
                         : juce::String(note_letter(s.project.root)) + " " + (track.layout == PadLayout::Chromatic ? juce::String("Chromatic")
                                                                                                                    : juce::String(scales()[s.project.scale % scales().size()].name));
        h.left.push_back(chip(key, c));
        if (octave_banks(track)) { // Found OS: an instrument's octave is its bank, A-H (model/scales.h)
            h.left.push_back(pill(juce::String("BANK ") + juce::String::charToString(juce::juce_wchar('A' + octave_bank(track)))));
        } else {
            juce::String octave = "OCT " + juce::String(track.octave);
            if (track.transpose) octave += juce::String::fromUTF8(" \xc2\xb7 ") + (track.transpose > 0 ? "+" : juce::String::fromUTF8("\xe2\x88\x92")) + juce::String(std::abs(track.transpose)) + " st";
            h.left.push_back(pill(octave));
        }
    }
    // Found OS 0.10.38 (shell/chord_tones.h): the last Render chord heard, named in its track's color, and a stripe in
    // that color on each of its notes' pads.
    const auto& tones = s.ui.chord_tones;
    const bool lit = !drums && chord_tones_shown(s.project, tones, s.ui.settings.chord_tones, track);
    const juce::Colour tone = lit ? track_colour(unsigned(tones.track)) : c;
    if (lit && tones.name[0]) { // the header's third: kept over the track tag's names, dropped only past them (ui/chrome.cpp)
        auto named = pill(juce::String(tones.name), tone);
        named.third = true;
        h.left.push_back(named);
    }
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, sound_keys(s), h);

    std::array<uint8_t, 12> degrees {};
    unsigned in_scale = scale_degrees(s.project.scale, degrees);
    auto degree_of = [&](int key) { // its place in the scale, 1-based; 0 outside it
        int offset = ((key - int(s.project.root)) % 12 + 12) % 12;
        for (unsigned d = 0; d < in_scale; ++d) if (degrees[d] == offset) return int(d) + 1;
        return 0;
    };
    constexpr float pitch_w = zone::width / 4, pitch_h = zone::picture_h / 4, top = zone::picture_y, ch = pitch_h - 1;
    grid_lines(p, 0, top, pitch_w, pitch_h);
    for (unsigned pad = 0; pad < 16; ++pad) {
        unsigned row = 3 - pad / 4, column = pad % 4;
        const float x = column * pitch_w, y = top + row * pitch_h, w = column < 3 ? pitch_w - 1 : pitch_w;
        bool held = s.ui.held_pads & (1u << pad);
        auto note = pad_note(s.project, track, pad);
        if (drums) { // the voice there by name, else its note; no voice at all: dark
            const char* voice = s.ui.drum_voices.at(note.key);
            bool last = note.key == int(track.last_note), silent = !voice && s.ui.drum_voices.any();
            p.fill(x, y, w, ch, held ? colour::text : last ? c : silent ? colour::quiet : colour::surf, 3);
            juce::String label = voice ? juce::String(voice) : juce::String(note_name(note.key));
            auto style = plain(held || last ? colour::bg : silent ? colour::dim : colour::text, type::body, Weight::SemiBold);
            p.text(label, x + 7, y, w - 14, ch, p.fit(label, style, w - 14, type::floor));
            continue;
        }
        if (note.key < 0) { p.fill(x, y, w, ch, colour::quiet, 3); continue; } // Found OS: past MIDI 127, silent and dark
        p.fill(x, y, w, ch, held ? colour::text : note.root ? c : colour::surf, 3);
        if (lit && chord_tone(tones, note.key)) p.fill(x, y, 3, ch, tone, 1.5f); // as Render's band stripe
        auto fg = held || note.root ? colour::bg : colour::text;
        p.text(note_name(note.key), x + 7, y, w - 30, ch, plain(fg, type::list, Weight::SemiBold));
        int degree = track.layout == PadLayout::Chromatic ? 0 : degree_of(note.key);
        if (degree) p.text(juce::String(degree), x + w - 27, y + 3, 20, 14, plain(held || note.root ? colour::bg.withAlpha(0.7f) : colour::dim, type::small, Weight::SemiBold),
                           juce::Justification::centredRight);
    }
}
} // namespace

void push(Context& c) { if (c.track().used()) c.open(PageId::Edit); } // the engine's every page (Stage holds the quick ones)
void wheel(Context& c, int delta) {
    if (render_pads(c.track())) c.render_wheel(delta); // Found OS: deals; Minus or Plus held, Deviation or Humanize
}
void soft(Context& c, int key) { play_soft(c, key); }
const PageSpec keys_page {draw, play_pad, wheel, push, soft, octave};

} // namespace melodee
