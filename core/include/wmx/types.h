/* WOODMATRIX v1.0.0 - Organic Modal Wood, Skin & World Polyrhythmic Percussion Types (FM-1_754) */
#ifndef WMX_TYPES_H
#define WMX_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WMX_MAGIC          0x31584D57u /* 'WMX1' */
#define WMX_FORMAT_VERSION 1u
#define WMX_MAX_BLOCK      256u
#define WMX_CTRL_BLOCK     8u

#define WMX_STEPS          64u
#define WMX_SLOTS          32u
#define WMX_UNDO_MAX       8u

/* 6 organic percussion voices packed in r_flags bits 0..5 */
#define WMX_BIT_SURDO    0x01u /* Surdo / Djembe / Cajon Low */
#define WMX_BIT_CONGA    0x02u /* Conga / Bongo / Darbuka Slap */
#define WMX_BIT_CLAVE    0x04u /* Rosewood Clave / Woodblock / Rim */
#define WMX_BIT_MARIMBA  0x08u /* Tuned Marimba-Log / Balafon */
#define WMX_BIT_SHAKER   0x10u /* Shekere / Caxixi / Guiro */
#define WMX_BIT_AGOGO    0x20u /* Agogo / Mambo Bell / Triangle */
#define WMX_BIT_ACC      0x40u /* Accented strike */
#define WMX_BIT_GHOST    0x80u /* Soft ghost stroke */

/* Compatibility aliases for shared UI/test step ring */
#define WMX_RF_ON        0x3Fu
#define WMX_RF_TIE       0x00u
#define WMX_RF_ACCENT    WMX_BIT_ACC
#define WMX_MF_SLIDE     0x01u /* Flam / grace-note drag flag! */

typedef enum {
    /* Page 0: GLOBAL */
    AP_BPM = 0,     /* 65..180 BPM */
    AP_SWING,       /* 50..75 % */
    AP_LENGTH,      /* 0..5 -> 8, 12, 16, 24, 32, 64 steps (4/4 & 6/8 native!) */
    AP_COMPLEXITY,  /* 0..15 -> 16 World/Tribal Styles */
    /* Page 1: ENVELOPE (Acoustic Resonance & Decay) */
    AP_ENV_A,       /* 0..100 Skin Decay (Surdo/Conga) */
    AP_ENV_D,       /* 0..100 Wood Ring (Clave/Marimba) */
    AP_ENV_S,       /* 0..100 Shaker/Guiro Length */
    AP_ENV_R,       /* 0..100 Global Damping / Tightness */
    /* Page 2: ASPECT (Organic Materials) */
    AP_WAVE,        /* 0..100 Ensemble Model (Afro-Wood -> Latin -> Samba -> Acoustic -> Tribal) */
    AP_CONTOUR,     /* 0..100 Mallet Hardness (Soft Felt -> Rosewood) */
    AP_WARM,        /* 0..100 Hollow Gourd/Shell Body Resonance */
    AP_SATUR,       /* 0..100 Warm Tape Preamp */
    /* Page 3: PATTERN (Polyrhythm & Organic Groove) */
    AP_DENSITY,     /* 15..100 % Density */
    AP_RANGE,       /* 0..100 % Polyrhythm & Syncopation */
    AP_SLIDE,       /* 0..100 % Flams & Microtiming Humanize */
    AP_CHAOS,       /* 0..100 % Ghost Perc & Bar Fills */
    /* Page 4: AUDIO (Single-Knob Studio Bus FX) */
    AP_COMP,        /* 0..100 % Warm Bus Glue */
    AP_DIST,        /* 0..100 % Analog Tape Saturation */
    AP_REVERB,      /* 0..100 % Wooden Studio Room Reverb */
    AP_DELAY,       /* 0..100 % Organic Dub Echo */
    /* 6 Live Performance Knobs (PLAY Screen) */
    AP_CUTOFF,      /* 0..100 % Bipolar Tone Filter (50=Natural, <47=Warm LP, >53=Air HP) */
    AP_RESO,        /* 0..100 % Low Skin Weight (Surdo/Djembe) */
    AP_ENVMOD,      /* 0..100 % Wood & Marimba Presence */
    AP_DECAY,       /* 0..100 % Live Flam / Roll Energy */
    AP_TUNE,        /* -12..+12 ST Global Wood & Skin Pitch */
    AP_ACCENT,      /* 0..100 % Groove Accent & Punch */
    AP_COUNT
} wmx_acid_param_t;

typedef enum {
    PG_GLOBAL = 0,
    PG_ENVELOPE,
    PG_ASPECT,
    PG_PATTERN,
    PG_AUDIO,
    PG_COUNT
} wmx_param_page_t;

typedef struct {
    uint8_t r_flags;   /* bits 0..5 = 6 perc pieces, bit 6 = ACC, bit 7 = GHOST */
    uint8_t gate;      /* velocity 35..127 */
    int8_t  degree;    /* marimba/balafon pentatonic scale degree (0..7) */
    int8_t  oct;       /* humanize microtiming ticks (0..10) + agogo hi/lo */
    uint8_t m_flags;   /* bit0=FLAM grace note, bit1=conga slap, bit2=agogo high */
} wmx_step_t;

#define WMX_STYLE_COUNT 16u

typedef struct {
    uint8_t    used;
    uint8_t    root;          /* Base marimba/skin root MIDI (48..60) */
    uint8_t    scale;         /* Active World Style 0..15 */
    uint8_t    reserved;
    int16_t    p[AP_COUNT];
    wmx_step_t steps[WMX_STEPS];
} wmx_track_t;

typedef struct {
    uint32_t    magic;
    uint8_t     active_slot;
    uint8_t     speaker_mode;
    uint8_t     midi_ch;
    uint8_t     reserved;
    wmx_track_t slots[WMX_SLOTS];
} wmx_save_t;

typedef struct {
    const char *name;
    int16_t     min;
    int16_t     max;
    int16_t     def;
} wmx_param_info_t;

extern const wmx_param_info_t wmx_param_info[AP_COUNT];


/* Track Origin & Safe Live/Step/Arp Keyboard Recording Modes (v2) */
#define WMX_ORIGIN_GEN      0u
#define WMX_ORIGIN_USER     1u
#define WMX_ORIGIN_INSPIRED 2u
#define WMX_KBD_CHOP        0u
#define WMX_KBD_PLAY        1u
#define WMX_MF_RAW_MIDI     0x80u

typedef enum {
    WMX_PMODE_LIVE = 0,
    WMX_PMODE_STEP,
    WMX_PMODE_ARP_UP,
    WMX_PMODE_ARP_DN,
    WMX_PMODE_ARP_UD,
    WMX_PMODE_ARP_RND,
    WMX_PMODE_COUNT
} wmx_play_mode_t;

#endif
