/*
 * substrate_probe.c - R0534 (SMP Substrate), the read-only probe of the
 * firmware's state on core 0.
 *
 * WHAT IT IS. A function boot.S calls, on the primary core, at the exception
 * level the firmware left, BEFORE boot.S's first write at EL2, only in an image
 * built with AMINDS_SUBSTRATE_PROBE=ON (default OFF: then none of this is in
 * any image). It prints the values of the registers R0533's hypotheses about
 * the firmware's state rest on, then returns, and the boot continues as it does
 * today. Specification: releases/R0534_Substrate_Probe/specs/substrate_probe.md
 * revision 2 (cited "spec n"); every register and offset is a row of
 * docs/gate0_research.md section 2.
 *
 * WHAT IT MAY DO (invariant I2, spec 1). System registers: `mrs`, `isb`, and
 * exactly one `msr`, CSSELR_EL1 (a cache selector, written 0, 1, 2 and then
 * restored). Memory: 32/64-bit `ldr` in inline assembly, never a C dereference
 * (address 0 is read; a null dereference is undefined behaviour the optimiser
 * may rewrite). Stores: this translation unit makes none but its own stack
 * frame's - it builds no character buffer, owns no static variable (every MMIO
 * and ring store happens in uart0.c). The unit is compiled -fno-lto (the board
 * CMakeLists.txt) so that tests/check_substrate_probe.sh R9 can read its object.
 *
 * ORDER (spec 2.3, C4): Class A (cannot trap, sources read), then the memory
 * words, then the containment blocks from the least to the most doubtful - B2
 * the GIC window, B3 CPTR_EL2/CPACR_EL1 (CPTR_EL3.TCPAC), B1 the
 * implementation-defined registers. A marker and a flush into the UART FIFO
 * precede every Class B read and every Class A group, so a hang names itself.
 *
 * NO STUB OR FIRMWARE BYTE IS PRINTED BEYOND 0xD8-0xFF (invariant I7, BL-1):
 * the rest of the low 512 bytes appear only as FNV-1a 64 digests.
 *
 * Includes <stdint.h> and "uart0.h" only (I3): no machine header.
 */
#include <stdint.h>
#include "uart0.h"
#include "substrate_probe.h"

/* ------------------------------------------------------------------ constants */

/* The GIC-400 window on the BCM2711 (spec 2.3; S4 6.5.1 and S2a Table 3-1). */
#define SP_GICD_BASE   0xFF841000u
#define SP_GICC_BASE   0xFF842000u
#define SP_GICD_CTLR   0x000u
#define SP_GICD_TYPER  0x004u
#define SP_GICD_IIDR   0x008u
#define SP_GICC_CTLR   0x000u
#define SP_GICC_PMR    0x004u
#define SP_GICC_IIDR   0x0FCu

/* FNV-1a, 64 bits (spec 2.3): the offset basis and the prime. */
#define SP_FNV_BASIS   0xCBF29CE484222325ull
#define SP_FNV_PRIME   0x100000001B3ull

/* The 20 ms wait after the last line (spec 2.3 step 9): 1/50 of a second of
 * the generic timer; the frequency is the CNTFRQ_EL0 read in step id, or the
 * board's 54 MHz if that read 0. */
#define SP_WAIT_NUM    1u
#define SP_WAIT_DEN    50u
#define SP_FREQ_DEFAULT 54000000u

/* ---------------------------------------------------------------------- seams */

typedef enum { SP_MIDR, SP_MPIDR, SP_CNTFRQ, SP_CNTPCT, SP_SCTLR_EL2, SP_HCR_EL2,
               SP_CPTR_EL2, SP_ACTLR_EL2, SP_CPACR_EL1, SP_CLIDR, SP_CCSIDR, SP_CBAR,
               SP_CSSELR, SP_CPUECTLR, SP_CPUACTLR, SP_L2CTLR } sp_reg_t;

#ifdef SP_HOST_SEAM
/* The host test supplies these (spec 6.3). */
uint64_t sp_rd_sysreg(sp_reg_t r);
void     sp_wr_csselr(uint64_t v);
uint32_t sp_rd32(uintptr_t addr);
uint64_t sp_rd64(uintptr_t addr);
#else
/* noinline, noclone: each accessor is one out-of-line function, so that the
 * object holds exactly one `mrs` per register read (R9d counts them). The
 * skip tokens remove a register's case, hence its `mrs`, from the build. */
#define SP_SEAM static __attribute__((noinline, noclone))

