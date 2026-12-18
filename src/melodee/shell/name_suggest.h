// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/model/project.h"
#include "melodee/shell/name_entry.h"
#include <array>

// K1 on the Name sheet: ready names for what is being named, the one made
// for it first (a free project name, the sound's own name, the marker's).
namespace melodee {

constexpr unsigned max_suggestions = 10;
inline unsigned name_suggestions(const NameEntry& e, std::array<const char*, max_suggestions>& out) {
    unsigned n = 0;
    if (e.first_suggestion[0]) out[n++] = e.first_suggestion;
    static const char* const projects[] {"Sketch", "Demo", "Beat", "Jam", "Live set", "Idea"};
    static const char* const sounds[] {"BASS", "LEAD", "PAD", "KEYS", "PLUCK", "BRASS", "FX"};
    static const char* const banks[] {"DRUMS", "BREAK", "PERC", "CHOPS", "VOX", "FX"};
    static const char* const tracks[] {"DRUMS", "BASS", "KEYS", "LEAD", "PAD", "VOX", "GUITAR", "FX"};
    auto add = [&](const char* const* list, unsigned count) { for (unsigned k = 0; k < count && n < max_suggestions; ++k) out[n++] = list[k]; };
    switch (e.target) {
    // Found OS 0.10.40 (Worn PK, 2026-12-15: "The only suggest I would want is the current date in this format yy-mmdd.
    // I don't use anything else when creating tracks until I move them over to Logic to finish"): a project's name, the
    // one in the box and then today's date, not the word list.
    case NameTarget::ProjectSave: case NameTarget::ProjectSaveAs: case NameTarget::ProjectRename: case NameTarget::NewProject:
        if (e.date_suggestion[0] && std::strcmp(e.date_suggestion, e.first_suggestion) != 0 && n < max_suggestions) out[n++] = e.date_suggestion;
        break;
    case NameTarget::Marker: case NameTarget::Scene: add(Song::marker_names, Song::marker_name_count); break; // a scene: a part
    case NameTarget::Sound: case NameTarget::PluginPreset: add(sounds, 7); break; // Found OS 0.10.43: a U- preset too
    case NameTarget::Bank: add(banks, 6); break;
    case NameTarget::Track: add(tracks, 8); break;
    case NameTarget::None: case NameTarget::Sample: break; // a sample keeps its own name first
    default: add(projects, 6); break;
    }
    return n;
}

} // namespace melodee
