/*
 * am_sha256.c - R0463 (ADR-0059 D9; specs/sd_storage_path.md §7): SHA-256
 * from FIPS PUB 180-4. See am_sha256.h for the source record and the limit.
 *
 * Every constant and step below cites the FIPS 180-4 section it transcribes.
 * The host test checks the result against NIST's published example values
 * (docs/sources/nist_sha256_example_values_identity.txt) and against
 * sha256sum of a 901,120-byte buffer.
 */
#include "am_sha256.h"

/* FIPS 180-4 §4.2.2: "the first thirty-two bits of the fractional parts of
 * the cube roots of the first sixty-four prime numbers", K0..K63, in the
 * document's order (left to right, row by row). */
static const uint32_t k_sha256_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

/* FIPS 180-4 §5.3.3: H(0), "the first thirty-two bits of the fractional
 * parts of the square roots of the first eight prime numbers". */
static const uint32_t k_sha256_h0[8] = {
    0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
    0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u,
};

/* FIPS 180-4 §2.2.2: ROTR^n(x) = (x >> n) | (x << (w - n)), w = 32,
 * 0 <= n < w. Every use below has 0 < n < 32. */
static uint32_t rotr(uint32_t x, unsigned n)
{
    return (x >> n) | (x << (32u - n));
}

/* FIPS 180-4 §4.1.2, equations (4.2)-(4.7). */
static uint32_t ch(uint32_t x, uint32_t y, uint32_t z)  { return (x & y) ^ (~x & z); }          /* (4.2) */
static uint32_t maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); } /* (4.3) */
static uint32_t big_sigma0(uint32_t x)   { return rotr(x, 2u) ^ rotr(x, 13u) ^ rotr(x, 22u); }  /* (4.4) */
static uint32_t big_sigma1(uint32_t x)   { return rotr(x, 6u) ^ rotr(x, 11u) ^ rotr(x, 25u); }  /* (4.5) */
static uint32_t small_sigma0(uint32_t x) { return rotr(x, 7u) ^ rotr(x, 18u) ^ (x >> 3); }      /* (4.6) */
static uint32_t small_sigma1(uint32_t x) { return rotr(x, 17u) ^ rotr(x, 19u) ^ (x >> 10); }    /* (4.7) */

/* FIPS 180-4 §6.2.2: process one 512-bit block M(i) into H. */
static void sha256_block(uint32_t h[8], const uint8_t m[AM_SHA256_BLOCK_BYTES])
{
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, hh;
    unsigned t;

    /* Step 1: the message schedule. §5.2.1: the first 32 bits of the block
     * are M0, and so on; a word is read big-endian (§3.1 item 1's
     * big-endian convention). */
    for (t = 0u; t < 16u; t++) {
        w[t] = ((uint32_t)m[4u * t] << 24) | ((uint32_t)m[4u * t + 1u] << 16)
             | ((uint32_t)m[4u * t + 2u] << 8) | (uint32_t)m[4u * t + 3u];
    }
    for (t = 16u; t < 64u; t++) {
        w[t] = small_sigma1(w[t - 2u]) + w[t - 7u] + small_sigma0(w[t - 15u]) + w[t - 16u];
    }

    /* Step 2: the working variables from H(i-1). */
    a = h[0]; b = h[1]; c = h[2]; d = h[3];
    e = h[4]; f = h[5]; g = h[6]; hh = h[7];

    /* Step 3. Addition is modulo 2^32 (§6.2.2), which uint32_t gives. */
    for (t = 0u; t < 64u; t++) {
        uint32_t t1 = hh + big_sigma1(e) + ch(e, f, g) + k_sha256_k[t] + w[t];
        uint32_t t2 = big_sigma0(a) + maj(a, b, c);

        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    /* Step 4: H(i). */
    h[0] += a; h[1] += b; h[2] += c; h[3] += d;
    h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

void am_sha256_init(am_sha256_t *ctx)
{
    unsigned i;

    for (i = 0u; i < 8u; i++) {
        ctx->h[i] = k_sha256_h0[i];          /* §6.2.1 step 1 */
    }
    for (i = 0u; i < AM_SHA256_BLOCK_BYTES; i++) {
        ctx->block[i] = 0u;
    }
    ctx->used = 0u;
    ctx->length = 0u;
}

void am_sha256_update(am_sha256_t *ctx, const uint8_t *data, size_t n)
{
    size_t i;

    for (i = 0u; i < n; i++) {
        ctx->block[ctx->used] = data[i];
        ctx->used++;
        if (ctx->used == AM_SHA256_BLOCK_BYTES) {
            sha256_block(ctx->h, ctx->block);
            ctx->used = 0u;
        }
    }
    ctx->length += (uint64_t)n;
}

void am_sha256_final(am_sha256_t *ctx, uint8_t digest[AM_SHA256_DIGEST_BYTES])
{
    /* §5.1.1: l bits of message, then "1", then k zero bits with
     * l + 1 + k = 448 mod 512, then l as a 64-bit big-endian block. */
    uint64_t bits = ctx->length * 8u;
    unsigned i;

    ctx->block[ctx->used] = 0x80u;           /* the "1" bit, then seven 0s */
    ctx->used++;
    if (ctx->used > 56u) {                   /* no room for the length here */
        while (ctx->used < AM_SHA256_BLOCK_BYTES) {
            ctx->block[ctx->used] = 0u;
            ctx->used++;
        }
        sha256_block(ctx->h, ctx->block);
        ctx->used = 0u;
    }
    while (ctx->used < 56u) {
        ctx->block[ctx->used] = 0u;
        ctx->used++;
    }
    for (i = 0u; i < 8u; i++) {
        ctx->block[56u + i] = (uint8_t)(bits >> (56u - 8u * i));
    }
    sha256_block(ctx->h, ctx->block);
    ctx->used = 0u;

    /* §6.2.2: the message digest is H0 || H1 || ... || H7, each big-endian. */
    for (i = 0u; i < 8u; i++) {
        digest[4u * i]      = (uint8_t)(ctx->h[i] >> 24);
        digest[4u * i + 1u] = (uint8_t)(ctx->h[i] >> 16);
        digest[4u * i + 2u] = (uint8_t)(ctx->h[i] >> 8);
        digest[4u * i + 3u] = (uint8_t)ctx->h[i];
    }
}
