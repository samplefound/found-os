// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-kit-check: Found OS 0.9.1's kits through the shell, as a hand plays them (Worn PK, 2026-11-28: "We created
// Drum and Sample tracks so Drum should default to only loading XPM kits ... Sample will be used for building out
// banks of samples"; "your understandings are correct for all 4"; of the kit's Stage, "I trust you to clean this up").
// A kit's kind (Drum or Sample) is saved with it and an older project's kits open as Drum, or Sample on a track named
// SAMPLE; a whole track's copy carries it. A Drum track's browser lists only kits and folders, and one push on a kit
// loads it whole (every pad, its pad note map) as one undo, no sheet; a Sample track's lists no kits and keeps the
// bank files. The kit's Stage: B1 TRIM, LAYERS; B2 the keygroup's TUNE, AMP ENV, FILTER, FILT ENV; B3 PLAYBACK, MIX,
// SENDS, FX (a Sample track's FOLLOW after PLAYBACK), FX the track's effects as a keygroup's; COLOR, CLOUD and KIT
// FILT reached by nothing, and what an older project held there no longer sounding. A pad pressed while SAMPLE is
// held sounds and becomes the last pad, and on Step Edit and Roll is picked unheard. PAD FX held on a Generate kit:
// the punch-ins fill the screen below the header. Everything it writes is in a folder of its own ($MELODEE_SAMPLES,
// $MELODEE_PROJECTS); every kit it loads it writes there, two pads each: no kit from any pack. Run by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/engine/sampler.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/mpc3_export.h"
#include "melodee/shell/mpc_program.h"
#include "melodee/shell/mpc_project.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/shell/stage_map.h"
#include "melodee/shell/track_copy.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/app.h"
#include "runtime/screen.h"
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
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;

