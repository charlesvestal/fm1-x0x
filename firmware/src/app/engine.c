/* SPDX-License-Identifier: GPL-3.0-only */
/* X0X audio engine; see engine.h. */
#include "engine.h"
#include "plat.h"
#include "../dsp/drum909.h"
#include "../dsp/drum808.h"
#include "../dsp/bass303.h"
#include "../dsp/breaks.h"
#include "../dsp/fxbus.h"
#include "../dsp/master.h"
#include "../dsp/fastmath.h"

#define POOL X0X_POOL

/* time per stage of the render, in plat_cycles() units (the CPU's cycles, or the 24 MHz timer):
 * running totals (wrapping; the PERF screen takes differences) and the frames rendered. */
volatile uint32_t eng_prof[ENG_PROF_N], eng_prof_frames;
#define PROF_T(v) uint32_t v = plat_cycles()
#define PROF_ADD(k, t0) (eng_prof[k] += plat_cycles() - (t0))

/* ---------------------------------------------------------------- state --- */
seq_t seq;
volatile uint8_t eng_step[NTRACKS];
volatile uint16_t eng_peak[NPARTS];
volatile uint8_t eng_hit[NKIT][NDRUM];
int16_t eng_scope[SCOPE_N];
volatile uint32_t eng_scope_w;

static drum909_t d909 POOL;
static drum808_t d808 POOL;
static bass303_t b303[NBASS] POOL;
static breaks_t brk POOL;
static fxbus_t fx POOL;
static master_t mst;
#define DLY_LEN 88200
static int16_t dly_buf[DLY_LEN] POOL;
static volatile uint8_t brk_hold;      /* main loop is rewriting the break loops: ISR leaves it alone */
static motion_t mot;
static const sound_t *mot_base_snd;    /* the knobs' own values (the project's mirror) */
static uint8_t mot_playing;
static volatile uint8_t mot_on = 1;
static uint8_t mot_was_on = 1;
void engine_motion_enable(int on) { mot_on = (uint8_t)(on != 0); }   /* the ISR releases the knobs */
static volatile uint8_t mot_release_req;
void engine_motion_reset(void) { mot_release_req = 1; }   /* lanes changed under it (undo): knobs back */

/* overload guard: past the CPU (a block over 92%, or 85% on average) the two 303s drop their
 * oversampling (~12% of the CPU: a little aliasing on bright notes) and the 808's voices end at
 * -50 dB instead of -90 (~2%); after 3 s back under 65% both return. The platform reports each
 * block's load after rendering it (engine_load, same context as engine_render); the change is
 * made at the start of the next block. Off during the PERF test, which measures the full cost. */
#define GUARD_ON_LAST 92u
#define GUARD_ON_AVG 85u
#define GUARD_OFF 65u
#define GUARD_CALM_FRAMES (3u * 44100u)
extern float drum808_quiet;
static uint8_t guard_on, guard_applied, guard_enabled = 1;
static uint32_t guard_avg_q8, guard_calm;
volatile uint32_t eng_guard_count;
void engine_guard_enable(int on) { guard_enabled = (uint8_t)(on != 0); }
int engine_guard_active(void) { return guard_on; }
float engine_fx_dl_wb(void) { return fx.dl_wb; }
int engine_fx_dl_ping(void) { return fx.dl_ping; }
void engine_load(uint32_t pct, uint32_t frames)
{
    guard_avg_q8 = (guard_avg_q8 * 15u + pct * 256u) / 16u;
    if (!guard_enabled) {
        guard_on = 0;
        guard_calm = 0;
    } else if (!guard_on) {
        if (pct > GUARD_ON_LAST || guard_avg_q8 > GUARD_ON_AVG * 256u) {
            guard_on = 1;
            guard_calm = 0;
            eng_guard_count++;
        }
    } else if (pct >= GUARD_OFF || guard_avg_q8 >= GUARD_OFF * 256u) {
        guard_calm = 0;
    } else if ((guard_calm += frames) >= GUARD_CALM_FRAMES) {
        guard_on = 0;
    }
}
static void guard_apply(void)
{
    int k;
    if (guard_on == guard_applied)
        return;
    guard_applied = guard_on;
    for (k = 0; k < NBASS; k++)
        bass303_set_lite(&b303[k], guard_on);
    drum808_quiet = guard_on ? 3.2e-3f : 3.2e-5f;
}

/* mixer: per part Level, Rev send, Dly send (a drum machine's add to its voices' own sends) */
static const x0x_param_t MIX_P[MX_NPARAMS] = {{"LEVEL", 127, 100, 0}, {"REV", 127, 0, 0}, {"DLY", 127, 0, 0},
                                               {"PAN", 127, 64, 0}};
static const char *const PART_NAMES[NPARTS] = {"909", "808", "303 A", "303 B", "BREAK"};
static float mix_level[NPARTS], mix_rev[NPARTS], mix_dly[NPARTS];
/* pan: a balance law. Centre is full level on both sides (a centred mix is the mono one exactly);
 * turning toward a side fades the other out along a quarter cosine, the near side stays at 1 */
static float mix_pl[NPARTS] = {1, 1, 1, 1, 1}, mix_pr[NPARTS] = {1, 1, 1, 1, 1};

/* ------------------------------------------------------- command queue --- */
/* uint32 commands, single producer (main loop) / single consumer (audio ISR):
 * type:4 | a:8 | b:8 | c:12 */
enum { C_PARAM_T0 = 0, C_DRUM = 8, C_BON, C_BOFF, C_BRK, C_NOP };
#define CQ 1024u
static uint32_t cq[CQ];
static volatile uint32_t cq_w, cq_r;

static void cq_put(uint32_t type, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t w = cq_w;
    if (w - cq_r >= CQ)
        return;                        /* full: drop (a param flood; the mirror still has it) */
    cq[w % CQ] = (type << 28) | ((a & 0xFFu) << 20) | ((b & 0xFFu) << 12) | (c & 0xFFFu);
    __asm__ volatile("" ::: "memory");
    cq_w = w + 1;
}

/* ------------------------------------------------------------ params --- */
/* Return fxbus.h's parameter at T_FX's voice v, index i (engine.h), or -1 if there is none. */
static int fx_param_at(int v, int i)
{
    const int k = v * NPARAMS_MAX + i;
    return v >= 0 && i >= 0 && i < NPARAMS_MAX && k < fxbus_nparams() ? k : -1;
}

int engine_nvoices(int t)
{
    switch (t) {
    case T_909: return DR_NUM + 1;
    case T_808: return D8_NUM + 1;
    case T_303: return NBASS;
    case T_FX: return (fxbus_nparams() + NPARAMS_MAX - 1) / NPARAMS_MAX;
    case T_MIX: return NPARTS;
    default: return 1;
    }
}

int engine_nparams(int t, int v)
{
    switch (t) {
    case T_909: return drum909_nparams(v);
    case T_808: return drum808_nparams(v);
    case T_303: return bass303_nparams();
    case T_BRK: return 3;                                /* Level, Pitch, Filter (sends: the mixer's; the rest: the pattern's) */
    case T_FX: {
        const int n = fxbus_nparams() - v * NPARAMS_MAX;
        return v < 0 || n < 0 ? 0 : n > NPARAMS_MAX ? NPARAMS_MAX : n;
    }
    case T_MIX: return MX_NPARAMS;                       /* every part: Level, Rev send, Dly send */
    case T_MST: return master_nparams();
    default: return 0;
    }
}

const x0x_param_t *engine_param(int t, int v, int i)
{
    switch (t) {
    case T_909: return drum909_param(v, i);
    case T_808: return drum808_param(v, i);
    case T_303: return bass303_param(i);
    case T_BRK: return breaks_param(BRK_NSET + i);
    case T_FX: return fxbus_param(fx_param_at(v, i));
    case T_MIX: return (i >= 0 && i < MX_NPARAMS) ? &MIX_P[i] : 0;
    case T_MST: return master_param(i);
    default: return 0;
    }
}

