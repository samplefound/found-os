// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.9: the Generate layout on the MIDI thread (shell/generate_source.h), on a kit track (Worn PK, 2026-11-28).
// The kit's pads play the kit as ever; the engine's live source plays the groove on the bar. GENERATE's controls set
// the track's own settings (Track::generate) and generate_tick() builds the groove again and tells the engine what
// changed. PRINT writes the groove as it plays as notes and leaves the pattern printed (Generate quiet there);
// B1 GROOVE turns it on or off in the sequence in hand (Found OS 0.10.3: on only where turned on, off in a new sequence). A take (Record) writes one pass of what Generate played, punch-ins and all, and
// prints the pattern the same way. Punch-ins are the source's own pads (Command::LivePad), sent as a pad's note is.
#include "melodee/shell/context.h"
#include "melodee/shell/generate_source.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/scales.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>

namespace melodee {
using Type = Command::Type;

namespace {
constexpr uint32_t generate_bars_ticks = uint32_t(generate_loop) * ticks_per_quarter; // Generate's two bars, 768 ticks
std::string track_name(unsigned t) { return "T" + std::to_string(t % track_count + 1); }
// A note of the kit's already on that tick (Print and a take add to a pattern; they never double a note).
bool has_note(const Pattern& p, uint32_t tick, unsigned key) {
    for (size_t n = p.lower(tick); n < p.events.size() && p.events[n].tick == tick; ++n)
        if (p.events[n].key == key) return true;
    return false;
}
} // namespace

void Context::generate_tick() {
    if (!generate_state) return;
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& tr = project.tracks[t];
        const bool on = generate_pads(tr);
        if (on) generate_state->update(t, tr.generate); // made the first time, before the engine hears of it
        const uint16_t bit = uint16_t(1u << t);
        if (on != bool(generate_live_sent & bit)) {
            send({Type::LiveOn, uint8_t(t), 0, 0, int16_t(on)});
            generate_live_sent = uint16_t(generate_live_sent ^ bit);
        }
        auto& printed = generate_printed_sent[t];
        if (printed != tr.generate.printed)
            for (unsigned p = 0; p < pattern_count; ++p)
                if (printed.test(p) != tr.generate.printed.test(p)) {
                    send({Type::LivePrinted, uint8_t(t), uint8_t(p), 0, int16_t(tr.generate.printed.test(p))});
                    printed.set(p, tr.generate.printed.test(p));
                }
        auto& notes = generate_notes_sent[t];
        if (notes != tr.pad_notes)
            for (unsigned first = 0; first < sampler_pads; first += 8)
                if (!std::equal(notes.begin() + first, notes.begin() + first + 8, tr.pad_notes.begin() + first)) {
                    send(pad_notes_command(t, tr.pad_notes, first));
                    std::copy(tr.pad_notes.begin() + first, tr.pad_notes.begin() + first + 8, notes.begin() + first);
                }
    }
}

// The engine took every track of the project switched to whole (EngineHost::load_track): what it was told is the
// project's own now, and the next generate_tick() builds the grooves it needs.
void Context::generate_loaded() {
    generate_live_sent = 0;
    for (unsigned t = 0; t < track_count; ++t) {
        const auto& tr = project.tracks[t];
        if (generate_pads(tr)) generate_live_sent = uint16_t(generate_live_sent | 1u << t);
        generate_printed_sent[t] = tr.generate.printed;
        generate_notes_sent[t] = tr.pad_notes;
    }
    if (generate_take.track >= 0) send({Type::LiveTake, uint8_t(generate_take.track), 0, 0, 0}); // a take armed in the last project goes
    generate_take = {};
    ui.generate_held = 0;
    generate_tick();
}

