/*
 * test_ks_rom_step.c - R0592 AT-4 (ADR-0097 D6, KS-8, KS-9; spec KS-13 AT-4; his standing rule 2026-11-25 "every foreseen failure is injected on the PC and shown
 * distinguishable"): THE BOARD'S OWN TEXT of ks_card_stop and ks_rom_step, extracted from src/hal/rpi4/main.c (extract_ks_rom_driver.sh, KS_INC), compiled against
 * recording stubs, and driven through the five refusals and the OK path:
 *   - the six outcomes are distinguishable: the first token after "[KSROM] " is `ok`, `REFUSED card`, `REFUSED absent`, `REFUSED size=`, `REFUSED unknown`,
 *     `REFUSED read` - pairwise different, none a prefix of another; the five screens differ in their headline and are the messages of am_kickstart_rom;
 *   - OK: no refusal token, no STOPPED line, no stop_screen call, the ROM handed on once; a refusal: one stop_screen call, the UART drained AFTER its last
 *     line (and after the screen), guest_set_kickstart_rom NEVER called, the drives.txt read never made;
 *   - the card stop: a failed SD initialisation returns 0 (the CARD refusal's input), a good one returns 1 and sets g_xd_sd_ok.
 * The ROM (for the OK and UNKNOWN cases, whose bytes the stub reader supplies) is read in place from argv[1]; no ROM byte is printed or written.
 * Exit 0 iff every check holds. check_ks_rom_step.sh runs it on the real text and on its mutants (each must FAIL).
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include "am_sd_rpi4.h"
#include "am_fb_rpi4.h"
#include "am_storage_rpi4.h"
#include "am_sha256.h"
#include "am_kickstart_rom.h"

#define AM_KS_MBOX_CLOCK_EMMC2 0x0000000Cu
#define AM_KS_MBOX_POWER_SD    0x00000000u

/* ---- the recording ---- */
static char g_out[1 << 16];
static size_t g_on;
static unsigned g_flushes, g_screens, g_setroms, g_readcfg;
static size_t g_flush_pos, g_screen_pos;
static char g_scr_line0[64];
static unsigned g_scr_n;
static char g_scr_lines[16][64];
static uint8_t g_scr_acc[16];
static void emit(const char *s) { size_t n = strlen(s); if (g_on + n < sizeof g_out) { memcpy(g_out + g_on, s, n); g_on += n; g_out[g_on] = '\0'; } }
static void rec_reset(void) { g_on = 0; g_out[0] = '\0'; g_flushes = g_screens = g_setroms = g_readcfg = 0; g_flush_pos = g_screen_pos = 0; g_scr_n = 0; g_scr_line0[0] = '\0'; }

void uart0_puts(const char *s) { emit(s); }
void uart0_putc(char c) { char b[2] = { c, 0 }; emit(b); }
void uart0_tx_flush(void) { g_flushes++; g_flush_pos = g_on; emit("<<FLUSH>>"); }
static void put_dec(uint64_t v) { char b[32]; snprintf(b, sizeof b, "%llu", (unsigned long long)v); emit(b); }
static void put_hex32(uint32_t v) { char b[16]; snprintf(b, sizeof b, "%08x", (unsigned)v); emit(b); }
static void ks_line(const char *t) { emit(AM_STORAGE_LINE_PREFIX); emit(t); }
static void ks_put_query(int ok, uint32_t v) { if (ok) put_dec(v); else emit("failed"); }
static uint64_t g_now;
static uint64_t ks_now_us(void *ctx) { (void)ctx; g_now += 100; return g_now; }

/* ---- the board's objects the text uses ---- */
static am_sd_rpi4_t g_sd;
static am_fb_rpi4_t g_fb;
static const am_storage_blockdev_t g_ks_bd = { NULL, NULL, NULL, NULL };
static const am_storage_env_t g_ks_env = { NULL, NULL, NULL };

int am_fb_rpi4_query_firmware_revision(uint32_t *o) { *o = 1; return 1; }
int am_fb_rpi4_query_clock_rate(uint32_t id, uint32_t *o) { (void)id; *o = 200000000u; return 1; }
int am_fb_rpi4_query_clock_rate_measured(uint32_t id, uint32_t *o) { (void)id; *o = 200000000u; return 1; }
int am_fb_rpi4_query_power_state(uint32_t id, uint32_t *o) { (void)id; *o = 3; return 1; }
void am_sd_rpi4_read_as_found(uint32_t out[AM_SD_RPI4_AS_FOUND_WORDS]) { memset(out, 0, AM_SD_RPI4_AS_FOUND_WORDS * 4u); }
static int g_init_rc;
int am_sd_rpi4_init(am_sd_rpi4_t *sd) { (void)sd; return g_init_rc; }
const char *am_sd_rpi4_error_name(int code) { return code == 0 ? "ok" : "timeout"; }

