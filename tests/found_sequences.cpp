// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10, Stage 1: a sequence owns its notes (core model/sequence_columns.h). An older project converts as it
// opens: made-up projects of every kind the conversion meets (sequences keeping another number's pattern, one pattern
// kept by two, a track kept off or left to play on, patterns no sequence keeps on several tracks, mixed lengths, BPM
// per pattern, song clips, chains, follow actions, mutes, Generate's printed marks, a groove's source, a frozen track),
// each checked: every note of every pattern that had any is in a sequence at the same tick of its pass, every pass
// written out; the song plays the same notes bar by bar; one length a sequence; saved, read and saved again the same
// bytes; read as an older build reads its links (columns) the same notes in every sequence; and one that 128 sequences
// cannot hold, opened as it was. Run by tests/test_found.py.
#include "melodee/engine/engine_info.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

using namespace melodee;

namespace {
int checks = 0, failed = 0;
void check(bool ok, const std::string& what) {
    ++checks;
    if (!ok) { ++failed; std::printf("FAILED: %s\n", what.c_str()); }
}

constexpr uint32_t bar = 4 * ticks_per_quarter;

void note(Pattern& p, uint32_t tick, uint8_t key, uint8_t velocity = 100) {
    Event e;
    e.tick = tick; e.key = key; e.velocity = velocity; e.length = sixteenth_ticks;
    p.add(e);
}

std::vector<uint8_t> without(const std::vector<uint8_t>& file, const char* tag) {
    std::vector<uint8_t> out(file.begin(), file.begin() + 8);
    for (size_t at = 8; at + 8 <= file.size();) {
        size_t size = size_t(file[at + 4]) | size_t(file[at + 5]) << 8 | size_t(file[at + 6]) << 16 | size_t(file[at + 7]) << 24;
        if (std::memcmp(file.data() + at, tag, 4) != 0) out.insert(out.end(), file.begin() + long(at), file.begin() + long(at + 8 + size));
        at += 8 + size;
    }
    return out;
}
// The first section two files differ in ("" none), to say where.
std::string differs(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    size_t at = 8;
    while (at + 8 <= a.size() && at + 8 <= b.size()) {
        size_t size = size_t(a[at + 4]) | size_t(a[at + 5]) << 8 | size_t(a[at + 6]) << 16 | size_t(a[at + 7]) << 24;
        if (std::memcmp(a.data() + at, b.data() + at, std::min(8 + size, std::min(a.size(), b.size()) - at))) return std::string(reinterpret_cast<const char*>(a.data() + at), 4);
        at += 8 + size;
    }
    return a.size() == b.size() ? "" : "the end";
}
bool has(const std::vector<uint8_t>& file, const char* tag) {
    for (size_t at = 8; at + 8 <= file.size();) {
        size_t size = size_t(file[at + 4]) | size_t(file[at + 5]) << 8 | size_t(file[at + 6]) << 16 | size_t(file[at + 7]) << 24;
        if (std::memcmp(file.data() + at, tag, 4) == 0) return true;
        at += 8 + size;
    }
    return false;
}

// What track t plays in song bar b, as the engine does: the clip there, its pattern from the clip's first bar round
// and round (inside its length), muted clips silent. Each note as (tick in the bar, key, velocity).
using Heard = std::vector<std::tuple<uint32_t, unsigned, unsigned>>;
Heard heard(const Project& project, const PatternBank& bank, unsigned t, unsigned b) {
    Heard out;
    const int c = project.song.clip_at(t, b);
    if (c < 0 || project.song.clips[size_t(c)].muted) return out;
    const auto& clip = project.song.clips[size_t(c)];
    const auto& p = bank.at[t][clip.pattern];
    const uint32_t length = std::max<uint32_t>(p.length, 1);
    for (uint32_t y = (b - clip.bar) * bar; y < (b - clip.bar + 1) * bar; ++y)
        for (size_t n = p.lower(y % length); n < p.events.size() && p.events[n].tick == y % length; ++n)
            out.push_back({y % bar, p.events[n].key, p.events[n].velocity});
    return out;
}

// Every note of `old` in `now` at the same tick of every pass of the old one's length (the first pass included).
bool written_out(const Pattern& old, const Pattern& now) {
    const uint32_t length = std::max<uint32_t>(old.length, 1);
    if (now.length < old.length || now.length % bar) return false;
    for (const auto& e : old.events) {
        if (e.tick >= old.length) continue;
        if (old.own_lane(e.key)) { bool found = false; for (const auto& n : now.events) found |= n == e; if (!found) return false; continue; }
        for (uint32_t base = 0; base + e.tick < now.length; base += length) {
            bool found = false;
            for (const auto& n : now.events) found |= n.tick == base + e.tick && n.key == e.key && n.velocity == e.velocity;
            if (!found) return false;
        }
    }
    for (const auto& m : old.motion) {
        if (m.tick >= old.length) continue;
        bool found = false;
        for (const auto& n : now.motion) found |= n.tick == m.tick && n.param == m.param && n.value == m.value;
        if (!found) return false;
    }
    return true;
}

// The made-up project, as Found OS 0.9.3 saved it: links, chains, BPM per pattern, a song, mutes, a frozen track.
void older_project(Project& p, PatternBank& b, PrintTable& prints) {
    p = Project {};
    b.clear();
    for (unsigned t = 0; t < 3; ++t) { load_sound(p.tracks[t], EngineKind::Sampler, 0); p.tracks[t].set_name(("T" + std::to_string(t + 1)).c_str()); }
    p.tempo = 1200; p.root = 9; p.scale = 1;
    // Patterns. Track 1 (index 0): P1 a bar, P2 two bars (a follow action), P10 two bars, P13 a bar (the song's and a chain's).
    b.at[0][0].length = bar; note(b.at[0][0], 0, 36); note(b.at[0][0], 192, 38);
    b.at[0][1].length = 2 * bar; note(b.at[0][1], 0, 40); note(b.at[0][1], bar + 96, 41); b.at[0][1].follow.action = 1;
    b.at[0][9].length = 2 * bar; note(b.at[0][9], 30, 42);
    b.at[0][12].length = bar; note(b.at[0][12], 0, 43);
    // Track 2: P1 two bars, P5 a bar (its groove from track 3's P3), P10 a bar; P16 empty, in the song.
    b.at[1][0].length = 2 * bar; note(b.at[1][0], 0, 50); note(b.at[1][0], 96, 51); note(b.at[1][0], 400, 52);
    b.at[1][4].length = bar; note(b.at[1][4], 48, 53); b.at[1][4].feel.groove_from = groove_source(2, 2);
    b.at[1][4].feel.groove_offsets = {1}; b.at[1][4].feel.groove_levels = {100};
    b.at[1][9].length = bar; note(b.at[1][9], 20, 54);
    // Track 3: P1 a bar (no sequence keeps it: SEQ 1 keeps track 3 off), P3 three beats, P6 a bar, P8 Motion only.
    b.at[2][0].length = bar; note(b.at[2][0], 0, 60);
    b.at[2][2].length = 3 * ticks_per_quarter; note(b.at[2][2], 0, 61); note(b.at[2][2], 96, 62); note(b.at[2][2], 192, 63, 90);
    b.at[2][5].length = bar; note(b.at[2][5], 10, 64);
    b.at[2][7].length = bar; { MotionPoint m; m.tick = 24; m.param = 3; m.value = 77; b.at[2][7].write_motion(m); }
    // Track 4, no sound: P7 a bar of notes (as a synth Melodee no longer has left them).
    b.at[3][6].length = bar; note(b.at[3][6], 0, 70);
    // SEQ 1 "Intro": P1, P1, off; track 2 muted in it. SEQ 2: P2, P5 (another number), P3 (three beats): two bars.
    // SEQ 3: P2 again (kept by two), track 2 left to play on (saved muted), P3; BPM per pattern 90.5 on P3. SEQ 4 a name.
    p.scenes[0].set_name("Intro");
    p.tracks[0].in_scene[0] = 1; p.tracks[1].in_scene[0] = 1; p.tracks[2].in_scene[0] = scene_off;
    set_scene_muted(p.tracks[1], 0, true);
    p.tracks[0].in_scene[1] = 2; p.tracks[1].in_scene[1] = 5; p.tracks[2].in_scene[1] = 3;
    p.tracks[0].in_scene[2] = 2; p.tracks[2].in_scene[2] = 3;
    p.tracks[1].mix.mute = true;
    p.seq_tempo = true; p.pattern_tempo[2] = 905;
    p.scenes[3].set_name("Break");
    p.scenes[1].colour = 4;
    p.scene = 1;
    // A chain, Generate's printed mark on track 1's P2, a frozen track 1.
    p.tracks[0].chain[0] = 0; p.tracks[0].chain[1] = 12; p.tracks[0].chain_count = 2;
    p.tracks[0].generate.printed.set(1);
    prints = PrintTable {};
    prints.freeze[0].state = FreezeState::Frozen;
    prints.freeze[0].set(1, true);
    // The song: track 1's P2 for 4 bars, track 3's three beats for 4 (a pattern that no sequence's length plays
    // exactly), track 2's P5 and track 1's P13 for 2, track 2's empty P16 and track 1's P1 muted.
    p.song.place({0, 1, 0, 4, false});
    p.song.place({2, 2, 0, 4, false});
    p.song.place({1, 4, 4, 2, false});
    p.song.place({0, 12, 4, 2, false});
    p.song.place({1, 15, 6, 1, false});
    p.song.place({0, 0, 6, 1, true});
    p.owned = false; // as an older build writes it: links as they are, no HOME
}
} // namespace

