// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-preset-check CARD PLUGIN... (Found OS 0.10.43): a plug-in track's sound saved as a U- preset
// (plugin/user_presets.h) and loaded back, on each plug-in given, through the rack and the engine host the app runs
// (as --melodee-print-spike opens them): CARD is a folder standing in for the card's top, where FoundOS/Presets is
// written. For each plug-in:
//   1. a sound edited by hand, heard, saved as "Check A": the file in FoundOS/Presets/<plug-in> <FORMAT>, its state the
//      plug-in's byte for byte, listed first on PRESETS as U-Check A, the row playing;
//   2. a save over a name in use without the shell's question refused, the file unchanged; with it, replaced in place;
//   3. U-Check A in another project, after another preset: listed first, its state as saved, and its sound as heard when
//      saved (octave bands within 2 dB, beside the same state opened as a project);
//   4. sample for sample where the plug-in's own preset pick repeats: factory program 2 against the same program saved
//      as U-Check Y, loaded the same way;
//   5. the hearing rule: under a held chord, factory program 2 loaded, then U-Check Y, five runs each: the U- load no
//      louder than the factory one (peak, and the largest step, in the 0.6 s after); with no program of its own, no
//      louder than the chord before.
// Then, on the last plug-in given, through the shell as a hand presses it: SHIFT + SAMPLE SELECT opens SAVE PRESET,
// SAVE writes it, a name in use asks first (CANCEL, the wheel's push and the Name sheet's CANCEL leave the file as it
// was; REPLACE writes over it), and the track keeps its name.
// Prints a line a check, "ok" or "FAIL", and one MELODEE_PRESET_CHECK line a plug-in with the numbers.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/model/project_file.h"
#include "melodee/plugin/plugin_rack.h"
#include "melodee/plugin/preset_rows.h"
#include "melodee/plugin/user_presets.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

int failures = 0;
void check(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    std::fflush(stdout);
    if (!ok) ++failures;
}

std::string file_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

constexpr unsigned rate = 44100;

// One project with the plug-in on track 1 (entry 0), its own host and rack, as the app has them.
struct Rig {
    std::unique_ptr<Project> project = std::make_unique<Project>();
    std::unique_ptr<PatternBank> patterns = std::make_unique<PatternBank>();
    std::unique_ptr<EngineHost> host;
    std::unique_ptr<PluginRack> rack;
    std::vector<int32_t> out = std::vector<int32_t>(EngineHost::block * 2);
    std::vector<float> heard;  // what played while `listening`, left and right in turn
    bool listening = false;

