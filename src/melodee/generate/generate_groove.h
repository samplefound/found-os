// Generate's grooves and punch-ins for Found OS: Generate for MPC's plugin (generate_vst.c, ~/_mpc-vst-generate at
// f732783, Generate 1.3) without its host, which is MPC's. Its statistics (gen_stats.h, Generate's own, unchanged) are
// the numbers; this file is the part of the plugin that turns them into two bars of drums and plays them: a groove from
// the seed of its number, the takes ("every take audible and new"), the densities, Feel, the lists the punch-ins play
// from, and the punch-ins themselves, decided a 32nd at a time and worked out a 16th ahead. Function for function under
// the plugin's names, with its integer and floating types, its order of operations and its random draws in its order,
// which is what lets tests/found_generate.cpp hold it to Generate's own code exactly (tools/generate_fixture.c writes
// the fixture from the plugin itself).
//
// Left out, as the plugin's answers to MPC's host that Found OS does not have: the VST2 interface, the ALSA port and
// its MIDI out (Found OS plays the hits itself, so a hit's length, the plugin's GATE_PPQ, and ending what sounds on a
// stop or a jump are the caller's), the log, the threads and the mutex handoff (publish fills a lists_t, and the audio
// side takes it with Player::use), the knob positions and the Q-Link touch filter, audioMasterAutomate and the lanes
// it reports, the state chunk, the echo guard and pad_of (Found OS knows which pad was pressed), and the screen
// corner's code and words (FX_WORD stays for the screen to use).
//
// Two sides, as in the plugin. The message side owns a Groove: rebuild() after any setting changes, then hand the
// lists_t it filled to the audio side (the plugin copied it across under a lock; here the caller keeps two and never
// writes the one the Player is reading). The audio side owns a Player: use() a new lists_t at the top of a block, then
// run() once per block with the transport and the pads pressed in it; run() calls emit for each hit due in the block,
// in time order. Nothing in Player allocates, and its per-32nd path works in fixed arrays, as the plugin's does.
//
// Exactness: every pad, velocity and 32nd is the plugin's on every build measured, and a hit's time is too, to the last
// bit, wherever the two are built alike. With Found OS's compiler and flags (g++ 12, -std=c++17 -O2, arm64) the test
// gives the same bits as the plugin's own Live III build (README.txt beside this has the measurements). So keep each
// expression's shape: a double sum split across two statements, or reordered, can move a time's last bit.
//
// Added after the plugin's 1.3 (Found OS 1.0): Timing, as Frank for the FM-1 and on the web have it (Patrick's rule that
// every version has the same features). It acts only where it isn't 0, so the plugin's fixture still holds every case.
//
// Copyright (C) 2026 Sample Found, AGPL-3.0-only like gen_stats.h beside it and the rest of Found OS (LICENSE.md).
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "melodee/generate/gen_stats.h"

