/*
 * dm_test.h - R0564's host tests: the check macro, the summary line, and the pinned-file hash used by T-OLD and T-PANEL
 * (a copy whose hash differs fails at start-up, as R0524's T1 pins its reference copy).
 */
#ifndef R0564_DM_TEST_H
#define R0564_DM_TEST_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>

static unsigned dm_pass, dm_fail;

#define CHECK(cond, ...) do { if (cond) { dm_pass++; } else { dm_fail++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("  (%s:%d)\n", __FILE__, __LINE__); } } while (0)
#define SECTION(name) printf("--- %s\n", name)

static int dm_done(const char *name)
{
    printf("%s: %u checks, %u PASS, %u FAIL\n", name, dm_pass + dm_fail, dm_pass, dm_fail);
    if (dm_fail == 0u) {
        printf("[PASS] %s\n", name);
        return 0;
    }
    printf("[FAIL] %s\n", name);
    return 1;
}

#ifdef DM_WITH_SHA256
#include "am_sha256.h"
/* 1 if the file's sha256 equals the 64-hex-digit `want`. */
static int dm_file_sha256_is(const char *path, const char *want)
{
    am_sha256_t c;
    uint8_t d[AM_SHA256_DIGEST_BYTES], buf[4096];
    char hex[2 * AM_SHA256_DIGEST_BYTES + 1];
    size_t n;
    unsigned i;
    FILE *f = fopen(path, "rb");

    if (f == NULL) {
        printf("  [FAIL] cannot open the pinned copy %s\n", path);
        return 0;
    }
    am_sha256_init(&c);
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        am_sha256_update(&c, buf, n);
    }
    fclose(f);
    am_sha256_final(&c, d);
    for (i = 0; i < AM_SHA256_DIGEST_BYTES; i++) {
        snprintf(hex + 2 * i, 3, "%02x", d[i]);
    }
    if (strcmp(hex, want) != 0) {
        printf("  [FAIL] the pinned copy %s has sha256 %s, want %s\n", path, hex, want);
        return 0;
    }
    return 1;
}
#endif

#endif /* R0564_DM_TEST_H */
