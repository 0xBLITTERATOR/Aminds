/*
 * mmu.c -- R0374. Translation tables, memory attributes, MMU and caches
 * for the Raspberry Pi 4 (BCM2711) at EL1.
 *
 * Host-platform ground truth, per Manifest Sec 4.3.1 as amended on
 * 2026-08-25: Arm Architecture Reference Manual for A-profile (DDI
 * 0487) for the descriptor and system-register formats, and BCM2711 ARM
 * Peripherals for the peripheral window's base address.
 *
 * THE MAP IS FLAT AND IDENTITY. Virtual equals physical everywhere.
 * That is what the campaign brief expects and it is all this platform
 * needs: there is one address space, one core running C, and no
 * relocation. Anything more elaborate would be machinery without a case
 * (Manifest Sec 7.2).
 */
#include "mmu.h"
#include <stdint.h>
#include <stddef.h>
#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 7): the probe or the USB host */
#include "pcie_rpi4.h"   /* R0567 (ADR-0089 D3): the one definition of the PCIe path's addresses */
#endif

/* ---- MAIR_EL1: two attribute types, and only two ------------------ */

#define MAIR_ATTR_DEVICE_nGnRnE 0x00u  /* index 0 */
#define MAIR_ATTR_NORMAL_WB     0xFFu  /* index 1: Normal, Inner/Outer
                                        * Write-Back Non-transient,
                                        * Read-Allocate Write-Allocate */
#define MAIR_VALUE ((uint64_t)MAIR_ATTR_DEVICE_nGnRnE \
                    | ((uint64_t)MAIR_ATTR_NORMAL_WB << 8))

#define ATTR_IDX_DEVICE 0u
#define ATTR_IDX_NORMAL 1u

/* ---- Stage 1 descriptor fields (DDI 0487) ------------------------- */

#define DESC_TYPE_BLOCK  ((uint64_t)0x1)   /* bits [1:0] = 0b01 */
#define DESC_TYPE_TABLE  ((uint64_t)0x3)   /* bits [1:0] = 0b11 */

#define DESC_ATTRINDX(i) ((uint64_t)(i) << 2)
#define DESC_NS          ((uint64_t)1 << 5)
#define DESC_AP_RW_EL1   ((uint64_t)0 << 6)   /* read/write at EL1, no EL0 */
#define DESC_SH_NONE     ((uint64_t)0 << 8)
#define DESC_SH_INNER    ((uint64_t)3 << 8)
#define DESC_AF          ((uint64_t)1 << 10)  /* Access Flag: without it,
                                               * every access faults */
#define DESC_PXN         ((uint64_t)1 << 53)
#define DESC_UXN         ((uint64_t)1 << 54)

/* ---- TCR_EL1 ------------------------------------------------------ */

#define TCR_T0SZ(bits)  ((uint64_t)(64u - (bits)))  /* VA size in bits */
#define TCR_IRGN0_WBWA  ((uint64_t)1 << 8)
#define TCR_ORGN0_WBWA  ((uint64_t)1 << 10)
#define TCR_SH0_INNER   ((uint64_t)3 << 12)
#define TCR_TG0_4K      ((uint64_t)0 << 14)
#define TCR_EPD1        ((uint64_t)1 << 23)   /* TTBR1 unused: no walks */
#define TCR_IPS_40BIT   ((uint64_t)2 << 32)   /* BCM2711 is 40-bit PA */

#define VA_BITS 39u   /* 512 GB through TTBR0 - one level-1 table */

#define TCR_VALUE (TCR_T0SZ(VA_BITS) | TCR_IRGN0_WBWA | TCR_ORGN0_WBWA \
                   | TCR_SH0_INNER | TCR_TG0_4K | TCR_EPD1 | TCR_IPS_40BIT)

/* ---- SCTLR_EL1 ---------------------------------------------------- */

#define SCTLR_M ((uint64_t)1 << 0)   /* MMU enable */
#define SCTLR_C ((uint64_t)1 << 2)   /* data cache enable */
#define SCTLR_I ((uint64_t)1 << 12)  /* instruction cache enable */

/* ---- The tables --------------------------------------------------- */

#define ENTRIES 512u
#define GB (1024ull * 1024ull * 1024ull)
#define MB (1024ull * 1024ull)

/*
 * With a 39-bit VA and a 4 KiB granule, level 1 entries map 1 GiB and
 * level 2 entries map 2 MiB. Three 1 GiB blocks cover 0x0-0xBFFFFFFF as
 * Normal memory; the fourth gigabyte is split into 2 MiB blocks because
 * it contains BOTH RAM and the peripheral window, and a 1 GiB block
 * cannot describe both.
 */
