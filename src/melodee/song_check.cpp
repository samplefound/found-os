// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-song-check: Found OS 0.10.10, Stage 3a, the Song as blocks (model/song_blocks.h, shell/song_jobs.cpp,
// pages/song_blocks_page.cpp; the Sequences and Song mockup's screen 6, settled by Worn PK, 2026-11-29), through the
// shell as a hand plays it, listening to the engine, onto a project store in a folder of its own. Three sequences of
// four MIDI tracks (one muted in the second, one with nothing there). The controls and each one's undo: a pad on an
// empty song and on a picked block, B1 INSERT, K1 SEQUENCE and K2 REPEATS (a turn one undo), B2 MOVE put down by B2, by
// Push and by leaving the page (the whole move one undo), B3 COPY (the sequence copied whole into the first empty one,
// a block of it after; one undo takes both back) and with no empty sequence left, ERASE, LOOP, PAD BANK. The lanes
// laid out from the blocks: a clip where a track plays in a block's sequence, from its first bar, muted where it is
// muted there, none where it has nothing; the tempo lane at each block's sequence's tempo; markers by name. Heard: every
// note of every block's sequence on its tick in the block's bars, nothing from a track muted there, each block at its
// sequence's tempo, the mixer's mutes (the sequence in hand's) aside while the song plays and back after; Play from the
// picked block; LOOP looping its bars. The file: saved and read back, and through the store, with its blocks. An older
// song: clips that read as blocks become them (repeats joined, the loop kept), one that does not opens empty with the
// file kept beside it as it was. Run by tests/test_found.py.
// Found OS 0.10.21, Stage 3b (settled by Worn PK, 2026-12-02 and 2026-12-06): K2 REPEATS x1 to x10 (a block saved with
// more keeps its number until K2 is turned, under any takeover); LOOP held and the encoder turned over several blocks
// (right, left, past the picked block), kept when LOOP is let go, LOOP alone one block, the loop sliding with the pick,
// joined by a block put in inside it and left by one taken out, heard looping its blocks; MUTE held on Song, a pad muting
// its track in the picked block's sequence everywhere it plays (its lanes, one undo, the mixer's mutes for the sequence
// in hand, the pads lit red, heard silent at once while the song plays); punch-in FX played while the song runs with SEQ
// RECORD on, kept with the block they started in and timed from its first bar (a pass of a x2 block too, one held past
// the block's end), heard where they were played, moving with the block through INSERT, K2 on an earlier block, MOVE, an
// earlier sequence made longer, ERASE of an earlier block, kept unplayed past a block made shorter, copied by COPY, gone
// with ERASE, and the take's undo; the file (SBLK version 2) read back, what an older build reads of it (SBLK's first
// part and SPCH, the FX at their bars), and older files' song punches converting onto the blocks (0.10.10 to 0.10.20's
// SBLK version 1, and 0.10.9's lanes), one in no block dropped with the notice and the file kept.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/engine/midi_engine.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/model/song_blocks.h"
#include "melodee/pages/page.h"
#include "melodee/shell/pad_job.h"
#include "melodee/shell/pad_lights.h"
#include "melodee/engine/voice_tap.h"
#include "melodee/engine/punch.h"
#include "melodee/engine/pad_fx_info.h"
#include "melodee/shell/settings.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

struct Heard { unsigned track = 0, key = 0; uint64_t frame = 0; };
struct Note { unsigned track, sequence; uint32_t tick; unsigned key; };

