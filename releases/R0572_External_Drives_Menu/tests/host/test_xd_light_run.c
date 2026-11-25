/*
 * test_xd_light_run.c - R0572 T-XD-LIGHT (c) (specs/external_drives_menu.txt 14.5 (c)): a MODEL RUN on the XD machine (profile a500_pal_df1, aminds_machine_xd): the drive's own write
 * path stores a track on DF1 (the DSKLEN write DMA, R0462's harness gestures, the same the guest's trackdisk makes) and the light is read ONCE A FIELD as the board reads it
 * (am_machine_drive_light_unit, then am_dm_light_form with the field count). The expected sequence of DF1's forms: OFF (before its motor is on), LIT (the motor spinning, nothing
 * written), then LIT and WRITE alternating - the form changing every 4 fields - while the write runs and for 8 fields after it, then LIT, then OFF after the motor is turned off;
 * DF0's light stays as its own motor says (OFF throughout: DF0 is never selected). DEVIATION recorded (docs/gate3_record.txt): the writer is the machine's DMA path driven by the
 * harness, not Kickstart's trackdisk (the Kickstart-and-Workbench copy that the sitting's boot 3 does is the board's row 5; no ROM or ADF is needed here).
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "am_disk_menu.h"
#undef CHECK
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_failures++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (line %d)\n", __LINE__); } } while (0)
#ifndef AM_EXT_DRIVES
#error "link aminds_machine_xd"
#endif
#define FIELD_CCK 71051u
#define READ_BUFFER 0x00020000u
#define SEL(u)         ((uint8_t)(0x08u << (u)))
#define PRB_SEL_ON(u)  ((uint8_t)(0x7Fu & (uint8_t)~SEL(u)))
#define PRB_SEL_OFF(u) ((uint8_t)(0xFFu & (uint8_t)~SEL(u)))

static am_disk_medium_t g_media[4];
static uint32_t g_field;
static unsigned form_of(am_machine_t *m, unsigned u)
{
    am_drive_light_t L;
    CHECK(am_machine_drive_light_unit(m, u, &L) == AM_OK, "light read");
    return am_dm_light_form(L.motor, L.last_write_cck, L.now_cck, g_field);
}
static unsigned one_field(am_machine_t *m, unsigned u)   /* a field's boundary: advance, count, read */
{
    (void)elapse(m, FIELD_CCK);
    g_field++;
    return form_of(m, u);
}

