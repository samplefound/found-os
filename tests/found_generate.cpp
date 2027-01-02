// SPDX-License-Identifier: AGPL-3.0-only
// Found OS's port of Generate's engine (src/melodee/generate/generate_groove.h) against Generate for MPC's own plugin
// code: tests/generate_fixture.h holds what the plugin itself writes, publishes and plays, written by
// tools/generate_fixture.c. The cases and the hashing here and there must stay in step: change both or neither.
// Everything is held exactly but a hit's time, which is held to a millionth of a quarter note in each case and to its
// last bit over the whole run on an arm64 Mac, where the fixture is written (the plugin's own builds differ in the last
// bit; see the fixture). Build it with -ffp-contract=off, as the fixture is built.
#include "melodee/generate/generate_groove.h"
#include "generate_fixture.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

using namespace melodee::generate;
using u64 = unsigned long long;

namespace {
constexpr u64 basis = 1469598103934665603ULL;
void fnv(u64& h, const void* p, size_t n) { auto b = static_cast<const unsigned char*>(p); for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ULL; } }
void fnv1(u64& h, int v) { unsigned char b = (unsigned char)v; fnv(h, &b, 1); }
void fnvd(u64& h, double d) { fnv(h, &d, sizeof d); }
u64 hb = basis;   // every time's own bits, in the order hashed
void fnvt(u64& h, double t) { long long u = std::llround(t * 1e6); fnv(h, &u, sizeof u); fnvd(hb, t); }

