// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-key-check: Found OS 0.10.33, a sample's key (roadmap item 8; mockups/sample-key, Worn PK 2026-12-12: "All
// eight fine"). Run by tests/test_found.py.
//   names     the shape of every name in his SamplesToChop folder (46, read on 2026-12-12; titles invented) read for its
//             key, tempo and tuning; placeholders, a take's name, a resample's, and names that must not read as a key
//   text      keys named on the screen (sharps) and in files (flats), tempos, a take's placeholders filled in
//   move      the press's rule: G Minor into C Minor +5, into C Major +2 (its relative), into a Dorian and a Mixolydian
//             sequence by their notes, a tie to the smaller move and then down, a Chromatic sequence 0
//   line      TUNE's line: the key from the name, the key it sounds in when PITCH moves it, by hand, not set
//   press     SHIFT + B3 on TUNE through the shell: its label, its light, every pad of the sample (a chop's slices) to the
//             move, FINE off the tuning, Found OS 0.10.34's Off Warp to Seq from the sample's tempo and the pad marked
//             moved, one already on left, the notice, one undo and redo, the same again from the sample's own key, Tape
//             no longer refused, WARP by hand letting go of the mark, the refusals in order (no key, no tempo, Chromatic,
//             FOLLOW On) each changing nothing, one pad's notice
//   cards     SHIFT + K1 KEY and SHIFT + K2 BPM through the shell, each one undo, Follow's tempo; 0.10.34's whole BPM, 55
//             to 182 a step each, the encoder a BPM, ERASE + K2 Not set (either order with SHIFT), a name's tenths kept
//   record    0.10.34's one-step recording: SAMPLE RECORD on an empty last pad armed there at once, moved by a tap before it
//             starts, called off; a pad with a sound waits for a tap
//   takes     a take's folder and name by the day and TIME ZONE, its number past every file that day, a renamed one too
//   zone      Settings' TIME ZONE: its values, its ends, kept in the settings file
//   rename    a key or tempo set by hand fills in a take's placeholders as the project is saved; nothing to fill, a name
//             taken and another project naming the file each leave it; the project's path follows; 0.10.34: a take's
//             name follows later changes and Not set, any other name only its placeholders
//   found     a take renamed on the Mac found again by the first part of its name, its new name read, a hand's key kept
//   derived   Found OS 0.10.35: a trimmed, extracted or saved sample's name from the source file's whole name, its tempo
//             and key kept, a hand's key or tempo put in, only the title cut; Save Sample's suggestion on the Name sheet
//   pages     Found OS 0.10.35: SHIFT + B3 the key match on every page of a kit pad's Stage and the old sampler pages,
//             TRIM's and LAYERS' SHIFT + B1 and B2 beside it; Chop keeps MERGE
//   leave     Found OS 0.10.35: leaving Record lets an armed take go and stops one recording, kept; the light never
//             flashes off Record
//   made      Found OS 0.10.35: the name of every file Found OS made follows a hand's key and tempo at save, rebuilt
//             where a part is missing; his own files only have their placeholders filled
//   file      SKEY through the project file, and an older build's file with nothing set
//   heard     Found OS 0.10.39 (Worn PK, 2026-12-13, the REVERSAL of "never from its sound"): a take of C#m F#m A G#
//             twice over a click at 120 BPM, read as a load reads it; TUNE's line shows "8 of 8 fit C#m", a second
//             option and "~120 BPM"; drawn, saved and passes later nothing is set and its name is as it was; SHIFT
//             shows the two keys on B1 and B2, each a press setting KEY by hand with one undo; K2's first turn from Not
//             set lands on 120; # BEATS gives the tempo exactly (no "~"); a region counts only its own chords
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/sampler.h"
#include "melodee/model/project_file.h"
#include "melodee/model/sample_key.h"
#include "melodee/model/take_files.h"
#include "melodee/shell/name_suggest.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/button_jobs.h"
#include "melodee/shell/follow_tempo.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_key_jobs.h"
#include "melodee/shell/settings.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/shell/stage_map.h"
#include "melodee/shell/usage_log.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/screen.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;
using B = SurfaceButton;

// His 46 named samples as read on 2026-12-12 (labels.tsv beside keyfind.py, from the 11-24 card backup), each title
// replaced with an invented one of the same shape, since this repository is public: everything after the title (the
// separators, double and triple dashes, "-other-", "_182_E-other-", "-Master--", the tempo, key and Hz parts) is as
// his files have it, so every spelling his folder holds is read. The name, its key's pitch class and mode, its tempo in
// tenths (half a tenth up) and its tuning in Hz (0 none).
struct Named { const char* stem; int pitch; bool minor; unsigned tenths, hz; };
const Named his[] {
        {"Loop 01-95.00bpm-Bbm", 10, true, 950, 0},
        {"Dusty Keys_Night Strings-other-G minor-110bpm-434hz", 7, true, 1100, 434},
        {"Slow Horns_182_E-other-E minor-59bpm-447hz", 4, true, 590, 447},
        {"City Lights-Master-155.00bpm-Gm", 7, true, 1550, 0},
        {"Loop 02-96.00bpm-Abm", 8, true, 960, 0},
        {"Soul Loop-93.00bpm-Gm", 7, true, 930, 0},
        {"Loop 03-123.00bpm-Gm", 7, true, 1230, 0},
        {"Loop 04-99.00bpm-B", 11, false, 990, 0},
        {"Loop 05-135.00bpm-Em", 4, true, 1350, 0},
        {"Loop 06-89.00bpm-F", 5, false, 890, 0},
        {"Loop 07-120.00bpm-Cm", 0, true, 1200, 0},
        {"Loop 08-100.00bpm-G", 7, false, 1000, 0},
        {"Loop 09-162.00bpm-C", 0, false, 1620, 0},
        {"Guitar01--60.06bpm-Gm", 7, true, 601, 0},
        {"Guitar02--60.79bpm-Gm", 7, true, 608, 0},
        {"Guitar03--119.15bpm-Gm", 7, true, 1192, 0},
        {"dustykeys01--73.75bpm-Fm", 5, true, 738, 0},
        {"dustykeys02---73.56bpm-Fm", 5, true, 736, 0},
        {"nightstrings01--85.93bpm-Bbm", 10, true, 859, 0},
        {"nightstrings02--86.13bpm-Bbm", 10, true, 861, 0},
        {"Loop 10-137bpm-Dm", 2, true, 1370, 0},
        {"Loop 11-Bm-137bpm", 11, true, 1370, 0},
        {"Loop 12-129bpm-Dbm", 1, true, 1290, 0},
        {"Loop 12-Guitar-129.00bpm-Dbm", 1, true, 1290, 0},
        {"Brass Line-It's Late-Master--162.00bpm-G", 7, false, 1620, 0},
        {"Warm Pads-G major-87bpm", 7, false, 870, 0},
        {"Night Strings - Slow Walk-Bb major-104bpm", 10, false, 1040, 0},
        {"Loop 13--137.00bpm-Dm", 2, true, 1370, 0},
        {"Loop 14--144.00bpm-Gbm", 6, true, 1440, 0},
        {"Loop 15--128.00bpm-Dm", 2, true, 1280, 0},
        {"Loop 16-G major-127bpm", 7, false, 1270, 0},
        {"Keys Trio-Slow Dance-118.00bpm-Dminor", 2, true, 1180, 0},
        {"Cold Room-North Side-A major-102bpm", 9, false, 1020, 0},
        {"01_DustyKeys-72.92bpm-Em", 4, true, 729, 0},
        {"02_DustyKeys-73.05bpm-Em", 4, true, 731, 0},
        {"Loop 17-162.00bpm-Dbm", 1, true, 1620, 0},
        {"Loop 18-143.00bpm-E", 4, false, 1430, 0},
        {"Warm Pads01-69.15bpm-Fm", 5, true, 692, 0},
        {"Warm Pads02-146.06bpm-Fm", 5, true, 1461, 0},
        {"Bells01-72.00bpm-Bm", 11, true, 720, 0},
        {"Bells02-72.00bpm-Bm", 11, true, 720, 0},
        {"Bells03-72.00bpm-Bm", 11, true, 720, 0},
        {"Bells04-72.00bpm-Bm", 11, true, 720, 0},
        {"DUSTY KEYS_D major-65bpm", 2, false, 650, 0},
        {"LoudDrums-133.00bpm-Gbm", 6, true, 1330, 0},
        {"Loop 19-125bpm-Ebm", 3, true, 1250, 0},
};

// A file with a few bytes in it (the rename and the finder look at names, not sound).
void touch(const fs::path& path) { std::ofstream(path, std::ios::binary) << "RIFF"; }