class KitCheck {
public:
    unsigned run() {
        start();
        kinds_in_files();
        stage_by_kind();
        held_sample();
        browsers();
        converted_kit_preview();
        big_folder_programs();
        loaded_kit_settings();
        held_punch_sheet();
        simult_kit();
        std::printf("MELODEE_KIT_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store;     // before the shell, which holds them, so the shell goes first
    std::unique_ptr<SampleLibrary> library;
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    SampleData tone;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    int64_t loudest = 0;
    uint64_t frame = 0;
    fs::path folder, samples, projects;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    // A folder of its own: its Samples the card's (the browser's top), its Projects the store's, and a platform that
    // finds no card. Track 1 a Drum kit of a tone on bank A, heard through Pad MIDI Out.
    void start() {
        folder = fs::temp_directory_path() / ("found-os-kit-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        samples = folder / "Samples";
        projects = folder / "Projects";
        for (const auto& f : {samples, projects, folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        setenv("MELODEE_SAMPLES", samples.c_str(), 1);
        setenv("MELODEE_PROJECTS", projects.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        library = std::make_unique<SampleLibrary>(host);
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->set_library(library.get());
        auto& project = shell->project();
        load_sound(project.tracks[0], EngineKind::Sampler, 0);
        project.tracks[0].set_name("KIT");
        std::snprintf(project.samples.edit(0).path, sizeof(SampleRef::path), "%s", (samples / "Tone.wav").c_str());
        project.samples.edit(0).frames = 44100;
        for (unsigned pad = 0; pad < 16; ++pad) project.tracks[0].pads[pad].sample = 0;
        // Track 2 a Sample kit of the same tone (the Stage walk), track 3 an empty Drum kit and track 4 a Sample kit (the
        // browsers), all before the engine loads them.
        load_sound(project.tracks[1], EngineKind::Sampler, 0);
        project.tracks[1].kit_kind = KitType::Sample;
        project.tracks[1].pads[0].sample = 0;
        load_sound(project.tracks[2], EngineKind::Sampler, 0);
        load_sound(project.tracks[3], EngineKind::Sampler, 0);
        project.tracks[3].kit_kind = KitType::Sample;
        shell->load_engine();
        tone.frames = 44100; tone.left.assign(tone.frames, 0.2f); tone.right.assign(tone.frames, 0.2f);
        expect(host.offer_sample(0, &tone), "the kit's tone offered");
        shell->context().select_track(0);
        shell->context().open(PageId::Stage);
        blocks(4);
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 24) std::printf("MELODEE_KIT_CHECK failed: %s\n", what.c_str());
    }
    // A block of the engine: how loud it played (the largest sample out) kept.
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            frame += 128;
            for (auto v : audio) loudest = std::max<int64_t>(loudest, std::abs(int64_t(v)));
            MidiOutEvent e;
            while (host.take_midi(e)) {}
        }
    }
    // The service threads' and the MIDI thread's passes: the browser lists, a kit loads and lands.
    void pump() {
        for (int n = 0; n < 40; ++n) {
            store->service(*platform);
            now += 1;
            shell->lights(*lights, now);
        }
    }
    void list() { library->list_for_check(); pump(); }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
    }
    void tap(SurfaceButton b) { button(b, true); button(b, false); }
    void pad(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
        now += 50;
        shell->surface(e, now);
    }
    StageKind stage_kind() {
        const auto& t = shell->context().track();
        return stage_page_now(shell->ui(), t, stage_skip(shell->project(), shell->ui(), t)).kind;
    }
    std::string stage_key() {
        const auto& t = shell->context().track();
        return stage_page_now(shell->ui(), t, stage_skip(shell->project(), shell->ui(), t)).key;
    }
    static std::string group_names(const StageGroups& g, unsigned b) {
        std::string out;
        for (unsigned k = 0; k < g.groups[b].count; ++k) out += (k ? "," : "") + std::string(g.groups[b].pages[k].key);
        return out;
    }
    static void write_text(const fs::path& path, const std::string& text) { std::ofstream(path, std::ios::binary) << text; }
    static void write_wav(const fs::path& path) {
        constexpr uint32_t frames = 4410;
        std::ofstream out(path, std::ios::binary);
        auto u32 = [&](uint32_t v) { for (int n = 0; n < 4; ++n) out.put(char((v >> (8 * n)) & 255)); };
        auto u16 = [&](uint16_t v) { out.put(char(v & 255)); out.put(char(v >> 8)); };
        out.write("RIFF", 4); u32(36 + frames * 2); out.write("WAVE", 4);
        out.write("fmt ", 4); u32(16); u16(1); u16(1); u32(44100); u32(44100 * 2); u16(2); u16(16);
        out.write("data", 4); u32(frames * 2);
        for (uint32_t n = 0; n < frames; ++n) u16(uint16_t(int16_t((n % 100) * 40 - 2000)));
    }
    // An MPC program as MPC writes one: a drum kit of three pads (A01 Kick, A02 Snare, B01 Clap) with the fit's pad note
    // map (the kick's note 40 on A01, A01's 36 on A05, the snare's 41 on A02, A02's 37 on A06), or a keygroup.
    static std::string program(const char* type, bool map) {
        std::string text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<MPCVObject>\n  <Version>\n    <File_Version>2.1</File_Version>\n"
                           "    <Application>MPC-V</Application>\n  </Version>\n  <Program type=\"" + std::string(type) + "\">\n"
                           "    <ProgramName>Check Kit</ProgramName>\n    <Instruments>\n";
        const std::pair<int, const char*> pads[] {{1, "Kick"}, {2, "Snare"}, {17, "Clap"}};
        for (const auto& [number, name] : pads)
            text += "      <Instrument number=\"" + std::to_string(number) + "\">\n        <Layers>\n          <Layer number=\"1\">\n"
                    "            <Active>True</Active>\n            <Volume>1.000000</Volume>\n            <SampleName>" + name + "</SampleName>\n"
                    "          </Layer>\n        </Layers>\n      </Instrument>\n";
        text += "    </Instruments>\n";
        if (map) {
            text += "    <PadNoteMap>\n";
            for (const auto& [pad, note] : fit())
                text += "      <PadNote number=\"" + std::to_string(pad + 1) + "\">\n        <Note>" + std::to_string(note) + "</Note>\n      </PadNote>\n";
            text += "    </PadNoteMap>\n";
        }
        return text + "  </Program>\n</MPCVObject>\n";
    }
    // Found OS 0.10.37: a kit with simult targets, as Drum Kit Vault's: A01 Kick and A02 Snare each play B01 Noise with
    // them (SimultTarget1 17), A03 Clap's first target past an empty one is A02, A04 Kick names itself.
    static std::string simult_program() {
        std::string text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<MPCVObject>\n  <Version>\n    <File_Version>2.1</File_Version>\n"
                           "    <Application>MPC-V</Application>\n  </Version>\n  <Program type=\"Drum\">\n"
                           "    <ProgramName>Vault</ProgramName>\n    <Instruments>\n";
        struct Pad { int number; const char* name; int first, second; };
        const Pad pads[] {{1, "Kick", 17, 0}, {2, "Snare", 17, 0}, {3, "Clap", 0, 2}, {4, "Kick", 4, 0}, {17, "Noise", 0, 0}};
        for (const auto& p : pads)
            text += "      <Instrument number=\"" + std::to_string(p.number) + "\">\n        <MuteGroup>0</MuteGroup>\n"
                    "        <SimultTarget1>" + std::to_string(p.first) + "</SimultTarget1>\n        <SimultTarget2>" + std::to_string(p.second) +
                    "</SimultTarget2>\n        <SimultTarget3>0</SimultTarget3>\n        <SimultTarget4>0</SimultTarget4>\n"
                    "        <Layers>\n          <Layer number=\"1\">\n            <Active>True</Active>\n            <Volume>1.000000</Volume>\n"
                    "            <SampleName>" + p.name + "</SampleName>\n          </Layer>\n        </Layers>\n      </Instrument>\n";
        return text + "    </Instruments>\n  </Program>\n</MPCVObject>\n";
    }
    static std::vector<std::pair<int, int>> fit() { return {{0, 40}, {4, 36}, {1, 41}, {5, 37}}; }
    static PadNotes fitted() {
        PadNotes map = chromatic_pad_notes();
        for (const auto& [pad, note] : fit()) map[size_t(pad)] = uint8_t(note);
        return map;
    }
    // A file with its KITK sections made ones it does not know, as a build from before them wrote it.
    static std::vector<uint8_t> without_kinds(std::vector<uint8_t> bytes) {
        for (size_t k = 8; k + 4 <= bytes.size(); ++k) if (!std::memcmp(bytes.data() + k, "KITK", 4)) bytes[k + 3] = 'Z';
        return bytes;
    }

    // The kind in the project's file: saved and loaded as it is; an older file's kits Drum, or Sample on a track named
    // SAMPLE; the kind wins over the name once saved; a whole track's copy and its undo carry it.
    void kinds_in_files() {
        auto saved = std::make_unique<Project>();
        auto patterns = std::make_unique<PatternBank>();
        const struct { const char* name; KitType kind; } kits[] {{"KIT", KitType::Drum}, {"LOOPS", KitType::Sample}, {"SAMPLE", KitType::Drum}, {"SAMPLE", KitType::Sample}};
        for (unsigned t = 0; t < 4; ++t) {
            load_sound(saved->tracks[t], EngineKind::Sampler, 0);
            saved->tracks[t].set_name(kits[t].name);
            saved->tracks[t].kit_kind = kits[t].kind;
        }
        load_sound(saved->tracks[4], EngineKind::Keygroup, 0);
        const auto bytes = save_project(*saved, *patterns);
        auto back = std::make_unique<Project>();
        auto back_patterns = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_patterns).empty(), "the project loads back");
        bool kept = true;
        for (unsigned t = 0; t < 4; ++t) kept &= back->tracks[t].kit_kind == kits[t].kind;
        expect(kept, "the kind saved and loaded: Drum, Sample, a Drum named SAMPLE, a Sample named SAMPLE");
        auto older = std::make_unique<Project>();
        expect(load_project(without_kinds(bytes), *older, *back_patterns).empty(), "an older build's file (no KITK) loads");
        expect(older->tracks[0].kit_kind == KitType::Drum && older->tracks[1].kit_kind == KitType::Drum, "an older project's kits open as Drum");
        expect(older->tracks[2].kit_kind == KitType::Sample && older->tracks[3].kit_kind == KitType::Sample,
               "an older project's kit on a track named SAMPLE opens as Sample");
        expect(older->tracks[4].engine == EngineKind::Keygroup && older->tracks[4].kit_kind == KitType::Drum, "a keygroup is no kit: no kind set");

        // Through the shell: the Sample card makes a Sample track, a whole track's copy carries its kind, undo takes it back.
        auto& c = shell->context();
        auto& ui = shell->ui();
        button(SurfaceButton::PadBank, true); pad(5, true); pad(5, false); button(SurfaceButton::PadBank, false);
        expect(ui.track == 5 && ui.page == PageId::Stage && !c.track().used(), "an empty track: the carousel");
        make_new_track(c, NewChoice::Sample);
        expect(c.track().engine == EngineKind::Sampler && c.track().kit_kind == KitType::Sample, "the Sample card: a Sample track");
        samples_cancel(c); // the Sample track made for its first sample: empty again
        c.select_track(5);
        c.load_sound(5, EngineKind::Sampler, 0);
        c.track().kit_kind = KitType::Sample;
        copy_track(c, 5, 6);
        expect(shell->project().tracks[6].sample_kit(), "a whole track's copy carries the kind");
        c.undo();
        expect(!shell->project().tracks[6].used(), "and its undo takes the track back");
        c.select_track(0);
    }

