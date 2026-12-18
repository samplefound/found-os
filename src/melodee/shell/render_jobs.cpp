// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS: the Render layout on the MIDI thread (shell/render_pads.h). A press on a keygroup or synth track in
// Render goes to the track's player; the notes it makes now go out at once, and the rest of a strum from
// render_pump() on MIDI out's pass, each with hit_ns set to its own time, so the engine plays it on its frame
// (EngineHost::send_at) and Seq Record places it where it was heard. A release goes to the player, never to
// pad_keys. Render's notes go straight to the engine, or with the track's arp on (and Note Repeat off) into the arp, as
// Context::key() sends a pad's: each note the player starts is a key pressed, each it stops a key let go (none while
// latched), so a strum's later notes join the keys as they come (Worn PK, 2026-11-27: "I want Arp to work with Render
// chords"). Never through Note Repeat: the player already plays the chord in time. Recorded notes get their lengths as
// their offs go out; under the arp the press is not written, the arp's notes are, as they play (take_arp_notes()).
#include "melodee/shell/context.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/chord_tones.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/snapshot.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/scales.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>

namespace melodee {

RenderPads& Context::render_pads_now() {
    if (!render_state) render_state = std::make_shared<RenderPads>();
    return *render_state;
}

uint64_t Context::render_now() const {
    if (hit_ns) return hit_ns;
    return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

void Context::render_press(unsigned pad, uint8_t velocity) {
    pad %= 16;
    auto& t = track();
    auto& r = render_pads_now();
    r.press(project, ui.track, pad, velocity, render_now());
    render_held = uint16_t(render_held | 1u << pad);
    const uint16_t bit = uint16_t(1u << ui.track % track_count);
    render_writes = uint16_t(ui.recording ? render_writes | bit : render_writes & ~bit);
    const auto& chord = r.grid(project, ui.track).pad[pad]; // built for this press already
    if (chord.n) t.last_note = chord.notes[0];               // its lowest note, as a chord pad's in the other layouts
    chord_tones_heard(ui.chord_tones, ui.track, chord.notes, chord.n, render_shown_name(chord).c_str()); // Found OS 0.10.38: on the melody pads
    ui.chord_pad = int8_t(pad);
    render_out();
}

void Context::render_release(unsigned pad) {
    pad %= 16;
    render_held = uint16_t(render_held & ~(1u << pad));
    render_pads_now().release(pad_track[pad] % track_count, pad, render_now());
    render_out();
}

// As key() sends a pad's note: to the engine, into the take (Seq Record) and into Capture's ring, on the track it is
// Render's on, at its own time. Found OS: with the track's arp on and Note Repeat off, to the arp instead, as key()
// sends it there: a note started is an arp key pressed (not written: the arp's notes are), a note stopped its release,
// none while latched. Which way a note went is the track's at the time: set_arp() and set_repeat() stop Render's notes
// before they change it, so a note's off always goes the way its on went.
void Context::render_out() {
    if (!render_state || render_state->out.empty()) return;
    auto& r = *render_state;
    r.sending.swap(r.out);
    const uint64_t stamp = hit_ns;
    const uint8_t selected = ui.track;
    const bool held = sync_held;
    sync_held = true;
    for (const auto& n : r.sending) {
        hit_ns = n.at;
        ui.track = uint8_t(n.track % track_count);
        const auto& t = project.tracks[ui.track];
        if (t.arp && !t.repeat) {
            if (n.on || !t.arp_latch) send({Command::Type::ArpKey, ui.track, 0, n.key, int16_t(n.on ? n.velocity : 0)});
        } else {
            note(n.track, n.key, n.on ? n.velocity : 0);
            // Found OS 0.10.25: written where it was heard, Rec quantize or not, with its press's chord (Context::record)
            if (n.on && (render_writes >> n.track & 1)) record(n.key, n.velocity, -1, n.press, n.notes);
        }
        if (!n.on) record_release(n.key);
        keep_played(n.track, n.key, n.velocity, n.on);
    }
    r.sending.clear();
    hit_ns = stamp;
    ui.track = selected;
    sync_held = held;
    if (!held && sync_waiting >= 0) {
        const int which = sync_waiting;
        sync_waiting = -1;
        sync_pattern(unsigned(which) >> 8, unsigned(which) & 0xff);
    }
}

uint64_t Context::render_pump(uint64_t now_ns) {
    render_warm(); // the selected track's chords made before its next press needs them (a key, a scale, a project opened)
    if (!render_state) return RenderPads::none;
    auto& r = *render_state;
    // A track whose pads left Render while it sounded (its layout, its sound, 16 Levels, an undo): its notes stop.
    for (unsigned t = 0; t < track_count; ++t)
        if (r.busy(t) && !render_pads(project.tracks[t])) render_off(int(t));
    r.due(now_ns + 200000); // due within a fifth of a millisecond: now (as MIDI out's own pump has it), on its frame
    render_out();
    return r.next_due();
}

void Context::render_off(int t) {
    if (!render_state) return;
    auto& r = *render_state;
    const uint64_t at = render_now();
    for (unsigned k = 0; k < track_count; ++k) {
        if (t >= 0 && unsigned(t) % track_count != k) continue;
        r.all_off(k, at);
        for (unsigned p = 0; p < 16; ++p)
            if (pad_track[p] % track_count == k) render_held = uint16_t(render_held & ~(1u << p));
    }
    render_out();
}

void Context::render_warm() {
    if (!render_pads(track())) return;
    auto& r = render_pads_now();
    if (!r.fresh(project, ui.track)) r.grid(project, ui.track);
}

render::Settings Context::render_settings(unsigned t) const { return render_settings_of(project, project.tracks[t % track_count]); }

const render::Grid& Context::render_grid(unsigned t) { return render_pads_now().grid(project, t % track_count); }

namespace {
// A Render control changed: the project is saved with it, and the screen takes the project again.
void changed(Context& c) { c.dirty = true; ++c.heavy_serial; }
} // namespace

void Context::render_set_genre(unsigned t, int genre) { render_pads_now().set_genre(project, t, genre); changed(*this); }
void Context::render_set_size(unsigned t, int size) { render_pads_now().set_size(project, t, size); changed(*this); }
void Context::render_set_bass(unsigned t, int bass) { render_pads_now().set_bass(project, t, bass); changed(*this); }
void Context::render_set_deviation(unsigned t, int dev) { render_pads_now().set_deviation(project, t, dev); changed(*this); }
void Context::render_set_humanize(unsigned t, int hum) { render_pads_now().set_humanize(project, t, hum); changed(*this); }
void Context::render_set_strum(unsigned t, int strum) { render_pads_now().set_strum(project, t, strum); changed(*this); }
void Context::render_set_direction(unsigned t, int dir) { render_pads_now().set_direction(project, t, dir); changed(*this); }
void Context::render_set_voicing(unsigned t, unsigned pad, int steps) { render_pads_now().set_voicing(project, t, pad, steps); changed(*this); }
void Context::render_set_version(unsigned t, unsigned pad, int code) { render_pads_now().set_version(project, t, pad, code); changed(*this); }

bool Context::render_version_key(int key) {
    if (ui.page != PageId::Keys || !render_pads(track()) || key < 0 || key > 2) return false;
    const int pad = render_version_pad(render_held_here(), render_last_pad(ui.chord_pad));
    if (pad < 0) return false;
    auto& r = render_pads_now();
    const auto& chord = r.grid(project, ui.track).pad[pad];
    const Binding b = render_version_card(track(), unsigned(pad));
    const int next = render::version_step(b.value, key, chord.counts[key]);
    if (next == b.value) return true; // a family with nothing to offer: nothing changes
    apply(b, next);
    close_gesture(); // each press its own undo
    const uint16_t bit = uint16_t(1u << ui.track % track_count);
    render_writes = uint16_t(ui.recording ? render_writes | bit : render_writes & ~bit);
    r.replay(project, ui.track, unsigned(pad), render_now()); // the new chord sounds now, the pad still down
    const auto& now = r.grid(project, ui.track).pad[pad];
    if (now.n) track().last_note = now.notes[0];
    ui.chord_pad = int8_t(pad);
    render_out();
    return true;
}
void Context::render_deal(unsigned t, int way) { render_pads_now().deal(project, t, way); changed(*this); }
void Context::render_deal_row(unsigned t, unsigned pad, int way) { render_pads_now().deal_row(project, t, pad, way); changed(*this); }
void Context::render_deal_rows(unsigned t, unsigned rows, int way) { render_pads_now().deal_rows(project, t, rows, way); changed(*this); }

uint16_t Context::render_held_here() const {
    uint16_t held = 0;
    for (unsigned p = 0; p < 16; ++p)
        if ((render_held >> p & 1) && pad_track[p] % track_count == ui.track % track_count) held = uint16_t(held | 1u << p);
    return held;
}

void Context::render_wheel(int delta) {
    if (!delta || !render_pads(track())) return;
    if (ui.render_nudge) { // Minus held: Deviation; Plus held: Humanize (Worn PK, 2026-11-27); its release does no tap
        ui.render_nudge_turned = true;
        const Binding b = render_cards(track(), ui)[0];
        apply(b, b.value + delta);
        return;
    }
    unsigned rows = 0; // a bit a row, the top row (pads 13-16) bit 0, as RenderPads deals them
    const uint16_t held = render_held_here();
    for (unsigned p = 0; p < 16; ++p) if (held >> p & 1) rows |= 1u << (3 - p / 4);
    apply(render_deal_card(rows ? rows : 0xf), delta);
}

// The chords as the Keys page draws them (Snapshot::render_chords): Render's letter name without the voicing build()
// adds (" +2": K1's card says it) and with "(add9)" as "add9", as the mockup has it; the numeral of the pad's place
// in its row; its band.
std::string render_shown_name(const render::PadChord& c) {
    std::string name = c.name;
    if (c.steps) if (auto cut = name.rfind(' '); cut != std::string::npos) name.resize(cut);
    if (auto add = name.find("(add9)"); add != std::string::npos) name.replace(add, 6, "add9");
    return name;
}

void render_chords_of(const render::Grid& grid, RenderChords& out) {
    out.shown = true;
    for (unsigned p = 0; p < 16; ++p) {
        const auto& c = grid.pad[p];
        const std::string name = render_shown_name(c);
        std::snprintf(out.name[p].data(), out.name[p].size(), "%s", name.c_str());
        const char* numerals = grid.rownum[3 - p / 4]; // the row's four, top row first, a space between
        unsigned at = p % 4;
        while (at && *numerals) { if (*numerals++ == ' ') --at; }
        size_t n = 0;
        while (numerals[n] && numerals[n] != ' ' && n + 1 < out.numeral[p].size()) { out.numeral[p][n] = numerals[n]; ++n; }
        out.numeral[p][n] = 0;
        out.band[p] = uint8_t(std::clamp(c.cls, 0, 4));
        out.version[p] = c.version; // Found OS 0.10.31
        for (unsigned f = 0; f < 3; ++f) out.counts[p][f] = c.counts[f];
        std::snprintf(out.outside[p].data(), out.outside[p].size(), "%s", c.outside);
    }
}

} // namespace melodee
