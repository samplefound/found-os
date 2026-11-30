// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Found OS 0.10: switching sequences and keeping their lengths, where round 2's pattern chains were (seq-sheet2 B,
// gone with Melodee's links). A chain queued a pattern in the last bar of the one playing so it began as that one
// ended; a sequence picked while another plays is launched the same way: in the last bar of the sequence playing,
// counted from the bar it took over on (EngineHost::launched_at()), every track for the bar line, so it takes over as
// that one ends (Worn PK, 2026-11-29: "when you pick a new sequence, the old one must play to the end before
// switching"). Its tempo and mutes come on that bar from the audio thread; its key and scale go live here on it.
// Every track's pattern n is one length (model/sequence_columns.h): the helpers below keep it so.
#include "melodee/shell/context.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/shell/sequences.h"
#include <algorithm>
#include <string>

namespace melodee {

void Context::sequence_tick() {
    const uint32_t bar = std::max(1u, project.bar_ticks());
    if (scene_waiting >= 0) {
        if (!host.playing()) { const unsigned n = unsigned(scene_waiting); scene_waiting = -1; launch_scene(n, true); } // stopped meanwhile: now
        else if (host.song_playing()) scene_waiting = -1; // the song plays the tracks
        else if (takeover.scene < 0) { // the sequence playing is the one in hand: is the next bar line its end?
            // host.ticks() is the next tick to play: a launch sent now takes the first bar line at or after it, so it
            // goes once that line ends a pass (inside the last bar, never on its first tick, which is a bar line too).
            const uint32_t ticks = host.ticks(), from = host.launched_at();
            const uint32_t length = whole_bars(seq_ticks(project.scene), bar, project.max_length());
            const uint32_t line = (ticks + bar - 1) / bar * bar;
            if (line > from && (line - from) % length == 0 && line != ticks) launch_scene(unsigned(scene_waiting), true);
        }
    }
    // It took over: the bar line's tick has played (ticks() is past it).
    if (takeover.scene >= 0 && (!host.playing() || host.song_playing() || host.ticks() > takeover.at)) {
        take_live(unsigned(takeover.scene));
        takeover = {};
    }
    ui.seq_now = int16_t(takeover.scene >= 0 ? takeover.was : int16_t(project.scene % pattern_count));
    ui.seq_next = scene_waiting >= 0 ? scene_waiting : takeover.scene;
}

uint32_t Context::seq_ticks(unsigned n) const { return sequence_ticks(patterns, n); }

void Context::sequence_to(unsigned n, uint32_t ticks, bool free) {
    n %= pattern_count;
    ticks = std::clamp<uint32_t>(ticks, 1, project.max_length());
    for (unsigned t = 0; t < track_count; ++t) {
        auto& p = patterns.at[t][n];
        stop_growing(t, n);
        if (p.length == ticks && p.free == free) continue;
        if (ticks > p.length) p.cut(p.length); // the new bars empty: nothing hidden past the old end comes back
        else p.cut(ticks);                      // past the new end: gone
        p.length = ticks;
        p.free = free;
        p.fit_lanes();
        sync_pattern(t, n);
    }
}

void Context::even_sequence(unsigned n, unsigned from) {
    n %= pattern_count;
    uint32_t holding = 0;
    for (unsigned t = 0; t < track_count; ++t)
        if (pattern_holds(patterns.at[t][n])) holding = std::max(holding, patterns.at[t][n].length);
    const auto& source = patterns.at[from % track_count][n];
    const uint32_t length = holding ? holding : source.length;
    const bool free = holding ? false : source.free;
    for (unsigned t = 0; t < track_count; ++t) {
        auto& p = patterns.at[t][n];
        if (pattern_holds(p) || (p.length == length && p.free == free)) continue;
        p.length = length;
        p.free = free;
        p.fit_lanes();
        sync_pattern(t, n);
    }
}

void Context::place_pattern(unsigned t, unsigned n, Pattern made, bool cut) {
    t %= track_count; n %= pattern_count;
    const uint32_t bar = std::max(1u, project.bar_ticks()), most = project.max_length();
    bool elsewhere = false; // the sequence holds something on another track: its length stands
    for (unsigned k = 0; k < track_count; ++k) elsewhere |= k != t && pattern_holds(patterns.at[k][n]);
    uint32_t length = elsewhere ? seq_ticks(n) : whole_bars(made.length, bar, most);
    if (made.length > length && cut) { made.cut(length); made.length = length; }
    if (made.length > length) length = whole_bars(made.length, bar, most); // no note cut: the sequence longer on every track
    sequence_to(n, length); // (another track's notes stand: it is as long as they are, or longer)
    write_out(made, length);
    made.free = false;
    patterns.at[t][n] = std::move(made);
    sync_pattern(t, n);
}

} // namespace melodee
