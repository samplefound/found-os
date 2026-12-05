// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS: the headphone correction (src/melodee/shell/headphone_eq.h), built for the host by tests/test_found.py.
// The reader on Worn PK's two HD 6XX files and on what it must refuse; the names it gives; the sound it makes,
// measured against the profile's own sums; untouched while not heard; the fades; and every filter the reader can take
// pushed to its limits at 44.1, 48 and 96 kHz; and FoundOS/Headphones as the page and Settings list it (headphone_files.h), as core/tests/runaway_tests.cpp does for the effects (CLAUDE.md: no
// effect may run away or sound on its own forever).
#include "melodee/shell/headphone_eq.h"
#include "melodee/shell/headphone_files.h"
#include <filesystem>
#include <fstream>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace melodee;

namespace {
int failed = 0, checks = 0;
void check(bool ok, const std::string& what) {
    ++checks;
    if (!ok) { ++failed; std::printf("FAILED: %s\n", what.c_str()); }
}

// STUDIO.md's ten filters, as the Live 3 and Logic run them (AutoEq's GitHub file for the HD 650 / HD 6XX).
const char* studio =
    "Preamp: -6.1 dB\n"
    "Filter 1: ON LSC Fc 105 Hz Gain 6.4 dB Q 0.70\n"
    "Filter 2: ON PK Fc 118 Hz Gain -3.1 dB Q 0.50\n"
    "Filter 3: ON PK Fc 8800 Hz Gain 5.1 dB Q 1.42\n"
    "Filter 4: ON HSC Fc 10000 Hz Gain -2.1 dB Q 0.70\n"
    "Filter 5: ON PK Fc 3169 Hz Gain -1.7 dB Q 3.89\n"
    "Filter 6: ON PK Fc 1227 Hz Gain -1.2 dB Q 2.53\n"
    "Filter 7: ON PK Fc 2055 Hz Gain 1.2 dB Q 3.23\n"
    "Filter 8: ON PK Fc 5332 Hz Gain -1.1 dB Q 5.75\n"
    "Filter 9: ON PK Fc 37 Hz Gain 0.7 dB Q 3.96\n"
    "Filter 10: ON PK Fc 587 Hz Gain 0.4 dB Q 1.19\n";
// autoeq.app's download, 2026-12-05, byte for byte (~/_MPCdev/downloads/autoeq-2026-12-05).
const char* site =
    "Preamp: -8.66 dB\n"
    "Filter 1: ON LSC Fc 105.0 Hz Gain 9.5 dB Q 0.70\n"
    "Filter 2: ON PK Fc 71.0 Hz Gain -4.8 dB Q 0.66\n"
    "Filter 3: ON PK Fc 169.6 Hz Gain -1.4 dB Q 1.40\n"
    "Filter 4: ON PK Fc 297.7 Hz Gain -0.1 dB Q 1.31\n"
    "Filter 5: ON PK Fc 1292.5 Hz Gain -0.7 dB Q 2.53\n"
    "Filter 6: ON PK Fc 1845.5 Hz Gain 1.3 dB Q 3.08\n"
    "Filter 7: ON PK Fc 3249.0 Hz Gain -1.6 dB Q 3.44\n"
    "Filter 8: ON PK Fc 7205.7 Hz Gain 1.7 dB Q 4.99\n"
    "Filter 9: ON PK Fc 8797.3 Hz Gain 5.5 dB Q 1.70\n"
    "Filter 10: ON HSC Fc 10000.0 Hz Gain -1.7 dB Q 0.70\n";

void refused(const std::string& text, const std::string& says, const std::string& what) {
    auto r = read_headphone_profile(text);
    check(!r.ok, what + ": refused");
    check(r.why.find(says) != std::string::npos, what + ": says \"" + says + "\" (said \"" + r.why + "\")");
}

// A sine through `out` for `seconds`, `heard` throughout; the gain of the last half second against the input, dB.
double sine_gain(HeadphoneOut& out, double hz, unsigned rate, bool heard, double seconds = 1.0) {
    const double amp = 0.1; // -20 dBFS
    double in_sq = 0, out_sq = 0;
    const unsigned total = unsigned(seconds * rate), from = total / 2;
    std::vector<int32_t> block(256);
    unsigned n = 0;
    while (n < total) {
        for (unsigned i = 0; i < 128; ++i) {
            double v = amp * std::sin(2 * headphone_pi * hz * double(n + i) / rate);
            block[2 * i] = block[2 * i + 1] = int32_t(v * 2147483648.0);
        }
        std::vector<int32_t> dry = block;
        out.process(block.data(), 128, rate, heard);
        for (unsigned i = 0; i < 128; ++i, ++n)
            if (n >= from) { in_sq += double(dry[2 * i]) * dry[2 * i]; out_sq += double(block[2 * i]) * block[2 * i]; }
    }
    return 10 * std::log10(out_sq / in_sq);
}

void reader() {
    auto a = read_headphone_profile(studio);
    check(a.ok && a.profile.count == 10 && a.profile.preamp_db == -6.1f, "STUDIO.md's ten filters read");
    check(std::fabs(headphone_db_at(a.profile, 1000) - -6.64) < 0.01, "STUDIO.md's profile is -6.64 dB at 1 kHz (computed 2026-12-05)");
    check(headphone_most_db(a.profile) <= 0.0, "STUDIO.md's profile never adds level");
    auto b = read_headphone_profile(site);
    check(b.ok && b.profile.count == 10 && b.profile.preamp_db == -8.66f, "autoeq.app's file read");
    check(std::fabs(headphone_db_at(b.profile, 1000) - -8.92) < 0.01, "autoeq.app's file is -8.92 dB at 1 kHz");
    check(b.profile.filters[0].kind == HeadphoneFilter::LowShelf && b.profile.filters[9].kind == HeadphoneFilter::HighShelf
          && b.profile.filters[1].kind == HeadphoneFilter::Peak && b.profile.filters[2].hz == 169.6f, "its kinds and decimals");

    std::string crlf = std::string("\xEF\xBB\xBF") + studio;
    for (std::size_t at = 0; (at = crlf.find('\n', at)) != std::string::npos; at += 2) crlf.insert(at, "\r");
    check(read_headphone_profile(crlf).ok, "a BOM and CRLF lines read");
    check(read_headphone_profile(std::string("# Sennheiser HD 6XX\n\n") + studio).ok, "comments and blank lines pass");
    auto off = read_headphone_profile(std::string(studio) + "Filter 11: OFF PK Fc 50 Hz Gain 20 dB Q 1\n");
    check(off.ok && off.profile.count == 10, "a filter that is OFF is left out");

    refused("", "empty", "an empty file");
    refused("GraphicEQ: 20 -3.2; 21 -3.1; 22 -3.0\n", "EqualizerAPO ParametricEq", "a GraphicEQ file");
    refused("Filter 1: ON PK Fc 100 Hz Gain -3 dB Q 1\n", "no Preamp", "no Preamp line");
    refused("Preamp: -6 dB\nPreamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q 1\n", "EqualizerAPO", "two Preamp lines");
    refused("Preamp: -6 dB\nFilter 1: ON LS Fc 105 Hz Gain 6.4 dB Q 0.70\n", "only PK, LSC and HSC", "an LS filter");
    refused("Preamp: -6 dB\nFilter 1: ON LPQ Fc 100 Hz Gain 0 dB Q 0.7\n", "only PK, LSC and HSC", "a low-pass filter");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 5 Hz Gain -3 dB Q 1\n", "frequency is out of range", "5 Hz");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 30000 Hz Gain -3 dB Q 1\n", "frequency is out of range", "30 kHz");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -40 dB Q 1\n", "gain is out of range", "-40 dB");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q 0\n", "Q is out of range", "Q 0");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q nan\n", "EqualizerAPO", "Q nan");
    refused("Preamp: -60 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q 1\n", "Preamp is out of range", "-60 dB preamp");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q 1 extra\n", "EqualizerAPO", "a word too many");
    refused("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3dB Q 1\n", "EqualizerAPO", "a unit run on");
    refused("Preamp: -6 dB\n", "no filters", "no filters");
    refused("Preamp: 0 dB\nFilter 1: ON LSC Fc 105 Hz Gain 6.4 dB Q 0.70\n", "louder", "a shelf with no preamp");
    refused(std::string(studio).replace(0, 15, "Preamp: -5.5 dB"), "louder", "STUDIO.md's filters with 0.6 dB too little preamp");
    std::string many = "Preamp: -1 dB\n";
    for (int n = 1; n <= 21; ++n) many += "Filter " + std::to_string(n) + ": ON PK Fc 1000 Hz Gain -0.1 dB Q 1\n";
    refused(many, "More than 20", "21 filters");
    std::string big(headphone_file_most + 1, '#');
    refused(big, "EqualizerAPO", "a file over 16 KB");
    refused(std::string("Preamp: -6 dB\nFilter 1: ON PK Fc 100 Hz Gain -3 dB Q 1\n\x01\n"), "EqualizerAPO", "a control character");
}