/* the unit's names (a few are enough: the token text only spells them) */
const char *am_storage_error_name(int c)
{
    switch (c) {
    case AM_STORAGE_ERR_MOUNT: return "mount";
    case AM_STORAGE_ERR_NOT_FAT32: return "not-fat32";
    case AM_STORAGE_ERR_OPEN: return "open";
    case AM_STORAGE_ERR_READ: return "read";
    case AM_STORAGE_ERR_SIZE: return "size";
    case AM_STORAGE_ERR_ABSENT: return "absent";
    default: return "other";
    }
}
static uint32_t g_last_fr_v;
uint32_t am_storage_last_fr(void) { return g_last_fr_v; }

/* the injected reader */
static uint8_t g_rom[262144];
static int g_inj_rc, g_inj_flip;
static uint32_t g_inj_len;
int am_storage_read_rom(const am_storage_blockdev_t *bd, const am_storage_env_t *env, uint8_t *buf, uint32_t cap, uint32_t want, uint32_t *out_len)
{
    (void)bd; (void)env;
    *out_len = 0;
    if (cap != 262144u || want != 262144u) { emit("<<BADARGS>>"); }
    if (g_inj_rc == AM_STORAGE_OK) {
        memcpy(buf, g_rom, sizeof g_rom);
        if (g_inj_flip) buf[777] ^= 0x10u;
        *out_len = 262144u;
    } else {
        *out_len = g_inj_len;
    }
    return g_inj_rc;
}
/* the drives.txt read must never happen in the ROM step's text */
int am_storage_read_config(const am_storage_blockdev_t *bd, const am_storage_env_t *env, uint8_t *buf, uint32_t cap, uint32_t *out_len)
{ (void)bd; (void)env; (void)buf; (void)cap; (void)out_len; g_readcfg++; return AM_STORAGE_ERR_ABSENT; }

void am_fb_rpi4_stop_screen(am_fb_rpi4_t *fb, const char *const *lines, const uint8_t *accent, unsigned n)
{
    unsigned i;
    (void)fb;
    g_screens++; g_screen_pos = g_on; emit("<<SCREEN>>");
    g_scr_n = n;
    for (i = 0; i < n && i < 16; i++) { snprintf(g_scr_lines[i], sizeof g_scr_lines[i], "%s", lines[i]); g_scr_acc[i] = accent ? accent[i] : 0; }
    snprintf(g_scr_line0, sizeof g_scr_line0, "%s", n ? lines[0] : "");
}
void guest_set_kickstart_rom(const uint8_t *rom, uint32_t size, const char sha[65])
{
    (void)rom; (void)size; (void)sha;
    g_setroms++; emit("<<SETROM>>");
}

#include KS_INC

/* ---- the checks ---- */
static int g_checks, g_fail;
static void check(int c, const char *w) { g_checks++; if (!c) { g_fail++; printf("  [FAIL] %s\n", w); } }

enum { S_OK, S_CARD, S_MOUNT, S_NOTFAT, S_ABSENT, S_SIZE, S_UNKNOWN, S_READ, S_OPEN, S_N };
static const char *const sname[S_N] = { "OK", "no card", "mount", "not-fat32", "absent", "size", "unknown", "read", "open" };
static const char *const tok[S_N] = { "ok", "REFUSED card", "REFUSED card", "REFUSED card", "REFUSED absent", "REFUSED size=", "REFUSED unknown", "REFUSED read", "REFUSED read" };
static const int want_msg[S_N] = { -1, AM_KSROM_MSG_CARD, AM_KSROM_MSG_CARD, AM_KSROM_MSG_CARD, AM_KSROM_MSG_ABSENT, AM_KSROM_MSG_SIZE, AM_KSROM_MSG_UNKNOWN,
                                   AM_KSROM_MSG_READ, AM_KSROM_MSG_READ };

static char g_first_tok[S_N][40];
static char g_head[S_N][64];

