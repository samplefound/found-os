// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.9: the Generate layout's live source (shell/generate_source.h). Generate's engine itself is
// src/melodee/generate/generate_groove.h (Sample Found's); this is the glue between it and the engine.
#include "melodee/shell/generate_source.h"
#include "melodee/generate/generate_groove.h"
#include "melodee/shell/snapshot.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace melodee {
namespace {
constexpr uint8_t fresh_bit = 4; // the middle list is new: the audio side has not taken it yet

generate::Settings settings_of(const GenerateSettings& s) {
    generate::Settings g;
    g.groove = s.groove;
    g.stop = s.stop;
    for (unsigned d = 0; d < GenerateSettings::drums; ++d) {
        g.take[d] = s.take[d];
        g.dens[d] = s.dens[d];
        g.mute[d] = s.mute[d] ? 1 : 0;
    }
    g.timing = s.timing;
    return g;
}
// The same sound: everything but the printed bits, which only say where the source is quiet.
bool same_sound(const GenerateSettings& a, const GenerateSettings& b) {
    return a.groove == b.groove && a.stop == b.stop && a.take == b.take && a.dens == b.dens && a.mute == b.mute && a.timing == b.timing;
}
// Which of Generate's four drums a pad of its layout belongs to (generate::DRUM_PADS), -1 none.
int drum_of(int pad) {
    for (int d = 0; d < generate::NDRUM; ++d)
        for (int j = 0; j < generate::DRUM_MAXPADS; ++j)
            if (generate::DRUM_PADS[d][j] == pad) return d;
    return -1;
}
} // namespace

struct GenerateSource::State {
    generate::Groove groove;                    // the MIDI thread's
    generate::events_t plain {};                // the plain list as last built (the screen's and PRINT's)
    GenerateSettings built {};
    bool has = false;
    unsigned builds = 0;
    std::array<generate::lists_t, 3> lists {};  // turning: `back` the MIDI thread's, `front` the audio side's, the middle between
    std::atomic<uint8_t> middle {1};
    uint8_t back = 2, front = 0;
    generate::Player player;                    // the audio side's
    std::array<generate::PadEvent, 32> pads {};
    std::atomic<float> clock {-1};
};

GenerateSource::GenerateSource() = default;
GenerateSource::~GenerateSource() = default;

bool GenerateSource::update(unsigned t, const GenerateSettings& s) {
    t %= track_count;
    auto& st = owned[t];
    const bool first = !st;
    if (first) st = std::make_unique<State>();
    if (st->has && same_sound(st->built, s)) { st->built.printed = s.printed; return false; }
    generate::rebuild(st->groove, settings_of(s), st->lists[st->back]);
    st->back = uint8_t(st->middle.exchange(uint8_t(st->back | fresh_bit), std::memory_order_acq_rel) & 3);
    const auto& g = st->groove;
    generate::build_events(g.play, &GEN_SETS[g.set], g.feel, g.mute, st->plain);
    st->built = s;
    st->has = true;
    ++st->builds;
    if (first) shared[t].store(st.get(), std::memory_order_release); // the audio side may read it from now on
    return true;
}

bool GenerateSource::made(unsigned t) const { return owned[t % track_count] && owned[t % track_count]->has; }
unsigned GenerateSource::builds(unsigned t) const { return owned[t % track_count] ? owned[t % track_count]->builds : 0; }

void GenerateSource::view(unsigned t, GenerateView& out, double tempo) const {
    out.shown = false;
    out.count = 0;
    const auto& st = owned[t % track_count];
    if (!st || !st->has) return;
    const auto& g = st->groove;
    out.shown = true;
    out.groove = uint8_t(std::max(g.index, 0));
    std::snprintf(out.name.data(), out.name.size(), "%s", g.groove.name);
    for (int k = 0; k < st->plain.n && out.count < out.hits.size(); ++k) {
        const auto& e = st->plain.ev[k];
        const int drum = drum_of(e.pad);
        if (drum < 0) continue;
        // How loud, as Generate's lanes draw it (lane_level's 40 and 75 of 100, in MIDI velocity).
        const uint8_t level = e.vel <= 51 ? 1 : e.vel <= 95 ? 2 : 3;
        const double at = e.ppq + generate::timing_shift(e.ppq, e.pad, st->built.timing, tempo);
        out.hits[out.count++] = {float(generate::detail::wrap(at, generate::LOOP_PPQ)), uint8_t(drum), level};
    }
}

int GenerateSource::hits(unsigned t, Hit* out, unsigned most, double tempo, double length) const {
    const auto& st = owned[t % track_count];
    if (!st || !st->has) return -1;
    unsigned n = 0;
    const bool apart = generate::bars_apart(length);
    for (int k = 0; k < st->plain.n && n < most; ++k) {
        const auto& e = st->plain.ev[k];
        const double ppq = generate::on_its_bar(e.ppq, apart), at = ppq + generate::timing_shift(ppq, e.pad, st->built.timing, tempo);
        out[n++] = {generate::detail::wrap(at, generate::LOOP_PPQ), e.note, e.vel};
    }
    return int(n);
}

float GenerateSource::clock(unsigned t) const {
    const State* st = shared[t % track_count].load(std::memory_order_acquire);
    return st ? st->clock.load(std::memory_order_relaxed) : -1.0f;
}

bool GenerateSource::run(const LiveSpan& span, LiveOut& out) {
    State* st = span.track < track_count ? shared[span.track].load(std::memory_order_acquire) : nullptr;
    if (!st) return false;
    if (st->middle.load(std::memory_order_acquire) & fresh_bit) { // a new list waits: it plays from this span on
        st->front = uint8_t(st->middle.exchange(st->front, std::memory_order_acq_rel) & 3);
        st->player.use(&st->lists[st->front]);
    }
    int n = 0;
    for (unsigned k = 0; k < span.pad_count && n < int(st->pads.size()); ++k)
        st->pads[size_t(n++)] = {span.pads[k].at, int(span.pads[k].pad), span.pads[k].down};
    st->player.length(span.length);
    const bool cut = st->player.run(span.running, span.start, span.end, span.tempo, st->pads.data(), n,
                                    [&](double at, int, int note, int velocity) { out.hit(at, note, velocity, generate::GATE_PPQ); });
    st->clock.store(span.running ? float(generate::detail::wrap(span.end, generate::LOOP_PPQ)) : -1.0f, std::memory_order_relaxed);
    return cut;
}

const char* generate_feel_word(unsigned stop) { return generate::FEEL_WORD[std::min<unsigned>(stop, generate::NFEEL - 1)]; }
const char* generate_density_word(unsigned zone) { return generate::DENS_WORD[std::min<unsigned>(zone, generate::NDENS - 1)]; }
const char* generate_drum_name(unsigned drum) {
    static const char* const names[] {"KICK", "SNARE", "HATS", "GHOSTS"};
    return names[drum % 4];
}

} // namespace melodee
