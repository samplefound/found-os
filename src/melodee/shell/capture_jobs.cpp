// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Roadmap P5, always-on capture, on round 2's Shift + Seq Record (Recall,
// capture C): every note played on any track (the pads, the keys, MIDI in)
// goes into a ring made once (shell/capture_ring.h), Record on or not; where
// the transport runs it is placed as Seq Record would place it (its stamp
// less the output latency, on the nearest tick). Shift + Seq Record lays the
// last of it into patterns after the fact: the phrase (or as many bars as
// Settings keeps) the same bars for every track that played in it, onto each
// track's pattern in the sequence in hand (Found OS 0.10); one undo for all.
#include "melodee/shell/context.h"
#include "melodee/engine/engine_host.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace melodee {
using Type = Command::Type;

// The transport's runs: a new one when it starts, and when it jumps back (Locate, the song's loop, a new Play).
void Context::capture_tick() {
    bool running = host.playing() && !host.count_in();
    uint32_t ticks = host.ticks();
    if (!running) { capture_run = 0; return; }
    if (!capture_run || ticks < capture_ticks) capture_run = uint16_t(capture_run_next++ % 0xffff + 1);
    capture_ticks = ticks;
}

void Context::keep_played(unsigned t, int k, int velocity, bool down) {
    capture_tick(); // the run this note falls in, even between the loop's looks
    int position = 0;
    uint32_t ticks = 0;
    bool placed = capture_run && host.heard_place(t, hit_ns, position, ticks);
    if (capture_run && !placed) ticks = host.ticks();
    if (down) capture_ring->press(t, k, velocity, now, capture_run, ticks);
    else capture_ring->release(t, k, now, ticks);
}

// Found OS 0.10 (Claude's reading, settled with "Cut VARY, keep Recall", 2026-11-29): Recall writes onto the tracks
// that were played, in the sequence in hand, added to what is there as if it had been recorded: each note where it fell
// in the sequence's passes (played stopped: from its top), on its length; one undo for all. Found OS 0.10.4: the newest
// pass alone (below).
void Context::capture() {
    const auto& set = ui.settings;
    CaptureAsk ask;
    ask.bar = std::max(1u, project.bar_ticks());
    ask.bars = set.capture_bars;
    ask.grid = set.capture_quantise == 0 ? 1 : set.capture_quantise == 1 ? sixteenth_ticks : 2 * sixteenth_ticks;
    ask.tick_ms = 60000.0 / (std::max(tempo_now(), 300u) / 10.0) / ticks_per_quarter;
    ask.now = now;
    ask.ticks = host.ticks();
    ask.tracks = 0;
    for (unsigned t = 0; t < track_count; ++t) if (project.tracks[t].used()) ask.tracks |= uint16_t(1u << t);
    CaptureWindow window = capture_window(*capture_ring, ask);
    if (!window.any) { notice("Nothing played to recall"); return; }
    const unsigned n = project.scene % pattern_count;
    const uint32_t length = std::max<uint32_t>(seq_ticks(n), 1);
    // Found OS 0.10.4 (Worn PK on the unit, 2026-11-30: Recall "saved 2 chords on top of each other" over a 4-bar loop):
    // the newest pass only, at most the sequence's length counted back from the window's end (the bar after the last
    // note), so passes never fold onto the same bars. A Free sequence takes the window as long as it is.
    if (!patterns.at[ui.track % track_count][n].is_free() && window.length > length) {
        const uint32_t drop = window.length - length;
        window.start += window.run ? drop : uint32_t(std::lround(drop * ask.tick_ms)); // played stopped: ms
        window.length = length;
    }
    // Where the window's top falls in the sequence's passes: on the transport, from where its patterns began.
    int64_t top = 0;
    if (window.run) {
        top = (int64_t(window.start) - int64_t(host.launched_at())) % int64_t(length);
        if (top < 0) top += int64_t(length);
    }
    close_gesture();
    Edit edit;
    edit.what = "Recall";
    edit.track = ui.track;
    edit.column = int16_t(n);
    unsigned count = 0, notes = 0;
    for (unsigned k = 0; k < track_count; ++k) {
        unsigned t = (ui.track + k) % track_count; // the selected track first
        if (!(ask.tracks >> t & 1)) continue;
        Pattern laid;
        if (!lay_capture(*capture_ring, t, window, ask, laid)) continue;
        Pattern into = patterns.at[t][n];
        const Pattern before = into;
        for (auto e : laid.events) {
            e.tick = uint32_t((top + int64_t(e.tick)) % int64_t(length));
            e.length = uint16_t(std::min<uint32_t>(e.length, length));
            if (into.add(e)) ++notes;
        }
        into.free = false;
        if (into == before) continue;
        edit.column_before.push_back({uint8_t(t), before});
        edit.column_after.push_back({uint8_t(t), std::move(into)});
        ++count;
    }
    if (edit.column_after.empty()) { notice("Nothing played to recall"); return; }
    for (const auto& [t, value] : edit.column_after) restore_pattern(t, n, value);
    even_sequence(n, ui.track); // a Free sequence: its length, every track's
    ui.captured_pattern = uint8_t(n);
    ui.captured_tracks = uint8_t(count);
    ui.captured_at = now ? now : 1;
    edits.push(std::move(edit));
    dirty = true;
    notice("Recall: " + std::to_string(notes) + (notes == 1 ? " note" : " notes") + " into SEQ " + std::to_string(n + 1));
}

} // namespace melodee
