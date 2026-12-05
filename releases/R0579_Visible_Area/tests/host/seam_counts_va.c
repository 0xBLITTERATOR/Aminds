/*
 * seam_counts_va.c - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt VA-9.2, round 1 m-7;
 * spec 7.4 (b)): THE COUNTS THE RUN SHEET TELLS HIM BEFORE HE LOOKS. Model in force: Opus 5.5.
 *
 * Runs one acceptance title on the host machine (libaminds_machine, IN-CLOCK: no presentation log, so the line's `code` and `sprites` are delivered, include/aminds/
 * am_display_sink.h) with the exporter's own setup and field loop (tools/refexport/refexport.c's Reference-shaped path: am_machine_init, the ROM, am_machine_reset, the
 * ADF inserted, the keyboard and pointing models bound, am_machine_step, the keyboard tick and the pointing hook once a field, /KBRST checked at the field's close), for
 * N fields, and counts, over the rows the WIDE rung presents (rows w = 45..300, whose periods 0..TAIL-1 are line w-1's tail; VA-2.1):
 *   (A) "the rows 45..300 whose periods 0..tail-1 are not all the border colour of that clock": a period shows the border colour (COLOR00 at that clock) exactly when
 *       its six-bit planar code is 0 and no sprite is present at it (the line's `code` and `sprites`); so (A) counts the rows with some period p < TAIL whose code
 *       != 0 or sprites != 0. This is the definition used; it is stated, not assumed.
 *   (B) "the rows whose tail's first period differs in colour from the head's last (the visible seams of C-PA2)": row w-1's colour[907] (the head's last period, the
 *       line's last) != row w's colour[0] (the tail's first), w = 45..300, both rows of the same field.
 * Each count is printed as row-field instances, the number of fields with at least one, and the distinct row numbers (first and last field seen).
 * THE RUN IS PROVED TO BE THE TITLE'S: every field's frame hash (fnv1a64 over (vpos, units, colour[units]) per line, the exporter's definition, vpos 0 for a line
 * that executed RESET) is compared with the golden manifest's F line (golden/<title>/manifest.txt); one mismatch fails the run (exit 1).
 * Usage: seam_counts_va <rom> <adf> <golden manifest> <fields>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"

#define TAIL 30u          /* A5's WIDE tail (am_fb_rpi4.h AM_FB_RPI4_TAIL_PERIODS on W-a; check_visible_area.sh pins the header's value) */
#define LASTP 907u        /* the line's last period (LINE_PERIODS - 1) */
#define FIELD_US 19967u   /* tools/refexport/refexport.c RX_FIELD_US */
#define FNV_INIT 1469598103934665603ULL

static am_machine_t M;
static am_disk_medium_t MED;
static am_kbd_model_t KBD;
static am_pointing_model_t PTR;
static unsigned char ROMB[524288];
static uint64_t fnv(uint64_t h, const void *d, size_t n) { const unsigned char *p = d; size_t i; for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; } return h; }

static uint64_t g_fh; static int g_done;
static int g_have[314]; static uint16_t g_last[314], g_first[314]; static int g_tailnb[314];
static uint32_t g_field;
static unsigned long a_inst, b_inst; static unsigned a_fields, b_fields;
static unsigned a_rows[302], b_rows[302]; static uint32_t a_f0[302], a_f1[302], b_f0[302], b_f1[302];

static void on_line(void *ctx, const am_display_line_t *l)
{
    uint16_t vpos = l->vpos, units = l->units; unsigned p, nb = 0; (void)ctx;
    if (l->flags & 1u) vpos = 0u;
    g_fh = fnv(g_fh, &vpos, sizeof vpos); g_fh = fnv(g_fh, &units, sizeof units); g_fh = fnv(g_fh, l->colour, (size_t)units * 2u);
    if (l->vpos >= 314u || units <= LASTP) return;
    for (p = 0; p < TAIL; p++) if ((l->code && l->code[p]) || (l->sprites && l->sprites[p])) nb = 1;
    g_have[l->vpos] = 1; g_last[l->vpos] = l->colour[LASTP]; g_first[l->vpos] = l->colour[0]; g_tailnb[l->vpos] = (int)nb;
}
static void on_frame(void *ctx) { (void)ctx; g_done = 1; }
static void on_sample(void *ctx, int16_t a, int16_t b) { (void)ctx; (void)a; (void)b; }

static int load(const char *p, unsigned char *b, size_t cap, size_t *n)
{
    FILE *f = fopen(p, "rb"); if (!f) return -1; *n = fread(b, 1, cap, f); fclose(f); return 0;
}