SP_SEAM uint64_t sp_rd_sysreg(sp_reg_t r)
{
    uint64_t v = 0u;
    switch (r) {
    case SP_MIDR:     __asm__ volatile("mrs %0, midr_el1" : "=r"(v)); break;
    case SP_MPIDR:    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(v)); break;
    case SP_CNTFRQ:   __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v)); break;
    case SP_CNTPCT:   __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v)); break;
    case SP_SCTLR_EL2: __asm__ volatile("mrs %0, sctlr_el2" : "=r"(v)); break;
    case SP_HCR_EL2:  __asm__ volatile("mrs %0, hcr_el2" : "=r"(v)); break;
#ifndef AM_SP_SKIP_CPTR
    case SP_CPTR_EL2: __asm__ volatile("mrs %0, cptr_el2" : "=r"(v)); break;
#endif
    case SP_ACTLR_EL2: __asm__ volatile("mrs %0, actlr_el2" : "=r"(v)); break;
#ifndef AM_SP_SKIP_CPACR
    case SP_CPACR_EL1: __asm__ volatile("mrs %0, cpacr_el1" : "=r"(v)); break;
#endif
    case SP_CLIDR:    __asm__ volatile("mrs %0, clidr_el1" : "=r"(v)); break;
    case SP_CCSIDR:   __asm__ volatile("mrs %0, ccsidr_el1" : "=r"(v)); break;
#ifndef AM_SP_SKIP_CBAR
    case SP_CBAR:     __asm__ volatile("mrs %0, s3_1_c15_c3_0" : "=r"(v)); break;
#endif
    case SP_CSSELR:   __asm__ volatile("mrs %0, csselr_el1" : "=r"(v)); break;
#ifndef AM_SP_SKIP_CPUECTLR
    case SP_CPUECTLR: __asm__ volatile("mrs %0, s3_1_c15_c2_1" : "=r"(v)); break;
#endif
#ifndef AM_SP_SKIP_CPUACTLR
    case SP_CPUACTLR: __asm__ volatile("mrs %0, s3_1_c15_c2_0" : "=r"(v)); break;
#endif
#ifndef AM_SP_SKIP_L2CTLR
    case SP_L2CTLR:   __asm__ volatile("mrs %0, s3_1_c11_c0_2" : "=r"(v)); break;
#endif
    default:          break;
    }
    return v;
}

/* The ONLY write the probe makes to a system register (spec 1, I2). */
SP_SEAM void sp_wr_csselr(uint64_t v)
{
    __asm__ volatile("msr csselr_el1, %0" : : "r"(v) : "memory");
    __asm__ volatile("isb" : : : "memory");
}

SP_SEAM uint32_t sp_rd32(uintptr_t addr)
{
    uint32_t v;
    __asm__ volatile("ldr %w0, [%1]" : "=r"(v) : "r"(addr) : "memory");
    return v;
}

SP_SEAM uint64_t sp_rd64(uintptr_t addr)
{
    uint64_t v;
    __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(addr) : "memory");
    return v;
}
#endif /* SP_HOST_SEAM */

/* -------------------------------------------------------------------- output */

#define SP_MAYBE_UNUSED __attribute__((unused))

static void sp_pfx(void)
{
    uart0_puts("[SUBSTRATE] ");
}

/* `digits` hexadecimal digits, uppercase, fixed width, no prefix. One
 * uart0_putc per character: the unit builds no buffer (spec 2.3). */
static void sp_hexn(uint64_t v, unsigned digits)
{
    unsigned i = digits;
    while (i > 0u) {
        i = i - 1u;
        uart0_putc("0123456789ABCDEF"[(v >> (4u * i)) & 0xFu]);
    }
}

static void sp_hex(uint64_t v, unsigned digits)
{
    uart0_puts("0x");
    sp_hexn(v, digits);
}

static void sp_dec(uint64_t v)
{
    uint64_t d = 1u;
    while (v / d >= 10u) {
        d = d * 10u;
    }
    for (;;) {
        uart0_putc((char)('0' + (char)(v / d)));
        v = v % d;
        if (d == 1u) {
            break;
        }
        d = d / 10u;
    }
}

static void sp_step(const char *id)
{
    sp_pfx();
    uart0_puts("step ");
    uart0_puts(id);
    uart0_puts("\n");
}

SP_MAYBE_UNUSED static void sp_skipped(const char *name)
{
    sp_pfx();
    uart0_puts("skipped: ");
    uart0_puts(name);
    uart0_puts(" (build option)\n");
}

/* Class B markers (spec 3.1). Each is unused when every read it serves is
 * skipped, and sp_skipped is unused when none is (-Wunused-function must stay
 * clean under every combination of skip tokens, spec 2.3). */

