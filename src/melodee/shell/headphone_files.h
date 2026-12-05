// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
// Found OS 0.10.14: the headphone profiles on the card, FoundOS/Headphones/<name>.txt, as the web page lists them and
// Settings > AUDIO > Headphones offers them (shell/headphone_eq.h). A file the reader refuses (copied there by hand)
// is listed with why, and never offered. Plain C++, no JUCE.
#include "melodee/shell/headphone_eq.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

namespace melodee {

inline std::string headphone_folder(const std::string& card_top) {
    if (card_top.empty()) return {};
    return (std::filesystem::path(card_top) / "FoundOS" / "Headphones").string();
}

struct HeadphoneFile {
    std::string name, file; // "Sennheiser HD 6XX", "Sennheiser HD 6XX.txt"
    HeadphoneProfile profile;
    std::string why;        // empty: it plays
    bool ok() const { return why.empty(); }
};

// One file, read and checked. Larger than the reader takes: refused without reading it all.
inline HeadphoneFile read_headphone_file(const std::filesystem::path& path) {
    HeadphoneFile f;
    f.file = path.filename().string();
    f.name = headphone_name(f.file);
    std::error_code error;
    auto size = std::filesystem::file_size(path, error);
    if (error) { f.why = "Can't be read."; return f; }
    if (size > headphone_file_most) { f.why = "Too big to be AutoEQ's parametric text."; return f; }
    std::ifstream in(path, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto r = read_headphone_profile(text);
    if (r.ok) f.profile = r.profile;
    else f.why = r.why;
    return f;
}

// The folder's .txt files (hidden ones and Mac "._" files left out), by name, case ignored. Two files that make
// one name (by hand): the first in that order is the one offered, the other listed with why.
inline std::vector<HeadphoneFile> list_headphones(const std::string& folder) {
    std::vector<HeadphoneFile> out;
    if (folder.empty()) return out;
    std::error_code error;
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        const auto& p = it->path();
        std::string file = p.filename().string();
        if (file.empty() || file[0] == '.') continue;
        if (file.size() < 5 || headphone_detail::upper(file.substr(file.size() - 4)) != ".TXT") continue;
        std::error_code kind;
        if (!it->is_regular_file(kind)) continue;
        out.push_back(read_headphone_file(p));
        if (out.size() >= 64) break; // a folder of hundreds is not what this is for
    }
    auto key = [](const std::string& s) { return headphone_detail::upper(s); };
    std::sort(out.begin(), out.end(), [&](const HeadphoneFile& a, const HeadphoneFile& b) {
        return key(a.name) != key(b.name) ? key(a.name) < key(b.name) : a.file < b.file;
    });
    for (std::size_t n = 1; n < out.size(); ++n)
        if (out[n].ok() && key(out[n].name) == key(out[n - 1].name)) out[n].why = "Another file has this name.";
    return out;
}

// The names Settings offers: the files that play.
inline std::vector<std::string> headphone_names(const std::vector<HeadphoneFile>& files) {
    std::vector<std::string> names;
    for (const auto& f : files) if (f.ok()) names.push_back(f.name);
    return names;
}

// A preamp as the page shows it: "-6.1", "-8.66", "0".
inline std::string headphone_db_text(float db) {
    char text[16];
    std::snprintf(text, sizeof(text), "%.2f", double(db));
    std::string s = text;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s == "-0" ? "0" : s;
}

} // namespace melodee
