#undef NDEBUG
/* WOODMATRIX v1.0.0 Unit Tests — 6-Voice Modal Wood/Skin Percussion, Flams & 27-Key CHOP */
#include "wmx/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static double rms_buf(const float *b, uint32_t n)
{
    double e = 0.0;
    for (uint32_t i = 0u; i < n; ++i) {
        assert(isfinite(b[i]));
        e += (double)b[i] * (double)b[i];
    }
    return sqrt(e / (double)(n ? n : 1u));
}

static void test_wood_all_ensembles_and_flams(void)
{
    static wmx_303_t v;
    static wmx_track_t trk;
    static float bl[256], br[256];
    uint32_t rng = 0x574D58u;
    wmx_track_init_default(&trk, &rng);
    wmx_303_init(&v, 44118.0f);

    for (int kit = 0; kit <= 100; kit += 25) {
        trk.p[AP_WAVE]    = (int16_t)kit;
        trk.p[AP_CONTOUR] = 85;
        trk.p[AP_WARM]    = 85;
        trk.p[AP_SATUR]   = 75;
        trk.p[AP_CUTOFF]  = 50;
        wmx_step_t st = {
            .r_flags = (uint8_t)(WMX_BIT_SURDO | WMX_BIT_CONGA | WMX_BIT_CLAVE | WMX_BIT_MARIMBA | WMX_BIT_SHAKER | WMX_BIT_AGOGO | WMX_BIT_ACC),
            .gate = 120u, .degree = 3, .oct = 0, .m_flags = (uint8_t)(WMX_MF_SLIDE | 0x06u)
        };
        wmx_perc_trigger_step(&v, &trk, &st, 5500u);
        assert(v.pend_mask != 0u); /* Real organic flam scheduled 16..25ms after grace note! */
        double pk = 0.0, dc = 0.0;
        for (int b = 0; b < 24; ++b) {
            wmx_perc_render_stereo(&v, &trk, bl, br, 256u);
            for (uint32_t i = 0u; i < 256u; ++i) {
                assert(isfinite(bl[i]) && isfinite(br[i]));
                double a = fmax(fabs(bl[i]), fabs(br[i]));
                if (a > pk) pk = a;
                dc += 0.5 * (bl[i] + br[i]);
            }
        }
        dc /= (24.0 * 256.0);
        assert(pk > 0.08 && pk < 8.0);
        assert(fabs(dc) < 0.15);
    }
    printf("  [PASS] 6-Voice Modal Wood/Skin Percussion across all 5 ensembles + flams (0 NaN)\n");
}

static void test_wood_dynamic_contrast(void)
{
    static wmx_303_t v;
    static wmx_track_t trk;
    static float bl[256], br[256];
    uint32_t rng = 0x123456u;
    wmx_track_init_default(&trk, &rng);
    wmx_303_init(&v, 44118.0f);

    wmx_step_t sg = { .r_flags = (uint8_t)(WMX_BIT_SURDO | WMX_BIT_GHOST), .gate = 45u, .degree = 0, .oct = 0, .m_flags = 0u };
    wmx_perc_trigger_step(&v, &trk, &sg, 5500u);
    double r_ghost = 0.0;
    for (int b = 0; b < 8; ++b) { wmx_perc_render_stereo(&v, &trk, bl, br, 256u); r_ghost += rms_buf(bl, 256u); }

    wmx_303_all_off(&v);
    wmx_step_t sa = { .r_flags = (uint8_t)(WMX_BIT_SURDO | WMX_BIT_ACC), .gate = 124u, .degree = 0, .oct = 0, .m_flags = 0u };
    wmx_perc_trigger_step(&v, &trk, &sa, 5500u);
    double r_acc = 0.0;
    for (int b = 0; b < 8; ++b) { wmx_perc_render_stereo(&v, &trk, bl, br, 256u); r_acc += rms_buf(bl, 256u); }

    assert(r_acc > r_ghost * 1.15);
    printf("  [PASS] Surdo/Djembe dynamic contrast (ghost=%.3f -> acc=%.3f)\n", r_ghost / 8.0, r_acc / 8.0);
}

static void test_chop_all_27_keys(void)
{
    static wmx_engine_t eng;
    static float out[512];
    wmx_engine_init(&eng, 44118u);
    assert(wmx_engine_post_play(&eng, true));
    for (int b = 0; b < 180; ++b) wmx_engine_process(&eng, out, 256u);

    for (uint16_t k = 0u; k < 27u; ++k) {
        int8_t wi = wmx_key_to_white_idx(k);
        int8_t bi = wmx_key_to_black_idx(k);
        assert(wi >= 0 || bi >= 0);
        wmx_chop_set_keys(&eng.chop, (1u << k), (wi >= 0) ? (uint8_t)wi : 255u, (bi >= 0) ? (uint8_t)bi : 255u);
        for (int b = 0; b < 35; ++b) {
            wmx_engine_process(&eng, out, 256u);
            for (uint32_t i = 0u; i < 512u; ++i) {
                assert(isfinite(out[i]));
                assert(fabsf(out[i]) <= 0.985f);
            }
        }
    }
    wmx_chop_set_keys(&eng.chop, 0u, 255u, 255u);
    wmx_engine_process(&eng, out, 256u);
    for (uint32_t i = 0u; i < 512u; ++i) assert(isfinite(out[i]));
    printf("  [PASS] All 27 CHOP keys finite & peak <= 0.985\n");
}

int main(void)
{
    printf("=== test_wmx_dsp_synth (v1.0.0 Modal Wood/Skin Percussion & CHOP) ===\n");
    test_wood_all_ensembles_and_flams();
    test_wood_dynamic_contrast();
    test_chop_all_27_keys();
    printf("ALL WOODMATRIX PERCUSSION & CHOP TESTS PASSED!\n");
    return 0;
}