void names() {
    check(headphone_name("Sennheiser HD 6XX ParametricEq.txt") == "Sennheiser HD 6XX", "autoeq.app's file name");
    check(headphone_name("Sennheiser HD 650 ParametricEQ.txt") == "Sennheiser HD 650", "AutoEq's GitHub file name");
    check(headphone_name("../../etc/passwd") == "passwd", "a path keeps its last name only");
    check(headphone_name("  .txt") == "Headphones", "nothing left: Headphones");
    check(headphone_name("Sony  WH-1000XM5 (ANC).txt") == "Sony WH-1000XM5 (ANC)", "spaces closed up, brackets kept");
    check(headphone_name("Caf\xC3\xA9 \"Pair\"/x?.txt") == "x", "slashes cut, the rest kept to its last part");
    check(headphone_name("Caf\xC3\xA9 \"Pair\".txt") == "Caf Pair", "quotes and non-ASCII letters dropped");
    check(headphone_name(std::string(60, 'A') + ".txt").size() == headphone_name_most, "at most 40 characters");
    check(headphone_name("Pair.....txt") == "Pair", "no dots left at the end");
}

void sound() {
    auto p = read_headphone_profile(studio).profile;
    for (unsigned rate : {44100u, 48000u, 96000u}) {
        HeadphoneOut out;
        out.publish(&p);
        for (double hz : {40.0, 100.0, 1000.0, 3169.0, 8800.0, 15000.0}) {
            double got = sine_gain(out, hz, rate, true), want = headphone_db_at(p, hz, rate);
            check(std::fabs(got - want) < 0.05, "STUDIO.md's profile at " + std::to_string(int(hz)) + " Hz, " + std::to_string(rate)
                  + " Hz: " + std::to_string(got) + " dB played, " + std::to_string(want) + " dB summed");
        }
    }
    // Not heard (no headphones, or line out in): the block passes bit for bit, from the start and after a fade out.
    HeadphoneOut out;
    out.publish(&p);
    check(!out.changes(false), "not heard and silent: changes nothing");
    check(std::fabs(sine_gain(out, 1000, 44100, false)) < 1e-9, "not heard: the sine passes untouched");
    sine_gain(out, 1000, 44100, true, 0.5);
    check(out.playing(), "heard: it plays");
    std::vector<int32_t> block(256), dry;
    std::mt19937 noise(7);
    std::uniform_int_distribution<int32_t> any(-(1 << 30), 1 << 30);
    for (int k = 0; k < 8; ++k) { for (auto& v : block) v = any(noise); out.process(block.data(), 128, 44100, false); } // 23 ms: faded
    check(!out.playing() && !out.changes(false), "line out plugged in: faded out within 23 ms");
    for (auto& v : block) v = any(noise);
    dry = block;
    out.process(block.data(), 128, 44100, false);
    check(block == dry, "then bit for bit");
    out.publish(nullptr);
    check(!out.changes(true), "Off: changes nothing even with headphones in");
    for (auto& v : block) v = any(noise);
    dry = block;
    out.process(block.data(), 128, 44100, true);
    check(block == dry, "Off: bit for bit");

    // Switching on with a full-scale sine playing: no step bigger than the sine's own (no click).
    HeadphoneOut fade;
    fade.publish(&p);
    double biggest_step = 0, last = 0, sine_step = 2 * headphone_pi * 1000 / 44100;
    for (unsigned n = 0; n < 44100; n += 128) {
        for (unsigned i = 0; i < 128; ++i) block[2 * i] = block[2 * i + 1] = int32_t(0.9 * std::sin(2 * headphone_pi * 1000 * double(n + i) / 44100) * 2147483647.0);
        fade.process(block.data(), 128, 44100, n >= 4410 && n < 22050); // on at 0.1 s, off at 0.5 s
        for (unsigned i = 0; i < 128; ++i) {
            double v = block[2 * i] / 2147483648.0;
            if (n + i) biggest_step = std::max(biggest_step, std::fabs(v - last));
            last = v;
        }
    }
    check(biggest_step <= 0.9 * sine_step * 1.02, "switching on and off with a sine playing: no click (largest step "
          + std::to_string(biggest_step) + ", the sine's " + std::to_string(0.9 * sine_step) + ")");

    // Another pair while one plays: it fades out, then the new one fades in and plays as summed.
    auto q = read_headphone_profile(site).profile;
    HeadphoneOut swap;
    swap.publish(&p);
    sine_gain(swap, 1000, 44100, true, 0.3);
    swap.publish(&q);
    double got = sine_gain(swap, 1000, 44100, true, 0.6);
    check(std::fabs(got - headphone_db_at(q, 1000)) < 0.05, "another pair while playing: the new one plays (" + std::to_string(got) + " dB)");
}

