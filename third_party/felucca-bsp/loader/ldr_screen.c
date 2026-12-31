/* SPDX-License-Identifier: MPL-2.0
 * Base Felucca OTA screen (C) 2026 Charles Vestal; Projeto Primata AudioTech Cyber-Neon OTA UI (C) 2026
 * Runs entirely from RAM inside loader.c (80 KiB LDR region) with interrupts off.
 * Preserves 100% of Felucca OTA safety invariants: DO NOT UNPLUG / DO NOT POWER OFF / USB LOST / DONE. */
#ifndef LDR_SCREEN_TEST
#include "../boards/fm1/fm1_lcd_hw.h"
#endif
#include "../boards/fm1/fm1_lcd_init.h"

#ifndef LDR_APP_NAME
#define LDR_APP_NAME "PRIMATA OS"
#endif
#ifndef LDR_ACCENT
#define LDR_ACCENT 0xFFE0u /* Neon Yellow default (RGB565) */
#endif

#define SCR_BG        0x0863u /* #090C16 deep cyber midnight */
#define SCR_PANEL     0x10C6u /* #121830 dark bezel header */
#define SCR_FG        0xFFFFu /* crisp white */
#define SCR_CYAN      0x07FFu /* electric cyan highlight */
#define SCR_WARN      0xFD20u /* bright amber warning */
#define SCR_ERR       0xF800u /* red USB lost */
#define SCR_OK        0x07E6u /* neon green done */
#define SCR_BAR       ((uint16_t)(LDR_ACCENT))
#define SCR_TRACK     0x18E8u /* dark track inside bar */
#define SCR_DIM       0x6B6Du /* subtle footer text */

#define SCR_BAR_X       24u
#define SCR_BAR_Y      164u
#define SCR_BAR_W      192u
#define SCR_BAR_H       16u
#define SCR_PC_Y       188u
#define SCR_ROWS        21u
#define SCR_LOST_POLLS 4000u
#define SCR_SWEEP_POLLS 200u
#define SCR_SWEEP_W      24u
#define SCR_SWEEP_STEP    6u

static uint16_t scr_strip[240u * SCR_ROWS];
static uint8_t  scr_small[14];
static uint32_t scr_shown;
static uint32_t scr_pc;
static uint32_t scr_quiet;
static uint32_t scr_wait, scr_sweep;
static uint8_t  scr_on, scr_armed;
static uint8_t  scr_state;

