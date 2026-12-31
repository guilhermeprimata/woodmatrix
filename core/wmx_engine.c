/* WOODMATRIX v2.0.0 - Top-level Audio Engine (Bar-Quantized Acid Ops, Undo, CHOP & MIDI) */
#include "wmx/engine.h"
#include <string.h>

#define WMX_NONE_U32 0xFFFFFFFFu

static void midi_tx_push(wmx_engine_t *eng, uint8_t b)
{
    uint8_t next = (uint8_t)((eng->midi_tx_w + 1u) & 31u);
    if (next != eng->midi_tx_r) {
        eng->midi_tx_buf[eng->midi_tx_w] = b;
        eng->midi_tx_w = next;
    }
}

void wmx_engine_push_undo(wmx_engine_t *eng)
{
    if (!eng) return;
    eng->undo_ring[eng->undo_head] = eng->live;
    eng->undo_head = (uint8_t)((eng->undo_head + 1u) % WMX_UNDO_MAX);
    if (eng->undo_count < WMX_UNDO_MAX) eng->undo_count++;
}

bool wmx_engine_pop_undo(wmx_engine_t *eng)
{
    if (!eng || eng->undo_count == 0u) return false;
    eng->undo_head = (uint8_t)((eng->undo_head + WMX_UNDO_MAX - 1u) % WMX_UNDO_MAX);
    eng->undo_count--;
    eng->live = eng->undo_ring[eng->undo_head];
    uint8_t len = wmx_track_length_steps(&eng->live);
    if (eng->step >= len) eng->step = 0u;
    wmx_engine_sync_hardware(eng);
    eng->dirty_gen++;
    return true;
}

uint32_t wmx_engine_step_len_for(const wmx_engine_t *eng, uint8_t s)
{
    float bpm = (float)wmx_clampi(eng->live.p[AP_BPM], 60, 200);
    float base = (float)eng->sr * 60.0f / (bpm * 4.0f); /* 16th-note step */
    float sw = (float)wmx_clampi(eng->live.p[AP_SWING], 50, 75) * 0.01f;
    float len = (s & 1u) ? base * 2.0f * (1.0f - sw) : base * 2.0f * sw;
    return (len < 16.0f) ? 16u : (uint32_t)len;
}

void wmx_engine_sync_hardware(wmx_engine_t *eng)
{
    if (!eng) return;
    wmx_303_set_speaker(&eng->voice, eng->bank.speaker_mode);
    wmx_fx_set_speaker(&eng->fx, eng->bank.speaker_mode);
    wmx_fx_set_tempo(&eng->fx, (float)wmx_clampi(eng->live.p[AP_BPM], 60, 200));
}

void wmx_engine_init(wmx_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    wmx_dsp_tables_init();
    eng->sr = (sample_rate >= 8000u && sample_rate <= 96000u) ? sample_rate : 44118u;
    eng->rng = 0x303AC1D5u;
    eng->gate_off_at = WMX_NONE_U32;
    eng->chop_white = 255u;
    eng->chop_black = 255u;
    eng->arp_rate = 1u;
    eng->arp_dir  = 1;

    wmx_spsc_init(&eng->cmd_q);
    eng->bank.magic = WMX_MAGIC;
    eng->bank.speaker_mode = 0u; /* FM-1 internal speaker balanced psychoacoustic mode */
    eng->bank.midi_ch = 0u;
    wmx_track_init_default(&eng->live, &eng->rng);

    float sr = (float)eng->sr;
    wmx_303_init(&eng->voice, sr);
    wmx_fx_init(&eng->fx, sr);
    wmx_chop_init(&eng->chop, sr);
    eng->step_len = wmx_engine_step_len_for(eng, 0u);
    wmx_engine_sync_hardware(eng);
}

void wmx_engine_save_to_slot(wmx_engine_t *eng, uint8_t slot)
{
    if (!eng) return;
    slot %= WMX_SLOTS;
    eng->bank.slots[slot] = eng->live;
    eng->bank.slots[slot].used = 1u;
    eng->bank.active_slot = slot;
    eng->dirty_gen++;
}

void wmx_engine_load_from_slot(wmx_engine_t *eng, uint8_t slot)
{
    if (!eng) return;
    slot %= WMX_SLOTS;
    if (eng->bank.slots[slot].used) {
        wmx_engine_push_undo(eng);
        eng->live = eng->bank.slots[slot];
        eng->bank.active_slot = slot;
        uint8_t len = wmx_track_length_steps(&eng->live);
        if (eng->step >= len) eng->step = 0u;
        wmx_engine_sync_hardware(eng);
        eng->dirty_gen++;
    }
}