    Rig(const std::string& card, const std::string& plugin, const std::string& tag, const std::vector<uint8_t>* state = nullptr, uint8_t level = 40) {
        std::snprintf(project->plugins[0].path, sizeof(project->plugins[0].path), "%s", plugin.c_str());
        auto& t = project->tracks[0];
        load_sound(t, EngineKind::Plugin, 0);
        t.plugin = 0;
        t.mix.level = level; // well under unity (40): KR-106's chords reach full scale, where peaks could no longer be told apart
        host = std::make_unique<EngineHost>();
        host->set_render_threads(0);
        host->set_overload_guard(false);
        host->load(*project, *patterns);
        host->set_audio_format(rate, 384);
        Command c {Command::Type::Reload};
        c.pack = new ProjectPack(*project, *patterns);
        host->send(c);
        rack = std::make_unique<PluginRack>(*host, tag);
        rack->set_card(card);
        if (state) { PluginStates states; states[0] = *state; rack->set_states(std::move(states)); } // a project reopened
        rack->sync(*project);
    }
    ~Rig() { rack.reset(); } // before the host, as the app lets them go
    void block() {
        host->render(out.data(), EngineHost::block, 0.7f);
        const ProjectPack* pack = nullptr;
        while (host->take_done_pack(pack)) delete pack;
        if (listening) for (auto v : out) heard.push_back(float(v) / 2147483648.0f);
    }
    // Blocks at about real time for `seconds`, so the rack's thread does its work beside the audio as on the MPC.
    void play(double seconds, bool paced = true) {
        const unsigned blocks = unsigned(std::ceil(seconds * rate / EngineHost::block));
        const auto each = std::chrono::microseconds(EngineHost::block * 1000000 / rate);
        auto next = Clock::now();
        for (unsigned n = 0; n < blocks; ++n) {
            block();
            if (paced) { next += each; std::this_thread::sleep_until(next); }
        }
    }
    bool wait(const char* what, const std::function<bool()>& done, double most = 60) {
        auto t0 = Clock::now();
        while (std::chrono::duration<double>(Clock::now() - t0).count() < most) {
            if (done()) return true;
            block();
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
        std::printf("     timed out: %s (%s)\n", what, rack->summary().c_str());
        return false;
    }
    bool open() {
        return wait("open", [&] { auto s = rack->status(0); return s == PluginStatus::Ready || s == PluginStatus::Failed || s == PluginStatus::Crashed; })
               && rack->status(0) == PluginStatus::Ready && wait("presets", [&] { return !rack->programs(0).finding; });
    }
    // A pick waited for with no audio run meanwhile, then 0.1 s more for a JUCE VST3 plug-in's message thread: where it
    // lands then never depends on how many blocks ran while the rack's thread worked (sample for sample, below).
    bool pick_still(int program) {
        rack->select_program(0, program);
        for (unsigned n = 0; n < 20000 && rack->programs(0).loading; ++n) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return !rack->programs(0).loading;
    }
    bool pick(int program) {
        rack->select_program(0, program);
        return wait("pick", [&] { return !rack->programs(0).loading; });
    }
    bool saved(const std::string& name, bool replace, PluginRack::PresetSaved& got) {
        rack->save_preset(0, name, replace);
        return wait("save", [&] { return rack->take_preset_saved(got); });
    }
    void note(uint8_t key, bool on) {
        Command c {on ? Command::Type::NoteOn : Command::Type::NoteOff};
        c.track = 0;
        c.index = key;
        c.value = on ? 100 : 0;
        host->send(c);
    }
    int program_named(const std::string& name) const {
        for (const auto& p : rack->programs(0).list) if (p.name == name) return p.index;
        return -1;
    }
};

// Peak and the largest sample-to-sample step of `x` (interleaved stereo) from `from` frames for `frames`.
struct Level { float peak = 0, step = 0; };
Level level(const std::vector<float>& x, size_t from, size_t frames) {
    Level l;
    for (size_t f = from; f < from + frames && 2 * f + 1 < x.size(); ++f)
        for (unsigned c = 0; c < 2; ++c) {
            l.peak = std::max(l.peak, std::fabs(x[2 * f + c]));
            if (f > from) l.step = std::max(l.step, std::fabs(x[2 * f + c] - x[2 * (f - 1) + c]));
        }
    return l;
}
float db(float v) { return v > 0 ? 20.0f * std::log10(v) : -200.0f; }

// A phrase played the same way on each rig: two notes, then a chord, let go, and the tail (2.5 s, not paced).
std::vector<float> phrase(Rig& r) {
    r.heard.clear();
    r.listening = true;
    auto blocks = [&](unsigned n) { for (unsigned k = 0; k < n; ++k) r.block(); };
    r.note(48, true); blocks(60); r.note(48, false);
    r.note(55, true); blocks(60); r.note(55, false);
    for (uint8_t k : {60, 64, 67}) r.note(k, true);
    blocks(300);
    for (uint8_t k : {60, 64, 67}) r.note(k, false);
    blocks(450);
    r.listening = false;
    return r.heard;
}

// Before a phrase: All Notes Off (silence(), as a double STOP sends it), which wakes a plug-in the idle gate has put to
// sleep, so a load it takes in its next block (Felucca's, after its fade) is done before the phrase, as on the MPC once
// a pad has been hit; then 0.3 s more. Done the same on every rig, so each plays the phrase after the same blocks.
void settle(Rig& r) {
    Command c {Command::Type::AllNotesOff};
    c.track = 0;
    r.host->send(c);
    r.play(0.3); // at real time: a JUCE VST3 plug-in takes a pick from its message thread, 60 times a second (Dexed)
}

// settle() with its blocks not paced: the same blocks every time, for takes compared sample for sample.
void settle_still(Rig& r) {
    Command c {Command::Type::AllNotesOff};
    c.track = 0;
    r.host->send(c);
    r.play(0.3, false);
}

// The sound as octave bands, 63 Hz to 8 kHz (RBJ band-passes, one octave wide), each band's energy in dB: two takes of
// the same settings agree here whatever phase their LFOs or oscillators are at, where they part sample by sample.
std::vector<float> bands(const std::vector<float>& x) {
    std::vector<float> out;
    for (double center = 62.5; center < 9000; center *= 2) {
        const double w = 2 * 3.14159265358979 * center / rate, q = 1.4142, alpha = std::sin(w) / (2 * q), a0 = 1 + alpha;
        const double b0 = alpha / a0, b2 = -alpha / a0, a1 = -2 * std::cos(w) / a0, a2 = (1 - alpha) / a0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0, sum = 0;
        for (size_t f = 0; 2 * f + 1 < x.size(); ++f) {
            const double in = 0.5 * (x[2 * f] + x[2 * f + 1]);
            const double y = b0 * in + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = in; y2 = y1; y1 = y;
            sum += y * y;
        }
        out.push_back(db(float(std::sqrt(sum / std::max<size_t>(1, x.size() / 2)))));
    }
    return out;
}
// The largest difference between two takes' bands, over the bands either has above -70 dBFS.
float bands_apart(const std::vector<float>& a, const std::vector<float>& b) {
    const auto x = bands(a), y = bands(b);
    float most = 0;
    for (size_t n = 0; n < x.size(); ++n) if (std::max(x[n], y[n]) > -70) most = std::max(most, std::fabs(x[n] - y[n]));
    return most;
}

// The largest difference between two takes, and whether they are the same sample for sample.
float differ(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) return 1e9f;
    float most = 0;
    for (size_t n = 0; n < a.size(); ++n) most = std::max(most, std::fabs(a[n] - b[n]));
    return most;
}

