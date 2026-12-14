/* Render versions: a pad's chord stepped through other versions of itself, in place (Worn PK, 2026-12-08: "select a
 * pad in Render and then press one of the B buttons to access alternate versions of that chord similar to how the
 * Plinky 12 chord system works"; settled from ~/_MPCdev/mockups/render-versions/). Three families, each a true chord
 * shape on the root of the chord Render dealt, never stacked in the key, so a note out of the key is one the pad names:
 *
 *   SUS    sus2, sus4, 7sus4, 9sus4.
 *   COLOR  the chord's own third: plain, 6, add9, 7, 9, less the shape Render dealt, the first four. The 7 is the
 *          degree's own seventh in the scale (maj7 or 7; m7 on a minor third, mMaj7 where the scale's is major).
 *   FLIP   the other third: plain, 6, 7, 9, the 7 a flat seventh (D7 for Dm7, Fm7 for Fmaj7).
 *
 * A family never offers the shape Render dealt, so a step always changes the chord (SUS on a dealt sus4 has three).
 * A version moves the fewest notes: each note Render placed keeps its place and its job in the chord (root, third,
 * fifth, sixth or seventh, ninth) and moves to that job's note in the version, a note whose job the version lacks is
 * left out, and a job the version adds goes in the octave nearest the chord's middle. So Dm7 to Dsus4 moves its F to G
 * and leaves out its C, and the voicing, the bass and the register stay as Render made them.
 *
 * Plain C like engine.h beside it, so Render for MPC, Render x FM-1 and the web page can take it as it is (each in its
 * own session, after Found OS's is confirmed on the Sample: Worn PK, 2026-12-08). Nothing here draws a random number,
 * and nothing in engine.h is changed: with no version set, a pad plays exactly what Render deals.
 *
 * Copyright (C) 2026 Sample Found, AGPL-3.0-only like the engine beside it and the rest of Found OS (LICENSE.md). */
#pragma once
/* Included after engine.h (render_chords.h does), which has no guard of its own. */

enum { VER_SUS, VER_COLOR, VER_FLIP, VER_FAMILIES };
#define VER_STEPS 4 /* at most, a family */
#define VER_CODES (1 + VER_FAMILIES * VER_STEPS) /* a pad's version: 0 as dealt, else 1 + family * 4 + step */

/* A chord's jobs: its root, its third (or the sus note in its place), its fifth, its sixth or seventh, its ninth. */
enum { VER_R, VER_T, VER_F, VER_S, VER_N, VER_SLOTS };

typedef struct {
    int8_t iv[VER_SLOTS]; /* each job's semitones above the root, mod 12 (the ninth is 2); -1: the shape has none */
} ver_shape_t;

static inline ver_shape_t ver_make(int t, int s, int n) {
    ver_shape_t v;
    v.iv[VER_R] = 0;
    v.iv[VER_T] = (int8_t)t;
    v.iv[VER_F] = 7;
    v.iv[VER_S] = (int8_t)s;
    v.iv[VER_N] = (int8_t)n;
    return v;
}

/* The pitch classes of a shape, a bit each, relative to its root. */
static inline unsigned ver_mask(const ver_shape_t *v) {
    unsigned m = 0;
    for (int k = 0; k < VER_SLOTS; k++) if (v->iv[k] >= 0) m |= 1u << v->iv[k];
    return m;
}

/* The job of each scale step a quality stacks (ENG_QUAL_STEPS): 0 root, 1 to 3 the third's place (sus2, third,
 * sus4), 4 fifth, 5 and 6 sixth and seventh, 8 ninth. */
static inline int ver_step_slot(int step) {
    if (step == 0) return VER_R;
    if (step <= 3) return VER_T;
    if (step == 4) return VER_F;
    if (step <= 6) return VER_S;
    return VER_N;
}

/* Which of Render's qualities on degree `deg` gives the pitch classes `dealt` (relative to the root, a bit each): the
 * quality the engine stacked, since every chord it deals is one of them in the scale. -1 when none does. */
static inline int ver_dealt_quality(const int8_t *scale, int deg, unsigned dealt) {
    int root = scale[deg % 7];
    for (int q = 0; q < ENG_QUALS_N; q++) {
        int t[5];
        unsigned m = 0;
        realize_steps(scale, deg, q, t);
        for (int i = 0; i < ENG_QUAL_N[q]; i++) m |= 1u << eng_mod(t[i] - root, 12);
        if (m == dealt) return q;
    }
    return -1;
}

