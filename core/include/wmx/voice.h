/* WOODMATRIX v1.0.0 - 6-Voice Modal/Physical Organic Percussion Engine & 16 World Styles */
#ifndef WMX_VOICE_H
#define WMX_VOICE_H

#include "wmx/dsp.h"

#define WMX_SCOPE_LEN 128u

typedef struct {
    float    sr, inv_sr;
    uint8_t  speaker_mode;
    uint32_t rng;

    /* 1. SURDO / DJEMBE / CAJON LOW (circular membrane fundamental + 1.59x J11 overtone) */
    float    su_ph1, su_ph2, su_env, su_penv, su_vel, su_click;

    /* 2. CONGA / BONGO / DARBUKA (open + slap bimodal skin resonator) */
    float    co_ph1, co_ph2, co_env, co_penv, co_vel;
    uint8_t  co_slap;
    wmx_svf_t co_bp;

    /* 3. ROSEWOOD CLAVE / WOODBLOCK (2-mode free-free bar 1.0x + 2.76x resonator) */
    float    cl_ph1, cl_ph2, cl_env, cl_vel;
    wmx_svf_t cl_bp;

    /* 4. TUNED MARIMBA-LOG / BALAFON (melodic 1.0x + 3.98x arch overtone + mallet) */
    float    ma_ph1, ma_ph2, ma_env, ma_m2env, ma_vel, ma_hz;

    /* 5. SHEKERE / CAXIXI / MULTI-TOOTH GUIRO (shaped granular bead bursts) */
    float    sh_env, sh_vel, sh_guiro_ph;
    uint8_t  sh_mode;
    wmx_svf_t sh_bp;

    /* 6. AGOGO / MAMBO BELL / TRIANGLE (dual-pitch inharmonic metallic bell) */
    float    ag_ph1, ag_ph2, ag_ph3, ag_env, ag_vel;
    uint8_t  ag_hi;
    wmx_svf_t ag_bp;

    /* Live Bipolar Tone Filter (K1 during PLAY) */
    wmx_svf_t dj_l, dj_r;

    /* Organic Flam (12..28ms) & Microtiming Delay Queue */
    uint32_t pend_rem;
    uint8_t  pend_mask;
    uint8_t  pend_vel;
    uint8_t  pend_deg;
    uint8_t  pend_mflags;

    /* Smoothed live performance params */
    float    sm_cut, sm_skin, sm_wood, sm_flam, sm_acc, sm_tune;
    uint32_t ctrl_left;

    /* UI & Reactive Totem Telemetry */
    uint8_t  last_hit_mask;
    float    ui_cutoff_norm;
    float    ui_reso_norm;
    float    ui_accent_flash;
    float    ui_slide_amt;
    float    peak;
    int8_t   scope[WMX_SCOPE_LEN];
    uint32_t scope_w, scope_div;
} wmx_303_t;

void wmx_303_init(wmx_303_t *v, float sr);
void wmx_303_set_speaker(wmx_303_t *v, uint8_t mode);
void wmx_303_note_on(wmx_303_t *v, uint8_t midi_note, bool accent, bool slide);
void wmx_perc_trigger_step(wmx_303_t *v, const wmx_track_t *trk, const wmx_step_t *st, uint32_t step_len);
void wmx_303_note_off(wmx_303_t *v);
void wmx_303_all_off(wmx_303_t *v);
void wmx_303_render(wmx_303_t *v, const wmx_track_t *trk, float *out_mono, uint32_t n);
void wmx_perc_render_stereo(wmx_303_t *v, const wmx_track_t *trk, float *out_l, float *out_r, uint32_t n);

/* ---------- 16-Style World Percussion Generator & 4+4 Alterers ---------- */
uint8_t     wmx_track_length_steps(const wmx_track_t *t);
uint8_t     wmx_step_to_midi(const wmx_track_t *t, const wmx_step_t *st);
const char *wmx_scale_name(uint8_t scale);
void        wmx_track_init_default(wmx_track_t *t, uint32_t *rng);

void wmx_gen_randomize_params(wmx_track_t *t, uint32_t *rng);
void wmx_gen_full(wmx_track_t *t, uint32_t *rng);
void wmx_gen_rhythm(wmx_track_t *t, uint32_t *rng);
void wmx_gen_inspire(wmx_track_t *t, const wmx_track_t *user_src, uint32_t *rng);
void wmx_gen_melody(wmx_track_t *t, uint32_t *rng);
void wmx_alter_melody(wmx_track_t *t, uint8_t level_1_4, uint32_t *rng);
void wmx_alter_rhythm(wmx_track_t *t, uint8_t level_1_4, uint32_t *rng);

#endif