namespace melodee::generate {

// ---- the drums, the takes, the densities, the grooves, Feel (generate_vst.c) ----
// The four drums the per-drum controls act on, as Generate's pads: Kick, Snare, Hats (both hi-hats, and on a ride set
// the ride and the pedal hat with them), Ghosts (the ghost kick and ghost snare). A drum only touches the pads its
// groove's set writes.
inline constexpr int NDRUM = 4;
inline constexpr int DRUM_MAXPADS = 4;
inline constexpr int DRUM_PADS[NDRUM][DRUM_MAXPADS] = {{4, -1, -1, -1}, {5, -1, -1, -1}, {6, 7, 11, 2}, {0, 8, -1, -1}};
// Take 0 is the groove's own part; take k is the k-th candidate that has hits and differs from the Original and from
// every earlier take, written against the groove's original other drums.
inline constexpr int TAKES = 21;
inline constexpr int TAKE_SEARCH = 400;
// Density thins or fills the drum's own pattern, with no randomness, in seven zones.
inline constexpr int NDENS = 7;
inline constexpr int DENS_PLAYED = 3;
inline constexpr const char* DENS_WORD[NDENS] = {"Sparsest", "Sparser", "Sparse", "As played", "Busy", "Busier", "Busiest"};
inline constexpr float DENS_KEEP[NDENS] = {0.25f, 0.5f, 0.75f, 1, 1, 1, 1}; // share of hits kept
inline constexpr float DENS_ADD[NDENS] = {0, 0, 0, 0, 0.25f, 0.5f, 1};      // hits added, per hit there
// Each groove number is a fixed beat. Never shrink this once a project is saved on a groove above the new count.
inline constexpr int GROOVES = 100;
// Feel's five stops, each a percent of the library's natural timing spread.
inline constexpr const char* FEEL_WORD[] = {"Mechanical", "Rigid", "Loose", "Sloppy", "Drunk"};
inline constexpr int FEEL_AMT[] = {0, 22, 50, 80, 125};
inline constexpr int NFEEL = 5;
// Timing: every drum but the kick (the ghost kick too), this many milliseconds early or late at any tempo.
inline constexpr int TIMING_MS = 40;

// ---- Generate's pad layout ----
// A set writes the pads in its order: kick, snare, closed hat, open hat, ghost kick, ghost snare, then the ride and the
// pedal hat where its style keeps time on them.
inline constexpr int KICK_PAD = 4;
inline constexpr int SNARE_PAD = 5;
inline constexpr int GHOST_KICK_PAD = 0;
// Akai's chromatic pad note map, pad A01 on note 36: what the plugin sends for each pad. Found OS plays the pad itself;
// the note is carried with each hit for reference.
inline constexpr uint8_t PAD_NOTE[16] = {36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51};

inline constexpr int STEPS = 32;                  // two bars of 16ths
inline constexpr double STEP_TICKS = 240.0;
inline constexpr double TICKS_PER_QUARTER = 960.0;
inline constexpr double LOOP_PPQ = 8.0;           // two bars of 4/4, in quarter notes
inline constexpr double GATE_PPQ = 0.125;         // the plugin's hit length, half a 16th (for the caller)
inline constexpr int MAX_EVENTS = 16 * STEPS;

// ---- the punch-ins (generate_vst.c, since 1.3) ----
// Pads held on Generate's own track change the drum hits while they are held. A pad's effect starts on the 16th after
// its press and stops on the 16th after its release, and plays at least one 16th. Hold on A01 latches: an effect
// pressed while Hold is down stays on, pressing it again turns it off, and Hold tapped alone clears every latch. Roll
// and Flam play on top of anything; of Fill, Strip, Half-time and the Repeats the newest pressed wins; Drop and Cut go
// last. A muted drum stays silent through all of it.
inline constexpr int FX_ROLL_SNARE = 0, FX_ROLL_SPEED = 1, FX_ROLL_KICK = 2, FX_FLAM = 3, FX_FILL_ALL = 4,
                     FX_FILL_NOHATS = 5, FX_FILL_HATS = 6, FX_STRIP = 7, FX_HALF = 8, FX_REP4 = 9, FX_REP8 = 10,
                     FX_DROP = 11, FX_CUT = 12, NFX = 13;
inline constexpr int FX_FREE = -1;
inline constexpr int FX_HOLD = -2;
// The pads, A01 first: A13 to A16 the three Rolls and Flam; A09 to A12 the three Fills and Strip; A05 to A07 Half-time
// and the two Repeats; A01 Hold, A02 Drop, A03 Cut. A04 and A08 are free.
inline constexpr int PAD_FX[16] = {FX_HOLD, FX_DROP, FX_CUT, FX_FREE, FX_HALF, FX_REP4, FX_REP8, FX_FREE,
                                   FX_FILL_ALL, FX_FILL_NOHATS, FX_FILL_HATS, FX_STRIP,
                                   FX_ROLL_SNARE, FX_ROLL_SPEED, FX_ROLL_KICK, FX_FLAM};
inline constexpr const char* FX_WORD[NFX] = {"Roll", "Roll", "Roll", "Flam", "Fill", "Fill", "Fill",
                                             "Strip", "Half-time", "Repeat", "Repeat", "Drop", "Cut"};
inline constexpr bool FX_IS_BASE(int k) { return k >= FX_FILL_ALL && k <= FX_REP8; }
// The lists the effects play from: the groove as it plays, Fill's three, Strip and Half-time.
inline constexpr int V_PLAIN = 0, V_FILL_ALL = 1, V_FILL_NOHATS = 2, V_FILL_HATS = 3, V_STRIP = 4, V_HALF = 5, NVAR = 6;
inline constexpr double SLOT = 0.125;             // a 32nd, in quarter notes
inline constexpr int SLOTS = 64;                  // a loop's 32nds
inline constexpr double HALF_SLOT = SLOT / 2;
inline constexpr double GRID_PPQ = 0.25;          // presses and releases land on 16ths
inline constexpr double LEAD_PPQ = 0.25;          // a 32nd is worked out this far ahead: Feel's early hits and Flam's lead
inline constexpr double FLAM_S = 0.025;           // Flam's grace hit, this far ahead of its snare at FLAM_VEL of its velocity
inline constexpr double FLAM_VEL = 0.45;
inline constexpr int MAX_PEND = 512;
inline constexpr int MAX_SLOT_HITS = 80;

// ---- the plugin's types, as it has them ----
struct groove_t { uint8_t vel[16][STEPS]; char name[32]; };      // vel 0 = rest, else 1..100
struct event_t { double ppq; uint8_t pad, note, vel; };
struct events_t { int n; event_t ev[MAX_EVENTS]; };
struct sev_t { double d; uint8_t pad, note, vel; };               // a hit by its 32nd, d off it
struct slotted_t { int first[SLOTS + 1]; sev_t ev[MAX_EVENTS]; };
struct lists_t { slotted_t v[NVAR]; uint8_t silent[16]; int timing = 0; };   // silent: a muted drum's pads; timing: ms
struct hit_t { double t; uint8_t pad, note, vel; bool grace = false; };
// The plugin's pend_t carries no pad, since it sends the note; Found OS plays the pad, so it is kept here. Nothing
// reads it but emit.
struct pend_t { double t, slot; uint8_t pad, note, vel; bool grace = false; };   // grace: Flam's, ahead of its snare
// An effect's times are on the clock (song position plus clk_off), which keeps running across a sequence's loop, so a
// pad held through the loop point keeps playing. src is where it started in the groove's loop, for the Repeats.
struct fx_t { double start, end, src; uint32_t seq; char on, latched, consumed; };

// The controls. Only these decide what plays, as in the plugin, where every sound follows from the knob positions.
struct Settings {
    int groove = 0;            // 0 .. GROOVES - 1, shown as groove + 1
    int stop = 0;              // Feel, 0 .. NFEEL - 1 (FEEL_WORD)
    int take[NDRUM] {};        // 0 Original, 1 .. TAKES - 1
    int dens[NDRUM] = {DENS_PLAYED, DENS_PLAYED, DENS_PLAYED, DENS_PLAYED};
    int mute[NDRUM] {};
    int timing = 0;            // -TIMING_MS .. TIMING_MS
};

// The plugin's rule for a new groove (Worn PK's call, 2026-09-27): it starts clean, takes to Original, densities to As
// played, mutes off. Not on a project's restore, which brings back the saved controls as they were.
inline void reset_drums(Settings& s) {
    for (int d = 0; d < NDRUM; d++) { s.take[d] = 0; s.dens[d] = DENS_PLAYED; s.mute[d] = 0; }
}

// The message side of the plugin's gen_t: the groove as Generate writes it, after its takes, and what plays.
struct Groove {
    groove_t groove {};        // groove number `index` as Generate writes it
    groove_t taken {};         // after the takes, before the densities
    groove_t play {};          // after the takes and densities: what plays
    int index = -1, set = 0, stop = 0, feel = 0;   // set: GEN_SETS entry; stop: Feel zone; feel: its percent
    int take[NDRUM] {}, dens[NDRUM] = {DENS_PLAYED, DENS_PLAYED, DENS_PLAYED, DENS_PLAYED}, mute[NDRUM] {};
    uint32_t rng = 1;
    events_t scratch_e {}, scratch_h {};           // publish's working lists (the plugin's malloc'd tmp)
    groove_t scratch_v {};
};

// ---- Generate's engine, ported ----
namespace detail {
inline uint32_t rng_next(Groove& g) {
    uint32_t x = g.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return g.rng = x;
}
inline double rand01(Groove& g) { return (rng_next(g) >> 8) * (1.0 / 16777216.0); }

inline int pad_has_hits(const groove_t& gr, int pad) {
    for (int s = 0; s < STEPS; s++)
        if (gr.vel[pad][s]) return 1;
    return 0;
}

// Generate's genPadRow: one pad's row in gr from set S, conditioned on gr's pads flagged in ctx.
inline void gen_pad_row(Groove& g, groove_t& gr, int idx, const int ctx[16], const genset_t* S) {
    uint8_t row[STEPS] = {0};
    for (int s = 0; s < STEPS; s++) {
        double p = S->base[idx][s];
        for (int b = 0; b < 16; b++)
            if (b != idx && ctx[b] && gr.vel[b][s]) p *= S->lift[idx][b];
        if (p < 0) p = 0;
        if (p > 1) p = 1;
        if (rand01(g) < p) {
            double v = S->vel[idx][s] > 0 ? S->vel[idx][s] : 0.7;
            v += rand01(g) * 0.16 - 0.08;
            if (v < 0.1) v = 0.1;
            if (v > 1) v = 1;
            row[s] = uint8_t(std::lround(v * 100));
        }
    }
    std::memcpy(gr.vel[idx], row, sizeof row);
}

// The plugin draws the adjective's number and then the noun's inside one snprintf's arguments, an order C leaves
// unspecified. Its builds take them left to right (clang, and gcc 12 for arm64 and armhf, checked 2026-11-28), and so
// does Generate's page, so here they are two statements in that order.
inline void random_name(Groove& g, char* out, size_t len) {
    uint32_t adj = rng_next(g);
    uint32_t noun = rng_next(g);
    std::snprintf(out, len, "%s_%s", NAME_ADJ[adj % NAME_ADJ_N], NAME_NOUN[noun % NAME_NOUN_N]);
}

// Generate's pickSet: a style evenly, then that style's sets by how many performances each was measured from.
inline int pick_set(Groove& g) {
    int st = int(rand01(g) * GEN_STYLES_N), total = 0, last = 0;
    if (st >= GEN_STYLES_N) st = GEN_STYLES_N - 1;
    for (int i = 0; i < GEN_SETS_N; i++)
        if (GEN_SETS[i].style == st) total += GEN_SETS[i].n;
    double r = rand01(g) * total;
    for (int i = 0; i < GEN_SETS_N; i++) {
        if (GEN_SETS[i].style != st) continue;
        last = i;
        r -= GEN_SETS[i].n;
        if (r < 0) return i;
    }
    return last;
}

// Generate's generateGroove: the whole groove from one set, its pads in its order, each seeing the ones already placed.
inline void generate_groove(Groove& g) {
    const genset_t* S = &GEN_SETS[g.set];
    int ctx[16] = {0};
    for (int b = 0; b < 16; b++) {
        int writes = 0;
        for (int k = 0; k < S->order_n; k++) writes |= S->order[k] == b;
        ctx[b] = !writes && pad_has_hits(g.groove, b);
    }
    for (int k = 0; k < S->order_n; k++) {
        gen_pad_row(g, g.groove, S->order[k], ctx, S);
        ctx[S->order[k]] = 1;
    }
    random_name(g, g.groove.name, sizeof g.groove.name);
}

inline uint32_t mix32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x ? x : 1;
}

// The drum's pads that the groove's set writes, in the order it writes them.
inline int drum_pads(const Groove& g, int drum, int out[DRUM_MAXPADS]) {
    const genset_t* S = &GEN_SETS[g.set];
    int n = 0;
    for (int k = 0; k < S->order_n; k++)
        for (int j = 0; j < DRUM_MAXPADS; j++)
            if (DRUM_PADS[drum][j] == S->order[k]) out[n++] = S->order[k];
    return n;
}

// A take: the drum's pads written again from a seed of groove, drum and take alone, against the groove's original
// other drums, each pad seeing the ones already rewritten.
inline void write_candidate(Groove& g, int drum, int seed, uint8_t out[DRUM_MAXPADS][STEPS]) {
    groove_t t = g.groove;
    int pads[DRUM_MAXPADS], np = drum_pads(g, drum, pads), ctx[16];
    for (int k = 0; k < np; k++) std::memset(t.vel[pads[k]], 0, STEPS);
    for (int b = 0; b < 16; b++) ctx[b] = pad_has_hits(t, b);
    g.rng = mix32(uint32_t(g.index + 1) * 0x9e3779b1u ^ uint32_t(drum + 1) * 0x85ebca6bu ^
                  uint32_t(seed) * 0xc2b2ae35u ^ 0x5346476eu);
    std::memset(out, 0, DRUM_MAXPADS * STEPS);
    for (int k = 0; k < np; k++) {
        gen_pad_row(g, t, pads[k], ctx, &GEN_SETS[g.set]);
        ctx[pads[k]] = 1;
        std::memcpy(out[k], t.vel[pads[k]], STEPS);
    }
}

// Take `take` (1 .. TAKES - 1) of a drum: the take-th candidate that has hits and differs from the Original and from
// every take before it, so every take is audible and new.
inline void apply_take(Groove& g, int drum, int take) {
    uint8_t orig[DRUM_MAXPADS][STEPS] = {{0}}, cand[DRUM_MAXPADS][STEPS], kept[TAKES][DRUM_MAXPADS][STEPS];
    int pads[DRUM_MAXPADS], np = drum_pads(g, drum, pads);
    for (int k = 0; k < np; k++) std::memcpy(orig[k], g.groove.vel[pads[k]], STEPS);
    int found = 0;
    for (int seed = 1; seed <= TAKE_SEARCH && found < take; seed++) {
        write_candidate(g, drum, seed, cand);
        int any = 0;
        for (int k = 0; k < np; k++) for (int s = 0; s < STEPS; s++) any |= cand[k][s];
        if (!any || !std::memcmp(cand, orig, sizeof cand)) continue;
        int dup = 0;
        for (int f = 0; f < found && !dup; f++) dup = !std::memcmp(cand, kept[f], sizeof cand);
        if (dup) continue;
        std::memcpy(kept[found++], cand, sizeof cand);
    }
    if (!found) return;   // never measured to happen; the Original stays
    for (int k = 0; k < np; k++) std::memcpy(g.play.vel[pads[k]], kept[found - 1][k], STEPS);
}

// Density: thin by dropping the drum's least typical hits first, or fill by adding hits where the library says the
// drum most often plays, never two of its pads on one step. No randomness, so a zone always gives the same pattern.
inline void apply_density(Groove& g, int drum, int zone) {
    const genset_t* S = &GEN_SETS[g.set];
    struct { int pad, step; float score; } c[DRUM_MAXPADS * STEPS];
    int pads[DRUM_MAXPADS], np = drum_pads(g, drum, pads), n = 0, hits = 0;
    for (int k = 0; k < np; k++)
        for (int s = 0; s < STEPS; s++) hits += g.play.vel[pads[k]][s] > 0;
    if (zone < DENS_PLAYED) {
        int keep = int(std::ceil(hits * DENS_KEEP[zone]));   // float, as the plugin's ceilf
        for (int k = 0; k < np; k++) {
            int p = pads[k];
            for (int s = 0; s < STEPS; s++)
                if (g.play.vel[p][s]) { c[n].pad = p; c[n].step = s; c[n].score = S->base[p][s]; n++; }
        }
        while (n > keep) {   // drop the weakest, the later step on a tie
            int w = 0;
            for (int i = 1; i < n; i++)
                if (c[i].score < c[w].score || (c[i].score == c[w].score && c[i].step > c[w].step)) w = i;
            g.play.vel[c[w].pad][c[w].step] = 0;
            c[w] = c[--n];
        }
    } else if (zone > DENS_PLAYED) {
        int add = int(std::ceil((hits > 2 ? hits : 2) * DENS_ADD[zone]));   // float, as ceilf
        for (int s = 0; s < STEPS; s++) {
            int taken = 0;
            for (int k = 0; k < np; k++) taken |= g.play.vel[pads[k]][s] > 0;
            if (taken) continue;
            for (int k = 0; k < np; k++) {
                int p = pads[k];
                if (S->base[p][s] > 0) { c[n].pad = p; c[n].step = s; c[n].score = S->base[p][s]; n++; }
            }
        }
        for (int a = 0; a < add && n > 0; a++) {   // the strongest, the earlier step on a tie
            int w = 0;
            for (int i = 1; i < n; i++)
                if (c[i].score > c[w].score || (c[i].score == c[w].score && c[i].step < c[w].step)) w = i;
            int p = c[w].pad, s = c[w].step;
            double v = S->vel[p][s] > 0 ? S->vel[p][s] : 0.7;
            g.play.vel[p][s] = uint8_t(std::lround(v * 100));
            for (int i = 0; i < n;)   // one pad of a drum per step
                if (c[i].step == s) c[i] = c[--n];
                else i++;
        }
    }
}

inline uint8_t vel_to_midi(int v) {
    long m = std::lround(v * 127.0 / 100.0);
    return uint8_t(m < 1 ? 1 : m > 127 ? 127 : m);
}

inline int pad_muted(const int mute[NDRUM], int pad) {
    for (int d = 0; d < NDRUM; d++)
        if (mute[d]) for (int j = 0; j < DRUM_MAXPADS; j++) if (DRUM_PADS[d][j] == pad) return 1;
    return 0;
}

inline int is_hat(int pad) {
    for (int j = 0; j < DRUM_MAXPADS; j++) if (DRUM_PADS[2][j] == pad) return 1;
    return 0;
}
inline double wrap(double x, double m) { double r = std::fmod(x, m); return r < 0 ? r + m : r; }
} // namespace detail

