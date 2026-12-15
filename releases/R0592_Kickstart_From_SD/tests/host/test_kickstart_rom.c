/*
 * test_kickstart_rom.c - R0592 AT-1 (ADR-0097 D4, D6, RATIFIED by Francesco 2026-12-15; spec KS-3, KS-8.5): THE PURE UNIT src/hal/am_kickstart_rom.{c,h}:
 * the known list, the check, the hex spelling and the five refusal messages. A host test of the board's own text (no copy).
 *
 * The digest of entry 0 is compared with the pinned string as it stood in src/hal/rpi4/CMakeLists.txt at the base commit dd7689d3 (main at R0592's branch
 * point), read through `git show` (the file no longer holds it on this branch: KS-4.1 deleted the embedding). If git cannot give it the test FAILS, it does
 * not skip. A second comparison is made with the constant of tools/check_no_rom_in_image.sh, ONLY IF that file exists in the tree (the tool is written
 * by another part of this release).
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "am_kickstart_rom.h"

#define BASE_COMMIT "dd7689d3"

static int g_checks, g_failures;
static void check(int c, const char *w) { g_checks++; if (!c) { g_failures++; printf("  [FAIL] %s\n", w); } }

static int hexval(char c) { return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : -1; }

/* the first 64-hex-digit word in a text that follows `anchor` within `span` bytes; 0 on success */
static int digest_after(const char *text, const char *anchor, size_t span, char out[65])
{
    const char *p = strstr(text, anchor);
    size_t i, run = 0;

    if (p == NULL) return -1;
    for (i = 0; i < span && p[i] != '\0'; i++) {
        if (hexval(p[i]) >= 0) {
            run++;
            if (run == 64 && (hexval(p[i + 1]) < 0)) { memcpy(out, p + i - 63, 64); out[64] = '\0'; return 0; }
        } else {
            run = 0;
        }
    }
    return -1;
}

static char *slurp_cmd(const char *cmd)
{
    FILE *f = popen(cmd, "r");
    size_t cap = 1 << 20, n = 0, r;
    char *b = malloc(cap);

    if (f == NULL || b == NULL) return NULL;
    while ((r = fread(b + n, 1, cap - n - 1, f)) > 0) { n += r; if (n + 1 >= cap) break; }
    b[n] = '\0';
    if (pclose(f) != 0) { free(b); return NULL; }
    return b;
}

static void unhex(const char *h, uint8_t *o) { int i; for (i = 0; i < 32; i++) o[i] = (uint8_t)(hexval(h[2 * i]) * 16 + hexval(h[2 * i + 1])); }

static void messages(void)
{
    static char lines[AM_KSROM_MAX_LINES][AM_KSROM_LINE_MAX];
    char head[AM_KSROM_MSG_COUNT][AM_KSROM_LINE_MAX];
    unsigned k, i, n;
    static const uint32_t ns[3] = { 0u, 1u, 4294967295u };

    for (k = 0; k < AM_KSROM_MSG_COUNT; k++) {
        memset(lines, 0x7F, sizeof lines);
        n = am_ksrom_message(k, 123u, lines);
        check(n >= 3u && n <= AM_KSROM_MAX_LINES, "a message has 3..AM_KSROM_MAX_LINES lines");
        for (i = 0; i < n; i++) {
            check(strlen(lines[i]) <= AM_KSROM_TEXT_MAX && strlen(lines[i]) > 0, "each line is 1..38 characters (AT-5)");
        }
        strcpy(head[k], lines[0]);
    }
    for (k = 0; k < AM_KSROM_MSG_COUNT; k++) {
        for (i = k + 1; i < AM_KSROM_MSG_COUNT; i++) check(strcmp(head[k], head[i]) != 0, "the five headlines are pairwise different");
    }
    /* the exact strings of KS-8.5 (headlines) */
    n = am_ksrom_message(AM_KSROM_MSG_CARD, 0, lines);    check(strcmp(lines[0], "Cannot read the SD card") == 0 && n == 4, "CARD headline, 4 lines");
    n = am_ksrom_message(AM_KSROM_MSG_ABSENT, 0, lines);  check(strcmp(lines[0], "Kickstart ROM not found") == 0 && strcmp(lines[1], "Put the file Kickstart_A500.ROM") == 0 && n == 4, "ABSENT headline");
    n = am_ksrom_message(AM_KSROM_MSG_READ, 0, lines);    check(strcmp(lines[0], "Kickstart ROM could not be read") == 0 && n == 5, "READ headline, 5 lines");
    /* SIZE renders n */
    for (i = 0; i < 3; i++) {
        char want[AM_KSROM_LINE_MAX];
        n = am_ksrom_message(AM_KSROM_MSG_SIZE, ns[i], lines);
        snprintf(want, sizeof want, "This one is %u bytes.", (unsigned)ns[i]);
        check(n == 4 && strcmp(lines[0], "Kickstart ROM has the wrong size") == 0 && strcmp(lines[1], "The file must be 262144 bytes.") == 0 && strcmp(lines[2], want) == 0,
              "SIZE renders the file's size in decimal");
        check(strlen(lines[2]) <= AM_KSROM_TEXT_MAX, "SIZE's longest rendering fits");
    }
    /* UNKNOWN lists every entry */
    n = am_ksrom_message(AM_KSROM_MSG_UNKNOWN, 0, lines);
    check(n == 2u + am_ksrom_count() + 1u, "UNKNOWN has 2 + entries + 1 lines");
    for (i = 0; i < am_ksrom_count(); i++) {
        char want[AM_KSROM_LINE_MAX];
        snprintf(want, sizeof want, "  %s", am_ksrom_name(i));
        check(strcmp(lines[2 + i], want) == 0, "UNKNOWN lists the entry's name, indented by two");
    }
    check(strcmp(lines[n - 1], "Switch off and on to try again.") == 0, "UNKNOWN ends with the common line");
    check(2u + AM_KSROM_MAX_ENTRIES + 1u <= AM_KSROM_MAX_LINES, "the largest list fits the line bound");
}

