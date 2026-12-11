// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// SONG (Shift + Pad 12), Found OS 0.10.10, Stage 3a: the song as blocks, the Sequences and Song mockup's screen 6
// (settled by Worn PK, 2026-11-29: "All picks are fine"; mockups/sequences-song/make/seq.swift songPage()). A row of
// blocks, four in view, each a sequence and its repeats: its name, SEQ n and "x2", the picked one filled. Under them a
// lane a track the song uses (no names, in the track's color): solid where the track plays in that block, an outline
// where it is muted there, a line where it has nothing, a notch at each repeat. A foot line: the song's bars and time,
// and the whole song as a strip, a segment a block (the picked one dark, those in view mid). K1 SEQUENCE and K2
// REPEATS are the picked block's. The header: the tempo, the SEQUENCES chip (the pads are the sequences, 16 a bank,
// PAD BANK for the rest) and the picked block's bars. An empty song says how to start.
// Controls (shell/song_jobs.cpp): the encoder picks a block (MOVE carrying one: moves it); a pad puts its sequence on
// the picked block, as K1 does (an empty song: its first block); B1 INSERT, B2 MOVE (again, or Push: put down), B3 COPY;
// ERASE takes the picked block out (shell/shell.cpp); LOOP loops its bars; SHIFT + B1 EXPORT, the export sheet as it
// was (pages/song_export_sheet.cpp draw_song_export()); Minus / Plus as the encoder. Play plays the song from the picked
// block's first bar (Context::play).
// Found OS 0.10.21, Stage 3b (mockups/song-3b, settled by Worn PK, 2026-12-06): a block carrying punch-in FX played while
// the song ran has an amber FX tag at its card's top right and an amber outline round the whole block, card and lanes
// ("let's combine B and C"); LOOP held and the encoder turned loops several blocks, and a loop shows as a blue chip in
// the header, LOOP and its bars, and a thick blue bar under the looped blocks' cards ("L2"). The amber and blue are each
// palette's own (ui/palettes.h fx and looping, tools/gen_palettes.py). MUTE held, the pads mute tracks in the picked
// block's sequence (shell/mute_mode.cpp; the header says so, pages/overlays.cpp).
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/model/scales.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/song_blocks.h"
#include "melodee/ui/widgets.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace melodee {
using namespace ui;

SequenceFacts song_facts(const Snapshot& s, unsigned n) {
    n %= pattern_count;
    SequenceFacts f;
    const auto& scene = s.project.scenes[n];
    std::memcpy(f.name, scene.name, sizeof f.name);
    f.name[sizeof f.name - 1] = 0;
    f.tempo = uint16_t(std::clamp(s.project.scene_tempo(n), 300u, 3000u));
    bool holds = false;
    uint32_t longest = 1;
    for (unsigned t = 0; t < track_count; ++t) {
        holds = holds || s.sketches[t][n].holds;
        longest = std::max(longest, s.sketches[t][n].length);
    }
    if (scene.plain() && !holds) return f; // never made: what picking it makes, 4 bars with nothing in them
    const uint32_t bar = std::max(s.project.bar_ticks(), 1u);
    f.bars = uint16_t(std::clamp<uint32_t>((longest + bar - 1) / bar, 1, max_bars));
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& track = s.project.tracks[t];
        if (!track.used() || !(s.sketches[t][n].notes || (generate_pads(track) && !track.generate.printed.test(n)))) continue;
        f.plays = uint16_t(f.plays | 1u << t);
        if (scene_muted(track, n)) f.muted = uint16_t(f.muted | 1u << t);
    }
    return f;
}