// Timing: how far the hit at `t` (quarter notes) moves at this tempo. The kick stays. A hit never leaves its bar, and one
// past a bar's last 32nd is the next bar's first, played early by Feel. So an early Timing leaves the first beat where
// it is, and a late one stops a tick of the sequencer's (96 to the quarter) short of the bar line: a groove printed,
// recorded or left after any bar holds each hit as often as with no Timing. The FM-1 holds hits to the two bars, which
// its grooves always play; a sequence here can be one bar, or three.
inline double timing_shift(double t, int pad, int timing, double tempo) {
    if (!timing || pad == KICK_PAD) return 0;
    const double bar = LOOP_PPQ / 2, at = detail::wrap(t, LOOP_PPQ), to = at + timing * tempo / 60000.0;
    const double first = at < bar - SLOT + 1e-9 ? 0 : bar, last = first + bar - 1.0 / 96.0;
    return (timing < 0 ? std::fmin(at, std::fmax(to, first)) : std::fmax(at, std::fmin(to, last))) - at;
}

// Found OS 1.0.1. Feel plays some of the second bar's first hits a hair ahead of its bar line (11 of them across the 100
// grooves, by a 27th of a beat at most). In a sequence that isn't a whole number of the groove's two bars, its last bar
// would end on the first hit of a bar that never comes. There, and only there, such a hit plays on its bar line; over
// two bars, four or eight the groove plays as it always has. `length` in quarter notes, 0 not known.
inline bool bars_apart(double length) { return length > 0 && std::fabs(detail::wrap(length + 1e-6, LOOP_PPQ)) > 1e-3; }
inline double on_its_bar(double t, bool apart) {
    const double bar = LOOP_PPQ / 2;
    return apart && t < bar && t >= bar - HALF_SLOT ? bar : t;
}

