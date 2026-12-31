/* WOODMATRIX v2.0.0 - ACID NEON UI Screens, Animations, Control System & 41-LED Matrix */
#include "wmx/ui.h"
#include <stdio.h>
#include <string.h>

static const char *const k_page_names[PG_COUNT] = {
    "GLOBAL", "ENVELOPE", "ASPECT", "PATTERN", "AUDIO"
};
static const uint16_t k_page_cols[PG_COUNT] = {
    AN_CYN, AN_GRN, AN_YEL, AN_MAG, AN_ORG
};
static const char *const k_len_names[6] = { "8 STP", "12 6/8", "16STP", "2412/8", "32STP", "64STP" };

static const wmx_acid_param_t k_page_map[PG_COUNT][4] = {
    { AP_BPM,     AP_SWING,   AP_LENGTH, AP_COMPLEXITY }, /* GLOBAL */
    { AP_ENV_A,   AP_ENV_D,   AP_ENV_S,  AP_ENV_R      }, /* ENVELOPE */
    { AP_WAVE,    AP_CONTOUR, AP_WARM,   AP_SATUR      }, /* ASPECT */
    { AP_DENSITY, AP_RANGE,   AP_SLIDE,  AP_CHAOS      }, /* PATTERN */
    { AP_COMP,    AP_DIST,    AP_REVERB, AP_DELAY      }  /* AUDIO */
};

static void fmt_slot(char *dst, uint8_t s)
{
    s %= WMX_SLOTS;
    dst[0] = (char)('A' + (s / 8u));
    dst[1] = (char)('1' + (s % 8u));
    dst[2] = '\0';
}

static void fmt_val(const wmx_track_t *t, wmx_acid_param_t p, char *buf, size_t cap)
{
    int v = (int)t->p[p];
    switch (p) {
    case AP_BPM:    snprintf(buf, cap, "%d", v); break;
    case AP_SWING:  snprintf(buf, cap, "%d%%", v); break;
    case AP_LENGTH: snprintf(buf, cap, "%s", k_len_names[wmx_clampi(v, 0, 5)]); break;
    case AP_COMPLEXITY:
        snprintf(buf, cap, "%.6s", wmx_scale_name((uint8_t)wmx_clampi(v, 0, (int)WMX_STYLE_COUNT - 1)));
        break;
    case AP_WAVE:
        if (v < 20)      snprintf(buf, cap, "AFRO");
        else if (v < 45) snprintf(buf, cap, "LATN");
        else if (v < 70) snprintf(buf, cap, "SMBA");
        else if (v < 88) snprintf(buf, cap, "ACST");
        else             snprintf(buf, cap, "TRBL");
        break;
    case AP_TUNE:   snprintf(buf, cap, "%+dST", v); break;
    case AP_COMP: case AP_DIST: case AP_REVERB: case AP_DELAY:
        if (v == 0) snprintf(buf, cap, "OFF");
        else        snprintf(buf, cap, "%d%%", v);
        break;
    default: snprintf(buf, cap, "%d%%", v); break;
    }
}

static uint8_t param_pct(const wmx_track_t *t, wmx_acid_param_t p)
{
    int lo = wmx_param_info[p].min, hi = wmx_param_info[p].max;
    int span = hi - lo;
    if (span <= 0) return 0u;
    int v = wmx_clampi((int)t->p[p], lo, hi);
    return (uint8_t)(((v - lo) * 100) / span);
}

static void adj_param(wmx_engine_t *eng, wmx_acid_param_t p, int16_t d)
{
    int lo = wmx_param_info[p].min, hi = wmx_param_info[p].max;
    int span = hi - lo;
    int step = (p == AP_BPM || span <= 30) ? 1 : 2;
    int nv = wmx_clampi((int)eng->live.p[p] + (int)d * step, lo, hi);
    eng->live.p[p] = (int16_t)nv;
    eng->dirty_gen++;
}

static uint32_t next_seed(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    return (ui->anim_ms * 2654435761u) ^ ((uint32_t)eng->step << 20) ^ eng->dirty_gen ^ 0x303ACED1u;
}

void wmx_ui_init(wmx_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    wmx_gfx_init(&ui->gfx, fb);
    ui->screen = WMX_SCR_SPLASH;
    ui->return_screen = WMX_SCR_PARAMS;
    ui->needs_redraw = true;
}

void wmx_ui_toast(wmx_ui_t *ui, const char *msg)
{
    if (!ui || !msg) return;
    snprintf(ui->toast, sizeof(ui->toast), "%s", msg);
    ui->toast_ms = 1200u;
    ui->needs_redraw = true;
}

static void trigger_fxanim(wmx_ui_t *ui, wmx_fxanim_t kind, uint8_t level)
{
    ui->fxanim = kind;
    ui->fxanim_level = level;
    ui->fxanim_ms = 580u;
    ui->needs_redraw = true;
}

static void open_screen(wmx_ui_t *ui, wmx_screen_t s)
{
    if (ui->screen != s) {
        if (s == WMX_SCR_SLOTS || s == WMX_SCR_HELP) ui->return_screen = ui->screen;
        ui->screen = s;
    }
    ui->needs_redraw = true;
}