static void apply_track_op(wmx_engine_t *eng, uint8_t op, uint8_t arg, uint32_t seed)
{
    uint32_t rng = seed ? seed : (eng->rng ^ 0xA55A1234u);
    wmx_engine_push_undo(eng);
    switch (op) {
    case WMX_OP_GEN_FULL_PARAMS: wmx_gen_full(&eng->live, &rng); break;
    case WMX_OP_GEN_FULL_RAND:   wmx_gen_randomize_params(&eng->live, &rng); wmx_gen_full(&eng->live, &rng); break;
    case WMX_OP_GEN_RHYTHM:      wmx_gen_rhythm(&eng->live, &rng); break;
    case WMX_OP_GEN_INSPIRE: {
        const wmx_track_t *src = eng->has_user_seed ? &eng->user_seed : &eng->live;
        wmx_gen_inspire(&eng->live, src, &rng);
        break;
    }
    case WMX_OP_GEN_MELODY:      wmx_gen_melody(&eng->live, &rng); break;
    case WMX_OP_ALT_MELODY:      wmx_alter_melody(&eng->live, arg, &rng); break;
    case WMX_OP_ALT_RHYTHM:      wmx_alter_rhythm(&eng->live, arg, &rng); break;
    case WMX_OP_LOAD_SLOT:       wmx_engine_load_from_slot(eng, arg); break;
    default: break;
    }
    eng->rng = rng;
    wmx_engine_sync_hardware(eng);
    eng->dirty_gen++;
}

static void seq_start(wmx_engine_t *eng)
{
    eng->step = 0u;
    eng->sample_in_step = 0u;
    eng->fired = false;
    eng->gate_open = false;
    eng->gate_off_at = WMX_NONE_U32;
    eng->step_len = wmx_engine_step_len_for(eng, 0u);
    eng->playing = true;
}

static void seq_stop(wmx_engine_t *eng)
{
    if (eng->gate_open) wmx_303_note_off(&eng->voice);
    eng->gate_open = false;
    eng->playing = false;
    eng->gate_off_at = WMX_NONE_U32;
    eng->pending_op = WMX_OP_NONE;
}

static void fire_step(wmx_engine_t *eng)
{
    const wmx_step_t *st = &eng->live.steps[eng->step];
    eng->step_len = wmx_engine_step_len_for(eng, eng->step);
    eng->live.scale = (uint8_t)wmx_clampi(eng->live.p[AP_COMPLEXITY], 0, (int)WMX_STYLE_COUNT - 1);

    if (!(st->r_flags & WMX_RF_ON)) {
        eng->gate_open = false;
        eng->gate_off_at = WMX_NONE_U32;
        return;
    }

    uint8_t midi = wmx_step_to_midi(&eng->live, st);
    eng->cur_midi = midi;
    wmx_perc_trigger_step(&eng->voice, &eng->live, st, eng->step_len);
    eng->gate_open = true;
    eng->gate_off_at = (eng->step_len * 3u) / 4u;
    if (eng->gate_off_at < 8u) eng->gate_off_at = 8u;
}

static void handle_midi_byte(wmx_engine_t *eng, uint8_t b)
{
    if (b >= 0xF8u) {
        if (b == 0xFAu) seq_start(eng);
        else if (b == 0xFCu) seq_stop(eng);
        else if (b == 0xFBu) eng->playing = true;
        return;
    }
    if (b & 0x80u) {
        if (b >= 0xF0u) { eng->midi_status = 0u; eng->midi_need = 0u; return; }
        eng->midi_status = b;
        uint8_t hi = (uint8_t)(b & 0xF0u);
        eng->midi_need = (hi == 0xC0u || hi == 0xD0u) ? 1u : 2u;
        return;
    }
    if (eng->midi_status == 0u || eng->midi_need == 0u) return;
    if (eng->midi_need == 2u) { eng->midi_d0 = b; eng->midi_need = 1u; return; }

    uint8_t ch = (uint8_t)(eng->midi_status & 0x0Fu);
    uint8_t hi = (uint8_t)(eng->midi_status & 0xF0u);
    eng->midi_need = (hi == 0xC0u || hi == 0xD0u) ? 1u : 2u;
    if (ch != eng->bank.midi_ch) return;

    if (hi == 0xB0u) {
        uint8_t cc = eng->midi_d0;
        int8_t val = (int8_t)((b * 100u) / 127u);
        if (cc == 74u)      eng->live.p[AP_CUTOFF] = val;
        else if (cc == 71u) eng->live.p[AP_RESO]   = val;
        else if (cc == 73u) eng->live.p[AP_ENVMOD] = val;
        else if (cc == 72u) eng->live.p[AP_DECAY]  = val;
    }
}