// ---- the cases, as tools/generate_fixture.c has them ----
enum { ACT_END = -9, ACT_STOP = -1, ACT_JUMP = -2, ACT_LISTS = -3 };
struct act_t { double c; int pad, down; double to; };   // c: on the clock, in quarter notes
struct script_t { const char* name; act_t a[32]; };
#define D(c, p) {c, p, 1, 0}
#define U(c, p) {c, p, 0, 0}
#define STOP(c) {c, ACT_STOP, 0, 0}
#define JUMP(c, to) {c, ACT_JUMP, 0, to}
#define LISTS(c) {c, ACT_LISTS, 0, 0}
#define END {0, ACT_END, 0, 0}
const script_t SCRIPTS[] = {
    {"A01 Hold alone", {D(1.1, 0), U(5.6, 0), END}},
    {"A02 Drop held", {D(1.1, 1), U(5.6, 1), END}},
    {"A03 Cut held", {D(1.1, 2), U(5.6, 2), END}},
    {"A04 free", {D(1.1, 3), U(5.6, 3), END}},
    {"A05 Half-time held", {D(1.1, 4), U(5.6, 4), END}},
    {"A06 Repeat 1/4 held", {D(1.1, 5), U(5.6, 5), END}},
    {"A07 Repeat 1/8 held", {D(1.1, 6), U(5.6, 6), END}},
    {"A08 free", {D(1.1, 7), U(5.6, 7), END}},
    {"A09 Fill held", {D(1.1, 8), U(5.6, 8), END}},
    {"A10 Fill, no hats, held", {D(1.1, 9), U(5.6, 9), END}},
    {"A11 Fill, hats, held", {D(1.1, 10), U(5.6, 10), END}},
    {"A12 Strip held", {D(1.1, 11), U(5.6, 11), END}},
    {"A13 Roll held", {D(1.1, 12), U(5.6, 12), END}},
    {"A14 Roll speeding up, held", {D(1.1, 13), U(5.6, 13), END}},
    {"A15 Roll, kick, held", {D(1.1, 14), U(5.6, 14), END}},
    {"A16 Flam held", {D(1.1, 15), U(5.6, 15), END}},
    {"taps shorter than a 16th", {D(2.05, 8), U(2.1, 8), D(4.0, 12), U(4.0, 12), END}},
    {"Repeat 1/4 off the beat", {D(1.3, 5), U(5.2, 5), END}},
    {"Repeat 1/8 off the beat", {D(2.6, 6), U(4.9, 6), END}},
    {"held across the loop point", {D(6.0, 13), D(6.5, 8), U(9.5, 8), U(11.0, 13), END}},
    {"Repeat across the loop point, then Half-time", {D(7.4, 5), U(10.2, 5), D(12.0, 4), U(14.0, 4), END}},
    {"Hold latches, the pad again unlatches",
     {D(1.0, 0), D(1.5, 8), U(2.0, 8), U(2.5, 0), D(5.0, 8), U(5.5, 8), D(9.0, 14), U(10.0, 14), END}},
    {"Hold let go first still latches",
     {D(0.5, 0), D(0.75, 12), U(1.0, 0), U(1.25, 12), D(2.0, 11), U(3.0, 11), D(4.0, 0), U(4.5, 0), D(6.0, 12), U(6.5, 12), END}},
    {"Hold alone clears every latch, across the loop point",
     {D(0.25, 0), D(0.5, 10), U(0.75, 10), D(1.0, 15), U(1.25, 15), U(1.5, 0), D(9.0, 0), U(9.1, 0), END}},
    {"unlatched while Hold is down",
     {D(1.0, 0), D(1.2, 4), U(1.4, 4), D(2.0, 4), U(2.3, 4), U(3.0, 0), D(4.0, 4), U(4.6, 4), END}},
    {"Roll with a Fill", {D(1.0, 8), D(2.0, 12), D(3.0, 14), U(4.0, 12), U(5.0, 14), U(6.0, 8), END}},
    {"Fill then Strip, the newest wins",
     {D(1.0, 8), D(2.0, 11), U(4.0, 11), D(4.5, 4), D(5.0, 9), U(5.5, 4), U(6.0, 9), U(7.0, 8), END}},
    {"Strip then Fill, then a Repeat", {D(1.0, 11), D(2.0, 8), U(3.0, 8), D(3.5, 6), U(4.5, 6), U(7.0, 11), END}},
    {"Drop and Cut over the others",
     {D(1.0, 8), D(1.5, 14), D(2.0, 1), U(3.0, 1), D(4.0, 2), D(4.5, 15), U(5.0, 2), U(6.0, 14), U(6.5, 15), U(7.0, 8), END}},
    {"Flam over a Roll, held long", {D(0.0, 15), D(3.0, 12), U(5.0, 12), U(15.0, 15), END}},
    {"every effect at once",
     {D(1.0, 4), D(1.1, 5), D(1.2, 6), D(1.3, 8), D(1.4, 9), D(1.5, 10), D(1.6, 11), D(1.7, 12), D(1.8, 13), D(1.9, 14),
      D(2.0, 15), D(3.0, 1), U(3.5, 1), D(5.0, 2), U(5.25, 2), U(6.0, 15), U(6.1, 14), U(6.2, 13), U(6.3, 12), U(6.4, 11),
      U(6.5, 10), U(6.6, 9), U(6.7, 8), U(6.8, 6), U(6.9, 5), U(7.0, 4), END}},
    // the transport: through run() only; the 32nd by 32nd cases leave these actions out
    {"a stop with Fill held", {D(1.0, 8), STOP(3.0), U(4.0, 8), D(5.0, 12), U(6.0, 12), END}},
    {"a relocation with a Repeat held", {D(1.3, 5), JUMP(2.5, 6.0), U(4.0, 5), D(5.0, 8), U(6.0, 8), END}},
    {"new lists while playing", {D(1.0, 8), LISTS(2.0), U(5.0, 8), LISTS(6.0), D(9.0, 12), U(10.0, 12), END}},
    {"Hold through a stop", {D(1.0, 0), D(1.5, 8), U(2.0, 8), STOP(3.0), U(4.0, 0), D(5.0, 8), U(5.5, 8), END}},
};
constexpr int NSCRIPT = int(sizeof SCRIPTS / sizeof SCRIPTS[0]);
const int PUNCH_GROOVE[4] = {0, 1, 2, 4};   // hip hop, notebook, funk, soul