// FoundOS/Headphones as the web page and Settings read it (shell/headphone_files.h).
void folder() {
    namespace fs = std::filesystem;
    fs::path top = fs::temp_directory_path() / ("found-headphones-" + std::to_string(std::random_device {}()));
    fs::path dir = headphone_folder(top.string());
    fs::create_directories(dir);
    auto put = [&](const std::string& name, const std::string& text) { std::ofstream(dir / name, std::ios::binary) << text; };
    put("Sennheiser HD 6XX ParametricEq.txt", site);
    put("akg k371.txt", studio);
    put("Broken.txt", "GraphicEQ: 20 -3\n");
    put("._Sennheiser HD 6XX ParametricEq.txt", "Mac sidecar");
    put(".hidden.txt", studio);
    put("notes.md", studio);
    put("Sennheiser HD 6XX.txt", studio); // the same name as the first, by hand
    fs::create_directories(dir / "Folder.txt");
    auto list = list_headphones(dir.string());
    check(list.size() == 4, "four .txt files listed, the hidden, the sidecar, the folder and the .md left out (" + std::to_string(list.size()) + ")");
    if (list.size() == 4) {
        check(list[0].name == "akg k371" && list[0].ok(), "sorted with case ignored: akg k371 first");
        check(list[1].name == "Broken" && !list[1].ok() && list[1].why.find("EqualizerAPO") != std::string::npos, "a file it refuses: listed with why");
        check(list[2].name == "Sennheiser HD 6XX" && list[2].ok() && list[2].profile.preamp_db == -8.66f, "autoeq.app's file under its name");
        check(list[3].name == "Sennheiser HD 6XX" && !list[3].ok(), "a second file of that name: listed with why, not offered");
    }
    auto names = headphone_names(list);
    check(names == std::vector<std::string> {"akg k371", "Sennheiser HD 6XX"}, "Settings offers the two that play, once each");
    check(list_headphones(headphone_folder("")).empty() && list_headphones((top / "none").string()).empty(), "no card, no folder: none");
    check(headphone_db_text(-6.1f) == "-6.1" && headphone_db_text(-8.66f) == "-8.66" && headphone_db_text(0) == "0", "preamps as the page shows them");
    fs::remove_all(top);
}

