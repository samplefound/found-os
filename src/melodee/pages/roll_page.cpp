// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// ROLL (B2 on a sequence page, or Seq held + B2): a piano roll of the
// selected track's pattern, read from its events (shell/roll.h); on a kit a
// lane per pad, numbered as the pads are (the kit's bank in view). Each
// note sits at its own tick for its own length, over bar lines, any number
// to a step. The cursor is a step of Q (the wheel: through each chord's
// notes, then the next step) and a pitch (Minus / Plus: the chord in the step, then a semitone);
// the note there is in focus, drawn white, and the cards edit it (K1 length,
// K2 velocity, K3 chance; B2 again the TRIG row: K1 a ratchet's hits, drawn
// along the note, K2 their velocity ramp, Shift + K2 a kit pad's pitch ramp).
// The view scrolls with the cursor a step at a time;
// dots on the top and bottom edges mark notes above and below it. Pads write
// their note at the cursor, NEW NOTE long, or focus it; Pad Bank moves their
// octave (Shift: down). Erase tapped alone deletes the note in focus. Push
// opens its sheet: Accent, Slide, Tie and Delete as cards, Accent lit. The
// wheel moves, Push does the card (the three switches stay open to see them
// change), B1 back; a pad or a pot closes it. With Seq Record on while
// playing, pads play in live.
// Shift + wheel marks notes one by one along the wheel's walk (drawn with a
// white outline). Shift let go, the marked notes take the controls: the wheel
// moves them a step of Q, Shift + wheel a row, Erase deletes, Mute mutes
// (drawn hollow; again plays them), Note Repeat steps their ratchet, K1 and
// K3 set all of them, K2 moves their velocities together; a Shift tap clears
// the marks.
// Found OS 0.10.24 (Fix, shell/roll_fix.h): on a melody track the rows out of
// the sequence's key are RAISED and a note out of it is filled in the track's
// opposite and hatched (a scale of all 12 notes keeps the black keys' shade);
// K3 is PITCH (steps in the key; Shift + K3 SEMITONE) and CHANCE moves to the
// TRIG row's Shift + K3. While it plays, Push stops it
// on the last note started (the catch); the note the wheel lands on is heard.
// Found OS 0.10.25 (Fix, shell/roll_chord.h): on a melody track a chord is one
// element. The wheel lands on it once, drawn as one outline round its notes
// with CHORD 4 in the header (mockup c1), and the cards and jobs act on all of
// it; Minus / Plus step inside it low to high (c3: the note named, N OF M, the
// outline thinner); ROLL again on it is K2 STRUM and K3 DIRECTION (c4).
// Found OS 0.10.27 (Fix, shell/roll_rows.h): on a melody track the rows fit the
// chord in focus, 12 of them, every semitone (the fold was taken out the same
// day). Minus / Plus move the rows, never the notes: marked notes stay marked.
// Found OS 0.10.28 (Fix, shell/roll_take.h): SHIFT held, B1 is TAKE and B3 REDO
// BAR, each a screen of Roll's: TAKE the whole sequence (m7, d3), REDO BAR its
// bars with their count-in (m8, d4).
// Found OS 0.10.29 (Fix, shell/roll.h roll_pads(); k2, k3): on a kit, eight
// pads at a time, A01 at the bottom up to H16, each row named by its pad; the
// rows follow the cursor a pad from the edge and stop at A01 and H16.
#include "melodee/engine/engine_host.h"
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/erase_copy.h"
#include "melodee/shell/note_jobs.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/roll_fix.h"
#include "melodee/shell/roll_rows.h"
#include "melodee/shell/roll_take.h"
#include "melodee/shell/step_edit.h"
#include "melodee/shell/step_lane.h"
#include "melodee/ui/widgets.h"
#include <algorithm>

