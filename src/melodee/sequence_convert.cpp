// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --sequence-convert IN OUT: Found OS 0.10's conversion of a project an older build saved, run on the Mac before a
// build meets the card. IN is read twice: as its build kept it, and as opening it on 0.10 does (converted,
// model/sequence_columns.h). Then checked, described sequence by sequence before and after, and the converted project
// written to OUT, a new file (IN is never written; an OUT that exists is refused). The checks:
//   1. every pattern that held something sits whole in a sequence, at the same ticks on every pass of its old length;
//   2. every sequence the file kept plays on each track what launching it played: its kept pattern, nothing where it
//      kept the track off, and where it left the track to play on, what the track was on when saved;
//   3. the song plays the same notes, bar by bar, on every track;
//   3b. Found OS 0.10.10: the song read as blocks as the app opens it (model/song_blocks.h open_song_blocks()), moving no
//      note of any sequence: blocks that play what the clips played, bar by bar, or (its clips not reading as blocks) an
//      empty song, the file kept beside it as it was;
//   4. OUT reads back as a 0.10 project with the same patterns (and blocks).
// Exit 1 when a check fails.
#include "melodee/tools.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/model/song_blocks.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace melodee {
namespace {

unsigned failed = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failed; std::printf("  FAILED: %s\n", what.c_str()); }
}

std::string tempo_text(unsigned tenths) {
    char text[16];
    std::snprintf(text, sizeof(text), "%u.%u", tenths / 10, tenths % 10);
    return text;
}

// Notes heard in a pattern's one pass (inside its length).
unsigned notes_in(const Pattern& p) {
    unsigned n = 0;
    for (const auto& e : p.events) n += e.tick < p.length;
    return n;
}