void wmx_ui_service(wmx_ui_t *ui, wmx_engine_t *eng, uint32_t dt_ms)
{
    if (!ui || !eng) return;
    ui->anim_ms += dt_ms;
    ui->idle_ms += dt_ms;

    if (ui->screen == WMX_SCR_SPLASH) {
        ui->splash_ms += dt_ms;
        ui->needs_redraw = true;
        if (ui->splash_ms >= 1350u) {
            ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
            ui->needs_redraw = true;
        }
    }

    if (ui->user_overwrite_ms > 0u) ui->user_overwrite_ms = (dt_ms >= ui->user_overwrite_ms) ? 0u : (uint16_t)(ui->user_overwrite_ms - dt_ms);
    if (ui->toast_ms > 0u) {
        ui->toast_ms = (dt_ms >= ui->toast_ms) ? 0u : (uint16_t)(ui->toast_ms - dt_ms);
        if (ui->toast_ms == 0u) ui->needs_redraw = true;
    }
    if (ui->fxanim_ms > 0u) {
        ui->fxanim_ms = (dt_ms >= ui->fxanim_ms) ? 0u : (uint16_t)(ui->fxanim_ms - dt_ms);
        if (ui->fxanim_ms == 0u) ui->fxanim = WMX_FXANIM_NONE;
        ui->needs_redraw = true;
    }
    if (ui->beat1_flash_ms > 0u) {
        ui->beat1_flash_ms = (dt_ms >= ui->beat1_flash_ms) ? 0u : (uint16_t)(ui->beat1_flash_ms - dt_ms);
        ui->needs_redraw = true;
    }
    if (ui->save_led_ms > 0u) {
        ui->save_led_ms = (dt_ms >= ui->save_led_ms) ? 0u : (uint16_t)(ui->save_led_ms - dt_ms);
    }

    /* Hold triggers */
    for (uint16_t b = 0u; b < WMX_BTN_COUNT; ++b) {
        if (!ui->btn_down[b] || ui->btn_hold_fired[b]) continue;
        ui->btn_hold_ms[b] = (uint16_t)(ui->btn_hold_ms[b] + dt_ms);

        if (b == WMX_BTN_EDIT && ui->btn_hold_ms[b] >= 700u) {
            ui->btn_hold_fired[b] = true;
            eng->kbd_mode = (eng->kbd_mode == WMX_KBD_CHOP) ? WMX_KBD_PLAY : WMX_KBD_CHOP;
            eng->key_mask = 0u;
            (void)wmx_engine_post_chop_keys(eng, 0u, 255u, 255u);
            if (eng->kbd_mode == WMX_KBD_PLAY) {
                open_screen(ui, WMX_SCR_KEYB);
                wmx_ui_toast(ui, "KEYS: PLAY/REC/ARP MODE");
            } else {
                eng->rec_arm = false;
                ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
                wmx_ui_toast(ui, "KEYS: CHOP FX MODE");
            }
        } else if (b == WMX_BTN_REC && ui->btn_hold_ms[b] >= 700u) {
            ui->btn_hold_fired[b] = true;
            if (eng->kbd_mode == WMX_KBD_PLAY) {
                (void)wmx_engine_post_clear_user(eng);
                wmx_ui_toast(ui, "CLEARED USER CANVAS!");
            } else if (eng->live.reserved != WMX_ORIGIN_GEN && ui->user_overwrite_ms == 0u) {
                ui->user_overwrite_ms = 2600u;
                wmx_ui_toast(ui, "USER LOCK! TAP REC TO WIPE");
            } else {
                ui->user_overwrite_ms = 0u;
                (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_FULL, 1u, next_seed(ui, eng));
                trigger_fxanim(ui, WMX_FXANIM_SLOTMACH, 4u);
                wmx_ui_toast(ui, "JACKPOT! FULL RANDOM TRACK");
            }
        } else if (false) {
            ui->btn_hold_fired[b] = true;
            (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_FULL, 1u, next_seed(ui, eng));
            trigger_fxanim(ui, WMX_FXANIM_SLOTMACH, 4u);
            wmx_ui_toast(ui, "JACKPOT! FULL RANDOM TRACK");
        } else if (b == WMX_BTN_GLO && ui->btn_hold_ms[b] >= 700u) {
            ui->btn_hold_fired[b] = true;
            (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_MELODY, 0u, next_seed(ui, eng));
            trigger_fxanim(ui, WMX_FXANIM_NOTES, 4u);
            wmx_ui_toast(ui, "NEW WOOD/TONE (SAME GROOVE)");
        } else if (b == WMX_BTN_SAVE && ui->btn_hold_ms[b] >= 700u) {
            ui->btn_hold_fired[b] = true;
            ui->slot_cursor = eng->bank.active_slot;
            ui->slot_mode_load = false;
            ui->slot_confirm_overwrite = false;
            open_screen(ui, WMX_SCR_SLOTS);
            wmx_ui_toast(ui, "SELECT SLOT  OCT+:OK");
        } else if (b == WMX_BTN_PLAY && ui->btn_hold_ms[b] >= 750u) {
            ui->btn_hold_fired[b] = true;
            uint8_t nm = eng->bank.speaker_mode ? 0u : 1u;
            (void)wmx_engine_post_speaker(eng, nm);
            wmx_ui_toast(ui, nm ? "OUT: LINE / PHONES" : "OUT: FM1 SPEAKER");
        }
    }

    /* Screensaver after 30s idle while stopped */
    if (!eng->playing && ui->screen == WMX_SCR_PARAMS && ui->idle_ms >= 30000u) {
        ui->screen = WMX_SCR_SCREENSAVER;
        ui->needs_redraw = true;
    }

    /* Step pulse & Play screen continuous refresh */
    if (eng->step != ui->last_step || eng->playing != ui->last_playing) {
        if (eng->playing && (eng->step % 16u) == 0u && eng->step != ui->last_step) {
            ui->beat1_flash_ms = 110u;
        }
        ui->last_step = eng->step;
        ui->last_playing = eng->playing;
        ui->needs_redraw = true;
    }
    if (ui->screen == WMX_SCR_KEYB || ui->screen == WMX_SCR_PLAY || ui->screen == WMX_SCR_SCREENSAVER || ui->screen == WMX_SCR_HELP) {
        ui->needs_redraw = true;
    }
}

