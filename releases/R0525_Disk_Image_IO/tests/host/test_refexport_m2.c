/*
 * test_refexport_m2.c - R0525's T-M2 (ADR-0068 Amendment A2.D7, specs/disk_io.md Sec 6): the exporter's script
 * insert and R-0069-M2.
 *
 * ONE SOURCE, TWO EXECUTABLES. test_refexport_m2 is built against the FIXED tools/refexport/refexport.c and runs
 * everything; test_refexport_m2_head is the same machine-layer body (T-M2c, T-M2d) built against ref/refexport_head.c,
 * a VERBATIM copy of HEAD's exporter (sha256 cac5aeab..., git blob 367440d4...; CMake computes the hash at configure
 * time and hands it in, and a copy whose hash differs fails the start-up), with -DM2_EXPECT_DEFECT: it asserts the
 * OPPOSITE of the fixed build on the two properties the defect breaks, so the construction is shown capable of
 * failing. The exporter is #included (RX_NEW_MACHINE), as R0524 includes am_input_port.c, so its static state, its
 * apply_event and its loader are the code under test and no symbol is exported twice.
 *
 *   T-M2a  (processes, both builds; ROM and ADFs read IN PLACE by the exporters, never by this file): State of the Art,
 *          script "10:0 disk insert Wb13_1.adf" then "20:0 disk insert <a 4,096-byte file>", 600 fields. The FIXED
 *          exporter refuses the second insert (the manifest's E line, the log's "cannot read") and its F lines equal
 *          those of the script with the first insert alone; the HEAD copy's E lines and log are IDENTICAL (the defect
 *          is silent) and its F lines DIFFER - both facts asserted.
 *   T-M2b  (processes, both builds): a second full synthetic image: fixed and head copy give identical manifests and
 *          (new build) identical barriers - defect (a) is latent when nothing is pending.
 *   T-M2c  (machine layer, new-machine build; no ROM): a pending track in the held diskette's drive buffer when a
 *          script insert arrives: the fixed exporter loads into the SPARE, the eject decodes into the OUTGOING buffer, the
 *          inserted diskette equals the file; the head copy loads into the held buffer and the decode lands in it.
 *   T-M2d  (machine layer): a refused read (a short file) returns -1 and leaves the machine untouched; the eject case
 *          clears `inserted`; an insert after it loads into medium2.
 *   T-M2e  (processes, both builds): the insert case's log lines and manifests are byte-identical to the head copy's for
 *          T7(b)'s script (no golden, pin or frozen-test change).
 */
#ifndef RX_NEW_MACHINE
#error "the machine-layer body needs the new machine: RX_NEW_MACHINE"
#endif
#ifndef M2_RX_SOURCE
#error "M2_RX_SOURCE names the exporter source this build tests"
#endif
#include M2_RX_SOURCE
/* the exporter first: it sets its own _POSIX_C_SOURCE before any system header */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "aminds/am_memory.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>


#ifndef M2_HEAD_RX_SHA256
#error "M2_HEAD_RX_SHA256 is the sha256 CMake computed over ref/refexport_head.c"
#endif
#define M2_PINNED_HEAD_RX_SHA256 "cac5aeabf88ce178a56792e01daee0181291414c12d0f755e8e70b3db1e8d5e4"

static int g_group_fail;
static void ck(int cond, const char *msg)
{
    g_checks++;
    if (!cond) { g_failures++; g_group_fail++; printf("  [FAIL] %s\n", msg); }
}
#define CK(c, m) ck((c) ? 1 : 0, m)
static void group_begin(void) { g_group_fail = 0; }
static void group_end(const char *name)
{
    if (g_group_fail == 0) { printf("  [PASS] %s\n", name); } else { printf("  [FAIL] %s: %d check(s) failed\n", name, g_group_fail); }
}

