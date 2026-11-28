/* Writes tests/generate_fixture.h from Generate for MPC's own plugin code, so tests/found_generate.cpp can hold Found
 * OS's port (src/melodee/generate/generate_groove.h) to it exactly. Generate is not part of this repository; build this
 * on a Mac that has it, in Generate's own host-test mode:
 *
 *   clang -std=gnu11 -O2 -ffp-contract=off -DHOST_TEST -w -I ~/_mpc-vst-generate/vst -o /tmp/generate_fixture tools/generate_fixture.c -lm
 *   /tmp/generate_fixture > tests/generate_fixture.h
 *
 * Every pad, velocity, note, list and count is hashed exactly. A time is hashed twice: to a millionth of a quarter
 * note in its case's digest, and as the double's own bits in one digest for the whole run (gen_bits_digest). The
 * plugin's own builds do not agree with each other to the last bit, measured 2026-11-28 on every event at every Feel:
 * glibc's sin differs from Apple's in the last bit for 13 of the 512 values gen_noise takes, and gcc 12's arm64 build
 * (the Live III's, -std=gnu11) fuses multiplies into adds where the armhf one (the One+'s) cannot, so a hit's time moves
 * by up to 1.24e-12 quarter notes between them, and no pad, velocity or 32nd ever does. So the case digests hold on
 * every build, and the bits digest is held only on an arm64 Mac, where this is written. -ffp-contract=off is part of
 * the build, here and for the test, for that digest: every multiply and add is rounded on its own, as the C is
 * written.
 *
 * It drives the plugin as tools in ~/_MPCdev/mockups/generate do, calling its own functions on a gen_t, and for the
 * punch-ins also through its own run(), with a host that only reports the transport. The cases and the hashing here
 * and in tests/found_generate.cpp must stay in step: change both or neither. */
#include "generate_vst.c"

typedef unsigned long long u64;
static gen_t G;
static void fnv(u64 *h, const void *p, size_t n) { const unsigned char *b = p; for (size_t i = 0; i < n; i++) { *h ^= b[i]; *h *= 1099511628211ULL; } }
static void fnv1(u64 *h, int v) { unsigned char b = (unsigned char)v; fnv(h, &b, 1); }
static void fnvd(u64 *h, double d) { fnv(h, &d, sizeof d); }
#define BASIS 1469598103934665603ULL
/* A time goes into its case's digest to a millionth of a quarter note, which holds on every build of the plugin, and
 * its own bits go into HB, one digest for the whole run, held only on the kind of Mac this is written on. */
static u64 HB = BASIS;
static void fnvt(u64 *h, double t) { long long u = llround(t * 1e6); fnv(h, &u, sizeof u); fnvd(&HB, t); }

/* ---- the cases, as tests/found_generate.cpp has them ---- */
typedef struct { int groove, stop, take[NDRUM], dens[NDRUM], mute[NDRUM]; } set_t;
enum { ACT_END = -9, ACT_STOP = -1, ACT_JUMP = -2, ACT_LISTS = -3 };
typedef struct { double c; int pad, down; double to; } act_t;   /* c: on the clock, in quarter notes */
typedef struct { const char *name; act_t a[32]; } script_t;
#define D(c, p) {c, p, 1, 0}
#define U(c, p) {c, p, 0, 0}
#define STOP(c) {c, ACT_STOP, 0, 0}
#define JUMP(c, to) {c, ACT_JUMP, 0, to}
#define LISTS(c) {c, ACT_LISTS, 0, 0}
#define END {0, ACT_END, 0, 0}
/* Pads: A01 Hold 0, A02 Drop 1, A03 Cut 2, A04 free 3, A05 Half-time 4, A06 Repeat 1/4 5, A07 Repeat 1/8 6, A08 free
 * 7, A09 Fill 8, A10 Fill no hats 9, A11 Fill hats 10, A12 Strip 11, A13 Roll 12, A14 Roll speeding up 13, A15 Roll
 * kick 14, A16 Flam 15. Each script runs two loops of the groove, clock 0 to 16. */
