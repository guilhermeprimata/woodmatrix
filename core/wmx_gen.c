/* WOODMATRIX v1.0.0 - 16 World & Tribal Polyrhythmic Percussion Styles + 4+4 Alterers */
#include "wmx/voice.h"
#include <string.h>

const wmx_param_info_t wmx_param_info[AP_COUNT] = {
    /* Page 0: GLOBAL */
    { "BPM",     65, 180, 116 },
    { "SWING",   50,  75,  56 },
    { "LENGTH",   0,   5,   2 }, /* 0=8, 1=12(6/8), 2=16, 3=24(12/8), 4=32, 5=64 */
    { "STYLE",    0,  15,   0 },
    /* Page 1: ENVELOPE */
    { "SKIN DC",  0, 100,  60 },
    { "WOOD DC",  0, 100,  58 },
    { "SHAK DC",  0, 100,  46 },
    { "TIGHT",    0, 100,  38 },
    /* Page 2: ASPECT */
    { "KIT MOD",  0, 100,  25 },
    { "MALLET",   0, 100,  62 },
    { "BODY",     0, 100,  68 },
    { "TAPE",     0, 100,  32 },
    /* Page 3: PATTERN */
    { "DENSITY", 15, 100,  68 },
    { "POLY",     0, 100,  52 },
    { "FLAMS",    0, 100,  42 },
    { "CHAOS",    0, 100,  34 },
    /* Page 4: AUDIO */
    { "COMP",     0, 100,  38 },
    { "DRIVE",    0, 100,  24 },
    { "ROOM",     0, 100,  28 },
    { "DELAY",    0, 100,  18 },
    /* 6 Live PLAY Knobs */
    { "FILTER",   0, 100,  50 },
    { "SKIN WT",  0, 100,  74 },
    { "WOOD LV",  0, 100,  70 },
    { "FLAM LV",  0, 100,  38 },
    { "TUNING", -12,  12,   0 },
    { "ACCENT",   0, 100,  68 }
};

static const char *const k_style_names[WMX_STYLE_COUNT] = {
    "SON 3-2", "RUMBA",   "BOSSA",   "SAMBA",
    "AFRO6/8", "TRIBAL",  "ORGHSE",  "NYABING",
    "MAQSUM",  "CAJON",   "AFROHSE", "BALAFON",
    "MICROW",  "BAIAO",   "CUMBIA",  "EUCLID"
};

typedef struct {
    uint16_t surdo;
    uint16_t conga;
    uint16_t clave;
    uint16_t marimba;
    uint16_t shaker;
    uint16_t agogo;
    uint8_t  def_bpm;
    uint8_t  def_swing;
    uint8_t  def_kit;
    uint8_t  def_len_idx; /* 1=12, 2=16, 3=24, 4=32 */
} wmx_style_def_t;