namespace melodee {
namespace {
using namespace ui;
constexpr float key_gutter = 23, ruler = 13, row_h = 10.5f, key_column = 18.5f;
constexpr unsigned rows = roll_rows, columns = roll_columns;
// Found OS 0.10.29 (mockups/fix-roll k2, k3): a kit's gutter 9 px wider, so "A01" fits at the floor size in every face;
// its 16 columns share what is left, to the right edge the 12 rows' grid has (key_gutter + columns * key_column).
constexpr float pad_gutter = key_gutter + 9, grid_right = key_gutter + columns * key_column;
enum SheetRow : uint8_t { RowAccent, RowSlide, RowTie, RowDelete, sheet_rows };

bool black(int key) { return (0x54A >> (key % 12)) & 1; } // C#, D#, F#, G#, A#

juce::String where(const Snapshot& s, uint32_t tick) {
    return juce::String(roll_position(tick, s.project.bar_ticks(), s.project.beat_ticks(), s.pattern.q()));
}

// ---- Found OS 0.10.28, Fix's TAKE and REDO BAR (shell/roll_take.h; mockups/fix-roll m7, m8, d3, d4) ----------------
constexpr float fix_left = 6, fix_gutter = 23, fix_right = zone::width - 6;

// Every row TAKE's or REDO BAR's picture shows: a kit's pads alternate (their numbers in the gutter, every other when
// the rows are short); a melody's out of the sequence's key RAISED, as on Roll (a Chromatic one the black keys QUIET).
void fix_row_ground(Paint& p, const Snapshot& s, const std::vector<int>& rows, float top, float rh, bool kit) {
    const auto& track = s.track();
    const KeyLock lock = key_lock(s.project, track);
    for (size_t r = 0; r < rows.size(); ++r) {
        const int key = rows[r];
        const juce::Colour ground = kit ? (r % 2 ? colour::quiet : colour::panel)
                                  : lock.mask != 0xFFF ? (lock.in(key) ? colour::panel : colour::raised)
                                                       : (key >= 0 && black(key) ? colour::quiet : colour::panel);
        p.fill(0, top + float(r) * rh, zone::width, rh - 0.5f, ground);
        if (kit && key >= int(sampler_first_note) && (rh >= 12 || r % 2 == 0))
            p.text(juce::String((key - int(sampler_first_note)) % 16 + 1), 0, top + float(r) * rh + (rh - 13) / 2, fix_gutter - 4, 13,
                   plain(colour::dim, type::small, Weight::SemiBold), juce::Justification::centredRight);
    }
}

// The line under the picture: what it shows on the left (in `tint`, bold for REDO BAR's), what to do on the right.
void fix_status(Paint& p, const juce::String& what, juce::Colour tint, const juce::String& hint) {
    const float y = zone::picture_y + 119;
    p.text(what, fix_left, y, 150, 16, caps_text(tint));
    p.text(hint, fix_right - 170, y, 170, 16, caps_text(colour::text), juce::Justification::centredRight);
}

// TAKE (m7, d3): the whole sequence, each bar numbered; the notes where TAKE puts them in the track's color, each as
// played an outline over it; NOT KEPT YET in the header, PUSH TAKE under the picture.
void draw_take(Paint& p, const Snapshot& s) {
    const auto& pattern = s.pattern;
    const auto& track = s.track();
    const auto c = colour_of(s);
    const bool kit = !melody_roll(track);
    Header h = header_of(s);
    h.left.push_back(edit_pattern_chip(s));
    h.left.push_back(chip("NOT KEPT YET", colour::amber));
    h.right.push_back(tag_of(s, s.ui.track));
    frame(p, s, SoftKeys {{"TAKE", "", "REDO BAR"}, 0, c}, h);
    const Pattern result = take_result(pattern, track, s.ui);
    std::vector<int> keys;
    for (const auto& e : pattern.events) { if (e.tick >= pattern.length) break; keys.push_back(e.key); }
    const auto rows = fix_rows(keys, s.ui, kit);
    const float left = kit ? fix_gutter : fix_left, top = zone::picture_y + 19, bottom = zone::picture_y + 115;
    const float rh = (bottom - top) / float(rows.size());
    const uint32_t length = std::max<uint32_t>(pattern.length, 1), bar = std::max(s.project.bar_ticks(), 1u), beat = std::max(s.project.beat_ticks(), 1u);
    auto x_of = [&](uint32_t tick) { return left + float(tick) / float(length) * (fix_right - left); };
    auto row_of = [&](int key) { return rows.empty() ? -1 : rows.front() - key >= 0 && rows.front() - key < int(rows.size()) ? rows.front() - key : -1; };
    fix_row_ground(p, s, rows, top, rh, kit);
    float last_label = -100;
    for (uint32_t b = 0; b * bar < length; ++b) { // the bars, numbered where there is room, and their beats
        const float x = x_of(b * bar);
        p.fill(x - 0.5f, top - 3, 1, bottom - top + 3, colour::mid.withAlpha(0.45f));
        for (uint32_t k = beat; k < bar && b * bar + k < length; k += beat) p.fill(x_of(b * bar + k), top, 0.5f, bottom - top, colour::line);
        if (x < last_label + 20) continue;
        last_label = x;
        p.text(juce::String(b + 1), x + 3, zone::picture_y + 3, 30, 13, plain(colour::mid, type::small, Weight::SemiBold));
    }
    std::vector<float> above, below;
    auto edge = [&](const Event& e) { (e.key > rows.front() ? above : below).push_back(x_of(e.tick) + 1); };
    for (const auto& e : result.events) { // where TAKE puts them
        if (e.tick >= length) break;
        const int r = row_of(e.key);
        if (r < 0) { edge(e); continue; }
        const float x = x_of(e.tick) + 0.5f, w = std::max(x_of(std::min<uint32_t>(e.tick + e.length, length)) - x - 1, 1.5f);
        p.fill(x, top + float(r) * rh + 1.5f, w, rh - 3.5f, c.withAlpha(0.4f + e.velocity / 127.0f * 0.6f), 1.5f);
    }
    for (const auto& e : pattern.events) { // as played: an outline, on top (m7: "OUTLINE: AS PLAYED")
        if (e.tick >= length) break;
        const int r = row_of(e.key);
        if (r < 0) continue;
        const float x = x_of(e.tick) - 0.5f, w = std::max(x_of(std::min<uint32_t>(e.tick + e.length, length)) - x_of(e.tick), 2.5f) + 1;
        p.ring(x, top + float(r) * rh + 0.5f, w, rh - 1.5f, colour::mid, 2, 0.9f);
    }
    for (float x : above) p.circle(x, top + 2, 1.8f, colour::mid);
    for (float x : below) p.circle(x, bottom - 2.5f, 1.8f, colour::mid);
    fix_status(p, "OUTLINE: AS PLAYED", colour::mid, "PUSH TAKE");
}

// REDO BAR (m8a, m8b, d4): the sequence's bars, the count-in's hatched and the bars redone ringed in red; under them
// those bars alone, each note now in the track's color and each it held when the redo began, once replaced, hollow.
void draw_redo(Paint& p, const Snapshot& s) {
    const auto& pattern = s.pattern;
    const auto& track = s.track();
    const auto& ui = s.ui;
    const auto c = colour_of(s);
    const bool kit = !melody_roll(track);
    const auto span = redo_span(s.project, pattern, ui);
    Header h = header_of(s);
    h.left.push_back(edit_pattern_chip(s));
    h.left.push_back(chip(juce::String(redo_name(span)), colour::rec));
    h.right.push_back(tag_of(s, ui.track));
    frame(p, s, SoftKeys {{"TAKE", "", "REDO BAR"}, 2, c}, h);
    // The bars: every one when there are four or fewer, else four in the order they play from the count-in.
    const uint32_t bar = std::max(s.project.bar_ticks(), 1u), beat = std::max(s.project.beat_ticks(), 1u);
    const unsigned total = std::max(1u, unsigned((std::max<uint32_t>(pattern.length, 1) + bar - 1) / bar)), count_in = span.count_in / bar;
    std::vector<unsigned> shown;
    for (unsigned k = 0; k < std::min(total, 4u); ++k) shown.push_back(total <= 4 ? k : (count_in + k) % total);
    const float gap = 4, sy = zone::picture_y + 4, sh = 25, sw = (fix_right - fix_left - gap * float(shown.size() - 1)) / float(shown.size());
    for (size_t k = 0; k < shown.size(); ++k) {
        const unsigned b = shown[k];
        const float x = fix_left + float(k) * (sw + gap);
        const bool redone = b >= span.first && b < span.first + span.bars, counting = b == count_in;
        const juce::String name = counting ? juce::String("COUNT-IN") : "BAR " + juce::String(b + 1);
        p.fill(x, sy, sw, sh, redone && !counting ? colour::panel : colour::surf, 2.5f);
        if (counting) {
            p.hatch(x + 1.5f, sy + 1.5f, sw - 3, sh - 3, colour::dim.withAlpha(0.7f), 2, 3.5f, 1);
            const float lw = p.width(name, caps_text(colour::sec)) + 8;
            p.fill(x + (sw - lw) / 2, sy + 6, lw, 13, colour::surf, 2);
        }
        p.text(name, x, sy, sw, sh, caps_text(counting ? colour::sec : redone ? colour::text : colour::dim), juce::Justification::centred);
        if (redone) p.ring(x, sy, sw, sh, colour::rec, 2.5f, 2);
    }
    // The bars redone, their notes now and as they were.
    std::vector<int> keys;
    auto in_bars = [&](uint32_t tick) { return tick >= span.from && tick < span.from + span.ticks; };
    for (const auto& e : pattern.events) { if (e.tick >= pattern.length) break; if (in_bars(e.tick)) keys.push_back(e.key); }
    for (unsigned n = 0; n < ui.redo_before_count && ui.redo_running; ++n) keys.push_back(ui.redo_before[n].key);
    const auto rows = fix_rows(keys, ui, kit);
    const float top = zone::picture_y + 36, bottom = zone::picture_y + 115, rh = (bottom - top) / float(rows.size());
    const uint32_t ticks = std::max<uint32_t>(span.ticks, 1);
    auto x_of = [&](uint32_t tick) { return fix_gutter + float(tick - span.from) / float(ticks) * (fix_right - fix_gutter); };
    auto row_of = [&](int key) { return rows.front() - key >= 0 && rows.front() - key < int(rows.size()) ? rows.front() - key : -1; };
    fix_row_ground(p, s, rows, top, rh, kit);
    if (!kit) // C and G named, as m8a: never two near enough to touch
        for (size_t r = 0; r < rows.size(); ++r)
            if (rows[r] >= 0 && (rows[r] % 12 == 0 || rows[r] % 12 == 7))
                p.text(note_name(rows[r]), 0, top + float(r) * rh + (rh - 13) / 2, fix_gutter - 4, 13,
                       plain(rows[r] % 12 == 0 ? c : colour::dim, type::small, Weight::SemiBold), juce::Justification::centredRight);
    const unsigned q = std::max(pattern.q(), 1u);
    for (uint32_t k = q; k < ticks; k += q) { // its steps, beats a little stronger, bars stronger still
        const uint32_t tick = span.from + k;
        const bool on_bar = tick % bar == 0, on_beat = tick % beat == 0;
        p.fill(x_of(tick), top, on_beat ? 1 : 0.5f, bottom - top, on_bar ? colour::mid.withAlpha(0.45f) : on_beat ? colour::line : colour::bg);
    }
    auto box = [&](uint32_t tick, uint16_t len, float& x, float& w) { // a note's place, cut at the bars' end
        x = x_of(tick) + 0.5f;
        w = std::max(std::min(x_of(std::min<uint32_t>(tick + len, span.from + ticks)), fix_right) - x - 1, 2.0f);
    };
    for (unsigned n = 0; n < ui.redo_before_count && ui.redo_running; ++n) { // as it began, replaced since: hollow
        const auto& b = ui.redo_before[n];
        bool still = false;
        for (size_t k = pattern.lower(b.tick); k < pattern.events.size() && pattern.events[k].tick == b.tick && !still; ++k) still = pattern.events[k].key == b.key;
        const int r = row_of(b.key);
        if (still || r < 0 || !in_bars(b.tick)) continue;
        float x = 0, w = 0;
        box(b.tick, b.length, x, w);
        p.ring(x, top + float(r) * rh + 1.5f, w, rh - 3.5f, colour::dim, 2, 0.8f);
    }
    for (const auto& e : pattern.events) {
        if (e.tick >= pattern.length) break;
        const int r = row_of(e.key);
        if (!in_bars(e.tick) || r < 0) continue;
        float x = 0, w = 0;
        box(e.tick, e.length, x, w);
        p.fill(x, top + float(r) * rh + 1.5f, w, rh - 3.5f, c.withAlpha(0.4f + e.velocity / 127.0f * 0.6f), 2);
    }
    if (s.playing && ui.redo_running && pattern.length && in_bars(uint32_t(s.position % pattern.length)))
        p.fill(x_of(uint32_t(s.position % pattern.length)), top - 3, 1, bottom - top + 3, colour::text);
    // ARMED and PLAY STARTS THE COUNT-IN; once it plays, the pass playing (COUNT-IN before the first) and what a pass keeps.
    const bool counting = ui.redo_running && (!s.playing || s.ticks <= ui.redo_anchor);
    const juce::String what = !ui.redo_running ? juce::String("ARMED") : counting ? juce::String("COUNT-IN") : "PASS " + juce::String(s.pass + 1);
    const juce::String hint = !ui.redo_running ? "PLAY STARTS THE COUNT-IN" : kit ? "ONLY THE PADS YOU PLAY" : "THE NEWEST PASS IS KEPT";
    fix_status(p, what, colour::rec, hint);
    if (ui.redo_running) no_pots(p); // armed, K1 is BARS
}

void draw(Paint& p, const Snapshot& s) {
    if (take_open(s.ui, s.track())) { draw_take(p, s); return; } // Found OS 0.10.28
    if (redo_open(s.ui, s.track())) { draw_redo(p, s); return; }
    const auto& pattern = s.pattern;
    UiState ui = s.ui;
    roll_follow(pattern, ui); // the view onto the cursor, even when it came from another page
    auto c = colour_of(s);
    unsigned q = pattern.q(), cursor = roll_cursor(pattern, ui), first = roll_first(pattern, ui);
    unsigned bar = s.project.bar_ticks(), beat = s.project.beat_ticks();
    uint32_t from = first * q, to = (first + columns) * q;
    const auto& track = s.track();
    const int lane = roll_lane(track); // 16 Levels on a kit: a row a pitch of its pad, as a synth's
    const int named_by = lane >= 0 ? levels_root_shift(s.project, track) : 0; // its rows named from its sample's note
    int focus = roll_focus(pattern, ui, lane);
    const Event* focused = focus >= 0 ? &pattern.events[size_t(focus)] : nullptr;
    // Found OS 0.10.25: the chord the note in focus is one of, whole (c1) or that note alone inside it (c3)
    RollChord chord;
    const bool in_chord = roll_chord_at(pattern, track, ui, chord);
    const bool whole = in_chord && chord.whole;
    auto chord_has = [&](size_t n) { return in_chord && std::find(chord.notes.begin(), chord.notes.end(), n) != chord.notes.end(); };

    const bool marks = roll_selection(ui, track.pattern); // Shift + wheel's marks (shell/roll.h)
    bool kit = lane < 0 && (track.engine == EngineKind::Sampler || drum_pads(track)); // lanes of pads, not keys (Drums pads too: 36 is A01)
    // Found OS 0.10.29 (Worn PK testing 0.10.28, step 7; mockups/fix-roll k2, k3): a kit's pads eight at a time, A01 at
    // the bottom up to H16, each row named by its pad, in a wider gutter (Drums pads and 16 Levels keep their 12 rows)
    const bool pads = roll_pads(track);
    const float gutter = pads ? pad_gutter : key_gutter, column = (grid_right - gutter) / float(columns);
    // Found OS 0.10.24 (Fix, mockups/fix-roll): a melody track's rows and notes against the key of the sequence it edits;
    // a scale of all 12 notes keeps the black keys' shade, so the rows still show where they are
    const KeyLock lock = key_lock(s.project, track);
    const bool melody = melody_roll(track) && lock.mask != 0xFFF;
    const juce::Colour opposite = colour::opposite(s.ui.track);
    Header h = header_of(s);
    h.left.push_back(edit_pattern_chip(s));
    if (!ui.recording) {
        if (focused && ui.held_note >= 0) h.left.push_back(pill("LOCK", c)); // its pad held: the pots lock it (roadmap P1)
        if (whole) h.left.push_back(chip(Icon::Note, "CHORD " + juce::String(int(chord.notes.size())), c)); // Found OS 0.10.25 (c1)
        else if (focused) // where it sits: the place bar's; a slice hit's slice after its pad (issue 24)
            h.left.push_back(chip(Icon::Note, juce::String(lane >= 0 ? note_name(roll_row(*focused, lane) + named_by) : key_label(track, focused->key)) +
                                                  (focused->slice ? juce::String::fromUTF8(" \xc2\xb7 ") + juce::String(int(focused->slice)) : juce::String()), c));
        else h.left.push_back(pill("BAR " + juce::String(cursor * q / bar + 1) + " / " + juce::String((pattern.length + bar - 1) / bar)));
        if (in_chord && !whole) { // inside a chord (c3): which of its notes, low to high, as a third item when there is room
            auto counter = pill(juce::String(int(chord.place) + 1) + " OF " + juce::String(int(chord.notes.size())));
            counter.third = true;
            h.left.push_back(counter);
        }
    }
    if (marks) { // how many are marked; grey while Shift still marks
        unsigned n = unsigned(roll_marked_events(pattern, ui).size());
        if (n) h.left.push_back(ui.roll_marking ? pill(juce::String(n) + " SEL") : pill(juce::String(n) + " SEL", c));
    }
    if (ui.edit_loop && ui.edit_loop_track == ui.track) h.left.push_back(pill("LOOP", c)); // Loop: the bars in view play over and over
    if (ui.copying == UiState::Copying::Notes) h.left.push_back(pill("COPY", c));          // Push pastes the marked notes
    h.right.push_back(tag_of(s, ui.track));
    bool sheet = ui.sheet_open && focused;
    SoftKeys keys {{"SEQUENCES", "ROLL", motion_key(s)}, 1, c};
    keys.dots[1] = 2; keys.dot_at[1] = ui.trig_cards ? 1 : 0; // ROLL again: the TRIG row of cards
    if (sheet) keys = SoftKeys {{"BACK", "", ""}, -1, c, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}}; // the cards: wheel and Push
    else if (s.ui.shift) keys = SoftKeys {{"TAKE", "", "REDO BAR"}, -1, c}; // Found OS 0.10.28 (m5): SHIFT held, B1 TAKE, B3 REDO BAR
    frame(p, s, keys, h);

