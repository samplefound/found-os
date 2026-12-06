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

// A song of blocks to edit: a project too big to convert keeps its song as it came, and nothing here edits it.
bool editable(Context& c) {
    if (!c.project.owned) { c.notice("Song: opened as it was"); return false; }
    c.project.song.blocks_on = true;
    return true;
}

unsigned picked(const Context& c) {
    const unsigned count = c.project.song.block_count;
    return count ? std::min<unsigned>(c.ui.song_block, count - 1) : 0;
}

bool same_blocks(const Song& a, const Song& b) {
    return a.block_count == b.block_count && a.loop_block == b.loop_block
        && !std::memcmp(a.blocks.data(), b.blocks.data(), sizeof(SongBlock) * a.block_count);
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
    if (count && song.loop_block >= 0 && song.loop_block != int(b)) { // the loop follows the pick
        song.loop_block = int16_t(b);
        lay_song();
    }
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
    const uint16_t value = uint16_t(std::clamp<int>(repeats, 1, int(block_repeats_most)));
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
    ui.song_block = uint16_t(at);
    if (song.loop_block >= int(at)) ++song.loop_block;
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
    if (song.loop_block >= 0) song.loop_block = int16_t(to); // it loops the picked block, which it carries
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
    if (song.loop_block >= int(b + 1)) ++song.loop_block;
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
    const bool looping = song.loop_block >= 0;
    for (unsigned k = b + 1; k < song.block_count; ++k) song.blocks[k - 1] = song.blocks[k];
    --song.block_count;
    song.blocks[song.block_count] = SongBlock {};
    const unsigned now_picked = song.block_count ? std::min(b, unsigned(song.block_count) - 1) : 0;
    song.loop_block = looping && song.block_count ? int16_t(now_picked) : int16_t(-1); // it follows the pick
    ui.song_block = uint16_t(now_picked);
    if (settle(*this, *before)) pick_block(int(now_picked));
}

void Context::toggle_block_loop() {
    auto& song = project.song;
    if (!editable(*this)) return;
    if (!song.block_count) { notice("Loop: add a block first"); return; }
    song.loop_block = song.loop_block >= 0 ? int16_t(-1) : int16_t(picked(*this));
    lay_song();
    dirty = true;
    if (song.loop_block < 0) { notice("Loop off"); return; }
    notice("Loop bars " + std::to_string(song.loop_start + 1) + "-" + std::to_string(song.loop_end));
}

} // namespace melodee