void Context::generate_set(const Binding& b, int value) {
    auto& g = track().generate;
    using Kind = Binding::Kind;
    switch (b.kind) {
    case Kind::GenerateGroove: { // a new groove starts clean (Generate's reset_drums, Worn PK 2026-09-27): takes Original,
        // densities as played, no drum muted; Feel and Timing stay. Not on an undo or a project's load, which bring the settings back whole.
        const auto groove = uint8_t(std::clamp(value, 0, GenerateSettings::grooves - 1));
        if (groove == g.groove) return;
        g.groove = groove;
        for (unsigned d = 0; d < GenerateSettings::drums; ++d) { g.take[d] = 0; g.dens[d] = GenerateSettings::as_played; g.mute[d] = false; }
        break;
    }
    case Kind::GenerateFeel: g.stop = uint8_t(std::clamp(value, 0, GenerateSettings::stops - 1)); break;
    case Kind::GenerateTiming: g.timing = int8_t(std::clamp(value, -GenerateSettings::timings, GenerateSettings::timings)); break; // Found OS 1.0
    case Kind::GenerateTake: g.take[size_t(b.id) % GenerateSettings::drums] = uint8_t(std::clamp(value, 0, GenerateSettings::takes - 1)); break;
    case Kind::GenerateDensity: g.dens[size_t(b.id) % GenerateSettings::drums] = uint8_t(std::clamp(value, 0, GenerateSettings::densities - 1)); break;
    default: return;
    }
    if (ui.render_nudge) ui.render_nudge_turned = true; // Minus or Plus held and a knob turned: its release does no tap
    dirty = true;
    ++heavy_serial;
    generate_tick(); // built now, so the page and the next bar play it
}

void Context::generate_wheel(int delta) {
    if (!delta || !generate_pads(track())) return;
    if (ui.render_nudge) ui.render_nudge_turned = true; // Minus or Plus held: its release does no tap (shell/shell.cpp)
    const Binding b = generate_wheel_card(track(), ui);
    apply(b, b.value + delta);
}

// JOLT, B3 with Plus held (Found OS 1.0, Worn PK, 2027-01-01: "Yes build them"; the FM-1's and the web's): any other groove,
// never the one playing, by the same rules as the wheel's, one undo step of its own.
void Context::generate_jolt() {
    if (!generate_pads(track())) return;
    if (ui.render_nudge) ui.render_nudge_turned = true;
    static std::minstd_rand dice {uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()) | 1u};
    constexpr int count = GenerateSettings::grooves;
    const int now_on = track().generate.groove;
    close_gesture();
    apply(Binding {Binding::Kind::GenerateGroove, 0, 0, count - 1, now_on}, (now_on + 1 + int(dice() % unsigned(count - 1))) % count);
    close_gesture();
}

// The tempo Timing's milliseconds are heard at (BPM): a MIDI clock's while it leads, else the one shown.
double Context::generate_tempo() const {
    const bool led = ui.settings.midi.sync_in == MidiSync::Clock && host.playing();
    return (led ? host.tempo_now() : tempo_now()) / 10.0;
}

bool Context::generate_live_here() const {
    const auto& tr = project.tracks[ui.track % track_count];
    return generate_pads(tr) && !tr.generate.printed.test(tr.pattern % pattern_count);
}

// PRINT (Worn PK, 2026-11-28): the groove as it plays now (the plain list at its Feel, takes, densities and Timing) as notes over
// the whole pattern, its two bars again and again, each on the kit pad the kit's pad note map gives its note (none, or
// an empty pad: left out, as it plays silent), at Generate's velocity and length; the pattern printed with them, one
// undo step. A Free pattern with nothing in it takes Generate's two bars first (Claude's call, as a take does). Notes
// already in the pattern stay, and one already on a tick and pad is not doubled (Claude's call).
void Context::generate_print() {
    const unsigned t = ui.track % track_count;
    auto& tr = track();
    if (!generate_pads(tr) || !generate_state) return;
    const unsigned p = tr.pattern % pattern_count;
    if (tr.generate.printed.test(p)) { notice("Frank off: B1 turns it on"); return; }
    if (generate_take.track == int(t)) { notice("A take is armed"); return; }
    generate_tick(); // built for the settings as they are now
    std::array<GenerateSource::Hit, 512> hits;
    const auto& kept = patterns.at[t][p];
    const uint32_t over = kept.is_free() ? generate_bars_ticks : std::max<uint32_t>(kept.length, 1); // what it fills, below
    const int n = generate_state->hits(t, hits.data(), unsigned(hits.size()), generate_tempo(), double(over) / ticks_per_quarter);
    if (n < 0) return;
    const std::string name = track_name(t) + " Print";
    Edit edit = begin_edit(name.c_str(), t, int(p), false);
    edit.generate_before = std::make_unique<GenerateSettings>(tr.generate);
    auto& pattern = patterns.at[t][p];
    if (pattern.is_free()) sequence_to(p, generate_bars_ticks); // Found OS 0.10: every track's, one length a sequence
    const uint32_t length = std::max<uint32_t>(pattern.length, 1);
    const auto gate = uint16_t(std::lround(generate_gate * ticks_per_quarter));
    bool full = false;
    for (uint32_t base = 0; base < length && !full; base += generate_bars_ticks)
        for (int k = 0; k < n; ++k) {
            const uint32_t tick = base + uint32_t(std::lround(hits[size_t(k)].at * ticks_per_quarter)) % generate_bars_ticks;
            if (tick >= length) continue;
            const int pad = pad_of_note(tr.pad_notes, hits[size_t(k)].note);
            if (pad < 0 || !tr.pads[size_t(pad)].used()) continue; // silent live: not written
            const unsigned key = sampler_first_note + unsigned(pad);
            if (has_note(pattern, tick, key)) continue;
            Event e;
            e.tick = tick; e.length = gate; e.key = uint8_t(key); e.velocity = std::clamp<uint8_t>(hits[size_t(k)].velocity, 1, 127);
            if (!pattern.add(e)) { full = true; break; }
        }
    tr.generate.printed.set(p);
    sync_pattern(t, p);
    commit_edit(std::move(edit));
    generate_tick();
    notice(full ? std::string("No room for more notes") : "Printed SEQ " + std::to_string(p + 1));
}