    float top = zone::picture_y + ruler, height = rows * row_h, right = gutter + columns * column;
    // Found OS 0.10.27 (shell/roll_rows.h): the 12 rows from the top row down, every semitone. Found OS 0.10.29: on a
    // kit its eight pads from the top one down, sharing the same height, so each is 15.75 px.
    const RollRows grid = roll_rows_of(ui, pads);
    const int count = int(grid.keys.size());
    const float rh = height / float(count);
    auto row_y = [&](int r) { return top + float(r) * rh; };
    auto x_of = [&](uint32_t tick) { return gutter + (float(tick) - float(from)) / float(q) * column; };
    // The ruler: bar.beat over each beat, where there is room for it.
    float last_label = -100;
    for (unsigned k = 0; k < columns; ++k) {
        uint32_t tick = (first + k) * q;
        if (tick % beat || gutter + k * column < last_label + 34) continue;
        last_label = gutter + k * column;
        p.text(juce::String(tick / bar + 1) + "." + juce::String(tick % bar / beat + 1), last_label + 2, zone::picture_y, 32, 13,
               plain(colour::mid, type::small, Weight::SemiBold));
    }
    for (int r = 0; r < count; ++r) {
        int key = grid.keys[size_t(r)];
        bool shade = kit ? (key - int(sampler_first_note)) / 4 % 2 != 0 : key + named_by >= 0 && black(key + named_by); // a kit: pads in fours
        if (melody) { // Found OS 0.10.24: out of the key, RAISED (Worn PK: "Yes for C to see the scale"), the black keys' shade gone
            p.fill(0, row_y(r), zone::width, rh - 0.5f, key >= 0 && !lock.in(key) ? colour::raised : colour::panel);
            continue;
        }
        p.fill(0, row_y(r), zone::width, rh - 0.5f, shade ? colour::quiet : colour::panel);
    }
    if (pads) { // Found OS 0.10.29 (k2): every row named by its pad (A01, B07, H16) as the header names it, the cursor's in the track's color
        for (int r = 0; r < count; ++r) {
            const int key = grid.keys[size_t(r)];
            p.text(juce::String(key_label(track, key)), 0, row_y(r), gutter - 4, rh - 0.5f,
                   plain(key == int(ui.roll_key) ? c : colour::dim, type::small, Weight::SemiBold), juce::Justification::centredRight);
        }
    } else if (kit) { // the pads' numbers in their bank, every other lane so each has room, the cursor's always (Drums pads)
        for (int r = 0; r < count; ++r) {
            int key = grid.keys[size_t(r)], pad = key - int(sampler_first_note);
            if (pad < 0 || (key - int(ui.roll_key)) % 2) continue;
            p.text(juce::String(pad % 16 + 1), 0, row_y(r) - 2, gutter - 4, row_h + 3,
                   plain(key == int(ui.roll_key) ? c : colour::dim, type::small, Weight::SemiBold), juce::Justification::centredRight);
        }
    }
    // Names on C, F, G and A and the root: never two side by side, so each has room at the floor size.
    int root = int(s.project.root % 12);
    for (int r = 0; r < count && !kit; ++r) {
        int key = grid.keys[size_t(r)] + named_by;
        if (key < 0) break;
        int pitch = key % 12;
        bool named = pitch == root || ((pitch == 0 || pitch == 5 || pitch == 7 || pitch == 9) && std::abs(pitch - root) > 1 && std::abs(pitch - root) < 11);
        if (black(key) || !named) continue;
        p.text(note_name(key), 0, row_y(r) - 2, gutter - 4, row_h + 3, plain(pitch == root ? c : colour::dim, type::small, Weight::SemiBold),
               juce::Justification::centredRight);
    }
    p.fill(gutter - 1, top, 1, height, colour::line);
    for (unsigned k = 1; k < columns; ++k) {
        uint32_t tick = (first + k) * q;
        bool on_bar = tick % bar == 0, on_beat = tick % beat == 0;
        p.fill(gutter + k * column, top, on_beat ? 1 : 0.5f, height, on_bar ? colour::mid.withAlpha(0.45f) : on_beat ? colour::line : colour::bg);
    }
    // The cursor: its step's column and its pitch's row.
    if (cursor >= first && cursor < first + columns) p.fill(gutter + (cursor - first) * column, top, column, height, c.withAlpha(0.12f));
    const int cursor_row = grid.row_of(int(ui.roll_key));
    if (cursor_row >= 0) p.fill(gutter, row_y(cursor_row), right - gutter, rh - 0.5f, c.withAlpha(0.09f));
    // The notes, each at its own tick and for its own length; those above or below the rows are dots on the edge.
    std::array<uint8_t, columns> above {}, below {};
    for (size_t n = 0; n < pattern.events.size(); ++n) {
        const auto& e = pattern.events[n];
        if (e.tick >= pattern.length) break;
        uint32_t end = std::min<uint32_t>(e.tick + e.length, pattern.length);
        if (end <= from || e.tick >= to) continue;
        int row = roll_row(e, lane);
        if (row < 0) continue; // another pad's, under 16 Levels
        int r = grid.row_of(row);
        if (r < 0) {
            if (e.tick >= from) (row > grid.keys.front() ? above : below)[(e.tick - from) / q] = 1;
            continue;
        }
        const float hgt = rh - (pads ? 4.5f : 2.5f), radius = 2.5f; // a kit's hits 2 px in from its taller rows' edges (k2)
        float x = std::max(x_of(e.tick), gutter) + 1, xe = std::min(x_of(end), right + 1), y = row_y(r) + (rh - 0.5f - hgt) / 2;
        float w = std::max(xe - x - 1, 2.0f);
        bool on = int(n) == focus || (whole && chord_has(n)), muted = e.flags & step_mute, marked = marks && roll_is_marked(pattern, ui, n);
        // Found OS 0.10.24: a note out of the key in the track's opposite, hatched (Worn PK, 2026-12-06: "fitted and hatched")
        const bool out = melody && !lock.in(e.key);
        const juce::Colour own = out ? opposite : c;
        auto hatch = [&](float hx, float hw, float radius) { if (out) p.hatch(hx + 0.5f, y + 0.5f, hw - 1, hgt - 1, colour::bg.withAlpha(0.85f), radius); };
        unsigned hits = e.hits();
        if (muted) { // kept, not played: hollow
            p.ring(x, y, w, hgt, on ? colour::text : own.withAlpha(0.6f), radius, 1.0f);
        } else if (hits == 1) {
            p.fill(x, y, w, hgt, on ? colour::text : own.withAlpha(0.4f + e.velocity / 127.0f * 0.6f), radius);
            hatch(x, w, 2.0f);
        } else { // a ratchet: its hits along the note, each as strong as it plays (the ramp)
            float each = float(e.length) / float(hits) / float(q) * column;
            for (unsigned k = 0; k < hits; ++k) {
                float hx = x_of(e.tick) + 1 + k * each, hxe = std::min(hx + std::max(each - 1.0f, 1.0f), right + 1);
                if (hxe <= gutter || hx >= right + 1) continue;
                hx = std::max(hx, gutter + 1);
                float v = e.hit_velocity(e.velocity, k) / 127.0f;
                p.fill(hx, y, std::max(hxe - hx, 1.0f), hgt, on ? colour::text : own.withAlpha(0.4f + v * 0.6f), 1.5f);
                hatch(hx, std::max(hxe - hx, 1.0f), 1.0f);
            }
        }
        if (on && !whole) p.ring(x - 1, y - 1, w + 2, hgt + 2, own, radius + 0.5f, 1.2f); // out of the key: its ring the opposite too (a chord: one outline, below)
        else if (marked) p.ring(x - 1, y - 1, w + 2, hgt + 2, colour::text, radius + 0.5f, 1.2f);
        bool kit_lane = track.engine == EngineKind::Sampler;
        if (w > 6 && hgt >= 5 && lock_in(pattern, e.tick, e.tick + 1, kit_lane ? int(e.key) - int(sampler_first_note) : -1)) // a Motion lock on it
            p.fill(x + 1, y + 1, 3, 3, on ? c : colour::bg, 0.5f);
        if (e.condition != trig_always && w > 8 && hgt >= 6) // a trig condition: a ring at its end
            p.ring(x + w - 6, y + hgt / 2 - 2.5f, 5, 5, on ? c : colour::bg, 2.5f, 1.2f);
        if ((e.flags & step_accent) && w > 6 && hgt >= 5) p.fill(x + 1.5f, y + 1.5f, 2, hgt - 3, on ? c : colour::bg, 1);
    }
    if (in_chord) { // Found OS 0.10.25: one outline round the chord's notes, in the track's color (c1); inside it, thinner and gray (c3)
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        for (auto n : chord.notes) {
            const auto& e = pattern.events[n];
            const uint32_t end = std::min<uint32_t>(e.tick + e.length, pattern.length);
            const int key = roll_row(e, lane);
            int r = grid.row_of(key); // a note off the rows: a row past the edge it is off, so the outline is cut there
            if (r < 0) r = grid.keys.front() - key;
            x0 = std::min(x0, x_of(e.tick)); x1 = std::max(x1, x_of(end));
            y0 = std::min(y0, row_y(r)); y1 = std::max(y1, row_y(r + 1));
        }
        x0 = std::max(x0 - 2, gutter); x1 = std::min(x1 + 2, right + 1);
        y0 = std::max(y0 - 1.5f, top); y1 = std::min(y1 + 1.0f, top + height);
        if (x1 - x0 > 2 && y1 - y0 > 2) p.ring(x0, y0, x1 - x0, y1 - y0, whole ? c : colour::mid, 3, whole ? 1.2f : 0.8f);
    }
    for (unsigned k = 0; k < columns; ++k) {
        float cx = gutter + k * column + column / 2;
        if (above[k]) p.circle(cx, top + 2, 1.8f, colour::mid);
        if (below[k]) p.circle(cx, top + height - 2.5f, 1.8f, colour::mid);
    }
    if (s.playing && pattern.length) {
        uint32_t at = uint32_t(s.position % pattern.length);
        if (at >= from && at < to) p.fill(x_of(at), top - 3, 1, height + 3, colour::text);
    }
    // Where the view sits: the whole pattern along the bottom with its notes, pitch along the right edge.
    float tw = zone::width - gutter - 3, by = top + height + 3.5f;
    p.fill(gutter, by, tw, 2, colour::line, 1);
    for (const auto& e : pattern.events) {
        if (e.tick >= pattern.length) break;
        if (roll_row(e, lane) < 0) continue;
        p.fill(gutter + tw * float(e.tick) / float(pattern.length), by, 1, 2, colour::dim);
    }
    float steps = float(pattern.steps());
    p.fill(gutter + tw * first / steps, by, tw * std::min<float>(columns, steps) / steps, 2, colour::mid.withAlpha(0.7f), 1);
    p.fill(zone::width - 3, top, 2, height, colour::line, 1);
    if (pads) { // Found OS 0.10.29 (k2): where the eight sit among the 128 pads, A01 at the bottom, H16 at the top
        const float place = float(grid.keys.back() - int(sampler_first_note)) / float(sampler_pads - roll_pad_rows);
        const float thumb = std::max(height * float(roll_pad_rows) / float(sampler_pads), 4.0f);
        p.fill(zone::width - 3, top + (height - thumb) * (1 - std::clamp(place, 0.0f, 1.0f)), 2, thumb, colour::mid, 1);
    } else {
        float place = std::clamp((grid.keys.front() - 12) / 115.0f, 0.0f, 1.0f);
        p.fill(zone::width - 3, top + height * (1 - place) * 0.74f, 2, height * 0.26f, colour::mid, 1);
    }

