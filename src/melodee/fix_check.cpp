// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-fix-check: Found OS 0.10.24, Fix's first build, finding and fixing one note on Roll (shell/roll_fix.h;
// mockups/fix-roll, settled by Worn PK 2026-12-06), through the shell as a hand plays it: buttons, pots, the encoder and
// pads, the transport run block by block and MIDI out listened to; never a call into Roll's own functions to make a
// change. A project in C minor: track 1 a MIDI track playing a melody with B3 out of the key, track 2 a kit, track 3 a
// MIDI track with no notes. Each expectation names its case:
//   1 pitch     K3 PITCH a window of 15 places round the note (B3 at place 7; a place up C4, down A#3, place 14 seven
//   1 window    steps up), the card naming the note, the window kept while it turns and centered afresh after the
//   1 semitone  wheel; a pot back and forth over a place boundary ends on its place; SHIFT + K3 SEMITONE 25 places, a
//               place up B3 to C4; each turn one undo.
//   2 marks     marked notes step in the key on K3 (each from its own pitch), a semitone on SHIFT + K3, in the key on
//               SHIFT + the encoder; a move that would leave 0..127 refused with a notice.
//   3 kit       a kit's K3 is still CHANCE, no SEMITONE on SHIFT + K3.
//   4 chance    on a melody track CHANCE is ROLL again + SHIFT + K3.
//   5 heard     the note the wheel lands on heard once it rests, a pitch move heard, nothing with Note preview off
//               (the engine's NoteOn out of MIDI out).
//   6 settings  a settings file that saved seq_follow=0 opens on Page; Follow saved and read back as roll_follow.
//   7 catch     a push while playing stops it on the last note started: mid-pass, at the wrap, on a kit, none, the
//               press's place and not the release's; a held push the MENU; stopped, the note sheet.
//   8 draw      the Roll page drawn: B3 filled in the opposite and hatched, the rows in and out of the key PANEL and
//               RAISED, a note in the key in the track's color, a kit's eight rows in fours (Found OS 0.10.29);
//   8 chromatic a Chromatic sequence's rows in the black keys' shade, B3 in the track's color.
// Found OS 0.10.25, Fix's second build (shell/roll_chord.h; mockups/fix-roll c1 to c4): a chord as one element. Track 4
// a keygroup on Render's pads (Strum Wide), recorded into; track 5 a MIDI track holding chords as written:
//   9 record    a Render chord played 18 ticks late with Rec quantize on stays 18 ticks late, its strum as played, all
//               its notes one chord number; a pad on a MIDI track still lands on the grid.
//  10 walk      the wheel lands once on a chord (its first note), passes the step of its later notes, lands once on a
//               keyboard's chord (one step, no number); the whole chord heard on landing; Minus / Plus inside low to
//               high, past the top a semitone as before; the wheel from inside goes on, and back lands on it whole; a
//               kit's hits on one tick are not a chord.
//  11 controls  on a chord in focus: K1 every length by as much, K2 velocities together ("88-104", stopping at 127),
//               K3 a step in the key each, SHIFT + K3 a semitone, one leaving 0..127 moving none, SHIFT + K1 NUDGE
//               the whole chord, ERASE the whole chord, ERASE + the encoder pulling its first note to the grid with
//               the spread kept, each one undo; inside, K2 one note; SHIFT + encoder marks it whole; a catch focuses
//               it whole; the note sheet's ACCENT on all of it.
//  12 strum     ROLL again: K2 STRUM and K3 DIRECTION As played; Wide re-times it from its first tick in Render's
//               order with every velocity and end kept; Down reverses it; Wide, Roll, Wide comes back the same; Off
//               stacks it; DIRECTION alone hands the played onsets out; As played puts it back; each turn one undo.
//  13 file      CHRD saved and read back (only where a note has a number), through the card too; Double Seq and a
//               paste leave no number naming two chords.
// Found OS 0.10.27, Fix's rows (shell/roll_rows.h; settled by Worn PK 2026-12-07). Track 5 four
// bars long: three close chords in bar 1, three single notes in bar 3, Render's Lo-fi top row in bar 4:
//  14 fit       the encoder landing on a chord centers the rows on it (12 rows, as before); a catch on a chord too.
//  14 scroll    between fits, Minus / Plus move the rows a row at a time with the cursor, no fit pulling them back.
//  14 play      as each chord starts while it plays, the rows center on it only when part of it is off them; while
//               chords fit, the grid holds still.
//  14 view      new steps in view (the encoder, Follow turning the page): the rows fit the notes in view.
//  14 minus     Minus / Plus move the rows, never the notes: marked notes stay put and marked (on a kit too); K3 and
//               SHIFT + K3 take them an octave.
//  14 tall      a chord taller than 12 rows (Render's Lo-fi Am7, 23): 12 rows, every semitone, toward its middle as far as
//               keeps the cursor's note on them; plus walks up it with the rows. The fold to the pitches with notes was
//               built and taken out the same day (Worn PK).
// Found OS 0.10.29, a kit's Roll eight pads at a time (Worn PK testing 0.10.28, step 7; mockups/fix-roll k2, k3):
//  14 kit       eight rows, A01 at the bottom while the cursor is low; each row named by its pad (drawn again here and
//               compared); the rows following the cursor a pad from the edge up to H16 and back, a pad at a time, never
//               past either end; hits above and below the rows as dots on the edges; the rows, a hit and the gutter's
//               line where the new geometry puts them (15.75 px rows, a 32 px gutter); minus / plus between A01 and H16;
//               a 16 Levels lane and a melody track still 12 rows in a 23 px gutter.
// Found OS 0.10.28, Fix's TAKE and REDO BAR (shell/roll_take.h; mockups/fix-roll m5, m7, m8, d3, d4). Track 1 played
// by hand, two bars (TAKE) and four (REDO BAR); the kit, track 2:
//  15 shift     SHIFT held on Roll: B1 TAKE, B2 empty, B3 REDO BAR.
//  15 take      SHIFT + B1 opens TAKE on the whole sequence: K1 TIGHTEN, K2 EVEN, K3 LENGTH; turning them leaves the pattern
//  15 tighten   as played but is heard (MIDI out's notes moved); leaving another way puts them back, TAKE NOT KEPT, no
//  15 not kept  undo; TAKE again keeps it as one undo (each card's sums checked, a Render chord moved on its first note,
//  15 kept      its strum kept); marked notes alone, the marks kept through SHIFT's release and a SHIFT tap; a kit lane's
//  15 chord     hit held inside its lane.
//  15 marks, 15 kit, 15 undo
//  16 arm       SHIFT + B3 arms on the cursor's bar; K1 BARS 1 or 2 (what fits), none on the last bar; PLAY plays bar 1 as
//  16 bars      written, then bar 2 over and over (bar 3 never heard); from bar 1 the count-in is the last bar; a silent
//  16 count-in  pass erases nothing; the newest pass with notes wins (Rec Quantize on the step); STOP keeps it as one
//  16 silent    undo for the whole redo and leaves it armed; a kit replaces only the pads played; REDO BAR again, or
//  16 newest    leaving Roll, ends it, kept, the sequence playing on.
//  16 undo, 16 end, 16 leave, 16 bar 1, 16 kit, 16 marks (SHIFT let go after SHIFT + B3 never clears them)
// Run by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/engine/midi_engine.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/model/scene_links.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/roll_chord.h"
#include "melodee/shell/roll_fix.h"
#include "melodee/shell/roll_rows.h"
#include "melodee/shell/roll_take.h"
#include "melodee/shell/settings.h"
#include "melodee/shell/shell.h"
#include "melodee/ui/paint.h"
#include "runtime/app.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;

struct Heard { unsigned track = 0, key = 0; };

// MIDI out with no port open: the shell's pass sends a Render strum's later notes as they come due (render_check.cpp's).
struct QuietOut final : MidiOutput {
    std::vector<MidiPortInfo> no_ports;
    const std::vector<MidiPortInfo>& ports() const override { return no_ports; }
    bool send(const std::string&, const MidiPacket&) override { return false; }
    bool sync(bool) override { return false; }
    void wake_at(Clock::time_point) override {}
};

class FixCheck {
public:
    unsigned run() {
        start();
        project();
        pitch();
        marks();
        kit();
        chance();
        heard();
        settings();
        catches();
        drawn();
        chords_setup(); // Found OS 0.10.25
        chord_record();
        chord_walk();
        chord_controls();
        chord_down_pitch(); // Found OS 0.10.26: the crash Worn PK found on 0.10.25-test
        chord_strum();
        chord_file();
        rows_setup(); // Found OS 0.10.27
        rows_fit();
        rows_play();
        rows_catch();
        rows_minus();
        rows_view();
        rows_tall(); // the fold taken out (Worn PK, 2026-12-07): a chord taller than 12 rows
        rows_kit();
        take(); // Found OS 0.10.28
        redo();
        chord_tones_play(); // Found OS 0.10.38
        std::printf("MELODEE_FIX_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds it, so the shell goes first
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    std::vector<Heard> ons;
    fs::path folder, root;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000, bar = 384;
    // The melody, track 1 (C minor): C4 at 1.1.3, D#4 at 1.2.1, B3 at 1.3.1 (out of the key), G3 at 1.4.1, C4 at
    // 2.1.1, A#3 at 2.3.1 (the last). The kit, track 2: A01 at 1.1.1, A03 at 1.2.1, A02 at 1.3.1, A01 at 2.1.1.
    static constexpr uint8_t first_pad = uint8_t(sampler_first_note);

    Context& c() { return shell->context(); }
    UiState& ui() { return shell->ui(); }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 30) std::printf("MELODEE_FIX_CHECK failed: %s\n", what.c_str());
    }