SP_MAYBE_UNUSED static void sp_marker_gic(const char *name, uint32_t base)
{
    sp_pfx();
    uart0_puts("reading ");
    uart0_puts(name);
    uart0_puts(" at ");
    sp_hex(base, 8);
    uart0_puts(" - the output stops here if the window did not answer\n");
}

SP_MAYBE_UNUSED static void sp_marker_b3(const char *name)
{
    sp_pfx();
    uart0_puts("reading ");
    uart0_puts(name);
    uart0_puts(" - the output stops here if the read trapped to EL3 (R-PROBE-TCPAC)\n");
}

SP_MAYBE_UNUSED static void sp_marker_b1(const char *name)
{
    sp_pfx();
    uart0_puts("reading ");
    uart0_puts(name);
    uart0_puts(" - the output stops here if the read trapped (R-PROBE-TRAP)\n");
}

/* ---------------------------------------------------------------- the digest */

/* One byte of FNV-1a 64: h = (h XOR b) * prime (mod 2^64). */
static uint64_t sp_fnv1a_byte(uint64_t h, uint32_t b)
{
    h = h ^ (uint64_t)(b & 0xFFu);
    h = h * SP_FNV_PRIME;
    return h;
}

/* The digest of [start, start+len) read as 32-bit words, each word's bytes in
 * little-endian order (the memory's own byte order). len is a multiple of 4. */
static uint64_t sp_digest_window(uintptr_t start, unsigned len)
{
    uint64_t h = SP_FNV_BASIS;
    uintptr_t a = start;
    uintptr_t end = start + len;
    uint32_t w;
    unsigned k;
    while (a < end) {
        w = sp_rd32(a);
        for (k = 0u; k < 4u; k++) {
            h = sp_fnv1a_byte(h, w >> (8u * k));
        }
        a = a + 4u;
    }
    return h;
}

/* The fifteen windows (spec 2.3): 0x000 0x020 0x040 0x060 0x080 0x0A0 of 32
 * bytes, 0x0C0 of 24 (to 0x0D7: 0x0D8-0x0FF are printed raw, not digested),
 * then 0x100 ... 0x1E0 of 32 bytes, eight of them. */
#define SP_NWIN 15u

static unsigned sp_win_start(unsigned n)
{
    if (n < 7u) {
        return n * 0x20u;
    }
    return 0x100u + (n - 7u) * 0x20u;
}

static unsigned sp_win_len(unsigned n)
{
    if (n == 6u) {
        return 24u;
    }
    return 32u;
}

/* CCSIDR_EL1 -> size in KiB: (NumSets+1) x (Associativity+1) x 64-byte lines
 * / 1024, NumSets = bits [27:13], Associativity = bits [12:3] (spec 3.1). */
static uint64_t sp_ccsidr_kib(uint64_t c)
{
    uint64_t sets = ((c >> 13) & 0x7FFFu) + 1u;
    uint64_t ways = ((c >> 3) & 0x3FFu) + 1u;
    return sets * ways * 64u / 1024u;
}

/* ------------------------------------------------------------------- class A */

/* step id: returns CNTFRQ_EL0 (the wait at the end uses it). */
static uint64_t sp_a_id(void)
{
    uint64_t midr, mpidr, freq;
    sp_step("id");
    uart0_tx_flush();
    midr = sp_rd_sysreg(SP_MIDR);
    mpidr = sp_rd_sysreg(SP_MPIDR);
    freq = sp_rd_sysreg(SP_CNTFRQ);
    sp_pfx();
    uart0_puts("id: midr=");
    sp_hex(midr, 16);
    uart0_puts(" mpidr=");
    sp_hex(mpidr, 16);
    uart0_puts(" cntfrq=");
    sp_dec(freq);
    uart0_puts("\n");
    return freq;
}

static void sp_a_el2(uint64_t entry_el)
{
    uint64_t sctlr, hcr, actlr;
    if (entry_el != 2u) {
        sp_pfx();
        uart0_puts("el2: not read (entry EL=");
        sp_dec(entry_el);
        uart0_puts(")\n");
        return;
    }
    sp_step("el2");
    uart0_tx_flush();
    sctlr = sp_rd_sysreg(SP_SCTLR_EL2);
    hcr = sp_rd_sysreg(SP_HCR_EL2);
    actlr = sp_rd_sysreg(SP_ACTLR_EL2);
    sp_pfx();
    uart0_puts("el2: sctlr=");
    sp_hex(sctlr, 16);
    uart0_puts(" hcr=");
    sp_hex(hcr, 16);
    uart0_puts(" actlr=");
    sp_hex(actlr, 16);
    uart0_puts("\n");
}

