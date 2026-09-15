/*
 * am_sha256.h - R0463 (ADR-0059 D9; specs/sd_storage_path.md §7): SHA-256,
 * written by Aminds from FIPS PUB 180-4, as a permanent diagnostic of the
 * SD storage path. Boots 1 and 2 print the SHA-256 of the medium's bytes as
 * loaded and as written back; Francesco compares them with his own host.
 *
 * SOURCE (No Magic, §7.2): FIPS PUB 180-4, August 2015,
 * releases/R0463_SD_Storage_Path/docs/sources/fips_180_4_identity.txt -
 * §4.1.2 the functions, §4.2.2 the constants, §5.1.1 the padding, §5.3.3
 * the initial hash value, §6.2 the computation. It is NOT third-party code
 * (ADR-0059 D9): nothing here was copied from an implementation.
 *
 * STREAMING (§7): the medium is hashed in place, without a copy; the caller
 * feeds any split of the message and the digest is the same.
 *
 * Pure: no MMIO, no allocation, no print, no library call. It compiles
 * hosted unchanged (releases/R0463_SD_Storage_Path/tests/host/test_sha256.c).
 *
 * LIMIT, stated: the message length is counted in a uint64_t of BYTES, so
 * messages up to 2^61 - 1 bytes are hashed correctly (the bit length must
 * fit FIPS 180-4's 64-bit length field, §5.1.1). The medium is 901,120 bytes.
 */
#ifndef AMINDS_HAL_RPI4_AM_SHA256_H
#define AMINDS_HAL_RPI4_AM_SHA256_H

#include <stddef.h>
#include <stdint.h>

/* FIPS 180-4 §6.2: "The final result of SHA-256 is a 256-bit message
 * digest" - 32 bytes. */
#define AM_SHA256_DIGEST_BYTES 32u

/* FIPS 180-4 §5.2.1: the padded message is parsed into 512-bit blocks. */
#define AM_SHA256_BLOCK_BYTES 64u

typedef struct am_sha256 {
    uint32_t h[8];                         /* H(i), §6.2.1-6.2.2          */
    uint8_t  block[AM_SHA256_BLOCK_BYTES]; /* the block being filled      */
    uint32_t used;                         /* bytes in block, 0..63       */
    uint64_t length;                       /* message bytes fed so far    */
} am_sha256_t;

/* Set H(0) (FIPS 180-4 §5.3.3) and empty the block. */
void am_sha256_init(am_sha256_t *ctx);

/* Feed n bytes. Any number of calls, any split. */
void am_sha256_update(am_sha256_t *ctx, const uint8_t *data, size_t n);

/* Pad (§5.1.1), process the last block(s) and write the digest,
 * H0 || H1 || ... || H7, big-endian (§6.2.2 step 4 and the result). The
 * context must be re-initialised before it is used again. */
void am_sha256_final(am_sha256_t *ctx, uint8_t digest[AM_SHA256_DIGEST_BYTES]);

#endif /* AMINDS_HAL_RPI4_AM_SHA256_H */
