// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.10, Stage 3a: the Song as blocks (model/song_blocks.h; the Sequences and Song mockup's screen 6, settled
// by Worn PK, 2026-11-29: "All picks are fine"; pages/song_blocks_page.cpp draws it). Each block is a sequence and its
// repeats, end to end from bar 1. K1 sets the picked block's sequence and K2 its repeats; a pad puts its sequence on the
// picked block, as K1 does (an empty song: its first block); B1 INSERT adds a block after the picked one with the same
// sequence, played once, and picks it; B2 MOVE picks the block up, the encoder moves it among the blocks, B2 again or
// Push puts it down (leaving the page too; Claude's call); B3 COPY copies the picked block's sequence whole into the
// first empty sequence, as Sequences' COPY copies one, and puts a block of the copy after it with the same repeats
// ("Verse 1 becomes Verse 3, with notes of its own"); ERASE takes the picked block out; LOOP loops its bars. Every edit
// lays the lanes out again (refused where they would no longer fit) and is one undo step.
// Found OS 0.10.21, Stage 3b (settled by Worn PK, 2026-12-02 and 2026-12-06): the punch-ins played while the song runs
// belong to the block they started in (Song::block_fx) and move with it: INSERT, MOVE and ERASE carry them, ERASE takes a
// block's with it and COPY copies them onto the new block (Claude's calls of 2026-12-02). LOOP held and the encoder
// turned loops several blocks (stretch_block_loop()); the loop keeps its number of blocks and slides with the pick
// (model/song_blocks.h loop_follow()). MUTE held, a pad mutes or unmutes that track in the picked block's sequence,
// wherever it plays (mute_block_track()). K2 runs x1 to x10.
#include "melodee/shell/context.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/model/song_blocks.h"
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>