static void sp_a_cache(void)
{
    uint64_t clidr, saved, l1d, l1i, l2;
    sp_step("cache");
    uart0_tx_flush();
    clidr = sp_rd_sysreg(SP_CLIDR);
    saved = sp_rd_sysreg(SP_CSSELR);
    sp_wr_csselr(0u);
    l1d = sp_rd_sysreg(SP_CCSIDR);
    sp_wr_csselr(1u);
    l1i = sp_rd_sysreg(SP_CCSIDR);
    sp_wr_csselr(2u);
    l2 = sp_rd_sysreg(SP_CCSIDR);
    sp_wr_csselr(saved);
    sp_pfx();
    uart0_puts("cache: clidr=");
    sp_hex(clidr, 16);
    uart0_puts(" l1d=");
    sp_hex(l1d, 8);
    uart0_puts(" l1i=");
    sp_hex(l1i, 8);
    uart0_puts(" l2=");
    sp_hex(l2, 8);
    uart0_puts(" kib=");
    sp_dec(sp_ccsidr_kib(l1d));
    uart0_puts("/");
    sp_dec(sp_ccsidr_kib(l1i));
    uart0_puts("/");
    sp_dec(sp_ccsidr_kib(l2));
    uart0_puts("\n");
}

/* step mem: the approved raw words 0xD8-0xFF, then the fifteen digests. */
static void sp_a_mem(void)
{
    uint64_t d8, e0, e8, f0, h;
    uint32_t f8, fc;
    unsigned n;
    sp_step("mem");
    uart0_tx_flush();
    d8 = sp_rd64(0xD8u);
    e0 = sp_rd64(0xE0u);
    e8 = sp_rd64(0xE8u);
    f0 = sp_rd64(0xF0u);
    f8 = sp_rd32(0xF8u);
    fc = sp_rd32(0xFCu);
    sp_pfx();
    uart0_puts("spin: d8=");
    sp_hex(d8, 16);
    uart0_puts(" e0=");
    sp_hex(e0, 16);
    uart0_puts(" e8=");
    sp_hex(e8, 16);
    uart0_puts(" f0=");
    sp_hex(f0, 16);
    uart0_puts("\n");
    sp_pfx();
    uart0_puts("fw: f8=");
    sp_hex(f8, 8);
    uart0_puts(" fc=");
    sp_hex(fc, 8);
    uart0_puts("\n");
    for (n = 0u; n < SP_NWIN; n++) {
        h = sp_digest_window(sp_win_start(n), sp_win_len(n));
        sp_pfx();
        uart0_puts("dig ");
        sp_hexn(sp_win_start(n), 3);
        uart0_puts(" +");
        sp_dec(sp_win_len(n));
        uart0_puts(": ");
        sp_hex(h, 16);
        uart0_puts("\n");
    }
}

/* ------------------------------------------------------------------- class B */

/* B2: the GIC window. */
static void sp_b_gicd(void)
{
#ifdef AM_SP_SKIP_GICD
    sp_skipped("GICD");
#else
    uint32_t c, t, i;
    sp_marker_gic("GICD", SP_GICD_BASE);
    uart0_tx_flush();
    c = sp_rd32(SP_GICD_BASE + SP_GICD_CTLR);
    t = sp_rd32(SP_GICD_BASE + SP_GICD_TYPER);
    i = sp_rd32(SP_GICD_BASE + SP_GICD_IIDR);
    sp_pfx();
    uart0_puts("gicd: ctlr=");
    sp_hex(c, 8);
    uart0_puts(" typer=");
    sp_hex(t, 8);
    uart0_puts(" iidr=");
    sp_hex(i, 8);
    uart0_puts("\n");
#endif
}

static void sp_b_gicc(void)
{
#ifdef AM_SP_SKIP_GICC
    sp_skipped("GICC");
#else
    uint32_t c, p, i;
    sp_marker_gic("GICC", SP_GICC_BASE);
    uart0_tx_flush();
    c = sp_rd32(SP_GICC_BASE + SP_GICC_CTLR);
    p = sp_rd32(SP_GICC_BASE + SP_GICC_PMR);
    i = sp_rd32(SP_GICC_BASE + SP_GICC_IIDR);
    sp_pfx();
    uart0_puts("gicc: ctlr=");
    sp_hex(c, 8);
    uart0_puts(" pmr=");
    sp_hex(p, 8);
    uart0_puts(" iidr=");
    sp_hex(i, 8);
    uart0_puts("\n");
#endif
}

