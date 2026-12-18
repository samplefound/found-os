// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.43: a plug-in track's sound saved as a preset of the user's own (Worn PK, 2026-12-18: "Found OS saves
// presets"), with SHIFT + SAMPLE SELECT, and listed on PRESETS as "U-" and its name ("U for user"), to load in any
// project with no Mac. The file is Found OS's own, not the MPC's .xpl ("Keeps it native and also something Found OS can
// claim as a feature").
//
// Where they live (Claude's call, open to his review): FoundOS/Presets/<plug-in> <FORMAT>/<name>.fosp on the card,
// outside FoundOS/Plugins, so the Device page's delete or a reinstall of the plug-in never takes them. The folder is
// named by what the plug-in calls itself and its format ("Ultramaster KR-106 LV2"), since one plug-in's states don't load in
// another format of it; a file says the same inside, and one for another plug-in or format is not listed.
//
// The file is text, so a person can see what it is: a first line with the layout's version, then one "key=value" a
// line: name, plugin, format, id (the plug-in's unique id as Found OS's hosts give it), bytes and check (the state's
// size and FNV-1a, so a cut-off copy is refused rather than loaded), and state (the plug-in's own state, as the
// project saves it, in standard base64). A key a later layout adds is skipped; a later version is refused.
// Plain C++, no JUCE: tests/melodee.cpp reads it too.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace melodee {

constexpr int user_preset_first = 1 << 21;      // PRESETS' numbers for them: past every program and .xpl preset
constexpr const char* user_preset_prefix = "U-"; // how PRESETS names one
constexpr const char* user_preset_ext = ".fosp";
constexpr const char* user_preset_head = "Found OS preset ";
constexpr int user_preset_version = 1;
constexpr unsigned user_preset_name_most = 23;  // the Name sheet's room, as a saved sound's
constexpr size_t user_preset_bytes_most = 16u << 20; // the largest file read

struct UserPreset {
    std::string name;    // as typed, "Jura Brass"
    std::string plugin;  // what the plug-in calls itself, "KR-106"
    std::string format;  // format_tag(): "LV2", "VST3", "VST2", "ARMV7", "CLAP"
    int32_t id = 0;      // its unique id (PluginDescription::uniqueId)
    std::vector<uint8_t> state;
};

namespace user_preset_detail {
constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
inline int sextet(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}
// A character the card's file systems (FAT32, exFAT) can't hold in a name, or a control character.
inline bool unsafe(char c) { return static_cast<unsigned char>(c) < 32 || std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos; }
inline char lower(char c) { return char(std::tolower(static_cast<unsigned char>(c))); }
// Spaces and dots off both ends: FAT drops a trailing dot or space, and a leading dot hides the file.
inline std::string trimmed(std::string s) {
    auto first = s.find_first_not_of(" ."), last = s.find_last_not_of(" .");
    return first == std::string::npos ? std::string() : s.substr(first, last - first + 1);
}
} // namespace user_preset_detail

inline std::string base64_encode(const std::vector<uint8_t>& in) {
    using user_preset_detail::alphabet;
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    size_t n = 0;
    for (; n + 3 <= in.size(); n += 3) {
        uint32_t v = uint32_t(in[n]) << 16 | uint32_t(in[n + 1]) << 8 | in[n + 2];
        out += alphabet[v >> 18 & 63]; out += alphabet[v >> 12 & 63]; out += alphabet[v >> 6 & 63]; out += alphabet[v & 63];
    }
    if (n < in.size()) {
        uint32_t v = uint32_t(in[n]) << 16 | (n + 1 < in.size() ? uint32_t(in[n + 1]) << 8 : 0);
        out += alphabet[v >> 18 & 63]; out += alphabet[v >> 12 & 63];
        out += n + 1 < in.size() ? alphabet[v >> 6 & 63] : '=';
        out += '=';
    }
    return out;
}

// Standard base64 with its padding, nothing else in it; false for anything else.
inline bool base64_decode(std::string_view in, std::vector<uint8_t>& out) {
    out.clear();
    if (in.size() % 4) return false;
    out.reserve(in.size() / 4 * 3);
    for (size_t n = 0; n < in.size(); n += 4) {
        const bool last = n + 4 == in.size();
        int a = user_preset_detail::sextet(in[n]), b = user_preset_detail::sextet(in[n + 1]);
        int c = in[n + 2] == '=' && last ? -2 : user_preset_detail::sextet(in[n + 2]);
        int d = in[n + 3] == '=' && last ? -2 : user_preset_detail::sextet(in[n + 3]);
        if (a < 0 || b < 0 || c == -1 || d == -1 || (c == -2 && d != -2)) return false;
        out.push_back(uint8_t(a << 2 | b >> 4));
        if (c >= 0) out.push_back(uint8_t((b & 15) << 4 | c >> 2));
        if (d >= 0) out.push_back(uint8_t((c & 3) << 6 | d));
    }
    return true;
}

inline uint32_t user_preset_check(const std::vector<uint8_t>& bytes) {
    uint32_t h = 2166136261u;
    for (uint8_t b : bytes) { h ^= b; h *= 16777619u; }
    return h;
}