namespace melodee {
using Type = Command::Type;

namespace {
constexpr uint32_t lay_every_ms = 50;         // blocks_tick(): the lanes checked against the blocks this often
constexpr uint32_t song_send_ms = 40;         // the lanes to the audio thread at most this often while a knob turns
constexpr uint32_t song_start_wait_ms = 1000; // Play sent with the mixer's mutes off: how long to wait to hear the song

// A song of blocks to edit: a project too big to convert keeps its song as it came, and nothing here edits it. A song
// not blocks yet becomes blocks as an opened one does (Found OS 0.10.21, Claude's call): its clips read as blocks where
// they do, its punches onto them (model/song_blocks.h open_song_blocks()), where 0.10.10 started an empty song over them.
bool editable(Context& c) {
    if (!c.project.owned) { c.notice("Song: opened as it was"); return false; }
    if (!c.project.song.blocks_on) {
        SequenceOpen opened;
        open_song_blocks(c.project, c.patterns, opened);
        if (opened.song_cleared) c.notice("Song: not blocks, started anew");
    }
    return true;
}

unsigned picked(const Context& c) {
    const unsigned count = c.project.song.block_count;
    return count ? std::min<unsigned>(c.ui.song_block, count - 1) : 0;
}

bool same_blocks(const Song& a, const Song& b) {
    return a.block_count == b.block_count && a.loop_block == b.loop_block && a.loop_blocks == b.loop_blocks
        && !std::memcmp(a.blocks.data(), b.blocks.data(), sizeof(SongBlock) * a.block_count)
        && a.block_fx_count == b.block_fx_count && !std::memcmp(a.block_fx.data(), b.block_fx.data(), sizeof(BlockPunch) * a.block_fx_count);
}

// After an edit of the blocks: the lanes laid out from them and the project changed; where they would no longer fit, the
// song as it was (`before`) back, and a notice saying why.
bool settle(Context& c, const Song& before) {
    Song laid = c.project.song;
    const SongRoom room = lay_out_blocks(laid, FactsCache(c.project, c.patterns));
    if (room != SongRoom::Fits) {
        c.project.song = before;
        if (room == SongRoom::Bars) c.notice("Song: 999 bars at most");
        else if (room == SongRoom::Tempos) c.notice("Song: too many tempo changes");
        else c.notice("Song is full");
        return false;
    }
    const bool same = same_lanes(laid, c.project.song);
    c.project.song = laid;
    if (!same) c.send_song_soon();
    c.dirty = true;
    return true;
}

// Block `at` in, the ones from it on one place later.
void insert_at(Song& song, unsigned at, SongBlock block) {
    for (unsigned k = song.block_count; k > at; --k) song.blocks[k] = song.blocks[k - 1];
    song.blocks[at] = block;
    ++song.block_count;
}
} // namespace

bool Context::lay_song() {
    if (!project.owned || !project.song.blocks_on) return true;
    Song laid = project.song;
    if (lay_out_blocks(laid, FactsCache(project, patterns)) != SongRoom::Fits) return false;
    const bool same = same_lanes(laid, project.song);
    project.song = laid;
    if (!same) send_song_soon();
    return true;
}

void Context::flush_song() {
    lay_song();
    if (!song_unsent) return;
    sync_song();
    song_sent_at = now;
    song_unsent = false;
}

void Context::send_song_soon() {
    if (now >= song_sent_at && now - song_sent_at < song_send_ms) { song_unsent = true; return; }
    sync_song();
    song_sent_at = now;
    song_unsent = false;
}

void Context::blocks_tick() {
    // The mixer's mutes back once the song has stopped (or never started).
    const bool song_heard = host.playing() && host.song_playing();
    if (song_muting == 1 && song_heard) song_muting = 2;
    else if ((song_muting == 2 && !song_heard) || (song_muting == 1 && now - song_muted_at > song_start_wait_ms)) song_mixer_mutes(false);
    if (song_unsent && !(now >= song_sent_at && now - song_sent_at < song_send_ms)) send_song_soon();
    if (now >= blocks_laid_at && now - blocks_laid_at < lay_every_ms) return;
    blocks_laid_at = now;
    auto& song = project.song;
    if (!project.owned || !song.blocks_on) return;
    if (song.block_count && ui.song_block >= song.block_count) ui.song_block = uint16_t(song.block_count - 1);
    // A sequence changed under the song (its length, tempo, name, mutes, notes): the lanes as the blocks lay out now, as
    // far as they fit; blocks past that are silent until there is room (said once).
    Song laid = song;
    const bool cut = lay_out_blocks(laid, FactsCache(project, patterns), true) != SongRoom::Fits;
    if (cut && !song_cut) notice("Song full: its end won't play");
    song_cut = cut;
    if (same_lanes(laid, song)) return;
    song = laid;
    send_song_soon();
}

void Context::song_mixer_mutes(bool playing) {
    song_muting = playing ? 1 : 0;
    song_muted_at = now;
    if (!project.owned || !project.song.blocks_on) return;
    const bool was = dirty; // the project is not changed by it
    const unsigned hand = project.scene % pattern_count;
    for (unsigned t = 0; t < track_count; ++t) {
        auto& track = project.tracks[t];
        if (!track.used()) continue;
        const bool on = !playing && scene_muted(track, hand);
        if (track.mix.mute == on) continue;
        track.mix.mute = on;
        send({Type::Mute, uint8_t(t), 0, 0, int16_t(on)});
    }
    dirty = was;
}

void Context::pick_block(int index) {
    auto& song = project.song;
    const unsigned count = song.block_count;
    const unsigned b = count ? unsigned(std::clamp(index, 0, int(count) - 1)) : 0;
    ui.song_block = uint16_t(b);
    ui.song_cursor = uint16_t(block_start(song, b, FactsCache(project, patterns)));
    if (count && song.loop_block >= 0 && !song.block_looped(b)) { // the loop slides with the pick, its number of blocks kept
        loop_follow(song, b);
        lay_song();
    }
}

// After an undo or redo: the pick where it was, unless the song as it came back loops blocks it is not in; then the
// loop's first (Found OS 0.10.21: the loop as it came back stays where it is, not slid to the pick).
void Context::pick_back_on_loop() {
    const auto& song = project.song;
    pick_block(song.loop_block >= 0 && !song.block_looped(ui.song_block) ? song.loop_block : int(ui.song_block));
}

void Context::set_block_sequence(unsigned n) {
    if (!editable(*this)) return;
    n %= pattern_count;
    auto& song = project.song;
    const auto before = std::make_unique<Song>(song);
    if (!song.block_count) { // an empty song: its first block
        SongBlock block;
        block.sequence = uint8_t(n);
        insert_at(song, 0, block);
        ui.song_block = 0;
    } else {
        auto& block = song.blocks[picked(*this)];
        if (block.sequence == n) return;
        block.sequence = uint8_t(n);
    }
    if (settle(*this, *before)) pick_block(ui.song_block);
}

void Context::set_block_repeats(int repeats) {
    auto& song = project.song;
    if (!song.block_count || !editable(*this)) return;
    const auto before = std::make_unique<Song>(song);
    auto& block = song.blocks[picked(*this)];
    const uint16_t value = uint16_t(std::clamp<int>(repeats, 1, int(block_repeats_most))); // a block saved over x10: x10 at the first turn
    if (block.repeats == value) return;
    block.repeats = value;
    if (settle(*this, *before)) pick_block(ui.song_block);
}

void Context::insert_block() {
    if (!editable(*this)) return;
    auto& song = project.song;
    if (song.block_count >= song_blocks) { notice("Song: 128 blocks at most"); return; }
    const auto before = std::make_unique<Song>(song);
    SongBlock block; // the picked block's sequence, played once; an empty song's first: the sequence in hand
    block.sequence = uint8_t(song.block_count ? song.blocks[picked(*this)].sequence : project.scene % pattern_count);
    const unsigned at = song.block_count ? picked(*this) + 1 : 0;
    insert_at(song, at, block);
    fx_block_in(song, at);   // the FX of the blocks after it move on with them
    loop_block_in(song, at); // one put in inside the loop joins it
    ui.song_block = uint16_t(at);
    if (settle(*this, *before)) pick_block(int(at));
}

void Context::move_block() {
    if (song_carried) { put_block_down(); return; }
    if (!editable(*this)) return;
    if (project.song.block_count < 2) { notice("MOVE: add a second block first"); return; }
    close_gesture();
    song_carried = std::make_unique<Song>(project.song);
    ui.song_moving = true;
}

void Context::move_block_by(int way) {
    auto& song = project.song;
    if (!song_carried || !way || song.block_count < 2) return;
    const int at = int(picked(*this)), to = std::clamp(at + way, 0, int(song.block_count) - 1);
    if (to == at) return;
    const auto before = std::make_unique<Song>(song);
    const SongBlock carried = song.blocks[size_t(at)];
    if (to > at) for (int k = at; k < to; ++k) song.blocks[size_t(k)] = song.blocks[size_t(k + 1)];
    else for (int k = at; k > to; --k) song.blocks[size_t(k)] = song.blocks[size_t(k - 1)];
    song.blocks[size_t(to)] = carried;
    fx_block_moved(song, unsigned(at), unsigned(to)); // its FX go with it (pick_block() slides the loop to keep it in)
    ui.song_block = uint16_t(to);
    if (settle(*this, *before)) pick_block(to);
    else ui.song_block = uint16_t(at);
}

void Context::put_block_down() {
    ui.song_moving = false;
    if (!song_carried) return;
    auto before = std::move(song_carried);
    if (same_blocks(*before, project.song)) return; // put down where it was: nothing to undo
    Edit edit;
    edit.what = "Move block";
    edit.track = ui.track;
    edit.song_before = std::move(before);
    edit.song_after = std::make_unique<Song>(project.song);
    edits.push(std::move(edit));
    dirty = true;
}

void Context::copy_block() {
    if (!editable(*this)) return;
    auto& song = project.song;
    if (!song.block_count) { notice("COPY: add a block first"); return; }
    if (ui.recording) { notice("Copy: not in a take"); return; }
    if (song.block_count >= song_blocks) { notice("Song: 128 blocks at most"); return; }
    if (song_carried) put_block_down();
    const unsigned b = picked(*this), from = song.blocks[b].sequence % pattern_count;
    // The first empty sequence: nothing in it, no name, tempo, key or color of its own, and on no block of the song.
    int to = -1;
    for (unsigned n = 0; n < pattern_count && to < 0; ++n) {
        if (n == from || sequence_used(project, patterns, n)) continue;
        bool in_song = false;
        for (unsigned k = 0; k < song.block_count && !in_song; ++k) in_song = song.blocks[k].sequence % pattern_count == n;
        if (!in_song) to = int(n);
    }
    if (to < 0) { notice("No empty sequence to copy into"); return; }
    if (song.block_fx_count + fx_on_block(song, b) > song.block_fx.size()) { notice("COPY: no room for its FX"); return; }
    SongBlock block; // a block of the copy after the picked one, with its repeats
    block.sequence = uint8_t(to);
    block.repeats = song.blocks[b].repeats;
    { // its room first, the copy laid out as the one it copies (the same length, tracks and tempo)
        auto trial = std::make_unique<Song>(song);
        SongBlock same = block;
        same.sequence = uint8_t(from);
        insert_at(*trial, b + 1, same);
        if (lay_out_blocks(*trial, FactsCache(project, patterns)) != SongRoom::Fits) { notice("Song is full"); return; }
    }
    close_gesture();
    Edit edit;
    edit.what = "Copy SEQ " + std::to_string(from + 1);
    edit.song_before = std::make_unique<Song>(song);
    copy_scene_into(from, unsigned(to), edit); // as Sequences' COPY: every track's pattern, its name, tempo, key, color, mutes
    insert_at(song, b + 1, block);
    fx_block_in(song, b + 1);
    fx_block_copied(song, b, b + 1); // its punch-in FX copied onto the new block (Claude's call of 2026-12-02); room checked above
    loop_block_in(song, b + 1);
    ui.song_block = uint16_t(b + 1);
    lay_song();
    pick_block(int(b + 1));
    edit.song_after = std::make_unique<Song>(song);
    edits.push(std::move(edit));
    dirty = true;
    notice("Copied to SEQ " + std::to_string(to + 1));
}

void Context::erase_block() {
    if (!editable(*this)) return;
    auto& song = project.song;
    if (!song.block_count) { notice("Song is empty"); return; }
    if (song_carried) put_block_down();
    const auto before = std::make_unique<Song>(song);
    const unsigned b = picked(*this);
    const bool alone = !loop_block_out(song, b); // the loop's only block: the loop moves to the one picked next
    for (unsigned k = b + 1; k < song.block_count; ++k) song.blocks[k - 1] = song.blocks[k];
    --song.block_count;
    song.blocks[song.block_count] = SongBlock {};
    fx_block_out(song, b); // its punch-in FX go with it (Claude's call of 2026-12-02)
    const unsigned now_picked = song.block_count ? std::min(b, unsigned(song.block_count) - 1) : 0;
    if (!song.block_count) song.loop_block = -1;
    else if (alone) { song.loop_block = int16_t(now_picked); song.loop_blocks = 1; } // as 0.10.10's loop followed the pick
    ui.song_block = uint16_t(now_picked);
    if (settle(*this, *before)) pick_block(int(now_picked));
}

void Context::toggle_block_loop() {
    auto& song = project.song;
    if (!editable(*this)) return;
    if (!song.block_count) { notice("Loop: add a block first"); return; }
    song.loop_block = song.loop_block >= 0 ? int16_t(-1) : int16_t(picked(*this));
    song.loop_blocks = 1;
    lay_song();
    dirty = true;
    if (song.loop_block < 0) { notice("Loop off"); return; }
    notice("Loop bars " + std::to_string(song.loop_start + 1) + "-" + std::to_string(song.loop_end));
}

// Found OS 0.10.21 (Worn PK, 2026-12-06): LOOP held and the encoder turned, the loop stretched from the picked block over
// the next blocks (right) or the previous ones (left), a block a detent (model/song_blocks.h loop_stretch()). Letting go
// of LOOP keeps it (shell/looper_jobs.cpp: the turn makes the hold a grip, so the release toggles nothing).
void Context::stretch_block_loop(int way) {
    auto& song = project.song;
    if (!way || !editable(*this)) return;
    if (!song.block_count) { notice("Loop: add a block first"); return; }
    loop_stretch(song, picked(*this), way);
    lay_song();
    dirty = true;
    notice("Loop bars " + std::to_string(song.loop_start + 1) + "-" + std::to_string(song.loop_end));
}

// Found OS 0.10.21 (Worn PK, 2026-12-06, the mockup's question 5: "that approach works for me. then the user can copy the
// sequence with the mutes as they arrange in song mode"): MUTE held on Song, pad t mutes or unmutes track t in the picked
// block's sequence, as the old MPC kept mutes in the sequence, so every block of that sequence plays it so; one undo. The
// sequence in hand's mutes are the mixer's while the song is stopped (Context::launch_scene), so they follow.
void Context::mute_block_track(unsigned t) {
    t %= track_count;
    auto& song = project.song;
    if (!song.blocks_on || !song.block_count) { notice("MUTE: add a block first"); return; }
    auto& track = project.tracks[t];
    if (!track.used()) { notice("Track " + std::to_string(t + 1) + " is empty"); return; }
    const unsigned n = song.blocks[picked(*this)].sequence % pattern_count;
    const bool on = !scene_muted(track, n);
    close_gesture();
    Edit edit;
    edit.what = std::string(on ? "Mute" : "Unmute") + " T" + std::to_string(t + 1) + " in SEQ " + std::to_string(n + 1);
    edit.track = uint8_t(t);
    edit.scene_before = std::make_unique<SceneState>(scene_state_of(n));
    set_scene_muted(track, n, on);
    edit.scene_after = std::make_unique<SceneState>(scene_state_of(n));
    edits.push(std::move(edit));
    scene_mutes_to_mixer(n);
    lay_song(); // every block of the sequence: its lanes muted there (heard at once while the song plays)
    dirty = true;
    notice("SEQ " + std::to_string(n + 1) + ": T" + std::to_string(t + 1) + (on ? " muted" : " unmuted") + " everywhere");
}

} // namespace melodee
