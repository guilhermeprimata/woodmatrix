/* WOODMATRIX v2.0.0 - ACID NEON Primitives, Reactive ACID BLOB Mascot, Cassettes & FM-1 Visual Map */
#include "wmx/ui.h"
#include <string.h>

static const uint8_t k_font5x7[64][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40}
};

static const int8_t k_cx[64] = {
      0,  12,  25,  37,  49,  60,  71,  81,  90,  98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106,  98,  90,  81,  71,  60,  49,  37,  25,  12,
      0, -12, -25, -37, -49, -60, -71, -81, -90, -98,-106,-112,-117,-122,-125,-127,
   -127,-127,-125,-122,-117,-112,-106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
static const int8_t k_cy[64] = {
   -127,-127,-125,-122,-117,-112,-106, -98, -90, -81, -71, -60, -49, -37, -25, -12,
      0,  12,  25,  37,  49,  60,  71,  81,  90,  98, 106, 112, 117, 122, 125, 127,
    127, 127, 125, 122, 117, 112, 106,  98,  90,  81,  71,  60,  49,  37,  25,  12,
      0, -12, -25, -37, -49, -60, -71, -81, -90, -98,-106,-112,-117,-122,-125,-127
};

void wmx_gfx_init(wmx_gfx_t *g, uint16_t *fb)
{
    if (!g) return;
    g->fb = fb; g->dirty = false;
    g->dx0 = WMX_UI_W; g->dy0 = WMX_UI_H; g->dx1 = 0u; g->dy1 = 0u;
}

void wmx_gfx_clear_dirty(wmx_gfx_t *g)
{
    if (!g) return;
    g->dirty = false; g->dx0 = WMX_UI_W; g->dy0 = WMX_UI_H; g->dx1 = 0u; g->dy1 = 0u;
}

void wmx_gfx_mark_dirty(wmx_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!g || w == 0u || h == 0u || x >= WMX_UI_W || y >= WMX_UI_H) return;
    uint16_t x1 = (uint16_t)((x + w > WMX_UI_W) ? WMX_UI_W : (x + w));
    uint16_t y1 = (uint16_t)((y + h > WMX_UI_H) ? WMX_UI_H : (y + h));
    if (!g->dirty) { g->dirty = true; g->dx0 = x; g->dy0 = y; g->dx1 = x1; g->dy1 = y1; }
    else {
        if (x  < g->dx0) g->dx0 = x;
        if (y  < g->dy0) g->dy0 = y;
        if (x1 > g->dx1) g->dx1 = x1;
        if (y1 > g->dy1) g->dy1 = y1;
    }
}

void wmx_gfx_put_pixel(wmx_gfx_t *g, int x, int y, uint16_t c)
{
    if (!g || !g->fb || x < 0 || y < 0 || x >= (int)WMX_UI_W || y >= (int)WMX_UI_H) return;
    g->fb[(uint32_t)y * WMX_UI_W + (uint32_t)x] = c;
    wmx_gfx_mark_dirty(g, (uint16_t)x, (uint16_t)y, 1u, 1u);
}

void wmx_gfx_fill_rect(wmx_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c)
{
    if (!g || !g->fb || w == 0u || h == 0u || x >= WMX_UI_W || y >= WMX_UI_H) return;
    if ((uint32_t)x + w > WMX_UI_W) w = (uint16_t)(WMX_UI_W - x);
    if ((uint32_t)y + h > WMX_UI_H) h = (uint16_t)(WMX_UI_H - y);
    for (uint16_t r = 0u; r < h; ++r) {
        uint16_t *row = &g->fb[(uint32_t)(y + r) * WMX_UI_W + x];
        for (uint16_t k = 0u; k < w; ++k) row[k] = c;
    }
    wmx_gfx_mark_dirty(g, x, y, w, h);
}

void wmx_gfx_draw_rect(wmx_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c)
{
    if (w == 0u || h == 0u) return;
    wmx_gfx_fill_rect(g, x, y, w, 1u, c);
    if (h > 1u) wmx_gfx_fill_rect(g, x, (uint16_t)(y + h - 1u), w, 1u, c);
    if (h > 2u) {
        wmx_gfx_fill_rect(g, x, (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), c);
        if (w > 1u) wmx_gfx_fill_rect(g, (uint16_t)(x + w - 1u), (uint16_t)(y + 1u), 1u, (uint16_t)(h - 2u), c);
    }
}