int main(void)
{
    char cmd[256], hex[65], hex2[65], out[65];
    char *t;
    uint8_t want[32], d[32];
    unsigned i, idx = 99u;
    FILE *f;

    printf("=== R0592 AT-1: the known list and the messages (src/hal/am_kickstart_rom.c) ===\n");
    check(am_ksrom_count() == 1u, "the list holds one entry today");
    check(am_ksrom_entry_size(0) == 262144u && AM_KSROM_SIZE == 262144u, "entry 0's size is 262,144");
    for (i = 0; i < am_ksrom_count(); i++) {
        check(am_ksrom_name(i) != NULL && am_ksrom_name(i)[0] != '\0', "every entry has a non-empty name");
        check(am_ksrom_evidence(i) != NULL && am_ksrom_evidence(i)[0] != '\0', "every entry has a non-empty evidence");
        check(strlen(am_ksrom_name(i)) <= AM_KSROM_TEXT_MAX - 2u, "every name fits an indented line");
    }
    check(am_ksrom_name(am_ksrom_count()) == NULL && am_ksrom_entry_digest(am_ksrom_count()) == NULL, "outside the list: NULL");
    check(strcmp(am_ksrom_name(0), "Kickstart 1.3 rev 34.5 A500") == 0, "entry 0 is Kickstart 1.3 rev 34.5 A500");

    /* the pinned digest, from the base commit's CMakeLists.txt */
    snprintf(cmd, sizeof cmd, "git show " BASE_COMMIT ":src/hal/rpi4/CMakeLists.txt 2>/dev/null");
    t = slurp_cmd(cmd);
    check(t != NULL, "git show of the base commit's CMakeLists.txt works (a failure here is a FAIL, not a skip)");
    if (t != NULL) {
        check(digest_after(t, "set(AMINDS_KS_SHA256", 200, hex) == 0, "the base CMakeLists.txt holds the pinned digest after AMINDS_KS_SHA256");
        unhex(hex, want);
        check(memcmp(am_ksrom_entry_digest(0), want, 32) == 0, "entry 0's 32 digest bytes equal the base CMakeLists.txt's hex string");
        check(strncmp(hex, "ee05862d", 8) == 0, "the pinned digest begins ee05862d");
        am_ksrom_hex(am_ksrom_entry_digest(0), out);
        check(strcmp(out, hex) == 0, "am_ksrom_hex spells the pinned digest as the base text does");
        free(t);
    }
    /* the check tool's constant, if the tool exists */
    f = fopen("tools/check_no_rom_in_image.sh", "r");
    if (f != NULL) {
        static char buf[1 << 17];
        size_t n = fread(buf, 1, sizeof buf - 1, f);
        buf[n] = '\0';
        fclose(f);
        check(digest_after(buf, "ee05862d", 80, hex2) == 0 && strcmp(hex2, out) == 0, "tools/check_no_rom_in_image.sh holds the same digest (checked because the file exists)");
    } else {
        printf("  [INFO] tools/check_no_rom_in_image.sh does not exist in this tree: its digest comparison is conditional on the file and was not made\n");
    }

    /* the check */
    memcpy(d, am_ksrom_entry_digest(0), 32);
    check(am_ksrom_check(262144u, d, &idx) == AM_KSROM_OK && idx == 0u, "check(262144, pinned) = OK, index 0");
    check(am_ksrom_check(262144u, d, NULL) == AM_KSROM_OK, "a NULL index is accepted");
    for (i = 0; i < 256; i++) {
        d[i / 8] ^= (uint8_t)(1u << (i % 8));
        check(am_ksrom_check(262144u, d, &idx) == AM_KSROM_UNKNOWN, "one flipped bit = UNKNOWN");
        d[i / 8] ^= (uint8_t)(1u << (i % 8));
    }
    {
        static const uint32_t bad[4] = { 262143u, 262145u, 524288u, 0u };
        for (i = 0; i < 4; i++) check(am_ksrom_check(bad[i], d, &idx) == AM_KSROM_BADSIZE, "a size that is no entry's = BADSIZE");
    }
    /* hex */
    {
        uint8_t all[32];
        char h[65];
        for (i = 0; i < 32; i++) all[i] = (uint8_t)(i * 8 + 0x0A);
        am_ksrom_hex(all, h);
        check(strlen(h) == 64 && h[64] == '\0', "am_ksrom_hex gives 64 characters and a NUL");
        for (i = 0; i < 64; i++) check(hexval(h[i]) >= 0, "every character is a lower-case hex digit");
        check(strncmp(h, "0a12", 4) == 0, "am_ksrom_hex's first bytes 0a 12");
    }
    messages();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf(g_failures == 0 ? "  [PASS] R0592 AT-1: the known list and the messages\n" : "  [FAIL] R0592 AT-1\n");
    return g_failures == 0 ? 0 : 1;
}