static const char *const N909[DR_NUM + 1] = {"BD", "SD", "LT", "MT", "HT", "RS", "CP", "CH", "OH", "CR", "RD", "KIT"};
static const char *const N808[D8_NUM + 1] = {"BD", "SD", "LT", "MT", "HT", "RS", "CP", "CB", "CY", "OH", "CH", "KIT"};

const char *engine_voice_name(int t, int v)
{
    switch (t) {
    case T_909: return (v >= 0 && v <= DR_NUM) ? N909[v] : "";
    case T_808: return (v >= 0 && v <= D8_NUM) ? N808[v] : "";
    case T_303: return v ? "303 B" : "303 A";
    case T_MIX: return (v >= 0 && v < NPARTS) ? PART_NAMES[v] : "";
    case T_BRK: return "BREAK";
    case T_FX: return "FX";
    case T_MST: return "MASTER";
    default: return "";
    }
}

static void apply_param(int t, int v, int i, int val)    /* ISR */
{
    switch (t) {
    case T_909: drum909_set(&d909, v, i, val); break;
    case T_808: drum808_set(&d808, v, i, val); break;
    case T_303: if (v >= 0 && v < NBASS) bass303_set(&b303[v], i, val); break;
    case T_BRK: breaks_set(&brk, BRK_NSET + i, val); break;
    case T_FX: fxbus_set(&fx, fx_param_at(v, i), val); break;
    case T_MIX:
        if (v < 0 || v >= NPARTS)
            break;
        if (i == MX_LEVEL)
            mix_level[v] = (float)val * (float)val / (100.0f * 100.0f);     /* 100 = unity, square law */
        else if (i == MX_REV)
            mix_rev[v] = (float)val / 127.0f;
        else if (i == MX_DLY)
            mix_dly[v] = (float)val / 127.0f;
        else if (i == MX_PAN)
            x0x_pan_gains(val, &mix_pl[v], &mix_pr[v]);
        break;
    case T_MST: master_set(&mst, i, val); break;
    default: break;
    }
}

void engine_set(int t, int v, int i, int val) { cq_put((uint32_t)t, (uint32_t)v, (uint32_t)i, (uint32_t)val); }

/* the output's scale: Felucca's -6 dBFS ceiling of the 24-bit codec (2^22), or its full scale (LOUD); the
 * clamp keeps an over from wrapping (normal: the codec's own full scale, as before) */
static volatile float out_scale = 4194303.0f, out_lim = 2.0f;
void engine_out_loud(int on)
{
    out_scale = on ? 8388607.0f : 4194303.0f;
    out_lim = on ? 1.0f : 2.0f;
}

/* USB AUDIO FULL (#12): the render at full level, for the USB tap, and the MASTER knob after it, for
 * the speaker, headphones and line out (with the master's ~10 ms glide). The limiter then works at
 * full level too: turned down, the FM-1 plays what it sends, quieter. */
static volatile int usb_full;
static float vol_after = -1.0f;
void engine_usb_full(int on) { usb_full = on; }

void engine_volume(int32_t *out_lr, uint32_t n)
{
    float vol = (float)plat_master() / 4096.0f, v = vol_after < 0.0f ? vol : vol_after;
    uint32_t i;
    if (!usb_full) {
        vol_after = -1.0f;
        return;
    }
    for (i = 0; i < n; i++) {
        if (v != vol) {
            v += (vol - v) * 0.0022651f;
            if (fm_fabsf(vol - v) < 1e-5f)
                v = vol;
        }
        out_lr[2u * i] = (int32_t)((float)out_lr[2u * i] * v);
        out_lr[2u * i + 1u] = (int32_t)((float)out_lr[2u * i + 1u] * v);
    }
    vol_after = v;
}

void engine_sound_defaults(sound_t *s)
{
    int t, v, i;
    uint8_t *z = (uint8_t *)s;
    for (i = 0; i < (int)sizeof *s; i++)
        z[i] = 0;
    for (t = 0; t < NTARGETS; t++)
        for (v = 0; v < engine_nvoices(t) && v < NVOICES_MAX; v++)
            for (i = 0; i < engine_nparams(t, v) && i < NPARAMS_MAX; i++) {
                const x0x_param_t *p = engine_param(t, v, i);
                s->v[t][v][i] = p ? p->def : 0;
            }
    /* the factory mix: big beat (Chemical Brothers, Fatboy Slim), balanced by tools/mix_report.py
     * against a funk break, a 909 kick under it and a 303 line. The break leads, the kick sits
     * under it, the 303 screams through its RAT; the master squeezes and pumps. Each engine's
     * own voicing (its pot defaults) is left as its original; only these are X0X's. */
    s->v[T_MIX][PART_909][MX_LEVEL] = 75;            /* 9W9's kit is hot (it drives its own glue): -5 dB */
    s->v[T_909][DR_BD][3] = 61;                      /* its kick under the break, its clap and hats over */
    s->v[T_909][DR_BD][2] = 80;                      /* the kick: a little shorter, and driven. Its Attack */
    s->v[T_909][DR_BD][6] = 30;                      /* stays 9W9's 13: at 50 its tick was 12 dB louder, a click on every kick */
    s->v[T_909][DR_OH][1] = 60;
    s->v[T_MIX][PART_808][MX_LEVEL] = 112;
    s->v[T_808][D8_KIT][0] = 127;                    /* kit level */
    s->v[T_BRK][0][0] = 127;                         /* the break: full level, part a little over unity */
    s->v[T_MIX][PART_BRK][MX_LEVEL] = 120;
    s->v[T_MIX][PART_BRK][MX_REV] = 25;
    for (v = 0; v < NBASS; v++) {                    /* acid: low cutoff, high resonance, a long sweep, RAT */
        s->v[T_303][v][BASS303_CUTOFF] = 48;
        s->v[T_303][v][BASS303_RESO] = 100;
        s->v[T_303][v][BASS303_ENVMOD] = 85;
        s->v[T_303][v][BASS303_ACCENT] = 100;
        s->v[T_303][v][BASS303_VOLUME] = 110;           /* (before the drive's rescaling: Volume 127, */
        s->v[T_303][v][BASS303_DRIVE] = 110;            /* Drive 45; bass303_pre_rescale) */
        s->v[T_303][v][BASS303_DRVTYPE] = 2;
        s->v[T_MIX][PART_303A + v][MX_LEVEL] = 74;   /* the RAT makes it dense: -5 dB (square law) */
        s->v[T_MIX][PART_303A + v][MX_DLY] = v ? 60 : 80;
        s->v[T_MIX][PART_303A + v][MX_REV] = 12;
    }
    s->v[T_909][DR_CP][5] = 50;                      /* the clap in the room (90 drowned it) */
    s->v[T_909][DR_LT][1] = 92;                      /* the toms: shorter than 9W9's (its low tom rang */
    s->v[T_909][DR_MT][1] = 88;                      /* on for 1.7 s, which reads as reverb) */
    s->v[T_909][DR_HT][1] = 90;
    s->v[T_FX][0][FX_DL_TYPE] = 1;                   /* tape delay, dotted eighths */
    s->v[T_MST][0][MST_RATIO] = 4;                   /* 4:1 */
    s->v[T_MST][0][MST_THRESH] = 64;                 /* -24 dB */
    s->v[T_MST][0][MST_MAKEUP] = 85;                 /* +16 dB: into the limiter */
    s->v[T_MST][0][MST_ATTACK] = 85;                 /* 10 ms: faster grabbed each kick hard enough to click */
    s->v[T_MST][0][MST_RELEASE] = 58;                /* 100 ms: it breathes with the beat */
    s->v[T_MST][0][MST_PUMP] = 21;                   /* 4 dB of 909-keyed pump */
    s->v[T_MST][0][MST_COMP1] = 95;                  /* the one-knob COMP's nearest to the squash above */
    s->v[T_FX][1][0] = (uint8_t)(16 + s->v[T_FX][0][FX_DL_WEAR] * 111 / 127);   /* TAPE (ui.c R_TAPE): on, its wear */
}