void wmx_gfx_draw_line(wmx_gfx_t *g, int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        wmx_gfx_put_pixel(g, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void wmx_gfx_fill_circle(wmx_gfx_t *g, int cx, int cy, int r, uint16_t c)
{
    if (!g || !g->fb || r <= 0) return;
    int r2 = r * r;
    for (int dy = -r; dy <= r; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= (int)WMX_UI_H) continue;
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r2) {
                int x = cx + dx;
                if (x >= 0 && x < (int)WMX_UI_W) g->fb[(uint32_t)y * WMX_UI_W + (uint32_t)x] = c;
            }
        }
    }
    int x0 = cx - r; if (x0 < 0) x0 = 0;
    int y0 = cy - r; if (y0 < 0) y0 = 0;
    wmx_gfx_mark_dirty(g, (uint16_t)x0, (uint16_t)y0, (uint16_t)(2 * r + 1), (uint16_t)(2 * r + 1));
}

void wmx_gfx_draw_circle(wmx_gfx_t *g, int cx, int cy, int r, uint16_t c)
{
    for (uint32_t i = 0u; i < 64u; ++i) {
        int x = cx + ((int)k_cx[i] * r) / 127;
        int y = cy + ((int)k_cy[i] * r) / 127;
        wmx_gfx_put_pixel(g, x, y, c);
    }
}

void wmx_gfx_draw_text(wmx_gfx_t *g, uint16_t x, uint16_t y, const char *s,
                       uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (!g || !g->fb || !s || scale == 0u) return;
    uint16_t cx = x;
    while (*s) {
        char ch = *s++;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        if (ch < 32 || ch > 95) ch = '?';
        const uint8_t *cols = k_font5x7[(uint8_t)(ch - 32)];
        for (uint8_t c = 0u; c < 5u; ++c) {
            uint8_t bits = cols[c];
            for (uint8_t r = 0u; r < 7u; ++r) {
                if (bits & (1u << r)) {
                    wmx_gfx_fill_rect(g, (uint16_t)(cx + c * scale), (uint16_t)(y + r * scale), scale, scale, fg);
                } else if (bg != AN_TRANSP) {
                    wmx_gfx_fill_rect(g, (uint16_t)(cx + c * scale), (uint16_t)(y + r * scale), scale, scale, bg);
                }
            }
        }
        if (bg != AN_TRANSP) wmx_gfx_fill_rect(g, (uint16_t)(cx + 5u * scale), y, scale, (uint16_t)(7u * scale), bg);
        cx = (uint16_t)(cx + 6u * scale);
        if (cx >= WMX_UI_W) break;
    }
}

void wmx_gfx_acid_knob(wmx_gfx_t *g, int cx, int cy, int r, uint8_t pct,
                       uint16_t col, const char *label, const char *val)
{
    if (pct > 100u) pct = 100u;
    const uint32_t steps = 48u;
    uint32_t lit = ((uint32_t)pct * steps + 50u) / 100u;
    int ro = r + 5;
    for (uint32_t i = 0u; i <= steps; ++i) {
        uint32_t idx = (40u + i) & 63u;
        int px = cx + ((int)k_cx[idx] * ro) / 127;
        int py = cy + ((int)k_cy[idx] * ro) / 127;
        wmx_gfx_fill_rect(g, (uint16_t)(px > 0 ? px : 0), (uint16_t)(py > 0 ? py : 0), 3u, 3u, (i <= lit) ? col : AN_GRID);
    }

    wmx_gfx_fill_circle(g, cx, cy, r, AN_PANEL2);
    wmx_gfx_draw_circle(g, cx, cy, r, col);
    wmx_gfx_fill_circle(g, cx, cy, r - 4, AN_BG);

    uint32_t pidx = (40u + lit) & 63u;
    int px = cx + ((int)k_cx[pidx] * (r - 2)) / 127;
    int py = cy + ((int)k_cy[pidx] * (r - 2)) / 127;
    wmx_gfx_draw_line(g, cx, cy, px, py, AN_WHT);
    wmx_gfx_fill_circle(g, px, py, 2, col);

    if (label) {
        int lx = cx - (int)(strlen(label) * 3u);
        if (lx < 4) lx = 4;
        wmx_gfx_draw_text(g, (uint16_t)lx, (uint16_t)(cy - r - 15), label, AN_WHT, AN_TRANSP, 1u);
    }
    if (val) {
        int vx = cx - (int)(strlen(val) * 3u);
        if (vx < 4) vx = 4;
        wmx_gfx_draw_text(g, (uint16_t)vx, (uint16_t)(cy + r + 8), val, col, AN_TRANSP, 1u);
    }
}

