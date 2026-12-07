/* SEED 2: a split keyboard for the M-VAVE FM-1. Built on fm1-base.
 * Copyright (C) 2026 BeatSmith Media (BeatSmith). Licence of this file: to be chosen (see README).
 *
 * The keyboard in two halves, F3-E4 (LEFT) and F4-E5 (RIGHT), each with its own play mode (PRESET: the left's, ALGO:
 * the right's): CHORDS, STRUM, ARP, CHORD PATTERN, NOTE PATTERN, SCALE NOTES, CHROMATIC; K1-K4 the mode's four
 * settings, for the half played last; OCT- / OCT+ its octave. The last three keys (F5, F#5, G5) are SEQUENCES: tap an
 * REC held + one: armed, it records from your first note; REC again: it plays back what you played (loop or once:
 * SEQ); a tap: play, stop. GLO: a tap STOP ALL; held, your scale (play a few notes, pick one). SEL: the five parts' sounds or MIDI 1-16. EDIT: TAP tempo. HOME held: SHIFT. SAVE. MIDI over USB and
 * Bluetooth, clock out and in.
 *
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in
 * scope. */
#include "fastmath.h"

/* ================================================================ basics === */
#define PPQ 96u                          /* ticks a beat */
#define SR 44100.0f
static uint32_t cs_len(const char *s)
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
static void str_set(char *d, const char *s, uint32_t max)
{
    uint32_t i;
    for (i = 0; i + 1u < max && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
}
static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static void num_text(int32_t v, char *o, int sign)
{
    char t[8];
    uint32_t u = (uint32_t)(v < 0 ? -v : v), n = 0;
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 7u);
    if (v < 0)
        *o++ = '-';
    else if (sign)
        *o++ = '+';
    while (n)
        *o++ = t[--n];
    *o = 0;
}
static uint32_t cs_rng = 0x2545F491u;
static uint32_t cs_rnd(void)
{
    cs_rng = cs_rng * 1664525u + 1013904223u;
    return cs_rng >> 8;
}

/* ================================================================== theory === */
#define NSCALES 9u
static const char *const SCALE_NAME[NSCALES] = {"MINOR", "MAJOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN",
                                                "LOCRIAN", "HARM MINOR", "MEL MINOR"};
static const uint8_t SCALES[NSCALES][7] = {
    {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10},
    {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 1, 3, 5, 6, 8, 10}, {0, 2, 3, 5, 7, 8, 11},
    {0, 2, 3, 5, 7, 9, 11}};
