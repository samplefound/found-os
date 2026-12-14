// Render's sixteen pads for Found OS: Render for MPC's plugin (render_vst.c, ~/_mpc-vst-render at 17a3451) without
// its host, which is MPC's. Its engine (engine.h, Render's own, unchanged) makes the chords; this file is the part of
// the plugin that turns them into pads and plays them: the four rows and their takes, a pad's voicing, Genre moving
// Size and Bass, and the player (Strum, Direction, Humanize, a release mid-strum). Function for function under
// Render's names, and the random draws in Render's order, which is what lets tests/found_render.cpp hold it to
// Render's own code exactly (tools/render_fixture.c writes the fixture from the plugin itself).
//
// Left out, as the plugin's answers to MPC's host that Found OS does not have: Learn (Found OS knows the project's
// key and scale), the echo guard and burst cap (nothing here routes Render's own notes back into it), the MIDI port,
// and the knob bookkeeping. Octave and Voice-lead stay at Render's defaults with no control (Worn PK, 2026-11-26).
//
// Copyright (C) 2026 Sample Found, AGPL-3.0-only like the engine beside it and the rest of Found OS (LICENSE.md).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "melodee/render/engine.h"
#include "melodee/render/versions.h"

namespace melodee::render {

inline constexpr const char* genre_word[7] = {"Ambient", "Gospel", "House", "Lo-fi / Boom Bap", "Neo-Soul / R&B", "Pop / Rock", "Trap"};
inline constexpr const char* size_word[3] = {"Triad", "7th", "9th"};
inline constexpr const char* dev_word[3] = {"Tight", "Balanced", "Loose"};
inline constexpr const char* bass_word[3] = {"Off", "Root", "Chord tone"};
inline constexpr const char* hum_word[5] = {"Mechanical", "Rigid", "Loose", "Sloppy", "Drunk"};
inline constexpr const char* strum_word[5] = {"Off", "Tight", "Medium", "Wide", "Roll"};
inline constexpr const char* dir_word[5] = {"Up", "Down", "Outside-in", "Inside-out", "Random"};

inline constexpr int row_takes = 20;   // a row's positions: its first twenty different rows, then round again
inline constexpr int row_search = 160; // seeds tried for them
inline constexpr int voice_range = 50; // a pad's voicing, in steps either way of the chord as made
inline constexpr int max_notes = 8;

// Render's controls, at Render's own starting values: Lo-fi in A natural minor, Size and Bass at Lo-fi's own.
struct Settings {
    int rows[4] {};              // each row's take, top row of pads first (Render's Row A13-16 first)
    int genre = 3, size = 1, dev = 1, bass = 1, hum = 0, strum = 0, dir = 0, voicelead = 0, scale = 1, key = 9, octave = 1;
    int voice[16] {};            // each pad's voicing, in steps from the chord as made (0 = as made)
    int version[16] {};          // Found OS 0.10.31: each pad's version (versions.h): 0 as dealt, else 1 + family * 4 + step
    bool size_touched = false, bass_touched = false;
};

// The web's genre picker sets the chord size and the bass to the genre's own, and stops doing it to either once
// that one has been moved by hand (render_vst.c, setParameter). Not used on a project's restore.
inline void set_genre(Settings& s, int genre) {
    s.genre = genre < 0 ? 0 : genre > 6 ? 6 : genre;
    const genre_t& g = ENG_GENRE[s.genre];
    if (!s.size_touched) s.size = g.size - 3;
    if (!s.bass_touched) s.bass = g.bass;
}
inline void set_size(Settings& s, int size) { s.size = size < 0 ? 0 : size > 2 ? 2 : size; s.size_touched = true; }
inline void set_bass(Settings& s, int bass) { s.bass = bass < 0 ? 0 : bass > 2 ? 2 : bass; s.bass_touched = true; }

struct PadChord {
    uint8_t n = 0, notes[max_notes] {};
    int steps = 0;               // the voicing taken, which may be fewer steps than asked near the range's ends
    int cls = 0, degree = 0;     // Render's band (major, minor, dominant, sus, aug) and the scale degree
    char name[32] {};            // the chord's letter name, and the voicing taken (" +2")
    // Found OS 0.10.31, Render versions (versions.h): the version it plays (0 as dealt), how many each family offers
    // the chord Render dealt here (SUS, COLOR, FLIP), and its notes out of the key by name ("F#"; a version's only).
    uint8_t version = 0, counts[VER_FAMILIES] {};
    char outside[16] {};
};

// A pad's next version when B1 SUS, B2 COLOR or B3 FLIP (`family`) is pressed on it: that family's first, or its next,
// and after its last the chord as dealt (0). `count`: how many the family offers the pad (PadChord::counts).
inline int version_step(int current, int family, int count) {
    if (count <= 0) return current;
    if (current >= 1 && (current - 1) / VER_STEPS == family) {
        const int step = (current - 1) % VER_STEPS + 1;
        return step < count ? 1 + family * VER_STEPS + step : 0;
    }
    return 1 + family * VER_STEPS;
}
struct Grid {
    PadChord pad[16];            // pad 0 is A01, bottom left
    char rownum[4][32] {};       // each row's numerals, top row first
    int hum = 0, strum = 0, dir = 0;
};

namespace detail {
inline int cmp_u8(const void* a, const void* b) { return *static_cast<const uint8_t*>(a) - *static_cast<const uint8_t*>(b); }

// apply_voicing and voice, as render_vst.c has them: every n steps is exactly an octave, the steps between are
// render.html's padInvert, and a voicing that would leave notes 12 to 108 is not taken.
inline void apply_voicing(PadChord& c, int steps, int& lo, int& hi) {
    int n = c.n;
    if (n < 1) { lo = 60; hi = 60; return; }
    int oct = steps >= 0 ? steps / n : -((-steps + n - 1) / n), inv = steps - oct * n, m[max_notes] = {0};
    for (int k = 0; k < n; k++) m[k] = c.notes[k] + 12 * oct;
    for (int i = 0; i < inv; i++) {
        m[0] += 12;
        for (int a = 1; a < n; a++) for (int b = a; b > 0 && m[b] < m[b - 1]; b--) { int t = m[b]; m[b] = m[b - 1]; m[b - 1] = t; }
    }
    lo = m[0];
    hi = m[n - 1];
    for (int k = 0; k < n; k++) c.notes[k] = uint8_t(m[k] < 0 ? 0 : m[k] > 127 ? 127 : m[k]);
}
inline int voice(PadChord& c, int steps) {
    for (int k = steps;; k += k > 0 ? -1 : 1) {
        PadChord t = c;
        int lo = 0, hi = 0;
        if (k) apply_voicing(t, k, lo, hi);
        if (!k || (lo >= 12 && hi <= 108)) { c = t; return k; }
    }
}
// The seed for candidate grid c. Never change it: it renumbers every row take, so saved projects would come back on
// different chords (render_vst.c).
inline uint32_t cand_seed(int c) {
    uint32_t x = uint32_t(c + 1) * 0x9e3779b1u ^ 0x5346526eu;
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x ? x : 1;
}
inline bool same_chord(const eng_chord_t& a, const eng_chord_t& b) {
    return a.n == b.n && !std::memcmp(a.midis, b.midis, size_t(a.n) * sizeof a.midis[0]) && !std::strcmp(a.letter, b.letter);
}
inline void row_numerals(const int8_t* scale, const eng_chord_t* c, char* out, size_t len) {
    out[0] = 0;
    for (int k = 0; k < 4; k++) {
        int t[3];
        build_chord(scale, c[k].degree, 3, t);
        char r[8];
        std::snprintf(r, sizeof r, "%s", ENG_ROMAN[c[k].degree % 7]);
        if (t[1] - t[0] == 3) for (char* x = r; *x; x++) *x = char(*x - 'A' + 'a');
        size_t l = std::strlen(out);
        std::snprintf(out + l, len - l, k ? " %s" : "%s", r);
    }
}
} // namespace detail

// Every row of pads' different rows, in the order the seeds make them (render_vst.c, fill_takes). Making them is
// the slow part, so they are kept until the settings they were made for change; a row's take only picks from them.
class Takes {
public:
    void fill(const eng_t& e) {
        if (have && !std::memcmp(&made_for, &e, sizeof e)) return;
        std::memset(count, 0, sizeof count);
        for (int c = 0; c < row_search; c++) {
            int need = 0;
            for (int h = 0; h < 4; h++) need |= count[h] < row_takes;
            if (!need) break;
            uint32_t rng = detail::cand_seed(c);
            eng_chord_t grid[16];
            row_chords(&e, &rng, grid);
            for (int h = 0; h < 4; h++) {
                if (count[h] >= row_takes) continue;
                bool dup = false;
                for (int t = 0; t < count[h] && !dup; t++) {
                    dup = true;
                    for (int k = 0; k < 4 && dup; k++) dup = detail::same_chord(takes[h][t][k], grid[h * 4 + k]);
                }
                if (!dup) std::memcpy(takes[h][count[h]++], &grid[h * 4], sizeof takes[h][0]);
            }
        }
        made_for = e;
        have = true;
    }
    int count[4] {};                          // per hardware row, bottom row (pads 1 to 4) first
    eng_chord_t takes[4][row_takes][4] {};

private:
    eng_t made_for {};
    bool have = false;
};

// The settings as the engine takes them (render_vst.c, build): the page's root of 60, plus the key, plus the octave,
// whose three bands are the page's -2, -1 and 0.
inline eng_t engine_settings(const Settings& s) {
    eng_t e;
    std::memset(&e, 0, sizeof e);
    e.scale = s.scale;
    e.genre = s.genre;
    e.dev = s.dev;
    e.bass = s.bass;
    e.voicelead = s.voicelead;
    e.size = s.size + 3;
    e.tonic = 60 + s.key + 12 * (s.octave - 2);
    return e;
}

// The sixteen pads for `s` (render_vst.c, build). Render's bands are on, as once its layout is learned.
inline Grid build(const Settings& s, Takes& takes) {
    Grid out;
    const eng_t e = engine_settings(s);
    takes.fill(e);
    for (int r = 0; r < 4; r++) {
        int h = 3 - r;
        detail::row_numerals(ENG_SCALE[e.scale], takes.takes[h][s.rows[r] % takes.count[h]], out.rownum[r], sizeof out.rownum[r]);
    }
    for (int p = 0; p < 16; p++) {
        int h = p / 4;
        const eng_chord_t& c = takes.takes[h][s.rows[3 - h] % takes.count[h]][p % 4];
        PadChord& o = out.pad[p];
        // Found OS 0.10.31: the versions each family offers this chord, and the one the pad plays (none: as dealt,
        // untouched, so the check against Render's own code still holds).
        const int8_t* scale = ENG_SCALE[e.scale];
        const int root = eng_mod(e.tonic + scale[c.degree % 7], 12), first = e.bass != BASS_OFF ? 1 : 0;
        unsigned dealt = 0;
        for (int k = first; k < c.n; k++) dealt |= 1u << eng_mod(c.midis[k] - root, 12);
        ver_shape_t family[VER_FAMILIES][VER_STEPS];
        for (int f = 0; f < VER_FAMILIES; f++) o.counts[f] = uint8_t(ver_family(scale, c.degree, dealt, f, family[f]));
        const int v = s.version[p], vf = (v - 1) / VER_STEPS, vs = (v - 1) % VER_STEPS;
        int midis[8], n = c.n;
        char letter[32];
        std::memcpy(midis, c.midis, sizeof c.midis);
        std::snprintf(letter, sizeof letter, "%s", c.letter);
        int cls = c.cls < CL_DIM ? c.cls : CL_SUS; // the engine turns a bare dim into sus4
        if (v >= 1 && v < VER_CODES && vs < o.counts[vf]) {
            n = ver_voice(&c, first, scale, e.tonic, c.degree, &family[vf][vs], midis, letter, sizeof letter);
            cls = ver_class(&family[vf][vs]);
            ver_outside(midis, n, scale, e.tonic, root, o.outside, sizeof o.outside);
            o.version = uint8_t(v);
        }
        o.n = uint8_t(n);
        for (int k = 0; k < n; k++) o.notes[k] = uint8_t(midis[k] < 0 ? 0 : midis[k] > 127 ? 127 : midis[k]);
        std::qsort(o.notes, o.n, 1, detail::cmp_u8);
        o.steps = detail::voice(o, s.voice[p]);
        std::snprintf(o.name, sizeof o.name, "%s", letter);
        if (o.steps) { size_t l = std::strlen(o.name); std::snprintf(o.name + l, sizeof o.name - l, " %+d", o.steps); }
        o.cls = cls;
        o.degree = c.degree;
    }
    out.hum = s.hum;
    out.strum = s.strum;
    out.dir = s.dir;
    return out;
}

// ---- the player (render_vst.c: due, release, silence, strum_order, press) ----
// Times are in samples. `emit(on, note, velocity, at)` sends a note; a note two pads share stops only when the last of
// them lets go, and one struck again is retriggered rather than stacked.
inline constexpr int sweep_ms[5] = {0, 25, 60, 120, 320}; // one sweep across the chord, Tight to Roll
inline constexpr double sweep_curve = 0.85, inner_weight = 0.88;
inline constexpr int hum_amt[5] = {0, 22, 50, 80, 125};    // Humanize's Feel stops, percent
inline constexpr int min_hold_ms = 40;
enum { dir_up, dir_down, dir_outin, dir_inout, dir_random };

// Render's random draws (render_vst.c): a xorshift32 step of `x`, and a draw in [0, 1) from its top 24 bits.
inline uint32_t draw_next(uint32_t& x) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
inline double draw01(uint32_t& x) { return (draw_next(x) >> 8) * (1.0 / 16777216.0); }

// The order a chord of `n` notes (low to high) starts in for Direction `dir`, an index into them for each turn: Random
// shuffles with `rand01`'s draws (render_vst.c, strum_order).
template <class Rand> inline void strum_order(int n, int dir, int* order, Rand&& rand01) {
    int k = 0;
    if (dir == dir_down) for (int i = n - 1; i >= 0; i--) order[k++] = i;
    else if (dir == dir_outin) { int lo = 0, hi = n - 1; bool flip = true; while (lo <= hi) { order[k++] = flip ? lo++ : hi--; flip = !flip; } }
    else if (dir == dir_inout) {
        int mid = (n - 1) / 2;
        order[k++] = mid;
        for (int o = 1; k < n; o++) {
            if (mid - o >= 0) order[k++] = mid - o;
            if (k < n && mid + o <= n - 1) order[k++] = mid + o;
        }
    } else {
        for (int i = 0; i < n; i++) order[k++] = i;
        if (dir == dir_random)
            for (int i = n - 1; i > 0; i--) { int j = int(rand01() * (i + 1)); if (j > i) j = i; int t = order[i]; order[i] = order[j]; order[j] = t; }
    }
}

// Found OS 0.10.25: Render's strum, taken out of Player::press so the player and Roll's ROLL again on a recorded chord
// (shell/roll_chord.cpp) time a chord the same way. For a chord of `n` notes (low to high) struck at `vel` with Strum
// `strum` and Direction `dir`: `order[k]` the note starting k-th, `onset[k]` its start in seconds after the first, the
// sweep shorter the harder the press; the random draws from `rand01`, in Render's order (Direction's shuffle, then the
// sweep, then each gap), so the player's own draws after these (its velocity weights, Humanize) come where they did.
// `n` at most strum_notes.
inline constexpr int strum_notes = 32;
template <class Rand> inline void strum_timing(int n, int strum, int dir, int vel, int* order, double* onset, Rand&& rand01) {
    strum_order(n, dir, order, rand01);
    for (int k = 0; k < n; k++) onset[k] = 0;
    if (strum && n > 1) {
        double sweep = sweep_ms[strum] / 1000.0 * (1.3 - 0.6 * vel / 127.0) * (1 + (rand01() * 2 - 1) * 0.15);
        double gap[strum_notes], total = 0;
        for (int k = 1; k < n; k++) {
            gap[k] = (std::pow(double(k) / (n - 1), sweep_curve) - std::pow(double(k - 1) / (n - 1), sweep_curve)) * (1 + (rand01() * 2 - 1) * 0.25);
            total += gap[k];
        }
        for (int k = 1; k < n; k++) onset[k] = onset[k - 1] + gap[k] / total * sweep;
    }
}

class Player {
public:
    explicit Player(double sample_rate, uint32_t seed = 0x5346526eu) : sr(sample_rate), rng(seed ? seed : 1) {}
    void seed(uint32_t s) { rng = s ? s : 1; }

