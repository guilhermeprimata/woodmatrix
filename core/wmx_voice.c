/* WOODMATRIX v1.0.0 - 6-Voice Modal/Physical Organic Percussion Synthesizer (FM-1_754)
 * Voices:
 *  1. Surdo / Djembe / Cajon Low (circular membrane fundamental + 1.59x J11 mode + box snap)
 *  2. Conga / Bongo / Darbuka (open + slap bimodal skin resonator)
 *  3. Rosewood Clave / Woodblock (2-mode free-free bar 1.0x + 2.76x high-Q resonator)
 *  4. Tuned Marimba-Log / Balafon (melodic pentatonic wooden bar 1.0x + 3.98x overtone)
 *  5. Shekere / Caxixi / Multi-tooth Guiro (shaped granular bead bursts & scrapes)
 *  6. Agogo / Mambo Bell / Triangle (dual-pitch inharmonic metallic bell)
 */
#include "wmx/voice.h"
#include <string.h>

float wmx_sin_tab[256];

void wmx_dsp_tables_init(void)
{
    static bool done = false;
    if (done) return;
    done = true;
    const float k2pi = 6.283185307f;
    for (uint32_t i = 0u; i < 256u; ++i) {
        float x = (float)i * (1.0f / 256.0f);
        /* Fast Bhaskara / Taylor sin on [0..2pi) without pulling libm double */
        float a = x * k2pi;
        float s = 1.0f;
        if (a > 3.14159265f) { a -= 3.14159265f; s = -1.0f; }
        if (a > 1.57079633f) { a = 3.14159265f - a; }
        float a2 = a * a;
        float sv = a * (1.0f - a2 * (0.16666667f - a2 * (0.00833333f - a2 * 0.00019841f)));
        wmx_sin_tab[i] = s * sv;
    }
}

static const uint8_t k_penta_semi[8] = { 0u, 2u, 3u, 5u, 7u, 10u, 12u, 14u };

static void trigger_mask_now(wmx_303_t *v, const wmx_track_t *trk,
                             uint8_t mask, uint8_t vel_u8, int8_t deg, uint8_t mflags)
{
    float vel = wmx_clampf((float)vel_u8 * (1.0f / 127.0f), 0.25f, 1.0f);
    if (mask & WMX_BIT_ACC)   vel = wmx_clampf(vel * 1.24f, 0.35f, 1.18f);
    if (mask & WMX_BIT_GHOST) vel *= 0.48f;

    v->last_hit_mask = (uint8_t)(mask & WMX_RF_ON);

    if (mask & WMX_BIT_SURDO) {
        v->su_ph1   = 0.0f;
        v->su_ph2   = 0.0f;
        v->su_env   = 1.0f;
        v->su_penv  = 1.0f;
        v->su_click = 1.0f;
        v->su_vel   = vel;
        v->ui_accent_flash = wmx_clampf(v->ui_accent_flash + ((mask & WMX_BIT_ACC) ? 0.85f : 0.42f), 0.0f, 1.0f);
    }
    if (mask & WMX_BIT_CONGA) {
        v->co_ph1  = 0.0f;
        v->co_ph2  = 0.0f;
        v->co_env  = 1.0f;
        v->co_penv = 1.0f;
        v->co_slap = ((mflags & 0x02u) || (mask & WMX_BIT_ACC)) ? 1u : 0u;
        v->co_vel  = vel;
    }
    if (mask & WMX_BIT_CLAVE) {
        v->cl_ph1 = 0.0f;
        v->cl_ph2 = 0.0f;
        v->cl_env = 1.0f;
        v->cl_vel = vel;
    }
    if (mask & WMX_BIT_MARIMBA) {
        uint8_t root = (trk->root >= 48u && trk->root <= 64u) ? trk->root : 55u;
        uint8_t d = (uint8_t)wmx_clampi((int)deg, 0, 7);
        float note = (float)(root + k_penta_semi[d]);
        v->ma_hz    = wmx_midi_hz(note);
        v->ma_ph1   = 0.0f;
        v->ma_ph2   = 0.0f;
        v->ma_env   = 1.0f;
        v->ma_m2env = 1.0f;
        v->ma_vel   = vel;
    }
    if (mask & WMX_BIT_SHAKER) {
        v->sh_env = 1.0f;
        v->sh_vel = vel;
        v->sh_guiro_ph = 0.0f;
        v->sh_mode = (trk->scale == 14u || (mflags & 0x08u)) ? 1u : 0u; /* Multi-tooth guiro in Cumbia! */
    }
    if (mask & WMX_BIT_AGOGO) {
        v->ag_ph1 = 0.0f;
        v->ag_ph2 = 0.0f;
        v->ag_ph3 = 0.0f;
        v->ag_env = 1.0f;
        v->ag_vel = vel;
        v->ag_hi  = ((mflags & 0x04u) || (mask & WMX_BIT_ACC)) ? 1u : 0u;
    }
}

