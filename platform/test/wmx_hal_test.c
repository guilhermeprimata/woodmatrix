/* Headless test HAL implementation for WOODMATRIX host unit tests */
#include "wmx_hal.h"
#include <string.h>

#define WMX_TEST_SLOT_COUNT 2u
#define WMX_TEST_SLOT_SIZE  (16u * 1024u)

static uint16_t g_fb[WMX_DISP_W * WMX_DISP_H];
static uint8_t  g_flash[WMX_TEST_SLOT_COUNT][WMX_TEST_SLOT_SIZE];
static bool     g_flash_inited = false;
static uint32_t g_time_us = 0u;

static void ensure_flash(void)
{
    if (!g_flash_inited) {
        memset(g_flash, 0xFF, sizeof(g_flash));
        g_flash_inited = true;
    }
}

uint32_t wmx_hal_audio_sample_rate(void) { return WMX_DEFAULT_SAMPLE_RATE; }
bool wmx_hal_audio_start(wmx_audio_cb_t cb, uint32_t sr, uint32_t blk, void *user)
{
    (void)cb; (void)sr; (void)blk; (void)user;
    return true;
}
void wmx_hal_audio_stop(void) {}

uint16_t *wmx_hal_display_framebuffer(void) { return g_fb; }
void wmx_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    (void)x; (void)y; (void)w; (void)h;
}

bool wmx_hal_input_poll(wmx_input_event_t *out_evt) { (void)out_evt; return false; }
void wmx_hal_led_set_level(uint16_t id, uint8_t level) { (void)id; (void)level; }

size_t wmx_hal_midi_send(wmx_midi_port_t port, const uint8_t *data, size_t len)
{
    (void)port; (void)data;
    return len;
}
size_t wmx_hal_midi_recv(wmx_midi_port_t port, uint8_t *dst, size_t max_len)
{
    (void)port; (void)dst; (void)max_len;
    return 0u;
}

size_t wmx_hal_storage_sector_size(void) { return 4096u; }
size_t wmx_hal_storage_slot_count(void) { return WMX_TEST_SLOT_COUNT; }
bool wmx_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    ensure_flash();
    if (slot >= WMX_TEST_SLOT_COUNT || !dst || offset + len > WMX_TEST_SLOT_SIZE) return false;
    memcpy(dst, &g_flash[slot][offset], len);
    return true;
}
bool wmx_hal_storage_erase_slot(uint32_t slot)
{
    ensure_flash();
    if (slot >= WMX_TEST_SLOT_COUNT) return false;
    memset(g_flash[slot], 0xFF, WMX_TEST_SLOT_SIZE);
    return true;
}
bool wmx_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{
    ensure_flash();
    if (slot >= WMX_TEST_SLOT_COUNT || !src || offset + len > WMX_TEST_SLOT_SIZE) return false;
    const uint8_t *s = (const uint8_t *)src;
    /* Real NOR Flash 1->0 semantics */
    for (size_t i = 0u; i < len; ++i) {
        g_flash[slot][offset + i] &= s[i];
    }
    return true;
}

uint32_t wmx_hal_time_us(void) { g_time_us += 1000u; return g_time_us; }
uint32_t wmx_hal_cycles_now(void) { return g_time_us * 24u; }
uint8_t  wmx_hal_cpu_load_pct(void) { return 12u; }
void     wmx_hal_get_perf(wmx_perf_t *p)
{
    if (!p) return;
    memset(p, 0, sizeof(*p));
    p->cpu_pct = 12u; p->cpu_peak = 18u; p->dsp_peak = 16u; p->master_pct = 85u;
}
