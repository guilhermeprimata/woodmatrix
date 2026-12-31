/* WOODMATRIX v2.0.0 - Top-level Acid Line Generator Engine (TB-303 + Sequencer + CHOP + FX + Undo) */
#ifndef WMX_ENGINE_H
#define WMX_ENGINE_H

#include "wmx/types.h"
#include "wmx/spsc.h"
#include "wmx/voice.h"
#include "wmx/fx.h"
#include "wmx/chop.h"

typedef enum {
    WMX_CMD_NONE = 0,
    WMX_CMD_PLAY,
    WMX_CMD_STOP,
    WMX_CMD_GEN_FULL,
    WMX_CMD_GEN_RHYTHM,
    WMX_CMD_GEN_MELODY,
    WMX_CMD_GEN_INSPIRE,
    WMX_CMD_LIVE_KEY,
    WMX_CMD_CLEAR_USER,
    WMX_CMD_ALTER_MELODY,
    WMX_CMD_ALTER_RHYTHM,
    WMX_CMD_UNDO,
    WMX_CMD_CHOP_KEYS,
    WMX_CMD_LOAD_SLOT,
    WMX_CMD_MIDI_BYTE,
    WMX_CMD_PANIC,
    WMX_CMD_SET_SPEAKER
} wmx_cmd_type_t;

typedef enum {
    WMX_OP_NONE = 0,
    WMX_OP_GEN_FULL_PARAMS,
    WMX_OP_GEN_FULL_RAND,
    WMX_OP_GEN_RHYTHM,
    WMX_OP_GEN_MELODY,
    WMX_OP_GEN_INSPIRE,
    WMX_OP_ALT_MELODY,
    WMX_OP_ALT_RHYTHM,
    WMX_OP_LOAD_SLOT
} wmx_pending_op_t;

typedef struct {
    uint32_t     sr;
    uint32_t     rng;
    uint32_t     dirty_gen;
    bool         flash_ok;
    uint32_t     flash_saves;

    wmx_track_t  live;                  /* Active playing/editing track (double-buffered from UI ops) */
    wmx_track_t  user_seed;
    bool         has_user_seed;
    uint8_t      kbd_mode;
    uint8_t      play_mode;
    uint8_t      arp_rate;
    int8_t       rec_oct;
    bool         rec_arm;
    bool         rec_replace;
    uint8_t      step_cursor;
    uint32_t     arp_sample_acc;
    uint8_t      arp_idx;
    int8_t       arp_dir;
    wmx_save_t   bank;                  /* 32 savable slots + global device settings */

    /* 8-level Undo ring buffer */
    wmx_track_t  undo_ring[WMX_UNDO_MAX];
    uint8_t      undo_head;
    uint8_t      undo_count;

    /* Sequencer transport & bar-quantized pending op */
    bool         playing;
    uint8_t      step;
    uint32_t     sample_in_step;
    uint32_t     step_len;
    uint32_t     gate_off_at;
    bool         fired;
    bool         gate_open;
    uint8_t      cur_midi;              /* Currently active MIDI note (for central-octave key LEDs) */
    uint32_t     wraps;

    uint8_t      pending_op;
    uint8_t      pending_arg;
    uint32_t     pending_seed;

    /* Audio engines */
    wmx_303_t    voice;
    wmx_fx_t     fx;
    wmx_chop_t   chop;
    wmx_spsc_t   cmd_q;

    /* Live CHOP key state mirrored for UI/LEDs */
    uint32_t     key_mask;
    uint8_t      chop_white;
    uint8_t      chop_black;

    /* MIDI I/O */
    uint8_t      midi_status;
    uint8_t      midi_d0;
    uint8_t      midi_need;
    uint8_t      midi_tx_buf[32];
    uint8_t      midi_tx_r;
    uint8_t      midi_tx_w;

    float        mono_buf[WMX_MAX_BLOCK];
    float        buf_l[WMX_MAX_BLOCK];
    float        buf_r[WMX_MAX_BLOCK];
} wmx_engine_t;

void   wmx_engine_init(wmx_engine_t *eng, uint32_t sample_rate);
void   wmx_engine_sync_hardware(wmx_engine_t *eng);
void   wmx_engine_process(wmx_engine_t *eng, float *out_lr, uint32_t frames);

/* Command posting (UI -> Audio ISR) */
bool   wmx_engine_post_play(wmx_engine_t *eng, bool start);
bool   wmx_engine_post_gen(wmx_engine_t *eng, uint8_t cmd_type, uint8_t arg, uint32_t seed);
bool   wmx_engine_post_undo(wmx_engine_t *eng);
bool   wmx_engine_post_live_key(wmx_engine_t *eng, uint8_t key_id, bool pressed);
bool   wmx_engine_post_clear_user(wmx_engine_t *eng);
bool   wmx_engine_post_chop_keys(wmx_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
bool   wmx_engine_post_load_slot(wmx_engine_t *eng, uint8_t slot);
bool   wmx_engine_post_midi_byte(wmx_engine_t *eng, uint8_t byte);
bool   wmx_engine_post_panic(wmx_engine_t *eng);
bool   wmx_engine_post_speaker(wmx_engine_t *eng, uint8_t mode);
size_t wmx_engine_pop_midi_tx(wmx_engine_t *eng, uint8_t *dst, size_t max_len);

/* Synchronous helpers for unit tests & UI direct ops */
void   wmx_engine_push_undo(wmx_engine_t *eng);
bool   wmx_engine_pop_undo(wmx_engine_t *eng);
void   wmx_engine_save_to_slot(wmx_engine_t *eng, uint8_t slot);
void   wmx_engine_load_from_slot(wmx_engine_t *eng, uint8_t slot);
uint32_t wmx_engine_step_len_for(const wmx_engine_t *eng, uint8_t s);

#endif
