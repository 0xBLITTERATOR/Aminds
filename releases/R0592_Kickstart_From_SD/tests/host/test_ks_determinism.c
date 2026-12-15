/*
 * test_ks_determinism.c - R0592 AT-3 (ADR-0097 D5, KS-7.1, KS-10.2; spec AT-3): THE MACHINE'S STATE IS A FUNCTION OF THE ROM'S BYTES, NOT OF WHERE THEY CAME FROM.
 * The host machine is run for the same N fields of Workbench 1.3 TWICE - (a) the ROM read from its path; (b) the ROM read from a FAT32 image through
 * the board's own reader (am_storage_read_rom) and loaded with am_memory_load_rom - and the two runs' barrier hashes (one per line, the Oracle's fold,
 * the r0571_life method) are equal, line by line. The sha256 of what the reader returned equals the pinned entry of the known list.
 * The ROM and the ADF are read in place; the ROM goes only into a scratch FAT image under TMPDIR, deleted at exit.
 * Usage: test_ks_determinism ROM ADF FIELDS SCRIPT SCRATCHDIR
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "am_storage_rpi4.h"
#include "am_sha256.h"
#include "am_kickstart_rom.h"
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"

#define MAXH 400000u
static am_machine_t m;
static am_line_t line;
static am_disk_medium_t med;
static uint8_t rom_path[262144], rom_card[262144];
static uint64_t ha[MAXH], hb[MAXH];
static uint64_t *cur_h;
static uint32_t cur_n;
static int g_fail, g_checks;
static void check(int c, const char *w) { g_checks++; if (!c) { g_fail++; printf("  [FAIL] %s\n", w); } }

static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    (void)ctx; (void)frame; (void)vpos; (void)line_index;
    if (cur_n < MAXH) cur_h[cur_n] = hash;
    cur_n++;
}

static int load(const char *p, uint8_t *b, size_t n) { FILE *f = fopen(p, "rb"); size_t g; uint8_t x; if (!f) return 0; g = fread(b, 1, n, f); if (fread(&x, 1, 1, f) != 0) g = 0; fclose(f); return g == n; }

static int run(const uint8_t *rom, uint32_t fields, uint64_t *out, uint32_t *n)
{
    int pending = 0;
    memset(&m, 0, sizeof m);
    if (am_machine_init(&m) != AM_OK || am_memory_load_rom(&m.memory, rom, 262144u) != AM_OK) return 0;
    memset(&line, 0, sizeof line);
    line.on_barrier = on_barrier;
    cur_h = out; cur_n = 0u;
    if (am_line_attach(&m, &line) != AM_OK || am_machine_reset(&m) != AM_OK || am_machine_disk_insert(&m, &med) != AM_OK) return 0;
    while (m.bus.fields_closed < fields) {
        if (pending && am_machine_line_barriers(&m, &line) != AM_OK) return 0;
        if (am_machine_line_advance(&m, &line) != AM_OK) return 0;
        pending = 1;
    }
    if (am_machine_line_barriers(&m, &line) != AM_OK) return 0;
    (void)am_line_detach(&m, &line);
    *n = cur_n;
    return 1;
}

/* the block device: a file */
static FILE *g_img;
static int bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    (void)dev;
    if (fseeko(g_img, (off_t)lba * 512, SEEK_SET) != 0) return 8;
    return fread(buf, 1u, (size_t)count * 512u, g_img) == (size_t)count * 512u ? 0 : 9;
}
static int bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count) { (void)dev; (void)lba; (void)buf; (void)count; return 5; }
static void pr(void *c, const char *l) { (void)c; (void)l; }
static uint64_t now(void *c) { (void)c; return 0; }

int main(int argc, char **argv)
{
    uint32_t fields, na = 0, nb = 0, i, len = 0;
    char cmd[3000], p[2000];
    FILE *f;
    am_sha256_t sh;
    uint8_t d[32];
    am_storage_blockdev_t bd = { bd_read, bd_write, NULL, NULL };
    am_storage_env_t env = { pr, now, NULL };

    if (argc < 6) { fprintf(stderr, "usage: %s ROM ADF FIELDS SCRIPT SCRATCHDIR\n", argv[0]); return 2; }
    fields = (uint32_t)strtoul(argv[3], 0, 10);
    printf("=== R0592 AT-3: the machine on the ROM from the path and on the ROM from the card's reader, %u fields of Workbench 1.3 ===\n", (unsigned)fields);
    if (!load(argv[1], rom_path, sizeof rom_path)) { printf("  [FAIL] the ROM at %s is required and could not be read (a missing ROM is a FAIL, not a skip)\n", argv[1]); return 2; }
    if (!load(argv[2], med.bytes, sizeof med.bytes)) { printf("  [FAIL] the Workbench 1.3 ADF at %s could not be read\n", argv[2]); return 2; }
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", argv[5]);
    if (system(cmd) != 0) return 2;
    snprintf(p, sizeof p, "%s/rom.bin", argv[5]);
    f = fopen(p, "wb"); if (f == NULL || fwrite(rom_path, 1, sizeof rom_path, f) != sizeof rom_path) return 2; fclose(f);
    snprintf(cmd, sizeof cmd, "'%s' '%s' only-ok", argv[4], argv[5]);
    if (system(cmd) != 0) { printf("  [FAIL] make_ks_images.sh only-ok\n"); (void)unlink(p); return 2; }
    snprintf(p, sizeof p, "%s/k_ok.img", argv[5]);
    g_img = fopen(p, "rb");
    if (g_img == NULL) return 2;
    check(am_storage_read_rom(&bd, &env, rom_card, sizeof rom_card, sizeof rom_card, &len) == AM_STORAGE_OK && len == 262144u, "the reader returns the ROM from the card image");
    fclose(g_img);
    /* scratch cleanup, by name */
    { static const char *const n[] = { "k_ok.img", "k_ok.img.chain", "mtoolsrc_k_ok.img", "rom.bin" }; unsigned j;
      for (j = 0; j < 4; j++) { snprintf(p, sizeof p, "%s/%s", argv[5], n[j]); (void)unlink(p); } (void)rmdir(argv[5]); }
    am_sha256_init(&sh); am_sha256_update(&sh, rom_card, len); am_sha256_final(&sh, d);
    check(am_ksrom_check(len, d, NULL) == AM_KSROM_OK && memcmp(d, am_ksrom_entry_digest(0), 32) == 0, "the sha256 of what the reader returned equals the pinned entry of the known list");
    check(memcmp(rom_card, rom_path, sizeof rom_card) == 0, "the reader's bytes equal the path's bytes");
    check(run(rom_path, fields, ha, &na), "run (a): the ROM from the path");
    check(run(rom_card, fields, hb, &nb), "run (b): the ROM from the card's reader");
    check(na == nb && na > 0u && na <= MAXH, "both runs closed the same non-zero number of barriers");
    for (i = 0; i < na && i < nb && i < MAXH; i++) if (ha[i] != hb[i]) break;
    check(i == na && na == nb, "every barrier hash of the two runs is equal (the Oracle's fold)");
    printf("  [INFO] %u barriers per run; first %016llx last %016llx\n", (unsigned)na, (unsigned long long)ha[0], (unsigned long long)ha[na ? na - 1 : 0]);
    printf("=== %d checks, %d failures ===\n", g_checks, g_fail);
    printf(g_fail == 0 ? "  [PASS] R0592 AT-3: the machine does not know where the ROM came from\n" : "  [FAIL] R0592 AT-3\n");
    return g_fail ? 1 : 0;
}