void wmx_ui_on_button(wmx_ui_t *ui, wmx_engine_t *eng, uint16_t btn_id, bool pressed)
{
    if (!ui || !eng || btn_id >= WMX_BTN_COUNT) return;
    ui->idle_ms = 0u;
    if (ui->screen == WMX_SCR_SPLASH && pressed) {
        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
        ui->needs_redraw = true;
    }
    if (ui->screen == WMX_SCR_SCREENSAVER && pressed) {
        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
        ui->needs_redraw = true;
        return;
    }

    if (pressed) {
        ui->btn_down[btn_id] = true;
        ui->btn_hold_ms[btn_id] = 0u;
        ui->btn_hold_fired[btn_id] = false;

        /* Slot dialog OCT+ = Confirm, OCT- = Cancel */
        if (ui->screen == WMX_SCR_SLOTS) {
            if (btn_id == WMX_BTN_OCT_PLUS) {
                uint8_t s = ui->slot_cursor % WMX_SLOTS;
                if (ui->slot_mode_load) {
                    if (eng->bank.slots[s].used) {
                        (void)wmx_engine_post_load_slot(eng, s);
                        char sb[4], msg[24]; fmt_slot(sb, s);
                        snprintf(msg, sizeof(msg), "LOADED %s!", sb);
                        wmx_ui_toast(ui, msg);
                        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
                    } else {
                        wmx_ui_toast(ui, "SLOT IS EMPTY");
                    }
                } else {
                    if (eng->bank.slots[s].used && !ui->slot_confirm_overwrite) {
                        ui->slot_confirm_overwrite = true;
                        char sb[4], msg[26]; fmt_slot(sb, s);
                        snprintf(msg, sizeof(msg), "OVERWRITE %s? OCT+ YES", sb);
                        wmx_ui_toast(ui, msg);
                    } else {
                        wmx_engine_save_to_slot(eng, s);
                        ui->flash_save_req = true;
                        ui->save_led_ms = 650u;
                        trigger_fxanim(ui, WMX_FXANIM_TAPESAVE, 1u);
                        char sb[4], msg[24]; fmt_slot(sb, s);
                        snprintf(msg, sizeof(msg), "SAVED TO %s!", sb);
                        wmx_ui_toast(ui, msg);
                        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
                    }
                }
                ui->needs_redraw = true;
                return;
            }
            if (btn_id == WMX_BTN_OCT_MINUS) {
                ui->screen = (ui->return_screen == WMX_SCR_SLOTS)
                             ? (eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS) : ui->return_screen;
                wmx_ui_toast(ui, "CANCELLED");
                ui->needs_redraw = true;
                return;
            }
        }

        /* OCT+ = PLAY (or return to PLAY Sun screen if already playing on Params), OCT- = STOP immediately on press */
        if (btn_id == WMX_BTN_OCT_PLUS) {
            (void)wmx_engine_post_play(eng, true);
            if (ui->screen != WMX_SCR_HELP && ui->screen != WMX_SCR_SLOTS) ui->screen = WMX_SCR_PLAY;
            ui->needs_redraw = true;
        } else if (btn_id == WMX_BTN_OCT_MINUS) {
            (void)wmx_engine_post_play(eng, false);
            if (ui->screen == WMX_SCR_PLAY) ui->screen = WMX_SCR_PARAMS;
            ui->needs_redraw = true;
        }
        return;
    }

    /* Released: run tap action unless hold already fired */
    bool held = ui->btn_hold_fired[btn_id];
    ui->btn_down[btn_id] = false;
    ui->btn_hold_ms[btn_id] = 0u;
    ui->btn_hold_fired[btn_id] = false;
    if (held) return;

    switch (btn_id) {
    case WMX_BTN_REC:
        if (eng->kbd_mode == WMX_KBD_PLAY) {
            eng->rec_arm = !eng->rec_arm;
            wmx_ui_toast(ui, eng->rec_arm ? "REC ARMED (PLAY KEYS!)" : "REC DISARMED");
        } else if (ui->user_overwrite_ms > 0u) {
            ui->user_overwrite_ms = 0u;
            (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_FULL, 1u, next_seed(ui, eng));
            trigger_fxanim(ui, WMX_FXANIM_SLOTMACH, 4u);
            wmx_ui_toast(ui, "NEW RANDOM TRACK [GEN]");
        } else if (eng->live.reserved == WMX_ORIGIN_USER || eng->live.reserved == WMX_ORIGIN_INSPIRED) {
            (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_INSPIRE, 0u, next_seed(ui, eng));
            trigger_fxanim(ui, WMX_FXANIM_INSPIRE, 4u);
            wmx_ui_toast(ui, "INSPIRE! POLISHED IDEA");
        } else {
        (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_FULL, 0u, next_seed(ui, eng));
        trigger_fxanim(ui, WMX_FXANIM_DICE, 1u);
        wmx_ui_toast(ui, "NEW WORLD PERC GROOVE!");
                }
        break;
    case WMX_BTN_GLO:
        (void)wmx_engine_post_gen(eng, WMX_CMD_GEN_RHYTHM, 0u, next_seed(ui, eng));
        trigger_fxanim(ui, WMX_FXANIM_DRUM, 1u);
        wmx_ui_toast(ui, "NEW RHYTHM (SAME KIT)");
        break;

    /* 4 Wood/Marimba/Flam Alterers (Weak -> Strong) */
    case WMX_BTN_FX:  case WMX_BTN_SEL: case WMX_BTN_ENV: case WMX_BTN_LFO: {
        uint8_t lvl = (uint8_t)(btn_id - WMX_BTN_FX + 1u);
        (void)wmx_engine_post_gen(eng, WMX_CMD_ALTER_MELODY, lvl, next_seed(ui, eng));
        trigger_fxanim(ui, WMX_FXANIM_ALTER_M, lvl);
        char msg[24]; snprintf(msg, sizeof(msg), "WOOD & FLAMS LVL %u", (unsigned)lvl);
        wmx_ui_toast(ui, msg);
        break;
    }

    /* 4 Rhythm Alterers (Weak -> Strong); on SLOTS screen SAVE tap toggles SAVE/LOAD */
    case WMX_BTN_SAVE:
        if (ui->screen == WMX_SCR_SLOTS) {
            ui->slot_mode_load = !ui->slot_mode_load;
            ui->slot_confirm_overwrite = false;
            wmx_ui_toast(ui, ui->slot_mode_load ? "MODE: LOAD SLOT" : "MODE: SAVE SLOT");
            break;
        }
        /* FALLTHROUGH */
    case WMX_BTN_HOME: case WMX_BTN_ARP: case WMX_BTN_SEQ: {
        uint8_t lvl = (btn_id == WMX_BTN_HOME) ? 1u : (uint8_t)(btn_id - WMX_BTN_HOME + 1u);
        (void)wmx_engine_post_gen(eng, WMX_CMD_ALTER_RHYTHM, lvl, next_seed(ui, eng));
        trigger_fxanim(ui, WMX_FXANIM_ALTER_R, lvl);
        char msg[24]; snprintf(msg, sizeof(msg), "RHYTHM MUTATE LVL %u", (unsigned)lvl);
        wmx_ui_toast(ui, msg);
        break;
    }

    case WMX_BTN_EDIT:
        if (ui->screen == WMX_SCR_HELP) {
            ui->screen = (ui->return_screen == WMX_SCR_HELP)
                         ? (eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS) : ui->return_screen;
        } else {
            ui->help_page = 0u;
            open_screen(ui, WMX_SCR_HELP);
        }
        ui->needs_redraw = true;
        break;

    case WMX_BTN_PLAY:
        (void)wmx_engine_post_undo(eng);
        wmx_ui_toast(ui, eng->undo_count > 0u ? "UNDO!" : "NOTHING TO UNDO");
        break;

    default:
        break;
    }
}

void wmx_ui_on_key(wmx_ui_t *ui, wmx_engine_t *eng, uint16_t key_id, bool pressed)
{
    if (!ui || !eng || key_id >= 27u) return;
    ui->idle_ms = 0u;
    if (ui->screen == WMX_SCR_SPLASH || ui->screen == WMX_SCR_SCREENSAVER) {
        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
    }

    if (pressed) eng->key_mask |= (1u << key_id);
    else         eng->key_mask &= ~(1u << key_id);

    if (eng->kbd_mode == WMX_KBD_PLAY) {
        (void)wmx_engine_post_live_key(eng, (uint8_t)key_id, pressed);
        ui->needs_redraw = true;
        return;
    }
    /* Resolve active white and black CHOP keys (highest index held) */
    uint8_t w = 255u, b = 255u;
    for (uint16_t k = 0u; k < 27u; ++k) {
        if (!(eng->key_mask & (1u << k))) continue;
        int8_t wi = wmx_key_to_white_idx(k);
        int8_t bi = wmx_key_to_black_idx(k);
        if (wi >= 0) w = (uint8_t)wi;
        if (bi >= 0) b = (uint8_t)bi;
    }
    eng->chop_white = w;
    eng->chop_black = b;
    (void)wmx_engine_post_chop_keys(eng, eng->key_mask, w, b);
    ui->needs_redraw = true;
}

