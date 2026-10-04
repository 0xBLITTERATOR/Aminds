/*
 * test_disk_io.c - R0525's suite for the disk-image I/O unit (ADR-0068
 * Amendment A2, specs/disk_io.md Sec 6): T-U (the unit) and T-G (the
 * persistence guarantee G1-G8 against ABSOLUTE expectations, not only against
 * HEAD's code - that is T-DIFF's, test_disk_io_diff.c).
 *
 * THE UNIT UNDER TEST is src/hal/am_disk_io.c, linked as its own object (so
 * mutate_disk_io.sh can link a text-edited copy instead). THE MACHINE IS THE
 * REAL ONE (am_machine_*, R0462's drive harness header): insert and eject are
 * the real drive's, and the pending-track cases build an open write run
 * through the drive exactly as tests/machine/test_disk_drive.c does (the
 * independent generator's 544 words, DSKLEN armed in the write direction), so
 * the decode at an eject or a reset is the drive's own. THE CARD IS A FAKE
 * DEVICE (am_disk_io_card_t): it logs every write (first, count, FNV of the
 * bytes, ok or failed) and load in order, can be made to fail for a sector
 * range or for everything, and keeps three synthetic files so that "the card's
 * copy" is something a test can compare with the medium. The decoder's effect
 * is otherwise PLAYED, by writing the medium's bytes and generation between
 * boundaries (one generation++ per changed sector, as decode_run does,
 * am_drive.c:454-460). No ROM, no ADF: every image here is synthetic.
 *
 * Checks print only on failure; each group prints one line.
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "aminds/am_disk_io.h"
#include "aminds/am_memory.h"

/* ------------------------------------------------------------------ the checks */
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
    if (g_group_fail == 0) { printf("  [PASS] %s\n", name); }
    else                   { printf("  [FAIL] %s: %d check(s) failed\n", name, g_group_fail); }
}

/* ------------------------------------------------------------------ the fake card */
#define NFILES   3
#define SECT     512u
#define NSEC     AM_DISK_IO_SECTORS
#define OPS_MAX  400000u

typedef struct { char kind; uint32_t first, count; uint64_t h; int ok; const uint8_t *bytes; } op_t;
static struct {
    uint8_t  file[NFILES][AM_DISK_MEDIUM_BYTES];   /* the card's three files */
    int      cur;                                  /* the file loaded: the whitelist's file; -1 none */
    op_t     op[OPS_MAX];
    uint32_t nops, nwrites, nloads, nfails;
    int      fail_all;                              /* every write fails */
    int      fail_lo, fail_hi;                      /* a write overlapping [lo, hi] fails; -1 none */
    int      load_fail;                             /* the next load fails (once) */
    uint64_t now;
    uint32_t slow_next;                             /* the next successful write takes 25,000 us */
} card;

static uint64_t fnv(const uint8_t *p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 0x100000001b3ull; }
    return h;
}
static void op_log(char kind, uint32_t first, uint32_t count, uint64_t h, int ok, const uint8_t *b)
{
    if (card.nops < OPS_MAX) {
        op_t *o = &card.op[card.nops];
        o->kind = kind; o->first = first; o->count = count; o->h = h; o->ok = ok; o->bytes = b;
    }
    card.nops++;
}
static int c_write(void *ctx, const uint8_t *bytes, uint32_t first, uint32_t count)
{
    int fail = 0;
    (void)ctx;
    if (card.fail_all) { fail = 1; }
    if (card.fail_lo >= 0 && (int)(first + count) > card.fail_lo && (int)first <= card.fail_hi) { fail = 1; }
    if (card.cur < 0) { fail = 1; }
    op_log('W', first, count, fnv(bytes + (size_t)first * SECT, (size_t)count * SECT), !fail, bytes);
    card.nwrites++;
    if (fail) { card.nfails++; card.now += 9000u; return 5; }
    memcpy(&card.file[card.cur][(size_t)first * SECT], bytes + (size_t)first * SECT, (size_t)count * SECT);
    card.now += 300u + 40u * count + (card.slow_next ? 25000u : 0u);
    card.slow_next = 0u;
    return 0;
}
static int name_idx(const char *n) { return n[0] - 'A'; }
static int c_load(void *ctx, const char *name, uint8_t *dst, uint64_t t)
{
    (void)ctx; (void)t;
    card.nloads++;
    if (card.load_fail) {
        card.load_fail = 0;
        memset(dst, 0, AM_DISK_MEDIUM_BYTES);       /* I-SD11: a refused load leaves the bytes zeroed */
        card.cur = -1;
        op_log('L', 0, 0, 0, 0, dst);
        return 7;
    }
    card.cur = name_idx(name);
    memcpy(dst, card.file[card.cur], AM_DISK_MEDIUM_BYTES);
    op_log('L', 0, 0, fnv(dst, AM_DISK_MEDIUM_BYTES), 1, dst);
    return 0;
}
static uint64_t c_now(void *ctx) { (void)ctx; return card.now; }
static const am_disk_io_card_t k_card_if = { c_write, c_load, c_now, NULL };

static void card_reset(int seeded_for_drive)
{
    int f;
    memset(&card, 0, sizeof card);
    card.cur = -1; card.fail_lo = card.fail_hi = -1;
    for (f = 0; f < NFILES; f++) {
        uint32_t i;
        for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) {
            card.file[f][i] = (uint8_t)(i * 7u + (uint32_t)f * 131u + (i >> 9) * 13u + (i >> 17));
        }
    }
    if (seeded_for_drive) {
        /* file A is R0462's synthetic diskette with the vector's sector zeroed, so that the drive's decode of the
         * independent generator's words CHANGES it (test_disk_drive.c group (d)) */
        seed_medium(&g_medium);
        memcpy(card.file[0], g_medium.bytes, AM_DISK_MEDIUM_BYTES);
        memset(&card.file[0][((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS + AM_VEC_SECTOR) * AM_DRIVE_SECTOR_BYTES], 0, AM_DRIVE_SECTOR_BYTES);
    }
}

