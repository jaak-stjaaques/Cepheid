/* SPDX-License-Identifier: GPL-3.0-only */
/* CEPHEID's sound: pulsar synthesis. Everything here runs in the audio interrupt (or is set up for it by the main loop).
 *
 *   A PULSAR       a short blip (the PULSARET: a few waves of a SHAPE inside a WINDOW) and then silence, again and
 *                  again. How often it comes is the PULSE rate; the waves inside it run at the FORMANT.
 *   PULSE          the rate, from the key's own pitch (TONE: the blips blur into a note) down by up to 11 octaves
 *                  (RHYTHM: you hear every blip). The FORMANT stays with the key, so the blips keep their colour
 *                  whatever the rate: at RHYTHM they are little pitched clicks, at TONE a vowel-like timbre.
 *   FORMANT        the waves' pitch inside the blip, up to 5 octaves over the key: the higher, the shorter the blip
 *                  and the brighter the sound. CYCLES: how many waves a blip holds. SWEEP: they glide up or down
 *                  inside each blip (a chirp).
 *   MASK           some blips left out, by a pattern or by chance; GHOST lets them through softly instead.
 *   DRIFT          each blip a little early or late, its formant a little off: the star is never quite even.
 *   SPREAD         each blip somewhere else between left and right.
 *   THE VOICES     four (POLY), each pulsing at its own note's rate: a chord at RHYTHM is a polyrhythm. Or one (MONO),
 *                  with GLIDE.
 *   HOLD / DIVE    (SEL) HOLD keeps the notes sounding; DIVE (SEL held) slows every pulse down by five octaves, and
 *                  lets it come back when you let go.
 *   THE EFFECTS    in series, after the voices: a RESONATOR bank (four tuned resonators the blips strike), a DELAY
 *                  locked to the pulse (its echoes land a fraction of a pulse later, in the silences), a SPRING reverb
 *                  (two springs, the drip of their dispersion).
 *   THE LIMITER    last: a DC blocker and a smooth peak limiter; below it the sound is never bent.
 *
 * Every number is an integer (no FPU): pitches in 1/256 semitone (Q8), levels Q15 (32768 = 1.0). The control rate is a
 * block of 16 frames; the voices run at the full 44.1 kHz, the springs at half of it. */
#include "cepheid_tables.h"

#define SUB 16u
#define Q15 32767
#define NVOI 4u                                 /* the voices */
#define NRES 4u                                 /* the resonators */
#define DLY_N 65536u                            /* the delay: 1.49 s */
#define SPR_N 2048u                             /* each spring: 93 ms at 22.05 kHz */
#define LIM_T 14000                             /* the limiter turns down what goes over this */
#define LIM_CEIL 16000                          /* and nothing goes over this */
#define RES_GAIN 8u                             /* the resonators' gain over sqrt(1 - r) */
#define NAP 12u                                 /* each spring's allpasses (the drip) */

#ifdef DINGHY_HOST
#define POOL
#else
#define POOL __attribute__((section(".pool")))
#endif

static inline int32_t sinq(uint32_t ph)         /* 2^32 a cycle -> -32767..32767 */
{
    uint32_t i = ph >> 22, f = (ph >> 6) & 0xFFFFu;
    int32_t a = sine1k[i], b = sine1k[i + 1u];
    return a + (((b - a) * (int32_t)f) >> 16);
}
static inline int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t mul15(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 15); }
static inline int32_t softq(int32_t v)          /* tanh-like, Q15 in (+-4.0 = +-131072) -> Q15 out (+-32767) */
{
    v = clampi(v, -131072, 131071) + 131072;
    uint32_t i = (uint32_t)v >> 8, f = (uint32_t)v & 255u;
    int32_t a = soft_tab[i], b = soft_tab[i + 1u];
    return a + (((b - a) * (int32_t)f) >> 8);
}
static uint32_t rnd_next(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return *s >> 16; }   /* 0..65535 */
static uint32_t isqrt_u32(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}

static uint32_t pitch_inc(int32_t p)            /* a pitch (Q8 semitones) -> the phase step a 44.1 kHz frame */
{
    p = clampi(p, 0, 135 * 256);
    uint32_t oct = (uint32_t)p / 3072u, r = (uint32_t)p - oct * 3072u, i = r >> 2, f = r & 3u;
    uint32_t a = exp2_q30[i], ratio = a + (((exp2_q30[i + 1u] - a) * f) >> 2);
    return (uint32_t)(((uint64_t)INC_NOTE0 * ratio) >> 30) << oct;
}
static uint32_t pitch_inc_any(int32_t p)        /* the same, also far under MIDI note 0 (a blip every few seconds) */
{
    uint32_t sh = 0;
    while (p < 0 && sh < 15u) { p += 3072; sh++; }
    uint32_t inc = pitch_inc(p) >> sh;
    return inc ? inc : 1u;
}
static uint32_t pitch_hz_q8(int32_t p)          /* a pitch -> Hz (Q8) */
{
    p = clampi(p, 0, 127 * 256 + 255);
    uint32_t n = (uint32_t)p >> 8, f = (uint32_t)p & 255u;
    return (uint32_t)(((uint64_t)hz_q8[n] * exp2_q30[f >> 2]) >> 30);
}
static int32_t lpk_at(int32_t p)                /* a cutoff (Q8 pitch) -> a one-pole low-pass's coefficient (Q16) */
{
    p = clampi(p, 0, 136 * 256 - 1);
    uint32_t i = (uint32_t)p >> 6, f = (uint32_t)p & 63u;
    int32_t a = (int32_t)lp_k[i], b = (int32_t)lp_k[i + 1u];
    return a + (((b - a) * (int32_t)f) >> 6);
}

/* ============================================================================ the main loop's settings (published) */
enum { SH_SINE, SH_TRIANGLE, SH_SAW, SH_SQUARE, SH_TWIN, SH_BELL, SH_NOISE, SHAPES };
static const char *const shape_names[SHAPES] = {"SINE", "TRIANGLE", "SAW", "SQUARE", "TWIN", "BELL", "NOISE"};
enum { WN_BOX, WN_HANN, WN_GAUSS, WN_PLUCK, WN_SWELL, WN_PLATEAU, WINDOWS };
static const char *const window_names[WINDOWS] = {"BOX", "HANN", "GAUSS", "PLUCK", "SWELL", "PLATEAU"};