static int run(int s)
{
    int rc;

    rec_reset();
    g_inj_rc = AM_STORAGE_OK; g_inj_flip = 0; g_inj_len = 0; g_last_fr_v = 0; g_sd.last_error.lba = 0;
    switch (s) {
    case S_MOUNT: g_inj_rc = AM_STORAGE_ERR_MOUNT; break;
    case S_NOTFAT: g_inj_rc = AM_STORAGE_ERR_NOT_FAT32; break;
    case S_ABSENT: g_inj_rc = AM_STORAGE_ERR_ABSENT; g_last_fr_v = 4; break;
    case S_SIZE: g_inj_rc = AM_STORAGE_ERR_SIZE; g_inj_len = 12345u; break;
    case S_UNKNOWN: g_inj_flip = 1; break;
    case S_READ: g_inj_rc = AM_STORAGE_ERR_READ; g_sd.last_error.lba = 4242u; break;
    case S_OPEN: g_inj_rc = AM_STORAGE_ERR_OPEN; break;
    default: break;
    }
    rc = ks_rom_step(s != S_CARD);
    return rc;
}

int main(int argc, char **argv)
{
    int s, t;
    FILE *f;
    char *p, *e;
    uint8_t d[32];
    am_sha256_t sh;
    char hex[65];

    if (argc < 2) { fprintf(stderr, "usage: %s ROM\n", argv[0]); return 2; }
    f = fopen(argv[1], "rb");
    if (f == NULL || fread(g_rom, 1, sizeof g_rom, f) != sizeof g_rom) { printf("  [FAIL] the ROM at %s is required and could not be read\n", argv[1]); return 2; }
    fclose(f);
    am_sha256_init(&sh); am_sha256_update(&sh, g_rom, sizeof g_rom); am_sha256_final(&sh, d); am_ksrom_hex(d, hex);
    printf("=== R0592 AT-4: the ROM step's outcomes, injected on the board's own text ===\n");

    for (s = 0; s < S_N; s++) {
        int rc = run(s);
        char label[160];
        int refused = (s != S_OK);

        /* the first KSROM outcome line */
        p = strstr(g_out, refused ? "[KSROM] REFUSED " : "[KSROM] ok");
        snprintf(label, sizeof label, "%s: an outcome line is printed", sname[s]);
        check(p != NULL, label);
        g_first_tok[s][0] = '\0';
        if (p != NULL) {
            size_t n = strlen(tok[s]) + 8u;
            snprintf(g_first_tok[s], sizeof g_first_tok[s], "%.*s", (int)(n < 39 ? n : 39), p + 8);
            snprintf(label, sizeof label, "%s: the token after \"[KSROM] \" is `%s`", sname[s], tok[s]);
            check(strncmp(p + 8, tok[s], strlen(tok[s])) == 0, label);
        }
        check(strstr(g_out, "<<BADARGS>>") == NULL, "the reader is called with cap = want = 262144");
        check(g_readcfg == 0, "the drives.txt read is never made");
        check(strstr(g_out, "REFUSED") == NULL || refused, "no refusal token in the OK case");
        if (!refused) {
            check(rc == 1, "OK: returns 1");
            check(g_setroms == 1, "OK: the ROM is handed to the stage once");
            check(g_screens == 0 && g_flushes == 0, "OK: no stop screen, no flush");
            check(strstr(g_out, "STOPPED") == NULL, "OK: no STOPPED line");
            check(strstr(g_out, "[KSROM] path=/aminds/ROM/Kickstart_A500.ROM\n") != NULL, "OK: the path line");
            check(p != NULL && strstr(p, hex) != NULL && strstr(p, "size=262144") != NULL, "OK: size and the full 64-hex digest are on the line");
            check(p != NULL && strstr(p, "rom=\"Kickstart 1.3 rev 34.5 A500\"") != NULL && strstr(p, "read_us=") != NULL && strstr(p, "hash_us=") != NULL, "OK: the entry's name and the two durations");
        } else {
            e = strstr(g_out, "[KSROM] STOPPED: no Kickstart ROM - the machine is not started. Halting.\n");
            snprintf(label, sizeof label, "%s: returns 0", sname[s]);
            check(rc == 0, label);
            check(g_setroms == 0, "refusal: guest_set_kickstart_rom is NEVER called");
            check(g_screens == 1, "refusal: am_fb_rpi4_stop_screen is called once");
            check(g_flushes == 1, "refusal: the UART is drained once");
            check(e != NULL, "refusal: the complete STOPPED line is printed");
            check(e != NULL && p != NULL && p < e, "refusal: the REFUSED line comes before the STOPPED line");
            check(e != NULL && g_flush_pos >= (size_t)(e - g_out) + strlen("[KSROM] STOPPED: no Kickstart ROM - the machine is not started. Halting.\n"), "refusal: the flush comes AFTER the last UART line");
            check(g_flush_pos >= g_screen_pos, "refusal: the flush comes after the screen too");
            check(strlen(g_out) >= 9u && strcmp(g_out + strlen(g_out) - 9, "<<FLUSH>>") == 0, "refusal: the flush is the last act");
            check(strstr(g_out, "[KSROM] ok") == NULL, "refusal: no `ok` line");
            /* the screen is the unit's message */
            {
                char lines[AM_KSROM_MAX_LINES][AM_KSROM_LINE_MAX];
                unsigned n = am_ksrom_message((unsigned)want_msg[s], s == S_SIZE ? 12345u : 0u, lines), i, same = 1;
                check(n == g_scr_n, "refusal: the screen carries the message's line count");
                for (i = 0; i < n && i < g_scr_n; i++) if (strcmp(lines[i], g_scr_lines[i]) != 0) same = 0;
                check(same, "refusal: the screen's lines are am_kickstart_rom's message for this refusal");
                check(g_scr_acc[0] == 1 && (g_scr_n < 2 || g_scr_acc[1] == 0), "refusal: only the headline is accented");
            }
            if (s == S_SIZE) check(strstr(g_out, "REFUSED size=12345 want=262144\n") != NULL && strstr(g_scr_lines[2], "12345") != NULL, "size: the file's size is on the UART and on the screen");
            if (s == S_ABSENT) check(strstr(g_out, "REFUSED absent fr=4\n") != NULL, "absent: the FatFs result is on the line");
            if (s == S_UNKNOWN) {
                char *u = strstr(g_out, "[KSROM] REFUSED unknown size=262144 sha256=");
                check(u != NULL && strlen(u + strlen("[KSROM] REFUSED unknown size=262144 sha256=")) > 64, "unknown: the digest follows");
            }
            if (s == S_READ) check(strstr(g_out, "REFUSED read code=read lba=4242\n") != NULL, "read: the code name and the failing LBA are on the line");
            if (s == S_OPEN) check(strstr(g_out, "REFUSED read code=open lba=") != NULL, "read: an open error is the READ refusal");
            if (s == S_MOUNT) check(strstr(g_out, "REFUSED card mount detail=mount") != NULL, "card: mount is named");
            if (s == S_NOTFAT) check(strstr(g_out, "REFUSED card not-fat32 detail=not-fat32") != NULL, "card: not-fat32 is named");
            if (s == S_CARD) check(strstr(g_out, "REFUSED card init detail=") != NULL && strstr(g_out, "[KSROM] path=") == NULL, "no card: `card init`, and no read is attempted (no path line)");
            snprintf(g_head[s], sizeof g_head[s], "%s", g_scr_line0);
        }
        check(strstr(g_out, "\n") != NULL, "the output has lines");
    }
    /* distinguishable: the primary six (OK, CARD, ABSENT, SIZE, UNKNOWN, READ) */
    {
        static const int six[6] = { S_OK, S_CARD, S_ABSENT, S_SIZE, S_UNKNOWN, S_READ };
        int i, j;
        for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) if (i != j) {
            size_t a = strlen(tok[six[i]]), b = strlen(tok[six[j]]), n = a < b ? a : b;
            check(strncmp(tok[six[i]], tok[six[j]], n) != 0, "the six outcome tokens: none is a prefix of another");
        }
        for (i = 1; i < 6; i++) for (j = i + 1; j < 6; j++) check(strcmp(g_head[six[i]], g_head[six[j]]) != 0, "the five screens differ in their headline");
    }
    /* the card stop */
    g_xd_sd_ok = 0; rec_reset(); g_init_rc = 1;
    t = ks_card_stop();
    check(t == 0 && g_xd_sd_ok == 0, "ks_card_stop: a failed SD initialisation returns 0 and sets nothing");
    check(strstr(g_out, "sd: init refused") != NULL, "ks_card_stop: the failure prints the existing `sd: init refused` line");
    g_xd_sd_ok = 0; rec_reset(); g_init_rc = 0; g_ks_stop_start_us = 0;
    t = ks_card_stop();
    check(t == 1 && g_xd_sd_ok == 1, "ks_card_stop: a good initialisation returns 1 and sets g_xd_sd_ok");
    check(g_ks_stop_start_us != 0 && strstr(g_out, "sd: fw=") != NULL && strstr(g_out, "sd: init ok base=") != NULL, "ks_card_stop: the stop's start time is recorded; the read-backs and the init line print");
    check(g_screens == 0 && g_flushes == 0, "ks_card_stop itself draws nothing and flushes nothing");
    printf("=== %d checks, %d failures ===\n", g_checks, g_fail);
    printf(g_fail == 0 ? "  [PASS] R0592 AT-4: the ROM step's six outcomes are distinguishable\n" : "  [FAIL] R0592 AT-4\n");
    return g_fail == 0 ? 0 : 1;
}
