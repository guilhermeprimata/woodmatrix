/* WOODMATRIX v2.0.0 - 200-Track TB-303 Offline Acoustic & Speaker-Safety Verifier */
#include "wmx/engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_u16(FILE *f, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)(v & 0xFFu), (uint8_t)(v >> 8) };
    fwrite(b, 1u, 2u, f);
}
static void write_u32(FILE *f, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu),
                     (uint8_t)((v >> 16) & 0xFFu), (uint8_t)(v >> 24) };
    fwrite(b, 1u, 4u, f);
}

typedef struct {
    double rms_db;
    double peak;
    double sub35_rel_db;
    double mf_rel_db;
    double hi45_rel_db;
    double dc;
    int    nans;
    int    hard_clips;
} wmx_metrics_t;

static wmx_metrics_t audit_generated_track(uint32_t seed, bool rand_params, const char *wav_path)
{
    static wmx_engine_t eng;
    const uint32_t sr = 44118u;
    wmx_engine_init(&eng, sr);
    eng.rng = seed;
    if (rand_params) wmx_gen_randomize_params(&eng.live, &eng.rng);
    wmx_gen_full(&eng.live, &eng.rng);
    wmx_engine_sync_hardware(&eng);
    eng.playing = true;

    float inv = 1.0f / (float)sr;
    wmx_svf_t lp35, hp90, lp360, hp4500;
    wmx_svf_reset(&lp35); wmx_svf_reset(&hp90); wmx_svf_reset(&lp360); wmx_svf_reset(&hp4500);
    wmx_svf_set_g(&lp35,   wmx_g_of(35.0f,   inv), 1.4142f);
    wmx_svf_set_g(&hp90,   wmx_g_of(90.0f,   inv), 1.4142f);
    wmx_svf_set_g(&lp360,  wmx_g_of(360.0f,  inv), 1.4142f);
    wmx_svf_set_g(&hp4500, wmx_g_of(4500.0f, inv), 1.4142f);

    const uint32_t total_frames = sr * 4u;
    FILE *f = wav_path ? fopen(wav_path, "wb") : NULL;
    if (f) {
        uint32_t db = total_frames * 4u;
        fwrite("RIFF", 1u, 4u, f); write_u32(f, 36u + db);
        fwrite("WAVE", 1u, 4u, f);
        fwrite("fmt ", 1u, 4u, f); write_u32(f, 16u); write_u16(f, 1u); write_u16(f, 2u);
        write_u32(f, sr); write_u32(f, sr * 4u); write_u16(f, 4u); write_u16(f, 16u);
        fwrite("data", 1u, 4u, f); write_u32(f, db);
    }

    float blk[512];
    int16_t pcm[512];
    wmx_metrics_t m;
    memset(&m, 0, sizeof(m));
    double e_tot = 0.0, e_sub35 = 0.0, e_mf = 0.0, e_hi = 0.0, dc_sum = 0.0;
    uint32_t cnt = 0u, rem = total_frames;

    while (rem > 0u) {
        uint32_t n = (rem > 256u) ? 256u : rem;
        wmx_engine_process(&eng, blk, n);
        for (uint32_t i = 0u; i < n; ++i) {
            float l = blk[2u * i], r = blk[2u * i + 1u];
            if (!isfinite(l) || !isfinite(r)) { m.nans++; continue; }
            float a = fmaxf(fabsf(l), fabsf(r));
            if (a > m.peak) m.peak = a;
            if (a > 0.999f) m.hard_clips++;
            float mono = 0.5f * (l + r);
            dc_sum += mono;
            e_tot += (double)mono * (double)mono;
            wmx_svf_run(&lp35, mono);
            wmx_svf_run(&hp90, mono);
            wmx_svf_run(&lp360, hp90.hp);
            wmx_svf_run(&hp4500, mono);
            e_sub35 += (double)lp35.lp * (double)lp35.lp;
            e_mf    += (double)lp360.lp * (double)lp360.lp;
            e_hi    += (double)hp4500.hp * (double)hp4500.hp;
            pcm[2u * i]      = (int16_t)(wmx_clampf(l, -1.0f, 1.0f) * 32767.0f);
            pcm[2u * i + 1u] = (int16_t)(wmx_clampf(r, -1.0f, 1.0f) * 32767.0f);
            cnt++;
        }
        if (f) fwrite(pcm, sizeof(int16_t), n * 2u, f);
        rem -= n;
    }
    if (f) fclose(f);

    m.rms_db       = 10.0 * log10(e_tot / (double)(cnt ? cnt : 1u) + 1e-12);
    m.sub35_rel_db = 10.0 * log10((e_sub35 + 1e-12) / (e_tot + 1e-12));
    m.mf_rel_db    = 10.0 * log10((e_mf + 1e-12) / (e_tot + 1e-12));
    m.hi45_rel_db  = 10.0 * log10((e_hi + 1e-12) / (e_tot + 1e-12));
    m.dc           = fabs(dc_sum / (double)(cnt ? cnt : 1u));
    return m;
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : NULL;
    int fails = 0;
    double min_rms = 0.0, max_rms = -99.0, worst_pk = 0.0, min_mf = 0.0, max_sub35 = -99.0;

    printf("=== WOODMATRIX v2.0.0: 200-Track TB-303 Acid Line Acoustic Audit ===\n");
    for (int i = 0; i < 200; ++i) {
        char pbuf[256];
        const char *wav = NULL;
        if (dir && i < 6) {
            snprintf(pbuf, sizeof(pbuf), "%s/acid303_demo_%02d.wav", dir, i);
            wav = pbuf;
        }
        wmx_metrics_t m = audit_generated_track(0x3030001u + (uint32_t)i * 7919u, (i & 1) != 0, wav);
        if (m.rms_db < min_rms) min_rms = m.rms_db;
        if (m.rms_db > max_rms) max_rms = m.rms_db;
        if (m.peak > worst_pk) worst_pk = m.peak;
        if (m.mf_rel_db < min_mf) min_mf = m.mf_rel_db;
        if (m.sub35_rel_db > max_sub35) max_sub35 = m.sub35_rel_db;

        bool ok = (m.nans == 0) && (m.hard_clips == 0) && (m.peak <= 0.985) &&
                  (m.rms_db >= -15.8 && m.rms_db <= -5.5) &&
                  (m.sub35_rel_db <= -10.0) && (m.mf_rel_db >= -16.0) && (m.dc < 0.005);
        if (!ok) {
            printf("  [FAIL] #%03d rms=%6.2f pk=%.4f sub35=%6.2f mf90_360=%6.2f dc=%.4f nans=%d\n",
                   i, m.rms_db, m.peak, m.sub35_rel_db, m.mf_rel_db, m.dc, m.nans);
            fails++;
        }
        if (wav) printf("  [WAV] %-40s rms=%6.2f dBFS peak=%.4f mf=%6.2f dB\n", wav, m.rms_db, m.peak, m.mf_rel_db);
    }
    printf("Summary (200 generated acid tracks, FM1 SPK): RMS=[%.2f .. %.2f] dBFS, MaxPeak=%.4f, WorstSub35=%.2f dB, MinMF90_360=%.2f dB, Fails=%d\n",
           min_rms, max_rms, worst_pk, max_sub35, min_mf, fails);
    if (fails > 0) return 1;
    printf("WOODMATRIX v2.0.0 200-TRACK ACOUSTIC VERIFY: 100%% PASS!\n");
    return 0;
}
