/* Written by tools/extract_engine.py from render.html. Do not edit: change the page and rerun. */
#define ENG_SCALES_N 9
static const char *const ENG_SCALE_NAME[ENG_SCALES_N] = {"Major", "Natural minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian", "Harmonic minor", "Melodic minor"};
static const int8_t ENG_SCALE[ENG_SCALES_N][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 1, 3, 5, 6, 8, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 11}};

/* QUAL, in the page's key order; a pool refers to these by index. */
enum { Q_TRIAD, Q_SEVENTH, Q_NINTH, Q_SUS2, Q_SUS4, Q_SUS4_7, Q_SIX, Q_ADD9, ENG_QUALS_N };
static const char *const ENG_QUAL_KEY[ENG_QUALS_N] = {"triad", "seventh", "ninth", "sus2", "sus4", "sus4_7", "six", "add9"};
static const uint8_t ENG_QUAL_N[ENG_QUALS_N] = {3, 4, 5, 3, 3, 4, 4, 4};
static const int8_t ENG_QUAL_STEPS[ENG_QUALS_N][5] = {{0, 2, 4}, {0, 2, 4, 6}, {0, 2, 4, 6, 8}, {0, 1, 4}, {0, 3, 4}, {0, 3, 4, 6}, {0, 2, 4, 5}, {0, 2, 4, 8}};

enum { OPEN_CLOSED, OPEN_DROP2, OPEN_WIDE };
enum { BASS_OFF, BASS_ROOT, BASS_TONE };
#define ENG_RANGE_LO 36
#define ENG_RANGE_HI 88
#define ENG_BASS_FLOOR 28

typedef struct {
    const char *name;
    uint8_t nmajor, nminor, majlen[6], minlen[6];
    int8_t major[6][4], minor[6][4];
    uint8_t ncore, ncolor, core[3], color[3];
    uint8_t size, size_floor, bass, invert, nopen, open[3];
    int8_t reg;
} genre_t;
#define ENG_GENRES_N 7
static const genre_t ENG_GENRE[ENG_GENRES_N] = {
    {"Ambient", 3, 3, {4, 4, 4}, {4, 4, 4}, {{0, 3, 5, 3}, {0, 5, 3, 0}, {0, 2, 3, 5}}, {{0, 5, 2, 6}, {0, 3, 0, 6}, {0, 6, 3, 5}}, 3, 2, {Q_SUS2, Q_SUS4, Q_ADD9}, {Q_NINTH, Q_SEVENTH}, 5, 0, 0, 1, 1, {OPEN_WIDE}, 0},  /* ambient */
    {"Gospel", 5, 3, {4, 4, 4, 4, 4}, {4, 4, 4}, {{5, 1, 4, 0}, {0, 2, 3, 4}, {3, 4, 2, 5}, {0, 4, 5, 3}, {0, 3, 4, 0}}, {{0, 3, 6, 2}, {0, 5, 3, 4}, {0, 2, 5, 4}}, 2, 3, {Q_NINTH, Q_SIX}, {Q_ADD9, Q_SEVENTH, Q_SUS4}, 5, 0, 2, 1, 1, {OPEN_DROP2}, 0},  /* gospel */
    {"House", 4, 4, {4, 4, 4, 4}, {4, 4, 4, 4}, {{1, 4, 0, 3}, {5, 1, 4, 0}, {1, 4, 5, 3}, {0, 3, 1, 4}}, {{0, 6, 5, 3}, {0, 3, 6, 5}, {1, 4, 0, 5}, {0, 5, 3, 6}}, 2, 1, {Q_SEVENTH, Q_NINTH}, {Q_SUS4_7}, 4, 1, 1, 0, 1, {OPEN_CLOSED}, 12},  /* house */
    {"Lo-fi / Boom Bap", 3, 3, {4, 4, 4}, {4, 4, 4}, {{1, 4, 0, 5}, {0, 5, 1, 4}, {3, 2, 1, 0}}, {{0, 5, 3, 6}, {1, 4, 0, 5}, {0, 3, 6, 5}}, 2, 1, {Q_SEVENTH, Q_NINTH}, {Q_ADD9}, 4, 1, 1, 0, 1, {OPEN_CLOSED}, 0},  /* lofi */
    {"Neo-Soul / R&B", 4, 4, {4, 4, 4, 4}, {4, 4, 4, 4}, {{1, 4, 0, 5}, {3, 2, 1, 4}, {0, 3, 1, 4}, {1, 4, 2, 5}}, {{0, 3, 6, 2}, {1, 4, 0, 3}, {0, 5, 1, 4}, {0, 3, 5, 4}}, 2, 3, {Q_SEVENTH, Q_NINTH}, {Q_ADD9, Q_SIX, Q_SUS4_7}, 5, 0, 2, 1, 1, {OPEN_DROP2}, 0},  /* neosoul */
    {"Pop / Rock", 6, 4, {4, 4, 4, 3, 3, 4}, {4, 3, 4, 4}, {{0, 4, 5, 3}, {0, 5, 3, 4}, {5, 3, 0, 4}, {0, 3, 4}, {3, 4, 0}, {0, 4, 3, 4}}, {{0, 5, 2, 6}, {0, 3, 4}, {0, 5, 3, 4}, {0, 6, 5, 4}}, 1, 2, {Q_TRIAD}, {Q_SUS4, Q_ADD9}, 3, 0, 1, 0, 1, {OPEN_CLOSED}, 0},  /* pop */
    {"Trap", 3, 4, {4, 4, 4}, {4, 4, 4, 4}, {{5, 3, 0, 4}, {5, 4, 3, 4}, {5, 2, 3, 4}}, {{0, 5, 6, 5}, {0, 6, 5, 6}, {0, 5, 2, 6}, {0, 3, 0, 5}}, 2, 1, {Q_TRIAD, Q_SEVENTH}, {Q_SUS2}, 3, 0, 1, 0, 1, {OPEN_CLOSED}, -12},  /* trap */
};