class KeyCheck {
public:
    unsigned run() {
        start();
        names();
        text();
        derived();
        move();
        line();
        press();
        pages();
        cards();
        record();
        leave();
        takes();
        zone();
        rename();
        made();
        found();
        file();
        banks();
        heard();
        std::printf("MELODEE_KEY_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds it, so the shell goes first
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SampleLibrary> library; // Found OS 0.10.39: heard() alone
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    fs::path folder, projects, chop;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    Context& c() { return shell->context(); }
    UiState& ui() { return shell->ui(); }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 40) std::printf("MELODEE_KEY_CHECK failed: %s\n", what.c_str());
    }
    void start() {
        folder = fs::temp_directory_path() / ("found-os-key-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        projects = folder / "card" / "FoundOS" / "Projects";
        chop = folder / "card" / "MPC-Sample" / "Samples" / "SamplesToChop" / "2026_12_12";
        for (const auto& f : {projects, chop, folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        setenv("MELODEE_PROJECTS", projects.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
        shell->start_on_overview();
        ui().settings.autosave = false;
        for (int n = 0; n < 40; ++n) { store->service(*platform); now += 1; shell->lights(*lights, now); }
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
    void shift_tap(B b) { button(B::Shift, true); tap(b); button(B::Shift, false); }
    void undo() { shift_tap(B::Minus); }
    void redo() { shift_tap(B::Plus); }
    void knob(unsigned n, int position) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = uint8_t(position);
        now += 20;
        shell->surface(e, now);
    }
    void wheel(int delta) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::Wheel);
        e.input.delta = int8_t(delta);
        now += 50;
        shell->surface(e, now);
    }
    Binding card(unsigned n) { return page_bindings(c().project, ui(), c().pattern())[n]; }
    // K1-K3 turned to the position nearest `value`, the pot first reported where the card stands (as fix_check does).
    void turn(unsigned n, int value) {
        const auto b = card(n);
        if (!b.bound()) { expect(false, "K" + std::to_string(n + 1) + " has a card"); return; }
        int to = 0;
        for (int p = 0; p <= 127; ++p) if (std::abs(b.at(p) - value) < std::abs(b.at(to) - value)) to = p;
        const int seat = int(b.fraction() * 127 + 0.5f);
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = uint8_t(seat);
        e.syncing = true;
        shell->surface(e, now);
        for (int p = seat; p != to;) { p += to > p ? 1 : -1; knob(n, p); }
    }
    // The B keys as the page draws them, through the controls audit.
    std::array<std::string, 3> drawn() {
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
        std::array<std::string, 3> keys;
        for (size_t k = 0; k < 3; ++k) keys[k] = seen.keys[k].toStdString();
        return keys;
    }
    std::string notice() const { return shell->ui().notice; }
    void tap_pad(unsigned p) {
        for (bool down : {true, false}) {
            SurfaceEvent e;
            e.pad = int(p);
            e.midi.status = uint8_t(down ? 0x90 : 0x80);
            e.midi.key = uint8_t(p);
            e.midi.value = down ? 100 : 0;
            now += 50;
            shell->surface(e, now);
        }
    }
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    void blocks(unsigned n) { // the engine a block at a time (the commands sent reach the recorder), the passes between
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            now += 3;
            shell->lights(*lights, now);
        }
    }

    // ---- names ------------------------------------------------------------------------------------------------------
    void names() {
        unsigned right = 0;
        for (const auto& n : his) {
            const auto said = read_name_key(n.stem);
            const bool key = said.key == make_key(unsigned(n.pitch), n.minor), tempo = said.tempo == n.tenths;
            double cents = n.hz ? 1200.0 * std::log2(n.hz / 440.0) : 0;
            const bool tuned = n.hz ? said.tuned && said.cents == int(std::lround(cents)) : !said.tuned;
            right += key && tempo && tuned;
            expect(key && tempo && tuned, std::string("his name's shape ") + n.stem + ": key " + key_name(said.key) + ", " + std::to_string(said.tempo) + " tenths");
        }
        expect(right == sizeof(his) / sizeof(his[0]) && right == 46, "all 46 of his names' shapes (" + std::to_string(right) + ")");
        struct Case { const char* stem; int key; unsigned tempo; bool key_waits, tempo_waits; };
        const Case cases[] {
            {"261212-1-xxxbpm-yy", key_none, 0, true, true},       // a take, both waiting
            {"261212-1-74bpm-yy", key_none, 740, true, false},     // its tempo filled in
            {"261212-1-xxxbpm-Fm", make_key(5, true), 0, false, true}, // its key, beside the tempo's placeholder
            {"261212-1-74bpm-Fm", make_key(5, true), 740, false, false},
            {"RESAMPLE 3-90bpm-Cm", make_key(0, true), 900, false, false}, // a resample's
            {"RESAMPLE 4-92.5bpm-yy", key_none, 925, true, false},
            {"Track A-90bpm", key_none, 900, false, false},        // "Track A" is one token: not a key
            {"Track-A-90bpm", make_key(9, false), 900, false, false}, // A on its own beside the tempo: A Major, as the rule reads it
            {"Brk 5", key_none, 0, false, false},
            {"Loop-Am", make_key(9, true), 0, false, false},       // no tempo: the last token, its mode named
            {"Loop-A", key_none, 0, false, false},                 // no tempo, no mode: not a key
            {"Loop-A major", make_key(9, false), 0, false, false},
            {"Am-Loop", key_none, 0, false, false},                // not last, no tempo
            {"Kick-C", key_none, 0, false, false},
            {"120BPM", key_none, 1200, false, false},              // any case
            {"Song_Gm_93BPM", make_key(7, true), 930, false, false},
            {"Pad-F#m-80bpm", make_key(6, true), 800, false, false},
            {"Pad-Cb-80bpm", make_key(11, false), 800, false, false},
            {"Loop-999bpm-Gm", make_key(7, true), 0, false, false}, // a tempo past 300: none, its key still read
            {"Loop-Gx-90bpm", key_none, 900, false, false},
            {"Loop - Gm - 90bpm", make_key(7, true), 900, false, false}, // spaces at the tokens' ends
            {"GM-90bpm", make_key(7, false), 900, false, false},   // M: major
            {"Gmin-90bpm", make_key(7, true), 900, false, false},
        };
        for (const auto& k : cases) {
            const auto said = read_name_key(k.stem);
            expect(said.key == k.key && said.tempo == k.tempo && said.key_waits == k.key_waits && said.tempo_waits == k.tempo_waits,
                   std::string("name ") + k.stem + ": key " + key_name(said.key) + ", " + std::to_string(said.tempo) + " tenths");
        }
        expect(read_name_key("Loop-90bpm-Gm-430hz").tuned && read_name_key("Loop-90bpm-Gm-430hz").cents == -40, "430hz: 40 cents flat");
        expect(!read_name_key("Loop-90bpm-Gm-300hz").tuned, "300hz: not a tuning");
    }

    // ---- text -------------------------------------------------------------------------------------------------------
    void text() {
        expect(key_name(make_key(7, true)) == "G Minor" && key_name(make_key(10, false)) == "A# Major" && key_name(key_none) == "Not set",
               "the screen's names: G Minor, A# Major (sharps), Not set");
        expect(key_file_text(make_key(10, true)) == "Bbm" && key_file_text(make_key(3, false)) == "Eb" && key_file_text(make_key(6, false)) == "Gb"
                   && key_file_text(make_key(6, true)) == "Gbm",
               "a file's names: Bbm, Eb, F# as Gb (flats)");
        expect(tempo_text(740) == "74" && tempo_text(925) == "92.5", "tempos: 74, 92.5");
        expect(filled_name("261212-1-xxxbpm-yy", make_key(5, true), 740) == "261212-1-74bpm-Fm", "filled: 261212-1-74bpm-Fm");
        expect(filled_name("261212-1-xxxbpm-yy", key_none, 925) == "261212-1-92.5bpm-yy", "the tempo alone: 261212-1-92.5bpm-yy");
        expect(filled_name("261212-1-xxxbpm-yy", make_key(6, false), 0) == "261212-1-xxxbpm-Gb", "the key alone: 261212-1-xxxbpm-Gb");
        expect(filled_name("Loop-93bpm-Gm", make_key(5, true), 740) == "Loop-93bpm-Gm", "no placeholder: the same name");
        expect(resample_tail(900, 0, 1) == "-90bpm-Cm" && resample_tail(925, 2, 2) == "-92.5bpm-Dm" && resample_tail(1200, 7, 5) == "-120bpm-G"
                   && resample_tail(1200, 0, chromatic_scale) == "-120bpm-yy",
               "a resample's end: -90bpm-Cm, a Dorian minor, a Mixolydian major, Chromatic yy");
        expect(key_press_label(c().project).rfind("TO ", 0) == 0, "the press's label starts TO");
    }

    // ---- derived ----------------------------------------------------------------------------------------------------
    // Found OS 0.10.35 (Worn PK, 2026-12-12: "Yes, fix the names"): Trim Sample, Extract and Save Sample name the new file
    // from the source file's whole name: the title cut, never the tempo and key; a key or tempo set by hand goes in. It used
    // to be the 27-character name a slot shows, so "Lantern-120.00bpm-Cm" trimmed to "Lantern-120.00bpm--Trimmed".
    void derived() {
        auto ref_of = [](const char* path, const char* name) {
            SampleRef ref;
            std::snprintf(ref.path, sizeof(ref.path), "%s", path);
            std::snprintf(ref.name, sizeof(ref.name), "%s", name);
            read_sample_name(ref);
            return ref;
        };
        const auto a = ref_of("/card/FoundOS/Samples/Lantern-120.00bpm-Cm.wav", "Lantern-120.00bpm-Cm");
        expect(derived_sample_name(a, "-Trimmed", derived_name_most) == "Lantern-120.00bpm-Cm-Trimmed", "trimmed: Lantern-120.00bpm-Cm-Trimmed");
        expect(derived_sample_name(a, "-Slice 3", derived_name_most) == "Lantern-120.00bpm-Cm-Slice 3", "extracted: Lantern-120.00bpm-Cm-Slice 3");
        auto hand = a;
        hand.key = int8_t(make_key(2, true)); hand.key_by_hand = true; hand.tempo = 1000; hand.tempo_by_hand = true;
        expect(derived_sample_name(hand, "-Trimmed", derived_name_most) == "Lantern-100bpm-Dm-Trimmed", "a hand's key and tempo go in");
        const auto bare = ref_of("/card/x/Brk 5.wav", "Brk 5");
        expect(derived_sample_name(bare, "-Trimmed", derived_name_most) == "Brk 5-Trimmed", "a name with neither: as it was, the word after it");
        auto bare_hand = bare;
        bare_hand.key = int8_t(make_key(9, true)); bare_hand.key_by_hand = true;
        expect(derived_sample_name(bare_hand, "-Trimmed", derived_name_most) == "Brk 5-xxxbpm-Am-Trimmed", "neither, a key set by hand: rebuilt with it");
        // 27 characters of a slot's name would have cut both parts here; only the title is cut, past the room given.
        const auto long_one = ref_of("/card/x/The Longest Title Anyone Typed-93.00bpm-Gm.wav", "The Longest Title Anyone Ty");
        const std::string cut = derived_sample_name(long_one, "-Slice 12", 31);
        expect(cut.size() <= 31 && cut.find("-93.00bpm-Gm-Slice 12") != std::string::npos && cut.rfind("The Long", 0) == 0,
               "past the room: the title cut, the tempo, key and word kept (" + cut + ")");
        expect(derived_sample_name(long_one, "-Trimmed", derived_name_most) == "The Longest Title Anyone Typed-93.00bpm-Gm-Trimmed",
               "the file's name from the file, not the slot's 27 characters");
        // Save Sample's suggestion on the Name sheet: the file's own name with a hand's key in it.
        kit_scene();
        blocks(40);
        auto& r = c().project.samples.edit(0);
        r.key = int8_t(make_key(2, true)); r.key_by_hand = true;
        c().save_sample();
        const std::string text(ui().name.text, ui().name.length);
        expect(ui().name.open() && text == "Loop-93bpm-Dm", "Save Sample suggests Loop-93bpm-Dm (" + text + ")");
        ui().name = NameEntry {};
        r.key = int8_t(make_key(7, true)); r.key_by_hand = false;
        read_sample_name(r);
    }

    // ---- move -------------------------------------------------------------------------------------------------------
    void move() {
        const int8_t g_minor = make_key(7, true), c_major = make_key(0, false);
        expect(key_move(g_minor, 0, 1) == 5, "G Minor into C Minor: +5 (" + std::to_string(key_move(g_minor, 0, 1)) + ")");
        expect(key_move(g_minor, 0, 0) == 2, "G Minor into C Major: +2, A Minor (" + std::to_string(key_move(g_minor, 0, 0)) + ")");
        expect(key_move(c_major, 9, 1) == 0, "C Major into A Minor: 0, its relative");
        expect(key_move(make_key(0, true), 0, 0) == -3, "C Minor into C Major: -3, A Minor (" + std::to_string(key_move(make_key(0, true), 0, 0)) + ")");
        expect(key_move(g_minor, 2, 2) == 2, "G Minor into D Dorian: +2 by the notes (" + std::to_string(key_move(g_minor, 2, 2)) + ")");
        expect(key_move(g_minor, 7, 5) == 2, "G Minor into G Mixolydian: +2 by the notes (" + std::to_string(key_move(g_minor, 7, 5)) + ")");
        expect(key_move(c_major, 0, 13) == -1, "C Major into C Whole tone: a tie, the smaller move and down, -1 (" + std::to_string(key_move(c_major, 0, 13)) + ")");
        expect(key_move(c_major, 6, 0) == -6, "C Major into F# Major: -6, the one move in reach");
        expect(key_move(g_minor, 0, chromatic_scale) == 0, "a Chromatic sequence: every move ties, so 0");
        expect(key_move(key_none, 0, 1) == 0, "no key: 0");
        expect(key_moved(g_minor, 5) == make_key(0, true) && key_moved(g_minor, -7) == make_key(0, true) && key_moved(g_minor, 12) == g_minor,
               "the key it sounds in: G Minor +5 and -7 C Minor, +12 G Minor");
    }

    // ---- line -------------------------------------------------------------------------------------------------------
    static std::string joined(const std::vector<KeyLinePart>& parts) {
        std::string out;
        for (const auto& p : parts) out += (out.empty() ? "" : "|") + (p.kind == KeyLinePart::Kind::Arrow ? std::string("->") : p.text);
        return out;
    }
    void line() {
        SampleRef ref;
        std::snprintf(ref.path, sizeof(ref.path), "/card/MPC-Sample/Samples/SamplesToChop/2024_01_14/Soul Loop-93.00bpm-Gm.wav");
        read_sample_name(ref);
        const std::string dot = "\xc2\xb7  ";
        expect(joined(key_line(ref, 0)) == "KEY|G Minor|" + dot + "93 BPM|NAME", "the line from the name: " + joined(key_line(ref, 0)));
        expect(joined(key_line(ref, 5)) == "KEY|G Minor|->|C Minor|" + dot + "93 BPM|NAME", "PITCH +5: G Minor to C Minor: " + joined(key_line(ref, 5)));
        expect(joined(key_line(ref, 12)) == joined(key_line(ref, 0)), "PITCH +12: no arrow");
        // Found OS 0.10.34: on Warp's Seq, the tempo it plays at; at its own tempo, none.
        expect(joined(key_line(ref, 0, 1200)) == "KEY|G Minor|" + dot + "93|->|120 BPM|NAME", "on Seq at 120: " + joined(key_line(ref, 0, 1200)));
        expect(joined(key_line(ref, 0, 930)) == joined(key_line(ref, 0)), "on Seq at its own 93: no move shown");
        ref.key = make_key(5, true); ref.key_by_hand = true;
        expect(joined(key_line(ref, -2)) == "KEY|F Minor|->|D# Minor|" + dot + "93 BPM|BY HAND", "by hand, PITCH -2: " + joined(key_line(ref, -2)));
        SampleRef take;
        std::snprintf(take.path, sizeof(take.path), "/card/x/261212-1-xxxbpm-yy.wav");
        read_sample_name(take);
        expect(joined(key_line(take, 0)) == "KEY|not set|" + dot + "SHIFT + K1", "a take: " + joined(key_line(take, 0)));
        expect(key_line(take, 0)[1].kind == KeyLinePart::Kind::Unset && key_line(take, 0)[2].kind == KeyLinePart::Kind::Hint, "not set and the hint, dim");
    }

    // ---- press ------------------------------------------------------------------------------------------------------
    // Track 1 a Sample track: pads A01-A04 a loop chopped in four (slot 0, "Loop-93bpm-Gm"), A05 another sample (slot
    // 1), A06 the loop again with its Warp at 150 %; the sequence in hand in C Minor.
    void kit_scene() {
        auto& p = c().project;
        auto& t = p.tracks[0];
        load_sound(t, EngineKind::Sampler, 0);
        t.kit_kind = KitType::Sample;
        for (unsigned n : {0u, 1u}) {
            auto& ref = p.samples.edit(n);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (chop / (n ? "Other-120bpm-Am.wav" : "Loop-93bpm-Gm.wav")).c_str());
            std::snprintf(ref.name, sizeof(ref.name), "%s", n ? "Other-120bpm-Am" : "Loop-93bpm-Gm");
            ref.frames = 441000;
            read_sample_name(ref);
        }
        p.samples.edit(0).tuning = 12; p.samples.edit(0).tuning_from = tuning_heard; p.samples.edit(0).sound_read = true;
        for (auto& pad : t.pads) pad = PadSound {};
        for (unsigned n = 0; n < 4; ++n) { t.pads[n].sample = 0; t.pads[n].start = 110250 * n; t.pads[n].end = 110250 * (n + 1); }
        t.pads[4].sample = 1;
        t.pads[5].sample = 0; t.pads[5].warp = 150;
        t.last_pad = 0;
        p.scene = 0; p.scenes[0].root = 0; p.scenes[0].scale = 1;
        for (unsigned n = 0; n < sampler_pads; ++n) c().send_pad(0, n);
        c().select_track(0);
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
    }
    void press() {
        kit_scene();
        auto& t = c().track();
        expect(ui().page == PageId::Stage && stage_page_now(ui(), t, stage_skip(c().project, ui(), t)).kind == StageKind::Tune, "Stage on TUNE");
        expect(drawn()[2] != "TO C MINOR", "SHIFT up: B3 is TUNE's own key");
        button(B::Shift, true);
        const auto keys = drawn();
        expect(keys[0].empty() && keys[1].empty() && keys[2] == "TO C MINOR", "SHIFT held: B3 TO C MINOR alone (" + keys[2] + ")");
        expect(button_has_shift_job(c().project, ui(), B::TopRight, true, false), "SHIFT held: B3 lit");
        const size_t edits = c().edits.size();
        tap(B::TopRight);
        button(B::Shift, false);
        // Found OS 0.10.34: the key match locks the tempo: an Off Warp to Seq, the pad's own tempo from the sample's 93 BPM
        // over its slice, and each pad marked as moved (the Tones way, whatever the kit's MODE).
        const uint16_t own = follow_tempo(110250, 930, c().project.tempo);
        bool moved = true;
        for (unsigned n = 0; n < 4; ++n)
            moved &= t.pads[n].pitch == 5 && t.pads[n].fine == -12 && t.pads[n].warp == warp_seq && t.pads[n].own_tempo == own && t.pads[n].key_matched;
        expect(moved && own, "A01-A04 (the chop's slices): PITCH +5, FINE -12, WARP Seq from 93 BPM, marked moved");
        expect(t.pads[5].pitch == 5 && t.pads[5].fine == -12 && t.pads[5].warp == 150 && t.pads[5].own_tempo == 0 && t.pads[5].key_matched,
               "A06: moved and marked, its Warp at 150 % left as it was");
        expect(t.pads[4].pitch == 0 && t.pads[4].fine == 0 && t.pads[4].warp == warp_off && !t.pads[4].key_matched, "A05, another sample: as it was");
        expect(notice() == "5 PADS TO C MINOR", "the notice: 5 PADS TO C MINOR (" + notice() + ")");
        expect(c().edits.size() == edits + 1, "one undo step");
        undo();
        bool back = true;
        for (unsigned n : {0u, 1u, 2u, 3u}) back &= t.pads[n].pitch == 0 && t.pads[n].fine == 0 && t.pads[n].warp == warp_off && !t.pads[n].key_matched && !t.pads[n].own_tempo;
        expect(back && t.pads[5].pitch == 0 && t.pads[5].warp == 150 && !t.pads[5].key_matched, "undo: every pad as it was, pitch, fine, warp and mark");
        redo();
        expect(t.pads[2].pitch == 5 && t.pads[2].warp == warp_seq && t.pads[2].key_matched && t.pads[5].pitch == 5, "redo: moved again");
        // Again, the sequence now in C Major: from the sample's own key, not from where it was put.
        c().project.scenes[0].scale = 0;
        shift_tap(B::TopRight);
        expect(t.pads[0].pitch == 2 && t.pads[3].pitch == 2 && notice() == "5 PADS TO C MAJOR", "into C Major from its own key: +2 (" + std::to_string(t.pads[0].pitch) + ")");
        const size_t kept = c().edits.size();
        shift_tap(B::TopRight);
        expect(t.pads[0].pitch == 2 && c().edits.size() == kept, "pressed again: the same, no new undo step");
        // A tuning not known leaves FINE as it is.
        c().project.samples.edit(0).tuning_from = tuning_unknown;
        t.pads[0].fine = 7; c().send_pad(0, 0);
        c().project.scenes[0].scale = 1;
        shift_tap(B::TopRight);
        expect(t.pads[0].pitch == 5 && t.pads[0].fine == 7, "no tuning known: FINE left at 7");
        c().project.samples.edit(0).tuning_from = tuning_heard;
        // The kit's MODE on Tape no longer refuses (0.10.33 did): a moved pad stretches the Tones way.
        c().set_param(0, sampler::FollowHow, 2);
        c().project.scenes[0].scale = 0;
        shift_tap(B::TopRight);
        expect(t.pads[0].pitch == 2 && notice() == "5 PADS TO C MAJOR", "MODE on Tape: moved all the same (" + notice() + ")");
        c().set_param(0, sampler::FollowHow, 0);
        // WARP turned by hand lets go of the mark (Erase + K3 too, a turn either way).
        {
            stage_go(ui(), c().track(), StageKind::Tune);
            turn(2, card(2).value - 1);
            expect(!t.pads[0].key_matched && t.pads[1].key_matched, "WARP by hand on A01: its mark gone, A02's kept");
            now += 2500; shell->lights(*lights, now); c().close_gesture();
            undo();
            expect(t.pads[0].key_matched && t.pads[0].warp == warp_seq, "undo: A01's Warp and mark back");
        }
        // Refused, nothing changed and no undo step, in this order: no key, no tempo, no key in the sequence
        // (Chromatic), FOLLOW On.
        auto pads = t.pads;
        const size_t before = c().edits.size();
        auto unchanged = [&] {
            bool same = true;
            for (unsigned n = 0; n < sampler_pads; ++n)
                same &= t.pads[n].pitch == pads[n].pitch && t.pads[n].fine == pads[n].fine && t.pads[n].warp == pads[n].warp
                     && t.pads[n].key_matched == pads[n].key_matched && t.pads[n].own_tempo == pads[n].own_tempo;
            return same && c().edits.size() == before;
        };
        auto label = [&] { button(B::Shift, true); const auto k = drawn(); button(B::Shift, false); return k[2]; };
        c().project.samples.edit(0).key = key_none;
        c().project.samples.edit(0).tempo = 0;
        c().project.scenes[0].scale = chromatic_scale;
        c().set_param(0, sampler::Follow, 1);
        shift_tap(B::TopRight);
        expect(notice() == key_first_notice && unchanged() && key_press_state(c().project, 0) == KeyPress::NoKey, "all four: no key first (" + notice() + ")");
        c().project.samples.edit(0).key = make_key(7, true);
        shift_tap(B::TopRight);
        expect(notice() == key_tempo_notice && unchanged(), "then no tempo (" + notice() + ")");
        c().project.samples.edit(0).tempo = 930;
        const std::string chromatic = label();
        shift_tap(B::TopRight);
        expect(chromatic == "TO KEY" && key_press_label(c().project) == "TO KEY", "a Chromatic sequence: B3 TO KEY (" + chromatic + ")");
        expect(notice() == key_scale_notice && unchanged(), "then no key in the sequence (" + notice() + ")");
        c().project.scenes[0].scale = 1;
        const std::string following = label();
        shift_tap(B::TopRight);
        expect(following == "TO C MINOR" && key_press_state(c().project, 0) == KeyPress::Follow, "FOLLOW On: B3 TO C MINOR, dim (" + following + ")");
        expect(notice() == key_follow_notice && unchanged(), "then FOLLOW On (" + notice() + ")");
        c().set_param(0, sampler::Follow, 0);
        expect(key_press_state(c().project, 0) == KeyPress::Move, "FOLLOW off: the press moves again");
        // One pad of a sample: the notice says where alone.
        c().project.scenes[0].scale = 1;
        t.last_pad = 4;
        shift_tap(B::TopRight);
        expect(notice() == "TO C MINOR" && t.pads[4].pitch == 3, "one pad (A Minor into C Minor, +3): TO C MINOR (" + notice() + ")");
        t.last_pad = 0;
        // Found OS 0.10.35 replaces "off TUNE, SHIFT + B3 is not the press" (Worn PK, 2026-12-12): it is on every page of
        // a kit pad's Stage (pages() below); off a kit's pages it is still not.
        stage_go(ui(), c().track(), StageKind::Trim);
        expect(button_has_shift_job(c().project, ui(), B::TopRight, true, false), "on TRIM: SHIFT + B3 the press too (0.10.35)");
        c().open(PageId::Overview);
        expect(!button_has_shift_job(c().project, ui(), B::TopRight, true, false), "on the Overview: no SHIFT + B3 job");
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
    }

