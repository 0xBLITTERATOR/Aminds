/*
 * test_sha256.c - R0463 Gate 3, specs/sd_storage_path.md §8.1 item 5.
 *
 * OBJECTIVE. The on-board SHA-256 (src/hal/rpi4/am_sha256.c, written from
 * FIPS 180-4) is what boots 1 and 2 print, and Francesco compares it with
 * his own host's hash of the same file. A wrong digest would make a correct
 * load look corrupt, or the reverse. So it is checked against values it did
 * not produce:
 *   1. NIST's two published SHA-256 examples, "abc" and the 448-bit two-block
 *      message (docs/sources/nist_sha256_example_values_identity.txt), each
 *      fed whole and in every chunk size from 1 to 64 bytes;
 *   2. the padding boundaries of FIPS 180-4 §5.1.1 - message lengths 0, 1,
 *      55, 56, 57, 63, 64, 65, 119, 120 - against GNU sha256sum run on the
 *      same bytes during this test;
 *   3. a 901,120-byte buffer (the medium's size), fed as 512-byte sectors,
 *      as 4,096-byte clusters, in uneven 1,000-byte pieces and whole, against
 *      the digest sha256sum gave at Gate 3 (pinned below) AND against
 *      sha256sum run on the buffer during this test.
 *
 * CONFIGURATION: host, `verify`. EXECUTION: the unit is included, the
 * pattern of test_audio_rs_window.c. PASS: every check holds; sha256sum
 * missing or unreadable is a FAIL, never a skip.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "am_sha256.c"

#define MEDIUM_BYTES 901120u

/* sha256sum (GNU coreutils 9.7), R0463 Gate 3, over the generator below. */
static const char k_medium_sha256[] =
    "02d1146b8b1ebdb0de2d6ac130a99e5585b6f38967c83acf2d345aabc9e7c335";

/* NIST CSRC SHA256.pdf, as printed (lower-cased here). */
static const char k_nist_abc[] =
    "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
static const char k_nist_two_block_msg[] =
    "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
static const char k_nist_two_block[] =
    "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1";

static int g_checks;
static int g_failures;

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static void to_hex(const uint8_t *d, char out[65])
{
    static const char digits[] = "0123456789abcdef";
    unsigned i;

    for (i = 0u; i < 32u; i++) {
        out[2u * i] = digits[d[i] >> 4];
        out[2u * i + 1u] = digits[d[i] & 0xFu];
    }
    out[64] = '\0';
}

static void digest_chunked(const uint8_t *m, size_t n, size_t chunk, char out[65])
{
    am_sha256_t ctx;
    uint8_t d[AM_SHA256_DIGEST_BYTES];
    size_t off = 0u;

    am_sha256_init(&ctx);
    while (off < n) {
        size_t k = (n - off < chunk) ? (n - off) : chunk;

        am_sha256_update(&ctx, m + off, k);
        off += k;
    }
    am_sha256_final(&ctx, d);
    to_hex(d, out);
}

/* sha256sum over n bytes written to a temporary file. 0 on success. */
static int sha256sum_of(const uint8_t *m, size_t n, char out[65])
{
    char path[] = "/tmp/am_sha256_XXXXXX";
    char cmd[128];
    char line[256];
    FILE *f;
    FILE *p;
    int fd;
    int ok = 0;

    fd = mkstemp(path);
    if (fd < 0) {
        return -1;
    }
    f = fdopen(fd, "wb");
    if (f == NULL) {
        close(fd);
        unlink(path);
        return -1;
    }
    if (n != 0u && fwrite(m, 1u, n, f) != n) {
        fclose(f);
        unlink(path);
        return -1;
    }
    fclose(f);
    snprintf(cmd, sizeof(cmd), "sha256sum -- %s", path);
    p = popen(cmd, "r");
    if (p != NULL) {
        if (fgets(line, sizeof(line), p) != NULL && strlen(line) > 64u && line[64] == ' ') {
            memcpy(out, line, 64u);
            out[64] = '\0';
            ok = 1;
        }
        if (pclose(p) != 0) {
            ok = 0;
        }
    }
    unlink(path);
    return ok ? 0 : -1;
}

