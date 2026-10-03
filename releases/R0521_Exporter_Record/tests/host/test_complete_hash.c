/*
 * test_complete_hash.c - R0521's machine-side suite (ADR-0069 D1-D7, D10;
 * specs/complete_hash.md Sec 4).
 *
 *   T1  group 0 at every barrier of a scenario (line calls, a machine reset,
 *       a RESET instruction, a blit-held k-line step) equals R0520's field
 *       sequence computed here independently from the machine's state between
 *       the two phases; and every barrier hash is FNV-1a over the eight group
 *       hashes as little-endian words.
 *   T2  per group 0-7, a twin run with one field of that group perturbed
 *       between the phases of one call: that group's hash differs at the
 *       call's barriers, and no other group's.
 *   T3  tests/check_hash_coverage.sh on a copy of the tree: a seeded member
 *       in neither the hash nor the table fails it, a table line for a hashed
 *       member fails it, the restored copy passes.
 *   T4  a guest disk write (the controller's DMA into the drive's track
 *       buffer, R0462's harness): group 5 changes at its barrier (against a
 *       twin whose track-write stream is emptied before the barriers),
 *       trk_writes advances, line->writes does not.
 *   T5  medium_id: equal for equal bytes, different for one byte changed,
 *       FNV-1a 64 over the bytes; 0 with no medium after eject (presence 0),
 *       0 at init; kept by am_machine_reset and by the RESET instruction
 *       (am_drive_dresb); a refused insert leaves it alone.
 *   T7  fields_closed against on_frame over 400 fields of a title (Kickstart
 *       1.3 and an ADF read in place): equal at every step; case (a) - a
 *       RESET instruction whose last grant falls at hpos 226 of a field's last
 *       line - on the host and on the deferred schedule: no count (and, on the
 *       host, no on_frame), while the same wrap without the RESET counts.
 *   T8  the watch in case (a): LINE without FIELD although timing.frame
 *       changed; across a machine reset: no FIELD, rebased or not, and FIELD
 *       at the next wrap.
 *   T12 am_line_attach initialises model_hash, pub_digest, pub_count,
 *       group_hash, trk_stream and trk_writes (spec Sec 1.1).
 *
 * T6, T9, T10, T11 drive the exporters and the Oracle: test_exporter_record.c.
 *
 * T7's title is read in place from AMINDS_R0521_ROM / AMINDS_R0521_FLOPPY_DIR
 * (no content byte is copied or printed). With R0521_T7_TITLES=all in the
 * environment it runs the three titles of the acceptance set, and
 * R0521_T7_FIELDS=N (or N1,N2,N3, per title) sets the field count (Gate 3's instrument for ADR-0069
 * D6's claim; the registered test runs one title for 400 fields).
 */
#define _POSIX_C_SOURCE 200809L
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_denise.h"
/* R0462's drive harness (R0476's precedent): CHECK, compose, seek, arm_dma */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include <stdlib.h>
#include <unistd.h>

#define BASIS 0xcbf29ce484222325ull

static am_machine_t g_a;
static am_disk_medium_t g_med2;
static am_den_record_t g_pool[64];

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p; size_t i;
    for (i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001b3ull; }
    return h;
}
static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }

/* R0518/R0520's programme: BRA.S * at $0F00, RESET ; BRA.S * at $0F10, an
 * empty Copper list; and R0521's NOP ; BRA.S * at $1000 (a 2-CCK step) */
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    w16(m, 0x0F00u, 0x60FEu);
    w16(m, 0x0F10u, 0x4E70u); w16(m, 0x0F12u, 0x60FEu);
    w16(m, 0x1000u, 0x4E71u); w16(m, 0x1002u, 0x60FEu);
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    return 1;
}
static void resume(am_machine_t *m) { (void)am_memory_set_overlay(&m->memory, 0); m->cpu.pc = 0x0F00u; }

/* barriers captured with their group hashes */
#define HN 4096
typedef struct { unsigned n; am_line_t *line; uint64_t h[HN]; uint64_t g[HN][8]; uint64_t li[HN]; } bars_t;
static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bars_t *b = (bars_t *)ctx; (void)f; (void)v;
    if (b->n < HN) { b->h[b->n] = h; memcpy(b->g[b->n], b->line->group_hash, sizeof b->g[0]); b->li[b->n] = li; b->n++; }
}
static bars_t g_b1, g_b2;

/* ---- T1: R0520's field sequence, computed here (am_machine.c:999-1012 at
 * fa06b2b9, the R0520 freeze), for each closed record waiting in the FIFO */