void engine_sound_centre_drum_pans(sound_t *s)
{
    int t, v;
    for (t = T_909; t <= T_808; t++)
        for (v = 0; v < NDRUM && v < NVOICES_MAX; v++) {
            int i = engine_nparams(t, v) - 1;           /* PAN is every voice's last pot */
            const x0x_param_t *p = engine_param(t, v, i);
            if (p && p->def == 64 && p->max == 127)
                s->v[t][v][i] = 64;
        }
}

void engine_apply_sound(const sound_t *s)
{
    int t, v, i;
    engine_set(T_MST, 0, MST_COMP1, s->v[T_MST][0][MST_COMP1]);   /* the macros first: the pots they set */
    engine_set(T_MST, 0, MST_DJF, s->v[T_MST][0][MST_DJF]);       /* follow as saved (a project's own sound) */
    for (t = 0; t < NTARGETS; t++)
        for (v = 0; v < engine_nvoices(t) && v < NVOICES_MAX; v++)
            for (i = 0; i < engine_nparams(t, v) && i < NPARAMS_MAX; i++)
                if (t != T_MST || i < MST_COMP1)
                    engine_set(t, v, i, s->v[t][v][i]);
}

void engine_drum(int kit, int voice, float vel)
{
    cq_put(C_DRUM, (uint32_t)kit, (uint32_t)voice, (uint32_t)(vel * 4095.0f));
}
void engine_bass_on(int part, int note, int accent, int slide)
{
    cq_put(C_BON, (uint32_t)part, (uint32_t)note, (uint32_t)((accent ? 1 : 0) | (slide ? 2 : 0)));
}
void engine_bass_off(int part) { cq_put(C_BOFF, (uint32_t)part, 0, 0); }
void engine_brk_live(int key, int down) { cq_put(C_BRK, (uint32_t)key, (uint32_t)(down != 0), 0); }

/* ------------------------------------------------------- sequencer sink --- */
/* probability: each part's (and drum track's) chance on the step playing now, set by its T_PROB lane
 * before the step fires (motion_step runs first); 100 = always */
static uint8_t prob[NPARTS][NDRUM];
static uint32_t prob_rng = 0x2545F491u;
static int prob_skip(int part, int v)                 /* ISR: 1 = this hit does not play */
{
    uint32_t p = prob[part][v];
    if (p > 100u && p < PROB_COND + PROB_NCOND) {      /* A:B: the A-th of every B passes (seq_track_t.bars) */
        int a, b;
        prob_cond((int)p - PROB_COND, &a, &b);
        return (int)(seq.t[part].bars % (uint32_t)b) != a - 1;
    }
    if (p >= 100u)
        return 0;
    prob_rng ^= prob_rng << 13;
    prob_rng ^= prob_rng >> 17;
    prob_rng ^= prob_rng << 5;
    return prob_rng % 100u >= p;
}
static void s_drum(void *x, int kit, int v, float vel);
static int s_drum_seq(void *x, int kit, int v, float vel)
{
    if (prob_skip(kit, v))
        return 0;
    s_drum(x, kit, v, vel);
    return 1;
}
static void s_drum(void *x, int kit, int v, float vel)
{
    (void)x;
    if (v == 0)                          /* BD (both kits' track 1): the master's PUMP key */
        master_key(&mst, kit, vel);
    if ((unsigned)kit < NKIT && (unsigned)v < NDRUM)   /* MIX's drum pages: the track's meter jumps */
        eng_hit[kit][v] = (uint8_t)(vel >= 1.0f ? 255 : (int)(vel * 255.0f));
    if (kit == 0)
        drum909_trigger(&d909, v, vel);
    else                                 /* the 808's unaccented hit sits at D8_VEL_NORMAL, not at our 909 level */
        drum808_trigger(&d808, v, vel >= 0.999f ? 1.0f : vel * (D8_VEL_NORMAL / (88.0f / 127.0f)));
}
static void s_bon(void *x, int p, int note, int acc, int sl)
{
    (void)x;
    if (prob_skip(PART_303A + p, 0))                  /* skipped: a rest */
        bass303_note_off(&b303[p]);
    else
        bass303_note_on(&b303[p], note, acc, sl);
}
static void s_boff(void *x, int p) { (void)x; bass303_note_off(&b303[p]); }
static uint8_t brk_applied[BRK_NSET];  /* the pattern settings the break was last given */
static void s_brk(void *x, int s16, int bar, float spb, int en)
{
    const brkpart_t *bp = &seq.pat[seq.ppat[TRK_BRK]].brk;
    int i;
    if (en && prob_skip(PART_BRK, 0))
        en = 0;
    (void)x;
    if (brk_hold)
        return;
    breaks_set_quiet(&brk, bp->steps == 0 || (seq.mute & (1u << MUTE_BRK)));   /* unheard: stop decoding */
    for (i = 0; i < BRK_NSET; i++)       /* follow the playing pattern's settings (12 compares) */
        if (bp->set[i] != brk_applied[i]) {
            brk_applied[i] = bp->set[i];
            breaks_set(&brk, i, bp->set[i]);
        }
    breaks_pin(&brk, (int)bp->slice[s16 & 15] - 1);   /* the step's own slice, if it has one */
    breaks_step(&brk, s16, bar, spb, en);
}
static void s_brkstop(void *x) { (void)x; breaks_stop(&brk); }
static void s_midi(void *x, uint8_t st, uint8_t d1, uint8_t d2)
{
    uint32_t cin = st >= 0xF0 ? 0x0Fu : (uint32_t)(st >> 4);
    (void)x;
    plat_midi_out(cin | ((uint32_t)st << 8) | ((uint32_t)d1 << 16) | ((uint32_t)d2 << 24));
}
static void s_step(void *x, int t, int p)
{
    (void)x;
    eng_step[t] = (uint8_t)p;
    if (mot_on)
        motion_step(&mot, t, seq.ppat[t], p, seq_next_step(&seq, t, p), seq_part_len(&seq, t));
}

/* --------------------------------------------------------------- motion --- */
static int mot_base(void *x, int t, int v, int i)
{
    (void)x;
    if (t >= NTARGETS)
        return 100;                                   /* T_PROB: always */
    return mot_base_snd ? mot_base_snd->v[t][v][i] : 0;
}
static void cc_motion(int t, int v, int i, int val);
static void mot_apply(void *x, int t, int v, int i, int val)
{
    (void)x;
    if (t == T_PROB) {
        if ((v >> 4) < NPARTS && (v & 15) < NDRUM)
            prob[v >> 4][v & 15] = (uint8_t)val;
    } else if (t < NTARGETS) {
        apply_param(t, v, i, val);
        cc_motion(t, v, i, val);                      /* CC OUT ALL: what the lane plays goes out too */
    }
}

int engine_motion_part(int t, int v)
{
    switch (t) {
    case T_909: return PART_909;
    case T_808: return PART_808;
    case T_303: return PART_303A + (v & 1);
    case T_BRK: return PART_BRK;
    case T_MIX: return v < NPARTS ? v : PART_909;
    case T_PROB: return (v >> 4) < NPARTS ? v >> 4 : PART_909;
    default: return PART_909;                     /* FX, master: the bar */
    }
}
int engine_motion_value(int k) { return motion_value(&mot, k); }
void engine_motion_rec(int k) { motion_req_rec(&mot, k); }
void engine_motion_hold(int k) { motion_req_hold(&mot, k); }
static const seq_sink_t SINK = {s_drum_seq, s_bon, s_boff, s_brk, s_brkstop, s_midi, s_step, 0};