void wmx_ui_on_encoder(wmx_ui_t *ui, wmx_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;
    ui->idle_ms = 0u;
    if (ui->screen == WMX_SCR_SPLASH || ui->screen == WMX_SCR_SCREENSAVER) {
        ui->screen = eng->playing ? WMX_SCR_PLAY : WMX_SCR_PARAMS;
    }

    if (enc_id == WMX_ENC_SELECT) {
        if (ui->screen == WMX_SCR_SLOTS) {
            int step = delta % (int)WMX_SLOTS;
            ui->slot_cursor = (uint8_t)((ui->slot_cursor + WMX_SLOTS + step) % WMX_SLOTS);
            ui->slot_confirm_overwrite = false;
        } else if (ui->screen == WMX_SCR_HELP) {
            int step = delta % 3;
            ui->help_page = (uint8_t)((ui->help_page + 3 + step) % 3);
        } else if (eng->playing) {
            /* While playing, SELECT cycles seamlessly: PLAY <-> GLOBAL <-> ENV <-> ASPECT <-> PATTERN <-> AUDIO */
            int total = (int)PG_COUNT + 1;
            int idx = (ui->screen == WMX_SCR_PLAY) ? 0 : (1 + (int)(ui->param_page % PG_COUNT));
            int nxt = (idx + total + (delta % total)) % total;
            if (nxt == 0) {
                ui->screen = WMX_SCR_PLAY;
            } else {
                ui->param_page = (wmx_param_page_t)(nxt - 1);
                ui->screen = WMX_SCR_PARAMS;
            }
        } else {
            int step = delta % (int)PG_COUNT;
            ui->param_page = (wmx_param_page_t)((ui->param_page + PG_COUNT + step) % PG_COUNT);
            ui->screen = WMX_SCR_PARAMS;
        }
        ui->needs_redraw = true;
        return;
    }

    /* Dedicated TB-303 Top Encoders (always active!) */
    if (enc_id == WMX_ENC_PRESETS) {
        adj_param(eng, AP_TUNE, delta);
        ui->needs_redraw = true;
        return;
    }
    if (enc_id == WMX_ENC_ALGORITHM) {
        adj_param(eng, AP_ACCENT, delta);
        ui->needs_redraw = true;
        return;
    }

    /* K1..K4 */
    if (enc_id < 4u) {
        if (ui->screen == WMX_SCR_KEYB) {
            if (enc_id == 0u)      eng->play_mode = (uint8_t)((eng->play_mode + WMX_PMODE_COUNT + (delta > 0 ? 1 : -1)) % WMX_PMODE_COUNT);
            else if (enc_id == 1u) {
                if (eng->play_mode == WMX_PMODE_STEP) {
                    uint8_t len = wmx_track_length_steps(&eng->live);
                    eng->step_cursor = (uint8_t)((eng->step_cursor + len + (delta > 0 ? 1 : -1)) % len);
                } else eng->arp_rate = (uint8_t)((eng->arp_rate + 4 + (delta > 0 ? 1 : -1)) % 4);
            } else if (enc_id == 2u) eng->rec_oct = (int8_t)wmx_clampi((int)eng->rec_oct + (delta > 0 ? 1 : -1), -2, 2);
            else if (enc_id == 3u) eng->rec_replace = !eng->rec_replace;
            ui->needs_redraw = true;
            return;
        }
        /* When stopped OR when viewing a Parameter Edit screen (even during Play!), K1..K4 edit page params!
         * When on PLAY Sun screen without EDIT held, K1..K4 control the TB-303 filter knobs! */
        bool on_param_scr = (ui->screen == WMX_SCR_PARAMS || ui->screen == WMX_SCR_SLOTS || ui->screen == WMX_SCR_HELP);
        bool page_mode = on_param_scr ? !ui->btn_down[WMX_BTN_EDIT] : ui->btn_down[WMX_BTN_EDIT];
        if (page_mode) {
            wmx_acid_param_t p = k_page_map[ui->param_page % PG_COUNT][enc_id];
            adj_param(eng, p, delta);
            if (p == AP_BPM) wmx_engine_sync_hardware(eng);
        } else {
            static const wmx_acid_param_t play_map[4] = { AP_CUTOFF, AP_RESO, AP_ENVMOD, AP_DECAY };
            adj_param(eng, play_map[enc_id], delta);
        }
        ui->needs_redraw = true;
    }
}

/* ==================== ACID NEON RENDERERS (240x240 RGB565) ==================== */

static void draw_header(wmx_gfx_t *g, const wmx_engine_t *eng, const char *title, uint16_t col)
{
    const char *otag = "GEN"; uint16_t obg = AN_GRN, ofg = AN_BG;
    if (eng->rec_arm) { otag = "REC"; obg = AN_RED; ofg = AN_WHT; }
    else if (eng->live.reserved == WMX_ORIGIN_USER) { otag = "USR"; obg = AN_CYN; ofg = AN_BG; }
    else if (eng->live.reserved == WMX_ORIGIN_INSPIRED) { otag = "INS"; obg = AN_MAG; ofg = AN_WHT; }
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, 18u, AN_PANEL2);
    wmx_gfx_fill_rect(g, 0u, 18u, WMX_UI_W, 2u, col);
    wmx_gfx_draw_text(g, 6u, 5u, title, col, AN_TRANSP, 1u);

    char r[24];
    uint8_t st = (uint8_t)wmx_clampi(eng->live.p[AP_COMPLEXITY], 0, (int)WMX_STYLE_COUNT - 1);
    snprintf(r, sizeof(r), "%-7s %3d", wmx_scale_name(st), (int)eng->live.p[AP_BPM]);
    wmx_gfx_fill_rect(g, 108u, 3u, 22u, 12u, obg);
    wmx_gfx_draw_text(g, 110u, 5u, otag, ofg, AN_TRANSP, 1u);
    wmx_gfx_draw_text(g, 134u, 5u, r, AN_WHT, AN_TRANSP, 1u);
}

static void draw_footer_or_toast(wmx_ui_t *ui, const wmx_engine_t *eng);

static void render_keyb(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    static const char *const k_pm[WMX_PMODE_COUNT] = { "LIVE", "STEP", "ARP^", "ARPv", "ARP<>", "ARPRN" };
    static const char *const k_rt[4] = { "1/8", "1/16", "1/16T", "1/32" };
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);
    draw_header(g, eng, "KEYB / REC", eng->rec_arm ? AN_RED : AN_CYN);

    char v0[10], v1[10], v2[10], v3[10];
    snprintf(v0, sizeof(v0), "%s", k_pm[eng->play_mode % WMX_PMODE_COUNT]);
    if (eng->play_mode == WMX_PMODE_STEP) snprintf(v1, sizeof(v1), "S%02u", (unsigned)(eng->step_cursor + 1u));
    else snprintf(v1, sizeof(v1), "%s", k_rt[eng->arp_rate & 3u]);
    snprintf(v2, sizeof(v2), "%+d OCT", (int)eng->rec_oct);
    snprintf(v3, sizeof(v3), "%s", eng->rec_replace ? "REPL" : "OVDB");
    const char *lbls[4] = { "K1 MODE", (eng->play_mode == WMX_PMODE_STEP) ? "K2 STEP" : "K2 RATE", "K3 OCT", "K4 REC" };
    const char *vals[4] = { v0, v1, v2, v3 };
    for (int k = 0; k < 4; ++k) {
        uint16_t bx = (uint16_t)(6u + k * 58u);
        wmx_gfx_fill_rect(g, bx, 26u, 54u, 42u, AN_PANEL2);
        wmx_gfx_draw_rect(g, bx, 26u, 54u, 42u, (k == 0) ? AN_YEL : AN_CYN);
        wmx_gfx_draw_text(g, (uint16_t)(bx + 4u), 32u, lbls[k], AN_DIM, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, (uint16_t)(bx + 4u), 48u, vals[k], AN_WHT, AN_TRANSP, 1u);
    }
    uint8_t len = wmx_track_length_steps(&eng->live);
    for (uint8_t s = 0u; s < 16u && s < len; ++s) {
        uint16_t sx = (uint16_t)(8u + s * 14u);
        bool on = (eng->live.steps[s].r_flags & WMX_RF_ON) != 0u;
        bool cur = (eng->play_mode == WMX_PMODE_STEP) ? (eng->step_cursor == s) : (eng->playing && (eng->step % 16u) == s);
        wmx_gfx_fill_rect(g, sx, 78u, 11u, 16u, cur ? AN_WHT : (on ? AN_GRN : AN_GRID));
    }
    for (uint16_t w = 0u; w < 16u; ++w) {
        uint16_t kx = (uint16_t)(8u + w * 14u);
        bool lit = false;
        for (uint16_t k = 0u; k < 27u; ++k)
            if ((eng->key_mask & (1u << k)) && wmx_key_to_white_idx(k) == (int8_t)w) lit = true;
        wmx_gfx_fill_rect(g, kx, 108u, 12u, 62u, lit ? AN_CYN : AN_WHT);
        wmx_gfx_draw_rect(g, kx, 108u, 12u, 62u, AN_BG);
    }
    wmx_gfx_draw_text(g, 8u, 180u, "REC TAP:ARM  HOLD:CLEAR CANVAS", AN_YEL, AN_TRANSP, 1u);
    wmx_gfx_draw_text(g, 8u, 194u, "EDIT HOLD:EXIT TO CHOP/INSPIRE", AN_CYN, AN_TRANSP, 1u);
    draw_footer_or_toast(ui, eng);
}