/* B3: what CPTR_EL3.TCPAC can trap (G0 section 4). */
static void sp_b_cptr(uint64_t entry_el)
{
    if (entry_el != 2u) {
        sp_pfx();
        uart0_puts("cptr_el2: not read (entry EL=");
        sp_dec(entry_el);
        uart0_puts(")\n");
        return;
    }
#ifdef AM_SP_SKIP_CPTR
    sp_skipped("CPTR_EL2");
#else
    uint64_t v;
    sp_marker_b3("CPTR_EL2");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_CPTR_EL2);
    sp_pfx();
    uart0_puts("cptr_el2=");
    sp_hex(v, 8);
    uart0_puts("\n");
#endif
}

static void sp_b_cpacr(void)
{
#ifdef AM_SP_SKIP_CPACR
    sp_skipped("CPACR_EL1");
#else
    uint64_t v;
    sp_marker_b3("CPACR_EL1");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_CPACR_EL1);
    sp_pfx();
    uart0_puts("cpacr_el1=");
    sp_hex(v, 8);
    uart0_puts("\n");
#endif
}

/* B1: the implementation-defined registers. */
static void sp_b_cbar(void)
{
#ifdef AM_SP_SKIP_CBAR
    sp_skipped("CBAR_EL1");
#else
    uint64_t v;
    sp_marker_b1("CBAR_EL1");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_CBAR);
    sp_pfx();
    uart0_puts("cbar_el1=");
    sp_hex(v, 16);
    uart0_puts("\n");
#endif
}

static void sp_b_cpuectlr(void)
{
#ifdef AM_SP_SKIP_CPUECTLR
    sp_skipped("CPUECTLR_EL1");
#else
    uint64_t v;
    sp_marker_b1("CPUECTLR_EL1");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_CPUECTLR);
    sp_pfx();
    uart0_puts("cpuectlr=");
    sp_hex(v, 16);
    uart0_puts("\n");
#endif
}

static void sp_b_cpuactlr(void)
{
#ifdef AM_SP_SKIP_CPUACTLR
    sp_skipped("CPUACTLR_EL1");
#else
    uint64_t v;
    sp_marker_b1("CPUACTLR_EL1");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_CPUACTLR);
    sp_pfx();
    uart0_puts("cpuactlr=");
    sp_hex(v, 16);
    uart0_puts("\n");
#endif
}

static void sp_b_l2ctlr(void)
{
#ifdef AM_SP_SKIP_L2CTLR
    sp_skipped("L2CTLR_EL1");
#else
    uint64_t v;
    sp_marker_b1("L2CTLR_EL1");
    uart0_tx_flush();
    v = sp_rd_sysreg(SP_L2CTLR);
    sp_pfx();
    uart0_puts("l2ctlr=");
    sp_hex(v, 8);
    uart0_puts("\n");
#endif
}

/* The three CPU-control registers exist for the probe only at EL2. */
static void sp_b_cpu(uint64_t entry_el)
{
    if (entry_el != 2u) {
        sp_pfx();
        uart0_puts("cpu: not read (entry EL=");
        sp_dec(entry_el);
        uart0_puts(")\n");
        return;
    }
    sp_b_cpuectlr();
    sp_b_cpuactlr();
    sp_b_l2ctlr();
}

/* ------------------------------------------------------------------ the wait */

/* 20 ms on the generic timer, so the transmit FIFO has drained before the boot
 * proper re-initialises the UART (I5). */
static void sp_wait(uint64_t freq)
{
    uint64_t t0, ticks;
    if (freq == 0u) {
        freq = SP_FREQ_DEFAULT;
    }
    ticks = freq * SP_WAIT_NUM / SP_WAIT_DEN;
    t0 = sp_rd_sysreg(SP_CNTPCT);
    while ((sp_rd_sysreg(SP_CNTPCT) - t0) < ticks) {
    }
}

/* -------------------------------------------------------------------- the probe */

void substrate_probe(uint64_t entry_el)
{
    uint64_t freq;

    uart0_init();
    uart0_puts("\n=== Aminds IMAGE: " AMINDS_IMAGE_NAME " [" AMINDS_IMAGE_CONFIG "] ===\n");
    sp_pfx();
    uart0_puts("R0534 probe: core 0, entry EL=");
    sp_dec(entry_el);
    uart0_puts(", read-only\n");

    freq = sp_a_id();
    sp_a_el2(entry_el);
    sp_a_cache();
    sp_a_mem();

    sp_b_gicd();
    sp_b_gicc();

    sp_b_cptr(entry_el);
    sp_b_cpacr();

    sp_b_cbar();
    sp_b_cpu(entry_el);

    sp_pfx();
    uart0_puts("done\n");
    uart0_tx_flush();
    sp_wait(freq);
}
