// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// SEQUENCES (Seq's home, B1 on the SEQUENCE hub), Found OS 0.10 (the Sequences and Song mockup's screens 1 to 4 and 8,
// settled 2026-11-29: "All picks are fine"). A sequence owns its notes (model/sequence_columns.h). The bank's sixteen
// sequences laid out as the pads sit (pad 1 bottom left; Pad Bank another bank of them), 48 x 32 a cell so "Verse 2"
// and "Chorus" fit at the text floor: the one playing filled (stopped: the one in hand), ringed in the track's color,
// one picked and waiting for it to end blinking, one with notes or a name tinted (the more tracks with notes, the
// darker), one never made plain. Beside them NOW (the sequence playing, its name, "8 bars" and its key, bold when the
// key is its own), NEXT (what plays when it ends, "when SEQ 2 ends" in amber) and a dot a track: solid where the track
// has notes in that sequence, faint where it has none, red where it is muted there, a line for a free track. COPY
// (Shift + Erase) draws where the copy goes instead of NEXT. SEQ held draws the same picture over any page
// (draw_sequences(), pages/seq_sheet.cpp).
// A pad picks its sequence (it plays when the one playing ends; stopped, at once; a blank one is made 4 bars at the
// project's tempo, key and scale: Context::pick_sequence). Erase + pad clears it (asked first when it holds notes).
// Shift + Erase, then a pad: the sequence in hand copied there (shell/erase_copy.h), asked first when that one is in
// use; B1 or Erase stops it. K1 BARS and K2 TEMPO set the sequence in hand on every track (shell/bindings.cpp). Push
// names it, the wheel sets its tempo, Shift + wheel its color (issue 19: its cell and pad in it; Shift held shows it).
// Minus / Plus move the track. Shift + B2: Copy Tracks (Found OS 0.10.5, draw_track_copy() below).
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/model/scales.h"
#include "melodee/model/scene_links.h"
#include "melodee/shell/erase_copy.h"
#include "melodee/shell/sequences.h"
#include "melodee/ui/widgets.h"
#include <algorithm>

namespace melodee {
using namespace ui;

namespace {
// The cells: 48 px, where Melodee's were 41 (measured in the mockup: 41 cuts "Verse 2" to "Verse" and "Chorus" to
// "Choru"), so a name reads at the text floor.
constexpr float pitch_w = 51, pitch_h = zone::picture_h / 4, cell_w = pitch_w - 1, cell_h = pitch_h - 1, grid_w = 4 * pitch_w, grid_h = 4 * pitch_h;

// How many tracks have notes in sequence n.
unsigned tracks_with_notes(const Snapshot& s, unsigned n) {
    unsigned with = 0;
    for (unsigned t = 0; t < track_count; ++t) with += s.project.tracks[t].used() && s.sketches[t][n % pattern_count].notes;
    return with;
}

// Sequence n's length in whole bars: every track's pattern n is one length (the longest, should one differ).
unsigned sequence_bars(const Snapshot& s, unsigned n) {
    uint32_t longest = 0;
    for (unsigned t = 0; t < track_count; ++t) longest = std::max(longest, s.sketches[t][n % pattern_count].length);
    const unsigned bar = std::max(1u, s.project.bar_ticks());
    return std::max(1u, unsigned((longest + bar - 1) / bar));
}
} // namespace

const char* unnamed_sequence(const Snapshot& s, unsigned n) {
    n %= pattern_count;
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& track = s.project.tracks[t];
        if (track.used() && (s.sketches[t][n].notes || s.sketches[t][n].holds || (generate_pads(track) && !track.generate.printed.test(n)))) return "No name";
    }
    return "Empty";
}

juce::String sequence_key_text(const Project& project, unsigned n) {
    return juce::String(note_letter(project.scene_root(n) % 12)) + " " + scales()[project.scene_scale(n) % scales().size()].name;
}