    // The kit's Stage by its kind, as the table holds it and as B1-B3 step through it; FX the track's effects, as a
    // keygroup's; the cut pages reached by nothing.
    void stage_by_kind() {
        const auto& drum = kit_stage_groups(KitType::Drum);
        const auto& sample = kit_stage_groups(KitType::Sample);
        expect(group_names(drum, 0) == "TRIM,LAYERS" && group_names(drum, 1) == "TUNE,AMP ENV,FILTER,FILT ENV"
                   && group_names(drum, 2) == "PLAYBACK,MIX,SENDS,FX",
               "a Drum track's Stage: " + group_names(drum, 0) + " / " + group_names(drum, 1) + " / " + group_names(drum, 2));
        expect(group_names(sample, 0) == "TRIM,LAYERS" && group_names(sample, 1) == "TUNE,AMP ENV,FILTER,FILT ENV"
                   && group_names(sample, 2) == "PLAYBACK,FOLLOW,MIX,SENDS,FX",
               "a Sample track's Stage: " + group_names(sample, 0) + " / " + group_names(sample, 1) + " / " + group_names(sample, 2));
        const auto& keys = stage_groups(EngineKind::Keygroup);
        bool same_b2 = keys.groups[1].count == drum.groups[1].count;
        for (unsigned k = 0; same_b2 && k < drum.groups[1].count; ++k)
            same_b2 = drum.groups[1].pages[k].kind == keys.groups[1].pages[k].kind && !std::strcmp(drum.groups[1].pages[k].key, keys.groups[1].pages[k].key);
        expect(same_b2, "a kit's B2 is the keygroup's B2, the same pages");
        expect(stage_find(drum, StageKind::Fx).found && stage_find(keys, StageKind::Fx).found
                   && drum.groups[2].pages[3].picture == StagePicture::Fx,
               "a kit's B3 FX is the same page a keygroup's B3 FX opens");
        bool cut = true;
        for (const auto* g : {&drum, &sample})
            for (auto kind : {StageKind::Colour, StageKind::Cloud, StageKind::KitFilter}) cut &= !stage_find(*g, kind).found;
        expect(cut && !stage_find(drum, StageKind::Follow).found, "no COLOR, CLOUD or KIT FILT on either; no FOLLOW on a Drum track");
        expect(!std::strcmp(stage_page_at(shell->project().tracks[0], 2, 0).key, "PLAYBACK") && drum.groups[2].pages[0].kind == StageKind::Play,
               "PLAY renamed PLAYBACK, the same page");

        // B1-B3 pressed round, on a Drum track and on a Sample track (Full shows every page).
        auto& c = shell->context();
        auto& ui = shell->ui();
        ui.settings.full_features = true;
        auto walk = [&](unsigned t) {
            c.select_track(t);
            c.open(PageId::Stage);
            stage_go(ui, 2, 0); // B3's first, so B1 opens its group's first page
            std::string seen;
            for (SurfaceButton b : {SurfaceButton::TopLeft, SurfaceButton::TopMiddle, SurfaceButton::TopRight}) {
                tap(b); // the group's first page, then its next
                seen += (seen.empty() ? "" : " / ") + stage_key();
                const unsigned count = stage_count(stage_groups(c.track()), stage_at(ui, c.track(), stage_skip(c.project, ui, c.track())).group);
                for (unsigned n = 1; n < count; ++n) { tap(b); seen += "," + stage_key(); }
            }
            return seen;
        };
        expect(walk(0) == "TRIM,LAYERS / TUNE,AMP ENV,FILTER,FILT ENV / PLAYBACK,MIX,SENDS,FX", "B1-B3 on a Drum track: " + walk(0));
        expect(walk(1) == "TRIM,LAYERS / TUNE,AMP ENV,FILTER,FILT ENV / PLAYBACK,FOLLOW,MIX,SENDS,FX", "B1-B3 on a Sample track: " + walk(1));
        // FX on a kit: Push opens TRACK FX on the track's chain, B1 BACK returns to Stage's FX.
        c.select_track(0);
        c.open(PageId::Stage);
        stage_go(ui, c.track(), StageKind::Fx);
        expect(stage_kind() == StageKind::Fx, "a Drum track's FX on Stage");
        tap(SurfaceButton::WheelPush);
        expect(ui.page == PageId::Rack && ui.fx_from_stage && ui.picker_open, "Push on an empty chain's plus: the picker on the kit's TRACK FX");
        tap(SurfaceButton::TopLeft);
        expect(ui.page == PageId::Stage && stage_kind() == StageKind::Fx, "backed out: Stage's FX again");
        // Nothing reaches the cut pages: a Drum track's CLOUD, KIT FILT and FOLLOW pages land on its Stage; a Sample
        // track keeps its FOLLOW.
        bool landed = true;
        for (PageId page : {PageId::CloudPage, PageId::FilterPage, PageId::FollowPage}) {
            c.open(page);
            landed &= ui.page == PageId::Stage && stage_kind() == StageKind::Trim;
        }
        expect(landed, "on a Drum track CLOUD, KIT FILT and FOLLOW's pages land on its Stage, TRIM");
        c.select_track(1);
        c.open(PageId::CloudPage);
        const bool cloud_gone = ui.page == PageId::Stage;
        c.open(PageId::FollowPage);
        expect(cloud_gone && ui.page == PageId::FollowPage, "on a Sample track CLOUD is gone, FOLLOW kept");
        c.select_track(0);
        c.open(PageId::Stage);
        ui.settings.full_features = false;
    }