static uint64_t g_level1[ENTRIES] __attribute__((aligned(4096)));
static uint64_t g_level2_top[ENTRIES] __attribute__((aligned(4096)));

static uint64_t normal_block(uint64_t pa)
{
    return pa | DESC_TYPE_BLOCK | DESC_ATTRINDX(ATTR_IDX_NORMAL)
              | DESC_AP_RW_EL1 | DESC_SH_INNER | DESC_AF | DESC_NS;
}

static uint64_t device_block(uint64_t pa)
{
    /* Device memory is never executed: PXN and UXN both set. Shareability
     * is not applicable to Device memory and is left at 0. */
    return pa | DESC_TYPE_BLOCK | DESC_ATTRINDX(ATTR_IDX_DEVICE)
              | DESC_AP_RW_EL1 | DESC_SH_NONE | DESC_AF | DESC_NS
              | DESC_PXN | DESC_UXN;
}

#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 7): the probe or the USB host */
/*
 * R0567 (ADR-0089 D3, RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; its Amends row 5): THE PROBE IMAGE'S TWO
 * DEVICE BLOCKS, every value derived from pcie_rpi4.h's one definition of each address (Gate 2 C-4). Nothing else of this file changes:
 * no new MAIR attribute (the two types above stay the only two), TCR_VALUE, VA_BITS, SCTLR and the enable sequence unchanged; the
 * tables are still built with the MMU off before mmu_enable and never modified after (ADR-0074 D4.5; R-SMP-MAPCOUPLE re-checked,
 * ADR-0089 D3.4). Default images do not define AM_USB_PROBE.
 */
#define USBP_RC_BLOCK_PA  (PCIE_RPI4_RC_BASE & ~(2ull * MB - 1ull))       /* 0xFD400000 */
#define USBP_L2_RC_INDEX  ((USBP_RC_BLOCK_PA - 3ull * GB) / (2ull * MB))  /* 490 */
#define USBP_WIN_BLOCK_PA (PCIE_RPI4_OUT_CPU & ~(GB - 1ull))              /* 0x600000000 */
#define USBP_L1_WIN_INDEX (USBP_WIN_BLOCK_PA / GB)                        /* 24 */
_Static_assert(USBP_L2_RC_INDEX == 490u, "R0567: the root complex's block is g_level2_top[490]");
_Static_assert(PCIE_RPI4_RC_BASE + PCIE_RPI4_RC_SIZE <= USBP_RC_BLOCK_PA + 2ull * MB, "R0567: the root complex's 0x9310 bytes lie in one 2 MiB block");
_Static_assert(USBP_RC_BLOCK_PA >= 3ull * GB && USBP_RC_BLOCK_PA < (uint64_t)MMU_DEVICE_BASE,
               "R0567: the entry is one of the fourth gigabyte's that the loop below sets Normal");
_Static_assert(PCIE_RPI4_OUT_CPU + PCIE_RPI4_OUT_SIZE <= USBP_WIN_BLOCK_PA + GB, "R0567: the outbound window lies in one 1 GiB block");
_Static_assert(USBP_L1_WIN_INDEX < ENTRIES && USBP_L1_WIN_INDEX != 64u && USBP_L1_WIN_INDEX >= 4u,
               "R0567: entry 24, beyond the RAM and the top gigabyte; entry 64 is the fault test's and stays invalid (R-SMP-MAPCOUPLE)");
#endif

static void build_tables(void)
{
    unsigned i;

    for (i = 0u; i < ENTRIES; i++) {
        g_level1[i] = 0u;      /* invalid */
        g_level2_top[i] = 0u;
    }

    /* 0x00000000 - 0xBFFFFFFF : three 1 GiB Normal blocks. */
    g_level1[0] = normal_block(0ull * GB);
    g_level1[1] = normal_block(1ull * GB);
    g_level1[2] = normal_block(2ull * GB);

    /* 0xC0000000 - 0xFFFFFFFF : 2 MiB blocks, split at the peripheral
     * base. Everything below MMU_DEVICE_BASE is RAM; everything at or
     * above it is MMIO and MUST be Device-nGnRnE. Getting this one line
     * wrong is the single most likely way for this release to produce
     * silence, because the PL011 is inside it. */
    for (i = 0u; i < ENTRIES; i++) {
        uint64_t pa = (3ull * GB) + ((uint64_t)i * 2ull * MB);

        g_level2_top[i] = (pa < (uint64_t)MMU_DEVICE_BASE)
                              ? normal_block(pa)
                              : device_block(pa);
    }
    g_level1[3] = (uint64_t)(uintptr_t)g_level2_top | DESC_TYPE_TABLE;
#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 7): the probe or the USB host */
    /* R0567 (ADR-0089 D3): the probe image only - the PCIe root complex's 2 MiB block and the 1 GiB block
     * holding the outbound window, Device-nGnRnE like every peripheral */
    g_level2_top[USBP_L2_RC_INDEX] = device_block(USBP_RC_BLOCK_PA);   /* 490: 0xFD400000 */
    g_level1[USBP_L1_WIN_INDEX]    = device_block(USBP_WIN_BLOCK_PA);  /* 24:  0x600000000 */
#endif
}