int main(void)
{
    static am_machine_t machine;
    am_machine_t *m = &machine;
    unsigned seq[96], n = 0, i, ch = 0, nlit_pre = 0, nwr = 0;
    unsigned write_end = 0;
    uint32_t k;

    printf("=== R0572 T-XD-LIGHT (c): a model run, DF1's write on the machine's own path ===\n");
    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal_df1), "a DF1 machine");
    CHECK(am_machine_disk_insert_unit(m, 0u, &g_medium) == AM_OK && am_machine_disk_insert_unit(m, 1u, &g_media[1]) == AM_OK, "diskettes in DF0 and DF1");
    (void)elapse(m, 8u);
    prb(m, 0xFFu); wr8(m, CIAB_DDRB, 0xFFu); prb(m, 0xFFu); (void)elapse(m, 8u);
    for (i = 0; i < 4u; i++) seq[n++] = one_field(m, 1u);                 /* before the motor: OFF */
    prb(m, 0x7Fu); (void)elapse(m, 8u); prb(m, PRB_SEL_ON(1u)); (void)elapse(m, 8u);   /* Table 8-5: MTRXD* low, then SEL1* falls: DF1's motor latches on */
    for (i = 0; i < 6u; i++) seq[n++] = one_field(m, 1u);                 /* spinning, nothing written: LIT */
    nlit_pre = n;
    for (k = 0u; k < 0x2000u; k++) (void)am_memory_storage_write16(&m->memory, READ_BUFFER + 2u * (k & 0x3Fu), (uint16_t)(0x4489u ^ k));
    arm_dma(m, READ_BUFFER, 0x1FFFu, 1);                                   /* the write: 8,191 words, about 13 fields on a 50 Hz machine */
    for (i = 0; i < 40u; i++) {
        seq[n++] = one_field(m, 1u);
        if (m->ext[0].last_write_cck != 0u && (m->timing.cck - m->ext[0].last_write_cck) > FIELD_CCK && write_end == 0u && (m->chipset.intreq & INT_DSKBLK)) write_end = n;
    }
    printf("  DF1 trk_dirty %u last_write_cck %llu; DF0 last_write_cck %llu\n", (unsigned)m->ext[0].trk_dirty, (unsigned long long)m->ext[0].last_write_cck, (unsigned long long)m->drive.last_write_cck);
    CHECK(m->ext[0].last_write_cck != 0u && m->drive.last_write_cck == 0u, "DF1 stored words (a stamp); DF0 stored nothing");
    CHECK(form_of(m, 0u) == AM_DM_LIGHT_OFF, "DF0's light stays OFF (its motor never ran)");
    for (i = 0; i < 4u; i++) CHECK(seq[i] == AM_DM_LIGHT_OFF, "field %u before the motor: OFF", i);
    for (i = 4; i < nlit_pre; i++) CHECK(seq[i] == AM_DM_LIGHT_LIT, "field %u with the motor spinning and nothing written: LIT", i);
    for (i = nlit_pre; i < n; i++) { if (seq[i] == AM_DM_LIGHT_WRITE) nwr++; if (i > nlit_pre && seq[i] != seq[i - 1]) ch++; }
    CHECK(nwr >= 8u, "WRITE appears while the write runs and after it (%u fields)", nwr);
    /* every change to WRITE is on a 4-field phase edge; a change back to LIT is on an edge too, except the ONE that closes the window (the last change of the run) */
    {
        unsigned off_edge = 0u, last_change = 0u;
        for (i = nlit_pre + 1u; i < n; i++) {
            uint32_t cnt = g_field - (n - 1u - i);   /* the field count when sample i was read */
            if (seq[i] == seq[i - 1]) continue;
            last_change = i;
            if (seq[i] == AM_DM_LIGHT_WRITE) CHECK((cnt & 3u) == 0u, "the change to WRITE at field count %u is on a phase edge", (unsigned)cnt);
            else if ((cnt & 3u) != 0u) { off_edge++; CHECK(i == last_change, "an off-edge change to LIT is the window's close"); }
        }
        CHECK(off_edge <= 1u, "at most one change off a phase edge: the window closing (%u)", off_edge);
    }
    /* after the window closes (8 fields past the last write) the form is LIT for good */
    {   unsigned last = 0u; for (i = nlit_pre; i < n; i++) if (seq[i] == AM_DM_LIGHT_WRITE) last = i; CHECK(last < n - 8u, "the last WRITE is not in the final 8 fields: the window closed (last at %u of %u)", last, n); CHECK(seq[n - 1] == AM_DM_LIGHT_LIT, "the run ends LIT"); }
    CHECK(ch >= 2u, "at least two changes of form while the write runs (%u)", ch);
    prb(m, 0x7Fu & (uint8_t)~SEL(1u)); (void)elapse(m, 8u);               /* MTRXD* high with SEL1* low... */
    prb(m, 0xFFu); (void)elapse(m, 8u); prb(m, PRB_SEL_OFF(1u)); (void)elapse(m, 8u); prb(m, 0xFFu); (void)elapse(m, 8u);
    CHECK(m->ext[0].motor == 0u, "DF1's motor latch is off after MTRXD* high at DF1's select");
    CHECK(one_field(m, 1u) == AM_DM_LIGHT_OFF, "OFF after the motor is turned off, written recently or not");
    printf("  sequence: "); for (i = 0; i < n; i++) printf("%u", seq[i]); printf("\n");
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0572 T-XD-LIGHT (c)\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