/* ------------------------------------------------------------- MIDI CC --- */
/* The fixed CC map (engine.h). A part's CCs on its own channel, the mixer's, the FX's and the master's on
 * MIX MIDI CH. In: the ISR passes each CC to the main loop through a ring (ui.c midicc.c sets it as its
 * knob). Out: the main loop sends what is changed by hand, the ISR what the lanes play (ALL), notes first. */
static const uint8_t BASS_CC[BASS303_NPARAMS] = {16, 17, 18, 19, 20, 21, 24, 25, 22, 26, 23, 27};
/* each drum voice's Level, Tune and Decay pots (255: none); tests/host/midicc_test.c checks them by name */
#define NO_POT 255u
static const uint8_t DRUM_POT[NKIT][NDRUM][3] = {
    {{3, 0, 2}, {4, 0, 3}, {2, 0, 1}, {2, 0, 1}, {2, 0, 1}, {0, 1, NO_POT}, {0, 1, 2}, {1, 2, 0}, {1, 2, 0},
     {1, 0, 2}, {1, 0, 2}},
    {{0, 3, 2}, {0, 3, 4}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}, {0, 2, 1},
     {0, 2, 1}, {0, 1, 2}}};
static const uint8_t DRUM_CC0[3] = {102, 20, 70};       /* voice 1's Level, Tune, Decay; voice k: + k */
static const uint8_t KIT_ACCENT[NKIT] = {0, 1};         /* the kit's Accent pot */
static const uint8_t MIX_CC[MX_NPARAMS] = {7, 91, 93, 10};   /* a part's level, sends, pan */
#define MIX_LEVEL_CC 102                                /* MIX MIDI CH: the parts' levels, 102-106 */
static const struct { uint8_t cc, t, v, i; } MIXCH_MAP[] = {   /* MIX MIDI CH; the aliases last */
    {16, T_FX, 0, FX_DRIVE},       {17, T_MST, 0, MST_COMP1},    {18, T_MST, 0, MST_PUMP},
    {19, T_MST, 0, MST_DJF},       {71, T_MST, 0, MST_RESO},     {20, T_FX, 0, FX_RV_DECAY},
    {21, T_FX, 0, FX_RV_TONE},     {22, T_FX, 0, FX_DL_TIME},    {23, T_FX, 0, FX_DL_FDBK},
    {24, T_FX, 0, FX_DL_TONE},     {25, T_FX, 1, 0},             {74, T_MST, 0, MST_DJF}};
#define MIXCH_SENT 11                                   /* the entries before the aliases */
static volatile uint8_t cc_mode POOL, cc_mix POOL;      /* CC OUT; MIX MIDI CH 0-15 (SEQ_CH_OFF: none) */
void engine_cc_config(int mode, int mix_ch)
{
    cc_mode = (uint8_t)mode;
    cc_mix = (uint8_t)mix_ch;
}
int engine_cc_chan(int role) { return role < NPARTS ? seq.ch[role] : cc_mix; }

int engine_cc_param(int role, int cc, int *t, int *v, int *i)
{
    uint32_t k;
    int p = -1, kit;
    *v = 0;
    if (role < NPARTS)
        for (k = 0; k < MX_NPARAMS; k++)
            if (MIX_CC[k] == cc) {
                *t = T_MIX;
                *v = role;
                *i = (int)k;
                return 1;
            }
    switch (role) {
    case PART_909:
    case PART_808:
        kit = role == PART_808;
        *t = kit ? T_808 : T_909;
        if (cc == 12) {
            *v = NDRUM;
            *i = KIT_ACCENT[kit];
            return 1;
        }
        for (k = 0; k < 3; k++)
            if (cc >= DRUM_CC0[k] && cc < DRUM_CC0[k] + NDRUM && DRUM_POT[kit][cc - DRUM_CC0[k]][k] != NO_POT) {
                *v = cc - DRUM_CC0[k];
                *i = DRUM_POT[kit][*v][k];
                return 1;
            }
        return 0;
    case PART_303A:
    case PART_303B:
        *t = T_303;
        *v = role - PART_303A;
        p = cc == 74 ? BASS303_CUTOFF : cc == 71 ? BASS303_RESO : cc == 75 ? BASS303_DECAY : -1;   /* the aliases */
        for (k = 0; p < 0 && k < BASS303_NPARAMS; k++)
            if (BASS_CC[k] == cc)
                p = (int)k;
        *i = p;
        return p >= 0;
    case PART_BRK:
        *t = T_BRK;
        *i = cc == 16 || cc == 74 ? 2 : cc == 17 ? 0 : cc == 18 ? 1 : -1;   /* Filter, Level, Pitch */
        return *i >= 0;
    default:
        if (cc >= MIX_LEVEL_CC && cc < MIX_LEVEL_CC + NPARTS) {
            *t = T_MIX;
            *v = cc - MIX_LEVEL_CC;
            *i = MX_LEVEL;
            return 1;
        }
        for (k = 0; k < sizeof MIXCH_MAP / sizeof MIXCH_MAP[0]; k++)
            if (MIXCH_MAP[k].cc == cc) {
                *t = MIXCH_MAP[k].t;
                *v = MIXCH_MAP[k].v;
                *i = MIXCH_MAP[k].i;
                return 1;
            }
        return 0;
    }
}

int engine_cc_of(int t, int v, int i, int *role)
{
    uint32_t k;
    switch (t) {
    case T_MIX:
        *role = v;
        return v >= 0 && v < NPARTS && i >= 0 && i < MX_NPARAMS ? MIX_CC[i] : -1;
    case T_303:
        *role = PART_303A + (v & 1);
        return i >= 0 && i < BASS303_NPARAMS ? BASS_CC[i] : -1;
    case T_909:
    case T_808: {
        int kit = t == T_808;
        *role = kit;
        if (v == NDRUM)
            return i == KIT_ACCENT[kit] ? 12 : -1;
        if (v < 0 || v >= NDRUM)
            return -1;
        for (k = 0; k < 3; k++)
            if (DRUM_POT[kit][v][k] == i)
                return DRUM_CC0[k] + v;
        return -1;
    }
    case T_BRK:
        *role = PART_BRK;
        return i == 0 ? 17 : i == 1 ? 18 : i == 2 ? 16 : -1;
    default:
        *role = NPARTS;
        for (k = 0; k < MIXCH_SENT; k++)
            if (MIXCH_MAP[k].t == t && MIXCH_MAP[k].v == v && MIXCH_MAP[k].i == i)
                return MIXCH_MAP[k].cc;
        return -1;
    }
}

static int cc_scaled(int t, int v, int i, int val)       /* a pot's value as 0..127 */
{
    const x0x_param_t *d = engine_param(t, v, i);
    int max = d && d->max ? d->max : 127;
    return (val * 127 + max / 2) / max;
}
static void cc_put(int ch, int cc, int val, int isr)
{
    uint32_t pkt = 0x0Bu | (uint32_t)(0xB0 | ch) << 8 | (uint32_t)cc << 16 | (uint32_t)val << 24;
    if (isr)
        plat_midi_out(pkt);
    else
        plat_midi_out_main(pkt);
}
/* a parameter's CC out, on its part's channel or MIX MIDI CH (a part's level also on MIX MIDI CH's 102-106):
 * the packets sent, 0 none */
static int cc_out(int t, int v, int i, int val, uint32_t *key, int isr)
{
    int role, cc = engine_cc_of(t, v, i, &role), ch, x, n = 0;
    if (cc < 0)
        return 0;
    x = cc_scaled(t, v, i, val);
    x = x < 0 ? 0 : x > 127 ? 127 : x;
    ch = engine_cc_chan(role);
    if (ch < 16) {
        cc_put(ch, cc, x, isr);
        *key = (uint32_t)ch << 16 | (uint32_t)cc << 8 | (uint32_t)x;
        n++;
    }
    if (t == T_MIX && i == MX_LEVEL && cc_mix < 16) {
        cc_put(cc_mix, MIX_LEVEL_CC + v, x, isr);
        if (!n)
            *key = (uint32_t)cc_mix << 16 | (uint32_t)(MIX_LEVEL_CC + v) << 8 | (uint32_t)x;
        n++;
    }
    return n;
}
#define CC_ROOM 16                                      /* the out queue keeps this much for the notes */
int engine_cc_send(int t, int v, int i, int val)
{
    uint32_t key;
    if (cc_mode == CC_OUT_OFF || plat_midi_out_room() < CC_ROOM + 2)
        return 0;
    return cc_out(t, v, i, val, &key, 0);
}