static const uint8_t LETTER_PC[7] = {0, 2, 4, 5, 7, 9, 11};
static uint32_t letter_of(uint32_t root, uint32_t scale)
{
    static const uint8_t MAJ[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
    static const uint8_t MIN[12] = {0, 0, 1, 2, 2, 3, 3, 4, 4, 5, 6, 6};
    return (SCALES[scale % NSCALES][2] == 3u ? MIN : MAJ)[root % 12u];
}
static void spell(uint32_t pc, uint32_t letter, char *out)
{
    int32_t d = (int32_t)((pc + 18u - LETTER_PC[letter % 7u]) % 12u) - 6;
    out[0] = "CDEFGAB"[letter % 7u];
    out[1] = d > 0 ? '#' : d < 0 ? 'b' : 0;
    out[2] = (d > 1 || d < -1) ? out[1] : 0;
    out[3] = 0;
}
typedef struct {
    uint16_t mask;
    const char *name;
} quality_t;
#define IV(a, b, c, d, e) ((uint16_t)((1u << (a)) | (1u << (b)) | (1u << (c)) | (1u << (d)) | (1u << (e))))
static const quality_t QUAL[] = {
    {IV(0, 4, 7, 11, 2), "maj9"}, {IV(0, 3, 7, 10, 2), "m9"}, {IV(0, 4, 7, 10, 2), "9"},
    {IV(0, 4, 7, 10, 1), "7b9"}, {IV(0, 3, 7, 10, 1), "m7b9"}, {IV(0, 3, 6, 10, 2), "m9b5"},
    {IV(0, 4, 7, 11, 11), "maj7"}, {IV(0, 4, 7, 10, 10), "7"}, {IV(0, 3, 7, 10, 10), "m7"},
    {IV(0, 3, 7, 11, 11), "mMaj7"}, {IV(0, 3, 6, 10, 10), "m7b5"}, {IV(0, 3, 6, 9, 9), "dim7"},
    {IV(0, 4, 8, 11, 11), "maj7#5"}, {IV(0, 5, 7, 10, 10), "7sus4"}, {IV(0, 4, 7, 7, 7), ""},
    {IV(0, 3, 7, 7, 7), "m"}, {IV(0, 3, 6, 6, 6), "dim"}, {IV(0, 4, 8, 8, 8), "aug"},
    {IV(0, 5, 7, 7, 7), "sus4"}, {IV(0, 2, 7, 7, 7), "sus2"}, {IV(0, 4, 7, 2, 2), "add9"},
    {IV(0, 3, 7, 2, 2), "madd9"}, {IV(0, 4, 7, 9, 9), "6"}, {IV(0, 3, 7, 9, 9), "m6"},
    {IV(0, 7, 7, 7, 7), "5"}, {IV(0, 5, 10, 10, 10), "4ths"}, {IV(0, 5, 10, 3, 3), "4ths"}};
#define NQUAL (sizeof QUAL / sizeof QUAL[0])

/* ============================================================== the modes === */
enum { M_CHORDS, M_STRUM, M_ARP, M_CPAT, M_NPAT, M_SCALE, M_CHROM, NMODES };
static const char *const MODE_NAME[NMODES] = {"CHORDS", "STRUM", "ARP", "CHORD PAT", "NOTE PAT", "NOTES", "CHROMATIC"};
#define MODE_CHORDAL(m) ((m) <= M_CPAT)

/* the chord styles: the chord's notes as steps of your scale above the key's note (7: the octave) */
typedef struct {
    const char *name;
    uint8_t n;
    uint8_t st[6];
} style_t;
static const style_t STYLES[] = {
    {"TRIAD", 3, {0, 2, 4}},         {"7TH", 4, {0, 2, 4, 6}},       {"9TH", 5, {0, 2, 4, 6, 8}},
    {"SUS2", 3, {0, 1, 4}},          {"SUS4", 3, {0, 3, 4}},         {"ADD9", 4, {0, 2, 4, 8}},
    {"6TH", 4, {0, 2, 4, 5}},        {"SHELL", 3, {0, 2, 6}},        {"ROOTLESS 9", 4, {2, 4, 6, 8}},
    {"11TH", 6, {0, 2, 4, 6, 8, 10}}, {"13TH", 5, {0, 2, 6, 8, 12}}, {"CLUSTER", 4, {0, 1, 2, 4}},
    {"QUARTAL", 4, {0, 3, 6, 9}},    {"POWER", 3, {0, 4, 7}},        {"OPEN 5TH", 3, {0, 4, 8}},
    {"GOSPEL 9", 5, {0, 4, 7, 9, 13}}};
#define NSTYLES (sizeof STYLES / sizeof STYLES[0])

/* CHORD PATTERN: a bar of 16ths: hits, the accented ones, each hit's length in 16ths */
typedef struct {
    const char *name;
    uint16_t hit, acc;
    uint8_t len;
} cpat_t;
static const cpat_t CPATS[] = {
    {"STABS", 0x1111u, 0x0101u, 1},     {"OFFBEAT", 0x4444u, 0x4444u, 1}, {"3-3-2", 0x4949u, 0x0909u, 2},
    {"SYNC", 0x1489u, 0x0081u, 2},      {"PUSH", 0x2491u, 0x0011u, 2},    {"GOSPEL", 0x5555u, 0x1111u, 1},
    {"HOUSE", 0x4444u, 0x0000u, 1},     {"BOOM BAP", 0x0921u, 0x0021u, 2}, {"REGGAE", 0x4444u, 0x4040u, 1},
    {"BALLAD", 0x0101u, 0x0101u, 7},    {"FUNK", 0x5A5Au, 0x0202u, 1},    {"TRAP", 0x8889u, 0x0009u, 1}};
#define NCPATS (sizeof CPATS / sizeof CPATS[0])

/* NOTE PATTERN: a figure from the key's note: steps of your scale (s), at 16ths (t), lasting (d) */
typedef struct {
    const char *name;
    uint8_t n;
    int8_t s[10];
    uint8_t t[10], d[10];
} npat_t;
static const npat_t NPATS[] = {
    {"RUN UP", 5, {0, 1, 2, 3, 4}, {0, 1, 2, 3, 4}, {1, 1, 1, 1, 4}},
    {"RUN DOWN", 5, {4, 3, 2, 1, 0}, {0, 1, 2, 3, 4}, {1, 1, 1, 1, 4}},
    {"GRACE", 2, {1, 0}, {0, 1}, {1, 6}},
    {"TURN", 5, {1, 0, -1, 0, 0}, {0, 1, 2, 3, 4}, {1, 1, 1, 1, 4}},
    {"TRILL", 8, {0, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 2, 3, 4, 5, 6, 7}, {1, 1, 1, 1, 1, 1, 1, 2}},
    {"GOSPEL RUN", 7, {7, 6, 5, 4, 2, 1, 0}, {0, 1, 2, 3, 4, 5, 6}, {1, 1, 1, 1, 1, 1, 4}},
    {"FLARE UP", 4, {-3, -2, -1, 0}, {0, 1, 2, 3}, {1, 1, 1, 6}},
    {"ARP FLICK", 4, {0, 2, 4, 7}, {0, 1, 2, 3}, {1, 1, 1, 4}},
    {"JAZZ TURN", 6, {2, 1, 0, -1, 1, 0}, {0, 1, 2, 3, 4, 6}, {1, 1, 1, 1, 2, 4}},
    {"TRAP FLUTTER", 6, {0, 0, 0, 0, 1, 0}, {0, 1, 2, 3, 4, 6}, {1, 1, 1, 1, 2, 2}},
    {"BLUES BEND", 3, {-1, 0, 0}, {0, 1, 3}, {1, 2, 4}},
    {"OCTAVE POP", 2, {0, 7}, {0, 2}, {2, 6}}};
#define NNPATS (sizeof NPATS / sizeof NPATS[0])

/* each mode's four knobs: their names and how many settings each has */
typedef struct {
    const char *name[4];
    uint8_t n[4];
    uint8_t def[4];
} knobs_t;
static const knobs_t KNOBS[NMODES] = {
    {{"STYLE", "SPREAD", "INVERT", "LOOSE"}, {NSTYLES, 5, 7, 11}, {1, 0, 3, 2}},
    {{"STYLE", "STRUM", "DIR", "HUMAN"}, {NSTYLES, 10, 3, 11}, {0, 3, 0, 1}},
    {{"STYLE", "DIR", "RATE", "RANGE"}, {NSTYLES, 4, 6, 3}, {1, 0, 3, 0}},
    {{"PATTERN", "STYLE", "SPEED", "SWING"}, {NCPATS, NSTYLES, 3, 6}, {0, 1, 1, 0}},
    {{"PATTERN", "SPEED", "RANGE", "HUMAN"}, {NNPATS, 3, 3, 11}, {0, 1, 0, 1}},
    {{"FIT", "VOICE", "SLIDE", "OFF-KEY"}, {3, 2, 5, 2}, {0, 0, 0, 1}},   /* OFF-KEY: SNAP first */
    {{"VOICE", "SLIDE", "VELOCITY", "HUMAN"}, {2, 5, 2, 11}, {0, 0, 0, 0}}};
static const uint8_t STRUM_MS[10] = {10, 20, 30, 40, 60, 80, 100, 130, 160, 200};
static const uint8_t SLIDE_MS[5] = {0, 30, 60, 120, 250};
static const char *const SPREAD_NAME[5] = {"CLOSE", "DROP 2", "OPEN", "WIDE", "2 OCT"};
static const char *const RATE_NAME[6] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const uint8_t RATE_TK[6] = {96, 48, 32, 24, 16, 12};
static const char *const ARPDIR_NAME[4] = {"UP", "DOWN", "UP-DN", "RANDOM"};
static const char *const STRDIR_NAME[3] = {"UP", "DOWN", "ALT"};
static const char *const SPEED_NAME[3] = {"HALF", "1X", "2X"};
static const char *const FIT_NAME[3] = {"ALL", "CHORD", "FOLLOW"};

/* ================================================================ settings === */
/* the five parts: the two halves and the three sequences, each a sound or a MIDI channel */
enum { P_LEFT, P_RIGHT, P_SEQ1, P_SEQ2, P_SEQ3, NPARTS };
#define P_CLICK NPARTS                   /* the metronome: speaker only */
#define NSOUNDS 10u
#define NSEL (NSOUNDS + 16u)             /* SEL's list: the sounds, then MIDI 1-16 */
#define SET_MAGIC 0x34413253u            /* "S2A4" */
typedef struct {
    uint32_t magic;
    uint8_t root, scale, bpm, ble;
    uint8_t clk_out, clk_in, metro, click_vol;   /* the metronome (EDIT held), its volume (SEL: CLICK) */
    uint8_t mode[2];
    int8_t oct[2];
    uint8_t par[2][NMODES][4];           /* each half's settings, mode by mode */
    uint8_t snd[NPARTS], vol[NPARTS];
    int8_t pan[NPARTS];
    uint8_t once[3];                     /* a sequence plays once (1) or loops (0) */
    uint8_t q_start[3];                  /* it starts the instant you press (0) or at the next bar (1) */
    uint8_t q_stop[3];                   /* let go: it stops right away (0) or at its end (1) */
    uint8_t quant;                       /* recording: OFF (0), 1/16 (1), 1/8 (2); SEQ held + PLAY */
    uint8_t rsv[2];
} settings_t;
static settings_t set;
static uint8_t set_dirty;
static void settings_defaults(void)
{
    uint32_t h, m, k;
    __builtin_memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC;
    set.root = 0;
    set.scale = 0;                       /* C minor */
    set.bpm = 90;
    set.ble = 1;
    set.clk_out = 1;
    set.clk_in = 1;
    set.click_vol = 6;
    set.mode[0] = M_STRUM;
    set.mode[1] = M_SCALE;
    for (h = 0; h < 2u; h++)
        for (m = 0; m < NMODES; m++)
            for (k = 0; k < 4u; k++)
                set.par[h][m][k] = KNOBS[m].def[k];
    set.snd[P_LEFT] = 1;                 /* KEYS */
    set.snd[P_RIGHT] = 7;                /* LEAD */
    set.snd[P_SEQ1] = 1;
    set.snd[P_SEQ2] = 5;
    set.snd[P_SEQ3] = 3;
    for (k = 0; k < NPARTS; k++)
        set.vol[k] = 8;
}
static int settings_ok(void)
{
    uint32_t h, m, k;
    if (set.magic != SET_MAGIC || set.click_vol > 10u || set.root > 11u || set.scale >= NSCALES || set.bpm < 40u || set.bpm > 240u)
        return 0;
    for (h = 0; h < 2u; h++) {
        if (set.mode[h] >= NMODES || set.oct[h] < -3 || set.oct[h] > 3)
            return 0;
        for (m = 0; m < NMODES; m++)
            for (k = 0; k < 4u; k++)
                if (set.par[h][m][k] >= KNOBS[m].n[k])
                    return 0;
    }
    for (k = 0; k < NPARTS; k++)
        if (set.snd[k] >= NSEL || set.vol[k] > 10u || set.pan[k] < -5 || set.pan[k] > 5)
            return 0;
    return 1;
}
static volatile uint32_t tempo = 90;
static uint32_t scale_mask(void)          /* your scale's pitch classes */
{
    uint32_t m = 0, k;
    for (k = 0; k < 7u; k++)
        m |= 1u << ((set.root + SCALES[set.scale][k]) % 12u);
    return m;
}

/* ================================================================== synth === */
#define NVOICES 12u
enum { W_SAW2, W_SQR2, W_FM, W_ORGAN, W_BASS };
typedef struct {
    const char *name;
    uint8_t wave;
    float det, fm, fc, fc_vel, fc_env, att, sus, dec, rel, gain;
} sound_t;
#define SND_CLICK NSOUNDS
static const sound_t SOUNDS[NSOUNDS + 1u] = {
    {"WARM", W_SAW2, 1.0058f, 0, 700, 2600, 1800, 0.0045f, 0.62f, 0.00012f, 0.99975f, 1.0f},
    {"KEYS", W_FM, 1.0f, 1.6f, 9000, 0, 0, 0.02f, 0.0f, 0.00005f, 0.9993f, 1.4f},
    {"ORGAN", W_ORGAN, 1.0f, 0, 9000, 0, 0, 0.01f, 1.0f, 0.001f, 0.9993f, 0.75f},
    {"STRINGS", W_SAW2, 1.0071f, 0, 1400, 1500, 600, 0.00007f, 0.85f, 0.0002f, 0.99993f, 1.2f},
    {"PLUCK", W_SAW2, 1.003f, 0, 300, 1500, 5200, 0.03f, 0.0f, 0.00009f, 0.9995f, 1.7f},
    {"BASS", W_BASS, 0.5f, 0, 350, 900, 1700, 0.01f, 0.7f, 0.0002f, 0.9994f, 1.1f},
    {"BELL", W_FM, 3.5f, 2.4f, 9000, 0, 0, 0.03f, 0.0f, 0.000025f, 0.99985f, 1.3f},
    {"LEAD", W_SQR2, 1.004f, 0, 1300, 3000, 1500, 0.01f, 0.8f, 0.0002f, 0.9995f, 0.8f},
    {"PAD", W_SAW2, 1.009f, 0, 700, 900, 500, 0.00004f, 0.9f, 0.0002f, 0.99995f, 1.0f},
    {"BRASS", W_SAW2, 1.002f, 0, 450, 2400, 2600, 0.004f, 0.75f, 0.0003f, 0.9993f, 0.9f},
    {"CLICK", W_FM, 2.0f, 0.5f, 9000, 0, 0, 0.1f, 0.0f, 0.0008f, 0.999f, 1.0f}};
typedef struct {
    int8_t note;
    uint8_t gate, part, snd, stage;
    float env, vel, p1, p2, inc, tinc, glide, lp1, lp2;
    uint32_t age;
} voice_t;
static voice_t vo[NVOICES];
static uint32_t vo_clock;
static float gain_now;
static uint8_t part_snd[NPARTS + 1u], part_mono[NPARTS + 1u];
static float part_glide[NPARTS + 1u], part_gl[NPARTS + 1u], part_gr[NPARTS + 1u];
static float sinp(float p)
{
    float u = 2.0f * p - 1.0f, y = 4.0f * u * (1.0f - fm_fabsf(u));
    return 0.225f * (y * fm_fabsf(y) - y) + y;
}
static float frac1(float x) { return x - (float)(int32_t)x; }
static void voice_on(uint32_t note, uint32_t vel, uint32_t part)
{
    uint32_t i, best = 0, oldest = 0xFFFFFFFFu;
    float inc = 440.0f * fm_exp2f((float)((int32_t)note - 69) / 12.0f) / SR;
    if (part > P_CLICK || (part < NPARTS && part_snd[part] >= NSOUNDS))   /* this part goes out as MIDI */
        return;
    if (part_mono[part])                 /* mono: the part's one voice moves to the new note */
        for (i = 0; i < NVOICES; i++)
            if (vo[i].part == part && vo[i].stage && vo[i].stage != 3) {
                vo[i].note = (int8_t)note;
                vo[i].tinc = inc;
                vo[i].glide = part_glide[part];
                if (vo[i].glide <= 0.0f)
                    vo[i].inc = inc;
                vo[i].vel = 0.35f + 0.65f * (float)vel / 127.0f;
                vo[i].gate = 1;
                vo[i].age = ++vo_clock;
                return;
            }
    for (i = 0; i < NVOICES; i++) {
        uint32_t score = vo[i].stage == 0 ? 0u : vo[i].stage == 3 ? 1u : 2u;
        uint32_t key = score << 28 | (vo[i].age & 0x0FFFFFFFu);
        if (key < oldest) {
            oldest = key;
            best = i;
        }
    }
    vo[best].note = (int8_t)note;
    vo[best].part = (uint8_t)part;
    vo[best].snd = part_snd[part];
    vo[best].gate = 1;
    vo[best].stage = 1;
    vo[best].vel = 0.35f + 0.65f * (float)vel / 127.0f;
    vo[best].inc = vo[best].tinc = inc;
    vo[best].glide = 0.0f;
    vo[best].age = ++vo_clock;
    if (vo[best].env < 0.001f) {
        vo[best].p1 = 0.0f;
        vo[best].p2 = 0.37f;
    }
}
static void voice_off(uint32_t note, uint32_t part)
{
    uint32_t i;
    for (i = 0; i < NVOICES; i++)
        if (vo[i].note == (int8_t)note && vo[i].part == part && vo[i].gate) {
            vo[i].gate = 0;
            vo[i].stage = 3;
        }
}

/* MIDI out, over USB and Bluetooth: a part on MIDI 1-16 */
static uint32_t midi_to(void) { return TO_USB | (set.ble ? TO_BLE : 0u); }
static uint8_t ch_last;
static void midi_note(uint32_t on, uint32_t part, uint32_t m, uint32_t v)
{
    uint32_t sel = set.snd[part % NPARTS], ch;
    if (sel < NSOUNDS)
        return;
    ch = sel - NSOUNDS;
    ch_last = (uint8_t)ch;
    plat_midi_send((on ? 0x09u | (0x90u | ch) << 8 | m << 16 | v << 24 : 0x08u | (0x80u | ch) << 8 | m << 16),
                   midi_to());
}

/* what each part is sounding, by pitch class, for the screen */
static volatile uint8_t snd_pc[NPARTS][12];
static volatile uint8_t snd_nt[NPARTS][128];   /* each part's notes by pitch: its lowest */
static volatile uint32_t snd_ver;
static void snd_mark(uint32_t on, uint32_t part, uint32_t m)
{
    volatile uint8_t *c = &snd_pc[part % NPARTS][m % 12u];
    if (part < NPARTS) {
        volatile uint8_t *x = &snd_nt[part][m & 127u];
        *x = (uint8_t)(on ? (*x < 255u ? *x + 1u : 255u) : (*x ? *x - 1u : 0u));
    }
    *c = (uint8_t)(on ? (*c < 255u ? *c + 1u : 255u) : (*c ? *c - 1u : 0u));
    snd_ver++;
}

/* ============================================================== SEQUENCES === */
/* the last three keys: each records what the halves play (from the first note, on 16ths) and plays it back as it
 * was, its own part (a sound or MIDI), looped or once. All on the audio side */
#define SEQ_MAX 240u
#define SEQ_MAGIC 0x32514553u            /* "SEQ2" */
typedef struct {
    uint16_t s, d;                       /* start, length: ticks */
    uint8_t p, v, l, rsv;                /* l: the layer (0: the first recording; each overdub one more) */
} snote_t;
typedef struct {
    uint16_t n;
    uint8_t bars, from;                  /* bars 1-16; the half it was played on */
    uint8_t layers, start, rsv[2];       /* the top layer; K1 START: the bars left off its start, for now */
    snote_t e[SEQ_MAX];
} seq_t;
typedef struct {
    uint32_t magic;
    seq_t q[3];
} seqs_t;
static PLAT_POOL seqs_t SQ;
enum { SQ_EMPTY, SQ_ARMED, SQ_REC, SQ_STOP, SQ_PLAY, SQ_WAIT, SQ_ODUB };   /* ODUB: playing, a layer recording */   /* WAIT: pressed, starting at the next bar */
static volatile uint8_t sq_end[3];       /* playing: silent from its end */
static volatile uint8_t sq_mute[3];      /* running with the song, not heard (not held, not latched) */
static volatile float m_ph;             /* the metronome: samples into the beat */
static volatile uint32_t m_beat;         /* beats since its bar began (beat 1: m_beat % 4 == 0) */
static volatile uint8_t m_reset;         /* a recording began: the bar starts now */
/* the master grid: the metronome's beats. Every sequence keeps to it: one starting joins where it would be had it
 * been playing all along; one recorded while others play is laid on it */
static volatile uint8_t sq_lock[3];      /* recording on the grid (others were playing) */
static volatile float sq_el[3];          /* its ticks since armed */
static volatile uint16_t sq_span[3];     /* its notes laid within this many ticks (its length doubled as far as it can go) */
static volatile uint16_t sq_p0[3];       /* where in that span it began */
static float grid_at(uint32_t ticks)     /* the grid's place within a length (ticks: whole bars) */
{
    float spb = SR * 60.0f / (float)tempo;
    uint32_t beats = ticks / PPQ ? ticks / PPQ : 1u;
    if (m_reset)                         /* the grid starts over now (a track pressed with nothing playing, this very
                                          * moment): its place is its start */
        return 0.0f;
    return (float)((m_beat % beats) * PPQ) + m_ph * (float)PPQ / spb;
}
static volatile uint8_t sq_state[3];
static volatile int8_t sq_rec = -1;      /* the one recording (armed, then recording) */
static volatile float sq_pos[3];         /* ticks: playing, into the sequence; recording, since its first note */
static PLAT_POOL float sq_left[3][SEQ_MAX];
static PLAT_POOL uint8_t sq_open[SEQ_MAX];
static void out_on(uint32_t part, uint32_t m, uint32_t v);
static void out_off(uint32_t part, uint32_t m);
static uint32_t q_grid(uint32_t t)       /* recording: on the grid QUANTIZE has (OFF: as played) */
{
    uint32_t g = set.quant == 1u ? 24u : set.quant == 2u ? 48u : 0u;
    return g ? (t + g / 2u) / g * g : t;
}
static void seq_rec(uint32_t on, uint32_t part, uint32_t m, uint32_t v)   /* a half's note went out */
{
    int32_t k = sq_rec;
    seq_t *q;
    uint32_t i, len;
    if (k < 0 || part > P_RIGHT)
        return;
    q = &SQ.q[k];
    if (sq_state[k] == SQ_ARMED) {
        if (!on)
            return;
        sq_state[k] = SQ_REC;
        sq_pos[k] = 0.0f;
        m_reset = 1;
        q->n = 0;
        q->layers = 0;
        q->from = (uint8_t)part;
    }
    len = sq_state[k] == SQ_ODUB ? q->bars * 4u * PPQ : 0xFFFFu;
    if (sq_lock[k]) {                    /* on the grid: where it is, in its span */
        uint32_t sp = sq_span[k], at = ((uint32_t)sq_p0[k] + (uint32_t)sq_el[k]) % sp;
        if (on) {
            uint32_t st = q_grid(at) % sp;
            if (q->n >= SEQ_MAX)
                return;
            if (!q->n)
                q->from = (uint8_t)part;
            i = q->n++;
            q->e[i].s = (uint16_t)st;
            q->e[i].d = 0;
            q->e[i].p = (uint8_t)m;
            q->e[i].v = (uint8_t)(v ? v : 1u);
            q->e[i].l = 0;
            sq_open[i] = 1;
        } else
            for (i = 0; i < q->n; i++)
                if (sq_open[i] && q->e[i].p == m) {
                    uint32_t d = (at + sp - q->e[i].s) % sp;
                    q->e[i].d = (uint16_t)(d > 6u ? d : 6u);
                    sq_open[i] = 0;
                }
        return;
    }
    if (on) {
        uint32_t st = q_grid((uint32_t)sq_pos[k]);
        if (q->n >= SEQ_MAX)
            return;
        if (len != 0xFFFFu)
            len -= q->start * 4u * PPQ;
        if (st >= len)
            st -= len;
        st += q->start * 4u * PPQ;
        i = q->n++;
        q->e[i].s = (uint16_t)st;
        q->e[i].d = 0;
        q->e[i].p = (uint8_t)m;
        q->e[i].v = (uint8_t)(v ? v : 1u);
        q->e[i].l = q->layers;
        sq_open[i] = 1;
        sq_left[k][i] = 0.0f;
    } else
        for (i = 0; i < q->n; i++)
            if (sq_open[i] && q->e[i].p == m) {
                uint32_t e = (uint32_t)sq_pos[k], st = q->e[i].s, d;
                if (e < st && len != 0xFFFFu)    /* an overdub's note across the loop's end */
                    e += len;
                d = e > st + 6u ? e - st : 6u;
                q->e[i].d = (uint16_t)(d < len ? d : len - 1u);
                sq_open[i] = 0;
            }
}
static void seq_halt(uint32_t k)         /* stop playing: its notes off */
{
    uint32_t i;
    seq_t *q = &SQ.q[k];
    for (i = 0; i < q->n; i++)
        if (sq_left[k][i] > 0.0f) {
            sq_left[k][i] = 0.0f;
            out_off(P_SEQ1 + k, q->e[i].p);
        }
    if (sq_state[k] == SQ_PLAY || sq_state[k] == SQ_WAIT || sq_state[k] == SQ_ODUB)
        sq_state[k] = SQ_STOP;
    sq_end[k] = 0;
    sq_mute[k] = 0;
    if (sq_rec == (int8_t)k && SQ.q[k].n && sq_state[k] != SQ_REC)
        sq_rec = -1;
}
static void seq_finish(uint32_t k)       /* recording stopped: its length in bars (an overdub: it plays on) */
{
    seq_t *q = &SQ.q[k];
    uint32_t i, e = (uint32_t)sq_pos[k], bars;
    sq_rec = -1;
    if (sq_lock[k]) {                    /* on the grid: its notes folded into its length; it plays on, in place */
        uint32_t F = q->bars * 4u * PPQ, sp = sq_span[k], at = ((uint32_t)sq_p0[k] + (uint32_t)sq_el[k]) % sp;
        sq_lock[k] = 0;
        for (i = 0; i < q->n; i++) {
            if (sq_open[i]) {
                uint32_t d = (at + sp - q->e[i].s) % sp;
                q->e[i].d = (uint16_t)(d > 6u ? d : 6u);
                sq_open[i] = 0;
            }
            q->e[i].s = (uint16_t)(q->e[i].s % F);
            if (q->e[i].d >= F)
                q->e[i].d = (uint16_t)(F - 1u);
            sq_left[k][i] = 0.0f;
        }
        q->layers = 0;
        if (!q->n) {
            sq_state[k] = SQ_EMPTY;
            return;
        }
        sq_pos[k] = grid_at(F);
        sq_state[k] = SQ_PLAY;
        return;
    }
    if (sq_state[k] == SQ_ODUB) {
        uint32_t len = q->bars * 4u * PPQ, top = 0;
        for (i = 0; i < q->n; i++) {
            if (sq_open[i]) {
                uint32_t st = q->e[i].s, en = e < st ? e + len : e;
                q->e[i].d = (uint16_t)(en > st + 6u ? en - st : 6u);
                sq_open[i] = 0;
            }
            top |= q->e[i].l == q->layers;
        }
        if (!top && q->layers)           /* nothing played: no layer */
            q->layers--;
        sq_state[k] = SQ_PLAY;
        return;
    }
    if (sq_state[k] != SQ_REC || !q->n) {
        q->n = 0;
        sq_state[k] = SQ_EMPTY;
        return;
    }
    bars = (e + 4u * PPQ - 1u) / (4u * PPQ);
    bars = bars < 1u ? 1u : bars > 16u ? 16u : bars;
    q->layers = 0;
    q->bars = (uint8_t)bars;
    for (i = 0; i < q->n; i++) {
        if (sq_open[i]) {
            q->e[i].d = (uint16_t)(e > q->e[i].s + 12u ? e - q->e[i].s : 12u);
            sq_open[i] = 0;
        }
        if (q->e[i].s >= bars * 4u * PPQ)
            q->e[i].s = (uint16_t)(bars * 4u * PPQ - 24u);
        sq_left[k][i] = 0.0f;
    }
    sq_pos[k] = (float)(e % (bars * 4u * PPQ));
    sq_state[k] = SQ_PLAY;               /* it plays on, looping */
}
static void seq_mute(uint32_t k, uint32_t on)   /* heard or not: going silent, its notes off */
{
    uint32_t i;
    seq_t *q = &SQ.q[k];
    if (on && !sq_mute[k])
        for (i = 0; i < q->n; i++)
            if (sq_left[k][i] > 0.0f) {
                sq_left[k][i] = 0.0f;
                out_off(P_SEQ1 + k, q->e[i].p);
            }
    sq_mute[k] = (uint8_t)on;
}
static void seq_tick(uint32_t k, float adv)
{
    seq_t *q = &SQ.q[k];
    uint32_t off = q->start * 4u * PPQ, end = q->bars * 4u * PPQ, i;
    float len = (float)(end - off), a = sq_pos[k], b = a + adv;
    if (sq_state[k] == SQ_REC) {
        sq_pos[k] = b;
        if (sq_lock[k])                  /* on the grid: the song's length, wrapping */
            sq_el[k] += adv;
        return;
    }
    if (sq_state[k] != SQ_PLAY && sq_state[k] != SQ_ODUB)
        return;
    b = grid_at((uint32_t)len);          /* always on the grid: its place from the song's clock */
    if (b < a) {
        if (a - b > len * 0.5f)          /* round its end */
            b += len;
        else                             /* a hair behind: it waits */
            b = a;
    }
    adv = b - a;
    for (i = 0; i < q->n; i++)           /* the ones sounding: their time */
        if (sq_left[k][i] > 0.0f && (sq_left[k][i] -= adv) <= 0.0f) {
            sq_left[k][i] = 0.0f;
            out_off(P_SEQ1 + k, q->e[i].p);
        }
    if (!sq_mute[k] || sq_state[k] == SQ_ODUB)   /* heard: its notes (silent, it only keeps its place) */
        for (i = 0; i < q->n; i++) {
            float s;
            if (q->e[i].s < off || q->e[i].s >= end)
                continue;                /* trimmed off (K1, K4), for now */
            s = (float)(q->e[i].s - off);
            if (sq_open[i] && sq_state[k] == SQ_ODUB)
                continue;                /* being played right now */
            if ((s >= a && s < b) || (b >= len && s + len >= a && s + len < b)) {
                if (sq_left[k][i] > 0.0f)
                    out_off(P_SEQ1 + k, q->e[i].p);
                out_on(P_SEQ1 + k, q->e[i].p, q->e[i].v);
                sq_left[k][i] = (float)q->e[i].d - (b - (s >= a ? s : s + len));
                if (sq_left[k][i] <= 0.0f)
                    sq_left[k][i] = 1.0f;
            }
        }
    if (b >= len) {
        if ((set.once[k] || sq_end[k]) && sq_state[k] != SQ_ODUB) {   /* at its end: silent (it runs on) */
            sq_end[k] = 0;
            seq_mute(k, 1);
        }
        b -= len;
        if (b >= len)
            b = 0.0f;
    }
    sq_pos[k] = b;
}

static void out_on(uint32_t part, uint32_t m, uint32_t v)   /* audio side: a note out of a part */
{
    voice_on(m, v, part);
    snd_mark(1, part, m);
    midi_note(1, part, m, v);
    seq_rec(1, part, m, v);
}
static void out_off(uint32_t part, uint32_t m)
{
    voice_off(m, part);
    snd_mark(0, part, m);
    midi_note(0, part, m, 0);
    seq_rec(0, part, m, 0);
}

/* ================================================================ players === */
/* a key held on a half: its notes, played by the half's mode. The UI works the notes out and hands them over; the
 * audio side plays them in time */
#define NPL 10u
#define MAXN 8u
typedef struct {
    uint8_t on, released, part, mode, key, vel, n;
    uint8_t p[4];                        /* the mode's settings, as the knobs had them */
    uint8_t note[MAXN];
    uint16_t fin;                        /* NOTE PAT: the figure's notes done */
    uint8_t nt[10], nd[10], nn;          /* NOTE PAT: start and length in 16ths */
    float dly[MAXN];                     /* CHORDS, STRUM, the note modes: each note's start, samples */
    uint16_t started;                    /* those started */
    float t;                             /* samples since the key went down */
    float step_at;                       /* ARP, CHORD PAT: the next step */
    uint32_t step;
    int8_t cur;                          /* ARP: the note sounding (-1 none) */
    float off_at;                        /* ARP, CHORD PAT: when the sounding ones go off */
    uint8_t sounding;                    /* CHORD PAT: the hit sounding */
} player_t;
static player_t ply[NPL];
#define CQN 32u
typedef struct {
    uint8_t type, part, mode, key, vel, n, nn;
    uint8_t p[4];
    uint8_t note[MAXN];
    uint8_t nt[10], nd[10];
    uint16_t dly_ms[MAXN];
} cmd_t;
enum { C_KEYON, C_KEYOFF, C_SEQARM, C_SEQSTOP, C_SEQPLAY, C_SEQHALT, C_SEQCLEAR, C_ALLOFF, C_SEQEND, C_SEQTRIM, C_SEQUNDO, C_SEQMUTE, C_SEQSTRIM, C_SONGPLAY, C_SONGX2, C_SONGHALF };
static cmd_t cq[CQN];
static volatile uint32_t cq_w, cq_r;
#define BARRIER() __asm__ volatile("" ::: "memory")
static int cmd_push(const cmd_t *c)
{
    uint32_t w = cq_w;
    if (w - cq_r >= CQN)
        return 0;
    cq[w % CQN] = *c;
    BARRIER();
    cq_w = w + 1u;
    return 1;
}
static float spt(void) { return SR * 60.0f / ((float)tempo * (float)PPQ); }   /* samples a tick */
static void pl_free(player_t *x)
{
    uint32_t i;
    for (i = 0; i < x->n; i++)
        if (x->started >> i & 1u)
            out_off(x->part, x->note[i]);
    if (x->mode == M_ARP && x->cur >= 0)
        out_off(x->part, (uint32_t)x->cur);
    x->on = 0;
    x->started = 0;
}
static void pl_start(const cmd_t *c)
{
    uint32_t i, best = 0;
    player_t *x;
    for (i = 0; i < NPL; i++)
        if (!ply[i].on)
            break;
    if (i == NPL) {                      /* all busy: the oldest goes */
        float tm = -1.0f;
        for (i = 0; i < NPL; i++)
            if (ply[i].t > tm) {
                tm = ply[i].t;
                best = i;
            }
        pl_free(&ply[best]);
        i = best;
    }
    x = &ply[i];
    __builtin_memset(x, 0, sizeof *x);
    x->on = 1;
    x->part = c->part;
    x->mode = c->mode;
    x->key = c->key;
    x->vel = c->vel;
    x->n = c->n > MAXN ? MAXN : c->n;
    x->cur = -1;
    for (i = 0; i < 4u; i++)
        x->p[i] = c->p[i];
    for (i = 0; i < x->n; i++) {
        x->note[i] = c->note[i];
        x->dly[i] = (float)c->dly_ms[i] * SR / 1000.0f;
    }
    x->nn = c->nn > 10u ? 10u : c->nn;
    for (i = 0; i < x->nn; i++) {
        x->nt[i] = c->nt[i];
        x->nd[i] = c->nd[i];
    }
}
static void pl_tick(player_t *x, float n)
{
    uint32_t i;
    float tk = spt();
    switch (x->mode) {
    case M_ARP: {                        /* a note a step, the notes by DIR, RANGE octaves, while held */
        float per = (float)RATE_TK[x->p[2] % 6u] * tk;
        uint32_t span = x->n * (1u + x->p[3] % 3u);
        if (x->released) {
            pl_free(x);
            return;
        }
        if (x->cur >= 0 && x->t >= x->off_at) {
            out_off(x->part, (uint32_t)x->cur);
            x->cur = -1;
        }
        if (x->t >= x->step_at && span) {
            uint32_t j = x->step % span, d = x->p[1] % 4u, q;
            if (d == 1u)
                j = span - 1u - j;
            else if (d == 2u) {
                uint32_t cyc = span > 1u ? 2u * span - 2u : 1u, s = x->step % cyc;
                j = s < span ? s : cyc - s;
            } else if (d == 3u)
                j = cs_rnd() % span;
            q = x->note[j % x->n] + 12u * (j / x->n);
            if (x->cur >= 0)
                out_off(x->part, (uint32_t)x->cur);
            if (q < 128u) {
                out_on(x->part, q, x->step % 4u ? (uint32_t)(x->vel * 85u / 100u) : x->vel);
                x->cur = (int8_t)q;
            }
            x->off_at = x->step_at + per * 0.6f;
            x->step_at += per;
            x->step++;
        }
        break;
    }
    case M_CPAT: {                       /* the chord on the pattern's hits, while held */
        const cpat_t *P = &CPATS[x->p[0] % NCPATS];
        float per = (float)(x->p[2] == 0u ? 48u : x->p[2] == 1u ? 24u : 12u) * tk;
        if (x->released) {
            pl_free(x);
            return;
        }
        if (x->started && x->t >= x->off_at) {
            for (i = 0; i < x->n; i++)
                if (x->started >> i & 1u)
                    out_off(x->part, x->note[i]);
            x->started = 0;
        }
        if (x->t >= x->step_at) {
            uint32_t s = x->step % 16u;
            float sw = (s & 1u) ? per * 0.05f * (float)x->p[3] : 0.0f;   /* SWING: the odd 16ths late */
            if ((P->hit >> s & 1u) && x->t >= x->step_at + sw) {
                uint32_t v = (P->acc >> s & 1u) ? x->vel : (uint32_t)(x->vel * 75u / 100u);
                for (i = 0; i < x->n; i++) {
                    if (x->started >> i & 1u)
                        out_off(x->part, x->note[i]);
                    out_on(x->part, x->note[i], v ? v : 1u);
                    x->started |= (uint16_t)(1u << i);
                }
                x->off_at = x->t + per * (float)P->len * 0.85f;
            } else if ((P->hit >> s & 1u))
                break;                   /* swung: not yet */
            x->step_at += per;
            x->step++;
        }
        break;
    }
    case M_NPAT: {                       /* the figure, once */
        float per = (float)(x->p[1] == 0u ? 48u : x->p[1] == 1u ? 24u : 12u) * tk;
        uint32_t done = 1;
        for (i = 0; i < x->n && i < x->nn; i++) {
            float st = (float)x->nt[i] * per + x->dly[i], en = st + (float)x->nd[i] * per * 0.9f;
            if (!(x->started >> i & 1u) && !(x->fin >> i & 1u)) {
                if (x->t >= st) {
                    out_on(x->part, x->note[i], x->vel);
                    x->started |= (uint16_t)(1u << i);
                }
                done = 0;
            } else if (x->started >> i & 1u) {
                if (x->t >= en) {
                    out_off(x->part, x->note[i]);
                    x->started &= (uint16_t)~(1u << i);
                    x->fin |= (uint16_t)(1u << i);
                } else
                    done = 0;
            }
        }
        if (done) {
            x->on = 0;
            return;
        }
        break;
    }
    default:                             /* CHORDS, STRUM, SCALE, CHROMATIC: each note at its time, held till let go */
        if (x->released) {
            pl_free(x);
            return;
        }
        for (i = 0; i < x->n; i++)
            if (!(x->started >> i & 1u) && x->t >= x->dly[i]) {
                out_on(x->part, x->note[i], x->vel);
                x->started |= (uint16_t)(1u << i);
            }
    }
    x->t += n;
}
static void cmd_run(const cmd_t *c)
{
    uint32_t i;
    switch (c->type) {
    case C_KEYON:
        pl_start(c);
        break;
    case C_KEYOFF:
        for (i = 0; i < NPL; i++)
            if (ply[i].on && ply[i].key == c->key && ply[i].part == c->part)
                ply[i].released = 1;
        break;
    case C_SEQARM:                       /* empty: armed, it records from the first note; with notes: it plays
                                          * now, a new layer recording on top (overdub) */
        if (sq_rec >= 0)
            seq_finish((uint32_t)sq_rec);
        {                                /* other tracks with notes: one song length (theirs); recorded on the grid,
                                          * at their length, wrapping (nothing playing: the song starts now) */
            uint32_t j, L = 0, run = 0;
            for (j = 0; j < 3u; j++) {
                if (j != c->key && SQ.q[j].n && sq_state[j] != SQ_EMPTY && SQ.q[j].bars > L)
                    L = SQ.q[j].bars;
                run |= sq_state[j] == SQ_PLAY || sq_state[j] == SQ_ODUB;
            }
            if (L && !run) {
                for (j = 0; j < 3u; j++)
                    if (j != c->key && SQ.q[j].n && sq_state[j] == SQ_STOP) {
                        seq_halt(j);
                        sq_pos[j] = 0.0f;
                        sq_mute[j] = 0;
                        sq_state[j] = SQ_PLAY;
                    }
                m_reset = 1;
            }
            if (L && !(SQ.q[c->key].n && sq_state[c->key] != SQ_EMPTY)) {
                seq_t *q = &SQ.q[c->key];
                seq_halt(c->key);
                q->n = 0;
                q->layers = 0;
                q->start = 0;
                q->bars = (uint8_t)L;
                sq_span[c->key] = (uint16_t)(L * 4u * PPQ);
                sq_p0[c->key] = (uint16_t)grid_at(L * 4u * PPQ);
                sq_el[c->key] = 0.0f;
                sq_lock[c->key] = 1;
                sq_pos[c->key] = 0.0f;
                sq_state[c->key] = SQ_REC;
                sq_rec = (int8_t)c->key;
                break;
            }
        }
        if (SQ.q[c->key].n && sq_state[c->key] != SQ_EMPTY) {
            seq_t *q = &SQ.q[c->key];
            uint32_t j;
            seq_halt(c->key);
            for (j = 0; j < q->n; j++)
                sq_open[j] = 0;
            if (q->layers < 250u)
                q->layers++;
            sq_pos[c->key] = grid_at((q->bars - q->start) * 4u * PPQ);
            sq_mute[c->key] = 0;
            sq_state[c->key] = SQ_ODUB;
            sq_rec = (int8_t)c->key;
        } else {
            seq_halt(c->key);
            SQ.q[c->key].n = 0;
            SQ.q[c->key].start = 0;
            sq_lock[c->key] = 0;
            sq_state[c->key] = SQ_ARMED;
            sq_rec = (int8_t)c->key;
        }
        break;
    case C_SEQUNDO: {                    /* the top layer off (the first recording: the sequence cleared) */
        seq_t *q = &SQ.q[c->key];
        uint32_t j, w = 0, top = q->layers;
        if (sq_rec == (int8_t)c->key)
            seq_finish(c->key);
        seq_halt(c->key);
        for (j = 0; j < q->n; j++)
            if (q->e[j].l != top)
                q->e[w++] = q->e[j];
        q->n = (uint16_t)w;
        if (top && q->n)
            q->layers--;
        else {
            q->n = 0;
            q->layers = 0;
            sq_state[c->key] = SQ_EMPTY;
        }
        break;
    }
    case C_SEQSTOP:
        seq_finish(c->key);
        break;
    case C_SEQPLAY: {                    /* a track pressed: the song not running, it starts from the top, every
                                          * track with it, only this one heard; running, this one heard */
        uint32_t j, run = 0;
        for (j = 0; j < 3u; j++)
            run |= sq_state[j] == SQ_PLAY || sq_state[j] == SQ_ODUB || sq_state[j] == SQ_REC;
        if (!run) {
            for (j = 0; j < 3u; j++)
                if (SQ.q[j].n && sq_state[j] == SQ_STOP) {
                    seq_halt(j);
                    sq_pos[j] = 0.0f;
                    sq_mute[j] = (uint8_t)(j != c->key);
                    sq_state[j] = SQ_PLAY;
                }
            m_reset = 1;
        } else if (sq_state[c->key] == SQ_PLAY || sq_state[c->key] == SQ_ODUB) {
            sq_end[c->key] = 0;
            seq_mute(c->key, 0);
        } else if (SQ.q[c->key].n && sq_state[c->key] == SQ_STOP) {   /* not with the song: it joins it, in place */
            seq_halt(c->key);
            sq_pos[c->key] = grid_at((SQ.q[c->key].bars - SQ.q[c->key].start) * 4u * PPQ);
            sq_mute[c->key] = 0;
            sq_state[c->key] = SQ_PLAY;
        }
        break;
    }
    case C_SONGPLAY: {                   /* PLAY, nothing playing: every track, from the top, heard */
        uint32_t j;
        for (j = 0; j < 3u; j++)
            if (SQ.q[j].n && sq_state[j] == SQ_STOP) {
                seq_halt(j);
                sq_pos[j] = 0.0f;
                sq_mute[j] = 0;
                sq_state[j] = SQ_PLAY;
            }
        m_reset = 1;
        break;
    }
    case C_SONGX2: {                     /* K4 LENGTH: the song twice as long, every track's notes copied on */
        uint32_t j, i2;
        for (j = 0; j < 3u; j++) {
            seq_t *q = &SQ.q[j];
            uint32_t L = q->bars * 4u * PPQ, n0 = q->n;
            if (!q->n || sq_state[j] == SQ_EMPTY || q->bars * 2u > 16u)
                continue;
            for (i2 = 0; i2 < n0 && q->n < SEQ_MAX; i2++) {
                q->e[q->n] = q->e[i2];
                q->e[q->n].s = (uint16_t)(q->e[i2].s + L);
                sq_left[j][q->n] = 0.0f;
                q->n++;
            }
            q->bars = (uint8_t)(q->bars * 2u);
        }
        break;
    }
    case C_SONGHALF: {                   /* K4 LENGTH left: the song half as long, the notes past it gone */
        uint32_t j, i2, w;
        for (j = 0; j < 3u; j++) {
            seq_t *q = &SQ.q[j];
            uint32_t H;
            if (!q->n || sq_state[j] == SQ_EMPTY || q->bars < 2u || (q->bars & 1u))
                continue;
            H = (q->bars / 2u) * 4u * PPQ;
            for (i2 = 0, w = 0; i2 < q->n; i2++) {
                if (q->e[i2].s >= H) {   /* gone: its sound off */
                    if (sq_left[j][i2] > 0.0f)
                        out_off(P_SEQ1 + j, q->e[i2].p);
                    continue;
                }
                sq_left[j][w] = sq_left[j][i2];
                q->e[w++] = q->e[i2];
            }
            q->n = (uint16_t)w;
            q->bars = (uint8_t)(q->bars / 2u);
            if (!w) {
                seq_halt(j);
                sq_state[j] = SQ_EMPTY;
            }
        }
        break;
    }
    case C_SEQMUTE:                      /* let go: silent (it runs on with the song) */
        if (sq_state[c->key] == SQ_PLAY)
            seq_mute(c->key, 1);
        break;
    case C_SEQSTRIM: {                   /* K1's trim kept: the bars off its start gone, the rest moved up */
        seq_t *q = &SQ.q[c->key];
        uint32_t j, w = 0, off = q->start * 4u * PPQ;
        seq_halt(c->key);
        for (j = 0; j < q->n; j++)
            if (q->e[j].s >= off) {
                q->e[w] = q->e[j];
                q->e[w].s = (uint16_t)(q->e[j].s - off);
                w++;
            }
        q->n = (uint16_t)w;
        q->bars = (uint8_t)(q->bars - q->start);
        q->start = 0;
        if (!w)
            sq_state[c->key] = SQ_EMPTY;
        break;
    }
    case C_SEQEND:                       /* a latched track let go: silent from its end */
        if (sq_state[c->key] == SQ_PLAY)
            sq_end[c->key] = 1;
        break;
    case C_SEQTRIM: {                    /* K4's trim kept: the notes past its bars gone */
        seq_t *q = &SQ.q[c->key];
        uint32_t j, w = 0, end = q->bars * 4u * PPQ;
        seq_halt(c->key);
        for (j = 0; j < q->n; j++)
            if (q->e[j].s < end)
                q->e[w++] = q->e[j];
        q->n = (uint16_t)w;
        if (!w)
            sq_state[c->key] = SQ_EMPTY;
        break;
    }
    case C_SEQHALT:
        seq_halt(c->key);
        break;
    case C_SEQCLEAR:
        seq_halt(c->key);
        if (sq_rec == (int8_t)c->key)
            sq_rec = -1;
        sq_lock[c->key] = 0;
        SQ.q[c->key].n = 0;
        SQ.q[c->key].start = 0;
        sq_state[c->key] = SQ_EMPTY;
        break;
    default:                             /* C_ALLOFF: a recording kept, everything stopped */
        if (sq_rec >= 0)
            seq_finish((uint32_t)sq_rec);
        for (i = 0; i < NPL; i++)
            if (ply[i].on)
                pl_free(&ply[i]);
        for (i = 0; i < 3u; i++)
            seq_halt(i);
    }
}

/* ================================================================= render === */
static volatile uint32_t clock_smp;
static volatile uint32_t clk_last, clk_avg, clk_seen;
static uint32_t clk_acc;
static void midi_in(void)                /* MIDI clock in: the BPM follows it; MIDI notes in play the right half */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, hi = st & 0xF0u;
        if (st == 0xF8u) {
            if (set.clk_in) {
                uint32_t d = clock_smp - clk_last;
                if (clk_last && d > 20u && d < 22050u)
                    clk_avg = clk_avg ? (clk_avg * 7u + d * 16u) / 8u : d * 16u;
                clk_last = clock_smp;
                clk_seen = clock_smp ? clock_smp : 1u;
            }
            continue;
        }
        if (hi == 0x90u && d2)
            voice_on(d1, d2, P_RIGHT);
        else if (hi == 0x80u || hi == 0x90u)
            voice_off(d1, P_RIGHT);
    }
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, v;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f, adv;
    static float mixl[APP_BLOCK], mixr[APP_BLOCK];
    for (i = 0; i < NPARTS; i++) {
        float pn = (float)(set.pan[i] + 5) / 10.0f, vl = (float)set.vol[i] / 8.0f;
        part_snd[i] = set.snd[i];
        part_gl[i] = vl * (1.0f - pn) * 1.4142f;
        part_gr[i] = vl * pn * 1.4142f;
    }
    part_snd[P_CLICK] = SND_CLICK;
    part_gl[P_CLICK] = part_gr[P_CLICK] = (float)set.click_vol / 6.0f;
    {                                    /* the metronome: EDIT held, or a sequence armed or recording; beat 1 higher */
        float spb = SR * 60.0f / (float)tempo;
        int on = set.metro || sq_rec >= 0;
        if (m_reset) {
            m_reset = 0;
            m_ph = 0.0f;
            m_beat = 0;
            if (on)
                voice_on(96, 120, P_CLICK);
        } else {
            m_ph += (float)n;
            if (m_ph >= spb) {
                m_ph -= spb;
                m_beat++;
                if (m_beat % 4u == 0u)   /* the top of a bar: the sequences waiting for it start */
                    for (i = 0; i < 3u; i++)
                        if (sq_state[i] == SQ_WAIT) {
                            sq_pos[i] = 0.0f;
                            sq_state[i] = SQ_PLAY;
                        }
                if (on)
                    voice_on(m_beat % 4u ? 84u : 96u, m_beat % 4u ? 90u : 120u, P_CLICK);
            }
        }
    }
    for (i = 0; i < 2u; i++) {           /* mono and slide: SCALE and CHROMATIC's VOICE, SLIDE */
        uint32_t m = set.mode[i], mono = 0, sl = 0;
        if (m == M_SCALE) {
            mono = set.par[i][m][1];
            sl = set.par[i][m][2];
        } else if (m == M_CHROM) {
            mono = set.par[i][m][0];
            sl = set.par[i][m][1];
        }
        part_mono[i] = (uint8_t)mono;
        part_glide[i] = sl ? 1.0f - fm_exp2f(-1000.0f / ((float)SLIDE_MS[sl % 5u] * SR * 0.3f)) : 0.0f;
    }
    while (cq_r != cq_w) {
        BARRIER();
        cmd_run(&cq[cq_r % CQN]);
        cq_r++;
    }
    for (i = 0; i < NPL; i++)
        if (ply[i].on)
            pl_tick(&ply[i], (float)n);
    adv = (float)n / spt();
    for (i = 0; i < 3u; i++)
        seq_tick(i, adv);
    midi_in();
    if (set.clk_out) {
        uint32_t per = (uint32_t)(SR * 60.0f * 16.0f / (24.0f * (float)tempo));
        clk_acc += n * 16u;
        while (clk_acc >= per) {
            clk_acc -= per;
            plat_midi_send(0x0Fu | 0xF8u << 8, midi_to());
        }
    }
    clock_smp += n;
    if (n > APP_BLOCK)
        n = APP_BLOCK;
    for (i = 0; i < n; i++)
        mixl[i] = mixr[i] = 0.0f;
    for (v = 0; v < NVOICES; v++) {
        voice_t *x = &vo[v];
        const sound_t *S;
        float fc, c, g, gl, gr;
        if (!x->stage)
            continue;
        S = &SOUNDS[x->snd % (NSOUNDS + 1u)];
        g = x->vel * S->gain;
        gl = g * part_gl[x->part % (NPARTS + 1u)];
        gr = g * part_gr[x->part % (NPARTS + 1u)];
        fc = S->fc + S->fc_vel * x->vel * x->vel + S->fc_env * x->env;
        c = fm_minf(0.95f, 6.2831853f * fc / SR);
        for (i = 0; i < n; i++) {
            float s, o;
            switch (x->stage) {
            case 1:
                x->env += S->att;
                if (x->env >= 1.0f) {
                    x->env = 1.0f;
                    x->stage = 2;
                }
                break;
            case 2:
                x->env += (S->sus - x->env) * S->dec;
                if (S->sus == 0.0f && x->env < 0.0004f) {
                    x->env = 0.0f;
                    x->stage = 0;
                    x->note = -1;
                }
                break;
            default:
                x->env *= S->rel;
                if (x->env < 0.0004f) {
                    x->env = 0.0f;
                    x->stage = 0;
                    x->note = -1;
                }
            }
            if (x->glide > 0.0f)
                x->inc += (x->tinc - x->inc) * x->glide;
            x->p1 += x->inc;
            if (x->p1 >= 1.0f)
                x->p1 -= 1.0f;
            x->p2 += x->inc * S->det;
            if (x->p2 >= 1.0f)
                x->p2 -= 1.0f;
            switch (S->wave) {
            case W_SAW2:
                s = (x->p1 + x->p2) - 1.0f;
                break;
            case W_SQR2:
                s = ((x->p1 < 0.5f) ? 0.5f : -0.5f) + ((x->p2 < 0.5f) ? 0.5f : -0.5f);
                break;
            case W_FM:
                s = 0.8f * sinp(frac1(x->p1 + 2.0f + S->fm * x->env * x->vel * 0.16f * sinp(x->p2)));
                break;
            case W_ORGAN:
                s = 0.55f * sinp(x->p1) + 0.3f * sinp(frac1(2.0f * x->p1)) + 0.2f * sinp(frac1(3.0f * x->p1));
                break;
            default:
                s = ((x->p1 < 0.5f) ? 0.5f : -0.5f) + 0.7f * sinp(x->p2);
            }
            x->lp1 += c * (s - x->lp1);
            x->lp2 += c * (x->lp1 - x->lp2);
            o = x->lp2 * x->env;
            mixl[i] += o * gl;
            mixr[i] += o * gr;
            if (!x->stage)
                break;
        }
    }
    for (i = 0; i < n; i++) {
        float l = mixl[i] * 0.16f, r = mixr[i] * 0.16f;
        l = l / (1.0f + fm_fabsf(l));
        r = r / (1.0f + fm_fabsf(r));
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = (int32_t)(l * gain_now * 3.2f);
        lr[2 * i + 1] = (int32_t)(r * gain_now * 3.2f);
    }
}
void app_panic(void)
{
    uint32_t i;
    for (i = 0; i < NPL; i++)
        ply[i].on = 0;
    for (i = 0; i < 3u; i++)
        if (sq_state[i] == SQ_PLAY)
            sq_state[i] = SQ_STOP;
    for (i = 0; i < NVOICES; i++) {
        vo[i].stage = 0;
        vo[i].gate = 0;
        vo[i].env = 0.0f;
        vo[i].note = -1;
    }
}