void draw_sequences(Paint& p, const Snapshot& s, const SoftKeys& keys) {
    const auto c = colour_of(s);
    const bool copying = s.ui.copying == UiState::Copying::Scenes;
    const unsigned hand = s.project.scene % pattern_count;
    // NOW: the sequence playing (stopped: the one in hand); NEXT: the one waiting for it to end (Context::sequence_tick).
    // Copying: the one in hand, which is what is copied.
    const unsigned now = copying || !s.playing ? hand : unsigned(std::max<int>(s.ui.seq_now, 0)) % pattern_count;
    const int next = s.playing && !copying ? s.ui.seq_next : -1;
    Header h = header_of(s);
    // The pads chip: the pads are the sequences. A copy's prompt is this page's own (pad_job() leaves it to the page).
    if (copying) h.left.push_back(chip(Icon::Pads, "SEQUENCES", colour::text));
    h.left.push_back(copying ? pill("COPY", colour::text)
                             : pill("BANK " + juce::String::charToString(juce::juce_wchar('A' + s.ui.pattern_bank % pattern_banks)), colour::mid));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, keys, h); // B1-B3, the header, K1 BARS and K2 TEMPO (none while a copy waits for its pad)

    // The sequences as the pads sit: pads 13-16 along the top, 1-4 along the bottom.
    const float gx = 0, gy = zone::picture_y;
    grid_lines(p, gx, gy, pitch_w, pitch_h, 4, 4, true);
    const bool blink = (s.now / 150) % 2;
    for (unsigned k = 0; k < pattern_pads; ++k) {
        const unsigned n = s.ui.pad_pattern(k), row = 3 - k / 4, column = k % 4;
        const float x = gx + column * pitch_w, y = gy + row * pitch_h;
        const auto& sc = s.project.scenes[n];
        const unsigned with = tracks_with_notes(s, n);
        const bool kept = with || sc.name[0];                                         // notes, or a name of its own
        const juce::Colour ink = sc.colour ? track_colour(sc.colour - 1u) : colour::text; // its color (issue 19), else the text's
        juce::Colour text = kept ? colour::sec : colour::dim;
        if (n == now && kept) { p.fill(x, y, cell_w, cell_h, ink, 5); text = colour::bg; }
        else if (int(n) == next) { p.fill(x, y, cell_w, cell_h, ink.withAlpha(blink ? 0.4f : 0.12f), 5); p.ring(x, y, cell_w, cell_h, ink, 5, 1.5f); text = colour::text; }
        else if (kept) p.fill(x, y, cell_w, cell_h, ink.withAlpha((sc.colour ? 0.18f : 0.10f) + 0.02f * float(std::min(with, 8u))), 5);
        else p.fill(x, y, cell_w, cell_h, sc.colour ? ink.withAlpha(0.14f) : colour::quiet, 5); // a colored new sequence says so too
        if (n == now) p.ring(x, y, cell_w, cell_h, copying ? colour::text : c, 0, 2);
        p.text(juce::String(n + 1), x + 4, y + 2, cell_w - 8, 13, plain(text, type::small, Weight::Bold));
        if (sc.name[0]) {
            const auto style = plain(text, type::small, Weight::Medium);
            p.text(shortened(p, juce::String(sc.name), style, cell_w - 6), x + 3, y + cell_h - 15, cell_w - 6, 13, style);
        }
    }

    // Beside them: NOW (or COPY) and the sequence, its name, its bars and key; then NEXT, or where a copy goes.
    const float x = gx + grid_w + 8, w = zone::width - zone::pad - x, y = gy + 4;
    const auto& scene = s.project.scenes[now];
    p.text(copying ? "COPY" : "NOW", x, y, w, 12, caps_text(colour::mid));
    p.text("SEQ " + juce::String(now + 1), x, y + 13, w, 24, plain(colour::text, type::value, Weight::SemiBold));
    if (scene.name[0]) {
        const juce::String name(scene.name);
        const auto style = p.fit(name, plain(colour::text, type::body, Weight::Medium), w, type::floor);
        p.text(shortened(p, name, style, w), x, y + 36, w, 16, style); // eleven wide letters still fit no column
    } else {
        // Found OS 1.0.1: one with notes said "Empty" too, and one where Frank plays live.
        p.text(unnamed_sequence(s, now), x, y + 36, w, 16, plain(colour::dim, type::body, Weight::Medium));
    }
    if (s.ui.shift && !copying) { // Shift + wheel: its color, in place of its bars and key
        if (scene.colour) p.fill(x, y + 53, 10, 10, track_colour(scene.colour - 1u), 3);
        else p.ring(x, y + 53, 10, 10, colour::dim, 3, 1.2f);
        p.text(scene.colour ? juce::String(ui::track_colour_names[size_t(scene.colour - 1) % 16]) : juce::String("No color"), x + 15, y + 51, w - 15, 14,
               plain(scene.colour ? colour::text : colour::dim, type::small, Weight::Medium));
    } else { // "8 bars · A Minor": the key bold when it is its own (Worn PK, 2026-11-29), plain when it is the project's
        const unsigned bars = sequence_bars(s, now);
        const auto bars_style = plain(colour::sec, type::small);
        const auto key_style = scene.own_key() ? plain(colour::text, type::small, Weight::SemiBold) : bars_style;
        const juce::String key = sequence_key_text(s.project, now), count = juce::String(bars) + (bars == 1 ? " bar" : " bars");
        juce::String lead = count + juce::String::fromUTF8("  \xc2\xb7  ");
        if (p.width(lead, bars_style) + p.width(key, key_style) > w) lead = count + juce::String::fromUTF8(" \xc2\xb7 ");
        if (p.width(lead, bars_style) + p.width(key, key_style) > w) lead = {}; // a long scale ("C# 8-tone Span"): the key alone, K1 says the bars
        const float lw = lead.isEmpty() ? 0 : p.text(lead, x, y + 51, w, 14, bars_style);
        p.text(shortened(p, key, key_style, w - lw), x + lw, y + 51, w - lw, 14, key_style);
    }
    if (copying) { // where it goes: the next pad pressed
        p.text("TO", x, y + 68, w, 12, caps_text(colour::mid));
        p.text("A pad", x, y + 81, w, 18, plain(colour::text, type::list, Weight::SemiBold));
        p.text("Empty: at once", x, y + 99, w, 14, plain(colour::sec, type::small));
        p.text("In use: asks first", x, y + 112, w, 14, plain(colour::sec, type::small));
        no_pots(p);
        p.text("ERASE stops", x, y + 125, w, 14, plain(colour::sec, type::small));
        return;
    }
    p.text("NEXT", x, y + 68, w, 12, caps_text(colour::mid));
    if (next >= 0) { // picked, waiting for the one playing to end (Worn PK, 2026-11-29: "the old one must play to the end")
        const unsigned n = unsigned(next) % pattern_count;
        const float vw = p.text("SEQ " + juce::String(n + 1), x, y + 81, w, 18, plain(colour::text, type::list, Weight::SemiBold));
        if (s.project.scenes[n].name[0]) {
            const auto style = plain(colour::sec, type::small, Weight::Medium);
            p.text(shortened(p, juce::String(s.project.scenes[n].name), style, w - vw - 5), x + vw + 5, y + 83, w - vw - 5, 14, style);
        }
        p.text("when SEQ " + juce::String(now + 1) + " ends", x, y + 98, w, 14, plain(colour::amber, type::small, Weight::SemiBold));
    } else {
        p.fill(x, y + 89.5f, 9, 1.5f, colour::dim, 0.75f); // nothing waiting
    }
    // A dot a track: notes in the sequence shown (its color), none (faint), muted there (red); a free track a line;
    // Found OS 0.10.3: Generate live there, a ring with a dot in it.
    const float dy = gy + grid_h - 9, dot = 6, step = w / 8;
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& tr = s.project.tracks[t];
        const float tx = x + (t % 8) * step, ty = dy - (t < 8 ? 10 : 0);
        if (!tr.used()) { p.fill(tx + 1, ty + 2, dot - 2, 1.5f, colour::line); continue; }
        const juce::Colour ink = scene_muted(tr, now) ? colour::rec : track_colour(t);
        if (generate_pads(tr) && !tr.generate.printed.test(now)) { // Found OS 0.10.3: Generate plays live here
            p.ring(tx, ty, dot, dot, ink, 3, 1.2f);
            p.fill(tx + 2, ty + 2, dot - 4, dot - 4, ink, 1);
        } else p.fill(tx, ty, dot, dot, s.sketches[t][now].notes ? ink : ink.withAlpha(0.22f), 3);
    }
}