/* ------------------------------------------------------------------ the unit and the machine */
static am_disk_io_t g_io;
static const char *k_names[NFILES] = { "A.ADF", "B.ADF", "C.ADF" };
#define VEC_SECTOR ((2u * AM_VEC_CYL + AM_VEC_SIDE) * AM_DRIVE_SECTORS + AM_VEC_SECTOR)   /* 36 */

static void setup(int drive_seeded)
{
    CK(compose(&g_machine, &am_machine_profile_a500_pal), "a PAL machine is composed");
    memset(&g_medium, 0, sizeof g_medium);
    card_reset(drive_seeded);
    memset(&g_io, 0, sizeof g_io);
    am_disk_io_init(&g_io, &g_medium, &k_card_if, 19967u);
    CK(am_disk_io_load(&g_io, "A.ADF", 0u) == 0, "the boot load");
    CK(am_disk_io_insert(&g_io, &g_machine) == AM_OK, "the boot insert");
}
static uint32_t bnd(void)                      /* the disk part of one ks_field: publish, then persist */
{
    g_machine.timing.frame++;
    am_disk_io_publish(&g_io, &g_machine);
    return (uint32_t)am_disk_io_persist(&g_io);
}
static void commit(uint32_t s, uint8_t tag)    /* the decoder's effect: the sector's bytes change, generation++ */
{
    uint32_t k;
    for (k = 0; k < 8; k++) { g_medium.bytes[s * SECT + k] = (uint8_t)(g_medium.bytes[s * SECT + k] ^ (uint8_t)(tag | 1u)); }
    g_medium.generation++;
}
static void commit_run(uint32_t first, uint32_t n, uint8_t tag) { uint32_t s; for (s = first; s < first + n; s++) { commit(s, tag); } }
static int card_is_medium(void) { return card.cur >= 0 && memcmp(card.file[card.cur], g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0; }
static void restore_to_card(uint32_t s)         /* the guest rewrites a sector with what the card holds */
{
    memcpy(&g_medium.bytes[s * SECT], &card.file[card.cur][s * SECT], SECT);
    g_medium.generation++;
}
static int unit_equals_card_image(void)         /* I8 at this instant, every sector */
{
    uint32_t s;
    for (s = 0; s < NSEC; s++) {
        if (g_io.pub_gen[s] == g_io.card_gen[s] && memcmp(&g_io.mirror[s * SECT], &g_io.card_img[s * SECT], SECT) != 0) { return 0; }
    }
    return 1;
}

/* ------------------------------------------------------------------ T-U1 */
static void t_u1(void)
{
    static am_disk_io_t z;
    group_begin();
    compose(&g_machine, &am_machine_profile_a500_pal);
    memset(&z, 0, sizeof z);
    g_machine.timing.frame = 77u;
    am_disk_io_publish(&z, &g_machine);
    CK(z.pub_frame == 77u && z.pub_seq == 0u && z.armed == 0u, "T-U1: publish on a zeroed unit copies only the frame");
    CK(am_disk_io_persist(&z) == 0u, "T-U1: persist on a zeroed unit returns 0 (and calls nothing: its card is NULL)");
    CK(am_disk_io_load(&z, "A.ADF", 0u) == AM_DISK_IO_ERR_NOT_LENT, "T-U1: load on a zeroed unit is NOT_LENT");
    CK(am_disk_io_eject(&z, &g_machine) == AM_OK && z.lent == NULL, "T-U1: eject on a zeroed unit is the machine's (AM_OK on an empty drive), no lend");
    CK(am_disk_io_insert(&z, &g_machine) == AM_ERROR_INVALID_ARGUMENT, "T-U1: insert on a zeroed unit is the machine's refusal of a NULL medium");
    CK(am_disk_io_reinsert(&z, &g_machine) == AM_ERROR_INVALID_ARGUMENT, "T-U1: reinsert likewise");
    CK(g_machine.drive.medium == NULL, "T-U1: nothing was inserted");
    CK(am_disk_io_retry_pending(&z) == 0, "T-U1: retry_pending is 0");
    group_end("T-U1 a zeroed unit is safe in every function (I7)");
}

/* ------------------------------------------------------------------ T-U2 */
static void snapshot_pub(uint8_t *mir, uint32_t *gen, uint32_t *mark, uint8_t *armed, uint32_t *seq)
{
    memcpy(mir, g_io.mirror, AM_DISK_MEDIUM_BYTES);
    memcpy(gen, g_io.pub_gen, sizeof g_io.pub_gen);
    *mark = g_io.pub_mark; *armed = g_io.armed; *seq = g_io.pub_seq;
}
static void t_u2(void)
{
    static uint8_t mir[AM_DISK_MEDIUM_BYTES];
    static uint32_t gen[NSEC];
    uint32_t mark, seq; uint8_t armed;
    static am_disk_medium_t other;
    uint32_t loads;
    group_begin();
    compose(&g_machine, &am_machine_profile_a500_pal);
    memset(&g_medium, 0, sizeof g_medium);
    card_reset(0);
    memset(&g_io, 0, sizeof g_io);
    am_disk_io_init(&g_io, &g_medium, &k_card_if, 19967u);
    CK(g_io.lent == g_medium.bytes, "T-U2: after init the buffer is lent");
    CK(am_disk_io_load(&g_io, "B.ADF", 0u) == 0, "T-U2: the load succeeds");
    CK(memcmp(g_medium.bytes, card.file[1], AM_DISK_MEDIUM_BYTES) == 0, "T-U2: the load wrote the fake image into exactly the lent buffer");
    CK(memcmp(g_io.card_img, g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0, "T-U2: and card_img is the loaded bytes");
    { uint32_t s, z = 1; for (s = 0; s < NSEC; s++) { if (g_io.card_gen[s] != 0u) { z = 0; } } CK(z, "T-U2: card_gen is zero"); }
    CK(am_disk_io_insert(&g_io, &g_machine) == AM_OK, "T-U2: insert");
    CK(g_io.lent == NULL && g_io.armed == 1u && g_io.pub_mark == g_medium.generation, "T-U2: insert clears lent, arms, marks");
    CK(memcmp(g_io.mirror, g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0, "T-U2: insert seeds the mirror");
    { uint32_t s, z = 1; for (s = 0; s < NSEC; s++) { if (g_io.pub_gen[s] != 0u) { z = 0; } } CK(z, "T-U2: pub_gen is zero"); }
    loads = card.nloads;
    memcpy(mir, g_medium.bytes, AM_DISK_MEDIUM_BYTES);
    CK(am_disk_io_load(&g_io, "A.ADF", 0u) == AM_DISK_IO_ERR_NOT_LENT, "T-U2: load while held is NOT_LENT");
    CK(card.nloads == loads && memcmp(mir, g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0, "T-U2: and called nothing and wrote no byte");
    /* eject lends and publishes what the eject decoded */
    commit(100u, 0x11u);
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK && g_io.lent == g_medium.bytes, "T-U2: eject lends the buffer");
    CK(memcmp(g_io.mirror, g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0 && g_io.pub_gen[100] == 1u, "T-U2: and published first (the mirror holds the committed sector)");
    /* reinsert changes nothing published */
    snapshot_pub(mir, gen, &mark, &armed, &seq);
    CK(am_disk_io_reinsert(&g_io, &g_machine) == AM_OK && g_io.lent == NULL, "T-U2: reinsert returns the buffer");
    CK(memcmp(mir, g_io.mirror, AM_DISK_MEDIUM_BYTES) == 0 && memcmp(gen, g_io.pub_gen, sizeof gen) == 0
           && mark == g_io.pub_mark && armed == g_io.armed && seq == g_io.pub_seq, "T-U2: reinsert changed no mirror, pub_gen, pub_mark, armed or pub_seq word (I6)");
    /* a second insert over a held medium is the machine's refusal, nothing changed */
    snapshot_pub(mir, gen, &mark, &armed, &seq);
    CK(am_disk_io_insert(&g_io, &g_machine) != AM_OK, "T-U2: a second insert over a held medium is refused");
    CK(g_io.lent == NULL && memcmp(mir, g_io.mirror, AM_DISK_MEDIUM_BYTES) == 0 && memcmp(gen, g_io.pub_gen, sizeof gen) == 0
           && mark == g_io.pub_mark && armed == g_io.armed && seq == g_io.pub_seq, "T-U2: and nothing else changed");
    (void)other;
    group_end("T-U2 the lend protocol (I1, I6)");
}

/* ------------------------------------------------------------------ T-U3 */
static void t_u3(void)
{
    uint32_t seq, s;
    int others_unchanged = 1;
    group_begin();
    setup(0);
    /* a live byte edit with generation unmoved is NOT noticed */
    g_medium.bytes[7 * SECT + 3] ^= 0x5Au;
    seq = g_io.pub_seq;
    am_disk_io_publish(&g_io, &g_machine);
    CK(g_io.pub_seq == seq && g_io.mirror[7 * SECT + 3] != g_medium.bytes[7 * SECT + 3], "T-U3: generation unmoved: the edit is not noticed (ADR-0059 A2.3 (3))");
    /* the move: the earlier silent edit and the new one are both copied */
    commit(9u, 0x21u);
    am_disk_io_publish(&g_io, &g_machine);
    CK(g_io.pub_seq == seq + 1u && g_io.pub_mark == g_medium.generation, "T-U3: generation moved: pub_seq once, pub_mark updated");
    CK(g_io.pub_gen[7] == 1u && g_io.pub_gen[9] == 1u, "T-U3: pub_gen bumped for exactly the differing sectors");
    for (s = 0; s < NSEC; s++) { if (s != 7u && s != 9u && g_io.pub_gen[s] != 0u) { others_unchanged = 0; } }
    CK(others_unchanged && memcmp(g_io.mirror, g_medium.bytes, AM_DISK_MEDIUM_BYTES) == 0, "T-U3: no other pub_gen, and the mirror equals the medium");
    /* a move with no net change (C2): edit and restore */
    {
        uint8_t keep[8];
        memcpy(keep, &g_medium.bytes[20 * SECT], 8);
        commit(20u, 0x31u);
        memcpy(&g_medium.bytes[20 * SECT], keep, 8); g_medium.generation++;
        seq = g_io.pub_seq;
        am_disk_io_publish(&g_io, &g_machine);
        CK(g_io.pub_seq == seq + 1u, "T-U3: a generation move with no net change bumps pub_seq once all the same (C2)");
        CK(g_io.pub_gen[20] == 0u && g_io.pub_mark == g_medium.generation, "T-U3: and leaves pub_gen alone and updates pub_mark");
    }
    group_end("T-U3 publication");
}

/* ------------------------------------------------------------------ T-U4 */
static void t_u4(void)
{
    uint32_t stop, wo;
    am_disk_io_stats_t st;
    group_begin();
    setup(0);
    wo = card.nops;
    commit_run(5, 3, 0x41u); commit_run(20, 2, 0x42u); commit(1759u, 0x43u);
    stop = bnd();
    CK(card.nwrites == 3u && card.op[wo].first == 5u && card.op[wo].count == 3u && card.op[wo + 1].first == 20u && card.op[wo + 1].count == 2u
           && card.op[wo + 2].first == 1759u && card.op[wo + 2].count == 1u, "T-U4: the runs are written ascending: (5,3) (20,2) (1759,1)");
    CK(card.op[wo].h == fnv(&g_io.mirror[5 * SECT], 3 * SECT) && card.op[wo].bytes == g_io.mirror, "T-U4: from the mirror (the base the card was handed)");
    CK(stop == (300u + 40u * 3u) + (300u + 40u * 2u) + (300u + 40u), "T-U4: the returned stop is the three writes' time");
    CK(g_io.card_gen[5] == g_io.pub_gen[5] && memcmp(&g_io.card_img[5 * SECT], &g_io.mirror[5 * SECT], 3 * SECT) == 0, "T-U4: card_gen and card_img advanced for accepted runs");
    CK(card_is_medium(), "T-U4: the card equals the medium");
    am_disk_io_stats(&g_io, &st);
    CK(st.commits == 1u && st.sectors == 6u && st.failures == 0u && st.first_stop_us == stop && st.last_stop_us == stop && st.max_stop_us == stop && st.long_stops == 0u, "T-U4: the counters");
    CK(bnd() == 0u && card.nwrites == 3u, "T-U4: a second persist writes nothing and returns 0");
    /* a candidate whose bytes equal card_img is settled without a device call and splits a run */
    {
        uint8_t keep[SECT];
        memcpy(keep, &g_medium.bytes[40 * SECT], SECT);
        commit(39u, 0x51u); commit(40u, 0x52u); commit(41u, 0x53u);
        am_disk_io_publish(&g_io, &g_machine);                         /* published, not persisted */
        memcpy(&g_medium.bytes[40 * SECT], keep, SECT); g_medium.generation++;   /* the guest restores what the card holds */
        { uint32_t w = card.nwrites, wo2 = card.nops; g_machine.timing.frame++; am_disk_io_publish(&g_io, &g_machine); (void)am_disk_io_persist(&g_io);
          CK(card.nwrites == w + 2u && card.op[wo2].first == 39u && card.op[wo2].count == 1u && card.op[wo2 + 1].first == 41u && card.op[wo2 + 1].count == 1u,
             "T-U4: the equal-content candidate is settled with no device call, and splits the run: (39,1) (41,1)");
          CK(g_io.card_gen[40] == g_io.pub_gen[40], "T-U4: and its card_gen is settled"); }
    }
    /* a long stop */
    card.slow_next = 1u;
    commit(300u, 0x61u);
    stop = bnd();
    am_disk_io_stats(&g_io, &st);
    CK(stop >= 19967u && st.long_stops == 1u && st.max_stop_us == stop && st.last_stop_us == stop && st.commits == 3u, "T-U4: a stop of one field or more is a long stop and the maximum");
    {   /* a stop exactly at the threshold is long (>=): a one-sector write costs exactly 340 us in the fake card */
        am_disk_io_stats_t b;
        g_io.long_stop_us = 340u;
        commit(310u, 0x62u);
        stop = bnd();
        am_disk_io_stats(&g_io, &b);
        CK(stop == 340u && b.long_stops == st.long_stops + 1u, "T-U4: a stop exactly at the threshold is a long stop (>=)");
    }
    group_end("T-U4 persistence basics");
}

/* ------------------------------------------------------------------ T-U5 */
static void t_u5(void)
{
    static am_disk_medium_t other;
    uint32_t w, f;
    group_begin();
    setup(0);
    commit(3u, 0x71u); (void)bnd();
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "T-U5: eject");
    CK(am_disk_io_persist(&g_io) == 0u, "T-U5: nothing pending at the swap's write-back");
    CK(am_disk_io_load(&g_io, "B.ADF", 0u) == 0, "T-U5: the load succeeds");
    CK(am_machine_disk_insert(&g_machine, &other) == AM_OK, "T-U5: the drive is occupied by a medium put there directly");
    CK(am_disk_io_insert(&g_io, &g_machine) != AM_OK, "T-U5: the unit's insert is refused");
    CK(g_io.lent == g_medium.bytes, "T-U5: the drive is left empty of the unit's diskette and the buffer stays lent");
    w = card.nwrites;
    for (f = 0; f < 120u; f++) { (void)bnd(); }
    CK(card.nwrites == w, "T-U5: no write follows for 120 fields, the cadence included");
    CK(am_machine_disk_eject(&g_machine) == AM_OK, "T-U5: the interloper is removed");
    CK(am_disk_io_load(&g_io, "B.ADF", 0u) == 0, "T-U5: a later complete swap: the load");
    { uint32_t k, z = 1; for (k = 0; k < NSEC; k++) { if (g_io.card_gen[k] != 0u) { z = 0; } } CK(z, "T-U5: after the load card_gen is zero again (I3), after commits had advanced it"); }
    CK(am_disk_io_insert(&g_io, &g_machine) == AM_OK, "T-U5: and the insert");
    { uint32_t k, z = 1; for (k = 0; k < NSEC; k++) { if (g_io.pub_gen[k] != 0u) { z = 0; } } CK(z, "T-U5: after the insert pub_gen is zero again (I3), after commits had advanced it"); }
    commit(9u, 0x72u); w = card.nops;
    (void)bnd();
    CK(card.nops == w + 1u && card.op[w].kind == 'W' && card.op[w].first == 9u && card.op[w].count == 1u, "T-U5: re-seeded: writes only what changed after it");
    group_end("T-U5 the reseed (I3)");
}

/* ------------------------------------------------------------------ T-U6, T-U7 */
static void t_u6(void)
{
    uint32_t w;
    group_begin();
    setup(0);
    commit(10u, 0x81u);
    am_disk_io_publish(&g_io, &g_machine);
    g_medium.bytes[11 * SECT + 5] ^= 0xFFu;                  /* generation unmoved */
    w = card.nops;
    g_machine.timing.frame++; (void)am_disk_io_persist(&g_io);
    CK(card.nops == w + 1u && card.op[w].first == 10u && card.op[w].count == 1u && card.op[w].bytes == g_io.mirror, "T-U6: persist hands the card the mirror's base and writes sector 10 only");
    CK(card.op[w].h == fnv(&g_io.mirror[10 * SECT], SECT) && memcmp(&card.file[0][11 * SECT], &g_io.mirror[11 * SECT], SECT) == 0, "T-U6: the published content, not the live bytes");
    g_medium.generation++;
    w = card.nops;
    (void)bnd();
    CK(card.nops == w + 1u && card.op[w].first == 11u, "T-U6: after generation moves the next publish updates the mirror and the card gets sector 11");
    group_end("T-U6 mirror isolation (I5)");
}
static void t_u7(void)
{
    static uint8_t mir[AM_DISK_MEDIUM_BYTES];
    static uint32_t gen[NSEC];
    uint32_t mark, seq; uint8_t armed;
    group_begin();
    setup(0);
    commit(50u, 0x91u);
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "T-U7: eject");
    snapshot_pub(mir, gen, &mark, &armed, &seq);
    memset(g_medium.bytes, 0xC3, AM_DISK_MEDIUM_BYTES);          /* a load's effect on the lent buffer */
    g_medium.generation += 5u;
    g_machine.timing.frame = 4242u;
    am_disk_io_publish(&g_io, &g_machine);
    CK(memcmp(mir, g_io.mirror, AM_DISK_MEDIUM_BYTES) == 0 && memcmp(gen, g_io.pub_gen, sizeof gen) == 0 && seq == g_io.pub_seq && mark == g_io.pub_mark,
       "T-U7: while lent, publish leaves the mirror, pub_gen, pub_seq and pub_mark constant");
    CK(g_io.pub_frame == 4242u, "T-U7: and copies the frame");
    group_end("T-U7 lent isolation (I2)");
}

/* ------------------------------------------------------------------ T-U8 */
static void t_u8(void)
{
    group_begin();
    CK(sizeof(am_disk_io_t) <= 2u * AM_DISK_MEDIUM_BYTES + 2u * AM_DISK_IO_SECTORS * 4u + 256u, "T-U8: sizeof (am_disk_io_t) is at most 2 x 901,120 + 2 x 1,760 x 4 + 256");
    CK(AM_DISK_IO_SECTORS == 1760u && AM_DISK_IO_SECTOR_BYTES * AM_DISK_IO_SECTORS == AM_DISK_MEDIUM_BYTES, "T-U8: 1,760 sectors of 512 bytes are the medium");
    group_end("T-U8 sizes");
}

/* ------------------------------------------------------------------ T-U10 */
static void t_u10(void)
{
    static am_disk_io_t z;
    group_begin();
    compose(&g_machine, &am_machine_profile_a500_pal);
    memset(&z, 0, sizeof z);
    g_machine.timing.frame = 31u; am_disk_io_publish(&z, &g_machine);
    CK(z.pub_frame == 31u, "T-U10: a zeroed unit");
    setup(0);
    g_machine.timing.frame = 123u; am_disk_io_publish(&g_io, &g_machine);
    CK(g_io.pub_frame == 123u, "T-U10: an armed held diskette");
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "T-U10: eject");
    g_machine.timing.frame = 124u; am_disk_io_publish(&g_io, &g_machine);
    CK(g_io.pub_frame == 124u, "T-U10: a lent buffer");
    g_machine.timing.frame = 200u; (void)am_disk_io_eject(&g_io, &g_machine);
    CK(g_io.pub_frame == 200u, "T-U10: after eject on an empty drive (the eject's step)");
    g_machine.timing.frame = 0u; am_disk_io_publish(&g_io, &g_machine);
    CK(g_io.pub_frame == 0u, "T-U10: after a timing.frame rewind to 0 (as /KBRST's reset does) the next publish makes pub_frame 0");
    /* persist takes the cadence from pub_frame alone: with a failed run pending, changing the machine's frame without a publish has no effect */
    setup(0);
    card.fail_all = 1; commit(8u, 0xA1u); g_machine.timing.frame = 1u; am_disk_io_publish(&g_io, &g_machine); (void)am_disk_io_persist(&g_io);
    CK(g_io.retry == 1u, "T-U10: a failed run is pending");
    { uint32_t w = card.nwrites;
      g_machine.timing.frame = 50u;                      /* the machine's frame is a multiple, but nothing is published */
      (void)am_disk_io_persist(&g_io);
      CK(card.nwrites == w, "T-U10: persist ignores the machine's frame");
      g_machine.timing.frame = 51u; am_disk_io_publish(&g_io, &g_machine);
      g_io.pub_frame = 50u; (void)am_disk_io_persist(&g_io);
      CK(card.nwrites == w + 1u, "T-U10: and keys on pub_frame alone"); }
    group_end("T-U10 the published frame");
}

/* ------------------------------------------------------------------ T-U9 */
static uint64_t rs;
static uint32_t rnd(void) { rs = rs * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(rs >> 33); }
static void t_u9(void)
{
    uint32_t seed, i, bad = 0u, boundaries = 0u;
    group_begin();
    for (seed = 1; seed <= 12u; seed++) {
        int window = 0;                        /* between a successful load and its insert */
        setup(0);
        rs = 0x9E3779B97F4A7C15ULL * seed;
        for (i = 0; i < 700u; i++) {
            uint32_t r = rnd() % 100u;
            if (g_machine.drive.medium == NULL) { r = 80u + r % 20u; }       /* a swap in progress is finished first */
            if (r < 28u)      { commit(rnd() % NSEC, (uint8_t)rnd()); }
            else if (r < 38u) { uint32_t s = rnd() % 64u; restore_to_card(s); }                      /* the guest restores the card's content */
            else if (r < 44u) { uint32_t s = rnd() % 64u; uint8_t keep[8]; memcpy(keep, &g_medium.bytes[s * SECT], 8); commit(s, 0x33u); memcpy(&g_medium.bytes[s * SECT], keep, 8); g_medium.generation++; }
            else if (r < 52u) { card.fail_all = 1; }
            else if (r < 60u) { card.fail_all = 0; }
            else if (r < 80u) {
                uint32_t nw = card.nops, k;
                static uint8_t before[AM_DISK_MEDIUM_BYTES];
                memcpy(before, g_io.card_img, AM_DISK_MEDIUM_BYTES);
                (void)bnd(); boundaries++;
                if (!unit_equals_card_image()) { bad++; }
                for (k = nw; k < card.nops && k < OPS_MAX; k++) {
                    const op_t *o = &card.op[k];
                    if (o->kind != 'W') { continue; }
                    if (o->ok && memcmp(&g_io.card_img[o->first * SECT], &g_io.mirror[o->first * SECT], (size_t)o->count * SECT) != 0) { bad++; }
                    if (!o->ok && memcmp(&g_io.card_img[o->first * SECT], &before[o->first * SECT], (size_t)o->count * SECT) != 0) { bad++; }
                }
            } else {                                                                                       /* a swap, as the driver sequences it */
                const char *to = k_names[1 + (int)(rnd() % 2u)];
                if (g_machine.drive.medium != NULL) { (void)am_disk_io_eject(&g_io, &g_machine); window = 0; }
                (void)am_disk_io_persist(&g_io);
                if (am_disk_io_retry_pending(&g_io)) { (void)am_disk_io_reinsert(&g_io, &g_machine); }
                else {
                    if ((rnd() % 5u) == 0u) { card.load_fail = 1; }
                    if (am_disk_io_load(&g_io, to, 0u) == 0) {
                        window = 1;
                        if (memcmp(g_io.card_img, g_medium.bytes, AM_DISK_MEDIUM_BYTES) != 0) { bad++; }      /* after a load card_img is the lent buffer */
                        if (am_disk_io_insert(&g_io, &g_machine) == AM_OK) { window = 0; }
                    }
                }
            }
            if (!window && g_machine.drive.medium != NULL && !unit_equals_card_image()) { bad++; }
        }
    }
    CK(bad == 0u && boundaries > 1000u, "T-U9: I8 at every boundary of 12 random schedules, and card_img is the card's content after a load, the mirror after an accepted write, unchanged after a refused one");
    group_end("T-U9 the card's image (I8, C1)");
}

/* ------------------------------------------------------------------ the pending track, through the drive */
static void open_track_run(void)        /* test_disk_drive.c group (d): the independent generator's 544 words, transferred; the run is still open */
{
    unsigned i;
    seek(&g_machine, AM_VEC_CYL, AM_VEC_SIDE);
    for (i = 0u; i < AM_VEC_SECTOR_WORDS; i++) {
        (void)am_memory_storage_write16(&g_machine.memory, READ_BUFFER + (uint32_t)i * 2u, am_vec_sector_words[i]);
    }
    arm_dma(&g_machine, READ_BUFFER, AM_VEC_SECTOR_WORDS, 1);
    seed_rotation(&g_machine, 100u);
    CK(run_until_dskblk(&g_machine, (uint64_t)(AM_VEC_SECTOR_WORDS + 16u) * AM_DRIVE_WORD_CCK) != 0u, "the write transfer completes");
    CK(g_machine.drive.trk_dirty == 1u, "a pending track is in the drive's buffer, its run still open");
}

/* ------------------------------------------------------------------ T-G */
static void t_g1(void)
{
    uint32_t f, w;
    group_begin();
    setup(1);
    open_track_run();
    w = card.nops;
    for (f = 0; f < 200u; f++) { (void)bnd(); }
    CK(card.nops == w, "G1: 200 field boundaries with a track still open in the drive write nothing");
    CK(am_machine_reset(&g_machine) == AM_OK && g_machine.drive.trk_dirty == 0u, "G1: am_machine_reset ends the run and decodes it");
    (void)bnd();
    CK(card.nops == w + 1u && card.op[w].first == VEC_SECTOR && card.op[w].count == 1u, "G1: the next boundary writes exactly the decoded sector");
    CK(card_is_medium(), "G1: and the card equals the medium");
    /* a track still open when the schedule stops is not on the card */
    setup(1);
    open_track_run();
    for (f = 0; f < 30u; f++) { (void)bnd(); }
    CK(memcmp(&card.file[0][VEC_SECTOR * SECT], &g_io.card_img[VEC_SECTOR * SECT], SECT) == 0 && card.file[0][VEC_SECTOR * SECT + 1] == 0u, "G1: a track still open at the stop is not on the card (the stated limit)");
    group_end("T-G1 the commit point");
}
static void t_g2(void)
{
    uint32_t i, ok = 1u;
    group_begin();
    setup(0);
    rs = 0x1234567ULL;
    for (i = 0; i < 400u; i++) {
        uint32_t before = card.nwrites;
        int committed = (rnd() % 3u) == 0u;
        if (committed) { commit(rnd() % NSEC, (uint8_t)rnd()); }
        (void)bnd();
        if (!card_is_medium()) { ok = 0u; }
        if (committed && card.nwrites == before) { ok = 0u; }
        if (!committed && card.nwrites != before) { ok = 0u; }
    }
    CK(ok, "G2: over 400 fields with a healthy card, after every boundary the card equals the medium and each commit's write is in its own field's boundary");
    group_end("T-G2 within a field");
}
static void t_g3(void)
{
    uint32_t w, f;
    am_disk_io_stats_t st;
    group_begin();
    setup(0);
    g_machine.timing.frame = 1u;
    card.fail_all = 1;
    commit(30u, 0xB1u);
    (void)bnd();                                             /* frame 2 */
    am_disk_io_stats(&g_io, &st);
    CK(st.failures == 1u && g_io.retry == 1u && g_io.card_gen[30] != g_io.pub_gen[30], "G3: a commit with the card failing: failures 1, retry 1, the sector pending");
    w = card.nwrites;
    for (f = 3; f < 50u; f++) { (void)bnd(); }
    CK(card.nwrites == w, "G3: no card.write at any field whose published frame is not a multiple of 50 (call count asserted)");
    (void)bnd();                                             /* frame 50 */
    am_disk_io_stats(&g_io, &st);
    CK(card.nwrites == w + 1u && st.failures == 2u, "G3: at the multiple the write is attempted (failures +1 while the card still fails)");
    for (f = 51; f < 100u; f++) { (void)bnd(); }
    CK(card.nwrites == w + 1u, "G3: and not between");
    (void)bnd();                                             /* frame 100 */
    CK(card.nwrites == w + 2u, "G3: the next multiple again");
    /* a rewind of the machine's frame count moves the multiples with it */
    g_machine.timing.frame = 0u;
    w = card.nwrites;
    for (f = 0; f < 49u; f++) { (void)bnd(); }              /* frames 1..49 */
    CK(card.nwrites == w, "G3: after /KBRST's rewind the multiples move with the machine's count (no attempt at the old phase)");
    (void)bnd();                                             /* frame 50 again */
    CK(card.nwrites == w + 1u, "G3: and the attempt is at the new multiple");
    card.fail_all = 0;
    (void)bnd(); CK(card.nwrites == w + 1u, "G3: healed, but not yet at a multiple: nothing");
    for (f = 0; f < 49u; f++) { (void)bnd(); }              /* up to frame 100 */
    CK(card.nwrites == w + 2u && g_io.retry == 0u && card_is_medium(), "G3: the next multiple writes, retry clears, the card equals the medium");
    /* C2: a generation move with no net change at a non-multiple field IS a scan */
    card.fail_all = 1;
    commit(31u, 0xB2u); (void)bnd();                         /* a failing commit boundary */
    {
        uint8_t keep[8]; uint32_t before = card.nwrites; am_disk_io_stats_t a, b;
        am_disk_io_stats(&g_io, &a);
        memcpy(keep, &g_medium.bytes[400 * SECT], 8);
        commit(400u, 0xB3u); memcpy(&g_medium.bytes[400 * SECT], keep, 8); g_medium.generation++;
        /* make sure the field is not a multiple of 50 */
        if ((g_machine.timing.frame + 1u) % 50u == 0u) { g_machine.timing.frame++; }
        (void)bnd();
        am_disk_io_stats(&g_io, &b);
        CK(card.nwrites == before + 1u && b.failures == a.failures + 1u, "G3 (C2): a generation move with no net change at a non-multiple field attempts the pending run again (failures +1 while the card still fails)");
        card.fail_all = 0;
        for (f = 0; f < 50u; f++) { (void)bnd(); }
        CK(card_is_medium() && g_io.retry == 0u, "G3 (C2): and with the card healed the run is written");
    }
    group_end("T-G3 a failure is retried, not forgotten");
}
static void t_g4(void)
{
    uint32_t w;
    group_begin();
    /* (i) a pending track at the swap's eject is decoded, published and written BEFORE the load */
    setup(1);
    open_track_run();
    w = card.nops;
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "G4 (i): eject");
    CK(g_machine.drive.trk_dirty == 0u && memcmp(&g_medium.bytes[VEC_SECTOR * SECT], &g_io.mirror[VEC_SECTOR * SECT], SECT) == 0 && g_io.mirror[VEC_SECTOR * SECT + 1] != 0u, "G4 (i): the eject decoded the pending track and the unit published it before lending");
    (void)am_disk_io_persist(&g_io);
    CK(am_disk_io_retry_pending(&g_io) == 0, "G4 (i): nothing outstanding");
    CK(am_disk_io_load(&g_io, "B.ADF", 0u) == 0 && am_disk_io_insert(&g_io, &g_machine) == AM_OK, "G4 (i): the load and the insert");
    CK(card.op[w].kind == 'W' && card.op[w].first == VEC_SECTOR && card.op[w].count == 1u && card.op[w + 1].kind == 'L', "G4 (i): device-call order: the write precedes the load");
    CK(card.file[0][VEC_SECTOR * SECT + 1] != 0u, "G4 (i): the decoded sector is on the card's file A");
    /* (ii) with the card failing: the refusal sequence leaves the diskette in, bytes as at the eject, mirror untouched, sectors still pending */
    setup(0);
    commit(60u, 0xC1u);
    card.fail_all = 1;
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "G4 (ii): eject");
    (void)am_disk_io_persist(&g_io);
    CK(am_disk_io_retry_pending(&g_io) == 1, "G4 (ii): retry_pending is 1 after the swap's persist");
    {
        static uint8_t mir[AM_DISK_MEDIUM_BYTES], bytes[AM_DISK_MEDIUM_BYTES];
        memcpy(mir, g_io.mirror, sizeof mir); memcpy(bytes, g_medium.bytes, sizeof bytes);
        CK(am_disk_io_reinsert(&g_io, &g_machine) == AM_OK && g_machine.drive.medium == &g_medium, "G4 (ii): reinsert leaves drive.medium == the medium");
        CK(memcmp(bytes, g_medium.bytes, sizeof bytes) == 0 && memcmp(mir, g_io.mirror, sizeof mir) == 0 && g_io.card_gen[60] != g_io.pub_gen[60], "G4 (ii): the bytes equal their value at the eject, the mirror is untouched, the sectors still pending");
    }
    card.fail_all = 0;
    { uint32_t f; for (f = 0; f < 50u; f++) { (void)bnd(); } }
    CK(card_is_medium() && g_io.retry == 0u, "G4 (ii): a healed cadence field writes them");
    w = card.nops;
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "G4 (ii): a following swap: eject");
    (void)am_disk_io_persist(&g_io);
    CK(am_disk_io_retry_pending(&g_io) == 0 && am_disk_io_load(&g_io, "C.ADF", 0u) == 0, "G4 (ii): it proceeds");
    CK(card.op[card.nops - 1].kind == 'L', "G4 (ii): with its write (if any) ordered before its load");
    group_end("T-G4 a swap never loses a committed sector");
}
static void t_g5(void)
{
    uint32_t seq, w;
    group_begin();
    setup(0);
    /* a rewrite of identical content moves no generation and costs nothing */
    { uint8_t same[SECT]; memcpy(same, &g_medium.bytes[70 * SECT], SECT); memcpy(&g_medium.bytes[70 * SECT], same, SECT); }   /* the same bytes written again */
    seq = g_io.pub_seq; w = card.nops;
    (void)bnd();
    CK(g_io.pub_seq == seq && card.nops == w, "G5: identical content: no publication, no write");
    /* an edit and its restoration inside one window */
    {
        uint8_t keep[8]; uint32_t mark;
        memcpy(keep, &g_medium.bytes[71 * SECT], 8);
        commit(71u, 0xD1u); memcpy(&g_medium.bytes[71 * SECT], keep, 8); g_medium.generation++;
        mark = g_io.pub_mark;
        (void)bnd();
        CK(g_io.pub_gen[71] == 0u && card.nops == w && g_io.pub_seq == seq + 1u && g_io.pub_mark == mark + 2u, "G5: an edit and its restoration inside one window: generation moved twice, nothing published (the mirror and pub_gen unchanged), no write, pub_seq moves once, pub_mark advances");
    }
    /* (C1): a sector whose write failed and which the guest then restores to what the card holds is settled without a write */
    card.fail_all = 1;
    commit(72u, 0xD2u); (void)bnd();
    CK(g_io.retry == 1u, "G5 (C1): the write failed");
    restore_to_card(72u);
    w = card.nwrites;
    (void)bnd();
    CK(card.nwrites == w, "G5 (C1): the restored sector is settled with no device call");
    CK(g_io.retry == 0u && g_io.card_gen[72] == g_io.pub_gen[72], "G5 (C1): retry clears (nothing else failed) and the sector is settled");
    CK(am_disk_io_eject(&g_io, &g_machine) == AM_OK, "G5 (C1): a swap requested while the card still fails: eject");
    (void)am_disk_io_persist(&g_io);
    CK(am_disk_io_retry_pending(&g_io) == 0, "G5 (C1): the swap proceeds (nothing outstanding)");
    group_end("T-G5 only changed sectors are written");
}
static void t_g7(void)
{
    uint32_t w;
    group_begin();
    setup(0);
    commit(5, 0xE1u); commit(6, 0xE2u); commit(7, 0xE3u); commit(20, 0xE4u); commit(21, 0xE5u); commit(1759, 0xE6u);
    w = card.nops;
    (void)bnd();
    CK(card.nops == w + 3u && card.op[w].first == 5u && card.op[w].count == 3u && card.op[w + 1].first == 20u && card.op[w + 1].count == 2u
           && card.op[w + 2].first == 1759u && card.op[w + 2].count == 1u, "G7: {5,6,7,20,21,1759} in one window: (5,3) (20,2) (1759,1), ascending");
    /* two commits of one sector between boundaries: one write with the later content */
    commit(90, 0xE7u); commit(90, 0xE8u); w = card.nops;
    (void)bnd();
    CK(card.nops == w + 1u && card.op[w].first == 90u && card.op[w].h == fnv(&g_medium.bytes[90 * SECT], SECT), "G7: two commits of one sector between boundaries: one write with the later content");
    /* commits at F and F+1 produce writes at F then F+1 in that order */
    commit(95, 0xE9u); w = card.nops; (void)bnd();
    commit(96, 0xEAu); (void)bnd();
    CK(card.nops == w + 2u && card.op[w].first == 95u && card.op[w + 1].first == 96u, "G7: commits at F and F+1: writes at F then F+1, in order");
    group_end("T-G7 order and content");
}
static void t_g8(void)
{
    uint32_t f, w, fails;
    am_disk_io_stats_t st;
    group_begin();
    setup(0);
    commit(100, 0xF1u);
    (void)bnd();
    /* a commit after the last boundary before the schedule stops is not on the card */
    commit(101, 0xF2u);
    CK(!card_is_medium() && memcmp(&card.file[0][101 * SECT], &g_medium.bytes[101 * SECT], SECT) != 0, "G8: a commit after the last boundary is not on the card (the stated limit)");
    /* a card that never recovers */
    setup(0);
    card.fail_all = 1;
    commit(110, 0xF3u);
    (void)bnd();
    w = card.nwrites;
    for (f = 0; f < 500u; f++) { (void)bnd(); }
    am_disk_io_stats(&g_io, &st);
    fails = st.failures;
    CK(g_io.retry == 1u, "G8: with a card that never recovers, 500 fields later retry is 1");
    CK(card.nwrites - w == 10u || card.nwrites - w == 9u, "G8: and no device write occurred other than at the cadence multiples (about one a second)");
    CK(fails == 1u + (card.nwrites - w), "G8: the failures counter has grown only at those");
    group_end("T-G8 what is not guaranteed");
}

int main(void)
{
    printf("=== R0525 am_disk_io: T-U and T-G ===\n");
    t_u1(); t_u2(); t_u3(); t_u4(); t_u5(); t_u6(); t_u7(); t_u8(); t_u10(); t_u9();
    t_g1(); t_g2(); t_g3(); t_g4(); t_g5(); t_g7(); t_g8();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) { printf("  [PASS] R0525 am_disk_io (T-U, T-G): all %d checks\n", g_checks); return 0; }
    printf("  [FAIL] R0525 am_disk_io (T-U, T-G): %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