// B1 GROOVE (Found OS 0.10.3, Worn PK, 2026-11-30: "Yes, build it"): Generate on or off in the sequence in hand, one undo
// step, its notes staying either way; off is the printed mark, so a sequence plays only what was put in it. Not while a
// take is armed on the track (it records what Generate plays).
void Context::generate_live() {
    const unsigned t = ui.track % track_count;
    auto& tr = track();
    const unsigned p = tr.pattern % pattern_count;
    if (!generate_pads(tr)) return;
    const bool on = tr.generate.printed.test(p); // off now: B1 turns it on
    if (!on && generate_take.track == int(t)) { notice("A take is armed"); return; }
    const std::string name = track_name(t) + (on ? " Live" : " Off");
    Edit edit = begin_edit(name.c_str(), t, -1, false);
    edit.generate_before = std::make_unique<GenerateSettings>(tr.generate);
    tr.generate.printed.set(p, !on);
    commit_edit(std::move(edit));
    dirty = true;
    ++heavy_serial;
    generate_tick();
    notice("SEQ " + std::to_string(p + 1) + ": Frank " + (on ? "live" : "off"));
}

// A punch-in (Worn PK, 2026-11-28: Generate for MPC 1.3's pads): the source's pad, timed as a pad's note is (send() sends
// it with the press's stamp), on the track it was pressed on; heard as a punch span too, from the 16th it starts on
// (Generate's rule), so B3 KEEP on Pad FX can keep it with the pattern (pad-fx C) as live_punch_base + pad.
void Context::generate_punch(unsigned pad, bool down) {
    pad %= 16;
    const uint16_t bit = uint16_t(1u << pad);
    if (down) {
        if (!generate_punch_name(pad) || (ui.generate_held & bit) || !generate_pads(track())) return; // A04 and A08: none
        ui.generate_held = uint16_t(ui.generate_held | bit);
        generate_pad_track[pad] = ui.track;
        send({Type::LivePad, ui.track, 0, uint16_t(pad), 1});
        open_span(int(live_punch_base + pad), 100, sixteenth_ticks);
        return;
    }
    if (!(ui.generate_held & bit)) return;
    ui.generate_held = uint16_t(ui.generate_held & ~bit);
    send({Type::LivePad, generate_pad_track[pad], 0, uint16_t(pad), 0});
    close_span(int(live_punch_base + pad));
}

bool Context::generate_punch_release(unsigned pad) {
    if (!(ui.generate_held >> (pad % 16) & 1)) return false;
    generate_punch(pad, false);
    return true;
}