/* ALL: the lanes' CCs, at most CC_LANES_BLOCK a block and only with room for the notes left; the last
 * CC_ECHO_N sent, so a DAW sending them back is not taken for a hand on the knob */
#define CC_LANES_BLOCK 4
#define CC_ECHO_N 16u
static uint8_t cc_lanes_sent POOL;
static volatile uint32_t cc_echo[CC_ECHO_N] POOL;
static uint8_t cc_echo_w POOL;
static void cc_motion(int t, int v, int i, int val)    /* ISR */
{
    uint32_t key = 0;
    int n;
    if (cc_mode != CC_OUT_ALL || cc_lanes_sent + (t == T_MIX && i == MX_LEVEL ? 2 : 1) > CC_LANES_BLOCK ||
        plat_midi_out_room() < CC_ROOM + 2)
        return;                                         /* (a level goes out twice: its part's 7 and 102-106) */
    n = cc_out(t, v, i, val, &key, 1);
    if (n) {
        cc_lanes_sent = (uint8_t)(cc_lanes_sent + n);
        cc_echo[cc_echo_w++ % CC_ECHO_N] = key | 1u << 24;
    }
}
int engine_cc_echo(uint32_t pkt)
{
    uint32_t key = (pkt >> 8 & 15u) << 16 | (pkt >> 16 & 0x7Fu) << 8 | (pkt >> 24 & 0x7Fu) | 1u << 24, k;
    if (cc_mode != CC_OUT_ALL)
        return 0;
    for (k = 0; k < CC_ECHO_N; k++)
        if (cc_echo[k] == key)
            return 1;
    return 0;
}

/* the CCs that came in, for the main loop (raw USB-MIDI packets); full, the newest is dropped */
#define CC_INQ 32u
static volatile uint32_t cc_inq[CC_INQ] POOL;
static volatile uint8_t cc_in_w POOL, cc_in_r POOL;
static void cc_in_put(uint32_t pkt)
{
    uint8_t w = cc_in_w;
    if ((uint8_t)(w - cc_in_r) >= CC_INQ)
        return;
    cc_inq[w % CC_INQ] = pkt;
    __asm__ volatile("" ::: "memory");
    cc_in_w = (uint8_t)(w + 1u);
}
int engine_cc_take(uint32_t *pkt)
{
    uint8_t r = cc_in_r;
    if (r == cc_in_w)
        return 0;
    *pkt = cc_inq[r % CC_INQ];
    __asm__ volatile("" ::: "memory");
    cc_in_r = (uint8_t)(r + 1u);
    return 1;
}

/* ------------------------------------------------------- Program Change in --- */
/* PC IN CH (GLO): Program Change n on that channel plays pattern n+1, so X0X follows another box's pattern
 * changes (a drum machine sending one as it changes pattern). PCs from NPAT up have no pattern: they change
 * nothing, as PCs on other channels do. */
static volatile uint8_t pc_ch1 POOL;   /* PC IN CH + 1; 0 = OFF */
static volatile uint8_t pc_pat POOL, pc_seen POOL;   /* the pattern the last followed PC cued, and how many were (UI) */
static uint8_t pc_taken POOL;
static const pattern_t *pc_pats POOL;   /* the project's patterns: a PC's number is one of theirs */
void engine_pc_config(int ch) { pc_ch1 = (uint8_t)(ch >= 0 && ch < 16 ? ch + 1 : 0); }
int engine_pc_take(int *pattern)
{
    uint8_t n = pc_seen;
    if (n == pc_taken)
        return 0;
    pc_taken = n;
    *pattern = pc_pat;
    return 1;
}
/* A PC that names a pattern: every part cues it for the 909's next bar (at once when stopped) and a chain
 * ends, as turning PRESETS on HOME does. A TR-8S, playing, sends its PC as it switches, 24-35 ms before the new
 * pattern's first note (measured): one or two clocks before the bar line, so the cue plays on that line (seq_test.c
 * test_ext_cue_last_tick). Stopped, it sends it on the pick. ISR: flag writes only */
static void pc_in(int pc)
{
    if (pc >= NPAT || seq_song_playing(&seq) ||       /* a song playing decides itself; the PERF test's */
        seq.pat != pc_pats)                           /* own three patterns are not the project's */
        return;
    seq_chain(&seq, 0, 0);
    seq_cue(&seq, pc);
    pc_pat = (uint8_t)pc;
    pc_seen++;
}

/* ---------------------------------------------------------------- MIDI in --- */
static volatile uint8_t bass_held[NBASS];   /* note held from MIDI, for legato = slide */
static uint8_t brk_held POOL;          /* the break's slices held from MIDI (bit: key) */
int engine_midi_held(int b) { return bass_held[b]; }

/* the notes that came in, for the main loop to record (ui.c note_in_drain), with the step they fell on: by
 * the time the main loop looks, the next one may play. A note often comes with the clock (or the Start) that
 * plays its step, in one block: it gets its step once the sequencer has moved (note_in_stamp), and only then
 * may the main loop have it. Full, the newest is dropped */
#define NOTE_INQ 32u
static volatile uint32_t note_inq[NOTE_INQ] POOL;
static volatile uint8_t note_in_w POOL, note_in_r POOL;
static uint8_t note_in_p POOL;         /* ISR: as note_in_w, the notes not stamped yet with them */
static void note_in_put(int part, int note, int vel, int legato)
{
    uint8_t w = note_in_p;
    int c = seq_cue_of(&seq, part);                     /* stopped, a PC just before it: the pattern it chose */
    if ((uint8_t)(w - note_in_r) >= NOTE_INQ)
        return;
    note_inq[w % NOTE_INQ] = (uint32_t)part | (uint32_t)note << 3 | (uint32_t)vel << 10 |
                             ((uint32_t)(c >= 0 ? c : seq.ppat[part]) & 31u) << 23 | (legato ? 1u << 29 : 0u);
    note_in_p = (uint8_t)(w + 1u);
}
/* after the sequencer's move: playing, the block's notes are on the step and in the pattern that play now;
 * stopped, they keep the pattern they came in on (a PC right behind one is not for it) */
static void note_in_stamp(void)
{
    uint8_t w = note_in_w;
    if (w == note_in_p)
        return;
    for (; w != note_in_p; w++)
        if (seq.playing) {
            uint32_t e = note_inq[w % NOTE_INQ], part = e & 7u;
            note_inq[w % NOTE_INQ] = (e & ~(31u << 23)) | (eng_step[part] & 63u) << 17 | (seq.ppat[part] & 31u) << 23 | 1u << 28;
        }
    __asm__ volatile("" ::: "memory");
    note_in_w = w;
}
int engine_note_take(uint32_t *n)
{
    uint8_t r = note_in_r;
    if (r == note_in_w)
        return 0;
    *n = note_inq[r % NOTE_INQ];
    __asm__ volatile("" ::: "memory");
    note_in_r = (uint8_t)(r + 1u);
    return 1;
}