// Nudges up to two of the plug-in's controls whose names say they shape the sound (a filter's cutoff and resonance,
// an envelope), by a sixth of their travel, the way a hand turns a sound into its own. Says which.
std::string edit(Rig& r, int turn) {
    PluginPanel panel;
    r.rack->panel(0, 0, panel);
    std::string done;
    unsigned edited = 0;
    const char* const wanted[] {"cutoff", "vcf freq", "freq", "res", "attack", "release", "decay"};
    for (const char* w : wanted) {
        for (unsigned row = 0; row < std::max<unsigned>(panel.rows, 1) && edited < 2; ++row) {
            PluginPanel p;
            r.rack->panel(0, row, p);
            for (unsigned k = 0; k < 3 && edited < 2; ++k) {
                if (!p.params[k].used) continue;
                std::string name(p.params[k].name);
                std::string low = name;
                for (auto& c : low) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (low.find(w) == std::string::npos || done.find(name + " ") != std::string::npos) continue;
                int to = std::clamp(p.params[k].value + (p.params[k].value > plugin_param_max / 2 ? -1 : 1) * turn, 0, plugin_param_max);
                r.rack->set_param(0, row * 3 + k, to);
                done += name + " " + std::to_string(p.params[k].value) + ">" + std::to_string(to) + " ";
                ++edited;
            }
        }
    }
    if (!edited && panel.params[0].used) { // none of those: its first control (the test fixture's Level)
        const int from = panel.params[0].value, to = std::clamp(from + (from > plugin_param_max / 2 ? -1 : 1) * turn, 0, plugin_param_max);
        r.rack->set_param(0, 0, to);
        done = std::string(panel.params[0].name) + " " + std::to_string(from) + ">" + std::to_string(to);
    }
    r.play(0.05, false);
    return done;
}

// Every preset file on the card: the one a save made is the one new since.
std::vector<fs::path> preset_files(const std::string& card) {
    std::vector<fs::path> out;
    std::error_code e;
    for (auto it = fs::recursive_directory_iterator(fs::path(card) / "FoundOS" / "Presets", e); !e && it != fs::recursive_directory_iterator(); it.increment(e))
        if (it->path().extension() == user_preset_ext) out.push_back(it->path());
    return out;
}

// How far apart two takes are as loudness over time: the largest difference in dB between their levels over each
// 50 ms where either is above -60 dBFS (0 the same envelope). For plug-ins whose oscillators start at a phase of their
// own, where a sample-for-sample comparison says nothing.
float envelope_apart(const std::vector<float>& a, const std::vector<float>& b) {
    const size_t window = rate / 20;
    float most = 0;
    for (size_t at = 0; at + window <= std::min(a.size(), b.size()) / 2; at += window) {
        double x = 0, y = 0;
        for (size_t f = at; f < at + window; ++f)
            for (unsigned c = 0; c < 2; ++c) { x += double(a[2 * f + c]) * a[2 * f + c]; y += double(b[2 * f + c]) * b[2 * f + c]; }
        const float dx = db(float(std::sqrt(x / (2 * window)))), dy = db(float(std::sqrt(y / (2 * window))));
        if (std::max(dx, dy) > -60) most = std::max(most, std::fabs(dx - dy));
    }
    return most;
}

// Whether the plug-in's own preset pick is the same each time: factory program 2 picked right after opening (twice), and
// after a moment (twice); the state each leaves, and the sound against the first. Printed, not checked: it is the
// plug-in's, and the like-for-like check below only means something where it holds.
bool factory_pick_repeats(const std::string& card, const std::string& plugin, const std::string& tag, int program) {
    std::vector<std::vector<uint8_t>> states;
    std::vector<std::vector<float>> takes;
    for (unsigned k = 0; k < 4; ++k) {
        Rig r(card, plugin, tag + "p" + std::to_string(k) + "-");
        r.open();
        if (k >= 2) settle(r);
        r.pick(program);
        settle(r);
        states.push_back(r.rack->state(0));
        takes.push_back(phrase(r));
    }
    std::printf("     factory program %d picked four times (two at once, two after a moment): states %s %s %s; bands from the first %.2f %.2f %.2f dB; samples %.1f %.1f %.1f dBFS\n",
                program + 1, states[1] == states[0] ? "same" : "differ", states[2] == states[0] ? "same" : "differ", states[3] == states[0] ? "same" : "differ",
                bands_apart(takes[0], takes[1]), bands_apart(takes[0], takes[2]), bands_apart(takes[0], takes[3]),
                db(differ(takes[0], takes[1])), db(differ(takes[0], takes[2])), db(differ(takes[0], takes[3])));
    return states[1] == states[0] && states[2] == states[0] && states[3] == states[0];
}

