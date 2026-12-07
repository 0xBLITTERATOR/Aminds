/*
 * mmu.h -- R0374. The target execution environment's memory system.
 *
 * Confined to src/hal/rpi4/ per ADR-0008; never included from
 * src/machine/.
 */
#ifndef AMINDS_HAL_RPI4_MMU_H
#define AMINDS_HAL_RPI4_MMU_H

#include <stdint.h>

/*
 * Builds a flat identity map, then enables the MMU, the data cache and
 * the instruction cache, in that order.
 *
 * WHY THIS IS NOT OPTIONAL, and why there is no cheaper version. Arm,
 * "Learn the architecture - AArch64 memory attributes and properties"
 * v2.0, verbatim: "When the MMU is disabled, all memory accesses are
 * treated as Device-nGnRnE memory type", and "The data cache has no
 * effect when the MMU is disabled."
 *
 * [Annotated by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12, D6.5: in a cores image (AMINDS_SMP_CORES, AM_CORES) am_machine_t
 * is 5,060,736 bytes - R0541's cells, pool and ring - and .bss grows by 3,574,784 bytes; main.c asserts both figures, each under its
 * configuration. The figures below are the default images'.]
 * [Annotated by ADR-0041 Amendment A1 (R0559), RATIFIED by Francesco 2026-11-15, D8 T6: am_chipset_t gains the deferred audio countdown's
 * two uint32_t fields at its end; the OFF machine is 1,486,048 bytes (+16), the cores machine is unchanged at 5,060,736 (the 8 bytes fall in
 * its padding), the compiler's figures. The layout's headroom: .bss grows by 16 bytes in a non-cores image and not at all in a cores
 * image; no mapped region's boundary depends on either (the figures are asserted in main.c and bounded by tools/check_rpi4_boot_image.sh).]
 * [Annotated by ADR-0023 Amendment A2 (R0563), RATIFIED by Francesco 2026-11-18: am_chipset_t gains the register-write window (seven fields,
 * +32) and am_bus_t the 68000's sample point (two uint64_t, +16); the OFF machine is 1,486,096 bytes (+48), the cores machine is unchanged at
 * 5,060,736 (the bytes fall in its padding), the compiler's figures. .bss grows by 48 bytes in a non-cores image and not at all in a cores
 * image; no mapped region's boundary depends on either.]
 * [Annotated by ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21: ipl_clock becomes the wiring pointer ipl_clock_src and
 * ipl_poll_cck goes (am_chipset_t 600 -> 592); the OFF machine is 1,486,080 bytes (-16), the cores machine is unchanged at 5,060,736, the
 * compiler's figures. .bss shrinks by 16 bytes in a non-cores image and does not move in a cores image; no mapped region's boundary
 * depends on either.]
 * [Annotated by R0565 (ADR-0011 Amendment A1, ADR-0087), RATIFIED by Francesco 2026-11-22: am_cpu_t gains cur_opcode and trace_pending
 * (96 -> 100); the OFF machine is 1,486,096 bytes (+16), the cores machine is unchanged at 5,060,736 (am_cia_t's two new fields sit in its
 * padding), the compiler's figures. .bss grows by 16 bytes in a non-cores image and does not move in a cores image; no mapped region's
 * boundary depends on either.]
 * [Annotated by ADR-0022 Amendment A1 (R0561), RATIFIED by Francesco 2026-11-15, at R0561's rebase onto main (2026-12-07): am_chipset_t gains
 * the CIAs' deferred E ticks' two uint32_t fields at its end (592 -> 600); the OFF machine is unchanged at 1,486,096, the cores machine at
 * 5,060,736 and the XD cores machine at 5,099,392 (the bytes fall in their padding); the XD machine without the cores (ADR-0092 D9.2) is
 * 1,524,720 bytes (+16, was 1,524,704), the compiler's figures. .bss grows by 16 bytes in that image only; no mapped region's boundary
 * depends on it.]
 * am_machine_t is 1,486,032 bytes since R0532 (ADR-0072 A2.D1: Denise's line buffers and the row ring's arrays 16-byte aligned,
 * +24) - it was 1,486,008 bytes since R0528 (ADR-0072: the presentation log
 * pointer in am_bus_t and Denise's RESET latch and row flag, +24) - it was
 * 1,485,984 bytes since R0526 (ADR-0066 A1: Denise's cursor
 * and ring flag, +8) - it was 1,485,976 bytes since R0521 (ADR-0069: the medium's
 * identity in am_drive_t and the field counter in am_bus_t, +16) - it was
 * 1,485,960 bytes since R0520 (ADR-0068: the line-attached
 * mirror and the step's close counters in am_bus_t, +8) - it was 1,485,952
 * bytes since R0519 (ADR-0067: Paula's output
 * process, her entry list in each line record and the persistent reset-only
 * digest list; main.c carries the arithmetic) - it was 1,484,184 bytes since
 * R0518 (ADR-0066: Denise's process, its two line records and the closed-line
 * FIFO) - and 1,333,128 bytes (R0498's 80 bytes of ADR-0045 A1 audio
 * output filter state on top of 1,333,048) - R0464 took it to 1,320,200 with the
 * disk FIFO, and R0462's am_drive_t added 12,848; R0467 (ADR-0061
 * Amendment A1) re-measured it at Gate 3 and it did NOT move, because
 * that amendment's three am_drive_t field changes are size-neutral by
 * construction (rot_cck -> rot_hold, uint8_t for uint8_t; and
 * next_boundary_cck replacing the removed cck, uint64_t for uint64_t,
 * both in the same positions) - (R0398: was 1,310,912 before
 * R0394 added the profile pointer, and 1,310,928 until the R0406-R0418
 * chipset releases grew it; R0426 added the blitter's eighty bytes,
 * R0427 Denise's playfield 5,616, R0428 Denise's sprites 1,872, R0429
 * Denise's two collision scalars 8, R0431 the master clock's three
 * interlace flops 8 - three bytes and five of alignment, am_timing_t
 * going 24 to 32 - R0436 the HAL display-sink hook 8, one pointer on
 * am_bus_t (ADR-0044 D2), and R0438 the HAL audio-sink hook 8, a second
 * pointer on am_bus_t (ADR-0046 D2), and R0443 the collision LUT's two
 * per-machine tables 320 - clx_cpf_lut[64] + clx_sp_lut[256] on
 * am_chipset_t (ADR-0051 D5), and R0446 the deferred Denise's pending
 * run and landing log 840 - four scalars plus den_defer_load_idx[64] and
 * den_defer_load_dat[64][6] on am_chipset_t (ADR-0054 D5/D6), and R0464
 * the disk controller's FIFO and write serializer clock 24 - nine fields
 * less the retired dsk_datpend, with dsk_lencnt widened to uint32_t, on
 * am_chipset_t (ADR-0031 Amendment A1, A1.2 item 1); the figure
 * is asserted in main.c,
 * which `verify` now compiles, rather than trusted here). Without translation tables every
 * load and store across it goes to DRAM unbuffered, un-gathered and in
 * strict order, whatever SCTLR_EL1.C says. The page tables are not an
 * optimisation layered on top of enabling the cache - they are the
 * mechanism by which the cache becomes reachable at all.
 */
void mmu_enable(void);

/* The physical address at and above which the BCM2711's peripherals
 * live in low-peripheral mode, and which therefore must be mapped
 * Device-nGnRnE. A UART mapped cacheable does not work. */
#define MMU_DEVICE_BASE 0xFE000000u

#endif