    template <class Emit> void press(const Grid& g, int pad, int vel, uint64_t at, Emit&& emit) {
        silence(pad, at, emit);
        const PadChord& c = g.pad[pad];
        Play& pp = play[pad];
        double amt = hum_amt[g.hum] / 100.0;
        int order[max_notes], n = c.n;
        double onset[max_notes] = {0}, weight[max_notes];
        strum_timing(n, g.strum, g.dir, vel, order, onset, [this] { return rand01(); });
        pp.n = n;
        pp.down = true;
        pp.pressed_at = at;
        for (int k = 0; k < n; k++) weight[k] = 1;
        if (g.strum && n > 1) {
            for (int k = 0; k < n; k++) {
                int idx = order[k];
                weight[k] = (1 - 0.15 * k / (n - 1)) * (idx == 0 || idx == n - 1 ? 1 : inner_weight) * (1 + (rand01() * 2 - 1) * 0.05);
            }
        }
        for (int k = 0; k < n; k++) {
            Voice& v = pp.v[order[k]];
            double dt = onset[k], gm = weight[k];
            if (amt > 0) {
                dt += rand01() * 0.055 * amt;
                double h = 1 + (rand01() * 2 - 1) * 0.30 * amt;
                gm *= h < 0.35 ? 0.35 : h > 1.25 ? 1.25 : h;
            }
            long lv = std::lround(vel * gm);
            v.note = c.notes[order[k]];
            v.vel = uint8_t(lv < 1 ? 1 : lv > 127 ? 127 : lv);
            v.on = at + uint64_t(std::llround(dt * sr));
            v.off = never;
            v.state = waiting;
        }
        due(at + 1, emit); // whatever is due now goes out now
    }
    // A pad lets go of exactly the notes it started: sounding notes stop now, and notes still waiting in a strum keep
    // their turn and are held as long as the pad was.
    template <class Emit> void release(int pad, uint64_t at, Emit&& emit) {
        Play& pp = play[pad];
        sending = pad;
        if (!pp.down) return;
        pp.down = false;
        uint64_t hold = at - pp.pressed_at, least = uint64_t(sr * min_hold_ms / 1000);
        if (hold < least) hold = least;
        for (int k = 0; k < pp.n; k++) {
            Voice& v = pp.v[k];
            if (v.state == sounding) off(v, at, emit);
            else if (v.state == waiting) v.off = v.on + hold;
        }
    }
    // Everything due before `until` goes out.
    template <class Emit> void due(uint64_t until, Emit&& emit) {
        for (int p = 0; p < 16; p++) {
            Play& pp = play[p];
            sending = p;
            for (int k = 0; k < pp.n; k++) {
                Voice& v = pp.v[k];
                if (v.state == waiting && v.on < until) on(v, v.on, emit);
                if (v.state == sounding && v.off < until) off(v, v.off, emit);
            }
        }
    }
    // Found OS 0.10.25: the pad whose notes `emit` is being given now (-1 before any), so a caller can tie each note to
    // the press it belongs to. Only read: what the player sends and when is as above.
    int from_pad() const { return sending; }
    // Every note stops now: a pad mode left, the track changed.
    template <class Emit> void all_off(uint64_t at, Emit&& emit) { for (int p = 0; p < 16; p++) silence(p, at, emit); }
    bool busy() const { for (const auto& pp : play) for (int k = 0; k < pp.n; k++) if (pp.v[k].state != idle) return true; return false; }
    // Found OS 0.10.31: pad `pad` pressed and not yet let go (Render versions step only a held pad).
    bool held(int pad) const { return pad >= 0 && pad < 16 && play[pad].down; }
    // Found OS: when `due` next has a note to send (a waiting note's start, a sounding one's set end), UINT64_MAX
    // for none. Only reads: what the player sends and when is as above.
    uint64_t next_due() const {
        uint64_t next = never;
        for (const auto& pp : play)
            for (int k = 0; k < pp.n; k++) {
                const Voice& v = pp.v[k];
                if (v.state == waiting && v.on < next) next = v.on;
                else if (v.state == sounding && v.off < next) next = v.off;
            }
        return next;
    }

private:
    static constexpr uint64_t never = UINT64_MAX;
    enum State : uint8_t { idle, waiting, sounding };
    struct Voice { uint8_t note = 0, vel = 0; State state = idle; uint64_t on = 0, off = 0; };
    struct Play { int n = 0; bool down = false; uint64_t pressed_at = 0; Voice v[max_notes]; };

    double rand01() { return draw01(rng); }
    template <class Emit> void on(Voice& v, uint64_t at, Emit& emit) {
        uint8_t m = v.note;
        if (sounding_count[m]) emit(false, m, uint8_t(0), at);
        if (sounding_count[m] < 255) sounding_count[m]++;
        emit(true, m, v.vel, at);
        v.state = sounding;
    }
    template <class Emit> void off(Voice& v, uint64_t at, Emit& emit) {
        uint8_t m = v.note;
        if (v.state == sounding && sounding_count[m] && --sounding_count[m] == 0) emit(false, m, uint8_t(0), at);
        v.state = idle;
    }
    template <class Emit> void silence(int pad, uint64_t at, Emit& emit) {
        Play& pp = play[pad];
        sending = pad;
        for (int k = 0; k < pp.n; k++) off(pp.v[k], at, emit);
        pp.n = 0;
        pp.down = false;
    }

    double sr;
    uint32_t rng;
    int sending = -1; // from_pad()
    Play play[16];
    uint8_t sounding_count[128] {};
};

} // namespace melodee::render
