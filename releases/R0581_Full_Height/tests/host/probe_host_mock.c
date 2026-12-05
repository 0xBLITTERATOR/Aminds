/*
 * probe_host_mock.c - R0581 Gate 0 (probe_spec.txt 6): A SCRIPTED FIRMWARE for the probe's own C file. tests/target/probe_src/fb_probe_r0581.c is compiled
 * UNCHANGED on the PC and linked against this file, which stands in for the five am_fb_rpi4 functions it calls; the lines it prints are therefore
 * the image's own. Every number below is a SCENARIO, not a claim about the board: the board's answers are what the sitting reads.
 *
 * Usage: probe_host <scenario> [param]       stdout: the probe's lines, as fb_probe_r0581_run prints them ("\n" endings; the injector adds the UART's "\r")
 *   cap_rows N      virt_h = min(asked, N)                     (H1 with N = 2560)
 *   cap_bufs N      virt_h = min(asked, N x height)            (H2 with N = 5)
 *   maxfbh M        virt_h = min(asked, 2 x M)                 (H3, probe B)
 *   refuse_all      every request refused in both shapes (init 2)
 *   refuse_first    P1 refused, the others as cap_rows 2560
 *   bad_alias       init 4 on every request
 *   implausible     init 3 on every request (base and pitch 0)
 *   zero_virt       the virtual-height readback is 0 (init 0)
 *   phys_changed    the physical height granted is 512 whatever is asked (cap_rows 2560)
 *   unhonoured      cap_bufs 5, but the offset 4 x height is echoed one buffer lower
 *   echo_fail       cap_bufs 5, every offset post fails
 *   hang N          cap_rows 2560, the board stops inside the N-th request (output cut, exit 0)
 *   order           P1 and P7 differ: cap 2560 for the first request, 2860 later (an order-dependent firmware)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "fb_probe_r0581.h"

static const char *g_sc = "cap_rows";
static uint32_t g_par;
static uint32_t g_w, g_h, g_v;
static uint32_t g_rw, g_rh, g_rv;
static unsigned g_nreq;

static uint32_t umin(uint32_t a, uint32_t b) { return a < b ? a : b; }

void am_fb_rpi4_probe_set_request(uint32_t w, uint32_t h, uint32_t virt_rows) { g_w = w; g_h = h; g_v = virt_rows; g_rw = g_rh = g_rv = 0u; }
void am_fb_rpi4_probe_raw(uint32_t *w, uint32_t *h, uint32_t *v) { *w = g_rw; *h = g_rh; *v = g_rv; }
int am_fb_rpi4_query_firmware_revision(uint32_t *out) { *out = 0x12345678u; return 1; }   /* a scenario value */
void am_fb_rpi4_probe_memory(uint32_t *arm, uint32_t *vc) { *arm = 0x3B400000u; *vc = 0x04C00000u; }   /* scenario values */

static uint32_t cap(void)
{
    if (!strcmp(g_sc, "cap_bufs") || !strcmp(g_sc, "unhonoured") || !strcmp(g_sc, "echo_fail")) return (g_sc[0] == 'c' ? g_par : 5u) * g_rh;
    if (!strcmp(g_sc, "maxfbh")) return 2u * g_par;
    if (!strcmp(g_sc, "cap_rows")) return g_par;
    if (!strcmp(g_sc, "order")) return (g_nreq == 1u) ? 2560u : 2860u;
    return 2560u;
}

int am_fb_rpi4_init(am_fb_rpi4_t *fb)
{
    g_nreq++;
    memset(fb, 0, sizeof *fb);
    if (!strcmp(g_sc, "hang") && g_nreq == g_par) {
        fflush(stdout);
        _exit(0);
    }
    if (!strcmp(g_sc, "refuse_all") || (!strcmp(g_sc, "refuse_first") && g_nreq == 1u)) {
        fb->resp_combined = 0x80000001u; fb->resp_cfg = 0x80000000u; fb->resp_alloc = 0x80000001u;
        g_rw = g_w; g_rh = g_h; g_rv = 0u;
        return 2;
    }
    g_rw = g_w;
    g_rh = !strcmp(g_sc, "phys_changed") ? 512u : g_h;
    g_rv = !strcmp(g_sc, "zero_virt") ? 0u : umin(g_v, cap());
    fb->attempt = 1; fb->resp_combined = 0x80000000u;
    fb->width = g_rw; fb->height = g_rh ? g_rh : 512u;
    fb->pitch = !strcmp(g_sc, "implausible") ? 0u : g_rw * 4u;
    fb->base = !strcmp(g_sc, "implausible") ? NULL : (volatile uint32_t *)(uintptr_t)0x3E800000u;
    if (!strcmp(g_sc, "implausible")) return 3;
    if (!strcmp(g_sc, "bad_alias")) return 4;
    return 0;
}

int am_fb_rpi4_probe_offset(uint32_t y, uint32_t *resp, uint32_t *echo)
{
    if (!strcmp(g_sc, "echo_fail")) { *resp = 0x80000001u; *echo = 0u; return 0; }
    *resp = 0x80000000u;
    *echo = (y + g_rh <= g_rv) ? y : (g_rv >= g_rh ? g_rv - g_rh : 0u);   /* past the grant: clamped (ADR-0084 A-1's reading at 512) */
    if (!strcmp(g_sc, "unhonoured") && y == 4u * g_rh) *echo = y - g_rh;
    return 1;
}

static void s_puts(const char *s) { fputs(s, stdout); }
static void s_putu(uint32_t v) { printf("%u", v); }
static void s_puthex(uint32_t v) { printf("%08X", v); }   /* main.c's put_hex32: upper case */

int main(int argc, char **argv)
{
    static am_fb_rpi4_t fb;
    if (argc > 1) g_sc = argv[1];
    g_par = (argc > 2) ? (uint32_t)strtoul(argv[2], NULL, 10) : 2560u;
    fb_probe_r0581_run(&fb, s_puts, s_putu, s_puthex);
    return 0;
}
