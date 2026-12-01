/*
 * pad_xcheck.c - R0576 Gate 3 (FPJ, SPEC OP-12.2 "the script's decode is cross-checked at Gate 3 against the C piece on the corpus"): a filter. Each input line is
 * "<mps> <hex>"; each output line is the C piece's predicted PADCLS fields (sel_line) and, for a DRIVEN verdict, " proj=<hex>" (the winning projection) and the map.
 * check_pad_model.py feeds it the corpus and the fuzz and compares every line with docs/gate1/rdesc_check.py's predict() on the same bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sel_loop.h"

static int hexval(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

int main(void)
{
    static char line[20000];
    static uint8_t d[8192];
    sel_res_t r;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char *p = line, out[256];
        unsigned mps = (unsigned)strtoul(p, &p, 10);
        uint32_t n = 0u, i;
        while (*p == ' ') p++;
        while (hexval(p[0]) >= 0 && hexval(p[1]) >= 0 && n < sizeof d) { d[n++] = (uint8_t)(hexval(p[0]) << 4 | hexval(p[1])); p += 2; }
        sel_run(d, n, (uint16_t)mps, &r);
        sel_line(&r, n, (uint16_t)mps, out, sizeof out);
        printf("%s", out);
        if (r.verdict == AM_HID_SEL_DRIVEN) {
            printf(" map=%d,%d,%d/%d,%d,%d/%d,%d,%d,%d/%d,%d,%d,%d/%d,%d,%d/%d,%d,%d proj=", r.map.report_id,
                   r.map.hat.found, r.map.hat.bit_offset, r.map.hat.bit_size, r.map.hat_logical_min, r.map.hat_logical_max,
                   r.map.axis_x.found, r.map.axis_x.bit_offset, r.map.axis_x.bit_size, r.map.x_logical_min, r.map.x_logical_max,
                   r.map.axis_y.found, r.map.axis_y.bit_offset, r.map.axis_y.bit_size, r.map.y_logical_min, r.map.y_logical_max,
                   r.map.button[0].found, r.map.button[0].bit_offset, r.map.button[1].found, r.map.button[1].bit_offset);
            for (i = 0u; i < (uint32_t)r.plen; i++) printf("%02x", r.proj[i]);
        }
        printf("\n");
        fflush(stdout);
    }
    return 0;
}