/* ===================================================================== UI === */
enum { SCR_PLAY, SCR_SCALE, SCR_SOUND, SCR_SEQ };
#define K_SEQ0 24u                       /* the sequence keys: F5, F#5, G5 */
static struct {
    uint32_t keys, btn;
    uint8_t screen, redraw, h;           /* h: the half played last (its knobs) */
    uint8_t part, sq;                    /* SEL: the part shown; SEQ: the sequence shown */
    uint8_t alt[2];                      /* STRUM ALT: this press up or down */
    uint8_t latch[3], sq_tap;            /* a sequence latched (PLAY while it plays); its key's press let it go */
    uint8_t clr;                         /* SEQ, K4 at one bar: the clicks to clearing so far */
    uint8_t rec_arm;                     /* REC tapped: a sequence key now records (on that one instead) */
    uint8_t seq_used, last_rec, sq_started;   /* SEQ held with PLAY or REC (no page); the sequence recorded last, started last */
    uint8_t full[3];                     /* SEQ, K4: the bars before trimming (0: not trimming) */
    uint16_t kpcs[24];                   /* each key held: its chord's notes (pitch classes) */
    uint8_t klow[24];                    /* and its lowest note: the bass */
    uint8_t shift_used, rec_used;
    char chord[2][16];                   /* what each half played last */
    char msg[2][24];
    uint32_t msg_until, boot_at;
    uint32_t knob_at;                    /* a knob turned then: its name shows */
    uint8_t knob_k;
    uint32_t tap[4];
    uint32_t glo_at, edit_at;            /* GLO, EDIT went down then (0: up, or held past) */
    uint8_t tap_n;
    uint16_t picks;                      /* GLO: the notes played */
    uint8_t first_pick, sc_sel, sc_n;
    uint8_t sc_list[16];                 /* GLO: the scales that fit (root << 4 | scale), best first */
} ui = {.screen = SCR_SCALE, .h = 1};
static uint32_t btn_now;
static void note_name(uint32_t pc, char *t)
{
    static const char *const N[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    uint32_t k;
    for (k = 0; k < 7u; k++)
        if ((set.root + SCALES[set.scale][k]) % 12u == pc % 12u) {
            spell(pc % 12u, letter_of(set.root, set.scale) + k, t);
            return;
        }
    str_set(t, N[pc % 12u], 4);
}
void app_say(const char *a, const char *b)
{
    str_set(ui.msg[0], a ? a : "", sizeof ui.msg[0]);
    str_set(ui.msg[1], b ? b : "", sizeof ui.msg[1]);
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        char t[52] = "";
        text_cat(t, ui.msg[0]);
        text_cat(t, " ");
        text_cat(t, ui.msg[1]);
        ann_say(t, 0, ANN_NOW);
    }
}

