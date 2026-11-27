// SPDX-License-Identifier: AGPL-3.0-only
// Found OS's port of Render's pads (src/melodee/render/render_chords.h) against Render for MPC's own plugin code:
// tests/render_fixture.h holds what the plugin itself makes and sends, written by tools/render_fixture.c. The cases
// and the hashing here and there must stay in step: change both or neither.
#include "melodee/render/render_chords.h"
#include "render_fixture.h"
#include <cstdio>
#include <vector>

using namespace melodee::render;
using u64 = unsigned long long;

namespace {
void fnv(u64& h, const void* p, size_t n) { auto b = static_cast<const unsigned char*>(p); for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ULL; } }

Grid grid(Takes& takes, int genre, int scale, int key, int dev, int size, int bass, const int rows[4], const int voice[16]) {
    Settings s;
    s.genre = genre; s.scale = scale; s.key = key; s.dev = dev; s.size = size; s.bass = bass; s.voicelead = 0; s.octave = 1;
    for (int r = 0; r < 4; r++) s.rows[r] = rows[r];
    for (int p = 0; p < 16; p++) s.voice[p] = voice[p];
    return build(s, takes);
}
void hash_grid(u64& h, const Grid& g) {
    for (const auto& p : g.pad) {
        unsigned char n = p.n, cls = (unsigned char)p.cls;
        fnv(h, &n, 1); fnv(h, p.notes, n); fnv(h, p.name, std::strlen(p.name) + 1); fnv(h, &cls, 1);
    }
    for (const auto& r : g.rownum) fnv(h, r, std::strlen(r) + 1);
}
struct Sent { bool on; uint8_t note, vel; u64 at; };
} // namespace

int main() {
    static const int rowsets[2][4] = {{0, 0, 0, 0}, {3, 7, 11, 19}}, keys[2] = {0, 9}, vels[3] = {20, 100, 127};
    static const int zero[16] = {0};
    int failed = 0, cases = 0;
    Takes takes;
    for (int g = 0; g < 7; g++)
        for (int s = 0; s < 9; s++) {
            u64 h = 1469598103934665603ULL;
            for (int k = 0; k < 2; k++) for (int d = 0; d < 3; d++) for (int z = 0; z < 3; z++) for (int b = 0; b < 3; b++) for (int r = 0; r < 2; r++) {
                hash_grid(h, grid(takes, g, s, keys[k], d, z, b, rowsets[r], zero)); cases++;
            }
            if (h != render_grid_digest[g][s]) { std::printf("grid differs from Render: genre %d, scale %d\n", g, s); failed++; }
        }
    u64 hv = 1469598103934665603ULL;
    for (int v = -voice_range; v <= voice_range; v++) {
        int voice[16];
        for (int p = 0; p < 16; p++) voice[p] = (p % 2 ? v : -v) + (p % 3) - 1;
        for (int p = 0; p < 16; p++) if (voice[p] > voice_range) voice[p] = voice_range; else if (voice[p] < -voice_range) voice[p] = -voice_range;
        hash_grid(hv, grid(takes, 3, 1, 9, 1, 1, 1, rowsets[0], voice)); cases++;
    }
    if (hv != render_voicing_digest) { std::printf("voicing differs from Render\n"); failed++; }
    for (int st = 0; st < 5; st++) {
        u64 h = 1469598103934665603ULL;
        for (int dir = 0; dir < 5; dir++) for (int hum = 0; hum < 5; hum++) for (int vi = 0; vi < 3; vi++) for (int late = 0; late < 2; late++) for (int two = 0; two < 2; two++) {
            Grid g = grid(takes, 3, 1, 9, 1, 1, 1, rowsets[0], zero);
            g.hum = hum; g.strum = st; g.dir = dir;
            Player player(44100, 0x5346526eu);
            std::vector<Sent> sent;
            auto emit = [&](bool on, uint8_t note, uint8_t vel, uint64_t at) { sent.push_back({on, note, vel, at}); };
            uint64_t at = 1000, rel = at + (late ? 30000 : 200);
            player.press(g, 5, vels[vi], at, emit);
            if (two) player.press(g, 4, vels[vi], at + 300, emit);
            player.due(rel, emit); player.release(5, rel, emit);
            if (two) { player.due(rel + 500, emit); player.release(4, rel + 500, emit); }
            player.due(rel + 100000, emit);
            for (const auto& e : sent) {
                unsigned char on = e.on, note = e.note, vel = e.vel;
                fnv(h, &on, 1); fnv(h, &note, 1); fnv(h, &vel, 1); fnv(h, &e.at, sizeof e.at);
            }
            cases++;
        }
        if (h != render_player_digest[st]) { std::printf("player differs from Render: strum %d\n", st); failed++; }
    }
    if (cases != render_fixture_cases) { std::printf("%d cases here, %d in the fixture\n", cases, render_fixture_cases); failed++; }
    if (failed) return 1;
    std::printf("render ok: %d cases match Render's own code\n", cases);
    return 0;
}
