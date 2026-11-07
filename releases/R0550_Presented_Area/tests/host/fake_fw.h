/*
 * fake_fw.h - R0550 Gate 3 (ADR-0058 A3.D5, specs/presented_area.md 2, Gate 2 C4): THE FAKE FIRMWARE behind the mailbox seam.
 * Model in force: Sonnet 5.5. Included by test_init_ladder.c and test_presented_area.c; the runner substitutes the driver's `static int mbox_call(void)`
 * so that every property message the REAL am_fb_rpi4_init posts is answered here (am_test_mbox), from a script, one entry per COMBINED request.
 *   - The message is parsed by its tags: a combined request carries the physical and virtual configure tags and the allocate tag; the split
 *     fallback posts them in two messages. The fake RECORDS each request once, at the combined message, as (physical W, virtual W, virtual H), and
 *     advances its script there; the two split messages of the same request are answered from the same entry.
 *   - REFUSE: the response code is not success in every shape. GRANT(w, h, virt_h): success; the readback words are the granted ones (a zero width
 *     is written as 0: the firmware "left the word"); base inside the block the test mmap()s at FW_BASE with the bus alias bits 0b11; pitch 4 * w
 *     (4 * the requested width when w is 0).
 *   - A set-virtual-offset message is answered with success and echoes the requested y.
 */
#ifndef R0550_FAKE_FW_H
#define R0550_FAKE_FW_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#define FW_BASE 0x20000000u
#define FW_MAP  (24u << 20)
#define FW_REFUSE 0
#define FW_GRANT  1
typedef struct { int kind; uint32_t w, h, virt_h; } fw_step_t;
typedef struct { uint32_t pw, vw, vh; } fw_req_t;

static fw_step_t fw_script[16];
static int fw_nscript, fw_pos, fw_overrun;
static fw_req_t fw_reqs[16];
static int fw_nreqs;
static int fw_cur_refuse;
static uint32_t fw_gw, fw_gh, fw_gvh, fw_gpitch;

__attribute__((unused)) static int fw_map(void)
{
    void *p = mmap((void *)(uintptr_t)FW_BASE, FW_MAP, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED || (uintptr_t)p != FW_BASE) {
        printf("  [FAIL] the host refused the fake framebuffer block at 0x%08x (choose another low address and say so)\n", FW_BASE);
        return -1;
    }
    return 0;
}
__attribute__((unused)) static void fw_reset(const fw_step_t *steps, int n)
{
    int i;
    for (i = 0; i < n; i++) fw_script[i] = steps[i];
    fw_nscript = n; fw_pos = 0; fw_overrun = 0; fw_nreqs = 0; fw_cur_refuse = 0;
    fw_gw = fw_gh = fw_gvh = fw_gpitch = 0u;
}

int am_test_mbox(volatile uint32_t *m);
int am_test_mbox(volatile uint32_t *m)
{
    uint32_t j = 2u;
    int has_cfg = 0, has_alloc = 0, has_off = 0;
    uint32_t alloc_j = 0u, pitch_j = 0u;

    while (m[j] != 0u && j < 34u) {
        uint32_t id = m[j];
        if (id == 0x00048003u) has_cfg = 1;
        if (id == 0x00040001u) { has_alloc = 1; alloc_j = j; }
        if (id == 0x00040008u) pitch_j = j;
        if (id == 0x00048009u) { has_off = 1; }
        j += 3u + m[j + 1u] / 4u;
    }
    if (has_off) {
        m[1] = 0x80000000u;      /* success; the y word echoes the request */
        return 1;
    }
    if (has_cfg && has_alloc) {
        fw_req_t r;
        r.pw = m[5]; r.vw = m[10]; r.vh = m[11];
        if (fw_nreqs < 16) fw_reqs[fw_nreqs++] = r;
        if (fw_pos < fw_nscript) {
            const fw_step_t *s = &fw_script[fw_pos++];
            fw_cur_refuse = (s->kind == FW_REFUSE);
            fw_gw = s->w; fw_gh = s->h; fw_gvh = s->virt_h;
            fw_gpitch = 4u * (s->w ? s->w : r.pw);
        } else {
            fw_overrun = 1; fw_cur_refuse = 1;
        }
    }
    if (fw_cur_refuse) {
        m[1] = 0x80000001u;
        return 0;
    }
    m[1] = 0x80000000u;
    if (has_cfg) {
        m[5] = fw_gw; m[6] = fw_gh; m[10] = fw_gw; m[11] = fw_gvh;
    }
    if (has_alloc) {
        m[alloc_j + 3u] = FW_BASE | 0xC0000000u;
        m[alloc_j + 4u] = 0u;
        m[pitch_j + 3u] = fw_gpitch;
    }
    return 1;
}
#endif