// Every note and Motion point of `old` in `now` at the same tick of every pass of the old one's length (the first
// included); a kit lane of its own length just once, as it loops by itself.
bool written_out(const Pattern& old, const Pattern& now) {
    const uint32_t length = std::max<uint32_t>(old.length, 1);
    if (now.length < old.length) return false;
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

// What track t plays in song bar b: the clip there, its pattern from the clip's first bar round and round.
using Heard = std::vector<std::tuple<uint32_t, unsigned, unsigned>>;
Heard heard(const Project& project, const PatternBank& bank, unsigned t, unsigned b) {
    Heard out;
    const uint32_t bar = std::max(project.bar_ticks(), 1u);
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

// The pattern launching sequence n played on track t before: its kept one, none where it kept the track off, and
// where it left the track to play on, the one the track was on when saved (-1 when off). A sequence that kept no track
// (a name or tempo alone) counts as none here: it takes the loose patterns of its own number (`expected` below).
int played_before(const Project& project, unsigned t, unsigned n) {
    const auto& track = project.tracks[t];
    const int target = scene_target(track, n);
    if (target >= 0) return target;
    if (target == scene_stops || !scene_kept(project, n)) return -1;
    return track.off ? -1 : int(track.pattern % pattern_count);
}

} // namespace

int sequence_convert(const char* in_path, const char* out_path) {
    namespace fs = std::filesystem;
    std::error_code error;
    if (fs::exists(out_path, error)) { std::printf("Refused: %s exists (nothing is written over)\n", out_path); return 1; }
    std::ifstream in(in_path, std::ios::binary);
    const std::vector<uint8_t> bytes {std::istreambuf_iterator<char>(in), {}};
    if (bytes.empty()) { std::printf("Could not read %s\n", in_path); return 1; }

    auto old = std::make_unique<Project>();
    auto old_bank = std::make_unique<PatternBank>();
    SequenceOpen as_was;
    as_was.as_was = true;
    std::string problem = load_project(bytes, *old, *old_bank, nullptr, nullptr, nullptr, &as_was);
    if (!problem.empty()) { std::printf("%s: %s\n", in_path, problem.c_str()); return 1; }
    if (old->owned) { std::printf("%s is a Found OS 0.10 project already: nothing to convert\n", in_path); return 0; }

    auto now = std::make_unique<Project>();
    auto bank = std::make_unique<PatternBank>();
    std::array<std::vector<uint8_t>, max_plugins> states;
    PrintTable prints;
    SequenceOpen r;
    problem = load_project(bytes, *now, *bank, nullptr, &states, &prints, &r);
    if (!problem.empty()) { std::printf("%s: %s\n", in_path, problem.c_str()); return 1; }

    const uint32_t bar = std::max(old->bar_ticks(), 1u);
    std::printf("%s\n", fs::path(in_path).filename().string().c_str());
    std::printf("BEFORE, as its build kept it: tempo %s, %s\n", tempo_text(old->tempo).c_str(),
                old->seq_tempo ? "BPM per pattern on" : "BPM per pattern off");
    std::array<bool, pattern_count> kept {};
    unsigned plays_on_with_notes = 0, conditions = 0, audio = 0, chains = 0, follows = 0;
    for (unsigned n = 0; n < pattern_count; ++n) {
        kept[n] = !old->scenes[n].plain() || scene_kept(*old, n);
        if (!kept[n]) continue;
        std::string line = "  SEQ " + std::to_string(n + 1) + " \"" + old->scenes[n].name + "\"";
        if (old->scenes[n].tempo) line += " " + tempo_text(old->scenes[n].tempo);
        line += scene_kept(*old, n) ? ":" : ": no track kept; takes its number's loose patterns";
        for (unsigned t = 0; t < track_count && scene_kept(*old, n); ++t) {
            const auto& track = old->tracks[t];
            if (!track.used()) continue;
            const int target = scene_target(track, n);
            line += " T" + std::to_string(t + 1) + " ";
            if (target >= 0) {
                const auto& p = old_bank->at[t][unsigned(target)];
                line += "P" + std::to_string(target + 1) + "(" + std::to_string(notes_in(p)) + ")";
            } else if (target == scene_stops) {
                line += "off";
            } else {
                const int q = played_before(*old, t, n);
                line += "on" + (q >= 0 ? "(P" + std::to_string(q + 1) + ")" : std::string("(off)"));
                if (q >= 0 && pattern_holds(old_bank->at[t][unsigned(q)])) ++plays_on_with_notes;
            }
        }
        std::printf("%s\n", line.c_str());
    }
    std::string loose;
    for (unsigned t = 0; t < track_count; ++t) {
        chains += old->tracks[t].chain_count != 0;
        for (unsigned p = 0; p < pattern_count; ++p) {
            const auto& pat = old_bank->at[t][p];
            if (!pattern_holds(pat)) continue;
            follows += pat.follow.on();
            audio += pat.audio.used();
            for (const auto& e : pat.events) if (e.tick < pat.length && e.condition != trig_always) { ++conditions; break; }
            bool played = false;
            for (unsigned n = 0; n < pattern_count && !played; ++n) played = kept[n] && played_before(*old, t, n) == int(p);
            if (!played) loose += " T" + std::to_string(t + 1) + " P" + std::to_string(p + 1) + "(" + std::to_string(notes_in(pat)) + ")";
        }
    }
    std::printf("  Patterns no sequence plays:%s\n", loose.empty() ? " none" : loose.c_str());
    std::printf("  Song clips %u; tracks left to play on with notes %u; chains %u; follow actions %u; trig conditions %u; audio takes %u\n",
                unsigned(old->song.count), plays_on_with_notes, chains, follows, conditions, audio);

    std::printf("AFTER, as 0.10 opens it: %s\n", r.refused ? "REFUSED, opened as it was" : r.columns ? "plain columns already" : r.notice().c_str());
    std::printf("  home tempo %s; copied %u, written out %u, new for loose patterns %u, new for song clips %u, song clips moved %u, inexact %u, dropped %u; notes hidden past an end %u, no room %u; frozen tracks unfrozen: %s\n",
                tempo_text(now->home_tempo).c_str(), r.copied, r.written, r.orphans, r.song_own, r.song_moved, r.song_inexact, r.song_dropped,
                r.hidden, r.dropped, r.freeze_off ? "yes" : "no");
    for (unsigned m = 0; m < pattern_count; ++m) {
        if (!sequence_used(*now, *bank, m)) continue;
        const auto& s = now->scenes[m];
        std::string line = "  SEQ " + std::to_string(m + 1) + " \"" + s.name + "\" " + std::to_string(sequence_ticks(*bank, m) / bar) +
                           " bars " + tempo_text(s.tempo) + ":";
        unsigned total = 0;
        for (unsigned t = 0; t < track_count; ++t) {
            const unsigned n = notes_in(bank->at[t][m]);
            total += n;
            if (n) line += " T" + std::to_string(t + 1) + " " + std::to_string(n);
            if (scene_muted(now->tracks[t], m)) line += " (T" + std::to_string(t + 1) + " muted)";
        }
        std::printf("%s; %u notes\n", line.c_str(), total);
    }
    if (r.refused) return 0;

    std::printf("CHECKS\n");
    // 1. Nothing lost.
    for (unsigned t = 0; t < track_count; ++t)
        for (unsigned p = 0; p < pattern_count; ++p) {
            const auto& was = old_bank->at[t][p];
            if (!pattern_holds(was)) continue;
            const int m = r.moved_to[t][p];
            check(m >= 0 && written_out(was, bank->at[t][unsigned(m)]),
                  "track " + std::to_string(t + 1) + " P" + std::to_string(p + 1) + " whole in a sequence");
        }
    // 2. Each sequence the file kept plays what launching it played; one that kept no track, the loose pattern of its
    // own number (one no sequence that kept tracks plays), as Melodee read a sequence without links.
    auto loose_at = [&](unsigned t, unsigned p) {
        if (!pattern_holds(old_bank->at[t][p])) return false;
        for (unsigned n = 0; n < pattern_count; ++n) if (kept[n] && played_before(*old, t, n) == int(p)) return false;
        return true;
    };
    for (unsigned n = 0; n < pattern_count; ++n) {
        if (!kept[n]) continue;
        for (unsigned t = 0; t < track_count; ++t) {
            if (!old->tracks[t].used()) continue;
            const int q = scene_kept(*old, n) ? played_before(*old, t, n) : loose_at(t, n) ? int(n) : -1;
            const auto& got = bank->at[t][n];
            if (q >= 0 && pattern_holds(old_bank->at[t][unsigned(q)]))
                check(written_out(old_bank->at[t][unsigned(q)], got), "SEQ " + std::to_string(n + 1) + " track " + std::to_string(t + 1) + " plays P" + std::to_string(q + 1));
            else
                check(!pattern_holds(got), "SEQ " + std::to_string(n + 1) + " track " + std::to_string(t + 1) + " silent, as it was");
        }
    }
    // 3. The song, bar by bar.
    unsigned song_bars = 0;
    for (unsigned c = 0; c < old->song.count; ++c) song_bars = std::max(song_bars, unsigned(old->song.clips[c].bar + old->song.clips[c].bars));
    for (unsigned b = 0; b < song_bars; ++b)
        for (unsigned t = 0; t < track_count; ++t)
            if (heard(*old, *old_bank, t, b) != heard(*now, *bank, t, b))
                check(false, "song bar " + std::to_string(b + 1) + " track " + std::to_string(t + 1) + " plays as it did");
    // 3b. Found OS 0.10.10: the song as blocks, as the app opens it; no note of any sequence moves.
    {
        auto before = std::make_unique<PatternBank>(*bank);
        const auto lanes = std::make_unique<Song>(now->song);
        open_song_blocks(*now, *bank, r);
        bool notes = true;
        for (unsigned t = 0; t < track_count; ++t)
            for (unsigned m = 0; m < pattern_count; ++m) notes = notes && before->at[t][m] == bank->at[t][m];
        check(notes, "the song read as blocks: no note of any sequence moved");
        if (r.song_cleared) {
            std::printf("SONG, Found OS 0.10.10: its clips do not read as blocks: it opens empty, and the file as it was is kept beside it as \"%s before 0.10\"\n",
                        fs::path(in_path).stem().string().c_str());
            check(!now->song.block_count && !now->song.count, "the song opens empty");
            std::printf("  its clips:");
            for (unsigned c = 0; c < lanes->count; ++c) {
                const auto& clip = lanes->clips[c];
                std::printf("%s T%u SEQ %u bars %u-%u%s", c ? "," : "", clip.track + 1u, clip.pattern + 1u, clip.bar + 1u, unsigned(clip.end()), clip.muted ? " muted" : "");
            }
            std::printf("\n");
        } else if (!now->song.block_count) {
            std::printf("SONG, Found OS 0.10.10: none\n");
        } else {
            std::printf("SONG, Found OS 0.10.10: %u blocks, %u bars:", unsigned(now->song.block_count), now->song.length());
            for (unsigned b = 0; b < now->song.block_count; ++b) {
                const unsigned n = now->song.blocks[b].sequence % pattern_count;
                std::printf("%s SEQ %u%s%s x%u", b ? "," : "", n + 1, now->scenes[n].name[0] ? " " : "", now->scenes[n].name, unsigned(now->song.blocks[b].repeats));
            }
            std::printf("%s\n", now->song.loop_block >= 0 ? (", LOOP on block " + std::to_string(now->song.loop_block + 1)).c_str() : "");
            FactsCache facts(*now, *bank);
            const unsigned bars = std::max(lanes->length(), now->song.length());
            for (unsigned b = 0; b < bars; ++b)
                for (unsigned t = 0; t < track_count; ++t)
                    if (lane_heard(*lanes, *bank, t, b, bar, facts) != lane_heard(now->song, *bank, t, b, bar, facts))
                        check(false, "song bar " + std::to_string(b + 1) + " track " + std::to_string(t + 1) + " plays as its clips did, as blocks");
        }
    }
    // 4. Written and read back.
    const auto saved = save_project(*now, *bank, &states, &prints);
    auto again = std::make_unique<Project>();
    auto again_bank = std::make_unique<PatternBank>();
    SequenceOpen r2;
    check(load_project(saved, *again, *again_bank, nullptr, nullptr, nullptr, &r2).empty() && again->owned && !r2.older, "OUT reads back as a 0.10 project");
    bool same = true;
    for (unsigned t = 0; t < track_count; ++t)
        for (unsigned m = 0; m < pattern_count; ++m) same = same && again_bank->at[t][m].events == bank->at[t][m].events;
    check(same, "OUT's notes are the converted ones");
    bool blocks = again->song.block_count == now->song.block_count && again->song.blocks_on == now->song.blocks_on;
    for (unsigned b = 0; b < now->song.block_count && blocks; ++b)
        blocks = again->song.blocks[b].sequence == now->song.blocks[b].sequence && again->song.blocks[b].repeats == now->song.blocks[b].repeats;
    check(blocks, "OUT's song: the same blocks");
    std::ofstream out(out_path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(saved.data()), std::streamsize(saved.size()));
    out.close();
    check(bool(out), std::string("OUT written: ") + out_path);
    std::printf(failed ? "%u FAILED\n" : "All checks pass\n", failed);
    return failed ? 1 : 0;
}

} // namespace melodee