int main(int argc, char **argv)
{
    am_display_sink_t ds; am_audio_sink_t as; size_t n; FILE *gm; char line[512]; uint32_t fields; unsigned w, mism = 0, checked = 0; int fc = 0;
    if (argc != 5) { fprintf(stderr, "usage: seam_counts_va <rom> <adf> <golden manifest> <fields>\n"); return 2; }
    fields = (uint32_t)strtoul(argv[4], 0, 10);
    gm = fopen(argv[3], "r"); if (!gm) { fprintf(stderr, "cannot read %s\n", argv[3]); return 2; }
    if (am_machine_init(&M) != AM_OK) return 3;
    if (load(argv[1], ROMB, sizeof ROMB, &n) != 0 || am_memory_load_rom(&M.memory, ROMB, (uint32_t)n) != AM_OK) { fprintf(stderr, "rom\n"); return 2; }
    if (am_machine_reset(&M) != AM_OK) return 3;
    if (load(argv[2], MED.bytes, sizeof MED.bytes, &n) != 0 || n != AM_DISK_MEDIUM_BYTES || am_machine_disk_insert(&M, &MED) != AM_OK) { fprintf(stderr, "adf\n"); return 2; }
    am_kbd_model_init(&KBD); am_kbd_bind(&KBD, &M.chipset.cia_a);
    am_pointing_model_init(&PTR); am_pointing_bind(&PTR, &M.chipset, AM_PTR_PORT, AM_SW_PORT);
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = NULL; (void)am_machine_attach_display_sink(&M, &ds);
    as.on_sample = on_sample; as.ctx = NULL; (void)am_machine_attach_audio_sink(&M, &as);
    g_fh = FNV_INIT;
    while (g_field < fields) {
        if (fc) {
            fc = 0;
            if (am_kbd_reset_asserted(&KBD)) { if (am_machine_reset(&M) != AM_OK) { fprintf(stderr, "reset failed\n"); return 3; } am_kbd_model_reset(&KBD); }
        }
        if (am_machine_step(&M) != AM_OK) { fprintf(stderr, "step failed at field %u\n", (unsigned)g_field); return 3; }
        if (g_done) {
            unsigned fa = 0, fb = 0; unsigned long gf; unsigned long long gh = 0; int got = 0;
            g_done = 0;
            while (fgets(line, sizeof line, gm)) if (sscanf(line, "F %lu %llx", &gf, &gh) == 2) { got = 1; break; }
            if (got) { checked++; if (gf != g_field || gh != g_fh) { if (mism < 5) fprintf(stderr, "field %u: frame hash %016llx, golden F %lu %016llx\n", (unsigned)g_field, (unsigned long long)g_fh, gf, gh); mism++; } }
            for (w = 45u; w <= 300u; w++) {
                if (!g_have[w - 1u] || !g_have[w]) continue;
                if (g_tailnb[w]) { a_inst++; fa = 1; if (!a_rows[w]++) a_f0[w] = g_field; a_f1[w] = g_field; }
                if (g_last[w - 1u] != g_first[w]) { b_inst++; fb = 1; if (!b_rows[w]++) b_f0[w] = g_field; b_f1[w] = g_field; }
            }
            a_fields += fa; b_fields += fb;
            memset(g_have, 0, sizeof g_have);
            g_fh = FNV_INIT; g_field++;
            am_kbd_model_tick(&KBD, FIELD_US); am_pointing_model_field(&PTR); fc = 1;
        }
    }
    fclose(gm);
    printf("fields %u; frame hashes compared with the golden manifest: %u, mismatches %u\n", (unsigned)fields, checked, mism);
    {   unsigned da = 0, db = 0;
        for (w = 45u; w <= 300u; w++) { da += a_rows[w] ? 1u : 0u; db += b_rows[w] ? 1u : 0u; }
        printf("(A) tail not all border (code or sprite at periods 0..%u): %lu row-fields, in %u fields, %u distinct rows\n", TAIL - 1u, a_inst, a_fields, da);
        for (w = 45u; w <= 300u; w++) if (a_rows[w]) printf("    A row %u: %u fields (first %u, last %u)\n", w, a_rows[w], (unsigned)a_f0[w], (unsigned)a_f1[w]);
        printf("(B) seam (row w-1 period %u colour != row w period 0 colour): %lu row-fields, in %u fields, %u distinct rows\n", LASTP, b_inst, b_fields, db);
        for (w = 45u; w <= 300u; w++) if (b_rows[w]) printf("    B row %u: %u fields (first %u, last %u)\n", w, b_rows[w], (unsigned)b_f0[w], (unsigned)b_f1[w]);
    }
    return (mism || checked != fields) ? 1 : 0;
}
