/* R0564, ADR-0086 revision 2 (criterion corrected after Gate 2 attempt 1, B1):
 * what an OLD Pi image (today's unmodified src/hal/am_input_bridge.c) does with
 * a HOST packet (type 0x0A) from the new firmware. For every HOST ARG value
 * 0x00..0xFF, every SEQ 0x00..0xFF and every following packet (type 0x01..0x09
 * x ARG 0x00..0xFF), then a fixed MAKE/BREAK of 0x21: count PHANTOMS (an
 * emitted event that the same stream without the HOST packet does not contain,
 * other than THE GAP'S ACTUAL RECOVERY EVENTS: the BREAK of raw 0x20, the one
 * key held across the HOST packet, and clear_pointing's BTN 0 / SW 0) and
 * LOSSES (an event of that stream that is not emitted).
 * Revision 1 (commit 7ace14e9) excluded EVERY keyboard BREAK, which is wider
 * than the criterion ADR-0086 stated; revision 2 excludes only the gap's own.
 * Each phantom run is also classified by the first phantom's family/kind:
 * K-MAKE, K-BREAK (a BREAK of a code other than 0x20), RESET, K-STATUS, PTR.
 * Build: cc -O2 -I include -o probe <this> src/hal/am_input_bridge.c */
#include <stdio.h>
#include <string.h>
#include "aminds/am_input_bridge.h"

#define MAXEV 64
typedef struct { unsigned n; unsigned ev[MAXEV]; } rec_t;   /* (family<<16)|(kind<<8)|arg */
static void on_ev(void *c, am_kbd_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (1u << 16) | ((unsigned)e.kind << 8) | e.code; }
static void on_rs(void *c) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (2u << 16); }
static void on_pt(void *c, am_pointing_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (3u << 16) | ((unsigned)e.kind << 8) | e.arg; }

static void frame(am_input_bridge_t *b, uint8_t seq, uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN]; unsigned i;
    f[0] = 0xA1u; f[1] = seq; f[2] = type; f[3] = arg; f[4] = (uint8_t)(f[0] ^ f[1] ^ f[2] ^ f[3]);
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(b, f[i]);
}
static int has(const rec_t *r, unsigned e) { unsigned i; for (i = 0; i < r->n; i++) if (r->ev[i] == e) return 1; return 0; }
static void run(rec_t *r, int host, uint8_t seq, uint8_t harg, uint8_t t2, uint8_t a2)
{
    am_input_bridge_t b;
    memset(r, 0, sizeof *r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, r);
    frame(&b, (uint8_t)(seq - 2u), AM_PKT_MAKE, 0x20u);       /* a key held across the F12 press */
    frame(&b, (uint8_t)(seq - 1u), AM_PKT_PTR_BTN, 0x00u);
    if (host) frame(&b, seq, 0x0Au, harg);
    frame(&b, (uint8_t)(seq + (host ? 1u : 0u)), t2, a2);
    frame(&b, (uint8_t)(seq + (host ? 2u : 1u)), AM_PKT_MAKE, 0x21u);
    frame(&b, (uint8_t)(seq + (host ? 3u : 2u)), AM_PKT_BREAK, 0x21u);
}
int main(void)
{
    unsigned harg, seq, t2, a2, i;
    for (harg = 0; harg < 256; harg++) {
        unsigned long ph = 0, lo = 0, runs = 0, ph_seq_mask_hit = 0, cls[5] = {0, 0, 0, 0, 0}; unsigned first_seq = 999, first_ev = 0;
        for (seq = 0; seq < 256; seq++) {
            for (t2 = 1; t2 <= 9; t2++) for (a2 = 0; a2 < 256; a2++) {
                rec_t ref, out; int p = 0, l = 0;
                run(&ref, 0, (uint8_t)seq, 0, (uint8_t)t2, (uint8_t)a2);
                run(&out, 1, (uint8_t)seq, (uint8_t)harg, (uint8_t)t2, (uint8_t)a2);
                runs++;
                for (i = 0; i < out.n; i++) {
                    unsigned e = out.ev[i];
                    if (has(&ref, e)) continue;
                    if (e == ((1u << 16) | ((unsigned)AM_KBD_EV_BREAK << 8) | 0x20u)) continue;   /* the gap's release-all: raw 0x20 only */
                    if (e == ((3u << 16) | (AM_PTR_EV_BTN << 8)) || e == ((3u << 16) | (AM_PTR_EV_SW << 8))) continue; /* clear_pointing */
                    if (!p) {   /* classify the run by its first phantom */
                        unsigned fam = e >> 16, kind = (e >> 8) & 0xFFu;
                        if (fam == 1u && kind == AM_KBD_EV_MAKE) cls[0]++;
                        else if (fam == 1u && kind == AM_KBD_EV_BREAK) cls[1]++;
                        else if (fam == 2u) cls[2]++;
                        else if (fam == 1u) cls[3]++;
                        else cls[4]++;
                    }
                    p = 1; if (first_seq == 999) { first_seq = seq; first_ev = e; }
                }
                for (i = 0; i < ref.n; i++) if (!has(&out, ref.ev[i])) l = 1;
                ph += (unsigned long)p; lo += (unsigned long)l; (void)ph_seq_mask_hit;
            }
        }
        printf("HOST ARG 0x%02X: runs %lu, with a phantom %lu, with a loss %lu", harg, runs, ph, lo);
        if (ph != 0) printf("  [K-MAKE %lu K-BREAK %lu RESET %lu K-STATUS %lu PTR %lu]", cls[0], cls[1], cls[2], cls[3], cls[4]);
        if (first_seq != 999) printf("  (first phantom at SEQ 0x%02X: family %u kind %u arg 0x%02X)", first_seq, first_ev >> 16, (first_ev >> 8) & 0xFFu, first_ev & 0xFFu);
        printf("\n");
    }
    return 0;
}
