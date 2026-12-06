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
#include "melodee/shell/project_store.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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
};

} // namespace

int song_check() {
    auto check = std::make_unique<SongCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