/* ------------------------------------------------------------- the notes --- */
static int in_scale(uint32_t pc) { return (int)(scale_mask() >> (pc % 12u) & 1u); }
static int32_t deg_of(uint32_t pc)       /* pc's step in your scale, -1 not in it */
{
    uint32_t k;
    for (k = 0; k < 7u; k++)
        if ((set.root + SCALES[set.scale][k]) % 12u == pc % 12u)
            return (int32_t)k;
    return -1;
}
static int32_t step_pitch(int32_t base, int32_t s)   /* base (in your scale) moved s steps along it */
{
    int32_t d = deg_of((uint32_t)base), j, o, rp;
    if (d < 0)
        return base;
    rp = base - SCALES[set.scale][d];
    j = d + s;
    o = j >= 0 ? j / 7 : -((6 - j) / 7);
    return rp + SCALES[set.scale][j - 7 * o] + 12 * o;
}
static int32_t snap(int32_t m)           /* the nearest note of your scale (a tie: down) */
{
    int32_t d;
    for (d = 0; d < 6; d++) {
        if (in_scale((uint32_t)(m - d + 120)))
            return m - d;
        if (in_scale((uint32_t)(m + d + 1 + 120)) && d + 1 <= 6 && !in_scale((uint32_t)(m - d - 1 + 120)))
            return m + d + 1;
    }
    return m;
}
static void sort_up(int32_t *v, uint32_t n)
{
    uint32_t i, j;
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && v[j - 1u] > v[j]; j--) {
            int32_t t = v[j];
            v[j] = v[j - 1u];
            v[j - 1u] = t;
        }
}
/* key m's chord of style s: built along your scale from m, so every note is in your scale (a key off the scale:
 * the chord of the nearest note that's in it) */