    // ---- pages ------------------------------------------------------------------------------------------------------
    // Found OS 0.10.35 (Worn PK, 2026-12-12: "Yeah, I think we can add that shift function to the other pages where you
    // would be working with a sample and assigning it to pads"): SHIFT + B3 matches the key on every page of a kit pad's
    // Stage, its label shown and lit while SHIFT is held; B1 and B2 as they were (TRIM's LOOP LOCK and NORMALIZE, LAYERS'
    // LOAD and CLEAR, the page groups elsewhere); the old sampler pages Stage stands for do the same. Chop keeps MERGE.
    void pages() {
        for (const StageKind kind : {StageKind::Trim, StageKind::Layers, StageKind::AmpEnv, StageKind::Filter, StageKind::FiltEnv,
                                     StageKind::Play, StageKind::Follow, StageKind::PadMix, StageKind::Sends, StageKind::Fx}) {
            kit_scene();
            blocks(40); // the pads sent drained, as the unit's engine takes them (a queue left full drops later commands)
            stage_go(ui(), c().track(), kind);
            const auto& t = c().track();
            const std::string name = stage_page_now(ui(), t, stage_skip(c().project, ui(), t)).key;
            expect(stage_page_now(ui(), t, stage_skip(c().project, ui(), t)).kind == kind, name + ": Stage on it");
            const auto plain = drawn();
            button(B::Shift, true);
            const auto keys = drawn();
            const bool b12 = kind == StageKind::Trim ? keys[0] == "LOOP LOCK" && keys[1] == "NORMALIZE"
                           : kind == StageKind::Layers ? keys[0] == "LOAD" && keys[1] == "CLEAR" : keys[0] == plain[0] && keys[1] == plain[1];
            expect(keys[2] == "TO C MINOR" && b12, name + ", SHIFT held: " + keys[0] + " / " + keys[1] + " / " + keys[2]);
            expect(button_has_shift_job(c().project, ui(), B::TopRight, true, false), name + ", SHIFT held: B3 lit");
            tap(B::TopRight);
            button(B::Shift, false);
            expect(t.pads[0].key_matched && t.pads[0].pitch == 5 && t.pads[5].pitch == 5 && notice() == "5 PADS TO C MINOR", name + ": SHIFT + B3 moved the sample's pads (" + notice() + ")");
            undo();
            expect(!t.pads[0].key_matched && t.pads[0].pitch == 0, name + ": one undo");
        }
        for (const PageId page : {PageId::PlayPage, PageId::PadMix, PageId::EnvelopePage}) {
            kit_scene();
            blocks(40);
            c().open(page);
            button(B::Shift, true); tap(B::TopRight); button(B::Shift, false);
            expect(ui().page == page && c().track().pads[0].key_matched, "the old sampler page " + std::string(usage_page_name(page)) + ": SHIFT + B3 the key match");
            undo();
        }
        kit_scene();
        blocks(40);
        c().open(PageId::Chop);
        button(B::Shift, true);
        expect(drawn()[2] == "MERGE", "Chop, SHIFT held: B3 MERGE as it was (" + drawn()[2] + ")");
        button(B::Shift, false);
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
    }