    if (sheet) { // the note's jobs as cards: the wheel moves, Push does it (Accent first)
        CardSheet m;
        m.chip = whole ? "CHORD" : "NOTE"; m.chip_colour = c; m.accent = c;
        if (whole) m.title = "CHORD " + juce::String(int(chord.notes.size())) + juce::String::fromUTF8(" \xc2\xb7 ") + where(s, focused->tick); // Found OS 0.10.25: all of it
        else
            m.title = juce::String(lane >= 0 ? note_name(roll_row(*focused, lane) + named_by) : key_label(track, focused->key)) + juce::String::fromUTF8(" \xc2\xb7 ") +
                      (focused->slice ? juce::String(int(focused->slice)) + juce::String::fromUTF8(" \xc2\xb7 ") : juce::String()) + where(s, focused->tick);
        auto flag = [&](uint8_t f) { // a chord's: on when on all of its notes
            if (!whole) return bool(focused->flags & f);
            for (auto n : chord.notes) if (!(pattern.events[n].flags & f)) return false;
            return true;
        };
        auto state = [&](uint8_t f) { return juce::String(flag(f) ? "ON" : "OFF"); };
        m.items[RowAccent] = card_item(Icon::Accent, "ACCENT", state(step_accent), flag(step_accent));
        m.items[RowSlide] = card_item(Icon::Slide, "SLIDE", state(step_slide), flag(step_slide));
        m.items[RowTie] = card_item(Icon::Tie, "TIE TO NEXT", state(step_tie), flag(step_tie));
        m.items[RowDelete] = card_item(Icon::Trash, whole ? "DELETE CHORD" : "DELETE NOTE", "", false, true);
        m.count = sheet_rows; m.current = ui.sheet_row % sheet_rows;
        card_sheet(p, m);
    }
}

void pad(Context& c, unsigned pad, uint8_t velocity, bool down) {
    if (fix_screen(c.ui)) { c.play_pad(pad, velocity, down); return; } // Found OS 0.10.28: TAKE and REDO BAR: heard (a redo records it), never written at a cursor
    if (down) roll_unanchor(c.ui); // Found OS 0.10.24: K3's window centers afresh on what the pad focuses
    if (down && c.ui.erase) { // Erase + pad: every note of its key, once B3 says so (as on Step Edit)
        c.ui.sheet_open = false;
        if (render_no_key(c)) return; // Found OS: a Render pad is a chord
        int key = pad_key(c.project, c.track(), pad);
        if (c.track().used() && key >= 0) ask(c, UiState::Ask::EraseKeyEvents, key);
        return;
    }
    c.play_pad(pad, velocity, down);
    if (!down && c.ui.held_note == int(pad)) c.ui.held_note = -1; // its cards back from the locks
    if (!down || !c.track().used()) return;
    if (c.ui.sheet_open) c.ui.sheet_open = false; // a pad leaves the sheet and writes as ever
    if (c.ui.recording && c.host.playing()) return; // played in live by Seq Record
    const auto& t = c.track();
    const int lane = roll_lane(t);
    if (lane >= 0) { // 16 Levels on a kit: its pad at this pad's pitch, velocity and cutoff, as Seq Record keeps it
        auto level = levels_of(c.project, t, pad);
        if (level.none) return; // Zones: a pad past the instrument's last key
        roll_write(c, lane, uint8_t(level.velocity ? level.velocity : velocity), level.semitones, level.cutoff);
    } else {
        int v = t.layout == PadLayout::Levels ? level_velocity(pad) : velocity;
        roll_write(c, pad_key(c.project, t, pad), uint8_t(v));
    }
    if (roll_focus(c.pattern(), c.ui, lane) >= 0) c.ui.held_note = int8_t(pad); // held on its note: the pots lock it (roadmap P1)
}

void wheel(Context& c, int delta) {
    if (fix_screen(c.ui)) return; // Found OS 0.10.28: TAKE and REDO BAR show no cursor to move
    roll_unanchor(c.ui); // Found OS 0.10.24: the cursor or the marks move, so K3's window centers afresh
    if (c.ui.sheet_open) {
        c.ui.sheet_row = uint8_t(std::clamp<int>(c.ui.sheet_row + delta, 0, int(sheet_rows) - 1));
        return;
    }
    if (roll_selection_wheel(c, delta)) return; // Shift: marks notes; marked, the wheel moves them (Shift: their pitch)
    if (seq_following(c)) return;               // Settings > SEQ > Follow has the cursor while it plays
    const auto step = c.ui.step_cursor;
    const auto key = c.ui.roll_key;
    if (melody_roll(c.track())) roll_walk(c.pattern(), c.ui, delta); // Found OS 0.10.25: a chord once (shell/roll_chord.h)
    else roll_step(c.pattern(), c.ui, delta, roll_lane(c.track()));
    if (c.ui.step_cursor != step || c.ui.roll_key != key) roll_hear_landing(c); // Found OS 0.10.24: heard once the wheel rests
}

void do_row(Context& c) {
    switch (c.ui.sheet_row % sheet_rows) {
    case RowAccent: roll_flag(c, step_accent); break;
    case RowSlide: roll_flag(c, step_slide); break;
    case RowTie: roll_flag(c, step_tie); break;
    case RowDelete: c.ui.sheet_open = false; roll_erase(c); break;
    default: break;
    }
}

void push(Context& c) {
    if (fix_screen(c.ui)) return; // Found OS 0.10.28: TAKE is kept with TAKE again, not Push; REDO BAR has no note sheet
    if (c.ui.sheet_open) { do_row(c); return; }
    if (roll_paste(c)) return; // Shift + Erase copied the marked notes: here they go
    if (roll_catch(c)) return; // Found OS 0.10.24: pushed while it played, it stops on the last note started (the catch)
    if (roll_focus(c.pattern(), c.ui, roll_lane(c.track())) < 0) { c.notice("No note here"); return; }
    c.ui.sheet_open = true;
    c.ui.sheet_row = RowAccent; // the likely job lit
}

void soft(Context& c, int key) {
    if (c.ui.sheet_open) { // the cards: B1 BACK; the wheel and Push do the rest
        if (key == 0) c.ui.sheet_open = false;
        return;
    }
    // Found OS 0.10.28 (m5, shell/roll_take.h): SHIFT held, and on TAKE or REDO BAR, B1 TAKE and B3 REDO BAR; B2 empty
    if (c.ui.shift || fix_screen(c.ui)) {
        if (key == 0) take_press(c);
        else if (key == 2) redo_press(c);
        return;
    }
    if (key == 1) { c.ui.trig_cards = !c.ui.trig_cards; return; } // ROLL again: the note's TRIG cards, or back
    seq_hub_soft(c, key);
}

void pitch(Context& c, int way) {
    if (fix_screen(c.ui)) return; // Found OS 0.10.28: TAKE and REDO BAR show no cursor's row
    // Found OS 0.10.25: the chord the cursor is on, as it was before the press (a chord's first note taken alone or not)
    RollChord chord;
    const bool in_chord = !c.ui.sheet_open && roll_chord_at(c.pattern(), c.track(), c.ui, chord);
    roll_unanchor(c.ui); // Found OS 0.10.24: K3's window centers afresh
    if (c.ui.sheet_open) { wheel(c, way); return; }
    // Found OS 0.10.27 (Worn PK, 2026-12-07): Minus / Plus move the rows, never the notes, marked or not; marked notes
    // stay marked and go an octave with K3 (seven steps in the key) or Shift + K3 (12 semitones). This REVERSES
    // Melodee's octave on marked notes (roll_marks_octave(), taken out).
    if (in_chord && roll_inside_step(c.pattern(), c.ui, c.track().pattern, chord, way)) return; // inside it, low to high
    if (roll_pads(c.track())) { // Found OS 0.10.29: on a kit a pad at a time, A01 to H16, the encoder walking the hits (Worn PK, "Take both picks")
        c.ui.roll_key = uint8_t(std::clamp(int(c.ui.roll_key) + (way > 0 ? 1 : -1), int(sampler_first_note), int(sampler_last_key)));
        roll_follow(c.pattern(), c.ui);
        roll_select(c.pattern(), c.ui, -1);
        return;
    }
    roll_pitch(c.pattern(), c.ui, way, roll_lane(c.track())); // past its ends, as before
}
} // namespace

const PageSpec roll_page {draw, pad, wheel, push, soft, pitch};

} // namespace melodee
