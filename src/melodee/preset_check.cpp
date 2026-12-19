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
//   5. the hearing rule: under a held chord, factory program 2 picked and the state it left saved as U-Check Z, then on
//      a new rig U-Check Z loaded under the same chord, five pairs: the U- load no louder than the factory one (peak in
//      the 0.6 s after, and the largest step); with no program of its own, no louder than the chord before.
// Found OS 0.10.44: then CARTS (plugin/carts.h) on each plug-in that takes carts, by the rack and through the shell,
// with a made-up cart (never Yamaha's). MELODEE_CARTS_ONLY=1: CARTS's parts alone. Its order and counts are those of
// Dexed's bundle as Found OS packages it (plugins/dexed/dist/dexed-1.1.1-2-foundos.zip: Factory 8 with ROM1A first,
// Dexed 1, SynprezFM 32), so on another Dexed bundle the listing checks fail by design.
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
#include "melodee/plugin/carts.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/features.h"
#include "melodee/shell/stage_map.h"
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
    bool repeats = false;
    if (factory.size() >= 2) {
        repeats = factory_pick_repeats(card, plugin, tag, factory[1]);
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
    // program 2 picked under it, and the state that pick left saved as U-Check Z; then the same chord on a new rig and
    // U-Check Z loaded under it. So each pair is one sound loaded two ways, whichever variant the plug-in's own pick
    // landed on (KR-106's LV2 picks don't repeat run to run, which is its own). Five pairs. In each, the U- load is no
    // louder than the factory pick (peak within 0.5 dB, or both under -80 dBFS: Dexed cuts the chord on either load, and
    // two silences of -99 and -116 dBFS once measured 17 dB apart; Claude's floor, open to review). And no sharper: the largest step of the five U- loads within
    // 2 dB of the largest of the five factory loads' or the chord's own (Claude's line, open to review: Dexed cuts the
    // chord on either load and the click's size moves with the cut's moment, a pair up to 4.5 dB apart; a U- load
    // missing a fade its factory pick has would step 20 dB or more over).
    Level factory_after {}, user_after {}, held_before {};
    auto under_chord = [&](const std::string& label, const std::string& user_name, Level& after, Level& before, bool save_z) {
        // MELODEE_PRESET_BREAK=louder: the known-bad control, the U- side's track turned up as its load goes in (a U- load
        // that comes back louder), which the check must catch, against a factory load or against the chord before.
        const bool user = !user_name.empty();
        const bool louder = user && std::getenv("MELODEE_PRESET_BREAK") && std::string(std::getenv("MELODEE_PRESET_BREAK")) == "louder";
        Rig h(card, plugin, tag + label, &state_a);
        if (!h.open()) { check(false, who + ": opens for the chord"); return; }
        settle(h);
        h.heard.clear();
        h.listening = true;
        for (uint8_t k : {48, 60, 64, 67}) h.note(k, true);
        h.play(0.8);
        const size_t at = h.heard.size() / 2;
        const int program = user ? h.program_named(user_name) : factory[1];
        if (program < 0) { check(false, who + ": " + user_name + " listed on the new rig, to load under the chord"); return; }
        h.rack->select_program(0, program);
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
        if (save_z) { // the sound this pick left, for the U- side of the pair
            PluginRack::PresetSaved got;
            check(h.saved("Check Z", true, got) && got.ok, who + ": the factory pick under the chord saved as U-Check Z");
        }
    };
    constexpr float half_db = 1.0593f, two_db = 1.2589f, quiet = 1e-4f; // quiet: -80 dBFS
    bool pairs_hold = true;
    float worst_peak = -200; // the U- side over the factory side, dB, the largest of the five pairs
    for (unsigned run = 0; run < 5; ++run) {
        Level f {}, u {}, b {}, b2 {};
        if (factory.size() >= 2) {
            under_chord("f" + std::to_string(run) + "-", "", f, b, true);
            under_chord("g" + std::to_string(run) + "-", "U-Check Z", u, b2, false);
            pairs_hold = pairs_hold && u.peak <= std::max(f.peak * half_db, quiet) + 1e-7f;
            if (u.peak > quiet || f.peak > quiet) worst_peak = std::max(worst_peak, db(u.peak) - db(f.peak));
        } else {
            under_chord("g" + std::to_string(run) + "-", "U-Check R", u, b2, false);
        }
        factory_after.peak = std::max(factory_after.peak, f.peak); factory_after.step = std::max(factory_after.step, f.step);
        user_after.peak = std::max(user_after.peak, u.peak); user_after.step = std::max(user_after.step, u.step);
        held_before.peak = std::max({held_before.peak, b.peak, b2.peak}); held_before.step = std::max({held_before.step, b.step, b2.step});
        std::printf("     run %u: the chord before %.2f / %.2f dBFS; factory load after %.2f (step %.2f), U- load of the same sound after %.2f (step %.2f)\n", run + 1,
                    db(b.peak), db(b2.peak), db(f.peak), db(f.step), db(u.peak), db(u.step));
    }
    if (factory.size() >= 2) {
        const float step_line = std::max(factory_after.step, held_before.step);
        check(pairs_hold && user_after.step <= step_line * two_db + 1e-6f,
              who + ": under a held chord the U- load of the sound a factory pick left is no louder than that pick, in all five pairs (the U- side at most "
              + std::to_string(worst_peak) + " dB over in peak, pairs both under -80 dBFS aside), and steps no higher (" + std::to_string(db(user_after.step)) + " dBFS, the factory loads' or the chord's "
              + std::to_string(db(step_line)) + ")");
    }
    else // no program of its own to load against (KR-106's CLAP): against what was playing
        check(user_after.peak <= held_before.peak * half_db + 1e-6f && user_after.step <= held_before.step * two_db + 1e-6f,
              who + ": no factory preset to load against; under a held chord the U- load is no louder than the chord before (peak "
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

// Found OS 0.10.44: CARTS (plugin/carts.h). A made-up cart, never Yamaha's (CLAUDE.md): 32 copies of one sine voice
// (algorithm 1, OP1 alone at 99, a C3 transpose), named CHECK 01 to CHECK 32, with the checksum Dexed wants.
std::vector<uint8_t> made_up_cart(const char* prefix = "CHECK") {
    std::vector<uint8_t> d(cart_bytes, 0);
    const uint8_t head[6] {0xF0, 0x43, 0x00, 0x09, 0x20, 0x00};
    std::copy(head, head + 6, d.begin());
    for (unsigned v = 0; v < cart_voices; ++v) {
        uint8_t* voice = d.data() + 6 + v * 128;
        for (int op = 0; op < 6; ++op) { // packed order: OP6 first, so op 5 is OP1
            uint8_t* o = voice + op * 17;
            o[0] = o[1] = o[2] = o[3] = 99; o[4] = o[5] = o[6] = 99; o[7] = 0; // EG rates, levels
            o[8] = 39; o[12] = uint8_t(7 << 3);
            o[14] = uint8_t(op == 5 ? 99 : 0); // output level: OP1 alone
            o[15] = uint8_t(1 << 1);            // coarse 1, ratio mode
        }
        for (int i = 0; i < 4; ++i) { voice[102 + i] = 99; voice[106 + i] = 50; } // pitch EG flat
        voice[110] = 0; voice[111] = uint8_t(1 << 3); voice[112] = 35; voice[116] = uint8_t((3 << 4) | 1); voice[117] = 24;
        char name[16];
        std::snprintf(name, sizeof name, "%.5s %02u  ", prefix, v + 1);
        std::memcpy(voice + 118, name, 10);
    }
    unsigned sum = 0;
    for (size_t i = 6; i < 6 + 4096; ++i) sum += d[i];
    d[4102] = uint8_t((128 - (sum & 127)) & 127);
    d[4103] = 0xF7;
    return d;
}
void write_bytes(const fs::path& path, const std::vector<uint8_t>& bytes) {
    std::error_code e;
    fs::create_directories(path.parent_path(), e);
    std::ofstream(path, std::ios::binary | std::ios::trunc).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
}
// The plug-in's voices as PRESETS lists them now (its U- rows left out).
std::vector<std::string> voices_listed(Rig& r) {
    std::vector<std::string> out;
    for (const auto& p : r.rack->programs(0).list) if (!p.user) out.push_back(p.name);
    return out;
}
std::vector<std::string> names_of(const std::vector<uint8_t>& cart) {
    const auto a = cart_names(cart.data());
    return std::vector<std::string>(a.begin(), a.end());
}
int cart_row(Rig& r, const std::string& name, const std::string& folder) {
    for (const auto& p : r.rack->carts(0).list) if (p.name == name && p.folder == folder) return p.index;
    return -1;
}
std::string playing_cart(Rig& r) {
    const auto c = r.rack->carts(0);
    for (const auto& p : c.list) if (p.index == c.current) return p.folder + "/" + p.name;
    return "(none)";
}

// CARTS through the rack and the engine host, on a plug-in that takes carts (Dexed 1.1.1-2's VST3).
void carts_part(const std::string& card, const std::string& plugin) {
    const std::string who = fs::path(plugin).filename().string();
    {
        Rig probe(card, plugin, "cp-");
        if (!probe.open() || probe.rack->carts(0).list.empty()) { std::printf("== %s takes no carts\n", who.c_str()); return; }
    }
    std::printf("== CARTS, on %s\n", plugin.c_str());
    const fs::path user = fs::path(card) / "FoundOS" / "Carts" / "Dexed";
    std::error_code e;
    fs::remove_all(user, e);
    const auto cart = made_up_cart();
    write_bytes(user / "Test" / "MADE UP.syx", cart);
    write_bytes(user / "Test" / "._MADE UP.syx", cart);                         // the Mac's: left off
    write_bytes(user / "Test" / "SHORT.syx", std::vector<uint8_t>(cart.begin(), cart.begin() + 100)); // a wrong size
    auto bad = cart; bad[4102] ^= 1; write_bytes(user / "Test" / "BADSUM.syx", bad); // a wrong checksum
    auto badhead = cart; badhead[3] = 0; write_bytes(user / "Test" / "BADHEAD.syx", badhead); // not a 32-voice dump

    std::vector<uint8_t> state_made_up;
    {
        Rig a(card, plugin, "ca-");
        check(a.open(), who + ": opens");
        const auto c = a.rack->carts(0);
        const auto top = preset_rows(c.list, "", c.current);
        std::string order;
        for (const auto& r : top) order += (r.folder ? r.name + "(" + std::to_string(r.count) + ") " : r.name + " ");
        check(top.size() == 4 && top[0].name == "Factory" && top[0].count == 8 && top[1].name == "Dexed" && top[1].count == 1
              && top[2].name == "SynprezFM" && top[2].count == 32 && top[3].name == "User" && top[3].count == 1,
              who + ": CARTS lists Factory 8, Dexed 1, SynprezFM 32, then User 1 (" + order + ")");
        const auto user_rows = preset_rows(c.list, "User/Test", c.current);
        check(user_rows.size() == 1 && user_rows[0].name == "MADE UP", who + ": in User/Test only MADE UP: the dot file, the short one, the bad checksum and header left off");
        check(playing_cart(a) == "Factory/ROM1A" && top[0].current, who + ": at opening, the cart its state holds is ROM1A, Factory's check (" + playing_cart(a) + ")");
        const auto rom1a_text = file_text(fs::path(plugin) / "Contents/Resources/Carts/Factory/ROM1A.syx");
        const std::vector<uint8_t> rom1a(rom1a_text.begin(), rom1a_text.end());
        check(!rom1a.empty() && voices_listed(a) == names_of(rom1a), who + ": PRESETS lists ROM1A's 32 voices, read from the cart");

        const int made = cart_row(a, "MADE UP", "User/Test");
        a.play(1.0); // asleep by now (plugin/idle_gate.h: 0.5 s of quiet), so the cart waiting has to wake it
        a.rack->load_cart(0, made);
        PluginRack::PresetSaved got;
        check(a.wait("cart", [&] { return a.rack->take_preset_saved(got); }) && got.ok && got.message == "Loaded MADE UP" && got.key == "CHECK 01",
              who + ": the cart loads (" + got.message + ", key " + got.key + ")");
        check(voices_listed(a) == names_of(cart) && a.rack->programs(0).current == 0, who + ": PRESETS then lists CHECK 01 to CHECK 32, voice 1 playing");
        check(playing_cart(a) == "User/Test/MADE UP" && !a.rack->carts(0).loading, who + ": CARTS checks MADE UP (" + playing_cart(a) + ")");
        settle(a);
        const auto heard = phrase(a);
        check(level(heard, 0, heard.size() / 2).peak > 0.001f, who + ": the made-up cart sounds (" + std::to_string(db(level(heard, 0, heard.size() / 2).peak)) + " dBFS)");
        state_made_up = a.rack->state(0);
        check(a.saved("Cart U", false, got) && got.ok, who + ": the sound saved as U-Cart U, its cart in it");
        // A load cut short: a file damaged after it was listed is refused, the cart playing stays.
        auto broken = cart; broken[4102] ^= 1;
        write_bytes(user / "Test" / "MADE UP.syx", broken);
        a.rack->load_cart(0, made);
        check(a.wait("cart", [&] { return a.rack->take_preset_saved(got); }) && !got.ok && got.message == "Cart can't be read" && voices_listed(a) == names_of(cart),
              who + ": a cart damaged since it was listed is refused, the voices playing kept (" + got.message + ")");
        write_bytes(user / "Test" / "MADE UP.syx", cart);
        // Not taken in 2 s (no block run meanwhile, as when the audio has stopped): taken back and said so, and nothing
        // goes in once blocks run again (the plug-in's own state, read again, still holds MADE UP).
        a.rack->load_cart(0, cart_row(a, "ROM1A", "Factory"));
        bool said = false; // waited for with no block run, however long the rack's thread takes on a busy system
        for (int n = 0; n < 1000 && !said; ++n) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); said = a.rack->take_preset_saved(got); }
        said = said && !got.ok && got.message == "Cart not loaded";
        a.play(0.5);
        a.rack->refresh_carts(0);
        a.play(0.5); // the reread done meanwhile on the rack's thread
        check(said && playing_cart(a) == "User/Test/MADE UP" && voices_listed(a) == names_of(cart),
              who + ": a cart not taken in 2 s is taken back (" + got.message + "), and none goes in after (" + playing_cart(a) + ")");
    }
    {   // A project opened again: the cart its state holds, read from the state (Dexed never says), its names and its row.
        Rig b(card, plugin, "cb-", &state_made_up);
        b.open();
        check(voices_listed(b) == names_of(cart) && playing_cart(b) == "User/Test/MADE UP", who + ": a project reopened lists its cart's voices and checks its row (" + playing_cart(b) + ")");
    }
    {   // A U- preset brings its cart.
        Rig c(card, plugin, "cc-");
        c.open();
        check(c.pick(c.program_named("U-Cart U")) && voices_listed(c) == names_of(cart) && playing_cart(c) == "User/Test/MADE UP",
              who + ": U-Cart U loaded on ROM1A brings its cart: PRESETS lists CHECK 01 on, CARTS checks MADE UP");
    }
    {   // Moved, then gone: found by its voices, then the saved names shown anyway (Worn PK's answer 3).
        fs::rename(user / "Test" / "MADE UP.syx", user / "MOVED.syx", e);
        Rig d(card, plugin, "cd-", &state_made_up);
        d.open();
        check(playing_cart(d) == "User/MOVED", who + ": moved and renamed on a computer, its row is found by its voices (" + playing_cart(d) + ")");
        fs::remove(user / "MOVED.syx", e);
        Rig f(card, plugin, "cf-", &state_made_up);
        f.open();
        check(playing_cart(f) == "(none)" && voices_listed(f) == names_of(cart), who + ": deleted, no row is checked and PRESETS still lists its voices from the state");
        write_bytes(user / "Test" / "MADE UP.syx", cart);
    }
    {   // The hearing rule: a cart loaded under a held chord comes back no louder than the chord (Dexed cuts it), and
        // the cut doesn't click: Found OS fades the plug-in out over the block before the dump and in over the block it
        // goes in (plugin_rack.cpp, run()). The level is measured from 50 ms after the load is reported (the dump is in
        // by then), the steps from the ask; the load must be reported within 300 ms.
        Rig h(card, plugin, "ch-");
        h.open(); h.pick(0); settle(h);
        h.heard.clear(); h.listening = true;
        for (uint8_t k : {48, 60, 64, 67}) h.note(k, true);
        h.play(0.8);
        const size_t at = h.heard.size() / 2;
        h.rack->load_cart(0, cart_row(h, "MADE UP", "User/Test"));
        PluginRack::PresetSaved got;
        size_t landed = 0;
        const auto each = std::chrono::microseconds(EngineHost::block * 1000000 / rate);
        auto next = Clock::now();
        for (unsigned n = 0; n < unsigned(0.6 * rate / EngineHost::block); ++n) {
            h.block();
            if (!landed && h.rack->take_preset_saved(got)) landed = h.heard.size() / 2;
            next += each; std::this_thread::sleep_until(next);
        }
        h.listening = false;
        for (uint8_t k : {48, 60, 64, 67}) h.note(k, false);
        const bool in_time = landed && got.ok && landed - at < size_t(0.3 * rate);
        const size_t from = std::min((landed ? landed : at) + rate / 20, h.heard.size() / 2);
        const Level before = level(h.heard, at - rate / 5, rate / 5), after = level(h.heard, from, h.heard.size() / 2 - from),
                    cut = level(h.heard, at, h.heard.size() / 2 - at);
        // The peak from the ask on (a burst as the dump goes in included), and the largest step within 2 dB of the
        // chord's own (Claude's line, open to review, as for a U- load's step).
        check(in_time && cut.peak <= before.peak * 1.0593f + 1e-6f && cut.step <= before.step * 1.2589f + 1e-6f,
              who + ": a cart loaded under a held chord lands within 300 ms (" + std::to_string(landed ? double(landed - at) / rate * 1000 : -1)
              + " ms) and is no louder from the ask on (" + std::to_string(db(before.peak)) + " dBFS before, " + std::to_string(db(cut.peak))
              + " from the ask, " + std::to_string(db(after.peak)) + " once in), its cut no sharper than the chord (largest step "
              + std::to_string(db(cut.step)) + ", the chord's own " + std::to_string(db(before.step)) + ")");
    }
    fs::remove_all(user, e);
}