    // ---- cards ------------------------------------------------------------------------------------------------------
    void cards() {
        auto& p = c().project;
        auto& ref0 = p.samples[0];
        button(B::Shift, true);
        auto k1 = card(0), k2 = card(1), k3 = card(2);
        expect(k1.kind == Binding::Kind::SampleKey && k1.value == make_key(7, true) + 1 && k1.min == 0 && k1.max == 24, "SHIFT + K1 KEY: G Minor, Not set to B Minor");
        // Found OS 0.10.34 (Worn PK, 2026-12-12: "only allow whole numbers"): whole BPM, 55 to 182, one a knob step.
        expect(k2.kind == Binding::Kind::SampleTempo && k2.value == 93 && k2.min == 55 && k2.max == 182, "SHIFT + K2 BPM: 93, 55 to 182");
        bool steps = true;
        for (int pos = 0; pos <= 127; ++pos) steps &= k2.at(pos) == 55 + pos;
        expect(steps, "K2: one whole BPM a knob step, all 128 of them, 55 to 182");
        expect(k3.kind == Binding::Kind::PadBeats, "SHIFT + K3 # BEATS as before");
        size_t edits = c().edits.size();
        turn(0, make_key(5, true) + 1); // F Minor
        button(B::Shift, false);
        now += 2500; shell->lights(*lights, now); c().close_gesture();
        expect(ref0.key == make_key(5, true) && ref0.key_by_hand && !ref0.tempo_by_hand, "K1 by hand: F Minor, marked by hand");
        expect(c().edits.size() == edits + 1, "K1's turns: one undo step (" + std::to_string(c().edits.size() - edits) + ")");
        undo();
        expect(ref0.key == make_key(7, true) && !ref0.key_by_hand, "undo: G Minor from the name again");
        // K2 to 74, then the encoder a BPM at a time: 75, back to 74; one undo step.
        p.tracks[0].params[sampler::Follow] = 1;
        edits = c().edits.size();
        button(B::Shift, true);
        turn(1, 74);
        const int reached = int(ref0.tempo);
        wheel(1);
        const int up = int(ref0.tempo);
        wheel(-1);
        button(B::Shift, false);
        expect(reached == 740 && ref0.tempo_by_hand, "K2 to 74: 74 BPM exactly, by hand (" + std::to_string(reached) + " tenths)");
        expect(up == 750 && ref0.tempo == 740, "SHIFT + the encoder: a whole BPM a detent (" + std::to_string(up) + ")");
        now += 2500; shell->lights(*lights, now); c().close_gesture();
        expect(c().edits.size() == edits + 1, "K2 and the encoder: one undo step (" + std::to_string(c().edits.size() - edits) + ")");
        const auto& pad = c().track().pads[0];
        expect(pad.own_tempo == follow_tempo(110250, 740, p.tempo), "Follow: the pad's own tempo from 74 BPM (" + std::to_string(pad.own_tempo) + ")");
        undo();
        expect(ref0.tempo == 930 && !ref0.tempo_by_hand && pad.own_tempo == follow_tempo(110250, 930, p.tempo), "undo: 93 from the name, Follow with it");
        // ERASE held, then SHIFT, and K2 turned: Not set, by hand, one undo step; ERASE's release erases nothing.
        auto kept_pads = c().track().pads;
        edits = c().edits.size();
        button(B::Erase, true); button(B::Shift, true);
        knob(1, 70);
        button(B::Shift, false); button(B::Erase, false);
        bool pads_same = true;
        for (unsigned n = 0; n < sampler_pads; ++n) pads_same &= c().track().pads[n].used() == kept_pads[n].used();
        expect(ref0.tempo == 0 && ref0.tempo_by_hand && pads_same, "ERASE + SHIFT + K2: Not set, by hand, no pad erased");
        expect(button_has_shift_job(c().project, ui(), B::TopRight, true, false) && key_press_state(c().project, 0) == KeyPress::NoTempo,
               "Not set: the press waits for a tempo");
        now += 2500; shell->lights(*lights, now); c().close_gesture();
        expect(c().edits.size() == edits + 1, "ERASE + K2: one undo step");
        undo();
        expect(ref0.tempo == 930 && !ref0.tempo_by_hand, "undo: 93 from the name");
        // SHIFT first, then ERASE (SHIFT + ERASE is Copy, as printed): the turn means Not set all the same, Copy off.
        button(B::Shift, true); button(B::Erase, true);
        const bool copying = ui().copying != UiState::Copying::Off;
        knob(1, 72);
        expect(copying && ui().copying == UiState::Copying::Off && ref0.tempo == 0, "SHIFT then ERASE, K2: Copy off again, Not set");
        button(B::Erase, false); button(B::Shift, false);
        c().close_gesture();
        undo();
        // A tempo read from a name keeps its tenths and its own range; the card stands at the whole BPM nearest, in range.
        p.samples.edit(0).tempo = 1146;
        button(B::Shift, true);
        expect(card(1).value == 115, "a name's 114.6: the card at 115");
        p.samples.edit(0).tempo = 2400;
        expect(card(1).value == 182, "a name's 240: the card at its top, 182");
        p.samples.edit(0).tempo = 590;
        expect(card(1).value == 59, "a name's 59: 59");
        button(B::Shift, false);
        p.samples.edit(0).tempo = 930;
        // Turned to the bottom: Not set, by hand (the name no longer fills it in).
        button(B::Shift, true);
        turn(0, 0);
        button(B::Shift, false);
        expect(ref0.key == key_none && ref0.key_by_hand, "K1 at its bottom: Not set, by hand");
        c().close_gesture();
        undo();
        p.tracks[0].params[sampler::Follow] = 0;
        expect(ref0.key == make_key(7, true), "undo: G Minor");
    }