static uint32_t build_chord(int32_t m, uint32_t s, int32_t *v)
{
    const style_t *S = &STYLES[s % NSTYLES];
    int32_t base = snap(m);
    uint32_t i;
    for (i = 0; i < S->n; i++)
        v[i] = step_pitch(base, S->st[i]);
    sort_up(v, S->n);
    return S->n;
}
static void invert(int32_t *v, uint32_t n, int32_t inv)   /* in place: kept near where it was */
{
    uint32_t k;
    float m0 = 0.0f, m1 = 0.0f, u, dn;
    if (n < 2u || !inv)
        return;
    for (k = 0; k < n; k++)
        m0 += (float)v[k];
    while (inv) {
        if (inv > 0) {
            v[0] += 12;
            inv--;
        } else {
            v[n - 1u] -= 12;
            inv++;
        }
        sort_up(v, n);
    }
    for (k = 0; k < n; k++)
        m1 += (float)v[k];
    u = fm_fabsf(m1 - m0);
    dn = fm_fabsf(m1 - 12.0f * (float)n - m0);
    if (dn < u)
        for (k = 0; k < n; k++)
            v[k] -= 12;
    else if (fm_fabsf(m1 + 12.0f * (float)n - m0) < u)
        for (k = 0; k < n; k++)
            v[k] += 12;
}
static void spread(int32_t *v, uint32_t n, uint32_t sp)   /* CLOSE, DROP 2, OPEN, WIDE, 2 OCT */
{
    uint32_t k;
    if (n < 3u || !sp)
        return;
    if (sp == 1u || sp == 3u)
        v[n - 2u] -= 12;                 /* drop 2: the second from the top an octave down */
    if (sp == 2u)
        for (k = 1; k < n; k += 2u)
            v[k] += 12;
    if (sp == 3u)
        v[0] -= 12;
    if (sp == 4u) {
        v[0] -= 12;
        for (k = 2; k < n; k += 2u)
            v[k] += 12;
    }
    sort_up(v, n);
}
static void chord_name(const int32_t *v, uint32_t n, int32_t rootm, const char *style, char *t)
{
    uint32_t mask = 0, i, rp = (uint32_t)(rootm + 120) % 12u;
    for (i = 0; i < n; i++)
        mask |= 1u << ((uint32_t)(v[i] + 120) % 12u + 12u - rp) % 12u;
    note_name(rp, t);
    for (i = 0; i < NQUAL; i++)
        if (QUAL[i].mask == mask) {
            text_cat(t, QUAL[i].name);
            return;
        }
    text_cat(t, " ");
    text_cat(t, style);
}
static int32_t key_pitch(uint32_t k) { return 53 + (int32_t)k + 12 * set.oct[k / 12u]; }   /* key 0 = F3 */
static uint32_t other_low(uint32_t h)    /* the other half's lowest note sounding, 0xFF none */
{
    uint32_t i;
    for (i = 0; i < 128u; i++)
        if (snd_nt[h ^ 1u][i])
            return i;
    return 0xFFu;
}
/* a key on a half: its notes, as its mode plays them, to the audio side */
static void half_key(uint32_t k, uint32_t vel)
{
    uint32_t h = k / 12u, mode = set.mode[h], i, n = 0;
    const uint8_t *p = set.par[h][mode];
    int32_t m = key_pitch(k), v[MAXN];
    cmd_t c;
    __builtin_memset(&c, 0, sizeof c);
    c.type = C_KEYON;
    c.part = (uint8_t)h;
    c.mode = (uint8_t)mode;
    c.key = (uint8_t)k;
    c.vel = (uint8_t)(vel ? vel : 100u);
    for (i = 0; i < 4u; i++)
        c.p[i] = p[i];
    ui.chord[h][0] = 0;
    if (MODE_CHORDAL(mode)) {
        uint32_t st = mode == M_CPAT ? p[1] : p[0];
        n = build_chord(m, st, v);
        if (mode == M_CHORDS) {
            invert(v, n, (int32_t)p[2] - 3);
            spread(v, n, p[1]);
        }
        chord_name(v, n, snap(m), STYLES[st % NSTYLES].name, ui.chord[h]);
        for (i = 0; i < n; i++) {
            uint32_t ms = 0;
            if (mode == M_CHORDS && p[3]) {   /* LOOSE: each note a little early or late, a little softer or harder */
                ms = cs_rnd() % (6u * p[3] + 1u);
            } else if (mode == M_STRUM) {
                uint32_t dir = p[2] == 2u ? ui.alt[h] : p[2], j = dir == 1u ? n - 1u - i : i;
                ms = j * STRUM_MS[p[1] % 10u] + (p[3] ? cs_rnd() % (3u * p[3] + 1u) : 0u);
            }
            c.dly_ms[i] = (uint16_t)ms;
        }
        if (mode == M_STRUM && p[2] == 2u)
            ui.alt[h] ^= 1u;
        if ((mode == M_CHORDS && p[3]) || (mode == M_STRUM && p[3])) {
            uint32_t a = mode == M_CHORDS ? p[3] : p[3];
            int32_t r = (int32_t)(cs_rnd() % 41u) - 20;
            c.vel = (uint8_t)clamp((int32_t)c.vel + r * (int32_t)a / 10, 1, 127);
        }
    } else if (mode == M_NPAT) {
        const npat_t *P = &NPATS[p[0] % NNPATS];
        int32_t b = snap(m), mul = 1 + (int32_t)(p[2] % 3u);
        n = P->n;
        for (i = 0; i < n; i++) {
            v[i % MAXN] = step_pitch(b, P->s[i] * mul);
            c.nt[i] = P->t[i];
            c.nd[i] = P->d[i];
            if (i < MAXN)
                c.dly_ms[i] = (uint16_t)(p[3] ? cs_rnd() % (3u * p[3] + 1u) : 0u);
        }
        c.nn = (uint8_t)(n > 10u ? 10u : n);
        if (n > MAXN)
            n = MAXN;
        c.nn = (uint8_t)(c.nn > MAXN ? MAXN : c.nn);
        note_name((uint32_t)(b + 120) % 12u, ui.chord[h]);
        text_cat(ui.chord[h], " ");
        text_cat(ui.chord[h], P->name);
    } else {                             /* SCALE, CHROMATIC: one note */
        int32_t q = m;
        if (mode == M_SCALE) {
            uint32_t fit = p[0];
            if (!in_scale((uint32_t)(q + 120))) {
                if (p[3] == 0u)          /* OFF-KEY: silent */
                    q = -1;
                else
                    q = snap(q);
            }
            if (q >= 0 && fit == 2u) {   /* FOLLOW: the other half's lowest note */
                uint32_t lo = other_low(h);
                if (lo != 0xFFu)
                    q = m - (int32_t)((uint32_t)(m - (int32_t)lo + 1200) % 12u);
            } else if (q >= 0 && fit == 1u) {   /* CHORD: the nearest of the other half's notes */
                int32_t d, best = q;
                for (d = 0; d < 7; d++) {
                    if (snd_pc[h ^ 1u][(uint32_t)(q - d + 120) % 12u]) {
                        best = q - d;
                        break;
                    }
                    if (snd_pc[h ^ 1u][(uint32_t)(q + d + 120) % 12u]) {
                        best = q + d;
                        break;
                    }
                }
                q = best;
            }
        } else {
            if (p[2] == 1u)              /* VELOCITY: fixed */
                c.vel = 100;
            if (p[3]) {
                int32_t r = (int32_t)(cs_rnd() % 41u) - 20;
                c.vel = (uint8_t)clamp((int32_t)c.vel + r * (int32_t)p[3] / 10, 1, 127);
                c.dly_ms[0] = (uint16_t)(cs_rnd() % (3u * p[3] + 1u));
            }
        }
        if (q >= 0) {
            v[0] = q;
            n = 1;
            note_name((uint32_t)(q + 120) % 12u, ui.chord[h]);
        }
    }
    for (i = 0; i < n; i++)
        if (v[i] >= 0 && v[i] < 128)
            c.note[c.n++] = (uint8_t)v[i];
    ui.kpcs[k] = 0;
    ui.klow[k] = 127;
    for (i = 0; i < c.n; i++) {
        ui.kpcs[k] |= (uint16_t)(1u << (c.note[i] % 12u));
        if (c.note[i] < ui.klow[k])
            ui.klow[k] = c.note[i];
    }
    if (c.n)
        cmd_push(&c);
}
static void half_key_up(uint32_t k)
{
    cmd_t c;
    __builtin_memset(&c, 0, sizeof c);
    c.type = C_KEYOFF;
    c.part = (uint8_t)(k / 12u);
    c.key = (uint8_t)k;
    cmd_push(&c);
}
static void seq_cmd(uint32_t type, uint32_t k)
{
    cmd_t c;
    __builtin_memset(&c, 0, sizeof c);
    c.type = (uint8_t)type;
    c.key = (uint8_t)k;
    cmd_push(&c);
}
static void all_off(void)
{
    uint32_t c;
    seq_cmd(C_ALLOFF, 0);
    for (c = 0; c < 16u; c++)
        plat_midi_send(0x0Bu | (0xB0u | c) << 8 | 123u << 16, midi_to());
}

/* ----------------------------------------------------------- your scale --- */
static void scale_rank(void)             /* the scales that hold the notes played, best first */
{
    int32_t sc[12u * NSCALES];
    uint32_t r, s, i, n = 0, np = 0;
    for (i = 0; i < 12u; i++)
        np += ui.picks >> i & 1u;
    for (r = 0; r < 12u; r++)
        for (s = 0; s < NSCALES; s++) {
            uint32_t m = 0, k, hit = 0;
            for (k = 0; k < 7u; k++)
                m |= 1u << ((r + SCALES[s][k]) % 12u);
            for (k = 0; k < 12u; k++)
                hit += (ui.picks >> k & 1u) && (m >> k & 1u);
            sc[r * NSCALES + s] = 10 * (int32_t)hit - 14 * (int32_t)(np - hit) + (r == ui.first_pick ? 6 : 0) +
                                  (s <= 1u ? 3 : s == 2u ? 1 : 0) + ((ui.picks >> r & 1u) ? 2 : 0);
        }
    while (n < 8u) {
        int32_t best = -100000;
        uint32_t bi = 0;
        for (i = 0; i < 12u * NSCALES; i++)
            if (sc[i] > best) {
                best = sc[i];
                bi = i;
            }
        ui.sc_list[n++] = (uint8_t)((bi / NSCALES) << 4 | bi % NSCALES);
        sc[bi] = -100000;
    }
    ui.sc_n = (uint8_t)n;
    ui.sc_sel = 0;
}
static void scale_use(uint32_t e)
{
    set.root = (uint8_t)(e >> 4);
    set.scale = (uint8_t)(e & 15u);
    set_dirty = 1;
}

/* ------------------------------------------------------------- the store --- */
static int save_all(void)
{
    SQ.magic = SEQ_MAGIC;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) || plat_store_save(OBJ_SESS, &SQ, sizeof SQ))
        return -1;
    set_dirty = 0;
    return 0;
}
static void seqs_load(void)
{
    uint32_t k;
    if (plat_store_load(OBJ_SESS, &SQ, sizeof SQ) != (int)sizeof SQ || SQ.magic != SEQ_MAGIC)
        __builtin_memset(&SQ, 0, sizeof SQ);
    for (k = 0; k < 3u; k++) {
        if (SQ.q[k].n > SEQ_MAX || SQ.q[k].bars < 1u || SQ.q[k].bars > 16u)
            SQ.q[k].n = 0;
        sq_state[k] = SQ.q[k].n ? SQ_STOP : SQ_EMPTY;
    }
}

/* ------------------------------------------------------------- TAP tempo --- */
static void tap_tempo(uint32_t now)
{
    if (ui.tap_n && now - ui.tap[(ui.tap_n - 1u) % 4u] > 2000u)
        ui.tap_n = 0;
    ui.tap[ui.tap_n % 4u] = now;
    ui.tap_n++;
    if (ui.tap_n >= 2u) {
        uint32_t n = ui.tap_n < 4u ? ui.tap_n : 4u, first = ui.tap[(ui.tap_n - n) % 4u], avg = (now - first) / (n - 1u);
        if (avg) {
            char b[8];
            set.bpm = (uint8_t)clamp((int32_t)((60000u + avg / 2u) / avg), 40, 240);
            tempo = set.bpm;
            set_dirty = 1;
            num_text(set.bpm, b, 0);
            app_say("TAP", b);
        }
    } else
        app_say("TAP", "KEEP TAPPING");
}

