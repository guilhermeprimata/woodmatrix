#ifndef WMX_SPSC_H
#define WMX_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(WMX_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t wmx_atomic_u32_t;
#define WMX_ATOM_INIT(v)     (v)
#define WMX_ATOM_LOAD(a)     (*(a))
#define WMX_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t wmx_atomic_u32_t;
#define WMX_ATOM_INIT(v)     (v)
#define WMX_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define WMX_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define WMX_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} wmx_msg_t;

typedef struct {
    wmx_msg_t        buf[WMX_SPSC_CAP];
    wmx_atomic_u32_t head;
    wmx_atomic_u32_t tail;
} wmx_spsc_t;

static inline void wmx_spsc_init(wmx_spsc_t *q)
{
    WMX_ATOM_STORE(&q->head, 0u);
    WMX_ATOM_STORE(&q->tail, 0u);
}

static inline bool wmx_spsc_push(wmx_spsc_t *q, const wmx_msg_t *msg)
{
    uint32_t h = WMX_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (WMX_SPSC_CAP - 1u);
    if (next == WMX_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    WMX_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool wmx_spsc_pop(wmx_spsc_t *q, wmx_msg_t *out)
{
    uint32_t t = WMX_ATOM_LOAD(&q->tail);
    if (t == WMX_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    WMX_ATOM_STORE(&q->tail, (t + 1u) & (WMX_SPSC_CAP - 1u));
    return true;
}

#endif /* WMX_SPSC_H */