    // ---- record -----------------------------------------------------------------------------------------------------
    // Found OS 0.10.34, one-step recording (Worn PK, 2026-12-12: "Hit Sample Record and record is armed versus the double
    // tap"): SAMPLE RECORD on a kit's empty last pad arms the take there at once, waiting for the threshold; another pad
    // tapped before it starts moves it there; a last pad holding a sound waits for a tap, as before.
    void record() {
        using State = TakeRecorder::State;
        auto& t = c().track();
        ui().settings.input.threshold = -20; // a level the silence here never reaches: it waits
        ui().settings.input.source = InputSource::Mic;
        t.bank = 0;
        t.last_pad = 6; // A07, empty
        expect(!t.pads[6].used() && !t.pads[9].used(), "A07 and A10 empty");
        c().open(PageId::Stage);
        tap(B::SampleRecord);
        blocks(4);
        expect(ui().page == PageId::Record && ui().rec_pad == 6 && ui().rec_slot >= 0 && host.recorder().state() == State::Armed,
               "SAMPLE RECORD on an empty A07: Record open, the take armed there, waiting (" + std::to_string(ui().rec_pad) + ", page "
                   + std::string(usage_page_name(ui().page)) + ", slot " + std::to_string(ui().rec_slot) + ", state " + std::to_string(int(host.recorder().state())) + ")");
        expect(notice() == "Waiting, to A07", "its notice: Waiting, to A07 (" + notice() + ")");
        const int slot = ui().rec_slot;
        tap_pad(9);
        blocks(4);
        bool pending = false;
        for (const auto& f : c().pending_files) pending |= f.slot == slot && f.pad == 9;
        expect(ui().rec_pad == 9 && ui().rec_slot == slot && t.last_pad == 9 && pending && host.recorder().state() == State::Armed,
               "A10 tapped before it starts: the take moved there, the same slot, still waiting");
        expect(notice() == "Waiting, to A10", "its notice: Waiting, to A10 (" + notice() + ")");
        tap(B::SampleRecord); // on Record: the armed take called off, back to the pad's page
        blocks(60);
        expect(host.recorder().state() == State::Idle && ui().rec_slot < 0 && ui().page != PageId::Record, "SAMPLE RECORD again: called off, Record left");
        // A last pad holding a sound: Record opens and waits for a tap.
        t.last_pad = 0;
        c().open(PageId::Stage);
        tap(B::SampleRecord);
        blocks(4);
        expect(ui().page == PageId::Record && ui().rec_slot < 0 && host.recorder().state() == State::Idle, "A01 holds a sound: nothing armed, a tap waited for");
        tap(B::SampleRecord);
        blocks(4);
        ui().settings.input.threshold = -30;
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
    }

    // ---- leave ------------------------------------------------------------------------------------------------------
    // Found OS 0.10.35 (Worn PK, 2026-12-12: "this should be automatic and not require the user to hit stop. that's dumb
    // and unintuitive"): leaving Record ends what is there: an armed take let go, its slot freed; one recording stopped
    // and kept, as STOP does. SAMPLE RECORD's light never flashes off Record.
    int light(B b) { // the button's light now, read from what a fresh set of lights would send
        auto probe = std::make_unique<SurfaceLights>();
        shell->lights(*probe, now);
        int value = -1;
        probe->update([&](const MidiPacket& m) { if (m.bytes[1] == surface_buttons[size_t(b)].number) value = m.bytes[2]; return true; }, 1000);
        return value;
    }
    void leave() {
        using State = TakeRecorder::State;
        auto& t = c().track();
        ui().settings.input.threshold = -20; // it waits
        ui().settings.input.source = InputSource::Mic;
        t.bank = 0; t.last_pad = 6; // A07, empty
        c().open(PageId::Stage);
        tap(B::SampleRecord);
        blocks(4);
        const int slot = ui().rec_slot;
        expect(ui().page == PageId::Record && slot >= 0 && host.recorder().state() == State::Armed, "armed on A07, waiting");
        const int on_a = light(B::SampleRecord);
        now += 250;
        const int on_b = light(B::SampleRecord);
        expect(on_a != on_b, "on Record, armed: SAMPLE RECORD flashes");
        c().open(PageId::InputConfig); // Record's B2 INPUT: still Record
        blocks(10);
        expect(host.recorder().state() == State::Armed && ui().rec_slot == slot, "Input Config (Record's B2): the take still waits");
        c().open(PageId::Stage); // left by another page, nothing pressed to stop it
        const int off_a = light(B::SampleRecord);
        now += 250;
        const int off_b = light(B::SampleRecord);
        expect(off_a == off_b, "off Record, the recorder not yet told: the light does not flash");
        blocks(60);
        expect(host.recorder().state() == State::Idle && ui().rec_slot < 0 && !c().project.samples[unsigned(slot)].used() && !t.pads[6].used(),
               "Record left with a take armed: let go, its slot free, A07 empty");
        expect(!c().host_recording(), "and nothing holds Autosave back as recording");
        // A take recording: stopped and kept.
        t.last_pad = 6;
        c().open(PageId::Stage);
        tap(B::SampleRecord);
        blocks(4);
        tap(B::WheelPush); // at once
        blocks(40);
        expect(host.recorder().state() == State::Recording, "the encoder: recording");
        const int kept = ui().rec_slot;
        c().open(PageId::Overview);
        blocks(60);
        expect(host.recorder().state() != State::Recording && host.recorder().state() != State::Armed && host.recorder().frames() > 0
                   && ui().rec_slot == kept && kept >= 0,
               "Record left while recording: stopped, the take kept (state " + std::to_string(int(host.recorder().state())) + ")");
        ui().settings.input.threshold = -30;
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
    }

    // ---- takes ------------------------------------------------------------------------------------------------------
    static std::time_t utc(int year, int month, int day, int hour) {
        std::tm t {};
        t.tm_year = year - 1900; t.tm_mon = month - 1; t.tm_mday = day; t.tm_hour = hour;
        return timegm(&t);
    }
    void takes() {
        const auto late = utc(2026, 12, 13, 2); // 7 pm on the 12th in Arizona
        expect(take_day(late, 0).folder == "2026_12_13" && take_day(late, 0).prefix == "261213", "UTC: 2026_12_13, 261213");
        expect(take_day(late, -7).folder == "2026_12_12" && take_day(late, -7).prefix == "261212", "UTC-7: 2026_12_12, 261212");
        expect(take_day(utc(2026, 12, 12, 12), 14).folder == "2026_12_13", "UTC+14: the next day");
        expect(take_day(utc(2026, 12, 31, 23), 2).folder == "2027_01_01" && take_day(utc(2026, 12, 31, 23), 2).prefix == "270101", "over the year's end");
        const std::string card = (folder / "card").string();
        expect(takes_folder(card) == card + "/MPC-Sample/Samples/SamplesToChop", "the folder: MPC-Sample/Samples/SamplesToChop");
        expect(takes_folder("").empty() && take_path("", late, -7).empty(), "no card: no file");
        const std::string first = take_path(card, late, -7);
        expect(first == (chop / "261212-1-xxxbpm-yy.wav").string(), "the first take that day: 261212-1-xxxbpm-yy.wav (" + first + ")");
        touch(chop / "261212-1-74bpm-Fm.wav");   // take 1, renamed on the Mac
        touch(chop / "261212-2-xxxbpm-yy.wav");  // take 2
        touch(chop / "._261212-3-xxxbpm-yy.wav"); // the Mac's own beside it: not a take
        touch(chop / "261211-3-xxxbpm-yy.wav");  // another day's
        const std::string next = take_path(card, late, -7);
        expect(next == (chop / "261212-3-xxxbpm-yy.wav").string(), "the next: 3, past a renamed 1 and a 2 (" + fs::path(next).filename().string() + ")");
        const std::string other = take_path(card, late, 0);
        expect(other == (folder / "card" / "MPC-Sample" / "Samples" / "SamplesToChop" / "2026_12_13" / "261213-1-xxxbpm-yy.wav").string()
                   && fs::is_directory(fs::path(other).parent_path()),
               "another day: its folder made, 1 again");
        expect(take_prefix("261212-1-xxxbpm-yy.wav") == "261212-1-" && take_prefix("261212-12-74bpm-Fm.wav") == "261212-12-"
                   && take_prefix("26121-1-x.wav").empty() && take_prefix("261212-x-1.wav").empty() && take_prefix("TAKE 1.wav").empty(),
               "a take's first part: 6 digits, a number");
    }

    // ---- banks ------------------------------------------------------------------------------------------------------
    // Found OS 0.10.42 (Worn PK, 2026-12-17: "when you press pad bank it still shows the previous sample pad selected
    // ... Expectation is Bank C shows C01 by default"): every way a kit's bank changes puts its first pad in hand.
    void banks() {
        auto& t = c().project.tracks[0];
        load_sound(t, EngineKind::Sampler, 0);
        ui().track = 0;
        c().open(PageId::Stage);
        t.bank = 0; t.last_pad = 4; // A05 in hand
        tap(B::PadBank);
        expect(t.bank == 1 && t.last_pad == 16, "PAD BANK: bank B, B01 in hand (" + std::to_string(t.bank) + ", " + std::to_string(t.last_pad) + ")");
        tap(B::PadBank);
        expect(t.bank == 2 && t.last_pad == 32, "PAD BANK again: bank C, C01 (" + std::to_string(t.last_pad) + ")");
        tap(B::Plus);
        expect(t.bank == 3 && t.last_pad == 48, "Stage's +: bank D, D01 (" + std::to_string(t.last_pad) + ")");
        button(B::PadBank, true); tap(B::Minus); button(B::PadBank, false);
        expect(t.bank == 2 && t.last_pad == 32, "PAD BANK held + minus: bank C, C01 (" + std::to_string(t.last_pad) + ")");
        t.bank = 0; t.last_pad = 0;
    }