static void midi_in(uint32_t pkt)
{
    uint8_t st = (uint8_t)(pkt >> 8), d1 = (uint8_t)(pkt >> 16) & 0x7F, d2 = (uint8_t)(pkt >> 24) & 0x7F;
    uint8_t ch = st & 0x0F, ty = st & 0xF0;
    int k, v;
    switch (st) {
    case 0xF8: seq_ext_clock(&seq); return;
    case 0xFA: seq_start(&seq); return;
    case 0xFB: seq_continue(&seq); return;
    case 0xFC: seq_stop(&seq); return;
    default: break;
    }
    if (ty == 0xC0) {
        if (pc_ch1 == ch + 1u)
            pc_in(d1);
        return;
    }
    if (ty == 0xB0) {
        if (d1 == 120 || d1 == 123) {                   /* all sound / notes off: the part's MIDI-held notes */
            for (k = 0; k < NBASS; k++)
                if (seq.ch[TRK_BASS0 + k] == ch && bass_held[k]) {
                    bass303_note_off(&b303[k]);
                    bass_held[k] = 0;
                }
            if (seq.ch[TRK_BRK] == ch) {
                for (k = 0; k < 8; k++)
                    if (brk_held >> k & 1u)
                        breaks_live(&brk, k, 0);
                brk_held = 0;
            }
        } else
            cc_in_put(pkt);                             /* the main loop's (ui.c midicc.c) */
        return;
    }
    if (ty == 0x90 && d2 == 0)
        ty = 0x80;
    for (k = 0; k < NKIT; k++)                          /* each part on its own channel (GLO): the drum */
        if (seq.ch[k] == ch && ty == 0x90) {             /* machines on GM drum notes */
            static const uint8_t GM[NDRUM] = {36, 38, 41, 45, 50, 37, 39, 42, 46, 49, 51};
            static const uint8_t GM8[NDRUM] = {36, 38, 41, 45, 50, 37, 39, 56, 49, 46, 42};
            for (v = 0; v < NDRUM; v++)
                if ((k ? GM8 : GM)[v] == d1) {
                    s_drum(0, k, v, (float)d2 / 127.0f);
                    note_in_put(PART_909 + k, v, d2, 0);
                }
        }
    for (k = 0; k < NBASS; k++)                         /* the 303s: overlapping notes slide */
        if (seq.ch[TRK_BASS0 + k] == ch) {
            if (ty == 0x90) {
                bass303_note_on(&b303[k], d1, d2 >= MIDI_ACCENT, bass_held[k] != 0);
                note_in_put(PART_303A + k, d1, d2, bass_held[k] != 0);
                bass_held[k] = d1;
            } else if (ty == 0x80 && bass_held[k] == d1) {
                bass303_note_off(&b303[k]);
                bass_held[k] = 0;
            }
        }
    if (seq.ch[TRK_BRK] == ch && (ty == 0x90 || ty == 0x80) && d1 >= 36 && d1 <= 43) {   /* the break's slices */
        breaks_live(&brk, d1 - 36, ty == 0x90);
        brk_held = (uint8_t)(ty == 0x90 ? brk_held | 1u << (d1 - 36) : brk_held & ~(1u << (d1 - 36)));
    }
}

/* ---------------------------------------------------------------- render --- */
static void drain(void)
{
    uint32_t r = cq_r, pkt;
    int guard = 64;
    while (r != cq_w) {
        uint32_t c = cq[r % CQ], type = c >> 28, a = (c >> 20) & 0xFFu, b = (c >> 12) & 0xFFu, v = c & 0xFFFu;
        r++;
        if (type < 8u)
            apply_param((int)type, (int)a, (int)b, (int)v);
        else if (type == C_DRUM)
            s_drum(0, (int)a, (int)b, (float)v / 4095.0f);
        else if (type == C_BON && a < NBASS)
            bass303_note_on(&b303[a], (int)b, (int)(v & 1u), (int)((v >> 1) & 1u));
        else if (type == C_BOFF && a < NBASS)
            bass303_note_off(&b303[a]);
        else if (type == C_BRK && !brk_hold)
            breaks_live(&brk, (int)a, (int)b);
    }
    cq_r = r;
    while (guard-- && plat_midi_in(&pkt))
        midi_in(pkt);
}

static float part_peak[NPARTS];
__attribute__((noinline)) static void meter(int p, const float *x, float g, uint32_t n)
{
    uint32_t i;
    float pk = part_peak[p];
    for (i = 0; i < n; i++) {
        float a = fm_fabsf(x[i]) * g;
        if (a > pk)
            pk = a;
    }
    part_peak[p] = pk;
}

/* dry into L and R by the part's pan; the sends stay mono (the reverb and delay make the width) */
/* a mix gain that glides to its target (one pole, ~10 ms) instead of stepping each block, which
 * zippered on quick turns of LEVEL, PAN or a send. cur < 0: never used, takes the target at once
 * (no fade-in at boot); settled, cur IS the target, so the product is the unsmoothed one exactly */
typedef struct { float cur, tgt; } glide_t;
#define GLIDE_A 0.0022651f                                /* 1 - exp(-1 / (10 ms * 44.1 kHz)) */
static void glide_set(glide_t *g, float t)
{
    g->tgt = t;
    if (g->cur < 0.0f)
        g->cur = t;
}
__attribute__((noinline)) static void add_glide(float *dst, const float *src, glide_t *g, uint32_t n)
{
    uint32_t i;
    float c = g->cur, t = g->tgt;
    if (c == t) {
        if (c != 0.0f)
            for (i = 0; i < n; i++)
                dst[i] += src[i] * c;
        return;
    }
    for (i = 0; i < n; i++) {
        c += (t - c) * GLIDE_A;
        dst[i] += src[i] * c;
    }
    if (fm_fabsf(t - c) < 1e-5f)
        c = t;
    g->cur = c;
}
/* each part's gains: dry left and right, its reverb and delay sends, and (drums) the voices' own sends */
enum { GL_L, GL_R, GL_REV, GL_DLY, GL_VREV, GL_VDLY, GL_N };
static glide_t mix_glide[NPARTS][GL_N] = {
    {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}},
    {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}},
    {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}};
static void mix_targets(int p, float g)                     /* g: the part level */
{
    glide_set(&mix_glide[p][GL_L], g * mix_pl[p]);
    glide_set(&mix_glide[p][GL_R], g * mix_pr[p]);
    glide_set(&mix_glide[p][GL_REV], g * mix_rev[p]);
    glide_set(&mix_glide[p][GL_DLY], g * mix_dly[p]);
    glide_set(&mix_glide[p][GL_VREV], g);
    glide_set(&mix_glide[p][GL_VDLY], g);
}

#if X0X_DEBUG
/* development: what one block cost, for the worst-block record (main_fm1.c render_block) */
volatile uint32_t eng_dbg_wait, eng_dbg_nsub;  /* 24 MHz ticks waiting for core 1, stretches */
#endif

/* the mix of one stretch between two events: dry left and right, the reverb and delay sends;
 * t0..tr the 808's scratch, kbuf the break's, mono the 909's kit send */
static float dry_l[256], dry_r[256], rev[256], dly[256], t0[256], t1[256], t2[256], tr[256], kbuf[256], mono[256];

/* a glide applied in place to a buffer that started at zero: buf * c is 0 + buf * c exactly, so this
 * is add_glide(zeros, buf) to the bit (the same steps of c) */
__attribute__((noinline)) static void scale_glide(float *buf, glide_t *g, uint32_t n)
{
    uint32_t i;
    float c = g->cur, t = g->tgt;
    if (c == t) {
        for (i = 0; i < n; i++)
            buf[i] *= c;
        return;
    }
    for (i = 0; i < n; i++) {
        c += (t - c) * GLIDE_A;
        buf[i] *= c;
    }
    if (fm_fabsf(t - c) < 1e-5f)
        c = t;
    g->cur = c;
}

/* the second core's job (or the first's, after its own part, with one core): the 808 into t0..tr
 * and the break into kbuf; arg bit 8: not timed (the cycle counter is the first core's). Nothing
 * here is mixed: the first core does that afterwards, in one core's order */