static const wmx_style_def_t k_styles[WMX_STYLE_COUNT] = {
    /* 0: SON 3-2 (Cuban Clave 0,3,6,10,12 + Tumbao Conga + Mambo Bell) */
    { 0x0441u, 0x4A4Au, 0x1449u, 0x0421u, 0x5555u, 0x2525u, 114u, 54u, 22u, 2u },
    /* 1: RUMBA Guaguanco (Clave 0,3,7,10,12 + Slap Congas + Shekere) */
    { 0x0841u, 0xD294u, 0x1489u, 0x0821u, 0xAAAAu, 0x4949u, 112u, 58u, 30u, 2u },
    /* 2: BOSSA / Partido Alto (Surdo 0,3,4,7,8,11,12,15 + Rim Clave + Caxixi) */
    { 0x9999u, 0x4040u, 0x44A9u, 0x1041u, 0xFFFFu, 0x0410u, 126u, 54u, 45u, 2u },
    /* 3: SAMBA Batucada (Surdo 1/2 + Tamborim Clave + Agogo + Shaker) */
    { 0x5555u, 0xA4A4u, 0x252Du, 0x0101u, 0xFFFFu, 0x6D6Du, 106u, 60u, 50u, 2u },
    /* 4: AFRO 6/8 (12/8 West African Bell 0,2,4,5,7,9,11 + Djembe + Balafon!) */
    { 0x0249u, 0x0594u, 0x0AB5u, 0x0655u, 0x0FFFu, 0x0AB5u, 122u, 52u, 10u, 3u },
    /* 5: TRIBAL Techno (4/4 Driving Surdo + Rolling Conga + Woodblocks) */
    { 0x1111u, 0x4AD4u, 0x0824u, 0x2222u, 0x5555u, 0x0404u, 128u, 52u, 85u, 4u },
    /* 6: ORGHSE Organic House (Deep Cajon + Warm Marimba + Caxixi) */
    { 0x1111u, 0x2490u, 0x0408u, 0x1441u, 0xEEEEu, 0x0040u, 120u, 57u, 62u, 4u },
    /* 7: NYABINGHI Roots Dub (Heartbeat Funde + Repeater Conga + Shaker) */
    { 0x0303u, 0x4890u, 0x0404u, 0x0140u, 0xAAAAu, 0x1010u,  78u, 60u, 18u, 2u },
    /* 8: MAQSUM Darbuka (Doum-Tak-Tak-Doum-Tak 0,2,6,8,12) */
    { 0x0101u, 0x1044u, 0x2222u, 0x0001u, 0x5555u, 0x1454u, 118u, 52u, 72u, 2u },
    /* 9: CAJON Flamenco (Acoustic Cajon Bass-Slap + Palmas Clave) */
    { 0x0441u, 0x4110u, 0x5252u, 0x0000u, 0x4444u, 0x0000u, 108u, 56u, 66u, 2u },
    /* 10: AFROHSE Afro-House (Log Drum Marimba + Driving Shaker + Syncopated Conga) */
    { 0x1111u, 0x2948u, 0x0840u, 0x4A29u, 0xFFFFu, 0x0208u, 122u, 55u, 15u, 4u },
    /* 11: BALAFON Interlocking Pentatonic Ostinato */
    { 0x0441u, 0x2088u, 0x1249u, 0xDB6Du, 0x5555u, 0x0924u, 116u, 54u, 12u, 3u },
    /* 12: MICROW Minimal Micro-Wood (Crisp Euclidean Claves + Sub Log) */
    { 0x1011u, 0x0420u, 0x4925u, 0x2082u, 0x2424u, 0x0802u, 125u, 53u, 80u, 4u },
    /* 13: BAIAO Brazilian Zabumba + Triangle Agogo */
    { 0x4949u, 0x2020u, 0x0404u, 0x0808u, 0x5555u, 0xBDBDu, 104u, 58u, 48u, 2u },
    /* 14: CUMBIA Tumba + Multi-tooth Guacharaca Scrape + Cowbell */
    { 0x0909u, 0x4444u, 0x0000u, 0x0202u, 0x7777u, 0x1111u,  96u, 54u, 35u, 2u },
    /* 15: EUCLID Polyrhythmic 5/16 + 7/16 + 3/16 Wood Matrix */
    { 0x0841u, 0x2492u, 0x4A52u, 0x9249u, 0x5555u, 0x1248u, 120u, 55u, 40u, 4u }
};

uint8_t wmx_track_length_steps(const wmx_track_t *t)
{
    static const uint8_t k_lens[6] = { 8u, 12u, 16u, 24u, 32u, 64u };
    int idx = t ? wmx_clampi(t->p[AP_LENGTH], 0, 5) : 2;
    return k_lens[idx];
}

const char *wmx_scale_name(uint8_t scale)
{
    return k_style_names[scale % WMX_STYLE_COUNT];
}

uint8_t wmx_step_to_midi(const wmx_track_t *t, const wmx_step_t *st)
{
    static const uint8_t k_p[8] = { 0u, 2u, 3u, 5u, 7u, 10u, 12u, 14u };
    if (!t || !st) return 55u;
    uint8_t root = (t->root >= 48u && t->root <= 60u) ? t->root : 55u;
    if (st->r_flags & WMX_BIT_MARIMBA) return (uint8_t)(root + k_p[wmx_clampi(st->degree, 0, 7)]);
    if (st->r_flags & WMX_BIT_SURDO)   return 48u;
    if (st->r_flags & WMX_BIT_CONGA)   return 52u;
    if (st->r_flags & WMX_BIT_CLAVE)   return 55u;
    if (st->r_flags & WMX_BIT_AGOGO)   return 58u;
    return 60u;
}

