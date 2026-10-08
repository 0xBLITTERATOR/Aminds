/*
 * freestanding.c
 *
 * R0374. The three C library functions the machine model needs, in a
 * -nostdlib AArch64 environment.
 *
 * WHY THEY LIVE HERE AND NOT IN src/machine. The campaign's zero-diff
 * requirement is literal: `git diff` on src/machine/ and
 * include/aminds/ must be EMPTY. A freestanding environment may
 * legitimately provide C library functions, and nothing obliges it to
 * provide only the four the standard names. Supplying snprintf means
 * am_cpu_dump_state compiles and links UNCHANGED; rewriting its
 * formatting, or guarding it out of the target build, would both have
 * modified the machine model for a purely platform-driven reason.
 *
 * The set is exactly three, and that is measured rather than assumed:
 * `nm` over the six cross-compiled src/machine objects reports exactly
 * memset, memcpy and snprintf as undefined outside the model itself.
 * See specs/build_chain_reconstruction.md.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

/*
 * A compiler at -O2 will happily recognise the loop below AS memset and
 * replace it with a call to memset - which is this function, and which
 * would recurse until the 16 KiB stack is gone. -fno-builtin does not
 * reliably prevent it; the loop-distribution pass is a separate
 * mechanism. src/hal/rpi4/CMakeLists.txt therefore compiles THIS FILE
 * with -fno-tree-loop-distribute-patterns, and Gate 4 disassembles the
 * object to prove neither function calls itself.
 */

void *memset(void *dest, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
int snprintf(char *buffer, size_t size, const char *format, ...);

void *memset(void *dest, int c, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    unsigned char byte = (unsigned char)c;
    size_t i = 0u;

    /* Byte head, until 8-byte aligned. */
    while (i < n && (((uintptr_t)(d + i)) & 7u) != 0u) {
        d[i] = byte;
        i++;
    }
    /* Eight bytes at a time: am_memory_init clears 1,310,760 bytes in
     * one call, and byte-at-a-time would be gratuitous. Nothing
     * cleverer than this is wanted. */
    if (n - i >= 8u) {
        uint64_t pattern = (uint64_t)byte;
        uint64_t *w;

        pattern |= pattern << 8;
        pattern |= pattern << 16;
        pattern |= pattern << 32;
        w = (uint64_t *)(void *)(d + i);
        while (n - i >= 8u) {
            *w = pattern;
            w++;
            i += 8u;
        }
    }
    while (i < n) {
        d[i] = byte;
        i++;
    }
    return dest;
}

/* R0532 (ADR-0072 A1.D4, revision 2): the log's row copy (1,816 bytes a row, 15,650 rows a second on State of the Art) was this
 * function's byte loop - five instructions a byte in the shipped image. A tiered copy that only ever makes ALIGNED accesses:
 * n < 16: bytes. Otherwise, with x = dest ^ src: x & 7 == 0 - bytes until dest is 8-byte aligned (src then is too), 8-byte
 * words, bytes; else x & 3 == 0 - the same with 4-byte words; else bytes. The word types are may_alias (strict aliasing) and
 * NOT aligned(1): every explicit access is at its natural alignment, so this function needs no unaligned-access support, no
 * SCTLR_EL1 bit, no memory type and no MMU state - and a sanitizer can check that claim (R0532 T-MEMCPY). The regions do
 * not overlap (all memcpy promises). Nothing here can generate a call: the accesses are plain loads and stores. */
typedef uint64_t am_u64 __attribute__((may_alias));
typedef uint32_t am_u32 __attribute__((may_alias));

void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    size_t i = 0u;

    if (n >= 16u) {
        uintptr_t x = (uintptr_t)d ^ (uintptr_t)s;
        if ((x & 7u) == 0u) {
            while ((((uintptr_t)(d + i)) & 7u) != 0u) {
                d[i] = s[i];
                i++;
            }
            while (n - i >= 8u) {
                *(am_u64 *)(void *)(d + i) = *(const am_u64 *)(const void *)(s + i);
                i += 8u;
            }
        } else if ((x & 3u) == 0u) {
            while ((((uintptr_t)(d + i)) & 3u) != 0u) {
                d[i] = s[i];
                i++;
            }
            while (n - i >= 4u) {
                *(am_u32 *)(void *)(d + i) = *(const am_u32 *)(const void *)(s + i);
                i += 4u;
            }
        }
    }
    while (i < n) {
        d[i] = s[i];
        i++;
    }
    return dest;
}

/* ------------------------------------------------------------------ */
/* R0463 (ADR-0060 S2 point 1): memcmp and strchr, for FatFs.          */
/* ------------------------------------------------------------------ */