// Generate's genNoise: a fixed per-hit jitter, so the same groove keeps the same feel.
inline double gen_noise(int i, int s) {
    double x = std::sin(i * 374761.0 + s * 668265.0 + 9.13) * 43758.5453;
    return (x - std::floor(x)) * 2.0 - 1.0;
}

// Groove number `index`, always the same beat: the set and the generator both run from a seed of the number alone.
// Changing the statistics, the set choice, the generator or this hash renumbers every groove, which brings a saved
// project back on a different beat.
inline void load_groove(Groove& g, int index) {
    uint32_t x = uint32_t(index + 1) * 0x9e3779b1u ^ 0x5346476eu;
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    g.rng = x ? x : 1;
    g.set = detail::pick_set(g);
    std::memset(&g.groove, 0, sizeof g.groove);
    detail::generate_groove(g);
    g.index = index;
}

inline void set_stop(Groove& g, int stop) {
    g.stop = stop;
    g.feel = FEEL_AMT[stop];
}

// What plays: the groove, each drum's take, then each drum's density.
inline void build_play(Groove& g) {
    g.play = g.groove;
    for (int d = 0; d < NDRUM; d++)
        if (g.take[d]) detail::apply_take(g, d, g.take[d]);
    g.taken = g.play;
    for (int d = 0; d < NDRUM; d++)
        if (g.dens[d] != DENS_PLAYED) detail::apply_density(g, d, g.dens[d]);
}