static void build_perc_pattern(wmx_track_t *t, uint32_t *rng)
{
    uint8_t st_idx = (uint8_t)wmx_clampi(t->p[AP_COMPLEXITY], 0, (int)WMX_STYLE_COUNT - 1);
    t->scale = st_idx;
    const wmx_style_def_t *sd = &k_styles[st_idx];
    uint8_t len = wmx_track_length_steps(t);
    int dens  = wmx_clampi(t->p[AP_DENSITY], 15, 100);
    int poly  = wmx_clampi(t->p[AP_RANGE],    0, 100);
    int flams = wmx_clampi(t->p[AP_SLIDE],    0, 100);
    int chaos = wmx_clampi(t->p[AP_CHAOS],    0, 100);

    uint8_t bar_mod = (len == 12u || len == 24u) ? 12u : 16u;
    uint8_t deg_walk = (uint8_t)wmx_rng_range(rng, 4u);

    for (uint8_t s = 0u; s < WMX_STEPS; ++s) {
        wmx_step_t *st = &t->steps[s];
        uint8_t b = (uint8_t)(s % bar_mod);
        uint16_t bit = (uint16_t)(1u << (b & 15u));
        uint8_t mask = 0u;
        uint8_t mf   = 0u;

        if (sd->surdo   & bit) mask |= WMX_BIT_SURDO;
        if (sd->conga   & bit) mask |= WMX_BIT_CONGA;
        if (sd->clave   & bit) mask |= WMX_BIT_CLAVE;
        if (sd->marimba & bit) mask |= WMX_BIT_MARIMBA;
        if (sd->shaker  & bit) mask |= WMX_BIT_SHAKER;
        if (sd->agogo   & bit) mask |= WMX_BIT_AGOGO;

        /* Polyrhythm & Syncopation (AP_RANGE) injects 3-against-4 / 5-against-16 accents & marimba */
        if (poly > 25 && ((s % 3u) == 0u) && (int)wmx_rng_range(rng, 100u) < (poly - 15) / 2) {
            mask |= (s & 1u) ? WMX_BIT_CONGA : WMX_BIT_CLAVE;
        }
        if (poly > 45 && ((s % 5u) == 0u) && (int)wmx_rng_range(rng, 100u) < (poly - 30) / 2) {
            mask |= WMX_BIT_MARIMBA;
        }

        /* Density thinning or enrichment */
        if (dens < 55 && b != 0u && (int)wmx_rng_range(rng, 100u) > dens + 25) {
            mask &= (uint8_t)(WMX_BIT_SURDO | WMX_BIT_CLAVE);
        } else if (dens > 78 && (int)wmx_rng_range(rng, 100u) < (dens - 62)) {
            mask |= WMX_BIT_SHAKER;
        }

        /* Bar-end organic turnaround fill */
        if (len >= 16u && s >= (uint8_t)(len - 4u) && (int)wmx_rng_range(rng, 100u) < (30 + chaos / 2)) {
            mask |= WMX_BIT_CONGA;
            if (s == (uint8_t)(len - 1u)) { mask |= WMX_BIT_SURDO; mf |= WMX_MF_SLIDE; }
        }

        /* Organic Flams & Slaps */
        if ((mask & (WMX_BIT_CONGA | WMX_BIT_CLAVE)) && (int)wmx_rng_range(rng, 100u) < (flams / 3)) {
            mf |= WMX_MF_SLIDE;
        }
        if ((mask & WMX_BIT_CONGA) && ((b == 4u || b == 12u || (wmx_rng_next(rng) & 3u) == 0u))) {
            mf |= 0x02u; /* Slap tone */
        }
        if ((mask & WMX_BIT_AGOGO) && ((s & 2u) == 0u)) {
            mf |= 0x04u; /* High agogo bell */
        }
        if (st_idx == 14u) mf |= 0x08u; /* Multi-tooth guiro */

        /* Musical Marimba/Balafon pentatonic contour */
        if (mask & WMX_BIT_MARIMBA) {
            if ((s & 3u) == 0u) deg_walk = (uint8_t)((deg_walk + 2u) % 6u);
            else deg_walk = (uint8_t)((deg_walk + 1u + wmx_rng_range(rng, 3u)) % 8u);
        }

        if (b == 0u && !(mask & WMX_RF_ON)) mask |= WMX_BIT_SURDO;
        if (b == 0u || ((mask & WMX_BIT_CLAVE) && (b == 6u || b == 10u))) mask |= WMX_BIT_ACC;
        else if ((mask & WMX_RF_ON) && (b & 1u) && (int)wmx_rng_range(rng, 100u) < (20 + chaos / 3)) mask |= WMX_BIT_GHOST;

        st->r_flags = mask;
        st->gate    = (mask & WMX_BIT_ACC) ? (uint8_t)(108u + wmx_rng_range(rng, 18u))
                    : ((mask & WMX_BIT_GHOST) ? (uint8_t)(48u + wmx_rng_range(rng, 22u))
                    : (uint8_t)(78u + wmx_rng_range(rng, 28u)));
        st->degree  = (int8_t)deg_walk;
        st->oct     = (int8_t)((flams > 15 && b != 0u) ? (int)wmx_rng_range(rng, (uint32_t)(1 + flams / 18)) : 0);
        st->m_flags = mf;
    }
    /* Step 0 always grounded! */
    if (!(t->steps[0].r_flags & WMX_RF_ON)) t->steps[0].r_flags |= WMX_BIT_SURDO;
}

