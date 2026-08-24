/*
 * R0359 - freestanding 32-bit integer helpers for -m68000.
 *
 * gcc lowers 32x32 multiply and 32/32 divide to calls (__mulsi3,
 * __udivsi3, ...) on the plain 68000, whose MULU/DIVU are 16-bit.
 * libgcc is deliberately NOT linked (its default multilib may carry
 * 68020+ encodings); these shift-add/shift-subtract loops compile to
 * pure 68000 code from this repository's own sources. No tricks: the
 * loops use only +, -, shifts and compares, so gcc cannot re-lower
 * them into the very calls they implement.
 */
#include <stdint.h>

uint32_t __mulsi3(uint32_t a, uint32_t b)
{
    uint32_t r = 0;
    while (b != 0) {
        if (b & 1u) {
            r += a;
        }
        a <<= 1;
        b >>= 1;
    }
    return r;
}

uint32_t __udivsi3(uint32_t n, uint32_t d)
{
    uint32_t q = 0;
    uint32_t r = 0;
    int i;
    if (d == 0) {
        return 0; /* freestanding guest: defined, documented, dull */
    }
    for (i = 31; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) {
            r -= d;
            q |= (uint32_t)1u << i;
        }
    }
    return q;
}

uint32_t __umodsi3(uint32_t n, uint32_t d)
{
    return n - __mulsi3(__udivsi3(n, d), d);
}

int32_t __divsi3(int32_t n, int32_t d)
{
    int neg = (n < 0) != (d < 0);
    uint32_t un = (n < 0) ? (uint32_t)-n : (uint32_t)n;
    uint32_t ud = (d < 0) ? (uint32_t)-d : (uint32_t)d;
    uint32_t q = __udivsi3(un, ud);
    return neg ? -(int32_t)q : (int32_t)q;
}

int32_t __modsi3(int32_t n, int32_t d)
{
    int32_t q = __divsi3(n, d);
    return n - (int32_t)__mulsi3((uint32_t)q, (uint32_t)d);
}