void wmx_gfx_acid_blob(wmx_gfx_t *g, int cx, int cy, int r, float cutoff, float reso,
                       float accent_flash, float slide_amt, float dist_amt,
                       uint8_t bpm, float complexity, float weight, uint32_t anim_ms)
{
    /* Musical dance clock scaled by BPM + Complexity + Bass Weight! */
    float speed_mul = ((float)bpm * (1.0f / 120.0f)) * (0.85f + complexity * 1.15f + weight * 0.45f);
    uint32_t ph64 = (uint32_t)((float)anim_ms * 0.055f * speed_mul);

    /* Side-to-side groovy sway & funky bounce */
    int sway_amp = 3 + (int)(complexity * 8.0f + weight * 4.0f);
    int bob_amp  = 2 + (int)(complexity * 5.0f + weight * 4.0f);
    int dance_x  = ((int)k_cx[ph64 & 63u] * sway_amp) / 127;
    int dance_y  = ((int)k_cy[(ph64 * 2u) & 63u] * bob_amp) / 127;

    int bounce = (int)(accent_flash * 7.0f) + (dance_y < 0 ? -dance_y : dance_y / 2);
    int vib_mag = (dist_amt > 0.30f || weight > 0.72f) ? 2 : 0;
    int jitter_x = vib_mag ? (((int)((anim_ms / 28u) & 3u) - 1) * vib_mag) : 0;
    int stretch_x = (int)(slide_amt * 6.0f) + (int)(accent_flash * 3.0f);

    int bx = cx + dance_x + jitter_x;
    int by = cy - bounce + 2;
    int rx = r + stretch_x;
    int ry = r - (int)(slide_amt * 3.0f) + (bounce / 3);
    if (ry < 14) ry = 14;

    /* 1. Shockwave halo ring when Weight / Accent slams! */
    if (accent_flash > 0.25f || weight > 0.65f) {
        int ring_r = r + 10 + (int)((1.0f - accent_flash) * 10.0f) + ((ph64 & 7u));
        wmx_gfx_draw_circle(g, bx, by, ring_r, (ph64 & 2u) ? AN_MAG : AN_CYN);
    }

    /* 2. 12 Spinning & Pulsing Neon Sun Rays (speed scales with BPM & Complexity, flare with Weight!) */
    static const uint16_t ray_cols[4] = { AN_ORG, AN_GRN, AN_YEL, AN_RED };
    uint32_t ray_rot = (uint32_t)((float)anim_ms * (0.018f + complexity * 0.045f + weight * 0.02f));
    for (int i = 0; i < 12; ++i) {
        uint32_t a_idx = (ray_rot + (uint32_t)i * 5u + (uint32_t)(i / 3)) & 63u;
        int pulse = (int)(weight * 9.0f + accent_flash * 7.0f + complexity * 4.0f);
        if ((i & 1) == 0) pulse += 4;
        int r0 = r + 2;
        int r1 = r + 7 + pulse;
        int x0 = bx + ((int)k_cx[a_idx] * r0) / 127;
        int y0 = by + ((int)k_cy[a_idx] * r0) / 127;
        int x1 = bx + ((int)k_cx[a_idx] * r1) / 127;
        int y1 = by + ((int)k_cy[a_idx] * r1) / 127;
        uint16_t rc = ray_cols[(i + (int)(ph64 >> 2)) & 3];
        wmx_gfx_draw_line(g, x0, y0, x1, y1, rc);
        wmx_gfx_draw_line(g, x0 + 1, y0, x1 + 1, y1, rc);
    }

    /* 3. Dancing Acid Sun Arms / Hands & Feet! */
    int arm_wave_l = ((int)k_cy[(ph64 * 2u) & 63u] * (6 + (int)(complexity * 10.0f))) / 127;
    int arm_wave_r = ((int)k_cy[(ph64 * 2u + 32u) & 63u] * (6 + (int)(complexity * 10.0f))) / 127;
    if (accent_flash > 0.35f) { arm_wave_l = -14; arm_wave_r = -14; } /* Both hands up on Accent! */
    int lax = bx - rx - 8, lay = by - 2 + arm_wave_l;
    int rax = bx + rx + 8, ray = by - 2 + arm_wave_r;
    wmx_gfx_draw_line(g, bx - rx + 2, by + 2, lax, lay, AN_YEL);
    wmx_gfx_draw_line(g, bx - rx + 2, by + 3, lax, lay + 1, AN_ORG);
    wmx_gfx_fill_circle(g, lax, lay, 3, AN_GRN);
    wmx_gfx_draw_line(g, bx + rx - 2, by + 2, rax, ray, AN_YEL);
    wmx_gfx_draw_line(g, bx + rx - 2, by + 3, rax, ray + 1, AN_ORG);
    wmx_gfx_fill_circle(g, rax, ray, 3, AN_MAG);

    /* Little dancing feet */
    int fl_y = by + ry + 3 + ((dance_x > 0) ? -3 : 2);
    int fr_y = by + ry + 3 + ((dance_x > 0) ? 2 : -3);
    wmx_gfx_draw_line(g, bx - rx / 3, by + ry - 1, bx - rx / 3 - 4, fl_y, AN_ORG);
    wmx_gfx_fill_rect(g, (uint16_t)(bx - rx / 3 - 8), (uint16_t)fl_y, 7u, 3u, AN_CYN);
    wmx_gfx_draw_line(g, bx + rx / 3, by + ry - 1, bx + rx / 3 + 4, fr_y, AN_ORG);
    wmx_gfx_fill_rect(g, (uint16_t)(bx + rx / 3 + 2), (uint16_t)fr_y, 7u, 3u, AN_CYN);

    uint16_t body_col = (accent_flash > 0.40f) ? AN_GRN : ((dist_amt > 0.65f) ? AN_RED : AN_ORG);
    uint16_t glow_col = (accent_flash > 0.40f) ? AN_YEL : AN_GRN;

    /* 4. Glowing Solar Body (squash & stretch ellipse) */
    for (int dy = -ry - 2; dy <= ry + 2; ++dy) {
        for (int dx = -rx - 2; dx <= rx + 2; ++dx) {
            int nx = (dx * 64) / (rx ? rx : 1);
            int ny = (dy * 64) / (ry ? ry : 1);
            int d2 = nx * nx + ny * ny;
            if (d2 <= 4096) {
                uint16_t c = (d2 > 3400) ? AN_BG : ((dx + dy < -rx / 2) ? AN_WHT : body_col);
                if (d2 > 3500 && (accent_flash > 0.2f || weight > 0.65f)) c = glow_col;
                wmx_gfx_put_pixel(g, bx + dx, by + dy, c);
            }
        }
    }

    /* 5. Wild Facial Expressions driven by Reso, Cutoff, Weight & Complexity! */
    int eye_y = by - ry / 4;
    int eye_dx = rx / 3;
    bool shades = (weight > 0.72f && complexity > 0.58f && ((ph64 >> 3) & 1u));
    if (shades) {
        /* Crazy Rave Acid Sunglasses! */
        wmx_gfx_fill_rect(g, (uint16_t)(bx - rx + 4), (uint16_t)(eye_y - 4), (uint16_t)(rx - 5), 9u, AN_BG);
        wmx_gfx_fill_rect(g, (uint16_t)(bx + 2),      (uint16_t)(eye_y - 4), (uint16_t)(rx - 5), 9u, AN_BG);
        wmx_gfx_fill_rect(g, (uint16_t)(bx - 3),      (uint16_t)(eye_y - 2), 6u, 2u, AN_CYN);
        wmx_gfx_fill_rect(g, (uint16_t)(bx - rx + 6), (uint16_t)(eye_y - 2), 6u, 2u, AN_WHT);
        wmx_gfx_fill_rect(g, (uint16_t)(bx + 4),      (uint16_t)(eye_y - 2), 6u, 2u, AN_MAG);
    } else {
        bool wink = (accent_flash > 0.60f);
        uint32_t spin = (uint32_t)((float)anim_ms * (0.02f + reso * 0.05f + complexity * 0.03f));
        for (int side = -1; side <= 1; side += 2) {
            int ex = bx + side * eye_dx;
            /* Mischievous angled eyebrows when hyped */
            if (weight > 0.4f || complexity > 0.4f) {
                int eb_in = eye_y - 6 + (int)(weight * 2.0f);
                int eb_out = eye_y - 9;
                wmx_gfx_draw_line(g, ex - side * 4, eb_in, ex + side * 4, eb_out, AN_BG);
                wmx_gfx_draw_line(g, ex - side * 4, eb_in + 1, ex + side * 4, eb_out + 1, AN_BG);
            }
            if (wink && side > 0) {
                wmx_gfx_draw_line(g, ex - 5, eye_y - 2, ex + 4, eye_y, AN_BG);
                wmx_gfx_draw_line(g, ex - 5, eye_y + 2, ex + 4, eye_y, AN_BG);
            } else {
                wmx_gfx_fill_circle(g, ex, eye_y, 5, AN_BG);
                if (reso > 0.55f || complexity > 0.65f) {
                    static const int8_t spx[4] = { 2, 0, -2, 0 };
                    static const int8_t spy[4] = { 0, 2, 0, -2 };
                    uint32_t idx = (spin + (side > 0 ? 2u : 0u)) & 3u;
                    wmx_gfx_fill_circle(g, ex + spx[idx], eye_y + spy[idx], 2, (side < 0) ? AN_MAG : AN_CYN);
                } else {
                    wmx_gfx_fill_circle(g, ex + ((dance_x > 0) ? 1 : -1), eye_y, 2, AN_CYN);
                }
            }
        }
    }

    /* Mouth opens wide with Filter Cutoff + wild tongue & sparks when heavy/accented! */
    int my = by + ry / 5;
    int mw = rx / 2 + 3 + (int)(complexity * 3.0f);
    int mh = 4 + (int)(cutoff * (float)(ry / 2)) + (int)(accent_flash * 4.0f);
    int mw2 = (mw > 0) ? (mw * mw) : 1;
    for (int x = -mw; x <= mw; ++x) {
        int curve = (mh * (mw2 - x * x)) / mw2;
        for (int y = 0; y <= curve; ++y) {
            wmx_gfx_put_pixel(g, bx + x, my + y, AN_BG);
        }
    }
    /* Upper acid teeth when Distortion or high weight */
    if (dist_amt > 0.35f || weight > 0.6f) {
        for (int tx = -mw + 3; tx <= mw - 4; tx += 5) {
            wmx_gfx_fill_rect(g, (uint16_t)(bx + tx), (uint16_t)my, 3u, 2u, AN_WHT);
        }
    }
    if (mh >= 7) {
        int tx = bx - mw / 3 + ((dance_x) / 2);
        wmx_gfx_fill_rect(g, (uint16_t)tx, (uint16_t)(my + mh / 2), (uint16_t)((mw * 2) / 3), (uint16_t)(mh / 2 + 1), AN_MAG);
    }

    /* Electric Acid Sparks flying off when wild / complex / heavy! */
    if (weight > 0.55f || complexity > 0.60f || accent_flash > 0.2f) {
        for (int sp = 0; sp < 4; ++sp) {
            uint32_t si = (ph64 * 2u + (uint32_t)sp * 16u) & 63u;
            int sx = bx + ((int)k_cx[si] * (rx + 18)) / 127;
            int sy = by + ((int)k_cy[si] * (ry + 16)) / 127;
            wmx_gfx_fill_rect(g, (uint16_t)(sx > 2 ? sx : 2), (uint16_t)(sy > 20 ? sy : 20), 3u, 3u, (sp & 1) ? AN_CYN : AN_MAG);
        }
    }
}