    // ---- The hand and the clock -------------------------------------------------------------------------------------
    // The engine a block at a time, the MIDI thread's and the screen's passes between; NoteOns out of MIDI out kept.
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e))
                if (e.kind == MidiOutEvent::Kind::NoteOn && e.b) ons.push_back({e.track, e.a});
            now += 3;
            shell->lights(*lights, now);
        }
    }
    void rest(uint32_t ms) { // hands off: the clock runs on (an undo step closes, a preview plays)
        const uint32_t until = now + ms;
        while (int32_t(now - until) < 0) { blocks(1); store->service(*platform); }
    }
    void settle() { for (unsigned n = 0; n < 4000 && (ui().loading || c().reloading.pack); ++n) blocks(1); }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
    }
    void tap(SurfaceButton b) { button(b, true); button(b, false); }
    void pad(unsigned p) {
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
    void wheel(int delta) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::Wheel);
        e.input.delta = int8_t(delta);
        now += 50;
        shell->surface(e, now);
    }
    // K1-K3 (n 0-2) to a pot position, as the hand moves it.
    void knob(unsigned n, int position) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = uint8_t(position);
        now += 20;
        shell->surface(e, now);
    }
    Binding card(unsigned n) { return page_bindings(c().project, ui(), c().pattern())[n]; }
    // K1-K3 turned to the card's `value`. The pot is first reported sitting where the card shows its value now (a
    // syncing report, as the panel gives where its pots sit), so under Scaled takeover a turn of one place is one place;
    // then it turns a position at a time to the first position of `value`.
    void turn(unsigned n, int value) {
        const auto b = card(n);
        if (!b.bound()) { expect(false, "K" + std::to_string(n + 1) + " has a card"); return; }
        int to = -1;
        for (int p = 0; p <= 127 && to < 0; ++p) if (b.at(p) == value) to = p;
        if (to < 0) { expect(false, "K" + std::to_string(n + 1) + " reaches " + std::to_string(value)); return; }
        const int seat = int(b.fraction() * 127 + 0.5f);
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = uint8_t(seat);
        e.syncing = true;
        shell->surface(e, now);
        for (int p = seat; p != to;) { p += to > p ? 1 : -1; knob(n, p); }
    }
    // SHIFT + Minus tapped: one undo.
    void undo() { button(SurfaceButton::Shift, true); tap(SurfaceButton::Minus); button(SurfaceButton::Shift, false); }
    // PAD BANK held + pad: that track.
    void select(unsigned t) {
        button(SurfaceButton::PadBank, true);
        pad(t);
        button(SurfaceButton::PadBank, false);
        expect(ui().track == t, "track " + std::to_string(t + 1) + " selected with PAD BANK held + pad");
    }
    // SEQ, then B2 ROLL where it opened another page of the hub.
    void open_roll() {
        tap(SurfaceButton::Seq);
        if (ui().page != PageId::Roll) tap(SurfaceButton::TopMiddle);
        expect(ui().page == PageId::Roll, "Roll open with SEQ and B2");
    }
    // The wheel walks the cursor to `step` and `key` (a note there in focus), a detent at a time.
    bool walk_to(unsigned step, int key) {
        for (int n = 0; n < 96; ++n) {
            const int at = int(unsigned(std::max<int>(ui().step_cursor, 0))), k = ui().roll_key;
            if (at == int(step) && k == key && roll_focus(c().pattern(), ui(), roll_lane(c().track())) >= 0) return true;
            wheel(at < int(step) || (at == int(step) && k < key) ? 1 : -1);
        }
        return false;
    }
    // Where a note of the selected track's pattern starts at `tick`: its key, -1 none (the first by key).
    int key_at(uint32_t tick, int lane = -1) {
        for (const auto& e : c().pattern().events) if (e.tick == tick && roll_row(e, lane) >= 0) return e.key;
        return -1;
    }
    const Event* event_at(uint32_t tick) {
        for (const auto& e : c().pattern().events) if (e.tick == tick) return &e;
        return nullptr;
    }
    int focus_tick() {
        const int at = roll_focus(c().pattern(), ui(), roll_lane(c().track()));
        return at < 0 ? -1 : int(c().pattern().events[size_t(at)].tick);
    }
    std::string notice_shown() const { return shell->ui().notice; }
    unsigned heard(unsigned key) const { unsigned n = 0; for (const auto& h : ons) n += h.key == key; return n; }
    // PLAY, then the engine on until the selected track plays at `tick` or past it in pass `pass`.
    bool play_to(uint32_t tick, unsigned pass = 0) {
        if (!host.playing()) tap(SurfaceButton::Play);
        for (unsigned n = 0; n < 20000; ++n) {
            blocks(1);
            const int at = host.position_of(ui().track);
            if (host.playing() && at >= 0 && host.pass_of(ui().track) >= pass && uint32_t(at) >= tick) return true;
        }
        return false;
    }
    void stop() { if (host.playing()) tap(SurfaceButton::Stop); blocks(8); }

    // ---- The project ------------------------------------------------------------------------------------------------
    void start() {
        folder = fs::temp_directory_path() / ("found-os-fix-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        root = folder / "Projects";
        for (const auto& f : {root, folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        // Case 6: a settings file from before 0.10.24 that saved Follow Off under its old key (and Autosave Off, so the
        // check can see the file was read).
        std::ofstream(folder / "settings") << "seq_follow=0\nautosave=0\n";
        setenv("MELODEE_PROJECTS", root.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
        for (int n = 0; n < 400 && ui().settings.autosave; ++n) { store->service(*platform); now += 5; shell->lights(*lights, now); }
        expect(!ui().settings.autosave, "6 settings: the card's settings file read (its autosave=0)");
        expect(ui().settings.seq_follow == 1, "6 settings: a file that saved seq_follow=0 opens on Follow Page (" +
                                                   std::to_string(ui().settings.seq_follow) + ")");
    }
    void project() {
        ui().settings.new_tempo = 1200; ui().settings.new_root = 0; ui().settings.new_scale = 1; // C minor
        c().new_project();
        settle();
        bar = c().project.bar_ticks();
        for (unsigned t : {0u, 2u}) { // MIDI tracks, heard through MIDI out
            load_sound(c().project.tracks[t], EngineKind::Midi, 0);
            c().project.tracks[t].params[midi_track::Port] = midi_track::UsbC;
            c().project.tracks[t].params[midi_track::Channel] = int16_t(t + 1);
        }
        load_sound(c().project.tracks[1], EngineKind::Sampler, 0);
        shell->load_engine();
        settle();
        c().set_length(2 * bar);
        c().close_gesture();
        melody();
        kit_notes();
        c().edits.clear();
        const auto lock = key_lock(c().project, c().project.tracks[0]);
        expect(lock.root == 0 && lock.mask == scales()[1].mask && !lock.in(71) && lock.in(72) && lock.in(70),
               "1 pitch: SEQ 1 is in C minor, B3 out of it");
        expect(melody_roll(c().project.tracks[0]) && !melody_roll(c().project.tracks[1]), "1 pitch: track 1 a melody track, track 2 a kit");
    }
    Pattern& pattern_of(unsigned t) { return c().patterns.at[t][c().project.tracks[t].pattern % pattern_count]; }
    void note(unsigned t, uint32_t tick, uint8_t key, uint16_t length = 48) {
        Event e;
        e.tick = tick; e.key = key; e.velocity = 127; e.length = length;
        pattern_of(t).add(e);
    }
    void melody() { // set up as written, not played: the cases start from it
        auto& p = pattern_of(0);
        p.events.clear();
        note(0, 48, 72); note(0, 96, 75); note(0, 192, 71); note(0, 288, 67); note(0, 384, 72); note(0, 576, 70);
        c().sync_pattern(0, c().project.tracks[0].pattern);
    }
    void kit_notes() {
        auto& p = pattern_of(1);
        p.events.clear();
        note(1, 0, first_pad, 24); note(1, 96, first_pad + 2, 24); note(1, 192, first_pad + 1, 24); note(1, 384, first_pad, 24);
        c().sync_pattern(1, c().project.tracks[1].pattern);
    }

    // ---- 1: K3 PITCH and SHIFT + K3 SEMITONE on the note in focus: windows round the note --------------------------
    // The pot position for window place `place` of card `n`, the first one there.
    int position_of(unsigned n, int place) {
        const auto b = card(n);
        for (int p = 0; p <= 127; ++p) if (b.at(p) == place) return p;
        return -1;
    }
    void pitch() {
        select(0);
        open_roll();
        expect(walk_to(8, 71) && focus_tick() == 192, "1 pitch: the wheel walks onto B3 at 1.3.1");
        auto k3 = card(2);
        expect(k3.kind == Binding::Kind::EventPitch && k3.min == 0 && k3.max == 14 && k3.value == 7 && k3.id == 71,
               "1 window: K3 PITCH is a card of 15 places, B3 the anchor at place 7 (" + std::to_string(k3.max + 1) + " places, at " + std::to_string(k3.value) + ")");
        {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            ui::KnobCard shown;
            describe_card(*snap, k3, shown);
            expect(shown.label == "PITCH" && shown.value == "B3", "1 pitch: the card reads PITCH B3 (" + shown.label.toStdString() + " " + shown.value.toStdString() + ")");
        }
        const size_t depth = c().edits.size();
        turn(2, 8);
        expect(key_at(192) == 72, "1 window: one place up from B3 is C4 (" + std::to_string(key_at(192)) + ")");
        expect(ui().roll_key == 72 && focus_tick() == 192, "1 pitch: the cursor goes with it, C4 in focus");
        expect(card(2).value == 8 && card(2).id == 71, "1 window: the window stays on B3 while it turns, C4 at place 8");
        {
            auto snap = std::make_unique<Snapshot>();
            shell->snapshot(*snap, now);
            ui::KnobCard shown;
            describe_card(*snap, card(2), shown);
            expect(shown.value == "C4", "1 window: the card names the note, not the place (" + shown.value.toStdString() + ")");
        }
        rest(2500);
        expect(c().edits.size() == depth + 1, "1 pitch: that turn is one undo step (" + std::to_string(c().edits.size() - depth) + ")");
        turn(2, 6);
        expect(key_at(192) == 70, "1 window: one place down from B3 is A#3 (" + std::to_string(key_at(192)) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 2, "1 pitch: the second turn one more undo step");
        undo();
        expect(key_at(192) == 72, "1 pitch: one undo puts C4 back (" + std::to_string(key_at(192)) + ")");
        undo();
        expect(key_at(192) == 71 && pattern_of(0).events.size() == 6, "1 pitch: one more, B3 as it was, nothing else changed");
        expect(walk_to(8, 71), "1 window: the wheel back onto B3 (an undo leaves the cursor where it was)");
        expect(card(2).value == 7 && card(2).id == 71, "1 window: after the undos the window centers on B3 again");
        turn(2, 14);
        expect(key_at(192) == 82, "1 window: place 14 is seven steps up in C minor, A#4 (" + std::to_string(key_at(192)) + ")");
        // A pot going back and forth over the boundary between places 13 and 14 ends on the note for where it stops.
        const int at13 = position_of(2, 13), at14 = position_of(2, 14);
        int edge = -1; // the last position of place 13
        for (int p = at14 - 1; p >= 0 && edge < 0; --p) if (card(2).at(p) == 13) edge = p;
        for (int n = 0; n < 4; ++n) { knob(2, edge); knob(2, edge + 1); }
        knob(2, edge);
        expect(at13 >= 0 && edge >= 0 && card(2).at(edge + 1) == 14 && key_at(192) == 80 && card(2).value == 13,
               "1 window: back and forth over a place boundary, it stops on place 13's note, G#4, never further (" + std::to_string(key_at(192)) + ")");
        // The wheel away and back: the window centers afresh on the note as it is.
        expect(walk_to(12, 67) && walk_to(8, 80), "1 window: the wheel away to G3 and back onto the note");
        expect(card(2).value == 7 && card(2).id == 80, "1 window: back on it, the card centers at place 7 on G#4 (at " + std::to_string(card(2).value) + ")");
        turn(2, 8);
        expect(key_at(192) == 82, "1 window: from there one place up is A#4 (" + std::to_string(key_at(192)) + ")");
        rest(2500);
        // SHIFT + K3 SEMITONE, one place: B3 to C4.
        melody();
        expect(walk_to(8, 71), "1 semitone: the wheel onto B3 again");
        rest(2500);
        const size_t before = c().edits.size();
        button(SurfaceButton::Shift, true);
        const auto shifted = card(2);
        expect(shifted.kind == Binding::Kind::EventSemitone && shifted.max == 24 && shifted.value == 12 && shifted.id == 71,
               "1 semitone: SHIFT + K3 is SEMITONE, 25 places, B3 at place 12");
        turn(2, 13);
        button(SurfaceButton::Shift, false);
        expect(key_at(192) == 72, "1 semitone: one place up from B3 is C4, a semitone (" + std::to_string(key_at(192)) + ")");
        rest(2500);
        expect(c().edits.size() == before + 1, "1 semitone: that turn is one undo step");
        undo();
        expect(key_at(192) == 71, "1 semitone: one undo puts B3 back (" + std::to_string(key_at(192)) + ")");
        expect(focus_tick() == 192 && ui().roll_key == 71, "1 semitone: the cursor back on B3 with it, so the next control has a note (0.10.26)");
    }

    // ---- 2: marked notes ---------------------------------------------------------------------------------------------
    std::string keys_of(std::initializer_list<uint32_t> ticks) {
        std::string out;
        for (auto t : ticks) out += (out.empty() ? "" : " ") + std::to_string(key_at(t));
        return out;
    }
    void marks() {
        melody();
        note(0, 240, 125); // F8, near the top: two steps up would leave 0..127
        c().sync_pattern(0, c().project.tracks[0].pattern);
        expect(walk_to(2, 72), "2 marks: the wheel onto C4 at 1.1.3");
        button(SurfaceButton::Shift, true); // SHIFT + encoder marks along the walk: C4, D#4, B3, F8
        for (int n = 0; n < 8; ++n) wheel(1);
        button(SurfaceButton::Shift, false);
        const auto marked = roll_marked_events(c().pattern(), ui());
        expect(marked.size() == 4 && roll_selected(ui(), c().track().pattern), "2 marks: SHIFT + encoder marked four notes (" + std::to_string(marked.size()) + ")");
        expect(card(2).kind == Binding::Kind::EventPitch && card(2).id == 72 && card(2).value == 7, "2 marks: K3 PITCH centers on the first marked, C4");
        turn(2, 8);
        const std::string all = keys_of({48, 96, 192, 240});
        expect(all == "74 77 72 127", "2 marks: K3 a place up moves each a step of its own in C minor: C4 D4, D#4 F4, B3 C4, F8 G8 (" + all + ")");
        expect(roll_marked_events(c().pattern(), ui()).size() == 4, "2 marks: still marked");
        knob(2, position_of(2, 9)); // F8 would go past 127: none moves
        expect(keys_of({48, 96, 192, 240}) == "74 77 72 127" && notice_shown() == "No room to move the notes",
               "2 marks: K3 a place further refused with a notice, F8 would leave 0..127 (" + keys_of({48, 96, 192, 240}) + ", " + notice_shown() + ")");
        rest(2500);
        button(SurfaceButton::Shift, true);
        expect(card(2).kind == Binding::Kind::EventSemitone && card(2).id == 74 && card(2).value == 12, "2 marks: SHIFT + K3 SEMITONE centers on the first, D4");
        turn(2, 11);
        button(SurfaceButton::Shift, false);
        expect(keys_of({48, 96, 192, 240}) == "73 76 71 126", "2 marks: SHIFT + K3 a place down moves each a semitone down (" + keys_of({48, 96, 192, 240}) + ")");
        rest(2500);
        button(SurfaceButton::Shift, true);
        wheel(-1);
        button(SurfaceButton::Shift, false);
        expect(keys_of({48, 96, 192, 240}) == "72 75 70 125",
               "2 marks: SHIFT + encoder down moves each a step in the key: C#4 C4, E4 D#4, B3 A#3, F#8 F8 (" + keys_of({48, 96, 192, 240}) + ")");
        // The encoder moves the marks a step; at the sequence's first step it says why it neither moves them nor scrolls
        // (0.10.25, worded by Worn PK 2026-12-06).
        wheel(-1); wheel(-1); // C4 from 1.1.3 to 1.1.1
        expect(keys_of({0, 48, 144, 192}) == "72 75 70 125", "2 marks edge: the encoder moved them two steps earlier (" + keys_of({0, 48, 144, 192}) + ")");
        wheel(-1);
        expect(keys_of({0, 48, 144, 192}) == "72 75 70 125" && notice_shown() == "Notes selected, can't scroll" && roll_selected(ui(), c().track().pattern),
               "2 marks edge: one more refused, NOTES SELECTED, CAN'T SCROLL, still marked (" + keys_of({0, 48, 144, 192}) + ", " + notice_shown() + ")");
        wheel(1); wheel(1);
        expect(keys_of({48, 96, 192, 240}) == "72 75 70 125", "2 marks edge: two steps later puts them back (" + keys_of({48, 96, 192, 240}) + ")");
        rest(2500);
        tap(SurfaceButton::Shift); // a Shift tap clears the marks
        expect(!roll_selected(ui(), c().track().pattern), "2 marks: a SHIFT tap clears them");
        rest(2500);
    }

    // ---- 3: a kit keeps K3 CHANCE -------------------------------------------------------------------------------------
    void kit() {
        select(1);
        open_roll();
        expect(walk_to(4, first_pad + 2) && focus_tick() == 96, "3 kit: the wheel onto A03's hit at 1.2.1");
        expect(card(2).kind == Binding::Kind::EventChance && card(2).value == 100, "3 kit: K3 is still CHANCE on a kit");
        button(SurfaceButton::Shift, true);
        expect(card(2).kind == Binding::Kind::EventChance, "3 kit: SHIFT + K3 no SEMITONE on a kit");
        button(SurfaceButton::Shift, false);
        turn(2, 50);
        expect(event_at(96) && event_at(96)->chance == 50 && event_at(96)->key == first_pad + 2, "3 kit: K3 sets the hit's chance to 50, the hit on A03 still");
        rest(2500);
    }

    // ---- 4: CHANCE on ROLL again + SHIFT + K3 ------------------------------------------------------------------------
    void chance() {
        select(0);
        open_roll();
        melody();
        expect(walk_to(8, 71), "4 chance: the wheel onto B3");
        tap(SurfaceButton::TopMiddle); // ROLL again: the TRIG row
        expect(ui().trig_cards && card(2).kind == Binding::Kind::EventCondition, "4 chance: ROLL again, K3 the trig condition");
        button(SurfaceButton::Shift, true);
        expect(card(2).kind == Binding::Kind::EventChance && card(2).value == 100, "4 chance: ROLL again + SHIFT + K3 is CHANCE on a melody track");
        turn(2, 40);
        button(SurfaceButton::Shift, false);
        expect(event_at(192) && event_at(192)->chance == 40 && event_at(192)->key == 71, "4 chance: turned to 40, B3's chance, its pitch kept");
        tap(SurfaceButton::TopMiddle);
        expect(!ui().trig_cards && card(2).kind == Binding::Kind::EventPitch, "4 chance: ROLL again goes back, K3 PITCH");
        rest(2500);
    }

    // ---- 5: heard on landing and on a move (Settings > SEQ > Note preview) -----------------------------------------
    void heard() {
        melody();
        expect(ui().settings.note_preview, "5 heard: Note preview on at first");
        expect(walk_to(2, 72), "5 heard: the wheel onto C4");
        rest(600);
        ons.clear();
        wheel(1); // step 3: nothing there
        wheel(1); // step 4: D#4
        blocks(4);
        expect(ui().step_cursor == 4 && ui().roll_key == 75 && heard(75) == 0, "5 heard: nothing while the wheel turns");
        rest(600);
        expect(heard(75) == 1 && ons.size() == 1, "5 heard: D#4, landed on, heard once the wheel rests (" + std::to_string(ons.size()) + " notes)");
        expect(walk_to(8, 71), "5 heard: the wheel onto B3");
        rest(600);
        ons.clear();
        turn(2, 8);
        rest(600);
        expect(heard(72) == 1 && ons.size() == 1, "5 heard: K3 PITCH's move to C4 heard once (" + std::to_string(ons.size()) + " notes)");
        ui().settings.note_preview = false; // the control: with the setting off, nothing
        rest(600);
        ons.clear();
        expect(walk_to(4, 75), "5 heard: the wheel back onto D#4");
        rest(600);
        expect(ons.empty(), "5 heard: with Note preview off, landing on a note plays nothing (" + std::to_string(ons.size()) + " notes)");
        ui().settings.note_preview = true;
        melody();
    }

    // ---- 6: Follow's key -------------------------------------------------------------------------------------------
    void settings() {
        button(SurfaceButton::Shift, true); // SHIFT + Pad 8: Settings' doors
        pad(7);
        button(SurfaceButton::Shift, false);
        expect(ui().page == PageId::SettingsPage && !ui().settings_in, "6 settings: SHIFT + Pad 8 opens Settings");
        wheel(-8);
        wheel(1); // the SEQ door
        tap(SurfaceButton::WheelPush);
        wheel(1); // Rec quantize, then Follow
        expect(ui().settings_in && ui().settings_cursor == Settings::SeqFollow, "6 settings: SEQ's Follow row");
        expect(ui().settings.seq_follow == 1, "6 settings: Follow reads Page");
        tap(SurfaceButton::Plus); // Page to Step
        rest(300);
        std::ifstream in(folder / "settings");
        const std::string saved {std::istreambuf_iterator<char>(in), {}};
        expect(ui().settings.seq_follow == 2 && saved.find("roll_follow=2") != std::string::npos && saved.find("seq_follow=") == std::string::npos,
               "6 settings: Step saved as roll_follow=2, the old key gone from the file");
        Settings back;
        back.read(saved);
        expect(back.seq_follow == 2, "6 settings: the file read back is Step");
        tap(SurfaceButton::Minus); // Step back to Page, for the catches
        rest(300);
        expect(ui().settings.seq_follow == 1, "6 settings: Page again");
    }

    // ---- 7: the catch ------------------------------------------------------------------------------------------------
    // The encoder pushed while it plays, `between` blocks from the press to the release.
    void push_while(unsigned between) {
        button(SurfaceButton::WheelPush, true);
        blocks(between);
        button(SurfaceButton::WheelPush, false);
        blocks(8);
    }
    void catches() {
        select(0);
        open_roll();
        melody();
        expect(walk_to(2, 72), "7 catch: the cursor on C4 before it plays");
        // Mid-pass: after B3 (1.3.1) started, before G3 (1.4.1).
        expect(play_to(200), "7 catch mid-pass: playing past B3");
        push_while(1);
        expect(!host.playing(), "7 catch mid-pass: the push stopped it");
        expect(focus_tick() == 192 && ui().roll_key == 71 && ui().step_cursor == 8, "7 catch mid-pass: the cursor on B3, the last note started (" +
                                                                                        std::to_string(focus_tick()) + ")");
        expect(notice_shown() == "Caught B3 at 1.3.1", "7 catch mid-pass: the notice reads CAUGHT B3 AT 1.3.1 (" + notice_shown() + ")");
        expect(!ui().sheet_open && !ui().menu && ui().page == PageId::Roll, "7 catch mid-pass: no note sheet, no MENU");
        blocks(200);
        expect(focus_tick() == 192 && ui().step_cursor == 8, "7 catch mid-pass: Follow leaves the caught note in focus");
        // The press's place, not the release's: pressed before G3 started, let go after.
        expect(play_to(250), "7 catch press: playing again, before G3");
        button(SurfaceButton::WheelPush, true);
        const int pressed = host.position_of(0);
        for (unsigned n = 0; n < 80 && host.position_of(0) < 300; ++n) blocks(1);
        const int released = host.position_of(0);
        button(SurfaceButton::WheelPush, false);
        blocks(8);
        expect(pressed >= 192 && pressed < 288 && released >= 288, "7 catch press: pressed at " + std::to_string(pressed) + " before G3, let go at " +
                                                                        std::to_string(released) + " after it");
        expect(focus_tick() == 192 && notice_shown() == "Caught B3 at 1.3.1" && !host.playing(), "7 catch press: the press's place counts, B3, not G3 (" + notice_shown() + ")");
        // At the wrap: the second pass before its first note (C4 at 1.1.3): the pass before's last, A#3 at 2.3.1.
        expect(play_to(8, 1) && host.position_of(0) < 48, "7 catch wrap: the second pass, before its first note");
        push_while(1);
        expect(focus_tick() == 576 && ui().roll_key == 70 && notice_shown() == "Caught A#3 at 2.3.1" && !host.playing(),
               "7 catch wrap: none started in this pass, the pass before's last, A#3 (" + notice_shown() + ")");
        // A held push while it plays: the MENU, and it plays on.
        expect(play_to(100), "7 catch hold: playing");
        button(SurfaceButton::WheelPush, true);
        blocks(130);
        button(SurfaceButton::WheelPush, false);
        blocks(4);
        expect(ui().menu && host.playing() && notice_shown() != "Caught C4 at 1.1.3", "7 catch hold: a held push opens the MENU and it plays on");
        tap(SurfaceButton::Stop); // the transport with the MENU left open (shell/menu.cpp)
        blocks(8);
        expect(ui().menu && !host.playing(), "7 catch hold: STOP stops it, the MENU left open");
        tap(SurfaceButton::TopLeft); // B1 BACK
        expect(!ui().menu, "7 catch hold: B1 closes the MENU");
        // Stopped: Push opens the note sheet, as before.
        expect(walk_to(8, 71), "7 catch stopped: the wheel onto B3");
        tap(SurfaceButton::WheelPush);
        expect(ui().sheet_open && !host.playing(), "7 catch stopped: a push opens the note sheet, as before");
        tap(SurfaceButton::TopLeft); // B1 BACK
        expect(!ui().sheet_open, "7 catch stopped: B1 closes the sheet");
        // A kit: the last hit of any pad (A02 at 1.3.1, the last pad hit A01).
        select(1);
        open_roll();
        expect(play_to(200), "7 catch kit: playing past A02's hit");
        push_while(1);
        expect(focus_tick() == 192 && ui().roll_key == first_pad + 1 && notice_shown() == "Caught A02 at 1.3.1" && !host.playing(),
               "7 catch kit: the last hit of any pad, A02 (" + notice_shown() + ")");
        // No notes: stopped, and the notice.
        select(2);
        open_roll();
        expect(play_to(200), "7 catch none: playing an empty track");
        push_while(1);
        expect(!host.playing() && notice_shown() == "No notes to catch", "7 catch none: stopped, NO NOTES TO CATCH (" + notice_shown() + ")");
        select(0);
        open_roll();
    }

    // ---- 8: the page as drawn -----------------------------------------------------------------------------------------
    std::unique_ptr<juce::Image> draw_page() {
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, now);
        shown = snap->ui;
        roll_follow(snap->pattern, shown);
        // Found OS 0.10.29 (mockups/fix-roll k2): a kit's eight rows share the 126 px, its gutter 9 px wider, its 16
        // columns in what is left to 319 px; everywhere else as before.
        const bool pads = roll_pads(snap->track());
        gutter = pads ? 32 : 23;
        row_h = pads ? 126.0f / 8 : 10.5f;
        column = pads ? (319.0f - 32) / 16 : 18.5f;
        top_key = pads ? shown.roll_pad_top : shown.roll_top;
        auto image = std::make_unique<juce::Image>(juce::Image::ARGB, 640, 480, true);
        juce::Graphics g(*image);
        g.addTransform(juce::AffineTransform::scale(2.0f));
        ui::use_palette(snap->ui.settings.palette);
        ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : snap->ui.settings.font);
        ui::Paint p(g);
        g.fillAll(ui::colour::bg);
        page_spec(snap->ui.page).draw(p, *snap);
        draw_overlays(p, *snap);
        return image;
    }
    static bool near(juce::Colour a, juce::Colour b, int tolerance) {
        return std::abs(int(a.getRed()) - int(b.getRed())) <= tolerance && std::abs(int(a.getGreen()) - int(b.getGreen())) <= tolerance &&
               std::abs(int(a.getBlue()) - int(b.getBlue())) <= tolerance;
    }
    static std::string hex(juce::Colour c) { char t[8]; std::snprintf(t, sizeof t, "#%06X", unsigned(c.getARGB() & 0xffffff)); return t; }
    // Roll's layout (pages/roll_page.cpp), at 2x: a row's middle, a column's middle. `shown`: the view as the page drew
    // it (it follows the cursor as it draws). Found OS 0.10.29: the gutter, rows and columns of the track drawn (a kit's
    // eight pads under `top_key`, or the 12 rows), set by draw_page().
    static constexpr float top = 44 + 13;
    float gutter = 23, row_h = 10.5f, column = 18.5f;
    int top_key = 0;
    UiState shown;
    float row_top(int key) { return top + float(top_key - key) * row_h; }
    float step_x(uint32_t tick) { return gutter + (float(tick) / 24 - float(roll_first(c().pattern(), shown))) * column; } // Q 1/16
    float row_y(int key) { return 2 * (row_top(key) + (row_h - 0.5f) / 2); }
    float column_x(unsigned step) { return 2 * (step_x(step * 24) + column / 2); }
    void drawn() {
        stop();
        melody();
        expect(walk_to(4, 75) && walk_to(2, 72) && ui().roll_top >= 76, "8 draw: the cursor on C4 at 1.1.3, D#4 to G3 in view");
        rest(300);
        const auto image = draw_page();
        const auto& pal = ui::palettes[ui().settings.palette % ui::palettes.size()];
        const juce::Colour panel = ui::hex(pal.panel), raised = ui::hex(pal.raised), quiet = ui::hex(pal.quiet), bg = ui::hex(pal.bg);
        const juce::Colour own = ui::hex(pal.tracks[0][0]), opposite = ui::hex(pal.opposite[0]);
        const juce::Colour hatch = opposite.interpolatedWith(bg, 0.85f);
        const KeyLock lock = key_lock(c().project, c().track());
        // The rows, at step 6 (no note there, not the cursor's step), the cursor's row aside.
        unsigned in_rows = 0, out_rows = 0, wrong = 0;
        std::string why;
        for (int r = 0; r < int(roll_rows); ++r) {
            const int key = shown.roll_top - r;
            if (key == shown.roll_key || key < 0) continue;
            const auto px = image->getPixelAt(int(column_x(6)), int(row_y(key)));
            const bool in = lock.in(key);
            (in ? in_rows : out_rows) += 1;
            if (!near(px, in ? panel : raised, 3)) { ++wrong; why += " " + note_name(key) + " " + hex(px); }
        }
        expect(in_rows >= 4 && out_rows >= 3 && !wrong, "8 draw: rows in C minor PANEL " + hex(panel) + ", out of it RAISED " + hex(raised) + " (" +
                                                           std::to_string(wrong) + " wrong:" + why + ")");
        // B3 at 1.3.1, out of the key: filled in the opposite with the hatch over it, none of the track's own color.
        // A note's inside (48 ticks long): 3 px in from its ends, 2 from its top and bottom, at 2x.
        auto inside = [&](uint32_t tick, int key, juce::Colour fill, juce::Colour lines, unsigned& filled, unsigned& hatched, unsigned& own_px) {
            const float x0 = 2 * (step_x(tick) + 1 + 3), x1 = 2 * (step_x(tick + 48) - 3), y0 = 2 * (row_top(key) + 1 + 2), y1 = 2 * (row_top(key) + 1 + 8 - 2);
            filled = hatched = own_px = 0;
            for (int y = int(y0); y <= int(y1); ++y)
                for (int x = int(x0); x <= int(x1); ++x) {
                    const auto px = image->getPixelAt(x, y);
                    filled += near(px, fill, 6);
                    hatched += near(px, lines, 10);
                    own_px += near(px, own, 6);
                }
        };
        unsigned filled = 0, hatched = 0, own_px = 0;
        inside(192, 71, opposite, hatch, filled, hatched, own_px);
        expect(filled >= 20 && hatched >= 20 && !own_px, "8 draw: B3 out of the key filled in the opposite " + hex(opposite) + " and hatched " + hex(hatch) +
                                                              " (" + std::to_string(filled) + " filled, " + std::to_string(hatched) + " hatched, " +
                                                              std::to_string(own_px) + " in the track's " + hex(own) + ")");
        inside(96, 75, own, hatch, filled, hatched, own_px);
        expect(own_px >= 40 && !hatched, "8 draw: D#4 in the key in the track's color, no hatch (" + std::to_string(own_px) + ", " + std::to_string(hatched) + ")");
        // A sequence in a scale of all 12 notes (Chromatic): no key to lock to, so the rows keep the black keys' shade.
        auto& sequence = c().project.scenes[c().track().pattern % pattern_count];
        const uint8_t scale_was = sequence.scale;
        sequence.scale = chromatic_scale; // set up as the sequence's own scale
        rest(100);
        const auto chromatic = draw_page();
        unsigned black = 0, white = 0;
        wrong = 0;
        why.clear();
        for (int r = 0; r < int(roll_rows); ++r) {
            const int key = shown.roll_top - r;
            if (key == shown.roll_key || key < 0) continue;
            const bool is_black = (0x54A >> (key % 12)) & 1;
            (is_black ? black : white) += 1;
            const auto px = chromatic->getPixelAt(int(column_x(6)), int(row_y(key)));
            if (!near(px, is_black ? quiet : panel, 3)) { ++wrong; why += " " + note_name(key) + " " + hex(px); }
        }
        expect(black >= 3 && white >= 4 && !wrong, "8 chromatic: a Chromatic sequence's rows keep the black keys' shade QUIET " + hex(quiet) +
                                                         " (" + std::to_string(wrong) + " wrong:" + why + ")");
        unsigned c_filled = 0, c_hatched = 0, c_own = 0;
        {
            // B3 is in a Chromatic key: the track's own color, no hatch.
            const float x0 = 2 * (step_x(192) + 1 + 3), x1 = 2 * (step_x(240) - 3), y0 = 2 * (row_top(71) + 1 + 2), y1 = 2 * (row_top(71) + 1 + 8 - 2);
            for (int y = int(y0); y <= int(y1); ++y)
                for (int x = int(x0); x <= int(x1); ++x) {
                    const auto px = chromatic->getPixelAt(x, y);
                    c_filled += near(px, opposite, 6);
                    c_hatched += near(px, hatch, 10);
                    c_own += near(px, own, 6);
                }
        }
        expect(c_own >= 40 && !c_hatched && !c_filled, "8 chromatic: B3 in the track's color there, not hatched (" + std::to_string(c_own) + ", " +
                                                           std::to_string(c_hatched) + ")");
        sequence.scale = scale_was;
        // A kit's rows: its pads in fours, the second four QUIET. Found OS 0.10.29: eight of them, A01 at the bottom up to
        // A08, each 15.75 px under a 32 px gutter (section 14 kit has the rest).
        select(1);
        open_roll();
        expect(walk_to(0, first_pad), "8 draw: the kit's cursor on A01 at 1.1.1");
        rest(300);
        const auto kit_image = draw_page();
        unsigned seen = 0;
        wrong = 0;
        why.clear();
        for (int r = 0; r < int(roll_pad_rows); ++r) {
            const int key = top_key - r;
            if (key == shown.roll_key || key < int(first_pad)) continue;
            const bool shade = (key - int(first_pad)) / 4 % 2 != 0;
            const auto px = kit_image->getPixelAt(int(column_x(6)), int(row_y(key)));
            ++seen;
            if (!near(px, shade ? quiet : panel, 3)) { ++wrong; why += " " + std::to_string(key - int(first_pad) + 1) + " " + hex(px); }
        }
        expect(top_key == int(first_pad) + 7 && seen == 7 && !wrong, "8 draw: a kit's eight rows, A01 at the bottom up to A08, pads in fours (top " +
                                                                         std::to_string(top_key) + ", " + std::to_string(wrong) + " wrong:" + why + ")");
    }

    // ---- 9 to 13: chords (Found OS 0.10.25, shell/roll_chord.h) ---------------------------------------------------------
    static constexpr unsigned render_track = 3, chord_track = 4;
    static uint64_t steady_ns() {
        return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    // Track 4 a keygroup on Render's pads, Strum Wide; track 5 a MIDI track on channel 5 for the chords as written.
    void chords_setup() {
        stop();
        load_sound(c().project.tracks[render_track], EngineKind::Keygroup, 0);
        c().project.tracks[render_track].layout = PadLayout::Render;
        c().project.tracks[render_track].render.strum = 3; // Wide
        load_sound(c().project.tracks[chord_track], EngineKind::Midi, 0);
        c().project.tracks[chord_track].params[midi_track::Port] = midi_track::UsbC;
        c().project.tracks[chord_track].params[midi_track::Channel] = 5;
        shell->load_engine();
        settle();
        chords();
        c().edits.clear();
        expect(render_pads(c().project.tracks[render_track]) && melody_roll(c().project.tracks[chord_track]) && pattern_of(chord_track).length == 2 * bar,
               "9 record: track 4 plays Render's chords, track 5 a melody track two bars long");
    }
    // Track 5 as written: chord 1, a Render press's (G3 A#3 C4 D#4 strummed up from 1.1.1 + 18 ticks, velocities 88 to
    // 104, each ending at 168); a keyboard's chord at 2.1.1 (C3 D#3 G3 in one step, no number); chord 3 at 2.2.1 (C9 D#9
    // G9, the last at the top of the key); A#3 alone at 2.3.1.
    void chords() {
        auto& p = pattern_of(chord_track);
        p.events.clear();
        struct N { uint32_t tick; uint8_t key, velocity; uint16_t length, chord; };
        const N notes[] {{18, 67, 88, 150, 1},   {22, 70, 92, 146, 1},   {26, 72, 98, 142, 1},   {30, 75, 104, 138, 1},
                         {386, 60, 100, 90, 0},  {389, 63, 100, 90, 0},  {393, 67, 100, 90, 0},  {480, 120, 90, 48, 3},
                         {482, 123, 90, 48, 3},  {484, 127, 90, 48, 3},  {576, 70, 100, 48, 0}};
        for (const auto& n : notes) {
            Event e;
            e.tick = n.tick; e.key = n.key; e.velocity = n.velocity; e.length = n.length; e.chord = n.chord;
            p.add(e);
        }
        c().sync_pattern(chord_track, c().project.tracks[chord_track].pattern);
    }
    // Found OS 0.10.38, chord tones (shell/chord_tones.h, chord_tones_follow()): a Render chord the sequence plays is the
    // chord heard, named from its notes; track 5's chords (a MIDI track, not Render) are not; it stays when stopped; a
    // track muted in the sequence plays none. Track 4 (Render) gets G7 at 1.1.1 + 18 and C at 2.1.1 + 2 for this.
    void chord_tones_play() {
        stop();
        auto& p = pattern_of(render_track);
        const auto kept = p.events;
        p.events.clear();
        struct N { uint32_t tick; uint8_t key; uint16_t chord; };
        const N notes[] {{18, 67, 1}, {20, 71, 1}, {22, 74, 1}, {24, 77, 1}, {386, 60, 2}, {388, 64, 2}, {390, 67, 2}};
        for (const auto& n : notes) {
            Event e;
            e.tick = n.tick; e.key = n.key; e.velocity = 100; e.length = 96; e.chord = n.chord;
            p.add(e);
        }
        c().sync_pattern(render_track, c().project.tracks[render_track].pattern);
        ui().chord_tones = {};
        select(render_track);
        const auto mask = [](std::initializer_list<int> keys) { uint16_t m = 0; for (int k : keys) m = uint16_t(m | 1u << (k % 12)); return m; };
        const auto& tones = ui().chord_tones;
        expect(play_to(60) && tones.track == int(render_track) && tones.mask == mask({67, 71, 74, 77}) && std::string(tones.name) == "G7",
               std::string("chord tones: G7 at 1.1.1 heard from the sequence (") + tones.name + ")");
        expect(play_to(420) && tones.track == int(render_track) && tones.mask == mask({60, 64, 67}) && std::string(tones.name) == "C",
               std::string("chord tones: then C at 2.1.1, not track 5's C minor (") + tones.name + ")");
        stop();
        expect(tones.mask == mask({60, 64, 67}), "chord tones: stopped, C stays lit");
        auto& track = c().project.tracks[render_track];
        const unsigned seq = track.pattern % pattern_count;
        set_scene_muted(track, seq, true);
        ui().chord_tones = {};
        expect(play_to(60) && tones.track < 0, "chord tones: track 4 muted in the sequence, no chord heard");
        stop();
        set_scene_muted(track, seq, false);
        p.events = kept;
        c().sync_pattern(render_track, c().project.tracks[render_track].pattern);
    }

    // The stamp a hit heard at `tick` of track `t`'s pattern carries, by the engine's own clock (EngineHost::heard_place,
    // as Seq Record places a note): the earliest that reads there.
    uint64_t stamp_for(unsigned t, int tick) {
        int64_t lo = int64_t(steady_ns()) - 8'000'000'000LL, hi = int64_t(steady_ns()) + 1'000'000'000LL;
        for (int n = 0; n < 90 && hi - lo > 1; ++n) {
            const int64_t mid = lo + (hi - lo) / 2;
            int position = 0;
            uint32_t ticks = 0;
            if (host.heard_place(t, uint64_t(mid), position, ticks) && position >= tick) hi = mid;
            else lo = mid;
        }
        return uint64_t(hi);
    }
    int heard_at(unsigned t, uint64_t ns) {
        int position = -1;
        uint32_t ticks = 0;
        return host.heard_place(t, ns, position, ticks) ? position : -1;
    }
    // A pad down with a stamp, as the panel stamps it; then up.
    void pad_down(unsigned p, uint64_t ns) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = 0x90; e.midi.key = uint8_t(p); e.midi.value = 100;
        e.timestamp_ns = ns;
        shell->surface(e, now);
    }
    void pad_up(unsigned p) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = 0x80; e.midi.key = uint8_t(p); e.midi.value = 0;
        now += 50;
        shell->surface(e, now);
    }
    // MIDI out's pass now: a strum's notes that are due go out (and Seq Record writes them).
    void midi_pass() {
        QuietOut out;
        shell->midi_output(out, MidiOutput::Clock::time_point(std::chrono::nanoseconds(int64_t(steady_ns()))), now);
    }

    // ---- 9: a Render chord recorded as played ----------------------------------------------------------------------
    void chord_record() {
        select(render_track);
        open_roll();
        expect(ui().settings.rec_quantize, "9 record: Rec quantize (SHIFT + Pad 10) on at first");
        tap(SurfaceButton::SeqRecord); // armed; PLAY records
        const int late = 4 * 24 + 18;  // 1.2.1, 18 ticks late (on the grid it would be 1.2.2)
        expect(play_to(uint32_t(late) + 40) && ui().recording, "9 record: SEQ RECORD and PLAY, recording past 1.2.1");
        const uint64_t ns = stamp_for(render_track, late);
        expect(heard_at(render_track, ns) == late, "9 record: a stamp heard at 1.2.1 + 18 ticks (" + std::to_string(heard_at(render_track, ns)) + ")");
        const auto chord = c().render_grid(render_track).pad[0];
        pad_down(0, ns); // pad 1's chord, its first note now
        midi_pass();     // the strum's later notes, due already, from MIDI out's pass
        pad_up(0);
        // A pad on a MIDI track in the same pass, 18 ticks past 1.3.1: on the grid, as ever.
        select(2);
        expect(play_to(8 * 24 + 18 + 40) && ui().recording, "9 record: still recording past 1.3.1");
        const uint64_t pad_ns = stamp_for(2, 8 * 24 + 18);
        pad_down(5, pad_ns);
        pad_up(5);
        tap(SurfaceButton::SeqRecord);
        stop();
        const auto& p = pattern_of(render_track);
        uint32_t first = UINT32_MAX, last = 0;
        std::set<uint16_t> numbers;
        std::string ticks;
        for (const auto& e : p.events) {
            first = std::min(first, e.tick); last = std::max(last, e.tick);
            numbers.insert(e.chord);
            ticks += " " + std::to_string(e.tick);
        }
        expect(chord.n >= 3 && p.events.size() == chord.n, "9 record: every note of the chord written (" + std::to_string(p.events.size()) + " of " +
                                                               std::to_string(chord.n) + ")");
        expect(first == uint32_t(late), "9 record: its first note where it was played, 18 ticks late with Rec quantize on (" + std::to_string(first) + ")");
        expect(last > first && last - first < chord_reach, "9 record: its strum as played, Wide, inside a beat (ticks" + ticks + ")");
        expect(numbers.size() == 1 && *numbers.begin() != 0, "9 record: all its notes one chord number (" + std::to_string(numbers.size()) + " numbers)");
        const Event* plain = nullptr;
        for (const auto& e : pattern_of(2).events) plain = &e;
        expect(plain && plain->tick == 9 * 24 && !plain->chord, "9 record: a pad on a MIDI track 18 ticks late still lands on the grid, 1.3.2 (" +
                                                                    std::to_string(plain ? int(plain->tick) : -1) + ")");
        select(render_track);
        open_roll();
        expect(walk_to(4, p.events.front().key), "9 record: the wheel onto the recorded chord's first note");
        expect(roll_chord(c().pattern(), c().track(), ui()).size() == chord.n, "9 record: the recorded chord in focus whole");
        pattern_of(2).events.clear(); // as it was for the cases after
        c().sync_pattern(2, c().project.tracks[2].pattern);
    }

    // ---- 10: the wheel, Minus / Plus, landing heard -----------------------------------------------------------------
    std::string at_cursor() {
        const int at = roll_focus(c().pattern(), ui(), -1);
        return std::to_string(int(ui().step_cursor)) + ":" + std::to_string(int(ui().roll_key)) + (at < 0 ? "" : "*");
    }
    RollChord chord_now() { RollChord r; roll_chord_at(c().pattern(), c().track(), ui(), r); return r; }
    // The wheel back to the start, onto chord 1 whole (from inside it, on and back: the wheel going back from a chord
    // at the start stays there).
    void to_start() {
        wheel(-64);
        if (!chord_now().whole) { wheel(1); wheel(-1); }
        rest(300);
    }
    void chord_walk() {
        select(chord_track);
        open_roll();
        chords();
        to_start();
        expect(ui().step_cursor == 0 && ui().roll_key == 67 && chord_now().whole && chord_now().notes.size() == 4,
               "10 walk: back to the start, the wheel lands on chord 1 whole, on its first note G3 (" + at_cursor() + ")");
        // On through the sequence: every place the wheel stops, and whether a note is in focus there.
        std::string walked;
        unsigned chord_notes_alone = 0;
        for (int n = 0; n < 24 && ui().step_cursor < 24; ++n) {
            wheel(1);
            walked += " " + at_cursor();
            const auto r = chord_now();
            if (!r.notes.empty() && !r.whole) ++chord_notes_alone;
        }
        expect(walked.rfind(" 2:67 3:67", 0) == 0 && walked.find(" 16:60*") != std::string::npos && walked.find(" 20:120*") != std::string::npos &&
                   walked.find(" 24:70*") != std::string::npos && walked.find(" 1:") == std::string::npos && !chord_notes_alone,
               "10 walk: past chord 1's later notes (step 2 next), the keyboard's chord once at 2.1.1, chord 3 at 2.2.1, A#3 at 2.3.1, no chord's "
               "note alone (" + walked + ")");
        to_start();
        rest(600);
        ons.clear();
        wheel(1);
        wheel(-1);
        rest(600);
        unsigned heard_chord = 0;
        for (const auto& h : ons) heard_chord += h.track == chord_track && (h.key == 67 || h.key == 70 || h.key == 72 || h.key == 75);
        expect(heard_chord == 4 && ons.size() == 4, "10 walk: landing on chord 1 plays the whole chord once (" + std::to_string(ons.size()) + " notes)");
        // Minus / Plus inside, low to high.
        tap(SurfaceButton::Plus);
        auto r = chord_now();
        expect(!r.whole && r.place == 0 && ui().roll_key == 67, "10 walk: Plus steps inside onto its lowest, G3, 1 OF 4 (" + at_cursor() + ")");
        tap(SurfaceButton::Plus); tap(SurfaceButton::Plus); tap(SurfaceButton::Plus);
        r = chord_now();
        expect(!r.whole && r.place == 3 && ui().roll_key == 75 && ui().step_cursor == 1, "10 walk: up to its highest, D#4, 4 OF 4 (" + at_cursor() + ")");
        tap(SurfaceButton::Plus);
        expect(ui().roll_key == 76 && roll_focus(c().pattern(), ui(), -1) < 0, "10 walk: past the top, Plus a semitone as before (" + at_cursor() + ")");
        tap(SurfaceButton::Minus);
        r = chord_now();
        expect(!r.whole && r.place == 3, "10 walk: Minus back onto D#4, inside (" + at_cursor() + ")");
        wheel(1);
        expect(ui().step_cursor == 2 && chord_now().notes.empty(), "10 walk: the wheel from inside goes on past the chord (" + at_cursor() + ")");
        wheel(-1);
        expect(chord_now().whole && ui().roll_key == 67, "10 walk: and back lands on it whole (" + at_cursor() + ")");
        tap(SurfaceButton::Minus);
        r = chord_now();
        expect(!r.whole && r.place == 3, "10 walk: Minus from whole steps inside onto its highest (" + at_cursor() + ")");
        // A keyboard's chord: notes with no number in one step are one chord.
        wheel(1);
        for (int n = 0; n < 20 && ui().step_cursor < 16; ++n) wheel(1);
        r = chord_now();
        expect(r.whole && r.notes.size() == 3 && ui().roll_key == 60, "10 walk: the keyboard's chord at 2.1.1 one chord, whole (" + at_cursor() + ")");
        // A kit's hits on one tick are not a chord: the wheel walks each.
        select(1);
        open_roll();
        kit_notes();
        note(1, 0, first_pad + 2, 24);
        c().sync_pattern(1, c().project.tracks[1].pattern);
        expect(walk_to(0, first_pad), "10 walk: the kit's A01 at 1.1.1");
        wheel(1);
        RollChord none;
        expect(ui().step_cursor == 0 && ui().roll_key == first_pad + 2 && roll_focus(c().pattern(), ui(), -1) >= 0 &&
                   !roll_chord_at(c().pattern(), c().track(), ui(), none),
               "10 walk: a kit's A01 and A03 on one tick: the wheel walks each, no chord (" + at_cursor() + ")");
        kit_notes();
        c().sync_pattern(1, c().project.tracks[1].pattern);
    }

    // ---- 11: the controls on a chord -------------------------------------------------------------------------------
    std::string field(std::initializer_list<uint32_t> ticks, int which) { // keys (0), velocities (1), lengths (2) at ticks
        std::string out;
        for (auto t : ticks) {
            const Event* e = event_at(t);
            out += (out.empty() ? "" : " ") + (e ? std::to_string(which == 0 ? e->key : which == 1 ? e->velocity : e->length) : std::string("-"));
        }
        return out;
    }
    std::string card_text(unsigned n) {
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, now);
        ui::KnobCard shown;
        describe_card(*snap, card(n), shown);
        return shown.label.toStdString() + " " + shown.value.toStdString();
    }
    void chord_controls() {
        select(chord_track);
        open_roll();
        chords();
        to_start();
        rest(2500);
        size_t depth = c().edits.size();
        // K1 LENGTH: the first note's 150 ticks read 6 steps; to 7, every note 18 longer.
        expect(card(0).kind == Binding::Kind::EventLength && card(0).value == 6 && card_text(0) == "LENGTH 6", "11 controls: K1 LENGTH the first note's, 6 steps (" + card_text(0) + ")");
        turn(0, 7);
        expect(field({18, 22, 26, 30}, 2) == "168 164 160 156", "11 controls: K1 every note's length 18 longer (" + field({18, 22, 26, 30}, 2) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11 controls: K1's turn one undo");
        undo();
        expect(field({18, 22, 26, 30}, 2) == "150 146 142 138", "11 controls: K1 undone");
        rest(2500);
        // K2 VELOCITY: lowest to highest, together; it stops when the highest reaches 127.
        expect(card_text(1) == "VELOCITY 88-104", "11 controls: K2 reads 88-104 (" + card_text(1) + ")");
        depth = c().edits.size();
        turn(1, 98);
        expect(field({18, 22, 26, 30}, 1) == "98 102 108 114", "11 controls: K2 every velocity 10 up (" + field({18, 22, 26, 30}, 1) + ")");
        turn(1, card(1).max);
        expect(field({18, 22, 26, 30}, 1) == "111 115 121 127" && card(1).max == 111, "11 controls: K2 stops at 127, the spread kept (" +
                                                                                       field({18, 22, 26, 30}, 1) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11 controls: K2's gesture one undo");
        undo();
        expect(field({18, 22, 26, 30}, 1) == "88 92 98 104", "11 controls: K2 undone");
        rest(2500);
        // K3 PITCH: each a step in C minor from its own pitch; the card the lowest.
        expect(card(2).kind == Binding::Kind::EventPitch && card(2).id == 67 && card_text(2) == "PITCH G3", "11 controls: K3 PITCH reads the lowest, G3 (" +
                                                                                                              card_text(2) + ")");
        depth = c().edits.size();
        turn(2, 8);
        expect(field({18, 22, 26, 30}, 0) == "68 72 74 77" && chord_now().whole, "11 controls: K3 a place up, each a step in the key: G#3 C4 D4 F4, still whole (" +
                                                                                     field({18, 22, 26, 30}, 0) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11 controls: K3's turn one undo");
        undo();
        expect(field({18, 22, 26, 30}, 0) == "67 70 72 75", "11 controls: K3 undone");
        to_start();
        expect(chord_now().whole, "11 controls: the wheel onto chord 1 again");
        rest(2500);
        button(SurfaceButton::Shift, true);
        expect(card(2).kind == Binding::Kind::EventSemitone && card(2).id == 67, "11 controls: SHIFT + K3 SEMITONE on the chord");
        turn(2, 13);
        button(SurfaceButton::Shift, false);
        expect(field({18, 22, 26, 30}, 0) == "68 71 73 76", "11 controls: SHIFT + K3 a semitone each (" + field({18, 22, 26, 30}, 0) + ")");
        rest(2500);
        undo();
        // One that would leave 0..127: none move.
        for (int n = 0; n < 30 && !(ui().step_cursor == 20 && chord_now().whole); ++n) wheel(1);
        expect(chord_now().whole && ui().roll_key == 120, "11 controls: the wheel onto chord 3 at 2.2.1");
        turn(2, 8);
        expect(field({480, 482, 484}, 0) == "120 123 127" && notice_shown() == "No room to move the notes",
               "11 controls: K3 up with G9 at the top: none move, NO ROOM TO MOVE THE NOTES (" + field({480, 482, 484}, 0) + ", " + notice_shown() + ")");
        rest(2500);
        // SHIFT + K1 NUDGE: the whole chord, off its first note's grid line.
        to_start();
        rest(2500);
        depth = c().edits.size();
        button(SurfaceButton::Shift, true);
        expect(card(0).kind == Binding::Kind::EventNudge && card(0).value == -6, "11 controls: SHIFT + K1 NUDGE the first note's, -6 ticks");
        turn(0, 0);
        button(SurfaceButton::Shift, false);
        expect(event_at(24) && event_at(28) && event_at(32) && event_at(36) && !event_at(18) && chord_now().whole,
               "11 controls: NUDGE to 0 moves all four 6 ticks, the chord still whole (" + field({24, 28, 32, 36}, 0) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11 controls: NUDGE one undo");
        undo();
        expect(field({18, 22, 26, 30}, 0) == "67 70 72 75", "11 controls: NUDGE undone");
        // ERASE: the whole chord, one undo.
        to_start();
        expect(chord_now().whole, "11 controls: chord 1 in focus");
        rest(2500);
        depth = c().edits.size();
        const size_t count = pattern_of(chord_track).events.size();
        tap(SurfaceButton::Erase);
        expect(pattern_of(chord_track).events.size() == count - 4 && !event_at(18) && !event_at(30), "11 controls: ERASE deletes the whole chord");
        expect(c().edits.size() == depth + 1, "11 controls: ERASE one undo");
        undo();
        expect(pattern_of(chord_track).events.size() == count, "11 controls: ERASE undone");
        // ERASE + the encoder: the first note toward the grid, a quarter of the way a click, the spread kept.
        to_start();
        expect(chord_now().whole, "11 controls: chord 1 in focus for the pull");
        rest(2500);
        depth = c().edits.size();
        button(SurfaceButton::Erase, true);
        wheel(1);
        expect(field({19, 23, 27, 31}, 0) == "67 70 72 75", "11 controls: the pull, one click: every note a tick toward 1.1.2 (" +
                                                               field({19, 23, 27, 31}, 0) + ")");
        for (int n = 0; n < 6; ++n) wheel(1);
        button(SurfaceButton::Erase, false);
        expect(field({24, 28, 32, 36}, 0) == "67 70 72 75" && pattern_of(chord_track).events.size() == count,
               "11 controls: pulled on, its first note on the grid and the strum's spread kept, nothing erased (" + field({24, 28, 32, 36}, 0) + ")");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11 controls: the pull one undo");
        undo();
        expect(field({18, 22, 26, 30}, 0) == "67 70 72 75", "11 controls: the pull undone");
        // Inside: K2 one note.
        to_start();
        expect(chord_now().whole, "11 controls: chord 1 again");
        tap(SurfaceButton::Plus); tap(SurfaceButton::Plus);
        expect(card(1).kind == Binding::Kind::EventVelocity && card(1).value == 92, "11 controls: inside on A#3, K2 its own velocity");
        turn(1, 50);
        expect(field({18, 22, 26, 30}, 1) == "88 50 98 104", "11 controls: inside, K2 one note (" + field({18, 22, 26, 30}, 1) + ")");
        rest(2500);
        undo();
        // SHIFT + encoder marks a chord whole.
        to_start();
        expect(chord_now().whole, "11 controls: chord 1 whole to mark");
        button(SurfaceButton::Shift, true);
        wheel(1);
        button(SurfaceButton::Shift, false);
        expect(roll_marked_events(c().pattern(), ui()).size() == 4, "11 controls: SHIFT + encoder marks its four notes together (" +
                                                                        std::to_string(roll_marked_events(c().pattern(), ui()).size()) + ")");
        tap(SurfaceButton::Shift);
        rest(2500);
        // The catch lands on it whole.
        expect(play_to(60), "11 controls: playing past chord 1");
        push_while(1);
        expect(!host.playing() && chord_now().whole && ui().roll_key == 67 && notice_shown() == "Caught chord at 1.1.1",
               "11 controls: a catch on its note focuses the whole chord, CAUGHT CHORD AT 1.1.1 (" + at_cursor() + ", " + notice_shown() + ")");
        // The note sheet on all of it.
        tap(SurfaceButton::WheelPush);
        expect(ui().sheet_open, "11 controls: a push opens the sheet on the chord");
        tap(SurfaceButton::WheelPush); // ACCENT
        bool all = true;
        for (auto t : {18u, 22u, 26u, 30u}) all = all && event_at(t) && (event_at(t)->flags & step_accent);
        expect(all, "11 controls: the sheet's ACCENT on all four notes");
        tap(SurfaceButton::WheelPush);
        all = true;
        for (auto t : {18u, 22u, 26u, 30u}) all = all && event_at(t) && !(event_at(t)->flags & step_accent);
        expect(all, "11 controls: again, off on all four");
        tap(SurfaceButton::TopLeft);
        rest(2500);
    }

    // ---- 11b: K3 on a chord strummed down (Found OS 0.10.26) -------------------------------------------------------------
    // 0.10.25-test crashed on the unit (Worn PK, 2026-12-07, test step 3): K3 turned to its lowest place on a chord whose
    // lowest note isn't its earliest. The chord's notes are listed low to high, and K3 took them out of the pattern in
    // that list's reverse, as if it were the pattern's order: the wrong notes went, then a place past the end. Here a
    // chord strummed down, the last notes of the pattern, as his was.
    void chord_down_pitch() {
        select(chord_track);
        open_roll();
        chords();
        auto& p = pattern_of(chord_track);
        struct N { uint32_t tick; uint8_t key; };
        for (const N n : {N {700, 75}, N {704, 72}, N {708, 70}, N {712, 67}}) { // D#4 C4 A#3 G3, high first, chord 5
            Event e;
            e.tick = n.tick; e.key = n.key; e.velocity = 100; e.length = 40; e.chord = 5;
            p.add(e);
        }
        c().sync_pattern(chord_track, c().project.tracks[chord_track].pattern);
        const size_t count = p.events.size();
        to_start();
        for (int n = 0; n < 60 && !(chord_now().whole && ui().roll_key == 75); ++n) wheel(1);
        expect(chord_now().whole && ui().roll_key == 75 && chord_now().notes.size() == 4, "11b down: the wheel onto the chord strummed down, whole, on D#4 at 2.4.2");
        rest(2500);
        const size_t depth = c().edits.size();
        turn(2, 0); // K3 at its lowest place: seven steps down in C minor, each from its own pitch
        expect(pattern_of(chord_track).events.size() == count && field({700, 704, 708, 712}, 0) == "63 60 58 55",
               "11b down: K3 at its lowest moves every note seven steps down, none lost: D#3 C3 A#2 G2 (" + field({700, 704, 708, 712}, 0) + ", " +
                   std::to_string(pattern_of(chord_track).events.size()) + " notes)");
        expect(chord_now().whole && chord_now().notes.size() == 4, "11b down: still one chord of four, in focus whole");
        rest(2500);
        expect(c().edits.size() == depth + 1, "11b down: one undo");
        undo();
        expect(pattern_of(chord_track).events.size() == count && field({700, 704, 708, 712}, 0) == "75 72 70 67", "11b down: undone (" +
                                                                                                                 field({700, 704, 708, 712}, 0) + ")");
        expect(chord_now().whole && ui().roll_key == 75 && card(2).kind == Binding::Kind::EventPitch,
               "11b down: after the undo the cursor is on the chord again, whole, K3 PITCH (0.10.26: it was left on an empty row)");
        rest(2500);
        // And to its highest place, as his third crash was (K3 79 on the unit).
        turn(2, pitch_places - 1);
        expect(pattern_of(chord_track).events.size() == count && field({700, 704, 708, 712}, 0) == "87 84 82 79",
               "11b down: K3 at its highest moves every note seven steps up, none lost: D#5 C5 A#4 G4 (" + field({700, 704, 708, 712}, 0) + ", " +
                   std::to_string(pattern_of(chord_track).events.size()) + " notes)");
        rest(2500);
        undo();
        // SHIFT + K3 SEMITONE takes the same road: a semitone down.
        rest(2500);
        button(SurfaceButton::Shift, true);
        turn(2, semitone_center - 1);
        button(SurfaceButton::Shift, false);
        expect(pattern_of(chord_track).events.size() == count && field({700, 704, 708, 712}, 0) == "74 71 69 66",
               "11b down: SHIFT + K3 a semitone down, none lost (" + field({700, 704, 708, 712}, 0) + ")");
        rest(2500);
        undo();
        rest(2500);
    }

    // ---- 12: ROLL again, STRUM and DIRECTION -----------------------------------------------------------------------
    std::vector<uint32_t> chord_ticks() { // chord 1's notes' ticks, low to high, -1 for one gone
        std::vector<uint32_t> out;
        for (uint8_t k : {67, 70, 72, 75}) {
            uint32_t at = UINT32_MAX;
            for (const auto& e : pattern_of(chord_track).events) if (e.key == k && e.chord == 1 && e.tick < 96) at = e.tick;
            out.push_back(at);
        }
        return out;
    }
    static std::string list(const std::vector<uint32_t>& v) { std::string s; for (auto t : v) s += (s.empty() ? "" : " ") + std::to_string(t); return s; }
    bool kept() { // velocities and ends as written
        const uint8_t v[] {88, 92, 98, 104};
        const uint8_t k[] {67, 70, 72, 75};
        for (unsigned n = 0; n < 4; ++n) {
            bool found = false;
            for (const auto& e : pattern_of(chord_track).events)
                if (e.key == k[n] && e.chord == 1 && e.tick < 96) found = e.velocity == v[n] && e.tick + e.length == 168;
            if (!found) return false;
        }
        return true;
    }
    void chord_strum() {
        select(chord_track);
        open_roll();
        chords();
        to_start();
        rest(2500);
        tap(SurfaceButton::TopMiddle); // ROLL again
        expect(ui().trig_cards && !card(0).bound() && card_text(1) == "STRUM As played" && card_text(2) == "DIRECTION As played",
               "12 strum: ROLL again on a chord: K1 empty, K2 STRUM and K3 DIRECTION As played (" + card_text(1) + ", " + card_text(2) + ")");
        size_t depth = c().edits.size();
        turn(1, 4); // Wide
        const auto wide = chord_ticks();
        bool up = wide[0] == 18 && wide[0] < wide[1] && wide[1] < wide[2] && wide[2] < wide[3];
        // Wide at 120 BPM: 120 ms, shorter the harder (104), give or take 15 %: 16 to 22 ticks across.
        expect(up && wide[3] - wide[0] >= 14 && wide[3] - wide[0] <= 24 && kept(),
               "12 strum: Wide re-times it from its first tick, up as played, velocities and ends kept (" + list(wide) + ")");
        expect(card_text(1) == "STRUM Wide" && chord_now().whole && ui().roll_key == 67, "12 strum: the card reads Wide, the chord in focus whole");
        rest(2500);
        expect(c().edits.size() == depth + 1, "12 strum: one undo a turn");
        turn(2, 2); // Down
        const auto down = chord_ticks();
        expect(down[3] == 18 && down[3] < down[2] && down[2] < down[1] && down[1] < down[0] && kept() && ui().roll_key == 75,
               "12 strum: DIRECTION Down: D#4 first at its tick, down to G3, the cursor on the new first note (" + list(down) + ")");
        turn(2, 1); // Up
        expect(chord_ticks() == wide, "12 strum: Up again, the same as Wide was (" + list(chord_ticks()) + ")");
        turn(1, 5); // Roll
        const auto roll = chord_ticks();
        expect(roll[0] == 18 && roll[3] - roll[0] > wide[3] - wide[0] && kept(), "12 strum: Roll spreads it wider (" + list(roll) + ")");
        turn(1, 4); // Wide again
        expect(chord_ticks() == wide, "12 strum: Wide, Roll, Wide comes back the same (" + list(chord_ticks()) + ")");
        turn(1, 1); // Off
        const auto off = chord_ticks();
        expect(off == (std::vector<uint32_t> {18, 18, 18, 18}) && kept(), "12 strum: Off puts every note on its first tick (" + list(off) + ")");
        turn(1, 0); // As played, DIRECTION Up
        expect(chord_ticks() == (std::vector<uint32_t> {18, 22, 26, 30}) && kept(), "12 strum: As played puts it back (" + list(chord_ticks()) + ")");
        turn(2, 2); // DIRECTION Down with STRUM As played: the played onsets handed out down
        expect(chord_ticks() == (std::vector<uint32_t> {30, 26, 22, 18}) && kept(), "12 strum: DIRECTION alone hands the played onsets out, D#4 first (" +
                                                                                       list(chord_ticks()) + ")");
        turn(2, 0);
        expect(chord_ticks() == (std::vector<uint32_t> {18, 22, 26, 30}), "12 strum: both As played: as it was played");
        rest(2500);
        // Leaving and coming back: As played again.
        turn(1, 4);
        rest(2500);
        wheel(1); wheel(-1);
        expect(card_text(1) == "STRUM As played" && chord_ticks() == wide, "12 strum: the wheel away and back: the card As played, the notes as left (" +
                                                                              card_text(1) + ")");
        undo();
        expect(chord_ticks() == (std::vector<uint32_t> {18, 22, 26, 30}), "12 strum: one undo puts the last turn back");
        // A note alone: ROLL again is the TRIG row as before.
        for (int n = 0; n < 30 && !(ui().step_cursor == 24); ++n) wheel(1);
        expect(card(0).kind == Binding::Kind::EventRatchet && card(2).kind == Binding::Kind::EventCondition,
               "12 strum: on A#3 alone, ROLL again is the TRIG row as before");
        tap(SurfaceButton::TopMiddle);
        rest(2500);
    }

    // ---- 13: the file, Double Seq and a paste ------------------------------------------------------------------------
    // Whether any chord number names notes more than a beat apart (two chords).
    bool one_chord_a_number(const Pattern& p) {
        std::map<uint16_t, std::pair<uint32_t, uint32_t>> spans;
        for (const auto& e : p.events) {
            if (!e.chord) continue;
            auto [it, made] = spans.try_emplace(e.chord, e.tick, e.tick);
            if (!made) { it->second.first = std::min(it->second.first, e.tick); it->second.second = std::max(it->second.second, e.tick); }
        }
        for (const auto& [number, span] : spans) if (span.second - span.first >= chord_reach) return false;
        return true;
    }
    void chord_file() {
        select(chord_track);
        open_roll();
        chords();
        pattern_of(render_track).events.clear(); // only track 5 holds chord numbers now
        c().sync_pattern(render_track, c().project.tracks[render_track].pattern);
        const auto bytes = save_project(c().project, c().patterns);
        const std::string raw(bytes.begin(), bytes.end());
        unsigned tags = 0;
        for (size_t at = raw.find("CHRD"); at != std::string::npos; at = raw.find("CHRD", at + 4)) ++tags;
        expect(tags == 1, "13 file: CHRD written for the one pattern with chord numbers, none for the rest (" + std::to_string(tags) + ")");
        auto back = std::make_unique<Project>();
        auto back_bank = std::make_unique<PatternBank>();
        const unsigned seq = c().project.tracks[chord_track].pattern % pattern_count;
        expect(load_project(bytes, *back, *back_bank).empty() && back_bank->at[chord_track][seq] == pattern_of(chord_track),
               "13 file: read back, the chord numbers as they were");
        const std::string path = (root / "Chord Check.mldp").string();
        c().save_project_to(path);
        for (int n = 0; n < 40; ++n) { store->service(*platform); now += 1; shell->lights(*lights, now); }
        settle();
        c().new_project();
        settle();
        store->load(path);
        for (int n = 0; n < 40; ++n) { store->service(*platform); now += 1; shell->lights(*lights, now); }
        settle();
        bool same = false;
        for (const auto& e : pattern_of(chord_track).events) if (e.tick == 30) same = e.chord == 1;
        expect(same && c().project_path == path, "13 file: saved to the card and opened again, chord 1's numbers there");
        select(chord_track);
        open_roll();
        chords();
        rest(2500);
        // Double Seq (SHIFT + Pad 3): the new half's chords numbered afresh.
        button(SurfaceButton::Shift, true);
        pad(2);
        button(SurfaceButton::Shift, false);
        const auto& doubled = pattern_of(chord_track);
        std::set<uint16_t> second;
        for (const auto& e : doubled.events) if (e.tick >= 2 * bar && e.chord) second.insert(e.chord);
        expect(doubled.length == 4 * bar && one_chord_a_number(doubled) && second.size() == 2 && !second.count(1) && !second.count(3),
               "13 file: Double Seq leaves no number naming two chords, the copies their own (" + std::to_string(second.size()) + ")");
        undo();
        expect(pattern_of(chord_track).length == 2 * bar, "13 file: Double Seq undone");
        // A paste of chord 1 marked: the copies a number of their own. Marking walks the cursor on to 1.1.3, where
        // the copies go.
        to_start();
        button(SurfaceButton::Shift, true);
        wheel(1);
        button(SurfaceButton::Shift, false);
        button(SurfaceButton::Shift, true); // SHIFT + ERASE copies the marked notes
        tap(SurfaceButton::Erase);
        button(SurfaceButton::Shift, false);
        expect(ui().step_cursor == 2 && roll_marked_events(c().pattern(), ui()).size() == 4, "13 file: chord 1 marked and copied, the cursor at 1.1.3");
        tap(SurfaceButton::WheelPush); // pasted at the cursor
        std::set<uint16_t> numbers;
        unsigned copies = 0;
        for (const auto& e : pattern_of(chord_track).events)
            if (e.tick >= 48 && e.tick < 96 && e.chord) { numbers.insert(e.chord); ++copies; }
        expect(copies == 4 && numbers.size() == 1 && !numbers.count(1) && one_chord_a_number(pattern_of(chord_track)),
               "13 file: a paste of chord 1 gives the copies a number of their own (" + std::to_string(copies) + " copies)");
        rest(2500);
        tap(SurfaceButton::Shift);
        chords();
    }

    // ---- 14: Roll's rows (Found OS 0.10.27, shell/roll_rows.h) -------------------------------------------------------
    // The rows as the page draws them (after roll_follow()), and their keys top to bottom.
    UiState view_now() { UiState v = ui(); roll_follow(c().pattern(), v); return v; }
    RollRows rows_now() { return roll_rows_of(view_now(), roll_pads(c().track())); } // Found OS 0.10.29: a kit's eight pads
    int top_now() { return view_now().roll_top; }
    static std::string keys_text(const std::vector<int>& keys) { std::string s; for (int k : keys) s += (s.empty() ? "" : " ") + std::to_string(k); return s; }
    // Every key in `keys` on the 12 rows as drawn.
    bool on_rows(std::initializer_list<int> keys) {
        const int top = top_now();
        for (int k : keys) if (k > top || k < top - int(roll_rows) + 1) return false;
        return true;
    }
    // Track 5 as written, four bars: chords 21 (C3 D#3 G3) at 1.2.1, 22 (D3 F3 G#3) at 1.3.1 and 23 (D#3 G3 A#3) at
    // 1.4.1, strummed up; F4 at 3.1.1, D5 at 3.2.1 and D#4 at 3.2.3 (12 rows between them); Render's Lo-fi top row in
    // bar 4 (Bm7b5, Em7, Am7, Fmaj7 as chords 24 to 27, one a beat, strummed up: 32 rows, 16 pitches).
    static constexpr uint32_t bar4 = 3 * 384;
    void rows_notes() {
        auto& p = pattern_of(chord_track);
        p.events.clear();
        auto add = [&](uint32_t tick, uint8_t key, uint16_t length, uint16_t chord, uint8_t velocity = 100) {
            Event e;
            e.tick = tick; e.key = key; e.length = length; e.chord = chord; e.velocity = velocity;
            p.add(e);
        };
        const uint8_t close[3][3] {{60, 63, 67}, {62, 65, 68}, {63, 67, 70}};
        for (unsigned i = 0; i < 3; ++i)
            for (unsigned k = 0; k < 3; ++k) add(96 * (i + 1) + 4 * k, close[i][k], 40, uint16_t(21 + i));
        add(2 * bar, 77, 48, 0); add(2 * bar + 96, 86, 48, 0); add(2 * bar + 144, 75, 48, 0);
        const uint8_t lofi[4][5] {{47, 59, 62, 65, 69}, {52, 64, 67, 71, 74}, {45, 57, 60, 64, 67}, {53, 65, 69, 72, 76}};
        const uint8_t velocity[5] {104, 98, 94, 90, 96};
        for (unsigned i = 0; i < 4; ++i)
            for (unsigned k = 0; k < 5; ++k) add(bar4 + 96 * i + 4 * k, lofi[i][k], uint16_t(88 - 4 * k), uint16_t(24 + i), velocity[k]);
        c().sync_pattern(chord_track, c().project.tracks[chord_track].pattern);
    }
    void rows_setup() {
        stop();
        select(chord_track);
        open_roll();
        c().set_length(4 * bar); // set up as written: the sequence four bars long
        rows_notes();
        if (ui().copying != UiState::Copying::Off) tap(SurfaceButton::WheelPush); // 13's paste: a push ends the copying ("Copy off")
        expect(ui().copying == UiState::Copying::Off && !ui().sheet_open, "14 fit: nothing being copied, no sheet open");
        c().edits.clear();
        rest(2500);
        expect(pattern_of(chord_track).length == 4 * bar && melody_roll(c().track()), "14 fit: track 5 a melody track four bars long");
    }
    // The drawn picture has the focus color (a note in focus, or a chord in focus whole) at each of `notes` (tick, key),
    // a step into it, at its row `y_of(key)` (1x, the row's middle).
    template <class RowY> unsigned drawn_in_focus(const std::vector<std::pair<uint32_t, int>>& notes, RowY&& y_of, std::string& why) {
        const auto image = draw_page();
        const auto& pal = ui::palettes[ui().settings.palette % ui::palettes.size()];
        const juce::Colour text = ui::hex(pal.text);
        unsigned seen = 0;
        for (const auto& [tick, key] : notes) {
            const auto px = image->getPixelAt(int(2 * step_x(tick + 24)), int(2 * y_of(key)));
            if (near(px, text, 8)) ++seen;
            else why += " " + note_name(key) + " " + hex(px);
        }
        return seen;
    }

    // ---- 14 fit: the encoder onto a chord, the rows centered on it ----------------------------------------------------
    void rows_fit() {
        wheel(-64); // to the start: step 1.1.1, nothing there
        for (int n = 0; n < 80 && ui().roll_key > 40; ++n) tap(SurfaceButton::Minus); // the cursor's row down to E1
        expect(ui().step_cursor == 0 && ui().roll_key <= 40 && top_now() <= 51 && !on_rows({60}), "14 fit: the rows down at E1, chord 21 off them (top " +
                                                                                                   std::to_string(top_now()) + ")");
        expect(walk_to(4, 60) && roll_chord(c().pattern(), c().track(), ui()).size() == 3, "14 fit: the encoder lands on chord 21 at 1.2.1, whole");
        expect(top_now() == 69 && rows_now().keys.size() == roll_rows,
               "14 fit: the rows centered on it, two above G3 and two below C3: G#3 down to G2, 12 rows as before (top " + std::to_string(top_now()) + ")");
        std::string why;
        const unsigned seen = drawn_in_focus({{96, 60}, {100, 63}, {104, 67}}, [&](int key) { return row_top(key) + 5; }, why);
        expect(seen == 3, "14 fit: all three of its notes drawn in focus (" + std::to_string(seen) + " of 3:" + why + ")");
        // Between fits, Minus / Plus move the rows with the cursor (inside the chord first, then a semitone a press).
        for (int n = 0; n < 5; ++n) tap(SurfaceButton::Plus); // inside on C3, D#3, G3, then G#3, A3
        expect(ui().roll_key == 69 && top_now() == 69, "14 scroll: Plus to A3, the top row: the rows hold (" + std::to_string(top_now()) + ")");
        tap(SurfaceButton::Plus); tap(SurfaceButton::Plus);
        expect(ui().roll_key == 71 && top_now() == 72, "14 scroll: on to B3, the rows follow a row from the edge, nothing pulls them back (" +
                                                           std::to_string(top_now()) + ")");
    }

    // ---- 14 play: while it plays, the rows onto each chord as it starts, only when part of it is off them ----------
    void rows_play() {
        for (int n = 0; n < 40 && ui().roll_key < 85; ++n) tap(SurfaceButton::Plus); // the cursor's row up to C#5, the chords off
        const int before = top_now();
        expect(ui().roll_key == 85 && before == 86 && !on_rows({60}), "14 play: the rows up at C#5, chords 21 to 23 off them (top " + std::to_string(before) + ")");
        expect(play_to(60) && top_now() == before, "14 play: playing, before chord 21 starts: the rows as they were (" + std::to_string(top_now()) + ")");
        expect(play_to(110) && top_now() == 69 && on_rows({60, 63, 67, int(ui().roll_key)}),
               "14 play: chord 21 started: the rows centered on it, G#3 to G2, the cursor's row on them (" + std::to_string(top_now()) + ", " +
                   std::to_string(int(ui().roll_key)) + ")");
        expect(play_to(210) && top_now() == 69, "14 play: chord 22 (D3 to G#3) fits: the grid holds still (" + std::to_string(top_now()) + ")");
        expect(play_to(300) && top_now() == 72 && on_rows({63, 67, 70}), "14 play: chord 23's A#3 off the top: centered on it, B3 to C3 (" +
                                                                             std::to_string(top_now()) + ")");
        stop();
    }

    // ---- 14 fit: a catch on a chord, the rows centered on it ----------------------------------------------------------
    void rows_catch() {
        expect(walk_to(4, 60) && top_now() == 69, "14 fit: the encoder back onto chord 21, centered (" + std::to_string(top_now()) + ")");
        for (int n = 0; n < 6; ++n) tap(SurfaceButton::Plus); // inside, then up to A#3: the rows a row higher
        expect(ui().roll_key == 70 && top_now() == 71 && on_rows({60, 63, 67}), "14 fit: chord 21 on the rows, not centered (top " +
                                                                                    std::to_string(top_now()) + ")");
        expect(play_to(150) && top_now() == 71, "14 play: chord 21 started and fits: the grid holds still (" + std::to_string(top_now()) + ")");
        push_while(1);
        expect(!host.playing() && chord_now().whole && ui().roll_key == 60 && notice_shown() == "Caught chord at 1.2.1",
               "14 fit: a catch on chord 21 focuses it whole (" + at_cursor() + ", " + notice_shown() + ")");
        expect(top_now() == 69, "14 fit: and the rows center on it (" + std::to_string(top_now()) + ")");
        rest(2500);
    }

    // ---- 14 minus: Minus / Plus move the rows, never the notes -------------------------------------------------------
    void rows_minus() {
        button(SurfaceButton::Shift, true); // SHIFT + encoder marks chord 21 whole
        wheel(1);
        button(SurfaceButton::Shift, false);
        expect(roll_selected(ui(), c().track().pattern) && roll_marked_events(c().pattern(), ui()).size() == 3, "14 minus: chord 21 marked");
        const int key = ui().roll_key;
        tap(SurfaceButton::Plus);
        expect(field({96, 100, 104}, 0) == "60 63 67" && ui().roll_key == key + 1 && roll_marked_events(c().pattern(), ui()).size() == 3 &&
                   roll_selected(ui(), c().track().pattern),
               "14 minus: Plus moves the cursor's row a semitone, the marked notes stay put and marked (" + field({96, 100, 104}, 0) + ")");
        tap(SurfaceButton::Minus); tap(SurfaceButton::Minus);
        expect(field({96, 100, 104}, 0) == "60 63 67" && ui().roll_key == key - 1 && roll_selected(ui(), c().track().pattern),
               "14 minus: Minus twice, the same (" + field({96, 100, 104}, 0) + ")");
        rest(2500);
        turn(2, pitch_places - 1); // K3 seven steps in C minor: an octave
        expect(field({96, 100, 104}, 0) == "72 75 79" && roll_marked_events(c().pattern(), ui()).size() == 3,
               "14 minus: K3 seven steps up takes the marked notes an octave, C4 D#4 G4, still marked (" + field({96, 100, 104}, 0) + ")");
        turn(2, pitch_center); // and back
        expect(field({96, 100, 104}, 0) == "60 63 67", "14 minus: K3 back to the middle, as they were (" + field({96, 100, 104}, 0) + ")");
        rest(2500);
        button(SurfaceButton::Shift, true);
        turn(2, semitone_places - 1); // SHIFT + K3 12 semitones
        const std::string up = field({96, 100, 104}, 0);
        turn(2, semitone_center);
        button(SurfaceButton::Shift, false);
        expect(up == "72 75 79" && field({96, 100, 104}, 0) == "60 63 67" && roll_selected(ui(), c().track().pattern),
               "14 minus: SHIFT + K3 12 semitones takes them an octave too, and back, still marked (" + up + ")");
        rest(2500);
        tap(SurfaceButton::Shift); // a SHIFT tap clears the marks
        expect(!roll_selected(ui(), c().track().pattern), "14 minus: a SHIFT tap clears them");
        // A kit: its marked hit stays on its pad.
        select(1);
        open_roll();
        expect(walk_to(0, first_pad), "14 minus: the kit's A01 at 1.1.1");
        button(SurfaceButton::Shift, true);
        wheel(1);
        button(SurfaceButton::Shift, false);
        tap(SurfaceButton::Plus);
        expect(key_at(0) == first_pad && roll_selected(ui(), c().track().pattern), "14 minus: on a kit too, Plus leaves the marked hit on A01 (" +
                                                                                     std::to_string(key_at(0) - first_pad + 1) + ")");
        tap(SurfaceButton::Shift);
        rest(2500);
        select(chord_track);
        open_roll();
    }

    // ---- 14 view: new steps in view, the rows fit their notes ---------------------------------------------------------
    void rows_view() {
        expect(walk_to(12, 63) && chord_now().whole && top_now() == 72, "14 view: the encoder onto chord 23, centered (" + std::to_string(top_now()) + ")");
        expect(walk_to(36, 86), "14 view: the encoder on through bar 2 onto D5 at 3.2.1");
        expect(top_now() == 86 && on_rows({77, 86, 75}), "14 view: the steps in view moved, so the rows fit their notes, D5 down to D#4 (top " +
                                                            std::to_string(top_now()) + ")");
        // Follow (Page): stopped with the rows up high, PLAY turns the page to bar 1, then to bar 3.
        for (int n = 0; n < 40 && ui().roll_key < 100; ++n) tap(SurfaceButton::Plus);
        expect(ui().roll_key == 100 && !on_rows({86}), "14 view: the rows up at E6, off the notes (top " + std::to_string(top_now()) + ")");
        expect(play_to(30) && roll_first(c().pattern(), view_now()) == 0 && on_rows({60, 70, int(ui().roll_key)}),
               "14 view: Follow turns to bar 1, the rows onto its notes and the cursor's row with them (top " + std::to_string(top_now()) + ")");
        expect(play_to(2 * bar + 30) && roll_first(c().pattern(), view_now()) == 32 && top_now() == 86 && on_rows({77, 86, 75, int(ui().roll_key)}),
               "14 view: Follow turns to bar 3, the rows onto its notes, D5 down to D#4 (top " + std::to_string(top_now()) + ")");
        stop();
    }

    // ---- 14 tall: a chord taller than 12 rows, the rows toward its middle as far as keeps the cursor's note on them ---
    // The fold was built and taken out the same day (Worn PK, 2026-12-07: "I'd rather go back so I can see the whole
    // chromatic scale. I'll accept the limitation of the small screen"): 12 rows, every semitone, always.
    void rows_tall() {
        wheel(64); // to the end, so bar 4 alone is in view: Render's Lo-fi top row, A1 up to E4, 32 rows
        expect(walk_to(56, 45) && chord_now().whole && chord_now().notes.size() == 5, "14 tall: the encoder onto Am7 at 4.3.1, whole, on A1");
        auto rows = rows_now();
        expect(rows.keys.size() == roll_rows && rows.keys.front() == 56 && rows.keys.back() == 45 && ui().roll_key == 45,
               "14 tall: Am7 (A1 to G3, 23 rows) doesn't fit: 12 rows, every semitone, from A1 on the bottom row up toward its middle (" +
                   std::to_string(rows.keys.front()) + " to " + std::to_string(rows.keys.back()) + ")");
        tap(SurfaceButton::Plus); // inside, onto its lowest, A1
        tap(SurfaceButton::Plus); // A2, past the top row: the rows follow the cursor
        rows = rows_now();
        expect(ui().roll_key == 57 && rows.row_of(57) >= 0 && rows.keys.size() == roll_rows,
               "14 tall: plus walks up the chord, the rows following the cursor onto A2 (" + std::to_string(rows.keys.front()) + " to " +
                   std::to_string(rows.keys.back()) + ")");
        // Playing: every chord in bar 4 is taller than the rows, and each moves them onto the 12 rows holding the most of its
        // notes, its four upper notes over the bass (Worn PK, 0.10.28 step 4 and 0.10.29 step 1: "the largest concentration
        // of notes"). Measured once bar 4 plays, so Follow's page turns before it (section 14 view) are past.
        expect(play_to(bar4 + 100) && top_now() == 74 && on_rows({64, 67, 71, 74}) && !on_rows({52}),
               "14 tall: playing, Em7 started: the rows on its upper four, E3 to D4, 74 to 63, the bass off (" + std::to_string(top_now()) + ")");
        expect(play_to(bar4 + 200) && top_now() == 67 && on_rows({57, 60, 64, 67}) && !on_rows({45}),
               "14 tall: Am7 started: the rows on A2 to G3, 67 to 56, A1 off (" + std::to_string(top_now()) + ")");
        expect(play_to(bar4 + 300) && top_now() == 76 && on_rows({65, 69, 72, 76}) && !on_rows({53}),
               "14 tall: Fmaj7 started: the rows on F3 to E4, 76 to 65, F2 off (" + std::to_string(top_now()) + ")");
        stop();
    }

    // ---- 14 kit: a kit's Roll, eight pads at a time (Found OS 0.10.29) ---------------------------------------------
    // Worn PK testing 0.10.28, step 7: "This should mimic how it looks on the Live 3. Pad A1 is the lowest and the max is
    // H16. Due to the small screen size, let's only show 8 pads at a time and the user can use the scroll or +/- to move
    // around" (mockups/fix-roll k2, k3, settled 2026-12-10).
    // A pad's name as the MPC writes it, worked out here: bank letter, then the pad in its bank, two digits (A01, B07).
    static std::string pad_called(int key) {
        const int pad = key - int(first_pad), n = pad % 16 + 1;
        return std::string(1, char('A' + pad / 16)) + (n < 10 ? "0" : "") + std::to_string(n);
    }
    // The name a kit row's gutter should hold, drawn again here on the row's own ground in `ink` with the floor size's
    // semibold, right-aligned 4 px short of the gutter's edge: the pixels of `image` that differ from it there.
    unsigned name_differs(const juce::Image& image, int key, juce::Colour ground, juce::Colour ink) {
        juce::Image want(juce::Image::ARGB, 640, 480, true);
        {
            juce::Graphics g(want);
            g.addTransform(juce::AffineTransform::scale(2.0f));
            ui::Paint p(g);
            g.fillAll(ui::colour::bg);
            p.fill(0, row_top(key), 320, row_h - 0.5f, ground);
            p.text(juce::String(pad_called(key)), 0, row_top(key), gutter - 4, row_h - 0.5f, ui::plain(ink, ui::type::small, ui::Weight::SemiBold),
                   juce::Justification::centredRight);
        }
        unsigned differ = 0;
        for (int y = int(2 * row_top(key)) + 2; y < int(2 * (row_top(key) + row_h - 0.5f)) - 1; ++y)
            for (int x = 0; x < int(2 * (gutter - 4)); ++x) differ += !near(image.getPixelAt(x, y), want.getPixelAt(x, y), 12);
        return differ;
    }
    // Every row of the kit drawn named by its pad, the cursor's in the track's color, the rest dim; "" when they are.
    std::string unnamed_rows(const juce::Image& image) {
        const auto& pal = ui::palettes[ui().settings.palette % ui::palettes.size()];
        std::string out;
        for (int r = 0; r < int(roll_pad_rows); ++r) {
            const int key = top_key - r;
            const bool shade = (key - int(first_pad)) / 4 % 2 != 0;
            const unsigned differ = name_differs(image, key, ui::hex(shade ? pal.quiet : pal.panel), key == shown.roll_key ? ui::track_colour(1) : ui::colour::dim);
            if (differ) out += " " + pad_called(key) + " (" + std::to_string(differ) + " px)";
        }
        return out;
    }
    // The gutter's line drawn at `x` (1x), down the rows.
    bool gutter_line_at(const juce::Image& image, int x) {
        for (float y : {top + 20, top + 63, top + 100})
            if (!near(image.getPixelAt(2 * x + 1, int(2 * y)), ui::colour::line, 3)) return false;
        return true;
    }
    // A dot for hits past the rows in step `step`'s column, on the top edge or the bottom one.
    bool dot_at(const juce::Image& image, unsigned step, bool above) {
        return near(image.getPixelAt(int(column_x(step)), int(2 * (above ? top + 2 : top + 126 - 2.5f))), ui::colour::mid, 8);
    }
    // The place bar on the right edge: its mark near the bottom (A01 in view) or the top (H16 in view).
    bool pad_place_at(const juce::Image& image, bool at_top) {
        return near(image.getPixelAt(635, int(2 * (at_top ? top + 3 : top + 123))), ui::colour::mid, 8) &&
               !near(image.getPixelAt(635, int(2 * (at_top ? top + 123 : top + 3))), ui::colour::mid, 8);
    }
    void rows_kit() {
        select(1);
        open_roll();
        kit_notes();
        note(1, 48, first_pad + 15, 24); // A16 at 1.1.3: above the eight rows while A01 is at the bottom
        c().sync_pattern(1, c().project.tracks[1].pattern);
        expect(walk_to(0, first_pad), "14 kit: the kit's A01 at 1.1.1");
        rest(300);
        const auto image = draw_page();
        auto rows = rows_now();
        expect(rows.keys.size() == roll_pad_rows && rows.keys.front() == int(first_pad) + 7 && rows.keys.back() == int(first_pad) &&
                   top_key == rows.keys.front(),
               "14 kit: eight rows, A01 at the bottom up to A08, the cursor low (" + keys_text(rows.keys) + ")");
        const std::string unnamed = unnamed_rows(*image);
        expect(unnamed.empty(), "14 kit: each row named by its pad, A01 (the cursor's, in the track's color) up to A08 (not:" + unnamed + ")");
        // Where the new geometry puts them (at 2x): the gutter's line at 31 px; A03's hit at 1.2.1, velocity 127, in the
        // track's color in the middle of its 15.75 px row, the row's ground 1 px under its top and over its bottom (the hit
        // 2 px in from each), in the fifth of 16 columns of 17.94 px from 32 px.
        const auto& pal = ui::palettes[ui().settings.palette % ui::palettes.size()];
        const juce::Colour panel = ui::hex(pal.panel), own = ui::track_colour(1);
        const int a03 = int(first_pad) + 2, hit_x = int(2 * (step_x(96) + column / 2));
        const auto middle = image->getPixelAt(hit_x, int(2 * (row_top(a03) + 7.625f)));
        const auto over = image->getPixelAt(hit_x, int(2 * (row_top(a03) + 1))), under = image->getPixelAt(hit_x, int(2 * (row_top(a03) + 14.5f)));
        expect(gutter_line_at(*image, 31) && near(middle, own, 3) && near(over, panel, 3) && near(under, panel, 3),
               "14 kit: the gutter's line at 31 px, A03's hit where the new geometry puts it (" + hex(middle) + " in, " + hex(over) + " over, " +
                   hex(under) + " under)");
        expect(dot_at(*image, 2, true) && !dot_at(*image, 6, true), "14 kit: A16's hit at 1.1.3, above the rows, a dot on the top edge, none where no hit is");
        expect(pad_place_at(*image, false), "14 kit: the place bar's mark at the bottom, A01 in view");
        // Found OS 0.10.29 (Worn PK testing 0.10.28, step 7: "I can hit - and go past 1"): minus and plus stay on the kit's
        // pads, A01 (key 36) to H16 (key 163); they used to go under A01 and stop at 127, short of H16.
        tap(SurfaceButton::Minus);
        expect(ui().roll_key == first_pad, "14 kit: minus on A01 stays on A01 (" + std::to_string(int(ui().roll_key)) + ")");
        expect(rows_now().keys.back() == int(first_pad), "14 kit: and the rows stay A01 to A08, never under A01 (" + keys_text(rows_now().keys) + ")");
        for (int n = 0; n < 6; ++n) tap(SurfaceButton::Plus);
        expect(ui().roll_key == first_pad + 6 && rows_now().keys.front() == int(first_pad) + 7,
               "14 kit: plus a pad at a time up to A07, the rows hold, A01 to A08 (" + keys_text(rows_now().keys) + ")");
        tap(SurfaceButton::Plus);
        expect(ui().roll_key == first_pad + 7 && rows_now().keys.front() == int(first_pad) + 8,
               "14 kit: plus onto A08, the rows follow it a pad from the top, A02 to A09 (" + keys_text(rows_now().keys) + ")");
        for (int n = 0; n < 4; ++n) tap(SurfaceButton::Plus);
        expect(ui().roll_key == first_pad + 11 && rows_now().keys.front() == int(first_pad) + 12 && rows_now().keys.back() == int(first_pad) + 5,
               "14 kit: on to A12, the rows A06 to A13 as k3 (" + keys_text(rows_now().keys) + ")");
        rest(300);
        const auto up = draw_page();
        const std::string unnamed_up = unnamed_rows(*up);
        expect(unnamed_up.empty(), "14 kit: scrolled up, each row named A06 to A13 (not:" + unnamed_up + ")");
        expect(dot_at(*up, 0, false) && dot_at(*up, 4, false) && dot_at(*up, 8, false) && dot_at(*up, 2, true) && !dot_at(*up, 6, false),
               "14 kit: scrolled up, A01's, A03's and A02's hits dots on the bottom edge, A16's on the top");
        // On up to H16 and back, the rows looked at after every press.
        int last = rows_now().keys.front();
        unsigned off = 0;
        std::string bad;
        auto watch = [&] {
            const auto v = rows_now();
            const int key = ui().roll_key, high = v.keys.front(), low = v.keys.back();
            const bool ok = v.keys.size() == roll_pad_rows && low >= int(first_pad) && high <= int(sampler_last_key) && key >= low && key <= high &&
                            (key < high || high == int(sampler_last_key)) && (key > low || low == int(first_pad)) && std::abs(high - last) <= 1;
            if (!ok && ++off <= 3) bad += " " + pad_called(key) + " on " + pad_called(low) + " to " + pad_called(high);
            last = high;
        };
        for (int n = 11; n < 140; ++n) { tap(SurfaceButton::Plus); watch(); }
        expect(ui().roll_key == sampler_last_key, "14 kit: plus climbs to H16 and stops there (" + std::to_string(int(ui().roll_key)) + ")");
        expect(!off && rows_now().keys.front() == int(sampler_last_key),
               "14 kit: the rows followed it up a pad at a time, a pad from the edge, and stop with H16 on the top row (" + std::to_string(off) +
                   " off:" + bad + ")");
        rest(300);
        const auto high_end = draw_page();
        const std::string unnamed_high = unnamed_rows(*high_end);
        expect(unnamed_high.empty() && pad_place_at(*high_end, true), "14 kit: at the top, each row named H09 to H16, the place bar's mark at the top (not:" +
                                                                         unnamed_high + ")");
        // Minus a pad at a time on a kit, even from H16 at 1.1.1 where A01 has a hit (it used to jump to the hit: Worn PK's
        // "a pad at a time", settled with the layout); each press one pad down.
        int jumps = 0;
        for (int n = 0; n < 140; ++n) {
            const int was = ui().roll_key;
            tap(SurfaceButton::Minus); watch();
            if (ui().roll_key != std::max(was - 1, int(first_pad))) ++jumps;
        }
        expect(!jumps, "14 kit: minus one pad a press all the way down from H16, no jump to A01's hit at 1.1.1 (" + std::to_string(jumps) + " jumps)");
        // Found OS 0.10.30 (Worn PK testing 0.10.29: "hold down the + and - to keep the scroll going"): plus held a second
        // goes on a pad at a time after the wait, and stops when let go; minus held back down stops at A01.
        button(SurfaceButton::Plus, true);
        rest(1000);
        button(SurfaceButton::Plus, false);
        const int held_to = ui().roll_key;
        rest(500);
        expect(held_to >= int(first_pad) + 6 && held_to <= int(first_pad) + 14 && ui().roll_key == held_to,
               "14 kit: plus held a second goes on, A01 to " + pad_called(held_to) + ", and stops when let go (" + pad_called(ui().roll_key) + ")");
        button(SurfaceButton::Minus, true);
        rest(2000);
        button(SurfaceButton::Minus, false);
        expect(ui().roll_key == first_pad, "14 kit: minus held goes back down and stops at A01 (" + pad_called(ui().roll_key) + ")");
        expect(ui().roll_key == first_pad, "14 kit: and minus back down to A01, no further (" + std::to_string(int(ui().roll_key)) + ")");
        expect(!off && rows_now().keys.back() == int(first_pad),
               "14 kit: the rows followed it down the same way and stop with A01 on the bottom row (" + std::to_string(off) + " off:" + bad + ")");
        // A 16 Levels lane keeps its 12 rows (a row a pitch of its pad) in the 23 px gutter.
        tap(SurfaceButton::SixteenLevels);
        expect(roll_lane(c().track()) >= 0 && !roll_pads(c().track()), "14 kit: 16 LEVELS on, Roll shows its lane");
        rest(300);
        const auto lane = draw_page();
        expect(rows_now().keys.size() == roll_rows && gutter_line_at(*lane, 22) && !gutter_line_at(*lane, 31),
               "14 kit: a 16 Levels lane still 12 rows, its gutter's line at 22 px (" + std::to_string(rows_now().keys.size()) + " rows)");
        tap(SurfaceButton::SixteenLevels);
        expect(roll_pads(c().track()), "14 kit: 16 LEVELS off, the kit's pads again");
        kit_notes();
        c().sync_pattern(1, c().project.tracks[1].pattern);
        select(chord_track);
        open_roll();
        rest(300);
        const auto melody_image = draw_page();
        expect(rows_now().keys.size() == roll_rows && gutter_line_at(*melody_image, 22) && !gutter_line_at(*melody_image, 31),
               "14 kit: a melody track still 12 rows, its gutter's line at 22 px (" + std::to_string(rows_now().keys.size()) + " rows)");
        chords();
        c().set_length(2 * bar);
    }

    // ---- 15 and 16: TAKE and REDO BAR (Found OS 0.10.28, shell/roll_take.h) ------------------------------------------
    // The labels the screen draws now on B1-B3 and K1-K3 (the controls audit's record), joined "B1 / B2 / B3".
    std::string drawn_row(bool knobs) {
        ui::ControlsSeen seen;
        ui::audit_controls(&seen);
        draw_page();
        ui::audit_controls(nullptr);
        const auto& row = knobs ? seen.knobs : seen.keys;
        return row[0].toStdString() + " / " + row[1].toStdString() + " / " + row[2].toStdString();
    }
    // A note added to track `t`'s pattern as it was played (set up as written).
    void put_note(unsigned t, uint32_t tick, uint8_t key, uint8_t velocity, uint16_t length, uint16_t chord = 0) {
        Event e;
        e.tick = tick; e.key = key; e.velocity = velocity; e.length = length; e.chord = chord;
        pattern_of(t).add(e);
    }
    // Each note of the selected track's pattern from tick `from` to `to`: "tick:key", or "tick:key:velocity:length".
    std::string notes_in(uint32_t from, uint32_t to, bool full = false) {
        std::string out;
        for (const auto& e : c().pattern().events) {
            if (e.tick < from || e.tick >= to) continue;
            out += (out.empty() ? "" : " ") + std::to_string(e.tick) + ":" + std::to_string(e.key);
            if (full) out += ":" + std::to_string(e.velocity) + ":" + std::to_string(e.length);
        }
        return out;
    }
    void shift_key(SurfaceButton b) { button(SurfaceButton::Shift, true); tap(b); button(SurfaceButton::Shift, false); }
    unsigned heard_on(unsigned t, unsigned key) const { unsigned n = 0; for (const auto& h : ons) n += h.track == t && h.key == key; return n; }
    // PLAY (unless playing), then the engine on until track `t` sends `key` out of MIDI: where it plays then; -1 never.
    int sent_at(unsigned t, unsigned key, unsigned most = 9000) {
        if (!host.playing()) tap(SurfaceButton::Play);
        for (unsigned n = 0; n < most; ++n) {
            const size_t had = ons.size();
            blocks(1);
            for (size_t k = had; k < ons.size(); ++k)
                if (ons[k].track == t && ons[k].key == key) return host.position_of(t);
        }
        return -1;
    }

    // Track 1 two bars long, played by hand: C4 5 ticks late at 1.1.1, D#4 4 late at 1.2.1, G3 2 early at 1.3.1, and a
    // Render chord (number 9) C3 D#3 G3 from 1.4.1 + 8, strummed 6 ticks apart; velocities 100, 60, 120 and 80, 90, 100.
    void take_notes_played() {
        auto& p = pattern_of(0);
        p.events.clear();
        put_note(0, 5, 72, 100, 40); put_note(0, 100, 75, 60, 50); put_note(0, 190, 67, 120, 30);
        put_note(0, 296, 60, 80, 60, 9); put_note(0, 302, 63, 90, 54, 9); put_note(0, 308, 67, 100, 48, 9);
        c().sync_pattern(0, c().project.tracks[0].pattern);
    }
    static constexpr const char* take_played = "5:72:100:40 100:75:60:50 190:67:120:30 296:60:80:60 302:63:90:54 308:67:100:48";

    // ---- 15: TAKE ---------------------------------------------------------------------------------------------------
    void take() {
        stop();
        select(0);
        open_roll();
        c().set_length(2 * bar);
        take_notes_played();
        c().edits.clear();
        rest(2500);
        expect(notes_in(0, 2 * bar, true) == take_played, "15 take: track 1 as played (" + notes_in(0, 2 * bar, true) + ")");
        // SHIFT held on Roll (m5): B1 TAKE, B2 empty, B3 REDO BAR.
        button(SurfaceButton::Shift, true);
        const std::string held = drawn_row(false);
        button(SurfaceButton::Shift, false);
        expect(held == "TAKE /  / REDO BAR", "15 shift: SHIFT held, the keys read TAKE, nothing, REDO BAR (" + held + ")");
        shift_key(SurfaceButton::TopLeft);
        expect(ui().roll_fix == uint8_t(RollFix::Take) && ui().page == PageId::Roll, "15 take: SHIFT + B1 opens TAKE");
        expect(card(0).kind == Binding::Kind::TakeTighten && card(0).value == 0 && card(1).kind == Binding::Kind::TakeEven && card(1).value == 0 &&
                   card(2).kind == Binding::Kind::TakeLength && card(2).value == take_length_played,
               "15 take: K1 TIGHTEN 0, K2 EVEN 0, K3 LENGTH 100 % as it opens");
        expect(drawn_row(false) == "TAKE /  / REDO BAR" && drawn_row(true) == "TIGHTEN / EVEN / LENGTH",
               "15 take: its keys TAKE / REDO BAR, its cards TIGHTEN / EVEN / LENGTH (" + drawn_row(false) + "; " + drawn_row(true) + ")");
        // K1 TIGHTEN 50 %: heard, not kept yet.
        turn(0, 50);
        expect(notes_in(0, 2 * bar, true) == take_played, "15 tighten: turning K1 keeps the notes as played until TAKE again (" +
                                                               notes_in(0, 2 * bar, true) + ")");
        const int c4 = sent_at(0, 72), chord = sent_at(0, 60);
        stop();
        expect(c4 >= 2 && c4 <= 3 && chord >= 292 && chord <= 293, "15 tighten: heard as it turns, C4 at tick 2 and the chord from 292, half way to the grid (" +
                                                                        std::to_string(c4) + ", " + std::to_string(chord) + ")");
        // Left without TAKE again (SEQ): the notes back as played, "Take not kept", no undo step.
        tap(SurfaceButton::Seq);
        blocks(4);
        expect(ui().roll_fix == 0 && ui().page != PageId::Roll && notice_shown() == "Take not kept",
               "15 not kept: leaving TAKE puts the notes back, TAKE NOT KEPT (" + notice_shown() + ")");
        expect(notes_in(0, 2 * bar, true) == take_played && c().edits.size() == 0, "15 not kept: the notes as played, no undo step");
        const int again = sent_at(0, 72);
        expect(again >= 5 && again <= 6, "15 not kept: heard as played again, C4 at tick 5 (" + std::to_string(again) + ")");
        stop();
        // Kept: TIGHTEN 50, EVEN 50, LENGTH 125 %, then TAKE again (B1 on TAKE): one undo.
        open_roll();
        shift_key(SurfaceButton::TopLeft);
        turn(0, 50); turn(1, 50); turn(2, 25);
        expect(ui().take_tighten == 50 && ui().take_even == 50 && ui().take_length == 25, "15 take: K1 50, K2 50, K3 125 %");
        tap(SurfaceButton::TopLeft);
        const std::string kept = notes_in(0, 2 * bar, true);
        expect(ui().roll_fix == 0 && notice_shown() == "Take kept" && c().edits.size() == 1, "15 kept: TAKE again keeps it, one undo (" +
                                                                                                std::to_string(c().edits.size()) + ")");
        expect(kept == "2:72:96:50 98:75:76:63 191:67:106:38 292:60:86:75 298:63:91:68 304:67:96:60",
               "15 kept: each note half way to its step, each velocity half way to the average 91.7, each length 125 %, the chord moved "
               "on its first note (" + kept + ")");
        expect(c().pattern().events[3].chord == 9 && c().pattern().events[5].chord == 9, "15 chord: the Render chord still one chord, number 9");
        undo();
        expect(notes_in(0, 2 * bar, true) == take_played, "15 undo: one undo puts it all back as played (" + notes_in(0, 2 * bar, true) + ")");
        expect(notice_shown() == "Undo Take", "15 undo: TAKE's own undo step, UNDO TAKE (" + notice_shown() + ")");
        // SHIFT + B1 again keeps it too; TIGHTEN 100: every note on its step, the chord's strum kept from its first.
        shift_key(SurfaceButton::TopLeft);
        turn(0, 100);
        shift_key(SurfaceButton::TopLeft);
        expect(notes_in(0, 2 * bar) == "0:72 96:75 192:67 288:60 294:63 300:67" && ui().roll_fix == 0,
               "15 chord: TIGHTEN 100 puts each note on its step and the chord's first, its strum 6 and 12 ticks on as played (" + notes_in(0, 2 * bar) + ")");
        undo();
        // Marked notes alone: C4 and D#4 marked; SHIFT let go after SHIFT + B1 leaves them marked.
        expect(walk_to(0, 72), "15 marks: the encoder onto C4 at 1.1.1");
        button(SurfaceButton::Shift, true);
        wheel(4); // a step a detent, D#4 four steps on
        button(SurfaceButton::Shift, false);
        expect(roll_marked_events(c().pattern(), ui()).size() == 2 && roll_selected(ui(), c().track().pattern), "15 marks: C4 and D#4 marked");
        shift_key(SurfaceButton::TopLeft);
        expect(ui().roll_fix == uint8_t(RollFix::Take) && roll_selected(ui(), c().track().pattern) && roll_marked_events(c().pattern(), ui()).size() == 2,
               "15 marks: SHIFT let go after SHIFT + B1, the marks stay");
        tap(SurfaceButton::Shift);
        expect(roll_selected(ui(), c().track().pattern), "15 marks: a SHIFT tap on TAKE leaves them");
        turn(0, 100);
        tap(SurfaceButton::TopLeft);
        expect(notes_in(0, 2 * bar) == "0:72 96:75 190:67 296:60 302:63 308:67", "15 marks: only the marked notes moved, G3 and the chord as played (" +
                                                                                     notes_in(0, 2 * bar) + ")");
        expect(roll_marked_events(c().pattern(), ui()).size() == 2 && roll_is_marked(c().pattern(), ui(), 0), "15 marks: still marked where they went");
        undo();
        tap(SurfaceButton::Shift);
        // A kit lane of its own length: A02 loops on 12 steps; its hit 8 ticks before the lane's end stays inside it.
        select(1);
        open_roll();
        {
            auto& p = pattern_of(1);
            p.events.clear();
            put_note(1, 5, first_pad, 100, 24); put_note(1, 100, first_pad + 2, 100, 24); put_note(1, 280, first_pad + 1, 100, 24);
            p.set_lane_length(first_pad + 1, 12 * 24);
            c().sync_pattern(1, c().project.tracks[1].pattern);
        }
        rest(2500);
        const size_t depth = c().edits.size();
        shift_key(SurfaceButton::TopLeft);
        expect(ui().roll_fix == uint8_t(RollFix::Take) && drawn_row(true) == "TIGHTEN / EVEN / LENGTH", "15 kit: TAKE on a kit, the same cards");
        turn(0, 100);
        tap(SurfaceButton::TopLeft);
        expect(notes_in(0, 2 * bar) == "0:36 96:38 287:37" && c().edits.size() == depth + 1,
               "15 kit: A01 and A03 onto their steps, A02 held inside its 12-step lane, not round to the lane's top (" + notes_in(0, 2 * bar) + ")");
        undo();
        pattern_of(1).lanes.clear();
        kit_notes();
        select(0);
        open_roll();
        melody();
        c().edits.clear();
    }

    // ---- 16: REDO BAR -----------------------------------------------------------------------------------------------
    // Track 1 four bars long: C4 at 1.1.1, D#4 at 2.1.1 and G3 at 2.2.1, A#3 at 3.1.1, C4 at 4.1.1; the kit: A01 at 1.1.1,
    // A01, A02 and A03 at 2.1.1, 2.2.1 and 2.3.1, A01 at 3.1.1.
    void redo_notes() {
        auto& p = pattern_of(0);
        p.events.clear();
        put_note(0, 0, 72, 100, 48); put_note(0, bar, 75, 100, 48); put_note(0, bar + 96, 67, 100, 48);
        put_note(0, 2 * bar, 70, 100, 48); put_note(0, 3 * bar, 72, 100, 48);
        c().sync_pattern(0, c().project.tracks[0].pattern);
        auto& k = pattern_of(1);
        k.events.clear();
        put_note(1, 0, first_pad, 100, 24); put_note(1, bar, first_pad, 100, 24); put_note(1, bar + 96, first_pad + 1, 100, 24);
        put_note(1, bar + 192, first_pad + 2, 100, 24); put_note(1, 2 * bar, first_pad, 100, 24);
        c().sync_pattern(1, c().project.tracks[1].pattern);
    }
    // Where it plays, sampled each block for `blocks_n` blocks: all in [from, to).
    bool plays_within(uint32_t from, uint32_t to, unsigned blocks_n, std::string& why) {
        bool ok = true;
        for (unsigned n = 0; n < blocks_n; ++n) {
            blocks(1);
            const int at = host.position_of(ui().track);
            if (at < int(from) || at >= int(to)) { ok = false; why = std::to_string(at); }
        }
        return ok;
    }
    // On until the engine has played past tick `tick` (since Play).
    void ticks_past(uint32_t tick) { for (unsigned n = 0; n < 40000 && host.ticks() <= tick; ++n) blocks(1); }

    void redo() {
        stop();
        select(0);
        open_roll();
        c().set_length(4 * bar);
        redo_notes();
        c().edits.clear();
        rest(2500);
        const std::string melody_was = notes_in(0, 4 * bar);
        // Arming: on the cursor's bar, bar 2.
        expect(walk_to(16, 75), "16 arm: the encoder onto D#4 at 2.1.1");
        shift_key(SurfaceButton::TopRight);
        expect(ui().roll_fix == uint8_t(RollFix::Redo) && ui().redo_bar == 1 && !ui().redo_running && !host.playing(),
               "16 arm: SHIFT + B3 arms REDO BAR on the cursor's bar, bar 2, stopped");
        expect(drawn_row(false) == "TAKE /  / REDO BAR" && drawn_row(true) == "BARS /  / ", "16 arm: its keys TAKE / REDO BAR, K1 BARS (" +
                                                                                               drawn_row(false) + "; " + drawn_row(true) + ")");
        expect(redo_name(redo_span(c().project, c().pattern(), ui())) == "REDO BAR 2", "16 arm: the header's chip REDO BAR 2");
        // BARS: 1 or 2 from bar 2 of 4 (4 would run past the end).
        expect(card(0).kind == Binding::Kind::RedoBars && card(0).min == 0 && card(0).max == 1 && card(0).value == 0,
               "16 bars: K1 BARS 1 or 2 bars from bar 2 of 4, at 1");
        turn(0, 1);
        auto span = redo_span(c().project, c().pattern(), ui());
        expect(span.bars == 2 && span.from == bar && span.ticks == 2 * bar && redo_name(span) == "REDO BARS 2-3", "16 bars: K1 to 2 bars, bars 2 and 3");
        turn(0, 0);
        span = redo_span(c().project, c().pattern(), ui());
        expect(span.bars == 1 && span.ticks == bar && span.count_in == 0, "16 bars: back to 1 bar, bar 1 its count-in");
        // The count-in: PLAY plays bar 1 as written, then only bar 2, over and over.
        ons.clear();
        tap(SurfaceButton::Play);
        expect(ui().redo_running && ui().recording, "16 count-in: PLAY starts the redo, recording");
        std::string why;
        ticks_past(100);
        const int counting = host.position_of(0);
        expect(counting >= 90 && counting < 200 && heard_on(0, 72) >= 1, "16 count-in: the count-in plays bar 1 as written, its C4 heard (at " +
                                                                       std::to_string(counting) + ")");
        ticks_past(ui().redo_anchor + 2);
        ons.clear();
        expect(plays_within(bar, 2 * bar, 2400, why) && host.pass_of(0) >= 2, "16 count-in: then only bar 2, pass after pass (played at " + why + ", pass " +
                                                                                  std::to_string(host.pass_of(0)) + ")");
        expect(heard_on(0, 75) >= 2 && heard_on(0, 67) >= 2 && heard_on(0, 70) == 0, "16 count-in: D#4 and G3 heard each pass, bar 3's A#3 never");
        // A silent pass erases nothing; STOP keeps nothing then, and leaves it armed.
        expect(notes_in(0, 4 * bar) == melody_was, "16 silent: passes with no note played erase nothing (" + notes_in(0, 4 * bar) + ")");
        stop();
        blocks(4);
        expect(!ui().redo_running && ui().roll_fix == uint8_t(RollFix::Redo) && !ui().recording && c().edits.size() == 0,
               "16 stop: STOP ends the pass, REDO BAR armed again, no undo step for silent passes");
        // The newest pass with notes wins: pass 1 a note, pass 2 two notes, pass 3 none.
        expect(play_to(bar + 30, 0) && host.pass_of(0) == 0 && ui().redo_running, "16 newest: playing pass 1 of bar 2");
        pad(0);
        const std::string first = notes_in(bar, 2 * bar);
        expect(first.size() > 0 && first.find(' ') == std::string::npos && first.rfind(std::to_string(bar + 24) + ":", 0) == 0,
               "16 newest: its first note replaces bar 2's notes, on the step Rec Quantize puts it, 2.1.2 (" + first + ")");
        expect(notes_in(0, bar) + "|" + notes_in(2 * bar, 4 * bar) == "0:72|768:70 1152:72", "16 newest: the other bars untouched");
        expect(play_to(bar + 100, 1) && host.pass_of(0) == 1, "16 newest: pass 2");
        pad(2);
        expect(play_to(bar + 200, 1), "16 newest: on in pass 2");
        pad(4);
        const std::string second = notes_in(bar, 2 * bar);
        expect(second.find(' ') != std::string::npos && second.find(first) == std::string::npos && second.rfind(std::to_string(bar + 96) + ":", 0) == 0,
               "16 newest: pass 2's notes in place of pass 1's (" + second + ")");
        expect(play_to(bar + 300, 2) && notes_in(bar, 2 * bar) == second, "16 newest: pass 3 silent, pass 2's notes kept");
        stop();
        blocks(4);
        expect(c().edits.size() == 1 && notes_in(bar, 2 * bar) == second && !ui().redo_running, "16 undo: STOP keeps it, one undo for the whole redo (" +
                                                                                                    std::to_string(c().edits.size()) + ")");
        undo();
        expect(notes_in(0, 4 * bar) == melody_was, "16 undo: one undo puts bar 2 back as it was (" + notes_in(0, 4 * bar) + ")");
        expect(notice_shown() == "Undo Redo bar 2", "16 undo: the redo's own undo step, UNDO REDO BAR 2 (" + notice_shown() + ")");
        // Ending: REDO BAR again while it plays ends it, kept; the sequence plays on, out of the loop.
        expect(ui().roll_fix == uint8_t(RollFix::Redo) && ui().redo_bar == 1, "16 end: still armed on bar 2 after the undo");
        expect(play_to(bar + 30, 0) && ui().redo_running, "16 end: a redo playing again");
        pad(0);
        shift_key(SurfaceButton::TopRight);
        blocks(4);
        expect(ui().roll_fix == 0 && !ui().redo_running && !ui().recording && host.playing() && c().edits.size() == 1,
               "16 end: REDO BAR again ends it, kept as one undo, the sequence playing on");
        ticks_past(host.ticks() + 2 * bar);
        expect(host.position_of(0) >= int(2 * bar) || host.position_of(0) < int(bar), "16 end: out of the loop, it plays on past bar 2 (at " +
                                                                                            std::to_string(host.position_of(0)) + ")");
        stop();
        undo();
        expect(notes_in(0, 4 * bar) == melody_was, "16 end: its undo puts bar 2 back");
        // Leaving: another page while a redo plays ends it, kept.
        open_roll();
        expect(walk_to(16, 75), "16 leave: the encoder back onto D#4 at 2.1.1");
        shift_key(SurfaceButton::TopRight);
        expect(play_to(bar + 30, 0) && ui().redo_running, "16 leave: a redo playing");
        pad(0);
        tap(SurfaceButton::Seq);
        blocks(4);
        expect(ui().roll_fix == 0 && !ui().redo_running && c().edits.size() == 1, "16 leave: leaving Roll ends it, kept as one undo");
        stop();
        undo();
        // From REDO BAR, B1 TAKE: REDO BAR ended, TAKE open.
        open_roll();
        shift_key(SurfaceButton::TopRight);
        tap(SurfaceButton::TopLeft);
        expect(ui().roll_fix == uint8_t(RollFix::Take), "16 end: B1 on REDO BAR opens TAKE in its place");
        tap(SurfaceButton::TopRight);
        expect(ui().roll_fix == uint8_t(RollFix::Redo) && notice_shown() == "Take not kept", "16 end: B3 on TAKE leaves it not kept for REDO BAR");
        shift_key(SurfaceButton::TopRight);
        expect(ui().roll_fix == 0, "16 end: SHIFT + B3 on REDO BAR closes it");
        // A redo from bar 1 counts in on the sequence's last bar.
        expect(walk_to(0, 72), "16 bar 1: the encoder onto C4 at 1.1.1");
        shift_key(SurfaceButton::TopRight);
        span = redo_span(c().project, c().pattern(), ui());
        expect(ui().redo_bar == 0 && span.count_in == 3 * bar && card(0).max == 2, "16 bar 1: armed on bar 1, its count-in bar 4, BARS 1, 2 or 4");
        tap(SurfaceButton::Play);
        ticks_past(3 * bar + 100);
        const int last = host.position_of(0);
        expect(last >= int(3 * bar) + 90 && last < int(4 * bar), "16 bar 1: the count-in plays bar 4 (at " + std::to_string(last) + ")");
        ticks_past(ui().redo_anchor + 2);
        why.clear();
        expect(plays_within(0, bar, 1600, why), "16 bar 1: then bar 1 over and over (played at " + why + ")");
        stop();
        // The last bar: BARS has no choice to give, so no card.
        shift_key(SurfaceButton::TopRight);
        expect(walk_to(48, 72), "16 bars: the encoder onto C4 at 4.1.1");
        shift_key(SurfaceButton::TopRight);
        expect(ui().redo_bar == 3 && !card(0).bound(), "16 bars: on the last bar, 1 bar alone: no BARS card");
        shift_key(SurfaceButton::TopRight);
        // A kit: only the pads played in a pass are replaced (redoing A02 keeps A01 and A03).
        const size_t depth = c().edits.size();
        select(1);
        open_roll();
        const std::string kit_was = notes_in(0, 4 * bar);
        expect(walk_to(16, first_pad), "16 kit: the encoder onto A01 at 2.1.1");
        shift_key(SurfaceButton::TopRight);
        expect(ui().roll_fix == uint8_t(RollFix::Redo) && ui().redo_bar == 1, "16 kit: REDO BAR on the kit's bar 2");
        expect(play_to(bar + 120, 0) && ui().redo_running, "16 kit: playing pass 1, past A02's 2.2.1");
        pad(1); // A02, the bank's second pad
        const std::string kit_now = notes_in(bar, 2 * bar);
        expect(kit_now == std::to_string(bar) + ":36 " + std::to_string(bar + 120) + ":37 " + std::to_string(bar + 192) + ":38",
               "16 kit: A02 played: its old hit at 2.2.1 gone, A01 and A03 kept (" + kit_now + ")");
        expect(play_to(bar + 30, 1), "16 kit: pass 2, nothing played");
        expect(notes_in(bar, 2 * bar) == kit_now, "16 kit: a silent pass keeps pass 1's");
        stop();
        blocks(4);
        expect(c().edits.size() == depth + 1, "16 kit: one undo");
        undo();
        expect(notes_in(0, 4 * bar) == kit_was, "16 kit: undone, as it was");
        shift_key(SurfaceButton::TopRight);
        // Marks: SHIFT let go after SHIFT + B3, opening REDO BAR or closing it, never clears them.
        expect(walk_to(16, first_pad), "16 marks: the encoder onto A01 at 2.1.1");
        button(SurfaceButton::Shift, true);
        wheel(4); // A01, then A02 four steps on
        button(SurfaceButton::Shift, false);
        const size_t marked = roll_marked_events(c().pattern(), ui()).size();
        shift_key(SurfaceButton::TopRight);
        const bool kept_open = roll_selected(ui(), c().track().pattern) && ui().roll_fix == uint8_t(RollFix::Redo);
        shift_key(SurfaceButton::TopRight);
        expect(marked == 2 && kept_open && roll_selected(ui(), c().track().pattern) && roll_marked_events(c().pattern(), ui()).size() == 2,
               "16 marks: SHIFT + B3 and SHIFT let go, REDO BAR open and closed, the two marks stay");
        tap(SurfaceButton::Shift);
        // As the cases after found it.
        kit_notes();
        select(0);
        open_roll();
        c().set_length(2 * bar);
        melody();
        c().edits.clear();
    }
};

} // namespace

int fix_check() {
    auto check = std::make_unique<FixCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