// The playing groove with some drums' densities replaced (zone -1 keeps the drum's own), for Fill and Strip: each
// drum from its take, as the controls would give it.
inline void build_variant(Groove& g, const int8_t zone[NDRUM], groove_t& out) {
    groove_t saved = g.play;
    g.play = g.taken;
    for (int d = 0; d < NDRUM; d++) {
        int z = zone[d] < 0 ? g.dens[d] : zone[d];
        if (z != DENS_PLAYED) detail::apply_density(g, d, z);
    }
    out = g.play;
    g.play = saved;
}

// Generate's activeEvents: Feel moves each hit by its pad's measured timing spread, and by where that pad sits against
// the kick in its set. A muted drum's hits are left out.
inline void build_events(const groove_t& gr, const genset_t* S, int feel, const int mute[NDRUM], events_t& out) {
    double amt = feel / 100.0;
    out.n = 0;
    for (int pad = 0; pad < 16; pad++)
        for (int s = 0; s < STEPS; s++) {
            if (detail::pad_muted(mute, pad)) break;
            int v = gr.vel[pad][s];
            if (!v) continue;
            double tick = s * STEP_TICKS;
            if (amt > 0) {
                tick += gen_noise(pad, s) * S->offstd[pad] * amt + (S->offmean[pad] - S->offmean[KICK_PAD]) * amt;
                if (tick < 0) tick = 0;
            }
            out.ev[out.n++] = event_t{tick / TICKS_PER_QUARTER, uint8_t(pad), PAD_NOTE[pad], detail::vel_to_midi(v)};
        }
}

// A list by its 32nds: each hit goes to the 32nd nearest it, d being how far it sits off that 32nd.
inline void slot_list(const events_t& in, slotted_t& out) {
    int count[SLOTS] = {0}, at[SLOTS], slot[MAX_EVENTS];
    for (int k = 0; k < in.n; k++) {
        int j = int(std::lround(in.ev[k].ppq / SLOT));
        slot[k] = j;
        count[((j % SLOTS) + SLOTS) % SLOTS]++;
    }
    out.first[0] = 0;
    for (int j = 0; j < SLOTS; j++) { out.first[j + 1] = out.first[j] + count[j]; at[j] = out.first[j]; }
    for (int k = 0; k < in.n; k++) {
        int j = ((slot[k] % SLOTS) + SLOTS) % SLOTS;
        out.ev[at[j]++] = sev_t{in.ev[k].ppq - slot[k] * SLOT, in.ev[k].pad, in.ev[k].note, in.ev[k].vel};
    }
}