// The file's name for a preset name: the name less the spaces and dots at its ends, "" when nothing is left.
inline std::string user_preset_stem(std::string_view name) {
    std::string s(name);
    for (char& c : s) if (user_preset_detail::unsafe(c)) c = '_';
    return user_preset_detail::trimmed(s);
}

// Whether two names land on one file: the card's file systems don't tell case apart.
inline bool same_user_preset(std::string_view a, std::string_view b) {
    auto x = user_preset_stem(a), y = user_preset_stem(b);
    return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](char p, char q) {
        return user_preset_detail::lower(p) == user_preset_detail::lower(q);
    });
}

// The plug-in's folder under FoundOS/Presets: "Ultramaster KR-106 LV2".
inline std::string user_preset_folder(std::string_view plugin, std::string_view format) {
    std::string s(plugin);
    for (char& c : s) if (user_preset_detail::unsafe(c)) c = '_';
    s = user_preset_detail::trimmed(s);
    if (s.size() > 64) s = user_preset_detail::trimmed(s.substr(0, 64));
    if (s.empty()) s = "Plug-in";
    return s + " " + std::string(format);
}

inline std::string write_user_preset(const UserPreset& p) {
    char line[64];
    std::string out = user_preset_head + std::to_string(user_preset_version) + "\n";
    auto one_line = [](std::string v) { for (char& c : v) if (c == '\n' || c == '\r') c = ' '; return v; };
    out += "name=" + one_line(p.name) + "\n";
    out += "plugin=" + one_line(p.plugin) + "\n";
    out += "format=" + one_line(p.format) + "\n";
    out += "id=" + std::to_string(p.id) + "\n";
    out += "bytes=" + std::to_string(p.state.size()) + "\n";
    std::snprintf(line, sizeof(line), "check=%08x\n", unsigned(user_preset_check(p.state)));
    out += line;
    out += "state=" + base64_encode(p.state) + "\n";
    return out;
}

// False, with why, for a file that isn't one of these, is of a later layout, misses a key, or whose state doesn't
// match its size and check.
inline bool read_user_preset(std::string_view text, UserPreset& out, std::string* why = nullptr) {
    auto fail = [&](const char* w) { if (why) *why = w; return false; };
    out = UserPreset {};
    std::string_view head(user_preset_head);
    if (text.substr(0, head.size()) != head) return fail("not a Found OS preset");
    size_t at = text.find('\n');
    if (at == std::string_view::npos) return fail("cut off");
    std::string version(text.substr(head.size(), at - head.size()));
    if (!version.empty() && version.back() == '\r') version.pop_back();
    if (version.empty() || version.find_first_not_of("0123456789") != std::string::npos) return fail("not a Found OS preset");
    if (std::atoi(version.c_str()) < 1 || std::atoi(version.c_str()) > user_preset_version) return fail("a later Found OS's preset");
    bool name = false, plugin = false, format = false, id = false, bytes = false, check = false, state = false;
    unsigned long long size = 0;
    unsigned long sum = 0;
    while (at + 1 < text.size()) {
        size_t start = at + 1;
        at = text.find('\n', start);
        if (at == std::string_view::npos) return fail("cut off"); // every line ends: one that doesn't was cut short
        std::string_view l = text.substr(start, at - start);
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        auto eq = l.find('=');
        if (eq == std::string_view::npos) continue;
        auto key = l.substr(0, eq), value = l.substr(eq + 1);
        std::string v(value);
        if (key == "name") { out.name = v; name = true; }
        else if (key == "plugin") { out.plugin = v; plugin = true; }
        else if (key == "format") { out.format = v; format = true; }
        else if (key == "id") { char* end = nullptr; long long x = std::strtoll(v.c_str(), &end, 10); id = !v.empty() && end && !*end; out.id = int32_t(x); }
        else if (key == "bytes") { char* end = nullptr; size = std::strtoull(v.c_str(), &end, 10); bytes = !v.empty() && end && !*end; }
        else if (key == "check") { char* end = nullptr; sum = std::strtoul(v.c_str(), &end, 16); check = v.size() == 8 && end && !*end; }
        else if (key == "state") { state = base64_decode(value, out.state); if (!state) return fail("damaged state"); }
    }
    if (!name || !plugin || !format || !id || !bytes || !check || !state) return fail("a line missing");
    if (out.state.size() != size || user_preset_check(out.state) != uint32_t(sum)) return fail("damaged state");
    if (user_preset_stem(out.name).empty()) return fail("no name");
    return true;
}

// How PRESETS lists it: "U-Jura Brass".
inline std::string user_preset_row(std::string_view name) { return std::string(user_preset_prefix) + std::string(name); }

// The name to save under from what PRESETS says the sound came from: a U- row's own name, a plug-in's preset as named.
inline std::string user_preset_start(std::string_view picked) {
    std::string_view prefix(user_preset_prefix);
    std::string s(picked.substr(0, prefix.size()) == prefix ? picked.substr(prefix.size()) : picked);
    auto slash = s.rfind('/'); // a key "folder/name": the name
    if (slash != std::string::npos) s = s.substr(slash + 1);
    if (s.size() > user_preset_name_most) { // cut where a character starts, never inside a UTF-8 one ("Café")
        size_t cut = user_preset_name_most;
        while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
        s.resize(cut);
    }
    return s;
}

} // namespace melodee