int main() {
    auto old = std::make_unique<Project>();
    auto old_bank = std::make_unique<PatternBank>();
    PrintTable old_prints;
    older_project(*old, *old_bank, old_prints);
    const auto file = save_project(*old, *old_bank, nullptr, &old_prints);
    check(!has(file, "HOME") && has(file, "SEQL"), "the made-up file is an older build's (no HOME)");
    if (const char* dir = std::getenv("FOUND_SEQUENCES_FILES")) // the made-up file, for another build's tools to read (older.mldp)
        std::ofstream(std::string(dir) + "/older.mldp", std::ios::binary).write(reinterpret_cast<const char*>(file.data()), std::streamsize(file.size()));

    auto now = std::make_unique<Project>();
    auto bank = std::make_unique<PatternBank>();
    PrintTable prints;
    SequenceOpen r;
    check(load_project(file, *now, *bank, nullptr, nullptr, &prints, &r).empty(), "the older file opens");
    check(r.older && r.converted && !r.refused && !r.columns && now->owned, "converted");
    check(r.orphans == 6 && r.song_own == 1 && r.song_inexact == 0 && r.chains && r.follows && r.freeze_off,
          "6 sequences for patterns no sequence kept, 1 for the song, chains and follow actions dropped, frozen track unfrozen (" +
              std::to_string(r.orphans) + ", " + std::to_string(r.song_own) + ")");

    // Every note of every pattern that held anything, in a sequence, at the same tick of every pass.
    for (unsigned t = 0; t < track_count; ++t)
        for (unsigned p = 0; p < pattern_count; ++p) {
            const auto& was = old_bank->at[t][p];
            if (!pattern_holds(was)) continue;
            const int m = r.moved_to[t][p];
            check(m >= 0 && written_out(was, bank->at[t][unsigned(m)]),
                  "track " + std::to_string(t + 1) + " P" + std::to_string(p + 1) + " in SEQ " + std::to_string(m + 1) + ", every pass");
        }
    // Where they went: kept ones at their sequence's number, the same pattern in both that kept it, orphans at their
    // own number when free (P1 of track 3 at the first free one, SEQ 1 being Intro), the song's own after them.
    check(written_out(old_bank->at[0][1], bank->at[0][1]) && written_out(old_bank->at[0][1], bank->at[0][2]), "P2 of track 1 in SEQ 2 and SEQ 3");
    check(written_out(old_bank->at[1][4], bank->at[1][1]) && bank->at[1][1].events.size() == 2, "track 2's P5 in SEQ 2, written out to its 2 bars");
    check(written_out(old_bank->at[1][0], bank->at[1][2]) && bank->at[1][2].length == 2 * bar,
          "left to play on in SEQ 3: track 2's P1, the pattern it was on when saved, as launching SEQ 3 left it");
    check(bank->at[2][0].empty(), "kept off: empty in the sequence");
    bool name_only_empty = true;
    for (unsigned t = 0; t < track_count; ++t) name_only_empty &= !pattern_holds(bank->at[t][3]);
    check(name_only_empty && std::string(now->scenes[3].name) == "Break" && bank->at[0][3].length == 4 * bar && !bank->at[0][3].free,
          "a sequence that kept only a name (Break), with no loose pattern of its number: empty, a blank one's 4 bars");
    check(r.moved_to[2][5] == 5 && r.moved_to[3][6] == 6 && r.moved_to[2][7] == 7 && r.moved_to[0][9] == 9 && r.moved_to[1][9] == 9 && r.moved_to[0][12] == 12,
          "orphans at their own numbers");
    check(r.moved_to[2][0] == 4 && std::string(now->scenes[4].name) == "From P1", "track 3's P1 at the first free number (SEQ 5), From P1");
    check(std::string(now->scenes[9].name) == "From P10" && std::string(now->scenes[6].name) == "From P7", "orphans named for their pattern");
    check(std::string(now->scenes[8].name) == "Song P3" && bank->at[2][8].length == 3 * bar && bank->at[2][8].events.size() == 12,
          "the song's three beats: a sequence of its own, 3 bars of 4 passes (" + std::to_string(bank->at[2][8].length) + ")");
    // One length a sequence, whole bars, every track; mixed lengths written out to the longest.
    for (unsigned n = 0; n < pattern_count; ++n) {
        if (!sequence_used(*now, *bank, n)) continue;
        bool even = true;
        for (unsigned t = 0; t < track_count; ++t) even &= bank->at[t][n].length == bank->at[0][n].length;
        check(even && bank->at[0][n].length % bar == 0, "SEQ " + std::to_string(n + 1) + ": one length, whole bars");
    }
    check(bank->at[0][1].length == 2 * bar && bank->at[2][1].length == 2 * bar && bank->at[2][1].events.size() == 8,
          "SEQ 2's three beats written out to 2 bars, the last pass cut (" + std::to_string(bank->at[2][1].events.size()) + " notes)");
    check(bank->at[0][9].length == 2 * bar && bank->at[1][9].events.size() == 2, "From P10: two bars, track 2's bar twice");
    // Scenes: names, colors, tempos (own, else BPM per pattern's lead, else the file's), keys the project's, home the file's.
    check(std::string(now->scenes[0].name) == "Intro" && now->scenes[0].tempo == 1200 && std::string(now->scenes[3].name) == "Break",
          "names kept, the file's tempo where none of its own");
    // (SEQ 2 and SEQ 3 both launched track 3's P3 last, so both played at its 90.5 BPM; SEQ 1 kept track 3 off.)
    check(now->scenes[2].tempo == 905 && now->scenes[1].tempo == 905 && now->scenes[1].colour == 4, "SEQ 2 and 3 at their lead's BPM per pattern, colour kept");
    check(now->home_tempo == 1200 && now->home_root == 9 && now->home_scale == 1 && !now->seq_tempo && now->scenes[2].root == scene_home,
          "home tempo, key and scale the file's; BPM per pattern off; keys the project's");
    check(now->scene == 1 && now->tempo == 905, "the sequence in hand stays, its tempo live");
    // Mutes: kept as they were; a track left to play on keeps its saved mute.
    check(scene_muted(now->tracks[1], 0) && !scene_muted(now->tracks[0], 0) && scene_muted(now->tracks[1], 2) && !scene_muted(now->tracks[0], 1),
          "mutes kept, a track left to play on as saved");
    // Generate's mark and the groove's source follow their pattern; links, off, chains and follow actions gone.
    check(now->tracks[0].generate.printed.test(1) && now->tracks[0].generate.printed.test(2) && !now->tracks[0].generate.printed.test(0),
          "Generate's printed mark on both copies of P2");
    check(bank->at[1][1].feel.groove_from == groove_source(2, 1), "a groove's source at its pattern's new number");
    bool clean = true;
    for (const auto& t : now->tracks) for (auto v : t.in_scene) clean &= v == 0;
    for (unsigned m = 0; m < pattern_count; ++m) for (unsigned t = 0; t < track_count; ++t) clean &= !bank->at[t][m].follow.on();
    check(clean && now->tracks[0].chain_count == 0 && !now->tracks[2].off, "no links, chains, follow actions or tracks off");
    check(!prints.freeze[0].frozen() && prints.records.empty(), "the frozen track unfrozen");

    // The song plays the same notes bar by bar.
    check(r.song_moved >= 2, "song clips pointed at new numbers (" + std::to_string(r.song_moved) + ")");
    const unsigned bars = std::max(old->song.length(), now->song.length());
    for (unsigned t = 0; t < track_count; ++t)
        for (unsigned b = 0; b < bars; ++b)
            check(heard(*old, *old_bank, t, b) == heard(*now, *bank, t, b), "song bar " + std::to_string(b + 1) + ", track " + std::to_string(t + 1));

    // Saved, read and saved again: the same bytes; no conversion the second time.
    const auto saved = save_project(*now, *bank, nullptr, &prints);
    check(has(saved, "HOME"), "saved with HOME");
    auto again = std::make_unique<Project>();
    auto again_bank = std::make_unique<PatternBank>();
    PrintTable again_prints;
    SequenceOpen r2;
    check(load_project(saved, *again, *again_bank, nullptr, nullptr, &again_prints, &r2).empty() && !r2.older && !r2.converted, "read back, as it is");
    check(save_project(*again, *again_bank, nullptr, &again_prints) == saved,
          "saved again: the same bytes (" + differs(saved, save_project(*again, *again_bank, nullptr, &again_prints)) + ")");
    // As an older build reads it: SEQL's links are columns, so each sequence is the same notes (stripped of HOME, it
    // reads as columns already, nothing moved).
    auto columns = std::make_unique<Project>();
    auto columns_bank = std::make_unique<PatternBank>();
    SequenceOpen r3;
    check(load_project(without(saved, "HOME"), *columns, *columns_bank, nullptr, nullptr, nullptr, &r3).empty() && r3.older && r3.columns,
          "its links read as columns");
    bool same = true;
    for (unsigned n = 0; n < pattern_count; ++n)
        for (unsigned t = 0; t < track_count; ++t)
            if (sequence_used(*now, *bank, n)) same &= columns_bank->at[t][n] == bank->at[t][n];
    check(same, "an older build's reading: the same notes in every sequence");

    // 128 sequences in use and a pattern none keeps: no room, so it opens as it was, written back as it came.
    {
        auto full = std::make_unique<Project>();
        auto full_bank = std::make_unique<PatternBank>();
        load_sound(full->tracks[0], EngineKind::Sampler, 0);
        for (unsigned n = 0; n < pattern_count; ++n) { full->scenes[n].colour = 1; full->tracks[0].in_scene[n] = uint8_t(n + 1); }
        full->tracks[0].in_scene[5] = 1; // SEQ 6 keeps P1 as well: P6 is kept by none
        note(full_bank->at[0][5], 0, 36);
        full->owned = false;
        const auto bytes = save_project(*full, *full_bank);
        auto opened = std::make_unique<Project>();
        auto opened_bank = std::make_unique<PatternBank>();
        SequenceOpen rr;
        check(load_project(bytes, *opened, *opened_bank, nullptr, nullptr, nullptr, &rr).empty() && rr.refused && rr.older && !opened->owned,
              "too many: refused, opened as it was");
        const auto back = save_project(*opened, *opened_bank);
        check(opened->tracks[0].in_scene[5] == 1 && opened_bank->at[0][5] == full_bank->at[0][5] && back == bytes &&
                  rr.notice().find("opened as it was") != std::string::npos,
              "its links and notes as they came, written back the same (" + differs(bytes, back) + ")");
    }
    // A track used after SEQ 1 kept the others, left to play on and saved off: launching SEQ 1 left it off, so it is
    // empty there and its notes get a sequence of their own.
    {
        auto p = std::make_unique<Project>();
        auto b = std::make_unique<PatternBank>();
        for (unsigned t = 0; t < 2; ++t) load_sound(p->tracks[t], EngineKind::Sampler, 0);
        b->at[0][0].length = bar; note(b->at[0][0], 0, 36);
        b->at[1][0].length = bar; note(b->at[1][0], 0, 37);
        p->tracks[0].in_scene[0] = 1;
        p->tracks[1].off = true;
        p->owned = false;
        auto o = std::make_unique<Project>();
        auto ob = std::make_unique<PatternBank>();
        SequenceOpen ro;
        check(load_project(save_project(*p, *b), *o, *ob, nullptr, nullptr, nullptr, &ro).empty() && ro.converted &&
                  written_out(b->at[0][0], ob->at[0][0]) && !pattern_holds(ob->at[1][0]) && ro.moved_to[1][0] == 1 &&
                  written_out(b->at[1][0], ob->at[1][1]),
              "left to play on while off: empty in SEQ 1, its notes in SEQ 2 (" + std::to_string(ro.moved_to[1][0]) + ")");
    }
    // No sequence kept a track: SEQ 1 a tempo alone over track 1's P1, SEQ 2 a tempo alone over nothing. Melodee read
    // a sequence without links as its own column, so SEQ 1 keeps P1 (no "From P1"), and SEQ 2 is a blank one's 4 bars.
    {
        auto p = std::make_unique<Project>();
        auto b = std::make_unique<PatternBank>();
        load_sound(p->tracks[0], EngineKind::Sampler, 0);
        b->at[0][0].length = bar; note(b->at[0][0], 0, 36); note(b->at[0][0], 192, 38);
        p->scenes[0].tempo = 930; p->scenes[1].tempo = 930;
        p->owned = false;
        auto o = std::make_unique<Project>();
        auto ob = std::make_unique<PatternBank>();
        SequenceOpen ro;
        check(load_project(save_project(*p, *b), *o, *ob, nullptr, nullptr, nullptr, &ro).empty() && ro.converted,
              "tempo alone: converted");
        check(ro.moved_to[0][0] == 0 && written_out(b->at[0][0], ob->at[0][0]) && o->scenes[0].tempo == 930 && ro.orphans == 0 &&
                  !o->scenes[0].name[0] && !sequence_used(*o, *ob, 2),
              "a sequence that kept a tempo alone takes the loose pattern of its number, its tempo kept, no new one (" +
                  std::to_string(ro.moved_to[0][0]) + ", " + std::to_string(ro.orphans) + ")");
        check(!pattern_holds(ob->at[0][1]) && ob->at[0][1].length == 4 * bar && !ob->at[0][1].free && ob->at[0][0].length == bar,
              "SEQ 2, a tempo over nothing: a blank one's 4 bars, not Free; SEQ 1 its pattern's one bar");
    }
    // A blank sequence: 4 bars at the home tempo, the project's key.
    {
        auto p = std::make_unique<Project>();
        auto b = std::make_unique<PatternBank>();
        p->home_tempo = 900;
        make_blank(*p, *b, 7);
        bool four = true;
        for (unsigned t = 0; t < track_count; ++t) four &= b->at[t][7].length == 4 * bar && !b->at[t][7].free;
        check(four && p->scenes[7].tempo == 900 && p->scenes[7].root == scene_home && !sequence_blank(*p, *b, 7) && sequence_blank(*p, *b, 8),
              "a blank sequence: 4 bars, the home tempo");
    }
    std::printf("found sequences: %d checks, %d failed\n", checks, failed);
    if (!failed) std::puts("sequences ok");
    return failed ? 1 : 0;
}