namespace {
// Found OS 0.10.5, Copy Tracks (SHIFT + B2; the mockup's screen 5): the pads the 16 tracks as they sit (pad 1 bottom
// left), a cell each across the whole width, its number in its color and its name on two lines: lit (filled) where it
// is copied, tinted where it has notes in FROM, plain where it has none, dim with no sound. Above them what COPY does;
// K1 FROM and K2 INTO below (shell/bindings.cpp sequence_cards()).
void draw_track_copy(Paint& p, const Snapshot& s) {
    const auto c = colour_of(s);
    const auto& sheet = s.ui.track_copy;
    const unsigned from = sheet.from % pattern_count, into = sheet.into % pattern_count;
    Header h = header_of(s); // its pads chip TRACKS (shell/pad_job.h), then the sheet's name
    h.left.push_back(pill("COPY TRACKS", colour::text));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, SoftKeys {{"CANCEL", "", "COPY"}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::Check}}, h);

    // The line above: which tracks replace INTO's, and how FROM's length meets INTO's.
    juce::StringArray lit;
    for (unsigned t = 0; t < track_count; ++t)
        if ((sheet.picked >> t & 1u) && s.project.tracks[t].used()) lit.add(juce::String(t + 1));
    const auto& in = s.project.scenes[into];
    const juce::String target = in.name[0] ? juce::String(in.name) + "'s" : "SEQ " + juce::String(into + 1) + "'s";
    const unsigned a = sequence_bars(s, from), b = sequence_bars(s, into);
    bool holds = false; // INTO never made (a plain Scene, nothing in it) or Free and empty takes FROM's length (Context::copy_tracks)
    for (unsigned t = 0; t < track_count; ++t) holds |= s.sketches[t][into].holds;
    const bool made = holds || (!in.plain() && !s.sketches[0][into].free);
    const juce::String fit = !made || a == b ? "both " + juce::String(a) + (a == 1 ? " bar" : " bars")
                           : a < b ? "repeated to " + juce::String(b) + " bars" : "cut at bar " + juce::String(b);
    juce::String line;
    if (from == into) line = "Turn K2 to another sequence";
    else if (lit.isEmpty()) line = "Pick the tracks to copy";
    else {
        const juce::String which = lit.size() == 1 ? "Track " + lit[0] + " replaces " : lit.size() == 2 ? "Tracks " + lit[0] + " and " + lit[1] + " replace "
                                                                                     : juce::String(lit.size()) + " tracks replace ";
        line = which + target + juce::String::fromUTF8("  \xc2\xb7  ") + fit;
    }
    const float top = zone::picture_y, w = zone::width - 2 * zone::pad;
    const auto line_style = plain(colour::sec, type::small, Weight::Medium);
    p.text(shortened(p, line, line_style, w), zone::pad, top, w, 14, line_style);

    constexpr float pitch_x = zone::width / 4, pitch_y = 32, gy = zone::knobs_y - 4 * pitch_y, ch = pitch_y - 1;
    p.across(0, gy - 1, zone::width);
    grid_lines(p, 0, gy, pitch_x, pitch_y);
    for (unsigned t = 0; t < track_count; ++t) {
        const unsigned row = 3 - t / 4, column = t % 4;
        const float x = column * pitch_x, y = gy + row * pitch_y, cw = column < 3 ? pitch_x - 1 : pitch_x;
        const auto& track = s.project.tracks[t];
        if (!track.used()) {
            p.fill(x, y, cw, ch, colour::quiet, 3);
            p.text(juce::String(t + 1), x + 6, y + 2, 20, 13, plain(colour::dim, type::small, Weight::Bold));
            continue;
        }
        const bool on = sheet.picked >> t & 1u, has = s.sketches[t][from].notes;
        const auto tc = track_colour(t);
        p.fill(x, y, cw, ch, on ? tc : has ? colour::surf : colour::quiet, 3);
        const auto ns = plain(on ? colour::bg : has ? tc : colour::dim, type::small, Weight::Bold);
        auto ws = plain(on ? colour::bg : has ? colour::text : colour::dim, type::small, Weight::Medium);
        const float nw = p.text(juce::String(t + 1), x + 6, y + 2, 20, 13, ns), room = cw - 10 - nw - 4;
        // Its name at a space onto a second line, the second cut where it runs out ("Acoustic / Drums").
        const juce::StringArray words = juce::StringArray::fromTokens(shown_name(track.name), " ", "");
        juce::String first;
        int used = 0;
        while (used < words.size() && p.width(first.isEmpty() ? words[used] : first + " " + words[used], ws) <= room)
            first = first.isEmpty() ? words[used++] : first + " " + words[used++];
        if (first.isEmpty() && words.size()) { first = shortened(p, words[0], ws, room); used = 1; }
        p.text(first, x + 6 + nw + 4, y + 2, room, 13, ws);
        juce::String rest;
        for (int k = used; k < words.size(); ++k) rest += (rest.isEmpty() ? "" : " ") + words[k];
        if (rest.isNotEmpty()) p.text(shortened(p, rest, ws, cw - 10), x + 6, y + 15, cw - 10, 13, ws);
    }
}