void one_plugin(const std::string& card, const std::string& plugin, unsigned n) {
    const std::string who = fs::path(plugin).filename().string();
    const std::string tag = "pc" + std::to_string(n);
    std::printf("== %s\n", plugin.c_str());
    std::vector<int> factory;
    {
        Rig probe(card, plugin, tag + "o-");
        check(probe.open(), who + ": opens");
        if (probe.rack->status(0) != PluginStatus::Ready) return;
        for (const auto& p : probe.rack->programs(0).list) if (!p.user) factory.push_back(p.index);
    }
    std::printf("     %s: %zu programs of its own\n", who.c_str(), factory.size());
    if (std::getenv("MELODEE_PRESET_PROBE")) { if (factory.size() >= 2) factory_pick_repeats(card, plugin, tag, factory[1]); return; }

    // 1. A sound made by hand, heard, then saved as U-Check A: the file, its state, its row.
    std::vector<uint8_t> state_a;
    std::vector<float> heard_a;
    {
        Rig a(card, plugin, tag + "a-");
        a.open();
        if (!factory.empty()) { a.pick(factory.size() > 2 ? factory[2] : factory[0]); settle(a); }
        std::printf("     edited: %s\n", edit(a, plugin_param_max / 6).c_str());
        settle(a);
        heard_a = phrase(a); // what the hand hears before saving
        state_a = a.rack->state(0);
        PluginRack::PresetSaved got;
        const auto had = preset_files(card);
        check(a.saved("Check A", false, got) && got.ok && got.key == "U-Check A" && got.message == "Saved U-Check A", who + ": saved as U-Check A (" + got.message + ")");
        fs::path file;
        for (const auto& f : preset_files(card)) if (std::find(had.begin(), had.end(), f) == had.end()) file = f;
        UserPreset p;
        std::string why;
        check(file.filename() == "Check A.fosp" && read_user_preset(file_text(file), p, &why), who + ": one new file, Check A.fosp, that reads back " + why);
        check(p.state == state_a && !p.state.empty(), who + ": its state is the plug-in's, byte for byte (" + std::to_string(p.state.size()) + " bytes)");
        check(file.parent_path().filename().string() == user_preset_folder(p.plugin, p.format), who + ": in its folder " + file.parent_path().filename().string());
        auto progs = a.rack->programs(0);
        auto rows = preset_rows(progs.list, "", progs.current); // as PRESETS draws them
        check(!rows.empty() && rows[0].user && rows[0].name == "U-Check A" && rows[0].current, who + ": U-Check A the first row on PRESETS, the row playing");

        // 2. A name in use: refused without the shell's question, the file as it was; asked, replaced in place, its name kept.
        check(a.saved("Check R", false, got) && got.ok, who + ": saved as U-Check R");
        const auto r_file = file.parent_path() / ("Check R" + std::string(user_preset_ext));
        const auto before = file_text(r_file);
        edit(a, plugin_param_max / 10);
        settle(a);
        check(a.saved("check r", false, got) && !got.ok && got.message == "Not saved: name in use" && file_text(r_file) == before,
              who + ": a save over U-Check R not asked about is refused, the file as it was (" + got.message + ")");
        const auto state_r = a.rack->state(0);
        check(a.saved("check r", true, got) && got.ok && got.message == "Saved U-Check R" && got.key == "U-Check R", who + ": replaced once asked (" + got.message + ")");
        UserPreset r;
        unsigned named_r = 0;
        for (const auto& f : preset_files(card)) named_r += f.parent_path() == file.parent_path() && same_user_preset(f.stem().string(), "Check R");
        check(read_user_preset(file_text(r_file), r) && r.state == state_r && r.state != state_a && r.name == "check r" && named_r == 1,
              who + ": one Check R.fosp, holding the new sound (its name inside as typed)");
        // A preset put on the card behind the rack's back (by a computer): the rack's list doesn't have it, so the shell
        // wouldn't ask; the save is refused, and the list is read again, so the next try asks.
        const auto z_file = file.parent_path() / ("Check Z" + std::string(user_preset_ext));
        { std::ofstream(z_file, std::ios::binary) << file_text(file); }
        const bool stale = !a.rack->preset_taken(0, "Check Z");
        check(stale && a.saved("Check Z", false, got) && !got.ok && got.message == "Not saved: name in use" && file_text(z_file) == file_text(file)
              && a.rack->preset_taken(0, "Check Z"), who + ": a file put on the card behind its back: the save is refused, and the next one asks");
        std::error_code gone;
        fs::remove(z_file, gone);
        progs = a.rack->programs(0);
        int r_row = -1;
        for (size_t k = 0; k < progs.list.size(); ++k) if (progs.list[k].name == "U-Check R") r_row = int(k);
        check(r_row >= 0 && progs.list[size_t(r_row)].user && progs.current == progs.list[size_t(r_row)].index, who + ": U-Check R the row playing");
    }

    // 3. In another project, after another preset: listed first, loaded, the state as saved, and the sound as heard when
    // saved. Sample for sample can't hold here (a plug-in's LFOs and voice phases run on outside any saved sound), so the
    // sound is held by octave bands (the line is below).
    std::vector<float> elsewhere;
    {
        Rig b(card, plugin, tag + "b-");
        b.open();
        auto progs = b.rack->programs(0);
        const auto rows = preset_rows(progs.list, "", progs.current); // as PRESETS draws them
        bool users_first = !rows.empty();
        for (size_t k = 0, seen_other = 0; k < rows.size(); ++k) { if (!rows[k].user) seen_other = 1; else if (seen_other) users_first = false; }
        check(users_first && rows[0].user && b.program_named("U-Check A") >= user_preset_first, who + ": in another project the U- rows come first on PRESETS, U-Check A among them");
        if (!factory.empty()) { b.pick(factory[0]); settle(b); }
        check(b.pick(b.program_named("U-Check A")), who + ": U-Check A loads over factory program 1");
        check(b.rack->state(0) == state_a, who + ": its state then is the one saved, byte for byte");
        settle(b);
        elsewhere = phrase(b);
    }
    std::vector<float> opened_a; // the plug-in's own spread: state A opened as a project opens it, against the same take
    { Rig c(card, plugin, tag + "d-", &state_a); c.open(); settle(c); opened_a = phrase(c); }
    const float loud = level(heard_a, 0, heard_a.size() / 2).peak, same_sound = bands_apart(heard_a, elsewhere), own = bands_apart(heard_a, opened_a);
    check(loud > 0.001f, who + ": the phrase sounds (" + std::to_string(db(loud)) + " dBFS peak)");
    // Within 2 dB (Claude's line, open to review): KR-106's LFOs and chorus run on outside any saved sound and moved
    // its bands 0.15 to 1.11 dB from run to run with the state the same byte for byte; a wrong sound measured 7 to 18 dB.
    check(same_sound <= 2.0f, who + ": U-Check A loaded elsewhere sounds as it did when saved: octave bands within " + std::to_string(same_sound)
          + " dB (loudness over time within " + std::to_string(envelope_apart(heard_a, elsewhere)) + " dB; the same state opened as a project: "
          + std::to_string(own) + " dB)");

    // 4. Sample for sample, where it can hold. Like for like: factory program 2 picked on a new project, against the same
    // program saved as U-Check Y and loaded the same way, after the same blocks. Only where the plug-in's own pick
    // leaves the same state each time (factory_pick_repeats()); KR-106's LV2 doesn't, which is its own.
    float like = -1, twice = -1;
    if (factory.size() >= 2) {
        const bool repeats = factory_pick_repeats(card, plugin, tag, factory[1]);
        std::vector<uint8_t> state_y;
        auto take = [&](const char* label, bool user) {
            Rig t(card, plugin, tag + label);
            t.open(); settle_still(t);
            t.pick_still(user ? t.program_named("U-Check Y") : factory[1]);
            settle_still(t);
            const bool first = !user && state_y.empty();
            if (first) state_y = t.rack->state(0);
            auto heard = phrase(t);
            if (first) { // saved after its phrase, so the wait for the save adds no blocks before it
                PluginRack::PresetSaved got;
                check(t.saved("Check Y", false, got) && got.ok, who + ": factory program " + std::to_string(factory[1] + 1) + " saved as U-Check Y");
            }
            return heard;
        };
        const auto own = take("i-", false), own_again = take("i2-", false), saved = take("j-", true);
        twice = differ(own, own_again);
        if (repeats) { // picked, and saved half a second later with no note played: the save holds the pick
            Rig q(card, plugin, tag + "q-");
            q.open(); settle(q);
            q.pick(factory[1]);
            q.play(0.5);
            PluginRack::PresetSaved got;
            UserPreset saved_q;
            bool read = q.saved("Check P", false, got) && got.ok;
            for (const auto& f : preset_files(card)) if (f.filename() == "Check P.fosp") read = read && read_user_preset(file_text(f), saved_q);
            check(read && saved_q.state == state_y, who + ": a preset picked and saved with no note played between holds the pick, not the sound before it");
        }
        like = differ(own, saved);
        if (repeats) // a plug-in that doesn't play the same twice on its own (Dexed, about -100 dBFS) is held to that
            check(like <= std::max(2 * twice, 0.0f), who + (twice == 0 ? ": U-Check Y plays the phrase sample for sample as factory program " : ": U-Check Y plays the phrase as factory program ")
                  + std::to_string(factory[1] + 1) + " does (" + std::to_string(db(like)) + " dBFS apart; the program picked twice " + std::to_string(db(twice))
                  + (twice == 0 ? ")" : ", the plug-in's own spread)"));
        else
            std::printf("     not checked sample for sample: its own pick of program %d doesn't repeat; U-Check Y against it %.1f dBFS apart, bands within %.2f dB\n",
                        factory[1] + 1, db(like), bands_apart(own, saved));
    }

    // 5. The hearing rule: a held chord on a project's sound (state A, which opens the same every time), then factory
    // program 2, against the same program as U-Check Y. Five runs each (where a load lands in the chord moves by a block
    // or so); the loudest U- load against the loudest factory one, peak and largest step, within 0.5 dB.
    Level factory_after {}, user_after {}, held_before {};
    auto under_chord = [&](const std::string& label, bool user, Level& after, Level& before) {
        // MELODEE_PRESET_BREAK=louder: the known-bad control, the U- side's track turned up as its load goes in (a U- load
        // that comes back louder), which the check must catch, against a factory load or against the chord before.
        const bool louder = user && std::getenv("MELODEE_PRESET_BREAK") && std::string(std::getenv("MELODEE_PRESET_BREAK")) == "louder";
        Rig h(card, plugin, tag + label, &state_a);
        if (!h.open()) { check(false, who + ": opens for the chord"); return; }
        settle(h);
        h.heard.clear();
        h.listening = true;
        for (uint8_t k : {48, 60, 64, 67}) h.note(k, true);
        h.play(0.8);
        const size_t at = h.heard.size() / 2;
        h.rack->select_program(0, user ? h.program_named(factory.size() >= 2 ? "U-Check Y" : "U-Check R") : factory[1]);
        if (louder) { Command up {Command::Type::Level}; up.track = 0; up.value = 80; h.host->send(up); }
        // 0.6 s at real time, noting where the rack's thread finished the load: the level is measured from 50 ms after
        // it lands (until then the chord before still plays, as long as the rack's thread takes), the steps from the ask.
        size_t landed = 0;
        const auto each = std::chrono::microseconds(EngineHost::block * 1000000 / rate);
        auto next = Clock::now();
        for (unsigned b = 0; b < unsigned(0.6 * rate / EngineHost::block); ++b) {
            h.block();
            if (!landed && !h.rack->programs(0).loading) landed = h.heard.size() / 2;
            next += each;
            std::this_thread::sleep_until(next);
        }
        h.listening = false;
        for (uint8_t k : {48, 60, 64, 67}) h.note(k, false);
        h.play(0.2, false);
        check(landed && landed - at < size_t(0.3 * rate), who + ": the load under the chord lands within 300 ms ("
              + std::to_string(landed ? double(landed - at) / rate * 1000 : -1) + " ms), so the level after it is measured");
        if (!landed) landed = at;
        const size_t from = std::min(landed + rate / 20, h.heard.size() / 2);
        before = level(h.heard, at - rate / 5, rate / 5);
        after = level(h.heard, from, h.heard.size() / 2 - from);
        after.step = level(h.heard, at, h.heard.size() / 2 - at).step;
    };
    for (unsigned run = 0; run < 5; ++run) {
        Level f {}, u {}, b {}, b2 {};
        if (factory.size() >= 2) under_chord("f" + std::to_string(run) + "-", false, f, b);
        under_chord("g" + std::to_string(run) + "-", true, u, b2);
        factory_after.peak = std::max(factory_after.peak, f.peak); factory_after.step = std::max(factory_after.step, f.step);
        user_after.peak = std::max(user_after.peak, u.peak); user_after.step = std::max(user_after.step, u.step);
        held_before.peak = std::max({held_before.peak, b.peak, b2.peak}); held_before.step = std::max({held_before.step, b.step, b2.step});
        std::printf("     run %u: the chord before %.2f / %.2f dBFS; factory load after %.2f (step %.2f), U- load after %.2f (step %.2f)\n", run + 1,
                    db(b.peak), db(b2.peak), db(f.peak), db(f.step), db(u.peak), db(u.step));
    }
    constexpr float half_db = 1.0593f;
    if (factory.size() >= 2)
        check(user_after.peak <= factory_after.peak * half_db + 1e-6f && user_after.step <= factory_after.step * half_db + 1e-6f,
              who + ": under a held chord the U- load is no louder than the factory one (peak " + std::to_string(db(user_after.peak)) + " vs "
              + std::to_string(db(factory_after.peak)) + " dBFS, step " + std::to_string(db(user_after.step)) + " vs " + std::to_string(db(factory_after.step)) + ")");
    else // no program of its own to load against (KR-106's CLAP): against what was playing
        check(user_after.peak <= held_before.peak * half_db + 1e-6f, who + ": no factory preset to load against; under a held chord the U- load is no louder than the chord before (peak "
              + std::to_string(db(user_after.peak)) + " vs " + std::to_string(db(held_before.peak)) + " dBFS; step " + std::to_string(db(user_after.step)) + " vs "
              + std::to_string(db(held_before.step)) + ")");
    std::printf("MELODEE_PRESET_CHECK plugin=%s state_bytes=%zu programs=%zu same_sound_db=%.2f twice_db=%.1f like_db=%.1f before_db=%.1f factory_after_db=%.1f user_after_db=%.1f factory_step_db=%.1f user_step_db=%.1f\n",
                who.c_str(), state_a.size(), factory.size(), same_sound, db(twice), db(like), db(held_before.peak), db(factory_after.peak), db(user_after.peak),
                db(factory_after.step), db(user_after.step));
}

