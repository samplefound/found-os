// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
// Found OS: the headphone correction (Worn PK, 2026-12-01 and 2026-12-05). A pair's AutoEQ profile, its parametric
// text ("Preamp: -6.1 dB", then lines like "Filter 1: ON LSC Fc 105 Hz Gain 6.4 dB Q 0.70"), loaded through the web
// page into FoundOS/Headphones on the card and picked in Settings > AUDIO > Headphones, for every project alike.
//
// It plays only on what the jacks play, and only while headphones are in and line out is empty: the AK4558 has one
// stereo output, so line out plays the same signal (base/docs/HARDWARE.md). Never on the speaker, never over USB-C
// (MelodeeApp::render() hands USB-C its copy of the block first), and never in an export, a resample or the Looper,
// which the engine makes before the block gets here.
//
// The reader takes AutoEQ's parametric text and nothing else, and refuses a profile that would make anything louder
// than it was (its preamp too small for its boosts): with tinnitus in mind, a correction only ever takes away.
// Plain C++, no JUCE: tests/found_headphones.cpp builds it on the Mac.
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <sstream>
#include <string>

namespace melodee {

constexpr unsigned headphone_filters_most = 20;     // AutoEQ writes 10
constexpr std::size_t headphone_file_most = 16 * 1024; // its file is about 500 bytes
constexpr std::size_t headphone_name_most = 40;
constexpr float headphone_boost_most_db = 0.5f;     // the most a profile may add anywhere from 20 Hz to 20 kHz
constexpr double headphone_pi = 3.14159265358979323846;

struct HeadphoneFilter {
    enum Kind : uint8_t { LowShelf, Peak, HighShelf };
    Kind kind = Peak;
    float hz = 1000, db = 0, q = 1;
};

struct HeadphoneProfile {
    float preamp_db = 0;
    uint8_t count = 0;
    std::array<HeadphoneFilter, headphone_filters_most> filters {};
    bool operator==(const HeadphoneProfile& o) const {
        if (preamp_db != o.preamp_db || count != o.count) return false;
        for (unsigned n = 0; n < count; ++n) {
            const auto &a = filters[n], &b = o.filters[n];
            if (a.kind != b.kind || a.hz != b.hz || a.db != b.db || a.q != b.q) return false;
        }
        return true;
    }
};

// One second-order section, from the Audio EQ Cookbook (as Equalizer APO, which AutoEQ's parametric text is written
// for, builds its PK, LSC and HSC filters), normalized so a0 is 1.
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    static Biquad of(const HeadphoneFilter& f, double rate) {
        const double A = std::pow(10.0, f.db / 40.0);
        const double hz = std::min<double>(f.hz, rate * 0.45); // at 44.1 kHz, 19.8 kHz: never at or past Nyquist
        const double w = 2 * headphone_pi * hz / rate, cw = std::cos(w), sw = std::sin(w), alpha = sw / (2 * double(f.q));
        double b0, b1, b2, a0, a1, a2;
        if (f.kind == HeadphoneFilter::Peak) {
            b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
            a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
        } else {
            const double s = 2 * std::sqrt(A) * alpha;
            if (f.kind == HeadphoneFilter::LowShelf) {
                b0 = A * ((A + 1) - (A - 1) * cw + s); b1 = 2 * A * ((A - 1) - (A + 1) * cw); b2 = A * ((A + 1) - (A - 1) * cw - s);
                a0 = (A + 1) + (A - 1) * cw + s;       a1 = -2 * ((A - 1) + (A + 1) * cw);    a2 = (A + 1) + (A - 1) * cw - s;
            } else {
                b0 = A * ((A + 1) + (A - 1) * cw + s); b1 = -2 * A * ((A - 1) + (A + 1) * cw); b2 = A * ((A + 1) + (A - 1) * cw - s);
                a0 = (A + 1) - (A - 1) * cw + s;       a1 = 2 * ((A - 1) - (A + 1) * cw);      a2 = (A + 1) - (A - 1) * cw - s;
            }
        }
        return {b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0};
    }
    // Its gain at `hz`, in dB.
    double db_at(double hz, double rate) const {
        const double w = 2 * headphone_pi * hz / rate, c1 = std::cos(w), s1 = std::sin(w), c2 = std::cos(2 * w), s2 = std::sin(2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2);
        const double dr = 1 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
        return 10 * std::log10((nr * nr + ni * ni) / (dr * dr + di * di));
    }
};