static void queue_or_apply(wmx_engine_t *eng, uint8_t op, uint8_t arg, uint32_t seed)
{
    if (eng->playing) {
        /* Apply seamlessly at bar wrap (or immediately on step 0) without cutting notes mid-step */
        eng->pending_op   = op;
        eng->pending_arg  = arg;
        eng->pending_seed = seed;
    } else {
        apply_track_op(eng, op, arg, seed);
    }
}


static void record_user_pad(wmx_engine_t *eng, uint8_t step_idx, uint8_t mask, uint8_t vel, int8_t deg, uint8_t mf)
{
    uint8_t len = wmx_track_length_steps(&eng->live);
    step_idx %= len;
    if (eng->live.reserved != WMX_ORIGIN_USER) {
        wmx_engine_push_undo(eng);
        if (eng->rec_replace) {
            for (uint8_t s = 0u; s < WMX_STEPS; ++s) eng->live.steps[s].r_flags = 0u;
        }
    }
    wmx_step_t *st = &eng->live.steps[step_idx];
    if (eng->rec_replace) st->r_flags = mask;
    else                  st->r_flags |= mask;
    st->gate    = vel;
    st->degree  = deg;
    st->m_flags |= mf;
    eng->live.reserved = WMX_ORIGIN_USER;
    eng->user_seed     = eng->live;
    eng->has_user_seed = true;
    eng->dirty_gen++;
}

static void handle_live_key(wmx_engine_t *eng, uint8_t key_id, bool pressed)
{
    if (!eng || key_id >= 27u || !pressed) return;
    /* Map 27 keys cleanly to all 6 drum/percussion pieces + accents & rolls/flams! */
    uint8_t piece = (uint8_t)(1u << (key_id % 6u));
    bool acc  = (key_id >= 12u);
    bool roll = (key_id >= 18u);
    uint8_t mask = (uint8_t)(piece | (acc ? WMX_RF_ACCENT : 0u));
    uint8_t vel  = acc ? 122u : 94u;
    int8_t  deg  = (int8_t)(key_id % 8u);
    uint8_t mf   = roll ? WMX_MF_SLIDE : 0u;
    wmx_step_t tmp = { .r_flags = mask, .gate = vel, .degree = deg, .oct = 0, .m_flags = mf };

    if (eng->play_mode == WMX_PMODE_LIVE) {
        wmx_perc_trigger_step(&eng->voice, &eng->live, &tmp, eng->step_len);
        if (eng->rec_arm && eng->playing) {
            uint8_t ts = eng->step;
            if (eng->sample_in_step > eng->step_len / 2u) ts = (uint8_t)((ts + 1u) % wmx_track_length_steps(&eng->live));
            record_user_pad(eng, ts, mask, vel, deg, mf);
        }
    } else if (eng->play_mode == WMX_PMODE_STEP) {
        wmx_perc_trigger_step(&eng->voice, &eng->live, &tmp, eng->step_len);
        record_user_pad(eng, eng->step_cursor, mask, vel, deg, mf);
        eng->step_cursor = (uint8_t)((eng->step_cursor + 1u) % wmx_track_length_steps(&eng->live));
    } else if ((eng->key_mask & ~(1u << key_id)) == 0u) {
        eng->arp_sample_acc = 0u; eng->arp_idx = 0u; eng->arp_dir = 1;
    }
}