// The shell's half, on one plug-in: the keys, the Name sheet and the question, the file read after each.
void shell_part(const std::string& card, const std::string& plugin) {
    std::printf("== the shell, on %s\n", plugin.c_str());
    EngineHost host;
    auto shell = std::make_unique<Shell>(host);
    PluginRack rack(host, "pcs-");
    shell->set_plugins(&rack); // no card yet
    auto& ui = shell->ui();
    auto& t = shell->project().tracks[0];
    std::snprintf(shell->project().plugins[0].path, plugin_path_length, "%s", plugin.c_str());
    load_sound(t, EngineKind::Plugin, 0);
    t.plugin = 0;
    t.set_name("Synth Keys");
    auto& t2 = shell->project().tracks[1]; // the same plug-in on a second track, entry 1
    std::snprintf(shell->project().plugins[1].path, plugin_path_length, "%s", plugin.c_str());
    load_sound(t2, EngineKind::Plugin, 0);
    t2.plugin = 1;
    t2.set_name("Synth Pad");
    shell->load_engine();
    SurfaceLights lights;
    uint32_t now = 1000;
    std::vector<int32_t> out(EngineHost::block * 2);
    auto pump = [&](unsigned ticks = 40) {
        for (unsigned n = 0; n < ticks; ++n) {
            host.render(out.data(), EngineHost::block, 0.7f);
            const ProjectPack* pack = nullptr;
            while (host.take_done_pack(pack)) delete pack;
            now += 3;
            shell->lights(lights, now);
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
    };
    auto button = [&](SurfaceButton b, bool down) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = down;
        now += 50;
        shell->surface(e, now);
    };
    auto press = [&](SurfaceButton b) { button(b, true); button(b, false); };
    auto save_keys = [&] { button(SurfaceButton::Shift, true); press(SurfaceButton::SampleSelect); button(SurfaceButton::Shift, false); };
    auto notice = [&] { return std::string(ui.notice); };
    auto wait_notice = [&](const std::string& want) {
        for (unsigned n = 0; n < 400 && notice() != want; ++n) pump(1);
        return notice() == want;
    };
    for (unsigned n = 0; n < 2000 && (rack.status(0) != PluginStatus::Ready || rack.status(1) != PluginStatus::Ready); ++n) pump(1);
    check(rack.status(0) == PluginStatus::Ready && rack.status(1) == PluginStatus::Ready, "shell: the plug-in opens on tracks 1 and 2");
    pump();
    ui.notice[0] = 0;
    save_keys();
    check(!ui.name.open() && notice() == "Save Preset: no card", "shell: with no card, says so before a name is typed (" + notice() + ")");
    rack.set_card(card);
    pump();

    save_keys();
    check(ui.name.open() && ui.name.target == NameTarget::PluginPreset, "shell: SHIFT + SAMPLE SELECT on a plug-in track opens SAVE PRESET's Name sheet");
    check(std::string(ui.name.text) == "Synth Keys" && !ui.name.caps_only, "shell: it starts on the track's name, mixed case allowed (" + std::string(ui.name.text) + ")");
    ui.name.set("Shell One"); // typed
    press(SurfaceButton::TopRight); // SAVE
    check(wait_notice("Saved U-Shell One"), "shell: SAVE says Saved U-Shell One (" + notice() + ")");
    pump();
    const auto files = preset_files(card);
    fs::path file;
    for (const auto& f : files) if (f.filename() == "Shell One.fosp") file = f;
    check(!file.empty(), "shell: Shell One.fosp written");
    const std::string first = file_text(file);
    check(std::string(shell->project().plugins[0].preset) == "U-Shell One", "shell: the project keeps U-Shell One as the preset playing");
    check(std::string(t.name) == "Synth Keys", "shell: the track keeps its name (" + std::string(t.name) + ")");
    pump();
    auto listed = [&](unsigned entry, const std::string& name) {
        for (const auto& p : rack.programs(entry).list) if (p.user && p.name == name) return true;
        return false;
    };
    check(listed(1, "U-Shell One"), "shell: the second track's PRESETS lists U-Shell One too, with no reopening");
    shell->ui().track = 1; // track 2
    save_keys();
    ui.name.set("Shell One");
    press(SurfaceButton::TopRight);
    check(ui.ask == UiState::Ask::ReplacePreset, "shell: on the second track the same name asks first too");
    press(SurfaceButton::TopLeft);
    press(SurfaceButton::TopLeft);
    pump();
    check(!ui.name.open() && file_text(file) == first, "shell: canceled there, the file as it was");
    shell->ui().track = 0;

    save_keys();
    check(ui.name.open() && std::string(ui.name.text) == "Shell One", "shell: the sheet starts on the U- preset playing, its own name (" + std::string(ui.name.text) + ")");
    press(SurfaceButton::TopRight);
    check(ui.ask == UiState::Ask::ReplacePreset && std::string(ui.ask_name.data()) == "U-Shell One", "shell: a name in use asks Replace U-Shell One? first");
    pump();
    check(file_text(file) == first, "shell: nothing written while it asks");
    press(SurfaceButton::TopLeft); // CANCEL
    check(ui.ask == UiState::Ask::None && ui.name.open() && std::string(ui.name.text) == "Shell One", "shell: CANCEL puts the name back on the sheet");
    press(SurfaceButton::TopRight); // SAVE again: asked again
    check(ui.ask == UiState::Ask::ReplacePreset, "shell: SAVE again asks again");
    press(SurfaceButton::WheelPush); // the wheel starts on CANCEL
    check(ui.ask == UiState::Ask::None && ui.name.open(), "shell: the wheel's push answers CANCEL, as the question opens on it");
    press(SurfaceButton::TopLeft); // the Name sheet's CANCEL
    pump();
    check(!ui.name.open() && file_text(file) == first, "shell: CANCEL and CANCEL: the file as it was");

    rack.set_param(0, 0, 777); // a knob turned
    pump();
    save_keys();
    ui.name.set("SHELL ONE"); // the card's file systems don't tell case apart
    press(SurfaceButton::TopRight);
    check(ui.ask == UiState::Ask::ReplacePreset, "shell: the same name in other capitals asks too");
    ui.notice[0] = 0; // the first save's notice gone, so the next one is the replace's
    press(SurfaceButton::TopRight); // REPLACE
    check(wait_notice("Saved U-Shell One"), "shell: REPLACE saves, the file's name kept (" + notice() + ")");
    pump();
    UserPreset now_saved;
    check(read_user_preset(file_text(file), now_saved) && file_text(file) != first && now_saved.state == rack.state(0) && now_saved.name == "SHELL ONE",
          "shell: Shell One.fosp now holds the sound playing");
    check(std::string(shell->project().plugins[0].preset) == "U-Shell One", "shell: the project keeps U-Shell One as the preset playing");
    unsigned same = 0;
    for (const auto& f : preset_files(card)) same += same_user_preset(f.stem().string(), "Shell One");
    check(same == 1, "shell: still one file of that name");

    // Renamed on a computer: PRESETS opening lists the new name. Damaged after it was listed: picking it says so and
    // its row goes.
    const auto renamed = file.parent_path() / ("Renamed" + std::string(user_preset_ext));
    std::error_code e;
    fs::rename(file, renamed, e);
    shell->context().open_plugin_presets(0);
    pump();
    check(listed(0, "U-Renamed") && !listed(0, "U-Shell One"), "shell: renamed on a computer, PRESETS lists U-Renamed once it opens");
    int at = -1;
    for (const auto& p : rack.programs(0).list) if (p.name == "U-Renamed") at = p.index;
    { std::ofstream(renamed, std::ios::trunc) << "Found OS preset 1\nname=Renamed\n"; }
    ui.notice[0] = 0;
    rack.select_program(0, at);
    check(wait_notice("Preset can't be read"), "shell: a damaged preset picked says Preset can't be read (" + notice() + ")");
    pump();
    check(!listed(0, "U-Renamed") && rack.programs(0).current != at, "shell: and its row goes, with its check");
    save_keys();
    check(ui.name.open() && std::string(ui.name.text) == "Synth Keys", "shell: the Name sheet then starts on the track's name, not the preset that failed ("
          + std::string(ui.name.text) + ")");
    press(SurfaceButton::TopLeft);
    shell.reset(); // before the rack it holds
}

} // namespace

int preset_check(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "--melodee-preset-check CARD PLUGIN...\n"); return 2; }
    const std::string card = fs::absolute(argv[2]).string();
    std::error_code e;
    fs::remove_all(fs::path(card) / "FoundOS" / "Presets", e); // each run from none
    const std::string stage = card + "/.stage";
    setenv("MELODEE_PLUGIN_STAGE", stage.c_str(), 1);
    start_plugin_messages();
    for (int n = 3; n < argc; ++n) one_plugin(card, argv[n], unsigned(n));
    shell_part(card, argv[argc - 1]);
    std::printf("preset check: %d failed\n", failures);
    return failures ? 1 : 0;
}

} // namespace melodee