    // ---- zone -------------------------------------------------------------------------------------------------------
    void zone() {
        Settings s;
        expect(s.time_zone == 0 && s.value_text(Settings::TimeZone) == "UTC", "TIME ZONE starts at UTC");
        expect(std::string(Settings::row_name(Settings::TimeZone)) == "Time zone" && s.choices(Settings::TimeZone) == 27, "Time zone: 27 values");
        s.set_choice(Settings::TimeZone, 5);
        expect(s.time_zone == -7 && s.value_text(Settings::TimeZone) == "UTC-7", "UTC-7");
        for (int n = 0; n < 40; ++n) s.step(Settings::TimeZone, 1);
        expect(s.time_zone == 14 && s.value_text(Settings::TimeZone) == "UTC+14", "stops at UTC+14");
        for (int n = 0; n < 40; ++n) s.step(Settings::TimeZone, -1);
        expect(s.time_zone == -12, "stops at UTC-12");
        s.time_zone = -7;
        Settings read;
        read.read(s.text());
        expect(read.time_zone == -7, "kept in the settings file (time_zone=-7)");
        Settings old;
        old.read("palette=1\n");
        expect(old.time_zone == 0, "a settings file from before: UTC");
        // Found OS 0.10.40 (Worn PK, 2026-12-15): SAVE AS's SUGGEST, the name in the box and then today's date as
        // "yy-mmdd", by the clock and TIME ZONE a take's name uses; no word list.
        c().ui.settings.time_zone = -7;
        c().name_project(true);
        const std::string day = take_day(std::time(nullptr), -7).prefix;
        std::array<const char*, max_suggestions> names {};
        const unsigned count = name_suggestions(c().ui.name, names);
        expect(c().ui.name.target == NameTarget::ProjectSaveAs && count == 2 && std::string(names[1]) == day.substr(0, 2) + "-" + day.substr(2),
               "SAVE AS suggests today, yy-mmdd: " + std::string(count > 1 ? names[1] : "none") + " (" + std::to_string(count) + " names)");
        c().ui.name = NameEntry {};
        c().ui.settings.time_zone = 0;
    }