void wmx_gen_randomize_params(wmx_track_t *t, uint32_t *rng)
{
    if (!t || !rng) return;
    uint8_t st = (uint8_t)wmx_rng_range(rng, WMX_STYLE_COUNT);
    const wmx_style_def_t *sd = &k_styles[st];
    t->p[AP_COMPLEXITY] = (int16_t)st;
    t->scale            = st;
    t->root             = (uint8_t)(50u + wmx_rng_range(rng, 10u));
    t->p[AP_BPM]        = (int16_t)wmx_clampi((int)sd->def_bpm + (int)wmx_rng_range(rng, 11u) - 5, 65, 180);
    t->p[AP_SWING]      = (int16_t)wmx_clampi((int)sd->def_swing + (int)wmx_rng_range(rng, 7u) - 3, 50, 75);
    t->p[AP_LENGTH]     = (int16_t)sd->def_len_idx;
    t->p[AP_WAVE]       = (int16_t)wmx_clampi((int)sd->def_kit + (int)wmx_rng_range(rng, 21u) - 10, 0, 100);
    t->p[AP_CONTOUR]    = (int16_t)(38 + (int)wmx_rng_range(rng, 52u));
    t->p[AP_WARM]       = (int16_t)(42 + (int)wmx_rng_range(rng, 48u));
    t->p[AP_SATUR]      = (int16_t)(18 + (int)wmx_rng_range(rng, 45u));
    t->p[AP_DENSITY]    = (int16_t)(48 + (int)wmx_rng_range(rng, 44u));
    t->p[AP_RANGE]      = (int16_t)(25 + (int)wmx_rng_range(rng, 65u));
    t->p[AP_SLIDE]      = (int16_t)(20 + (int)wmx_rng_range(rng, 65u));
    t->p[AP_CHAOS]      = (int16_t)(18 + (int)wmx_rng_range(rng, 58u));
    t->p[AP_CUTOFF]     = 50;
}

void wmx_gen_full(wmx_track_t *t, uint32_t *rng)
{
    if (t) t->reserved = WMX_ORIGIN_GEN;
    if (!t || !rng) return;
    t->root = (uint8_t)(50u + wmx_rng_range(rng, 10u));
    build_perc_pattern(t, rng);
}

void wmx_gen_rhythm(wmx_track_t *t, uint32_t *rng)
{
    if (!t || !rng) return;
    build_perc_pattern(t, rng);
}

/* GLO Hold: New organic ensemble material/tuning/marimba pitches while preserving exact rhythm triggers! */
void wmx_gen_melody(wmx_track_t *t, uint32_t *rng)
{
    if (!t || !rng) return;
    t->root          = (uint8_t)(48u + wmx_rng_range(rng, 12u));
    t->p[AP_WAVE]    = (int16_t)wmx_rng_range(rng, 101u);
    t->p[AP_CONTOUR] = (int16_t)(30 + (int)wmx_rng_range(rng, 66u));
    t->p[AP_WARM]    = (int16_t)(35 + (int)wmx_rng_range(rng, 60u));
    t->p[AP_ENV_A]   = (int16_t)(35 + (int)wmx_rng_range(rng, 55u));
    t->p[AP_ENV_D]   = (int16_t)(30 + (int)wmx_rng_range(rng, 60u));
    for (uint8_t s = 0u; s < WMX_STEPS; ++s) {
        t->steps[s].degree = (int8_t)wmx_rng_range(rng, 8u);
        if (wmx_rng_range(rng, 100u) < 40u) t->steps[s].m_flags ^= 0x06u; /* Flip conga slap / agogo hi-lo */
    }
}