static void tick_arpeggiator(wmx_engine_t *eng, uint32_t sub)
{
    if (eng->kbd_mode != WMX_KBD_PLAY || eng->play_mode < WMX_PMODE_ARP_UP || eng->key_mask == 0u) return;
    uint8_t keys[27], ncnt = 0u;
    for (uint8_t k = 0u; k < 27u; ++k) if (eng->key_mask & (1u << k)) keys[ncnt++] = k;
    if (ncnt == 0u) return;
    static const float k_div[4] = { 2.0f, 4.0f, 6.0f, 8.0f };
    float bpm = (float)wmx_clampi(eng->live.p[AP_BPM], 60, 200);
    uint32_t period = (uint32_t)((float)eng->sr * 60.0f / (bpm * k_div[eng->arp_rate & 3u]));
    if (period < 512u) period = 512u;
    if (eng->arp_sample_acc == 0u) {
        uint8_t pick = eng->arp_idx % ncnt;
        eng->arp_idx = (uint8_t)((eng->arp_idx + 1u) % ncnt);
        uint8_t k = keys[pick];
        uint8_t mask = (uint8_t)((1u << (k % 6u)) | (pick == 0u ? WMX_RF_ACCENT : 0u));
        wmx_step_t tmp = { .r_flags = mask, .gate = 112u, .degree = (int8_t)(k % 8u), .oct = 0, .m_flags = 0u };
        wmx_perc_trigger_step(&eng->voice, &eng->live, &tmp, period);
        if (eng->rec_arm && eng->playing) record_user_pad(eng, eng->step, mask, 112u, tmp.degree, 0u);
    }
    eng->arp_sample_acc += sub;
    if (eng->arp_sample_acc >= period) eng->arp_sample_acc = 0u;
}

static void drain_commands(wmx_engine_t *eng)
{
    wmx_msg_t msg;
    while (wmx_spsc_pop(&eng->cmd_q, &msg)) {
        switch (msg.type) {
        case WMX_CMD_PLAY:
            if (!eng->playing) { seq_start(eng); midi_tx_push(eng, 0xFAu); }
            break;
        case WMX_CMD_STOP:
            if (eng->playing) { seq_stop(eng); midi_tx_push(eng, 0xFCu); }
            break;
        case WMX_CMD_GEN_FULL:
            queue_or_apply(eng, msg.a ? WMX_OP_GEN_FULL_RAND : WMX_OP_GEN_FULL_PARAMS, 0u, (uint32_t)msg.i32);
            break;
        case WMX_CMD_GEN_RHYTHM:
            queue_or_apply(eng, WMX_OP_GEN_RHYTHM, 0u, (uint32_t)msg.i32);
            break;
        case WMX_CMD_GEN_INSPIRE:
            queue_or_apply(eng, WMX_OP_GEN_INSPIRE, 0u, (uint32_t)msg.i32);
            break;
        case WMX_CMD_LIVE_KEY:
            handle_live_key(eng, msg.a, msg.b != 0u);
            break;
        case WMX_CMD_CLEAR_USER:
            wmx_engine_push_undo(eng);
            for (uint8_t s = 0u; s < WMX_STEPS; ++s) eng->live.steps[s].r_flags = 0u;
            eng->live.reserved = WMX_ORIGIN_USER;
            eng->user_seed     = eng->live;
            eng->has_user_seed = true;
            eng->step_cursor   = 0u;
            eng->dirty_gen++;
            break;
        case WMX_CMD_GEN_MELODY:
            queue_or_apply(eng, WMX_OP_GEN_MELODY, 0u, (uint32_t)msg.i32);
            break;
        case WMX_CMD_ALTER_MELODY:
            queue_or_apply(eng, WMX_OP_ALT_MELODY, msg.a, (uint32_t)msg.i32);
            break;
        case WMX_CMD_ALTER_RHYTHM:
            queue_or_apply(eng, WMX_OP_ALT_RHYTHM, msg.a, (uint32_t)msg.i32);
            break;
        case WMX_CMD_UNDO:
            (void)wmx_engine_pop_undo(eng);
            break;
        case WMX_CMD_LOAD_SLOT:
            queue_or_apply(eng, WMX_OP_LOAD_SLOT, msg.a, 0u);
            break;
        case WMX_CMD_CHOP_KEYS:
            eng->key_mask   = (uint32_t)msg.i32;
            eng->chop_white = msg.a;
            eng->chop_black = msg.b;
            wmx_chop_set_keys(&eng->chop, eng->key_mask, eng->chop_white, eng->chop_black);
            break;
        case WMX_CMD_MIDI_BYTE:
            handle_midi_byte(eng, msg.a);
            break;
        case WMX_CMD_SET_SPEAKER:
            eng->bank.speaker_mode = msg.a ? 1u : 0u;
            wmx_engine_sync_hardware(eng);
            break;
        case WMX_CMD_PANIC:
            seq_stop(eng);
            wmx_303_all_off(&eng->voice);
            wmx_fx_reset(&eng->fx);
            wmx_chop_set_keys(&eng->chop, 0u, 255u, 255u);
            break;
        default:
            break;
        }
    }
}

