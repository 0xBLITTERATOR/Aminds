/*
 * cpu_test_suite.c - R0359's 68000 validation suite.
 *
 * RECONSTRUCTED from the release request's own specification (the
 * attached original never reached the filesystem - Release Document
 * Sec 4): 11 arithmetic/algorithmic tests over the 8 named algorithm
 * families, golden values computed independently and recorded in
 * specs/execution_semantics.md Sec 4, streaming per-test PASS/FAIL.
 * If Francesco's original file surfaces, it drops in here unchanged
 * except for uart_putc(), which the request itself prescribed moving
 * to the TRAP #15 hostcall for the recommended channel.
 *
 * Freestanding -m68000: no libc, no libgcc (runtime68k.c provides the
 * 32-bit mul/div helpers gcc calls).
 */
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* The I/O channel (Release Document Sec 1-2): TRAP #15, char in D0.  */
/* ------------------------------------------------------------------ */
static void uart_putc(char c)
{
    register char d0 __asm__("%d0") = c;
    __asm__ volatile ("trap #15" : : "d"(d0) : "memory");
}

static void print_str(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

static void print_u32(uint32_t v)
{
    char buf[10];
    int i = 0;
    if (v == 0) {
        uart_putc('0');
        return;
    }
    while (v != 0) {
        buf[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (i > 0) {
        uart_putc(buf[--i]);
    }
}

static void print_hex32(uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    int i;
    print_str("0x");
    for (i = 28; i >= 0; i -= 4) {
        uart_putc(digits[(v >> i) & 0xFu]);
    }
}

static uint32_t g_pass;
static uint32_t g_fail;

static void report(const char *num_name, uint32_t got, uint32_t want)
{
    print_str("TEST ");
    print_str(num_name);
    if (got == want) {
        g_pass++;
        print_str(": PASS\n");
    } else {
        g_fail++;
        print_str(": FAIL got=");
        print_hex32(got);
        print_str(" want=");
        print_hex32(want);
        uart_putc('\n');
    }
}

/* ------------------------------------------------------------------ */
/* 1-2. Factorial, iterative and recursive.                           */
/* ------------------------------------------------------------------ */
static uint32_t fact_iter(uint32_t n)
{
    uint32_t r = 1;
    while (n > 1u) {
        r *= n;
        n--;
    }
    return r;
}

static uint32_t fact_rec(uint32_t n)
{
    return (n <= 1u) ? 1u : n * fact_rec(n - 1u);
}

/* ------------------------------------------------------------------ */
/* 3-4. Euclid.                                                       */
/* ------------------------------------------------------------------ */
static uint32_t gcd(uint32_t a, uint32_t b)
{
    while (b != 0u) {
        uint32_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

/* ------------------------------------------------------------------ */
/* 5-6. Sieve of Eratosthenes.                                        */
/* ------------------------------------------------------------------ */
static uint8_t sieve_composite[1000];

static void sieve_run(uint32_t n)
{
    uint32_t i;
    uint32_t j;
    for (i = 0; i < n; i++) {
        sieve_composite[i] = 0;
    }
    for (i = 2; i * i < n; i++) {
        if (!sieve_composite[i]) {
            for (j = i * i; j < n; j += i) {
                sieve_composite[j] = 1;
            }
        }
    }
}

static uint32_t sieve_count(uint32_t n)
{
    uint32_t i;
    uint32_t c = 0;
    sieve_run(n);
    for (i = 2; i < n; i++) {
        if (!sieve_composite[i]) {
            c++;
        }
    }
    return c;
}

static uint32_t sieve_sum(uint32_t n)
{
    uint32_t i;
    uint32_t s = 0;
    sieve_run(n);
    for (i = 2; i < n; i++) {
        if (!sieve_composite[i]) {
            s += i;
        }
    }
    return s;
}

/* ------------------------------------------------------------------ */
/* 7. Quicksort (recursive, in place) + weighted checksum.            */
/* ------------------------------------------------------------------ */
static uint32_t qs_data[16];

static void quicksort(uint32_t *a, int lo, int hi)
{
    uint32_t pivot;
    uint32_t tmp;
    int i;
    int j;
    if (lo >= hi) {
        return;
    }
    pivot = a[(lo + hi) / 2];
    i = lo;
    j = hi;
    while (i <= j) {
        while (a[i] < pivot) { i++; }
        while (a[j] > pivot) { j--; }
        if (i <= j) {
            tmp = a[i]; a[i] = a[j]; a[j] = tmp;
            i++;
            j--;
        }
    }
    quicksort(a, lo, j);
    quicksort(a, i, hi);
}

static uint32_t qsort_checksum(void)
{
    static const uint32_t init[16] = {
        883, 21, 55, 34, 987, 610, 144, 5, 377, 89, 233, 1, 8, 13, 3, 2
    };
    uint32_t sum = 0;
    int i;
    for (i = 0; i < 16; i++) {
        qs_data[i] = init[i];
    }
    quicksort(qs_data, 0, 15);
    for (i = 0; i < 16; i++) {
        if (i > 0 && qs_data[i - 1] > qs_data[i]) {
            return 0; /* not sorted: force a FAIL */
        }
        sum += qs_data[i] * (uint32_t)(i + 1);
    }
    return sum;
}

/* ------------------------------------------------------------------ */
/* 8. Linear congruential generator (Numerical Recipes constants).    */
/* ------------------------------------------------------------------ */
static uint32_t lcg_run(uint32_t seed, uint32_t steps)
{
    uint32_t s = seed;
    while (steps-- != 0u) {
        s = s * 1664525u + 1013904223u;
    }
    return s;
}

/* ------------------------------------------------------------------ */
/* 9. Ackermann (deep recursion - the stack workout).                 */
/* ------------------------------------------------------------------ */
static uint32_t ackermann(uint32_t m, uint32_t n)
{
    if (m == 0u) {
        return n + 1u;
    }
    if (n == 0u) {
        return ackermann(m - 1u, 1u);
    }
    return ackermann(m - 1u, ackermann(m, n - 1u));
}

/* ------------------------------------------------------------------ */
/* 10. 16.16 fixed point: multiply and divide, round-trip pair.       */
/* ------------------------------------------------------------------ */
static uint32_t fx_mul(uint32_t a, uint32_t b)
{
    /* (a*b)>>16 without a 64-bit product: split a into 16.16 halves. */
    uint32_t hi = a >> 16;
    uint32_t lo = a & 0xFFFFu;
    return hi * b + ((lo * (b >> 16))) + ((lo * (b & 0xFFFFu)) >> 16);
}

static uint32_t fx_div(uint32_t a, uint32_t b)
{
    /* (a<<16)/b via long division on the 48-bit numerator. */
    uint32_t q = 0;
    uint32_t r = 0;
    int i;
    for (i = 47; i >= 0; i--) {
        uint32_t bit = (i >= 16) ? ((a >> (i - 16)) & 1u) : 0u;
        r = (r << 1) | bit;
        if (r >= b) {
            r -= b;
            if (i < 32) {
                q |= (uint32_t)1u << i;
            }
        }
    }
    return q;
}

/* ------------------------------------------------------------------ */
/* 11. Bresenham line (0,0)-(11,7): point count and checksum.         */
/* ------------------------------------------------------------------ */
static uint32_t bresenham_checksum(void)
{
    int x0 = 0, y0 = 0;
    const int x1 = 11, y1 = 7;
    int dx = x1 - x0;
    int dy = -(y1 - y0);
    int err = dx + dy;
    uint32_t points = 0;
    uint32_t sum = 0;
    for (;;) {
        points++;
        sum += (uint32_t)(x0 * 31 + y0);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0++; }
            if (e2 <= dx) { err += dx; y0++; }
        }
    }
    return (points == 12u) ? sum : 0u;
}

/* ------------------------------------------------------------------ */

int main(void)
{
    g_pass = 0;
    g_fail = 0;
    print_str("AMINDS 68000 CPU TEST SUITE\n");

    report("01 factorial-iter-12", fact_iter(12), 479001600u);
    report("02 factorial-rec-10", fact_rec(10), 3628800u);
    report("03 gcd-1071-462", gcd(1071u, 462u), 21u);
    report("04 gcd-240-46368", gcd(240u, 46368u), 48u);
    report("05 sieve-count-1000", sieve_count(1000u), 168u);
    report("06 sieve-sum-100", sieve_sum(100u), 1060u);
    report("07 quicksort-checksum", qsort_checksum(), 48814u);
    report("08 lcg-1000", lcg_run(12345u, 1000u), 0x14E875E1u);
    report("09 ackermann-3-3", ackermann(3u, 3u), 61u);
    report("10 fixed16.16-muldiv",
           (fx_mul(0x00038000u, 0x00024000u) == 0x0007E000u
                && fx_div(0x0007E000u, 0x00024000u) == 0x00038000u) ? 1u : 0u,
           1u);
    report("11 bresenham-0-0-11-7", bresenham_checksum(), 2088u);

    print_str("RESULT: ");
    print_u32(g_pass);
    uart_putc('/');
    print_u32(g_pass + g_fail);
    print_str(g_fail == 0 ? " PASS\n" : " FAIL\n");
    return (int)g_fail;
}
