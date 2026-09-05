/*
 * guest.c -- R0375. R0362's timed 68000 guest, on the target.
 *
 * SAME BINARY, SAME MACHINE, DIFFERENT PLATFORM. Nothing else changed,
 * so any divergence in the output is a PORTING DEFECT and can be
 * nothing else. That is the whole design of this release.
 *
 * WHAT HAD TO BE PORTED, and it is two things rather than one. The
 * obvious half is the TRAP #15 hostcall service, which lives outside the
 * machine model (Manifest Sec 15.7) and whose target counterpart belongs
 * here. The half easy to forget is the MEASURING half: the host harness
 * also reads the machine's clock at each line and produces the
 * per-interval CCK figures that are the release's actual success
 * criterion. Without them the target would print twenty lines of text
 * and prove almost nothing.
 */
#include "guest.h"
#ifdef AM_RESEARCH_BUSY
/* research/RealTime_Fidelity_Recovery: the BUSY-machine guest image
 * (busy68k.bin) in place of R0362's idle rulez binary, so the target
 * measures the machine while a display, the Copper and audio are live
 * and the quiescence gates are disengaged. Never in a release image. */
#include "guest_image_busy.h"
#else
#include "guest_image.h"
#endif
#include "uart0.h"

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_cpu.h"
#include "aminds/am_timing.h"

#include <stdint.h>

/* R0359's hostcall micro-ABI and R0362's boot addresses, unchanged. */
#define HOSTSTUB_ADDRESS 0x00000FFCu
#define BOOT_SSP         0x00078000u
#define LOAD_ADDRESS     0x00000FFCu
#define ENTRY_ADDRESS    0x00001000u
#define STEP_CAP         400000000ull

#define EXPECTED_LINES 20
#define TARGET_CCK     ((uint64_t)2u * (uint64_t)AM_TIMING_CCK_HZ_PAL)
#define TOLERANCE_CCK  ((uint64_t)709u)

static char g_line[256];

/* ---- small formatters; the model's snprintf is not wanted here ---- */