Settings plain(int groove, int stop) {
    Settings s;
    s.groove = groove;
    s.stop = stop;
    return s;
}
Settings lists_case(int n, int k) {
    Settings s = plain(n, 4 - n % 5);
    if (k) {
        s.stop = n % 5;
        for (int d = 0; d < NDRUM; d++) {
            static const int tm[NDRUM] = {1, 7, 13, 17}, dm[NDRUM] = {0, 3, 5, 1};
            s.take[d] = (n * tm[d]) % TAKES;
            s.dens[d] = (n + dm[d]) % NDENS;
            s.mute[d] = (n >> (d + 2)) & 1;
        }
    }
    return s;
}
Settings punch_case(int i) {   // i: 0 .. 71, groove, Feel, mute
    Settings s = plain(PUNCH_GROOVE[i % 4], (i / 4) % 3 * 2);
    int m = (i / 12) % 3;
    if (m) s.mute[m == 1 ? 1 : 0] = 1;   // the snare, or the kick
    return s;
}
double punch_tempo(int i) { return i / 36 ? 120.0 : 90.0; }
Settings alt_lists(Settings s) {   // what "new lists" changes to
    s.take[0] = 5;
    s.dens[2] = 6;
    return s;
}

void hash_events(u64& h, const events_t& e) {
    fnv(h, &e.n, sizeof e.n);
    for (int i = 0; i < e.n; i++) { fnvt(h, e.ev[i].ppq); fnv1(h, e.ev[i].pad); fnv1(h, e.ev[i].note); fnv1(h, e.ev[i].vel); }
}
void hash_lists(u64& h, const lists_t& l) {
    for (const auto& s : l.v) {
        fnv(h, s.first, sizeof s.first);
        for (int i = 0; i < s.first[SLOTS]; i++) { fnvt(h, s.ev[i].d); fnv1(h, s.ev[i].pad); fnv1(h, s.ev[i].note); fnv1(h, s.ev[i].vel); }
    }
    fnv(h, l.silent, sizeof l.silent);
}
void hash_hits(u64& h, const hit_t* out, int n) {
    fnv(h, &n, sizeof n);
    for (int i = 0; i < n; i++) { fnvt(h, out[i].t); fnv1(h, out[i].pad); fnv1(h, out[i].note); fnv1(h, out[i].vel); }
}