static void draw_footer_or_toast(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    wmx_gfx_t *g = &ui->gfx;
    if (eng->chop_white < 16u || eng->chop_black < 11u) {
        /* Bold CHOP FX banner */
        uint16_t bg = ((ui->anim_ms / 80u) & 1u) ? AN_ORG : AN_MAG;
        wmx_gfx_fill_rect(g, 0u, 214u, WMX_UI_W, 26u, bg);
        char msg[32];
        const char *wn = (eng->chop_white < 16u) ? wmx_chop_white_name(eng->chop_white) : "";
        const char *bn = (eng->chop_black < 11u) ? wmx_chop_black_name(eng->chop_black) : "";
        snprintf(msg, sizeof(msg), "CHOP: %s %s", wn, bn);
        wmx_gfx_draw_text(g, 8u, 222u, msg, AN_BG, AN_TRANSP, 2u);
        return;
    }
    if (ui->toast_ms > 0u) {
        wmx_gfx_fill_rect(g, 0u, 220u, WMX_UI_W, 20u, AN_YEL);
        wmx_gfx_draw_text(g, 8u, 226u, ui->toast, AN_BG, AN_TRANSP, 1u);
        return;
    }
    wmx_gfx_fill_rect(g, 0u, 220u, WMX_UI_W, 20u, AN_PANEL);
    wmx_gfx_fill_rect(g, 0u, 219u, WMX_UI_W, 1u, AN_GRID);
    char sb[4], line[44];
    fmt_slot(sb, eng->bank.active_slot);
    snprintf(line, sizeof(line), "%s %s S%02u/%02u  REC:GEN  EDIT:HELP",
             eng->playing ? "PLAY" : "STOP", sb,
             (unsigned)(eng->step + 1u), (unsigned)wmx_track_length_steps(&eng->live));
    wmx_gfx_draw_text(g, 6u, 226u, line, eng->playing ? AN_GRN : AN_CYN, AN_TRANSP, 1u);
}

static void draw_fxanim_overlay(wmx_ui_t *ui)
{
    if (ui->fxanim == WMX_FXANIM_NONE || ui->fxanim_ms == 0u) return;
    wmx_gfx_t *g = &ui->gfx;
    uint32_t f = (ui->anim_ms / 60u) & 7u;

    /* Compact vibrant badge at top-center over the center view without stalling audio */
    wmx_gfx_fill_rect(g, 42u, 82u, 156u, 52u, AN_BG);
    uint16_t col = (ui->fxanim == WMX_FXANIM_ALTER_M) ? AN_MAG
                 : ((ui->fxanim == WMX_FXANIM_ALTER_R) ? AN_CYN
                 : ((ui->fxanim == WMX_FXANIM_SLOTMACH) ? AN_GRN : AN_YEL));
    wmx_gfx_draw_rect(g, 42u, 82u, 156u, 52u, col);
    wmx_gfx_draw_rect(g, 44u, 84u, 152u, 48u, AN_WHT);

    if (ui->fxanim == WMX_FXANIM_DICE) {
        wmx_gfx_draw_text(g, 56u, 92u, "ROLLING ACID!", AN_YEL, AN_TRANSP, 1u);
        for (int i = 0; i < 3; ++i) {
            uint16_t dx = (uint16_t)(72u + i * 32u);
            wmx_gfx_draw_rect(g, dx, 108u, 18u, 18u, AN_WHT);
            wmx_gfx_fill_circle(g, (int)dx + 5 + (int)((f + i) & 3u) * 2, 117, 2, AN_MAG);
        }
    } else if (ui->fxanim == WMX_FXANIM_SLOTMACH) {
        wmx_gfx_draw_text(g, 56u, 92u, "777 RANDOM ALL!", AN_GRN, AN_TRANSP, 1u);
        char spin[16];
        snprintf(spin, sizeof(spin), "[ %u | %u | %u ]", (unsigned)((f * 3u + 1u) % 9u),
                 (unsigned)((f * 5u + 2u) % 9u), (unsigned)((f * 7u + 3u) % 9u));
        wmx_gfx_draw_text(g, 66u, 110u, spin, AN_YEL, AN_TRANSP, 1u);
    } else if (ui->fxanim == WMX_FXANIM_DRUM) {
        wmx_gfx_draw_text(g, 58u, 92u, "NEW RHYTHM GROOVE", AN_CYN, AN_TRANSP, 1u);
        for (int i = 0; i < 8; ++i) {
            uint16_t h = (uint16_t)(6u + (((f + (uint32_t)i * 3u) & 3u) * 4u));
            wmx_gfx_fill_rect(g, (uint16_t)(64u + i * 14u), (uint16_t)(126u - h), 10u, h, AN_GRN);
        }
    } else if (ui->fxanim == WMX_FXANIM_NOTES) {
        wmx_gfx_draw_text(g, 62u, 92u, "ACID NOTE RAIN!", AN_MAG, AN_TRANSP, 1u);
        for (int i = 0; i < 6; ++i) {
            uint16_t ny = (uint16_t)(106u + (((f + (uint32_t)i * 2u) % 4u) * 5u));
            wmx_gfx_fill_circle(g, 64 + i * 22, (int)ny, 3, AN_YEL);
        }
    } else if (ui->fxanim == WMX_FXANIM_ALTER_M || ui->fxanim == WMX_FXANIM_ALTER_R) {
        bool mel = (ui->fxanim == WMX_FXANIM_ALTER_M);
        wmx_gfx_draw_text(g, 54u, 92u, mel ? "MELODY MUTATE" : "RHYTHM MUTATE", col, AN_TRANSP, 1u);
        for (uint8_t lv = 0u; lv < 4u; ++lv) {
            uint16_t bx = (uint16_t)(62u + lv * 30u);
            bool lit = (lv < ui->fxanim_level);
            wmx_gfx_fill_rect(g, bx, 108u, 22u, 16u, lit ? col : AN_GRID);
        }
    } else if (ui->fxanim == WMX_FXANIM_INSPIRE) {
        wmx_gfx_draw_text(g, 56u, 104u, "INSPIRE POLISH!", AN_MAG, AN_TRANSP, 1u);
    } else if (ui->fxanim == WMX_FXANIM_TAPESAVE) {
        wmx_gfx_draw_text(g, 68u, 104u, "FLASH SAVED!", AN_GRN, AN_TRANSP, 1u);
    }
}