void wmx_303_init(wmx_303_t *v, float sr)
{
    memset(v, 0, sizeof(*v));
    wmx_dsp_tables_init();
    v->sr = (sr >= 8000.0f) ? sr : 44118.0f;
    v->inv_sr = 1.0f / v->sr;
    v->rng = 0x574D5831u;
    v->ma_hz = 220.0f;
    v->sm_cut  = 50.0f;
    v->sm_skin = 72.0f;
    v->sm_wood = 68.0f;
    v->sm_flam = 35.0f;
    v->sm_acc  = 68.0f;
    v->sm_tune = 0.0f;
    wmx_svf_set_g(&v->co_bp, wmx_g_of(920.0f,  v->inv_sr), 0.75f);
    wmx_svf_set_g(&v->cl_bp, wmx_g_of(2450.0f, v->inv_sr), 0.55f);
    wmx_svf_set_g(&v->sh_bp, wmx_g_of(5400.0f, v->inv_sr), 0.85f);
    wmx_svf_set_g(&v->ag_bp, wmx_g_of(1800.0f, v->inv_sr), 0.70f);
    wmx_svf_set_g(&v->dj_l,  wmx_g_of(16000.0f, v->inv_sr), 1.414f);
    wmx_svf_set_g(&v->dj_r,  wmx_g_of(16000.0f, v->inv_sr), 1.414f);
}

void wmx_303_set_speaker(wmx_303_t *v, uint8_t mode) { if (v) v->speaker_mode = mode ? 1u : 0u; }
void wmx_303_note_off(wmx_303_t *v) { (void)v; }

void wmx_303_all_off(wmx_303_t *v)
{
    if (!v) return;
    v->su_env = v->co_env = v->cl_env = v->ma_env = v->sh_env = v->ag_env = 0.0f;
    v->pend_mask = 0u; v->pend_rem = 0u; v->last_hit_mask = 0u;
}

void wmx_303_note_on(wmx_303_t *v, uint8_t midi_note, bool accent, bool slide)
{
    wmx_track_t dummy;
    memset(&dummy, 0, sizeof(dummy));
    dummy.root = 55u;
    uint8_t m = WMX_BIT_SURDO | WMX_BIT_CLAVE | WMX_BIT_MARIMBA;
    if (accent) m |= WMX_BIT_ACC;
    trigger_mask_now(v, &dummy, m, accent ? 120u : 90u, (int8_t)(midi_note % 8u), slide ? WMX_MF_SLIDE : 0u);
}

