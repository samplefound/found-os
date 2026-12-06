// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Pad FX (parity phase 7b), as on the MPC: hold pads to punch, up to four at
// once; a fifth bypasses the one engaged first until a newer one lets go.
// B1 (or Push) latches the punch last pressed; pressed again on it, B1 lets
// go. Flex Beat (Shift + Pad FX): one time effect over the master for a bar,
// from pad 2-16; pad 1 Empty.
//
// Found OS 0.9.2 (Worn PK, 2026-11-29; the Pad FX mockup's picks, all accepted): two banks of twelve punch-ins, TIME
// and TONE, on pads 1-12 by job (engine/pad_fx_info.cpp), the top row dark; GENERATE first on a Generate kit. Each
// punch-in has its own K1-K3, the amount always on K3 (MIX, SEND on Echo, Delay and Reverb, WEAR on Cassette; Tape stop has
// none), kept in the project for each one; the cards are the punch-in pressed last, turned while it is held (heard at
// once) or after (for its next press), and the wheel picks another without playing it. Every punch-in starts on the
// next 16th while playing (QUANTIZE on), at once when stopped or with QUANTIZE off, and lets go its own way (Echo,
// Delay and, from 0.9.3, Reverb ring on; the rest are back at once, faded over 2 ms). A kept punch keeps the settings
// it was played with. Found OS 0.9.3 (Worn PK, 2026-11-29): Reverb in Vinyl's place on TONE, Cassette with WOBBLE.
// Settled 2026-11-29 by Worn PK: pad pressure never touches a punch-in. Nothing here takes a pad's pressure or its
// strike: punch_pressure() only says the pad is a held punch-in's, so its pressure goes nowhere, not to the track's
// notes either (Context::pressure()).
#include "melodee/engine/engine_host.h"
#include "melodee/engine/pad_fx_info.h"
#include "melodee/shell/context.h"
#include "melodee/shell/generate_source.h"
#include "melodee/shell/pad_context.h"
#include "melodee/model/scales.h"
#include <algorithm>