// Half-time, the FM-1's: the hats keep time, and kick, snare and ghosts stretch each bar's first half across the bar,
// so the snare on 2 lands on 3. A hit belongs to the bar of its nearest 32nd.
inline void half_time(const events_t& in, events_t& out) {
    out.n = 0;
    for (int k = 0; k < in.n; k++) {
        event_t e = in.ev[k];
        if (!detail::is_hat(e.pad)) {
            double b = std::floor((e.ppq + HALF_SLOT) / 4) * 4, x = e.ppq - b;
            if (x >= 2 - HALF_SLOT) continue;
            e.ppq = detail::wrap(b + 2 * x, LOOP_PPQ);
        }
        out.ev[out.n++] = e;
    }
}

// The lists the audio side plays from (the plugin's publish, less its lanes and handoff). Fill pushes its drums to
// Busiest, as the FM-1's Fill does; Strip takes every drum to Sparsest.
inline void publish(Groove& g, lists_t& out) {
    events_t& e = g.scratch_e;
    events_t& h = g.scratch_h;
    const genset_t* S = &GEN_SETS[g.set];
    build_events(g.play, S, g.feel, g.mute, e);
    slot_list(e, out.v[V_PLAIN]);
    half_time(e, h);
    slot_list(h, out.v[V_HALF]);
    static constexpr int8_t ZONE[4][NDRUM] = {{6, 6, 6, 6}, {6, 6, -1, 6}, {-1, -1, 6, -1}, {0, 0, 0, 0}};
    for (int k = 0; k < 4; k++) {
        build_variant(g, ZONE[k], g.scratch_v);
        build_events(g.scratch_v, S, g.feel, g.mute, h);
        slot_list(h, out.v[V_FILL_ALL + k]);
    }
    for (int pad = 0; pad < 16; pad++) out.silent[pad] = uint8_t(detail::pad_muted(g.mute, pad));
}

// The message side's one call: the groove for `s`, and the lists that play it. Out of range controls are held to their
// ends, as the plugin's zones are. Every result follows from the settings alone (each take is searched from its own
// seed), so this gives what any order of the plugin's knob moves ending on `s` gives.
inline void rebuild(Groove& g, const Settings& s, lists_t& out) {
    auto clamp = [](int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; };
    int index = clamp(s.groove, 0, GROOVES - 1);
    if (index != g.index) load_groove(g, index);
    set_stop(g, clamp(s.stop, 0, NFEEL - 1));
    for (int d = 0; d < NDRUM; d++) {
        g.take[d] = clamp(s.take[d], 0, TAKES - 1);
        g.dens[d] = clamp(s.dens[d], 0, NDENS - 1);
        g.mute[d] = s.mute[d] ? 1 : 0;
    }
    build_play(g);
    publish(g, out);
    out.timing = clamp(s.timing, -TIMING_MS, TIMING_MS);
}

// ---- punch-ins: what a 32nd plays ----
// Roll's velocity at song position T, e quarter notes after its start, as the FM-1's gen_play.c: the snare (or the
// kick) on every 16th, 50 climbing to 127 over sixteen of them; or the snare speeding up, 8ths for two beats, 16ths
// for one, then 32nds, 50 to 127 over a bar. 0 = no hit.
inline int on_grid(double t, double grid) { return std::fabs(t / grid - std::floor(t / grid + 0.5)) < 1e-6; }
inline int roll_vel(int k, double T, double e) {
    if (e < -1e-9) return 0;
    if (k == FX_ROLL_SPEED) {
        if (!on_grid(T, e < 2 - 1e-9 ? 0.5 : e < 3 - 1e-9 ? 0.25 : 0.125)) return 0;
        long t = std::lround(e * TICKS_PER_QUARTER), bar = 4 * long(TICKS_PER_QUARTER);
        return 50 + int((77 * (t < bar ? t : bar) + bar / 2) / bar);
    }
    if (!on_grid(T, GRID_PPQ)) return 0;
    long c = std::lround(e / GRID_PPQ);
    return 50 + int((77 * (c < 16 ? c : 16) + 8) / 16);
}

// A pad pressed or let go in a block, at its song position (the plugin's block start plus its frames times the rate).
struct PadEvent { double t; int pad; bool down; };

// The audio side of the plugin's gen_t: the punch-ins and the 32nds worked out ahead.
class Player {
public:
    // The lists to play from, taken at the top of a block as the plugin takes a publish: a 32nd worked out from the old
    // lists plays from the new ones, and one already heard stays heard. `l` must stay valid until the next use().
    void use(const lists_t* l) {
        const int was = live->timing;
        live = l ? l : &no_lists();
        double from = playing ? (std::floor((next_ppq - HALF_SLOT) / SLOT) + 1) * SLOT : next_slot;
        if (!was && !live->timing) {
            npend = 0;
        } else {   // Timing: a late hit of a 32nd already behind still plays, and one played early isn't played again
            for (int k = 0; k < npend;)
                if (playing && pend[k].slot < from - 1e-9) k++;
                else pend[k] = pend[--npend];
            once = true;
            if (playing && was != live->timing) turned = next_ppq;
        }
        next_slot = from;
    }