/* MASK: which blips are left out. A pattern (a bit a blip, 1: it sounds) over LEN blips, or a chance (/256) that a
 * blip is left out. The count starts again with every new note. */
typedef struct { uint8_t len, bits, chance; } mask_t;
enum { MK_OFF, MK_1IN2, MK_2IN3, MK_1IN3, MK_3IN4, MK_BURST, MK_E58, MK_E38, MK_R25, MK_R50, MK_R75, MK_DUST, MASKS };
static const char *const mask_names[MASKS] = {"OFF", "1 IN 2", "2 IN 3", "1 IN 3", "3 IN 4", "BURST", "5 IN 8", "3 IN 8",
                                              "CHANCE 25%", "CHANCE 50%", "CHANCE 75%", "DUST"};
static const mask_t masks[MASKS] = {
    {1, 1, 0}, {2, 0x1, 0}, {3, 0x3, 0}, {3, 0x1, 0}, {4, 0x7, 0}, {8, 0x0F, 0},
    {8, 0x6D, 0},                               /* x.xx.xx. (Euclid 5 in 8) */
    {8, 0x49, 0},                               /* x..x..x. (Euclid 3 in 8) */
    {1, 1, 64}, {1, 1, 128}, {1, 1, 192}, {1, 1, 236},
};

/* the RESONATOR's chords: four notes, in semitones (Q8) over the note played, or (KEY) on the key's own notes */
enum { RC_OCTAVES, RC_FIFTHS, RC_HARMONICS, RC_BELL, RC_GLASS, RC_KEY_CHORD, RC_KEY_DRONE, CHORDS };
static const char *const chord_names[CHORDS] = {"OCTAVES", "FIFTHS", "HARMONICS", "BELL", "GLASS", "KEY CHORD", "KEY DRONE"};
static const int16_t chord_q8[CHORDS][NRES] = {
    {-3072, 0, 3072, 6144},
    {0, 1792, 3072, 4864},
    {0, 3072, 4869, 6144},                      /* 1, 2, 3, 4 times the note */
    {0, 4498, 7473, 9694},                      /* 1, 2.76, 5.40, 8.93: a bell's partials */
    {0, 3730, 6413, 8384},                      /* 1, 2.32, 4.25, 6.63: glass, inharmonic */
    {0}, {0},                                   /* (the KEY ones: res_key_q8[], from the main loop) */
};

enum { LT_FORMANT, LT_PULSE, LT_PITCH, LT_DELAY, LFO_TARGETS };
static const char *const lfo_target_names[LFO_TARGETS] = {"FORMANT", "PULSE", "PITCH", "DELAY"};
enum { LS_SINE, LS_TRIANGLE, LS_SQUARE, LS_RANDOM, LFO_SHAPES };
static const char *const lfo_shape_names[LFO_SHAPES] = {"SINE", "TRIANGLE", "SQUARE", "RANDOM"};

/* the delay's times: in pulses of the newest note (a pulse longer than the buffer: halved until it fits) */
#define DLY_TIMES 9u
static const uint16_t dly_ratio_q8[DLY_TIMES] = {64, 85, 128, 171, 192, 256, 384, 512, 768};
static const char *const dly_time_names[DLY_TIMES] = {"1/4 PULSE", "1/3 PULSE", "1/2 PULSE", "2/3 PULSE", "3/4 PULSE",
                                                      "1 PULSE", "1.5 PULSES", "2 PULSES", "3 PULSES"};

static volatile int32_t pulse_oct_q8;           /* PULSE: octaves under the key (Q8): 0 TONE .. 11 x 256 */
static volatile int32_t formant_q8 = 12 * 256;  /* FORMANT: semitones over the note (Q8) */
static volatile uint32_t shape, window = WN_HANN, cycles = 1;
static volatile int32_t sweep_q15;              /* SWEEP: -Q15 (the waves fall to 1/4) .. +Q15 (they rise to 3x) */
static volatile uint32_t mask_mode;
static volatile int32_t ghost_q15, drift_q15, spread_q15;
static volatile uint32_t mono;
static volatile int32_t glide_k = 65536;        /* MONO's GLIDE: the share of the way a block (Q16; 65536: at once) */
static volatile int32_t atk_step = 4000, dec_fall = 32000, sus_q15 = Q15, rel_fall = 32000;
static volatile int32_t voice_lvl = 13000;
static volatile uint32_t res_chord;
static volatile int32_t res_key_q8[NRES] = {48 * 256, 52 * 256, 55 * 256, 60 * 256};
static volatile uint32_t res_ring_ix = 50;      /* the ring's time (time_ms[]) */
static volatile int32_t res_bright_k = 30000, res_mix_q15;
static volatile uint32_t dly_time = 2;
static volatile int32_t dly_fb_q15, dly_tone_k = 40000, dly_mix_q15;
static volatile int32_t spr_len = 900, spr_fb_q15 = 20000, spr_ap_q15 = 18000, spr_mix_q15;
static volatile uint32_t lfo_inc, lfo_on_now;
static volatile int32_t lfo_depth_q15, lfo_target, lfo_shape;
static volatile int32_t level_q15 = 24000;
static volatile uint32_t fx_bpm = 120;
static volatile uint32_t hold_on, dive_on;

/* for the screen */
static volatile int32_t note_pub = -1;          /* the newest note's pitch (-1: silent) */
static volatile uint32_t rate_inc_pub, formant_inc_pub;   /* its pulse rate and its formant, as phase steps */
static volatile uint32_t pulse_ph_pub;          /* where it is in its pulse */
static volatile uint32_t pulse_hist_pub;        /* its last blips, a bit each (1: it sounded), the newest in bit 0 */
static volatile uint32_t pulse_count_pub;
static volatile int32_t blip_pub;               /* a blip just sounded: Q15, falling */
static volatile int32_t voice_pub[NVOI] = {-1, -1, -1, -1}, voice_lev_pub[NVOI], voice_pan_pub[NVOI];
static volatile int32_t res_pitch_pub[NRES], res_lev_pub[NRES];
static volatile uint32_t dly_len_pub;           /* the delay's time now, in samples */
static volatile int32_t dly_lev_pub, spr_lev_pub;
static volatile int32_t dive_pub;               /* DIVE now, octaves Q8 */
static volatile int32_t out_lev_pub, lim_pub = Q15;
static volatile uint32_t lfo_ph_pub;