class SongCheck {
public:
    unsigned run() {
        start();
        sequences();
        controls();
        lanes();
        heard();
        file();
        older();
        repeats();  // Found OS 0.10.21, Stage 3b
        loops();
        mutes();
        fx();
        fx_file();
        fx_by_hand();
        generate_in_song();
        std::printf("MELODEE_SONG_CHECK checks=%u failed=%u\n", checks, failures);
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
    uint64_t frame = 0;
    fs::path folder, root;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;
    uint32_t bar = 384;
    // The three sequences' notes (track, sequence, tick, key): SEQ 1 Intro 2 bars at 90 BPM, SEQ 2 Verse 4 bars at
    // 120 (track 3 muted there, track 2 with nothing), SEQ 3 Chorus 1 bar at 100.
    std::vector<Note> notes;

    Context& c() { return shell->context(); }
    UiState& ui() { return shell->ui(); }
    Song& song() { return c().project.song; }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 24) std::printf("MELODEE_SONG_CHECK failed: %s\n", what.c_str());
    }

    void start() {
        folder = fs::temp_directory_path() / ("found-os-song-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        root = folder / "Projects";
        for (const auto& f : {root, folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        setenv("MELODEE_PROJECTS", root.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
        ui().settings.autosave = false; // saves only where the check makes them
    }

    // The engine a block at a time, the MIDI thread's passes between; what MIDI out sends kept.
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            frame += 128;
            MidiOutEvent e;
            while (host.take_midi(e))
                if (e.kind == MidiOutEvent::Kind::NoteOn && e.b) ons.push_back({e.track, e.a, e.frame});
            now += 3;
            shell->lights(*lights, now);
        }
    }
    void settle() { for (unsigned n = 0; n < 4000 && (ui().loading || c().reloading.pack); ++n) blocks(1); }
    void pump() {
        for (int n = 0; n < 40; ++n) {
            store->service(*platform);
            now += 1;
            shell->lights(*lights, now);
        }
        settle();
    }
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
    // K1-K3 turned to the card's `value`: picked up where it shows the card's value now, then a step at a time.
    void turn(unsigned n, int value) {
        const auto card = page_bindings(c().project, ui(), c().pattern())[n];
        if (!card.bound()) { expect(false, "K" + std::to_string(n + 1) + " has a card"); return; }
        auto at_value = [&](int v) { for (int p = 0; p <= 127; ++p) if (card.at(p) == v) return p; return -1; };
        const int from = at_value(card.value), to = at_value(value);
        if (from < 0 || to < 0) { expect(false, "K" + std::to_string(n + 1) + " reaches " + std::to_string(value)); return; }
        auto move = [&](int p) {
            SurfaceEvent e;
            e.input.kind = SurfaceInput::Kind::Control;
            e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
            e.input.value = uint8_t(p);
            now += 20;
            c().now = now;
            shell->surface(e, now);
        };
        move(from);
        for (int p = from; p != to;) { p += to > p ? 1 : -1; move(p); }
    }
    void note(unsigned t, unsigned n, uint32_t tick, uint8_t key) {
        Event e;
        e.tick = tick; e.key = key; e.velocity = 100; e.length = 24;
        c().patterns.at[t][n].add(e);
        c().sync_pattern(t, n);
        notes.push_back({t, n, tick, key});
    }
    std::vector<std::pair<unsigned, unsigned>> blocks_now() {
        std::vector<std::pair<unsigned, unsigned>> out;
        for (unsigned b = 0; b < song().block_count; ++b) out.push_back({song().blocks[b].sequence, song().blocks[b].repeats});
        return out;
    }
    static std::string text(const std::vector<std::pair<unsigned, unsigned>>& blocks) {
        std::string out;
        for (const auto& [n, r] : blocks) out += (out.empty() ? "" : " ") + std::to_string(n + 1) + "x" + std::to_string(r);
        return out.empty() ? "none" : out;
    }
    void song_of(std::initializer_list<std::pair<unsigned, unsigned>> blocks) {
        auto& s = song();
        s.blocks_on = true;
        s.block_count = 0;
        s.loop_block = -1;
        for (const auto& [n, r] : blocks) { SongBlock b; b.sequence = uint8_t(n); b.repeats = uint16_t(r); s.blocks[s.block_count++] = b; }
        expect(c().lay_song(), "the song lays out (" + text(blocks_now()) + ")");
        c().pick_block(0);
    }

    // Three sequences of four MIDI tracks (each its own channel, heard through MIDI out), SEQ 2 in hand.
    void sequences() {
        ui().settings.new_tempo = 900; ui().settings.new_root = 9; ui().settings.new_scale = 1;
        c().new_project();
        settle();
        bar = c().project.bar_ticks();
        for (unsigned t = 0; t < 4; ++t) {
            load_sound(c().project.tracks[t], EngineKind::Midi, 0);
            c().project.tracks[t].params[midi_track::Port] = midi_track::UsbC;
            c().project.tracks[t].params[midi_track::Channel] = int16_t(t + 1);
        }
        shell->load_engine();
        settle();
        const struct { const char* name; unsigned bars, tempo; } made[] {{"Intro", 2, 900}, {"Verse", 4, 1200}, {"Chorus", 1, 1000}};
        for (unsigned n = 0; n < 3; ++n) {
            c().pick_sequence(n);
            blocks(2);
            c().set_length(made[n].bars * bar);
            c().close_gesture();
            c().set_scene_tempo(n, int(made[n].tempo));
            c().project.scenes[n].set_name(made[n].name);
        }
        note(0, 0, 0, 60); note(0, 0, bar + 96, 61); note(1, 0, bar, 62); note(2, 0, bar / 2, 70);
        note(0, 1, 0, 64); note(0, 1, 3 * bar, 65); note(2, 1, 2 * bar, 66); note(3, 1, bar + 192, 67);
        note(1, 2, 0, 68); note(3, 2, 192, 69);
        set_scene_muted(c().project.tracks[2], 1, true); // track 3 muted in Verse
        c().pick_sequence(1); // Verse in hand: the mixer mutes track 3
        blocks(2);
        expect(c().seq_ticks(0) == 2 * bar && c().seq_ticks(1) == 4 * bar && c().seq_ticks(2) == bar && c().project.scene_tempo(1) == 1200,
               "three sequences: 2, 4 and 1 bars at 90, 120 and 100 BPM");
        expect(c().project.tracks[2].mix.mute, "Verse in hand: the mixer mutes track 3");
        c().edits.clear();
    }

    void controls() {
        c().open(PageId::Song);
        expect(song().blocks_on && !song().block_count, "a new project's song: blocks, none yet");
        expect(std::string(pad_job(c().project, ui())) == "SEQUENCES", "on Song the pads are the sequences (the pads chip)");
        // B1 INSERT on an empty song: the sequence in hand, played once.
        tap(SurfaceButton::TopLeft);
        expect(text(blocks_now()) == "2x1" && ui().song_block == 0, "INSERT on an empty song: the sequence in hand, once (" + text(blocks_now()) + ")");
        c().undo();
        expect(!song().block_count, "one undo: the song empty again");
        // A pad on an empty song: that pad's sequence, the first block.
        pad(0);
        expect(text(blocks_now()) == "1x1", "a pad on an empty song: its sequence the first block (" + text(blocks_now()) + ")");
        c().undo();
        expect(!song().block_count, "one undo: empty again");
        pad(0);
        // INSERT after the picked one, the same sequence, once, picked.
        tap(SurfaceButton::TopLeft);
        expect(text(blocks_now()) == "1x1 1x1" && ui().song_block == 1, "INSERT: the same sequence after it, once, picked (" + text(blocks_now()) + ")");
        // A pad on the picked block: its sequence there; one undo.
        pad(2);
        expect(text(blocks_now()) == "1x1 3x1", "a pad: its sequence on the picked block (" + text(blocks_now()) + ")");
        c().undo();
        expect(text(blocks_now()) == "1x1 1x1", "one undo: as it was (" + text(blocks_now()) + ")");
        // K1 SEQUENCE and K2 REPEATS: a turn each one undo.
        size_t depth = c().edits.size();
        turn(0, 1);
        c().close_gesture();
        expect(text(blocks_now()) == "1x1 2x1" && c().edits.size() == depth + 1, "K1: the picked block's sequence, one undo step (" + text(blocks_now()) + ")");
        turn(1, 3);
        c().close_gesture();
        expect(text(blocks_now()) == "1x1 2x3" && c().edits.size() == depth + 2, "K2: its repeats, one undo step (" + text(blocks_now()) + ")");
        c().undo();
        expect(text(blocks_now()) == "1x1 2x1", "one undo: the repeats back (" + text(blocks_now()) + ")");
        c().undo();
        expect(text(blocks_now()) == "1x1 1x1", "one undo: the sequence back (" + text(blocks_now()) + ")");
        c().redo(); c().redo();
        expect(text(blocks_now()) == "1x1 2x3", "redo, redo (" + text(blocks_now()) + ")");
        // The encoder picks; B2 MOVE carries the picked block, the encoder moves it, B2 puts it down: one undo.
        tap(SurfaceButton::TopLeft); // INSERT: 1x1 2x3 2x1
        pad(2);                      // 1x1 2x3 3x1, the last picked
        expect(text(blocks_now()) == "1x1 2x3 3x1" && ui().song_block == 2, "three blocks (" + text(blocks_now()) + ")");
        wheel(-2);
        expect(ui().song_block == 0 && ui().song_cursor == 0, "the encoder picks a block, Play's bar its first");
        wheel(1);
        expect(ui().song_block == 1 && ui().song_cursor == 2, "the second block picked: bar 3");
        depth = c().edits.size();
        tap(SurfaceButton::TopMiddle);
        expect(ui().song_moving, "B2 MOVE picks the block up");
        wheel(1);
        expect(text(blocks_now()) == "1x1 3x1 2x3" && ui().song_block == 2, "the encoder moves it (" + text(blocks_now()) + ")");
        wheel(-2);
        expect(text(blocks_now()) == "2x3 1x1 3x1" && ui().song_block == 0, "and back past where it was (" + text(blocks_now()) + ")");
        tap(SurfaceButton::TopMiddle);
        expect(!ui().song_moving && c().edits.size() == depth + 1, "B2 again puts it down: one undo step");
        c().undo();
        expect(text(blocks_now()) == "1x1 2x3 3x1", "one undo: the whole move back (" + text(blocks_now()) + ")");
        c().pick_block(1);
        tap(SurfaceButton::TopMiddle); wheel(1); tap(SurfaceButton::WheelPush);
        expect(!ui().song_moving && text(blocks_now()) == "1x1 3x1 2x3", "Push puts it down (" + text(blocks_now()) + ")");
        tap(SurfaceButton::TopMiddle); wheel(-1);
        c().open(PageId::Scenes);
        expect(!ui().song_moving && text(blocks_now()) == "1x1 2x3 3x1" && c().edits.size() == depth + 2, "leaving the page puts it down, one step each");
        c().open(PageId::Song);
        // B3 COPY: the picked block's sequence copied whole into the first empty one (SEQ 4), a block of it after.
        c().pick_block(1); // Verse x3
        depth = c().edits.size();
        tap(SurfaceButton::TopRight);
        bool same = true;
        for (unsigned t = 0; t < track_count; ++t) same &= c().patterns.at[t][3] == c().patterns.at[t][1];
        expect(text(blocks_now()) == "1x1 2x3 4x3 3x1" && ui().song_block == 2, "COPY: a block of SEQ 4 after it, the same repeats (" + text(blocks_now()) + ")");
        expect(same && std::string(c().project.scenes[3].name) == "Verse" && c().project.scene_tempo(3) == 1200 && scene_muted(c().project.tracks[2], 3),
               "SEQ 4 is Verse whole, with notes of its own: every track, its name, tempo and mutes");
        expect(c().edits.size() == depth + 1, "COPY is one undo step");
        c().patterns.at[0][3].events.clear(); c().sync_pattern(0, 3);
        expect(c().patterns.at[0][1].events.size() == 2, "its notes its own: SEQ 2 keeps its notes when SEQ 4's change");
        c().undo(); // the edit above was by hand (not kept); the COPY's undo
        bool empty = true;
        for (unsigned t = 0; t < track_count; ++t) empty &= c().patterns.at[t][3].empty();
        expect(text(blocks_now()) == "1x1 2x3 3x1" && empty && c().project.scenes[3].plain(), "one undo: the block and the copy both gone (" + text(blocks_now()) + ")");
        // No empty sequence left: a notice, and nothing changes.
        std::array<Scene, pattern_count> kept = c().project.scenes;
        for (unsigned n = 3; n < pattern_count; ++n) c().project.scenes[n].set_name("Full");
        depth = c().edits.size();
        tap(SurfaceButton::TopRight);
        expect(text(blocks_now()) == "1x1 2x3 3x1" && c().edits.size() == depth && std::string(ui().notice) == "No empty sequence to copy into",
               "COPY with no empty sequence: nothing (" + std::string(ui().notice) + ")");
        c().project.scenes = kept;
        // SHIFT + ERASE copies as B3 does.
        c().pick_block(0);
        button(SurfaceButton::Shift, true); tap(SurfaceButton::Erase); button(SurfaceButton::Shift, false);
        expect(text(blocks_now()) == "1x1 4x1 2x3 3x1", "SHIFT + ERASE: COPY (" + text(blocks_now()) + ")");
        c().undo();
        // ERASE: the picked block out, one undo.
        c().pick_block(1);
        tap(SurfaceButton::Erase);
        expect(text(blocks_now()) == "1x1 3x1" && ui().song_block == 1, "ERASE: the picked block out (" + text(blocks_now()) + ")");
        c().undo();
        expect(text(blocks_now()) == "1x1 2x3 3x1", "one undo: back (" + text(blocks_now()) + ")");
        // ERASE held and a pad: the block out as ERASE goes down, the pad nothing more; one undo.
        c().pick_block(1);
        depth = c().edits.size();
        button(SurfaceButton::Erase, true); pad(5); button(SurfaceButton::Erase, false);
        expect(text(blocks_now()) == "1x1 3x1" && c().edits.size() == depth + 1, "ERASE + a pad: the pad nothing more (" + text(blocks_now()) + ")");
        c().undo();
        expect(text(blocks_now()) == "1x1 2x3 3x1", "one undo: back");
        // LOOP: the picked block's bars; it follows the pick; again: off.
        c().pick_block(1);
        tap(SurfaceButton::Loop);
        expect(song().loop_block == 1 && song().loop_start == 2 && song().loop_end == 14 && song().looping(), "LOOP: bars 3-14 loop (Verse x3)");
        wheel(1);
        expect(song().loop_block == 2 && song().loop_start == 14 && song().loop_end == 15, "the loop follows the pick");
        tap(SurfaceButton::Loop);
        expect(!song().looping() && song().loop_block < 0, "LOOP again: off");
        // PAD BANK: the next sixteen sequences; a pad there puts SEQ 17 on the picked block.
        c().pick_block(2);
        tap(SurfaceButton::PadBank);
        pad(0);
        expect(ui().pattern_bank == 1 && song().blocks[2].sequence == 16, "PAD BANK: SEQ 17-32 on the pads");
        c().undo();
        button(SurfaceButton::Shift, true); tap(SurfaceButton::PadBank); button(SurfaceButton::Shift, false);
        expect(ui().pattern_bank == 0, "SHIFT + PAD BANK: back to A");
        // SHIFT + B1: EXPORT, the sheet as it was; B1 there CANCEL.
        button(SurfaceButton::Shift, true); tap(SurfaceButton::TopLeft); button(SurfaceButton::Shift, false);
        expect(ui().song_export, "SHIFT + B1 opens EXPORT");
        tap(SurfaceButton::TopLeft);
        expect(!ui().song_export && text(blocks_now()) == "1x1 2x3 3x1", "its B1 CANCEL: back, nothing changed");
    }

    // The lanes as laid out from the blocks: Intro x1, Verse x2, Chorus x3 (bars 1-2, 3-10, 11-13).
    void lanes() {
        song_of({{0, 1}, {1, 2}, {2, 3}});
        const auto& s = song();
        const unsigned starts[] {0, 2, 10, 13};
        const unsigned seqs[] {0, 1, 2};
        bool ok = true;
        std::string where;
        for (unsigned b = 0; b < 3; ++b) {
            const unsigned n = seqs[b], pass = c().seq_ticks(n) / bar;
            for (unsigned t = 0; t < track_count; ++t) {
                bool plays = !c().patterns.at[t][n].empty() && c().project.tracks[t].used();
                for (unsigned at = starts[b]; at < starts[b + 1]; ++at) {
                    const int clip = s.clip_at(t, at);
                    bool right = plays ? clip >= 0 && s.clips[size_t(clip)].pattern == n && s.clips[size_t(clip)].muted == scene_muted(c().project.tracks[t], n)
                                           && (at - s.clips[size_t(clip)].bar) % pass == (at - starts[b]) % pass
                                       : clip < 0;
                    if (!right && ok) where = "bar " + std::to_string(at + 1) + " track " + std::to_string(t + 1);
                    ok &= right;
                }
            }
        }
        expect(ok, "every bar of every block: a clip where its sequence's track plays, from the pass's top, muted as it is there, none where it has nothing (" + where + ")");
        bool longest = true;
        for (unsigned n = 0; n < s.count; ++n) longest &= s.clips[n].bars <= 16;
        expect(longest && s.length() == 13, "13 bars, no clip past 16 (older builds read 16)");
        expect(s.tempo.count == 3 && s.tempo.points[0].bar == 0 && s.tempo.points[0].tempo == 900 && s.tempo.points[1].bar == 2 && s.tempo.points[1].tempo == 1200 &&
                   s.tempo.points[2].bar == 10 && s.tempo.points[2].tempo == 1000,
               "the tempo lane: each block at its sequence's tempo");
        expect(s.marker_count == 3 && std::string(s.markers[1].name) == "Verse" && s.markers[1].bar == 2 && s.markers[2].bar == 10, "a marker a block, by name");
        // A sequence changed under the song (Chorus 2 bars): its lanes follow on the next pass of the shell.
        c().pick_sequence(2); blocks(2);
        c().set_length(2 * bar); c().close_gesture();
        blocks(30);
        expect(song().length() == 16 && song().clip_at(1, 15) >= 0, "Chorus made 2 bars: the song follows (16 bars)");
        c().set_length(bar); c().close_gesture(); // BARS down again (up added empty bars, with nothing to undo)
        blocks(30);
        expect(song().length() == 13, "and back to 1 bar: 13 bars again");
        c().pick_sequence(1); blocks(2); // Verse in hand again: the mixer mutes track 3
    }

    // Heard through MIDI out: every note of every block's sequence on its tick, nothing from a muted track, each block
    // at its sequence's tempo; the mixer's mutes aside while it plays, back after.
    void heard() {
        c().open(PageId::Song);
        c().pick_block(0);
        expect(c().project.tracks[2].mix.mute, "before Play: the mixer mutes track 3 (Verse in hand)");
        ons.clear();
        c().dirty = false;
        tap(SurfaceButton::Play);
        std::array<unsigned, 3> tempo_seen {};
        const double frames_a_bar[] {44100.0 * 4 * 60 / 90, 44100.0 * 4 * 60 / 120, 44100.0 * 4 * 60 / 100};
        const double length = 2 * frames_a_bar[0] + 8 * frames_a_bar[1] + 3 * frames_a_bar[2];
        const uint64_t began = frame;
        bool mutes_off = true;
        while (frame < began + uint64_t(length) + 44100) {
            blocks(1);
            const unsigned b = host.song_bar();
            if (host.song_playing() && host.ticks() % bar == bar / 2) tempo_seen[b < 2 ? 0 : b < 10 ? 1 : 2] = host.tempo_now();
            if (host.song_playing() && b < 12) mutes_off &= !c().project.tracks[2].mix.mute;
        }
        expect(tempo_seen[0] == 900 && tempo_seen[1] == 1200 && tempo_seen[2] == 1000,
               "each block at its sequence's tempo (" + std::to_string(tempo_seen[0]) + ", " + std::to_string(tempo_seen[1]) + ", " + std::to_string(tempo_seen[2]) + ")");
        expect(mutes_off, "while the song plays the mixer's mutes step aside");
        // Expected: each block's sequence's notes, each pass, tracks muted there left out, at its tempo's frames.
        struct Want { unsigned track, key; double frame; };
        std::vector<Want> want;
        const struct { unsigned seq, repeats, first; } plan[] {{0, 1, 0}, {1, 2, 2}, {2, 3, 10}};
        double at = 0; // frames into the song where the block begins
        for (const auto& p : plan) {
            const double per_bar = frames_a_bar[p.seq];
            const unsigned pass = c().seq_ticks(p.seq);
            for (unsigned r = 0; r < p.repeats; ++r)
                for (const auto& n : notes)
                    if (n.sequence == p.seq && !scene_muted(c().project.tracks[n.track], p.seq))
                        want.push_back({n.track, n.key, at + (double(r) * pass + n.tick) / bar * per_bar});
            at += double(p.repeats) * pass / bar * per_bar;
        }
        unsigned found = 0;
        std::string missing;
        const uint64_t zero = ons.empty() ? 0 : ons.front().frame; // the first note heard: the song's first tick
        for (const auto& w : want) {
            bool hit = false;
            for (const auto& h : ons) hit |= h.track == w.track && h.key == w.key && std::fabs(double(h.frame - zero) - w.frame) < 300;
            if (hit) ++found;
            else if (missing.empty()) missing = "track " + std::to_string(w.track + 1) + " key " + std::to_string(w.key) + " at frame " + std::to_string(unsigned(w.frame));
        }
        unsigned muted = 0;
        for (const auto& h : ons) muted += h.key == 66;
        expect(found == want.size() && !want.empty(), "every note of every block heard on its tick in its bars (" + std::to_string(found) + " of " +
                                                           std::to_string(want.size()) + (missing.empty() ? "" : ", first missing " + missing) + ")");
        expect(muted == 0, "nothing from track 3 where Verse mutes it (" + std::to_string(muted) + " heard)");
        expect(ons.size() == want.size(), "and nothing more (" + std::to_string(ons.size()) + " heard)");
        if (std::getenv("SONG_CHECK_HEARD"))
            for (const auto& h : ons) std::printf("heard track %u key %u frame %lld\n", h.track + 1, h.key, (long long)(h.frame - zero));
        tap(SurfaceButton::Stop);
        blocks(40);
        expect(c().project.tracks[2].mix.mute && !c().dirty, "stopped: the sequence in hand's mutes back, the project unchanged by them");
        // Play from the picked block: Chorus (bar 11), at 100 BPM.
        c().pick_block(2);
        ons.clear();
        tap(SurfaceButton::Play);
        blocks(100);
        expect(!ons.empty() && ons.front().key == 68 && host.tempo_now() == 1000, "Play from the picked block: Chorus first, at 100 BPM");
        tap(SurfaceButton::Stop); blocks(10);
        // LOOP on Verse: its 8 bars again and again, nothing of Chorus.
        c().pick_block(1);
        tap(SurfaceButton::Loop);
        ons.clear();
        tap(SurfaceButton::Play);
        const uint64_t loop_began = frame;
        while (frame < loop_began + uint64_t(17 * frames_a_bar[1])) blocks(1);
        unsigned verse = 0, chorus = 0;
        for (const auto& h : ons) { verse += h.key == 64; chorus += h.key == 68; }
        expect(verse == 5 && chorus == 0, "LOOP: Verse's 8 bars over and over (" + std::to_string(verse) + " passes heard, Chorus " + std::to_string(chorus) + ")");
        tap(SurfaceButton::Stop); blocks(10);
        tap(SurfaceButton::Loop);
    }

    void file() {
        song_of({{0, 1}, {1, 2}, {2, 3}});
        c().pick_block(1);
        c().toggle_block_loop();
        const auto bytes = save_project(c().project, c().patterns);
        const std::string raw(bytes.begin(), bytes.end());
        auto back = std::make_unique<Project>();
        auto back_bank = std::make_unique<PatternBank>();
        SequenceOpen opened;
        expect(load_project(bytes, *back, *back_bank, nullptr, nullptr, nullptr, &opened).empty() && raw.find("SBLK") != std::string::npos,
               "saved with its blocks (SBLK)");
        bool same = back->song.block_count == 3 && back->song.blocks_on && back->song.loop_block == 1;
        for (unsigned b = 0; b < 3 && same; ++b) same = back->song.blocks[b].sequence == song().blocks[b].sequence && back->song.blocks[b].repeats == song().blocks[b].repeats;
        expect(same && same_lanes(back->song, song()), "read back: the same blocks, loop and lanes");
        expect(save_project(*back, *back_bank) == bytes, "saved again: the same bytes");
        // Through the store, as the unit saves and opens it.
        const std::string path = (root / "Song Check.mldp").string();
        c().save_project_to(path);
        pump();
        c().new_project();
        settle();
        expect(!song().block_count, "another project: no blocks");
        store->load(path);
        pump();
        same = c().project_path == path && song().block_count == 3 && song().loop_block == 1 && c().keep_original.empty();
        for (unsigned b = 0; b < 3 && same; ++b) same = song().blocks[b].sequence == b && song().blocks[b].repeats == (b ? b + 1 : 1);
        expect(same, "opened from the card: its blocks and loop, no original to keep (" + text(blocks_now()) + ")");
    }

    // A file an older build wrote: clips, no blocks (SBLK left out).
    std::string older_file(const std::string& name, const Song& clips) {
        auto project = std::make_unique<Project>(c().project);
        project->song = clips;
        project->song.blocks_on = false;
        project->song.block_count = 0;
        project->song.loop_block = -1;
        const auto bytes = save_project(*project, c().patterns);
        const std::string raw(bytes.begin(), bytes.end());
        expect(raw.find("SBLK") == std::string::npos, name + ": an older build's file (no SBLK)");
        const fs::path path = root / (name + ".mldp");
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        return path.string();
    }
    std::vector<uint8_t> read(const fs::path& path) {
        std::ifstream in(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), {}};
    }

    void older() {
        // Clips as 0.10.9's Song laid them: Intro, Verse twice as two clips (DUPLICATE), Chorus three times, the loop on
        // Verse's bars. They read as blocks: Intro x1, Verse x2, Chorus x3, the loop kept.
        song_of({{0, 1}, {1, 2}, {2, 3}});
        Song clips = song();
        clips.count = 0;
        for (unsigned t : {0u, 1u, 2u}) if (!c().patterns.at[t][0].empty()) clips.place({uint8_t(t), 0, 0, 2, false});
        for (unsigned at : {2u, 6u}) for (unsigned t : {0u, 2u, 3u}) clips.place({uint8_t(t), 1, uint16_t(at), 4, t == 2});
        for (unsigned t : {1u, 3u}) clips.place({uint8_t(t), 2, 10, 3, false});
        clips.loop_start = 2; clips.loop_end = 10;
        clips.tempo = TempoLane {}; // its own tempo lane, not compared: each block plays at its sequence's tempo
        clips.marker_count = 0;
        const std::string reads = older_file("Reads As Blocks", clips);
        store->load(reads);
        pump();
        expect(c().project_path == reads && text(blocks_now()) == "1x1 2x2 3x3" && song().loop_block == 1 && c().keep_original.empty(),
               "an older song that reads as blocks becomes them, its loop kept (" + text(blocks_now()) + ")");
        // One that does not (track 1's Verse starting again a bar in): it opens empty, the file kept as it was before the first save.
        clips.place({0, 1, 3, 3, false});
        const std::string not_blocks = older_file("Not Blocks", clips);
        const auto original = read(not_blocks);
        store->load(not_blocks);
        pump();
        expect(c().project_path == not_blocks && song().blocks_on && !song().block_count && !song().count, "an older song that does not read as blocks opens empty");
        expect(c().keep_original == not_blocks && c().keep_original_as == " before 0.10.10" && std::string(ui().notice) == "Song cleared: original kept",
               "its original to keep (" + std::string(ui().notice) + ")");
        bool notes_kept = true;
        for (const auto& n : notes) {
            bool has = false;
            for (const auto& e : c().patterns.at[n.track][n.sequence].events) has |= e.tick == n.tick && e.key == n.key;
            notes_kept &= has;
        }
        expect(notes_kept, "every sequence's notes as they were");
        c().set_tempo(1250);
        c().save_project_to(not_blocks);
        pump();
        const fs::path kept = root / "Not Blocks before 0.10.10.mldp";
        expect(fs::exists(kept) && read(kept) == original && read(not_blocks) != original, "the original kept byte for byte as Not Blocks before 0.10.10");
        // A track muted in the clips where its sequence does not mute it: not blocks either.
        Song muted;
        for (unsigned t : {0u, 1u, 2u}) if (!c().patterns.at[t][0].empty()) muted.place({uint8_t(t), 0, 0, 2, t == 1});
        store->load(older_file("Muted Apart", muted));
        pump();
        expect(!song().block_count && c().keep_original_as == " before 0.10.10", "a clip muted where its sequence plays: not blocks");
    }

    // ---- Found OS 0.10.21, Stage 3b ----------------------------------------------------------------------------------
    // The song back to the check's own project (the older files above opened others).
    void fresh() {
        c().new_project();
        settle();
        notes.clear();
        sequences();
        c().open(PageId::Song);
    }
    // K2 (n 1) or K1 (0) to a pot position, as the hand moves it.
    void knob(unsigned n, int position) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3);
        e.input.value = uint8_t(position);
        now += 20;
        c().now = now;
        shell->surface(e, now);
    }
    Binding card(unsigned n) { return page_bindings(c().project, ui(), c().pattern())[n]; }
    unsigned heard(unsigned key) const { unsigned k = 0; for (const auto& h : ons) k += h.key == key; return k; }

    // K2 REPEATS x1 to x10 (Worn PK, 2026-12-06: "Let's keep the max to 10"); a block saved with more keeps it until K2 turns.
    void repeats() {
        fresh();
        // A song still clips (a stock project's, opened as a copy): the first edit reads them as blocks, then edits them.
        song_of({{0, 1}, {1, 2}});
        song().blocks_on = false;
        song().block_count = 0;
        c().pick_block(0);
        tap(SurfaceButton::TopLeft);
        expect(song().blocks_on && text(blocks_now()) == "1x1 1x1 2x2", "a song of clips, INSERT: its clips read as blocks first (" + text(blocks_now()) + ")");
        song_of({{0, 1}, {1, 1}});
        c().pick_block(1);
        expect(card(1).kind == Binding::Kind::SongLength && card(1).min == 1 && card(1).max == 10, "K2 REPEATS runs x1 to x10");
        turn(1, 10);
        c().close_gesture();
        expect(song().blocks[1].repeats == 10, "K2 to its top: x10");
        knob(1, 127); knob(1, 127);
        expect(song().blocks[1].repeats == 10, "and no further");
        for (const auto mode : {Takeover::Scaled, Takeover::Pickup, Takeover::Instant}) {
            ui().settings.knob_takeover = mode;
            song().blocks[1].repeats = 15; // as a file saved with x15 opens (the file reads up to 999)
            expect(c().lay_song() && song().length() == 2 + 15 * 4, "a block saved at x15 plays x15");
            ui().pots[1].bound = 0; // K2 last turned on another page: it picks up from the card again
            expect(card(1).value == 15, "K2's card shows x15 until it is turned");
            knob(1, 126); knob(1, 125); // a detent or two from where it was left, at the top
            c().close_gesture();
            const unsigned r = song().blocks[1].repeats;
            const char* name = mode == Takeover::Scaled ? "Scaled" : mode == Takeover::Pickup ? "Pickup" : "Instant";
            expect(r == 10, std::string("a turn of K2 (") + name + "): x10, then x1 to x10 (x" + std::to_string(r) + ")");
            knob(1, 127);
        }
        ui().settings.knob_takeover = Takeover::Scaled;
    }

    // LOOP held and the encoder turned: the loop over several blocks (Worn PK, 2026-12-06).
    void loops() {
        song_of({{0, 1}, {1, 2}, {2, 3}}); // Intro bars 1-2, Verse x2 bars 3-10, Chorus x3 bars 11-13
        c().pick_block(1);
        button(SurfaceButton::Loop, true); wheel(1); button(SurfaceButton::Loop, false);
        expect(song().loop_block == 1 && song().loop_blocks == 2 && song().loop_start == 2 && song().loop_end == 13,
               "LOOP held, the encoder right: Verse and Chorus loop, bars 3-13 (" + std::to_string(song().loop_start + 1) + "-" + std::to_string(song().loop_end) + ")");
        expect(std::string(ui().notice) == "Loop bars 3-13", "its notice (" + std::string(ui().notice) + ")");
        tap(SurfaceButton::Loop);
        expect(song().loop_block < 0 && !song().looping(), "LOOP alone: off");
        tap(SurfaceButton::Loop);
        expect(song().loop_block == 1 && song().loop_blocks == 1 && song().loop_start == 2 && song().loop_end == 10, "LOOP alone again: the picked block");
        button(SurfaceButton::Loop, true); wheel(-1);
        expect(song().loop_block == 0 && song().loop_blocks == 2 && song().loop_start == 0 && song().loop_end == 10, "LOOP held, left: Intro and Verse");
        wheel(2);
        expect(song().loop_block == 1 && song().loop_blocks == 2 && song().loop_end == 13, "on right, past the picked block: Verse and Chorus");
        wheel(5);
        expect(song().loop_block == 1 && song().loop_blocks == 2, "no further than the last block");
        button(SurfaceButton::Loop, false);
        expect(song().loop_block == 1 && song().loop_blocks == 2, "LOOP let go: the loop kept");
        // It slides with the pick, its number of blocks kept.
        wheel(-1);
        expect(ui().song_block == 0 && song().loop_block == 0 && song().loop_blocks == 2 && song().loop_end == 10, "the pick before it: the loop slides on to it");
        wheel(2);
        expect(ui().song_block == 2 && song().loop_block == 1 && song().loop_blocks == 2, "the pick after it: back");
        // A block put in inside it joins it; one taken out leaves it; each one undo.
        c().pick_block(1);
        tap(SurfaceButton::TopLeft); // INSERT: Verse again after Verse
        expect(song().block_count == 4 && song().loop_block == 1 && song().loop_blocks == 3 && song().loop_end == 17, "INSERT inside the loop (Verse once more): it joins it");
        c().undo();
        expect(song().block_count == 3 && song().loop_block == 1 && song().loop_blocks == 2 && song().loop_end == 13, "one undo: as it was");
        c().pick_block(2);
        tap(SurfaceButton::Erase);
        expect(song().block_count == 2 && song().loop_block == 1 && song().loop_blocks == 1 && song().loop_end == 10, "ERASE of a looped block: it leaves the loop");
        c().undo();
        // Heard: Verse and Chorus over and over, nothing of Intro.
        c().pick_block(1);
        ons.clear();
        tap(SurfaceButton::Play);
        const double one = 8 * 44100.0 * 4 * 60 / 120 + 3 * 44100.0 * 4 * 60 / 100; // a pass of the loop, in frames
        const uint64_t began = frame;
        while (frame < began + uint64_t(2 * one - 22050)) blocks(1);
        expect(heard(64) == 4 && heard(68) == 6 && heard(60) == 0,
               "heard: Verse x2 and Chorus x3, twice round, no Intro (" + std::to_string(heard(64)) + ", " + std::to_string(heard(68)) + ", " + std::to_string(heard(60)) + ")");
        tap(SurfaceButton::Stop); blocks(10);
        // The file: the loop's blocks kept.
        const auto bytes = save_project(c().project, c().patterns);
        auto back = std::make_unique<Project>();
        auto back_bank = std::make_unique<PatternBank>();
        expect(load_project(bytes, *back, *back_bank).empty() && back->song.loop_block == 1 && back->song.loop_blocks == 2 && back->song.loop_end == 13,
               "saved and read back: the loop over two blocks");
        tap(SurfaceButton::Loop); // off
    }

    // The pads' looks as the shell lights them now.
    std::array<pad_light::Look, 16> looks() {
        std::array<pad_light::Look, 16> out;
        TrackTaps taps;
        PadScene scene {ui(), c().project, c().patterns, host, taps, PadFacts {}, now, nullptr, 0};
        pad_looks(scene, out);
        return out;
    }

    // MUTE held on Song (Worn PK, 2026-12-06: "that approach works for me"): the pads the 16 tracks, a track muted in the
    // picked block's sequence, everywhere it plays.
    void mutes() {
        c().pick_sequence(1); blocks(2); // Verse in hand (the mixer mutes track 3)
        song_of({{0, 1}, {1, 1}, {0, 1}}); // Intro, Verse, Intro
        c().pick_block(2);
        size_t depth = c().edits.size();
        button(SurfaceButton::Mute, true);
        auto lit = looks();
        expect(lit[1].hue != pad_light::Hue::Red && lit[0].hue != pad_light::Hue::Red, "MUTE held: tracks 1 and 2 lit, not muted in Intro");
        pad(1);
        lit = looks();
        expect(lit[1].hue == pad_light::Hue::Red && lit[0].hue != pad_light::Hue::Red, "pad 2: track 2 lit red, muted in Intro");
        button(SurfaceButton::Mute, false);
        expect(scene_muted(c().project.tracks[1], 0) && !scene_muted(c().project.tracks[1], 1), "track 2 muted in SEQ 1 (Intro), not in Verse");
        expect(std::string(ui().notice) == "SEQ 1: T2 muted everywhere" && std::string(ui().notice).size() <= 31, "its notice (" + std::string(ui().notice) + ")");
        const int a = song().clip_at(1, 0), b = song().clip_at(1, 6);
        expect(a >= 0 && b >= 0 && song().clips[size_t(a)].muted && song().clips[size_t(b)].muted, "both Intro blocks: track 2's lane muted");
        expect(c().edits.size() == depth + 1, "one undo step");
        c().undo();
        expect(!scene_muted(c().project.tracks[1], 0) && !song().clips[size_t(song().clip_at(1, 0))].muted, "one undo: unmuted, its lanes too");
        c().redo();
        expect(scene_muted(c().project.tracks[1], 0) && song().clips[size_t(song().clip_at(1, 6))].muted, "redo");
        // The sequence in hand (Verse), stopped: the mixer's mutes are its own, so they follow, and its undo too.
        c().pick_block(1);
        button(SurfaceButton::Mute, true); pad(0); button(SurfaceButton::Mute, false);
        expect(scene_muted(c().project.tracks[0], 1) && c().project.tracks[0].mix.mute, "Verse in hand: track 1 muted there, the mixer too");
        c().undo();
        expect(!scene_muted(c().project.tracks[0], 1) && !c().project.tracks[0].mix.mute, "one undo: the mixer's too");
        // An empty track: said, nothing changes.
        depth = c().edits.size();
        button(SurfaceButton::Mute, true); pad(9); button(SurfaceButton::Mute, false);
        expect(c().edits.size() == depth && std::string(ui().notice) == "Track 10 is empty", "an empty track's pad: " + std::string(ui().notice));
        // Heard while the song plays: track 2 unmuted in Intro first, then muted in the first bar; its note (bar 2) silent in both Intros.
        c().undo();
        expect(!scene_muted(c().project.tracks[1], 0), "track 2 back on in Intro");
        c().pick_block(0);
        ons.clear();
        tap(SurfaceButton::Play);
        blocks(40);
        button(SurfaceButton::Mute, true); pad(1); button(SurfaceButton::Mute, false);
        while (host.playing()) blocks(1);
        expect(heard(62) == 0 && heard(60) == 2 && heard(64) == 1, "muted while it plays: none of track 2's in either Intro, the rest heard (" +
                                                                     std::to_string(heard(62)) + ", " + std::to_string(heard(60)) + ")");
        tap(SurfaceButton::Stop); blocks(10);
        c().undo();
    }

    // Until the song plays bar `b` (0-based), or stops.
    void until_bar(unsigned b) {
        for (unsigned n = 0; n < 200 && !host.song_playing(); ++n) blocks(1); // Play reaches the audio thread
        for (unsigned n = 0; n < 200000 && host.playing() && host.song_bar() < b; ++n) blocks(1);
    }
    // The song played from block `from`: where the engine first punches (bar * 16 + sixteenth), -1 never.
    int first_punch(unsigned from) {
        c().pick_block(int(from));
        tap(SurfaceButton::Play);
        int at = -1;
        for (unsigned n = 0; n < 200 && !host.song_playing(); ++n) blocks(1);
        for (unsigned n = 0; n < 200000 && at < 0 && host.playing(); ++n) {
            blocks(1);
            if (host.song_playing() && host.punching()) at = int(host.song_bar() * 16 + (host.ticks() % bar) / sixteenth_ticks);
        }
        tap(SurfaceButton::Stop); blocks(20);
        return at;
    }
    std::string fx_text() {
        std::string out;
        for (unsigned n = 0; n < song().block_fx_count; ++n) {
            const auto& e = song().block_fx[n];
            out += (out.empty() ? "" : " ") + std::to_string(e.block) + "@" + std::to_string(e.bar) + "." + std::to_string(e.step);
        }
        return out.empty() ? "none" : out;
    }
    int laid(unsigned n = 0) const { const auto& s = shell->context().project.song; return n < s.punch_count ? int(s.punches[n].bar * 16 + s.punches[n].step) : -1; }

    // Found OS 0.10.22 (Worn PK, 2026-12-06: "Generate FX are only available when you're working on a Generate track
    // inside a Sequence. Once you go to Song Mode, these are not available"): on a Generate kit, Pad FX opens on GENERATE
    // from a sequence's page, and in Song mode (the Song page, the song playing, Pad FX opened from either) it has TIME
    // and TONE only, by a tap, by PAD BANK or by PAD FX held.
    void generate_in_song() {
        auto& t = c().project.tracks[ui().track % track_count];
        const auto engine = t.engine; const auto layout = t.layout;
        t.engine = EngineKind::Sampler; t.layout = PadLayout::Generate;
        c().open(PageId::Scenes); blocks(2);
        tap(SurfaceButton::PadFx); blocks(2);
        expect(ui().page == PageId::Punch && ui().punch_generate && !ui().song_mode, "a sequence's page: PAD FX opens on GENERATE");
        c().open(PageId::Song); blocks(2);
        expect(ui().song_mode, "the Song page is Song mode");
        tap(SurfaceButton::PadFx); blocks(2);
        expect(ui().page == PageId::Punch && !ui().punch_generate && ui().song_mode, "from Song: PAD FX opens on TIME or TONE, still Song mode");
        bool generate_seen = false;
        for (int n = 0; n < 6; ++n) { c().step_punch_bank(1); generate_seen = generate_seen || ui().punch_generate; blocks(1); } // before the pass puts it away
        expect(!generate_seen, "from Song: PAD BANK steps TIME and TONE only");
        c().open(PageId::Song); blocks(2);
        button(SurfaceButton::PadFx, true); now += 500; blocks(2);
        expect(!generate_punch_held(ui(), t), "on Song: PAD FX held is not Generate's punch-ins");
        button(SurfaceButton::PadFx, false);
        expect(ui().page == PageId::Punch && !ui().punch_generate, "on Song: PAD FX let go after a hold opens Pad FX, as on any track (a Generate kit's hold is its punch-ins only outside Song)");
        blocks(2);
        c().open(PageId::Scenes); blocks(2);
        expect(!ui().song_mode, "a sequence's page again: out of Song mode");
        tap(SurfaceButton::PadFx); blocks(2);
        expect(ui().punch_generate, "and PAD FX opens on GENERATE again");
        c().open(PageId::Song); blocks(2);
        t.engine = engine; t.layout = layout;
    }

    // Found OS 0.10.22: punch-ins recorded into a block the way the unit's test list (0.10.21-test, step 5) has them:
    // on Song, SEQ RECORD, then PLAY, then PAD FX and a pad held, all through the panel. 0.10.21 failed this on the unit.
    void pad_hold(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
        now += 50;
        shell->surface(e, now);
    }
    void fx_by_hand() {
        c().pick_sequence(1); blocks(2);
        song_of({{0, 1}, {1, 2}, {2, 1}});
        c().open(PageId::Song); blocks(2);
        c().pick_block(0);
        const unsigned before = song().block_fx_count;
        ui().settings.count_in = true; // as on the unit: Settings' count-in on (its log, 2026-12-06)
        tap(SurfaceButton::SeqRecord); blocks(2);
        tap(SurfaceButton::Play);
        for (unsigned n = 0; n < 200000 && (host.count_in() || !host.song_playing()); ++n) blocks(1); // the count-in bar
        until_bar(3); // Verse, the second block
        tap(SurfaceButton::PadFx); blocks(10);
        pad_hold(0, true);
        blocks(300);
        pad_hold(0, false);
        until_bar(6);
        tap(SurfaceButton::Stop); blocks(20);
        expect(song().block_fx_count == before + 1, "by hand on the panel: SEQ RECORD, PLAY, PAD FX and a pad held record one block FX (" +
                                                    std::to_string(song().block_fx_count) + ")");
        if (ui().recording) tap(SurfaceButton::SeqRecord);
        c().undo();
    }

    // Punch-in FX played while the song runs (Worn PK, 2026-12-02: "any punch-in FX that is recorded should stay with the
    // block that it was recorded to").
    void fx() {
        c().pick_sequence(1); blocks(2);
        song_of({{0, 1}, {1, 2}, {2, 1}}); // Intro bars 1-2 (90 BPM), Verse x2 bars 3-10 (120; passes 3-6, 7-10), Chorus bar 11
        const unsigned kind = unsigned(punch_on_pad(c().project.pad_fx_bank, 0));
        // SEQ RECORD on while the song plays; a punch-in held in the second bar of Verse's second pass.
        c().pick_block(0);
        tap(SurfaceButton::Play);
        until_bar(5);
        tap(SurfaceButton::SeqRecord);
        expect(ui().recording && host.song_playing(), "SEQ RECORD on while the song plays");
        until_bar(7);
        blocks(30);
        const unsigned pressed = c().song_sixteenth();
        c().punch_pad(0, true);
        blocks(200);
        c().punch_pad(0, false);
        until_bar(9);
        tap(SurfaceButton::SeqRecord);
        tap(SurfaceButton::Stop); blocks(20);
        expect(song().block_fx_count == 1 && song().block_fx[0].block == 1 && song().block_fx[0].bar == 5 && song().block_fx[0].bar * 16u + song().block_fx[0].step == pressed - 32
                   && song().block_fx[0].kind == kind,
               "the punch-in kept with Verse, the block it was played in, from its first bar: pass 2's second bar (" + fx_text() + ")");
        const unsigned length = song().block_fx[0].length;
        expect(length >= 2 && song().punch_count == 1 && laid() == int(pressed), "laid out at its bar, as long as it was held (" + std::to_string(length) + " sixteenths)");
        expect(song().block_has_fx(1) && !song().block_has_fx(0) && !song().block_has_fx(2), "Verse carries FX (its tag and outline)");
        c().undo();
        expect(!song().block_fx_count && !song().punch_count, "the take's undo: the FX gone");
        c().redo();
        expect(song().block_fx_count == 1 && laid() == int(pressed), "redo: back");
        expect(first_punch(0) == int(pressed), "heard where it was played (" + std::to_string(pressed) + ")");
        const unsigned at = pressed - 32; // from Verse's first bar
        // INSERT before it (Intro again after Intro): it moves on two bars with Verse, heard there.
        c().pick_block(0);
        tap(SurfaceButton::TopLeft);
        expect(song().block_fx[0].block == 2 && laid() == int(at + 4 * 16), "INSERT before: with Verse, now block 3, bars 5 on (" + fx_text() + ")");
        expect(first_punch(0) == int(at + 4 * 16), "and heard there");
        c().undo();
        // K2 on an earlier block: Intro x3, four bars on.
        c().pick_block(0);
        turn(1, 3);
        c().close_gesture();
        expect(laid() == int(at + 2 * 16 + 4 * 16) && song().block_fx[0].block == 1, "an earlier block's repeats: it moves with Verse");
        c().undo();
        // MOVE Verse to the front: it goes with it.
        c().pick_block(1);
        tap(SurfaceButton::TopMiddle); wheel(-1); tap(SurfaceButton::TopMiddle);
        expect(song().blocks[0].sequence == 1 && song().block_fx[0].block == 0 && laid() == int(at), "MOVE Verse to the front: its FX with it (" + fx_text() + ")");
        c().undo();
        expect(song().block_fx[0].block == 1 && laid() == int(pressed), "one undo: back");
        // An earlier sequence made longer (Intro 4 bars): two bars on.
        c().pick_sequence(0); blocks(2);
        c().set_length(4 * bar); c().close_gesture();
        blocks(30);
        expect(laid() == int(pressed + 2 * 16) && song().block_fx[0].block == 1, "Intro made 4 bars: it moves two on with Verse");
        c().set_length(2 * bar); c().close_gesture(); blocks(30);
        c().pick_sequence(1); blocks(2);
        expect(laid() == int(pressed), "Intro 2 bars again: back");
        // ERASE an earlier block: it moves back with Verse.
        c().pick_block(0);
        tap(SurfaceButton::Erase);
        expect(song().block_fx[0].block == 0 && laid() == int(at), "ERASE before it: with Verse, block 1 now");
        c().undo();
        // Verse made x1: its FX (in pass 2) past its end, kept unplayed; x2 again plays it.
        c().pick_block(1);
        turn(1, 1);
        c().close_gesture();
        expect(song().block_fx_count == 1 && song().punch_count == 0, "Verse x1: its pass 2 FX kept, not played");
        turn(1, 2);
        c().close_gesture();
        expect(song().punch_count == 1 && laid() == int(pressed), "x2 again: played again");
        // COPY Verse: the new block carries a copy; ERASE that block: its copy goes, the first stays.
        c().pick_block(1);
        tap(SurfaceButton::TopRight);
        expect(song().block_count == 4 && song().block_fx_count == 2 && song().block_has_fx(1) && song().block_has_fx(2) && song().punch_count == 2,
               "COPY: the copy carries the FX too (" + fx_text() + ")");
        c().pick_block(2);
        tap(SurfaceButton::Erase);
        expect(song().block_count == 3 && song().block_fx_count == 1 && song().block_fx[0].block == 1, "ERASE the copy: its FX with it");
        c().undo(); c().undo();
        expect(song().block_count == 3 && song().block_fx_count == 1, "undone");
        // ERASE the block played over: its FX go with it; one undo brings both.
        c().pick_block(1);
        tap(SurfaceButton::Erase);
        expect(!song().block_fx_count && !song().punch_count, "ERASE Verse: its FX with it");
        c().undo();
        expect(song().block_fx_count == 1 && laid() == int(pressed), "one undo: both back");
        // One held past its block's end (from Verse's last bar into Chorus) stays Verse's, its whole length.
        c().pick_block(0);
        tap(SurfaceButton::Play);
        until_bar(5);
        tap(SurfaceButton::SeqRecord);
        until_bar(9);
        blocks(300);
        const unsigned late = c().song_sixteenth();
        c().punch_pad(1, true);
        until_bar(10);
        blocks(300);
        c().punch_pad(1, false);
        tap(SurfaceButton::SeqRecord);
        tap(SurfaceButton::Stop); blocks(20);
        bool past = false;
        for (unsigned n = 0; n < song().block_fx_count; ++n) {
            const auto& e = song().block_fx[n];
            past |= e.block == 1 && e.bar * 16u + e.step == late - 32 && e.bar * 16u + e.step + e.length > 8 * 16;
        }
        expect(song().block_fx_count == 2 && past, "one held from Verse's last bar into Chorus: Verse's, its whole length (" + fx_text() + ")");
        c().undo();
        expect(song().block_fx_count == 1, "its take undone");
    }

    // A project file's sections (after its 8-byte name), and the file again from them.
    using Sections = std::vector<std::pair<std::string, std::vector<uint8_t>>>;
    static Sections split(const std::vector<uint8_t>& file) {
        Sections out;
        for (size_t at = 8; at + 8 <= file.size();) {
            const size_t size = size_t(file[at + 4]) | size_t(file[at + 5]) << 8 | size_t(file[at + 6]) << 16 | size_t(file[at + 7]) << 24;
            out.push_back({std::string(file.begin() + long(at), file.begin() + long(at) + 4), std::vector<uint8_t>(file.begin() + long(at) + 8, file.begin() + long(at + 8 + size))});
            at += 8 + size;
        }
        return out;
    }
    static std::vector<uint8_t> join(const std::vector<uint8_t>& file, const Sections& sections) {
        std::vector<uint8_t> out(file.begin(), file.begin() + 8);
        for (const auto& [tag, body] : sections) {
            out.insert(out.end(), tag.begin(), tag.end());
            for (unsigned k = 0; k < 4; ++k) out.push_back(uint8_t(body.size() >> (8 * k)));
            out.insert(out.end(), body.begin(), body.end());
        }
        return out;
    }
    static std::vector<uint8_t>* section(Sections& sections, const char* tag) {
        for (auto& [name, body] : sections) if (name == tag) return &body;
        return nullptr;
    }
    // The file as 0.10.10 to 0.10.20 saved the same song: SBLK version 1 (no loop length, no FX), the punches in SPCH at
    // their bars; `extra` added there.
    std::vector<uint8_t> as_older_build(const std::vector<uint8_t>& file, std::initializer_list<SongPunch> extra = {}) {
        auto sections = split(file);
        auto* sblk = section(sections, "SBLK");
        auto* spch = section(sections, "SPCH");
        if (!sblk || !spch || sblk->empty()) { expect(false, "the file has SBLK and SPCH"); return file; }
        const unsigned blocks = unsigned((*sblk)[1]) | unsigned((*sblk)[2]) << 8;
        (*sblk)[0] = 1;
        sblk->resize(1 + 2 + 3 * blocks + 2);
        unsigned count = unsigned((*spch)[0]) | unsigned((*spch)[1]) << 8;
        for (const auto& e : extra) {
            spch->push_back(uint8_t(e.bar)); spch->push_back(uint8_t(e.bar >> 8));
            for (unsigned v : {unsigned(e.step), unsigned(e.length), unsigned(e.kind), unsigned(e.target), unsigned(e.depth)}) spch->push_back(uint8_t(v));
            ++count;
        }
        (*spch)[0] = uint8_t(count); (*spch)[1] = uint8_t(count >> 8);
        return join(file, sections);
    }

    void fx_file() {
        // Verse x2 carries the FX of fx(), in its second pass; a loop over Verse and Chorus.
        c().pick_block(1);
        button(SurfaceButton::Loop, true); wheel(1); button(SurfaceButton::Loop, false);
        const Song kept = song();
        expect(kept.block_fx_count == 1 && kept.block_fx[0].bar >= 4 && kept.loop_blocks == 2, "the song to save: FX in Verse's pass 2, a loop of two blocks");
        const auto bytes = save_project(c().project, c().patterns);
        auto back = std::make_unique<Project>();
        auto bank = std::make_unique<PatternBank>();
        SequenceOpen opened;
        expect(load_project(bytes, *back, *bank, nullptr, nullptr, nullptr, &opened).empty(), "saved, read back");
        bool same = back->song.block_fx_count == kept.block_fx_count && !opened.song_fx && !opened.song_fx_dropped;
        for (unsigned n = 0; n < kept.block_fx_count && same; ++n) same = !std::memcmp(&back->song.block_fx[n], &kept.block_fx[n], sizeof(BlockPunch));
        expect(same && same_lanes(back->song, kept) && back->song.loop_blocks == 2, "SBLK 2: the FX with their blocks, the loop's blocks, the lanes and punches the same");
        expect(save_project(*back, *bank) == bytes, "saved again: the same bytes");
        // What an older build reads of it: SBLK's first part (the blocks, the loop's first block) and SPCH, the FX at their bars.
        auto sections = split(bytes);
        const auto* spch = section(sections, "SPCH");
        const auto* sblk = section(sections, "SBLK");
        const unsigned spch_count = spch && spch->size() >= 2 ? unsigned((*spch)[0]) | unsigned((*spch)[1]) << 8 : 0;
        const unsigned spch_bar = spch && spch->size() >= 4 ? unsigned((*spch)[2]) | unsigned((*spch)[3]) << 8 : 0;
        expect(sblk && (*sblk)[0] == 2 && spch_count == 1 && spch_bar == kept.punches[0].bar, "SPCH holds the FX at their bars: what 0.10.10 to 0.10.20 play");
        // Converted: the same file as 0.10.20 saved it, the FX at their bars in SPCH; and one past the song's end.
        const auto older = as_older_build(bytes);
        SequenceOpen o1;
        expect(load_project(older, *back, *bank, nullptr, nullptr, nullptr, &o1).empty() && o1.song_fx == 1 && !o1.song_fx_dropped, "an SBLK 1 file: its song punch to a block");
        same = back->song.block_fx_count == 1 && !std::memcmp(&back->song.block_fx[0], &kept.block_fx[0], sizeof(BlockPunch));
        expect(same && back->song.loop_blocks == 1 && back->song.loop_end == 10,
               "to the block whose bars hold its start, from that block's first bar (pass 2 of a x2 too); its loop one block, as it read (" +
                   std::to_string(back->song.block_fx_count ? back->song.block_fx[0].block : 99) + "@" + std::to_string(back->song.block_fx_count ? back->song.block_fx[0].bar : 999) + ")");
        SongPunch beyond {40, 0, 4, uint8_t(PunchKind::Gate), 255, 100}, first {0, 8, 2, uint8_t(PunchKind::Gate), 255, 100};
        const auto dropping = as_older_build(bytes, {beyond, first});
        SequenceOpen o2;
        expect(load_project(dropping, *back, *bank, nullptr, nullptr, nullptr, &o2).empty() && o2.song_fx == 2 && o2.song_fx_dropped == 1 &&
                   back->song.block_fx_count == 2 && back->song.block_has_fx(0) && back->song.block_has_fx(1),
               "one in no block (bar 41, past the song's 11) dropped, the rest to Intro and Verse");
        expect(o2.notice() == "Song: 1 FX dropped, no block" && o2.notice().size() <= 31, "the notice says how many (" + o2.notice() + ")");
        // Through the store: the notice, and the file kept as it was before its first save.
        const fs::path path = root / "Older FX.mldp";
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(dropping.data()), std::streamsize(dropping.size()));
        store->load(path.string());
        pump();
        expect(c().project_path == path.string() && song().block_fx_count == 2 && c().keep_original == path.string() && c().keep_original_as == " before 0.10.21",
               "opened from the card: the FX on blocks, the file to keep as it was (" + c().keep_original_as + ")");
        c().save_project_to(path.string());
        pump();
        expect(fs::exists(root / "Older FX before 0.10.21.mldp") && read(root / "Older FX before 0.10.21.mldp") == dropping, "kept byte for byte beside it");
        // 0.10.9's lanes with a punch: read as blocks, the punch onto the block it falls in.
        fresh();
        song_of({{0, 1}, {1, 2}, {2, 3}});
        Song clips = song();
        clips.add_punch({6, 3, 4, uint8_t(PunchKind::Gate), 255, 100}); // Verse's pass 2 (bars 7-10), its first bar
        const std::string lanes = older_file("Lanes FX", clips);
        store->load(lanes);
        pump();
        expect(text(blocks_now()) == "1x1 2x2 3x3" && song().block_fx_count == 1 && song().block_fx[0].block == 1 && song().block_fx[0].bar == 4 &&
                   song().block_fx[0].step == 3 && laid() == 6 * 16 + 3,
               "an older song read as blocks: its punch onto Verse, pass 2 (" + fx_text() + ")");
    }
};

} // namespace

int song_check() {
    auto check = std::make_unique<SongCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
