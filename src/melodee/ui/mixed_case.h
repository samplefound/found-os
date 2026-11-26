// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include <array>
#include <cctype>
#include <string>
#include <string_view>

// Labels are written in capitals in the code. A face with Face::mixed (ui/faces.h) sets them in mixed case instead:
// "REDO BAR" as "Redo Bar". Only words wholly in capitals change, so "Am7" and "C#m" stay, and a word with a digit in
// it ("LPF2", "A01") stays. Words that are read as capitals stay (FX, MIDI), units take their own spelling (dB, ms),
// SHIFT stays as the panel prints it. Labels are written in US spelling where they are made, whatever the face
// (Worn PK, 2026-11-25: "British spelling has slipped in again"), so nothing here respells them. No JUCE, so host tests
// can read it. Worn PK's choice, 2026-11-25.
namespace melodee::ui {

inline std::string_view kept_word(std::string_view w) {
    struct Row { std::string_view from, to; };
    static constexpr std::array<Row, 7> other {{
        {"DB", "dB"}, {"MS", "ms"}, {"HZ", "Hz"}, {"KHZ", "kHz"}, {"ST", "st"}, {"SYSEX", "SysEx"}, {"EXFAT", "exFAT"},
    }};
    for (const auto& r : other) if (r.from == w) return r.to;
    static constexpr std::array<std::string_view, 72> same {{
        "FX", "MIDI", "USB", "MPC", "SHIFT", "BPM", "CC", "OS", "SD", "EQ", "VST", "LP", "HP", "BP", "LFO", "WAV", "CV", "NRPN",
        "XTY", "XPM", "SFZ", "EXS", "MTC", "SMF", "OGG", "FLAC", "AIFF", "AIF", "CPU", "MB", "GB", "KB", "XPN", "XPJ", "PPQ", "PPQN",
        "PDC", "PWM", "VCO", "VCF", "MSB", "LSB", "LPF", "HPF", "BPF", "DSP", "SMPTE", "FM", "AM", "DX", "CZ", "SID", "SP", "TB", "JX",
        "SH", "OB", "EP", "LCD", "II", "III", "IV", "VI", "VII", "VIII", "IX", "AGPL", "JUCE", "SIL", "DJ", "HQ", "PD",
    }};
    for (auto s : same) if (s == w) return s;
    return {};
}

// Most labels are drawn in a capitals style. A few are drawn plain, where the names people give things are drawn too,
// and a name is never changed: these are those labels' words, and a plain string is set in mixed case only when every
// word it has in capitals is one of them or a kept word ("NEXT 75%", never "SEQ 2 VERSE").
inline bool label_word(std::string_view w) {
    static constexpr std::array<std::string_view, 56> words {{
        "TRACKS", "TRACK", "SUBMIXES", "BUSES", "NEXT", "MASTER", "MUTE", "LEVEL", "FOLLOW", "ALWAYS", "WET", "SEQUENCES", "RATE",
        "PAN", "MONO", "MIXER", "AUTO", "OFF", "MED", "IN", "USE", "SEND", "RETURN", "BUS", "PUSH", "LAYERS", "LAYER", "ANY", "PLAYS",
        "BAR", "BARS", "OF", "TAKE", "INTO", "THE", "EMPTY", "PATTERN", "FITS", "TEMPO", "ON", "AGAIN", "STOP", "PREVIOUS", "PLAY",
        "STEP", "STEPS", "BEAT", "BEATS", "OUT", "INPUT", "TYPE", "VALUE", "DELAY", "FAST", "SLOW", "NEVER",
    }};
    for (auto s : words) if (s == w) return true;
    return false;
}

inline bool only_label_words(std::string_view text) {
    bool any = false;
    for (size_t at = 0; at < text.size();) {
        if (!(text[at] >= 'A' && text[at] <= 'Z')) {
            // A word with a small letter or a digit in it is left out of the count, whole.
            if ((text[at] >= 'a' && text[at] <= 'z')) return false;
            ++at;
            continue;
        }
        size_t end = at;
        while (end < text.size() && ((text[end] >= 'A' && text[end] <= 'Z') || (text[end] >= 'a' && text[end] <= 'z') || (text[end] >= '0' && text[end] <= '9'))) ++end;
        std::string_view word = text.substr(at, end - at);
        if (word.size() > 1) {
            if (label_word(word)) any = true;
            else if (kept_word(word).empty()) return false;
        } else return false; // one capital: a note, a bank, a name
        at = end;
    }
    return any;
}

inline std::string mixed_case(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    auto in_word = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '\''; };
    bool first = true; // the first word of the label
    for (size_t at = 0; at < text.size();) {
        if (!in_word(text[at])) { out += text[at++]; continue; }
        size_t end = at;
        while (end < text.size() && in_word(text[end])) ++end;
        std::string_view word = text.substr(at, end - at);
        bool capitals = word.size() > 1;
        for (char c : word) if (!((c >= 'A' && c <= 'Z') || c == '\'')) capitals = false;
        if (!capitals) out += word;
        else if (auto kept = kept_word(word); !kept.empty()) out += kept;
        else {
            bool small = !first && (word == "OF" || word == "TO" || word == "THE" || word == "AND" || word == "OR" || word == "PER" || word == "BY" || word == "AS");
            for (size_t n = 0; n < word.size(); ++n) out += (n == 0 && !small) ? word[n] : char(std::tolower(static_cast<unsigned char>(word[n])));
        }
        first = false;
        at = end;
    }
    return out;
}

} // namespace melodee::ui