/* FX/SEL/ENV/LFO: 4 progressive Marimba/Ensemble/Flam alterers (Weak -> Strong) */
void wmx_alter_melody(wmx_track_t *t, uint8_t level_1_4, uint32_t *rng)
{
    if (!t || !rng) return;
    uint8_t lv = (uint8_t)wmx_clampi((int)level_1_4, 1, 4);
    uint8_t len = wmx_track_length_steps(t);
    int prob = lv * 20;
    t->p[AP_WAVE] = (int16_t)wmx_clampi(t->p[AP_WAVE] + (int)wmx_rng_range(rng, (uint32_t)(lv * 10u + 1u)) - (int)(lv * 5u), 0, 100);
    for (uint8_t s = 0u; s < len; ++s) {
        if ((int)wmx_rng_range(rng, 100u) < prob) {
            t->steps[s].degree = (int8_t)((t->steps[s].degree + 1 + (int)wmx_rng_range(rng, (uint32_t)(lv + 1u))) % 8);
            if (lv >= 2u && (t->steps[s].r_flags & (WMX_BIT_CONGA | WMX_BIT_CLAVE))) {
                t->steps[s].m_flags ^= WMX_MF_SLIDE;
            }
            if (lv >= 3u) t->steps[s].m_flags ^= 0x06u;
        }
    }
}

/* HOME/SAVE/ARP/SEQ: 4 progressive Polyrhythm/Groove alterers (Weak -> Strong) */
void wmx_alter_rhythm(wmx_track_t *t, uint8_t level_1_4, uint32_t *rng)
{
    if (!t || !rng) return;
    uint8_t lv = (uint8_t)wmx_clampi((int)level_1_4, 1, 4);
    uint8_t len = wmx_track_length_steps(t);
    uint8_t flips = (uint8_t)(lv * 2u + (len >= 32u ? lv : 0u));
    for (uint8_t k = 0u; k < flips; ++k) {
        uint8_t s = (uint8_t)(1u + wmx_rng_range(rng, (uint32_t)(len > 1u ? len - 1u : 1u)));
        uint8_t bit = (uint8_t)(1u << wmx_rng_range(rng, 6u));
        t->steps[s].r_flags ^= bit;
        t->steps[s].gate = (uint8_t)(65u + wmx_rng_range(rng, 58u));
        if (lv >= 3u) t->steps[s].r_flags ^= WMX_BIT_ACC;
    }
    if (!(t->steps[0].r_flags & WMX_RF_ON)) t->steps[0].r_flags |= WMX_BIT_SURDO;
}

void wmx_track_init_default(wmx_track_t *t, uint32_t *rng)
{
    memset(t, 0, sizeof(*t));
    for (int i = 0; i < AP_COUNT; ++i) t->p[i] = wmx_param_info[i].def;
    t->root = 55u;
    t->scale = 0u;
    wmx_gen_full(t, rng);
}


/* Groove INSPIRE / POLISH: preserves user's recorded downbeat & drum/perc skeleton (~75%),
 * adds ghost notes, crisp hats/shakers, microtiming humanize, rolls/flams & bar-4 fill! */
void wmx_gen_inspire(wmx_track_t *t, const wmx_track_t *user_src, uint32_t *rng)
{
    if (!t || !user_src || !rng) return;
    *t = *user_src;
    uint8_t len = wmx_track_length_steps(t);
    uint8_t active = 0u;
    for (uint8_t s = 0u; s < len; ++s) {
        if (user_src->steps[s].r_flags & WMX_RF_ON) active++;
    }
    if (active == 0u) {
        wmx_gen_full(t, rng);
        t->reserved = WMX_ORIGIN_INSPIRED;
        return;
    }
    for (uint8_t s = 0u; s < len; ++s) {
        wmx_step_t *st = &t->steps[s];
        uint8_t m = (uint8_t)(st->r_flags & WMX_RF_ON);
        if (m) {
            if ((s & 3u) == 0u && wmx_rng_range(rng, 100u) < 60u) st->r_flags |= WMX_BIT_ACC;
            if ((s & 1u) && wmx_rng_range(rng, 100u) < 35u) st->m_flags |= WMX_MF_SLIDE;
        } else {
            /* Add pocket hats/shakers or ghost hits without overwriting user skeleton */
            if (((s & 1u) == 0u) && wmx_rng_range(rng, 100u) < 42u) {
                st->r_flags = (uint8_t)(WMX_BIT_SHAKER | WMX_BIT_GHOST);
                st->gate    = (uint8_t)(52u + wmx_rng_range(rng, 26u));
            } else if ((s >= len - 3u) && wmx_rng_range(rng, 100u) < 62u) {
                st->r_flags = (uint8_t)(WMX_BIT_CONGA | WMX_BIT_ACC);
                st->gate    = 106u;
                st->m_flags |= WMX_MF_SLIDE;
            }
        }
    }
    t->reserved = WMX_ORIGIN_INSPIRED;
}