static void test_nist(void)
{
    char got[65];
    char what[160];
    size_t chunk;

    printf("1. NIST's published examples, whole and in every chunk size 1-64\n");
    digest_chunked((const uint8_t *)"abc", 3u, 3u, got);
    check(strcmp(got, k_nist_abc) == 0, "\"abc\" digests to NIST's value");
    digest_chunked((const uint8_t *)k_nist_two_block_msg, strlen(k_nist_two_block_msg),
                   strlen(k_nist_two_block_msg), got);
    check(strcmp(got, k_nist_two_block) == 0, "the two-block message digests to NIST's value");
    check(strlen(k_nist_two_block_msg) * 8u == 448u,
          "premise: NIST's two-block message is 448 bits (FIPS 180-4 §5.1.1: it needs a second block)");
    for (chunk = 1u; chunk <= 64u; chunk++) {
        digest_chunked((const uint8_t *)"abc", 3u, chunk, got);
        snprintf(what, sizeof(what), "\"abc\" fed in %zu-byte pieces", chunk);
        check(strcmp(got, k_nist_abc) == 0, what);
        digest_chunked((const uint8_t *)k_nist_two_block_msg, strlen(k_nist_two_block_msg),
                       chunk, got);
        snprintf(what, sizeof(what), "the two-block message fed in %zu-byte pieces", chunk);
        check(strcmp(got, k_nist_two_block) == 0, what);
    }
}

static void test_padding_boundaries(void)
{
    static const size_t lens[] = { 0u, 1u, 55u, 56u, 57u, 63u, 64u, 65u, 119u, 120u };
    uint8_t m[120];
    char got[65];
    char want[65];
    char what[160];
    size_t i;

    printf("2. the padding boundaries of FIPS 180-4 §5.1.1, against sha256sum\n");
    for (i = 0u; i < sizeof(m); i++) {
        m[i] = (uint8_t)(0x61u + (i % 26u));
    }
    for (i = 0u; i < sizeof(lens) / sizeof(lens[0]); i++) {
        int rc = sha256sum_of(m, lens[i], want);

        snprintf(what, sizeof(what), "sha256sum ran on a %zu-byte message", lens[i]);
        check(rc == 0, what);
        if (rc != 0) {
            continue;
        }
        digest_chunked(m, lens[i], 7u, got);
        snprintf(what, sizeof(what), "a %zu-byte message matches sha256sum", lens[i]);
        check(strcmp(got, want) == 0, what);
    }
}

static uint8_t g_medium[MEDIUM_BYTES];

static void test_medium(void)
{
    uint8_t *m = g_medium;
    char want[65];
    char got[65];
    size_t i;

    printf("3. a 901,120-byte buffer, against sha256sum (pinned and live)\n");
    for (i = 0u; i < MEDIUM_BYTES; i++) {
        m[i] = (uint8_t)(((i * 131u) ^ (i >> 11) ^ 0x5Au) & 0xFFu);
    }
    check(sha256sum_of(m, MEDIUM_BYTES, want) == 0, "sha256sum ran on the 901,120-byte buffer");
    check(strcmp(want, k_medium_sha256) == 0,
          "sha256sum today agrees with the digest pinned at Gate 3 (the generator is unchanged)");

    digest_chunked(m, MEDIUM_BYTES, MEDIUM_BYTES, got);
    check(strcmp(got, k_medium_sha256) == 0, "the buffer fed whole matches sha256sum");
    digest_chunked(m, MEDIUM_BYTES, 512u, got);
    check(strcmp(got, k_medium_sha256) == 0, "the buffer fed as 512-byte sectors matches sha256sum");
    digest_chunked(m, MEDIUM_BYTES, 4096u, got);
    check(strcmp(got, k_medium_sha256) == 0, "the buffer fed as 4,096-byte clusters matches sha256sum");
    digest_chunked(m, MEDIUM_BYTES, 1000u, got);
    check(strcmp(got, k_medium_sha256) == 0, "the buffer fed in uneven 1,000-byte pieces matches sha256sum");
}

int main(void)
{
    printf("=== R0463 SHA-256 (FIPS 180-4) - host acceptance ===\n");
    test_nist();
    test_padding_boundaries();
    test_medium();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] R0463 SHA-256: all %d checks\n", g_checks);
        return 0;
    }
    return 1;
}