/* ------------------------------------------------------------------ files */
static char g_dir_m2[1024];
static void path_in(char *out, size_t n, const char *name)
{
    int len = snprintf(out, n, "%s/%s", g_dir_m2, name);
    if (len < 0 || (size_t)len >= n) { printf("  [FAIL] path too long\n"); exit(2); }
}
/* a synthetic diskette: R0462's pattern (so a vector sector is a known decode), the vector's sector zeroed, then a tag byte in sector 0 */
static void synth_image(uint8_t *dst, uint8_t tag)
{
    static am_disk_medium_t m;
    seed_medium(&m);
    memset(&m.bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES], 0, AM_DRIVE_SECTOR_BYTES);
    m.bytes[0] = tag;
    memcpy(dst, m.bytes, AM_DISK_MEDIUM_BYTES);
}
static void write_file(const char *name, const uint8_t *data, size_t n)
{
    char p[1100];
    FILE *f;
    path_in(p, sizeof p, name);
    f = fopen(p, "wb");
    if (f == NULL || fwrite(data, 1u, n, f) != n) { printf("  [FAIL] cannot write %s\n", p); exit(2); }
    (void)fclose(f);
}
#ifndef M2_EXPECT_DEFECT
static long file_len(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    if (f == NULL) { return -1; }
    (void)fseek(f, 0, SEEK_END); n = ftell(f); (void)fclose(f);
    return n;
}
static int same_file(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int same = 1;
    if (fa == NULL || fb == NULL) { if (fa) { (void)fclose(fa); } if (fb) { (void)fclose(fb); } return 0; }
    for (;;) {
        unsigned char x[4096], y[4096];
        size_t na = fread(x, 1u, sizeof x, fa), nb = fread(y, 1u, sizeof y, fb);
        if (na != nb || memcmp(x, y, na) != 0) { same = 0; break; }
        if (na < sizeof x) { break; }
    }
    (void)fclose(fa); (void)fclose(fb);
    return same;
}
/* the F lines of a manifest, and its E lines, as files */
static void grep_lines(const char *in, const char *prefix, const char *out)
{
    char cmd[3500];
    snprintf(cmd, sizeof cmd, "grep '^%s ' '%s' > '%s'", prefix, in, out);
    (void)system(cmd);                      /* an empty result is a valid result (grep exits 1) */
}

#endif