static int brk_silent_now = 1;
static uint8_t d808_was_active;
static void core2_job(uint32_t arg)
{
    uint32_t n = arg & 0xFFu ? arg & 0xFFu : 256u, i, timed = !(arg & 0x100u), pt = timed ? plat_cycles() : 0;
    d808_was_active = (uint8_t)drum808_active(&d808);
    if (d808_was_active) {                                /* silent, it does nothing (and is not mixed) */
        for (i = 0; i < n; i++)
            t0[i] = t1[i] = t2[i] = tr[i] = 0.0f;
        drum808_render_st(&d808, t0, tr, t1, t2, (int)n);
    } else
        drum808_pan_settle(&d808);
    if (timed) {
        PROF_ADD(PR_808, pt);
        pt = plat_cycles();
    }
    if (!brk_hold) {
        brk_silent_now = breaks_silent(&brk);             /* the render writes zeros: nothing to mix */
        breaks_render(&brk, kbuf, (int)n);
    }
    if (timed)
        PROF_ADD(PR_BRK, pt);
}

/* a drum machine's mix, from its render (L, R, voice sends; mono, its kit send) */
__attribute__((noinline)) static void kit_sends(int b, const float *m, uint32_t n)
{
    add_glide(rev, m, &mix_glide[b][GL_REV], n);
    add_glide(dly, m, &mix_glide[b][GL_DLY], n);
    meter(b, m, mix_level[b], n);
}

/* one stretch: the 909 (into the mix, in place) and the 303s here while the second core renders the
 * 808 and the break; then those are mixed in, in the order one core always used (909, 808, 303 A,
 * 303 B, break): the same sums either way */
static void render_sub(float *out_l, float *out_r, uint32_t n)
{
    float *bb[NBASS] = {out_l, out_r};
    int idle[NBASS], b;
    uint32_t arg = n & 0xFFu, i, pt;
    int on2 = plat_cpu2_run(core2_job, arg | 0x100u);
    for (i = 0; i < n; i++)
        dry_l[i] = dry_r[i] = rev[i] = dly[i] = 0.0f;
    {   /* the 909, straight into the mix: L, R and its voices' sends, then scaled in place */
        PROF_T(p9);
        if (!drum909_active(&d909)) {
            drum909_render(&d909, mono, mono, mono, (int)n);   /* writes nothing; advances the noise */
            drum909_pan_settle(&d909);                    /* silent: pans move at once, no glide */
        } else {
            drum909_render_st(&d909, dry_l, dry_r, rev, dly, (int)n);
            mix_targets(PART_909, mix_level[PART_909]);
            for (i = 0; i < n; i++)                       /* the kit send: the whole machine, both sides */
                mono[i] = (dry_l[i] + dry_r[i]) * 0.5f;   /* (centred: L exactly) */
            scale_glide(dry_l, &mix_glide[PART_909][GL_L], n);   /* then the part's PAN over the kit */
            scale_glide(dry_r, &mix_glide[PART_909][GL_R], n);
            scale_glide(rev, &mix_glide[PART_909][GL_VREV], n);
            scale_glide(dly, &mix_glide[PART_909][GL_VDLY], n);
            kit_sends(PART_909, mono, n);
        }
        PROF_ADD(PR_909, p9);
    }
    for (b = 0; b < NBASS; b++) {
        PROF_T(pb);
        idle[b] = b303[b].idle;                           /* idle: the render writes zeros */
        bass303_render(&b303[b], bb[b], (int)n);
        PROF_ADD(2 + b, pb);
    }
    pt = plat_cycles();
#if X0X_DEBUG
    eng_dbg_nsub++;
    {
        uint32_t w0 = plat_ticks24();
        int failed = on2 && plat_cpu2_wait();
        eng_dbg_wait += plat_ticks24() - w0;
        if (failed)
            on2 = 0;
    }
    if (!on2)
#else
    if (!on2 || plat_cpu2_wait())
#endif
        core2_job(arg);                                   /* one core (or the second failed): here */
    else
        PROF_ADD(PR_808, pt);                             /* what the first core waited for the second */
    if (d808_was_active) {
        mix_targets(PART_808, mix_level[PART_808]);
        add_glide(dry_l, t0, &mix_glide[PART_808][GL_L], n);
        add_glide(dry_r, tr, &mix_glide[PART_808][GL_R], n);
        add_glide(rev, t1, &mix_glide[PART_808][GL_VREV], n);
        add_glide(dly, t2, &mix_glide[PART_808][GL_VDLY], n);
        for (i = 0; i < n; i++)
            t0[i] = (t0[i] + tr[i]) * 0.5f;
        kit_sends(PART_808, t0, n);
    }
    for (b = 0; b < NBASS; b++) {
        int p = PART_303A + b;
        if (idle[b])
            continue;
        mix_targets(p, mix_level[p]);
        add_glide(dry_l, bb[b], &mix_glide[p][GL_L], n);
        add_glide(dry_r, bb[b], &mix_glide[p][GL_R], n);
        add_glide(rev, bb[b], &mix_glide[p][GL_REV], n);
        add_glide(dly, bb[b], &mix_glide[p][GL_DLY], n);
        meter(p, bb[b], mix_level[p], n);
    }
    if (!brk_hold && !brk_silent_now) {
        float g = mix_level[PART_BRK];
        mix_targets(PART_BRK, g);
        add_glide(dry_l, kbuf, &mix_glide[PART_BRK][GL_L], n);
        add_glide(dry_r, kbuf, &mix_glide[PART_BRK][GL_R], n);
        add_glide(rev, kbuf, &mix_glide[PART_BRK][GL_REV], n);
        add_glide(dly, kbuf, &mix_glide[PART_BRK][GL_DLY], n);
        meter(PART_BRK, kbuf, g, n);
    }
    {
        PROF_T(pf);
        fxbus_process_st(&fx, dry_l, dry_r, rev, dly, out_l, out_r, (int)n);
        PROF_ADD(5, pf);
    }
}

void engine_render(int32_t *out_lr, uint32_t n)
{
    static float out_l[256], out_r[256];
    uint32_t done = 0, i;
    float vol = usb_full ? 1.0f : (float)plat_master() / 4096.0f;   /* (FULL: engine_volume) */
    int p;
    if (n > 256u)
        n = 256u;
    eng_prof_frames += n;
    cc_lanes_sent = 0;
    if ((mot_was_on && !mot_on) || mot_release_req) {   /* motion off, or its lanes replaced: knobs back */
        mot_release_req = 0;
        motion_release(&mot);
    }
    mot_was_on = mot_on;
    guard_apply();
    {
        PROF_T(pt);
        drain();
        if (mot_on)
            motion_tick(&mot, n);
        fxbus_set_bpm(&fx, seq_tempo_steady(&seq));   /* (an external clock's, held steady: #51) */
        seq_advance(&seq, 0, &SINK);
        note_in_stamp();
        PROF_ADD(7, pt);
    }
    while (done < n) {
        uint32_t k = seq_until_event(&seq, n - done);
        render_sub(out_l + done, out_r + done, k);
        {
            PROF_T(pt);
            seq_advance(&seq, k, &SINK);
            PROF_ADD(7, pt);
        }
        done += k;
    }
    if (mot_playing && !seq.playing)                     /* stopped: every knob back to its own value */
        motion_release(&mot);
    mot_playing = seq.playing;
    {
        PROF_T(pt);
        master_process_st(&mst, out_l, out_r, (int)n, vol);
        PROF_ADD(6, pt);
    }
    for (i = 0; i < n; i++) {
        float l = out_l[i], r = out_r[i];            /* (out_scale: NORMAL 2^22, Felucca's; LOUD 2^23) */
        l = l > out_lim ? out_lim : l < -out_lim ? -out_lim : l;
        r = r > out_lim ? out_lim : r < -out_lim ? -out_lim : r;
        out_lr[2u * i] = (int32_t)(l * out_scale);
        out_lr[2u * i + 1u] = (int32_t)(r * out_scale);
        if (i & 1u)
            eng_scope[eng_scope_w++ & (SCOPE_N - 1u)] = (int16_t)((out_l[i] + out_r[i]) * 16383.5f);
    }
    for (p = 0; p < NPARTS; p++) {                      /* meters: peak hold, ~300 ms decay at the UI */
        uint32_t q = (uint32_t)(fm_minf(part_peak[p], 1.0f) * 32767.0f);
        if (q > eng_peak[p])
            eng_peak[p] = (uint16_t)q;
        part_peak[p] = 0.0f;
    }
}