/* The versions family `fam` offers a chord Render dealt on degree `deg` of `scale` with pitch classes `dealt`
 * (relative to its root, a bit each): up to VER_STEPS into `out`, in order. Returns how many. */
static inline int ver_family(const int8_t *scale, int deg, unsigned dealt, int fam, ver_shape_t *out) {
    int t3[3], t4[4];
    build_chord(scale, deg, 3, t3);
    build_chord(scale, deg, 4, t4);
    int third = t3[1] - t3[0] == 3 ? 3 : 4;               /* the degree's own third in the scale */
    int seventh = t4[3] - t4[0] == 11 ? 11 : 10;          /* and its own seventh (a diminished one counts as flat) */
    ver_shape_t all[5];
    int n = 0;
    if (fam == VER_SUS) {
        all[n++] = ver_make(2, -1, -1);
        all[n++] = ver_make(5, -1, -1);
        all[n++] = ver_make(5, 10, -1);
        all[n++] = ver_make(5, 10, 2);
    } else if (fam == VER_COLOR) {
        all[n++] = ver_make(third, -1, -1);
        all[n++] = ver_make(third, 9, -1);
        all[n++] = ver_make(third, -1, 2);
        all[n++] = ver_make(third, seventh, -1);
        all[n++] = ver_make(third, seventh, 2);
    } else {
        int other = 7 - third;
        all[n++] = ver_make(other, -1, -1);
        all[n++] = ver_make(other, 9, -1);
        all[n++] = ver_make(other, 10, -1);
        all[n++] = ver_make(other, 10, 2);
    }
    int count = 0;
    for (int i = 0; i < n && count < VER_STEPS; i++)
        if (ver_mask(&all[i]) != dealt) out[count++] = all[i];
    return count;
}

/* A shape's name after its root's letter: sus2, sus4, 7sus4, 9sus4; m, m6, madd9, m7, m9, mMaj7, mMaj9; (none), 6,
 * add9, 7, 9, maj7, maj9. The page writes Render's own "m(add9)" as "madd9", so a version does too. */
static inline const char *ver_suffix(const ver_shape_t *v) {
    int t = v->iv[VER_T], s = v->iv[VER_S], n = v->iv[VER_N] >= 0;
    if (t == 2) return "sus2";
    if (t == 5) return s == 10 ? (n ? "9sus4" : "7sus4") : "sus4";
    if (t == 3) {
        if (s == 9) return "m6";
        if (s == 10) return n ? "m9" : "m7";
        if (s == 11) return n ? "mMaj9" : "mMaj7";
        return n ? "madd9" : "m";
    }
    if (s == 9) return "6";
    if (s == 10) return n ? "9" : "7";
    if (s == 11) return n ? "maj9" : "maj7";
    return n ? "add9" : "";
}

/* Render's band for a shape: sus, minor, dominant (a major third and a flat seventh), else major. */
static inline int ver_class(const ver_shape_t *v) {
    int t = v->iv[VER_T];
    if (t == 2 || t == 5) return CL_SUS;
    if (t == 3) return CL_MIN;
    return v->iv[VER_S] == 10 ? CL_DOM : CL_MAJ;
}

/* The nearest move from pitch class `from` to `to`, in semitones, -6 to 5. */
static inline int ver_move(int from, int to) { return eng_mod(to - from + 6, 12) - 6; }

/* Chord `dealt` (Render's: its notes in midis, the bass first when `has_bass`) on degree `deg` of `scale` from tonic
 * `tonic`, as version `v`: each note to its job's note in `v`, a job `v` lacks left out, a job only `v` has added in
 * the octave nearest the chord's middle; the bass, when there is one, to its job's note, or to the root when `v` lacks
 * that job, below every other note. The notes into `out` (the bass first, as the engine's), its name into `name`
 * (with "/X" when the bass isn't the root). Returns how many notes. */