static void render_splash(wmx_ui_t *ui)
{
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);

    /* Animated bouncing Acid Blob drop + neon pixel confetti */
    uint32_t t = ui->splash_ms;
    int drop_y = (t < 450u) ? (20 + (int)((t * 76u) / 450u)) : 96;
    if (t >= 450u && t < 750u) drop_y -= (int)((750u - t) / 14u);

    /* Confetti burst */
    static const uint16_t ccols[4] = { AN_YEL, AN_GRN, AN_MAG, AN_CYN };
    for (int i = 0; i < 18; ++i) {
        int px = 12 + ((i * 53 + (int)(t / 6u)) % 216);
        int py = 12 + ((i * 37 + (int)(t / 5u)) % 216);
        wmx_gfx_fill_rect(g, (uint16_t)px, (uint16_t)py, 4u, 4u, ccols[i & 3]);
    }

    wmx_gfx_acid_blob(g, 120, drop_y, 34, 0.85f, 0.80f, 0.8f, 0.0f, 0.0f, 132u, 0.65f, 0.70f, t);

    /* Neon Title Reveal */
    wmx_gfx_draw_text(g, 30u, 154u, "WOODMATRIX", AN_ORG, AN_TRANSP, 3u);
    wmx_gfx_draw_text(g, 20u, 188u, "MODAL WOOD & WORLD PERCUSSION", AN_GRN, AN_TRANSP, 1u);
    wmx_gfx_draw_text(g, 44u, 204u, "PROJETO PRIMATA // V1.0", AN_YEL, AN_TRANSP, 1u);
}

static void render_play(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    wmx_gfx_t *g = &ui->gfx;
    uint16_t bg = (ui->beat1_flash_ms > 0u) ? 0x20E0u : AN_BG;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, bg);
    draw_header(g, eng, "WOOD PERC LIVE", AN_ORG);

    /* Top 6-Knob Live Percussion HUD Strip (TUN, FLT, SKN, WOD, FLM, ACC) */
    wmx_gfx_fill_rect(g, 4u, 23u, 232u, 28u, AN_PANEL);
    wmx_gfx_draw_rect(g, 4u, 23u, 232u, 28u, AN_GRID);
    static const wmx_acid_param_t k6[6] = { AP_TUNE, AP_CUTOFF, AP_RESO, AP_ENVMOD, AP_DECAY, AP_ACCENT };
    static const char *const k6l[6] = { "TUN", "FLT", "SKN", "WOD", "FLM", "ACC" };
    static const uint16_t k6c[6] = { AN_YEL, AN_CYN, AN_ORG, AN_GRN, AN_MAG, AN_RED };
    for (int i = 0; i < 6; ++i) {
        uint16_t bx = (uint16_t)(8u + i * 38u);
        uint8_t pct = param_pct(&eng->live, k6[i]);
        wmx_gfx_draw_text(g, bx, 26u, k6l[i], AN_WHT, AN_TRANSP, 1u);
        wmx_gfx_fill_rect(g, bx, 36u, 32u, 6u, AN_BG);
        wmx_gfx_fill_rect(g, bx, 36u, (uint16_t)((pct * 32u) / 100u), 6u, k6c[i]);
        char vb[8]; snprintf(vb, sizeof(vb), "%d", (int)eng->live.p[k6[i]]);
        wmx_gfx_draw_text(g, bx, 43u, vb, k6c[i], AN_TRANSP, 1u);
    }

    /* Centerpiece: 16-LED Orbiting Step Ring around Reactive ACID BLOB Mascot! */
    const uint8_t len = wmx_track_length_steps(&eng->live);
    uint8_t page_base = (uint8_t)((eng->step / 16u) * 16u);
    static const int8_t rx[16] = {  0,  25,  46,  60,  64,  60,  46,  25,   0, -25, -46, -60, -64, -60, -46, -25 };
    static const int8_t ry[16] = { -58, -54, -41, -22,   0,  22,  41,  54,  58,  54,  41,  22,   0, -22, -41, -54 };
    for (uint8_t i = 0u; i < 16u; ++i) {
        uint8_t si = (uint8_t)(page_base + i);
        if (si >= len) break;
        int lx = 120 + (int)rx[i];
        int ly = 114 + (int)ry[i];
        const wmx_step_t *st = &eng->live.steps[si];
        bool cur = eng->playing && (eng->step == si);
        uint16_t lc = AN_GRID;
        if (cur)                             lc = AN_WHT;
        else if (st->r_flags & WMX_RF_ACCENT) lc = AN_MAG;
        else if (st->m_flags & WMX_MF_SLIDE)  lc = AN_CYN;
        else if (st->r_flags & WMX_RF_ON)     lc = AN_GRN;
        wmx_gfx_fill_circle(g, lx, ly, cur ? 6 : 4, lc);
    }

    float dist_n  = (float)eng->live.p[AP_DIST] * 0.01f;
    float cmplx_n = (float)eng->live.p[AP_DENSITY] * 0.01f;
    float weight_n = wmx_clampf(eng->voice.peak * 0.72f + (float)eng->live.p[AP_WARM] * 0.002f + dist_n * 0.20f, 0.0f, 1.0f);
    uint8_t bpm = (uint8_t)wmx_clampi(eng->live.p[AP_BPM], 65, 180);
    wmx_gfx_acid_blob(g, 120, 114, 30,
                      eng->voice.ui_cutoff_norm, eng->voice.ui_reso_norm,
                      eng->voice.ui_accent_flash, eng->voice.ui_slide_amt,
                      dist_n, bpm, cmplx_n, weight_n, ui->anim_ms);

    /* Colorful Live Squelch Oscilloscope (y=178..214) */
    wmx_gfx_fill_rect(g, 6u, 178u, 228u, 36u, AN_PANEL);
    wmx_gfx_draw_rect(g, 6u, 178u, 228u, 36u, AN_YEL);
    uint32_t r0 = eng->voice.scope_w;
    int py = 196;
    for (uint32_t x = 0u; x < 220u; x += 2u) {
        uint32_t idx = (r0 + (x * WMX_SCOPE_LEN) / 220u) % WMX_SCOPE_LEN;
        int y = 196 - ((int)eng->voice.scope[idx] * 15) / 127;
        if (y < 180) y = 180;
        if (y > 211) y = 211;
        uint16_t wc = (eng->voice.ui_accent_flash > 0.3f) ? AN_MAG : ((x & 8u) ? AN_GRN : AN_YEL);
        if (x > 0u) wmx_gfx_draw_line(g, (int)(10u + x - 2u), py, (int)(10u + x), y, wc);
        py = y;
    }

    draw_fxanim_overlay(ui);
    draw_footer_or_toast(ui, eng);
}