// CARTS through the shell, by its keys: Dexed on track 1 and Felucca on track 2. B2 steps PRESETS, CARTS on Dexed and
// passes CARTS over on Felucca; CARTS opens on the cart loaded last; push opens, SHIFT + push goes up, push loads.
void carts_shell(const std::string& card, const std::string& dexed, const std::string& other) {
    std::printf("== CARTS through the shell, %s and %s\n", dexed.c_str(), other.c_str());
    const fs::path user = fs::path(card) / "FoundOS" / "Carts" / "Dexed";
    std::error_code e;
    fs::remove_all(user, e);
    write_bytes(user / "Test" / "MADE UP.syx", made_up_cart());
    EngineHost host;
    auto shell = std::make_unique<Shell>(host);
    PluginRack rack(host, "pcc-");
    rack.set_card(card);
    shell->set_plugins(&rack);
    auto& ui = shell->ui();
    auto& c = shell->context();
    for (unsigned n = 0; n < 2; ++n) {
        auto& t = shell->project().tracks[n];
        std::snprintf(shell->project().plugins[n].path, plugin_path_length, "%s", (n == 0 ? dexed : other).c_str());
        load_sound(t, EngineKind::Plugin, 0);
        t.plugin = uint8_t(n);
    }
    shell->load_engine();
    SurfaceLights lights;
    uint32_t now = 1000;
    std::vector<int32_t> out(EngineHost::block * 2);
    auto pump = [&](unsigned ticks = 20) {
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
        SurfaceEvent ev; ev.input.kind = SurfaceInput::Kind::Button; ev.input.index = uint8_t(b); ev.input.pressed = down;
        now += 50; shell->surface(ev, now);
    };
    auto press = [&](SurfaceButton b) { button(b, true); button(b, false); };
    auto wheel = [&](int delta) {
        SurfaceEvent ev; ev.input.kind = SurfaceInput::Kind::Control; ev.input.index = uint8_t(SurfaceControl::Wheel); ev.input.delta = delta;
        now += 50; shell->surface(ev, now);
    };
    auto kind = [&] { const auto& t = shell->project().tracks[ui.track % track_count]; return stage_page_now(ui, t, stage_skip(shell->project(), ui, t)).kind; };
    for (unsigned n = 0; n < 3000 && (rack.status(0) != PluginStatus::Ready || rack.status(1) != PluginStatus::Ready); ++n) pump(1);
    check(rack.status(0) == PluginStatus::Ready && rack.status(1) == PluginStatus::Ready, "carts shell: Dexed and the other open on tracks 1 and 2");
    c.open(PageId::Stage);
    for (unsigned track : {1u, 0u}) {
        ui.track = uint8_t(track);
        stage_go(ui, 1, 0); // B2's first page, PRESETS
        pump();
        std::string stops;
        for (int n = 0; n < 4; ++n) {
            const auto k = kind();
            stops += k == StageKind::PluginSound ? "PRESETS " : k == StageKind::PluginCarts ? "CARTS " : k == StageKind::PluginEdit ? "EDIT " : k == StageKind::PluginScreen ? "PANEL " : "? ";
            if (n < 3) { press(SurfaceButton::TopMiddle); pump(); }
        }
        if (track == 1) check(stops == "PRESETS EDIT PRESETS EDIT ", "carts shell: on a plug-in that takes no carts, B2 steps PRESETS, EDIT (" + stops + ")");
        else check(stops == "PRESETS CARTS EDIT PRESETS ", "carts shell: on Dexed, B2 steps PRESETS, CARTS, EDIT (" + stops + ")");
    }
    ui.track = 0;
    stage_go(ui, 1, 0); pump();
    press(SurfaceButton::TopMiddle); pump(40);
    check(kind() == StageKind::PluginCarts && std::string(ui.carts_folder.data()) == "Factory" && ui.carts_cursor == 0,
          "carts shell: CARTS opens on the cart loaded last, ROM1A in Factory (" + std::string(ui.carts_folder.data()) + ", row " + std::to_string(ui.carts_cursor) + ")");
    button(SurfaceButton::Shift, true); press(SurfaceButton::WheelPush); button(SurfaceButton::Shift, false);
    pump();
    check(kind() == StageKind::PluginCarts && std::string(ui.carts_folder.data()).empty() && ui.carts_cursor == 0, "carts shell: SHIFT + push goes up, to Factory's row at the top");
    wheel(3); press(SurfaceButton::WheelPush); pump();
    check(std::string(ui.carts_folder.data()) == "User", "carts shell: the wheel to User and push opens it (" + std::string(ui.carts_folder.data()) + ")");
    press(SurfaceButton::WheelPush); pump();
    ui.notice[0] = 0;
    press(SurfaceButton::WheelPush); // MADE UP
    for (unsigned n = 0; n < 600 && std::string(ui.notice) != "Loaded MADE UP"; ++n) pump(1);
    check(std::string(ui.notice) == "Loaded MADE UP" && std::string(shell->project().plugins[0].preset) == "CHECK 01",
          "carts shell: push on MADE UP loads it, the project keeps CHECK 01 as the preset playing (" + std::string(ui.notice) + ")");
    pump();
    const auto carts = rack.carts(0);
    bool checked = false;
    for (const auto& p : carts.list) if (p.index == carts.current) checked = p.name == "MADE UP";
    check(checked, "carts shell: CARTS checks MADE UP");
    { // Come to without B2 (back to Stage): it opens on the cart loaded last, and a cart put on the card meanwhile is listed.
        button(SurfaceButton::Shift, true); press(SurfaceButton::WheelPush); press(SurfaceButton::WheelPush); button(SurfaceButton::Shift, false);
        pump();
        const bool at_top = std::string(ui.carts_folder.data()).empty();
        c.open(PageId::Keys); pump();
        write_bytes(user / "LATER.syx", made_up_cart("LATER"));
        write_bytes(user / "Test" / "AARDVARK.syx", made_up_cart("AARDV")); // ahead of MADE UP in its folder
        c.open(PageId::Stage); pump(40);
        check(at_top && kind() == StageKind::PluginCarts && std::string(ui.carts_folder.data()) == "User/Test" && ui.carts_cursor == 1,
              "carts shell: back to Stage on CARTS, it opens on the cart loaded last, MADE UP in User/Test, row 2 behind a cart added ahead of it ("
              + std::string(ui.carts_folder.data()) + ", row " + std::to_string(ui.carts_cursor + 1) + ")");
        const auto again = rack.carts(0);
        bool later = false;
        for (const auto& p : again.list) later = later || (p.name == "LATER" && p.folder == "User");
        check(later, "carts shell: a cart put on the card while CARTS was away is listed on coming back");
    }
    { // A frozen track asks first, as a PRESETS pick does, and loads nothing.
        c.prints.freeze[0].state = FreezeState::Frozen;
        ui.notice[0] = 0;
        press(SurfaceButton::WheelPush); // MADE UP again
        pump(60);
        check(ui.ask == UiState::Ask::Unfreeze && std::string(ui.notice).rfind("Loaded", 0) != 0,
              "carts shell: on a frozen track, push on a cart asks to unfreeze first and loads nothing (" + std::string(ui.notice) + ")");
        ui.ask = UiState::Ask::None;
        c.prints.freeze[0].state = FreezeState::None;
    }
    { // A cart whose voice 1 has no name still changes what plays: the project is marked for Autosave.
        auto blank = made_up_cart("BLANK");
        std::fill(blank.begin() + 6 + 118, blank.begin() + 6 + 128, uint8_t(' '));
        unsigned sum = 0;
        for (size_t i = 6; i < 6 + 4096; ++i) sum += blank[i];
        blank[4102] = uint8_t((128 - (sum & 127)) & 127);
        write_bytes(user / "BLANK.syx", blank);
        rack.refresh_carts(0);
        pump(40);
        int at = -1;
        for (const auto& p : rack.carts(0).list) if (p.name == "BLANK") at = p.index;
        c.dirty = false;
        ui.notice[0] = 0;
        rack.load_cart(0, at);
        for (unsigned n = 0; n < 600 && std::string(ui.notice) != "Loaded BLANK"; ++n) pump(1);
        check(at >= 0 && std::string(ui.notice) == "Loaded BLANK" && c.dirty && std::string(shell->project().plugins[0].preset).empty(),
              "carts shell: a cart whose voice 1 has no name marks the project for Autosave, no name playing (" + std::string(ui.notice) + ")");
    }
    { // Left on CARTS's place on a plug-in that takes none: Stage shows PRESETS, and the list sent with it is PRESETS'.
        ui.track = 1;
        ui.stage_group[1] = 1; ui.stage_sub[1] = 1; // B2's second page, CARTS on Dexed
        pump(40);
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, now);
        const auto& t = snap->project.tracks[1];
        const auto shown = stage_page_now(snap->ui, t, stage_skip(snap->project, snap->ui, t)).kind;
        check(shown == StageKind::PluginSound && !snap->presets.list.empty() && snap->carts.list.empty(),
              "carts shell: CARTS's place on a plug-in that takes none shows PRESETS, with PRESETS' list (" + std::to_string(snap->presets.list.size()) + " rows)");
        ui.track = 0;
    }
    shell.reset();
    fs::remove_all(user, e);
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
    const bool carts_only = std::getenv("MELODEE_CARTS_ONLY") != nullptr; // CARTS's parts alone, for its breaks
    if (!carts_only) {
        for (int n = 3; n < argc; ++n) one_plugin(card, argv[n], unsigned(n));
        shell_part(card, argv[argc - 1]);
    }
    // Found OS 0.10.44: CARTS on each plug-in that takes carts, and through the shell beside the last plug-in given.
    for (int n = 3; n < argc; ++n) {
        carts_part(card, argv[n]);
        Rig probe(card, argv[n], "cq-");
        if (probe.open() && !probe.rack->carts(0).list.empty() && n != argc - 1) carts_shell(card, argv[n], argv[argc - 1]);
    }
    std::printf("preset check: %d failed\n", failures);
    return failures ? 1 : 0;
}

} // namespace melodee