static unsigned expect_group0(const am_machine_t *m, const am_line_t *l, uint64_t *out, unsigned cap)
{
    uint64_t list[AM_MACHINE_RESET_DIGESTS + 16]; unsigned nl = m->n_reset_digests, q, i, n = 0, cnt; int first = 1;
    const am_cpu_t *c = &m->cpu; const am_chipset_t *cs = &m->chipset; const am_drive_t *d = &m->drive;
    memcpy(list, m->reset_digests, nl * sizeof list[0]);
    cnt = am_bus_den_closed_count(&m->bus);
    for (q = 0; q < cnt; q++) {
        const am_den_closed_t *e = &m->bus.den_closed[(m->bus.den_closed_head + q) % m->bus.den_closed_cap];
        uint64_t h = BASIS, sh; uint16_t mask; uint32_t w;
        if (e->reset_only) { list[nl++] = e->digest; list[nl++] = e->paula_digest; continue; }
        mask = first ? cs->clx_merged : 0u; sh = first ? l->stream_hash : BASIS;
        h = fnv(h, &e->serial, 8);
        for (i = 0; i < nl; i++) h = fnv(h, &list[i], 8);
        nl = 0;
        h = fnv(h, &e->digest, 8); h = fnv(h, &e->paula_digest, 8); h = fnv(h, &mask, 2); h = fnv(h, &sh, 8);
        h = fnv(h, &m->timing.cck, 8); h = fnv(h, &m->timing.hpos, 2); h = fnv(h, &m->timing.vpos, 2); h = fnv(h, &m->timing.frame, 4);
        h = fnv(h, c->d, 32); h = fnv(h, c->a, 28); h = fnv(h, &c->usp, 4); h = fnv(h, &c->ssp, 4); h = fnv(h, &c->pc, 4); h = fnv(h, &c->sr, 2);
        w = (uint32_t)c->stopped; h = fnv(h, &w, 4); w = (uint32_t)c->reset_line; h = fnv(h, &w, 4);
        h = fnv(h, &cs->intena, 2); h = fnv(h, &cs->intreq, 2); h = fnv(h, &cs->dmacon, 2); h = fnv(h, &cs->cop_pc, 4);
        w = (uint32_t)cs->blt_busy; h = fnv(h, &w, 4); h = fnv(h, &cs->clxdat, 2);
        w = ((uint32_t)d->cyl << 24) | ((uint32_t)d->side << 16) | ((uint32_t)d->motor << 8) | (uint32_t)d->trk_dirty; h = fnv(h, &w, 4);
        if (n < cap) out[n] = h;
        n++; first = 0;
    }
    return n;
}

static void nasty_blit(am_machine_t *m)
{
    reg(m, 0x096, 0x8000u | 0x0400u | 0x0200u | 0x0040u);   /* DMACON: SET, BLTPRI, DMAEN, BLTEN */
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTAMOD, 0u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((256u << 6) | 32u));
}

/* ---- T2: one run, one field perturbed (which = 0..7, or -1 for none)
 * between the phases of call K; returns the call's first barrier index */
#define T2_K 120u
static unsigned t2_run(int which, bars_t *b)
{
    am_line_t l; unsigned call, first_idx = 0;
    if (!setup(&g_a)) return ~0u;
    memset(&l, 0, sizeof l); memset(b, 0, sizeof *b); b->line = &l;
    l.on_barrier = on_bar; l.on_barrier_ctx = b;
    (void)am_line_attach(&g_a, &l);
    for (call = 0; call <= T2_K + 2u; call++) {
        (void)am_machine_line_advance(&g_a, &l);
        if (call == T2_K) {
            first_idx = b->n;
            switch (which) {
            case 0: g_a.cpu.d[3] ^= 1u; break;                                     /* group 0: a 68000 register    */
            case 1: g_a.bus.fields_closed += 1u; break;                            /* group 1: the bus's counter   */
            case 2: g_a.cpu.last_instruction_timing.n ^= 1u; break;                /* group 2                      */
            case 3: g_a.chipset.aud_vol[2] ^= 1u; break;                           /* group 3                      */
            case 4: g_a.chipset.cia_b.tod_latch ^= 1u; break;                      /* group 4: CIA-B               */
            case 5: g_a.drive.bad_sectors ^= 1u; break;                            /* group 5                      */
            case 6: g_a.memory.overlay ^= 1; break;                                /* group 6                      */
            case 7: l.model_hash ^= 1u; break;                                     /* group 7: the driver's term   */
            default: break;
            }
        }
        (void)am_machine_line_barriers(&g_a, &l);
        if (call == T2_K) break;
    }
    (void)am_line_detach(&g_a, &l);
    return first_idx;
}