static void render_params(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);
    uint8_t pg = ui->param_page % PG_COUNT;
    uint16_t col = k_page_cols[pg];
    draw_header(g, eng, eng->playing ? "EDIT (LIVE)" : "WOODMATRIX PERC", col);

    /* 5 Color Neon Page Tabs */
    for (uint8_t i = 0u; i < PG_COUNT; ++i) {
        uint16_t tx = (uint16_t)(4u + i * 47u);
        bool sel = (i == pg);
        wmx_gfx_fill_rect(g, tx, 23u, 45u, 15u, sel ? k_page_cols[i] : AN_PANEL);
        wmx_gfx_draw_rect(g, tx, 23u, 45u, 15u, k_page_cols[i]);
        char lbl[5]; snprintf(lbl, sizeof(lbl), "%.4s", k_page_names[i]);
        wmx_gfx_draw_text(g, (uint16_t)(tx + 10u), 27u, lbl, sel ? AN_BG : k_page_cols[i], AN_TRANSP, 1u);
    }

    /* Animated Mini-Visual Strip (y=42..72) showing page-specific live preview! */
    wmx_gfx_fill_rect(g, 6u, 42u, 228u, 28u, AN_PANEL);
    wmx_gfx_draw_rect(g, 6u, 42u, 228u, 28u, col);
    char banner[36];
    snprintf(banner, sizeof(banner), "%s  TUNE:%+d ACC:%d%%",
             k_page_names[pg], (int)eng->live.p[AP_TUNE], (int)eng->live.p[AP_ACCENT]);
    wmx_gfx_draw_text(g, 12u, 47u, banner, col, AN_TRANSP, 1u);

    /* Compact pattern preview dots along bottom of mini strip (highlights playing step live!) */
    uint8_t len = wmx_track_length_steps(&eng->live);
    for (uint8_t s = 0u; s < 32u && s < len; ++s) {
        const wmx_step_t *st = &eng->live.steps[s];
        uint16_t dx = (uint16_t)(12u + s * 6u);
        bool is_play = eng->playing && ((eng->step % 32u) == s);
        uint16_t dc = is_play ? AN_WHT
                    : (!(st->r_flags & WMX_RF_ON) ? AN_GRID
                    : ((st->r_flags & WMX_RF_ACCENT) ? AN_MAG
                    : ((st->m_flags & WMX_MF_SLIDE) ? AN_CYN : AN_GRN)));
        wmx_gfx_fill_rect(g, dx, 60u, 4u, 6u, dc);
    }

    /* 2x2 Large Neon Knobs (K1..K4) */
    const wmx_acid_param_t *map = k_page_map[pg];
    static const int kx[4] = { 62, 178, 62, 178 };
    static const int ky[4] = { 108, 108, 178, 178 };
    for (int k = 0; k < 4; ++k) {
        char vb[12]; fmt_val(&eng->live, map[k], vb, sizeof(vb));
        wmx_gfx_acid_knob(g, kx[k], ky[k], 17, param_pct(&eng->live, map[k]), col,
                          wmx_param_info[map[k]].name, vb);
    }

    draw_fxanim_overlay(ui);
    draw_footer_or_toast(ui, eng);
}

static void render_slots(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);
    draw_header(g, eng, ui->slot_mode_load ? "LOAD WOOD TAPE" : "SAVE WOOD TAPE",
                ui->slot_mode_load ? AN_CYN : AN_ORG);

    static const uint16_t bcols[4] = { AN_YEL, AN_GRN, AN_MAG, AN_CYN };
    for (uint8_t r = 0u; r < 4u; ++r) {
        for (uint8_t c = 0u; c < 8u; ++c) {
            uint8_t s = (uint8_t)(r * 8u + c);
            uint16_t x = (uint16_t)(6u + c * 29u);
            uint16_t y = (uint16_t)(26u + r * 36u);
            bool sel = (ui->slot_cursor == s);
            if (sel && ((ui->anim_ms / 150u) & 1u)) y -= 2u;
            char lb[4]; fmt_slot(lb, s);
            wmx_gfx_acid_cassette(g, x, y, 26u, 30u, lb,
                                  eng->bank.slots[s].used != 0u, sel,
                                  eng->bank.active_slot == s, bcols[r]);
        }
    }

    /* Slot mini-preview & instructions */
    const wmx_track_t *sel_t = &eng->bank.slots[ui->slot_cursor % WMX_SLOTS];
    wmx_gfx_fill_rect(g, 6u, 174u, 228u, 42u, AN_PANEL);
    wmx_gfx_draw_rect(g, 6u, 174u, 228u, 42u, AN_YEL);
    char lb[4], info[40];
    fmt_slot(lb, ui->slot_cursor);
    if (sel_t->used) {
        snprintf(info, sizeof(info), "SLOT %s: %s %d BPM",
                 lb, wmx_scale_name((uint8_t)wmx_clampi(sel_t->p[AP_COMPLEXITY], 0, (int)WMX_STYLE_COUNT - 1)), (int)sel_t->p[AP_BPM]);
    } else {
        snprintf(info, sizeof(info), "SLOT %s: [EMPTY CASSETTE]", lb);
    }
    wmx_gfx_draw_text(g, 12u, 180u, info, AN_WHT, AN_TRANSP, 1u);
    wmx_gfx_draw_text(g, 12u, 198u, "SEL:PICK SAVE:MODE OCT+:OK -:NO", AN_GRN, AN_TRANSP, 1u);
    draw_footer_or_toast(ui, eng);
}

