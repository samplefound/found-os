// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-template-check: Found OS 0.10.32, the track template, the instrument swap and the stems for Logic (Worn PK,
// 2026-12-11: "Yes, all three"), through the shell as a hand presses it, onto a project store in a folder of its own.
// A new project's START: tracks 1 to 14 his Live 3 and Logic template, named and empty, 15 and 16 free; the header's
// tag names an empty template track; its pad opens the track types on the type it is for (Drum, Sample, Keygroup), a
// free track on the last one made; a type made keeps the template's name; the file keeps the template (TPLT) and an
// older file has none. Clear Track leaves a template track named and empty, its notes gone, one undo; on an older
// project as before, its name gone. A plug-in track's picker: B3 KEYGROUP (not on a keygroup's), the track a keygroup
// with its notes, name, layout and strip, the Samples browser open on it, CANCEL there before an instrument loads the
// plug-in back; undo and redo; the browser's SHIFT + B2 PLUG-IN on a keygroup track. The Export wheel: STEMS first,
// then the 24 and 16-bit mixdowns and the MPC 3 project, nothing else, stopping at both ends. The stems' folder name, and
// a stem written at 24 bits with its peak past full scale reported. Found OS after 1.0.1: a song's STEMS export, whole, with a
// kit's pad sent to a submix in the kit's own file. Run by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/sample_data.h"
#include "melodee/model/project_file.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/shell/instrument_swap.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/project_kits.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/shell/stem_buses.h"
#include "melodee/shell/stem_writer.h"
#include "melodee/shell/stems_name.h"
#include "melodee/shell/track_copy.h"
#include "melodee/shell/track_template.h"
#include "melodee/shell/usage_log.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/screen.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;
using B = SurfaceButton;