/* ------------------------------------------------------------------ input --- */
static void knob_value(uint32_t h, uint32_t k, char *t)   /* a knob's setting, as words */
{
    uint32_t m = set.mode[h], v = set.par[h][m][k];
    t[0] = 0;
    switch (m) {
    case M_CHORDS:
        if (k == 0u)
            str_set(t, STYLES[v % NSTYLES].name, 12);
        else if (k == 1u)
            str_set(t, SPREAD_NAME[v % 5u], 12);
        else if (k == 2u)
            num_text((int32_t)v - 3, t, v != 3u);
        else
            num_text((int32_t)v * 10, t, 0), text_cat(t, "%");
        break;
    case M_STRUM:
        if (k == 0u)
            str_set(t, STYLES[v % NSTYLES].name, 12);
        else if (k == 1u)
            num_text(STRUM_MS[v % 10u], t, 0), text_cat(t, "ms");
        else if (k == 2u)
            str_set(t, STRDIR_NAME[v % 3u], 12);
        else
            num_text((int32_t)v * 10, t, 0), text_cat(t, "%");
        break;
    case M_ARP:
        if (k == 0u)
            str_set(t, STYLES[v % NSTYLES].name, 12);
        else if (k == 1u)
            str_set(t, ARPDIR_NAME[v % 4u], 12);
        else if (k == 2u)
            str_set(t, RATE_NAME[v % 6u], 12);
        else
            num_text((int32_t)v + 1, t, 0), text_cat(t, " OCT");
        break;
    case M_CPAT:
        if (k == 0u)
            str_set(t, CPATS[v % NCPATS].name, 12);
        else if (k == 1u)
            str_set(t, STYLES[v % NSTYLES].name, 12);
        else if (k == 2u)
            str_set(t, SPEED_NAME[v % 3u], 12);
        else
            num_text(50 + (int32_t)v * 5, t, 0), text_cat(t, "%");
        break;
    case M_NPAT:
        if (k == 0u)
            str_set(t, NPATS[v % NNPATS].name, 14);
        else if (k == 1u)
            str_set(t, SPEED_NAME[v % 3u], 12);
        else if (k == 2u)
            num_text((int32_t)v + 1, t, 0), text_cat(t, "X");
        else
            num_text((int32_t)v * 10, t, 0), text_cat(t, "%");
        break;
    case M_SCALE:
        if (k == 0u)
            str_set(t, FIT_NAME[v % 3u], 12);
        else if (k == 1u)
            str_set(t, v ? "MONO" : "POLY", 12);
        else if (k == 2u) {
            if (v)
                num_text(SLIDE_MS[v % 5u], t, 0), text_cat(t, "ms");
            else
                str_set(t, "OFF", 12);
        } else
            str_set(t, v ? "SNAP" : "SILENT", 12);
        break;
    default:
        if (k == 0u)
            str_set(t, v ? "MONO" : "POLY", 12);
        else if (k == 1u) {
            if (v)
                num_text(SLIDE_MS[v % 5u], t, 0), text_cat(t, "ms");
            else
                str_set(t, "OFF", 12);
        } else if (k == 2u)
            str_set(t, v ? "FIXED" : "PLAYED", 12);
        else
            num_text((int32_t)v * 10, t, 0), text_cat(t, "%");
    }
}
static void part_name(uint32_t p, char *t)
{
    static const char *const PN[NPARTS] = {"LEFT", "RIGHT", "SEQ 1", "SEQ 2", "SEQ 3"};
    str_set(t, PN[p % NPARTS], 8);
}
static void snd_name(uint32_t p, char *t)
{
    uint32_t v = set.snd[p % NPARTS];
    if (v < NSOUNDS)
        str_set(t, SOUNDS[v].name, 12);
    else {
        str_set(t, "MIDI ", 12);
        num_text((int32_t)(v - NSOUNDS + 1u), t + 5, 0);
    }
}
static void seq_play(uint32_t k)         /* pressed: it plays (now, or at the next bar: K1 START) */
{
    cmd_t c;
    ui.sq_started = (uint8_t)k;
    __builtin_memset(&c, 0, sizeof c);
    c.type = C_SEQPLAY;
    c.key = (uint8_t)k;
    c.vel = set.q_start[k];
    cmd_push(&c);
}
static void seq_key(uint32_t k, uint32_t now)   /* a sequence key: REC on: it records; PLAY on: a tap latches;
                                                  * else it plays while held */
{
    uint32_t st = sq_state[k];
    char t[12];
    (void)now;
    str_set(t, "SEQ ", 12);
    num_text((int32_t)k + 1, t + 4, 0);
    if (ui.sq != k)
        ui.clr = 0;
    ui.sq = (uint8_t)k;
    if (ui.screen == SCR_SOUND) {
        ui.part = (uint8_t)(P_SEQ1 + k);
        ui.redraw = 1;
        return;
    }
    ui.redraw = 1;
    if (ui.rec_arm) {                    /* REC on: this one records (empty: from your first note; with notes, an
                                          * overdub); the overdub REC began on another, let go */
        ui.rec_arm = 0;
        if (sq_rec == (int8_t)k)
            return;
        ui.full[k] = 0;
        ui.clr = 0;
        ui.last_rec = (uint8_t)k;
        ui.sq_started = (uint8_t)k;
        {
            uint32_t j, others = 0;
            for (j = 0; j < 3u; j++)
                others |= j != k && (sq_state[j] == SQ_PLAY || sq_state[j] == SQ_ODUB);
            (void)others;
            ui.latch[k] = 1;             /* recorded, it plays on */
            for (j = 0; j < 3u; j++)     /* the others start with it (when nothing played): heard */
                if (j != k && sq_state[j] == SQ_STOP)
                    ui.latch[j] = 1;
        }
        seq_cmd(C_SEQARM, k);
        app_say(t, st == SQ_EMPTY ? "PLAY TO RECORD" : "OVERDUB: PLAY");
        ui.sq_tap |= (uint8_t)(1u << k);
        return;
    }
    if (st == SQ_EMPTY)
        app_say(t, "TAP REC, THEN THIS KEY");
    else if (st == SQ_ARMED || st == SQ_REC || st == SQ_ODUB)
        app_say(t, "REC STOPS IT");
    else if (ui.latch[k]) {              /* latched: a tap lets it go, it stops at its end */
        ui.latch[k] = 0;
        ui.sq_tap |= (uint8_t)(1u << k);
        seq_cmd(C_SEQEND, k);
        app_say(t, "STOPS AT THE END");
    } else                               /* it plays while held (PLAY while held: latched) */
        seq_play(k);
}
static void seq_key_up(uint32_t k)       /* let go: it stops (right away, or at its end: K2 STOP), unless latched */
{
    if (ui.sq_tap >> k & 1u) {
        ui.sq_tap &= (uint8_t)~(1u << k);
        return;
    }
    if (!ui.latch[k] && sq_state[k] == SQ_PLAY)   /* silent (now, or from its end: K2), running on with the song */
        seq_cmd(set.q_stop[k] ? C_SEQEND : C_SEQMUTE, k);
}
static uint8_t sq_was[3];
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), i, now = plat_ms();
    btn_now = btn;
    touch_poll();
    keys = touch_keys();
    if ((btn >> B_HOME & 1u) && ((keys & ~ui.keys) || (btn & ~ui.btn & ~(1u << B_HOME))))
        ui.shift_used = 1;
    if ((btn >> B_REC & 1u) && (keys & ~ui.keys))
        ui.rec_used = 1;
    for (i = 0; i < NKEYS; i++) {
        uint32_t bit = 1u << i, vel;
        if ((keys & bit) && !(ui.keys & bit)) {
            vel = touch_vel(i);
            if (i >= K_SEQ0) {
                seq_key(i - K_SEQ0, now);
                continue;
            }
            if (ui.screen == SCR_SCALE) {   /* your scale: the notes played (again: out) */
                cmd_t c;
                uint32_t pc = (uint32_t)(53 + (int32_t)i) % 12u;
                __builtin_memset(&c, 0, sizeof c);
                c.type = C_KEYON;
                c.part = P_RIGHT;
                c.mode = M_CHROM;
                c.key = (uint8_t)i;
                c.vel = (uint8_t)(vel ? vel : 100u);
                c.n = 1;
                c.note[0] = (uint8_t)(53 + i + 12u);
                cmd_push(&c);
                if (!ui.picks)
                    ui.first_pick = (uint8_t)pc;
                ui.picks ^= (uint16_t)(1u << pc);
                if (ui.picks) {
                    scale_rank();
                    scale_use(ui.sc_list[0]);
                }
                ui.redraw = 1;
                continue;
            }
            ui.h = (uint8_t)(i / 12u);
            if (ui.screen == SCR_SOUND)
                ui.part = ui.h;
            half_key(i, vel);
            ui.redraw = 1;
        } else if (!(keys & bit) && (ui.keys & bit) && i >= K_SEQ0) {
            seq_key_up(i - K_SEQ0);
        } else if (!(keys & bit) && (ui.keys & bit) && i < K_SEQ0) {
            ui.kpcs[i] = 0;
            ui.redraw = 1;
            if (ui.screen == SCR_SCALE) {
                cmd_t c;
                __builtin_memset(&c, 0, sizeof c);
                c.type = C_KEYOFF;
                c.part = P_RIGHT;
                c.key = (uint8_t)i;
                cmd_push(&c);
            } else
                half_key_up(i);
        }
    }
    for (i = 0; i < 3u; i++)             /* a recording finished: the sequence takes its half's sound */
        if (sq_was[i] == SQ_REC && (sq_state[i] == SQ_STOP || sq_state[i] == SQ_PLAY) && !SQ.q[i].layers) {
            set.snd[P_SEQ1 + i] = set.snd[SQ.q[i].from % 2u];
            set_dirty = 1;
        }
    for (i = 0; i < 3u; i++) {
        if (sq_was[i] != sq_state[i])
            ui.redraw = 1;
        sq_was[i] = sq_state[i];
    }
    for (i = 0; i < NB; i++) {
        uint32_t bit = 1u << i;
        int down = (btn & bit) && !(ui.btn & bit), up = !(btn & bit) && (ui.btn & bit);
        if (i == B_HOME) {
            if (down)
                ui.shift_used = 0;
            if (up && !ui.shift_used) {
                ui.screen = SCR_PLAY;
                ui.redraw = 1;
            }
            continue;
        }
        if (i == B_REC) {                /* REC: on, the next sequence key records; recording, stopped. SEQ held:
                                          * undo, the last layer recorded */
            if (!down)
                continue;
            if (btn >> B_SEQ & 1u) {
                char t[12] = "SEQ ";
                uint32_t k = ui.last_rec % 3u;
                ui.seq_used = 1;
                num_text((int32_t)k + 1, t + 4, 0);
                if (sq_state[k] == SQ_EMPTY)
                    app_say("UNDO", "NOTHING TO UNDO");
                else {
                    ui.latch[k] = 0;
                    seq_cmd(C_SEQUNDO, k);
                    app_say(t, SQ.q[k].layers ? "LAYER UNDONE" : "RECORDING UNDONE");
                }
            } else if (sq_rec >= 0) {
                char t[12] = "SEQ ";
                uint32_t k = (uint32_t)sq_rec;
                num_text((int32_t)k + 1, t + 4, 0);
                seq_cmd(C_SEQSTOP, k);
                ui.rec_arm = 0;
                app_say(t, sq_state[k] == SQ_ARMED ? "NOTHING PLAYED" : sq_state[k] == SQ_ODUB ? "LAYER ADDED" : "RECORDED");
            } else {                     /* REC: nothing records until a track's key is pressed too: one held
                                          * now records; none held, REC waits (lit) for a track's tap */
                uint32_t k, held = 7u;
                for (k = 0; k < 3u; k++)
                    if (keys >> (K_SEQ0 + k) & 1u) {
                        held = k;
                        break;
                    }
                if (held < 3u) {
                    char t[12] = "SEQ ";
                    uint32_t st = sq_state[held];
                    k = held;
                    num_text((int32_t)k + 1, t + 4, 0);
                    ui.sq = (uint8_t)k;
                    ui.latch[k] = 1;
                    ui.sq_tap |= (uint8_t)(1u << k);
                    {
                        uint32_t j;
                        for (j = 0; j < 3u; j++)   /* the others start with it (when nothing played): heard */
                            if (j != k && sq_state[j] == SQ_STOP)
                                ui.latch[j] = 1;
                    }
                    ui.full[k] = 0;
                    ui.clr = 0;
                    ui.last_rec = (uint8_t)k;
                    ui.sq_started = (uint8_t)k;
                    seq_cmd(C_SEQARM, k);
                    app_say(t, st == SQ_EMPTY ? "PLAY TO RECORD" : "OVERDUB: PLAY");
                } else {
                    ui.rec_arm ^= 1u;
                    app_say("REC", ui.rec_arm ? "TAP A TRACK" : "OFF");
                }
            }
            ui.redraw = 1;
            continue;
        }
        if (i == B_SEQ) {                /* SEQ: a tap, the page; held, with PLAY (quantize) or REC (undo) */
            if (down)
                ui.seq_used = 0;
            else if (up && !ui.seq_used) {   /* a page's button goes to its page, and only there */
                ui.screen = SCR_SEQ;
                ui.redraw = 1;
            }
            continue;
        }
        if (i == B_EDIT) {               /* EDIT: a tap, TAP tempo; held, the metronome on or off */
            if (down) {
                ui.edit_at = now ? now : 1u;
                tap_tempo(now);
            } else if ((btn & bit) && ui.edit_at && now - ui.edit_at >= 600u) {
                ui.edit_at = 0;
                ui.tap_n = 0;
                set.metro ^= 1u;
                set_dirty = 1;
                app_say("METRONOME", set.metro ? "ON" : "OFF");
            } else if (up)
                ui.edit_at = 0;
            continue;
        }
        if (i == B_GLO) {                /* GLO: a tap, STOP ALL; held, your scale */
            if (down)
                ui.glo_at = now ? now : 1u;
            else if ((btn & bit) && ui.glo_at && now - ui.glo_at >= 600u) {
                ui.glo_at = 0;
                ui.screen = SCR_SCALE;
                ui.picks = 0, ui.sc_n = 0;
                ui.redraw = 1;
            } else if (up && ui.glo_at) {
                ui.glo_at = 0;
                ui.latch[0] = ui.latch[1] = ui.latch[2] = 0;
                ui.rec_arm = 0;
                all_off();
                app_say("STOP ALL", "EVERYTHING OFF");
            }
            continue;
        }
        if (!down)
            continue;
        switch (i) {
        case B_SEL:
            if (ui.screen != SCR_SOUND)
                ui.part = ui.h;
            ui.screen = SCR_SOUND;
            ui.redraw = 1;
            break;
        case B_ENV:
        case B_LFO:
        case B_FX:
            app_say(i == B_ENV ? "ENV" : i == B_LFO ? "LFO" : "FX", "COMING NEXT");
            break;
        case B_SAVE:
            app_say("SAVE", save_all() ? "FAILED" : "SAVED");
            break;
        case B_PLAY: {                   /* PLAY: on, a sequence key's tap latches it (those held now latch);
                                          * off, every sequence stops. SEQ held: QUANTIZE */
            uint32_t k, n = 0;
            if (btn >> B_SEQ & 1u) {
                static const char *const QN[3] = {"OFF", "1/16", "1/8"};
                ui.seq_used = 1;
                set.quant = (uint8_t)((set.quant + 1u) % 3u);
                set_dirty = 1;
                app_say("QUANTIZE", QN[set.quant]);
                break;
            }
            for (k = 0; k < 3u; k++)     /* a sequence key held: it latches */
                if ((keys >> (K_SEQ0 + k) & 1u) && (sq_state[k] == SQ_PLAY || sq_state[k] == SQ_WAIT)) {
                    ui.latch[k] = 1;
                    ui.sq_tap |= (uint8_t)(1u << k);
                    n++;
                }
            if (n)
                app_say("PLAY", "LATCHED");
            else {                       /* nothing held: playing (or recording), everything stops; nothing
                                          * playing, every track starts from the top */
                uint32_t run = sq_rec >= 0;
                for (k = 0; k < 3u; k++)
                    run |= sq_state[k] == SQ_PLAY || sq_state[k] == SQ_ODUB || sq_state[k] == SQ_WAIT;
                ui.rec_arm = 0;
                if (run) {
                    if (sq_rec >= 0)
                        seq_cmd(C_SEQSTOP, (uint32_t)sq_rec);
                    for (k = 0; k < 3u; k++) {
                        ui.latch[k] = 0;
                        seq_cmd(C_SEQHALT, k);
                    }
                    app_say("PLAY", "ALL STOPPED");
                } else {
                    for (k = 0; k < 3u; k++)
                        ui.latch[k] = sq_state[k] == SQ_STOP;
                    seq_cmd(C_SONGPLAY, 0);
                    app_say("PLAY", "ALL TRACKS");
                }
            }
            break;
        }
        case B_OCTDN:
        case B_OCTUP: {
            char t[8];
            int32_t o = clamp(set.oct[ui.h] + (i == B_OCTUP ? 1 : -1), -3, 3);
            set.oct[ui.h] = (int8_t)o;
            set_dirty = 1;
            num_text(o, t, 1);
            app_say(ui.h ? "RIGHT OCTAVE" : "LEFT OCTAVE", t);
            break;
        }
        default:
            break;
        }
    }
    {                                    /* the knobs */
        int32_t es = plat_enc(EN_SELECT), ep = plat_enc(EN_PRESET), ea = plat_enc(EN_ALGO), kd[4];
        kd[0] = plat_enc(EN_K1), kd[1] = plat_enc(EN_K2), kd[2] = plat_enc(EN_K3), kd[3] = plat_enc(EN_K4);
        if (es && ui.screen == SCR_SOUND) {   /* SEL: SELECT steps through the parts (CLICK the last) */
            ui.part = (uint8_t)clamp((int32_t)ui.part + es, 0, NPARTS);
            ui.redraw = 1;
            es = 0;
        }
        if (es) {                        /* SELECT: the tempo */
            char b[8];
            set.bpm = (uint8_t)clamp((int32_t)set.bpm + es, 40, 240);
            tempo = set.bpm;
            set_dirty = 1;
            num_text(set.bpm, b, 0);
            app_say("TEMPO", b);
        }
        if (ep || ea) {                  /* PRESET, ALGO: the left half's mode, the right's */
            uint32_t h = ep ? 0u : 1u;
            int32_t d = ep ? ep : ea;
            set.mode[h] = (uint8_t)(((int32_t)set.mode[h] + d % (int32_t)NMODES + (int32_t)NMODES) % (int32_t)NMODES);
            ui.h = (uint8_t)h;
            set_dirty = 1;
            ui.knob_at = 0;
            ui.redraw = 1;
        }
        for (i = 0; i < 4u; i++) {
            if (!kd[i])
                continue;
            ui.redraw = 1;
            if (ui.screen == SCR_SCALE) {
                if (i == 0u && ui.sc_n) {
                    ui.sc_sel = (uint8_t)clamp((int32_t)ui.sc_sel + kd[i], 0, (int32_t)ui.sc_n - 1);
                    scale_use(ui.sc_list[ui.sc_sel]);
                } else if (i == 1u) {
                    set.root = (uint8_t)((set.root + 12 + kd[i] % 12) % 12u);
                    set_dirty = 1;
                } else if (i == 2u) {
                    set.scale = (uint8_t)(((int32_t)set.scale + kd[i] % (int32_t)NSCALES + (int32_t)NSCALES) % (int32_t)NSCALES);
                    set_dirty = 1;
                }
                continue;
            }
            if (ui.screen == SCR_SOUND && ui.part == NPARTS) {   /* CLICK: its volume */
                if (i == 1u)
                    set.click_vol = (uint8_t)clamp((int32_t)set.click_vol + kd[i], 0, 10);
                set_dirty = 1;
                continue;
            }
            if (ui.screen == SCR_SOUND) {
                uint32_t p = ui.part % NPARTS;
                if (i == 0u)
                    set.snd[p] = (uint8_t)(((int32_t)set.snd[p] + kd[i] % (int32_t)NSEL + (int32_t)NSEL) % (int32_t)NSEL);
                else if (i == 1u)
                    set.vol[p] = (uint8_t)clamp((int32_t)set.vol[p] + kd[i], 0, 10);
                else if (i == 2u)
                    set.pan[p] = (int8_t)clamp((int32_t)set.pan[p] + kd[i], -5, 5);
                set_dirty = 1;
                continue;
            }
            if (ui.screen == SCR_SEQ) {  /* K2 STOP, K3 PLAYS, K4 LENGTH (right: doubled, left: halved) */
                uint32_t q = ui.sq % 3u;
                if (i == 1u)
                    set.q_stop[q] = (uint8_t)(kd[i] > 0);
                else if (i == 2u)
                    set.once[q] = (uint8_t)(kd[i] > 0);
                else if (i == 3u && kd[i] > 0 && sq_rec < 0) {   /* K4 LENGTH: right, the whole song doubled */
                    seq_cmd(C_SONGX2, 0);
                    app_say("SONG", "DOUBLED");
                } else if (i == 3u && kd[i] < 0 && sq_rec < 0) {  /* left: halved */
                    seq_cmd(C_SONGHALF, 0);
                    app_say("SONG", "HALVED");
                }
                set_dirty = 1;
                continue;
            }
            {
                uint32_t h = ui.h, m = set.mode[h];
                set.par[h][m][i] = (uint8_t)clamp((int32_t)set.par[h][m][i] + kd[i], 0, KNOBS[m].n[i] - 1);
                set_dirty = 1;
                ui.knob_at = now ? now : 1u;
                ui.knob_k = (uint8_t)i;
            }
        }
    }
    ui.keys = keys;
    ui.btn = btn;
}
void app_input_only(void) { input(); }

/* ================================================================ drawing === */
static const uint16_t EARTH_C = RGB(0x7C, 0x5D, 0x48), AIR_C = RGB(0xAD, 0xCF, 0xDE), FIRE_C = RGB(0xDC, 0x7B, 0x78),
                      WATER_C = RGB(0x7E, 0xB3, 0xD2);
static const uint16_t ES_INK = RGB(0x31, 0x30, 0x43), ES_SLATE = RGB(0x42, 0x4C, 0x60), ES_PURPLE = RGB(0x57, 0x55, 0x6F);
/* only the Earth Science palette: the white keys white, a black key in your scale purple, a key off your scale the
 * background (gone); the sequences EARTH (their names AIR) */
/* the keys: white keys white, played AIR; black keys PURPLE, played INK; keys off your scale SLATE, the background,
 * so they're gone. The other half's notes (on NOTES) WATER; your root an EARTH mark */