void wmx_perc_trigger_step(wmx_303_t *v, const wmx_track_t *trk, const wmx_step_t *st, uint32_t step_len)
{
    if (!v || !trk || !st) return;
    uint8_t mask = st->r_flags;
    if (!(mask & WMX_RF_ON)) return;

    float flam_boost = (float)wmx_clampi(trk->p[AP_DECAY], 0, 100) * 0.01f;
    bool has_flam = ((st->m_flags & WMX_MF_SLIDE) != 0u) ||
                    (flam_boost > 0.65f && (mask & (WMX_BIT_CONGA | WMX_BIT_CLAVE)) && (wmx_rng_next(&v->rng) & 3u) == 0u);

    uint32_t micro = (uint32_t)wmx_clampi((int)st->oct, 0, 10) * (uint32_t)(v->sr * 0.0016f); /* 0..16ms humanize */
    if (micro > step_len / 3u) micro = step_len / 3u;

    if (has_flam) {
        /* Fire soft organic grace-note immediately, then schedule main stroke 16..24ms later! */
        uint8_t grace_v = (uint8_t)wmx_clampi((int)st->gate / 2, 32, 68);
        trigger_mask_now(v, trk, (uint8_t)(mask & ~(WMX_BIT_ACC)), grace_v, st->degree, st->m_flags);
        uint32_t flam_ms = 16u + (wmx_rng_next(&v->rng) % 10u); /* 16..25 ms */
        v->pend_rem    = (uint32_t)(v->sr * 0.001f * (float)flam_ms);
        v->pend_mask   = mask;
        v->pend_vel    = st->gate;
        v->pend_deg    = (uint8_t)wmx_clampi((int)st->degree, 0, 7);
        v->pend_mflags = st->m_flags;
        v->ui_slide_amt = 0.85f;
    } else if (micro > 0u) {
        v->pend_rem    = micro;
        v->pend_mask   = mask;
        v->pend_vel    = st->gate;
        v->pend_deg    = (uint8_t)wmx_clampi((int)st->degree, 0, 7);
        v->pend_mflags = st->m_flags;
    } else {
        trigger_mask_now(v, trk, mask, st->gate, st->degree, st->m_flags);
    }
}