    // SAMPLE held on a kit: a pad sounds and becomes the last pad (Worn PK, 2026-11-28: "I can't play the pad on that
    // screen"); on Step Edit and Roll it is picked unheard, as their editor's pad.
    void held_sample() {
        auto& c = shell->context();
        auto& ui = shell->ui();
        c.select_track(0);
        c.open(PageId::Stage);
        // A press while SAMPLE is held: the notes it sent the engine (Capture's ring, which every note played goes
        // through) and how loud the engine played meanwhile.
        struct Heard { std::vector<int> keys; int64_t loudest = 0; };
        auto press = [&](unsigned p) {
            Heard out;
            blocks(400); // what played before has died away (the tone runs a second)
            auto& ring = *c.capture_ring;
            const uint32_t before = ring.written;
            button(SurfaceButton::Sample, true);
            now += 400; // the sheet shows
            loudest = 0;
            pad(p, true);
            blocks(16);
            for (uint32_t n = ring.written - before; n > 0; --n) out.keys.push_back(int(ring.newest(n - 1).key));
            out.loudest = loudest;
            pad(p, false);
            blocks(4);
            button(SurfaceButton::Sample, false);
            return out;
        };
        auto heard = press(5);
        expect(c.track().last_pad == 5 && heard.keys == std::vector<int> {int(sampler_first_note) + 5} && heard.loudest > 0,
               "SAMPLE held: A06 sounds (" + std::to_string(heard.keys.size()) + " notes, peak " + std::to_string(heard.loudest) + ") and is the last pad");
        expect(ui.page == PageId::Stage, "and letting go of SAMPLE opens no page");
        for (PageId page : {PageId::StepEdit, PageId::Roll}) {
            c.open(page);
            const unsigned p = page == PageId::StepEdit ? 7 : 9;
            heard = press(p);
            expect(c.track().last_pad == p && heard.keys.empty() && heard.loudest == 0, std::string(page == PageId::StepEdit ? "Step Edit" : "Roll")
                   + ": SAMPLE held, the pad picked unheard (" + std::to_string(heard.keys.size()) + " notes, peak " + std::to_string(heard.loudest) + ")");
        }
        c.open(PageId::Stage);
    }

