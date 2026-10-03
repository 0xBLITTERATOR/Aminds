/*
 * test_line_loop_serial.c - R0518's REPLACEMENT of R0517's frozen
 * releases/R0517_Line_Loop/tests/host/test_line_loop.c (ADR-0066 R-DN2:
 * frozen release tests are never edited - retargeted or replaced). ADR-0066
 * D6 amends R0517's spec: the hashed and exported line index is the bus's
 * line SERIAL, never cck / 227, which a machine reset rewinds. T1 and T2's
 * two index expectations are amended to the serial; everything else is
 * R0517's file verbatim. R0517's file stays byte-identical, as history.
 *
 * R0517's description follows.
 *
 * test_line_loop.c - R0517's own suite (ADR-0063 D1, D5; ADR-0064 D3).
 *   T1  am_machine_line returns at a step boundary past the line's last
 *       clock: the line index (cck / 227) has advanced by exactly
 *       lines_ended, and lines_ended >= 1, over 2,000 consecutive calls.
 *   T2  a step that spans several lines: a nasty blit holds the bus for
 *       longer than a line while the 68000 executes from chip RAM; one call
 *       returns lines_ended >= 2 and ran that many barriers.
 *   T3  determinism: two fresh machines run 600 lines each; the barrier hash
 *       streams are identical.
 *   T4  sensitivity: one chip-RAM byte written into one of them from outside
 *       the machine at line 300 changes the stream from that barrier on.
 *   T5  the new-machine exporter: 40 fields twice, no ROM, no disk - the
 *       manifests byte-identical and the AMBAR1 streams identical, with as
 *       many barriers as lines in 40 fields.
 */