// The whole profile's gain at `hz`, preamp included, in dB.
inline double headphone_db_at(const HeadphoneProfile& p, double hz, double rate = 44100) {
    double total = p.preamp_db;
    for (unsigned n = 0; n < p.count; ++n) total += Biquad::of(p.filters[n], rate).db_at(hz, rate);
    return total;
}
// Its highest gain from 20 Hz to 20 kHz, on a 1/48-octave grid.
inline double headphone_most_db(const HeadphoneProfile& p) {
    double most = -1e9;
    for (double hz = 20; hz <= 20000; hz *= std::pow(2.0, 1.0 / 48)) most = std::max(most, headphone_db_at(p, hz));
    return most;
}

struct HeadphoneRead {
    bool ok = false;
    HeadphoneProfile profile;
    std::string why; // when not: a line for the web page
};

namespace headphone_detail {
inline std::string trim(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}
inline std::string upper(std::string s) {
    for (auto& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
// A number as written ("105", "105.0", "-6.1", "+2"), whole, finite.
inline bool number(const std::string& word, float& out) {
    if (word.empty() || word.size() > 24) return false;
    char* end = nullptr;
    double v = std::strtod(word.c_str(), &end);
    if (end != word.c_str() + word.size() || !std::isfinite(v)) return false;
    out = float(v);
    return true;
}
} // namespace headphone_detail

// AutoEQ's parametric text (autoeq.app's "EqualizerAPO ParametricEq", or the AutoEq project's ParametricEQ.txt files),
// read strictly: a Preamp line, then 1 to 20 filter lines of PK, LSC or HSC; blank lines and lines starting with '#'
// pass. Anything else is refused with what is wrong, so a GraphicEQ file or another app's export never plays.
inline HeadphoneRead read_headphone_profile(const std::string& text) {
    using namespace headphone_detail;
    HeadphoneRead r;
    auto refuse = [&](const std::string& why) { r.ok = false; r.why = why; return r; };
    const std::string wrong = "This isn't AutoEQ's parametric text. On autoeq.app, pick EqualizerAPO ParametricEq.";
    if (text.empty()) return refuse("The file is empty.");
    if (text.size() > headphone_file_most) return refuse(wrong);
    std::istringstream in(text);
    std::string line;
    bool preamp = false;
    unsigned number_of_line = 0;
    while (std::getline(in, line)) {
        ++number_of_line;
        if (number_of_line == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3); // a BOM
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        for (unsigned char c : line) if (c < 0x20 && c != '\t') return refuse(wrong);
        std::istringstream words(line);
        std::string head;
        words >> head;
        if (upper(head) == "PREAMP:") {
            std::string value, unit, more;
            words >> value >> unit;
            float db = 0;
            if (preamp || !number(value, db) || upper(unit) != "DB" || (words >> more)) return refuse(wrong);
            if (db < -40 || db > 10) return refuse("Its Preamp is out of range (-40 to +10 dB).");
            r.profile.preamp_db = db;
            preamp = true;
            continue;
        }
        if (upper(head) != "FILTER") return refuse(wrong);
        // "Filter 1: ON LSC Fc 105 Hz Gain 6.4 dB Q 0.70"
        std::string index, state, type, fc, hz_word, unit_hz, gain, db_word, unit_db, q, q_word, more;
        words >> index >> state >> type >> fc >> hz_word >> unit_hz >> gain >> db_word >> unit_db >> q >> q_word;
        if (index.empty() || index.back() != ':' || upper(fc) != "FC" || upper(unit_hz) != "HZ" || upper(gain) != "GAIN"
            || upper(unit_db) != "DB" || upper(q) != "Q" || (words >> more))
            return refuse(wrong);
        const std::string label = "Filter " + index.substr(0, index.size() - 1);
        if (upper(state) == "OFF") continue;
        if (upper(state) != "ON") return refuse(wrong);
        HeadphoneFilter f;
        const std::string t = upper(type);
        if (t == "PK") f.kind = HeadphoneFilter::Peak;
        else if (t == "LSC") f.kind = HeadphoneFilter::LowShelf;
        else if (t == "HSC") f.kind = HeadphoneFilter::HighShelf;
        else return refuse(label + " is " + type + ": only PK, LSC and HSC filters play here.");
        if (!number(hz_word, f.hz) || !number(db_word, f.db) || !number(q_word, f.q)) return refuse(wrong);
        if (f.hz < 10 || f.hz > 22000) return refuse(label + "'s frequency is out of range (10 Hz to 22 kHz).");
        if (f.db < -30 || f.db > 30) return refuse(label + "'s gain is out of range (-30 to +30 dB).");
        if (f.q < 0.1f || f.q > 20) return refuse(label + "'s Q is out of range (0.1 to 20).");
        if (r.profile.count == headphone_filters_most) return refuse("More than 20 filters: AutoEQ writes 10.");
        r.profile.filters[r.profile.count++] = f;
    }
    if (!preamp) return refuse("It has no Preamp line. " + wrong);
    if (!r.profile.count) return refuse("It has no filters that are on.");
    if (headphone_most_db(r.profile) > headphone_boost_most_db)
        return refuse("It would make some sounds louder: its Preamp is too small for its boosts.");
    r.ok = true;
    return r;
}

// What the page and Settings call a profile: its file's name without ".txt" and AutoEQ's " ParametricEq" (any case),
// letters, digits, spaces and - _ ( ) . + & ' only, at most 40 characters. Empty: "Headphones".
inline std::string headphone_name(const std::string& file) {
    std::string n = file;
    auto slash = n.find_last_of("/\\");
    if (slash != std::string::npos) n.erase(0, slash + 1);
    auto ends = [&](const std::string& tail) {
        return n.size() >= tail.size() && headphone_detail::upper(n.substr(n.size() - tail.size())) == headphone_detail::upper(tail);
    };
    if (ends(".txt")) n.erase(n.size() - 4);
    n = headphone_detail::trim(n);
    for (const char* tail : {" ParametricEq", "_ParametricEq", "-ParametricEq"})
        if (ends(tail)) { n.erase(n.size() - std::string(tail).size()); break; }
    std::string out;
    for (char c : n) {
        bool keep = std::isalnum(static_cast<unsigned char>(c)) || std::string(" -_().+&'").find(c) != std::string::npos;
        if (!keep) continue;
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += c;
    }
    out = headphone_detail::trim(out.substr(0, headphone_name_most));
    while (!out.empty() && out.back() == '.') out.pop_back(); // "x." would hide its own ".txt"
    return out.empty() ? std::string("Headphones") : out;
}

// The profile running on the jacks' block, from the audio thread. The service thread hands it a profile (or none)
// with publish(); the audio thread takes it at the start of a block when the hand-off is free (try_lock, never a
// wait). Switching on, off or to another pair fades over 20 ms so it never clicks; off and faded, the block passes
// untouched, bit for bit.
class HeadphoneOut {
public:
    // Service thread: the pair to play, or none (Off, or the file gone).
    void publish(const HeadphoneProfile* profile) {
        std::lock_guard<std::mutex> held(lock);
        offered_on = profile != nullptr;
        if (profile) offered = *profile;
        ++offered_serial;
    }
    // Audio thread: whether the next process() with `heard` can change the block, so the caller gives USB-C its copy
    // first. True while it plays or fades.
    bool changes(bool heard) {
        take();
        return mix > 0 || (heard && has);
    }
    // Audio thread: the jacks' block, interleaved stereo, full scale at 2^31. `heard`: headphones in, line out empty.
    void process(int32_t* frames, unsigned count, unsigned rate, bool heard) {
        take();
        if (has && rate != coefficients_rate) build(rate);
        const bool want = heard && has && !swapping;
        if (!want && mix <= 0) {
            if (swapping) { swapping = false; install(); }
            return;
        }
        const double step = 1.0 / (0.020 * double(rate ? rate : 44100)); // 20 ms
        for (unsigned i = 0; i < count; ++i) {
            mix = want ? std::min(1.0, mix + step) : std::max(0.0, mix - step);
            for (unsigned c = 0; c < 2; ++c) {
                const double dry = double(frames[2 * i + c]) / 2147483648.0;
                double wet = dry * preamp;
                for (unsigned n = 0; n < active.count; ++n) {
                    auto& s = state[c][n];
                    const auto& k = coef[n];
                    const double y = k.b0 * wet + s[0];
                    s[0] = k.b1 * wet - k.a1 * y + s[1];
                    s[1] = k.b2 * wet - k.a2 * y;
                    wet = y;
                }
                if (!std::isfinite(wet)) { // the guard: never reached by a profile the reader takes (tests/found_headphones.cpp)
                    for (auto& ch : state) for (auto& s : ch) s = {0, 0};
                    wet = 0;
                    ++guards;
                }
                const double out = dry + mix * (wet - dry);
                frames[2 * i + c] = int32_t(std::clamp(out * 2147483648.0, -2147483648.0, 2147483647.0));
            }
        }
        for (auto& ch : state) for (auto& s : ch) for (auto& v : s) if (std::fabs(v) < 1e-30) v = 0; // no denormals in silence
        if (mix <= 0) { // faded out: start clean next time, on the pair offered meanwhile
            for (auto& ch : state) for (auto& s : ch) s = {0, 0};
            if (swapping) { swapping = false; install(); }
        }
    }
    bool playing() const { return mix > 0; } // audio thread
    uint32_t guard_trips() const { return guards; } // audio thread: blocks a filter went non-finite in (tests)

private:
    void take() {
        if (!lock.try_lock()) return;
        if (offered_serial != taken_serial) {
            taken_serial = offered_serial;
            pending_on = offered_on;
            if (offered_on) pending = offered;
            // A new pair, or none, while one plays: fade out first, then install (process()).
            if (mix > 0 && (!pending_on || !(pending == active) || !has)) swapping = true;
            else if (!(pending_on && has && pending == active)) install_now();
        }
        lock.unlock();
    }
    void install_now() { swapping = false; install(); }
    void install() {
        has = pending_on;
        if (has) active = pending;
        coefficients_rate = 0;
        for (auto& ch : state) for (auto& s : ch) s = {0, 0};
    }
    void build(unsigned rate) {
        for (unsigned n = 0; n < active.count; ++n) coef[n] = Biquad::of(active.filters[n], double(rate));
        preamp = std::pow(10.0, active.preamp_db / 20.0);
        coefficients_rate = rate;
    }
    std::mutex lock;
    HeadphoneProfile offered;   // under lock
    bool offered_on = false;    // under lock
    uint32_t offered_serial = 0; // under lock
    // Audio thread only.
    uint32_t taken_serial = 0;
    HeadphoneProfile pending, active;
    bool pending_on = false, has = false, swapping = false;
    unsigned coefficients_rate = 0;
    double preamp = 1, mix = 0;
    uint32_t guards = 0;
    std::array<Biquad, headphone_filters_most> coef {};
    std::array<std::array<std::array<double, 2>, headphone_filters_most>, 2> state {};
};

} // namespace melodee