// Timing (Found OS 1.0), which the plugin doesn't have: what a whole groove plays at it, worked out here from the plain
// events. Every drum but the kick moves by the same milliseconds at any tempo, held inside its two bars; none is lost
// or doubled, not with the knob turning while it plays, nor at a tempo that moves; and no punch-in changes its 32nds.
struct heard_t { double t; int pad, vel; };
std::vector<heard_t> play_timing(Player& p, lists_t lists[2], double tempo, double loops, int turn) {
    std::vector<heard_t> got;
    p.use(&lists[0]);
    const double step = 128 / 44100.0 * tempo / 60.0;
    int alt = 0, wait = 0;
    for (double at = 0; at < loops * LOOP_PPQ; at += step) {
        if (turn && ++wait % turn == 0) {   // the knob: a new list, its Timing another step on, back and forth
            lists[alt ^ 1] = lists[alt];
            const int k = wait / turn % 160;
            lists[alt ^= 1].timing = k < 80 ? k - 40 : 120 - k;
            p.use(&lists[alt]);
        }
        p.run(true, at, at + step, tempo, nullptr, 0, [&](double t, int pad, int, int vel) { got.push_back({t, pad, vel}); });
    }
    return got;
}
int timing_cases() {
    int bad = 0, kicks = 0, moved = 0;
    auto g = std::make_unique<Groove>();
    auto lists = std::make_unique<lists_t[]>(2);
    auto say = [&](const char* what, int groove, int ms, double tempo) { if (bad++ < 8) std::printf("Timing %d ms, groove %d at %.0f BPM: %s\n", ms, groove + 1, tempo, what); };
    for (int groove = 0; groove < GROOVES; groove += 3)
        for (int ms : {-40, -17, -1, 0, 1, 23, 40})
            for (double tempo : {60.0, 93.0, 174.0, 300.0}) {
                Settings s; s.groove = groove; s.stop = groove % NFEEL; s.timing = ms;
                rebuild(*g, s, lists[0]);
                events_t e;
                build_events(g->play, &GEN_SETS[g->set], g->feel, g->mute, e);
                std::vector<heard_t> want;
                for (int loop = 0; loop < 2; loop++)
                    for (int k = 0; k < e.n; k++) {
                        double at = e.ev[k].ppq;
                        if (e.ev[k].pad != KICK_PAD) {
                            const double was = at, bar = std::floor(std::floor(was * 4 + 0.5) / 16) * 4; // its 16th's bar
                            at += ms / 1000.0 * (tempo / 60.0);
                            if (ms < 0 && at < bar) at = std::min(bar, was);
                            if (ms > 0 && at > bar + 4 - 1.0 / 96) at = std::max(bar + 4 - 1.0 / 96, was);
                            moved += std::fabs(at - e.ev[k].ppq) > 1e-9;
                        } else kicks++;
                        want.push_back({loop * 8.0 + at, e.ev[k].pad, e.ev[k].vel});
                    }
                auto order = [](const heard_t& a, const heard_t& b) { return a.pad != b.pad ? a.pad < b.pad : a.t < b.t; };
                auto p = std::make_unique<Player>();
                auto got = play_timing(*p, lists.get(), tempo, 2, 0);
                // The last block can run a hair past the end, into the third pass.
                got.erase(std::remove_if(got.begin(), got.end(), [](const heard_t& h) { return h.t >= 16; }), got.end());
                std::sort(got.begin(), got.end(), order); std::sort(want.begin(), want.end(), order);
                bool same = got.size() == want.size();
                for (size_t k = 0; same && k < got.size(); k++) same = got[k].pad == want[k].pad && got[k].vel == want[k].vel && std::fabs(got[k].t - want[k].t) < 1e-6;
                if (!same) say("not its groove moved", groove, ms, tempo);
                if (!ms) continue;
                // The knob turned all the way through, over and over, a list every few blocks: each 32nd once a pass.
                auto q = std::make_unique<Player>();
                got = play_timing(*q, lists.get(), tempo, 2, 3 + groove % 5);
                int count[16] = {0}, due[16] = {0};
                for (const auto& h : got) if (h.t < 16) count[h.pad]++;
                for (const auto& h : want) due[h.pad]++;
                if (std::memcmp(count, due, sizeof count)) say("turning the knob lost or doubled a hit", groove, ms, tempo);
            }
    // Play pressed part way through: a hit on that very 32nd sounds, however early Timing puts it.
    for (int groove = 0; groove < GROOVES; groove += 7) {
        Settings s; s.groove = groove; s.timing = -40;
        rebuild(*g, s, lists[0]);
        events_t e;
        build_events(g->play, &GEN_SETS[g->set], g->feel, g->mute, e);
        for (int from = 1; from < 16; from++) {
            const double start = from / 2.0, step = 128 / 44100.0 * 2;
            auto p = std::make_unique<Player>();
            p->use(&lists[0]);
            int got = 0, due = 0;
            for (double at = start; at < 8; at += step)
                p->run(true, at, at + step, 120, nullptr, 0, [&](double t, int, int, int) { got += t < 8; });
            for (int k = 0; k < e.n; k++) due += e.ev[k].ppq >= start - 1e-9;
            if (got != due) say("started part way, a hit was lost", groove, -40, 120);
        }
    }
    // A sequence of one bar or three, looping or left for another: each hit of its bars once, never the next bar's early.
    for (int groove = 0; groove < GROOVES; groove++)
        for (int ms : {-40, 40})
            for (int bars : {1, 3, 5}) {
                Settings s; s.groove = groove; s.stop = 0; s.timing = ms;
                rebuild(*g, s, lists[0]);
                events_t e;
                build_events(g->play, &GEN_SETS[g->set], g->feel, g->mute, e);
                auto p = std::make_unique<Player>();
                p->use(&lists[0]);
                int got[16] = {0}, due[16] = {0};
                const int blocks = bars * 4 * 200; // whole blocks to the bar line, then back to the top, twice
                for (int pass = 0; pass < 2; pass++)
                    for (int b = 0; b < blocks; b++)
                        p->run(true, b / 200.0, (b + 1) / 200.0, 120, nullptr, 0, [&](double, int pad, int, int) { got[pad]++; });
                for (int k = 0; k < e.n; k++)
                    for (int loop = 0; loop < 3; loop++) due[e.ev[k].pad] += 2 * (e.ev[k].ppq + loop * 8 < bars * 4 - 1e-9);
                if (std::memcmp(got, due, sizeof got)) say(bars == 1 ? "one bar lost or doubled a hit" : "three or five bars lost or doubled a hit", groove, ms, 120);
            }
    // Found OS 1.0.1: the same at every Feel, which plays some of bar 2's first hits ahead of its bar line. With its length
    // told, a sequence of one bar, three or five holds what Mechanical holds (every hit on its 16th), and two bars or four
    // play to the last bit what they do with nothing told.
    for (int groove = 0; groove < GROOVES; groove++)
        for (int stop = 1; stop < NFEEL; stop++)
            for (int ms : {-40, 0, 40})
                for (int part = 0; part < 2; part++) { // the groove as it is, then other takes and densities
                    Settings s; s.groove = groove; s.timing = ms;
                    if (part) for (int d = 0; d < NDRUM; d++) { s.take[d] = (groove + 5 * d) % TAKES; s.dens[d] = (groove + 2 * d) % NDENS; }
                    events_t straight, e;
                    s.stop = 0; rebuild(*g, s, lists[0]);
                    build_events(g->play, &GEN_SETS[g->set], g->feel, g->mute, straight);
                    s.stop = stop; rebuild(*g, s, lists[0]);
                    build_events(g->play, &GEN_SETS[g->set], g->feel, g->mute, e);
                    for (int bars : {1, 3, 5, 2, 4}) {
                        const bool whole = bars % 2 == 0;
                        if (whole && ms) continue;
                        std::vector<heard_t> heard[2];
                        for (int told = whole ? 0 : 1; told < 2; told++) {
                            auto p = std::make_unique<Player>();
                            p->use(&lists[0]);
                            for (int pass = 0; pass < 2; pass++)
                                for (int b = 0; b < bars * 4 * 50; b++) {
                                    if (told) p->length(bars * 4);
                                    p->run(true, b / 50.0, (b + 1) / 50.0, 120, nullptr, 0, [&](double t, int pad, int, int vel) { heard[told].push_back({t, pad, vel}); });
                                }
                        }
                        if (whole) {
                            bool same = heard[0].size() == heard[1].size();
                            for (size_t k = 0; same && k < heard[0].size(); k++)
                                same = heard[0][k].t == heard[1][k].t && heard[0][k].pad == heard[1][k].pad && heard[0][k].vel == heard[1][k].vel;
                            if (!same) say("two bars changed by being told their length", groove, ms, 120);
                            continue;
                        }
                        int got[16] = {0}, due[16] = {0}, listed[16] = {0};
                        for (const auto& h : heard[1]) got[h.pad]++;
                        for (int k = 0; k < straight.n; k++)
                            for (int loop = 0; loop < 3; loop++) due[straight.ev[k].pad] += 2 * (straight.ev[k].ppq + loop * 8 < bars * 4 - 1e-9);
                        if (std::memcmp(got, due, sizeof got)) say("a Feel: an odd bar lost or gained a hit", groove, ms, 120);
                        for (int k = 0; k < e.n; k++) { // and the list PRINT writes from
                            const double at = on_its_bar(e.ev[k].ppq, bars_apart(bars * 4)), to = at + timing_shift(at, e.ev[k].pad, ms, 120);
                            for (int loop = 0; loop < 3; loop++) listed[e.ev[k].pad] += 2 * (to + loop * 8 < bars * 4 - 1e-9);
                        }
                        if (std::memcmp(listed, due, sizeof listed)) say("a Feel: PRINT's odd bar lost or gained a hit", groove, ms, 120);
                    }
                }
    if (!bars_apart(4) || !bars_apart(12) || !bars_apart(6.5) || bars_apart(8) || bars_apart(32) || bars_apart(0)) say("which lengths hold whole pairs of bars", 0, 0, 120);
    // Roll speeding up, whose last hit sits on the bar's last 32nd: every hit moves with the rest, and stays in the bar.
    for (int ms : {-40, 40})
        for (double tempo : {120.0, 240.0}) {
            std::vector<double> at[2];
            for (int timed = 0; timed < 2; timed++) {
                Settings s; s.stop = 0; s.timing = timed ? ms : 0;
                rebuild(*g, s, lists[0]);
                auto p = std::make_unique<Player>();
                p->use(&lists[0]);
                const PadEvent press {0, 13, true};
                for (int b = 0; b < 800; b++)
                    p->run(true, b / 200.0, (b + 1) / 200.0, tempo, &press, b == 0, [&](double t, int pad, int, int) { if (pad == SNARE_PAD) at[timed].push_back(t); });
            }
            bool right = at[0].size() == at[1].size() && at[0].size() > 8 && std::fabs(at[0].back() - 3.875) < 1e-9;
            for (size_t k = 0; right && k < at[0].size(); k++) {
                const double to = at[0][k] + ms * tempo / 60000;
                right = std::fabs(at[1][k] - std::min(std::max(to, 0.0), 4 - 1.0 / 96)) < 1e-9;
            }
            if (!right) say("Roll speeding up isn't moved whole", 0, ms, tempo);
        }
    // A punch-in pressed just ahead of its 16th: with Timing early it plays all it plays with none, and no drum twice.
    for (int groove = 0; groove < GROOVES; groove++)
        for (int k = 0; k < 2; k++)
            for (int early : {5, 15, 25, 35, 60}) {
                int count[2][16] = {{0}};
                bool twice = false;
                for (int timed = 0; timed < 2; timed++) {
                    Settings s; s.groove = groove; s.stop = 0; s.timing = timed ? -40 : 0;
                    rebuild(*g, s, lists[0]);
                    auto p = std::make_unique<Player>();
                    p->use(&lists[0]);
                    const PadEvent press {2.25 + groove % 4 * 0.25 - early * 0.002, k ? 8 : 12, true};
                    double last[16];
                    for (double& l : last) l = -1;
                    for (int b = 0; b < 800; b++) {
                        const double at = b / 200.0;
                        const bool now = press.t >= at && press.t < at + 0.005;
                        p->run(true, at, at + 0.005, 120, &press, now, [&](double t, int pad, int, int) {
                            count[timed][pad]++;
                            twice |= timed && t - last[pad] < 0.07;
                            last[pad] = t;
                        });
                    }
                }
                for (int pad = 0; pad < 16; pad++) if (count[1][pad] < count[0][pad]) { say("a punch-in pressed just ahead lost a hit", groove, -40, 120); break; }
                if (twice) say("a punch-in pressed just ahead doubled a hit", groove, -40, 120);
            }
    // Flam's grace keeps its 25 ms ahead of a moved snare, and a Roll's snare moves as the snare does; Cut stays silent.
    for (int ms : {-40, 40}) {
        Settings s; s.timing = ms;
        rebuild(*g, s, lists[0]);
        const double tempo = 120, lean = ms / 1000.0 * 2;
        for (int k : {FX_FLAM, FX_ROLL_SNARE, FX_ROLL_KICK, FX_CUT}) {
            auto p = std::make_unique<Player>();
            p->use(&lists[0]);
            p->start_at(0);
            p->fx_down(k, 0);
            int snares = 0;
            for (int j = 1; j < 60; j++) {
                hit_t h[MAX_SLOT_HITS];
                const int n = p->slot_hits(j * SLOT, tempo, h);
                if (k == FX_CUT && n) say("Cut plays", 0, ms, tempo);
                for (int i = 0; i < n; i++) {
                    const double off = h[i].t - j * SLOT;
                    if (k == FX_ROLL_KICK && h[i].pad == KICK_PAD && std::fabs(off) > 1e-9) say("a Roll's kick moved", 0, ms, tempo);
                    if (k == FX_ROLL_SNARE && h[i].pad == SNARE_PAD && ++snares && std::fabs(off - (ms < 0 && j % 32 == 0 ? 0 : lean)) > 1e-9) say("a Roll's snare stayed", 0, ms, tempo);
                    if (k == FX_FLAM && h[i].grace && ++snares && std::fabs(off - lean + 0.05) > 1e-9) say("Flam's grace isn't 25 ms ahead", 0, ms, tempo);
                }
            }
            if ((k == FX_FLAM || k == FX_ROLL_SNARE) && !snares) say("no snare to check", 0, ms, tempo);
        }
    }
    if (!kicks || !moved) { std::printf("Timing: nothing was checked\n"); bad++; }
    return bad;
}