static const uint16_t BG = ES_SLATE, LAB_LABEL = AIR_C, KEY_W = C_WHITE, SEQ_C = EARTH_C, SEQ_T = AIR_C;
static const uint16_t BLK_IN = ES_PURPLE;
static uint16_t half_col(uint32_t h) { return h ? FIRE_C : WATER_C; }
static uint16_t half_dark(uint32_t h) { (void)h; return EARTH_C; }   /* the bass: EARTH */
static int32_t oy;                       /* the band drawn: screen y of the canvas's top */
static void R(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x, y - oy, w, h, c); }
static int32_t T(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { return cv_text(x, y - oy, f, s, c); }
static void Tc(int32_t x, int32_t w, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    T(x + (w - text_w(f, s)) / 2, y, f, s, c);
}
static void Tr(int32_t xr, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { T(xr - text_w(f, s), y, f, s, c); }
static void dial_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t a;
    for (a = 0; a < 44; a++) {
        float t = (float)a * 6.2831853f / 44.0f;
        cv_pset(cx + (int32_t)((float)r * fm_cosf(t) + 0.5f), cy - oy + (int32_t)((float)r * fm_sinf(t) + 0.5f), c);
    }
}
/* one octave as the halves have it: F to E. lit: the pitch classes sounding; ghost: the other half's; out: not in
 * your scale (greyed); root: your scale's root (a tab); low: the lowest sounding, darker */
static const uint8_t WPC[7] = {5, 7, 9, 11, 0, 2, 4}, BPC[5] = {6, 8, 10, 1, 3}, BAT[5] = {0, 1, 2, 4, 5};
static uint32_t held_tint;               /* the chord of the keys held: drawn light, under what's sounding */
static uint8_t follow;                   /* a note half: its keys follow the other half's chord, as SEED's note keys did */
static uint16_t tint_w, tint_b;
static void draw_octave(int32_t y, int32_t kh, uint32_t lit, uint32_t ghost, uint32_t out, int32_t root, int32_t low,
                        uint16_t col, uint16_t dark)
{
    /* white keys white (played: AIR), black keys INK (played: WATER); a dot on each note of your scale (the root's
     * EARTH), a FIRE line across the bottom of the bass, a WATER line across the top of the other half's notes */
    const int32_t kw = 33, x0 = 4, bw = 20, bh = kh * 3 / 5;
    uint32_t i;
    (void)col, (void)dark;
    for (i = 0; i < 7u; i++) {
        uint32_t pc = WPC[i];
        int32_t x = x0 + (int32_t)i * kw;
        if (follow)                      /* yours AIR, the other half's bass EARTH, its chord WATER */
            R(x, y, kw - 2, kh, (lit >> pc & 1u) ? AIR_C : (int32_t)pc == low ? EARTH_C : (ghost >> pc & 1u) ? WATER_C : C_WHITE);
        else
            R(x, y, kw - 2, kh, ((lit | held_tint) >> pc & 1u) ? AIR_C : C_WHITE);
        if (out && !(out >> pc & 1u))
            R(x + 12, y + kh - 16, 7, 7, (int32_t)pc == root ? EARTH_C : ES_PURPLE);
        if ((int32_t)pc == low && !follow)
            R(x, y + kh - 5, kw - 2, 5, FIRE_C);
    }
    for (i = 0; i < 5u; i++) {
        uint32_t pc = BPC[i];
        int32_t x = x0 + (int32_t)(BAT[i] + 1u) * kw - bw / 2 - 1;
        R(x - 1, y, bw + 2, bh + 1, BG);
        if (follow)
            R(x, y, bw, bh, (lit >> pc & 1u) ? AIR_C : (int32_t)pc == low ? EARTH_C : (ghost >> pc & 1u) ? WATER_C : ES_INK);
        else
            R(x, y, bw, bh, ((lit | held_tint) >> pc & 1u) ? WATER_C : ES_INK);
        if (out && !(out >> pc & 1u))
            R(x + 7, y + bh - 13, 6, 6, (int32_t)pc == root ? EARTH_C : AIR_C);
        if ((int32_t)pc == low && !follow)
            R(x, y + bh - 4, bw, 4, FIRE_C);
    }
}
static uint32_t pcs_of(uint32_t part)
{
    uint32_t i, m = 0;
    for (i = 0; i < 12u; i++)
        m |= (snd_pc[part][i] ? 1u : 0u) << i;
    return m;
}
static int32_t half_bass(uint32_t h)     /* a half's bass: the lowest note of its chords held, else of what's sounding */
{
    uint32_t lo = 128, i;
    for (i = h * 12u; i < h * 12u + 12u; i++)
        if ((ui.keys >> i & 1u) && ui.kpcs[i] && ui.klow[i] < lo)
            lo = ui.klow[i];
    for (i = 0; i < 128u && lo == 128u; i++)
        if (snd_nt[h][i])
            lo = i;
    return lo < 128u ? (int32_t)(lo % 12u) : -1;
}
/* what a note half's keys follow: the chord you hold on the other half; let go, the sequence selected (if it plays,
 * else the one started last); none playing, what the other half still sounds */
static int heard(uint32_t k) { return (sq_state[k] == SQ_PLAY && !sq_mute[k]) || sq_state[k] == SQ_ODUB; }
static int32_t seq_guide(void)          /* the track the note keys follow, of those heard: track 1 (the chords); else the
                                          * selected one, the one started last, any (never one recorded from empty) */
{
    uint32_t k;
    if (heard(0))
        return 0;
    if (heard(ui.sq % 3u))
        return ui.sq % 3u;
    k = ui.sq_started % 3u;
    if (heard(k))
        return (int32_t)k;
    for (k = 0; k < 3u; k++)
        if (heard(k))
            return (int32_t)k;
    return -1;
}
static int guide(uint32_t h, uint32_t *pcs, int32_t *bass)
{
    uint32_t o = h ^ 1u, i, held = 0, oc = set.mode[o] < M_SCALE;
    int32_t g = seq_guide();
    for (i = o * 12u; i < o * 12u + 12u; i++)
        if (ui.keys >> i & 1u)
            held |= ui.kpcs[i];
    *pcs = 0;
    *bass = -1;
    if (oc && held) {
        *pcs = held | pcs_of(o);
        *bass = half_bass(o);
        return 1;
    }
    if (g >= 0) {
        *pcs = pcs_of(P_SEQ1 + (uint32_t)g);
        for (i = 0; i < 128u; i++)
            if (snd_nt[P_SEQ1 + (uint32_t)g][i]) {
                *bass = (int32_t)(i % 12u);
                break;
            }
        return 1;
    }
    if (oc) {
        *pcs = pcs_of(o);
        *bass = half_bass(o);
        return 1;
    }
    return 0;
}
static void draw_half(uint32_t h, int32_t ly, int32_t ky, int32_t kh)
{
    uint32_t mode = set.mode[h], lit = pcs_of(h), ghost = 0, out = ~scale_mask() & 0xFFFu, i, held[2] = {0, 0};
    int32_t root = set.root, low = -1, x;
    char t[16];
    for (i = 0; i < 24u; i++)            /* the chords of the keys held, each half */
        if (ui.keys >> i & 1u)
            held[i / 12u] |= ui.kpcs[i];
    held_tint = mode < M_SCALE ? held[h] : 0u;   /* ARP, the patterns: the chord stays shown between its notes */
    tint_w = tint_b = AIR_C;
    follow = mode >= M_SCALE;            /* NOTES, CHROMATIC: the other half's chord on your keys */
    if (mode < M_SCALE)                  /* the bass: yours; on NOTES and CHROMATIC, what they follow */
        low = half_bass(h);
    else
        guide(h, &ghost, &low);
    if (h == 0u && plat_ms() < ui.msg_until) {   /* a message: on the top line */
        x = T(6, ly, &FONT_XS, ui.msg[0], C_WHITE);
        T(x + 8, ly, &FONT_XS, ui.msg[1], AIR_C);
    } else {
        x = T(6, ly, &FONT_XS, MODE_NAME[mode], half_col(h));
        if (ui.chord[h][0] && (lit || held[h]))
            T(x + 8, ly, &FONT_XS, ui.chord[h], C_WHITE);
        snd_name(h, t);
        if (set.oct[h]) {
            char o[8];
            num_text(set.oct[h], o, 1);
            Tr(234 - text_w(&FONT_XS, t) - 8, ly, &FONT_XS, o, LAB_LABEL);
        }
        Tr(234, ly, &FONT_XS, t, LAB_LABEL);
    }
    draw_octave(ky, kh, lit, ghost, out, root, low, half_col(h), half_dark(h));
}
static void draw_knobs(int32_t y)        /* the four knobs, small, at the right; your key and the tempo at the left */
{
    uint32_t h = ui.h, m = set.mode[h], k;
    char t[24], b[8];
    note_name(set.root, t);
    text_cat(t, " ");
    text_cat(t, SCALE_NAME[set.scale]);
    T(6, y + 3, &FONT_XS, t, AIR_C);
    num_text((int32_t)tempo, b, 0);
    T(6 + text_w(&FONT_XS, t) + 8, y + 3, &FONT_XS, b, LAB_LABEL);
    for (k = 0; k < 4u; k++) {
        int32_t cx = 158 + (int32_t)k * 22, cy = y + 9, n = KNOBS[m].n[k] > 1u ? KNOBS[m].n[k] - 1 : 1;
        float f = (float)set.par[h][m][k] / (float)n, a = (-135.0f + 270.0f * f) * 0.0174533f;   /* from straight up */
        dial_ring(cx, cy, 7, BLK_IN);
        cv_line(cx, cy - oy, cx + (int32_t)(6.0f * fm_sinf(a)), cy - oy - (int32_t)(6.0f * fm_cosf(a)), half_col(h));
    }
}
static void draw_slots(int32_t y, const char *const nm[4], char val[4][16], uint16_t col)
{
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        int32_t x = 2 + (int32_t)k * 59;
        R(x, y, 57, 31, ES_INK);
        if (nm[k] && nm[k][0]) {
            Tc(x, 57, y + 3, &FONT_XS, nm[k], col);
            Tc(x, 57, y + 17, &FONT_XS, val[k], C_WHITE);
        }
    }
}
static void draw_map(int32_t y)          /* the keyboard as the FM-1 has it: blue the left half, red the right, the
                                          * sequences orange (lit: one has notes; white: playing) */
{
    static const uint8_t BW[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};   /* the black keys, after white key... */
    static const uint8_t WK2[16] = PLAT_WHITE_KEYS, BK2[11] = PLAT_BLACK_KEYS;
    const int32_t kw = 13, x0 = 16;
    uint32_t i;
    for (i = 0; i < 11u; i++) {
        uint32_t k = BK2[i];
        uint16_t c = k < 12u ? WATER_C : k < 24u ? FIRE_C : SEQ_C;
        if (k >= K_SEQ0)
            c = sq_state[k - K_SEQ0] == SQ_PLAY ? KEY_W : sq_state[k - K_SEQ0] == SQ_EMPTY ? ES_PURPLE : SEQ_C;
        R(x0 + (int32_t)(BW[i] + 1u) * kw - 5, y, 10, 7, c);
    }
    for (i = 0; i < 16u; i++) {
        uint32_t k = WK2[i];
        uint16_t c = k < 12u ? WATER_C : k < 24u ? FIRE_C : SEQ_C;
        if (k >= K_SEQ0)
            c = sq_state[k - K_SEQ0] == SQ_PLAY ? KEY_W : sq_state[k - K_SEQ0] == SQ_EMPTY ? ES_PURPLE : SEQ_C;
        R(x0 + (int32_t)i * kw + 1, y + 10, 11, 7, c);
    }
}
static void draw_play(void)
{
    uint32_t k, h = ui.h, m = set.mode[h];
    const char *nm[4];
    char val[4][16];
    draw_half(0, 2, 15, 60);
    R(0, 77, 240, 1, ES_INK);
    draw_half(1, 80, 93, 58);
    draw_knobs(155);
    for (k = 0; k < 4u; k++) {
        nm[k] = KNOBS[m].name[k];
        knob_value(h, k, val[k]);
    }
    draw_slots(176, nm, val, half_col(h));
    draw_map(216);
}
static void draw_scale(void)
{
    char t[24];
    uint32_t i, picks = ui.picks;
    T(6, 4, &FONT_XS, "YOUR SCALE", SEQ_T);
    Tr(234, 4, &FONT_XS, picks ? "HOME: PLAY" : "PLAY A FEW NOTES", LAB_LABEL);
    note_name(set.root, t);
    text_cat(t, " ");
    text_cat(t, SCALE_NAME[set.scale]);
    Tc(0, 240, 22, &FONT_M, t, C_WHITE);
    draw_octave(56, 56, picks, 0, ~scale_mask() & 0xFFFu, set.root, -1, FIRE_C, FIRE_C);
    for (i = 0; i < 4u && i < ui.sc_n; i++) {
        uint32_t e = ui.sc_list[(ui.sc_sel / 4u) * 4u + i];
        int32_t y = 120 + (int32_t)i * 13;
        int sel = (ui.sc_sel / 4u) * 4u + i == ui.sc_sel;
        note_name(e >> 4, t);
        text_cat(t, " ");
        text_cat(t, SCALE_NAME[e & 15u]);
        if (sel)
            R(4, y - 1, 232, 13, ES_INK);
        T(10, y, &FONT_XS, t, sel ? C_WHITE : LAB_LABEL);
    }
    {
        static const char *const NM[4] = {"MATCHES", "ROOT", "SCALE", ""};
        char val[4][16];
        num_text(ui.sc_n ? ui.sc_sel + 1 : 0, val[0], 0);
        text_cat(val[0], ui.sc_n ? " OF 8" : "");
        note_name(set.root, val[1]);
        str_set(val[2], SCALE_NAME[set.scale], 16);
        val[3][0] = 0;
        draw_slots(176, NM, val, SEQ_T);
    }
    draw_map(216);
}
static void draw_sound(void)
{
    uint32_t p;
    char t[16];
    T(6, 4, &FONT_XS, "SOUNDS", SEQ_T);
    Tr(234, 4, &FONT_XS, "TOUCH A PART, OR SELECT", LAB_LABEL);
    for (p = 0; p <= NPARTS; p++) {
        int32_t y = 20 + (int32_t)p * 25;
        if (p == NPARTS) {               /* the metronome */
            if (ui.part == NPARTS)
                R(4, y - 3, 232, 24, ES_INK);
            T(10, y + 3, &FONT_XS, "CLICK", AIR_C);
            T(70, y + 1, &FONT_B, set.metro ? "ON" : "OFF", C_WHITE);
            num_text(set.click_vol, t, 0);
            Tr(200, y + 3, &FONT_XS, t, LAB_LABEL);
            continue;
        }
        uint16_t c = p < 2u ? half_col(p) : SEQ_T;
        if (p == ui.part)
            R(4, y - 3, 232, 24, ES_INK);
        part_name(p, t);
        T(10, y + 3, &FONT_XS, t, c);
        snd_name(p, t);
        T(70, y + 1, &FONT_B, t, C_WHITE);
        num_text(set.vol[p], t, 0);
        Tr(200, y + 3, &FONT_XS, t, LAB_LABEL);
        num_text(set.pan[p], t, set.pan[p] != 0);
        Tr(230, y + 3, &FONT_XS, set.pan[p] ? t : "C", LAB_LABEL);
    }
    {
        static const char *const NM[4] = {"SOUND", "VOLUME", "PAN", ""}, *const NC[4] = {"", "VOLUME", "", ""};
        char val[4][16];
        if (ui.part == NPARTS) {
            val[0][0] = val[2][0] = val[3][0] = 0;
            num_text(set.click_vol, val[1], 0);
            draw_slots(176, NC, val, SEQ_T);
            draw_map(216);
            return;
        }
        snd_name(ui.part, val[0]);
        num_text(set.vol[ui.part % NPARTS], val[1], 0);
        num_text(set.pan[ui.part % NPARTS], val[2], set.pan[ui.part % NPARTS] != 0);
        val[3][0] = 0;
        draw_slots(176, NM, val, SEQ_T);
    }
    draw_map(216);
}
static void draw_seq(void)               /* the sequences, seen: each a little piano roll, its bars, the playhead */
{
    static const char *const ST[7] = {"EMPTY", "ARMED: PLAY", "RECORDING", "STOPPED", "PLAYING", "WAITING", "OVERDUB"};
    static const char *const QN[3] = {"Q OFF", "Q 1/16", "Q 1/8"};
    uint32_t k, i;
    char t[16];
    T(6, 4, &FONT_XS, "SEQUENCES", SEQ_T);
    Tr(234, 4, &FONT_XS, QN[set.quant % 3u], LAB_LABEL);
    for (k = 0; k < 3u; k++) {
        const seq_t *q = &SQ.q[k];
        int32_t y = 18 + (int32_t)k * 52, rx = 8, rw = 224, ry = y + 15, rh = 30;
        uint32_t st = sq_state[k], n = q->n, lo = 127, hi = 0, len;
        float pos = sq_pos[k];
        if (k == ui.sq)
            R(2, y - 2, 236, 50, ES_INK);
        str_set(t, "SEQ ", 16);
        num_text((int32_t)k + 1, t + 4, 0);
        T(8, y, &FONT_XS, t, SEQ_T);
        T(52, y, &FONT_XS, st == SQ_PLAY && sq_mute[k] ? "SILENT" : st == SQ_PLAY && ui.latch[k] ? "LATCHED" : ST[st % 7u], C_WHITE);
        if (q->n && q->layers) {
            char l[12] = "+";
            num_text(q->layers, l + 1, 0);
            T(52 + text_w(&FONT_XS, ST[st % 7u]) + 50, y, &FONT_XS, l, LAB_LABEL);
        }
        snd_name(P_SEQ1 + k, t);
        Tr(232, y, &FONT_XS, t, LAB_LABEL);
        if (n) {                         /* its length: bars (recording: so far) */
            char b[12];
            uint32_t bars = st == SQ_REC ? (uint32_t)pos / (4u * PPQ) + 1u : (uint32_t)(q->bars - q->start);
            num_text((int32_t)bars, b, 0);
            text_cat(b, bars == 1u ? " BAR" : " BARS");
            Tr(232 - text_w(&FONT_XS, t) - 10, y, &FONT_XS, b, LAB_LABEL);
        }
        R(rx, ry, rw, rh, BG == ES_INK ? ES_SLATE : ES_PURPLE);
        if (!n) {
            Tc(rx, rw, ry + 9, &FONT_XS, st == SQ_ARMED ? "PLAY: IT RECORDS" : "TAP REC, THEN ITS KEY", LAB_LABEL);
            continue;
        }
        len = st == SQ_REC ? ((uint32_t)pos / (4u * PPQ) + 1u) * 4u * PPQ : (q->bars - q->start) * 4u * PPQ;
        for (i = 0; i < n && i < SEQ_MAX; i++) {
            lo = q->e[i].p < lo ? q->e[i].p : lo;
            hi = q->e[i].p > hi ? q->e[i].p : hi;
        }
        if (hi - lo < 11u) {             /* at least an octave tall */
            uint32_t mid = (lo + hi) / 2u;
            lo = mid > 6u ? mid - 6u : 0u;
            hi = lo + 12u;
        }
        for (i = 1; i < len / (4u * PPQ); i++)   /* the bar lines */
            R(rx + (int32_t)((uint32_t)rw * i * 4u * PPQ / len), ry, 1, rh, ES_SLATE == BG ? ES_INK : ES_SLATE);
        for (i = 0; i < n && i < SEQ_MAX; i++) {
            uint32_t s0 = q->e[i].s, d = q->e[i].d;
            int32_t x, w, ny;
            if (st != SQ_REC) {          /* trimmed off (K1, K4), for now */
                if (s0 < q->start * 4u * PPQ || s0 >= q->bars * 4u * PPQ)
                    continue;
                s0 -= q->start * 4u * PPQ;
            } else if (s0 >= len)
                continue;
            if ((st == SQ_REC || st == SQ_ODUB) && sq_open[i])  /* recording: a note still held, to now */
                d = (uint32_t)pos > s0 ? (uint32_t)pos - s0 : 12u;
            x = rx + (int32_t)((uint64_t)rw * s0 / len);
            w = (int32_t)((uint64_t)rw * d / len);
            w = w < 2 ? 2 : w;
            if (x + w > rx + rw)
                w = rx + rw - x;
            ny = ry + rh - 3 - (int32_t)((uint32_t)(rh - 4) * (q->e[i].p - lo) / (hi - lo));
            R(x, ny, w, 3, AIR_C);
        }
        if ((st == SQ_PLAY && !sq_mute[k]) || st == SQ_REC || st == SQ_ODUB) {   /* the playhead: heard ones */
            int32_t px = rx + (int32_t)((float)rw * fm_minf(pos / (float)len, 0.999f));
            R(px, ry, 2, rh, FIRE_C);
        }
    }
    {
        static const char *const NM[4] = {"", "STOP", "PLAYS", "LENGTH"};
        char val[4][16];
        uint32_t q = ui.sq % 3u;
        val[0][0] = 0;
        str_set(val[1], set.q_stop[q] ? "AT END" : "NOW", 16);
        str_set(val[2], set.once[q] ? "ONCE" : "LOOP", 16);
        {                                /* the song's length (every track's) */
            uint32_t j, L = 0;
            for (j = 0; j < 3u; j++)
                if (SQ.q[j].n && sq_state[j] != SQ_EMPTY && SQ.q[j].bars > L)
                    L = SQ.q[j].bars;
            if (L) {
                num_text((int32_t)L, val[3], 0);
                text_cat(val[3], L == 1u ? " BAR" : " BARS");
            } else
                str_set(val[3], "-", 16);
        }
        draw_slots(176, NM, val, SEQ_T);
    }
    draw_map(216);
}
static void draw_screen(void)
{
    uint32_t band;
    for (band = 0; band < 2u; band++) {
        oy = (int32_t)band * 120;
        cv_begin(240, 120, BG);
        if (ui.screen == SCR_SCALE)
            draw_scale();
        else if (ui.screen == SCR_SOUND)
            draw_sound();
        else if (ui.screen == SCR_SEQ)
            draw_seq();
        else
            draw_play();
        cv_blit(0, (uint32_t)oy);
    }
}

