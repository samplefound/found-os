// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/limits.h"
#include "melodee/model/pad_params.h"
#include "melodee/model/project.h"

// Found OS after 1.0.1: the send buses a song's STEMS export writes a file for, a bit a bus (A first). Every way a song
// feeds one: a track's send, a kit pad's own (or a keygroup's sound's, from a file), a submix's when a track or a pad plays into it, and a send moved by a lane
// of a pattern the song plays or by an LFO or follower. Until 1.0.1 only a track's own send counted, so a reverb or a
// delay fed any other way was in Mix.wav and in no stem.
namespace melodee {

inline unsigned stem_buses(const Project& project, const PatternBank& patterns) {
    unsigned fed = 0, subs = 0; // subs: a bit a submix something plays into
    auto lane = [&](const Track& track, unsigned param) { // a send lane's bus, as a bit; 0 for any other lane
        if (param >= motion_send(0) && param <= motion_send(bus_count - 1)) return 1u << (param - motion_send(0));
        const int value = pad_param_of(param) - int(PadParam::SendA);
        return track.sampled() && value >= 0 && value < int(bus_count) ? 1u << value : 0u;
    };
    for (const auto& track : project.tracks) {
        if (!track.used()) continue;
        for (unsigned b = 0; b < bus_count; ++b) if (track.mix.sends[b]) fed |= 1u << b;
        if (track.mix.out) subs |= 1u << (track.mix.out - 1);
        if (!track.sampled()) continue;
        for (const auto& pad : track.pads) {
            if (!pad.used() && !pad.layered()) continue;
            for (unsigned b = 0; b < bus_count; ++b) if (pad.sends[b]) fed |= 1u << b;
            if (pad.out) subs |= 1u << (pad.out - 1);
        }
    }
    for (unsigned n = 0; n < sub_count; ++n)
        if ((subs >> n) & 1) for (unsigned b = 0; b < bus_count; ++b) if (project.subs[n].mix.sends[b]) fed |= 1u << b;
    for (unsigned n = 0; n < project.song.count; ++n) {
        const auto& clip = project.song.clips[n];
        const unsigned t = clip.track % track_count;
        if (clip.muted || !project.tracks[t].used()) continue;
        for (const auto& point : patterns.at[t][clip.pattern % pattern_count].motion)
            if (point.value > 0) fed |= lane(project.tracks[t], point.param);
    }
    for (const auto& mod : project.modulators) {
        if (mod.kind == ModKind::Off) continue;
        for (const auto& target : mod.targets)
            if (target.used() && target.depth && project.tracks[target.track].used()) fed |= lane(project.tracks[target.track], target.param);
    }
    return fed;
}

} // namespace melodee