    // ---- rename -----------------------------------------------------------------------------------------------------
    void rename() {
        auto& p = c().project;
        auto& t = p.tracks[1];
        load_sound(t, EngineKind::Sampler, 0);
        struct Slot { unsigned slot; const char* file; int key; unsigned tempo; };
        const Slot slots[] {
            {10, "261212-11-xxxbpm-yy.wav", make_key(5, true), 740},  // both by hand: 261212-11-74bpm-Fm
            {11, "261212-12-xxxbpm-yy.wav", key_none, 925},           // the tempo alone: 261212-12-92.5bpm-yy
            {12, "Loop2-93bpm-Gm.wav", make_key(5, true), 0},        // no placeholder: as it is
            {13, "261212-13-xxxbpm-yy.wav", make_key(5, true), 0},   // another project names it: as it is
            {14, "261212-14-xxxbpm-yy.wav", key_none, 0},            // nothing by hand: as it is
            {15, "261212-15-xxxbpm-yy.wav", make_key(5, true), 740}, // the new name taken: as it is
        };
        for (const auto& s : slots) {
            touch(chop / s.file);
            auto& ref = p.samples.edit(s.slot);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (chop / s.file).c_str());
            std::snprintf(ref.name, sizeof(ref.name), "%s", fs::path(s.file).stem().c_str());
            read_sample_name(ref);
            if (s.key != key_none) { ref.key = int8_t(s.key); ref.key_by_hand = true; }
            if (s.tempo) { ref.tempo = uint16_t(s.tempo); ref.tempo_by_hand = true; }
            t.pads[s.slot - 10].sample = uint16_t(s.slot);
        }
        touch(chop / "261212-15-74bpm-Fm.wav");
        { // Another project naming take 13.
            auto other = std::make_unique<Project>();
            auto bank = std::make_unique<PatternBank>();
            starting_project(*other, *bank);
            std::snprintf(other->samples.edit(0).path, sizeof(SampleRef::path), "%s", (chop / "261212-13-xxxbpm-yy.wav").c_str());
            load_sound(other->tracks[0], EngineKind::Sampler, 0);
            other->tracks[0].pads[0].sample = 0;
            const auto bytes = save_project(*other, *bank);
            fs::create_directories(projects / "Older");
            std::ofstream(projects / "Older" / "B.mldp", std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        }
        const fs::path own = projects / "A.mldp";
        expect(sample_named_elsewhere(projects.string(), own.string(), (chop / "261212-13-xxxbpm-yy.wav").string()), "B.mldp, a folder down, names take 13");
        expect(!sample_named_elsewhere(projects.string(), own.string(), (chop / "261212-11-xxxbpm-yy.wav").string()), "no other project names take 11");
        c().save_project_to(own.string());
        for (int n = 0; n < 40; ++n) { store->service(*platform); now += 1; shell->lights(*lights, now); }
        auto at = [&](unsigned slot) { return std::string(p.samples[slot].path); };
        expect(fs::exists(chop / "261212-11-74bpm-Fm.wav") && !fs::exists(chop / "261212-11-xxxbpm-yy.wav") && at(10) == (chop / "261212-11-74bpm-Fm.wav").string(),
               "take 11: renamed 261212-11-74bpm-Fm, the project's path with it (" + at(10) + ")");
        expect(std::string(p.samples[10].name) == "261212-11-74bpm-Fm", "and its name");
        expect(fs::exists(chop / "261212-12-92.5bpm-yy.wav") && at(11) == (chop / "261212-12-92.5bpm-yy.wav").string(), "take 12: its tempo alone filled in");
        expect(at(12) == (chop / "Loop2-93bpm-Gm.wav").string() && fs::exists(chop / "Loop2-93bpm-Gm.wav"), "a name with no placeholder: left");
        expect(at(13) == (chop / "261212-13-xxxbpm-yy.wav").string() && fs::exists(chop / "261212-13-xxxbpm-yy.wav"), "named by another project: left");
        expect(at(14) == (chop / "261212-14-xxxbpm-yy.wav").string(), "nothing set by hand: left");
        expect(at(15) == (chop / "261212-15-xxxbpm-yy.wav").string() && fs::exists(chop / "261212-15-xxxbpm-yy.wav"), "its new name taken: left");
        std::ifstream in(own, std::ios::binary);
        const std::string saved {std::istreambuf_iterator<char>(in), {}};
        expect(saved.find("261212-11-74bpm-Fm.wav") != std::string::npos && saved.find("261212-11-xxxbpm-yy.wav") == std::string::npos,
               "the saved project names the new file, not the old");
        c().save_project_to(own.string());
        expect(at(10) == (chop / "261212-11-74bpm-Fm.wav").string(), "saved again: nothing more to fill");
        // Found OS 0.10.34 (Worn PK, 2026-12-12: "yes, follow changes"): a take's name follows later changes by hand, Not
        // set putting the placeholder back; any other name only has its placeholders filled.
        struct Later { unsigned slot; const char* file; int key; bool key_hand; unsigned tempo; bool tempo_hand; const char* want; };
        const Later later[] {
            {16, "261212-16-114.6bpm-Gbm.wav", key_none, false, 1150, true, "261212-16-115bpm-Gbm.wav"}, // his take, 115 set
            {17, "261212-17-74bpm-Fm.wav", key_none, false, 0, true, "261212-17-xxxbpm-Fm.wav"},       // its tempo Not set
            {18, "261212-18-74bpm-Fm.wav", key_none, true, 0, false, "261212-18-74bpm-yy.wav"},        // its key Not set
            {19, "261212-19-74bpm-Fm.wav", make_key(10, true), true, 1000, true, "261212-19-100bpm-Bbm.wav"}, // both changed
            {20, "Loop3-93bpm-Gm.wav", make_key(2, true), true, 1000, true, "Loop3-93bpm-Gm.wav"},  // not a take: as it is
            {21, "261212-21-74bpm-Fm.wav", make_key(5, true), true, 740, true, "261212-21-74bpm-Fm.wav"}, // set to the same
        };
        for (const auto& l : later) {
            touch(chop / l.file);
            auto& ref = p.samples.edit(l.slot);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (chop / l.file).c_str());
            std::snprintf(ref.name, sizeof(ref.name), "%s", fs::path(l.file).stem().c_str());
            read_sample_name(ref);
            if (l.key_hand) { ref.key = int8_t(l.key); ref.key_by_hand = true; }
            if (l.tempo_hand) { ref.tempo = uint16_t(l.tempo); ref.tempo_by_hand = true; }
            t.pads[l.slot - 10].sample = uint16_t(l.slot);
        }
        c().save_project_to(own.string());
        for (const auto& l : later)
            expect(at(l.slot) == (chop / l.want).string() && fs::exists(chop / l.want),
                   std::string(l.file) + " saved: " + fs::path(at(l.slot)).filename().string() + " (want " + l.want + ")");
        expect(take_name_with("261212-1-114.6bpm-Gbm", make_key(6, true), false, 1150, true) == "261212-1-115bpm-Gbm"
                   && take_name_with("261212-1-Fm-74bpm", make_key(10, true), true, 0, false) == "261212-1-Bbm-74bpm"
                   && take_name_with("261212-1-74bpm-Fm-vocal", key_none, true, 1200, true) == "261212-1-120bpm-yy-vocal",
               "a take's parts found where they are: tempo, the key beside it, before or after");
        // Found OS 1.0.1: nothing outside the card is renamed, the MPC's internal drive above all: not a placeholder filled,
        // not a take's name followed, and a folder there named as Found OS's own changes nothing. Nor through a link on
        // the card, or a ".." out of it. The project still keeps the key and tempo set by hand.
        const fs::path inside = folder / "internal", like = inside / "FoundOS" / "Samples" / "Edits";
        fs::create_directories(like);
        std::error_code linked;
        fs::create_directory_symlink(inside, folder / "card" / "Link", linked);
        struct Off { unsigned slot; fs::path dir; const char* file; };
        const Off off[] {
            {22, inside, "Loop9-xxxbpm-yy.wav"}, {23, inside, "261212-23-74bpm-Gm.wav"}, {24, like, "Loop8-Trimmed.wav"},
            {25, folder / "card" / "Link", "Loop7-xxxbpm-yy.wav"}, {26, folder / "card" / ".." / "internal", "Loop6-xxxbpm-yy.wav"},
        };
        expect(!linked, "the link out of the card made");
        for (const auto& o : off) {
            touch(o.dir / o.file);
            auto& ref = p.samples.edit(o.slot);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (o.dir / o.file).c_str());
            std::snprintf(ref.name, sizeof(ref.name), "%s", fs::path(o.file).stem().c_str());
            ref.key = int8_t(make_key(5, true)); ref.key_by_hand = true;
            ref.tempo = 900; ref.tempo_by_hand = true;
            t.pads[o.slot - 10].sample = uint16_t(o.slot);
        }
        auto listing = [&] {
            std::vector<std::string> names;
            for (const auto& entry : fs::recursive_directory_iterator(inside)) names.push_back(entry.path().string());
            std::sort(names.begin(), names.end());
            return names;
        };
        const auto names_before = listing();
        c().save_project_to(own.string());
        expect(listing() == names_before && names_before.size() == 8, "the internal drive's names as they were (" + std::to_string(names_before.size()) + ")");
        for (const auto& o : off)
            expect(at(o.slot) == (o.dir / o.file).string() && p.samples[o.slot].key == make_key(5, true) && p.samples[o.slot].tempo == 900,
                   std::string(o.file) + " off the card: its name kept, its key and tempo in the project (" + at(o.slot) + ")");
        for (const auto& o : off) { t.pads[o.slot - 10] = PadSound {}; p.samples.edit(o.slot) = SampleRef {}; }
        fs::remove(folder / "card" / "Link");
        for (const auto& l : later) { t.pads[l.slot - 10] = PadSound {}; p.samples.edit(l.slot) = SampleRef {}; }
        for (const auto& s : slots) { t.pads[s.slot - 10] = PadSound {}; p.samples.edit(s.slot) = SampleRef {}; }
    }

    // ---- made -------------------------------------------------------------------------------------------------------
    // Found OS 0.10.35 (his 0.10.34 note 9: "I have key and BPM set for the trimmed sample and saving the project did not
    // update the name. Most likely because it has --trimmed in the name"): a file Found OS made (in its Samples folder, or
    // a take by its name) follows what a hand sets as the project is saved, rebuilt as <title>-<tempo>bpm-<key>[-<rest>]
    // where a part is missing; his own files keep their names but for placeholders. Same guards as takes.
    void made() {
        auto& p = c().project;
        auto& t = p.tracks[1];
        load_sound(t, EngineKind::Sampler, 0);
        const fs::path edits = folder / "card" / "FoundOS" / "Samples" / "Edits", recorded = folder / "card" / "FoundOS" / "Samples" / "Recorded";
        fs::create_directories(edits); fs::create_directories(recorded);
        struct Made { unsigned slot; fs::path dir; const char* file; int key; bool key_hand; unsigned tempo; bool tempo_hand; const char* want; };
        const Made made[] {
            {30, edits, "Lantern-120.00bpm--trimmed 2.wav", make_key(0, true), true, 0, false, "Lantern-120.00bpm-Cm-trimmed 2.wav"}, // his report's shape
            {31, edits, "Lantern-120.00bpm-Cm-Trimmed.wav", key_none, false, 1000, true, "Lantern-100bpm-Cm-Trimmed.wav"},
            {32, edits, "Brk 5-Trimmed.wav", make_key(9, true), true, 900, true, "Brk 5-90bpm-Am-Trimmed.wav"},             // no part: rebuilt
            {33, edits, "Brk 6-Slice 2.wav", key_none, false, 900, true, "Brk 6-90bpm-yy-Slice 2.wav"},                    // the tempo alone
            {34, recorded, "RESAMPLE 2-90bpm-Cm.wav", make_key(2, true), true, 0, false, "RESAMPLE 2-90bpm-Dm.wav"},       // a resample
            {35, chop, "Loop5-Slice 2.wav", make_key(9, true), true, 900, true, "Loop5-Slice 2.wav"},                      // his own: as it is
            {36, chop, "Loop6-xxxbpm-yy.wav", make_key(9, true), true, 900, true, "Loop6-90bpm-Am.wav"},                   // his own: placeholders filled
        };
        for (const auto& m : made) {
            touch(m.dir / m.file);
            auto& ref = p.samples.edit(m.slot);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (m.dir / m.file).c_str());
            std::snprintf(ref.name, sizeof(ref.name), "%s", fs::path(m.file).stem().c_str());
            read_sample_name(ref);
            if (m.key_hand) { ref.key = int8_t(m.key); ref.key_by_hand = true; }
            if (m.tempo_hand) { ref.tempo = uint16_t(m.tempo); ref.tempo_by_hand = true; }
            t.pads[m.slot - 30].sample = uint16_t(m.slot);
        }
        touch(edits / "Brk 7-90bpm-Am-Trimmed.wav"); // the name it would take, already there
        {
            auto& ref = p.samples.edit(37);
            ref = SampleRef {};
            std::snprintf(ref.path, sizeof(ref.path), "%s", (edits / "Brk 7-Trimmed.wav").c_str());
            touch(edits / "Brk 7-Trimmed.wav");
            ref.key = int8_t(make_key(9, true)); ref.key_by_hand = true; ref.tempo = 900; ref.tempo_by_hand = true;
            t.pads[7].sample = 37;
        }
        expect(found_os_made((edits / "x.wav").string()) && found_os_made((chop / "261212-4-xxxbpm-yy.wav").string())
                   && !found_os_made((chop / "Loop5.wav").string()) && found_os_made("/s/Edits/x.wav", "/s") && !found_os_made("/sx/x.wav", "/s"),
               "made by Found OS: its Samples folder and takes; his own folders not");
        const fs::path own = projects / "M.mldp";
        c().save_project_to(own.string());
        for (const auto& m : made)
            expect(std::string(p.samples[m.slot].path) == (m.dir / m.want).string() && fs::exists(m.dir / m.want),
                   std::string(m.file) + " saved: " + fs::path(p.samples[m.slot].path).filename().string() + " (want " + m.want + ")");
        expect(std::string(p.samples[37].path) == (edits / "Brk 7-Trimmed.wav").string() && fs::exists(edits / "Brk 7-Trimmed.wav"),
               "its new name taken: left as it is");
        for (unsigned n = 0; n < 8; ++n) t.pads[n] = PadSound {};
        for (unsigned n = 30; n < 38; ++n) p.samples.edit(n) = SampleRef {};
    }

    // ---- found ------------------------------------------------------------------------------------------------------
    void found() {
        const fs::path dir = folder / "found";
        fs::create_directories(dir);
        touch(dir / "261212-7-80bpm-Am.wav");
        touch(dir / "261212-8-a.wav"); touch(dir / "261212-8-b.wav");
        touch(dir / "._261212-9-xxxbpm-yy.wav");
        touch(dir / "261212-10-74bpm-Fm.aif");
        touch(dir / "261212-11-xxxbpm-yy.wav");
        expect(renamed_take((dir / "261212-7-xxxbpm-yy.wav").string()) == (dir / "261212-7-80bpm-Am.wav").string(), "take 7 renamed on the Mac: found");
        expect(renamed_take((dir / "261212-8-xxxbpm-yy.wav").string()).empty(), "two that fit: none");
        expect(renamed_take((dir / "261212-9-xxxbpm-yy.wav").string()).empty(), "a ._ file alone: none");
        expect(renamed_take((dir / "261212-10-xxxbpm-yy.wav").string()).empty(), "another kind of file: none");
        expect(renamed_take((dir / "261212-11-xxxbpm-yy.wav").string()).empty(), "still where it was: nothing to find");
        expect(renamed_take((dir / "Loop-xxxbpm-yy.wav").string()).empty(), "not a take's name: none");
        SampleRef ref;
        std::snprintf(ref.path, sizeof(ref.path), "%s", (dir / "261212-7-xxxbpm-yy.wav").c_str());
        read_sample_name(ref);
        expect(ref.key == key_none && ref.tempo == 0, "before: not set");
        follow_renamed(ref, renamed_take(ref.path));
        read_sample_name(ref);
        expect(std::string(ref.path) == (dir / "261212-7-80bpm-Am.wav").string() && ref.key == make_key(9, true) && ref.tempo == 800
                   && std::string(ref.name) == "261212-7-80bpm-Am",
               "followed: its path, name, A Minor and 80 BPM from its new name");
        SampleRef hand;
        std::snprintf(hand.path, sizeof(hand.path), "%s", (dir / "261212-7-xxxbpm-yy.wav").c_str());
        hand.key = make_key(2, true); hand.key_by_hand = true;
        follow_renamed(hand, renamed_take(hand.path));
        read_sample_name(hand);
        expect(hand.key == make_key(2, true) && hand.tempo == 800, "a key set by hand stays; the tempo from the new name");
    }

    // ---- file -------------------------------------------------------------------------------------------------------
    void file() {
        auto project = std::make_unique<Project>();
        auto bank = std::make_unique<PatternBank>();
        starting_project(*project, *bank);
        auto& a = project->samples.edit(3);
        std::snprintf(a.path, sizeof(a.path), "/card/x/261212-1-74bpm-Fm.wav");
        a.key = make_key(5, true); a.key_by_hand = true; a.tempo = 740; a.tempo_by_hand = true; a.name_read = true;
        a.tuning = -24; a.tuning_from = tuning_named; a.sound_read = true;
        auto& b = project->samples.edit(4000);
        std::snprintf(b.path, sizeof(b.path), "/card/x/Loop.wav");
        b.name_read = true; b.sound_read = true; b.tuning = 9; b.tuning_from = tuning_heard;
        load_sound(project->tracks[2], EngineKind::Sampler, 0); // Found OS 0.10.34: a pad moved into the key, kept in PMAT
        project->tracks[2].pads[5].sample = 3; project->tracks[2].pads[5].key_matched = true;
        project->tracks[2].pads[6].sample = 3;
        const auto bytes = save_project(*project, *bank);
        auto back = std::make_unique<Project>();
        auto back_bank = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_bank).empty(), "SKEY: the file opens");
        const auto& ra = back->samples[3];
        const auto& rb = back->samples[4000];
        expect(ra.key == make_key(5, true) && ra.key_by_hand && ra.tempo == 740 && ra.tempo_by_hand && ra.name_read && ra.tuning == -24
                   && ra.tuning_from == tuning_named && ra.sound_read,
               "SKEY: a take's key, tempo, tuning and what set them, back");
        expect(rb.key == key_none && rb.tempo == 0 && !rb.key_by_hand && rb.name_read && rb.tuning == 9 && rb.tuning_from == tuning_heard,
               "SKEY: a slot past 64, its heard tuning");
        expect(back->tracks[2].pads[5].key_matched && !back->tracks[2].pads[6].key_matched, "PMAT: the moved pad marked, its neighbour not");
        // An older build's file: the section left out, as a build before 0.10.33 writes it.
        std::vector<uint8_t> older(bytes.begin(), bytes.begin() + 8);
        bool cut = false;
        for (size_t at = 8; at + 8 <= bytes.size();) {
            const uint32_t n = uint32_t(bytes[at + 4]) | uint32_t(bytes[at + 5]) << 8 | uint32_t(bytes[at + 6]) << 16 | uint32_t(bytes[at + 7]) << 24;
            const bool skey = !std::memcmp(&bytes[at], "SKEY", 4) || !std::memcmp(&bytes[at], "PMAT", 4); // and 0.10.34's
            if (!skey) older.insert(older.end(), bytes.begin() + std::ptrdiff_t(at), bytes.begin() + std::ptrdiff_t(at + 8 + n));
            cut |= skey;
            at += 8 + n;
        }
        auto old = std::make_unique<Project>();
        expect(cut && load_project(older, *old, *back_bank).empty(), "an older build's file opens");
        const auto& o = old->samples[3];
        expect(!old->tracks[2].pads[5].key_matched && old->tracks[2].pads[5].used(), "an older build's file: no pad marked moved");
        expect(std::string(o.path) == "/card/x/261212-1-74bpm-Fm.wav" && o.key == key_none && o.tempo == 0 && !o.key_by_hand && !o.tempo_by_hand
                   && !o.name_read && !o.sound_read && o.tuning_from == tuning_unknown,
               "an older build's file: nothing set, its name and sound to read");
        // Nothing read and nothing by hand: no section at all.
        auto plain = std::make_unique<Project>();
        starting_project(*plain, *bank);
        std::snprintf(plain->samples.edit(0).path, sizeof(SampleRef::path), "/card/x/Kick.wav");
        const auto plain_bytes = save_project(*plain, *bank);
        const std::string tag = "SKEY";
        expect(std::search(plain_bytes.begin(), plain_bytes.end(), tag.begin(), tag.end()) == plain_bytes.end(), "no key read: no SKEY written");
    }

    // ---- heard ------------------------------------------------------------------------------------------------------
    void heard() {
        library = std::make_unique<SampleLibrary>(host);
        shell->set_library(library.get());
        // 16 s: C#m F#m A G# twice, two seconds each, over a click every half second (120 BPM).
        auto progression = [] {
            const std::initializer_list<std::initializer_list<double>> chords {{49, 56, 61, 64}, {54, 57, 61, 66}, {57, 61, 64, 69}, {56, 60, 63, 68}};
            std::vector<float> x;
            for (int round = 0; round < 2; ++round)
                for (const auto& notes : chords) {
                    std::vector<float> part(88200);
                    for (double note : notes) {
                        const double f = 440.0 * std::pow(2.0, (note - 69) / 12);
                        for (size_t n = 0; n < part.size(); ++n) {
                            double v = 0;
                            for (int h = 1; h <= 6; ++h) v += std::sin(2 * M_PI * f * h * double(n) / 44100) / (h * h);
                            part[n] += float(0.15 * v);
                        }
                    }
                    x.insert(x.end(), part.begin(), part.end());
                }
            for (size_t n = 0; n < x.size(); ++n) if (n % 22050 < 300) x[n] += float(0.9 * (1.0 - double(n % 22050) / 300.0) * ((n / 7) % 2 ? 1 : -1));
            return x;
        }();
        const uint32_t frames = uint32_t(progression.size());
        library->heard_for_check(20, progression);
        auto& p = c().project;
        auto& t = p.tracks[0];
        load_sound(t, EngineKind::Sampler, 0);
        t.kit_kind = KitType::Sample;
        for (auto& pad : t.pads) pad = PadSound {};
        const fs::path take = chop / "261213-1-xxxbpm-yy.wav";
        touch(take);
        auto& ref = p.samples.edit(20);
        ref = SampleRef {};
        std::snprintf(ref.path, sizeof(ref.path), "%s", take.c_str());
        std::snprintf(ref.name, sizeof(ref.name), "%s", take.stem().c_str());
        ref.frames = frames;
        read_sample_name(ref);
        t.pads[0].sample = 20;
        t.last_pad = 0;
        p.tracks[0].params[sampler::Follow] = 0;
        c().send_pad(0, 0);
        c().select_track(0);
        c().open(PageId::Stage);
        stage_go(ui(), c().track(), StageKind::Tune);
        const LoadedSample loaded = library->slot(20);
        const HeardKeys keys = heard_keys_of(t.pads[0], loaded.chords, loaded.frames);
        const HeardTempo tempo = heard_tempo(t.pads[0], loaded.beats, loaded.frames);
        const int8_t csm = make_key(1, true);
        expect(keys.found() && keys.chords == 8 && keys.option[0].key == csm && keys.option[0].fit == 8,
               "heard: 8 of 8 fit C#m (" + std::to_string(keys.option[0].fit) + " of " + std::to_string(keys.chords) + " fit " + key_short(keys.option[0].key) + ")");
        const int second = keys.option[1].key;
        expect(second >= 0 && keys.option[1].fit < 8 && (second < 12 ? second : (second + 3) % 12) != 4, "a second option, not E major's notes again");
        expect(!tempo.exact && std::abs(int(tempo.tenths) - 1200) <= 24, "heard: ~120 BPM from its beats (" + std::to_string(tempo.tenths) + " tenths)");
        const auto parts = key_line(ref, 0, 0, &keys, tempo);
        std::string line;
        for (const auto& part : parts) line += part.text + "|";
        expect(parts.size() == 6 && parts[1].kind == KeyLinePart::Kind::Count && parts[1].text == "8 of 8 fit" && parts[2].text == "C#m"
                   && parts[5].text.find("~") != std::string::npos && parts[5].text.find("BPM") != std::string::npos,
               "TUNE's line: " + line);
        const auto compact = key_line(ref, 0, 0, &keys, tempo, true);
        expect(compact.size() == 6 && compact[1].text == "8/8", "compact: 8/8 (" + compact[1].text + ")");
        // Found OS 0.10.40 ("tempo doesn't need a tenth"): his take's 133.6 BPM heard reads ~134, as # BEATS's 92.4 reads 92.
        const auto whole = key_line(ref, 0, 0, &keys, HeardTempo {1336, false}, true), beat = key_line(ref, 0, 0, &keys, HeardTempo {924, true}, true);
        const std::string dot = "\xc2\xb7  ";
        expect(whole.back().text == dot + "~134 BPM" && beat.back().text == dot + "92 BPM",
               "heard tempo in whole BPM: " + whole.back().text + ", " + beat.back().text);
        // Shown is all: drawn, passes later and saved, nothing is set and the take keeps its name.
        drawn();
        for (int n = 0; n < 20; ++n) { now += 50; shell->lights(*lights, now); }
        c().save_project_to((projects / "Heard.mldp").string());
        for (int n = 0; n < 40; ++n) { store->service(*platform); now += 1; shell->lights(*lights, now); }
        expect(ref.key == key_none && !ref.key_by_hand && ref.tempo == 0 && !ref.tempo_by_hand, "shown only: KEY and BPM not set");
        expect(std::string(ref.path) == take.string() && fs::exists(take), "shown only: the take's name as it was (" + std::string(ref.path) + ")");
        // SHIFT: the two keys on B1 and B2; a press sets KEY by hand, one undo.
        button(B::Shift, true);
        const auto shown = drawn();
        button(B::Shift, false);
        expect(shown[0] == "C# MINOR" && !shown[1].empty(), "SHIFT held: " + shown[0] + " | " + shown[1] + " | " + shown[2]);
        size_t edits = c().edits.size();
        shift_tap(B::TopLeft);
        expect(ref.key == csm && ref.key_by_hand && ref.tempo == 0, "SHIFT + B1: KEY C# Minor, by hand, no tempo set");
        expect(notice() == "KEY C# MINOR" && c().edits.size() == edits + 1, "its notice (" + notice() + ") and one undo step");
        // Found OS 0.10.41 (Worn PK, 2026-12-15: "once you set the key by hand, the assumed tempo disappears"): the tempo
        // heard stays on the line, KEY set and BPM not.
        const auto after = key_line(ref, 0, 0, &keys, tempo);
        std::string after_line;
        for (const auto& part : after) after_line += part.text + "|";
        expect(after.size() == 4 && after[1].text == "C# Minor" && after[2].kind == KeyLinePart::Kind::Tempo
                   && after[2].text.find("~") != std::string::npos && after[3].text == "BY HAND",
               "KEY set by hand: the tempo heard stays (" + after_line + ")");
        button(B::Shift, true);
        expect(drawn()[0] == "C# MINOR", "KEY set: SHIFT still shows both keys");
        button(B::Shift, false);
        shift_tap(B::TopMiddle);
        expect(ref.key == second && ref.key_by_hand, "SHIFT + B2: KEY the second option");
        undo();
        expect(ref.key == csm, "undo: back to C# Minor");
        undo();
        expect(ref.key == key_none && !ref.key_by_hand, "undo again: Not set");
        // K2's first turn from Not set: the tempo heard, whatever the knob says.
        button(B::Shift, true);
        const Binding k2 = card(1);
        expect(k2.kind == Binding::Kind::SampleTempo, "SHIFT + K2 BPM");
        const int seat = int(k2.fraction() * 127 + 0.5f);
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::K2);
        e.input.value = uint8_t(seat);
        e.syncing = true;
        shell->surface(e, now);
        knob(1, seat + 1);
        button(B::Shift, false);
        now += 2500; shell->lights(*lights, now); c().close_gesture();
        expect(ref.tempo == uint16_t(std::lround(tempo.tenths / 10.0) * 10) && ref.tempo_by_hand, "K2's first turn: the tempo heard (" + std::to_string(ref.tempo) + ")");
        undo();
        expect(ref.tempo == 0, "undo: Not set");
        // # BEATS: exact over the region, no "~"; a region of the first four seconds counts two chords.
        t.pads[0].beats = 32;
        const HeardTempo beats = heard_tempo(t.pads[0], loaded.beats, loaded.frames);
        const auto with_beats = key_line(ref, 0, 0, &keys, beats);
        expect(beats.exact && beats.tenths == 1200 && with_beats.back().text.find("~") == std::string::npos, "# BEATS 32: exactly 120 (" + with_beats.back().text + ")");
        t.pads[0].beats = 0;
        t.pads[0].end = 4 * 44100;
        const HeardKeys part = heard_keys_of(t.pads[0], loaded.chords, loaded.frames);
        expect(part.chords == 2 && part.option[0].fit == 2, "the first four seconds: two chords (" + std::to_string(part.chords) + ")");
        // One chord, or none read yet: the line as before.
        HeardKeys none;
        const auto plain = key_line(ref, 0, 0, &none, tempo);
        expect(plain.size() == 3 && plain[1].text == "not set", "nothing heard: KEY not set as before");
        t.pads[0].end = 0;
        shell->set_library(nullptr);
    }
};

} // namespace

int key_check() {
    auto check = std::make_unique<KeyCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