#define _POSIX_C_SOURCE 200809L
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "refexport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)
static am_machine_t g_a, g_b;
#define HASH_N 700
static uint64_t g_ha[HASH_N], g_hb[HASH_N]; static unsigned g_na, g_nb;
static void rec_a(void *c, uint32_t f, uint16_t v, uint64_t li, uint64_t h) { (void)c; (void)f; (void)v; (void)li; if (g_na < HASH_N) g_ha[g_na++] = h; }
static void rec_b(void *c, uint32_t f, uint16_t v, uint64_t li, uint64_t h) { (void)c; (void)f; (void)v; (void)li; if (g_nb < HASH_N) g_hb[g_nb++] = h; }
static int fresh(am_machine_t *m) { memset(m, 0, sizeof *m); if (am_machine_init(m) != AM_OK) return 0; return am_machine_reset(m) == AM_OK; }
static void cw(am_machine_t *m, uint8_t s, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, s, v); }
static char *slurp(const char *path, size_t *n) { FILE *f = fopen(path, "rb"); char *b; if (!f) return NULL; fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); fseek(f, 0, SEEK_SET); b = malloc(*n + 1); if (fread(b, 1, *n, f) != *n) { fclose(f); free(b); return NULL; } fclose(f); b[*n] = 0; return b; }
int main(void)
{
    am_line_t la, lb; unsigned i; int ok;
    printf("R0517 - the line loop and its barrier\n");

    printf("T1 step boundary past the line's last clock\n");
    if (!fresh(&g_a)) return 2;
    memset(&la, 0, sizeof la); CHECK(am_line_attach(&g_a, &la) == AM_OK, "attach");
    ok = 1;
    for (i = 0; i < 2000u && ok; i++) {
        uint64_t before = g_a.timing.cck / AM_LINE_CCK, after;
        if (am_machine_line(&g_a, &la) != AM_OK) { ok = 0; break; }
        after = g_a.timing.cck / AM_LINE_CCK;
        /* R0518: the hashed line index is the bus's line SERIAL (ADR-0066 D6), the
         * last closed one; the beam's cck/227 still advances by lines_ended */
        if (la.lines_ended < 1u || after - before != la.lines_ended || la.line_index != g_a.bus.den_serial - 1u) ok = 0;
    }
    CHECK(ok, "2,000 calls: each ends >= 1 line, the index advances by lines_ended, the last barrier is the line before the beam");
    CHECK(la.barriers >= 2000u, "a barrier per line ended");
    CHECK(am_line_detach(&g_a, &la) == AM_OK, "detach");

    printf("T2 one step spanning several lines (nasty blit)\n");
    if (!fresh(&g_a)) return 2;
    memset(&la, 0, sizeof la); (void)am_line_attach(&g_a, &la);
    /* the 68000 must fetch from CHIP RAM to wait on the blit: with no ROM the
     * reset overlay would route PC = 0 to the (unarbitrated) ROM window */
    (void)am_memory_set_overlay(&g_a.memory, 0);
    /* a long A->D blit with BLTPRI set: 64 rows x 32 words = 2048 word
     * cycles, far more than a line's open slots; the 68000 fetching from
     * chip RAM at PC = 0 waits for it */
    cw(&g_a, AM_CHIPSET_CUSTOM_DMACON, 0x8000u | 0x0400u | 0x0200u | 0x0040u);  /* SET BLTPRI DMAEN BLTEN */
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u); cw(&g_a, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu); cw(&g_a, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTAMOD, 0u); cw(&g_a, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u); cw(&g_a, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u); cw(&g_a, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
    cw(&g_a, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((64u << 6) | 32u));
    {
        unsigned maxk = 0, calls = 0; uint64_t barriers0 = la.barriers;
        while (calls < 64u && g_a.chipset.blt_busy) { if (am_machine_line(&g_a, &la) != AM_OK) break; calls++; if (la.lines_ended > maxk) maxk = la.lines_ended; }
        CHECK(maxk >= 2u, "a call returned lines_ended >= 2 while the blit held the bus");
        CHECK(la.barriers - barriers0 >= maxk, "that call ran one barrier per line ended");
        CHECK(la.line_index == g_a.bus.den_serial - 1u, "the last barrier is still the serial before the open one");
    }
    (void)am_line_detach(&g_a, &la);

    printf("T3 determinism: two machines, 600 lines, a 68000 that writes\n");
    if (!fresh(&g_a) || !fresh(&g_b)) return 2;
    /* MOVE.W D0,(A0)+ ; BRA.S -4 at $1000, A0 = $20000: a word written per
     * iteration into chip RAM, so the stream hash carries writes */
    { am_machine_t *ms[2] = { &g_a, &g_b }; unsigned q;
      for (q = 0; q < 2; q++) { (void)am_memory_set_overlay(&ms[q]->memory, 0);
        (void)am_memory_storage_write16(&ms[q]->memory, 0x1000u, 0x30C0u); (void)am_memory_storage_write16(&ms[q]->memory, 0x1002u, 0x60FCu);
        ms[q]->cpu.pc = 0x1000u; ms[q]->cpu.a[0] = 0x20000u; ms[q]->cpu.d[0] = 0x1234u; } }
    memset(&la, 0, sizeof la); memset(&lb, 0, sizeof lb);
    la.on_barrier = rec_a; lb.on_barrier = rec_b; g_na = g_nb = 0;
    (void)am_line_attach(&g_a, &la); while (la.barriers < 600u) (void)am_machine_line(&g_a, &la); (void)am_line_detach(&g_a, &la);
    (void)am_line_attach(&g_b, &lb); while (lb.barriers < 600u) (void)am_machine_line(&g_b, &lb); (void)am_line_detach(&g_b, &lb);
    CHECK(g_na == g_nb && memcmp(g_ha, g_hb, g_na * sizeof g_ha[0]) == 0, "identical barrier hash streams");
    CHECK(la.writes == lb.writes && la.writes > 1000u, "the same number of chip writes tapped, and more than a thousand");

    printf("T4 sensitivity: one byte from outside at line 300\n");
    if (!fresh(&g_b)) return 2;
    (void)am_memory_set_overlay(&g_b.memory, 0);
    (void)am_memory_storage_write16(&g_b.memory, 0x1000u, 0x30C0u); (void)am_memory_storage_write16(&g_b.memory, 0x1002u, 0x60FCu);
    g_b.cpu.pc = 0x1000u; g_b.cpu.a[0] = 0x20000u; g_b.cpu.d[0] = 0x1234u;
    memset(&lb, 0, sizeof lb); lb.on_barrier = rec_b; g_nb = 0;
    (void)am_line_attach(&g_b, &lb);
    while (lb.barriers < 300u) (void)am_machine_line(&g_b, &lb);
    (void)am_memory_storage_write8(&g_b.memory, 0x00040000u, 0xA5u);   /* through the storage path: tapped */
    while (lb.barriers < 600u) (void)am_machine_line(&g_b, &lb);
    (void)am_line_detach(&g_b, &lb);
    { unsigned first = 0; while (first < g_na && g_ha[first] == g_hb[first]) first++;
      CHECK(first >= 299u && first <= 301u, "the streams agree before the write and differ from its barrier on");
      CHECK(first < g_na, "the write is seen"); }

    printf("T5 the new-machine exporter, 40 fields twice\n");
    {
        char m1[] = "/tmp/r0517_m1_XXXXXX", m2[] = "/tmp/r0517_m2_XXXXXX", b1[] = "/tmp/r0517_b1_XXXXXX", b2[] = "/tmp/r0517_b2_XXXXXX";
        int f1 = mkstemp(m1), f2 = mkstemp(m2), f3 = mkstemp(b1), f4 = mkstemp(b2);
        rx_options_t o; FILE *o1, *o2; size_t n1, n2, nb1, nb2; char *s1, *s2, *sb1, *sb2;
        if (f1 < 0 || f2 < 0 || f3 < 0 || f4 < 0) return 2;
        close(f1); close(f2); close(f3); close(f4);
        memset(&o, 0, sizeof o); o.fields = 40; o.title = "r0517"; o.machine_commit = "test";
        o.barriers_path = b1; o1 = fopen(m1, "w"); rx_run(&o, o1, NULL); fclose(o1);
        o.barriers_path = b2; o2 = fopen(m2, "w"); rx_run(&o, o2, NULL); fclose(o2);
        s1 = slurp(m1, &n1); s2 = slurp(m2, &n2); sb1 = slurp(b1, &nb1); sb2 = slurp(b2, &nb2);
        CHECK(s1 && s2 && n1 == n2 && memcmp(s1, s2, n1) == 0, "manifests byte-identical");
        CHECK(sb1 && sb2 && nb1 == nb2 && nb1 > 8 && memcmp(sb1, sb2, nb1) == 0, "AMBAR1 streams identical");
        CHECK(sb1 && (nb1 - 8u) / 24u >= 40u * 312u && (nb1 - 8u) / 24u <= 40u * 313u + 1u, "one barrier per line of 40 fields");
        CHECK(s1 && strstr(s1, "barriers ") != NULL, "the manifest reports its barriers");
        free(s1); free(s2); free(sb1); free(sb2); unlink(m1); unlink(m2); unlink(b1); unlink(b2);
    }
    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