// The 32nd by 32nd cases: fx_down, fx_up and slot_hits, every 32nd of two loops. An action lands before the first 32nd
// past it; the loop point is a jump from 8 to 0, as run() makes it.
void punch_direct(Player& p, const script_t& sc, double tempo, u64& h) {
    p.start_at(0);
    int a = 0;
    for (int i = 0; i < 2 * SLOTS; i++) {
        double c = i * SLOT;
        for (; sc.a[a].pad != ACT_END && sc.a[a].c < c; a++) {
            const act_t& x = sc.a[a];
            if (x.pad < 0) continue;
            if (x.down) p.fx_down(PAD_FX[x.pad], x.c - p.clock_offset());
            else p.fx_up(PAD_FX[x.pad], x.c - p.clock_offset());
        }
        if (i == SLOTS) p.jump(8.0, 0.0);
        hit_t out[MAX_SLOT_HITS];
        int n = p.slot_hits(c - p.clock_offset(), tempo, out);
        hash_hits(h, out, n);
    }
}

// Through run(): blocks of `frames` at `tempo` and 44100 Hz, the sequence looping at 8, the pads at their frames'
// positions as the plugin reckons them. Every hit it plays is hashed, its time, note and velocity.
void punch_run(Groove& g, lists_t lists[2], const script_t& sc, Settings s, double tempo, int frames, u64& h) {
    auto p = std::make_unique<Player>();
    p->use(&lists[0]);
    double rate = tempo / 60.0 / double(44100.0f), pos = 0, clock = 0;
    int a = 0, alt = 0;
    while (clock < 16.0) {
        double cs = clock, ce = clock + frames * rate;
        bool play = true;
        int delta[32], pad[32], down[32], nin = 0;
        for (; sc.a[a].pad != ACT_END && sc.a[a].c < ce; a++) {
            const act_t& x = sc.a[a];
            if (x.pad == ACT_STOP) play = false;
            else if (x.pad == ACT_JUMP) pos = x.to;
            else if (x.pad == ACT_LISTS) { alt = !alt; rebuild(g, alt ? alt_lists(s) : s, lists[alt]); p->use(&lists[alt]); }
            else {
                int d = int((x.c - cs) / rate);
                if (d < 0) d = 0;
                if (d > frames - 1) d = frames - 1;
                delta[nin] = d; pad[nin] = x.pad; down[nin] = x.down; nin++;
            }
        }
        double start = pos, end = start + frames * rate;
        PadEvent in[32];
        for (int k = 0; k < nin; k++) in[k] = PadEvent{start + delta[k] * rate, pad[k], down[k] != 0};
        p->run(play, start, end, tempo, in, nin, [&](double t, uint8_t, uint8_t note, uint8_t vel) {
            fnvt(h, t); fnv1(h, note); fnv1(h, vel);
        });
        if (!play) pos = 0;
        else { pos += frames * rate; if (pos >= 8.0) pos -= 8.0; }
        clock = ce;
    }
}