static void put_dec_width(uint64_t v, int width)
{
    char tmp[24];
    int n = 0;
    int i;

    if (v == 0u) {
        tmp[n++] = '0';
    }
    while (v != 0u && n < 24) {
        tmp[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    }
    for (i = n; i < width; i++) {
        uart0_putc(' ');
    }
    while (n > 0) {
        n--;
        uart0_putc(tmp[n]);
    }
}

#ifdef AM_RESEARCH_VARIANT
#define AM_RESEARCH_STR(x) #x
#define AM_RESEARCH_STR2(x) AM_RESEARCH_STR(x)
#endif

#ifdef AM_RESEARCH_PMU
static void put_hex32(uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    int i;
    for (i = 28; i >= 0; i -= 4) {
        uart0_putc(digits[(v >> i) & 0xFu]);
    }
}
#endif

static void put_signed(int64_t v)
{
    if (v < 0) {
        uart0_putc('-');
        put_dec_width((uint64_t)(-v), 0);
    } else {
        uart0_putc('+');
        put_dec_width((uint64_t)v, 0);
    }
}

/* ---- the ARM generic timer: wall clock, and only wall clock -------- */

static uint64_t timer_now(void)
{
    uint64_t v;
    __asm__ volatile("isb" ::: "memory");
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

static uint64_t timer_hz(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

#ifdef AM_RESEARCH_PMU
/* ---- research/RealTime_Fidelity_Recovery: the A72 PMU, bounded to the
 * guest run, read through the architectural PMU registers (Arm ARM
 * DDI 0487, chapter D7 "The Performance Monitors Extension"; register
 * descriptions in D13). Two counter sets, chosen at build time, because
 * the A72 exposes six event counters plus the cycle counter (PMCR_EL0.N
 * is printed, not assumed). Event numbers are the Arm ARM's COMMON
 * architectural events (D7.10); whether this core implements each one
 * is read from PMCEID0_EL0 at run time and printed as a bitmap - the
 * capture carries its own proof.
 *
 * EL1 access needs MDCR_EL2.{TPM,TPMCR} clear and HPMN = N, done in
 * boot.S under the same macro before the drop to EL1. This code never
 * merges to main: it is an instrument for one Research session. */
#ifndef AM_RESEARCH_PMU_SET
#define AM_RESEARCH_PMU_SET 1
#endif
#if AM_RESEARCH_PMU_SET == 1
static const uint32_t k_pmu_events[6] = {
    0x08u, /* INST_RETIRED */
    0x10u, /* BR_MIS_PRED */
    0x12u, /* BR_PRED */
    0x03u, /* L1D_CACHE_REFILL */
    0x01u, /* L1I_CACHE_REFILL */
    0x17u  /* L2D_CACHE_REFILL */
};
static const char *k_pmu_names[6] = {
    "INST_RETIRED", "BR_MIS_PRED", "BR_PRED",
    "L1D_CACHE_REFILL", "L1I_CACHE_REFILL", "L2D_CACHE_REFILL"
};
#else
static const uint32_t k_pmu_events[6] = {
    0x13u, /* MEM_ACCESS */
    0x04u, /* L1D_CACHE */
    0x14u, /* L1I_CACHE */
    0x16u, /* L2D_CACHE */
    0x05u, /* L1D_TLB_REFILL */
    0x02u  /* L1I_TLB_REFILL */
};
static const char *k_pmu_names[6] = {
    "MEM_ACCESS", "L1D_CACHE", "L1I_CACHE",
    "L2D_CACHE", "L1D_TLB_REFILL", "L1I_TLB_REFILL"
};
#endif

static uint64_t pmu_read_ctr(unsigned i)
{
    uint64_t v = 0u;
    switch (i) {
    case 0u: __asm__ volatile("mrs %0, pmevcntr0_el0" : "=r"(v)); break;
    case 1u: __asm__ volatile("mrs %0, pmevcntr1_el0" : "=r"(v)); break;
    case 2u: __asm__ volatile("mrs %0, pmevcntr2_el0" : "=r"(v)); break;
    case 3u: __asm__ volatile("mrs %0, pmevcntr3_el0" : "=r"(v)); break;
    case 4u: __asm__ volatile("mrs %0, pmevcntr4_el0" : "=r"(v)); break;
    default: __asm__ volatile("mrs %0, pmevcntr5_el0" : "=r"(v)); break;
    }
    return v;
}

static void pmu_set_type(unsigned i, uint64_t t)
{
    switch (i) {
    case 0u: __asm__ volatile("msr pmevtyper0_el0, %0" :: "r"(t)); break;
    case 1u: __asm__ volatile("msr pmevtyper1_el0, %0" :: "r"(t)); break;
    case 2u: __asm__ volatile("msr pmevtyper2_el0, %0" :: "r"(t)); break;
    case 3u: __asm__ volatile("msr pmevtyper3_el0, %0" :: "r"(t)); break;
    case 4u: __asm__ volatile("msr pmevtyper4_el0, %0" :: "r"(t)); break;
    default: __asm__ volatile("msr pmevtyper5_el0, %0" :: "r"(t)); break;
    }
}

/* Session 2 (attribution.md Sec 7.4): the six event counters are 32
 * bits wide and wrapped many times over a 140 s run in session 1. Each
 * wrap sets the counter's bit in PMOVSSET/PMOVSCLR_EL0 (Arm ARM DDI
 * 0487, D13); the step loop polls that register every 4096 machine
 * steps - far more often than a counter can wrap twice (>= 2^32 events
 * at ~1000 cycles per colour clock is > 4 M colour clocks) - and adds
 * 2^32 per set bit to a software high word, then clears the bits. */
static uint64_t g_pmu_wraps[6];

static void pmu_poll_overflow(void)
{
    uint64_t ovs;
    unsigned i;
    __asm__ volatile("mrs %0, pmovsclr_el0" : "=r"(ovs));
    if ((ovs & 0x3Fu) == 0u) {
        return;
    }
    for (i = 0u; i < 6u; i++) {
        if ((ovs & (1u << i)) != 0u) {
            g_pmu_wraps[i]++;
        }
    }
    __asm__ volatile("msr pmovsclr_el0, %0" :: "r"(ovs & 0x3Fu));
}

/* ---- the VideoCore mailbox, property channel 8: three read-only
 * queries (BCM2711 firmware property interface as documented by the
 * Raspberry Pi firmware wiki: get clock rate 0x00030002, get max clock
 * rate 0x00030004, get throttled 0x00030046; clock id 3 = ARM). The
 * buffer is in .bss, 16-byte aligned, and the D-cache lines are cleaned
 * and invalidated around the call because the VideoCore reads RAM
 * behind the ARM's cache. Bounded polls: a silent firmware costs a
 * printed "no reply", never a hang. VERIFY on the board: this is the
 * first mailbox use in this codebase. */
#define MBOX_BASE   0xFE00B880u
#define MBOX_READ   (*(volatile uint32_t *)(uintptr_t)(MBOX_BASE + 0x00u))
#define MBOX_STATUS (*(volatile uint32_t *)(uintptr_t)(MBOX_BASE + 0x18u))
#define MBOX_WRITE  (*(volatile uint32_t *)(uintptr_t)(MBOX_BASE + 0x20u))
#define MBOX_FULL   0x80000000u
#define MBOX_EMPTY  0x40000000u

static volatile uint32_t g_mbox[16] __attribute__((aligned(16)));

static void mbox_cache_sync(void)
{
    uintptr_t a = (uintptr_t)g_mbox;
    __asm__ volatile("dc civac, %0" :: "r"(a) : "memory");
    __asm__ volatile("dc civac, %0" :: "r"(a + 32u) : "memory");
    __asm__ volatile("dsb sy" ::: "memory");
}

static int mbox_query(uint32_t tag, uint32_t id, uint32_t *out_a, uint32_t *out_b)
{
    uint32_t addr;
    uint32_t polls;
    g_mbox[0] = 8u * 4u;      /* buffer size in bytes */
    g_mbox[1] = 0u;           /* request */
    g_mbox[2] = tag;
    g_mbox[3] = 8u;           /* value buffer size */
    g_mbox[4] = 0u;           /* request/response code */
    g_mbox[5] = id;
    g_mbox[6] = 0u;
    g_mbox[7] = 0u;           /* end tag */
    mbox_cache_sync();
    addr = (uint32_t)((uintptr_t)g_mbox & 0xFFFFFFF0u) | 8u;
    for (polls = 0u; (MBOX_STATUS & MBOX_FULL) != 0u; polls++) {
        if (polls > 1000000u) { return 0; }
    }
    MBOX_WRITE = addr;
    for (polls = 0u; polls < 1000000u; polls++) {
        if ((MBOX_STATUS & MBOX_EMPTY) == 0u) {
            uint32_t r = MBOX_READ;
            if ((r & 0xFu) == 8u && (r & 0xFFFFFFF0u) == (addr & 0xFFFFFFF0u)) {
                mbox_cache_sync();
                if (g_mbox[1] == 0x80000000u) {
                    *out_a = g_mbox[5];
                    *out_b = g_mbox[6];
                    return 1;
                }
                return 0;
            }
        }
    }
    return 0;
}

static void pmu_print_clock(const char *when)
{
    uint32_t a = 0u, b = 0u;
    uart0_puts("CLOCK ");
    uart0_puts(when);
    uart0_puts(": ARM rate ");
    if (mbox_query(0x00030002u, 3u, &a, &b)) { put_dec_width(b, 0); } else { uart0_puts("no reply"); }
    uart0_puts(" Hz, max ");
    if (mbox_query(0x00030004u, 3u, &a, &b)) { put_dec_width(b, 0); } else { uart0_puts("no reply"); }
    uart0_puts(" Hz, throttled ");
    if (mbox_query(0x00030046u, 0u, &a, &b)) { put_hex32(a); } else { uart0_puts("no reply"); }
    uart0_puts(" (bit0 under-voltage now, bit1 freq capped now, bit2 throttled now, bits16-18 have occurred)\n");
}

static void pmu_start(void)
{
    uint64_t pmcr;
    uint64_t ceid0;
    unsigned i;

    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(pmcr));
    __asm__ volatile("mrs %0, pmceid0_el0" : "=r"(ceid0));
    uart0_puts("PMU: PMCR_EL0.N = ");
    put_dec_width((pmcr >> 11) & 0x1Fu, 0);
    uart0_puts(" event counters; PMCEID0_EL0 = ");
    put_hex32((uint32_t)(ceid0 & 0xFFFFFFFFu));
    uart0_puts(" (bit e set = common event e implemented)\n");
    for (i = 0u; i < 6u; i++) {
        /* evtCount only; count at EL1 and EL0 (P = U = 0). */
        pmu_set_type(i, (uint64_t)k_pmu_events[i]);
    }
    for (i = 0u; i < 6u; i++) {
        g_pmu_wraps[i] = 0u;
    }
    __asm__ volatile("msr pmovsclr_el0, %0" :: "r"((uint64_t)0xFFFFFFFFu));
    pmu_print_clock("at start");
    /* Enable the six event counters and the cycle counter. */
    __asm__ volatile("msr pmcntenset_el0, %0" :: "r"((uint64_t)0x8000003Fu));
    /* PMCR_EL0: E (enable) | P (reset event counters) | C (reset cycle
     * counter); LC set so PMCCNTR_EL0 is a 64-bit count. */
    pmcr = pmcr | 0x1u | 0x2u | 0x4u | 0x40u;
    __asm__ volatile("msr pmcr_el0, %0" :: "r"(pmcr));
    __asm__ volatile("isb" ::: "memory");
}

static void pmu_stop_and_print(uint64_t cck_total)
{
    uint64_t pmcr;
    uint64_t cycles;
    unsigned i;

    __asm__ volatile("isb" ::: "memory");
    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(pmcr));
    pmcr = pmcr & ~(uint64_t)0x1u;   /* E clear: freeze every counter */
    __asm__ volatile("msr pmcr_el0, %0" :: "r"(pmcr));
    __asm__ volatile("isb" ::: "memory");
    __asm__ volatile("mrs %0, pmccntr_el0" : "=r"(cycles));
    uart0_puts("PMU set ");
    put_dec_width((uint64_t)AM_RESEARCH_PMU_SET, 0);
    uart0_puts(" over the guest run (");
    put_dec_width(cck_total, 0);
    uart0_puts(" colour clocks):\n");
    uart0_puts("  CPU_CYCLES ");
    put_dec_width(cycles, 0);
    uart0_puts("  per CCK ");
    put_dec_width(cck_total ? cycles / cck_total : 0u, 0);
    uart0_putc('\n');
    pmu_poll_overflow();
    pmu_print_clock("at end");
    for (i = 0u; i < 6u; i++) {
        uint64_t v = pmu_read_ctr(i) + (g_pmu_wraps[i] << 32);
        uart0_puts("  ");
        uart0_puts(k_pmu_names[i]);
        uart0_putc(' ');
        put_dec_width(v, 0);
        uart0_puts("  per 1000 CCK ");
        put_dec_width(cck_total ? (v / cck_total) * 1000u + ((v % cck_total) * 1000u) / cck_total : 0u, 0);
        uart0_puts("  (wraps ");
        put_dec_width(g_pmu_wraps[i], 0);
        uart0_puts(")\n");
    }
}
#endif /* AM_RESEARCH_PMU */

/* ------------------------------------------------------------------ */

int guest_run(am_machine_t *m)
{
    unsigned char vector_image[8];
    uint64_t steps = 0;
    uint64_t previous_cck = 0;
    uint64_t t0;
    uint64_t t1;
    uint64_t hz;
    uint32_t address = LOAD_ADDRESS;
    unsigned i;
    int lines = 0;
    int line_len = 0;
    int failures = 0;

    if (am_machine_init(m) != AM_OK) {
        uart0_puts("[FAIL] am_machine_init\n");
        return 4;
    }

    /* The guest, byte-for-byte from kernel8.img - no filesystem here. */
    for (i = 0u; i < GUEST_IMAGE_SIZE; i++) {
        if (am_memory_storage_write8(&m->memory, address, k_guest_image[i]) != AM_OK) {
            uart0_puts("[FAIL] guest load failed\n");
            return 4;
        }
        address++;
    }

    /* The historical boot (R0357), exactly as the host harness performs it. */
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        uart0_puts("[FAIL] historical boot\n");
        return 4;
    }

    uart0_puts("R0362: two seconds of Amiga time is ");
    put_dec_width(TARGET_CCK, 0);
    uart0_puts(" colour clocks (tolerance +/- ");
    put_dec_width(TOLERANCE_CCK, 0);
    uart0_puts(")\n");
    uart0_puts("The first line proves life; the rest arrive about two seconds\n");
    uart0_puts("of Amiga time apart. If nothing appears for minutes, it is hung.\n\n");

    hz = timer_hz();
#ifdef AM_RESEARCH_PMU
    pmu_start();
#endif
    t0 = timer_now();

    while (!m->cpu.stopped) {
        if (steps++ >= STEP_CAP) {
            uart0_puts("[FAIL] step cap hit\n");
            return 3;
        }
        if (am_machine_step(m) != AM_OK) {
            uart0_puts("[FAIL] step failed\n");
            return 2;
        }
#ifdef AM_RESEARCH_PMU
        if ((steps & 4095u) == 0u) {
            pmu_poll_overflow();
        }
#endif
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            char c = (char)(m->cpu.d[0] & 0xFFu);

            if (line_len < (int)sizeof(g_line) - 1) {
                g_line[line_len++] = c;
            }
            if (c == '\n') {
                g_line[line_len] = '\0';
                lines++;

                /* The text, checked character by character against
                 * R0362's own expectation. */
                {
#ifdef AM_RESEARCH_BUSY
                    static const char expected[] = "Amind Busy!!\n";
#else
                    static const char expected[] = "Amind Rulez!!\n";
#endif
                    int k = 0;
                    int same = 1;
                    while (expected[k] != '\0') {
                        if (g_line[k] != expected[k]) { same = 0; break; }
                        k++;
                    }
                    if (!same || g_line[k] != '\0') {
                        uart0_puts("  [FAIL] line text differs\n");
                        failures++;
                    }
                }

                /* THE MEASURING HALF. Same format as the host harness,
                 * so the two are diffable line for line. */
                uart0_puts("  line ");
                put_dec_width((uint64_t)lines, 2);
                uart0_puts(" at cck ");
                put_dec_width(m->timing.cck, 10);
                if (lines == 1) {
                    uart0_puts(" (first line: no interval yet)\n");
                } else {
                    uint64_t delta = m->timing.cck - previous_cck;

                    if (delta > TARGET_CCK + TOLERANCE_CCK
                            || delta + TOLERANCE_CCK < TARGET_CCK) {
                        uart0_puts("\n  [FAIL] interval ");
                        put_dec_width(delta, 0);
                        uart0_puts(" cck out of tolerance\n");
                        failures++;
                    } else {
                        uart0_puts("  interval ");
                        put_dec_width(delta, 0);
                        uart0_puts(" cck  (");
                        put_signed((int64_t)delta - (int64_t)TARGET_CCK);
                        uart0_puts(" from two seconds)\n");
                    }
                }
                previous_cck = m->timing.cck;
                line_len = 0;
            }
        }
    }

    t1 = timer_now();

    if (lines != EXPECTED_LINES) {
        uart0_puts("  [FAIL] wrong number of lines\n");
        failures++;
    }

    uart0_puts("\n");
    put_dec_width((uint64_t)lines, 0);
    uart0_puts(" lines, ");
    put_dec_width(steps, 0);
    uart0_puts(" steps, ");
    put_dec_width(m->timing.cck, 0);
    uart0_puts(" colour clocks = ");
    /* Computed from the clock, never hardcoded: a hardcoded 38.000
     * would keep printing while the cck beside it drifted, which is
     * exactly the kind of quietly-wrong output Sec 7.2 forbids. */
    {
        uint64_t milli = (m->timing.cck * 1000u) / (uint64_t)AM_TIMING_CCK_HZ_PAL;

        put_dec_width(milli / 1000u, 0);
        uart0_putc('.');
        put_dec_width((milli % 1000u) / 100u, 0);
        put_dec_width((milli % 100u) / 10u, 0);
        put_dec_width(milli % 10u, 0);
    }
    uart0_puts(" s of Amiga time\n");

    /* ---- The measurement, with its configuration attached ----------
     * R0363's rule: a performance number is published WITH the build
     * configuration on the same line, because R0362 once published
     * 0.469x without saying it was a -O0 build. */
    {
        uint64_t ticks = t1 - t0;
        uint64_t ms = (hz != 0u) ? ((ticks * 1000u) / hz) : 0u;
        uint64_t amiga_ms = 38000u;
        uint64_t ratio_x100 = (ms != 0u) ? ((amiga_ms * 100u) / ms) : 0u;

        uart0_puts("host wall clock ");
        put_dec_width(ms / 1000u, 0);
        uart0_putc('.');
        put_dec_width((ms % 1000u) / 100u, 0);
        put_dec_width((ms % 100u) / 10u, 0);
        put_dec_width(ms % 10u, 0);
        uart0_puts(" s (generic timer at ");
        put_dec_width(hz, 0);
        uart0_puts(" Hz) -> this machine runs at ");
        put_dec_width(ratio_x100 / 100u, 0);
        uart0_putc('.');
        put_dec_width((ratio_x100 % 100u) / 10u, 0);
        put_dec_width(ratio_x100 % 10u, 0);
        uart0_puts("x real Amiga speed on a Raspberry Pi 4,\n");
        uart0_puts("built -O2, freestanding AArch64, MMU and both caches enabled.\n");
#ifdef AM_RESEARCH_VARIANT
        /* research/RealTime_Fidelity_Recovery: every attribution image
         * names itself in its own capture, so no two captures can be
         * confused after the fact (the R0363 rule, applied to variants). */
        uart0_puts("RESEARCH VARIANT: " AM_RESEARCH_STR2(AM_RESEARCH_VARIANT) "\n");
#endif
#ifdef AM_RESEARCH_PMU
        pmu_stop_and_print(m->timing.cck);
#endif
    }

    if (failures == 0) {
        uart0_puts("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    uart0_puts("=== RESULT: CHECKS FAILED ===\n");
    return 1;
}
