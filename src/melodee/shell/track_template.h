// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/project.h"
#include "melodee/shell/new_track.h"

// Found OS 0.10.32, the track template (Worn PK, 2026-11-26: "that would be ideal so that it aligns with my templates";
// 2026-12-11: "yes, named but empty"). A new project's tracks 1 to 14 are his Live 3 and Logic template, in its order
// and with its names, so a track leaves the Sample as a stem named and numbered as the Logic track it lands on. Each
// is empty until he picks its type; the track types open on the one it is for (Claude's picks, settled 12-11). Tracks
// 15 and 16 are free. Their colors are ui/shades.h's, the template's own.
//
// Clear Track (PAD BANK + ERASE + pad) leaves a template track as the template has it: named and empty, out of the
// stems, its number, color and pads unchanged (settled 12-11: "no changes to deleting a track"). A project made before
// 0.10.32 is not templated (Project::templated, TPLT in the file) and keeps every older behavior.
namespace melodee {

struct TemplateTrack {
    const char* name;
    NewType type;
};

constexpr TemplateTrack track_template[] {
    {"Acoustic Drums", NewType::Drum},  {"Drum Machine", NewType::Drum}, {"Accent Percussion", NewType::Drum},
    {"Sample Chops", NewType::Sample},  {"Piano", NewType::Keygroup},    {"Elec Piano", NewType::Keygroup},
    {"Synth Keys", NewType::Keygroup},  {"Synth Pad", NewType::Keygroup}, {"Synth Arp", NewType::Keygroup},
    {"Bass", NewType::Keygroup},        {"Synth Bass", NewType::Keygroup}, {"Guitar", NewType::Keygroup},
    {"Strings", NewType::Keygroup},     {"Vox", NewType::Sample},
};
constexpr unsigned template_tracks = sizeof(track_template) / sizeof(track_template[0]);
static_assert(template_tracks == 14 && template_tracks <= track_count, "his template's 14 tracks");

// Track t's place in the template, in a templated project; nullptr otherwise (15, 16, or an older project).
inline const TemplateTrack* template_track(const Project& project, unsigned t) {
    return project.templated && t < template_tracks ? &track_template[t] : nullptr;
}

// Track t as the template has it, its name kept when the type is picked or a sound loads (Track::named).
inline void template_name(Track& track, const TemplateTrack& place) {
    track.set_name(place.name);
    track.named = true;
}

// A new project's tracks: the template's 14 named and empty.
inline void apply_track_template(Project& project) {
    project.templated = true;
    for (unsigned t = 0; t < template_tracks; ++t) template_name(project.tracks[t], track_template[t]);
}

} // namespace melodee
