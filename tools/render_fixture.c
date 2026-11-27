/* Writes tests/render_fixture.h from Render for MPC's own plugin code, so tests/found_render.cpp can hold Found OS's
 * port (src/melodee/render/render_chords.h) to it exactly. Render is not part of this repository; build this on a Mac
 * that has it, in Render's own host-test mode:
 *
 *   clang -std=gnu11 -DHOST_TEST -w -I ~/_mpc-vst-render/vst -o /tmp/render_fixture tools/render_fixture.c -lm
 *   /tmp/render_fixture > tests/render_fixture.h
 *
 * The cases and the hashing here and in tests/found_render.cpp must stay in step: change both or neither. */
#include "render_vst.c"

typedef unsigned long long u64;
static rn_t G;
static void fnv(u64 *h, const void *p, size_t n) { const unsigned char *b = p; for (size_t i = 0; i < n; i++) { *h ^= b[i]; *h *= 1099511628211ULL; } }

static void grid(int genre, int scale, int key, int dev, int size, int bass, const int rows[4], const int voice[16]) {
    memset(&G, 0, sizeof G);
    G.zone[P_GENRE] = genre; G.zone[P_SCALE] = scale; G.zone[P_KEY] = key; G.zone[P_DEV] = dev;
    G.zone[P_SIZE] = size; G.zone[P_BASS] = bass; G.zone[P_VL] = 0; G.zone[P_OCT] = 1;
    for (int r = 0; r < 4; r++) G.zone[P_ROW0 + r] = rows[r];
    for (int p = 0; p < 16; p++) G.zone[P_VOICE0 + p] = VOICE_RANGE + voice[p];
    G.map_msg = map_pack(57, scale);   /* learned, so the bands are on */
    build(&G);
}
static void hash_grid(u64 *h) {
    for (int p = 0; p < 16; p++) {
        unsigned char n = G.built.pad[p].n, cls = (unsigned char)G.cls[p];
        fnv(h, &n, 1); fnv(h, G.built.pad[p].notes, n); fnv(h, G.name[p], strlen(G.name[p]) + 1); fnv(h, &cls, 1);
    }
    for (int r = 0; r < 4; r++) fnv(h, G.rownum[r], strlen(G.rownum[r]) + 1);
}
static void hash_sent(u64 *h) {
    for (int i = 0; i < g_nsent; i++) {
        unsigned char on = (unsigned char)g_sent[i].on, note = (unsigned char)g_sent[i].note, vel = (unsigned char)g_sent[i].vel;
        u64 at = g_sent[i].at;
        fnv(h, &on, 1); fnv(h, &note, 1); fnv(h, &vel, 1); fnv(h, &at, sizeof at);
    }
}

int main(void) {
    static const int rowsets[2][4] = {{0, 0, 0, 0}, {3, 7, 11, 19}}, keys[2] = {0, 9}, vels[3] = {20, 100, 127};
    static const int zero[16] = {0};
    int cases = 0;
    printf("// Written by tools/render_fixture.c from Render for MPC's own plugin code (~/_mpc-vst-render, 17a3451).\n");
    printf("// Do not edit: rebuild it from Render. tests/found_render.cpp holds Found OS's port to these.\n#pragma once\n\n");
    printf("static const unsigned long long render_grid_digest[7][9] = {\n");
    for (int g = 0; g < 7; g++) {
        printf("    {");
        for (int s = 0; s < 9; s++) {
            u64 h = 1469598103934665603ULL;
            for (int k = 0; k < 2; k++) for (int d = 0; d < 3; d++) for (int z = 0; z < 3; z++) for (int b = 0; b < 3; b++) for (int r = 0; r < 2; r++) {
                grid(g, s, keys[k], d, z, b, rowsets[r], zero); hash_grid(&h); cases++;
            }
            printf("%s0x%016llxULL", s ? ", " : "", h);
        }
        printf("},\n");
    }
    printf("};\n");
    u64 hv = 1469598103934665603ULL;
    for (int v = -VOICE_RANGE; v <= VOICE_RANGE; v++) {
        int voice[16];
        for (int p = 0; p < 16; p++) voice[p] = (p % 2 ? v : -v) + (p % 3) - 1;   /* every pad its own, some past the ends */
        for (int p = 0; p < 16; p++) if (voice[p] > VOICE_RANGE) voice[p] = VOICE_RANGE; else if (voice[p] < -VOICE_RANGE) voice[p] = -VOICE_RANGE;
        grid(3, 1, 9, 1, 1, 1, rowsets[0], voice); hash_grid(&hv); cases++;
    }
    printf("static const unsigned long long render_voicing_digest = 0x%016llxULL;\n", hv);
    printf("static const unsigned long long render_player_digest[5] = {");
    for (int st = 0; st < 5; st++) {
        u64 h = 1469598103934665603ULL;
        for (int dir = 0; dir < 5; dir++) for (int hum = 0; hum < 5; hum++) for (int vi = 0; vi < 3; vi++) for (int late = 0; late < 2; late++) for (int two = 0; two < 2; two++) {
            grid(3, 1, 9, 1, 1, 1, rowsets[0], zero);
            G.live = G.built; G.live.hum = hum; G.live.strum = st; G.live.dir = dir;
            G.sr = 44100; G.rng = 0x5346526eu; G.burst_t0 = 0; G.burst_n = 0; g_nsent = 0;
            uint64_t at = 1000, rel = at + (late ? 30000 : 200);
            press(&G, 5, 0, vels[vi], at);
            if (two) press(&G, 4, 0, vels[vi], at + 300);
            due(&G, rel); release(&G, 5, rel);
            if (two) { due(&G, rel + 500); release(&G, 4, rel + 500); }
            due(&G, rel + 100000);
            hash_sent(&h); cases++;
        }
        printf("%s0x%016llxULL", st ? ", " : "", h);
    }
    printf("};\nstatic const int render_fixture_cases = %d;\n", cases);
    return 0;
}