static inline int ver_voice(const eng_chord_t *dealt, int has_bass, const int8_t *scale, int tonic, int deg, const ver_shape_t *v,
                     int *out, char *name, size_t len) {
    const int root = eng_mod(tonic + scale[deg % 7], 12);
    const int first = has_bass ? 1 : 0, n = dealt->n - first;
    const int *up = dealt->midis + first;
    unsigned have = 0;
    for (int i = 0; i < n; i++) have |= 1u << eng_mod(up[i] - root, 12);
    const int q = ver_dealt_quality(scale, deg, have);
    int step_of_pc[12];                  /* each pitch class, the step it is (-1 none) */
    for (int k = 0; k < 12; k++) step_of_pc[k] = -1;
    if (q >= 0) {
        int t[5];
        realize_steps(scale, deg, q, t);
        for (int i = 0; i < ENG_QUAL_N[q]; i++) step_of_pc[eng_mod(t[i] - scale[deg % 7], 12)] = ENG_QUAL_STEPS[q][i];
    }
    /* A pitch class's job in the chord Render dealt; without its quality (never, by the engine's rules), by interval. */
    #define VER_JOB(pc) (step_of_pc[pc] >= 0 ? ver_step_slot(step_of_pc[pc]) \
                         : (pc) == 0 ? VER_R : (pc) <= 5 ? VER_T : (pc) <= 8 ? VER_F : VER_S)
    int m[8], c = 0;
    unsigned done = 0;                   /* the jobs placed */
    double sum = 0;
    for (int i = 0; i < n; i++) sum += up[i];
    const double middle = n ? sum / n : 60;
    for (int i = 0; i < n && c < 8; i++) {
        const int pc = eng_mod(up[i] - root, 12), job = VER_JOB(pc);
        if (v->iv[job] < 0 || (done >> job & 1)) continue;
        m[c++] = up[i] + ver_move(pc, v->iv[job]);
        done |= 1u << job;
    }
    for (int job = 0; job < VER_SLOTS && c < 8; job++) {
        if (v->iv[job] < 0 || (done >> job & 1)) continue;
        int note = root + v->iv[job];
        while (note + 12 <= middle + 6) note += 12; /* the octave nearest the middle, ties up */
        while (note > middle + 6) note -= 12;
        m[c++] = note;
        done |= 1u << job;
    }
    qsort(m, (size_t)c, sizeof *m, cmp_int);
    fit_range(m, c);
    int bass = -1;
    if (has_bass) {
        const int b = dealt->midis[0], pc = eng_mod(b - root, 12), job = VER_JOB(pc);
        bass = b + ver_move(pc, v->iv[job] >= 0 ? v->iv[job] : 0);
        while (bass >= m[0]) bass -= 12;
        while (bass < ENG_BASS_FLOOR && bass + 12 < m[0]) bass += 12; /* as the engine places it */
    }
    #undef VER_JOB
    int k = 0;
    if (bass >= 0) out[k++] = bass;
    for (int i = 0; i < c; i++) out[k++] = m[i];
    snprintf(name, len, "%s%s", ENG_NOTE[root], ver_suffix(v));
    if (bass >= 0 && eng_mod(bass, 12) != root) {
        size_t l = strlen(name);
        snprintf(name + l, len > l ? len - l : 0, "/%s", ENG_NOTE[eng_mod(bass, 12)]);
    }
    return k;
}

/* The notes of `notes` out of `scale` from `tonic`, by name, a space between, each once, lowest pitch class first from
 * the root (the pad names them: Worn PK, 2026-12-08, "a nice reminder of a note that you could add in a melody as a
 * passing note"). Empty when every note is in the key. */
static inline void ver_outside(const int *notes, int n, const int8_t *scale, int tonic, int root, char *out, size_t len) {
    unsigned in_key = 0, seen = 0;
    for (int i = 0; i < 7; i++) in_key |= 1u << eng_mod(tonic + scale[i], 12);
    for (int i = 0; i < n; i++) if (!(in_key >> eng_mod(notes[i], 12) & 1)) seen |= 1u << eng_mod(notes[i], 12);
    out[0] = 0;
    for (int k = 0; k < 12; k++) {
        int pc = eng_mod(root + k, 12);
        if (!(seen >> pc & 1)) continue;
        size_t l = strlen(out);
        snprintf(out + l, len > l ? len - l : 0, l ? " %s" : "%s", ENG_NOTE[pc]);
    }
}