namespace {
// The mockup's geometry: four blocks across the picture, 34 px tall, and lanes of 11 px under them (up to seven; more
// share the same room).
constexpr float gap = 4, block_y = zone::picture_y + 2, block_h = 34, lanes_y = block_y + block_h + 4, lanes_room = 91;
constexpr unsigned in_view = 4;
constexpr float block_w = (zone::width - 2 * zone::pad - (in_view - 1) * gap) / in_view;
constexpr float loop_bar_h = 4; // Found OS 0.10.21: the loop's bar under the cards

unsigned first_in_view(unsigned pick, unsigned count) { return std::min(pick ? pick - 1 : 0u, count > in_view ? count - in_view : 0u); }

// A block's name and number: the name on top, "SEQ n" and its repeats under it; an unnamed one its number on top. A name
// too wide at the text floor takes both lines, broken where the two fit best (at a space where one does), and SEQ n
// gives way; the repeats go beside whichever line leaves room, else K2 alone shows them. No name is cut ("Verse 2" must
// never read "Verse").
// Found OS 0.10.21: a block with punch-in FX has the FX tag at its card's top right (the mockup's 1d, at the text floor,
// 11 px capitals), and the top line stops short of it. A name over two lines whose first word will not fit beside the
// tag takes the whole top line, and the tag goes to the second line's right in place of the repeats (Claude's call: a
// word stays whole, "Breakdown B" never reads "Brea kdown B"; K2 shows the repeats).
constexpr float tag_h = 12, tag_inset = 4, tag_gap = 2;
float tag_width(Paint& p) { return p.width("FX", caps_text(colour::on_fx)) + 4; }
void draw_tag(Paint& p, float x, float y) {
    const float w = tag_width(p), tx = x + block_w - tag_inset - w;
    p.fill(tx, y, w, tag_h, colour::fx, 2);
    p.text("FX", tx, y, w, tag_h, caps_text(colour::on_fx), juce::Justification::centred);
}

void draw_block(Paint& p, float x, const juce::String& name, unsigned n, unsigned repeats, bool on, bool fx) {
    const auto ink = on ? colour::bg : colour::text;
    const float w = block_w - 12;
    const float beside_tag = block_w - 6 - tag_inset - tag_width(p) - tag_gap; // a line's room beside the FX tag
    const float top_w = fx ? beside_tag : w;
    const juce::String times = juce::String::fromUTF8("\xc3\x97") + juce::String(repeats);
    const auto times_style = plain(ink, type::small, Weight::Bold);
    const float tw = p.width(times, times_style) + 1;
    const juce::String number = "SEQ " + juce::String(n + 1);
    const juce::String top = name.isEmpty() ? number : name;
    auto style = p.fit(top, plain(ink, type::body, Weight::SemiBold), top_w, type::floor);
    if (p.width(top, style) <= top_w) {
        p.text(top, x + 6, block_y + 2, top_w, 16, style);
        if (name.isNotEmpty()) p.text(number, x + 6, block_y + 18, w - tw - 2, 13, caps_text(on ? colour::bg : colour::mid));
        p.text(times, x + block_w - 6 - tw, block_y + 18, tw, 13, times_style);
        if (fx) draw_tag(p, x, block_y + 3);
        return;
    }
    // Over two lines: each break tried, a space's first (a word whole on each line), the one leaving most room; with FX,
    // first with the tag on top, then on the second line, then any break with it on top.
    const auto small = plain(ink, type::small, Weight::SemiBold);
    auto split = [&](float wa, float wb, bool spaces_only, juce::String& a, juce::String& b) {
        float best = -1e9f;
        for (int pass = 0; pass < (spaces_only ? 1 : 2) && best < 0; ++pass)
            for (int k = 1; k < top.length(); ++k) {
                const bool space = top[k] == ' ';
                if (pass == 0 && !space) continue;
                const juce::String one = top.substring(0, k), two = top.substring(space ? k + 1 : k);
                const float room = std::min(wa - p.width(one, small), wb - p.width(two, small));
                if (room > best) { best = room; a = one; b = two; }
            }
        return best;
    };
    juce::String a, b;
    bool tag_low = false;
    if (!fx || split(top_w, w, true, a, b) < 0) {
        if (fx && split(w, beside_tag, true, a, b) >= 0) tag_low = true;
        else split(top_w, w, false, a, b);
    }
    const float wa = tag_low ? w : top_w, wb = tag_low ? beside_tag : w;
    const bool after_b = !tag_low && p.width(b, small) + 2 + tw <= wb, after_a = !after_b && (!fx || tag_low) && p.width(a, small) + 2 + tw <= wa;
    p.text(a, x + 6, block_y + 3, after_a ? wa - tw - 2 : wa, 14, small);
    p.text(b, x + 6, block_y + 18, after_b ? wb - tw - 2 : wb, 13, small);
    if (after_b) p.text(times, x + block_w - 6 - tw, block_y + 18, tw, 13, times_style);
    else if (after_a) p.text(times, x + block_w - 6 - tw, block_y + 3, tw, 14, times_style);
    if (fx) draw_tag(p, x, tag_low ? block_y + 18.5f : block_y + 3);
}

void draw(Paint& p, const Snapshot& s) {
    const auto& song = s.project.song;
    const auto c = colour_of(s);
    const unsigned count = song.blocks_on ? song.block_count : 0;
    const unsigned pick = count ? std::min<unsigned>(s.ui.song_block, count - 1) : 0;
    // Each block's first bar and length, its sequence's facts as the screen's copy holds them (as the lanes laid out).
    std::array<unsigned, song_blocks + 1> start {};
    std::array<SequenceFacts, song_blocks> facts {};
    double seconds = 0;
    const double quarters = double(s.project.bar_ticks()) / ticks_per_quarter;
    for (unsigned b = 0; b < count; ++b) {
        facts[b] = song_facts(s, song.blocks[b].sequence);
        const unsigned bars = unsigned(std::max<uint16_t>(facts[b].bars, 1)) * std::max<uint16_t>(song.blocks[b].repeats, 1);
        start[b + 1] = start[b] + bars;
        seconds += bars * quarters * 600.0 / std::max<uint16_t>(facts[b].tempo, 300);
    }
    const unsigned total = start[count];
    Header h = header_of(s); // its pads chip SEQUENCES (shell/pad_job.h)
    if (count) { // the picked block's bars; a loop over it (Found OS 0.10.21: one or more blocks): LOOP and the loop's bars, blue
        if (song.block_looped(pick)) {
            const unsigned last = std::min<unsigned>(unsigned(song.loop_last()), count - 1);
            h.left.push_back(chip("LOOP " + juce::String(start[unsigned(song.loop_block)] + 1) + "-" + juce::String(start[last + 1]), colour::looping));
        } else h.left.push_back(pill("BARS " + juce::String(start[pick] + 1) + "-" + juce::String(start[pick + 1]), colour::mid));
    }
    h.right.push_back(tag_of(s, s.ui.track));
    if (s.ui.song_export) { draw_song_export(p, s, h); return; }
    SoftKeys keys {{"INSERT", count > 1 ? "MOVE" : "", count ? "COPY" : ""}, s.ui.song_moving ? 1 : -1, c};
    if (s.ui.shift) keys = SoftKeys {{"EXPORT", "", ""}, -1, c}; // SHIFT + B1: the export sheet
    if (!song.blocks_on && song.count) keys = SoftKeys {{"", "", ""}, -1, c};
    frame(p, s, keys, h);

    const float pw = zone::width - 2 * zone::pad;
    if (!song.blocks_on && song.count) { // a project too big to convert keeps its song as it came (model/song_blocks.h)
        p.text("This song plays as it was saved", zone::pad, zone::picture_y + 60, pw, 16, plain(colour::sec, type::body, Weight::Medium),
               juce::Justification::centred);
        return;
    }
    if (!count) { // how to start: a pad adds its sequence, INSERT the one in hand
        p.text("A pad or INSERT adds the first block", zone::pad, zone::picture_y + 60, pw, 16, plain(colour::sec, type::body, Weight::Medium),
               juce::Justification::centred);
        return;
    }

    // The lanes: the tracks the song uses, as the lanes were laid out (a clip anywhere), in order.
    std::vector<unsigned> rows;
    for (unsigned t = 0; t < track_count; ++t)
        for (unsigned n = 0; n < song.count; ++n)
            if (song.clips[n].track == t) { rows.push_back(t); break; }
    const float pitch = rows.empty() ? 0 : std::min(13.0f, lanes_room / float(rows.size()));
    const float lane_h = pitch >= 8 ? pitch - 2 : std::max(pitch - 1, 1.0f), lane_gap = pitch - lane_h;
    const float lanes_h = rows.empty() ? 0 : float(rows.size()) * pitch - lane_gap;

    const unsigned first = first_in_view(pick, count);
    for (unsigned k = 0; k < in_view && first + k < count; ++k) {
        const unsigned b = first + k;
        const auto& block = song.blocks[b];
        const bool on = b == pick;
        const float x = zone::pad + float(k) * (block_w + gap);
        const bool fx = song.block_has_fx(b);
        p.fill(x, block_y, block_w, block_h, on ? colour::text : colour::surf, 4);
        // Found OS 0.10.21: punch-in FX on the block, the amber outline round it all (card and lanes) and the tag
        if (fx) p.ring(x - 2, block_y - 2, block_w + 4, (rows.empty() ? block_y + block_h : lanes_y + lanes_h) + 4 - block_y, colour::fx, 6, 2);
        if (on && s.ui.song_moving) p.ring(x - 2, block_y - 2, block_w + 4, block_h + 4, c, 5, 1.5f); // carried (MOVE)
        draw_block(p, x, juce::String(facts[b].name), block.sequence % pattern_count, std::max<uint16_t>(block.repeats, 1), on, fx);
        for (size_t r = 0; r < rows.size(); ++r) {
            const unsigned t = rows[r];
            const float ly = lanes_y + float(r) * pitch;
            const auto tc = track_colour(t);
            const int at = song.clip_at(t, start[b]);
            if (at < 0) { p.fill(x, ly + lane_h / 2 - 0.5f, block_w, 1, colour::line); continue; }
            if (song.clips[size_t(at)].muted) p.ring(x, ly, block_w, lane_h, tc.withAlpha(0.75f), 2, 1);
            else p.fill(x, ly, block_w, lane_h, on ? tc : tc.withAlpha(0.5f), 2);
        }
        const unsigned repeats = std::max<uint16_t>(block.repeats, 1);
        if (!rows.empty())
            for (unsigned n = 1; n < repeats && block_w / float(repeats) >= 3; ++n) // a notch at each repeat
                p.fill(x + block_w * float(n) / float(repeats) - 0.75f, lanes_y - 1, 1.5f, lanes_h + 2, colour::bg);
    }
    // Found OS 0.10.21: the loop, a thick blue bar under the cards of the looped blocks in view (the mockup's 3b, 8 px at 2x).
    if (song.loop_block >= 0) {
        int a = -1, e = -1;
        for (unsigned k = 0; k < in_view && first + k < count; ++k)
            if (song.block_looped(first + k)) { if (a < 0) a = int(k); e = int(k); }
        if (a >= 0) {
            const float x0 = zone::pad + float(a) * (block_w + gap), x1 = zone::pad + float(e) * (block_w + gap) + block_w;
            p.fill(x0, block_y + block_h, x1 - x0, loop_bar_h, colour::looping, 1.5f);
        }
    }

    // The foot: the song's bars and time, then the whole song, a segment a block; while it plays, where.
    const float oy = lanes_y + lanes_h + (rows.empty() ? 4 : 7);
    const unsigned whole = unsigned(std::lround(seconds));
    const juce::String label = juce::String(total) + (total == 1 ? " BAR" : " BARS") + juce::String::fromUTF8("  \xc2\xb7  ") + juce::String(whole / 60) + ":" +
                               juce::String(whole % 60).paddedLeft('0', 2);
    const auto label_style = caps_text(colour::dim);
    const float lw = p.width(label, label_style) + 1, sx = zone::pad + lw + 6, ow = zone::width - zone::pad - sx;
    p.text(label, zone::pad, oy - 5.5f, lw, 11, label_style);
    for (unsigned b = 0; b < count && total; ++b) {
        const float a = sx + ow * float(start[b]) / float(total), e = sx + ow * float(start[b + 1]) / float(total);
        const bool seen = b >= first && b < first + in_view;
        p.fill(a, oy - 1, std::max(e - a - 1.5f, 1.0f), 3, b == pick ? colour::text : seen ? colour::mid : colour::line, 1.5f);
    }
    if (s.song_playing && total) {
        const unsigned bar = std::max(1u, s.project.bar_ticks());
        const float at = std::min(float(total), float(s.song_bar) + float(s.ticks % bar) / float(bar));
        p.fill(sx + ow * at / float(total) - 0.5f, oy - 3.5f, 1.5f, 8, colour::play);
    }
}

void pad(Context& c, unsigned pad, uint8_t, bool down) {
    if (!down || c.ui.song_export || c.ui.erase) return; // Erase + pad: nothing (ERASE alone takes the picked block out)
    if (c.ui.song_moving) c.put_block_down();
    c.set_block_sequence(c.ui.pad_pattern(pad)); // as K1 does; an empty song: its first block
}

void wheel(Context& c, int delta) {
    if (c.ui.song_export) { c.ui.export_kind = export_kinds::step(c.ui.export_kind, delta); return; } // what B2 makes (Found OS 0.10.32: the four offered)
    if (c.ui.song_moving) { c.move_block_by(delta); return; }
    c.pick_block(int(c.ui.song_block) + delta);
}

void push(Context& c) {
    if (c.ui.song_moving) c.put_block_down();
}

void soft(Context& c, int key) {
    if (c.ui.song_export) { c.song_export_soft(key); return; } // B1 CANCEL, B2 what the wheel picked, B3 the song as a new pattern
    if (c.ui.shift) {
        if (key != 0) return;
        c.ui.shift_used = true;
        c.put_block_down();
        c.ui.song_export = true; // SHIFT + B1: EXPORT (the stems, the MPC 3 project)
        return;
    }
    if (key == 1) { c.move_block(); return; } // MOVE: picks the block up, or puts it down
    c.put_block_down();
    if (key == 0) c.insert_block();
    if (key == 2) c.copy_block();
}

void nudge(Context& c, int way) {
    if (c.ui.song_export) return;
    wheel(c, way); // Minus / Plus: as the encoder, a block at a time
}
} // namespace

const PageSpec song_page {draw, pad, wheel, push, soft, nudge};

} // namespace melodee