class TemplateCheck {
public:
    unsigned run() {
        start();
        power_on();
        pump();
        settle();
        auto& c = shell->context();
        auto& ui = shell->ui();

        // START: the template's tracks, named and empty.
        c.ask_new_project();
        tap(B::TopRight); // the question's NEW: the sheet
        expect(ui.page == PageId::NewProject, "NEW: the new project sheet (page " + page() + ")");
        tap(B::TopRight); // START
        pump();
        settle();
        expect(c.project.templated, "START: the project made from the template");
        bool named = true, empty = true;
        for (unsigned t = 0; t < template_tracks; ++t) {
            named &= !std::strcmp(c.project.tracks[t].name, track_template[t].name) && c.project.tracks[t].named;
            empty &= !c.project.tracks[t].used();
        }
        expect(named, "START: tracks 1 to 14 named as the template, Acoustic Drums to Vox");
        expect(empty && !c.project.tracks[14].used() && !c.project.tracks[15].used(), "START: every track empty");
        expect(!c.project.tracks[14].name[0] && !c.project.tracks[15].name[0], "START: tracks 15 and 16 free, no name");
        expect(!std::strcmp(c.project.tracks[2].name, "Accent Percussion") && !std::strcmp(c.project.tracks[13].name, "Vox"),
               "START: track 3 Accent Percussion, track 14 Vox");
        expect(tag(4) == "Piano" && tag(14) == "Empty", "the header's tag: empty track 5 Piano, empty track 15 Empty (" + tag(4) + ", " + tag(14) + ")");

        // An empty template track's pad: the types on the one it is for; a free track's on the last made.
        const struct { unsigned track; NewType type; } opens[] {{0, NewType::Drum}, {3, NewType::Sample}, {4, NewType::Keygroup},
                                                                {12, NewType::Keygroup}, {13, NewType::Sample}, {1, NewType::Drum}};
        for (const auto& o : opens) {
            c.open(PageId::Overview);
            c.select_track(o.track);
            tap(B::WheelPush);
            expect(ui.page == PageId::Stage && ui.new_for == int8_t(o.track) && !ui.new_sources && ui.new_pick == uint8_t(o.type),
                   "track " + std::to_string(o.track + 1) + "'s types open on " + std::to_string(unsigned(o.type)) + " (on " + std::to_string(ui.new_pick) + ")");
        }
        c.open(PageId::Overview);
        c.select_track(4);
        tap(B::WheelPush);
        tap(B::WheelPush); // Keygroup: made at once
        expect(c.project.tracks[4].engine == EngineKind::Keygroup && !std::strcmp(c.project.tracks[4].name, "Piano"),
               "track 5 made a keygroup: still Piano (" + std::string(c.project.tracks[4].name) + ")");
        c.open(PageId::Overview);
        c.select_track(0);
        tap(B::WheelPush);
        tap(B::WheelPush); // Drum: its sources
        ui.new_pick = 1;   // Empty
        tap(B::WheelPush);
        expect(c.project.tracks[0].drum_kit() && !std::strcmp(c.project.tracks[0].name, "Acoustic Drums"), "track 1 made an empty kit: still Acoustic Drums");
        c.open(PageId::Overview);
        c.select_track(14);
        tap(B::WheelPush);
        expect(ui.page == PageId::Stage && ui.new_for == 14, "track 15, free: its types, as before");
        c.open(PageId::Overview);

        // The file keeps the template; an older one has none.
        {
            auto bank = std::make_unique<PatternBank>();
            auto back = std::make_unique<Project>();
            const auto bytes = save_project(c.project, c.patterns);
            expect(load_project(bytes, *back, *bank).empty() && back->templated, "saved and opened: still from the template (TPLT)");
            expect(!std::strcmp(back->tracks[8].name, "Synth Arp") && back->tracks[8].named && !back->tracks[8].used(),
                   "saved and opened: empty track 9 still Synth Arp");
            auto older = std::make_unique<Project>();
            auto older_bank = std::make_unique<PatternBank>();
            starting_project(*older, *older_bank);
            const auto old_bytes = save_project(*older, *older_bank);
            auto read = std::make_unique<Project>();
            expect(load_project(old_bytes, *read, *bank).empty() && !read->templated, "a project from before: not from the template");
        }

        // Clear Track: named and empty again, one undo.
        {
            Event e;
            e.tick = 0; e.key = 60; e.velocity = 100;
            c.patterns.at[4][0].add(e);
            clear_track(c, 4);
            const auto& tr = c.project.tracks[4];
            expect(!tr.used() && !std::strcmp(tr.name, "Piano") && tr.named && c.patterns.at[4][0].events.empty(),
                   "Clear Track on track 5: empty, its note gone, still Piano");
            c.undo();
            expect(c.project.tracks[4].engine == EngineKind::Keygroup && c.patterns.at[4][0].events.size() == 1, "undo: the keygroup and its note back");
            const bool was = c.project.templated;
            c.project.templated = false;
            clear_track(c, 4);
            expect(!c.project.tracks[4].used() && !c.project.tracks[4].name[0], "Clear Track on a project from before: its name gone, as before");
            c.undo();
            c.project.templated = was;
        }

        // The swap: a plug-in track to a keygroup from the picker's B3, its notes, name, layout and strip kept.
        {
            const unsigned t = 6; // Synth Keys
            auto& tr = c.project.tracks[t];
            tr.engine = EngineKind::Plugin;
            tr.plugin = 0;
            tr.layout = PadLayout::Render;
            tr.mix.level = 77;
            Event e;
            e.tick = 96; e.key = 64; e.velocity = 90;
            c.patterns.at[t][0].add(e);
            c.select_track(t);
            ui.plugin_target = UiState::PluginTarget::Instrument;
            c.open(PageId::Plugins);
            std::array<std::string, 3> keys;
            drawn(keys);
            expect(keys[2] == "KEYGROUP", "a plug-in track's picker: B3 KEYGROUP (" + keys[2] + ")");
            const size_t edits = c.edits.size();
            tap(B::TopRight);
            const auto& now_tr = c.project.tracks[t];
            expect(now_tr.engine == EngineKind::Keygroup && ui.page == PageId::Samples, "B3 KEYGROUP: a keygroup track, the Samples browser open (page " + page() + ")");
            expect(c.patterns.at[t][0].events.size() == 1 && c.patterns.at[t][0].events[0].key == 64, "the swap keeps its notes");
            expect(!std::strcmp(now_tr.name, "Synth Keys") && now_tr.layout == PadLayout::Render && now_tr.mix.level == 77,
                   "the swap keeps its name, layout and strip");
            expect(c.edits.size() == edits + 1, "the swap: one undo step");
            samples_cancel(c);
            expect(c.project.tracks[t].engine == EngineKind::Plugin && c.patterns.at[t][0].events.size() == 1,
                   "CANCEL in the browser before an instrument: the plug-in back, its notes too");
            c.open(PageId::Plugins);
            tap(B::TopRight);
            expect(c.project.tracks[t].engine == EngineKind::Keygroup, "B3 KEYGROUP again");
            c.undo();
            expect(c.project.tracks[t].engine == EngineKind::Plugin && c.project.tracks[t].layout == PadLayout::Render, "undo: the plug-in track back");
            c.redo();
            expect(c.project.tracks[t].engine == EngineKind::Keygroup && c.patterns.at[t][0].events.size() == 1, "redo: the keygroup again, its notes");
            // A keygroup's picker has no KEYGROUP; its Samples browser has SHIFT + B2 PLUG-IN.
            c.open(PageId::Plugins);
            drawn(keys);
            expect(keys[2].empty(), "a keygroup track's picker: no B3 (" + keys[2] + ")");
            c.open(PageId::Samples);
            button(B::Shift, true);
            drawn(keys);
            button(B::Shift, false);
            expect(keys[1] == "PLUG-IN", "a keygroup's Samples browser, SHIFT held: B2 PLUG-IN (" + keys[1] + ")");
            c.open(PageId::Overview);
        }

        // The Export wheel: the four, the stems first, stopping at both ends.
        {
            expect(UiState {}.export_kind == export_kinds::stems, "the wheel starts on STEMS");
            uint8_t k = export_kinds::stems;
            std::vector<uint8_t> walked {k};
            for (int n = 0; n < 5; ++n) walked.push_back(k = export_kinds::step(k, 1));
            expect(walked == std::vector<uint8_t> {export_kinds::stems, export_kinds::mix24, export_kinds::mix16, export_kinds::mpc3,
                                                   export_kinds::mpc3, export_kinds::mpc3}, "the wheel: STEMS, 24-bit, 16-bit, MPC 3, then stops");
            expect(export_kinds::step(export_kinds::mpc3, -9) == export_kinds::stems, "turned back: stops on STEMS");
            bool none = true;
            for (uint8_t kind : export_kinds::offered) none &= kind != export_kinds::midi && kind != export_kinds::live && kind != export_kinds::mix32;
            expect(none && export_kinds::step(export_kinds::midi, 0) == export_kinds::stems, "no MIDI file, Live Set or 32-bit float offered");
        }

        // The stems' folder and files.
        {
            expect(stems_folder_name("Paper Boat", 900, 39) == "Paper Boat-90bpm", "the folder: Paper Boat-90bpm (" + stems_folder_name("Paper Boat", 900, 39) + ")");
            expect(stems_folder_name("Song", 925, 39) == "Song-92.5bpm", "a tempo with a tenth: Song-92.5bpm");
            const auto long_one = stems_folder_name(std::string(60, 'x'), 1100, 39);
            expect(long_one.size() == 39 && long_one.substr(long_one.size() - 7) == "-110bpm", "a long name shortened, the tempo kept (" + long_one + ")");
            const fs::path a = folder / "01 Acoustic Drums.wav", m = folder / "Mix.wav";
            StemWriter writer;
            expect(writer.open({a.string(), m.string()}, 44100, 24), "the stem writer opens two files at 24 bits");
            std::vector<float> frames(2 * 4410);
            for (size_t i = 0; i < frames.size(); ++i) frames[i] = i == 100 ? 1.25f : 0.25f; // one sample past full scale
            writer.add(0, frames.data(), 4410);
            writer.add(1, frames.data(), 4410);
            writer.flush();
            for (int n = 0; n < 2000 && !writer.done(); ++n) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            std::vector<float> loudest;
            expect(writer.close(&loudest) && loudest.size() == 2 && loudest[0] > 1.0f, "closed: the stem's peak past full scale reported");
            WavReader reader;
            const auto why = reader.open(a.string());
            const auto layout = reader.layout();
            expect(why.empty() && layout.bits == 24 && !layout.floating && layout.rate == 44100 && layout.channels == 2 && reader.frames() == 4410,
                   "the stem: 24-bit integer, 44.1 kHz, stereo, every frame (" + std::to_string(layout.bits) + " bits)");
        }

        stems_hold_every_pad();

        std::printf("MELODEE_TEMPLATE_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    // Found OS after 1.0.1: a song exported as STEMS through mixdown(), its files read back. A kit's pad sent to a submix is in
    // the kit's own file, since no submix file is written: the same files, to the last bit, as with the pad left in the kit.
    void stems_hold_every_pad() {
        const fs::path card = folder / "Card";
        std::error_code error;
        fs::create_directories(card, error);
        setenv("MELODEE_SAMPLES", card.c_str(), 1);
        auto library = std::make_unique<SampleLibrary>(host);
        shell->set_library(library.get());
        library->list_for_check();
        SampleData tone;
        tone.frames = 8820;
        for (unsigned n = 0; n < tone.frames; ++n) tone.left.push_back(0.4f * std::sin(0.05f * float(n)));
        tone.right = tone.left;
        auto& c = shell->context();
        auto& p = c.project;
        auto take = [&](const std::string& name, unsigned out, bool clear_rest, const std::function<void()>& change = {}) {
            p = *std::make_unique<Project>();
            for (auto& track : c.patterns.at) for (auto& pattern : track) pattern = Pattern {};
            load_sound(p.tracks[0], EngineKind::Sampler, 0);
            std::snprintf(p.tracks[0].name, sizeof(p.tracks[0].name), "Acoustic Drums");
            std::snprintf(p.samples.edit(0).path, sizeof(SampleRef::path), "/card/Snare.wav");
            p.samples.edit(0).frames = tone.frames;
            for (unsigned pad = 0; pad < 2; ++pad) p.tracks[0].pads[pad].sample = 0;
            p.tracks[0].pads[1].out = uint8_t(out);
            for (unsigned n = 0; n < 2; ++n) {
                if (n == 0 && clear_rest) continue;
                Event e;
                e.tick = n * ticks_per_quarter; e.key = uint8_t(sampler_first_note + n); e.velocity = 100;
                c.patterns.at[0][0].add(e);
            }
            p.song.blocks_on = true;
            p.song.blocks[0] = SongBlock {};
            p.song.blocks[0].repeats = 1;
            p.song.block_count = 1;
            if (change) change();
            expect(c.lay_song(), name + ": the song lays out");
            shell->load_engine();
            host.offer_sample(0, &tone);
            for (int n = 0; n < 20; ++n) host.render(audio.data(), 128, 0.7f);
            const uint8_t kind = c.ui.export_kind;
            c.ui.export_kind = export_kinds::stems;
            c.mixdown(name);
            c.ui.export_kind = kind;
            for (unsigned n = 0; n < 40000 && c.ui.rendering; ++n) {
                host.render(audio.data(), 128, 0.7f);
                MidiOutEvent e;
                while (host.take_midi(e)) {}
                library->render_for_check();
                now += 3;
                shell->lights(*lights, now);
            }
            expect(!c.ui.rendering, name + ": the export ends (" + std::string(c.ui.notice) + ")");
            return card / "FoundOS" / "Stems" / stems_folder_name(name, p.tempo, 39);
        };
        auto files = [&](const fs::path& at) {
            std::string out;
            std::vector<std::string> names;
            for (const auto& entry : fs::directory_iterator(at, error)) names.push_back(entry.path().filename().string());
            std::sort(names.begin(), names.end());
            for (const auto& n : names) out += (out.empty() ? "" : ",") + n;
            return out;
        };
        auto loud = [](const fs::path& file) {
            SampleData data;
            float most = 0;
            if (read_wav(file.string(), data).empty()) for (float v : data.left) most = std::max(most, std::fabs(v));
            return most;
        };
        // The most two files part by, 1 when either can't be read or their lengths differ.
        auto apart = [](const fs::path& one, const fs::path& other) {
            SampleData a, b;
            if (!read_wav(one.string(), a).empty() || !read_wav(other.string(), b).empty()) return 1.0f;
            if (a.left.empty() || a.left.size() != b.left.size() || a.right.size() != b.right.size()) return 1.0f;
            float most = 0;
            for (size_t n = 0; n < a.left.size(); ++n) most = std::max(most, std::fabs(a.left[n] - b.left[n]));
            for (size_t n = 0; n < a.right.size(); ++n) most = std::max(most, std::fabs(a.right[n] - b.right[n]));
            return most;
        };
        const std::string drums = "01 Acoustic Drums.wav";
        // The host hasn't run in this check: what the steps above sent it is taken first, or it lands on the first song.
        for (int n = 0; n < 200; ++n) host.render(audio.data(), 128, 0.7f);
        const auto kept = take("Kept", 0, false), sent = take("Sent", 3, false), alone = take("Alone", 3, true);
        expect(files(sent) == drums + ",Mix.wav", "a pad on a submix: the track's file and Mix.wav, no submix file (" + files(sent) + ")");
        expect(loud(kept / drums) > 0.05f && apart(sent / drums, kept / drums) < 1e-5f,
               "a pad on a submix: the kit's stem the same as with the pad in the kit (apart by " + std::to_string(apart(sent / drums, kept / drums) * 1e6f) + " millionths)");
        expect(loud(alone / "Mix.wav") > 0.05f && loud(alone / drums) > 0.05f,
               "a kit heard only through a submix: in its stem as in Mix.wav (" + std::to_string(loud(alone / drums)) + ", " + std::to_string(loud(alone / "Mix.wav")) + ")");
        // A bus has a file however the song feeds it, and none when it doesn't (shell/stem_buses.h).
        auto& kit = p.tracks[0];
        const unsigned send_b = motion_pad_param(PadParam::SendB);
        auto lane = [&](unsigned at, unsigned param, int value) {
            MotionPoint m;
            m.param = uint8_t(param); m.pad = is_pad_lane(param) ? 1 : 0; m.value = int16_t(value);
            c.patterns.at[0][at].write_motion(m);
        };
        const struct { const char* name; const char* bus; std::function<void()> change; } feeds[] {
            {"Pad send", "17 Bus A.wav", [&] { kit.pads[1].sends[0] = 60; }},
            {"Submix send", "19 Bus C.wav", [&] { kit.pads[1].out = 3; p.subs[2].mix.sends[2] = 60; }},
            {"Send lane", "20 Bus D.wav", [&] { lane(0, motion_send(3), 60); }},
            {"Pad lane", "18 Bus B.wav", [&] { lane(0, send_b, 60); }},
        };
        for (const auto& f : feeds) {
            const auto at = take(f.name, 0, false, f.change);
            expect(files(at) == drums + "," + f.bus + ",Mix.wav", std::string(f.name) + ": its bus has a file (" + files(at) + ")");
            expect(loud(at / f.bus) > 0.02f, std::string(f.name) + ": the bus is heard in it (" + std::to_string(loud(at / f.bus)) + ")");
        }
        take("No send", 0, false);
        expect(stem_buses(p, c.patterns) == 0, "no send: no bus");
        p.subs[2].mix.sends[0] = 60;
        expect(stem_buses(p, c.patterns) == 0, "a submix nothing plays into: no bus");
        kit.mix.out = out_sub(2);
        expect(stem_buses(p, c.patterns) == 1, "a track into that submix: its bus");
        kit.mix.out = out_master;
        kit.pads[5].sends[1] = 60;
        expect(stem_buses(p, c.patterns) == 0, "an empty pad's send: no bus");
        lane(7, motion_send(1), 60);
        expect(stem_buses(p, c.patterns) == 0, "a send lane in a sequence the song doesn't play: no bus");
        p.modulators[0].kind = ModKind::Lfo;
        p.modulators[0].targets[0] = ModTarget {0, uint8_t(motion_send(1)), 0, 50, 0, 100, 0};
        expect(stem_buses(p, c.patterns) == 2, "an LFO on a send: its bus");
        kit.mix.sends[3] = 1;
        expect(stem_buses(p, c.patterns) == 10, "a track's own send: its bus, as before");
        auto keys = std::make_unique<Project>();
        load_sound(keys->tracks[4], EngineKind::Keygroup, 0);
        keys->tracks[4].pads[0].sample = 0;
        keys->tracks[4].pads[0].sends[0] = 50;
        expect(stem_buses(*keys, c.patterns) == 1, "a keygroup's sound with a send of its own, from a file: its bus");
        shell->set_library(nullptr);
        host.offer_sample(0, nullptr);
        host.render(audio.data(), 128, 0.7f);
        unsetenv("MELODEE_SAMPLES");
    }

    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds it, so the shell goes first
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    fs::path folder, root;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    void start() {
        folder = fs::temp_directory_path() / ("found-os-template-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        root = folder / "Projects";
        fs::create_directories(root, error);
        fs::create_directories(folder / "sys", error);
        fs::create_directories(folder / "proc", error);
        setenv("MELODEE_PROJECTS", root.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
    }
    void power_on() {
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
        shell->start_on_overview();
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 24) std::printf("MELODEE_TEMPLATE_CHECK failed: %s\n", what.c_str());
    }
    std::string page() const { return usage_page_name(shell->ui().page); }
    std::string tag(unsigned t) {
        auto s = std::make_unique<Snapshot>();
        shell->snapshot(*s, now);
        return tag_of(*s, t).text.toStdString();
    }
    void pump() {
        for (int n = 0; n < 40; ++n) {
            store->service(*platform);
            now += 1;
            shell->lights(*lights, now);
        }
    }
    void settle() {
        auto& c = shell->context();
        for (unsigned n = 0; n < 4000 && (c.ui.loading || c.reloading.pack); ++n) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            now += 3;
            c.now = now;
            c.reload_tick();
            shell->lights(*lights, now);
        }
    }
    void button(B b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
        shell->lights(*lights, now);
    }
    void tap(B b) { button(b, true); button(b, false); }
    // The B keys as the page draws them, through the controls audit.
    void drawn(std::array<std::string, 3>& keys) {
        auto s = std::make_unique<Snapshot>();
        shell->snapshot(*s, now);
        ui::ControlsSeen seen;
        ui::audit_controls(&seen);
        juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
        juce::Graphics g(image);
        ui::use_palette(s->ui.settings.palette);
        ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : s->ui.settings.font);
        ui::Paint p(g);
        g.fillAll(ui::colour::bg);
        page_spec(s->ui.page).draw(p, *s);
        ui::audit_controls(nullptr);
        for (size_t k = 0; k < 3; ++k) keys[k] = seen.keys[k].toStdString();
    }
};

} // namespace

int template_check() {
    auto check = std::make_unique<TemplateCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