int failed = 0;
void differs(const char* what) { std::printf("%s differs from Generate\n", what); failed++; }
} // namespace

int main() {
    int cases = 0;
    static const int nomute[NDRUM] = {0, 0, 0, 0};
    char what[160];
    auto g = std::make_unique<Groove>();
    auto lists = std::make_unique<lists_t[]>(2);
    auto ev = std::make_unique<events_t>();
    for (int n = 0; n < GROOVES; n++) {
        load_groove(*g, n);
        u64 h = basis;
        fnv1(h, g->set); fnv(h, g->groove.name, std::strlen(g->groove.name) + 1); fnv(h, g->groove.vel, sizeof g->groove.vel);
        cases++;
        if (h != gen_groove_digest[n]) { std::snprintf(what, sizeof what, "groove %d (%s): its set, name or grid", n + 1, g->groove.name); differs(what); }
        for (int d = 0; d < NDRUM; d++) {
            h = basis;
            for (int t = 0; t < TAKES; t++)
                for (int z = 0; z < NDENS; z++) {
                    for (int e = 0; e < NDRUM; e++) { g->take[e] = 0; g->dens[e] = DENS_PLAYED; }
                    g->take[d] = t; g->dens[d] = z;
                    build_play(*g);
                    fnv(h, g->play.vel, sizeof g->play.vel); fnv(h, g->taken.vel, sizeof g->taken.vel); cases++;
                }
            static const char* const drum[NDRUM] = {"Kick", "Snare", "Hats", "Ghosts"};
            if (h != gen_play_digest[n * NDRUM + d]) { std::snprintf(what, sizeof what, "groove %d, %s at every take and density", n + 1, drum[d]); differs(what); }
        }
        h = basis;
        for (int t = 0; t < TAKES; t++) {
            static const int tm[NDRUM] = {1, 4, 8, 13}, ta[NDRUM] = {0, 1, 2, 5};
            for (int d = 0; d < NDRUM; d++) { g->take[d] = (t * tm[d] + ta[d]) % TAKES; g->dens[d] = (t + 2 * d) % NDENS; }
            build_play(*g);
            fnv(h, g->play.vel, sizeof g->play.vel); fnv(h, g->taken.vel, sizeof g->taken.vel); cases++;
        }
        if (h != gen_mix_digest[n]) { std::snprintf(what, sizeof what, "groove %d, every drum moved at once", n + 1); differs(what); }
        for (int d = 0; d < NDRUM; d++) { g->take[d] = 0; g->dens[d] = DENS_PLAYED; }
        build_play(*g);
        for (int f = 0; f < NFEEL; f++) {
            h = basis;
            build_events(g->play, &GEN_SETS[g->set], FEEL_AMT[f], nomute, *ev);
            hash_events(h, *ev);
            cases++;
            if (h != gen_events_digest[n * NFEEL + f]) { std::snprintf(what, sizeof what, "groove %d, its events at Feel %s", n + 1, FEEL_WORD[f]); differs(what); }
        }
        h = basis;
        for (int k = 0; k < 2; k++) {
            rebuild(*g, lists_case(n, k), lists[0]);
            hash_lists(h, lists[0]); cases++;
        }
        if (h != gen_lists_digest[n]) { std::snprintf(what, sizeof what, "groove %d, the lists the punch-ins play from", n + 1); differs(what); }
    }
    for (int sc = 0; sc < NSCRIPT; sc++) {
        u64 h = basis;
        for (int i = 0; i < 72; i++) {
            auto fresh = std::make_unique<Groove>();
            rebuild(*fresh, punch_case(i), lists[0]);
            auto p = std::make_unique<Player>();
            p->use(&lists[0]);
            punch_direct(*p, SCRIPTS[sc], punch_tempo(i), h); cases++;
        }
        if (h != gen_direct_digest[sc]) { std::snprintf(what, sizeof what, "punch-in \"%s\", 32nd by 32nd,", SCRIPTS[sc].name); differs(what); }
        h = basis;
        for (int i = 0; i < 72; i += 3) {   // a third of them, still every groove, Feel, mute and tempo
            auto fresh = std::make_unique<Groove>();
            Settings s = punch_case(i);
            rebuild(*fresh, s, lists[0]);
            punch_run(*fresh, lists.get(), SCRIPTS[sc], s, punch_tempo(i), i % 2 ? 512 : 192, h); cases++;
        }
        if (h != gen_run_digest[sc]) { std::snprintf(what, sizeof what, "punch-in \"%s\", played through run(),", SCRIPTS[sc].name); differs(what); }
    }
    failed += timing_cases();
    u64 hs = basis;
    for (const auto& sc : SCRIPTS) {
        fnv(hs, sc.name, std::strlen(sc.name) + 1);
        for (int a = 0; sc.a[a].pad != ACT_END; a++) {
            const act_t& x = sc.a[a];
            fnvd(hs, x.c); fnv(hs, &x.pad, sizeof x.pad); fnv(hs, &x.down, sizeof x.down); fnvd(hs, x.to);
        }
    }
    if (hs != gen_script_digest || NSCRIPT != gen_script_count) { std::printf("the punch-in scripts here are not tools/generate_fixture.c's\n"); failed++; }
    if (cases != gen_fixture_cases) { std::printf("%d cases here, %d in the fixture\n", cases, gen_fixture_cases); failed++; }
#if defined(__APPLE__) && defined(__aarch64__)
    const char* times = "times to the last bit";
    if (!failed && hb != gen_bits_digest) {
        std::printf("every case matches, but the hits' times are not Generate's to the last bit: an operation has moved\n");
        failed++;
    }
#else
    const char* times = "times to a millionth of a quarter note, their last bits being this libm's";
#endif
    if (failed) return 1;
    std::printf("generate ok: %d cases match Generate's own code (%s)\n", cases, times);
    return 0;
}