    // The sequence's length, quarter notes, before run(): bars_apart() above. Hits already worked out stay where they are.
    void length(double quarters) { apart = bars_apart(quarters); }

    // One block, as the plugin's run(): the transport, then the pads at their own moments in it, then every hit due in
    // [start, end) through emit(t, pad, note, vel) in time order. Nothing sounds before position 0, so a count-in stays
    // silent. A stop ends every effect and forgets held pads. Returns true where the plugin ends every note it holds
    // (a stop after playing, or a jump), which here is the caller's to do.
    template <class Emit>
    bool run(bool play, double start, double end, double tempo, const PadEvent* in, int nin, Emit&& emit) {
        if (!play) {
            bool cut = playing;
            playing = 0;
            fx_clear();   // a pad let go while stopped is forgotten with the rest
            return cut;
        }
        bool cut = false;
        if (!playing) start_at(start);
        else if (std::fabs(start - next_ppq) > 0.01) { jump(next_ppq, start); cut = true; }   // relocated or looped
        playing = 1;
        next_ppq = end;
        for (int k = 0; k < nin; k++) {   // the plugin's midi_in
            int pad = in[k].pad;
            if (pad < 0 || pad > 15) continue;
            if (in[k].down) {
                pressed[pad] = true;
                fx_down(PAD_FX[pad], in[k].t);
            } else {
                bool was = pressed[pad];
                pressed[pad] = false;
                if (was) fx_up(PAD_FX[pad], in[k].t);
            }
            // An early Timing: what the press brings in on the next 16th may be due already. It plays now, as on a turn.
            if (live->timing < 0) { once = true; turned = std::fmax(turned, in[k].t); }
        }
        // An early Timing needs its 32nds worked out that much sooner.
        const double lead = LEAD_PPQ + (live->timing < 0 ? -live->timing * tempo / 60000.0 : 0);
        while (next_slot - lead < end) {
            open_slot(next_slot, tempo);
            next_slot += SLOT;
        }
        int nd = 0;
        for (int k = 0; k < npend;)
            if (pend[k].t < end) {
                if (pend[k].t >= start && pend[k].t >= 0) due[nd++] = pend[k];
                pend[k] = pend[--npend];
            } else {
                k++;
            }
        for (int a = 1; a < nd; a++)   // in time order, so a flam's grace hit never cuts off its snare
            for (int b = a; b > 0 && due[b].t < due[b - 1].t; b--) { pend_t x = due[b]; due[b] = due[b - 1]; due[b - 1] = x; }
        for (int k = 0; k < nd; k++) {
            if (!due[k].grace && due[k].slot > heard[due[k].pad]) heard[due[k].pad] = due[k].slot;
            emit(due[k].t, due[k].pad, due[k].note, due[k].vel);
        }
        double c = start + clk_off;   // the plugin's fx_show: an effect past its end is over
        for (auto& f : pfx)
            if (f.on && c >= f.end - 1e-9) f.on = 0;
        return cut;
    }

    // The transport's two moves, as run() makes them: playing from `pos` (every effect cleared, the clock at the song
    // position), and a jump from `from`, where the last block ended, to `to` (the clock runs on through it).
    void start_at(double pos) {
        fx_clear();
        clk_off = 0;
        restart_slots(pos);
    }
    void jump(double from, double to) {
        clk_off += from - to;
        restart_slots(to);
    }

    // The hits the 32nd at song position T plays, given the effects on then; `out` holds MAX_SLOT_HITS.
    int slot_hits(double T, double tempo, hit_t* out) const {
        double c = T + clk_off;
        int act[NFX], base = -1, n = 0;
        for (int k = 0; k < NFX; k++) {
            act[k] = fx_active(pfx[k], c);
            if (act[k] && FX_IS_BASE(k) && (base < 0 || pfx[k].seq > pfx[base].seq)) base = k;
        }
        if (act[FX_CUT]) return 0;
        const slotted_t* L = &live->v[V_PLAIN];
        double q = detail::wrap(T, LOOP_PPQ);
        if (base == FX_REP4 || base == FX_REP8) {   // the beat (or 8th) it was pressed on, again
            const fx_t& f = pfx[base];
            q = detail::wrap(f.src + detail::wrap(c - f.start, base == FX_REP4 ? 1.0 : 0.5), LOOP_PPQ);
        } else if (base >= 0) {
            L = &live->v[base == FX_HALF ? V_HALF : V_FILL_ALL + (base - FX_FILL_ALL)];
        }
        int j = int(std::lround(q / SLOT)) % SLOTS;
        for (int i = L->first[j]; i < L->first[j + 1] && n < MAX_SLOT_HITS; i++)
            out[n++] = hit_t{T + (apart && j == SLOTS / 2 && L->ev[i].d < 0 ? 0 : L->ev[i].d), L->ev[i].pad, L->ev[i].note, L->ev[i].vel};
        for (int k = FX_ROLL_SNARE; k <= FX_ROLL_KICK; k++) {
            if (!act[k]) continue;
            int pad = k == FX_ROLL_KICK ? KICK_PAD : SNARE_PAD, v = roll_vel(k, T, c - pfx[k].start), has = 0;
            if (live->silent[pad] || !v) continue;
            for (int i = 0; i < n;)   // two hits of one drum on one 32nd: the louder plays
                if (out[i].pad == pad && out[i].vel <= v) out[i] = out[--n];
                else has |= out[i++].pad == pad;
            if (!has && n < MAX_SLOT_HITS) out[n++] = hit_t{T, uint8_t(pad), PAD_NOTE[pad], uint8_t(v)};
        }
        if (live->timing)   // after each hit has its 32nd, so Timing never changes what a punch-in does
            for (int i = 0; i < n; i++) out[i].t += timing_shift(out[i].t, out[i].pad, live->timing, tempo);
        if (act[FX_FLAM]) {
            double lead = FLAM_S * tempo / 60.0;
            for (int i = 0, m = n; i < m && n < MAX_SLOT_HITS; i++)
                if (out[i].pad == SNARE_PAD) {
                    long v = std::lround(out[i].vel * FLAM_VEL);
                    out[n++] = hit_t{out[i].t - lead, SNARE_PAD, out[i].note, uint8_t(v < 1 ? 1 : v), true};
                }
        }
        if (act[FX_DROP]) {
            for (int i = 0; i < n;)
                if (out[i].pad == KICK_PAD || out[i].pad == GHOST_KICK_PAD) out[i] = out[--n];
                else i++;
        }
        return n;
    }