void wmx_engine_process(wmx_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_commands(eng);

    float bpm = (float)wmx_clampi(eng->live.p[AP_BPM], 60, 200);
    wmx_fx_set_tempo(&eng->fx, bpm);

    uint32_t done = 0u;
    while (done < frames) {
        uint32_t sub = frames - done;
        if (sub > WMX_MAX_BLOCK) sub = WMX_MAX_BLOCK;

        tick_arpeggiator(eng, sub);

        if (eng->playing) {
            if (!eng->fired && eng->sample_in_step == 0u) {
                fire_step(eng);
                eng->fired = true;
            }
            if (eng->gate_off_at != WMX_NONE_U32 && eng->sample_in_step >= eng->gate_off_at) {
                if (eng->gate_open) { wmx_303_note_off(&eng->voice); eng->gate_open = false; }
                eng->gate_off_at = WMX_NONE_U32;
            }
            uint32_t dist = (eng->step_len > eng->sample_in_step) ? (eng->step_len - eng->sample_in_step) : 1u;
            if (eng->gate_off_at != WMX_NONE_U32 && eng->gate_off_at > eng->sample_in_step) {
                uint32_t gd = eng->gate_off_at - eng->sample_in_step;
                if (gd < dist) dist = gd;
            }
            if (dist < sub) sub = dist ? dist : 1u;
        }

        wmx_perc_render_stereo(&eng->voice, &eng->live, eng->buf_l, eng->buf_r, sub);
        wmx_fx_pre_chop(&eng->fx, &eng->live, NULL, eng->buf_l, eng->buf_r, sub);
        wmx_chop_process(&eng->chop, eng->buf_l, eng->buf_r, sub, bpm);
        wmx_fx_post_chop(&eng->fx, &eng->live, eng->buf_l, eng->buf_r, &out_lr[done * 2u], sub);

        if (eng->playing) {
            eng->sample_in_step += sub;
            if (eng->sample_in_step >= eng->step_len) {
                eng->sample_in_step = 0u;
                eng->fired = false;
                eng->step++;
                uint8_t len = wmx_track_length_steps(&eng->live);
                /* Trigger pending generator/alterer at bar wrap (every 16 steps or pattern wrap) so changes feel snappy & tight! */
                bool bar_boundary = ((eng->step % 16u) == 0u) || (eng->step >= len);
                if (eng->step >= len) {
                    eng->step = 0u;
                    eng->wraps++;
                }
                if (bar_boundary && eng->pending_op != WMX_OP_NONE) {
                    uint8_t op = eng->pending_op;
                    uint8_t arg = eng->pending_arg;
                    uint32_t seed = eng->pending_seed;
                    eng->pending_op = WMX_OP_NONE;
                    apply_track_op(eng, op, arg, seed);
                }
                eng->step_len = wmx_engine_step_len_for(eng, eng->step);
            }
        }
        done += sub;
    }
}

bool wmx_engine_post_play(wmx_engine_t *eng, bool start)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = (uint8_t)(start ? WMX_CMD_PLAY : WMX_CMD_STOP) };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_gen(wmx_engine_t *eng, uint8_t cmd_type, uint8_t arg, uint32_t seed)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = cmd_type, .a = arg, .i32 = (int32_t)seed };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_undo(wmx_engine_t *eng)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_UNDO };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_chop_keys(wmx_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_CHOP_KEYS, .a = white_idx, .b = black_idx, .i32 = (int32_t)key_mask };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_load_slot(wmx_engine_t *eng, uint8_t slot)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_LOAD_SLOT, .a = slot };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_midi_byte(wmx_engine_t *eng, uint8_t byte)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_MIDI_BYTE, .a = byte };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_panic(wmx_engine_t *eng)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_PANIC };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_speaker(wmx_engine_t *eng, uint8_t mode)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_SET_SPEAKER, .a = mode };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

size_t wmx_engine_pop_midi_tx(wmx_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && eng->midi_tx_r != eng->midi_tx_w) {
        dst[n++] = eng->midi_tx_buf[eng->midi_tx_r];
        eng->midi_tx_r = (uint8_t)((eng->midi_tx_r + 1u) & 31u);
    }
    return n;
}

bool wmx_engine_post_live_key(wmx_engine_t *eng, uint8_t key_id, bool pressed)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_LIVE_KEY, .a = key_id, .b = pressed ? 1u : 0u };
    return wmx_spsc_push(&eng->cmd_q, &m);
}

bool wmx_engine_post_clear_user(wmx_engine_t *eng)
{
    if (!eng) return false;
    wmx_msg_t m = { .type = WMX_CMD_CLEAR_USER };
    return wmx_spsc_push(&eng->cmd_q, &m);
}