/* ================================================================= lights === */
static void lights(void)                 /* buttons with a job lit, dim while held (EDIT: the beat); sequences dark
                                          * empty, lit with notes, dim armed, pulsing playing; the halves' keys dim,
                                          * the bass the only bright one (a note half: the other half's), off a key
                                          * NOTES won't play */
{
    uint32_t b, bd, kb = 0, kd = 0, km = 0, k, beat = m_ph < SR * 0.15f;
    uint32_t used = ((1u << NB) - 1u) & ~(1u << B_ARP | 1u << B_ENV | 1u << B_LFO | 1u << B_FX | 1u << B_PLAY | 1u << B_REC);   /* no job yet: dark */
    uint32_t held = ui.btn & used;
    b = used & ~held;
    bd = held;
    if (heard(0) || heard(1) || heard(2) || ((btn_now >> B_PLAY) & 1u))   /* PLAY: lit while one is heard */
        b |= 1u << B_PLAY;
    if (ui.rec_arm || sq_rec >= 0 || ((btn_now >> B_REC) & 1u))   /* REC: on or recording, lit */
        b |= 1u << B_REC;
    if (!(held >> B_EDIT & 1u)) {       /* EDIT: the beat; the metronome off: flashing on, on: flashing off */
        int lit = set.metro ? !beat : beat;
        b &= ~(1u << B_EDIT);
        if (lit)
            b |= 1u << B_EDIT;
        else if (!set.metro)
            bd |= 1u << B_EDIT;
    }
    for (k = 0; k < 3u; k++) {
        /* empty: bright; a sequence on it: fading in and out, once a bar; playing: bright, dark at the top of each
         * of its bars; armed or recording: a fast blink */
        uint32_t bit = 1u << (K_SEQ0 + k), st = sq_state[k];
        if (st == SQ_EMPTY)
            kb |= bit;
        else if (st == SQ_ARMED || st == SQ_REC || st == SQ_ODUB) {
            if ((plat_ms() / 110u) & 1u)
                kb |= bit;
        } else if (st == SQ_PLAY && !sq_mute[k]) {
            if ((uint32_t)sq_pos[k] % (4u * PPQ) >= 18u)
                kb |= bit;
        } else if (st == SQ_WAIT) {
            if ((plat_ms() / 220u) & 1u)
                kb |= bit;
            else
                km |= bit;
        } else {                         /* the fade: the bar's way through, up then down, on the four levels */
            float f = ((float)(m_beat % 4u) + m_ph / (SR * 60.0f / (float)tempo)) / 4.0f, tri = f < 0.5f ? 2.0f * f : 2.0f - 2.0f * f;
            if (tri > 0.66f)
                kb |= bit;
            else if (tri > 0.33f)
                km |= bit;
            else
                kd |= bit;
        }
    }
    {
        int32_t bass[2] = {-1, -1};
        uint32_t h, i;
        for (h = 0; h < 2u; h++)         /* a chord half's bass (the note modes light the other half's too) */
            bass[h] = set.mode[h] < M_SCALE ? half_bass(h) : -1;
        (void)i;
        uint32_t chord[2] = {0, 0};      /* each half's chord: the keys held, and what's sounding */
        for (k = 0; k < 24u; k++)
            if (ui.keys >> k & 1u)
                chord[k / 12u] |= ui.kpcs[k];
        for (h = 0; h < 2u; h++)
            for (i = 0; i < 12u; i++)
                chord[h] |= (snd_pc[h][i] ? 1u : 0u) << i;
        uint32_t gp[2] = {0, 0};
        int32_t gb[2] = {-1, -1};
        for (h = 0; h < 2u; h++)         /* what each note half follows */
            if (set.mode[h] >= M_SCALE)
                guide(h, &gp[h], &gb[h]);
        (void)chord;
        (void)bass;
        for (k = 0; k < 24u; k++) {      /* as SEED's note keys: a note half follows the other half's chord: its
                                          * bass bright, its other notes half, your scale dim; a chord half: the
                                          * keys playing bright */
            uint32_t mode = set.mode[k / 12u], pc = (uint32_t)(53 + k) % 12u, bit = 1u << k;
            h = k / 12u;
            if (ui.keys & bit)
                kb |= bit;
            else if (mode >= M_SCALE) {
                if ((int32_t)pc == gb[h])
                    kb |= bit;
                else if (gp[h] >> pc & 1u)
                    km |= bit;
                else if (mode == M_CHROM || in_scale(pc))
                    kd |= bit;
            } else
                kd |= bit;
        }
    }
    plat_lights(b, kb, bd & ~b, kd & ~kb & ~km, 1);
    plat_lights_mid(0, km & ~kb);
}

/* ================================================================== frame === */
#ifndef PLAT_HOST
static uint8_t splash_done;
#endif
static void draw_splash(void)
{
    lcd_fill(0, 0, 240, 240, ES_INK);
    cv_begin(240, 120, ES_INK);
    oy = 0;
    Tc(0, 240, 30, &FONT_L, "SEED 2", EARTH_C);
    Tc(0, 240, 70, &FONT_B, "A SPLIT KEYBOARD", AIR_C);
    Tc(0, 240, 90, &FONT_B, "FOR FM-1", AIR_C);
    cv_blit(0, 60);
}
void app_init(void)
{
    pal[0] = RGB(0x42, 0x4C, 0x60);
    pal[1] = RGB(0x57, 0x55, 0x6F);
    pal[2] = RGB(0xA9, 0xA9, 0xB4);
    pal[3] = RGB(0xAD, 0xCF, 0xDE);
    pal[4] = RGB(0xFF, 0xFF, 0xFF);
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || !settings_ok())
        settings_defaults();
    tempo = set.bpm;
    seqs_load();
}
void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.boot_at = plat_ms();
    ui.screen = SCR_SCALE;
    ui.redraw = 1;
}
static int clock_ext(void) { return set.clk_in && clk_seen && clock_smp - clk_seen < 22050u; }
void app_frame(void)
{
    static uint32_t seen, at;
    uint32_t now = plat_ms();
    input();
    lights();
    ann_tick(now);
    if (clock_ext() && clk_avg) {
        uint32_t b = (uint32_t)(SR * 60.0f * 16.0f / (24.0f * (float)clk_avg) + 0.5f);
        if (b >= 30u && b <= 300u && b != tempo) {
            tempo = b;
            ui.redraw = 1;
        }
    } else if (tempo != set.bpm && !clock_ext())
        tempo = set.bpm;
    if (seen != snd_ver && now - at >= 30u) {
        seen = snd_ver;
        at = now;
        ui.redraw = 1;
    }
    {                                    /* the song: nothing held, latched or recording, none heard: it stops */
        static uint32_t idle_at;
        uint32_t k, run = 0, busy = sq_rec >= 0 || ui.rec_arm || (ui.keys >> K_SEQ0 & 7u);
        for (k = 0; k < 3u; k++) {
            run |= sq_state[k] == SQ_PLAY || sq_state[k] == SQ_WAIT;
            busy |= ui.latch[k] || heard(k) || sq_end[k];
        }
        if (run && !busy) {
            if (!idle_at)
                idle_at = now ? now : 1u;
            else if (now - idle_at > 40u) {
                for (k = 0; k < 3u; k++)
                    seq_cmd(C_SEQHALT, k);
                idle_at = 0;
            }
        } else
            idle_at = 0;
    }
    if (ui.screen == SCR_SEQ) {
        static uint32_t sat;
        uint32_t k, mov = 0;
        for (k = 0; k < 3u; k++)
            mov |= sq_state[k] == SQ_PLAY || sq_state[k] == SQ_REC || sq_state[k] == SQ_ODUB;
        if (mov && now - sat >= 60u) {
            sat = now;
            ui.redraw = 1;
        }

    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
#ifndef PLAT_HOST
    if (now - ui.boot_at < 2200u) {
        if (!splash_done) {
            splash_done = 1;
            draw_splash();
        }
        return;
    }
#endif
    if (ui.redraw) {
        ui.redraw = 0;
        draw_screen();
    }
}

#ifdef PLAT_HOST
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a, (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "splash")) {
        draw_splash();
        return 1;
    }
    return 0;
}
int app_expect(const char *what, int *got)
{
    uint32_t i;
    if (!strcmp(what, "voices")) {
        *got = 0;
        for (i = 0; i < NVOICES; i++)
            *got += vo[i].stage == 1 || vo[i].stage == 2;
    } else if (!strcmp(what, "players")) {
        *got = 0;
        for (i = 0; i < NPL; i++)
            *got += ply[i].on;
    } else if (!strcmp(what, "screen"))
        *got = ui.screen;
    else if (!strcmp(what, "root"))
        *got = set.root;
    else if (!strcmp(what, "scale"))
        *got = set.scale;
    else if (!strcmp(what, "bpm"))
        *got = (int)tempo;
    else if (!strcmp(what, "half"))
        *got = ui.h;
    else if (!strncmp(what, "sqend", 5))
        *got = sq_end[atoi(what + 5) % 3] | ui.latch[atoi(what + 5) % 3] << 4;
    else if (!strncmp(what, "sqmute", 6))
        *got = sq_mute[atoi(what + 6) % 3];
    else if (!strncmp(what, "sqstart", 7))
        *got = SQ.q[atoi(what + 7) % 3].start;
    else if (!strcmp(what, "guide"))
        *got = seq_guide();
    else if (!strcmp(what, "sqsync01")) {   /* SEQ 1 and SEQ 2 on the same bar lines: 0 (ticks off them) */
        int d = ((int)sq_pos[1] - (int)sq_pos[0]) % (int)(4u * PPQ);
        d = d < 0 ? d + (int)(4u * PPQ) : d;
        *got = d < (int)(2u * PPQ) ? d : (int)(4u * PPQ) - d;
    } else if (!strncmp(what, "sqlayers", 8))
        *got = SQ.q[atoi(what + 8) % 3].layers;
    else if (!strcmp(what, "quant"))
        *got = set.quant;
    else if (!strncmp(what, "full", 4))
        *got = ui.full[atoi(what + 4) % 3];
    else if (!strcmp(what, "metro"))
        *got = set.metro;
    else if (!strcmp(what, "clickvol"))
        *got = set.click_vol;
    else if (!strcmp(what, "beat"))
        *got = (int)m_beat;
    else if (!strcmp(what, "picks"))
        *got = ui.picks;
    else if (!strcmp(what, "midi_ch"))
        *got = ch_last;
    else if (!strncmp(what, "mode", 4))
        *got = set.mode[atoi(what + 4) % 2];
    else if (!strncmp(what, "oct", 3))
        *got = set.oct[atoi(what + 3) % 2];
    else if (!strncmp(what, "sqstate", 7))
        *got = sq_state[atoi(what + 7) % 3];
    else if (!strncmp(what, "sqn", 3))
        *got = SQ.q[atoi(what + 3) % 3].n;
    else if (!strncmp(what, "sqbars", 6))
        *got = SQ.q[atoi(what + 6) % 3].bars;
    else if (!strncmp(what, "snd", 3))
        *got = set.snd[atoi(what + 3) % NPARTS];
    else if (!strncmp(what, "pc", 2)) {  /* pcN_P: part N sounds pitch class P */
        int n = atoi(what + 2) % NPARTS;
        const char *u = what + 3;
        while (*u && *u != '_')
            u++;
        *got = *u ? snd_pc[n][atoi(u + 1) % 12] : 0;
    } else if (!strncmp(what, "par", 3)) {   /* parHK: half H's knob K, its mode's */
        int h = (what[3] - '0') % 2, k = (what[4] - '0') % 4;
        *got = set.par[h][set.mode[h]][k];
    } else
        return 0;
    return 1;
}
#endif

int seed_ble_on(void)
{
    settings_t s;
    if (plat_store_load(OBJ_SETTINGS, &s, sizeof s) != (int)sizeof s || s.magic != SET_MAGIC)
        return 1;
    return s.ble != 0;
}