void wmx_gfx_acid_cassette(wmx_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                           const char *label, bool used, bool selected, bool cur_active, uint16_t col)
{
    uint16_t bg = selected ? col : (used ? AN_PANEL2 : AN_PANEL);
    uint16_t bd = selected ? AN_WHT : (cur_active ? AN_YEL : (used ? col : AN_GRID));
    wmx_gfx_fill_rect(g, x, y, w, h, bg);
    wmx_gfx_draw_rect(g, x, y, w, h, bd);
    /* Top cassette label strip + tiny tape reels */
    wmx_gfx_fill_rect(g, (uint16_t)(x + 2u), (uint16_t)(y + 2u), (uint16_t)(w - 4u), 9u, selected ? AN_BG : AN_PANEL);
    wmx_gfx_draw_text(g, (uint16_t)(x + 4u), (uint16_t)(y + 3u), label, selected ? col : (used ? AN_WHT : AN_DIM), AN_TRANSP, 1u);
    /* Tape spools at bottom */
    wmx_gfx_fill_rect(g, (uint16_t)(x + 4u), (uint16_t)(y + h - 6u), 4u, 3u, selected ? AN_BG : AN_GRID);
    wmx_gfx_fill_rect(g, (uint16_t)(x + w - 8u), (uint16_t)(y + h - 6u), 4u, 3u, selected ? AN_BG : AN_GRID);
}