// Every filter the reader can take, at its limits, at each rate the device runs: a 1e-4 offset, an impulse, 2 s of
// -12 dBFS noise, 5 s of full-scale 40 Hz and of 10 kHz, then 60 s of silence. Its output must stay finite (the guard
// never trips) and must die away in the silence as the effects' rule has it: at least 1 dB lower every 10 s (a 10 Hz
// boost at Q 20 rings for seconds), and under -120 dBFS by the end.
void stress() {
    std::vector<HeadphoneProfile> cases;
    for (auto kind : {HeadphoneFilter::LowShelf, HeadphoneFilter::Peak, HeadphoneFilter::HighShelf})
        for (float hz : {10.0f, 1000.0f, 22000.0f})
            for (float db : {-30.0f, 30.0f})
                for (float q : {0.1f, 20.0f}) {
                    HeadphoneProfile p;
                    p.preamp_db = 0;
                    p.count = 1;
                    p.filters[0] = {kind, hz, db, q};
                    cases.push_back(p);
                }
    HeadphoneProfile all; // twenty at once, all at their limits
    all.preamp_db = 10;
    all.count = headphone_filters_most;
    for (unsigned n = 0; n < all.count; ++n)
        all.filters[n] = {HeadphoneFilter::Kind(n % 3), n % 2 ? 10.0f : 22000.0f, n % 4 < 2 ? 30.0f : -30.0f, n % 5 ? 20.0f : 0.1f};
    cases.push_back(all);
    unsigned ran = 0;
    for (const auto& p : cases)
        for (unsigned rate : {44100u, 48000u, 96000u}) {
            HeadphoneOut out;
            out.publish(&p);
            std::mt19937 noise(11);
            std::normal_distribution<double> white(0, 0.25); // -12 dBFS RMS
            const unsigned loud = rate * 12, quiet = rate * 60;
            std::vector<double> window_peak(6, 0);
            std::vector<int32_t> block(256);
            for (unsigned n = 0; n < loud + quiet; n += 128) {
                for (unsigned i = 0; i < 128; ++i) {
                    unsigned at = n + i;
                    double v = 0, t = double(at) / rate;
                    if (at < loud) {
                        v = 1e-4;
                        if (at == rate / 2) v = 1;
                        else if (t >= 1 && t < 3) v += white(noise);
                        else if (t >= 3 && t < 8) v = std::sin(2 * headphone_pi * 40 * t);
                        else if (t >= 8 && t < 12) v = std::sin(2 * headphone_pi * 10000 * t);
                    }
                    block[2 * i] = block[2 * i + 1] = int32_t(std::clamp(v, -1.0, 1.0) * 2147483647.0);
                }
                out.process(block.data(), 128, rate, true);
                if (n >= loud) {
                    unsigned w = std::min(5u, (n - loud) / (rate * 10));
                    for (unsigned i = 0; i < 256; ++i) window_peak[w] = std::max(window_peak[w], std::fabs(block[i] / 2147483648.0));
                }
            }
            std::string what = "filter " + std::to_string(int(p.filters[0].kind)) + " " + std::to_string(int(p.filters[0].hz)) + " Hz "
                + std::to_string(int(p.filters[0].db)) + " dB Q " + std::to_string(p.filters[0].q) + (p.count > 1 ? " (all twenty)" : "")
                + " at " + std::to_string(rate);
            check(out.guard_trips() == 0, what + ": stays finite");
            bool falling = true;
            for (unsigned w = 1; w < 6; ++w) falling = falling && (window_peak[w] <= window_peak[w - 1] * 0.891 || window_peak[w] == 0); // 1 dB
            check(falling, what + ": at least 1 dB lower every 10 s of silence");
            check(window_peak[5] < 1e-6, what + ": under -120 dBFS by the end (" + std::to_string(window_peak[5]) + ")");
            ++ran;
        }
    std::printf("stress cases %u\n", ran);
}
} // namespace

int main() {
    reader();
    names();
    folder();
    sound();
    stress();
    std::printf("FOUND_HEADPHONES checks=%d failed=%d\n", checks, failed);
    if (!failed) std::printf("headphones ok\n");
    return failed ? 1 : 0;
}
