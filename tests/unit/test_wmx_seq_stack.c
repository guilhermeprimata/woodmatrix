#undef NDEBUG
/* WOODMATRIX v1.0.0 Unit Tests — 16 World Styles (4/4 & 6/8), 4+4 Alterers, Undo, Controls, Flash A/B & UI */
#include "wmx/engine.h"
#include "wmx/storage.h"
#include "wmx/ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_16_world_styles_and_glo_invariants(void)
{
    static wmx_track_t trk, copy;
    uint32_t rng = 0x98765432u;
    wmx_track_init_default(&trk, &rng);

    for (uint8_t style = 0u; style < WMX_STYLE_COUNT; ++style) {
        trk.p[AP_COMPLEXITY] = (int16_t)style;
        trk.p[AP_LENGTH]     = (style == 4u || style == 11u) ? 3 : 2; /* 24 (12/8) & 16 (4/4) */
        for (int trial = 0; trial < 12; ++trial) {
            wmx_gen_full(&trk, &rng);
            uint8_t len = wmx_track_length_steps(&trk);
            assert(len == 8u || len == 12u || len == 16u || len == 24u || len == 32u || len == 64u);
            assert(trk.steps[0].r_flags & WMX_RF_ON);
            for (uint8_t s = 0u; s < len; ++s) {
                uint8_t midi = wmx_step_to_midi(&trk, &trk.steps[s]);
                assert(midi >= 48u && midi <= 84u);
            }
        }
    }

    /* GLO Hold (New Wood/Tone) MUST preserve exact percussion trigger pattern! */
    copy = trk;
    wmx_gen_melody(&trk, &rng);
    for (uint8_t s = 0u; s < WMX_STEPS; ++s) {
        assert((trk.steps[s].r_flags & WMX_RF_ON) == (copy.steps[s].r_flags & WMX_RF_ON));
    }

    wmx_gen_rhythm(&trk, &rng);
    assert(trk.steps[0].r_flags & WMX_RF_ON);
    printf("  [PASS] 16 World Styles (4/4 & 6/8) & GLO Tap/Hold invariants (192 trials)\n");
}

static void test_alterers_strength(void)
{
    static wmx_track_t orig, trk;
    uint32_t rng = 0x5555AAAAu;
    wmx_track_init_default(&orig, &rng);
    orig.p[AP_LENGTH] = 4; /* 32 steps */
    wmx_gen_full(&orig, &rng);

    uint32_t wood_changes[4] = { 0, 0, 0, 0 };
    uint32_t rhy_changes[4]  = { 0, 0, 0, 0 };
    for (int trial = 0; trial < 120; ++trial) {
        for (uint8_t lv = 1u; lv <= 4u; ++lv) {
            trk = orig;
            wmx_alter_melody(&trk, lv, &rng);
            for (uint8_t s = 0u; s < 32u; ++s) {
                if (trk.steps[s].degree  != orig.steps[s].degree  ||
                    trk.steps[s].m_flags != orig.steps[s].m_flags) {
                    wood_changes[lv - 1u]++;
                }
            }
            trk = orig;
            wmx_alter_rhythm(&trk, lv, &rng);
            for (uint8_t s = 0u; s < 32u; ++s) {
                if (trk.steps[s].r_flags != orig.steps[s].r_flags ||
                    trk.steps[s].gate    != orig.steps[s].gate) {
                    rhy_changes[lv - 1u]++;
                }
            }
        }
    }
    assert(wood_changes[3] > wood_changes[0] * 2u);
    assert(rhy_changes[3]  > rhy_changes[0] * 2u);
    printf("  [PASS] 4+4 World Perc Alterers scale cleanly (Wood L1=%u..L4=%u, Groove L1=%u..L4=%u)\n",
           wood_changes[0], wood_changes[3], rhy_changes[0], rhy_changes[3]);
}