void wmx_gfx_acid_help_board(wmx_gfx_t *g, uint32_t anim_ms)
{
    /* Draw a stylized color-coded FM-1 faceplate diagram so every control group is obvious at a glance! */
    wmx_gfx_fill_rect(g, 6u, 24u, 228u, 118u, AN_PANEL);
    wmx_gfx_draw_rect(g, 6u, 24u, 228u, 118u, AN_GRID);

    /* LCD window in top-left */
    wmx_gfx_fill_rect(g, 14u, 30u, 52u, 28u, AN_BG);
    wmx_gfx_draw_rect(g, 14u, 30u, 52u, 28u, AN_YEL);
    wmx_gfx_draw_text(g, 20u, 40u, "SCREEN", AN_YEL, AN_TRANSP, 1u);

    /* 4x K1..K4 + SEL/ALG/PRS encoders in top-right (Gold = 303 / Page knobs) */
    for (int k = 0; k < 4; ++k) {
        int kx = 82 + k * 22;
        wmx_gfx_fill_circle(g, kx, 40, 7, AN_YEL);
        wmx_gfx_fill_circle(g, kx, 40, 4, AN_BG);
    }
    wmx_gfx_draw_text(g, 80u, 50u, "K1-K4 303/PG", AN_YEL, AN_TRANSP, 1u);
    wmx_gfx_fill_circle(g, 180, 36, 6, AN_CYN); /* ALG=ACC */
    wmx_gfx_fill_circle(g, 200, 36, 6, AN_CYN); /* PRS=TUN */
    wmx_gfx_fill_circle(g, 220, 36, 7, AN_WHT); /* SELECT */
    wmx_gfx_draw_text(g, 174u, 47u, "AC TN SL", AN_CYN, AN_TRANSP, 1u);

    /* Function buttons row 1: OCT-/OCT+ (Green) + FX/SEL/ENV/LFO (Magenta = Melody) + GLO/REC (Yellow = Gen) */
    wmx_gfx_fill_rect(g, 14u, 64u, 14u, 11u, AN_GRN);  /* OCT- */
    wmx_gfx_fill_rect(g, 31u, 64u, 14u, 11u, AN_GRN);  /* OCT+ */
    for (int i = 0; i < 4; ++i) wmx_gfx_fill_rect(g, (uint16_t)(54u + i * 16u), 64u, 13u, 11u, AN_MAG);
    wmx_gfx_fill_rect(g, 124u, 64u, 14u, 11u, AN_WHT); /* EDIT=HELP */
    wmx_gfx_fill_rect(g, 142u, 64u, 16u, 11u, AN_YEL); /* GLO */
    wmx_gfx_fill_rect(g, 162u, 64u, 16u, 11u, AN_YEL); /* REC */

    /* Row 2: HOME/SAVE/ARP/SEQ (Cyan = Rhythm) + PLAY (Undo) */
    for (int i = 0; i < 4; ++i) wmx_gfx_fill_rect(g, (uint16_t)(54u + i * 16u), 80u, 13u, 11u, AN_CYN);
    wmx_gfx_fill_rect(g, 124u, 80u, 18u, 11u, AN_ORG); /* PLAY=UNDO */
    wmx_gfx_draw_text(g, 14u, 82u, "STOP/PL", AN_GRN, AN_TRANSP, 1u);
    wmx_gfx_draw_text(g, 146u, 82u, "M:FX..LF", AN_MAG, AN_TRANSP, 1u);

    /* 27-Key CHOP Keyboard at bottom (Orange neon chase!) */
    uint32_t hi = (anim_ms / 90u) % 16u;
    for (uint32_t w = 0u; w < 16u; ++w) {
        uint16_t kx = (uint16_t)(16u + w * 13u);
        wmx_gfx_fill_rect(g, kx, 102u, 11u, 32u, (w == hi) ? AN_ORG : AN_WHT);
        if (w < 15u && (w % 7u != 2u && w % 7u != 6u)) {
            wmx_gfx_fill_rect(g, (uint16_t)(kx + 7u), 102u, 7u, 19u, AN_BG);
        }
    }
    wmx_gfx_draw_text(g, 60u, 124u, "27 KEYS = LIVE CHOP!", AN_ORG, AN_BG, 1u);
}
