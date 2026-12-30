/* WOODMATRIX DSP primitives - pure float32, zero double, zero heap (pi32v2 safe) */
#ifndef WMX_DSP_H
#define WMX_DSP_H

#include "wmx/types.h"
#include <math.h>

#define WMX_PI      3.14159265f
#define WMX_TWO_PI  6.28318531f
#define WMX_DENORM  1e-15f

static inline float wmx_minf(float a, float b) { return a < b ? a : b; }
static inline float wmx_maxf(float a, float b) { return a > b ? a : b; }
static inline float wmx_clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
static inline float wmx_absf(float x) { return x < 0.0f ? -x : x; }
static inline int   wmx_clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* Pade tanh approximation */
static inline float wmx_tanh(float x)
{
    if (x >= 3.0f) return 1.0f;
    if (x <= -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float wmx_soft_clip(float x) { return wmx_tanh(x); }

/* PolyBLEP residual for band-limited sawtooth transitions */
static inline float wmx_polyblep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    } else if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* 2^x fast polynomial approximation */
static inline float wmx_exp2(float x)
{
    if (x < -100.0f) return 0.0f;
    if (x > 100.0f) x = 100.0f;
    float fl = (float)(int32_t)x;
    if (fl > x) fl -= 1.0f;
    float f = x - fl;
    int32_t k = (int32_t)fl + 127;
    if (k <= 0) return 0.0f;
    if (k >= 255) k = 254;
    float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
    union { float fl; uint32_t u; } s;
    s.u = (uint32_t)k << 23;
    return p * s.fl;
}

static inline float wmx_log2(float x)
{
    union { float f; uint32_t u; } v;
    v.f = x;
    float e = (float)((int32_t)((v.u >> 23) & 255u) - 127);
    v.u = (v.u & 0x007FFFFFu) | 0x3F800000u;
    float m = v.f;
    return e + (-1.7417939f + (2.8212026f + (-1.4699568f + (0.44717955f - 0.056570851f * m) * m) * m) * m);
}

static inline float wmx_midi_hz(float note) { return 440.0f * wmx_exp2((note - 69.0f) * (1.0f / 12.0f)); }
static inline float wmx_db_to_lin(float db) { return wmx_exp2(db * 0.16609640f); }

static inline uint32_t wmx_rng_next(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x ? x : 0x9E3779B9u;
    return *s;
}
static inline float wmx_rng_f(uint32_t *s) { return (float)(wmx_rng_next(s) & 0xFFFFFFu) * (1.0f / 16777216.0f); }
static inline uint32_t wmx_rng_range(uint32_t *s, uint32_t n) { return n ? (wmx_rng_next(s) >> 8) % n : 0u; }

/* ---------- TPT state-variable filter (Zavalishin) ---------- */
typedef struct { float ic1, ic2, a1, a2, a3, k; float lp, bp, hp; } wmx_svf_t;

static inline void wmx_svf_reset(wmx_svf_t *f) { f->ic1 = f->ic2 = 0.0f; f->lp = f->bp = f->hp = 0.0f; }
static inline void wmx_svf_set_g(wmx_svf_t *f, float g, float k)
{
    f->k = k;
    f->a1 = 1.0f / (1.0f + g * (g + k));
    f->a2 = g * f->a1;
    f->a3 = g * f->a2;
}
static inline float wmx_g_of(float fc, float inv_sr)
{
    float f = fc;
    if (f < 10.0f) f = 10.0f;
    if (f > 0.45f / inv_sr) f = 0.45f / inv_sr;
    return tanf(WMX_PI * f * inv_sr);
}
static inline void wmx_svf_set(wmx_svf_t *f, float fc, float k, float sr)
{
    wmx_svf_set_g(f, wmx_g_of(fc, 1.0f / sr), k);
}
static inline void wmx_svf_run(wmx_svf_t *f, float x)
{
    float v3 = x - f->ic2;
    float v1 = f->a1 * f->ic1 + f->a2 * v3;
    float v2 = f->ic2 + f->a2 * f->ic1 + f->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    f->lp = v2; f->bp = v1; f->hp = x - f->k * v1 - v2;
}
static inline void wmx_svf_step(wmx_svf_t *f, float x, float *lp, float *bp, float *hp)
{
    wmx_svf_run(f, x);
    if (lp) *lp = f->lp;
    if (bp) *bp = f->bp;
    if (hp) *hp = f->hp;
}

static inline float wmx_onepole_a(float fc, float inv_sr) { return 1.0f - wmx_exp2(-WMX_TWO_PI * fc * inv_sr * 1.44269504f); }

extern float wmx_sin_tab[256];
static inline float wmx_sin_phase(float p)
{
    float idx = p * 256.0f;
    int32_t i0 = (int32_t)idx;
    float fr = idx - (float)i0;
    i0 &= 255;
    float a = wmx_sin_tab[i0], b = wmx_sin_tab[(i0 + 1) & 255];
    return a + (b - a) * fr;
}

void wmx_dsp_tables_init(void);

#endif