// SEQ RECORD on a track whose pattern plays Generate live (Worn PK, 2026-11-28): it always arms first, even while
// playing; the take starts at the pattern's next top (after the count-in when it is on) and catches one pass. Again
// while armed or running: let go, nothing kept (Claude's call). A pattern with no length yet takes Generate's two bars.
bool Context::generate_record() {
    if (ui.recording) return false;
    if (generate_take.track >= 0) {
        generate_take_off();
        notice("Take off");
        return true;
    }
    if (!generate_live_here() || !generate_state) return false;
    if (host.live_take_state() == EngineHost::LiveTakeState::Running || host.live_take_state() == EngineHost::LiveTakeState::Armed) {
        notice("A take is under way");
        return true;
    }
    const unsigned t = ui.track % track_count, p = track().pattern % pattern_count;
    auto& k = generate_take;
    k = {};
    k.track = int(t); k.pattern = int(p);
    const std::string name = track_name(t) + " Frank take";
    k.edit = std::make_unique<Edit>(begin_edit(name.c_str(), t, int(p), false));
    k.edit->generate_before = std::make_unique<GenerateSettings>(track().generate);
    auto& pattern = patterns.at[t][p];
    if (pattern.is_free()) {
        sequence_to(p, generate_bars_ticks); // Found OS 0.10: every track's, one length a sequence
        k.lengthened = true;
    }
    ui.rec_armed = false;
    send({Type::LiveTake, uint8_t(t), 0, 0, 1});
    return true;
}

void Context::generate_take_off() {
    if (generate_take.track < 0) return;
    send({Type::LiveTake, uint8_t(generate_take.track), 0, 0, 0});
    generate_take_end(false);
}

void Context::generate_takes() {
    using W = EngineHost::LiveWritten;
    W w;
    while (host.take_live_written(w)) {
        auto& k = generate_take;
        if (k.track < 0 || int(w.track) != k.track) continue; // let go here already
        switch (w.kind) {
        case W::Kind::Began:
            if (int(w.pattern) != k.pattern) { // another pattern played by its top: the take is that one's
                if (k.lengthened && k.edit && k.edit->pattern_before) {
                    restore_pattern(unsigned(k.track), unsigned(k.pattern), *k.edit->pattern_before);
                    even_sequence(unsigned(k.pattern), unsigned(k.track)); // Found OS 0.10: Free again on every track
                }
                const std::string name = track_name(unsigned(k.track)) + " Frank take";
                k.pattern = w.pattern;
                k.lengthened = false;
                k.edit = std::make_unique<Edit>(begin_edit(name.c_str(), unsigned(k.track), k.pattern, false));
                k.edit->generate_before = std::make_unique<GenerateSettings>(project.tracks[unsigned(k.track)].generate);
            }
            k.began = true;
            k.hits.clear();
            break;
        case W::Kind::Hit: {
            if (!k.began || int(w.pattern) != k.pattern) break;
            Event e;
            e.tick = w.tick; e.length = std::max<uint16_t>(w.length, 1);
            e.key = uint8_t(sampler_first_note + w.pad); e.velocity = std::clamp<uint8_t>(w.velocity, 1, 127);
            k.hits.push_back(e);
            break;
        }
        case W::Kind::Ended: {
            const unsigned t = unsigned(k.track);
            generate_take_end(w.whole && k.began);
            send({Type::LiveTake, uint8_t(t), 0, 0, 0}); // the engine's take back to none
            break;
        }
        }
    }
}

// The take ends: whole, its hits are the pattern's notes (beside those it had, none doubled) and the pattern is printed,
// one undo step with the length it was given; cut short (Stop, a jump, another pattern, SEQ RECORD), nothing stays
// (Claude's call), not the two bars a Free pattern was given for it either.
void Context::generate_take_end(bool whole) {
    auto& k = generate_take;
    if (k.track < 0) return;
    const unsigned t = unsigned(k.track) % track_count, p = unsigned(k.pattern) % pattern_count;
    if (whole) {
        auto& pattern = patterns.at[t][p];
        bool full = false;
        for (const auto& e : k.hits) {
            if (e.tick >= pattern.length || has_note(pattern, e.tick, e.key)) continue;
            if (!pattern.add(e)) { full = true; break; }
        }
        project.tracks[t].generate.printed.set(p);
        sync_pattern(t, p);
        if (k.edit) commit_edit(std::move(*k.edit));
        dirty = true;
        ++heavy_serial;
        notice(full ? std::string("No room for more notes") : "Take printed: SEQ " + std::to_string(p + 1));
    } else if (k.lengthened && k.edit && k.edit->pattern_before) {
        restore_pattern(t, p, *k.edit->pattern_before);
        even_sequence(p, t); // Found OS 0.10: Free again on every track
    }
    k = {};
    generate_tick();
}

} // namespace melodee