namespace melodee {
using Type = Command::Type;

uint8_t Context::punch_target_now() const { return uint8_t(project.punch_target ? ui.track : 255); }

// The newest four engaged punches sound, each keeping its slot while it stays among them.
void Context::sync_live() {
    unsigned first = ui.engaged_count > 4 ? ui.engaged_count - 4 : 0;
    auto active = [&](int kind) { for (unsigned n = first; n < ui.engaged_count; ++n) if (ui.engaged[n].kind == kind) return true; return false; };
    for (unsigned s = 0; s < 4; ++s)
        if (ui.punch_slot[s] >= 0 && !active(ui.punch_slot[s])) {
            Command off {Type::PunchOff, punch_target_now()};
            off.position = s + 1;
            send(off);
            close_span(ui.punch_slot[s]);
            ui.punch_slot[s] = -1;
        }
    for (unsigned n = first; n < ui.engaged_count; ++n) {
        const auto& e = ui.engaged[n];
        if (ui.punch_sounding(e.kind)) continue;
        for (unsigned s = 0; s < 4; ++s) {
            if (ui.punch_slot[s] >= 0) continue;
            // On the next 16th (snap 2), let go at once (tail 0: over 2 ms; Echo, Delay and Reverb ring on in the engine), or
            // at once with QUANTIZE off. Always all of it (100): K3 is the amount (engine/punch.cpp).
            uint8_t timing = uint8_t(2 | (project.punch_quantize ? 0 : 64));
            Command on {Type::PunchOn, punch_target_now(), timing, uint16_t(e.kind), 100};
            on.position = s + 1;
            send(on);
            ui.punch_slot[s] = e.kind;
            open_span(e.kind, 100);
            break;
        }
    }
}

void Context::punch_pad(unsigned pad, bool down) {
    int kind = punch_on_pad(project.pad_fx_bank, pad);
    if (kind < 0) return;
    int at = ui.engaged_at(kind);
    if (down) {
        ui.punch_selected = int8_t(kind);
        if (at >= 0) { ui.engaged[size_t(at)].pad = int8_t(pad); return; } // latched already: pressed again, it is selected
        if (ui.engaged_count == UiState::engaged_capacity) return;
        ui.engaged[ui.engaged_count++] = {int8_t(kind), int8_t(pad), false};
        sync_live();
        begin_punch(unsigned(kind), punch_target_now(), 100); // Seq Record into the song: the newest punch
        return;
    }
    if (at < 0) return;
    auto& e = ui.engaged[size_t(at)];
    e.pad = -1;
    if (e.latched) return;
    for (unsigned n = unsigned(at) + 1; n < ui.engaged_count; ++n) ui.engaged[n - 1] = ui.engaged[n];
    --ui.engaged_count;
    sync_live();
    end_punch();
}

void Context::latch_punch() {
    int at = ui.punch_selected >= 0 ? ui.engaged_at(ui.punch_selected) : -1;
    if (at < 0) { notice("Hold a punch, then Latch"); return; }
    auto& e = ui.engaged[size_t(at)];
    e.latched = !e.latched;
    notice(e.latched ? std::string("Latched: ") + punch_title(PunchKind(e.kind)) : std::string("Latch off"));
    if (!e.latched && e.pad < 0) { // not held either: it lets go
        for (unsigned n = unsigned(at) + 1; n < ui.engaged_count; ++n) ui.engaged[n - 1] = ui.engaged[n];
        --ui.engaged_count;
        sync_live();
        end_punch();
    }
}

void Context::punch_release(bool latched_too) {
    unsigned kept = 0;
    for (unsigned n = 0; n < ui.engaged_count; ++n) {
        auto e = ui.engaged[n];
        e.pad = -1;
        if (e.latched && !latched_too) ui.engaged[kept++] = e; // latched punches play on across pages
    }
    bool changed = kept != ui.engaged_count;
    ui.engaged_count = uint8_t(kept);
    if (changed) { sync_live(); end_punch(); }
}

void Context::set_punch_target(unsigned target) {
    if (project.punch_target == target) return;
    punch_release(true); // a new signal: everything lets go
    project.punch_target = uint8_t(target);
    dirty = true; // kept in the project's file; a punch's own commands no longer mark it
    notice(target ? "Pad FX: the track" : "Pad FX: the master");
}

void Context::step_punch_bank(int way) {
    punch_release();
    // Found OS 0.9: on a Generate kit the GENERATE bank comes first (Worn PK, 2026-11-28), PAD BANK (or Minus / Plus)
    // stepping through all; GENERATE is the page's, not the project's. Found OS 0.9.2: then TIME and TONE.
    if (generate_pads(track()) && !ui.song_mode) { // Found OS 0.10.22: in Song mode TIME and TONE only
        int at = ui.punch_generate ? 0 : 1 + int(project.pad_fx_bank % punch_banks);
        at = (at + int(punch_banks) + 1 + way) % int(punch_banks + 1);
        ui.punch_generate = at == 0;
        if (at) { project.pad_fx_bank = uint8_t(at - 1); dirty = true; }
        notice(std::string("Pad FX bank: ") + (at ? punch_bank_name(project.pad_fx_bank) : "GENERATE"));
        return;
    }
    project.pad_fx_bank = uint8_t((int(project.pad_fx_bank) + int(punch_banks) + way) % int(punch_banks));
    dirty = true; // as set_punch_target()
    notice(std::string("Pad FX bank: ") + punch_bank_name(project.pad_fx_bank));
}

// Found OS 0.9.2: the wheel moves the punch-in in hand (shell/pad_context.h punch_in_hand()) through the bank's twelve,
// stopping at both ends; it never plays one.
void Context::punch_wheel(int way) {
    int at = 0;
    const int kind = punch_in_hand(project, ui);
    for (unsigned pad = 0; pad < pad_fx_bank_pads; ++pad) if (punch_on_pad(project.pad_fx_bank, pad) == kind) at = int(pad);
    at = std::clamp(at + way, 0, int(pad_fx_bank_pads) - 1);
    ui.punch_selected = int8_t(punch_on_pad(project.pad_fx_bank, unsigned(at)));
}

// Shift + B3: quantize on (while playing, a punch-in starts on the next 16th) or off (at once). Only when they start:
// letting go is each one's own either way.
void Context::toggle_punch_quantize() {
    project.punch_quantize = !project.punch_quantize;
    dirty = true;
    notice(project.punch_quantize ? "Pad FX quantize on" : "Pad FX quantize off");
}

// Settled 2026-11-29 by Worn PK: pad pressure never touches a punch-in. A pad held as a punch-in (on Pad FX, or one of
// Generate's punch-ins) says so, and its pressure goes nowhere; nothing here changes an amount.
bool Context::punch_pressure(unsigned pad, uint8_t) const {
    if (ui.generate_held >> (pad % 16) & 1) return true;
    if (ui.page != PageId::Punch) return false;
    for (unsigned n = 0; n < ui.engaged_count; ++n) if (ui.engaged[n].pad == int(pad)) return true;
    return false;
}

// Found OS 0.9.2: punch-in `slot` (0..23, model/pad_fx.h's order)'s K1-K3: the project's, the engine's from now (at
// once on a live one), and a span sounding of it takes the new setting (a kept punch keeps what it played with last).
void Context::set_pad_fx_param(unsigned slot, unsigned n, int value) {
    if (slot >= pad_fx_count || n >= punch_params) return;
    const auto& info = pad_fx_at(slot);
    const auto& pi = info.params[n];
    if (!pi.label) return;
    auto& v = project.pad_fx_settings[slot][n];
    v = int16_t(std::clamp<int>(value, pi.min, pi.max));
    send({Type::PunchSetting, 0, uint8_t(n), uint16_t(info.kind), v});
    for (unsigned k = 0; k < ui.span_count; ++k)
        if (ui.spans[k].kind == uint8_t(info.kind) && !ui.spans[k].until) ui.spans[k].settings = project.pad_fx_settings[slot];
    dirty = true;
}

// pad-fx C (round 2): a punch heard from the next 16th (where the engine starts it), while playing; quantize off, from
// now. The first in a later pass of the selected track's pattern begins a new take: the last one's punches go, and
// one still sounding carries on into it from the loop's start. Found OS 0.9.2: a punch-in's span carries its K1-K3.
void Context::open_span(int kind, uint8_t depth, uint32_t on_grid) {
    if (!host.playing() || kind < 0) return;
    const unsigned snap = 2; // a 16th
    uint32_t grid = on_grid ? on_grid : project.punch_quantize ? sixteenth_ticks : 1, now = host.ticks();
    uint64_t from = uint64_t((now + grid - 1) / grid) * grid;
    int position = host.position_of(ui.track % track_count);
    if (position >= 0) {
        Speed sp = speed_of(track().speed);
        uint64_t loop = std::max<uint64_t>(uint64_t(pattern().length) * sp.den / sp.num, 1), at = uint64_t(position) * sp.den / sp.num;
        uint64_t pass = now >= at ? now - at : 0; // where this pass began, in the sequencer's ticks
        while (from >= pass + loop) pass += loop;  // the grid line may fall in the next
        if (!ui.span_count || from >= ui.take_until) {
            unsigned left = 0;
            for (unsigned n = 0; n < ui.span_count; ++n)
                if (!ui.spans[n].until) { auto span = ui.spans[n]; span.from = std::max(span.from, pass); ui.spans[left++] = span; }
            ui.span_count = uint8_t(left);
            ui.take_until = pass + loop;
        }
    }
    if (ui.span_count == UiState::span_capacity) { // full: the oldest goes
        std::move(ui.spans.begin() + 1, ui.spans.end(), ui.spans.begin());
        --ui.span_count;
    }
    PunchSpan span {from, 0, uint8_t(kind), punch_target_now(), depth, uint8_t(snap), 0};
    if (const int slot = pad_fx_slot(unsigned(kind)); slot >= 0) { span.settings = project.pad_fx_settings[size_t(slot)]; span.own = true; }
    ui.spans[ui.span_count++] = span;
}

void Context::close_span(int kind) {
    for (unsigned n = ui.span_count; n-- > 0;) {
        auto& span = ui.spans[n];
        if (span.kind != uint8_t(kind) || span.until) continue;
        span.until = std::max<uint64_t>(host.ticks(), span.from); // let go before its grid line: nothing heard
        return;
    }
}

// B3 KEEP: the take (the last punches heard, up to a pass of the selected track's pattern) kept in that pattern
// where it fell (as its speed plays it), beside what it kept before; the spans kept go, one still sounding carries
// on from now. A punch held across the loop point is kept in two parts (heard_punches), counted as the one it was.
void Context::keep_punches() {
    unsigned t = ui.track % track_count, n = track().pattern % pattern_count;
    int position = host.position_of(t);
    if (!host.playing()) { notice("Play, punch, then Keep"); return; }
    if (position < 0) { notice("Track not playing"); return; } // an empty track, or no clip of it in the song
    auto& pattern = patterns.at[t][n];
    Speed sp = speed_of(track().speed);
    auto written = [&](uint64_t ticks) { return ticks * sp.num / sp.den; }; // the sequencer's ticks as the pattern's
    std::array<PunchSpan, UiState::span_capacity> spans;
    for (unsigned k = 0; k < ui.span_count; ++k) {
        spans[k] = ui.spans[k];
        spans[k].from = written(spans[k].from);
        if (spans[k].until) spans[k].until = written(spans[k].until);
    }
    auto heard = heard_punches(spans.data(), ui.span_count, written(host.ticks()), uint32_t(position), pattern.length);
    unsigned added = 0, parts = 0; // parts: the second parts among them
    for (size_t k = 0; k < heard.size(); ++k) {
        if (std::find(pattern.punches.begin(), pattern.punches.end(), heard[k]) != pattern.punches.end()) continue;
        ++added;
        parts += k && !heard[k].tick && heard[k - 1].tick + heard[k - 1].length == pattern.length && heard[k].kind == heard[k - 1].kind;
    }
    if (!added) { notice(heard.empty() ? "Punch, then Keep" : "Kept already"); return; }
    if (pattern.punches.size() >= max_pattern_punches) { notice(std::to_string(max_pattern_punches) + " punches at most"); return; }
    edit_pattern(t, n, "Keep punches", [&] {
        for (const auto& k : heard)
            if (pattern.punches.size() < max_pattern_punches && std::find(pattern.punches.begin(), pattern.punches.end(), k) == pattern.punches.end())
                pattern.punches.push_back(k);
        std::stable_sort(pattern.punches.begin(), pattern.punches.end(), [](const PatternPunch& a, const PatternPunch& b) { return a.tick < b.tick; });
        sync_pattern(t, n);
    });
    unsigned left = 0;
    uint64_t now = host.ticks();
    for (unsigned k = 0; k < ui.span_count; ++k)
        if (!ui.spans[k].until) { auto span = ui.spans[k]; span.from = std::max(span.from, now); ui.spans[left++] = span; }
    ui.span_count = uint8_t(left);
    added = std::max(added - parts, 1u);
    notice(added == 1 ? std::string("Punch kept") : std::to_string(added) + " punches kept");
}

// Erase + pad on Pad FX (pad-fx C): the pad's punch taken out of the selected track's pattern wherever it is kept.
void Context::erase_kept_punch(unsigned pad) {
    int kind = punch_on_pad(project.pad_fx_bank, pad);
    if (ui.punch_generate && generate_pads(track())) kind = generate_punch_name(pad) ? int(live_punch_base + pad % 16) : -1; // Found OS 0.9
    if (kind < 0) return;
    unsigned t = ui.track % track_count, n = track().pattern % pattern_count;
    auto& punches = patterns.at[t][n].punches;
    auto is = [&](const PatternPunch& e) { return e.kind == uint8_t(kind); };
    std::string name = is_live_punch(uint8_t(kind)) ? generate_punch_name(unsigned(kind - live_punch_base)) : punch_title(PunchKind(kind));
    if (std::none_of(punches.begin(), punches.end(), is)) { notice(name + " not kept"); return; }
    edit_pattern(t, n, "Erase punches", [&] {
        punches.erase(std::remove_if(punches.begin(), punches.end(), is), punches.end());
        sync_pattern(t, n);
    });
    notice(name + " erased");
}

void Context::erase_punches() {
    unsigned t = ui.track % track_count, n = track().pattern % pattern_count;
    if (patterns.at[t][n].punches.empty()) return;
    edit_pattern(t, n, "Erase punches", [&] { patterns.at[t][n].punches.clear(); sync_pattern(t, n); });
    notice("Punches erased");
}

// Flex Beat.
void Context::flex_pad(unsigned pad) {
    send({Type::FlexBeat, 0, 0, 0, int16_t(pad % flex_pads)});
    ui.flex_chosen = uint8_t(pad % flex_pads);
    if (pad && !host.playing()) notice("Flex Beat: press Play first");
}

void Context::set_flex(unsigned what, int value) {
    auto& f = project.flex;
    switch (what) {
    case 1: f.mode = uint8_t(value != 0); value = f.mode; break;
    case 2: f.mix = uint8_t(std::clamp(value, 0, 100)); value = f.mix; break;
    case 3: f.quantize = value != 0; value = f.quantize; break;
    default: return;
    }
    send({Type::FlexBeat, 0, 0, uint16_t(what), int16_t(value)});
    dirty = true;
}

} // namespace melodee