static const script_t SCRIPTS[] = {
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
    /* the transport: through run() only; the 32nd by 32nd cases leave these actions out */
    {"a stop with Fill held", {D(1.0, 8), STOP(3.0), U(4.0, 8), D(5.0, 12), U(6.0, 12), END}},
    {"a relocation with a Repeat held", {D(1.3, 5), JUMP(2.5, 6.0), U(4.0, 5), D(5.0, 8), U(6.0, 8), END}},
    {"new lists while playing", {D(1.0, 8), LISTS(2.0), U(5.0, 8), LISTS(6.0), D(9.0, 12), U(10.0, 12), END}},
    {"Hold through a stop", {D(1.0, 0), D(1.5, 8), U(2.0, 8), STOP(3.0), U(4.0, 0), D(5.0, 8), U(5.5, 8), END}},
};
#define NSCRIPT ((int)(sizeof SCRIPTS / sizeof SCRIPTS[0]))
static const int PUNCH_GROOVE[4] = {0, 1, 2, 4};   /* hip hop, notebook, funk, soul */

static set_t plain(int groove, int stop) {
    set_t s = {groove, stop, {0, 0, 0, 0}, {DENS_PLAYED, DENS_PLAYED, DENS_PLAYED, DENS_PLAYED}, {0, 0, 0, 0}};
    return s;
}
static set_t lists_case(int n, int k) {
    set_t s = plain(n, 4 - n % 5);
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
static set_t punch_case(int i) {   /* i: 0 .. 71, groove, Feel, mute */
    set_t s = plain(PUNCH_GROOVE[i % 4], (i / 4) % 3 * 2);
    int m = (i / 12) % 3;
    if (m) s.mute[m == 1 ? 1 : 0] = 1;   /* the snare, or the kick */
    return s;
}
static double punch_tempo(int i) { return i / 36 ? 120.0 : 90.0; }
static set_t alt_lists(set_t s) {   /* what "new lists" changes to */
    s.take[0] = 5;
    s.dens[2] = 6;
    return s;
}

/* ---- the plugin, driven ---- */
static VstTimeInfo TI;
static intptr_t host(AEffect *e, int32_t op, int32_t idx, intptr_t v, void *p, float o) {
    (void)e; (void)idx; (void)v; (void)p; (void)o;
    return op == audioMasterGetTime ? (intptr_t)&TI : 0;
}
static void fresh(void) {   /* a new instance as VSTPluginMain leaves it, less its random groove and its port */
    memset(&G, 0, sizeof G);
    pthread_mutex_init(&G.lock, NULL);
    G.master = host;
    G.fx.object = &G;
    G.sr = 44100;
    memset(G.pressed, 255, sizeof G.pressed);
    G.pad_base = LAYOUT_BASE;
    G.port = -1;
}
static void apply(const set_t *s) {   /* the port's rebuild, through the plugin's own calls */
    load_groove(&G, s->groove);
    set_stop(&G, s->stop);
    for (int d = 0; d < NDRUM; d++) { G.take[d] = s->take[d]; G.dens[d] = s->dens[d]; G.mute[d] = s->mute[d]; }
    build_play(&G);
    publish(&G);
}

static void hash_events(u64 *h, const events_t *e) {
    fnv(h, &e->n, sizeof e->n);
    for (int i = 0; i < e->n; i++) { fnvt(h, e->ev[i].ppq); fnv1(h, e->ev[i].pad); fnv1(h, e->ev[i].note); fnv1(h, e->ev[i].vel); }
}
static void hash_lists(u64 *h, const lists_t *l) {
    for (int v = 0; v < NVAR; v++) {
        const slotted_t *s = &l->v[v];
        fnv(h, s->first, sizeof s->first);
        for (int i = 0; i < s->first[SLOTS]; i++) { fnvt(h, s->ev[i].d); fnv1(h, s->ev[i].pad); fnv1(h, s->ev[i].note); fnv1(h, s->ev[i].vel); }
    }
    fnv(h, l->silent, sizeof l->silent);
}
static void hash_hits(u64 *h, const hit_t *out, int n) {
    fnv(h, &n, sizeof n);
    for (int i = 0; i < n; i++) { fnvt(h, out[i].t); fnv1(h, out[i].pad); fnv1(h, out[i].note); fnv1(h, out[i].vel); }
}

/* The 32nd by 32nd cases: the plugin's own fx_down, fx_up and slot_hits, every 32nd of two loops. An action lands
 * before the first 32nd past it; the loop point is a jump from 8 to 0, as run() makes it. */
static void punch_direct(const script_t *sc, double tempo, u64 *h) {
    fx_clear(&G);
    G.clk_off = 0;
    restart_slots(&G, 0);
    int a = 0;
    for (int i = 0; i < 2 * SLOTS; i++) {
        double c = i * SLOT;
        for (; sc->a[a].pad != ACT_END && sc->a[a].c < c; a++) {
            const act_t *x = &sc->a[a];
            if (x->pad < 0) continue;
            if (x->down) fx_down(&G, PAD_FX[x->pad], x->c - G.clk_off);
            else fx_up(&G, PAD_FX[x->pad], x->c - G.clk_off);
        }
        if (i == SLOTS) { G.clk_off += 8.0 - 0.0; restart_slots(&G, 0.0); }
        hit_t out[MAX_SLOT_HITS];
        int n = slot_hits(&G, c - G.clk_off, tempo, out);
        hash_hits(h, out, n);
    }
}

/* Through run(): blocks of `frames` at `tempo`, the sequence looping at 8, the pads as MIDI on Generate's own track
 * (C major from 48, as the plugin reads them). Every note-on it sends is hashed, its time, note and velocity. */
static int pad_note(int pad) { static const int maj[7] = {0, 2, 4, 5, 7, 9, 11}; return 48 + 12 * (pad / 7) + maj[pad % 7]; }
static void punch_run(const script_t *sc, set_t s, double tempo, int frames, u64 *h) {
    static float buf[2][1024];
    float *out[2] = {buf[0], buf[1]};
    double rate = tempo / 60.0 / G.sr, pos = 0, clock = 0;
    int a = 0, alt = 0;
    g_nsent = 0;
    while (clock < 16.0) {
        double cs = clock, ce = clock + frames * rate;
        int play = 1;
        G.nin = 0;
        for (; sc->a[a].pad != ACT_END && sc->a[a].c < ce; a++) {
            const act_t *x = &sc->a[a];
            if (x->pad == ACT_STOP) play = 0;
            else if (x->pad == ACT_JUMP) pos = x->to;
            else if (x->pad == ACT_LISTS) { alt = !alt; set_t t = alt ? alt_lists(s) : s; apply(&t); }
            else {
                int delta = (int)((x->c - cs) / rate);
                if (delta < 0) delta = 0;
                if (delta > frames - 1) delta = frames - 1;
                G.in[G.nin].delta = delta;
                G.in[G.nin].st = x->down ? 0x90 : 0x80;
                G.in[G.nin].note = (uint8_t)pad_note(x->pad);
                G.in[G.nin].vel = x->down ? 100 : 64;
                G.nin++;
            }
        }
        TI.ppqPos = pos;
        TI.tempo = tempo;
        TI.flags = kVstPpqPosValid | kVstTempoValid | (play ? kVstTransportPlaying : 0);
        run(&G.fx, out, frames, 0);
        if (!play) pos = 0;
        else { pos += frames * rate; if (pos >= 8.0) pos -= 8.0; }
        clock = ce;
    }
    for (int i = 0; i < g_nsent; i++)
        if (g_sent[i].on) { fnvt(h, g_sent[i].ppq); fnv1(h, g_sent[i].note); fnv1(h, g_sent[i].vel); }
}

static void row(const char *name, const u64 *d, int n) {
    printf("static const unsigned long long %s[%d] = {", name, n);
    for (int i = 0; i < n; i++) printf("%s0x%016llxULL", i ? (i % 4 ? ", " : ",\n    ") : "\n    ", d[i]);
    printf("\n};\n");
}

int main(void) {
    static u64 groove[GROOVES], play[GROOVES * NDRUM], mix[GROOVES], events[GROOVES * NFEEL], lists[GROOVES],
        direct[NSCRIPT], ran[NSCRIPT];
    int cases = 0;
    static const int nomute[NDRUM] = {0, 0, 0, 0};
    static events_t ev;
    fresh();
    for (int n = 0; n < GROOVES; n++) {
        /* the groove as Generate writes it: its set, its name, its grid */
        load_groove(&G, n);
        u64 h = BASIS;
        fnv1(&h, G.set); fnv(&h, G.groove.name, strlen(G.groove.name) + 1); fnv(&h, G.groove.vel, sizeof G.groove.vel);
        groove[n] = h; cases++;
        /* what plays: each drum at every take and every density, the others as played */
        for (int d = 0; d < NDRUM; d++) {
            h = BASIS;
            for (int t = 0; t < TAKES; t++)
                for (int z = 0; z < NDENS; z++) {
                    for (int e = 0; e < NDRUM; e++) { G.take[e] = 0; G.dens[e] = DENS_PLAYED; }
                    G.take[d] = t; G.dens[d] = z;
                    build_play(&G);
                    fnv(&h, G.play.vel, sizeof G.play.vel); fnv(&h, G.taken.vel, sizeof G.taken.vel); cases++;
                }
            play[n * NDRUM + d] = h;
        }
        /* every drum moved at once */
        h = BASIS;
        for (int t = 0; t < TAKES; t++) {
            static const int tm[NDRUM] = {1, 4, 8, 13}, ta[NDRUM] = {0, 1, 2, 5};
            for (int d = 0; d < NDRUM; d++) { G.take[d] = (t * tm[d] + ta[d]) % TAKES; G.dens[d] = (t + 2 * d) % NDENS; }
            build_play(&G);
            fnv(&h, G.play.vel, sizeof G.play.vel); fnv(&h, G.taken.vel, sizeof G.taken.vel); cases++;
        }
        mix[n] = h;
        /* the events at every Feel stop, as played */
        for (int d = 0; d < NDRUM; d++) { G.take[d] = 0; G.dens[d] = DENS_PLAYED; }
        build_play(&G);
        for (int f = 0; f < NFEEL; f++) {
            h = BASIS;
            build_events(&G.play, &GEN_SETS[G.set], FEEL_AMT[f], nomute, &ev);
            hash_events(&h, &ev);
            events[n * NFEEL + f] = h; cases++;
        }
        /* the lists the punch-ins play from, as published: plainly, and with takes, densities and mutes */
        h = BASIS;
        for (int k = 0; k < 2; k++) {
            set_t s = lists_case(n, k);
            apply(&s);
            hash_lists(&h, &G.pending); cases++;
        }
        lists[n] = h;
    }
    for (int sc = 0; sc < NSCRIPT; sc++) {
        u64 h = BASIS;
        for (int i = 0; i < 72; i++) {
            set_t s = punch_case(i);
            fresh();
            apply(&s);
            memcpy(&G.live, &G.pending, sizeof G.live);   /* the audio side's copy, as run() takes it */
            punch_direct(&SCRIPTS[sc], punch_tempo(i), &h); cases++;
        }
        direct[sc] = h;
        h = BASIS;
        for (int i = 0; i < 72; i += 3) {   /* a third of them, still every groove, Feel, mute and tempo */
            set_t s = punch_case(i);
            fresh();
            apply(&s);
            punch_run(&SCRIPTS[sc], s, punch_tempo(i), i % 2 ? 512 : 192, &h); cases++;
        }
        ran[sc] = h;
    }
    u64 hs = BASIS;   /* the scripts themselves, so a case changed on one side only is caught */
    for (int sc = 0; sc < NSCRIPT; sc++) {
        fnv(&hs, SCRIPTS[sc].name, strlen(SCRIPTS[sc].name) + 1);
        for (int a = 0; SCRIPTS[sc].a[a].pad != ACT_END; a++) {
            const act_t *x = &SCRIPTS[sc].a[a];
            fnvd(&hs, x->c); fnv(&hs, &x->pad, sizeof x->pad); fnv(&hs, &x->down, sizeof x->down); fnvd(&hs, x->to);
        }
    }

    printf("// Written by tools/generate_fixture.c from Generate for MPC's own plugin code (~/_mpc-vst-generate, f732783).\n");
    printf("// Do not edit: rebuild it from Generate. tests/found_generate.cpp holds Found OS's port to these.\n#pragma once\n\n");
    row("gen_groove_digest", groove, GROOVES);
    row("gen_play_digest", play, GROOVES * NDRUM);
    row("gen_mix_digest", mix, GROOVES);
    row("gen_events_digest", events, GROOVES * NFEEL);
    row("gen_lists_digest", lists, GROOVES);
    row("gen_direct_digest", direct, NSCRIPT);
    row("gen_run_digest", ran, NSCRIPT);
    printf("static const unsigned long long gen_script_digest = 0x%016llxULL;\n", hs);
    printf("static const unsigned long long gen_bits_digest = 0x%016llxULL;   // every time's own bits, on an arm64 Mac\n", HB);
    printf("static const int gen_script_count = %d;\n", NSCRIPT);
    printf("static const int gen_fixture_cases = %d;\n", cases);
    return 0;
}