static void render_help(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);
    char hdr[24];
    snprintf(hdr, sizeof(hdr), "FM-1 MAP & HELP %u/3", (unsigned)(ui->help_page + 1u));
    draw_header(g, eng, hdr, AN_CYN);

    wmx_gfx_acid_help_board(g, ui->anim_ms);

    /* Legend & Detailed Explanation Box (y=146..218) */
    wmx_gfx_fill_rect(g, 6u, 146u, 228u, 70u, AN_PANEL2);
    wmx_gfx_draw_rect(g, 6u, 146u, 228u, 70u, AN_CYN);

    if (ui->help_page == 0u) {
        wmx_gfx_draw_text(g, 12u, 152u, "OCT+:PLAY  OCT-:STOP  PLAY:UNDO", AN_GRN, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 166u, "REC TAP: NEW TRACK (YOUR PARAMS)", AN_YEL, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 180u, "REC HOLD: RANDOMIZE ALL + TRACK", AN_YEL, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 194u, "GLO TAP:NEW RHYTHM HOLD:NEW NOTE", AN_CYN, AN_TRANSP, 1u);
    } else if (ui->help_page == 1u) {
        wmx_gfx_draw_text(g, 12u, 152u, "MUTATE MELODY (WEAK -> STRONG):", AN_MAG, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 164u, " FX(1)  SEL(2)  ENV(3)  LFO(4)", AN_WHT, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 178u, "MUTATE RHYTHM (WEAK -> STRONG):", AN_CYN, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 190u, " HOME(1) SAVE(2) ARP(3) SEQ(4)", AN_WHT, AN_TRANSP, 1u);
    } else {
        wmx_gfx_draw_text(g, 12u, 152u, "SUN SCREEN K1..4: CUT/RES/EV/DC", AN_YEL, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 166u, "SELECT: CYCLE SUN <-> 5 PAGES!", AN_CYN, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 180u, "PRS:TUNING ALG:ACCENT SAVE:SLOT", AN_ORG, AN_TRANSP, 1u);
        wmx_gfx_draw_text(g, 12u, 194u, "KEYS: CHOP FX + NOTE DISPLAY!", AN_GRN, AN_TRANSP, 1u);
    }
    wmx_gfx_draw_text(g, 12u, 206u, "SELECT:NEXT PAGE   EDIT:EXIT", AN_DIM, AN_TRANSP, 1u);
    draw_footer_or_toast(ui, eng);
}

static void render_screensaver(wmx_ui_t *ui)
{
    wmx_gfx_t *g = &ui->gfx;
    wmx_gfx_fill_rect(g, 0u, 0u, WMX_UI_W, WMX_UI_H, AN_BG);
    /* Retro synthwave acid perspective grid */
    for (int y = 136; y < 240; y += 12) {
        wmx_gfx_fill_rect(g, 0u, (uint16_t)y, WMX_UI_W, 1u, AN_MAG);
    }
    int shift = (int)((ui->anim_ms / 40u) % 24u);
    for (int i = -6; i <= 6; ++i) {
        wmx_gfx_draw_line(g, 120 + i * 10, 136, 120 + i * 36 + shift - 12, 239, AN_CYN);
    }
    int fx = 120 + (int)(wmx_sin_phase((float)(ui->anim_ms % 3200u) / 3200.0f) * 56.0f);
    int fy = 78  + (int)(wmx_sin_phase((float)(ui->anim_ms % 1900u) / 1900.0f) * 18.0f);
    wmx_gfx_acid_blob(g, fx, fy, 26, 0.55f, 0.72f, 0.2f, 0.0f, 0.0f, 128u, 0.6f, 0.5f, ui->anim_ms);
    wmx_gfx_draw_text(g, 54u, 218u, "WOODMATRIX PERC", AN_ORG, AN_BG, 1u);
}

void wmx_ui_render(wmx_ui_t *ui, const wmx_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;
    if (!ui->needs_redraw) return;
    ui->needs_redraw = false;

    switch (ui->screen) {
    case WMX_SCR_SPLASH:      render_splash(ui); break;
    case WMX_SCR_PLAY:        render_play(ui, eng); break;
    case WMX_SCR_PARAMS:      render_params(ui, eng); break;
    case WMX_SCR_KEYB:        render_keyb(ui, eng); break;
    case WMX_SCR_SLOTS:       render_slots(ui, eng); break;
    case WMX_SCR_HELP:        render_help(ui, eng); break;
    case WMX_SCR_SCREENSAVER: render_screensaver(ui); break;
    default:                  render_params(ui, eng); break;
    }
    if (eng->rec_arm) {
        uint16_t rc = ((ui->anim_ms / 180u) & 1u) ? AN_RED : AN_ORG;
        wmx_gfx_draw_rect(&ui->gfx, 0u, 0u, WMX_UI_W, WMX_UI_H, rc);
        wmx_gfx_draw_rect(&ui->gfx, 1u, 1u, WMX_UI_W - 2u, WMX_UI_H - 2u, rc);
    }
}

/* ==================== 41 PHYSICAL FM-1 LEDS (14 BUTTONS + 27 KEYS) ==================== */

uint8_t wmx_ui_btn_led(const wmx_ui_t *ui, const wmx_engine_t *eng, uint16_t btn_id)
{
    if (!ui || !eng) return 0u;
    bool blink = ((ui->anim_ms / 180u) & 1u) != 0u;
    switch (btn_id) {
    case WMX_BTN_OCT_PLUS:
        if (!eng->playing) return 0u;
        return ((eng->step & 3u) == 0u) ? 3u : 1u; /* Pulses green/amber with beat while playing */
    case WMX_BTN_OCT_MINUS:
        return eng->playing ? 0u : 2u;              /* Lit when stopped */

    /* Melody alterers: subtle brightness gradient 1..1..2..3 left->right showing increasing strength! */
    case WMX_BTN_FX:  return 1u;
    case WMX_BTN_SEL: return 1u;
    case WMX_BTN_ENV: return 2u;
    case WMX_BTN_LFO: return 3u;

    /* Rhythm alterers: brightness gradient left->right; SAVE blinks on flash commit */
    case WMX_BTN_HOME: return 1u;
    case WMX_BTN_SAVE: return (ui->save_led_ms > 0u) ? (blink ? 3u : 0u) : 1u;
    case WMX_BTN_ARP:  return 2u;
    case WMX_BTN_SEQ:  return 3u;

    case WMX_BTN_EDIT: return (ui->screen == WMX_SCR_HELP) ? 3u : 1u;
    case WMX_BTN_PLAY: return (eng->undo_count > 0u) ? 2u : 0u;
    case WMX_BTN_GLO:  return (ui->fxanim == WMX_FXANIM_DRUM || ui->fxanim == WMX_FXANIM_NOTES) ? (blink ? 3u : 0u) : 2u;
    case WMX_BTN_REC:  return (ui->fxanim == WMX_FXANIM_DICE || ui->fxanim == WMX_FXANIM_SLOTMACH) ? (blink ? 3u : 0u) : 2u;
    default: return 0u;
    }
}

uint8_t wmx_ui_key_led(const wmx_ui_t *ui, const wmx_engine_t *eng, uint16_t key_id)
{
    if (!ui || !eng || key_id >= 27u) return 0u;
    if (eng->key_mask & (1u << key_id)) return 3u;
    if (eng->playing && eng->gate_open && eng->voice.last_hit_mask) {
        uint8_t m = eng->voice.last_hit_mask;
        if (key_id == 7u  && (m & WMX_BIT_SURDO))   return 3u; /* C4 = Surdo */
        if (key_id == 9u  && (m & WMX_BIT_CONGA))   return 3u; /* D4 = Conga */
        if (key_id == 11u && (m & WMX_BIT_CLAVE))   return 2u; /* E4 = Clave */
        if (key_id == 12u && (m & WMX_BIT_MARIMBA)) return 3u; /* F4 = Marimba */
        if (key_id == 14u && (m & WMX_BIT_SHAKER))  return 2u; /* G4 = Shaker */
        if (key_id == 16u && (m & WMX_BIT_AGOGO))   return 2u; /* A4 = Agogo */
    }
    return 0u;
}