/* -------------------------------------------------------------- loops --- */
/* a user loop's length in bars: 1, 2, 4 or 8, whichever puts its tempo nearest 120 BPM
 * inside 80..180 (breaks are recorded at their own tempo; the player stretches to ours) */
static uint8_t loop_bars(uint32_t ns, uint32_t rate)
{
    float sec = (float)ns / (float)(rate ? rate : 22050u), best = 1e9f;
    uint8_t bars = 1, b;
    for (b = 1; b <= 8; b = (uint8_t)(b * 2)) {
        float bpm = (float)b * 240.0f / sec, d = bpm > 120.0f ? bpm - 120.0f : 120.0f - bpm;
        if (bpm >= 80.0f && bpm <= 180.0f && d < best) {
            best = d;
            bars = b;
        }
    }
    return bars;
}

#include "x0x_break_bank.h"              /* tools/gen_break_bank.py: the built-in loops */

static const brk_loop_t *brk_builtin(int k)
{
    static brk_loop_t L[2];
    static int which;
    brk_loop_t *l = &L[which ^= 1];      /* two: A and B are set one after the other */
    if (k < 0 || k >= X0X_NBREAKS)
        return 0;
    l->adpcm = X0X_BREAKS[k].adpcm;
    l->nsamples = X0X_BREAKS[k].n;
    l->rate = X0X_BREAK_RATE;
    l->bars = X0X_BREAKS[k].bars;
    return l;
}

/* the LOOP choices: the built-in bank, then every loop (zone) of the user slots, in order.
 * The list follows uploads: engine_brk_loops() rescans it. */
#define NLOOPS_MAX (X0X_NBREAKS + PLAT_NSLOTS * PLAT_SLOT_ZONES)
static const char *loop_names[NLOOPS_MAX];
static char user_names[PLAT_NSLOTS * PLAT_SLOT_ZONES][8];
static uint8_t loop_slot[NLOOPS_MAX], loop_zone[NLOOPS_MAX];
static int nloops;

static void scan_loops(void)
{
    int i, k, z, u = 0;
    nloops = 0;
    for (i = 0; i < X0X_NBREAKS; i++)
        loop_names[nloops++] = X0X_BREAKS[i].name;
    for (k = 0; k < PLAT_NSLOTS; k++) {                 /* yours: BR1, BR2 ... in order, whatever slot */
        int nz = plat_slot_zones(k);                    /* holds them (the break page packs the list) */
        for (z = 0; z < nz && z < PLAT_SLOT_ZONES; z++) {
            char *n = user_names[k * PLAT_SLOT_ZONES + z];
            int j = 2;
            u++;
            n[0] = 'B';
            n[1] = 'R';
            if (u >= 10)
                n[j++] = (char)('0' + u / 10);
            n[j++] = (char)('0' + u % 10);
            n[j] = 0;
            loop_slot[nloops] = (uint8_t)k;
            loop_zone[nloops] = (uint8_t)z;
            loop_names[nloops++] = n;
        }
    }
}

int engine_brk_nslots(void)
{
    if (!nloops)
        scan_loops();
    return nloops;
}
const char *const *engine_brk_slot_names(void)
{
    if (!nloops)
        scan_loops();
    return loop_names;
}

int engine_brk_slice(void) { return brk.running ? brk.st_slice : -1; }

void engine_brk_state(int *slice, int *bank, int *div, int *running)
{
    *slice = brk.st_slice;
    *bank = brk.st_bank;
    *div = brk.st_div;
    *running = brk.running;
}

/* the loop's outline for the screen: n columns of peak level 0..255 (main loop: decodes the
 * whole loop once, ~20k IMA steps; called when the loop changes, never per frame) */
static const int16_t ISTEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
    22385, 24623, 27086, 29794, 32767};
static const int8_t IIDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
int engine_brk_outline(int which, uint8_t *peaks, int n)
{
    const brk_bank_t *bk = &brk.bank[which & 1];
    uint32_t i, ns = bk->n;
    int32_t pred = 0, idx = 0, col = 0, pk = 0;
    uint32_t per;
    if (!bk->adpcm || !ns || n <= 0)
        return 0;
    per = (ns + (uint32_t)n - 1u) / (uint32_t)n;       /* samples per column (32-bit: no __udivdi3) */
    for (i = 0; i < ns; i++) {
        uint32_t code = (bk->adpcm[i >> 1] >> ((i & 1u) * 4u)) & 15u;
        int32_t st = ISTEP[idx], vd = st >> 3, c;
        if (code & 4u) vd += st;
        if (code & 2u) vd += st >> 1;
        if (code & 1u) vd += st >> 2;
        pred += (code & 8u) ? -vd : vd;
        pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
        idx += IIDX[code & 7u];
        idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
        c = (int32_t)(i / per);
        if (c != col) {
            peaks[col] = (uint8_t)(pk >> 7);
            col = c;
            pk = 0;
        }
        if ((pred < 0 ? -pred : pred) > pk)
            pk = pred < 0 ? -pred : pred;
    }
    peaks[col] = (uint8_t)(pk >> 7);
    for (col++; col < n; col++)
        peaks[col] = 0;
    return 1;
}
float engine_gr_db(void) { return mst.gr_view; }
void engine_master_format(int i, char *buf) { master_format(&mst, i, buf); }

void engine_brk_loops(void)
{
    const brkpart_t *bp = &seq.pat[seq.ppat[TRK_BRK]].brk;
    brk_loop_t L[2];
    int w;
    scan_loops();                                       /* an upload may have changed the user loops */
    brk_hold = 1;                                       /* the ISR skips the break while we rewrite it */
    for (w = 0; w < 2; w++) {
        int slot = w ? bp->slot_b : bp->slot_a;
        uint32_t ns = 0, rate = 0;
        char name[9];
        const uint8_t *d = (slot >= X0X_NBREAKS && slot < nloops)
                               ? plat_slot(loop_slot[slot], loop_zone[slot], &ns, &rate, name) : 0;
        if (d) {
            L[w].adpcm = d;
            L[w].nsamples = ns;
            L[w].rate = rate;
            L[w].bars = loop_bars(ns, rate);
            breaks_set_loop(&brk, w, &L[w]);
        } else {
            breaks_set_loop(&brk, w, brk_builtin(slot < X0X_NBREAKS ? slot : 0));   /* built-in (or an empty user slot: the first) */
        }
    }
    brk_hold = 0;
}

void engine_init(pattern_t *patterns, song_t *song, lane_t *lanes, const sound_t *base)
{
    int p;
    for (p = 0; p < NPARTS * NDRUM; p++)
        prob[p / NDRUM][p % NDRUM] = 100;             /* every step plays, until a lane says */
    drum909_init(&d909);
    drum808_init(&d808);
    bass303_init(&b303[0]);
    bass303_init(&b303[1]);
    breaks_init(&brk);
    fxbus_init(&fx, dly_buf, DLY_LEN);
    master_init(&mst);
    seq_init(&seq, patterns);
    pc_pats = patterns;
    seq.song = song;
    motion_init(&mot, lanes);
    mot.base = mot_base;
    mot.apply = mot_apply;
    mot_base_snd = base;
    for (p = 0; p < NPARTS; p++) {
        mix_level[p] = 1.0f;
        mix_rev[p] = mix_dly[p] = 0.0f;
    }
}