void wmx_perc_render_stereo(wmx_303_t *v, const wmx_track_t *trk, float *out_l, float *out_r, uint32_t n)
{
    if (!v || !trk || !out_l || !out_r || n == 0u) return;

    const float kit_mod = (float)wmx_clampi(trk->p[AP_WAVE],    0, 100) * 0.01f;
    const float mallet  = (float)wmx_clampi(trk->p[AP_CONTOUR], 0, 100) * 0.01f;
    const float body_r  = (float)wmx_clampi(trk->p[AP_WARM],    0, 100) * 0.01f;
    const float tape_g  = (float)wmx_clampi(trk->p[AP_SATUR],   0, 100) * 0.01f;
    const float skin_dc = (float)wmx_clampi(trk->p[AP_ENV_A],   0, 100) * 0.01f;
    const float wood_dc = (float)wmx_clampi(trk->p[AP_ENV_D],   0, 100) * 0.01f;
    const float shak_dc = (float)wmx_clampi(trk->p[AP_ENV_S],   0, 100) * 0.01f;
    const float tight   = (float)wmx_clampi(trk->p[AP_ENV_R],   0, 100) * 0.01f;
    const float damp_m  = 1.25f - tight * 0.65f;

    /* Per-sample exponential decay coefficients */
    const float su_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.14f + skin_dc * 0.34f) * damp_m));
    const float su_pdec = wmx_exp2((-1.44269504f * v->inv_sr) / 0.022f);
    const float su_cdec = wmx_exp2((-1.44269504f * v->inv_sr) / 0.0045f);
    const float co_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.065f + skin_dc * 0.19f) * damp_m));
    const float co_pdec = wmx_exp2((-1.44269504f * v->inv_sr) / 0.016f);
    const float cl_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.016f + wood_dc * 0.048f) * damp_m));
    const float ma_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.11f + wood_dc * 0.28f) * damp_m));
    const float ma_d2   = wmx_exp2((-1.44269504f * v->inv_sr) / 0.026f);
    const float sh_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.028f + shak_dc * 0.095f) * damp_m));
    const float ag_dec  = wmx_exp2((-1.44269504f * v->inv_sr) / ((0.075f + wood_dc * 0.18f) * damp_m));

    float tune_mul = 1.0f;
    float dj_mode  = 0.0f; /* -1=LP, 0=bypass, +1=HP */
    float blk_pk   = 0.0f;

    for (uint32_t i = 0u; i < n; ++i) {
        /* Pending organic flam or microtimed stroke */
        if (v->pend_mask != 0u) {
            if (v->pend_rem == 0u) {
                uint8_t pm = v->pend_mask; v->pend_mask = 0u;
                trigger_mask_now(v, trk, pm, v->pend_vel, (int8_t)v->pend_deg, v->pend_mflags);
            } else {
                v->pend_rem--;
            }
        }

        if (v->ctrl_left == 0u) {
            v->ctrl_left = WMX_CTRL_BLOCK;
            const float sm = 0.18f;
            v->sm_cut  += ((float)wmx_clampi(trk->p[AP_CUTOFF],  0, 100) - v->sm_cut)  * sm;
            v->sm_skin += ((float)wmx_clampi(trk->p[AP_RESO],    0, 100) - v->sm_skin) * sm;
            v->sm_wood += ((float)wmx_clampi(trk->p[AP_ENVMOD],  0, 100) - v->sm_wood) * sm;
            v->sm_flam += ((float)wmx_clampi(trk->p[AP_DECAY],   0, 100) - v->sm_flam) * sm;
            v->sm_acc  += ((float)wmx_clampi(trk->p[AP_ACCENT],  0, 100) - v->sm_acc)  * sm;
            v->sm_tune += ((float)wmx_clampi(trk->p[AP_TUNE],  -12,  12) - v->sm_tune) * sm;

            tune_mul = wmx_exp2(v->sm_tune * (1.0f / 12.0f));

            /* Bipolar live tone filter on K1 */
            if (v->sm_cut < 47.0f) {
                dj_mode = -1.0f;
                float fc = 260.0f * wmx_exp2((v->sm_cut / 47.0f) * 5.8f);
                wmx_svf_set_g(&v->dj_l, wmx_g_of(fc, v->inv_sr), 1.05f);
                wmx_svf_set_g(&v->dj_r, wmx_g_of(fc, v->inv_sr), 1.05f);
            } else if (v->sm_cut > 53.0f) {
                dj_mode = 1.0f;
                float fc = 120.0f * wmx_exp2(((v->sm_cut - 53.0f) / 47.0f) * 5.5f);
                wmx_svf_set_g(&v->dj_l, wmx_g_of(fc, v->inv_sr), 1.10f);
                wmx_svf_set_g(&v->dj_r, wmx_g_of(fc, v->inv_sr), 1.10f);
            } else {
                dj_mode = 0.0f;
            }

            v->ui_cutoff_norm  = v->sm_cut * 0.01f;
            v->ui_reso_norm    = v->sm_skin * 0.01f;
            v->ui_accent_flash *= 0.90f;
            v->ui_slide_amt    *= 0.88f;
        }
        v->ctrl_left--;

        float wn = wmx_rng_f(&v->rng) * 2.0f - 1.0f;
        float sl = 0.0f, sr_out = 0.0f;
        float skin_g = 0.65f + (v->sm_skin * 0.0085f);
        float wood_g = 0.60f + (v->sm_wood * 0.0085f);

        /* 1. SURDO / DJEMBE / CAJON LOW (centered for punchy low-end clarity) */
        if (v->su_env > 0.0005f) {
            float f0 = (62.0f + kit_mod * 28.0f) * tune_mul;
            float f_now = f0 * (1.0f + v->su_penv * (0.95f + mallet * 0.70f));
            v->su_ph1 += f_now * v->inv_sr; if (v->su_ph1 >= 1.0f) v->su_ph1 -= 1.0f;
            v->su_ph2 += (f_now * 1.593f) * v->inv_sr; if (v->su_ph2 >= 1.0f) v->su_ph2 -= 1.0f;
            float fund = wmx_sin_phase(v->su_ph1);
            float j11  = wmx_sin_phase(v->su_ph2) * (0.24f + body_r * 0.28f) * v->su_penv;
            float palm = wn * v->su_click * (0.22f + mallet * 0.35f);
            float su   = (fund + j11 + palm) * v->su_env * v->su_vel * skin_g * 0.92f;
            /* Subtle warm harmonic boost so Surdo/Djembe hits hard on the FM-1 micro-speaker! */
            su = wmx_tanh(su * (1.15f + body_r * 0.45f));
            sl += su; sr_out += su;
            v->su_env   *= su_dec;
            v->su_penv  *= su_pdec;
            v->su_click *= su_cdec;
        }

        /* 2. CONGA / BONGO / DARBUKA (slightly left-of-center pan) */
        if (v->co_env > 0.0005f) {
            float base_c = (v->co_slap ? 285.0f : 205.0f) + kit_mod * 95.0f;
            float fc = base_c * tune_mul * (1.0f + v->co_penv * (v->co_slap ? 0.65f : 0.32f));
            v->co_ph1 += fc * v->inv_sr; if (v->co_ph1 >= 1.0f) v->co_ph1 -= 1.0f;
            v->co_ph2 += (fc * 2.14f) * v->inv_sr; if (v->co_ph2 >= 1.0f) v->co_ph2 -= 1.0f;
            wmx_svf_run(&v->co_bp, wn * v->co_penv);
            float slap_n = v->co_bp.bp * (v->co_slap ? (0.48f + mallet * 0.35f) : 0.14f);
            float co = (wmx_sin_phase(v->co_ph1) + 0.30f * wmx_sin_phase(v->co_ph2) * v->co_penv + slap_n)
                       * v->co_env * v->co_vel * skin_g * 0.62f;
            sl += co * 0.62f; sr_out += co * 0.38f;
            v->co_env  *= co_dec;
            v->co_penv *= co_pdec;
        }

        /* 3. ROSEWOOD CLAVE / WOODBLOCK (right-of-center crisp 2-mode bar) */
        if (v->cl_env > 0.0005f) {
            float fcl = (1920.0f + kit_mod * 680.0f) * tune_mul;
            v->cl_ph1 += fcl * v->inv_sr; if (v->cl_ph1 >= 1.0f) v->cl_ph1 -= 1.0f;
            v->cl_ph2 += (fcl * 2.756f) * v->inv_sr; if (v->cl_ph2 >= 1.0f) v->cl_ph2 -= 1.0f;
            float cl = (wmx_sin_phase(v->cl_ph1) + 0.34f * mallet * wmx_sin_phase(v->cl_ph2) * v->cl_env)
                       * v->cl_env * v->cl_vel * wood_g * 0.56f;
            sl += cl * 0.38f; sr_out += cl * 0.62f;
            v->cl_env *= cl_dec;
        }

        /* 4. TUNED MARIMBA-LOG / BALAFON (warm resonant gourd + 3.98x overtone, stereo drift) */
        if (v->ma_env > 0.0005f) {
            float fm = v->ma_hz * tune_mul;
            v->ma_ph1 += fm * v->inv_sr; if (v->ma_ph1 >= 1.0f) v->ma_ph1 -= 1.0f;
            v->ma_ph2 += (fm * 3.98f) * v->inv_sr; if (v->ma_ph2 >= 1.0f) v->ma_ph2 -= 1.0f;
            float hit = (wmx_sin_phase(v->ma_ph1) * (1.0f + body_r * 0.30f)
                         + wmx_sin_phase(v->ma_ph2) * (0.18f + mallet * 0.35f) * v->ma_m2env)
                        * v->ma_env * v->ma_vel * wood_g * 0.64f;
            sl += hit * 0.56f; sr_out += hit * 0.44f;
            v->ma_env   *= ma_dec;
            v->ma_m2env *= ma_d2;
        }

        /* 5. SHEKERE / CAXIXI / MULTI-TOOTH GUIRO (organic stereo granular shaker) */
        if (v->sh_env > 0.0005f) {
            wmx_svf_run(&v->sh_bp, wn);
            float shape = 1.0f;
            if (v->sh_mode) {
                /* Multi-tooth guiro scrape modulation (~58 Hz teeth!) */
                v->sh_guiro_ph += 58.0f * v->inv_sr;
                if (v->sh_guiro_ph >= 1.0f) v->sh_guiro_ph -= 1.0f;
                shape = 0.30f + 0.70f * (v->sh_guiro_ph < 0.45f ? 1.0f : 0.15f);
            }
            float sh = v->sh_bp.bp * v->sh_env * v->sh_vel * shape * 0.44f;
            sl += sh * 0.36f; sr_out += sh * 0.64f;
            v->sh_env *= sh_dec;
        }

        /* 6. AGOGO / MAMBO BELL / TRIANGLE (dual-pitch inharmonic metallic shimmer) */
        if (v->ag_env > 0.0005f) {
            float fa = (v->ag_hi ? 940.0f : 695.0f) * tune_mul * (0.90f + kit_mod * 0.25f);
            v->ag_ph1 += fa * v->inv_sr;          if (v->ag_ph1 >= 1.0f) v->ag_ph1 -= 1.0f;
            v->ag_ph2 += (fa * 1.505f) * v->inv_sr; if (v->ag_ph2 >= 1.0f) v->ag_ph2 -= 1.0f;
            v->ag_ph3 += (fa * 2.240f) * v->inv_sr; if (v->ag_ph3 >= 1.0f) v->ag_ph3 -= 1.0f;
            float bell = (0.55f * wmx_sin_phase(v->ag_ph1)
                        + 0.32f * wmx_sin_phase(v->ag_ph2)
                        + 0.22f * wmx_sin_phase(v->ag_ph3)) * v->ag_env * v->ag_vel * wood_g * 0.42f;
            sl += bell * 0.66f; sr_out += bell * 0.34f;
            v->ag_env *= ag_dec;
        }

        /* Warm analog preamp tape coloration */
        float pre_drv = 1.05f + tape_g * 0.95f + v->sm_acc * 0.0035f;
        sl     = wmx_tanh(sl     * pre_drv);
        sr_out = wmx_tanh(sr_out * pre_drv);

        /* Live Bipolar Tone Filter */
        if (dj_mode < -0.5f) {
            wmx_svf_run(&v->dj_l, sl);     sl     = v->dj_l.lp;
            wmx_svf_run(&v->dj_r, sr_out); sr_out = v->dj_r.lp;
        } else if (dj_mode > 0.5f) {
            wmx_svf_run(&v->dj_l, sl);     sl     = v->dj_l.hp;
            wmx_svf_run(&v->dj_r, sr_out); sr_out = v->dj_r.hp;
        }

        out_l[i] = sl * 1.25f;
        out_r[i] = sr_out * 1.25f;

        float a = wmx_absf(sl); float b = wmx_absf(sr_out);
        float pk = (a > b) ? a : b;
        if (pk > blk_pk) blk_pk = pk;
        if (++v->scope_div >= 3u) {
            v->scope_div = 0u;
            int sv = (int)(0.5f * (sl + sr_out) * 115.0f);
            v->scope[v->scope_w & (WMX_SCOPE_LEN - 1u)] = (int8_t)wmx_clampi(sv, -127, 127);
            v->scope_w++;
        }
    }
    v->peak = v->peak * 0.68f + blk_pk * 0.32f;
}

void wmx_303_render(wmx_303_t *v, const wmx_track_t *trk, float *out_mono, uint32_t n)
{
    float tl[WMX_MAX_BLOCK], tr[WMX_MAX_BLOCK];
    uint32_t done = 0u;
    while (done < n) {
        uint32_t sub = n - done;
        if (sub > WMX_MAX_BLOCK) sub = WMX_MAX_BLOCK;
        wmx_perc_render_stereo(v, trk, tl, tr, sub);
        for (uint32_t i = 0u; i < sub; ++i) out_mono[done + i] = 0.5f * (tl[i] + tr[i]);
        done += sub;
    }
}
