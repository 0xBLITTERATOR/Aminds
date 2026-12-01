/*
 * test_pad_sel.c - R0576 Gate 3 (specs/usb_other_pads.md revision 5, OP-15.1; ADR-0090 A5, RATIFIED 2026-11-30): THE UNIT TESTS of the Pi-only piece am_hid_select over the UNEDITED walk.
 *   test_pad_sel sel      T-SEL      every verdict of OP-4.6 on a descriptor that earns it, the boundaries, the order of the refusals; the WHOLE PADCLS line (OP-11.1's table) of each
 *   test_pad_sel proj     T-PROJ     one case per defect W1-W8 of the shared walk (the bare walk's wrong map kept as the contrast), the Feature rewrite, the snapshot in 4-byte data (C-4),
 *                                    the W8 repair and its fit test (C3-1), the identity property (OP-5.5) and HID D.1 as its own case (N-8)
 *   test_pad_sel cpro     T-CPRO-EQ  the Competition Pro's 123 bytes through the selection: the map equals core 0's walk and MJ-7.8's typed fields; MJ-7.8's vectors through it
 *   test_pad_sel padrep   T-PADREP-X the unedited decoder on maps the selection produced, against hand-derived vectors (a hat 1..8, a 0-based hat, signed 8- and 16-bit axes, buttons at odd offsets)
 *   test_pad_sel recv     T-RECV     the receiver 3151:4011's if1 (177 bytes, mps 16) and if2 (20 bytes, mps 8), typed from logs/r0574_s3b_f.log (rdesc records of slot 2), with OP-12.2's
 *                                    predicted lines (docs/gate3/s3b_log_reading.txt)
 * EXPECTED VALUES ARE TYPED, never computed from the unit (OP-15.3): T-SEL's lines are SPEC OP-11.1's table applied to each descriptor; they were produced by the INDEPENDENT model
 * docs/gate1/rdesc_check.py (reviewed four times at Gate 2) and checked by hand where the comment says so; ONE line differs from that model by the spec's text (G3-M1, the reserved item
 * type, marked). T-PROJ's and T-PADREP-X's values are hand-derived from HID 1.11 and the decoder's rules (am_pad_report.c, unedited), each derivation in the comment beside it.
 * The descriptors: HID 1.11 B.1, B.2, D.1 (the pinned text layer), the Competition Pro (am_pad_quirk.c), the receiver's two (the log), and SYNTHETIC descriptors written for this
 * release from HUT 3.5.3 and HID 6.2.2 (declared synthetic here, OP-15.3), the reviewers' probes A-H and P2-A/P2-B among them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sel_loop.h"
#include "am_pad_report.h"
#include "am_pad_quirk.h"

static int g_checks, g_bad;
#define CHK(c, ...) do { g_checks++; if (!(c)) { g_bad++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t unhex(const char *h, uint8_t *d, uint32_t cap)
{
    uint32_t n = 0u;
    while (h[0] != '\0' && h[1] != '\0' && n < cap) {
        unsigned v;
        if (h[0] == ' ') { h++; continue; }
        sscanf(h, "%2x", &v);
        d[n++] = (uint8_t)v;
        h += 2;
    }
    return n;
}

typedef struct { const char *name; int mps; const char *hex; const char *want; } tsel_t;
static const tsel_t TSEL[] = {
    { "cpro", 64,
      "05010905a10115002501350045017501950f05091901290f81029501810105012507463b017504950165140939814265009501810126ff0046ff0009300931093209357508950481020502150026ff0009c409c595027508810205080943150026ff0035"
      "0046ff00750895019182094491820945918209469182c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=123/144 mps=64 f=0x1f" },
    { "mouse_b2", 64,
      "05010902a1010901a100050919012903150025019503750181029501750581010501093009311581257f750895028106c0c0",
      "coll=0/0 verdict=notjoy app=1:2 rid=0 cand=0 extra=0 len=50/0 mps=64 f=0x00" },
    { "hid_d1", 64,
      "05010904a10105010901a1001581257f75089502a40930093181020939150025033500460e016514950175048142150025019502750105091901290265008102c0190329048102b4093295018102c0",
      "coll=0/1 verdict=driven app=1:4 rid=0 cand=1 extra=0 len=79/123 mps=64 f=0x1f" },
    { "twoid", 64,
      "05010904a10185010509190129021500250175019502810295068101850205010939150025077504950181427504810105091901290215002501750195028102c0",
      "coll=0/1 verdict=driven app=1:4 rid=2 cand=2 extra=0 len=65/84 mps=64 f=0x19" },
    { "gp", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=49/70 mps=64 f=0x19" },
    { "gp1", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=1 cand=1 extra=0 len=51/72 mps=64 f=0x19" },
    { "len1023", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=1023/70 mps=64 f=0x19" },
    { "len1024", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=1024/70 mps=64 f=0x19" },
    { "len1025", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b102b1"
      "02b102b102b102b102b102b102b102b102b102b102b102b102",
      "coll=0/0 verdict=long app=none rid=0 cand=0 extra=0 len=1025/0 mps=64 f=0x00" },
    { "push4", 64,
      "a4a4a4a405010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0b4b4b4b4",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=57/70 mps=64 f=0x19" },
    { "push5", 64,
      "a4a4a4a4a405010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0b4b4b4b4b4",
      "coll=0/0 verdict=pushdeep app=none rid=0 cand=0 extra=0 len=59/0 mps=64 f=0x00" },
    { "cand4", 64,
      "05010905a1017508950185018102850281028503810285048102c0",
      "coll=0/1 verdict=struct app=1:5 rid=0 cand=4 extra=0 len=27/0 mps=64 f=0x00" },
    { "cand5", 64,
      "05010905a101750895018501810285028102850381028504810285058102c0",
      "coll=0/1 verdict=toorid app=1:5 rid=0 cand=0 extra=0 len=31/0 mps=64 f=0x00" },
    { "usage16", 64,
      "05010905a1010932093209320932093209320932093209320932093209320932093209300931150026ff0075089510810205091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=72/93 mps=64 f=0x1e" },
    { "usage17", 64,
      "05010905a10109320932093209320932093209320932093209320932093209320932093209300931150026ff0075089511810205091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=struct app=1:5 rid=0 cand=1 extra=0 len=74/0 mps=64 f=0x00" },
    { "count255", 64,
      "05010905a1010600ff090115002501750195ff8102050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=64/85 mps=64 f=0x19" },
    { "count256", 64,
      "05010905a1010600ff09011500250175019600018102050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/1 verdict=fieldbig app=1:5 rid=0 cand=1 extra=0 len=53/0 mps=64 f=0x00" },
    { "size255", 64,
      "05010905a1010600ff09011500250175ff95018102050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=64/85 mps=64 f=0x19" },
    { "size256", 64,
      "05010905a1010600ff09011500250176000195018102050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=fieldbig app=1:5 rid=0 cand=1 extra=0 len=65/0 mps=64 f=0x00" },
    { "p2a_mps64", 64,
      "05010905a1010600ff0901150026ff0075089600018102050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=0 cand=1 extra=0 len=54/0 mps=64 f=0x00" },
    { "p2a_mps512", 512,
      "05010905a1010600ff0901150026ff0075089600018102050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/1 verdict=fieldbig app=1:5 rid=0 cand=1 extra=0 len=54/0 mps=512 f=0x00" },
    { "len512_mps64", 64,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195f98101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=55/76 mps=64 f=0x19" },
    { "len513_mps64", 64,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195fa8101c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=0 cand=1 extra=0 len=55/0 mps=64 f=0x00" },
    { "len504id_mps64", 64,
      "05010905a1018501050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195f18101c0",
      "coll=0/1 verdict=driven app=1:5 rid=1 cand=1 extra=0 len=57/78 mps=64 f=0x19" },
    { "len505id_mps64", 64,
      "05010905a1018501050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195f28101c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=1 cand=1 extra=0 len=57/0 mps=64 f=0x00" },
    { "len512_mps512", 512,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195f98101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=55/76 mps=512 f=0x19" },
    { "len513_mps512", 512,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195ff8101750195fa8101c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=0 cand=1 extra=0 len=55/0 mps=512 f=0x00" },
    { "len64_mps8", 8,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195388101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=49/70 mps=8 f=0x19" },
    { "len72_mps8", 8,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195408101c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=0 cand=1 extra=0 len=49/0 mps=8 f=0x00" },
    { "hid84_10byte_mps8", 8,
      "05010905a101050109391500250775049501814205091901290215002501750195028102750195028101750195488101c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=0 cand=1 extra=0 len=49/0 mps=8 f=0x00" },
    { "size0", 64,
      "05010905a101750095048102c0",
      "coll=0/1 verdict=malformed app=1:5 rid=0 cand=0 extra=0 len=13/0 mps=64 f=0x00" },
    { "longitem", 64,
      "05010905a101fe010000c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=11/0 mps=64 f=0x00" },
    { "truncated", 64,
      "05010905a10105",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=7/0 mps=64 f=0x00" },
    /* added after the first mutant run (S09 survived: every truncated item in the corpus also left the descriptor unbalanced): a TRUNCATED item AFTER a balanced descriptor is MALFORMED (W5's
     * sibling: the walk stops silently and keeps what it has, am_hid_descriptor.c:200-202; OP-5.2 refuses) - not a gamepad driven from the bytes before it */
    { "truncated_after_balanced", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c005",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=50/0 mps=64 f=0x00" },
    { "endcoll_depth0", 64,
      "c005010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=50/0 mps=64 f=0x00" },
    { "unbalanced", 64,
      "05010905a101",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=6/0 mps=64 f=0x00" },
    { "rid0", 64,
      "05010905a1018500c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=9/0 mps=64 f=0x00" },
    { "rid256", 64,
      "05010905a101860001c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=10/0 mps=64 f=0x00" },
    { "page_a", 64,
      "050109050509a101050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/0 verdict=notjoy app=9:5 rid=0 cand=0 extra=0 len=39/0 mps=64 f=0x00" },
    { "page_b", 64,
      "050909050501a101050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=39/58 mps=64 f=0x19" },
    { "delim_before_app", 64,
      "a90109050904a9000501a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=55/0 mps=64 f=0x00" },
    { "ext_samepage", 64,
      "05010905a1010b390001001500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=50/71 mps=64 f=0x19" },
    { "ext_otherpage", 64,
      "05010905a1010b010009000501093915002507750495018142c0",
      "coll=0/1 verdict=extusage app=1:5 rid=0 cand=0 extra=0 len=26/0 mps=64 f=0x00" },
    { "ext_umax", 64,
      "05010905a1011b000001002b0700010015002507750495018142c0",
      "coll=0/1 verdict=extusage app=1:5 rid=0 cand=0 extra=0 len=27/0 mps=64 f=0x00" },
    { "rid0_after_ridpop", 64,
      "05010905a101a485010501093915002507750495018142750495018101b405091901290215002501750195028102750695018101c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=53/0 mps=64 f=0x00" },
    { "rid0_then_rid_later", 64,
      "05010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a10185020901150026ff00750895048102c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=72/0 mps=64 f=0x00" },
    { "twocoll", 64,
      "05010905a1018501050109391500250775049501814205091901290215002501750195028102c005010904a1018502050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/2 verdict=driven app=1:5 rid=1 cand=1 extra=1 len=78/60 mps=64 f=0x19" },
    { "sameid", 64,
      "05010905a1018501050109391500250775049501814205091901290215002501750195028102c005010904a1018501050109391500250775049501814205091901290215002501750195028102c0",
      "coll=0/2 verdict=malformed app=1:5 rid=0 cand=0 extra=1 len=78/0 mps=64 f=0x00" },
    { "share_consumer", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0050c0901a101850115002501750895018102c0",
      "coll=0/1 verdict=malformed app=1:5 rid=0 cand=0 extra=0 len=70/0 mps=64 f=0x00" },
    { "cand1_fieldbig_cand2_driven", 64,
      "05010905a10185010600ff090115002501750196000181028502050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=2 cand=2 extra=0 len=69/88 mps=64 f=0x19" },
    { "all_refused_first_named", 512,
      "05010905a10185010600ff0901150025017501960001810285020901750895508102c0",
      "coll=0/1 verdict=fieldbig app=1:5 rid=1 cand=2 extra=0 len=35/0 mps=512 f=0x00" },
    { "probe_a", 64,
      "05010905a101050109391500250775049501814275049501810105010b300001000509150026ff00750895018102190129012501750195018102750795018101c0",
      "coll=0/1 verdict=extusage app=1:5 rid=0 cand=0 extra=0 len=65/0 mps=64 f=0x00" },
    { "probe_a_mirror", 64,
      "05010905a10105010939150025077504950181427504950181010b010009000509150025017501950181021902290295018102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=58/79 mps=64 f=0x19" },
    { "ext_twopages", 64,
      "05010905a10105010939150025077504950181427504950181010b010009000b30000100050915002501750195028102c0",
      "coll=0/1 verdict=extusage app=1:5 rid=0 cand=0 extra=0 len=49/0 mps=64 f=0x00" },
    { "ext_cleared_by_main", 64,
      "05010905a10105010939150025077504950181427504950181010b01000900050905091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=56/77 mps=64 f=0x19" },
    { "probe_c", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a10185020901150026ff00750895648102c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=2 cand=1 extra=0 len=74/0 mps=64 f=0x00" },
    { "foreign64", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a10185020901150026ff007508953f8102c0",
      "coll=0/1 verdict=driven app=1:5 rid=1 cand=1 extra=0 len=74/72 mps=64 f=0x19" },
    { "foreign65", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a10185020901150026ff00750895408102c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=2 cand=1 extra=0 len=74/0 mps=64 f=0x00" },
    { "probe_c_mps512", 512,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a10185020901150026ff00750895648102c0",
      "coll=0/1 verdict=driven app=1:5 rid=1 cand=1 extra=0 len=74/72 mps=512 f=0x19" },
    { "saturation", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c00600ff0901a1018502090177ffffffff97ffffffff8102c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=2 cand=1 extra=0 len=75/0 mps=64 f=0x00" },
    { "unselected_cand_long", 64,
      "05010905a101850105010939150025077504950181427504950181010509190129021500250175019502810275069501810185020600ff0901750895648102c0",
      "coll=0/1 verdict=multipkt app=1:5 rid=2 cand=2 extra=0 len=64/0 mps=64 f=0x00" },
    { "probe_b", 64,
      "05010902a1010901a100050919012903150025019503750181029501750581010501093009311581257f750895028106c0c005010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101"
      "c0",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=101/0 mps=64 f=0x00" },
    { "probe_g", 64,
      "05010905a10185011b010009002b020009000501093915002507750495018142750495018101750195028102c005010904a1018502050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/2 verdict=extusage app=1:5 rid=0 cand=0 extra=1 len=96/0 mps=64 f=0x00" },
    { "probe_g_rev", 64,
      "05010904a1018502050109391500250775049501814275049501810105091901290215002501750195028102750695018101c005010905a10185011b010009002b020009000501093915002507750495018142750495018101750195028102c0",
      "coll=0/2 verdict=driven app=1:4 rid=2 cand=1 extra=1 len=96/72 mps=64 f=0x19" },
    { "fault_after_good", 64,
      "05010904a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c005010904a10185020501093915002507750495018142750495018101050919012902150025017501950281027506950181"
      "01",
      "coll=0/0 verdict=malformed app=none rid=0 cand=0 extra=0 len=101/0 mps=64 f=0x00" },
    { "shared_coll0_coll1", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c005010904a10185010501093915002507750495018142750495018101050919012902150025017501950281027506950181"
      "01c005010904a1018503050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/3 verdict=malformed app=1:5 rid=0 cand=0 extra=2 len=153/0 mps=64 f=0x00" },
    { "shared_between_others", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c005010904a10185030501093915002507750495018142750495018101050919012902150025017501950281027506950181"
      "01c005010904a1018503050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/3 verdict=driven app=1:5 rid=1 cand=1 extra=2 len=153/72 mps=64 f=0x19" },
    { "probe_h_shape", 64,
      "05010904a1017501850195fc81038103850295fc81038103850395fc81038103850495fc81038103c005010904a1017501850595fc81038103850695fc81038103850795fc81038103850895fc81038103c005010904a1017501850995fc81038103850a"
      "95fc81038103850b95fc81038103850c95fc81038103c005010904a1017501850d95fc81038103850e95fc81038103850f95fc81038103851095fc81038103c005010904a1017501851195fc81038103851295fc81038103851395fc81038103851495fc"
      "81038103c005010904a1017501851595fc81038103851695fc81038103851795fc81038103851895fc81038103c005010904a1017501851995fc81038103851a95fc81038103851b95fc81038103851c95fc81038103c005010904a1017501851d95fc81"
      "038103851e95fc81038103851f95fc81038103852095fc81038103c0",
      "coll=0/8 verdict=struct app=1:4 rid=0 cand=4 extra=7 len=328/0 mps=64 f=0x00" },
    { "probe_e_physical", 64,
      "05010905a101a90109010902a900a100050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=60/75 mps=64 f=0x19" },
    { "probe_f_long", 64,
      "05010905a101a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b4a4b405010939"
      "1500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=long app=1:5 rid=0 cand=1 extra=0 len=139/0 mps=64 f=0x00" },
    { "probe_f3", 64,
      "05010905a101a4b4a4b4a4b4050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=55/145 mps=64 f=0x19" },
    { "dpad", 64,
      "05010905a101050109900991099209931500250175019504810205091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=struct app=1:5 rid=0 cand=1 extra=0 len=49/0 mps=64 f=0x00" },
    { "nousage_n33", 64,
      "0501a101c0",
      "coll=0/0 verdict=notjoy app=1:ffff rid=0 cand=0 extra=0 len=5/0 mps=64 f=0x00" },
    { "multiaxis_08", 64,
      "05010908a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/0 verdict=notjoy app=1:8 rid=0 cand=0 extra=0 len=49/0 mps=64 f=0x00" },
    { "keyboard_b1", 8,
      "05010906a101050719e029e71500250175019508810295017508810195057501050819012905910295017503910195067508150025650507190029658100c0",
      "coll=0/0 verdict=notjoy app=1:6 rid=0 cand=0 extra=0 len=63/0 mps=8 f=0x00" },
    { "vendor_page", 64,
      "0600ff0901a101150026ff00750895088102c0",
      "coll=0/0 verdict=notjoy app=ff00:1 rid=0 cand=0 extra=0 len=19/0 mps=64 f=0x00" },
    { "mouse_then_joy", 64,
      "05010902a1010901a100050919012903150025019503750181029501750581010501093009311581257f750895028106c0c005010905a101050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=malformed app=1:5 rid=0 cand=0 extra=0 len=99/0 mps=64 f=0x00" },
    { "gp_plus_consumer", 64,
      "05010905a1018501050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0050c0901a101850215002501750895018102c0",
      "coll=0/1 verdict=driven app=1:5 rid=1 cand=1 extra=0 len=70/72 mps=64 f=0x19" },
    { "delim_pad", 64,
      "05010905a101a90109300932a9000931150026ff0075089502810205091901290215002501750195028102c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=44/59 mps=64 f=0x1e" },
    { "umax_before_min", 64,
      "05010905a101050109391500250775049501814205092902190115002501750195028102c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=37/58 mps=64 f=0x19" },
    /* G3-M1: an item of the RESERVED type 3 (0xAC: tag 10, type 3) inside the collection is SKIPPED, as the walk skips it (am_hid_descriptor.c `default: reserved type`) and as
     * OP-5.2 reads (a Collection item is a Main item, type 0): DRIVEN, the projection carrying the item (plen 25 + 46 = 71). The Python model handles type 3 as Main: it differs here. */
    { "reserved_type3_g3m1", 64,
      "05010905a101ac050109391500250775049501814275049501810105091901290215002501750195028102750695018101c0",
      "coll=0/1 verdict=driven app=1:5 rid=0 cand=1 extra=0 len=50/71 mps=64 f=0x19" },
    { NULL, 0, NULL, NULL }
};

static void t_sel(void)
{
    static uint8_t d[2048];
    int i, n = 0;
    sel_res_t r;
    char line[256];

    for (i = 0; TSEL[i].name != NULL; i++) {
        uint32_t len = unhex(TSEL[i].hex, d, sizeof d);
        sel_run(d, len, (uint16_t)TSEL[i].mps, &r);
        sel_line(&r, len, (uint16_t)TSEL[i].mps, line, sizeof line);
        CHK(strcmp(line, TSEL[i].want) == 0, "T-SEL %s\n      got:  %s\n      want: %s", TSEL[i].name, line, TSEL[i].want);
        n++;
    }
    /* C3-2: a call for the NEXT interface on a buffer a previous projection filled: the lines are those of a fresh buffer (the clear at the entry of the call) */
    {
        static sel_scratch_t sc;
        sel_res_t a, b;
        for (i = 0; TSEL[i].name != NULL; i++) {
            uint32_t len = unhex(TSEL[i].hex, d, sizeof d);
            memset(sc.proj, 0xFF, sizeof sc.proj);                 /* a projection's bytes left in the union */
            sel_run_on(&sc, d, len, (uint16_t)TSEL[i].mps, &a);
            sel_line(&a, len, (uint16_t)TSEL[i].mps, line, sizeof line);
            CHK(strcmp(line, TSEL[i].want) == 0, "T-SEL C3-2 (buffer pre-filled 0xFF) %s\n      got:  %s\n      want: %s", TSEL[i].name, line, TSEL[i].want);
            sel_run(d, len, (uint16_t)TSEL[i].mps, &b);            /* and the same call twice gives the same answer (no state across calls: the unit holds none) */
            CHK(a.verdict == b.verdict && a.plen == b.plen && a.f == b.f, "T-SEL determinism %s", TSEL[i].name);
        }
    }
    /* the 17th usage is dropped SILENTLY, as on the Pico (no USAGEQ refusal; OP-1.5 (D)): usage16 DRIVEN, usage17 STRUCT (a structural verdict, not a refusal) - typed in the table */
    /* the verdict enum's values are OP-4.6's numbers (the PADCLS record's low byte) */
    CHK(AM_HID_SEL_DRIVEN == 0 && AM_HID_SEL_NOTJOY == 1 && AM_HID_SEL_STRUCT == 2 && AM_HID_SEL_LONG == 3 && AM_HID_SEL_MALFORMED == 4 && AM_HID_SEL_PUSHDEEP == 5
        && AM_HID_SEL_EXTUSAGE == 6 && AM_HID_SEL_FIELDBIG == 7 && AM_HID_SEL_MULTIPKT == 8 && AM_HID_SEL_POOLFULL == 9 && AM_HID_SEL_TOORID == 10, "OP-4.6's verdict numbers");
    printf("T-SEL: %d corpus descriptors (and the same on a pre-filled buffer)\n", n);
}

/* ---- T-PROJ ------------------------------------------------------------------------------------------------------------------------------------- */
#define GPT "05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 95 01 81 01"
#define BT2 "05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01"

static int pi(const char *hex, int mps, sel_res_t *r)         /* the Pi's selection on typed bytes; returns the verdict */
{
    static uint8_t d[2048];
    uint32_t n = unhex(hex, d, sizeof d);
    sel_run(d, n, (uint16_t)mps, r);
    return r->verdict;
}
static int bare(const char *hex, am_pad_map_t *m)             /* the UNEDITED walk on the same bytes: the Pico's reading (the contrast) */
{
    static uint8_t d[2048];
    uint32_t n = unhex(hex, d, sizeof d);
    return am_hid_descriptor_walk(d, (uint16_t)n, m) ? 1 : 0;
}
static int count_seq(const uint8_t *p, int n, const char *hex)
{
    uint8_t s[16];
    int k = (int)unhex(hex, s, sizeof s), i, c = 0;
    for (i = 0; i + k <= n; i++) if (memcmp(p + i, s, (size_t)k) == 0) c++;
    return c;
}
static uint8_t dec(const am_pad_map_t *m, const char *rep)
{
    uint8_t b[64];
    uint32_t n = unhex(rep, b, sizeof b);
    return am_pad_report_to_sw(m, b, (uint16_t)n);
}
static int map_eq(const am_pad_map_t *a, const am_pad_map_t *b)
{
#define FEQ(f) (a->f.found == b->f.found && a->f.bit_offset == b->f.bit_offset && a->f.bit_size == b->f.bit_size)
    return a->ok == b->ok && a->report_id == b->report_id && FEQ(hat) && FEQ(button[0]) && FEQ(button[1]) && FEQ(axis_x) && FEQ(axis_y)
           && a->hat_logical_min == b->hat_logical_min && a->hat_logical_max == b->hat_logical_max && a->x_logical_min == b->x_logical_min
           && a->x_logical_max == b->x_logical_max && a->y_logical_min == b->y_logical_min && a->y_logical_max == b->y_logical_max;
#undef FEQ
}

static void t_proj(void)
{
    sel_res_t r;
    am_pad_map_t m;
    static const char *mouse = "05 01 09 02 A1 01 09 01 A1 00 05 09 19 01 29 03 15 00 25 01 95 03 75 01 81 02 95 01 75 05 81 01 05 01 09 30 09 31 15 81 25 7F 75 08 95 02 81 06 C0 C0";
    static const char *twoid = "05 01 09 04 A1 01 85 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 95 06 81 01 85 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 81 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0";

    /* W1: a Mouse descriptor (HID B.2, report-protocol form) is NOT a joystick for the Pi; the bare walk accepts it (the [PROBE] fact, walk_probe_output.txt line 1) */
    CHK(pi(mouse, 64, &r) == AM_HID_SEL_NOTJOY && r.app == 0x00010002u, "W1: the mouse NOTJOY app 1:2");
    CHK(bare(mouse, &m) == 1 && m.axis_x.found && m.button[0].found, "W1 contrast: the bare walk accepts the mouse");

    /* W2: two Report IDs; ID 1 = 2 buttons at 0,1 + 6 const; ID 2 = hat 4 at 0, 4 const, 2 buttons at 8,9, 6 const. The Pi's map is report 2's own: hat {0,4}, b0 8, b1 9, rid 2.
     * The bare walk keeps rid 2 but takes ID 1's buttons (0, 1): the misread (PROBE line 3). The projection rewrites ID 1's two Input items as Feature items of the SAME length. */
    CHK(pi(twoid, 64, &r) == AM_HID_SEL_DRIVEN && r.rid == 2 && r.map.report_id == 2 && r.map.hat.found && r.map.hat.bit_offset == 0 && r.map.hat.bit_size == 4
        && r.map.button[0].bit_offset == 8 && r.map.button[1].bit_offset == 9, "W2: report 2's own fields");
    CHK(bare(twoid, &m) == 1 && m.report_id == 2 && m.button[0].bit_offset == 0 && m.button[1].bit_offset == 1, "W2 contrast: the bare walk takes report 1's buttons");
    CHK(r.plen == 25 + 2 + 57 && count_seq(r.proj, r.plen, "B1 02") == 1 && count_seq(r.proj, r.plen, "B1 01") == 1 && count_seq(r.proj, r.plen, "85") == 1 && r.prj == 1,
        "W2: snapshot 25 + Report ID 2 + 57 items, ID 1's Inputs as Feature (same length), ONE Report ID item, rewrite flagged (px_prj)");

    /* W3: a Pop BEFORE the fields: Push holds size 4 count 1 range 0..7; inside, 3 const bytes; after the Pop the hat is 4 bits at 24 and the buttons at 28, 29.
     * The bare walk ignores Push/Pop: the hat is 8 bits at 24 (count 3, one usage) and the buttons at 48, 49. */
    {
        const char *w3 = "05 01 09 05 A1 01 05 01 75 04 95 01 15 00 25 07 A4 75 08 95 03 81 01 B4 09 39 81 42 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 02 95 01 81 01 C0";
        CHK(pi(w3, 64, &r) == AM_HID_SEL_DRIVEN && r.map.hat.bit_offset == 24 && r.map.hat.bit_size == 4 && r.map.hat_logical_max == 7 && r.map.button[0].bit_offset == 28
            && r.map.button[1].bit_offset == 29, "W3: the globals restored by the Pop");
        CHK(bare(w3, &m) == 1 && m.hat.bit_size == 8 && m.button[0].bit_offset == 48, "W3 contrast: the bare walk keeps the pushed globals");
        CHK(count_seq(r.proj, r.plen, "A4") == 0 && count_seq(r.proj, r.plen, "B4") == 0 && count_seq(r.proj, r.plen, "77 04 00 00 00") == 1
            && count_seq(r.proj, r.plen, "97 01 00 00 00") == 1, "W3: Push dropped, the Pop replaced by the restored snapshot (size 4, count 1 in 4-byte data)");
    }
    /* W4: the same Report ID twice: ID 1 buttons at 0,1 + 6 const, ID 2 one const byte, ID 1 again: its hat CONTINUES at bit 8. The bare walk restarts its cursor: hat at 0. */
    {
        const char *w4 = "05 01 09 05 A1 01 85 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01 85 02 75 08 95 01 81 01 85 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 81 01 C0";
        CHK(pi(w4, 64, &r) == AM_HID_SEL_DRIVEN && r.rid == 1 && r.ncand == 2 && r.map.hat.bit_offset == 8 && r.map.button[0].bit_offset == 0, "W4: one cursor for report 1");
        CHK(bare(w4, &m) == 1 && m.hat.bit_offset == 0, "W4 contrast: the bare walk restarts the cursor");
    }
    /* W5: a long item is MALFORMED (T-SEL longitem); the bare walk skips it as a 2-byte item and resumes inside it */
    CHK(pi("05 01 09 05 A1 01 FE 02 00 05 01 " GPT " " BT2 " C0", 64, &r) == AM_HID_SEL_MALFORMED, "W5: a long item");
    /* W6: Report Count 256 one-bit vendor fields before the hat (32 bytes, fits a packet): FIELDBIG; the bare walk keeps count 0 and puts the hat at bit 0 (truth 256) */
    {
        const char *w6 = "05 01 09 05 A1 01 06 00 FF 09 01 15 00 25 01 75 01 96 00 01 81 02 " GPT " " BT2 " C0";
        CHK(pi(w6, 64, &r) == AM_HID_SEL_FIELDBIG, "W6: count 256 FIELDBIG");
        CHK(bare(w6, &m) == 1 && m.hat.bit_offset == 0, "W6 contrast: the bare walk's hat at bit 0");
        CHK(pi("05 01 09 05 A1 01 06 00 FF 09 01 15 00 25 01 75 01 95 FF 81 02 " GPT " " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.hat.bit_offset == 255
            && r.map.button[0].bit_offset == 263 && r.map.button[1].bit_offset == 264, "W6: count 255 fits: the true offsets (hat 255, buttons 263, 264)");
        CHK(pi("05 01 09 05 A1 01 06 00 FF 09 01 15 00 26 FF 00 75 08 96 00 01 81 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0", 512, &r)
            == AM_HID_SEL_FIELDBIG && bare("05 01 09 05 A1 01 06 00 FF 09 01 15 00 26 FF 00 75 08 96 00 01 81 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 C0", &m)
            && m.hat.bit_offset == 0, "W6: the reviewer's probe2 gamepad (P2-A) FIELDBIG at MPS 512, the bare walk's hat at bit 0 (truth 2,048)");
    }
    /* W7: Delimiter sets. `A9 01 09 30 09 32 A9 00 09 31`: X (Z its alternative) then Y: the Pi keeps X at 0 and Y at 8; the bare walk queues Z as the second usage: no Y, not ok.
     * A Usage Minimum/Maximum set: 0x30..0x31 kept, 0x32..0x35 dropped. */
    CHK(pi("05 01 09 05 A1 01 A9 01 09 30 09 32 A9 00 09 31 15 00 26 FF 00 75 08 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.axis_x.bit_offset == 0
        && r.map.axis_y.bit_offset == 8 && r.prj == 1, "W7: the first usage of the set");
    CHK(bare("05 01 09 05 A1 01 A9 01 09 30 09 32 A9 00 09 31 15 00 26 FF 00 75 08 95 02 81 02 " BT2 " C0", &m) == 0, "W7 contrast: the bare walk misbinds");
    CHK(pi("05 01 09 05 A1 01 A9 01 19 30 29 31 19 32 29 35 A9 00 15 00 26 FF 00 75 08 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.axis_x.found && r.map.axis_y.found
        && r.map.axis_y.bit_offset == 8, "W7: a Usage Minimum/Maximum set, the first range kept");
    CHK(bare("05 01 09 05 A1 01 A9 01 19 30 29 31 19 32 29 35 A9 00 15 00 26 FF 00 75 08 95 02 81 02 " BT2 " C0", &m) == 0, "W7 contrast: the bare walk keeps the LAST range");
    /* W8 (C2-3, C3-1): `15 00 25 FF` on an 8-bit X/Y: the bare walk reads 0..-1 (a dead axis: (0,0) decodes 0x00); the Pi's map 0..255 and (X=0, Y=0) decodes left+forward = 0x05
     * (0 <= 0 + 255/4: both LOW switches, MJ-7.8's rule) */
    {
        const char *p2b = "05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 08 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 C0";
        CHK(pi(p2b, 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 255 && r.map.y_logical_max == 255 && dec(&r.map, "00 00 00") == 0x05, "W8: P2-B repaired, (0,0) = 0x05");
        CHK(bare(p2b, &m) == 1 && m.x_logical_max == -1 && dec(&m, "00 00 00") == 0x00, "W8 contrast: the bare walk's dead axis");
        CHK(count_seq(r.proj, r.plen, "27 FF 00 00 00") == 1, "W8: one 4-byte Logical Maximum item");
    }
    /* probe D: a 16-bit field written `25 FF`: by the ITEM's width 0..255 (not 65,535): X=Y=0x0080 (centre) 0x00; X=Y=0x00FF (extreme) right+back 0x0A */
    {
        const char *pd = "05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 10 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0";
        CHK(pi(pd, 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 255 && r.plen == 67 && dec(&r.map, "80 00 80 00 00") == 0x00 && dec(&r.map, "FF 00 FF 00 00") == 0x0A,
            "W8 probe D: 0..255, centre 0x00, extreme 0x0A");
    }
    CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 00 25 80 75 08 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 128, "W8: `25 80` on 8 bits: 128");
    CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 10 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 65535, "W8: `26 FF FF` on 16 bits: 65,535");
    CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 81 25 7F 75 08 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_min == -127 && r.map.x_logical_max == 127
        && count_seq(r.proj + 25, r.plen - 25, "27") == 0, "W8: a signed `15 81 25 7F` untouched, no repair item after the 25-byte snapshot");
    /* once per CHANGE of the maximum: two Inputs under one W8 maximum, ONE repair item; the same after a Pop, which restores the walk's -1 by its snapshot: TWO */
    CHK(pi("05 01 09 05 A1 01 15 00 25 FF 75 08 95 01 09 30 81 02 09 31 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && count_seq(r.proj, r.plen, "27 FF 00 00 00") == 1
        && r.map.y_logical_max == 255, "W8: one repair item for two Inputs");
    CHK(pi("05 01 09 05 A1 01 15 00 25 FF 75 08 95 01 A4 09 30 81 02 B4 09 31 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && count_seq(r.proj, r.plen, "27 FF 00 00 00") == 2
        && r.map.x_logical_max == 255 && r.map.y_logical_max == 255, "W8: re-emitted after a Pop");
    /* a hat's maximum read negative with minimum 0, fitting its 8 bits (`25 87` = 135): repaired the same way */
    CHK(pi("05 01 09 05 A1 01 09 39 15 00 25 87 75 08 95 01 81 42 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.hat_logical_max == 135, "W8: a hat's maximum 135");
    /* C3-1: a maximum the field CANNOT reach is NOT repaired: the Pico's dead axis, 0x00 at the centre and at both extremes, never 0x05 */
    {
        const char *b1 = "05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 08 95 02 81 02 " BT2 " C0";
        const char *b2 = "05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 04 95 02 81 02 " BT2 " C0";
        CHK(pi(b1, 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == -1 && dec(&r.map, "80 80 00") == 0x00 && dec(&r.map, "FF FF 00") == 0x00 && dec(&r.map, "00 00 00") == 0x00,
            "C3-1 b1: 8-bit `26 FF FF` not repaired, dead axis");
        CHK(pi(b2, 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == -1 && dec(&r.map, "88 00") == 0x00 && dec(&r.map, "FF 00") == 0x00 && dec(&r.map, "00 00") == 0x00,
            "C3-1 b2: 4-bit `25 FF` not repaired, dead axis");
        CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 00 25 80 75 07 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == -128, "C3-1: 7-bit `25 80` (128 > 127) not repaired");
        CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 20 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 65535, "C3-1: Report Size 32 always fits");
    }
    /* C-4: Logical Maximum 255 written `26 FF 00` and 65,535 written `27 FF FF 00 00` BEFORE the collection come out of the SNAPSHOT as the exact int32 (4-byte data); a Pushed 255 restored by a Pop too */
    CHK(pi("15 00 26 FF 00 75 08 95 02 05 01 09 05 A1 01 09 30 09 31 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 255
        && count_seq(r.proj, 15, "27 FF 00 00 00") == 1, "C-4: the snapshot holds 255 in 4 bytes");
    CHK(pi("15 00 27 FF FF 00 00 75 10 95 02 05 01 09 05 A1 01 09 30 09 31 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 65535, "C-4: 65,535 from the snapshot");
    CHK(pi("05 01 15 00 26 FF 00 75 08 95 02 A4 25 01 09 05 A1 01 B4 09 30 09 31 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN && r.map.x_logical_max == 255
        && count_seq(r.proj + 25, r.plen - 25, "27 FF 00 00 00") == 1, "C-4: a Pushed 255 restored by the Pop's snapshot as an int32");
    /* THE IDENTITY PROPERTY (OP-5.5): one application collection, at most one Report ID, no Push/Pop/Delimiter, sizes and counts <= 255, report <= B, no repaired W8 shape:
     * the walk on the PROJECTION returns the walk's map on the ORIGINAL, field for field */
    {
        static const char *idc[] = {
            "05 01 09 05 A1 01 15 00 25 01 35 00 45 01 75 01 95 0F 05 09 19 01 29 0F 81 02 95 01 81 01 05 01 25 07 46 3B 01 75 04 95 01 65 14 09 39 81 42 65 00 95 01 81 01 26 FF 00 46 FF 00 09 30 09 31 09 32 09 35 75 08 95 04 81 02 05 02 15 00 26 FF 00 09 C4 09 C5 95 02 75 08 81 02 05 08 09 43 15 00 26 FF 00 35 00 46 FF 00 75 08 95 01 91 82 09 44 91 82 09 45 91 82 09 46 91 82 C0",
            "05 01 09 05 A1 01 " GPT " " BT2 " C0",
            "05 01 09 05 A1 01 85 01 " GPT " " BT2 " C0",
            "05 01 09 04 A1 01 09 30 09 31 15 00 26 FF 00 75 08 95 02 81 02 " BT2 " C0",
            "05 01 09 05 A1 01 09 30 09 31 16 01 80 26 FF 7F 75 10 95 02 81 02 " BT2 " C0",
            "05 01 09 05 A1 01 09 39 15 01 25 08 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 02 95 01 81 01 C0",
            "05 01 09 05 A1 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 29 02 19 01 15 00 25 01 75 01 95 02 81 02 C0",
            "05 01 09 05 A1 01 06 00 FF 09 01 15 00 25 01 75 01 95 FF 81 02 " GPT " " BT2 " C0",
            NULL };
        int k;
        for (k = 0; idc[k] != NULL; k++) {
            CHK(pi(idc[k], 64, &r) == AM_HID_SEL_DRIVEN && bare(idc[k], &m) == 1 && map_eq(&r.map, &m), "identity property, corpus entry %d", k);
        }
        /* HID D.1 (Push and Pop: OUTSIDE the precondition, N-8): its fields precede its Pop, so its own expected map is the bare walk's */
        {
            const char *d1 = "05 01 09 04 A1 01 05 01 09 01 A1 00 15 81 25 7F 75 08 95 02 A4 09 30 09 31 81 02 09 39 15 00 25 03 35 00 46 0E 01 65 14 95 01 75 04 81 42 15 00 25 01 95 02 75 01 05 09 19 01 29 02 65 00 81 02 C0 19 03 29 04 81 02 B4 09 32 95 01 81 02 C0";
            CHK(pi(d1, 64, &r) == AM_HID_SEL_DRIVEN && bare(d1, &m) == 1 && map_eq(&r.map, &m) && r.map.axis_x.bit_offset == 0 && r.map.axis_y.bit_offset == 8
                && r.map.hat.bit_offset == 16 && r.map.hat.bit_size == 4 && r.map.button[0].bit_offset == 20 && r.map.button[1].bit_offset == 21 && r.map.hat_logical_max == 3,
                "HID D.1: X 0, Y 8, hat 16/4 (0..3), buttons 20, 21 (PROBE line 2), equal to the bare walk");
        }
    }
    printf("T-PROJ: W1-W8, the Feature rewrite, C-4, C3-1, the identity property\n");
}

/* ---- T-CPRO-EQ ---------------------------------------------------------------------------------------------------------------------------------- */
static void t_cpro(void)
{
    sel_res_t r;
    am_pad_map_t m;
    static const struct { const char *rep; uint8_t sw; } v[] = {        /* MJ-7.8's vectors, typed (R0574 spec, hand-derived there) */
        { "00 00 0F 80 80 80 80 00 00", 0x00 }, { "00 00 0F 00 80 80 80 00 00", 0x04 }, { "00 00 0F 3F 80 80 80 00 00", 0x04 }, { "00 00 0F 40 80 80 80 00 00", 0x00 },
        { "00 00 0F FF 80 80 80 00 00", 0x08 }, { "00 00 0F C0 80 80 80 00 00", 0x08 }, { "00 00 0F BF 80 80 80 00 00", 0x00 }, { "00 00 0F 80 00 80 80 00 00", 0x01 },
        { "00 00 0F 80 FF 80 80 00 00", 0x02 }, { "00 00 0F 00 00 80 80 00 00", 0x05 }, { "01 00 0F 80 80 80 80 00 00", 0x10 }, { "02 00 0F 80 80 80 80 00 00", 0x20 },
        { "03 00 0F 80 80 80 80 00 00", 0x30 }, { "04 00 0F 80 80 80 80 00 00", 0x00 }, { "00 01 0F 80 80 80 80 00 00", 0x00 },
        { "00 00 00 80 80 80 80 00 00", 0x01 }, { "00 00 01 80 80 80 80 00 00", 0x09 }, { "00 00 02 80 80 80 80 00 00", 0x08 }, { "00 00 03 80 80 80 80 00 00", 0x0A },
        { "00 00 04 80 80 80 80 00 00", 0x02 }, { "00 00 05 80 80 80 80 00 00", 0x06 }, { "00 00 06 80 80 80 80 00 00", 0x04 }, { "00 00 07 80 80 80 80 00 00", 0x05 },
        { "00 00 08 80 80 80 80 00 00", 0x00 }, { "00 00 0F", 0x00 }, { "01", 0x10 } };
    int k;

    CHK(am_hid_select(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, 64u, &r.info, ((sel_scratch_t *)(void *)r.proj)->replen) == AM_HID_SEL_DRIVEN, "the 123 bytes pass pass 1");
    sel_run(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, 64u, &r);
    CHK(am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &m), "core 0's walk (MJ-10.1)");
    CHK(r.verdict == AM_HID_SEL_DRIVEN && map_eq(&r.map, &m), "T-CPRO-EQ: the selection's map equals core 0's walk, field for field");
    CHK(r.map.ok && r.map.report_id == 0 && r.map.hat.bit_offset == 16 && r.map.hat.bit_size == 4 && r.map.hat_logical_min == 0 && r.map.hat_logical_max == 7
        && r.map.button[0].bit_offset == 0 && r.map.button[0].bit_size == 1 && r.map.button[1].bit_offset == 1 && r.map.axis_x.bit_offset == 24 && r.map.axis_x.bit_size == 8
        && r.map.x_logical_min == 0 && r.map.x_logical_max == 255 && r.map.axis_y.bit_offset == 32 && r.map.y_logical_max == 255, "MJ-7.8's typed fields");
    CHK(r.plen == 144 && r.prj == 0, "the projection: 25 + 119 bytes, nothing rewritten");
    for (k = 0; k < (int)(sizeof v / sizeof v[0]); k++) {
        CHK(dec(&r.map, v[k].rep) == v[k].sw, "MJ-7.8 vector %s -> 0x%02X", v[k].rep, v[k].sw);
    }
    printf("T-CPRO-EQ: the selection's map, MJ-7.8's fields and %d vectors\n", (int)(sizeof v / sizeof v[0]));
}

/* ---- T-PADREP-X --------------------------------------------------------------------------------------------------------------------------------- */
static void t_padrep(void)
{
    sel_res_t r;
    /* a hat 1..8 (logical 1..8: v - 1 is the position, MJ-7.8's rule) at bits 0-3, buttons at 4, 5 */
    CHK(pi("05 01 09 05 A1 01 09 39 15 01 25 08 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 02 95 01 81 01 C0", 64, &r) == AM_HID_SEL_DRIVEN, "hat 1..8 pad");
    CHK(dec(&r.map, "01") == 0x01 && dec(&r.map, "03") == 0x08 && dec(&r.map, "05") == 0x02 && dec(&r.map, "07") == 0x04 && dec(&r.map, "08") == 0x05 && dec(&r.map, "00") == 0x00
        && dec(&r.map, "09") == 0x00 && dec(&r.map, "11") == 0x11 && dec(&r.map, "20") == 0x20, "hat 1..8: 1 fwd, 3 right, 5 back, 7 left, 8 fwd+left, 0 and 9 outside, fire 1 and 2");
    /* a 0-based hat (0..7) with 4 const bits, buttons in the second byte at bits 8, 9 */
    CHK(pi("05 01 09 05 A1 01 " GPT " " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN, "0-based hat pad");
    CHK(dec(&r.map, "00 00") == 0x01 && dec(&r.map, "08 00") == 0x00 && dec(&r.map, "02 01") == 0x18 && dec(&r.map, "07 03") == 0x35 && dec(&r.map, "0F 02") == 0x20,
        "0-based hat: 0 forward, 8 outside, 2 right + fire, 7 fwd+left + both, null + fire 2");
    /* signed 8-bit axes -127..127: quarter = 254 / 4 = 63; low v <= -64, high v >= 64 */
    CHK(pi("05 01 09 05 A1 01 09 30 09 31 15 81 25 7F 75 08 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN, "signed 8-bit pad");
    CHK(dec(&r.map, "81 00 00") == 0x04 && dec(&r.map, "C0 00 00") == 0x04 && dec(&r.map, "C1 00 00") == 0x00 && dec(&r.map, "40 00 00") == 0x08 && dec(&r.map, "3F 00 00") == 0x00
        && dec(&r.map, "00 81 00") == 0x01 && dec(&r.map, "00 7F 00") == 0x02 && dec(&r.map, "00 00 01") == 0x10, "signed 8-bit: -127/-64 left, -63 none, 64 right, 63 none, Y fwd/back, fire");
    /* signed 16-bit axes -32767..32767: quarter = 65534 / 4 = 16383; low v <= -16384, high v >= 16384 (little-endian fields) */
    CHK(pi("05 01 09 05 A1 01 09 30 09 31 16 01 80 26 FF 7F 75 10 95 02 81 02 " BT2 " C0", 64, &r) == AM_HID_SEL_DRIVEN, "signed 16-bit pad");
    CHK(dec(&r.map, "00 C0 00 00 00") == 0x04 && dec(&r.map, "01 C0 00 00 00") == 0x00 && dec(&r.map, "00 40 00 00 00") == 0x08 && dec(&r.map, "FF 3F 00 00 00") == 0x00
        && dec(&r.map, "00 00 01 80 00") == 0x01 && dec(&r.map, "00 00 FF 7F 02") == 0x22, "signed 16-bit: -16384 left, -16383 none, 16384 right, 16383 none, -32767 fwd, 32767 back + fire 2");
    /* buttons at ODD offsets: 3 const bits, buttons at 3 and 4, a hat at bits 5-8 (across the byte boundary), 7 const bits; neutral = hat 15 = E0 01 */
    CHK(pi("05 01 09 05 A1 01 75 03 95 01 81 01 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 07 95 01 81 01 C0", 64, &r) == AM_HID_SEL_DRIVEN
        && r.map.button[0].bit_offset == 3 && r.map.hat.bit_offset == 5, "odd offsets pad");
    CHK(dec(&r.map, "E0 01") == 0x00 && dec(&r.map, "E8 01") == 0x10 && dec(&r.map, "F0 01") == 0x20 && dec(&r.map, "40 00") == 0x08 && dec(&r.map, "C0 00") == 0x04
        && dec(&r.map, "80 00") == 0x02 && dec(&r.map, "00 01") == 0x00 && dec(&r.map, "00 00") == 0x01, "odd offsets: fire 1, fire 2, hat 2 right, 6 left, 4 back, 8 outside, 0 forward");
    printf("T-PADREP-X: five pads, hand-derived vectors\n");
}

/* ---- T-RECV ------------------------------------------------------------------------------------------------------------------------------------- */
static void t_recv(void)
{
    static const char *if1 = "050c0901a101850319002a3c031500263c03950175108100c005010980a101850205011981298315002501950375018102950175058101c005010906a101850105071500250119002977957875018102c005010902a10185060901a1000509150025011901290575019505810295038101050116018026ff7f093009317510950281061581257f0938750895018106050c0a380295018106c0c006ffff0901a10185050901150026ff00750895038102c0";
    static const char *if2 = "06ffff0902a10109021580257f95407508b102c0";
    static uint8_t d[512];
    sel_res_t r;
    char line[256];
    uint32_t n, s, i;

    n = unhex(if1, d, sizeof d);
    for (s = 0u, i = 0u; i < n; i++) s += d[i];
    CHK(n == 177u && s == 0x271Du, "if1 as typed: 177 bytes, sum 0x271d (the hid record rdlen=177 rdsum=0x0000271d)");
    sel_run(d, n, 16u, &r);
    sel_line(&r, n, 16u, line, sizeof line);
    CHK(strcmp(line, "coll=0/0 verdict=notjoy app=c:1 rid=0 cand=0 extra=0 len=177/0 mps=16 f=0x00") == 0, "T-RECV if1: %s", line);
    n = unhex(if2, d, sizeof d);
    for (s = 0u, i = 0u; i < n; i++) s += d[i];
    CHK(n == 20u && s == 0x6BAu, "if2 as typed: 20 bytes, sum 0x6ba");
    sel_run(d, n, 8u, &r);
    sel_line(&r, n, 8u, line, sizeof line);
    CHK(strcmp(line, "coll=0/0 verdict=notjoy app=ffff:2 rid=0 cand=0 extra=0 len=20/0 mps=8 f=0x00") == 0, "T-RECV if2: %s", line);
    printf("T-RECV: the receiver's if1 and if2 NOTJOY, as predicted from the S3b log\n");
}

int main(int argc, char **argv)
{
    const char *g = argc > 1 ? argv[1] : "all";
    int all = strcmp(g, "all") == 0;

    if (all || strcmp(g, "sel") == 0) t_sel();
    if (all || strcmp(g, "proj") == 0) t_proj();
    if (all || strcmp(g, "cpro") == 0) t_cpro();
    if (all || strcmp(g, "padrep") == 0) t_padrep();
    if (all || strcmp(g, "recv") == 0) t_recv();
    printf("%s %s: %d of %d checks held\n", g_bad == 0 ? "[PASS]" : "[FAIL]", g, g_checks - g_bad, g_checks);
    return g_bad == 0 && g_checks > 0 ? 0 : 1;
}
