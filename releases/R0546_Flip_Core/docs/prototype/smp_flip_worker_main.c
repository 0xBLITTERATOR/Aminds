/*
 * smp_flip_worker_main.c - R0546 Gate 1 PROTOTYPE (non-normative; Gate 3 writes the real unit). Shape only: the F-rules (SPEC 3) are tested
 * against this unit's code as linked. It includes the C library's two headers and its own cells header; it reads cntpct_el0 and cntfrq_el0;
 * it touches the mailbox through ONE noinline function holding the three register addresses; it calls nothing else.
 */
#include <stdint.h>
#include <stddef.h>
#include "smp_flip_cells.h"

#define MMIO32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define FW_MBOX_READ   0xFE00B880u
#define FW_MBOX_STATUS 0xFE00B898u
#define FW_MBOX_WRITE  0xFE00B8A0u
#define FW_TAG_SET_VIRT_OFFSET 0x00048009u
#define FW_TAG_SET_VSYNC       0x0004800Eu

static volatile uint32_t fw_mbox[36] __attribute__((aligned(16)));

static inline __attribute__((always_inline)) uint64_t fw_now(void) { uint64_t t; __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t) :: "memory"); return t; }
static inline __attribute__((always_inline)) uint64_t fw_freq(void) { uint64_t t; __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(t)); return t; }
static inline __attribute__((always_inline)) void fw_clean_inval(void)
{
    uintptr_t p = (uintptr_t)fw_mbox, end = p + sizeof(fw_mbox);
    __asm__ volatile("dsb sy" ::: "memory");
    for (; p < end; p += 64u) __asm__ volatile("dc civac, %0" :: "r"(p) : "memory");
    __asm__ volatile("dsb sy\n\tisb" ::: "memory");
}

__attribute__((noinline)) static int fw_mbox_call(void)
{
    uint32_t addr = (((uint32_t)(uintptr_t)fw_mbox) & 0x3FFFFFFFu) | 0xC0000000u;
    uint32_t msg = (addr & ~0xFu) | 8u, got;
    fw_clean_inval();
    while (MMIO32(FW_MBOX_STATUS) & 0x80000000u) { }
    MMIO32(FW_MBOX_WRITE) = msg;
    for (;;) {
        while (MMIO32(FW_MBOX_STATUS) & 0x40000000u) { }
        got = MMIO32(FW_MBOX_READ);
        if ((got & 0xFu) == 8u) break;
    }
    fw_clean_inval();
    return fw_mbox[1] == 0x80000000u;
}

static inline __attribute__((always_inline)) int fw_set_offset(uint32_t y)
{
    fw_mbox[1] = 0; fw_mbox[2] = FW_TAG_SET_VIRT_OFFSET; fw_mbox[3] = 8; fw_mbox[4] = 0; fw_mbox[5] = 0; fw_mbox[6] = y; fw_mbox[7] = 0;
    fw_mbox[0] = 8u * 4u;
    return fw_mbox_call();
}
static inline __attribute__((always_inline)) uint64_t fw_tag_vsync(void)
{
    fw_mbox[1] = 0; fw_mbox[2] = FW_TAG_SET_VSYNC; fw_mbox[3] = 4; fw_mbox[4] = 0; fw_mbox[5] = 0; fw_mbox[6] = 0;
    fw_mbox[0] = 7u * 4u;
    (void)fw_mbox_call();
    return fw_now();
}

void smp_flip_worker_main(fc_shared_t *S)
{
    fc2_t s2 = { 0 };
    uint64_t period = fw_freq() / 50u, next, held_until[4] = { 0 }; uint32_t held[4] = { 0 }, nh = 0, i, cur = 0;
    s2.nbuf = S->ctl.nbuf; s2.busy = 1u;
    next = fw_tag_vsync() + period + (uint64_t)S->ctl.phase_us * (fw_freq() / 1000000u);
    while (atomic_load_explicit(&S->ctl.stop, memory_order_acquire) == 0) {
        uint32_t idx;
        while ((int64_t)(fw_now() - next) < 0) { }
        for (i = 0; i < nh; ) { if (fw_now() >= held_until[i]) { fc2_release(&s2, &S->back, held[i]); held[i] = held[nh-1]; held_until[i] = held_until[nh-1]; nh--; } else i++; }
        idx = fc2_take(&s2, &S->pub, &S->back);
        if (idx != FC_NONE) {
            uint64_t t_issue = fw_now();
            (void)fw_set_offset(idx * S->ctl.height);
            held[nh] = cur; held_until[nh] = t_issue + period + (uint64_t)S->ctl.hold_us * (fw_freq() / 1000000u); nh++;
            cur = idx;
            atomic_store_explicit(&S->stat.fl, s2.fl + 1u, memory_order_release); s2.fl++;
        }
        next += period;
    }
    atomic_store_explicit(&S->stat.ack, 1u, memory_order_release);
}