    // The browser: a Drum track's lists only kits and folders, and one push on a kit loads it whole, its map with it, as
    // one undo, no sheet; a Sample track's lists no kits, and its bank files.
    void browsers() {
        write_text(samples / "Kit.xpm", program("Drum", true));
        write_text(samples / "Keys.xpm", program("Keygroup", false));
        for (const char* name : {"Kick", "Snare", "Clap", "Loop"}) write_wav(samples / (std::string(name) + ".wav"));
        write_text(samples / "Breaks.mldb", "MLDBANK1");
        std::error_code error;
        fs::create_directories(samples / "One Shots", error);
        auto& c = shell->context();
        auto& ui = shell->ui();
        auto& project = shell->project();
        auto names = [&] {
            std::string out;
            for (const auto& f : library->files()) out += (out.empty() ? "" : ",") + f.name;
            return out;
        };
        c.select_track(2);
        c.open(PageId::Samples);
        list();
        bool only = !library->files().empty();
        int kit_row = -1;
        for (size_t n = 0; n < library->files().size(); ++n) {
            const auto& f = library->files()[n];
            only &= f.kit || f.folder;
            if (f.kit) kit_row = int(n);
        }
        expect(library->filter() == BrowseFilter::Kits, "a Drum track's browser filters for kits");
        expect(only && names() == "STARRED,RECENT,KIT,ONE SHOTS", "a Drum track's browser: kits and folders alone (" + names() + ")");
        if (kit_row < 0) return;
        const size_t depth = c.edits.size();
        ui.files_cursor = uint16_t(kit_row);
        tap(SurfaceButton::WheelPush);
        pump();
        const auto& t = project.tracks[2];
        expect(t.pads[0].used() && t.pads[1].used() && t.pads[16].used(), "one push loads the kit whole: A01, A02 and B01");
        expect(t.pad_notes == fitted(), "with its pad note map");
        expect(c.edits.size() == depth + 1 && c.edits.latest() && c.edits.latest()->what == "Load kit Kit",
               "as one undo (" + std::string(c.edits.latest() ? c.edits.latest()->what : "none") + ")");
        expect(ui.page == PageId::Samples && !ui.sheet_open && t.drum_kit(), "no sheet, the browser still open, a Drum track still");
        c.undo();
        expect(!t.pads[0].used() && !t.pads[16].used() && t.pad_notes == chromatic_pad_notes(), "undo: the kit as it was, its map too");
        c.redo();
        expect(t.pads[16].used() && t.pad_notes == fitted(), "redo: loaded again");

        // A Sample track: no kits, the samples, the bank file and the instrument; a bank there, none on a Drum track.
        c.select_track(3);
        c.open(PageId::Samples);
        list();
        bool kits = false;
        for (const auto& f : library->files()) kits |= f.kit;
        expect(library->filter() == BrowseFilter::NoKits && !kits, "a Sample track's browser lists no kits (" + names() + ")");
        expect(names() == "STARRED,RECENT,KEYS,ONE SHOTS,BREAKS,CLAP,KICK,LOOP,SNARE", "its samples, its bank file and the instrument (" + names() + ")");
        c.select_track(2); // the track changed on the browser: it lists for that one
        list();
        expect(library->filter() == BrowseFilter::Kits && names() == "STARRED,RECENT,KIT,ONE SHOTS", "back on the Drum track: kits again (" + names() + ")");
        c.load_bank_file((samples / "Breaks.mldb").string(), "BREAKS");
        expect(std::string(ui.notice) == "Load Bank: Sample tracks", "a Drum track loads no bank (" + std::string(ui.notice) + ")");
        // LAYERS' LOAD on a Drum track is for a sample (kits keep every sampling option): its browser lists samples then.
        c.open(PageId::Stage);
        stage_go(ui, c.track(), StageKind::Layers);
        c.layer_load();
        list();
        expect(ui.page == PageId::Samples && library->filter() == BrowseFilter::NoKits && names().find("LOOP") != std::string::npos,
               "LAYERS' LOAD on a Drum track lists samples (" + names() + ")");
        c.back();
    }

    // Found OS 0.10.11: a kit made from an MPC 3 track (xtd2xpm.py: Kit.xpm beside Kit.xtd) plays the track's preview,
    // "[Previews]/Kit.xtd.wav", as Akai's MPC 3 packs name it; one named for the program file still comes first.
    void converted_kit_preview() {
        const fs::path pack = samples / "MPC 3 Pack";
        std::error_code error;
        fs::create_directories(pack / "[Previews]", error);
        fs::create_directories(pack / "Kit_[TrackData]", error);
        write_text(pack / "Kit.xpm", program("Drum", true));
        write_wav(pack / "[Previews]" / "Kit.xtd.wav");
        const std::string kit = (pack / "Kit.xpm").string();
        expect(program_preview(kit) == (pack / "[Previews]" / "Kit.xtd.wav").string(),
               "a converted kit finds its .xtd's preview (" + program_preview(kit) + ")");
        write_wav(pack / "[Previews]" / "Kit.xpm.wav");
        expect(program_preview(kit) == (pack / "[Previews]" / "Kit.xpm.wav").string(),
               "a preview named for the program file comes first (" + program_preview(kit) + ")");
        fs::remove_all(pack, error);
    }

