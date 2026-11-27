/* Render's chord engine, ported from apps/render.html (2026-09-29).
 *
 * The page is the authority. Its tables come across untouched in engine_data.h, written by
 * tools/extract_engine.py; the functions here are ported by hand, one for one, under the page's own
 * names, and tools/parity.py holds them to the page CHORD FOR CHORD: it runs the page's own code in
 * JavaScriptCore with Math.random replaced by this file's generator, from the same seeds, and
 * requires identical notes, names, numerals and classes. That only works if every function here
 * draws random numbers in exactly the order the page does, so the order is the one thing never to
 * "tidy". Each draw is marked RNG.
 *
 * What is left out, and why: the chord class toggles (the MPC page has none, so every class is on,
 * which the page's own code treats as no filter at all); Manual (degrees typed as text); the lock
 * path in rowChords (the MPC has no locks: a row you like stays where its dial is); and every label
 * the web shows that the MPC does not.
 */
#include "engine_data.h"

static const char *const ENG_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const ENG_ROMAN[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
enum { CL_MAJ, CL_MIN, CL_DOM, CL_SUS, CL_AUG, CL_DIM };   /* the first five are the band's frames */
enum { DEV_TIGHT, DEV_BALANCED, DEV_LOOSE };

typedef struct {
    int scale, genre, dev, bass, voicelead;
    int size;        /* notes in a chord before any bass: 3, 4 or 5 */
    int tonic;       /* tonicMidi: the page's root of 60, plus the key, plus the octave in semitones */
} eng_t;

typedef struct {
    int degree, cls, n;
    int midis[6];              /* the page's order: the bass first when there is one */
    char letter[32], roman[32];
} eng_chord_t;

/* The page's Math.random, as xorshift32; tools/parity.py installs the same generator in the page. */
static double eng_rand(uint32_t *x) {
    uint32_t v = *x;
    v ^= v << 13; v ^= v >> 17; v ^= v << 5;
    *x = v;
    return (v >> 8) * (1.0 / 16777216.0);
}
static int eng_pick(uint32_t *x, int n) { return (int)floor(eng_rand(x) * n); }   /* Math.floor(Math.random()*n) */

static int eng_floor_div(int a, int b) { return (int)floor((double)a / b); }
static int eng_mod(int a, int b) { return ((a % b) + b) % b; }

/* buildChord: stack thirds within the scale, as semitone offsets from the tonic */
__attribute__((unused)) static void build_chord(const int8_t *scale, int degree, int n, int *out) {
    for (int i = 0; i < n; i++) {
        int idx = degree + i * 2;
        out[i] = scale[eng_mod(idx, 7)] + eng_floor_div(idx, 7) * 12;
    }
}

/* realizeSteps */
static void realize_steps(const int8_t *scale, int degree, int q, int *out) {
    for (int i = 0; i < ENG_QUAL_N[q]; i++) {
        int idx = degree + ENG_QUAL_STEPS[q][i];
        out[i] = scale[eng_mod(idx, 7)] + eng_floor_div(idx, 7) * 12;
    }
}

/* voiceLead: the rotation whose mean is nearest the last chord's; the first of equals wins */
static void voice_lead(int *t, int n, int have_prev, double prev_mean) {
    if (!have_prev) return;
    int best[6];
    double best_d = INFINITY;
    for (int inv = 0; inv < n; inv++) {
        int c[6];
        for (int k = 0; k < n; k++) c[k] = t[k] + (k < inv ? 12 : 0);
        double sum = 0;
        for (int k = 0; k < n; k++) sum += c[k];
        double d = fabs(sum / n - prev_mean);
        if (d < best_d) { best_d = d; memcpy(best, c, sizeof c); }
    }
    memcpy(t, best, n * sizeof *t);
}

static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

/* invert: the first `inv` notes up an octave, then sorted */
static void invert(int *t, int n, int inv) {
    for (int k = 0; k < inv && k < n; k++) t[k] += 12;
    qsort(t, n, sizeof *t, cmp_int);
}

/* OPEN: closed, drop2, wide */
static void open_style(int *m, int n, int style) {
    if (style == OPEN_CLOSED || n < 3) return;
    m[n - 2] -= 12;
    if (style == OPEN_WIDE) {
        if (n >= 4) m[n - 4] -= 12;
        else m[n - 1] += 12;
    }
    qsort(m, n, sizeof *m, cmp_int);
}

static int imin(const int *m, int n) { int v = m[0]; for (int i = 1; i < n; i++) if (m[i] < v) v = m[i]; return v; }
static int imax(const int *m, int n) { int v = m[0]; for (int i = 1; i < n; i++) if (m[i] > v) v = m[i]; return v; }

/* fitRange: whole octaves, and only while the other end stays inside */
static void fit_range(int *m, int n) {
    while (imax(m, n) > ENG_RANGE_HI && imin(m, n) - 12 >= ENG_RANGE_LO) for (int i = 0; i < n; i++) m[i] -= 12;
    while (imin(m, n) < ENG_RANGE_LO && imax(m, n) + 12 <= ENG_RANGE_HI) for (int i = 0; i < n; i++) m[i] += 12;
}

/* qualityPool: the genre's vocabulary that fits the chord size, weighted by Deviation. Weighting is
 * by repetition, and the order is the page's, since a pick is an index into it. */
static int quality_pool(const genre_t *g, int cap, int dev, int *pool) {
    int core[3], color[3], ncore = 0, ncolor = 0, n = 0;
#define FITS(q) (ENG_QUAL_N[q] <= cap && (!g->size_floor || ENG_QUAL_N[q] >= cap))
    for (int i = 0; i < g->ncore; i++) if (FITS(g->core[i])) core[ncore++] = g->core[i];
    for (int i = 0; i < g->ncolor; i++) if (FITS(g->color[i])) color[ncolor++] = g->color[i];
#undef FITS
    if (!ncore) { core[0] = cap >= 5 ? Q_NINTH : cap >= 4 ? Q_SEVENTH : Q_TRIAD; ncore = 1; }
    int sig_w = dev == DEV_TIGHT ? 1 : dev == DEV_LOOSE ? 2 : 3, color_w = dev == DEV_TIGHT ? 0 : dev == DEV_LOOSE ? 2 : 1;
    for (int i = 0; i < ncore; i++) for (int k = 0; k < sig_w; k++) pool[n++] = core[i];
    for (int i = 0; i < ncolor; i++) for (int k = 0; k < color_w; k++) pool[n++] = color[i];
    if (!n) pool[n++] = Q_TRIAD;
    return n;
}

/* chordClass */
static int chord_class(const int *t, int n, int q) {
    if (q == Q_SUS2 || q == Q_SUS4 || q == Q_SUS4_7) return CL_SUS;
    int third = t[1] - t[0], fifth = t[2] - t[0];
    if (fifth == 6) return n >= 4 && t[3] - t[0] == 10 ? CL_MIN : CL_DIM;
    if (fifth == 8) return CL_AUG;
    if (third == 3) return CL_MIN;
    if (n >= 4 && t[3] - t[0] == 10) return CL_DOM;
    return CL_MAJ;
}

/* chordLabel: the roman numeral with its quality */
static void chord_label(int degree, const int *t, int n, int q, char *out, size_t len) {
    char r[8];
    snprintf(r, sizeof r, "%s", ENG_ROMAN[degree % 7]);
    int third = t[1] - t[0], fifth = t[2] - t[0];
    if (q == Q_SUS2) { snprintf(out, len, "%ssus2", r); return; }
    if (q == Q_SUS4) { snprintf(out, len, "%ssus4", r); return; }
    if (q == Q_SUS4_7) { snprintf(out, len, "%s7sus4", r); return; }
    if (third == 3) for (char *c = r; *c; c++) *c = (char)(*c - 'A' + 'a');
    if (q == Q_SIX) { snprintf(out, len, "%s6", r); return; }
    if (q == Q_ADD9) { snprintf(out, len, "%sadd9", r); return; }
    if (q == Q_TRIAD) { snprintf(out, len, "%s%s", r, fifth == 6 ? "°" : fifth == 8 ? "+" : ""); return; }
    int sev = t[3] - t[0];
    const char *core = fifth == 6 && sev == 9 ? "°7" : fifth == 6 && sev == 10 ? "ø7" : sev == 11 ? "maj7" : "7";
    if (q == Q_NINTH) core = sev == 11 ? "maj9" : "9";
    snprintf(out, len, "%s%s", r, core);
    (void)n;
}

/* letterLabel */
static void letter_label(int root_pc, const int *t, int n, int q, char *out, size_t len) {
    const char *L = ENG_NOTE[eng_mod(root_pc, 12)];
    if (n < 2) { snprintf(out, len, "%s", L); return; }
    int third = t[1] - t[0], fifth = n > 2 ? t[2] - t[0] : 7, min = third == 3;
    if (q == Q_SUS2) { snprintf(out, len, "%ssus2", L); return; }
    if (q == Q_SUS4) { snprintf(out, len, "%ssus4", L); return; }
    if (q == Q_SUS4_7) { snprintf(out, len, "%s7sus4", L); return; }
    if (q == Q_SIX) { snprintf(out, len, "%s%s", L, min ? "m6" : "6"); return; }
    if (q == Q_ADD9) { snprintf(out, len, "%s%s", L, min ? "m(add9)" : "add9"); return; }
    if (q == Q_TRIAD) { snprintf(out, len, "%s%s", L, fifth == 6 ? "dim" : fifth == 8 ? "aug" : min ? "m" : ""); return; }
    int sev = n > 3 ? t[3] - t[0] : 10;
    if (q == Q_NINTH) { snprintf(out, len, "%s%s", L, min ? "m9" : sev == 11 ? "maj9" : "9"); return; }
    if (fifth == 6 && sev == 9) { snprintf(out, len, "%sdim7", L); return; }
    if (fifth == 6 && sev == 10) { snprintf(out, len, "%sm7b5", L); return; }
    if (sev == 11) { snprintf(out, len, "%s%s", L, min ? "mMaj7" : "maj7"); return; }
    snprintf(out, len, "%s%s", L, min ? "m7" : "7");
}

/* buildRandomChord, with every class on: a pool entry is legal unless it makes a bare dim, and with
 * nothing filtered the wanted list IS the legal list. */
static double build_random_chord(const eng_t *e, uint32_t *rng, int deg, int have_prev, double prev_mean,
                                 const int *pool, int npool, int force_qual, int open, eng_chord_t *out) {
    const int8_t *scale = ENG_SCALE[e->scale];
    const genre_t *gen = &ENG_GENRE[e->genre];
    int qual, tb[5];
    if (force_qual >= 0) {
        qual = force_qual;
    } else {
        int legal[16], nl = 0;
        for (int i = 0; i < npool; i++) {
            realize_steps(scale, deg, pool[i], tb);
            if (chord_class(tb, ENG_QUAL_N[pool[i]], pool[i]) == CL_DIM) continue;
            legal[nl++] = pool[i];
        }
        qual = nl ? legal[eng_pick(rng, nl)] : pool[eng_pick(rng, npool)];          /* RNG: the quality */
    }
    int n = ENG_QUAL_N[qual];
    realize_steps(scale, deg, qual, tb);
    if (chord_class(tb, n, qual) == CL_DIM) { qual = Q_SUS4; n = ENG_QUAL_N[qual]; realize_steps(scale, deg, qual, tb); }
    int t[6];
    memcpy(t, tb, n * sizeof *t);
    if (e->voicelead) voice_lead(t, n, have_prev, prev_mean);
    else if (gen->invert) invert(t, n, eng_pick(rng, n));                            /* RNG: the inversion */
    int m[6];
    for (int i = 0; i < n; i++) m[i] = e->tonic + t[i];
    double sum = 0;
    for (int i = 0; i < n; i++) sum += m[i];
    double mean = sum / n;   /* before openness and register, so voice-leading follows the harmony */
    open_style(m, n, open);
    if (gen->reg) for (int i = 0; i < n; i++) m[i] += gen->reg;
    fit_range(m, n);
    char slash[8] = "";
    out->n = n;
    if (e->bass != BASS_OFF) {
        int bd, is_root = 1;
        if (e->bass == BASS_ROOT) {
            bd = scale[deg % 7];
        } else {
            int st = ENG_QUAL_STEPS[qual][eng_pick(rng, n)];                         /* RNG: the bass's chord tone */
            is_root = st % 7 == 0;
            int idx = deg + st;
            bd = scale[eng_mod(idx, 7)] + eng_floor_div(idx, 7) * 12;
        }
        int bm = e->tonic + bd - 12, lo = imin(m, n);
        while (bm >= lo) bm -= 12;
        while (bm < ENG_BASS_FLOOR && bm + 12 < lo) bm += 12;
        int root_pc = eng_mod(e->tonic + scale[deg % 7], 12), bass_pc = eng_mod(bm, 12);
        if (!is_root && bass_pc != root_pc) snprintf(slash, sizeof slash, "/%s", ENG_NOTE[bass_pc]);
        out->midis[0] = bm;
        memcpy(out->midis + 1, m, n * sizeof *m);
        out->n = n + 1;
    } else {
        memcpy(out->midis, m, n * sizeof *m);
    }
    int rpc = eng_mod(e->tonic + scale[deg % 7], 12);
    char lab[24];
    chord_label(deg, tb, n, qual, lab, sizeof lab);
    snprintf(out->roman, sizeof out->roman, "%s%s", lab, slash);
    letter_label(rpc, tb, n, qual, lab, sizeof lab);
    snprintf(out->letter, sizeof out->letter, "%s%s", lab, slash);
    out->cls = chord_class(tb, n, qual);
    out->degree = deg;
    return mean;
}

/* pickRowQual, with every class on: every quality honors the filter on every degree, so all tie and
 * the pick is simply from the weighted pool. Kept as the page's call, since it draws. */
static int pick_row_qual(uint32_t *rng, const int *pool, int npool) {
    return pool[eng_pick(rng, npool)];                                               /* RNG: the row's quality */
}

/* rowChords, without locks: four rows, each one progression from the genre's list for the scale's
 * third, with Tight's one quality per row and one openness per row, voice-leading along the row. */
static void row_chords(const eng_t *e, uint32_t *rng, eng_chord_t out[16]) {
    const int8_t *scale = ENG_SCALE[e->scale];
    const genre_t *gen = &ENG_GENRE[e->genre];
    int minorish = scale[2] == 3;
    int nlib = minorish ? gen->nminor : gen->nmajor;
    int pool[16], npool = quality_pool(gen, e->size, e->dev, pool);
    for (int r = 0; r < 4; r++) {
        int pi = eng_pick(rng, nlib);                                                /* RNG: the progression */
        const int8_t *prog = minorish ? gen->minor[pi] : gen->major[pi];
        int plen = minorish ? gen->minlen[pi] : gen->majlen[pi];
        int row_qual = e->dev == DEV_TIGHT ? pick_row_qual(rng, pool, npool) : -1;
        int row_open = gen->open[eng_pick(rng, gen->nopen)];                         /* RNG: the row's openness */
        int have_prev = 0;
        double prev_mean = 0;
        for (int k = 0; k < 4; k++) {
            prev_mean = build_random_chord(e, rng, prog[k % plen], have_prev, prev_mean, pool, npool, row_qual, row_open,
                                           &out[r * 4 + k]);
            have_prev = 1;
        }
    }
}