/* Full 5x7 uppercase + digits + symbols font (row-major, bit 4 = left) */
static const struct { char c; uint8_t rows[7]; } SCR_FONT[] = {
    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
    { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
    { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
    { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
    { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
    { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
    { '%', { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } },
    { '/', { 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } },
    { ':', { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 } },
    { '!', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } },
    { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
    { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
    { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A } },
    { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
    { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },
};

static void scr_cmd(uint8_t c)
{
    fm1_lcd_send_cmd(c);
    fm1_lcd_wait();
    fm1_lcd_deselect();
}

static void scr_data(const void *p, uint32_t n)
{
    fm1_lcd_send_data(p, n);
    fm1_lcd_wait();
    fm1_lcd_deselect();
}

static void scr_window(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    scr_small[0] = (uint8_t)(x0 >> 8); scr_small[1] = (uint8_t)x0;
    scr_small[2] = (uint8_t)(x1 >> 8); scr_small[3] = (uint8_t)x1;
    scr_cmd(0x2A);
    scr_data(scr_small, 4);
    scr_small[4] = (uint8_t)(y0 >> 8); scr_small[5] = (uint8_t)y0;
    scr_small[6] = (uint8_t)(y1 >> 8); scr_small[7] = (uint8_t)y1;
    scr_cmd(0x2B);
    scr_data(scr_small + 4, 4);
    scr_cmd(0x2C);
}

static uint16_t scr_swap(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

static void scr_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, n = w * h, k = 240u * SCR_ROWS;
    uint16_t sw = scr_swap(c);
    if (!w || !h) return;
    for (i = 0; i < k && i < n; i++)
        scr_strip[i] = sw;
    scr_window(x, y, x + w - 1u, y + h - 1u);
    for (; n; n -= k) {
        if (k > n) k = n;
        scr_data(scr_strip, k * 2u);
    }
}

static void scr_frame(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t t, uint16_t c)
{
    scr_fill(x, y, w, t, c);
    scr_fill(x, y + h - t, w, t, c);
    scr_fill(x, y, t, h, c);
    scr_fill(x + w - t, y, t, h, c);
}

static void scr_text_col(uint32_t y, const char *s, uint32_t scale, uint32_t cols, uint16_t fg, uint16_t bg)
{
    uint32_t len = 0, i, r, b, sx, sy, x0, w, pad;
    uint16_t fg_s = scr_swap(fg), bg_s = scr_swap(bg);
    while (s[len]) len++;
    if (cols < len) cols = len;
    w = cols * 6u * scale - scale;
    if (w > 224u) { w = 224u; }
    x0 = (240u - w) / 2u;
    pad = (cols > len) ? ((cols - len) * 6u * scale / 2u) : 0u;
    for (i = 0; i < w * 7u * scale; i++)
        scr_strip[i] = bg_s;
    for (i = 0; i < len; i++) {
        const uint8_t *g = 0;
        uint32_t f;
        char ch = s[i];
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        for (f = 0; f < sizeof SCR_FONT / sizeof SCR_FONT[0]; f++)
            if (SCR_FONT[f].c == ch) g = SCR_FONT[f].rows;
        if (!g) continue;
        for (r = 0; r < 7u; r++)
            for (b = 0; b < 5u; b++)
                if (g[r] & (0x10u >> b))
                    for (sy = 0; sy < scale; sy++)
                        for (sx = 0; sx < scale; sx++) {
                            uint32_t px = pad + (i * 6u + b) * scale + sx;
                            if (px < w)
                                scr_strip[(r * scale + sy) * w + px] = fg_s;
                        }
    }
    scr_window(x0, y, x0 + w - 1u, y + 7u * scale - 1u);
    scr_data(scr_strip, w * 7u * scale * 2u);
}

static void scr_lines(const char *big, const char *small, uint32_t warn, uint16_t big_col)
{
    scr_text_col(96u,  big,   2, 14, big_col, SCR_BG);
    scr_text_col(118u, small, 1, 28, SCR_FG,  SCR_BG);
    scr_text_col(134u, warn ? "DO NOT POWER OFF" : "READY TO PLAY!", 1, 28, warn ? SCR_WARN : SCR_OK, SCR_BG);
}

static void scr_bar_draw_slice(uint32_t x_rel, uint32_t w_px, uint16_t c)
{
    /* Draw segmented cyber-neon LED blocks (2px dark groove every 12px) */
    uint32_t x;
    for (x = x_rel; x < x_rel + w_px; x++) {
        uint16_t col = ((x % 12u) >= 10u) ? SCR_BG : c;
        scr_fill(SCR_BAR_X + x, SCR_BAR_Y, 1u, SCR_BAR_H, col);
    }
}

static void scr_sweep_step(void)
{
    if (scr_sweep)
        scr_bar_draw_slice(scr_sweep - 1u, SCR_SWEEP_W, SCR_TRACK);
    scr_sweep = scr_sweep && scr_sweep + SCR_SWEEP_STEP <= SCR_BAR_W - SCR_SWEEP_W + 1u
              ? scr_sweep + SCR_SWEEP_STEP : 1u;
    scr_bar_draw_slice(scr_sweep - 1u, SCR_SWEEP_W, SCR_BAR);
}

static void scr_percent(uint32_t pc)
{
    char t[5], *p = t;
    if (pc >= 100u) *p++ = '1';
    if (pc >= 10u)  *p++ = (char)('0' + pc / 10u % 10u);
    *p++ = (char)('0' + pc % 10u);
    *p++ = '%';
    *p = 0;
    scr_text_col(SCR_PC_Y, t, 2, 4, SCR_BAR, SCR_BG);
}

static void ldr_screen_init(void)
{
    uint32_t i, k;
    fm1_lcd_hw_init();
    fm1_delay_ms(20);
    for (i = 0; i < sizeof FM1_LCD_INIT; i += 2u + FM1_LCD_INIT[i + 1u]) {
        const uint8_t *c = &FM1_LCD_INIT[i];
        if (c[0] == FM1_LCD_INIT_WAIT) { fm1_delay_ms(c[2]); continue; }
        scr_cmd(c[0]);
        for (k = 0; k < c[1]; k++) scr_small[k] = c[2u + k];
        if (c[1]) scr_data(scr_small, c[1]);
    }

    /* Cyber-Neon Projeto Primata AudioTech OTA Splash */
    scr_fill(0, 0, 240, 240, SCR_BG);
    scr_frame(4, 4, 232, 232, 2, SCR_BAR);
    scr_frame(8, 8, 224, 224, 1, SCR_PANEL);

    /* Top Brand Bar */
    scr_fill(10, 10, 220, 24, SCR_PANEL);
    scr_fill(10, 34, 220, 2,  SCR_BAR);
    scr_text_col(18, "PROJETO PRIMATA // OTA", 1, 24, SCR_CYAN, SCR_PANEL);

    /* Firmware Name Banner with Neon Side Pips */
    scr_fill(18, 56, 12, 4, SCR_BAR);
    scr_fill(210, 56, 12, 4, SCR_BAR);
    scr_text_col(44, "INSTALLING FIRMWARE", 1, 24, SCR_DIM, SCR_BG);
    scr_text_col(60, LDR_APP_NAME, 2, 13, SCR_BAR, SCR_BG);
    scr_fill(34, 82, 172, 2, SCR_PANEL);

    scr_lines("UPDATING...", "DO NOT UNPLUG USB", 1, SCR_FG);

    /* Segmented Progress Bar Bezel */
    scr_frame(SCR_BAR_X - 3u, SCR_BAR_Y - 3u, SCR_BAR_W + 6u, SCR_BAR_H + 6u, 2u, SCR_BAR);
    scr_bar_draw_slice(0u, SCR_BAR_W, SCR_TRACK);
    scr_percent(0u);

    /* Footer */
    scr_text_col(216, "AUDIOTECH.PROJETOPRIMATA.COM", 1, 28, SCR_DIM, SCR_BG);
    scr_cmd(0x29);
    scr_on = 1;
}

static void ldr_screen_progress(uint32_t done, uint32_t total)
{
    uint32_t px, pc;
    if (!scr_on || !total) return;
    if (!scr_armed && scr_sweep)
        scr_bar_draw_slice(scr_sweep - 1u, SCR_SWEEP_W, SCR_TRACK);
    scr_armed = 1;
    px = done >= total ? SCR_BAR_W : done * SCR_BAR_W / total;
    pc = done >= total ? 100u : done * 100u / total;
    if (px > scr_shown) {
        scr_bar_draw_slice(scr_shown, px - scr_shown, SCR_BAR);
        scr_shown = px;
    }
    if (pc > scr_pc) {
        scr_percent(pc);
        scr_pc = pc;
    }
}

static void ldr_screen_heard(void)
{
    scr_quiet = 0;
    if (scr_state == 1u) {
        scr_state = 0;
        scr_lines("UPDATING...", "DO NOT UNPLUG USB", 1, SCR_FG);
    }
}

static void ldr_screen_tick(void)
{
    if (!scr_on) return;
    if (!scr_armed) {
        if (++scr_wait >= SCR_SWEEP_POLLS) {
            scr_wait = 0;
            scr_sweep_step();
        }
        return;
    }
    if (scr_state || ++scr_quiet < SCR_LOST_POLLS) return;
    scr_state = 1;
    scr_lines("USB LOST!", "RECONNECT USB CABLE", 1, SCR_ERR);
}

static void ldr_screen_done(void)
{
    if (!scr_on) return;
    ldr_screen_progress(1, 1);
    scr_state = 2;
    scr_lines("INSTALL DONE!", "RESTARTING FM-1...", 0, SCR_OK);
}