    // Found OS 0.10.12: a folder of more entries than the browser keeps still lists every kit and instrument in it. A
    // pack of 5,000 loose samples, 20 kits and 10 keygroup programs, in whatever order the disk gives them (the card's
    // Keygroups and The Vault 2.0 hid 110 and 268 programs when reading stopped at 4,000 entries).
    void big_folder_programs() {
        const fs::path pack = samples / "Big Pack";
        std::error_code error;
        fs::create_directories(pack, error);
        char name[32];
        for (unsigned n = 0; n < 5000; ++n) { std::snprintf(name, sizeof(name), "Hit %04u.wav", n); write_text(pack / name, "RIFF"); }
        for (unsigned n = 0; n < 20; ++n) { std::snprintf(name, sizeof(name), "Kit %02u.xpm", n); write_text(pack / name, program("Drum", true)); }
        for (unsigned n = 0; n < 10; ++n) { std::snprintf(name, sizeof(name), "Keys %02u.xpm", n); write_text(pack / name, program("Keygroup", false)); }
        auto count = [](const std::vector<SampleFile>& rows, bool SampleFile::*what) {
            return unsigned(std::count_if(rows.begin(), rows.end(), [&](const SampleFile& f) { return f.*what; }));
        };
        const auto began = std::chrono::steady_clock::now();
        const auto all = folder_listing(pack.string(), BrowseFilter::All);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count();
        expect(count(all, &SampleFile::kit) == 20 && count(all, &SampleFile::instrument) == 10,
               "a 5,030-entry folder lists all 20 kits and 10 instruments (" + std::to_string(count(all, &SampleFile::kit)) + ", " +
                   std::to_string(count(all, &SampleFile::instrument)) + ")");
        expect(all.size() == 4000 && all.front().kit, "the list kept at 4,000 rows, kits first (" + std::to_string(all.size()) + ")");
        const auto kits = folder_listing(pack.string(), BrowseFilter::Kits);
        expect(kits.size() == 20 && count(kits, &SampleFile::kit) == 20, "a Drum track's browser there: the 20 kits (" + std::to_string(kits.size()) + ")");
        const auto no_kits = folder_listing(pack.string(), BrowseFilter::NoKits);
        expect(count(no_kits, &SampleFile::instrument) == 10 && count(no_kits, &SampleFile::kit) == 0,
               "a Sample track's browser there: the 10 instruments, no kits");
        std::printf("MELODEE_KIT_CHECK big folder listed in %lld ms\n", (long long)ms);
        fs::remove_all(pack, error);
    }

    // What an older project held on pages the kit's Stage no longer has stops sounding at load: every pad's Cloud
    // off, the kit filter open, Follow off on a Drum track (a Sample track keeps it); a kit loaded whole the same.
    void loaded_kit_settings() {
        auto saved = std::make_unique<Project>();
        auto patterns = std::make_unique<PatternBank>();
        for (unsigned t = 0; t < 2; ++t) {
            auto& tr = saved->tracks[t];
            load_sound(tr, EngineKind::Sampler, 0);
            tr.set_name(t ? "SAMPLE" : "KIT");
            tr.pads[0].sample = 0; tr.pads[0].cloud = true; tr.pads[3].sample = 0; tr.pads[3].cloud = true;
            tr.params[sampler::Filter] = 40; tr.params[sampler::Resonance] = 70; tr.params[sampler::FilterType] = 2;
            tr.params[sampler::Follow] = 1;
        }
        std::snprintf(saved->samples.edit(0).path, sizeof(SampleRef::path), "/media/card/Samples/Tone.wav");
        auto older = std::make_unique<Project>();
        expect(load_project(without_kinds(save_project(*saved, *patterns)), *older, *patterns).empty(), "the older project loads");
        const auto& info = engine_info(EngineKind::Sampler);
        auto open_filter = [&](const Track& t) {
            return t.params[sampler::Filter] == info.params[sampler::Filter].initial && t.params[sampler::Resonance] == info.params[sampler::Resonance].initial
                && t.params[sampler::FilterType] == info.params[sampler::FilterType].initial;
        };
        auto no_cloud = [](const Track& t) { return std::none_of(t.pads.begin(), t.pads.end(), [](const PadSound& p) { return p.cloud; }); };
        const auto& drum = older->tracks[0];
        const auto& sample = older->tracks[1];
        expect(no_cloud(drum) && no_cloud(sample), "an older project's Cloud off on every pad");
        expect(open_filter(drum) && open_filter(sample), "its kit filter open (Filter " + std::to_string(drum.params[sampler::Filter]) + ")");
        expect(drum.drum_kit() && drum.params[sampler::Follow] == 0, "a Drum track's Follow off");
        expect(sample.sample_kit() && sample.params[sampler::Follow] == 1, "a Sample track keeps its Follow");
        // A kit loaded whole from a project: the same, and the track a Drum track.
        auto& c = shell->context();
        c.select_track(3); // the Sample track
        c.load_kit(*saved, "Older");
        const auto& t = shell->project().tracks[3];
        expect(t.drum_kit() && no_cloud(t) && open_filter(t) && t.params[sampler::Follow] == 0 && t.pads[0].used(),
               "a kit loaded onto a Sample track: a Drum track, Cloud off, the filter open, Follow off");
        c.undo();
        c.select_track(0);
    }

