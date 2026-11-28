// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/scales.h"
#include "melodee/shell/zone_shapes.h"
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

// Found OS: what Stage's INFO says of a keygroup track's instrument (Worn PK, 2026-11-27, option B of
// mockups/instrument-stage): its name, how many velocity layers and files, its format and folder, the keys it covers
// and where it was sampled, all read from what loaded. The same for an SFZ, an MPC program, an EXS, a DecentSampler
// or SoundFont preset, or a single sample. Pure (no JUCE): the page (pages/instrument_map.cpp), the instrument check
// and the host tests share it.
namespace melodee {

struct InstrumentFacts {
    std::string name;    // the file's own name, as it is written (an .sf2 preset's or a program pad's: its slot's)
    std::string format;  // XPM, SFZ, EXS, SF2, DECENTSAMPLER, WAV ...
    std::string folder;  // the folder it is in
    std::string keys;    // the lowest key it covers to the highest, Akai's names ("C-2 to G8")
    std::string sampled; // its roots: "C2 to C5, every second note", or the count where they are not evenly spaced
    unsigned layers = 1, files = 1;
};

// Where an instrument was sampled, from its roots: one note alone, a range whose roots are evenly spaced said so
// ("C2 to C5, every second note"; twelve apart, every octave), else the range and how many ("C2 to C5, 19 notes").
inline std::string sampled_words(std::vector<int> roots) {
    std::sort(roots.begin(), roots.end());
    roots.erase(std::unique(roots.begin(), roots.end()), roots.end());
    if (roots.empty()) return {};
    if (roots.size() == 1) return note_name(roots[0]);
    std::string range = note_name(roots.front()) + " to " + note_name(roots.back());
    const int step = roots[1] - roots[0];
    bool even = true;
    for (size_t n = 1; n < roots.size(); ++n) even &= roots[n] - roots[n - 1] == step;
    static const char* const every[] {"", "every note", "every second note", "every third note", "every fourth note", "every fifth note",
                                      "every sixth note", "every seventh note", "every eighth note", "every ninth note", "every tenth note",
                                      "every eleventh note", "every octave"};
    if (even && step >= 1 && step <= 12) return range + ", " + every[step];
    return range + ", " + std::to_string(roots.size()) + " notes";
}

// `path`: the file loaded, an .sf2's preset ("<file>.sf2#3") or a program's pad ("<file>.xpj#k1") with what follows
// its '#'; `slot_name`: its slot's name, which names those two. An instrument's `shapes` (a release sample's root is
// not where it was sampled), velocity `layers`, `files` and keys; a single sample plays on every key, as recorded on
// `root_key` (model/scales.h keyed_root()).
inline InstrumentFacts instrument_facts(const std::string& path, const std::string& slot_name, bool instrument,
                                        const std::vector<ZoneShape>& shapes, unsigned layers, unsigned files, int low_key,
                                        int high_key, int root_key) {
    namespace fs = std::filesystem;
    InstrumentFacts out;
    std::string file = path;
    bool part = false; // a preset or pad of a file holding several
    if (auto mark = path.rfind('#'); mark != std::string::npos && mark > path.rfind('/') + 1) {
        const std::string before = path.substr(0, mark);
        const auto dot = before.rfind('.');
        if (dot != std::string::npos && before.size() - dot <= 9) { file = before; part = true; }
    }
    const fs::path at(file);
    out.name = part && !slot_name.empty() ? slot_name : at.stem().string();
    std::string ext = at.extension().string();
    if (!ext.empty()) ext.erase(0, 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return char(std::toupper(c)); });
    out.format = ext == "DSPRESET" ? "DECENTSAMPLER" : ext;
    out.folder = at.parent_path().filename().string();
    if (!instrument) {
        out.keys = note_name(0) + " to " + note_name(127);
        out.sampled = note_name(std::clamp(root_key, 0, 127));
        return out;
    }
    out.layers = std::max(1u, layers);
    out.files = files;
    if (low_key <= high_key) out.keys = low_key == high_key ? note_name(low_key) : note_name(low_key) + " to " + note_name(high_key);
    std::vector<int> roots;
    for (const auto& z : shapes) if (!(z.flags & ZoneShape::Release)) roots.push_back(z.root);
    out.sampled = sampled_words(roots);
    return out;
}

} // namespace melodee