/*
 * MEASURED, NOT ASSUMED: the pinned FatFs (R0.16 w/ patch 2, ffconf.h as
 * vendored) leaves exactly memcmp, memcpy, memset and strchr undefined
 * besides the five disk_* functions Aminds writes
 * (releases/R0463_SD_Storage_Path/docs/sources/fatfs_r016_evaluation.txt).
 * This file already defined memset and memcpy; these are the other two.
 *
 * Semantics are the C standard's (ISO/IEC 9899:2018 7.24.4.1 and
 * 7.24.5.2): memcmp compares as unsigned char and returns a value whose
 * sign is that of the first differing pair; strchr finds the first
 * occurrence of (char)c, the terminating NUL included, so strchr(s, 0)
 * returns the NUL's address. Plain loops, for the same reason as above:
 * this file is compiled with -fno-tree-loop-distribute-patterns, and
 * tools/check_rpi4_boot_image.sh proves neither function calls itself.
 */
int memcmp(const void *a, const void *b, size_t n);
char *strchr(const char *s, int c);

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *p = (const unsigned char *)a;
    const unsigned char *q = (const unsigned char *)b;
    size_t i;

    for (i = 0u; i < n; i++) {
        if (p[i] != q[i]) {
            return (p[i] < q[i]) ? -1 : 1;
        }
    }
    return 0;
}

char *strchr(const char *s, int c)
{
    const char want = (char)c;

    for (;;) {
        if (*s == want) {
            return (char *)s;
        }
        if (*s == '\0') {
            return NULL;
        }
        s++;
    }
}

/* ------------------------------------------------------------------ */
/* snprintf: exactly what the machine model asks for, and nothing else. */
/* ------------------------------------------------------------------ */

/*
 * am_cpu_dump_state is the only caller in src/machine. Its format string
 * uses "%08" PRIX32 and "%04" PRIX32 - and PRIX32 expands to "X" on this
 * toolchain, verified rather than assumed - plus literal text.
 *
 * So: zero-padded, width-specified, uppercase hexadecimal of a 32-bit
 * unsigned, and literals. Any other conversion FAILS LOUDLY: it writes a
 * visible marker AND returns a negative value, so am_cpu_dump_state's own
 * `written < 0` check turns it into AM_ERROR_INVALID_ARGUMENT. It must
 * never print something plausible instead (Manifest Sec 7.2, No Magic).
 */

#define SNPRINTF_BAD_DIRECTIVE (-1)

static void emit(char *buffer, size_t size, size_t *count, char c)
{
    /* Write only while a NUL will still fit after it; keep counting
     * regardless, because the return value is the length that WOULD
     * have been written. */
    if (size != 0u && (*count + 1u) < size) {
        buffer[*count] = c;
    }
    (*count)++;
}

static void emit_hex32(char *buffer, size_t size, size_t *count,
                       uint32_t value, unsigned width)
{
    static const char digits[] = "0123456789ABCDEF";
    char tmp[8];
    unsigned len = 0u;
    unsigned i;

    do {
        tmp[len] = digits[value & 0xFu];
        len++;
        value >>= 4;
    } while (value != 0u && len < 8u);

    for (i = len; i < width; i++) {
        emit(buffer, size, count, '0');
    }
    for (i = len; i > 0u; i--) {
        emit(buffer, size, count, tmp[i - 1u]);
    }
}

int snprintf(char *buffer, size_t size, const char *format, ...)
{
    va_list args;
    size_t count = 0u;
    const char *p = format;
    int failed = 0;

    if (format == NULL) {
        return SNPRINTF_BAD_DIRECTIVE;
    }

    va_start(args, format);
    while (*p != '\0') {
        if (*p != '%') {
            emit(buffer, size, &count, *p);
            p++;
            continue;
        }
        p++;
        if (*p == '%') {
            emit(buffer, size, &count, '%');
            p++;
            continue;
        }
        {
            unsigned width = 0u;

            /* Optional '0' flag, then optional decimal width. Only the
             * zero-padded form is supported, because it is the only one
             * asked for. */
            if (*p == '0') {
                p++;
            }
            while (*p >= '0' && *p <= '9') {
                width = (width * 10u) + (unsigned)(*p - '0');
                p++;
            }
            if (*p == 'X') {
                emit_hex32(buffer, size, &count,
                           (uint32_t)va_arg(args, unsigned int), width);
                p++;
            } else {
                /* LOUD: a marker in the output AND a negative return. */
                emit(buffer, size, &count, '<');
                emit(buffer, size, &count, '?');
                emit(buffer, size, &count, 'f');
                emit(buffer, size, &count, 'm');
                emit(buffer, size, &count, 't');
                emit(buffer, size, &count, '>');
                failed = 1;
                if (*p != '\0') {
                    p++;
                }
            }
        }
    }
    va_end(args);

    if (size != 0u) {
        buffer[(count < size) ? count : (size - 1u)] = '\0';
    }
    if (failed != 0) {
        return SNPRINTF_BAD_DIRECTIVE;
    }
    return (int)count;
}
