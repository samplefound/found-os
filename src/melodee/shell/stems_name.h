// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include <cstddef>
#include <string>

namespace melodee {

// Found OS 0.10.32, stems for Logic (Worn PK, 2026-12-11: "agree"): the stems' folder is "<name>-<tempo>bpm", as he
// names his Live 3 stems' folders by hand ("B31-83bpm" in ~/_MPC Stems), the tempo in tenths of a BPM shown whole, or
// to a tenth when it has one ("92.5bpm"); the name is shortened so the whole fits in `most` characters.
inline std::string stems_folder_name(std::string name, unsigned tenths, size_t most) {
    const std::string bpm = "-" + std::to_string(tenths / 10) + (tenths % 10 ? "." + std::to_string(tenths % 10) : std::string()) + "bpm";
    if (name.size() + bpm.size() > most) name.resize(most > bpm.size() ? most - bpm.size() : 0);
    return name + bpm;
}

} // namespace melodee