/* ---- T7/T8: the on_frame counter */
static unsigned long g_frames;
static void cnt_line(void *ctx, const am_display_line_t *l) { (void)ctx; (void)l; }
static void cnt_frame(void *ctx) { (void)ctx; g_frames++; }
static am_display_sink_t g_cnt_sink = { cnt_line, cnt_frame, NULL };

static unsigned char g_rom[262144];
static int read_file(const char *path, unsigned char *buf, size_t cap, size_t *got)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    *got = fread(buf, 1, cap, f); fclose(f);
    return 1;
}
/* fields_closed against on_frame, at every step, over `fields` fields */
static int t7_title(const char *adf_name, unsigned long fields, unsigned long *out_fc, unsigned long *out_fr, unsigned long *out_bad)
{
    char path[1024]; size_t got = 0; unsigned long steps = 0;
    memset(&g_a, 0, sizeof g_a);
    if (am_machine_init(&g_a) != AM_OK) return 0;
    if (!read_file(AMINDS_R0521_ROM, g_rom, sizeof g_rom, &got) || got != sizeof g_rom) return 0;
    if (am_memory_load_rom(&g_a.memory, g_rom, (uint32_t)got) != AM_OK || am_machine_reset(&g_a) != AM_OK) return 0;
    snprintf(path, sizeof path, "%s/%s", AMINDS_R0521_FLOPPY_DIR, adf_name);
    if (!read_file(path, g_medium.bytes, sizeof g_medium.bytes, &got) || got != AM_DISK_MEDIUM_BYTES) return 0;
    if (am_machine_disk_insert(&g_a, &g_medium) != AM_OK) return 0;
    g_frames = 0; *out_bad = 0;
    (void)am_machine_attach_display_sink(&g_a, &g_cnt_sink);
    while (g_a.bus.fields_closed < fields || g_frames < fields) {
        if (am_machine_step(&g_a) != AM_OK) return 0;
        if (g_a.bus.fields_closed != g_frames) (*out_bad)++;
        if (++steps > fields * 200000ul) return 0;
    }
    (void)am_machine_detach_display_sink(&g_a);
    *out_fc = (unsigned long)g_a.bus.fields_closed; *out_fr = g_frames;
    return 1;
}

/* case (a): from setup, the last line of field 0, then `na` BRA steps (5 CCK)
 * and `nb` NOP steps (2 CCK) from hpos >= 140, then the RESET instruction
 * (or, with `no_reset`, one more BRA). On the deferred schedule the approach is
 * by line calls (the boundary's wait processes the pool) and the last line by
 * steps. Returns 1 when the step crossed the field wrap; *hit when the record
 * closed at the wrap holds a RESET_INSTR stamped 226. */
typedef struct { int crossed, hit; uint64_t fc0, fc1; uint32_t fr0, fr1; unsigned long frames0, frames1; unsigned watch_bits; } casea_t;
static unsigned g_last_vpos;
static int case_a_try(int deferred, unsigned na, unsigned nb, int no_reset, casea_t *r)
{
    am_line_t l; am_line_watch_t w; unsigned long g = 0; unsigned i;
    memset(r, 0, sizeof *r);
    if (!setup(&g_a)) return 0;
    if (deferred && am_bus_den_defer(&g_a.bus, g_pool, 64u) != AM_OK) return 0;
    g_frames = 0;
    (void)am_machine_attach_display_sink(&g_a, &g_cnt_sink);
    memset(&l, 0, sizeof l);
    if (deferred) {
        if (am_line_attach(&g_a, &l) != AM_OK) return 0;
        while (!(g_a.timing.frame == 0u && g_a.timing.vpos == g_last_vpos) && g++ < 1000u) {
            if (am_machine_line(&g_a, &l) != AM_OK) { (void)am_line_detach(&g_a, &l); return 0; }
        }
    }
    while (!(g_a.timing.frame == 0u && g_a.timing.vpos == g_last_vpos && g_a.timing.hpos >= 140u) && g++ < 400000ul) {
        if (am_machine_step(&g_a) != AM_OK) return 0;
    }
    for (i = 0; i < na; i++) { g_a.cpu.pc = 0x0F00u; (void)am_machine_step(&g_a); }
    for (i = 0; i < nb; i++) { g_a.cpu.pc = 0x1000u; (void)am_machine_step(&g_a); }
    if (g_a.timing.frame != 0u || g_a.timing.vpos != g_last_vpos) { if (deferred) (void)am_line_detach(&g_a, &l); (void)am_machine_detach_display_sink(&g_a); return 0; }
    am_line_watch_init(&w, &g_a);
    r->fc0 = g_a.bus.fields_closed; r->fr0 = g_a.timing.frame; r->frames0 = g_frames;
    g_a.cpu.pc = no_reset ? 0x0F00u : 0x0F10u;
    (void)am_machine_step(&g_a);
    r->watch_bits = am_line_watch_step(&w, &g_a);
    r->fc1 = g_a.bus.fields_closed; r->fr1 = g_a.timing.frame; r->frames1 = g_frames;
    r->crossed = (r->fr1 == r->fr0 + 1u);
    {   /* the record closed at the wrap: the one before the open record */
        const am_den_record_t *rec = &g_a.bus.den_recs[(g_a.bus.den_open + g_a.bus.den_n - 1u) % g_a.bus.den_n];
        unsigned k = rec->n;
        while (k > 0u && rec->e[k - 1u].hpos == 226u) { if (rec->e[k - 1u].kind == AM_DEN_KIND_RESET_INSTR) r->hit = 1; k--; }
        if (rec->vpos != g_last_vpos) r->hit = 0;
    }
    if (deferred) (void)am_line_detach(&g_a, &l);
    (void)am_machine_detach_display_sink(&g_a);
    return 1;
}
static int case_a_find(int deferred, unsigned *na, unsigned *nb, casea_t *r)
{
    unsigned a, b;
    for (a = 0; a < 5u; a++) for (b = 0; b < 48u; b++) {
        if (case_a_try(deferred, a, b, 0, r) && r->crossed && r->hit) { *na = a; *nb = b; return 1; }
    }
    return 0;
}