    // PAD FX held on a Generate kit: the sixteen punch-ins fill the screen below the header, the card strip too, A04 and
    // A08 dark, the held one lit; every string fits.
    void held_punch_sheet() {
        auto& c = shell->context();
        c.select_track(0);
        c.open(PageId::Stage);
        shell->project().tracks[0].layout = PadLayout::Generate;
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, now);
        auto& ui = snap->ui;
        ui.pad_fx_down = true; ui.pad_fx_used = true; ui.pad_fx_at = now - 1000; ui.generate_held = 1u << 12; // A13 held
        juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
        std::vector<ui::TextIssue> issues;
        {
            juce::Graphics g(image);
            ui::use_palette(ui.settings.palette);
            ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : ui.settings.font);
            ui::Paint p(g);
            page_spec(ui.page).draw(p, *snap);
            ui::audit_text(&issues);
            draw_overlays(p, *snap);
            ui::audit_text(nullptr);
        }
        // The grid as the sheet lays it out (pages/punch_page.cpp): below the header to the screen's foot.
        constexpr float gap = 3, sx = ui::zone::pad, sw = ui::zone::width - 2 * ui::zone::pad, gy = ui::zone::picture_y + 3;
        constexpr float gh = ui::zone::height - 3 - gy, cw = (sw - 3 * gap) / 4, ch = (gh - 3 * gap) / 4;
        auto at = [&](unsigned n, float fy) {
            const float x = sx + (n % 4) * (cw + gap) + cw - 2.5f, y = gy + (3 - n / 4) * (ch + gap) + ch * fy;
            return image.getPixelAt(int(x), int(y)).withAlpha(uint8_t(255));
        };
        const auto surf = ui::colour::surf.withAlpha(uint8_t(255)), quiet = ui::colour::quiet.withAlpha(uint8_t(255));
        const auto lit = colour_of(*snap).withAlpha(uint8_t(255));
        expect(at(0, 0.5f) == surf && at(0, 0.5f) == at(1, 0.5f), "A01 and A02 in the bottom row, in the card strip's place");
        expect(gy + 3 * (ch + gap) + ch * 0.5f > ui::zone::knobs_y && gy < ui::zone::picture_y + 4, "the grid from under the header to the screen's foot");
        expect(at(3, 0.5f) == quiet && at(7, 0.5f) == quiet, "A04 and A08 dark");
        expect(at(12, 0.5f) == lit, "A13, held, lit in the track's color, top left");
        expect(at(15, 0.5f) == surf && at(11, 0.5f) == surf, "the others ready");
        std::string why;
        for (const auto& i : issues) why += " " + i.text.toStdString();
        expect(issues.empty(), "every string on the sheet fits (" + std::to_string(issues.size()) + ":" + why + ")");
        shell->project().tracks[0].layout = PadLayout::Scale;
    }

    // Found OS 0.10.37 (roadmap item 9, Worn PK 2026-12-12: "Yes, all picks"): an MPC kit's simult targets come in as
    // Pad Link, onto any pad of the kit (Drum Kit Vault's pads each play B01's noise layer with them). PLAYBACK's
    // SHIFT + K2 steps through Off and the kit's other pads with a sound. A link into another bank is kept in PLNK, which
    // an older build skips (the pad plays alone there); an MPC 3 export writes it back as the pad's first simult target.
    void simult_kit() {
        for (const char* name : {"Kick", "Snare", "Clap", "Noise"}) write_wav(samples / (std::string(name) + ".wav"));
        write_text(samples / "Vault.xpm", simult_program());
        auto& c = shell->context();
        auto& ui = shell->ui();
        auto& project = shell->project();
        c.select_track(2);
        c.open(PageId::Samples);
        list();
        int row = -1;
        for (size_t n = 0; n < library->files().size(); ++n)
            if (library->files()[n].kit && library->files()[n].name == "VAULT") row = int(n);
        expect(row >= 0, "the kit with simult targets is listed");
        if (row < 0) return;
        ui.files_cursor = uint16_t(row);
        tap(SurfaceButton::WheelPush);
        pump();
        auto& t = project.tracks[2];
        expect(t.pads[0].used() && t.pads[16].used() && link_target(t.pads[0], 0) == 16 && link_target(t.pads[1], 1) == 16,
               "A01 and A02 play B01 with them, the kit's simult target");
        expect(t.pads[0].link_pad == 17 && !t.pads[0].link, "a link into another bank kept as that pad (link_pad), not in the bank");
        expect(link_target(t.pads[2], 2) == 1 && t.pads[2].link == 2 && !t.pads[2].link_pad, "A03: its first target past an empty one, A02, in its bank");
        expect(link_target(t.pads[3], 3) < 0 && link_target(t.pads[16], 16) < 0, "A04 naming itself, and B01, link to none");

        // PAD LINK on PLAYBACK (SHIFT + K2): Off, then the kit's other pads with a sound, A02 A03 A04 B01.
        t.last_pad = 0;
        c.open(PageId::Stage);
        stage_go(ui, t, StageKind::Play);
        auto shown = [&](const Binding& b) {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            ui::KnobCard card;
            describe_card(*snap, b, card);
            return card.label.toStdString() + " " + card.value.toStdString();
        };
        auto link_card = [&] { return page_bindings(project, ui, c.pattern(), true)[1]; };
        auto k2 = link_card();
        expect(k2.kind == Binding::Kind::PadLink && k2.min == 0 && k2.max == 4 && k2.value == 4,
               "SHIFT + K2 PAD LINK: Off and four pads, at B01 (" + std::to_string(k2.max) + ", " + std::to_string(k2.value) + ")");
        expect(shown(k2) == "PAD LINK B01", "the card says B01 (" + shown(k2) + ")");
        expect(k2.at(0) == 0 && k2.at(127) == 4, "the knob's travel reaches Off and B01");
        c.apply(k2, 1);
        expect(t.pads[0].link == 2 && !t.pads[0].link_pad && shown(link_card()) == "PAD LINK A02", "turned to A02: a link in the bank");
        c.apply(link_card(), 0);
        expect(link_target(t.pads[0], 0) < 0 && shown(link_card()) == "PAD LINK Off", "turned to Off: none");
        c.apply(link_card(), 4);
        expect(t.pads[0].link_pad == 17 && !t.pads[0].link, "turned to B01 again: another bank's pad");
        { // a kit of one pad: PAD LINK stays on SHIFT + K2, Off both ways
            auto& lone = project.tracks[5];
            const auto kept = lone;
            lone.engine = EngineKind::Sampler; lone.kit_kind = KitType::Drum;
            lone.pads = {};
            lone.pads[3].sample = t.pads[0].sample;
            lone.last_pad = 3;
            c.select_track(5);
            stage_go(ui, lone, StageKind::Play);
            const auto one = link_card();
            expect(one.kind == Binding::Kind::PadLink && one.bound() && one.value == 0 && shown(one) == "PAD LINK Off",
                   "a kit of one pad: PAD LINK Off, still on the card (" + shown(one) + ")");
            c.apply(one, 1);
            expect(link_target(lone.pads[3], 3) < 0, "and turning it links to nothing");
            lone = kept;
            c.select_track(2);
            stage_go(ui, t, StageKind::Play);
        }

        // Kept in the project's file; an older build's file (no PLNK) plays A01 alone and A03's link in its bank still.
        const auto bytes = save_project(project, c.patterns);
        auto back = std::make_unique<Project>();
        auto back_bank = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_bank).empty() && link_target(back->tracks[2].pads[0], 0) == 16
                   && link_target(back->tracks[2].pads[1], 1) == 16 && link_target(back->tracks[2].pads[2], 2) == 1,
               "saved and opened: A01 and A02 to B01, A03 to A02");
        std::vector<uint8_t> older(bytes.begin(), bytes.begin() + 8);
        bool cut = false;
        for (size_t at = 8; at + 8 <= bytes.size();) {
            const uint32_t n = uint32_t(bytes[at + 4]) | uint32_t(bytes[at + 5]) << 8 | uint32_t(bytes[at + 6]) << 16 | uint32_t(bytes[at + 7]) << 24;
            const bool plnk = !std::memcmp(&bytes[at], "PLNK", 4);
            if (!plnk) older.insert(older.end(), bytes.begin() + std::ptrdiff_t(at), bytes.begin() + std::ptrdiff_t(at + 8 + n));
            cut |= plnk;
            at += 8 + n;
        }
        auto old = std::make_unique<Project>();
        expect(cut && load_project(older, *old, *back_bank).empty() && link_target(old->tracks[2].pads[0], 0) < 0
                   && link_target(old->tracks[2].pads[2], 2) == 1,
               "without PLNK, as an older build reads it: A01 alone, A03 still to A02");

        // An MPC 3 export, read back by Found OS's own MPC 3 reader: the links as simult targets.
        const fs::path mpc = folder / "MPC 3 link";
        std::error_code error;
        fs::create_directories(mpc, error);
        Mpc3Export report;
        const std::string why = export_mpc3_project(project, c.patterns, mpc.string(), "Link", report);
        std::ifstream in(mpc / "Link.xpj", std::ios::binary);
        const std::vector<uint8_t> xpj {std::istreambuf_iterator<char>(in), {}};
        auto read = std::make_unique<Project>();
        auto read_bank = std::make_unique<PatternBank>();
        MpcImport imported;
        const std::string read_why = import_mpc_project(xpj, (mpc / "Link.xpj").string(), *read, *read_bank, imported);
        int found = -1;
        for (unsigned n = 0; n < track_count; ++n)
            if (read->tracks[n].pads[16].used() && read->tracks[n].pads[2].used()) found = int(n);
        expect(why.empty() && read_why.empty() && found >= 0 && link_target(read->tracks[size_t(found)].pads[0], 0) == 16
                   && link_target(read->tracks[size_t(found)].pads[2], 2) == 1,
               "an MPC 3 export keeps them as simult targets, read back (" + why + read_why + ")");
        c.select_track(0);
    }
};

} // namespace

int kit_check() {
    auto check = std::make_unique<KitCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