/* ======================================================================================= the notes (queue) */
enum { EV_OFF, EV_ON, EV_ALL_OFF };
typedef struct { uint8_t type, note; int16_t pitch; } nev_t;   /* pitch Q8 (the scale already in it) */
#define NQ 64u
static nev_t nq[NQ];
static volatile uint32_t nq_w, nq_r;
static void ev_send(uint8_t type, uint8_t note, int32_t pitch)   /* (the main loop) */
{
    if (nq_w - nq_r >= NQ) return;
    nev_t e = {type, note, (int16_t)pitch};
    nq[nq_w % NQ] = e;
    nq_w++;
}
static void note_send(uint8_t on, uint8_t note, int32_t pitch, int32_t vel)   /* (on 2 = all off) */
{
    (void)vel;
    ev_send(on == 2u ? EV_ALL_OFF : on ? EV_ON : EV_OFF, note, pitch);
}

/* ============================================================================================== the voices */
typedef struct {
    uint32_t ph, inc_now;                       /* the pulse: its phase, its step now (DRIFT in it) */
    uint32_t q, qn, active;                     /* the pulsaret: its wave's phase, which wave, sounding or not */
    uint32_t pcount, hist, rnd;                 /* blips since the note began; the last ones; the dice */
    int32_t pitch, target;                      /* Q8 */
    int32_t env, amp;                           /* Q15 */
    int32_t plvl, pl, pr;                       /* this blip's level (GHOST) and its place (SPREAD) */
    int32_t ij, fj;                             /* this blip's DRIFT: the pulse's and the formant's (Q15 parts) */
    uint32_t age;
    uint8_t gate, held, note, stage;
} voice_t;
static voice_t vo[NVOI];
static uint32_t age_ctr;
static int32_t newest = -1;
static int32_t blip_flash;
static int32_t vshare = Q15;                    /* each voice's share of the level (Q15) */

static void voice_start(uint32_t i, uint8_t note, int32_t pitch, uint8_t legato)
{
    voice_t *v = &vo[i];
    v->note = note;
    v->target = clampi(pitch, 12 * 256, 120 * 256);
    if (!legato) {
        if (!mono || glide_k >= 65536 || !v->env) v->pitch = v->target;
        v->ph = 0xFFFFFFFFu;                    /* (the first blip at once) */
        v->pcount = 0;
        v->stage = 0;
        if (!v->rnd) v->rnd = 0x9E3779B9u * (i + 1u);
    }
    v->gate = 1;
    v->held = 0;
    v->age = ++age_ctr;
    newest = (int32_t)i;
}

/* ---- MONO: one voice, the newest key on top of the held ones */
static uint8_t stack[16], stack_n;
static int16_t stack_pitch[128];
static void stack_remove(uint8_t note)
{
    for (uint8_t i = 0; i < stack_n; i++)
        if (stack[i] == note) { for (uint8_t j = i; j + 1u < stack_n; j++) stack[j] = stack[j + 1u]; stack_n--; return; }
}

static void key_on(uint8_t note, int32_t pitch)
{
    note &= 127u;
    if (mono) {
        uint8_t legato = vo[0].gate && vo[0].env > 0;
        stack_remove(note);
        if (stack_n < 16u) stack[stack_n++] = note;
        stack_pitch[note] = (int16_t)pitch;
        voice_start(0, note, pitch, legato);
        return;
    }
    uint32_t pick = NVOI, oldest = ~0u;
    for (uint32_t i = 0; i < NVOI; i++)         /* the same note again: that voice */
        if ((vo[i].gate || vo[i].env) && vo[i].note == note) { pick = i; break; }
    if (pick == NVOI)
        for (uint32_t i = 0; i < NVOI; i++) if (!vo[i].gate && !vo[i].env) { pick = i; break; }
    if (pick == NVOI)                           /* none free: the oldest let go, else the oldest */
        for (uint32_t pass = 0; pass < 2u && pick == NVOI; pass++)
            for (uint32_t i = 0; i < NVOI; i++)
                if ((pass || !vo[i].gate) && vo[i].age < oldest) { oldest = vo[i].age; pick = i; }
    voice_start(pick, note, pitch, 0);
}

static void key_off(uint8_t note)
{
    note &= 127u;
    if (mono) {
        uint8_t was_top = stack_n && stack[stack_n - 1u] == note;
        stack_remove(note);
        if (!was_top) return;
        if (stack_n) { uint8_t n = stack[stack_n - 1u]; voice_start(0, n, stack_pitch[n], 1); return; }
        if (hold_on) vo[0].held = 1;
        vo[0].gate = 0;
        return;
    }
    for (uint32_t i = 0; i < NVOI; i++)
        if (vo[i].gate && vo[i].note == note) { if (hold_on) vo[i].held = 1; vo[i].gate = 0; }
}

static void keys_all_off(void)
{
    stack_n = 0;
    for (uint32_t i = 0; i < NVOI; i++) { vo[i].gate = 0; vo[i].held = 0; }
}

/* (the ARP and the SEQ call these) */
static void voice_on(uint8_t note, int32_t pitch, int32_t vel) { (void)vel; key_on(note, pitch); }
static void voice_off(uint8_t note) { key_off(note); }

