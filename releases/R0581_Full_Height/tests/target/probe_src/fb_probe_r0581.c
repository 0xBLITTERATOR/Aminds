/*
 * fb_probe_r0581.c - R0581 Gate 0 (his answer 2 a, "a: si', prima un avvio di prova (Recommended)", releases/R0581_Full_Height/docs/gate0/risposte.md):
 * THE PROBE BOOT. Research only: compiled only with -DAMINDS_FB_PROBE=ON, never in a shipped image. Specification:
 * releases/R0581_Full_Height/docs/gate0/probe_spec.txt (sections 2-4). Contract: fb_probe_r0581.h.
 * THIS FILE IS NOT IN src/: it lives in releases/R0581_Full_Height/tests/target/probe_src/ and build_r0581_probe.sh copies it into a CLONE's
 * src/hal/rpi4/ and applies probe_r0581.patch there (probe_spec.txt 2); the repository's src/ is never changed by the probe.
 *
 * Every request is am_fb_rpi4_init's own (probe_spec.txt 2): this file sets the geometry (am_fb_rpi4_probe_set_request), calls init, and prints what
 * init recorded and the firmware's raw readbacks. Nothing is drawn. The same file is compiled on the host against a scripted firmware
 * (releases/R0581_Full_Height/tests/host/probe_host_mock.c), so the lines the reader is tested on are this code's.
 */
#include "fb_probe_r0581.h"

typedef struct {
    const char *label;
    uint32_t w;
    uint32_t h;
    uint32_t virt;
} probe_req_t;

/* probe_spec.txt 3. The numbers are the spec's: 784 the WIDE width (AM_FB_RPI4_REQ_WIDTH), 672 MID, 640 STD; 572 rows = 2 x 286 lines (29..314, his
 * 1 a); 6 buffers asked (AM_FB_RPI4_FC_NREQ); 512 today's height (AM_FB_RPI4_REQ_HEIGHT). Spelled from the constants where they exist. */
#define PROBE_H   572u
#define PROBE_NREQ 6u
static const probe_req_t k_req[] = {
    { "r0581",   AM_FB_RPI4_REQ_WIDTH,     PROBE_H,               PROBE_NREQ * PROBE_H },
    { "mid572",  AM_FB_RPI4_REQ_WIDTH_MID, PROBE_H,               PROBE_NREQ * PROBE_H },
    { "std572",  AM_FB_RPI4_REQ_WIDTH_STD, PROBE_H,               PROBE_NREQ * PROBE_H },
    { "std572r", AM_FB_RPI4_REQ_WIDTH_STD, PROBE_H,               2u * PROBE_H },
    { "five572", AM_FB_RPI4_REQ_WIDTH,     PROBE_H,               5u * PROBE_H },
    { "today",   AM_FB_RPI4_REQ_WIDTH,     AM_FB_RPI4_REQ_HEIGHT, PROBE_NREQ * AM_FB_RPI4_REQ_HEIGHT },
    { "again",   AM_FB_RPI4_REQ_WIDTH,     PROBE_H,               PROBE_NREQ * PROBE_H },
};
#define PROBE_NROWS (sizeof k_req / sizeof k_req[0])
#define PROBE_ECHO_MAX 6u   /* the echo test stops at k = 6 (one past five buffers; the six asked) */

_Static_assert(AM_FB_RPI4_REQ_WIDTH == 784u && AM_FB_RPI4_REQ_WIDTH_MID == 672u && AM_FB_RPI4_REQ_WIDTH_STD == 640u && AM_FB_RPI4_REQ_HEIGHT == 512u,
               "R0581 probe: probe_spec.txt 3's widths and today's height");

void fb_probe_r0581_run(am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t), void (*puthex)(uint32_t))
{
    uint32_t fw = 0u;
    uint32_t arm = 0u;
    uint32_t vc = 0u;
    uint32_t k;

    if (!am_fb_rpi4_query_firmware_revision(&fw)) {
        fw = 0u;
    }
    am_fb_rpi4_probe_memory(&arm, &vc);
    puts("[R0581P] begin fw=0x");
    puthex(fw);
    puts(" arm_mem=");
    putu(arm);
    puts(" vc_mem=");
    putu(vc);
    puts(" reqs=");
    putu((uint32_t)PROBE_NROWS);
    puts("\n");

    for (k = 0u; k < PROBE_NROWS; k++) {
        const probe_req_t *r = &k_req[k];
        uint32_t rw, rh, rv, n;
        int code;

        am_fb_rpi4_probe_set_request(r->w, r->h, r->virt);
        code = am_fb_rpi4_init(fb);
        am_fb_rpi4_probe_raw(&rw, &rh, &rv);
        n = (rh != 0u) ? rv / rh : 0u;

        puts("[R0581P] req ");
        putu(k + 1u);
        puts(" ");
        puts(r->label);
        puts(" ask=");
        putu(r->w);
        puts("x");
        putu(r->h);
        puts(" virt=");
        putu(r->virt);
        puts(" init=");
        putu((uint32_t)code);
        puts(" attempt=");
        putu((uint32_t)fb->attempt);
        puts(" resp=0x");
        puthex(fb->resp_combined);
        puts("/0x");
        puthex(fb->resp_cfg);
        puts("/0x");
        puthex(fb->resp_alloc);
        puts(" raw=");
        putu(rw);
        puts("x");
        putu(rh);
        puts(" raw_virt_h=");
        putu(rv);
        puts(" width=");
        putu(fb->width);
        puts(" height=");
        putu(fb->height);
        puts(" pitch=");
        putu(fb->pitch);
        puts(" base=0x");
        puthex((uint32_t)(uintptr_t)fb->base);
        puts(" bufs=");
        putu(n);
        puts("\n");

        if (code == 0 && rh != 0u) {
            uint32_t j;
            uint32_t last = (n < PROBE_ECHO_MAX) ? n : PROBE_ECHO_MAX;

            puts("[R0581P] echo ");
            putu(k + 1u);
            for (j = 0u; j <= last; j++) {
                uint32_t resp = 0u;
                uint32_t echo = 0u;
                uint32_t y = j * rh;

                puts(" y=");
                putu(y);
                puts(":");
                if (am_fb_rpi4_probe_offset(y, &resp, &echo)) {
                    putu(echo);
                } else {
                    puts("failed");
                }
            }
            puts("\n");
        }
    }
    puts("[R0581P] end\n");
}