int main(void)
{
    printf("R0521 - the complete barrier hash (machine side)\n");

    printf("T1 group 0 is R0520's sequence, and the hash is the chain of the groups\n");
    {
        am_line_t l; unsigned call, q, mism = 0, compared = 0, chain_bad = 0, maxk = 0, resets_seen = 0, reset_instr_ran = 0;
        uint64_t exp[HN];
        if (!setup(&g_a)) return 2;
        memset(&l, 0, sizeof l); memset(&g_b1, 0, sizeof g_b1); g_b1.line = &l;
        l.on_barrier = on_bar; l.on_barrier_ctx = &g_b1;
        (void)am_line_attach(&g_a, &l);
        for (call = 0; call < 700u; call++) {
            unsigned n0, ne;
            if (call == 100u) { (void)am_machine_reset(&g_a); resume(&g_a); }
            if (call == 200u) {   /* the RESET instruction, then back to the loop in chip RAM at once: the
                                   * RESET re-applied the overlay (am_machine.c, clause 5b), which routes
                                   * $0F00 to the unarbitrated ROM window, where the 68000 never waits */
                while (g_a.timing.hpos < 100u) (void)am_machine_step(&g_a);
                g_a.cpu.pc = 0x0F10u;
                (void)am_machine_step(&g_a);
                if (g_a.cpu.pc == 0x0F12u && g_a.chipset.dmacon == 0u) reset_instr_ran = 1u;
                resume(&g_a);
            }
            if (call == 300u) { while (g_a.timing.vpos != 280u) (void)am_machine_line(&g_a, &l); nasty_blit(&g_a); }
            if (am_machine_line_advance(&g_a, &l) != AM_OK) break;
            for (q = 0; q < am_bus_den_closed_count(&g_a.bus); q++)
                if (g_a.bus.den_closed[(g_a.bus.den_closed_head + q) % g_a.bus.den_closed_cap].reset_only) resets_seen++;
            ne = expect_group0(&g_a, &l, exp, HN);
            n0 = g_b1.n;
            if (am_machine_line_barriers(&g_a, &l) != AM_OK) break;
            if (g_b1.n - n0 != ne) { mism++; continue; }
            if (ne > maxk) maxk = ne;
            for (q = 0; q < ne && n0 + q < HN; q++) { compared++; if (g_b1.g[n0 + q][0] != exp[q]) mism++; }
        }
        for (q = 0; q < g_b1.n && q < HN; q++) {
            uint64_t h = BASIS; unsigned k;
            for (k = 0; k < 8u; k++) h = fnv(h, &g_b1.g[q][k], 8);
            if (h != g_b1.h[q]) chain_bad++;
        }
        (void)am_line_detach(&g_a, &l);
        printf("       %u barriers compared, the widest boundary closed %u lines, %u reset-only record(s) crossed\n", compared, maxk, resets_seen);
        CHECK(call == 700u && compared >= 700u && maxk >= 2u && resets_seen == 1u && reset_instr_ran == 1u,
              "the scenario ran: 700 line calls, a machine reset (its reset-only record), a RESET instruction (in its line's record), a blit-held k-line boundary");
        CHECK(mism == 0u, "*** group 0 equals R0520's sequence (computed here from the state between the phases) at every barrier, the k-line boundary's and the reset-only digests' included");
        CHECK(chain_bad == 0u, "*** every barrier hash is FNV-1a 64 over the eight group hashes, each an 8-byte little-endian word");
    }

    printf("T2 one field perturbed: its group differs, no other\n");
    {
        unsigned grp, i0, i1;
        i0 = t2_run(-1, &g_b1);
        for (grp = 0; grp < 8u; grp++) {
            char msg[256]; unsigned k, q, own = 0, other = 0, nb;
            i1 = t2_run((int)grp, &g_b2);
            nb = g_b1.n < g_b2.n ? g_b1.n : g_b2.n;
            for (q = i0; q < nb; q++) for (k = 0; k < 8u; k++) {
                if (g_b1.g[q][k] != g_b2.g[q][k]) { if (k == grp) own++; else other++; }
            }
            for (q = 0; q < i0 && q < nb; q++) for (k = 0; k < 8u; k++) if (g_b1.g[q][k] != g_b2.g[q][k]) other++;
            snprintf(msg, sizeof msg, "*** group %u: the twin differs in group %u at all %u barrier(s) of the call, in no other group, and not before", grp, grp, nb - i0);
            CHECK(i0 == i1 && i0 != ~0u && g_b1.n == g_b2.n && nb > i0 && own == nb - i0 && other == 0u, msg);
        }
    }

    printf("T3 the coverage check's negative case\n");
    {
        char dir[] = "/tmp/r0521_t3_XXXXXX", cmd[4096]; int rc_seed, rc_both, rc_restored, rc_clean;
        if (!mkdtemp(dir)) return 2;
        snprintf(cmd, sizeof cmd,
                 "set -e; d='%s'; s='%s'; mkdir -p \"$d/include\" \"$d/src\" \"$d/tools/refexport\" \"$d/tests\"; "
                 "cp -r \"$s/include/aminds\" \"$d/include/\"; cp -r \"$s/src/machine\" \"$d/src/\"; cp -r \"$s/src/hal\" \"$d/src/\"; "
                 "cp \"$s/tools/refexport/refexport.c\" \"$d/tools/refexport/\"; cp \"$s/tests/check_hash_coverage.sh\" \"$d/tests/\"",
                 dir, AM_SOURCE_DIR);
        if (system(cmd) != 0) return 2;
        snprintf(cmd, sizeof cmd, "bash '%s/tests/check_hash_coverage.sh' > /dev/null 2>&1", dir);
        rc_clean = system(cmd);
        snprintf(cmd, sizeof cmd, "cp '%s/include/aminds/am_cia.h' '%s/am_cia.h.orig' && sed -i 's/^} am_cia_t;/    uint8_t r0521_seeded;\\n} am_cia_t;/' '%s/include/aminds/am_cia.h' && "
                 "bash '%s/tests/check_hash_coverage.sh' 2>&1 | grep -q 'am_cia_t.r0521_seeded (neither hashed nor excluded)'", dir, dir, dir, dir);
        rc_seed = system(cmd);
        snprintf(cmd, sizeof cmd, "cp '%s/am_cia.h.orig' '%s/include/aminds/am_cia.h' && cp '%s/src/machine/am_machine.c' '%s/am_machine.c.orig' && "
                 "sed -i 's/^ \\* HASH-EXCLUSIONS-END/ *   am_cia_t.pra - seeded by T3\\n * HASH-EXCLUSIONS-END/' '%s/src/machine/am_machine.c' && "
                 "bash '%s/tests/check_hash_coverage.sh' 2>&1 | grep -q 'am_cia_t.pra (hashed AND excluded)'", dir, dir, dir, dir, dir, dir);
        rc_both = system(cmd);
        snprintf(cmd, sizeof cmd, "cp '%s/am_machine.c.orig' '%s/src/machine/am_machine.c' && bash '%s/tests/check_hash_coverage.sh' > /dev/null 2>&1", dir, dir, dir);
        rc_restored = system(cmd);
        snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
        (void)system(cmd);
        CHECK(rc_clean == 0, "the copy of the tree passes the check");
        CHECK(rc_seed == 0, "*** a member added to am_cia_t and neither hashed nor listed: the check fails and names it");
        CHECK(rc_both == 0, "*** a table line for a member the hash names (am_cia_t.pra): the check fails, hashed AND excluded");
        CHECK(rc_restored == 0, "*** restored: the check passes again");
    }

    printf("T4 a guest disk write reaches group 5 through the track-write stream\n");
    {
        unsigned run; uint64_t tw[2] = {0, 0}, wr[2] = {0, 0}; unsigned nbar[2] = {0, 0}; uint16_t span[2] = {0, 0};
        bars_t *bb[2] = { &g_b1, &g_b2 };
        for (run = 0; run < 2u; run++) {
            am_line_t l; unsigned i, k = 0;
            seed_medium(&g_medium);
            if (!compose(&g_machine, &am_machine_profile_a500_pal) || am_machine_disk_insert(&g_machine, &g_medium) != AM_OK) return 2;
            seek(&g_machine, 10u, 0u);
            for (i = 0u; i < 64u; i++) (void)am_memory_storage_write16(&g_machine.memory, READ_BUFFER + i * 2u, (uint16_t)(0x4489u ^ (i * 0x0101u)));
            memset(&l, 0, sizeof l); memset(bb[run], 0, sizeof *bb[run]); bb[run]->line = &l;
            l.on_barrier = on_bar; l.on_barrier_ctx = bb[run];
            (void)am_line_attach(&g_machine, &l);
            (void)am_machine_line_barriers(&g_machine, &l);         /* nothing closed yet */
            arm_dma(&g_machine, READ_BUFFER, 64u, 1);
            seed_rotation(&g_machine, 100u);
            while (g_machine.drive.wspan_len < 8u && k++ < 200000u) (void)elapse(&g_machine, 1u);
            span[run] = g_machine.drive.wspan_len;
            (void)elapse(&g_machine, 227u);                          /* close the line holding the stores */
            tw[run] = l.trk_writes; wr[run] = l.writes;
            if (run == 1u) l.trk_stream = BASIS;                     /* the twin: as if the stores were not tapped */
            (void)am_machine_line_barriers(&g_machine, &l);
            nbar[run] = bb[run]->n;
            (void)am_line_detach(&g_machine, &l);
        }
        {
            unsigned q, k, diff5 = 0, other = 0, firstdiff = ~0u;
            for (q = 0; q < nbar[0] && q < nbar[1]; q++) for (k = 0; k < 8u; k++) if (g_b1.g[q][k] != g_b2.g[q][k]) { if (k == 5u) { diff5++; if (firstdiff == ~0u) firstdiff = q; } else other++; }
            printf("       %u words stored, %llu taps, over %u barriers\n", (unsigned)span[0], (unsigned long long)tw[0], nbar[0]);
            CHECK(span[0] >= 8u && tw[0] >= 8u && tw[0] == tw[1], "the controller stored words into the track buffer, each through the tap: trk_writes advanced");
            CHECK(wr[0] == 0u, "*** and line->writes did not move: the track-write tap is not a memory write (the footer keeps its meaning)");
            CHECK(nbar[0] == nbar[1] && diff5 == 1u && other == 0u, "*** the twin whose track-write stream was emptied differs in group 5 at one barrier only - the first of the boundary that holds the stores - and in no other group");
        }
    }

    printf("T5 the medium's identity\n");
    {
        uint64_t indep = BASIS, id1 = 0, id2 = 0, id3 = 0, idr = 0;
        unsigned i;
        seed_medium(&g_medium);
        for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) { indep ^= g_medium.bytes[i]; indep *= 0x100000001b3ull; }
        if (!setup(&g_a)) return 2;
        CHECK(am_machine_medium_id(&g_a) == 0u && g_a.drive.medium == NULL, "0 at init (no medium)");
        CHECK(am_machine_disk_insert(&g_a, &g_medium) == AM_OK && (id1 = am_machine_medium_id(&g_a)) == indep,
              "*** an insert computes FNV-1a 64 over the medium's 901,120 bytes (computed here independently)");
        memcpy(&g_med2, &g_medium, sizeof g_med2);
        CHECK(am_machine_disk_insert(&g_a, &g_med2) == AM_ERROR_INVALID_ARGUMENT && am_machine_medium_id(&g_a) == id1, "a refused insert over a present medium leaves it alone");
        CHECK(am_machine_disk_eject(&g_a) == AM_OK && am_machine_medium_id(&g_a) == 0u && g_a.drive.medium == NULL, "*** eject: 0, with the presence bit 0");
        CHECK(am_machine_disk_insert(&g_a, &g_med2) == AM_OK && (id2 = am_machine_medium_id(&g_a)) == id1, "*** another buffer with the same bytes: the same identity");
        (void)am_machine_disk_eject(&g_a);
        g_med2.bytes[123456] ^= 0x01u;
        CHECK(am_machine_disk_insert(&g_a, &g_med2) == AM_OK && (id3 = am_machine_medium_id(&g_a)) != id1, "*** one byte changed: a different identity");
        CHECK(am_machine_reset(&g_a) == AM_OK && am_machine_medium_id(&g_a) == id3 && g_a.drive.medium == &g_med2, "*** am_machine_reset keeps it (the medium stays inserted)");
        resume(&g_a);
        while (g_a.timing.hpos < 50u) (void)am_machine_step(&g_a);
        g_a.cpu.pc = 0x0F10u;                                         /* RESET ; BRA.S * */
        idr = g_a.chipset.dmacon;
        (void)am_machine_step(&g_a);
        CHECK(g_a.cpu.pc == 0x0F12u && am_machine_medium_id(&g_a) == id3, "*** the RESET instruction (am_drive_dresb) keeps it");
        (void)idr;
        memset(&g_machine, 0, sizeof g_machine);
        CHECK(am_machine_init(&g_machine) == AM_OK && am_machine_medium_id(&g_machine) == 0u && am_machine_medium_id(NULL) == 0u, "a fresh am_machine_init: 0 (and 0 for a NULL machine)");
    }

    printf("T7 fields_closed against on_frame; case (a)\n");
    {
        const char *titles[3] = { "State of the Art (Spaceballs).adf", "Capricorn One (Cydonia).adf", "Wb13_1.adf" };
        const char *all = getenv("R0521_T7_TITLES"), *nf = getenv("R0521_T7_FIELDS");
        unsigned long fl[3] = { 400ul, 400ul, 400ul }; unsigned t, nt = (all && !strcmp(all, "all")) ? 3u : 1u;
        if (nf) {   /* N, or N1,N2,N3 per title */
            char *e; fl[0] = fl[1] = fl[2] = strtoul(nf, &e, 10);
            if (*e == ',') { fl[1] = strtoul(e + 1, &e, 10); if (*e == ',') fl[2] = strtoul(e + 1, &e, 10); }
        }
        for (t = 0; t < nt; t++) {
            unsigned long fields = fl[t], fc = 0, fr = 0, bad = 0; char msg[512]; int ok = t7_title(titles[t], fields, &fc, &fr, &bad);
            printf("       %s: %lu fields closed, %lu on_frame, %lu step(s) where they differed\n", titles[t], fc, fr, bad);
            snprintf(msg, sizeof msg, "*** %s (ROM and ADF read in place): fields_closed equals the on_frame count after every step, over %lu fields", titles[t], fields);
            CHECK(ok && fc == fr && fc >= fields && bad == 0u, msg);
        }
        /* the field's last line, learnt from field 0 of the programme */
        {
            unsigned long g = 0; unsigned maxv = 0;
            if (!setup(&g_a)) return 2;
            while (g_a.timing.frame == 0u && g++ < 400000ul) { if (g_a.timing.vpos > maxv) maxv = g_a.timing.vpos; (void)am_machine_step(&g_a); }
            g_last_vpos = maxv;
        }
        {
            casea_t r, rn, rd, rdn; unsigned na = 0, nb = 0, dna = 0, dnb = 0; int found, dfound;
            found = case_a_find(0, &na, &nb, &r);
            printf("       case (a) on the host: %u BRA and %u NOP steps from hpos 140 of line %u put the RESET's stamp at 226\n", na, nb, g_last_vpos);
            CHECK(found && r.crossed && r.hit, "case (a) built on the host: the RESET instruction's step crossed the field wrap and the record closed there holds a RESET_INSTR stamped 226");
            CHECK(found && r.fc1 == r.fc0 && r.fr1 == r.fr0 + 1u, "*** case (a), host: no count, although timing.frame advanced");
            CHECK(found && r.frames1 == r.frames0, "*** and no on_frame (Denise's row for that line has zero units - the Reference's behaviour the predicate follows)");
            CHECK(case_a_try(0, na, nb, 1, &rn) && rn.crossed && !rn.hit && rn.fc1 == rn.fc0 + 1u && rn.frames1 == rn.frames0 + 1u,
                  "*** the same wrap without the RESET counts one field, with one on_frame");
            dfound = case_a_find(1, &dna, &dnb, &rd);
            CHECK(dfound && rd.crossed && rd.hit && rd.fc1 == rd.fc0 && rd.fr1 == rd.fr0 + 1u, "*** case (a) on the deferred schedule: no count, although timing.frame advanced");
            CHECK(dfound && case_a_try(1, dna, dnb, 1, &rdn) && rdn.crossed && rdn.fc1 == rdn.fc0 + 1u, "*** and the deferred schedule counts the same wrap without the RESET (where on_frame does not fire)");

            printf("T8 the watch in case (a); across a machine reset\n");
            CHECK(found && (r.watch_bits & AM_LINE_WATCH_LINE) && !(r.watch_bits & AM_LINE_WATCH_FIELD),
                  "*** case (a): the watch reports LINE and no FIELD, although timing.frame changed");
            CHECK((rn.watch_bits & AM_LINE_WATCH_FIELD) != 0u, "the same wrap without the RESET: FIELD");
        }
        {
            am_line_watch_t w, w2; unsigned long g = 0; unsigned b = 0, b2 = 0, fields_seen = 0, spurious = 0; uint32_t fr_before; uint64_t fc_before;
            if (!setup(&g_a)) return 2;
            am_line_watch_init(&w, &g_a);
            while (g_a.timing.frame < 2u && g++ < 400000ul) { (void)am_machine_step(&g_a); if (am_line_watch_step(&w, &g_a) & AM_LINE_WATCH_FIELD) fields_seen++; }
            while (g_a.timing.vpos < 100u && g++ < 800000ul) { (void)am_machine_step(&g_a); (void)am_line_watch_step(&w, &g_a); }
            fr_before = g_a.timing.frame; fc_before = g_a.bus.fields_closed;
            CHECK(fields_seen == 2u && am_machine_reset(&g_a) == AM_OK && g_a.timing.frame == 0u && fr_before == 2u && g_a.bus.fields_closed == fc_before,
                  "a machine reset rewinds timing.frame (2 -> 0) and leaves fields_closed alone");
            resume(&g_a);
            w2 = w; am_line_watch_rebase(&w2, &g_a);
            (void)am_machine_step(&g_a);
            b = am_line_watch_step(&w, &g_a); b2 = am_line_watch_step(&w2, &g_a);
            CHECK((b & AM_LINE_WATCH_LINE) && !(b & AM_LINE_WATCH_FIELD), "*** the watch NOT rebased: the reset-only close shows as LINE, and no FIELD (timing.frame changed 2 -> 0)");
            CHECK(!(b2 & AM_LINE_WATCH_FIELD), "*** the rebased watch: no FIELD either");
            fields_seen = 0;
            while (g_a.timing.frame < 1u && g++ < 1200000ul) {
                (void)am_machine_step(&g_a);
                b = am_line_watch_step(&w2, &g_a);
                if (b & AM_LINE_WATCH_FIELD) { fields_seen++; if (!(g_a.timing.vpos == 0u && g_a.timing.frame == 1u)) spurious++; }
            }
            CHECK(fields_seen == 1u && spurious == 0u, "*** and FIELD exactly once, at the next wrap");
        }
    }

    printf("T12 am_line_attach initialises the new am_line_t fields\n");
    {
        am_line_t l; unsigned k; int gz = 1;
        if (!setup(&g_a)) return 2;
        memset(&l, 0xA5, sizeof l); l.on_barrier = NULL; l.on_barrier_ctx = NULL;
        CHECK(am_line_attach(&g_a, &l) == AM_OK, "attach over a line full of garbage");
        for (k = 0; k < 8u; k++) if (l.group_hash[k] != 0u) gz = 0;
        CHECK(l.model_hash == 0u && l.pub_digest == BASIS && l.pub_count == 0u && gz && l.trk_stream == BASIS && l.trk_writes == 0u,
              "*** model_hash 0, pub_digest the offset basis, pub_count 0, group_hash zero, trk_stream the offset basis, trk_writes 0");
        l.model_hash = 7u; l.pub_digest = 9u; l.pub_count = 3u;
        (void)am_machine_line(&g_a, &l);
        CHECK(l.pub_digest == BASIS && l.pub_count == 0u && l.model_hash == 7u && l.group_hash[7] != 0u,
              "*** after a call: the publications reset to (basis, 0) by the first barrier, model_hash left to the driver, group_hash written");
        (void)am_line_detach(&g_a, &l);
        l.trk_writes = 5u; l.trk_stream = 11u; l.model_hash = 7u;
        CHECK(am_line_attach(&g_a, &l) == AM_OK && l.trk_writes == 0u && l.trk_stream == BASIS && l.model_hash == 0u, "and a re-attach initialises them again");
        (void)am_line_detach(&g_a, &l);
    }

    printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
