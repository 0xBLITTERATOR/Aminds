/*
 * test_fb_flip_core.c - R0546 Gate 3 part A (ADR-0084 D3.2, D4.3, D4.7, D8.7, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi;
 * A-Q4 b; A-Q5 b; A-Q6 b"; specs/flip_core.md 3.3, 6.1, 14 C-B5): the flip core's DRIVER ACCESSORS on the host, the real src/hal/rpi4/am_fb_rpi4.c
 * compiled with AM_CORES_FLIP (run_fb_flip_core_test.sh builds it; no mailbox call is made: every case here touches memory only).
 *   C-B5  am_fb_rpi4_fc_shown: (1) a checked echo of a whole buffer below nbuf gives its index; (2) an echo that is not a whole number of buffers
 *         gives 0; (3) an index at or above nbuf gives 0; and (4) an echo whose response code is not success gives 0 (from the code: "when the echo of
 *         the last post was not a success it returns 0"); (5) a NULL or a zero height gives 0.
 *   START am_fb_rpi4_fc_start: D is the lowest index other than the one shown; the started mode is on; nothing closing, nothing published.
 *   CUT   fc0_cut with back's initial value pack(0, 1 << shown): the closed buffer joins the closing list, D moves to the lowest free index; with
 *         every other buffer busy or reserved the cut drops (cdrop) and D stays.
 *   PUB   am_fb_rpi4_fc_publish_closing: each closing buffer published in order (slot, head), the closing list emptied, the stamp non-zero.
 *   DRAW  fb_on_line through the sink: in the not-started mode (fc_on 0) a window line lands in back_parity's half, exactly as R0543 draws; in the
 *         started mode it lands in buffer D and in no other buffer.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"

void uart0_puts(const char *s) { (void)s; }      /* the driver's WARNING line (never reached here) */

static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

int main(void)
{
    am_fb_rpi4_t fb;
    fc_pub_t P;
    fc_back_t B;
    static uint8_t mem[6][512 * 2560] __attribute__((aligned(64)));     /* six buffers of 512 rows x 2,560 bytes (640 XRGB8888) */
    uint32_t i;

    printf("=== R0546 test_fb_flip_core: the flip core's driver accessors on the host ===\n");
    memset(&fb, 0, sizeof fb);
    /* R0550 (ADR-0058 A3): R0550: margin_periods = 0 (memset above) is the standard window - this is the fallback geometry, unchanged in meaning. */
    fb.height = 512u; fb.pitch = 2560u; fb.width = 640u; fb.fc_nbuf = 6u; fb.flip_resp = 0x80000000u;
    fb.flip_yoff = 2u * 512u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 2u, "C-B5 (1): a checked echo y = 1024 with nbuf 6 gives buffer 2");
    fb.flip_yoff = 512u + 3u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "C-B5 (2): an echo y = 515, not a whole buffer, gives 0");
    fb.flip_yoff = 6u * 512u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "C-B5 (3): an echo y = 3072, index 6 at or above nbuf 6, gives 0");
    fb.fc_nbuf = 5u; fb.flip_yoff = 5u * 512u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "C-B5 (3'): index 5 with nbuf 5 gives 0");
    fb.fc_nbuf = 6u; fb.flip_yoff = 512u; fb.flip_resp = 0x80000001u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "C-B5 (4): an echo whose response code is not success (0x80000001) gives 0");
    fb.flip_resp = 0x80000000u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 1u, "C-B5 (4'): the same echo with the success code gives buffer 1");
    CHECK(am_fb_rpi4_fc_shown(NULL) == 0u, "C-B5 (5): NULL gives 0");
    fb.height = 0u;
    CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "C-B5 (5'): a zero height gives 0");
    fb.height = 512u;

    am_fb_rpi4_fc_start(&fb, 0u);
    CHECK(fb.fc_on == 1 && fb.fc.d == 1u && fb.fc.nclosing == 0u && fb.fc.head == 0u && fb.fc.nbuf == 6u, "START: shown 0 -> D = 1, started, nothing closing or published, nbuf 6");
    am_fb_rpi4_fc_start(&fb, 3u);
    CHECK(fb.fc.d == 0u, "START: shown 3 -> D = 0 (the lowest index other than the one shown)");

    /* CUT and PUB: shown 0, D = 1 */
    am_fb_rpi4_fc_start(&fb, 0u);
    memset(&P, 0, sizeof P);
    atomic_store(&B.back, fc_pack(0u, 1u << 0));
    fb.base = (volatile uint32_t *)(void *)mem; fb.ready = 1;
    CHECK(fc0_cut(&fb.fc, &P, &B) == 1 && fb.fc.nclosing == 1u && fb.fc.closing[0] == 1u && fb.fc.d == 2u, "CUT: D 1 closes; D moves to 2 (0 busy, 1 closing)");
    am_fb_rpi4_fc_publish_closing(&fb, &P);
    CHECK(atomic_load(&P.head) == 1u && P.slot_idx[0] == 1u && P.slot_t[0] != 0u && fb.fc.nclosing == 0u && fb.fc.head == 1u, "PUB: buffer 1 published (slot 0, head 1, a stamp), the closing list empty");
    atomic_store(&B.back, fc_pack(0u, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 5)));      /* 0 shown, 3-5 held; 1 published, not taken: reserved */
    CHECK(fc0_cut(&fb.fc, &P, &B) == 0 && fb.fc.cdrop == 1u && fb.fc.d == 2u && fb.fc.nclosing == 0u, "CUT: every other buffer busy or reserved -> a drop (cdrop 1), D stays 2");

    /* DRAW: a window line (vpos 44, the first window line) through the sink */
    {
        am_display_sink_t s = am_fb_rpi4_sink(&fb);
        static am_display_line_t line;
        static uint16_t colour[912];
        uint32_t b, changed[6];
        memset(&line, 0, sizeof line);
        line.colour = colour;                     /* `units` 12-bit colours (all 0: the LUT is not filled here, the pixels are 0) */
        line.vpos = AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE; line.units = 908u;
        fb.double_buffered = 1; fb.lace = 0u;
        fb.fc_on = 0; fb.back_parity = 1u;
        memset(mem, 0xAA, sizeof mem);
        s.on_line(s.ctx, &line);
        for (b = 0; b < 6u; b++) { changed[b] = 0u; for (i = 0; i < 2u * 2560u; i++) if (mem[b][i] != 0xAA) { changed[b] = 1u; break; } }
        CHECK(changed[1] && !changed[0] && !changed[2] && !changed[3] && !changed[4] && !changed[5], "DRAW: not started (fc_on 0), back_parity 1 -> rows 0-1 of half 1 only, as R0543 draws");
        fb.fc_on = 1; fb.fc.d = 4u;
        memset(mem, 0xAA, sizeof mem);
        s.on_line(s.ctx, &line);
        for (b = 0; b < 6u; b++) { changed[b] = 0u; for (i = 0; i < 2u * 2560u; i++) if (mem[b][i] != 0xAA) { changed[b] = 1u; break; } }
        CHECK(changed[4] && !changed[0] && !changed[1] && !changed[2] && !changed[3] && !changed[5], "DRAW: started, D = 4 -> rows 0-1 of buffer 4 only (back_parity 1 ignored)");
    }
    printf("test_fb_flip_core: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