    // Every effect off and every latch gone, as on a start or a stop.
    void fx_clear() {
        std::memset(pfx, 0, sizeof pfx);
        hold_down = hold_used = 0;
        for (auto& p : pressed) p = false;
    }

    // Effect k (FX_*, FX_HOLD or FX_FREE) pressed or let go at song position t: the FM-1's hold rules, from the
    // mockup's down() and release(). The 32nds this changes are worked out again.
    void fx_down(int k, double t) {
        if (k == FX_FREE) return;
        if (k == FX_HOLD) { hold_down = 1; hold_used = 0; return; }
        fx_t& f = pfx[k];
        double b = next_grid(t);
        if (f.on && f.latched && f.end > 1e300) {   // a latched effect's pad again: off
            fx_end(f, t);
            f.consumed = 1;
            return;
        }
        f = fx_t{b + clk_off, INFINITY, detail::wrap(b, LOOP_PPQ), ++seq, 1, hold_down, 0};
        if (hold_down) hold_used = 1;
        reopen(b);
    }
    void fx_up(int k, double t) {
        if (k == FX_FREE) return;
        if (k == FX_HOLD) {
            hold_down = 0;
            if (!hold_used)
                for (int j = 0; j < NFX; j++)
                    if (pfx[j].on && pfx[j].latched && pfx[j].end > 1e300) fx_end(pfx[j], t);
            return;
        }
        fx_t& f = pfx[k];
        if (!f.on) return;
        if (f.consumed) { f.consumed = 0; return; }
        if (hold_down) { f.latched = 1; hold_used = 1; }
        if (!f.latched) fx_end(f, t);
    }

    // Effect k's state, for a screen: on, its start and end on the clock (song position plus clock_offset()).
    const fx_t& effect(int k) const { return pfx[k]; }
    double clock_offset() const { return clk_off; }

private:
    static const lists_t& no_lists() { static const lists_t none {}; return none; }
    static int fx_active(const fx_t& f, double c) { return f.on && c >= f.start - 1e-9 && c < f.end - 1e-9; }
    static double next_grid(double t) { return std::ceil((t - 1e-9) / GRID_PPQ) * GRID_PPQ; }

    void open_slot(double T, double tempo) {
        hit_t h[MAX_SLOT_HITS];
        int n = slot_hits(T, tempo, h);
        for (int i = 0; i < n && npend < MAX_PEND; i++) {
            if ((once || live->timing) && T <= heard[h[i].pad] + 1e-9) continue;
            // Play pressed part way through the groove: the first 32nd is never lost to an early Timing.
            if (live->timing && !h[i].grace && T <= started + 1e-9 && h[i].t < started) h[i].t = started;
            // Turned earlier just as this one was due: it plays now, or it would be skipped.
            if (!h[i].grace && h[i].t < turned) h[i].t = turned;
            pend[npend++] = pend_t{h[i].t, T, h[i].pad, h[i].note, h[i].vel, h[i].grace};
        }
    }
    // A press or release changes what the 32nds from b on play: forget what was worked out for them.
    void reopen(double b) {
        for (int k = 0; k < npend;)
            if (pend[k].slot >= b - 1e-9) pend[k] = pend[--npend];
            else k++;
        if (next_slot > b) next_slot = b;
    }
    // After a start or a jump: the first 32nd whose hits can fall at or after `start`.
    void restart_slots(double start) {
        npend = 0;
        started = start;
        once = false;
        turned = -INFINITY;
        for (double& h : heard) h = -INFINITY;
        next_slot = (std::floor((start - HALF_SLOT) / SLOT) + 1) * SLOT;
    }
    void fx_end(fx_t& f, double t) {
        double b = next_grid(t), min = f.start - clk_off + GRID_PPQ;   // at least one 16th
        if (b < min - 1e-9) b = min;
        f.end = b + clk_off;
        reopen(b);
    }

    const lists_t* live = &no_lists();
    fx_t pfx[NFX] {};
    char hold_down = 0, hold_used = 0;
    uint32_t seq = 0;
    double clk_off = 0, next_slot = 0, next_ppq = 0;
    int playing = 0, npend = 0;
    double started = 0, turned = -INFINITY, heard[16] {};   // where it began, the last turn of Timing or press, the last
                                                            // 32nd each pad was heard for (Timing)
    bool apart = false;                 // the sequence isn't whole pairs of bars (length())
    bool once = false;                  // Timing was on: a 32nd heard isn't played again
    bool pressed[16] {};       // the plugin's pressed[], by pad: a release counts only after a press while playing
    pend_t pend[MAX_PEND] {};
    pend_t due[MAX_PEND] {};
};

} // namespace melodee::generate