void draw(Paint& p, const Snapshot& s) {
    if (s.ui.track_copy_open()) { draw_track_copy(p, s); return; }
    const auto c = colour_of(s);
    const bool copying = s.ui.copying == UiState::Copying::Scenes;
    SoftKeys keys {{"SEQUENCES", "ROLL", motion_key(s)}, 0, c}; // Seq's home: B1 is this page alone now (Patterns is gone)
    if (copying) keys = SoftKeys {{"CANCEL", "", ""}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
    else if (s.ui.shift) keys = SoftKeys {{"", "COPY TRACKS", ""}, -1, c}; // Shift + B2: Copy Tracks (Found OS 0.10.5)
    draw_sequences(p, s, keys);
}

void pad(Context& c, unsigned pad, uint8_t, bool down) {
    if (!down) return;
    if (c.ui.track_copy_open()) { // Copy Tracks: a pad lights its track, or puts it out (one with no sound stays dark)
        const unsigned t = pad % track_count;
        if (!c.project.tracks[t].used()) { c.notice("Track " + std::to_string(t + 1) + " has no sound"); return; }
        c.ui.track_copy.picked ^= uint16_t(1u << t);
        return;
    }
    if (c.ui.copying == UiState::Copying::Scenes) { scene_copy_pad(c, pad); return; } // Shift + Erase: where the one in hand goes
    if (c.ui.erase) { c.clear_scene(c.ui.pad_pattern(pad)); return; } // Erase + pad: its notes on every track, asked first
    c.pick_sequence(c.ui.pad_pattern(pad)); // when the one playing ends; stopped, at once
}

// The wheel: the sequence in hand's tempo by a BPM. Shift + wheel: its color, none then the sixteen track colors.
void wheel(Context& c, int delta) {
    if (c.ui.track_copy_open()) return; // Copy Tracks: K1 and K2 pick the sequences
    unsigned hand = c.project.scene % pattern_count;
    if (c.ui.shift) {
        c.ui.shift_used = true;
        c.set_scene_colour(hand, std::clamp(int(c.project.scenes[hand].colour) + delta, 0, 16));
        return;
    }
    c.set_scene_tempo(hand, int(c.project.scene_tempo(hand)) + delta * 10);
}

void push(Context& c) {
    if (c.ui.track_copy_open()) return;
    c.name_scene(c.project.scene);
}

void soft(Context& c, int key) {
    if (c.ui.track_copy_open()) { // Copy Tracks: B1 CANCEL, B3 COPY (which closes it once done)
        if (key == 0) { c.ui.track_copy.open = false; c.notice("Copy off"); }
        if (key == 2) c.copy_tracks();
        return;
    }
    if (c.ui.copying == UiState::Copying::Scenes) { // B1 CANCEL; B2 and B3 wait
        if (key == 0) { c.ui.stop_copying(); c.notice("Copy off"); }
        return;
    }
    if (c.ui.shift) { // SHIFT + B2: Copy Tracks (Found OS 0.10.5, where CAPTURE was)
        if (key == 1) { c.ui.shift_used = true; c.open_track_copy(); }
        return;
    }
    if (key == 0) return;   // B1: this page (Patterns is gone)
    seq_hub_soft(c, key);   // ROLL, MOTION
}

void nudge(Context& c, int way) {
    if (c.ui.track_copy_open()) return;
    c.select_track(unsigned(std::clamp<int>(c.ui.track + way, 0, int(track_count) - 1))); }
} // namespace

const PageSpec scenes_page {draw, pad, wheel, push, soft, nudge};

} // namespace melodee