/* ---- the ARP (in the ISR: on the clock's ticks while it runs, else on its own grid at the tempo) */
enum { AP_UP, AP_DOWN, AP_UPDOWN, AP_RANDOM, AP_ORDER, ARP_PATTERNS };
static const char *const arp_pattern_names[ARP_PATTERNS] = {"UP", "DOWN", "UP DOWN", "RANDOM", "AS PLAYED"};
static const uint8_t arp_div[] = {24, 16, 12, 8, 6, 4, 3};      /* ticks of 24 a quarter */
static const char *const arp_rate_names[] = {"1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};
#define ARP_RATES (sizeof arp_div)
#define HELD_MAX 16u
static struct { uint8_t note[HELD_MAX]; int16_t pitch[HELD_MAX]; uint8_t n; } held_pub;   /* as played (main loop) */
static volatile uint32_t held_seq;
static volatile uint32_t arp_on, arp_pattern, arp_rate = 4, arp_octaves = 1, arp_gate_q8 = 128;
static uint32_t arp_pos, arp_rnd = 0x2545F491u, arp_grid, arp_last_clk = ~0u, arp_gate_left;
static uint8_t arp_note_on, arp_sounding;
static volatile int32_t arp_step_pub = -1;

static void arp_fire(void)
{
    uint8_t n = held_pub.n;
    if (arp_note_on) { voice_off(arp_sounding); arp_note_on = 0; }
    if (!n) return;
    uint8_t idx[HELD_MAX];                      /* the held notes, low to high (or as played) */
    for (uint8_t i = 0; i < n; i++) idx[i] = i;
    if (arp_pattern != AP_ORDER)
        for (uint8_t i = 1; i < n; i++) { uint8_t t = idx[i]; int8_t j = (int8_t)i - 1;
            while (j >= 0 && held_pub.pitch[idx[j]] > held_pub.pitch[t]) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = t; }
    uint32_t oct = arp_octaves ? arp_octaves : 1u, len = n * oct, i;
    switch (arp_pattern) {
    case AP_DOWN: i = len - 1u - arp_pos % len; break;
    case AP_UPDOWN: { uint32_t per = len > 1u ? 2u * len - 2u : 1u, p = arp_pos % per; i = p < len ? p : per - p; break; }
    case AP_RANDOM: i = rnd_next(&arp_rnd) % len; break;
    default: i = arp_pos % len; break;
    }
    arp_pos++;
    uint8_t k = idx[i % n];
    int32_t pitch = held_pub.pitch[k] + (int32_t)(i / n) * 3072;
    arp_sounding = (uint8_t)clampi(held_pub.note[k] + (int32_t)(i / n) * 12, 0, 127);
    voice_on(arp_sounding, pitch, 0);
    arp_note_on = 1;
    arp_step_pub = (int32_t)i;
}

/* ---- the SEQ: 32 steps, a note each (0 = a rest), played while the transport runs */
#define SEQ_MAX 32u
static struct { uint8_t note[SEQ_MAX]; uint8_t n; } seq;   /* (the main loop writes; the ISR reads) */
static volatile uint32_t seq_rate = 4, seq_gate_q8 = 160;
static volatile int32_t seq_step_pub = -1;
static uint8_t seq_note_on, seq_sounding;
static uint32_t seq_gate_left, seq_last_step = ~0u;
static int32_t seq_pitch_of(uint8_t note);      /* (the scale: dinghy.c) */

static void seq_arp_block(uint32_t n)
{
    uint32_t bpm = fx_bpm ? fx_bpm : 120u;
    uint32_t step_frames = 110250u * arp_div[arp_rate % ARP_RATES] / bpm;   /* 44100 x 60 / 24 / bpm x ticks */
    uint8_t tick = 0;
    if (clk_run) {
        uint32_t t = clk_tick / arp_div[arp_rate % ARP_RATES];
        if (t != arp_last_clk) { arp_last_clk = t; tick = 1; arp_grid = 0; } else arp_grid += n;
    } else {
        arp_last_clk = ~0u;
        arp_grid += n;
        if (arp_grid >= step_frames) { arp_grid -= step_frames; if (arp_grid >= step_frames) arp_grid = 0; tick = 1; }
    }
    static uint8_t had_notes;
    uint8_t notes = held_pub.n != 0 && arp_on;
    if (notes && !had_notes) { arp_pos = 0; arp_fire(); arp_gate_left = step_frames * arp_gate_q8 >> 8; tick = 0; }
    if (!notes && had_notes && arp_note_on) { voice_off(arp_sounding); arp_note_on = 0; arp_step_pub = -1; }
    had_notes = notes;
    if (notes && tick) { arp_fire(); arp_gate_left = step_frames * arp_gate_q8 >> 8; }
    if (arp_note_on) { if (arp_gate_left > n) arp_gate_left -= n; else { voice_off(arp_sounding); arp_note_on = 0; } }

    /* the SEQ */
    if (clk_run && seq.n) {
        uint32_t per = arp_div[seq_rate % ARP_RATES], abs = clk_tick / per, s = abs % seq.n;
        if (abs != seq_last_step) {
            seq_last_step = abs;
            if (seq_note_on) { voice_off(seq_sounding); seq_note_on = 0; }
            seq_step_pub = (int32_t)s;
            if (seq.note[s]) {
                seq_sounding = seq.note[s];
                voice_on(seq_sounding, seq_pitch_of(seq_sounding), 0);
                seq_note_on = 1;
                seq_gate_left = 110250u * per / bpm * seq_gate_q8 >> 8;
            }
        }
        if (seq_note_on) { if (seq_gate_left > n) seq_gate_left -= n; else { voice_off(seq_sounding); seq_note_on = 0; } }
    } else {
        if (seq_note_on) { voice_off(seq_sounding); seq_note_on = 0; }
        seq_step_pub = -1;
        seq_last_step = ~0u;
    }
}

/* ============================================================================================== the LFO */
static uint32_t lfo_ph, lfo_rnd = 0x1234567u;
static int32_t lfo_hold, lfo_prev_half;
static int32_t lfo_value(uint32_t ph)           /* -32767 .. 32767 */
{
    switch (lfo_shape) {
    case LS_TRIANGLE: { int32_t t = (int32_t)(ph >> 16); return t < 32768 ? t * 2 - 32767 : (65535 - t) * 2 - 32767; }
    case LS_SQUARE: return ph < 0x80000000u ? 32767 : -32767;
    case LS_RANDOM:
        if ((int32_t)(ph >> 31) != lfo_prev_half) { lfo_prev_half = (int32_t)(ph >> 31); lfo_hold = (int32_t)rnd_next(&lfo_rnd) - 32768; }
        return lfo_hold;
    default: return sinq(ph);
    }
}

/* ============================================================================================== the pulsar
 * A voice's numbers for one block (worked out once a block), then one sample at a time. */
typedef struct {
    uint32_t inc;                               /* the pulse's step (no DRIFT) */
    uint32_t finc;                              /* the formant's step at the blip's start */
    int32_t df;                                 /* SWEEP: how far it moves by the blip's end */
    uint32_t cycles, rcyc;                      /* waves a blip, 65536 / cycles */
    const int16_t *win;
    int32_t amp0, amp_step;
    uint8_t shape, live;
} vblock_t;

static void pulse_start(voice_t *v, uint8_t is_newest)
{
    const mask_t *m = &masks[mask_mode % MASKS];
    uint32_t k = v->pcount++ % m->len;
    uint32_t play = (m->bits >> k) & 1u;
    if (m->chance) play = (rnd_next(&v->rnd) >> 8) >= m->chance;
    if (v->pcount == 1u) play = 1;              /* (a new note always speaks) */
    v->hist = v->hist << 1 | play;
    v->plvl = play ? Q15 : ghost_q15;
    v->active = v->plvl > 0;
    v->q = 0;
    v->qn = 0;
    int32_t d = drift_q15;
    if (d) {                                    /* DRIFT: the next pulse up to 8 % early or late, the formant +-3 % */
        v->ij = mul15(mul15((int32_t)rnd_next(&v->rnd) - 32768, d), 2621);
        v->fj = mul15(mul15((int32_t)rnd_next(&v->rnd) - 32768, d), 983);
    } else v->ij = v->fj = 0;
    int32_t s = spread_q15;
    if (s) {                                    /* SPREAD: this blip somewhere between left and right */
        int32_t p = mul15((int32_t)rnd_next(&v->rnd) - 32768, s);
        v->pl = p > 0 ? Q15 - p : Q15;
        v->pr = p < 0 ? Q15 + p : Q15;
    } else v->pl = v->pr = Q15;
    if (is_newest && play) blip_flash = Q15;
}

static void voice_setup(vblock_t *vb, voice_t *v, int32_t vib, int32_t l_form, int32_t pulse_oct, int32_t amp)
{
    int32_t p = v->pitch + vib;
    vb->inc = pitch_inc_any(p - pulse_oct * 12);
    int32_t fp = clampi(p + formant_q8 + l_form, 0, 126 * 256);
    uint32_t finc = pitch_inc(fp), top = pitch_inc(126 * 256);
    vb->finc = finc;
    int32_t sw = sweep_q15;
    int64_t fe = sw >= 0 ? (int64_t)finc + (((int64_t)finc * sw) >> 14) : (int64_t)finc + (((int64_t)finc * sw * 3) >> 17);
    if (fe > top) fe = top;
    vb->df = (int32_t)(fe - (int64_t)finc);
    uint32_t c = cycles < 1u ? 1u : cycles > 8u ? 8u : cycles;
    vb->cycles = c;
    vb->rcyc = 65536u / c;
    vb->win = &window_q15[(window % WINDOWS) * 257u];
    vb->shape = (uint8_t)(shape % SHAPES);
    v->inc_now = vb->inc + (uint32_t)(int32_t)(((int64_t)vb->inc * v->ij) >> 15);
    /* sparse blips sound quieter than a tone: louder by the square root of how much of the pulse is silent, up to
     * x2 (+6 dB: more drives the limiter hard and it distorts). (formant waves a pulse / CYCLES: how many blips
     * would fit in one pulse) */
    uint32_t fit = finc / (vb->inc ? vb->inc : 1u) * 64u / c;   /* (x 64) */
    uint32_t lift = fit > 64u ? isqrt_u32(fit) : 8u;            /* (x 8) */
    if (lift > 16u) lift = 16u;
    amp = amp * (int32_t)lift >> 3;
    vb->amp0 = v->amp;
    vb->amp_step = (amp - v->amp) / (int32_t)SUB;
    v->amp = amp;
    vb->live = vb->amp0 != 0 || amp != 0;
}

static inline int32_t pulsaret(const vblock_t *vb, voice_t *v)   /* one sample of the blip (0 between blips) */
{
    if (!v->active) return 0;
    uint32_t q = v->q;
    uint32_t pos = (((v->qn << 16) | (q >> 16)) * vb->rcyc) >> 16;   /* how far through the blip: 0 .. 65535 */
    if (pos > 65535u) pos = 65535u;
    uint32_t wi = pos >> 8, wf = pos & 255u;
    int32_t w = vb->win[wi] + (((vb->win[wi + 1u] - vb->win[wi]) * (int32_t)wf) >> 8);
    int32_t s;
    switch (vb->shape) {
    case SH_TRIANGLE: { int32_t t = (int32_t)(q >> 16) - 32768; t = (t < 0 ? -t : t) * 2 - 32768; s = clampi(t, -32767, 32767); break; }
    case SH_SAW: s = 32767 - (int32_t)(q >> 16); break;
    case SH_SQUARE: s = q < 0x80000000u ? 24000 : -24000; break;
    case SH_TWIN: {                             /* two formants: the wave and a fifth over it (1.5 times) */
        uint32_t q2 = q + (q >> 1) + ((v->qn & 1u) << 31);
        s = (sinq(q) * 5 + sinq(q2) * 4) / 9;
        break;
    }
    case SH_BELL: { int32_t m = sinq(q << 1); s = sinq(q + (uint32_t)(m * 49152)); break; }   /* (FM, 2:1, ~2.3 rad) */
    case SH_NOISE: s = ((int32_t)rnd_next(&v->rnd) - 32768) * 3 / 4; break;
    default: s = sinq(q); break;
    }
    uint32_t f = vb->finc;
    if (vb->df) f += (uint32_t)(int32_t)(((int64_t)vb->df * (int32_t)pos) >> 16);
    if (v->fj) f += (uint32_t)((int32_t)(f >> 15) * v->fj);
    v->q = q + f;
    if (v->q < q && ++v->qn >= vb->cycles) v->active = 0;
    return (s * w) >> 15;
}

/* ============================================================================================== the effects */
/* the RESONATOR: four two-pole resonators (y = c1 y1 - c2 y2 + g x), coefficients Q30 */
static struct { int32_t y1, y2, c1, c2, g, lev; } res[NRES];
static int32_t res_in_lp, res_in_prev, res_out, res_out_prev;
static uint32_t res_half;
static int32_t res_agc = Q15;                   /* the resonators' input, turned down when they ring too hot */
static void res_tune(uint32_t i, int32_t p, int32_t r_q30, uint32_t gq15)   /* (they run at half the rate) */
{
    static int32_t last_p[NRES] = {-1, -1, -1, -1}, last_r[NRES];
    static uint32_t last_g[NRES];
    p = clampi(p, 24 * 256, 112 * 256);         /* (C1 .. E8: 5.3 kHz) */
    if (p == last_p[i] && r_q30 == last_r[i] && gq15 == last_g[i]) return;   /* (nothing moved: as they are) */
    last_p[i] = p; last_r[i] = r_q30; last_g[i] = gq15;
    /* the angle a (half-rate) sample, Q30 (pi/2 in Q30), then its cosine and sine by their series. No 64-bit division
     * (the chip has none): x / 24 is x times 2^30 / 24, and so on */
    int64_t w = ((int64_t)pitch_inc(p + 12 * 256) * 1686629713) >> 30;
    int64_t x2 = (w * w) >> 30, x4 = (x2 * x2) >> 30, x6 = (x4 * x2) >> 30;
    int64_t co = (1LL << 30) - (x2 >> 1) + ((x4 * 44739243) >> 30) - ((x6 * 1491308) >> 30);
    int64_t x3 = (x2 * w) >> 30, x5 = (x3 * x2) >> 30, x7 = (x5 * x2) >> 30;
    int64_t si = w - ((x3 * 178956971) >> 30) + ((x5 * 8947849) >> 30) - ((x7 * 213043) >> 30);
    res[i].c1 = (int32_t)((2 * (int64_t)r_q30 * co) >> 31);   /* (stored Q29: 2 r cos w fits) */
    res[i].c2 = (int32_t)(((int64_t)r_q30 * r_q30) >> 31);
    res[i].g = (int32_t)((si * gq15) >> 15);    /* (Q30: sin w times the gain) */
}

/* the DELAY: one line, read between samples (its time glides when the note changes) */
static int16_t dly_buf[DLY_N] POOL;
static uint32_t dly_w, dly_q8 = 64u << 8;       /* the time now, samples Q8 */
static int32_t dly_lp;

/* the SPRING: two springs (left, right) at half the rate, each a loop: a line, a chain of allpasses that drags the low
 * notes behind the high ones a little more on every trip (the drip), a low-pass */
static int16_t spr_buf[2][SPR_N] POOL;
static uint32_t spr_w;
static int32_t spr_x1[2][NAP], spr_y1[2][NAP];
static int32_t spr_lp[2], spr_hp, spr_in_prev, spr_out[2], spr_out_prev[2];
static uint32_t spr_len_q8[2] = {900u << 8, 1017u << 8};

static inline int32_t spring_tick(uint32_t s, int32_t x, uint32_t len, int32_t fb, int32_t a)
{
    int32_t y = spr_buf[s][(spr_w - len) & (SPR_N - 1u)];
    spr_lp[s] += (y - spr_lp[s]) >> 1;          /* (a spring rolls off its top: ~4.5 kHz) */
    int32_t z = x + mul15(spr_lp[s], fb);
    for (uint32_t k = 0; k < NAP; k++) {        /* (H = (a + 1/z) / (1 + a/z), a negative: the lows lag) */
        int32_t o = ((a * clampi(z - spr_y1[s][k], -65535, 65535)) >> 15) + spr_x1[s][k];   /* (fits 32 bits) */
        spr_x1[s][k] = z;
        spr_y1[s][k] = o;
        z = o;
    }
    spr_buf[s][spr_w & (SPR_N - 1u)] = (int16_t)clampi(z, -32767, 32767);
    return spr_lp[s];
}

/* ================================================================================================ the block */
static int32_t out_dc[2], lim_env;
static int32_t dive_q16;                        /* DIVE now: octaves Q16 */
static int32_t poct_s, form_s = 12 * 256 * 256;   /* PULSE and FORMANT, gliding (Q16) */
static uint32_t prev_hold;

static void cepheid_block(int32_t *out, uint32_t frames)
{
    /* ---- the events from the main loop */
    while (nq_r != nq_w) {
        nev_t e = nq[nq_r % NQ];
        nq_r++;
        switch (e.type) {
        case EV_ON: key_on(e.note, e.pitch); break;
        case EV_OFF: key_off(e.note); break;
        default: keys_all_off(); break;
        }
    }
    if (prev_hold && !hold_on)                  /* HOLD let go: the notes it kept end */
        for (uint32_t i = 0; i < NVOI; i++) if (vo[i].held) { vo[i].held = 0; vo[i].gate = 0; }
    prev_hold = hold_on;

    for (uint32_t b = 0; b < frames; b += SUB) {
        uint32_t n = frames - b < SUB ? frames - b : SUB;
        seq_arp_block(n);

        /* ---- the LFO */
        lfo_ph += lfo_inc * n;
        lfo_ph_pub = lfo_ph;
        int32_t lfo = lfo_on_now ? mul15(lfo_value(lfo_ph), lfo_depth_q15) : 0;
        int32_t vib = 0, l_form = 0, l_pulse = 0, l_dly = 0;
        switch (lfo_target) {
        case LT_FORMANT: l_form = (lfo * 24 * 256) >> 15; break;   /* (two octaves either way) */
        case LT_PULSE: l_pulse = (lfo * 2 * 256) >> 15; break;      /* (two octaves either way) */
        case LT_PITCH: vib = (lfo * 128) >> 15; break;              /* (half a semitone either way) */
        default: l_dly = lfo; break;
        }

        /* ---- DIVE: the pulse sinks five octaves while SEL is held, and comes back */
        int32_t dtgt = dive_on ? 5 * 256 * 256 : 0;
        if (dive_on) dive_q16 += (dtgt - dive_q16) >> 10;
        else { dive_q16 += (dtgt - dive_q16) >> 9; if (dive_q16 < 256) dive_q16 = 0; }
        dive_pub = dive_q16 >> 8;
        /* PULSE and FORMANT glide to where the knobs put them (a knob's step is more than a semitone: no steps heard) */
        poct_s += (pulse_oct_q8 * 256 - poct_s) >> 6;
        form_s += (formant_q8 * 256 - form_s) >> 6;
        int32_t poct = clampi((poct_s >> 8) + (dive_q16 >> 8) + l_pulse, 0, 14 * 256);
        l_form += (form_s >> 8) - formant_q8;

        /* ---- the voices: envelope, glide, their numbers for this block */
        vblock_t vb[NVOI];
        uint32_t nv = mono ? 1u : NVOI;
        /* more voices sounding, each quieter (1 / sqrt of how many: four held notes about as loud as one), gliding */
        {
            static const int32_t share[NVOI + 1u] = {Q15, Q15, 23170, 18919, 16384};
            uint32_t on = 0;
            for (uint32_t i = 0; i < nv; i++) on += vo[i].gate || vo[i].held || vo[i].env > 0;
            vshare += (share[on] - vshare) >> 5;
        }
        for (uint32_t i = 0; i < NVOI; i++) {
            voice_t *v = &vo[i];
            if (i >= nv) { v->gate = 0; v->held = 0; v->env = 0; }
            if (v->gate || v->held) {
                if (!v->stage) { v->env += atk_step; if (v->env >= Q15) { v->env = Q15; v->stage = 1; } }
                else v->env = sus_q15 + mul15(v->env - sus_q15, dec_fall);
            } else { v->env = mul15(v->env, rel_fall); if (v->env < 24) v->env = 0; }
            if (glide_k >= 65536 || !mono) v->pitch = v->target;
            else { int32_t d = v->target - v->pitch; int32_t st = (int32_t)(((int64_t)d * glide_k) >> 16); v->pitch += st ? st : d > 0 ? 1 : d < 0 ? -1 : 0; }
            voice_setup(&vb[i], v, vib, l_form, poct, mul15(mul15(v->env, voice_lvl), vshare));
            voice_pub[i] = v->env > 300 ? v->pitch : -1;
            voice_lev_pub[i] = v->env;
            voice_pan_pub[i] = v->pl - v->pr;
        }
        int32_t nw = newest;
        uint32_t ref_inc = nw >= 0 ? vb[nw].inc : 0;
        if (nw >= 0) {
            note_pub = vo[nw].env > 300 ? vo[nw].pitch : -1;
            rate_inc_pub = vb[nw].inc;
            formant_inc_pub = vb[nw].finc;
            pulse_ph_pub = vo[nw].ph;
            pulse_hist_pub = vo[nw].hist;
            pulse_count_pub = vo[nw].pcount;
        }

        /* ---- the resonators: tuned on the newest note (or the key), their ring, their gain */
        int32_t ref_pitch = nw >= 0 ? vo[nw].pitch : 60 * 256;
        int32_t rq = (int32_t)ring_q30[res_ring_ix > 100u ? 100u : res_ring_ix];
        rq = (int32_t)(((int64_t)rq * rq) >> 30);   /* (at half the rate: two samples' fall) */
        uint32_t gq = isqrt_u32((uint32_t)((1 << 30) - rq));   /* sqrt(1 - r), Q15: long rings still speak */
        gq = gq * RES_GAIN;
        uint32_t rc = res_chord % CHORDS;
        for (uint32_t i = 0; i < NRES; i++) {
            int32_t p = rc >= RC_KEY_CHORD ? res_key_q8[i] : ref_pitch + chord_q8[rc][i];
            res_pitch_pub[i] = p;
            res_tune(i, p, rq, gq);
        }
        int32_t rmix = res_mix_q15, rbk = res_bright_k;
        int32_t rdry = Q15 - (rmix >> 1);           /* (MIX 100 %: the blips at half, the rings in full) */

        /* ---- the delay: its time in pulses of the newest note, halved until it fits; it glides there */
        if (ref_inc) {
            uint64_t per = 0xFFFFFFFFu / ref_inc;   /* (samples a pulse) */
            uint64_t L = (per * dly_ratio_q8[dly_time % DLY_TIMES]) >> 8;
            if (l_dly) L = (L * (uint64_t)(32768 + (l_dly >> 2))) >> 15;   /* (the LFO: +-25 %) */
            while (L > DLY_N - 8u) L >>= 1;
            if (L < 4u) L = 4u;
            uint32_t tgt = (uint32_t)L << 8;
            dly_q8 += (uint32_t)((int32_t)(tgt - dly_q8) >> 6);
        }
        dly_len_pub = dly_q8 >> 8;
        int32_t dfb = dly_fb_q15, dmix = dly_mix_q15, dtk = dly_tone_k;

        /* ---- the springs */
        int32_t sfb = spr_fb_q15, sa = -spr_ap_q15, smix = spr_mix_q15;
        uint32_t slen_t[2] = {(uint32_t)clampi(spr_len, 200, SPR_N - 4) << 8, (uint32_t)clampi(spr_len * 113 / 100 + 37, 200, SPR_N - 4) << 8};
        for (uint32_t s = 0; s < 2u; s++) spr_len_q8[s] += (uint32_t)((int32_t)(slen_t[s] - spr_len_q8[s]) >> 5);
        uint32_t sl0 = spr_len_q8[0] >> 8, sl1 = spr_len_q8[1] >> 8;
        int32_t lvl = level_q15;

        int32_t dpk = 0, spk = 0;
        for (uint32_t s = 0; s < n; s++) {
            /* the voices */
            int32_t dl = 0, dr = 0;
            for (uint32_t i = 0; i < nv; i++) {
                voice_t *v = &vo[i];
                if (!vb[i].live) continue;      /* (a silent voice: its next note starts it afresh) */
                uint32_t old = v->ph;
                v->ph += v->inc_now;
                if (v->ph < old) pulse_start(v, (int32_t)i == nw);
                int32_t y = pulsaret(&vb[i], v);
                if (!y) continue;
                /* (32-bit products: the level may be up to 4 x Q15 with the lift, so one side is halved first) */
                int32_t a = (((vb[i].amp0 + vb[i].amp_step * (int32_t)s) >> 1) * v->plvl) >> 14;
                y = (clampi(y, -32767, 32767) * (a >> 1)) >> 14;
                dl += (y * (v->pl >> 1)) >> 14;
                dr += (y * (v->pr >> 1)) >> 14;
            }
            int32_t mono_in = (dl + dr) >> 1;
            if (rdry < Q15) { dl = mul15(dl, rdry); dr = mul15(dr, rdry); }   /* (the RESONATOR's MIX: a crossfade) */
            /* the resonators, every other sample (they ring no higher than 5.3 kHz) */
            int32_t wet1 = 0;
            if (rmix) {
                if (res_half) {
                    int32_t x0 = (mono_in + res_in_prev) >> 1;
                    res_in_lp += (int32_t)(((int64_t)(x0 - res_in_lp) * rbk) >> 16);
                    int32_t x = mul15(res_in_lp, res_agc), acc = 0;
                    for (uint32_t i = 0; i < NRES; i++) {
                        int64_t acc64 = (int64_t)res[i].c1 * res[i].y1 - (int64_t)res[i].c2 * res[i].y2 + (((int64_t)res[i].g * x) >> 1);
                        int32_t y = (int32_t)(acc64 >= 0 ? acc64 >> 29 : -((-acc64) >> 29));   /* (towards zero: no
                                                                                                 * endless hum at the end) */
                        y = clampi(y, -98304, 98304);   /* (driven hard at a tone it clips at 3.0, never runs away; a
                                                         * curve in here would eat the long rings' tails) */
                        res[i].y2 = res[i].y1;
                        res[i].y1 = y;
                        acc += y;
                        int32_t ay = y < 0 ? -y : y;
                        if (ay > res[i].lev) res[i].lev = ay;
                    }
                    res_out_prev = res_out;
                    res_out = acc >> 2;         /* (four of them, kept under about 1.2 each by their guard: no
                                                 * squashing here) */
                    wet1 = (res_out + res_out_prev) >> 1;
                } else { res_in_prev = mono_in; wet1 = res_out; }
                res_half ^= 1u;
                wet1 = mul15(wet1, rmix);
            }
            /* the delay */
            int32_t din = ((dl + dr) >> 1) + wet1, wet2 = 0;
            {
                uint32_t rp = (dly_w << 8) - dly_q8, i0 = (rp >> 8) & (DLY_N - 1u), fr = rp & 255u;
                int32_t a0 = dly_buf[i0], a1 = dly_buf[(i0 + 1u) & (DLY_N - 1u)];
                int32_t e = (a0 + (((a1 - a0) * (int32_t)fr) >> 8)) * 2;
                dly_lp += (int32_t)(((int64_t)(e - dly_lp) * dtk) >> 16);
                dly_buf[dly_w & (DLY_N - 1u)] = (int16_t)clampi((din + mul15(dly_lp, dfb)) >> 1, -32767, 32767);
                dly_w++;
                wet2 = mul15(dly_lp, dmix);
                int32_t aw = wet2 < 0 ? -wet2 : wet2;
                if (aw > dpk) dpk = aw;
            }
            /* the springs, every other sample */
            int32_t sin_ = din + wet2;
            if (smix) {
                if (spr_w & 0x80000000u) {      /* (the odd sample: a new spring sample) */
                    int32_t x = (sin_ + spr_in_prev) >> 1;
                    spr_hp += (x - spr_hp) >> 5;   /* (a spring passes no lows: ~220 Hz) */
                    x = (x - spr_hp) >> 1;
                    spr_out_prev[0] = spr_out[0];
                    spr_out_prev[1] = spr_out[1];
                    spr_out[0] = spring_tick(0, x, sl0, sfb, sa);
                    spr_out[1] = spring_tick(1, x, sl1, sfb, sa);
                    spr_w = (spr_w + 1u) & 0x7FFFFFFFu;
                } else {
                    spr_in_prev = sin_;
                    spr_w |= 0x80000000u;
                }
            }
            int32_t sl = spr_w & 0x80000000u ? (spr_out[0] + spr_out_prev[0]) >> 1 : spr_out[0];
            int32_t sr = spr_w & 0x80000000u ? (spr_out[1] + spr_out_prev[1]) >> 1 : spr_out[1];
            int32_t wl = mul15(sl, smix) * 2, wr = mul15(sr, smix) * 2;
            int32_t aw = wl < 0 ? -wl : wl;
            if (aw > spk) spk = aw;

            int32_t o[2];
            o[0] = dl + wet1 + wet2 + wl;
            o[1] = dr + wet1 + wet2 + wr;
            int32_t pk = 0;
            for (uint32_t c = 0; c < 2u; c++) {
                o[c] = mul15(o[c], lvl);
                out_dc[c] += o[c] - (out_dc[c] >> 9);
                o[c] -= out_dc[c] >> 9;
                int32_t a = o[c] < 0 ? -o[c] : o[c];
                if (a > pk) pk = a;
            }
            /* the limiter: its gain moves smoothly (a fraction of a ms down, 200 ms back up), so below LIM_T the sound passes
             * untouched, and above it is turned down, not bent. Nothing here squashes a sound that is not too loud. */
            if (pk > lim_env) lim_env += (pk - lim_env) >> 3; else lim_env -= lim_env >> 13;
            int32_t lg = lim_env > LIM_T ? (int32_t)((uint32_t)LIM_T * 32768u / (uint32_t)lim_env) : Q15;
            for (uint32_t c = 0; c < 2u; c++) {
                int32_t v = mul15(o[c], lg);
                out[2u * (b + s) + c] += clampi(v, -LIM_CEIL, LIM_CEIL);   /* (the last guard: a peak the limiter was too
                                                                      * slow for) */
            }
        }
        /* ---- once a block: the screen's numbers */
        blip_flash = mul15(blip_flash, 31800);
        blip_pub = blip_flash;
        /* the resonators' guard: when they ring near their ceiling (a tone fed into a long ring builds up and up),
         * what goes into them turns down, fast; it comes back slowly. Short blips still set them ringing in full. */
        {
            int32_t pk = 0;
            for (uint32_t i = 0; i < NRES; i++) if (res[i].lev > pk) pk = res[i].lev;
            if (pk > 30000) res_agc -= res_agc >> 3;
            else if (pk < 21000) res_agc += (Q15 - res_agc) >> 8;
            if (res_agc < 300) res_agc = 300;
        }
        for (uint32_t i = 0; i < NRES; i++) { res_lev_pub[i] = res[i].lev; res[i].lev -= res[i].lev >> 4; }
        dly_lev_pub = dpk > dly_lev_pub ? dpk : dly_lev_pub - (dly_lev_pub >> 5);
        spr_lev_pub = spk > spr_lev_pub ? spk : spr_lev_pub - (spr_lev_pub >> 5);
        static uint32_t win;
        win += n;
        if (win >= 2048u) {
            win = 0;
            out_lev_pub = lim_env;
            lim_pub = lim_env > LIM_T ? (int32_t)((uint32_t)LIM_T * 32768u / (uint32_t)lim_env) : Q15;
        }
    }
}