#ifndef M2_EXPECT_DEFECT
#ifndef M2_ROM
#error "M2_ROM, M2_FLOPPY_DIR and the four exporter paths are the process-level cases' inputs"
#endif
/* ------------------------------------------------------------------ T-M2a, b, e (processes) */
static int run_exporter(const char *exe, const char *script, uint32_t fields, const char *tag, int barriers, const char *adf_name)
{
    char cmd[6000], man[1100], log[1100], bar[1100], names[200];
    snprintf(names, sizeof names, "%s.man", tag); path_in(man, sizeof man, names);
    snprintf(names, sizeof names, "%s.log", tag); path_in(log, sizeof log, names);
    snprintf(names, sizeof names, "%s.bar", tag); path_in(bar, sizeof bar, names);
    if (barriers) {
        snprintf(cmd, sizeof cmd, "'%s' --rom '%s' --adf '%s/%s' --fields %u --title m2 --script '%s' --barriers '%s' --out '%s' 2> '%s'", exe, M2_ROM, M2_FLOPPY_DIR, adf_name, fields, script, bar, man, log);
    } else {
        snprintf(cmd, sizeof cmd, "'%s' --rom '%s' --adf '%s/%s' --fields %u --title m2 --script '%s' --out '%s' 2> '%s'", exe, M2_ROM, M2_FLOPPY_DIR, adf_name, fields, script, man, log);
    }
    return system(cmd);
}
static void tag_path(char *out, size_t n, const char *tag, const char *ext)
{
    char nm[200];
    snprintf(nm, sizeof nm, "%s.%s", tag, ext);
    path_in(out, n, nm);
}
/* the first differing 24-byte barrier record (after the 8-byte magic) of two AMBAR1 files; its line index, or -1 if none */
static long first_diff_barrier(const char *a, const char *b, uint64_t *line_index, uint32_t *frame, uint32_t *vpos)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    unsigned char ra[24], rb2[24], magic_a[8], magic_b[8];
    long k = 0, found = -1;
    *line_index = 0u; *frame = 0u; *vpos = 0u;
    if (fa == NULL || fb == NULL) { if (fa) { (void)fclose(fa); } if (fb) { (void)fclose(fb); } return -2; }
    if (fread(magic_a, 1u, 8u, fa) != 8u || fread(magic_b, 1u, 8u, fb) != 8u) { (void)fclose(fa); (void)fclose(fb); return -2; }
    for (;; k++) {
        size_t na = fread(ra, 1u, 24u, fa), nb = fread(rb2, 1u, 24u, fb);
        if (na != nb) { found = k; break; }
        if (na < 24u) { break; }
        if (memcmp(ra, rb2, 24u) != 0) { found = k; memcpy(line_index, ra + 8, 8); *frame = (uint32_t)ra[0] | ((uint32_t)ra[1] << 8) | ((uint32_t)ra[2] << 16) | ((uint32_t)ra[3] << 24); *vpos = (uint32_t)ra[4] | ((uint32_t)ra[5] << 8); break; }
    }
    (void)fclose(fa); (void)fclose(fb);
    return found;
}
static void t_m2_processes(void)
{
    static uint8_t full[AM_DISK_MEDIUM_BYTES];
    static uint8_t shortb[4096];
    char short_script[1100], one_script[1100], two_script[1100], script_body[3000], p1[1100], p2[1100];
    const char *ex[2][2] = { { M2_EXE_NEW_FIX, M2_EXE_NEW_HEAD }, { M2_EXE_REF_FIX, M2_EXE_REF_HEAD } };
    const char *bname[2] = { "new", "ref" };
    int k;
    uint64_t li = 0u;
    uint32_t fr = 0u, vp = 0u;
    long fd;

    synth_image(full, 0x77u);
    write_file("synB.adf", full, sizeof full);
    { size_t i; for (i = 0; i < sizeof shortb; i++) { shortb[i] = (uint8_t)(i * 5u + 1u); } }
    write_file("short.adf", shortb, sizeof shortb);
    path_in(short_script, sizeof short_script, "short.txt"); path_in(one_script, sizeof one_script, "one.txt"); path_in(two_script, sizeof two_script, "two.txt");
    path_in(p1, sizeof p1, "short.adf"); path_in(p2, sizeof p2, "synB.adf");
    snprintf(script_body, sizeof script_body, "10:0 disk insert %s/Wb13_1.adf\n20:0 disk insert %s\n", M2_FLOPPY_DIR, p1);
    write_file("short.txt", (const uint8_t *)script_body, strlen(script_body));
    snprintf(script_body, sizeof script_body, "10:0 disk insert %s/Wb13_1.adf\n", M2_FLOPPY_DIR);
    write_file("one.txt", (const uint8_t *)script_body, strlen(script_body));
    snprintf(script_body, sizeof script_body, "10:0 disk insert %s/Wb13_1.adf\n20:0 disk insert %s\n", M2_FLOPPY_DIR, p2);
    write_file("two.txt", (const uint8_t *)script_body, strlen(script_body));

    for (k = 0; k < 2; k++) {       /* 0 the new-machine build, 1 the Reference build */
        char t_one[64], t_shf[64], t_shh[64], t_twf[64], t_twh[64];
        char m_one[1100], m_shf[1100], m_shh[1100], l_shf[1100], l_shh[1100], e_shf[1100], e_shh[1100], f_one[1100], f_shf[1100], f_shh[1100], m_twf[1100], m_twh[1100];
        int bar = (k == 0);
        group_begin();
        snprintf(t_one, sizeof t_one, "%s_one", bname[k]); snprintf(t_shf, sizeof t_shf, "%s_short_fix", bname[k]); snprintf(t_shh, sizeof t_shh, "%s_short_head", bname[k]);
        snprintf(t_twf, sizeof t_twf, "%s_two_fix", bname[k]); snprintf(t_twh, sizeof t_twh, "%s_two_head", bname[k]);
        CK(run_exporter(ex[k][0], one_script, 600u, t_one, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2a: the fixed exporter runs the one-insert script");
        CK(run_exporter(ex[k][0], short_script, 600u, t_shf, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2a: the fixed exporter runs the short-read script");
        CK(run_exporter(ex[k][1], short_script, 600u, t_shh, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2a: the HEAD copy runs the short-read script");
        tag_path(m_one, sizeof m_one, t_one, "man"); tag_path(m_shf, sizeof m_shf, t_shf, "man"); tag_path(m_shh, sizeof m_shh, t_shh, "man");
        tag_path(l_shf, sizeof l_shf, t_shf, "log"); tag_path(l_shh, sizeof l_shh, t_shh, "log");
        tag_path(f_one, sizeof f_one, t_one, "F"); tag_path(f_shf, sizeof f_shf, t_shf, "F"); tag_path(f_shh, sizeof f_shh, t_shh, "F");
        tag_path(e_shf, sizeof e_shf, t_shf, "E"); tag_path(e_shh, sizeof e_shh, t_shh, "E");
        grep_lines(m_one, "F", f_one); grep_lines(m_shf, "F", f_shf); grep_lines(m_shh, "F", f_shh);
        grep_lines(m_shf, "E", e_shf); grep_lines(m_shh, "E", e_shh);
        CK(file_len(f_shf) > 20000 && file_len(f_shf) == file_len(f_one), "T-M2a: the manifests hold the 600 F lines");
        { char cmd[3500]; int rc; snprintf(cmd, sizeof cmd, "grep -q 'REFUSED' '%s'", e_shf); rc = system(cmd); CK(rc == 0, "T-M2a: the fixed exporter's second insert is REFUSED (the manifest's E line)");
          snprintf(cmd, sizeof cmd, "grep -q 'disk insert: cannot read' '%s'", l_shf); rc = system(cmd); CK(rc == 0, "T-M2a: with the log's \"cannot read\" line"); }
        CK(same_file(f_one, f_shf), "T-M2a: the fixed exporter's F lines equal those of the script with the first insert alone");
        CK(same_file(e_shf, e_shh) && same_file(l_shf, l_shh), "T-M2a: the HEAD copy's E lines and log are IDENTICAL to the fixed exporter's (the defect is silent)");
        CK(!same_file(f_one, f_shh), "T-M2a: and the HEAD copy's F lines DIFFER from the one-insert run (the corrupted diskette) - both facts asserted");
        if (bar) {
            char b_one[1100], b_shf[1100], b_shh[1100];
            tag_path(b_one, sizeof b_one, t_one, "bar"); tag_path(b_shf, sizeof b_shf, t_shf, "bar"); tag_path(b_shh, sizeof b_shh, t_shh, "bar");
            /* the barrier stream records the refused event itself (ADR-0069 D5), so it differs from the one-insert run at the event's field in
             * BOTH exporters; what the defect adds is a later difference: the first barrier at which the HEAD copy's machine differs from the
             * fixed one's is where Kickstart reads the corrupted boot block (X4: frame 191, vpos 109) */
            (void)b_one;
            fd = first_diff_barrier(b_shf, b_shh, &li, &fr, &vp);
            CK(fd >= 0 && li > 0u, "T-M2a: the HEAD copy's barriers differ from the fixed exporter's (the machine diverged silently)");
            /* R0565 (ADR-0040 A1 / ADR-0025 A1, RATIFIED 2026-11-22): amended where it lives. From field 105 on every non-interlaced field is
             * 313 lines (Kickstart's VPOSW write), so every frame boundary after it moves by one line per long field: the boot block's
             * read is now first seen at vpos 25 of frame 191 (measured at R0565's Gate 3, 84 lines earlier in the frame; the run's own
             * timing moved too, so this is a measured value, not 109 minus a computed count). Was: frame 191, vpos 109 (Gate 0 X4). */
            CK(fr == 191u && vp == 25u, "T-M2a: and the first differing barrier is where Kickstart first reads the corrupted boot block (frame 191, vpos 25 since R0565's 313-line fields; was vpos 109, Gate 0 X4)");
            printf("    (new build, HEAD copy vs fixed: the first differing barrier is record %ld, line index %llu, frame %u, vpos %u)\n", fd, (unsigned long long)li, fr, vp);
        }
        group_end(k == 0 ? "T-M2a the short-read script, the new-machine build" : "T-M2a the short-read script, the Reference build");

        group_begin();
        CK(run_exporter(ex[k][0], two_script, 600u, t_twf, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2b: the fixed exporter runs the two-full-images script");
        CK(run_exporter(ex[k][1], two_script, 600u, t_twh, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2b: the HEAD copy runs it");
        tag_path(m_twf, sizeof m_twf, t_twf, "man"); tag_path(m_twh, sizeof m_twh, t_twh, "man");
        CK(same_file(m_twf, m_twh), "T-M2b: identical manifests (defect (a) is latent when nothing is pending)");
        if (bar) {
            char b_twf[1100], b_twh[1100];
            tag_path(b_twf, sizeof b_twf, t_twf, "bar"); tag_path(b_twh, sizeof b_twh, t_twh, "bar");
            CK(same_file(b_twf, b_twh), "T-M2b: and identical barriers");
        }
        group_end(k == 0 ? "T-M2b a second full image, the new-machine build" : "T-M2b a second full image, the Reference build");
    }

    /* T-M2e: T7(b)'s script, 60 fields: manifests, barriers and logs of the fixed exporter equal the head copy's */
    for (k = 0; k < 2; k++) {
        char t_f[64], t_h[64], a[1100], b[1100], la[1100], lb[1100];
        int bar = (k == 0);
        group_begin();
        snprintf(t_f, sizeof t_f, "%s_t7b_fix", bname[k]); snprintf(t_h, sizeof t_h, "%s_t7b_head", bname[k]);
        CK(run_exporter(ex[k][0], M2_T7B_SCRIPT, 60u, t_f, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2e: the fixed exporter runs T7(b)'s script");
        CK(run_exporter(ex[k][1], M2_T7B_SCRIPT, 60u, t_h, bar, "State of the Art (Spaceballs).adf") == 0, "T-M2e: the HEAD copy runs it");
        tag_path(a, sizeof a, t_f, "man"); tag_path(b, sizeof b, t_h, "man"); tag_path(la, sizeof la, t_f, "log"); tag_path(lb, sizeof lb, t_h, "log");
        CK(same_file(a, b) && same_file(la, lb), "T-M2e: the manifests and the log lines of the insert case are byte-identical to the head copy's");
        if (bar) {
            tag_path(a, sizeof a, t_f, "bar"); tag_path(b, sizeof b, t_h, "bar");
            CK(same_file(a, b), "T-M2e: and so are the barriers");
        }
        group_end(k == 0 ? "T-M2e T7(b)'s script, the new-machine build" : "T-M2e T7(b)'s script, the Reference build");
    }
}
#endif /* !M2_EXPECT_DEFECT */

/* ------------------------------------------------------------------ T-M2c, T-M2d (the machine layer) */
static rx_state_t *S;
static void s_compose(void)
{
    memset(S, 0, sizeof *S);
    if (am_machine_init(&S->m) != AM_OK || am_memory_load_rom(&S->m.memory, k_rom_image, (uint32_t)sizeof k_rom_image) != AM_OK || am_machine_reset(&S->m) != AM_OK) {
        printf("  [FAIL] cannot compose the exporter's machine\n"); exit(2);
    }
}
static void open_run_on_held(void)      /* test_disk_drive.c group (d): the vector's 544 words transferred; the run is still open */
{
    unsigned i;
    seek(&S->m, AM_VEC_CYL, AM_VEC_SIDE);
    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) { (void)am_memory_storage_write16(&S->m.memory, READ_BUFFER + (uint32_t)i * 2u, am_vec_sector_words[i]); }
    arm_dma(&S->m, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(&S->m, 100u);
    CK(run_until_dskblk(&S->m, (uint64_t)(AM_VEC_SECTOR_WORDS + 16u) * AM_DRIVE_WORD_CCK) != 0u && S->m.drive.trk_dirty == 1u, "a pending track is in the drive's buffer, its run still open");
}
static int sector_decoded(const am_disk_medium_t *m)
{
    unsigned i;
    for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
        if (m->bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES + i] != medium_byte(AM_VEC_CYL, AM_VEC_SIDE, AM_VEC_SECTOR, i)) { return 0; }
    }
    return 1;
}
#ifdef M2_EXPECT_DEFECT
static int sector_is_zero(const am_disk_medium_t *m)
{
    unsigned i;
    for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
        if (m->bytes[((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES + i] != 0u) { return 0; }
    }
    return 1;
}
#endif
static void ins_ev(rx_event_t *ev, const char *path) { memset(ev, 0, sizeof *ev); ev->kind = RX_EV_DISK_INSERT; snprintf(ev->path, sizeof ev->path, "%s", path); }

static void t_m2c(void)
{
    static uint8_t imgB[AM_DISK_MEDIUM_BYTES], imgC[AM_DISK_MEDIUM_BYTES], imgD[AM_DISK_MEDIUM_BYTES];
    char pb[1100], pc[1100], pd[1100];
    rx_event_t ev;
    group_begin();
    synth_image(imgB, 0xB1u); synth_image(imgC, 0xC2u); synth_image(imgD, 0xD3u);
    write_file("B.adf", imgB, sizeof imgB); write_file("C.adf", imgC, sizeof imgC); write_file("D.adf", imgD, sizeof imgD);
    path_in(pb, sizeof pb, "B.adf"); path_in(pc, sizeof pc, "C.adf"); path_in(pd, sizeof pd, "D.adf");
    S = &g_state;
    s_compose();
    synth_image(S->medium.bytes, 0xA0u);                                 /* the power-on diskette: the vector's sector zeroed */
    CK(am_machine_disk_insert(&S->m, &S->medium) == AM_OK, "the power-on insert");
#ifndef M2_EXPECT_DEFECT
    S->inserted = &S->medium;                                            /* as rx_run does */
#endif
    /* the first script insert: the held diskette is medium, so the load goes into medium2 in every build */
    ins_ev(&ev, pb);
    CK(apply_event(S, &ev, NULL) == 0, "the first script insert is applied");
    CK(S->m.drive.medium == &S->medium2 && memcmp(S->medium2.bytes, imgB, sizeof imgB) == 0, "the first script insert: the machine holds medium2, which equals file B");
#ifndef M2_EXPECT_DEFECT
    CK(S->inserted == &S->medium2, "the first script insert: s->inserted is medium2");
#endif
    /* the second script insert, with a pending track in the HELD diskette's drive buffer */
    open_run_on_held();
    ins_ev(&ev, pc);
    CK(apply_event(S, &ev, NULL) == 0, "the second script insert is applied");
#ifndef M2_EXPECT_DEFECT
    CK(S->m.drive.medium == &S->medium && S->inserted == &S->medium, "T-M2c: the fixed exporter loads into the SPARE: the machine holds medium (ping-pong), s->inserted is medium");
    CK(sector_decoded(&S->medium2) && S->medium2.generation > 0u, "T-M2c: the pending sector decoded into medium2, the OUTGOING buffer (bytes changed as the vector says, generation moved)");
    CK(memcmp(S->medium.bytes, imgC, sizeof imgC) == 0, "T-M2c: the inserted diskette is byte-equal to file C: no decode landed in it");
    /* a third insert goes back to medium2, with the same properties */
    open_run_on_held();
    ins_ev(&ev, pd);
    CK(apply_event(S, &ev, NULL) == 0, "the third script insert is applied");
    CK(S->m.drive.medium == &S->medium2 && S->inserted == &S->medium2 && memcmp(S->medium2.bytes, imgD, sizeof imgD) == 0, "T-M2c: the third insert (file D) goes to medium2 and is byte-equal to D");
    CK(sector_decoded(&S->medium), "T-M2c: and the pending sector decoded into medium, the outgoing buffer");
#else
    CK(S->m.drive.medium == &S->medium2, "T-M2c (head copy): the machine holds medium2 - the load went into the HELD buffer");
    CK(sector_decoded(&S->medium2) && memcmp(S->medium2.bytes, imgC, sizeof imgC) != 0, "T-M2c (head copy): the eject's decode LANDED IN the freshly loaded file C (it differs from C): the defect, asserted");
    CK(sector_is_zero(&S->medium), "T-M2c (head copy): and the outgoing buffer never received it");
#endif
    group_end("T-M2c a pending track at a script insert (machine layer)");

    group_begin();
    /* T-M2d: a refused read (a short file) */
    {
        static uint8_t shortb[4096];
        char ps[1100];
        uint64_t id_before;
        uint32_t held_hash_before;
        const am_disk_medium_t *held;
        size_t i;
        for (i = 0; i < sizeof shortb; i++) { shortb[i] = (uint8_t)(i * 3u + 9u); }
        write_file("short2.adf", shortb, sizeof shortb);
        path_in(ps, sizeof ps, "short2.adf");
        held = S->m.drive.medium;
        id_before = am_machine_medium_id(&S->m); (void)id_before;
        { uint64_t h = 0xcbf29ce484222325ull; for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) { h = (h ^ held->bytes[i]) * 0x100000001b3ull; } held_hash_before = (uint32_t)(h ^ (h >> 32)); }
        ins_ev(&ev, ps);
        {
            int rc = apply_event(S, &ev, NULL);
            uint64_t h = 0xcbf29ce484222325ull; uint32_t held_hash_after;
            for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) { h = (h ^ held->bytes[i]) * 0x100000001b3ull; }
            held_hash_after = (uint32_t)(h ^ (h >> 32));
            CK(rc == -1, "T-M2d: a refused read (a short file) returns -1");
#ifndef M2_EXPECT_DEFECT
            CK(S->m.drive.medium == held && am_machine_medium_id(&S->m) == id_before && held_hash_after == held_hash_before && S->inserted == held,
               "T-M2d: and leaves the machine untouched (drive.medium, medium_id, the held buffer's bytes, s->inserted)");
#else
            CK(S->m.drive.medium == held && held_hash_after != held_hash_before,
               "T-M2d (head copy): the refused read OVERWROTE the held diskette's bytes (a change the hash does not see): the defect, asserted");
#endif
        }
    }
#ifndef M2_EXPECT_DEFECT
    /* the eject case clears `inserted`; an insert after it loads into medium2 */
    {
        rx_event_t ej;
        memset(&ej, 0, sizeof ej); ej.kind = RX_EV_DISK_EJECT;
        CK(apply_event(S, &ej, NULL) == 0 && S->inserted == NULL && S->m.drive.medium == NULL, "T-M2d: the eject case empties the drive and sets s->inserted to NULL");
        ins_ev(&ev, pb);
        CK(apply_event(S, &ev, NULL) == 0 && S->m.drive.medium == &S->medium2 && S->inserted == &S->medium2 && memcmp(S->medium2.bytes, imgB, sizeof imgB) == 0,
           "T-M2d: an insert after it loads into medium2");
    }
#endif
    group_end("T-M2d a refused read, the eject case (machine layer)");
}

int main(void)
{
    char cmd[1300];
    (void)g_machine; (void)g_medium;            /* the drive harness's statics: this suite composes the exporter's own machine */
    if (strcmp(M2_HEAD_RX_SHA256, M2_PINNED_HEAD_RX_SHA256) != 0) {
        printf("  [FAIL] ref/refexport_head.c has sha256 %s, the pinned reference is %s\n", M2_HEAD_RX_SHA256, M2_PINNED_HEAD_RX_SHA256);
        return 1;
    }
    snprintf(g_dir_m2, sizeof g_dir_m2, "%s", M2_WORKDIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir_m2);
    if (system(cmd) != 0) { printf("  [FAIL] cannot make the work directory\n"); return 2; }
#ifdef M2_EXPECT_DEFECT
    printf("=== R0525 T-M2: the exporter's script insert (R-0069-M2), built against HEAD's exporter: the defect is asserted ===\n");
#else
    printf("=== R0525 T-M2: the exporter's script insert (R-0069-M2) ===\n");
    t_m2_processes();
#endif
    t_m2c();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) { printf("  [PASS] R0525 T-M2: all %d checks\n", g_checks); return 0; }
    printf("  [FAIL] R0525 T-M2: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