/*
 * Clean and invalidate the entire data cache, by set/way, across every
 * level the cache hierarchy reports.
 *
 * WHY CLEAN AND NOT MERELY INVALIDATE. The firmware loaded kernel8.img
 * into DRAM with its own caches enabled, so lines belonging to this very
 * image may still be dirty. A bare invalidate would discard them and we
 * would execute a partially stale image. Cleaning first writes them
 * back; invalidating then guarantees the cold start the enable sequence
 * assumes.
 */
static void dcache_clean_invalidate_all(void)
{
    uint64_t clidr;
    unsigned level;

    __asm__ volatile("dsb sy" ::: "memory");
    __asm__ volatile("mrs %0, clidr_el1" : "=r"(clidr));

    for (level = 0u; level < 7u; level++) {
        unsigned type = (unsigned)((clidr >> (level * 3u)) & 7u);
        uint64_t ccsidr;
        unsigned line_size;
        unsigned ways;
        unsigned sets;
        unsigned way_shift;
        unsigned w;

        if (type < 2u) {
            continue;          /* no data or unified cache at this level */
        }

        __asm__ volatile("msr csselr_el1, %0" :: "r"((uint64_t)(level << 1)));
        __asm__ volatile("isb" ::: "memory");
        __asm__ volatile("mrs %0, ccsidr_el1" : "=r"(ccsidr));

        line_size = (unsigned)(ccsidr & 7u) + 4u;          /* log2(bytes) */
        ways = (unsigned)((ccsidr >> 3) & 0x3FFu) + 1u;
        sets = (unsigned)((ccsidr >> 13) & 0x7FFFu) + 1u;

        /* Way field sits at the top of the register: 32 - log2(ways). */
        way_shift = 32u;
        {
            unsigned v = ways - 1u;
            while (v != 0u) {
                way_shift--;
                v >>= 1;
            }
        }

        for (w = 0u; w < ways; w++) {
            unsigned s;
            for (s = 0u; s < sets; s++) {
                uint64_t sw = ((uint64_t)w << way_shift)
                            | ((uint64_t)s << line_size)
                            | ((uint64_t)level << 1);
                __asm__ volatile("dc cisw, %0" :: "r"(sw) : "memory");
            }
        }
    }

    __asm__ volatile("dsb sy" ::: "memory");
    __asm__ volatile("isb" ::: "memory");
}

void mmu_enable(void)
{
    uint64_t sctlr;

    build_tables();

    /* The tables were written with the MMU off, so those stores went
     * straight to DRAM as Device-nGnRnE. The barrier is still required:
     * the table walker is a separate observer. */
    __asm__ volatile("dsb ishst" ::: "memory");

    dcache_clean_invalidate_all();

    __asm__ volatile("tlbi vmalle1" ::: "memory");
    __asm__ volatile("ic iallu" ::: "memory");
    __asm__ volatile("dsb ish" ::: "memory");
    __asm__ volatile("isb" ::: "memory");

    __asm__ volatile("msr mair_el1, %0" :: "r"(MAIR_VALUE));
    __asm__ volatile("msr tcr_el1,  %0" :: "r"(TCR_VALUE));
    __asm__ volatile("msr ttbr0_el1, %0" :: "r"((uint64_t)(uintptr_t)g_level1));
    __asm__ volatile("isb" ::: "memory");

    __asm__ volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    sctlr |= SCTLR_M | SCTLR_C | SCTLR_I;
    __asm__ volatile("msr sctlr_el1, %0" :: "r"(sctlr) : "memory");
    __asm__ volatile("isb" ::: "memory");
}