static void test_control_map_undo_and_flash(void)
{
    static wmx_engine_t eng, eng2;
    static wmx_ui_t ui;
    static float out[512];
    wmx_engine_init(&eng, 44118u);
    wmx_ui_init(&ui, wmx_hal_display_framebuffer());
    ui.screen = WMX_SCR_PARAMS;

    assert(ui.param_page == PG_GLOBAL);
    eng.live.p[AP_BPM] = 114;
    for (int i = 1; i <= 6; ++i) {
        wmx_ui_on_encoder(&ui, &eng, WMX_ENC_K1, 1);
        assert(eng.live.p[AP_BPM] == 114 + i);
    }
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_SELECT, 1);
    assert(ui.param_page == PG_ENVELOPE);

    /* OCT+ starts PLAY */
    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_PLUS, true);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_PLUS, false);
    wmx_engine_process(&eng, out, 256u);
    assert(eng.playing && ui.screen == WMX_SCR_PLAY);

    int16_t cut0 = eng.live.p[AP_CUTOFF];
    int16_t tun0 = eng.live.p[AP_TUNE];
    int16_t acc0 = eng.live.p[AP_ACCENT];
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_K1, 2);
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_PRESETS, 1);
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_ALGORITHM, 1);
    assert(eng.live.p[AP_CUTOFF] > cut0);
    assert(eng.live.p[AP_TUNE]   > tun0);
    assert(eng.live.p[AP_ACCENT] > acc0);

    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_SELECT, 1);
    assert(ui.screen == WMX_SCR_PARAMS && ui.param_page == PG_GLOBAL);
    int16_t bpm_play = eng.live.p[AP_BPM];
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_K1, 1);
    assert(eng.live.p[AP_BPM] == bpm_play + 1);
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_SELECT, -1);
    assert(ui.screen == WMX_SCR_PLAY);

    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_MINUS, true);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_MINUS, false);
    wmx_engine_process(&eng, out, 256u);
    assert(!eng.playing && ui.screen == WMX_SCR_PARAMS);

    /* REC tap -> PLAY undo */
    wmx_track_t before = eng.live;
    wmx_ui_on_button(&ui, &eng, WMX_BTN_REC, true);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_REC, false);
    wmx_engine_process(&eng, out, 256u);
    assert(memcmp(&before.steps, &eng.live.steps, sizeof(before.steps)) != 0);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_PLAY, true);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_PLAY, false);
    wmx_engine_process(&eng, out, 256u);
    assert(memcmp(&before.steps, &eng.live.steps, sizeof(before.steps)) == 0);

    /* SAVE Hold -> Slots -> Flash A/B */
    wmx_ui_on_button(&ui, &eng, WMX_BTN_SAVE, true);
    wmx_ui_service(&ui, &eng, 750u);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_SAVE, false);
    assert(ui.screen == WMX_SCR_SLOTS);
    wmx_ui_on_encoder(&ui, &eng, WMX_ENC_SELECT, 5);
    assert(ui.slot_cursor == 5u);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_PLUS, true);
    wmx_ui_on_button(&ui, &eng, WMX_BTN_OCT_PLUS, false);
    assert(ui.flash_save_req && eng.bank.slots[5].used == 1u);

    wmx_storage_io_t sio = {
        .read       = wmx_hal_storage_read,
        .erase_slot = wmx_hal_storage_erase_slot,
        .write      = wmx_hal_storage_write,
        .slot_count = (uint32_t)wmx_hal_storage_slot_count()
    };
    assert(wmx_storage_save(&sio, &eng.bank, true) == WMX_STORE_OK);
    assert(wmx_storage_load(&sio, &eng2.bank, NULL));
    assert(eng2.bank.slots[5].used == 1u && eng2.bank.active_slot == 5u);

    for (uint8_t s = 0u; s < WMX_SCR_COUNT; ++s) {
        ui.screen = (wmx_screen_t)s;
        ui.needs_redraw = true;
        wmx_ui_render(&ui, &eng);
        assert(ui.gfx.dirty);
        wmx_gfx_clear_dirty(&ui.gfx);
    }
    for (uint16_t b = 0u; b < WMX_BTN_COUNT; ++b) assert(wmx_ui_btn_led(&ui, &eng, b) <= 3u);
    for (uint16_t k = 0u; k < 27u; ++k) assert(wmx_ui_key_led(&ui, &eng, k) <= 3u);
    printf("  [PASS] Control map, Undo, Save/Load Slots + Flash A/B + all Totem UI screens\n");
}

int main(void)
{
    printf("=== test_wmx_seq_stack (v1.0.0) ===\n");
    test_16_world_styles_and_glo_invariants();
    test_alterers_strength();
    test_control_map_undo_and_flash();
    printf("ALL WOODMATRIX GENERATOR, CONTROL & UI TESTS PASSED!\n");
    return 0;
}
