/*
 * main.c
 *
 * R0374 target-configuration entry point. Boots into the final
 * execution environment, links the Aminds machine model into
 * kernel8.img, initialises and resets a machine, and prints a result
 * that DISTINGUISHES SUCCESS FROM SILENCE.
 *
 * The boot trace below replaces the staged-release structure Francesco
 * struck out of the campaign brief. This release changes the execution
 * environment and links 55,096 new lines at once; if it produced
 * silence there would be a dozen candidate causes and no way to
 * separate them. So each stage announces itself, and WHERE THE OUTPUT
 * STOPS IS THE DIAGNOSIS.
 */
#include "uart0.h"
#include "mmu.h"
#include "guest.h"
#include "am_fb_rpi4.h"    /* R0436 (ADR-0044) - the VideoCore framebuffer sink */
#include "am_audio_rpi4.h" /* R0438 (ADR-0046) - the PWM audio device + ring    */
#include "am_pmu_rpi4.h"   /* R0460 (ADR-0057) - the shipped PMU instrument    */
#ifdef AM_CORES_C0P
#include "core0_probe.h"   /* R0562 (his Q2 a): the core-0 probe, AMINDS_CORE0_PROBE only */
#endif
#ifdef AM_CORES_K_PROBE
#include "board_cores.h"   /* R0558 (ADR-0085 A3 S1): the pace-wait bracket of the throttle loop */
#endif
#ifdef AMINDS_SMP
#include "smp_rpi4.h"      /* R0535 (ADR-0074) - the secondary release: ON images only */
#endif
#ifdef AMINDS_SMP_BARRIER
#include "smp_bar.h"       /* R0536 (ADR-0075) - the barrier instrument: AMINDS_SMP_BARRIER images only */
#endif
#ifdef AM_USB_PROBE
#include "usb_probe.h"     /* R0567 (ADR-0089 D6.4) - the USB board probe: AMINDS_USB_PROBE images only */
#endif
#ifdef AM_CORES_USB
#include "usb_boot.h"      /* R0568 (ADR-0090 D3, D13.7, D14) - the USB host's core-0 part: AMINDS_USB_HOST images only */
#include "smp_usb_ctx.h"   /* R0568 (ADR-0090 D3.2, D6.4) - core 3's descriptor and the shared cells */
#endif
#include "am_sd_rpi4.h"    /* R0463 (ADR-0059 D2/D3) - the EMMC2 block device */
#include "am_storage_rpi4.h" /* R0463 (ADR-0059 D4/D5/D6) - the storage file  */
#ifdef AMINDS_KICKSTART   /* the images without the ROM do not see these headers (their include path lacks src/hal): byte identity, KS-5.3(d) */
#include "am_sha256.h"        /* R0592 (ADR-0097 KS-2.6): the ROM's digest, computed on the board before the machine exists */
#include "am_kickstart_rom.h" /* R0592 (ADR-0097 KS-3, KS-8.5): the known list and the refusal messages */
#endif
#include "aminds/am_disk_medium.h" /* R0462 (ADR-0061 D1) - the diskette      */
#include "aminds/am_disk_io.h"     /* R0525 (ADR-0068 A2) - disk-image I/O: the host and machine halves */
#include "aminds/am_disk_swap.h"   /* R0529 (ADR-0071) - the swap's countdown: the drive stays empty for N fields */
#ifdef AM_ENGINE_PROFILE
#include "aminds/am_engine_profile.h"  /* research: per-engine accumulators   */
#endif

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_cpu.h"
#include "aminds/am_bus.h"
#include "aminds/am_present.h"   /* R0528 (ADR-0072): the presentation log */
#include "aminds/am_chipset.h"   /* R0532 (ADR-0072 A1.D3): the window constants fb_on_line reads */
#include "aminds/am_timing.h"   /* R0444: AM_TIMING_CCK_HZ_PAL (PAL colour clock) */
#include "aminds/am_input_bridge.h"
#include "aminds/am_kbd_model.h"
/* R0470: kbd_input_init / kbd_input_poll, the driver whose sink posts into
 * the model. main.c has carried am_input_bridge.h and am_kbd_model.h since
 * R0422 but never this one - because kbd_input.h DID NOT EXIST. The driver
 * shipped headerless, alone among this directory's units, since nothing
 * called it: kbd_input_init was dead code in every image. R0470 creates the
 * header (Gate 3 finding, recorded in the release document) and this is its
 * first consumer. */
#include "kbd_input.h"
#include "am_disk_outcome.h"   /* R0564 (ADR-0086 D7.2, D7.6): the drive word's values and the swap's outcomes, in every image */
#ifdef AM_CORES
#include "smp_den_ctx.h"   /* R0542 (ADR-0081 D2.4): the worker's descriptor - every cores image; outside the hash block */
#endif
#ifdef AM_CORES_FLIP_CAL
#include "flip_cal.h"      /* R0546 (ADR-0084 D9): the calibration image's core-0 program */
#endif
#ifdef AM_CORES_FLIP
#include "smp_flip_ctx.h"  /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"): the flip worker's descriptor, the cells, the Part A values */
#endif
#ifdef AMINDS_BOARD_HASH
/* R0522 (ADR-0070 D2, D4): the hash image's buffer, its build identity
 * (generated at build time) and the shared record unit's [BM] formatter */
#include "board_hash.h"
#include "am_build_identity.h"
#include "aminds/am_input_record.h"
#endif

#include <stdint.h>
#include <stddef.h>

void kernel_main(uint64_t entry_exception_level);

/*
 * ADR-0016 C10: on the target, machine instances live in static storage
 * or .bss, never on the 16 KiB stack link.ld reserves. am_machine_t is
 * 1,311,496 bytes. This declaration is where that written rule stops
 * being written and starts being linked.
 *
 * R0398 - THE FIGURE IS NOW ASSERTED, NOT WRITTEN DOWN. It was
 * 1,310,912 until R0394 added one pointer, and both this comment and
 * mmu.h's went on stating the old number: a safety-relevant figure
 * that nothing checked. The assertion below fails the build the next
 * time am_machine_t changes, which is the only way a number in a
 * comment stays true. Raised by ADR-0020's independent Gate 2 review,
 * finding F-3.
 *
 * ERRATUM 2026-09-02 - AN ASSERTION NOBODY EVALUATED IS A COMMENT.
 * The figure went from 1,310,928 to 1,311,416 across R0406-R0418, as
 * eleven chipset releases each grew am_chipset_t, and this assertion
 * did not fail once: it lives in the CROSS build, which host `verify`
 * never runs and which nothing ran between R0398 and Francesco's
 * R0422 hardware attempt. R0398's own remedy therefore had exactly the
 * defect it was written to cure, one level up. The repair is not a
 * bigger number - it is that tools/check_rpi4_driver_syntax.sh now
 * syntax-checks THIS FILE with the host compiler in freestanding mode,
 * inside `verify`, so the next struct growth fails a build somebody
 * actually runs. The figure below is measured, not carried forward:
 * aarch64-none-elf-gcc 15.2.1 and the host compiler agree on it.
 *
 * R0426: 1,311,416 -> 1,311,496, the blitter's own scalars
 * (ADR-0036 Decision 1: eighty bytes of am_chipset_t, no allocation
 * and no pointer). ADR-0036 D11's bounds do not list this file, and
 * they could not: the assertion below is what FORCES a struct growth
 * to be noticed, so a release that grows the struct must move the
 * figure or fail the freestanding check inside `verify` - the
 * erratum's own remedy working as intended. The deviation is recorded
 * in releases/R0426_Blitter/docs/gate3_implementation_notes.md.
 *
 * R0427: 1,311,496 -> 1,317,112, Denise's playfield state (ADR-0037
 * Decision 1: 5,616 bytes of am_chipset_t - two 912-entry line buffers
 * of 12-bit colour and six-bit planar code, the thirty-two colour
 * registers, the six serializers and their 64-bit histories, and the
 * boundary scalars; still no allocation and no pointer). ADR-0037 D8
 * DOES list this file and mmu.h, exactly because R0426 had to record
 * the omission as a deviation: the bounds now name the two places the
 * figure is written.
 *
 * R0428: 1,317,112 -> 1,318,984, Denise's SPRITE state (ADR-0038
 * Decision 1: 1,872 bytes of am_chipset_t - a third 912-entry line
 * buffer carrying one sprite-presence byte per hires period, 1,824
 * bytes, plus 48 for the eight channels' two 16-bit converters, bit
 * counter and held two-bit output; still no allocation and no pointer).
 * The ADR PREDICTED 1,318,984 and said the figure written here is the
 * COMPILER'S rather than the prediction - both terms are multiples of 8
 * and the struct's alignment is 8 by den_hist, so the two agree, and
 * the rule is what matters rather than the agreement. ADR-0038 D8 lists
 * this file and mmu.h, as ADR-0037 D8 did.
 *
 * R0429 (ADR-0039 D1) adds Denise's TWO COLLISION SCALARS - clxcon and
 * clxdat, four bytes of payload - and the figure below is again the
 * COMPILER'S: 1,318,992, which is eight more and not four, because the
 * two u16 sit between den_hist and bplcon1 and the struct's alignment
 * is 8. The prediction was "4 bytes of payload" and it is exactly that;
 * the SIZE is the compiler's arithmetic and is written here as read off
 * a failing build, per D1's own rule. ADR-0039 D5 lists this file and
 * mmu.h, as its two predecessors did.
 *
 * R0431 (ADR-0040 D1) is the first of these entries that does NOT grow
 * am_chipset_t: it adds THREE uint8_t TO am_timing_t - the LACE
 * request, the field flop (LOF) and the NTSC line flop - and the figure
 * below is the COMPILER'S again: 1,319,000, which is EIGHT more and not
 * three. am_timing_t goes 24 -> 32 because its alignment is 8 (uint64_t
 * cck) and the three bytes appended after `frame` do not fit the four
 * bytes of tail padding a 24-byte layout leaves. The prediction was
 * "three bytes plus padding"; the SIZE is read off a failing build, per
 * the rule R0428 wrote. ADR-0040 D6 lists this file. It does NOT list
 * mmu.h, which carries the same figure in prose - the assertion message
 * right below says to update both, so both are updated and the
 * discrepancy with D6's bounds is recorded as a deviation in
 * releases/R0431_Interlace_Timing/docs/gate3_implementation_notes.md.
 *
 * R0436 (ADR-0044 D2/D6) grows the struct for the FIRST time via a
 * POINTER on am_bus_t rather than payload on am_chipset_t or am_timing_t:
 * the optional HAL display-sink hook (const struct am_display_sink *).
 * 1,319,000 -> 1,319,008, eight more, one pointer, no allocation.
 *
 * R0438 (ADR-0046 D2/D6) grows it AGAIN by exactly one pointer, for the
 * same reason and in the same place: the optional HAL audio-sink hook
 * (const struct am_audio_sink *) on am_bus_t. 1,319,008 -> 1,319,016,
 * eight more, one pointer, no allocation. Both figures are read off the
 * failing freestanding check inside `verify`, per the rule R0428 wrote -
 * the erratum's own remedy working as intended. ADR-0046 D6 lists this
 * file and mmu.h among its bounds.
 *
 * R0443 (ADR-0051 D5) grows am_chipset_t by the collision LUT's two
 * per-machine tables (clx_cpf_lut[64] + clx_sp_lut[256] = 320 bytes of
 * uint8, no padding, declared after den_hist). 1,319,016 -> 1,319,336,
 * read off the failing freestanding check inside `verify`. ADR-0051 D5
 * lists this file, mmu.h and am_chipset.h among its bounds.
 *
 * R0446 (ADR-0054 D5/D6) grows am_chipset_t by the deferred Denise's
 * pending run and its landing log - den_defer_n/hpos0/vpos/nload plus
 * den_defer_load_idx[64] and den_defer_load_dat[64][6], declared after
 * den_hist - so am_chipset_t goes 8,376 -> 9,216 and the machine
 * 1,319,336 -> 1,320,176, 840 more. THE COMPILER'S FIGURE, measured at
 * Gate 3 and asserted here, never predicted (ADR-0054 D5's own
 * obligation). ADR-0054 D6 lists this file, mmu.h and am_chipset.h among
 * its bounds.
 *
 * R0464 (ADR-0031 Amendment A1, A1.2 item 1) grows am_chipset_t by the
 * disk controller's FIFO and its write serializer clock - nine fields
 * (dsk_fifo[3], dsk_fifo_n, dsk_wstarted, dsk_wser_cck, dsk_wser_run,
 * dsk_wout, dsk_wout_valid, dsk_overflows, dsk_underruns) minus the
 * retired dsk_datpend, with dsk_lencnt widened to uint32_t - so
 * am_chipset_t goes 9,216 -> 9,240 and the machine 1,320,176 ->
 * 1,320,200, TWENTY-FOUR more. THE COMPILER'S FIGURE, measured at Gate 3
 * and asserted here, never predicted (ADR-0054 D5's obligation, applied
 * again). A1.2 item 1 lists this file and mmu.h among its bounds.
 *
 * R0462 (ADR-0061, ratified) then adds the drive itself: am_drive_t is a
 * member of am_machine_t (D3.1), 12,840 bytes of which 12,784 is the track
 * buffer sized for NTSC's 6,392 words. The machine goes 1,320,200 ->
 * 1,333,048, 12,848 more - the drive plus eight of alignment. Again the
 * compiler's figure, measured at Gate 3 and asserted here. The medium is
 * NOT in this total: it is the caller's 901,120-byte object, reached by a
 * pointer (D1), which is why the machine grows by the drive alone.
 *
 * R0467 (ADR-0061 Amendment A1) re-measured this at its own Gate 3, as
 * ADR-0054 D5 obliges every release that touches the struct to do, and
 * THE FIGURE DID NOT MOVE. That is a measured result rather than an
 * omission: the amendment changes three am_drive_t fields and all three
 * are size-neutral by construction - rot_cck becomes rot_hold, uint8_t
 * for uint8_t in the same position, and next_boundary_cck replaces the
 * removed cck, uint64_t for uint64_t in the same position. The drive
 * stays 12,840 bytes and the machine 1,333,048.
 *
 * R0498 (ADR-0045 Amendment A1, ratified 2026-09-24) re-measured it at ITS
 * Gate 3, and this time the figure MOVED: 1,333,048 -> 1,333,128, exactly
 * the 80 bytes of the audio output filter's state (two sides x two biquads
 * x four int32 of x1/x2/y1/y2 = 64, plus two sides x two int32 for the real
 * pole = 16). Predicted from the field list and then confirmed by the
 * compiler, in that order - which is what ADR-0054 D5 asks for.
 *
 * R0518 (ADR-0066, Gate 3, 2026-10-03) moved it to 1,484,184: the chipset loses Denise's block (9,320 -> 640, -8,680), am_bus_t gains the record state (64 -> 152, +88: the record pool pointer and count, the deferred schedule's pending index, count and switch), and am_machine_t gains am_denise_t (15,696), two line records (2 x 6,440) and the closed-line FIFO (4,096 x 32 = 131,072): +151,056, predicted from the field lists and confirmed by the compiler.
 *
 * R0519 (ADR-0067, Gate 3, 2026-10-03) moved it to 1,485,952 (+1,768): the chipset loses the audio output filter state (640 -> 560, -80), am_bus_t gains Paula's pointer, the ring's read count and the delivering flag (152 -> 176, +24), each line record gains Paula's list and digest (6,440 -> 6,680, 2 x +240), am_den_closed_t gains Paula's digest at an unchanged 32 bytes (its fields reordered), and am_machine_t gains am_paula_t (312) and the persistent reset-only digest list (128 x 8 + its count, 1,032 with padding): predicted from the field lists and confirmed by the compiler; the disk-block offsets below did not move (the filter state was the struct's last member).
 *
 * R0520 (ADR-0068, Gate 3, 2026-10-03) moved it to 1,485,960 (+8): am_bus_t gains the line-attached mirror den_retain, the step's close counters step_close_any, step_close_k and step_close_first (176 -> 184, +8: two bytes in the padding after paula_delivering, then a uint32_t and a uint64_t); am_chipset_t gains the accumulated collision mask clx_merged at offset 556, inside its tail padding (560 -> 560, 0), so the disk-block offsets do not move; am_machine_t gains line_attached in the padding after n_reset_digests (0): predicted from the field lists and confirmed by the compiler.
 *
 * R0521 (ADR-0069, Gate 3, 2026-10-03) moved it to 1,485,976 (+16): am_drive_t gains the medium's identity medium_id, a uint64_t appended after next_boundary_cck (12,840 -> 12,848, +8), and am_bus_t gains the field counter fields_closed, a uint64_t appended after step_close_first (184 -> 192, +8); the chipset does not change, so the disk-block offsets asserted below do not move: predicted from the field lists and confirmed by the compiler.
 *
 * R0528 (ADR-0072, Gate 3, 2026-10-06) moved it to 1,486,008 (+24): am_bus_t gains the presentation log pointer pres, appended after fields_closed (192 -> 200, +8); am_denise_t gains the replay's RESET latch reset_instr_seen (15,704 -> 15,720, +16 with the alignment padding), whose two row slots each gain the flags byte (am_den_row_t 3,664 -> 3,672); the compiler's figure, equal to Gate 1's scratch-copy figure. (am_display_line_t gains flags too, 40 -> 48: a borrowed line on the stack, not in the machine.)
 *
 * R0526 (ADR-0066 Amendment A1, Gate 3, 2026-10-05) moved it to 1,485,984 (+8): am_denise_t gains the continuation's cursor and the ring's overflow flag and the row ring loses `valid` (15,696 -> 15,704, +8); am_den_record_t loses the cursor (size unchanged, 6,680); predicted from the compiler's figures for the Gate 0 prototype, re-measured at Gate 3 (am_den_row_t 3,672 -> 3,664, am_denise_t 15,704, am_machine_t 1,485,984, offsetof(am_den_record_t, digest) 32 before and after).
 *
 * R0532 (ADR-0072 Amendment A2.D1, Gate 3) moved it to 1,486,032 (+24): am_denise_t's three line buffers (den_line, den_code, den_spr) and the row ring's three arrays (am_den_row_t colour, code, spr) are declared _Alignas(16) so that the board's memcpy takes its 16-byte ldp/stp path (den_line 542 -> 544, den_code 4,190 -> 4,192, den_spr 6,014 -> 6,016, the ring 8,328 -> 8,336, am_den_row_t 3,672 -> 3,680, am_denise_t 15,720 -> 15,744, +24); am_present_log_t grows 962,608 -> 966,704 (+4,096) but is not in the machine, and am_machine_t itself becomes 16-aligned: the compiler's figure (aarch64-none-elf-gcc, equal to the host compiler's).
 *
 * R0559 (ADR-0041 Amendment A1 D2, D8 T6, Gate 3) moved it to 1,486,048 (+16): am_chipset_t gains the deferred audio countdown's two uint32_t fields aud_lazy_debt and aud_lazy_left after clx_merged, at its end (560 -> 568, +8; the disk-block offsets asserted below do not move), and the machine grows by 16 with the alignment of the member that follows the chipset; the cores machine (AM_CORES, 5,060,736) does NOT move - the 8 bytes fall in its existing padding: the compiler's figures (host gcc; the board compiler's are the image build's own assertions).
 *
 * R0563 (ADR-0023 Amendment A2, RATIFIED by Francesco 2026-11-18, Gate 3) moved it to 1,486,096 (+48): am_chipset_t gains the register-write window (three uint64_t ipl_clock, ipl_hold_until, ipl_poll_cck and four uint16_t masks and old values) after clx_merged and before R0559's two fields (568 -> 600, +32; the disk-block offsets asserted below do not move) and am_bus_t gains two uint64_t, cpu_req_cck and cpu_req_end, after external_ipl (200 -> 216, +16); the cores machine (AM_CORES, 5,060,736) does NOT move - the bytes fall in its existing padding (am_bus_t 528 -> 544 there): the compiler's figures (host gcc, both configurations; the board compiler's are the image build's own assertions).
 *
 * R0563 (ADR-0023 Amendment A3, RATIFIED by Francesco 2026-11-21, Gate 3 on A3) moved it to 1,486,080 (-16): am_chipset_t's uint64_t ipl_clock becomes the wiring pointer ipl_clock_src in the same place and ipl_poll_cck is deleted (600 -> 592, -8; ipl_clock_src at 560, ipl_hold_until at 568, the masks at 576, aud_lazy_debt at 584), and the machine moves by -16 with the alignment of the member that follows the chipset; the cores machine (AM_CORES, 5,060,736) does NOT move; am_bus_t is unchanged (216 / 544): the compiler's figures (host gcc 14.2, both configurations; the board compiler's are the image build's own assertions).
 *
 * R0565 (the games: ADR-0011 A1 and ADR-0087, RATIFIED by Francesco 2026-11-22, Gate 3) moved it to 1,486,096 (+16): am_cpu_t gains cur_opcode (uint16_t) and trace_pending (uint8_t) after reset_line (96 -> 100), and the machine moves by +16 with the alignment of the member that follows the CPU; am_cia_t gains sdr_out_left and sdr_out_pending (ADR-0022 A2) inside its tail padding (52 -> 52), so am_chipset_t (592) and the disk-block offsets asserted below do not move; am_bus_t is unchanged (216 / 544); the cores machine (AM_CORES, 5,060,736) does NOT move: the compiler's figures (host gcc 14.2, both configurations; the board compiler's are the image build's own assertions).
 * R0586 (the prefetch queue: ADR-0035 Amendment A1, CC-51, RATIFIED by Francesco 2026-12-12, Gate 3) moved it to 1,486,112 (+16): am_cpu_t gains pq_pc (uint32_t), pq_w[2] (uint16_t) and pq_valid (uint8_t) after trace_pending (100 -> 112 with the tail padding), and the machine moves by +16 with the alignment of the member that follows the CPU (Denise at 1,324,576, was 1,324,560); am_chipset_t, am_bus_t and the disk-block offsets asserted below do not move; the cores machine (AM_CORES, 5,060,736), the XD machine (1,524,720) and the cores XD machine (5,099,392) do NOT move: the compiler's figures (host gcc 14.2, the four configurations; the board compiler's are the image build's own assertions).
 *
 * The bound that actually matters is the second one: whatever the
 * struct's size, it must not fit the reserved stack, or ADR-0016 C10's
 * rule would be advice rather than arithmetic.
 */
#ifdef AM_CORES
/* R0542 (ADR-0081 D6.5, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; ADR-0080 D15.6): in a cores image
 * (AMINDS_SMP_CORES) the machine is built with AM_CORES and carries R0541's cells, pool and ring: 5,060,736 bytes, R0541's T-LAYOUT figure
 * (tests/machine/test_disk_drive.c pins the same ON figure on the host). The OFF figure below is unchanged. */
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D9.2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; his H1 a; ADR-0091 D3.4 annotated): an XD image's machine
 * carries ext[3] (three am_drive_t) and the bus's wiring: R0570's host layout figure (releases/R0570_External_Drives_Profile/docs/gate3/
 * hotloop_record.md), confirmed by the board compiler by this assertion at R0571's Gate 3. */
_Static_assert(sizeof(am_machine_t) == 5099392u,
               "am_machine_t (AM_CORES, AM_EXT_DRIVES) changed size: update the figure here, in mmu.h and in R0570's layout pins");
#else
_Static_assert(sizeof(am_machine_t) == 5060736u,
               "am_machine_t (AM_CORES) changed size: update the figure here, in mmu.h and in R0541's ON pins");
#endif
#else
#ifdef AM_EXT_DRIVES
_Static_assert(sizeof(am_machine_t) == 1524720u,   /* R0571 (ADR-0092 D9.2): the XD machine without AM_CORES, R0570's host figure [R0561's rebase, 2026-12-07 (ADR-0022 A1 D2: cia_lazy_debt, cia_lazy_left, +8 in am_chipset_t, 592 -> 600): was 1,524,704; the other three figures unchanged] */
               "am_machine_t (AM_EXT_DRIVES) changed size: update the figure in this comment and in mmu.h");
#else
_Static_assert(sizeof(am_machine_t) == 1486112u,   /* R0586 (ADR-0035 A1, CC-51): was 1,486,096 (R0565 (ADR-0011 A1, ADR-0087): was 1,486,080 (R0563 ADR-0023 A3: was 1,486,096 (R0563 ADR-0023 A2: was 1,486,048; R0559 ADR-0041 A1 D2: was 1,486,032; R0532 A2.D1: was 1,486,008) ) */
               "am_machine_t changed size: update the figure in this comment "
               "and in mmu.h, both of which state it (R0398/F-3)");
#endif
#endif

/*
 * R0464 - THE DISK BLOCK'S LAYOUT, asserted rather than assumed, which
 * is the obligation ADR-0031 Amendment A1 (A1.2 item 1) leaves to Gate 3
 * and the Gate 1 specification (Sec 1.1) repeats. It sits HERE, beside
 * the size assertion, because this is the file `verify` compiles for the
 * freestanding target: a host suite agreeing with itself about a struct
 * the image packs differently would prove nothing.
 *
 * The figures are the compiler's, read off at Gate 3. The ratified block
 * ran from 364 to 380 with one padding byte before ser_per at 382; it now
 * runs from 364 to 401, with two holes that are recorded rather than
 * removed: 374-375, where uint32_t dsk_lencnt follows the three uint16_t
 * registers, and 397, where uint16_t dsk_overflows follows
 * dsk_wout_valid. Both come from declaring the fields in the order the
 * ADR's own table gives them, which the specification makes binding -
 * two bytes are not worth a layout that no longer matches the document.
 *
 * R0518 (ADR-0066 D1): every figure below moved down by 88 bytes, the
 * compiler's measurement, because the Denise registers declared ahead of
 * the disk block - bplcon1/2, the colour table and clxcon among them -
 * left am_chipset_t for am_denise_t. The block's internal layout, both
 * holes included, is unchanged: 364 -> 276 and 384 -> 296, and so on.
 */
_Static_assert(offsetof(am_chipset_t, dsk_pt) == 276u
               && offsetof(am_chipset_t, dsk_len) == 280u
               && offsetof(am_chipset_t, dsk_sync) == 282u
               && offsetof(am_chipset_t, dsk_dat) == 284u
               && offsetof(am_chipset_t, dsk_lencnt) == 288u
               && offsetof(am_chipset_t, dsk_active) == 292u
               && offsetof(am_chipset_t, dsk_synced) == 293u
               && offsetof(am_chipset_t, dsk_byt) == 294u
               && offsetof(am_chipset_t, dsk_bytdata) == 295u,
               "R0416's nine disk scalars moved: dsk_lencnt is uint32_t since R0464 "
               "and dsk_datpend is retired (ADR-0031 Amendment A1, A1.2 item 1)");
_Static_assert(offsetof(am_chipset_t, dsk_fifo) == 296u
               && offsetof(am_chipset_t, dsk_fifo_n) == 302u
               && offsetof(am_chipset_t, dsk_wstarted) == 303u
               && offsetof(am_chipset_t, dsk_wser_cck) == 304u
               && offsetof(am_chipset_t, dsk_wser_run) == 305u
               && offsetof(am_chipset_t, dsk_wout) == 306u
               && offsetof(am_chipset_t, dsk_wout_valid) == 308u
               && offsetof(am_chipset_t, dsk_overflows) == 310u
               && offsetof(am_chipset_t, dsk_underruns) == 312u
               && offsetof(am_chipset_t, ser_per) == 314u,
               "R0464's nine FIFO and serializer-clock fields are declared in the "
               "specification's own table order, immediately after R0416's nine");
_Static_assert(sizeof(am_machine_t) > 16u * 1024u,
               "am_machine_t must not fit link.ld's 16 KiB stack - ADR-0016 C10 "
               "is arithmetic, not advice");

static am_machine_t g_machine;

/* Room for am_cpu_dump_state's three lines. */
static char g_dump[512];

/* ------------------------------------------------------------------ */

static void put_hex32(uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    int i;

    for (i = 7; i >= 0; i--) {
        uart0_putc(digits[(v >> (i * 4)) & 0xFu]);
    }
}

static void put_hex64(uint64_t v)
{
    put_hex32((uint32_t)(v >> 32));
    put_hex32((uint32_t)(v & 0xFFFFFFFFu));
}

static void put_dec(uint64_t v)
{
    char tmp[20];
    int n = 0;

    if (v == 0u) {
        uart0_putc('0');
        return;
    }
    while (v != 0u && n < 20) {
        tmp[n] = (char)('0' + (int)(v % 10u));
        n++;
        v /= 10u;
    }
    while (n > 0) {
        n--;
        uart0_putc(tmp[n]);
    }
}

#ifdef AMINDS_KICKSTART
/* R0550 (ADR-0058 A3.D5): the decimal printer am_fb_rpi4_geom_print takes (it is a driver function and knows no UART); the Kickstart stage only */
static void put_dec32(uint32_t v)
{
    put_dec((uint64_t)v);
}
#endif

/* R-PO: the drain callback guest_measure_busy calls periodically so the PWM
 * device consumes its ring during the timed run (opportunistic; the cost of
 * the tap+drain is what is being measured).
 * R0448: defined OUTSIDE the R-PO block since R0447 installs it as the
 * framebuffer driver's mailbox wait hook in the R0438 stage, which every
 * image runs - the engine-profile image included. R0447's last commit
 * left it inside and the profile cross build did not compile (erratum). */
static void audio_drain_cb(void *ctx)
{
    am_audio_rpi4_drain((am_audio_rpi4_t *)ctx);
}

/*
 * R0474, second cause - EVERY CORE WAIT DRAINS THE INPUT, the symmetric
 * half of R0453's rule that every core wait feeds the PWM FIFO.
 *
 * The first fix raised the drain to the audio producer's cadence and cut
 * the loss by ~90%, and the counter it added then showed exactly what
 * remained: ONE overrun per 5 s status line, +1 per line for 24 lines.
 * The status line is 305 characters on a POLLED UART - 26.5 ms of
 * spinning at 86.8 us/char - and at the firmware's 8 ms floor 16.5 bytes
 * arrive in that window, against a receive FIFO of 16. Nothing drained
 * it, because the TX wait hook fed the audio and nothing else.
 *
 * The same applies to every other wait the HAL owns: anything longer
 * than ~25.6 ms overflows at this traffic rate, and R0466 exists for a
 * write-back stop of 5.78 SECONDS.
 *
 * SAFE INSIDE A TRANSMIT SPIN, and the invariant is checked rather than
 * assumed: kbd_input_poll reads uart0_getc_nb only (kbd_input.c:101),
 * which never spins and never transmits, and nothing on the path -
 * the bridge, the keyboard model, the pointing model - prints or calls
 * uart0_. So this cannot re-enter the wait it is called from. (R0520,
 * ADR-0068 D4: the path now ends at the input port's push, which touches
 * no model and no machine state; the models are entered only at the
 * Kickstart loop's line boundary.)
 */
/* R0497: helpers the bring-up stages alone call. A bench image builds the
 * stages out (AMINDS_BRINGUP_STAGES off), so these are unreferenced there
 * and -Werror=unused-function would refuse the build; the attribute says
 * why they stay - one image builds them in, and the code is the same. */
#define AM_R0497_STAGE_HELPER __attribute__((unused))

static void hal_wait_cb(void *ctx)
{
    audio_drain_cb(ctx);    /* R0453: feed the PWM FIFO, FIRST */
    kbd_input_poll();       /* R0474: and drain the UART, for the same reason */
}


/* R0454 (ADR-0056 D8): the run's end, before any print - guest.c calls this
 * right after a paced run's loop (guest_set_run_end_hook), so D8's counters
 * and final_fill are snapshotted before the "[scale run]" / "[pacing run]"
 * line and everything after it run the producer through the UART's wait. */
static void audio_run_end_cb(void *ctx)
{
    am_audio_rpi4_window_snapshot((am_audio_rpi4_t *)ctx);
}

/* R0449: also compiled out of the Kickstart image, which compiles the R-PO
 * stages out (their only users; -Werror would reject them unused). */
#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)   /* the R-PO stage's own sinks; the stage is skipped in the research image */

/* R-PO: a display sink that reads NOTHING (the bus still calls
 * am_chipset_display_line and this on_line, but no pixels are copied), to
 * split the framebuffer cost into the per-line hook+accessor vs the actual
 * per-window copy (R0461: 640 periods x 2 rows, not 912 x 1 - R0550: the
 * presented rectangle is 672 periods wide since ADR-0058 A3, 640 on the
 * fallback - R0579, ADR-0058 A5: 784 columns, periods 186..907 of the row,
 * then the NEXT row's periods 0..29 (the tail), then 32 columns no sink
 * writes; 672 (tail 6) and 640 are the ladder's fall-backs -; both replicas
 * below present it by the shipped sink's helpers; the R-PO
 * stage runs its guests with LACE clear, so the shipped sink's woven path
 * of R0488 is never taken here and the progressive figure stands; R0581,
 * ADR-0058 A6: on the tall frame (784 x 572, the shipped image's first rung)
 * the rows are lines 29..312 through the same helpers, line 312 without a
 * tail and the two black lines below it never written, so a replica's
 * vertical extent is 284 lines, not 256). */
static void nullfill_on_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx;
    (void)line;
}
static void nullfill_on_frame(void *ctx)
{
    (void)ctx;
}

/* R-PO: an EFFICIENT framebuffer fill for the re-measure - the representative
 * shippable write path vs R0436's naive per-pixel VOLATILE loop. The volatile
 * in am_fb_rpi4's on_line forces one store per pixel and blocks the compiler
 * from batching/vectorising; a plain (non-volatile) uint32_t* fill lets it
 * emit wide stores. Coherency (a per-frame flush, or an uncached/DMA path) is
 * the display/pacing release's design choice; this measures the FILL cost, the
 * ~5.6% erosion's source. Does not touch the frozen R0436 sink. Writes the
 * corrected R-in-low-byte order (matches expand_12_to_xrgb8888).
 * R0488 (ADR-0058 A2): this replica keeps the PROGRESSIVE mapping,
 * `top = win_row * 2` and the double store, by decision - no R-PO guest
 * sets BPLCON0's LACE bit (guest_image_busy.h writes $1200, the others
 * touch no $DFF1xx), so the woven path the shipped fb_on_line gained is
 * never taken on this stage's workload, and its cost figures (ADR-0056
 * D8.6's +lut+audio bar) stay comparable. The replica residual
 * (PLATFORM_INPUT_MILESTONE_STATE.md) recorded its trigger as fired. */
static void efficient_on_line(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    uint32_t *row;
    uint32_t *row2;
    uint32_t x;
    uint32_t n;
    uint32_t win_row;
    uint32_t top;
    uint32_t first;
    uint32_t head;
    uint32_t tail;
    uint32_t fl;
    uint32_t nl;

    if (fb == NULL || !fb->ready || line == NULL) {
        return;
    }
    /*
     * R0461 (ADR-0058 D1/D3): the SAME crop as the shipped sink, to the
     * letter. This stage is a measurement replica; a replica that
     * presents a different rectangle measures a path that does not
     * ship, and ADR-0058 D4 declares such a reading VOID. The crop is
     * therefore part of the replica, not an optional extra.
     * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; spec FH-9.1):
     * the frame's lines through the same helpers (29..312 on the tall frame), and the tall frame's black at vpos 311 (FH-2.3b), progressive.
     */
    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);
    if (line->vpos < fl) {
        return;
    }
    win_row = (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);   /* R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; spec VA-8.1): the same rectangle as fb_on_line, by the same helpers - the head, the tail from the next row, the pad untouched */
    head = am_fb_rpi4_head_cols(fb);
    tail = am_fb_rpi4_tail_cols(fb);
    if (win_row > nl || (win_row == nl && (tail == 0u || am_fb_rpi4_tall(fb)))) {
        return;
    }
    if (tail != 0u && win_row != 0u && (win_row - 1u) * 2u + 1u < fb->height) {
        /* the tail: row w writes line w-1's columns [head, head + tail), its own periods 0..tail-1 (black past units), below the granted width */
        uint32_t nt = tail;
        uint32_t nu;

        row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row - 1u) * 2u) * fb->pitch) + head;
        row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
        if (head + nt > fb->width) {
            nt = (fb->width > head) ? fb->width - head : 0u;
        }
        nu = (line->units < nt) ? line->units : nt;
        for (x = 0u; x < nu; x++) {
            uint32_t c = (uint32_t)line->colour[x];
            uint32_t r = (c >> 8) & 0xFu;
            uint32_t g = (c >> 4) & 0xFu;
            uint32_t b = c & 0xFu;
            uint32_t v = (r | (r << 4)) | ((g | (g << 4)) << 8)
                       | ((b | (b << 4)) << 16);
            row[x] = v;
            row2[x] = v;
        }
        for (; x < nt; x++) {
            row[x] = 0u;
            row2[x] = 0u;
        }
    }
    if (win_row >= nl) {
        return;
    }
    if (am_fb_rpi4_tall(fb) && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {
        /* R0581 (FH-2.3b): line 311's tail and line 312's head black at the arrival of vpos 311, in every field; row 312 overwrites them */
        uint32_t nt = tail;
        uint32_t nh = (head < fb->width) ? head : fb->width;

        if (head + nt > fb->width) {
            nt = (fb->width > head) ? fb->width - head : 0u;
        }
        if (win_row * 2u + 1u < fb->height) {
            row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)(win_row * 2u) * fb->pitch) + head;
            row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
            for (x = 0u; x < nt; x++) {
                row[x] = 0u;
                row2[x] = 0u;
            }
        }
        if ((win_row + 1u) * 2u + 1u < fb->height) {
            row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row + 1u) * 2u) * fb->pitch);
            row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
            for (x = 0u; x < nh; x++) {
                row[x] = 0u;
                row2[x] = 0u;
            }
        }
    }
    top = win_row * 2u;
    if (top + 1u >= fb->height) {
        return;
    }
    n = 0u;
    if (line->units > first) {
        n = line->units - first;
    }
    if (n > head) {
        n = head;
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (uint32_t *)(void *)((uint8_t *)fb->base
                               + (uintptr_t)top * fb->pitch);
    row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
    for (x = 0u; x < n; x++) {
        uint32_t c = (uint32_t)line->colour[x + first];
        uint32_t r = (c >> 8) & 0xFu;
        uint32_t g = (c >> 4) & 0xFu;
        uint32_t b = c & 0xFu;
        uint32_t v = (r | (r << 4)) | ((g | (g << 4)) << 8)
                   | ((b | (b << 4)) << 16);

        row[x] = v;
        row2[x] = v;
    }
    for (; x < head && x < fb->width; x++) {
        row[x] = 0u;
        row2[x] = 0u;
    }
}

/* R0442 (ADR-0050 D4): the SAME efficient (non-volatile) fill as
 * efficient_on_line, differing ONLY in a table lookup replacing the inline
 * conversion - so +lut vs +fbeff isolates exactly the conversion-arithmetic
 * cost the colour LUT removes, one variable, identical store discipline. The
 * local g_rpo_lut mirrors the shipped am_fb_rpi4.c g_xrgb_lut (the host test
 * proves the shipped path byte-identical); it is filled once by fill_rpo_lut
 * before the measurement. The eight-band coherency stage renders through the
 * REAL shipped sink (am_fb_rpi4_sink -> fb_on_line -> g_xrgb_lut). */
static uint32_t g_rpo_lut[4096];
static void fill_rpo_lut(void)
{
    uint32_t c;
    for (c = 0u; c < 4096u; c++) {
        uint32_t r = (c >> 8) & 0xFu;
        uint32_t g = (c >> 4) & 0xFu;
        uint32_t b = c & 0xFu;
        g_rpo_lut[c] = (r | (r << 4)) | ((g | (g << 4)) << 8)
                       | ((b | (b << 4)) << 16);
    }
}
/* R0488 (ADR-0058 A2): progressive mapping kept by decision, as in
 * efficient_on_line above - the R-PO guests never set LACE. */
static void lut_on_line(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    uint32_t *row;
    uint32_t *row2;
    uint32_t x;
    uint32_t n;
    uint32_t win_row;
    uint32_t top;
    uint32_t first;
    uint32_t head;
    uint32_t tail;
    uint32_t fl;
    uint32_t nl;

    if (fb == NULL || !fb->ready || line == NULL) {
        return;
    }
    /*
     * R0461 (ADR-0058 D1/D3): the SAME crop as the shipped sink, to the
     * letter. This stage is a measurement replica; a replica that
     * presents a different rectangle measures a path that does not
     * ship, and ADR-0058 D4 declares such a reading VOID. The crop is
     * therefore part of the replica, not an optional extra.
     * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; spec FH-9.1):
     * the frame's lines through the same helpers (29..312 on the tall frame), and the tall frame's black at vpos 311 (FH-2.3b), progressive.
     */
    fl = am_fb_rpi4_first_line(fb);
    nl = am_fb_rpi4_lines(fb);
    if (line->vpos < fl) {
        return;
    }
    win_row = (uint32_t)(line->vpos - fl);
    first = am_fb_rpi4_pres_first(fb);   /* R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; spec VA-8.1): the same rectangle as fb_on_line, by the same helpers - the head, the tail from the next row, the pad untouched */
    head = am_fb_rpi4_head_cols(fb);
    tail = am_fb_rpi4_tail_cols(fb);
    if (win_row > nl || (win_row == nl && (tail == 0u || am_fb_rpi4_tall(fb)))) {
        return;
    }
    if (tail != 0u && win_row != 0u && (win_row - 1u) * 2u + 1u < fb->height) {
        /* the tail: row w writes line w-1's columns [head, head + tail), its own periods 0..tail-1 (black past units), below the granted width */
        uint32_t nt = tail;
        uint32_t nu;

        row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row - 1u) * 2u) * fb->pitch) + head;
        row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
        if (head + nt > fb->width) {
            nt = (fb->width > head) ? fb->width - head : 0u;
        }
        nu = (line->units < nt) ? line->units : nt;
        for (x = 0u; x < nu; x++) {
            uint32_t v = g_rpo_lut[line->colour[x] & 0x0FFFu];
            row[x] = v;
            row2[x] = v;
        }
        for (; x < nt; x++) {
            row[x] = 0u;
            row2[x] = 0u;
        }
    }
    if (win_row >= nl) {
        return;
    }
    if (am_fb_rpi4_tall(fb) && line->vpos == AM_FB_RPI4_FIELD_LINES_LONG - 2u) {
        /* R0581 (FH-2.3b): line 311's tail and line 312's head black at the arrival of vpos 311, in every field; row 312 overwrites them */
        uint32_t nt = tail;
        uint32_t nh = (head < fb->width) ? head : fb->width;

        if (head + nt > fb->width) {
            nt = (fb->width > head) ? fb->width - head : 0u;
        }
        if (win_row * 2u + 1u < fb->height) {
            row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)(win_row * 2u) * fb->pitch) + head;
            row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
            for (x = 0u; x < nt; x++) {
                row[x] = 0u;
                row2[x] = 0u;
            }
        }
        if ((win_row + 1u) * 2u + 1u < fb->height) {
            row = (uint32_t *)(void *)((uint8_t *)fb->base + (uintptr_t)((win_row + 1u) * 2u) * fb->pitch);
            row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
            for (x = 0u; x < nh; x++) {
                row[x] = 0u;
                row2[x] = 0u;
            }
        }
    }
    top = win_row * 2u;
    if (top + 1u >= fb->height) {
        return;
    }
    n = 0u;
    if (line->units > first) {
        n = line->units - first;
    }
    if (n > head) {
        n = head;
    }
    if (n > fb->width) {
        n = fb->width;
    }
    row = (uint32_t *)(void *)((uint8_t *)fb->base
                               + (uintptr_t)top * fb->pitch);
    row2 = (uint32_t *)(void *)((uint8_t *)row + (uintptr_t)fb->pitch);
    for (x = 0u; x < n; x++) {
        uint32_t v = g_rpo_lut[line->colour[x + first] & 0x0FFFu];

        row[x] = v;
        row2[x] = v;
    }
    for (; x < head && x < fb->width; x++) {
        row[x] = 0u;
        row2[x] = 0u;
    }
}

/*
 * R0462 (ADR-0061 D4.6; specification 7.4) - THE DISKETTE THE RTF-3 READING
 * IS TAKEN WITH, and the one thing about it that is not what the ADR's blast
 * radius says.
 *
 * D4.6 fixes the measurement configuration: the RTF-3 mean is read in THIS
 * image's R-PO +pacing stage, "with a zero-filled static am_disk_medium_t
 * inserted before the stage and the drive tick live - no SD card and no
 * R0463". The medium is below, zero-filled by .bss and owned by this caller
 * (ADR-0061 D1.2). The INSERT, however, cannot be done "before the stage"
 * and have any effect, and that is a finding rather than a liberty taken:
 *
 *   - am_machine_disk_insert REFUSES a machine that is not composed
 *     (am_machine.c:669-671, AM_ERROR_NOT_INITIALIZED), and between stages
 *     g_machine is not composed: every measurement helper shuts the machine
 *     down at its end, deliberately, so the next one's am_machine_init can
 *     succeed (guest.c:420 and its comment);
 *   - each measured run then composes the machine ITSELF
 *     (guest_measure_busy, guest.c:361; guest_measure_pacing, guest.c:476),
 *     and am_machine_init calls am_drive_init, whose power-up posture is NO
 *     DISKETTE (am_machine.c:118-128; specification 3.3). An insert done
 *     before the stage would therefore be undone by the first run's own
 *     init even if it had been accepted.
 *
 * So the one insert call is made from INSIDE the run, at its first drain
 * callback - the only main.c-owned hook that runs between two machine steps
 * with the machine composed, which is exactly the legality contract insert
 * asks for (D6: insert is legal between steps). It is still ONE insert call,
 * in main.c, on a caller-owned static medium, with no SD card and no R0463,
 * and it holds for the whole of each measured run. What it adds to the timed
 * loop is one load and one predictable branch per 32 steps, beside the PWM
 * register reads the drain already performs.
 *
 * D4.6's own sentence ("before the stage") is an erratum for ADR-0061's
 * Gate 5, not a change to the criterion: the reading is still busy+output
 * with the drive tick live and a medium in DF0.
 */
static am_disk_medium_t g_rpo_medium;
static int g_rpo_disk_pending;

static void rpo_disk_drain_cb(void *ctx)
{
    if (g_rpo_disk_pending) {
        g_rpo_disk_pending = 0;
        (void)am_machine_disk_insert(&g_machine, &g_rpo_medium);
    }
    audio_drain_cb(ctx);
}

#endif /* !AM_ENGINE_PROFILE && !AMINDS_KICKSTART */

/* R-PO: print the SoC's core temperature and throttle flags, to answer
 * thermal-vs-not directly. throttled bit1 = ARM freq capped NOW, bit2 =
 * currently throttled, bit3 = soft temp limit; bits 17/18/19 = occurred
 * since boot. If temp climbs toward ~85C and a live bit sets as wall_ms
 * jumps, it is thermal; if temp stays low, it is not. */
/*
 * R0460 (ADR-0057 D2, RATIFIED 2026-09-12): the PMU block, printed once,
 * immediately after the timed R0375 run and before anything else. EVERY
 * image prints it, Kickstart included - a Platform Output convention
 * Francesco ratified with the ADR - because the image's own layout is what
 * the sitting measures, and a measurement build whose layout differed from
 * the shipped one would measure the wrong thing.
 *
 * Every counter carries its wrap count: one printed without it is
 * unreadable, and this project has the scar to prove it (2026-09-04: six
 * counters printed as residues modulo 2^32, a research session lost).
 * `cycles` carries w31, which must be 0 - a diagnostic that VOIDS the
 * reading, never a correction added to the total.
 */
static AM_R0497_STAGE_HELPER void print_pmu_reading(void)
{
    am_pmu_rpi4_reading_t r;
    uint64_t inst;

    am_pmu_rpi4_end(&r);
    r.health_ok = am_fb_rpi4_query_health(&r.temp_mC, &r.throttled) ? 1 : 0;

    uart0_puts("[PMU] midr=0x");
    put_hex32((uint32_t)r.midr);
    uart0_puts(" n=");
    put_dec((uint64_t)r.n);
    uart0_puts(" pmceid0=0x");
    put_hex32(r.pmceid0);
    uart0_puts(" pmceid1=0x");
    put_hex32(r.pmceid1);
    uart0_puts(" probe=");
    uart0_puts(r.valid ? "ok" : "FAIL - THIS READING IS VOID");
    uart0_puts(" cntfrq=");
    put_dec(r.cntfrq);
    uart0_puts("\n[PMU] cycles=");
    put_dec(r.cycles);
    uart0_puts("(w31=");
    put_dec((uint64_t)r.cycle_flag);
    uart0_puts(") inst_retired=");
    put_dec(r.event[0]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[0]);
#ifdef AM_CORES_K_PROBE
    uart0_puts(") l2d_refill=");      /* R0558 (ADR-0085 A3 S1): counter 1 is L2D_CACHE_REFILL in this image */
#else
    uart0_puts(") l1i_refill=");
#endif
    put_dec(r.event[1]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[1]);
    uart0_puts(") l1i=");
    put_dec(r.event[2]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[2]);
    uart0_puts(")\n[PMU] br_mis=");
    put_dec(r.event[3]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[3]);
    uart0_puts(") br_pred=");
    put_dec(r.event[4]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[4]);
    uart0_puts(") l1d_refill=");
    put_dec(r.event[5]);
    uart0_puts("(w=");
    put_dec((uint64_t)r.wraps[5]);
    uart0_puts(")\n[PMU] ");
    inst = r.event[0];
    if (inst != 0u && r.cycles != 0u) {
        /* The rates the pre-declared rule reads, in integer arithmetic:
         * IPC in hundredths, the miss rates per 1,000 instructions in
         * hundredths, the mispredict share in hundredths of a percent. */
        uart0_puts("ipc_x100=");
        put_dec(am_pmu_ipc_x100(inst, r.cycles));
#ifdef AM_CORES_K_PROBE
        uart0_puts(" l2d_refill_per_1k_x100=");
#else
        uart0_puts(" l1i_miss_per_1k_x100=");
#endif
        put_dec(am_pmu_per_1k_x100(r.event[1], inst));
        uart0_puts(" l1d_miss_per_1k_x100=");
        put_dec(am_pmu_per_1k_x100(r.event[5], inst));
        uart0_puts(" br_mis_pct_x100=");
        put_dec(am_pmu_pct_x100(r.event[3], r.event[4]));
    } else {
        uart0_puts("rates=none (no instructions retired: the reading is VOID)");
    }
    uart0_puts("\n[PMU] health=");
    if (r.health_ok) {
        uart0_puts("ok temp_mC=");
        put_dec((uint64_t)r.temp_mC);
        uart0_puts(" throttled=0x");
        put_hex32(r.throttled);
    } else {
        uart0_puts("NO REPLY - THIS READING IS VOID");
    }
    uart0_puts("\n");
}

static AM_R0497_STAGE_HELPER void print_health(const char *when)
{
    uint32_t temp_mC = 0u;
    uint32_t thr = 0u;

    if (am_fb_rpi4_query_health(&temp_mC, &thr)) {
        uart0_puts("        [health ");
        uart0_puts(when);
        uart0_puts("] temp_mC=");
        put_dec((uint64_t)temp_mC);
        uart0_puts(" throttled=0x");
        put_hex32(thr);
        uart0_puts("\n");
    } else {
        uart0_puts("        [health ");
        uart0_puts(when);
        uart0_puts("] query failed\n");
    }
}

/*
 * The status codes this release can produce, named rather than printed
 * as bare integers. A number Francesco has to look up is a defect in
 * the release, not in him.
 */
static const char *status_name(am_status_t s)
{
    switch (s) {
    case AM_OK:                           return "AM_OK";
    case AM_ERROR_INVALID_ARGUMENT:       return "AM_ERROR_INVALID_ARGUMENT";
    case AM_ERROR_NOT_INITIALIZED:        return "AM_ERROR_NOT_INITIALIZED";
    case AM_ERROR_ALREADY_INITIALIZED:    return "AM_ERROR_ALREADY_INITIALIZED";
    case AM_ERROR_OPCODE_NOT_IMPLEMENTED: return "AM_ERROR_OPCODE_NOT_IMPLEMENTED";
    default:                              return "(unknown status)";
    }
}

static void marker(const char *text)
{
    uart0_puts("[BOOT] ");
    uart0_puts(text);
    uart0_puts("\n");
}

/* ------------------------------------------------------------------ */

/*
 * The synthetic reset ROM image (campaign brief Sec 3.4).
 *
 * WHY THIS EXISTS. With no ROM loaded, the reset vectors read as zero
 * through the overlay, so SSP and PC print as 00000000 - and every other
 * register is zero from am_machine_init anyway. A machine that did
 * NOTHING AT ALL would print almost the same thing, leaving cck as the
 * only discriminating field. That is far too thin for a hands-on
 * validation.
 *
 * With these bytes at offsets 0 and 4, the printed SSP and PC are values
 * that can ONLY have arrived by running the reset through the timed bus,
 * through the overlay, and through the ROM window.
 */
#define SYNTHETIC_SSP 0x00071234u
#define SYNTHETIC_PC  0x00FC5678u

static const unsigned char k_synthetic_rom[8] = {
    (unsigned char)(SYNTHETIC_SSP >> 24), (unsigned char)(SYNTHETIC_SSP >> 16),
    (unsigned char)(SYNTHETIC_SSP >> 8),  (unsigned char)(SYNTHETIC_SSP),
    (unsigned char)(SYNTHETIC_PC >> 24),  (unsigned char)(SYNTHETIC_PC >> 16),
    (unsigned char)(SYNTHETIC_PC >> 8),   (unsigned char)(SYNTHETIC_PC)
};

/*
 * R0436 (ADR-0044) framebuffer bring-up state. Static for the same
 * ADR-0016 C10 no-heap-on-target reason as the machine and keyboard
 * state above. The sink is a plain value the machine borrows.
 */
static am_fb_rpi4_t     g_fb;
static am_display_sink_t g_fb_sink;

/*
 * R0438 (ADR-0046) audio-device bring-up state. Static for the same
 * ADR-0016 C10 no-heap-on-target reason; am_audio_rpi4_t carries the SPSC
 * ring inline, so it is a few KiB of .bss, not the stack.
 */
static am_audio_rpi4_t  g_audio;

/*
 * R0497: THE WAIT HOOKS, installed from ONE site whichever boot path runs
 * (the bring-up stages' R0438 stage, or the bench image's short path).
 * Written at R0447/R0453/R0463/R0454 inside the R0438 stage; moved here
 * unchanged because a bench image builds that stage out and the Kickstart
 * stage cannot run without them:
 *   - R0447 (boot 10, C-AO-R1): every mailbox wait feeds the PWM FIFO -
 *     the flip's round-trip blocked the core for up to 1,846 us against
 *     the FIFO's ~577 us (ADR-0056 R-AD3); with the drain as the
 *     framebuffer driver's wait hook the run read 0 empty drains;
 *   - R0453: the polled UART's TX wait feeds the FIFO too;
 *   - R0463 (ADR-0059 D3 item 2, I-SD14): the storage driver's own wait
 *     hook - every poll and every block of a card transfer feeds the FIFO,
 *     which keeps a stop point of up to 5 s from starving the device;
 *   - R0454 (ADR-0056 D8): the run-end snapshot.
 */
static void install_wait_hooks(void)
{
    am_fb_rpi4_set_wait_hook(hal_wait_cb, &g_audio);
    uart0_set_wait_hook(hal_wait_cb, &g_audio);
    am_sd_rpi4_set_wait_hook(hal_wait_cb, &g_audio);
    guest_set_run_end_hook(audio_run_end_cb, &g_audio);
}
static am_audio_sink_t  g_audio_sink;

/*
 * R0454 (ADR-0056 D1): the firmware's usable-DMA-channel mask (tag
 * 0x00060001), queried ONCE per boot in the first stage that initialises
 * audio - after am_fb_rpi4_init, before am_audio_rpi4_init, never
 * concurrently with another mailbox message (the framebuffer driver owns
 * the one message buffer) - and passed to every am_audio_rpi4_init. 0 if the
 * query failed: no channel, the audio stays polled, and says so.
 */
static uint32_t g_dma_mask;

/*
 * R0454 (ADR-0056 D1, D7, D8.9): the audio driver's RECORDED delivery status
 * - the driver never prints (it runs inside the UART's wait). Printed at
 * every stage's init, so a sticky fallback's reason is visible each time.
 */
static void print_selftest(int r)
{
    uart0_puts(r > 0 ? "PASS" : (r < 0 ? "FAIL" : "not-run"));
}

static void print_audio_delivery(const char *tag)
{
    const am_pwm_dma_chain_t *c = g_audio.chain;

    uart0_puts(tag);
    uart0_puts(" audio delivery: ");
    uart0_puts(g_audio.dma != NULL ? "DMA" : "POLLED");
    if (c != NULL) {
        uart0_puts(" (mask=0x");
        put_hex32(c->mask);
        uart0_puts(" ch=");
        if (c->channel >= 0) {
            put_dec((uint64_t)(unsigned)c->channel);
            uart0_puts(c->lite ? " DMA-Lite" : " full");
            uart0_puts(" DEBUG.LITE=");
            if (c->debug_lite >= 0) {
                put_dec((uint64_t)(unsigned)c->debug_lite);
            } else {
                uart0_puts("n/a");
            }
        } else {
            uart0_puts("none");
        }
        uart0_puts(") self-test pacing=");
        print_selftest(c->pacing);
        uart0_puts(" refetch=");
        print_selftest(c->refetch);
        uart0_puts(" fallback=");
        uart0_puts(am_pwm_dma_reason_name(c->reason));
        if (c->reason != AM_PWM_DMA_REASON_NONE) {
            uart0_puts(" word=0x");
            put_hex32(c->reason_word);
        }
        uart0_puts(" quiesce_timeouts=");
        put_dec((uint64_t)c->quiesce_timeouts);
    }
    uart0_puts("\n");
}

#ifndef AM_ENGINE_PROFILE   /* its users, the reading stages, are skipped in the research image */
/*
 * R0454 (ADR-0056 A3.5, the review's C-5): a SIGNED decimal. The leads are
 * signed - a field that overruns its deadline has a negative one, and a
 * Kickstart status field is about -10 ms - and put_dec would print that as
 * a twenty-digit number. The boot-image check asserts the signed fields go
 * through here.
 */
static void put_signed(int64_t v)
{
    if (v < 0) {
        uart0_puts("-");
        put_dec((uint64_t)(-v));
    } else {
        put_dec((uint64_t)v);
    }
}

/*
 * R0454 (ADR-0056 D8): the pre-declared reading's line, from the snapshot
 * taken at the run's end before any print. The window is [prime, run end];
 * the prime is the stage's first second of Amiga time. The self-test
 * results close the line (D8.9).
 */
/*
 * R0479 - THE D8 WINDOW'S OWN HONESTY.
 *
 * ADR-0059 D3 guarantees that "the window [prime, t = 60 s] NEVER CONTAINS A
 * STOP", because that window is where ADR-0056 D8 measures audio delivery.
 * D3 could guarantee it because both stops it knew about are at fixed points:
 * the load runs before gov_prime, and the write-back only from t = 65 s.
 *
 * R0479 ADDS A THIRD STOP AT A TIME THE USER CHOOSES. A disk change in the
 * first minute lands inside the protected window, and the D8 block would then
 * report contaminated numbers as though they were clean - which is worse than
 * the contamination, because nothing would say so.
 *
 * REFUSING the swap in that window was rejected: a demo that wants disk 2 in
 * its first minute would simply be unable to have it, to protect a
 * measurement. So the swap is allowed and THE READING DECLARES ITSELF.
 */
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;

static void print_d8_line(const char *tag)
{
    const struct am_audio_rpi4_d8 *d = &g_audio.d8;
    uint64_t freq;

    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    uart0_puts(tag);
    if (!d->valid) {
        uart0_puts(" D8: no snapshot (the run did not end through guest.c)\n");
        return;
    }
    /* R0479: emitting the block IS the end of [prime, t=60s], so the
     * window closes here and a later swap contaminates nothing. */
    g_d8_window_open = 0;
    if (g_d8_window_swaps != 0u) {
        uart0_puts(" D8 CONTAMINATED: ");
        put_dec((uint64_t)g_d8_window_swaps);
        uart0_puts(" disk change(s) stopped the card inside [prime, t=60s],"
                   " which ADR-0059 D3 guarantees is stop-free - THIS READING"
                   " IS NOT COMPARABLE WITH ONE TAKEN WITHOUT A SWAP.");
    }
    uart0_puts(" D8 [prime, run end]: path=");
    uart0_puts(d->dma ? "dma" : "polled");
    uart0_puts(" dma_hold_episodes=");
    put_dec((uint64_t)d->dma_hold_episodes);
    uart0_puts(" dma_late_links=");
    put_dec((uint64_t)d->dma_late_links);
    uart0_puts(" min_fresh_segments=");
    if (d->min_fresh_segments == 0xFFFFFFFFu) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->min_fresh_segments);
    }
    uart0_puts(" max_producer_gap_us=");
    put_dec((d->max_producer_gap * 1000000u) / freq);
    uart0_puts("\n        fifo_empty_seen=");
    put_dec((uint64_t)d->fifo_empty_seen);
    uart0_puts(" fifo_full_seen=");
    put_dec((uint64_t)d->fifo_full_seen);
    uart0_puts(" ring_short=");
    put_dec((uint64_t)d->ring_short);
    uart0_puts(" rs_step_min=");
    if (d->rs.step_min == AM_AUDIO_RS_WINDOW_NO_STEP) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.step_min);
    }
    uart0_puts(" rs_step_max=");
    put_dec((uint64_t)d->rs.step_max);
    /* ADR-0056 A2.2(3): the pair from 5 s after the prime ("none" if no
     * field reached it - which fails D8.5 on a binding stage). */
    uart0_puts(" rs_step_min5=");
    if (d->rs.step_min5 == AM_AUDIO_RS_WINDOW_NO_STEP) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.step_min5);
    }
    uart0_puts(" rs_step_max5=");
    if (d->rs.step_min5 == AM_AUDIO_RS_WINDOW_NO_STEP) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.step_max5);
    }
    /* ADR-0056 A3 (RATIFIED 2026-09-12). rs_step_end is the BINDING one:
     * the step of the last field before the run's end, read against
     * R0447's end-of-run band, 65,508-65,561 inclusive. The rest is
     * reported: the mean, the leads, and the lead-corrected queue q_dl,
     * whose largest field-to-field jump is read in A3.5's three zones
     * (<= 39 pairs, 46 on Kickstart: the lead account is confirmed;
     * up to 86: an unmodelled term; >= 86: a regression or an anomaly).
     * Report-only at this reading (Francesco, 2026-09-12). */
    uart0_puts("\n        rs_step_end=");
    if (d->rs.step_end == AM_AUDIO_RS_WINDOW_NO_STEP) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.step_end);
    }
    uart0_puts(" rs_step_mean5=");
    if (d->rs.step_mean5 == AM_AUDIO_RS_WINDOW_NO_STEP) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.step_mean5);
    }
    uart0_puts(" lead_min5_us=");
    if (d->rs.lead_n5 == 0u) {
        uart0_puts("none");
    } else {
        put_signed((int64_t)d->rs.lead_min5_us);
    }
    uart0_puts(" lead_at_step_min5_us=");
    if (d->rs.lead_n5 == 0u) {
        uart0_puts("none");
    } else {
        put_signed((int64_t)d->rs.lead_at_step_min5_us);
    }
    uart0_puts(" lead_end_us=");
    if (d->rs.lead_n5 == 0u) {
        uart0_puts("none");
    } else {
        put_signed((int64_t)d->rs.lead_end_us);
    }
    uart0_puts(" q_dl_min5=");
    if (d->rs.qdl_n5 == 0u) {
        uart0_puts("none");
    } else {
        put_signed(d->rs.qdl_min5);
    }
    uart0_puts(" q_dl_max5=");
    if (d->rs.qdl_n5 == 0u) {
        uart0_puts("none");
    } else {
        put_signed(d->rs.qdl_max5);
    }
    uart0_puts(" q_dl_dmax5=");
    if (d->rs.qdl_n5 < 2u) {
        uart0_puts("none");
    } else {
        put_dec((uint64_t)d->rs.qdl_dmax5);
    }
    uart0_puts(" q_dl_fields=");
    put_dec((uint64_t)d->rs.qdl_n5);
    uart0_puts(" window_drops=");
    put_dec((uint64_t)d->window_drops);
    uart0_puts(" dma_errors=");
    put_dec((uint64_t)d->dma_errors);
    uart0_puts(" dma_stalls=");
    put_dec((uint64_t)d->dma_stalls);
    uart0_puts(" dma_fallbacks=");
    put_dec((uint64_t)d->dma_fallbacks);
    uart0_puts("\n        final_fill=");
    put_dec((uint64_t)d->final_fill);
    uart0_puts(" (whole queue at run end; target ");
    put_dec((uint64_t)AM_AUDIO_RPI4_TARGET_FILL);
    uart0_puts(") PWM_STA(end)=0x");
    put_hex32(d->pwm_sta);
    uart0_puts(" [bit2 WERR1 bit3 RERR1 bit4 GAPO1 bit5 GAPO2 bit8 BERR]\n");
    print_audio_delivery(tag);
}
#endif /* !AM_ENGINE_PROFILE */

#ifndef AM_ENGINE_PROFILE
/* ------------------------------------------------------------------ */
/*
 * R0444 (ADR-0052 D1) - THE REAL-TIME GOVERNOR, own-the-scan-out.
 *
 * The model is the time authority. After the model advances one PAL field,
 * the governor waits until the AArch64 GENERIC TIMER has advanced the same
 * amount of real Amiga time: N colour clocks are N / 3,546,895 s (D1), which
 * in generic-timer ticks is N * CNTFRQ_EL0 / 3,546,895. The colour-clock
 * frequency is the model's own AM_TIMING_CCK_HZ_PAL (3,546,895 Hz - reused,
 * not a second magic literal, No Magic 7.2). CNTFRQ_EL0 is READ at runtime
 * rather than hardcoded; R0375 established it at 54,000,000 Hz on this board,
 * which is the documented expectation, not the source of truth.
 *
 * The per-field deadline is derived from the model's TOTAL elapsed CCK
 * (cck_now - cck0), so it self-corrects and needs no fixed CCK-per-field
 * constant (PAL long/short fields differ - ADR-0040). The governor state is
 * file-static (ADR-0016 C10: HAL-side, never in am_machine_t). This block is
 * compiled out of the AM_ENGINE_PROFILE research image, whose +pacing stage
 * is skipped, so the callbacks are never unused there.
 */
static struct {
    uint64_t t0;      /* CNTPCT_EL0 at the first field of the run     */
    uint64_t cck0;    /* model cck at that first field                */
    uint64_t freq;    /* CNTFRQ_EL0, read at runtime (expect 54 MHz)  */
    int      primed;  /* 0 until the first field captures t0/cck0     */
} g_gov;

/*
 * R0510-B (ADR-0052 D2's "residual tear", refined): PRESENT AT THE VERTICAL
 * BLANK. The flip is no longer issued the instant a field completes; it is
 * DEFERRED to the display's next vertical sync, predicted from the generic
 * timer and re-anchored to the firmware's own vsync at intervals.
 *
 * The instrument behind it is the 2026-10-02 probe (r0510b-probe-bench,
 * Francesco's UART line): the firmware's "set vsync" tag (0x0004800E -
 * undocumented in the property-interface wiki, named in the Raspberry Pi
 * kernel tree; hypothesis-grade until that probe, measured since) BLOCKS
 * until the next vertical sync - ten calls at 19445, 19992, 19995, 19994,
 * 19996, 19995, 19993, 19996, 19994, 19996 us, resp 0x80000000 - so it is a
 * vblank wait with a 50.0 Hz period, and too expensive to call per field.
 *
 * So: (1) at the prime, eleven blocking calls measure the period over ten
 * vsyncs (~220 ms once) and anchor the phase; (2) a completed field marks
 * its parity PENDING and the machine runs on; (3) the drain hook (every 32
 * steps, ~28,000 calls/s) and the throttle loop poll the timer and post the
 * "set virtual offset" at the predicted vsync, less AMINDS_VSYNC_LEAD_US;
 * (4) every VS_RESYNC_FIELDS fields the poll, when within VS_RESYNC_WINDOW
 * of the predicted vsync, makes ONE blocking call instead - it returns at
 * the true vsync (cost: the remaining window, ~1 ms) - re-anchors the
 * phase, refines the period from the elapsed true-to-true interval, and
 * flips at once. The model's time is never moved: the governor's deadline
 * arithmetic is untouched, and a field that completes while another is
 * still pending replaces it (one field in ~600 when the PAL field and the
 * 50.0 Hz scan-out beat; counted, disclosed - ADR-0052 M1's remnant).
 * [R0565 (ADR-0040 A1): with 313-line fields (49.92 Hz) the beat reverses -
 * a field is repeated about once per 12.6 s instead of one skipped per
 * 12.4 s (specs/pacing_313.md); no code changes.]
 * Everything here is HAL-side static state (ADR-0016 C10). If the tag is
 * refused at the prime the image falls back to the immediate flip, and the
 * status line says so.
 */
#ifndef AMINDS_VSYNC_LEAD_US
#define AMINDS_VSYNC_LEAD_US 0u     /* issue the flip this early before the predicted vsync */
#endif
#define VS_CALIBRATE_PERIODS 10u    /* vsyncs measured at the prime */
#define VS_RESYNC_FIELDS     50u    /* re-anchor on the firmware's vsync about once a second */
#define VS_RESYNC_WINDOW_US  1500u  /* ...when the predicted vsync is at most this far ahead */
#define VS_LATE_US           500u   /* a flip issued later than this after the prediction counts as late */
static struct {
    int      calibrated;   /* 1 = deferred flips in force; 0 = immediate flips (fallback) */
    uint64_t freq;         /* CNTFRQ_EL0 */
    uint64_t period;       /* ticks per vsync, measured, refined at each resync */
    uint64_t next;         /* predicted next vsync (ticks)                      */
    uint64_t t_true;       /* the last vsync the firmware itself reported       */
    int      pending;      /* a completed field awaits its flip                 */
    unsigned parity;       /* ...and this is its buffer                         */
    uint32_t since_resync; /* fields since the last true-vsync anchor           */
    /* counters, printed on the status line */
    uint32_t flips, resyncs, late, replaced, long_waits;
    uint32_t max_late_us;
} g_vs;

static inline uint64_t vs_now(void) { uint64_t t; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t)); return t; }

#ifdef AMINDS_VSYNC_ALIGN
static void vs_calibrate(void)
{
    uint32_t resp = 0u, val = 0u; uint64_t t0, t1; unsigned n;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(g_vs.freq)); if (g_vs.freq == 0u) g_vs.freq = 1u;
    g_vs.calibrated = 0; g_vs.pending = 0;
    resp = am_fb_rpi4_set_vsync_once(&val);          /* phase only: arbitrary wait */
    if ((resp & 0x80000000u) == 0u) return;
    t0 = vs_now();
    for (n = 0; n < VS_CALIBRATE_PERIODS; n++) {
        resp = am_fb_rpi4_set_vsync_once(&val);
        if ((resp & 0x80000000u) == 0u) return;
    }
    t1 = vs_now();
    g_vs.period = (t1 - t0) / VS_CALIBRATE_PERIODS;
    /* sanity: a scan-out between 40 and 66 Hz, else the tag is not a vsync wait here */
    if (g_vs.period < (g_vs.freq / 66u) || g_vs.period > (g_vs.freq / 40u)) return;
    g_vs.t_true = t1; g_vs.next = t1 + g_vs.period; g_vs.since_resync = 0u;
    g_vs.flips = g_vs.resyncs = g_vs.late = g_vs.replaced = g_vs.long_waits = 0u; g_vs.max_late_us = 0u;
    g_vs.calibrated = 1;
}
#endif /* AMINDS_VSYNC_ALIGN */

#ifndef AM_CORES_FLIP   /* R0546 (ADR-0084 D8.6): R0510-B's dormant flip and poll, kept; a flip image compiles neither them nor their two call sites */
static void vs_flip_now(void)
{
    am_fb_rpi4_flip(&g_fb, g_vs.parity);
    g_vs.pending = 0; g_vs.flips++;
}

/* The poll: cheap when nothing is pending or the vsync is not yet due. */
static void vs_poll(void)
{
    uint64_t now, lead;
    if (!g_vs.calibrated || !g_vs.pending) return;
    now = vs_now();
    lead = ((uint64_t)AMINDS_VSYNC_LEAD_US * g_vs.freq) / 1000000u;
    /* bring the prediction forward to the first vsync not yet passed */
    while ((int64_t)(now - g_vs.next) > (int64_t)g_vs.period) g_vs.next += g_vs.period;
    if (g_vs.since_resync >= VS_RESYNC_FIELDS
            && (int64_t)(g_vs.next - now) >= 0
            && (uint64_t)(g_vs.next - now) <= (VS_RESYNC_WINDOW_US * g_vs.freq) / 1000000u) {
        /* re-anchor on the firmware's own vsync: blocks until it, ~1 ms */
        uint32_t val = 0u; uint64_t t_before = now, t_after; uint64_t n_periods;
        (void)am_fb_rpi4_set_vsync_once(&val);
        t_after = vs_now();
        if ((t_after - t_before) > (5000u * g_vs.freq) / 1000000u) g_vs.long_waits++;  /* the prediction was late: a whole period waited */
        n_periods = ((t_after - g_vs.t_true) + g_vs.period / 2u) / g_vs.period;
        if (n_periods != 0u) g_vs.period = (t_after - g_vs.t_true) / n_periods;    /* refined over the true-to-true interval */
        g_vs.t_true = t_after; g_vs.next = t_after + g_vs.period; g_vs.since_resync = 0u; g_vs.resyncs++;
        vs_flip_now();
        return;
    }
    if ((int64_t)(now - (g_vs.next - lead)) >= 0) {
        uint64_t late_us = ((now - (g_vs.next - lead)) * 1000000u) / g_vs.freq;
        if (late_us > VS_LATE_US) g_vs.late++;
        if (late_us > g_vs.max_late_us) g_vs.max_late_us = (uint32_t)late_us;
        g_vs.next += g_vs.period;
        vs_flip_now();
    }
}
#endif /* !AM_CORES_FLIP - R0546 (ADR-0084 D8.6): core 0 calls no mailbox after the handover; -Werror refuses an unused static */

/* R-PLAIN-WERROR (R0535): unused without AMINDS_KICKSTART; no code change */
static __attribute__((unused)) void vs_status(void)
{
    uart0_puts(" vs: ");
    if (!g_vs.calibrated) { uart0_puts("off"); return; }
    uart0_puts("period_us="); put_dec((g_vs.period * 1000000u) / g_vs.freq);
    uart0_puts(" flips="); put_dec((uint64_t)g_vs.flips);
    uart0_puts(" resyncs="); put_dec((uint64_t)g_vs.resyncs);
    uart0_puts(" late="); put_dec((uint64_t)g_vs.late);
    uart0_puts(" max_late_us="); put_dec((uint64_t)g_vs.max_late_us);
    uart0_puts(" replaced="); put_dec((uint64_t)g_vs.replaced);
    uart0_puts(" long_waits="); put_dec((uint64_t)g_vs.long_waits);
}

/* Read CNTFRQ_EL0 and arm the governor for a fresh run: the first field
 * captures t0/cck0. R0456 (ADR-0052 Amendment A1.1): the back buffer
 * starts on the half OTHER than the one am_fb_rpi4 last flipped to, not
 * always parity 0 - starting on the half already on screen would present
 * it again stale, the one bounded exception A1.1 closes. */
static void gov_prime(void)
{
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(g_gov.freq));
    g_gov.primed = 0;
    g_fb.back_parity = (g_fb.last_flip_parity & 1u) ^ 1u;
}

/* The governor's per-field DEADLINE in generic-timer ticks (D1). Priming the
 * timebase on the first field. */
static uint64_t gov_deadline(uint64_t cck_now)
{
    if (!g_gov.primed) {
        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(g_gov.t0));
        g_gov.cck0 = cck_now;
        g_gov.primed = 1;
    }
    return g_gov.t0
         + ((cck_now - g_gov.cck0) * g_gov.freq) / (uint64_t)AM_TIMING_CCK_HZ_PAL;
}

#ifdef AM_CORES_FLIP
/*
 * R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D4.3, D6.3, D7, D15.1; SPEC 4.3, 6.2, 7): THE FLIP CORE, CORE 0'S
 * GOVERNOR SIDE. g_fc_active is the run-time word of the not-started path (D8.7): 0 until fc_start succeeds (ks_on_start), and with it 0 the
 * image runs R0543's code. With it set, the governor's field work (gov_present_gated) does no flip: it performs THE CUT AT THE GOVERNOR'S OLD
 * PLACE (D6.3, AMINDS_FLIP_CUT off: Part A has no cut at the marker), cleans the closing buffers and publishes them (the driver's
 * am_fb_rpi4_fc_publish_closing), and watches the worker: fstall (publications unconsumed over 50 fields), and the boot line and the WARNING
 * lines of D7.3, each printed once and never repeated. None of it names a machine object (R16 (h)); none of it waits for core 2.
 */
#ifdef AM_CORES_FLIP_CUT
#define AM_FC_CUT_TOKEN " cut=1"            /* R0546 part B (D7.1): the status block and the started line say which cut the image has */
#else
#define AM_FC_CUT_TOKEN " cut=0"
#endif
static int g_fc_active;
static uint32_t g_fc_last_tail, g_fc_stall_fields;
static uint64_t g_fc_fstall;
static int g_fc_said_anchored, g_fc_said_anchor, g_fc_said_offset, g_fc_said_stall;
static int g_fc_said_span;          /* R0582 (ADR-0084 A-4, CC-7.3): WARNING flip-span said once */
static uint64_t g_fc_watch[FS_NV];

/* the stat cell, read under its seqlock (ADR-0081 D9's reader): 1 and a consistent copy, or 0 after eight torn attempts */
static int fc_read_stat(uint64_t *v)
{
    unsigned tries, i;

    for (tries = 0u; tries < 8u; tries++) {
        uint64_t s0 = atomic_load_explicit(&g_flip_shared.stat.seq, memory_order_acquire), s1;

        if (s0 & 1u) {
            continue;
        }
        for (i = 0u; i < (unsigned)FS_NV; i++) {
            v[i] = ((const volatile uint64_t *)g_flip_shared.stat.v)[i];
        }
        atomic_thread_fence(memory_order_acquire);
        s1 = atomic_load_explicit(&g_flip_shared.stat.seq, memory_order_relaxed);
        if (s0 == s1) {
            return 1;
        }
    }
    return 0;
}

/* the cut at the governor's old place (D6.3): close D, take the lowest free buffer (none free: cdrop, D stays), clean and publish */
static void fc_cut_publish(void)
{
    (void)fc0_cut(&g_fb.fc, &g_flip_shared.pub, &g_flip_shared.back);
    am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);
}

/* the watch, once per field in the started mode (D7.3, D15.1) */
static void fc_field(void)
{
    uint64_t bv = atomic_load_explicit(&g_flip_shared.back.back, memory_order_acquire);
    uint32_t tail = (uint32_t)(bv >> 32);
    uint32_t pending = (uint32_t)g_fb.fc.head - tail;

    if (pending != 0u && tail == g_fc_last_tail) {
        if (++g_fc_stall_fields == AM_FC_STALL_FIELDS) {
            g_fc_fstall++;
            if (!g_fc_said_stall) {
                g_fc_said_stall = 1;
                uart0_puts("WARNING flip-stall pending=");
                put_dec((uint64_t)pending);
                uart0_puts(" fields=");
                put_dec((uint64_t)g_fc_stall_fields);
                uart0_puts("\n");
            }
        }
    } else {
        g_fc_stall_fields = 0u;
    }
    g_fc_last_tail = tail;
    if (fc_read_stat(g_fc_watch)) {
        if (!g_fc_said_anchored && g_fc_watch[FS_STATE] == FC_STATE_ANCHORED) {
            g_fc_said_anchored = 1;
            uart0_puts("[R0546] flip core: anchored period_us=");
            put_dec(g_fc_watch[FS_PERIOD_US]);
            uart0_puts(" r12=");
            put_dec(g_fc_watch[FS_R12]);
            uart0_puts("\n");
        }
        if (!g_fc_said_anchor && (g_fc_watch[FS_STATE] == FC_STATE_UNANCHORED || g_fc_watch[FS_FANCBAD] != 0u)) {
            g_fc_said_anchor = 1;
            uart0_puts("WARNING flip-anchor: ");
            uart0_puts(g_fc_watch[FS_STATE] == FC_STATE_UNANCHORED ? "the anchor was refused or its period is outside [19.5, 20.5] ms - flipping on the configured period"
                                                                   : "a re-anchor was not used - flipping on the last good period");
            uart0_puts(" (fancbad=");
            put_dec(g_fc_watch[FS_FANCBAD]);
            uart0_puts(")\n");
        }
        if (!g_fc_said_offset && g_fc_watch[FS_FMIS] != 0u) {
            g_fc_said_offset = 1;
            uart0_puts("WARNING flip-offset: the firmware did not take the offset (fmis=");
            put_dec(g_fc_watch[FS_FMIS]);
            uart0_puts(")\n");
        }
        /* R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-7.3): core 2 refused a
         * published index outside the grant - no clean ran, nothing was posted, the publication was dropped; never counted in fmis (the cause "span", not
         * "echo") */
        if (!g_fc_said_span && g_fc_watch[FS_STATE] == FC_STATE_SPAN_FAULT) {
            g_fc_said_span = 1;
            uart0_puts("WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted\n");
        }
    }
}
#endif /* AM_CORES_FLIP */
/*
 * The per-field governor work common to both variants, SPLIT in two by
 * R0488 (ADR-0058 Amendment A2.D3 option (b), RATIFIED 2026-09-23):
 *
 *  1. gov_present_gated - hand the sink the NEW field's parity, read from
 *     the timing's flop after the wrap (A2.D2: this runs in on_field, after
 *     the step that crossed vpos 0, so `lof` already names the field about
 *     to be drawn), then present by the zero-copy flip and swap the
 *     back-buffer parity - EVERY field with LACE clear, exactly as R0444
 *     did; with LACE set only when the new field is the LONG one, because
 *     the back half then holds a complete pair (a long field at rows 0, 2,
 *     4 ... and a short one at 1, 3, 5 ...) - the three cases of A2.D3 (b),
 *     in full. The gated field (LACE set, new lof = 0) neither flips nor
 *     toggles, so the short field lands in the same half as its partner.
 *     ADR-0052 A1.1 is intact: nothing writes the half on screen. What (b)
 *     amends is a CADENCE - D2's "one mailbox message per field" and A1's
 *     per-field clean become once per pair under LACE.
 *  2. the elastic audio controller, once per field, gated by nothing (its
 *     sample point is unchanged - ADR-0056 A3.1's "inside
 *     gov_present_and_track" still holds; the LEAD read in gov_field_paced
 *     follows it as before).
 *
 * R0528 (ADR-0072 D8): the parity is an ARGUMENT, not a read of the machine.
 * The Kickstart image passes the presentation log's (the marker's, ks_field);
 * the stage images, which have no log, pass the timing's flops through
 * gov_field_paced / gov_field_measure exactly as this function read them.
 * Nothing from here down to gov_field_at names a machine object (R16 (h)).
 */
static void gov_present_gated(unsigned lace_in, unsigned lof_in)
{
    unsigned p = g_fb.back_parity & 1u;
    unsigned lace = lace_in & 1u;
    unsigned lof = lof_in & 1u;

#ifdef AM_CORES_FLIP_CUT
    if (g_fc_active) {
        /* R0546 Gate 3 part B (ADR-0084 D6.1; SPEC 6.2): the started mode WITH THE CUT AT THE MARKER - ks_cut already handed the sink the
         * field's parity and closed D at the marker, under the lace gate; the governor does not set the field, does not cut and does not
         * toggle: it cleans and publishes the closing buffers (mix is counted there, from each one's own counter) and runs the watch */
        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);
        fc_field();
        return;
    }
#endif
    am_fb_rpi4_set_field(&g_fb, lace, lof);   /* A2.D2: before this field's window lines */
    if (!lace || lof) {
#ifdef AM_CORES_FLIP
        if (!g_fc_active) {   /* R0546 (ADR-0084 D8.7): the not-started path - R0543's code, unchanged */
#endif
        if (g_vs.calibrated) {
            /* R0510-B: defer the present to the display's vertical blank
             * (vs_poll); a field still pending is replaced, counted. */
            if (g_vs.pending) g_vs.replaced++;
            g_vs.pending = 1; g_vs.parity = p; g_vs.since_resync++;
        } else {
            am_fb_rpi4_flip(&g_fb, p);        /* present the just-drawn buffer, or pair (D2, A2.D3 b) */
        }
        g_fb.back_parity = p ^ 1u;            /* draw the next field into the other  */
#ifdef AM_CORES_FLIP
        } else {
            /* R0546 (ADR-0084 D6.3; SPEC 6.2): the started mode, the cut off - the cut at the governor's old place under the lace gate
             * kept exactly (one cut per field pair under LACE), the clean and the publication; no flip (core 2's) and no toggle */
            fc_cut_publish();
        }
#endif
#ifdef AMINDS_DISK_MENU
        am_fb_rpi4_panel_latch(&g_fb);        /* R0564 (ADR-0086 D4.3): the panel's latch, after the flip or the cut, inside the gate */
#endif
    }
#ifdef AM_CORES_FLIP
    if (g_fc_active) {
        fc_field();                           /* R0546 (ADR-0084 D7.3, D15.1): the watch, every field */
    }
#endif
}

static void gov_present_and_track(unsigned lace, unsigned lof)
{
    gov_present_gated(lace, lof);
    am_audio_rpi4_elastic_field(&g_audio);   /* slow tracking, once/field (D3) - never gated */
}

#ifndef AMINDS_KICKSTART   /* R0449: its one user, the R-PO +pacing stage, is compiled out of the Kickstart image */
/*
 * D5 CAPACITY variant (throttle OFF). Runs the full governor code path -
 * deadline arithmetic (computed to charge its cost), the flip round-trip and
 * the elastic controller - but OMITS the throttle busy-wait and every other
 * real-time-sync idle (N1), so the timed ratio reads the machine's residual
 * CAPACITY: the governor's compute+flip+resampler overhead only.
 */
static void gov_field_measure(void *ctx)
{
    am_machine_t *m = (am_machine_t *)ctx;
    volatile uint64_t deadline = gov_deadline(m->timing.cck);

    (void)deadline;   /* computed to charge its cost; intentionally NOT waited */
    gov_present_and_track(m->timing.lace, m->timing.lof);
}
#endif /* !AMINDS_KICKSTART */

/*
 * D4(c) PACED variant (throttle ON). The real governor loop: after the
 * per-field work, busy-wait the generic timer to the field's real-time
 * deadline, holding a faster-than-real-time model to exact real Amiga rate.
 * On the board this run reads ~1.0x, which is what proves pacing holds real
 * time.
 */
/* R0447 boot 9 retired gov_field_paced_noflip (A = no flip, clean; kept in
 * 06-R0447_target.log); the instrument stays. */
static int g_gapo_armed;   /* R0447 boot 10: the instrument armed once, 1 s into the run (start-up gaps excluded) */
static void gov_arm_instrument(uint64_t cck)
{
    if (!g_gapo_armed && cck >= (uint64_t)AM_TIMING_CCK_HZ_PAL) {
        /* R0454 (ADR-0056 D8): THE PRIME - the window [prime, run end]
         * opens here: PWM_STA read and cleared, fifo_empty_drains and
         * max_drain_gap zeroed as before, and every D8 counter with them. */
        am_audio_rpi4_window_open(&g_audio);
        g_gapo_armed = 1;
    }
}

/*
 * R0528 (ADR-0072 D8): THE SHARED BODY - the governor's per-field work, taking
 * the field's parity and the machine's colour clock as ARGUMENTS and naming no
 * machine object. The Kickstart image calls it from ks_field, after the step's
 * drain, with the log's marker parity and the clock the driver reads at the
 * boundary (Form H: HEAD's picture); the stage images call it through
 * gov_field_paced below, with the timing's own flops.
 */
static void gov_field_at(unsigned lace, unsigned lof, uint64_t cck)
{
    uint64_t deadline = gov_deadline(cck);

    gov_arm_instrument(cck);
    gov_present_and_track(lace, lof);
    {
        /* R0454 (ADR-0056 A3.5): this field's LEAD, read immediately after
         * the controller's sample inside gov_present_and_track - the
         * deadline minus now, signed microseconds, negative when the field
         * overran. It refers the sampled queue to the deadline (q_dl), and
         * so separates the host's per-field timing from the queue's own
         * motion. Paced fields only: gov_field_measure does not call it. */
        uint64_t nowl;
        int64_t lead_ticks;

        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(nowl));
        lead_ticks = (int64_t)(deadline - nowl);
        am_audio_rpi4_field_lead(&g_audio,
                                 (int32_t)((lead_ticks * 1000000) / (int64_t)g_gov.freq));
    }
#ifdef AM_CORES_C0P
    uint64_t c0p_tp = c0p_begin();   /* R0562 (specs/core0_probe.md section 4): the pace-wait bracket */
#endif
#ifdef AM_CORES_K_PROBE
    board_cores_k_pace_begin();   /* R0558 (ADR-0085 A3 S1 (a)): the throttle loop below is the pace-wait */
    {
    uint32_t pw_iterations = 0u;
#endif
    for (;;) {
        uint64_t now;
        /* R0447: the throttle wait can last milliseconds (1.2x machine, 20 ms
         * field -> ~3 ms idle); the PWM FIFO empties in 144 us. Drain while
         * waiting, or the idle time becomes audio gaps. *[R0454: the FIFO is
         * 64 words, about 577 us (ADR-0056 R-AD3); 144 us is the polled
         * fallback's conservative rule. On the DMA path this call is the
         * producer, which refills freed segments.]* */
        am_audio_rpi4_drain(&g_audio);
#ifndef AM_CORES_FLIP   /* R0546 (ADR-0084 D8.6) */
        vs_poll();                              /* R0510-B: the deferred flip, if its vsync is due */
#endif
        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
#ifdef AM_CORES_K_PROBE
        pw_iterations++;
#endif
#ifdef AM_CORES_UNPACED
        /* R0589 (ADR-0095 D3, RATIFIED 2026-12-14; spec AU-3): the unpaced image - the wait's exit
         * test removed, nothing else. The body above runs once (the drain, the cntpct read kept as
         * the paced path's), then the field goes on: the governor's deadline and the lead sample
         * above still run. Never shipped (check_not_shipped_r0589.sh). */
        (void)now;
        break;
#else
        if ((int64_t)(now - deadline) >= 0) {
            break;   /* deadline reached (signed compare tolerates wrap) */
        }
#endif
    }
#ifdef AM_CORES_K_PROBE
    board_cores_k_pace_end(pw_iterations);
    }
#endif
#ifdef AM_CORES_C0P
    c0p_end(C0P_PACE, c0p_tp);
#endif
}

/* the stage images' per-field callback (their three call sites pass it unchanged): the shared body, with the
 * machine's own parity and clock as before R0528. The Kickstart image no longer calls it (ks_field calls
 * gov_field_at with the log's parity), so it is compiled only where a stage still does - a static left unused
 * would be a warning (Gate 3 read the compiler). */
#if !defined(AMINDS_KICKSTART) || (defined(AMINDS_BRINGUP_STAGES) && !defined(AM_ENGINE_PROFILE))
static void gov_field_paced(void *ctx)
{
    am_machine_t *m = (am_machine_t *)ctx;
    gov_field_at(m->timing.lace, m->timing.lof, m->timing.cck);
}
#endif

/*
 * R0470, and it is a Gate 3 finding rather than something the specification
 * foresaw: THE KEYBOARD MODEL IS NOW SHARED, so its declaration moves here.
 *
 * It used to sit with the R0422 bring-up stage's own statics, below both
 * conditionals, because that stage was its only user. R0470 gives it a second
 * one - ks_on_start binds it and ks_field ticks it, both inside
 * #ifdef AMINDS_KICKSTART, which closes before the old declaration - so the
 * file would not have compiled.
 *
 * ONLY the model moves. g_kbd_bridge and g_events stay with the smoke stage,
 * which is still their only user; that was read off the call sites, not
 * assumed. It stays OUTSIDE both #ifndef AM_ENGINE_PROFILE and
 * #ifdef AMINDS_KICKSTART, because the standard image's R0422 stage needs it
 * too - moving it inside would have fixed the Kickstart image by breaking the
 * other one.
 *
 * Static for the same ADR-0016 C10 reason g_machine is: nothing large lives
 * on link.ld's 16 KiB stack.
 */
static am_kbd_model_t    g_kbd_model;

#ifdef AMINDS_KICKSTART
/*
 * R0471 - the controller-port pointing/switch model. INSIDE the Kickstart
 * conditional, unlike g_kbd_model, and the difference is read off the call
 * sites rather than assumed: the keyboard model has two users (this stage
 * and the R0422 bring-up stage, which is why R0470 had to move it out),
 * while this one has exactly one. Outside, it would be an unused static in
 * the standard image.
 */
static am_pointing_model_t g_pointing_model;
/*
 * R0528 (ADR-0072 D1) - the Kickstart run's presentation log, caller-owned and
 * static (0.96 MB: nothing large lives on link.ld's 16 KiB stack, and the
 * machine object cannot hold it, ADR-0072 Context 7). kernel_main hands it to
 * guest_run_kickstart through guest_set_present_log; ks_field reads the
 * marker's parity from it and ks_on_status prints its instrument words - the
 * only members of the log the HAL reads (ADR-0072 D6, the §14.2 reading).
 */
static am_present_log_t g_pres_log;
/*
 * R0449 - the Kickstart stage's two HAL-side callbacks (guest_run_kickstart
 * owns the loop; the governor and the audio device are this file's).
 *
 * ks_on_start: called once after the ROM load, the reset and the sinks'
 * attach, before the first step - the governor prime, then R0447's counter
 * procedure (the LISTEN stage's four lines): zero the audio counters, re-arm
 * the instrument (gov_field_paced zeroes fifo_empty_drains/max_drain_gap once
 * more 1 s of Amiga time in, start-up gaps excluded - R0447 boot 10), clear
 * the PWM flags. Every status line's figure is cumulative from that arm.
 */
/*
 * R0454 (ADR-0056 D8 / A2.2(1)): the declared run end for a stage that
 * never ends. Named, not spelled at the comparison, so the ADR's number
 * and the code's are one thing (Manifest 7.2).
 */
#define AM_KS_D8_RUN_END_SECONDS 60u
static int g_ks_d8_printed;

/* ------------------------------------------------------------------ */
/*
 * R0463 Gate 3 part 4 (ADR-0059 D3/D5/D6/D7/D8/D9; ADR-0061 D1/D5.4/D6;
 * specs/sd_storage_path.md §5.1 I-SD16, §5.2 I-SD17, §6 I-SD18) - THE
 * STORAGE STAGE: the two stop points, and everything printed at them.
 *
 * THE LOAD runs inside ks_on_start BEFORE gov_prime(), so the loaded bytes
 * never pass through am_machine_init or am_machine_reset (guest.c has done
 * both by then and has not yet stepped) and the ADR-0056 D8 counters start
 * after the stop - which is why no resume is needed here. THE WRITE-BACK runs
 * from the t = 65 s status onward, never inside the t = 60 s status that
 * prints the D8 block, and resumes with gov_prime() alone (ADR-0059 D3).
 *
 * THE MEDIUM IS THE HAL'S, IN STATIC STORAGE (ADR-0061 D1.2: "THE CALLER OWNS
 * IT, IN STATIC STORAGE"). Not in am_machine_t - a diskette survives every
 * reset and outlives the machine that reads it - and not in the storage unit
 * either, which owns no image bytes (ADR-0059 D9). It is compiled into the
 * Kickstart image alone: no other stage inserts a diskette, and 880 KiB of
 * .bss is not carried by images that cannot use it.
 */

/* ADR-0059 D8 boot 1: "It lists /aminds/disks/ and loads Wb13_1.adf into the
 * medium." Spelled once. */
/*
 * R0478: the name comes from the build, not from this line. It was
 * hardcoded here, so any other diskette had to be RENAMED to "Wb13_1.adf"
 * on the card - which costs the Workbench image to try a demo. The default
 * is unchanged, so nothing that worked before behaves differently.
 */
#ifndef AMINDS_DISK_IMAGE
#define AMINDS_DISK_IMAGE "Wb13_1.adf"
#endif
#define AM_KS_DISK_IMAGE AMINDS_DISK_IMAGE

/* ADR-0059 D3: "from the t = 65 s status onward. It never runs inside the
 * t = 60 s callback that prints the D8 block." The assertion below is that
 * sentence in the code, so the two numbers can never drift into overlap. */
#define AM_KS_WRITEBACK_FIRST_SECONDS 65u

/*
 * R0470 (specs/input_integration.md §4): the keyboard model's service
 * interval, in microseconds - ONE PAL FRAME, because the hook that carries
 * it fires once per field (guest.c: R0470-R0520 when m->timing.frame
 * changed; R0521, ADR-0069 D6, when the bus closes a field - the line
 * watch's FIELD on bus.fields_closed).
 *
 * DERIVED, not rounded, from two ratified constants:
 *
 *     AM_TIMING_CCK_PER_FRAME_PAL / AM_TIMING_CCK_HZ_PAL
 *             = 70824 / 3546895 s = 19967 us
 *
 * It is AMIGA time, not host time (I-KB1). Feeding a timer_now() delta would
 * let a machine running at 3.3x real speed hand the guest keystrokes 3.3x
 * faster than a real keyboard can send them.
 *
 * Coarse next to the host oracle's 10 us, and that is safe by ADR-0034 D9.7's
 * design rather than by luck: the handshake is a LATCH owned by the CIA
 * (am_cia_t.sp_pulse, taken through am_cia_sp_pulse_take), so a 1 us KDAT
 * pulse cannot be missed by a slow tick, and byte transport is event-driven.
 * What this interval bounds is the model's only time constant, the 143 ms
 * resync (AM_KBD_HANDSHAKE_TIMEOUT_US) - and 19967 us is 7.16x finer.
 *
 * [R0565 (ADR-0040 Amendment A1, RATIFIED 2026-11-22; register row R-KS-FIELD-US): the derivation is the SHORT field's. After Kickstart
 * 1.3's VPOSW write at field 105 every non-interlaced field is long (313 lines, 71,051 CCK = 20,031.6 us), so this interval runs 0.32 %
 * slow against Amiga time and the 143 ms resync fires at about 143.5 ms - on host and board alike (refexport's RX_FIELD_US is the same
 * figure), so the Oracle and two-run determinism are untouched. Kept by the smallest correct change; the re-anchor thresholds that also use
 * it are wall-time "about a field" bounds, and 64 us is immaterial to them (specs/pacing_313.md section 1 (a)).]
 */
#define AM_KS_FIELD_US 19967u
_Static_assert(AM_KS_WRITEBACK_FIRST_SECONDS > AM_KS_D8_RUN_END_SECONDS,
               "ADR-0059 D3: a write-back stop may never fall inside the "
               "t = 60 s status that prints ADR-0056 D8's block");

/* ADR-0059 Context item 3 and D2: the mailbox EMMC2 clock is id 0x0000000c,
 * "distinct from 0x00000001 (EMMC)"; the power device labelled "SD Card" is
 * 0x00000000. Both are READ BACK as diagnostics, never set (D2). */
#define AM_KS_MBOX_CLOCK_EMMC2 0x0000000Cu
#define AM_KS_MBOX_POWER_SD    0x00000000u

static am_disk_medium_t g_disk_medium;
static am_sd_rpi4_t     g_sd;
/* R0592 (ADR-0097 D5, KS-6.1): the card stop's own words, in EVERY Kickstart image (they were the XD image's). g_xd_sd_ok keeps its name: the card's
 * SD initialisation succeeded; written by ks_card_stop only. g_ks_stop_start_us: the card stop's first statement records it; the `[XD] boot stop=` line
 * and ks_storage_load's `stop=` read it. */
static int      g_xd_sd_ok;
static uint64_t g_ks_stop_start_us;

/* The generic timer in microseconds - the stop's clock (spec §1.2). */
static uint64_t ks_now_us(void *ctx)
{
    uint64_t t;
    uint64_t f;

    (void)ctx;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t));
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f));
    return (f != 0u) ? (t * 1000000u) / f : 0u;
}

/* Spec §1.2 and §6: the unit hands over a finished line WITHOUT the prefix
 * and without a newline; prepending AM_STORAGE_LINE_PREFIX (spelled once,
 * I-SD12) and ending the line is the stage's half of that contract. */
static void ks_storage_print(void *ctx, const char *line)
{
    (void)ctx;
    uart0_puts(AM_STORAGE_LINE_PREFIX);
    uart0_puts(line);
    uart0_puts("\n");
}

/* The same prefix, for the stage's own lines (I-SD18). */
static void ks_line(const char *text)
{
    uart0_puts(AM_STORAGE_LINE_PREFIX);
    uart0_puts(text);
}

/* A mailbox read-back prints its value or says it failed - never a silent 0,
 * which would read as "the firmware answered zero" (spec §6's stage table). */
static void ks_put_query(int ok, uint32_t v)
{
    if (ok) {
        put_dec((uint64_t)v);
    } else {
        uart0_puts("failed");
    }
}

static int ks_bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    return am_sd_rpi4_read((am_sd_rpi4_t *)dev, lba, buf, count);
}

static int ks_bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    return am_sd_rpi4_write((am_sd_rpi4_t *)dev, lba, buf, count);
}

/* R0466 (spec §4.4, I-lba): the LBA the device failed at, so the seam's
 * refusal line names the failing block of a run of up to 1,760 rather than
 * the run's first. The storage unit still includes no am_sd_rpi4.h
 * (ADR-0059 D9) - the stage implements this over last_error.lba, exactly as
 * it implements read and write above. */
static uint32_t ks_bd_failed_lba(void *dev)
{
    return ((const am_sd_rpi4_t *)dev)->last_error.lba;
}

static const am_storage_blockdev_t g_ks_bd = {
    ks_bd_read, ks_bd_write, ks_bd_failed_lba, &g_sd
};
static const am_storage_env_t g_ks_env = { ks_storage_print, ks_now_us, NULL };

/*
 * R0525 (ADR-0068 Amendment A2) - DISK-IMAGE I/O's TWO HALVES. The R0480 and
 * R0482 write-through - the shadow and its arming, the counters, the
 * comparison, the write by LBA, the retry - is the am_disk_io unit now
 * (include/aminds/am_disk_io.h, src/hal/am_disk_io.c), and the history
 * comments of that code moved there with it. This file is the DRIVER: it wires
 * the unit, supplies the two card adapters below and sequences the halves at
 * the field boundary (ks_field, ks_persist, ks_disk_swap); NEITHER HALF CALLS
 * THE OTHER. `ks_quiet` and the storage view's live `generation` pointer are
 * gone (A2.D8, R-IC-QUIET): a bound callback that reads the drive is itself a
 * live read, and am_storage_status, its only consumer, has no caller.
 */
static am_disk_io_t g_disk_io;

/*
 * R0564 (ADR-0086 D7.6, RATIFIED by Francesco 2026-11-17) - THE DRIVE WORD: what DF0 holds, as this file knows it, one of three values
 * (am_dm_drive_t). Unconditional, in every image. Owner: the bus thread's boundary-time code ([driver], ADR-0071 D11). Its writers are these
 * places only (tests/check_component_observation.sh row (13)): EMPTY at wiring (.bss zero); ks_catalogue_boot_drive at the boot, after the
 * insert's success test (CATALOGUED if the power-on name is an entry, FOREIGN if not); ks_dm_apply (EMPTY on EMPTY_LOAD and EMPTY_ARM,
 * CATALOGUED on ARMED); ks_swap_boundary (CATALOGUED on a successful insert, EMPTY on a refused one).
 * THE INVARIANT: `current` names the diskette in the drive, or the incoming one, exactly when this word is CATALOGUED; with FOREIGN it names
 * nothing in the drive; with EMPTY it names the entry whose load last failed, or 0 after a failed boot.
 */
static uint8_t g_df0_drive;

#ifdef AMINDS_DISK_MENU
/* R0564 (ADR-0086 D7.3; spec 4.5, 6.4): ks_menu_step's words ([driver], written by ks_menu_step only) and the panel. */
static am_fb_panel_t g_panel;            /* R0564 (spec 6.4): the panel, attached to g_fb once at wiring */
static uint32_t g_dm_first_field;        /* [driver] g_dm_fields at the first sight of the request waiting; 0 = none */
static uint32_t g_dm_fields;             /* [driver] ks_menu_step's own field count, once per call, every image */
static uint32_t g_dm_take_late;          /* [driver] takes made by the 6-field bound, not by the publication (dm_take_late) */
#ifdef AM_EXT_DRIVES
static uint8_t g_dm_aux;                 /* [driver] R0572 (A3.6): the aux of the outcome the take returned (the other unit of REFUSED_PENDING and REFUSED_INDRIVE) */
#endif
#endif

#ifndef AMINDS_BOARD_HASH   /* R0522 (ADR-0070 D1): the hash image refuses the swap and never wires the countdown */
/*
 * R0529 (ADR-0071) - THE SWAP'S COUNTDOWN: the diskette is out for N field
 * boundaries between the eject and the insert, so the guest can see it leave
 * and nothing in flight crosses onto the next one. The unit counts and calls
 * nothing; this file sequences (ks_disk_swap, ks_swap_boundary).
 */
static am_disk_swap_t g_swap;
#endif /* !AMINDS_BOARD_HASH */

/*
 * The card adapters: the only callers of the storage unit's write and load.
 * The views are built with positional initialisers in the struct's order
 * (bytes, generation, quiet, quiet_ctx), so this file names none of the
 * fields A2.D8 unbinds. The one cast, in ks_card_write, is because the
 * storage unit's view type has a non-const `bytes`; the unit only READS it
 * (am_storage_rpi4.c:952-953, test_write_sectors).
 */
static int ks_card_write(void *ctx, const uint8_t *bytes, uint32_t first, uint32_t count)
{
    am_storage_medium_view_t v = { (uint8_t *)bytes, NULL, NULL, NULL };

    (void)ctx;
    return am_storage_write_sectors(&g_ks_bd, &v, first, count);
}

static int ks_card_load(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us)
{
    am_storage_medium_view_t v = { dst, NULL, NULL, NULL };

    (void)ctx;
    return am_storage_load(&g_ks_bd, &g_ks_env, name, &v, stop_start_us);
}

static const am_disk_io_card_t g_ks_card = { ks_card_write, ks_card_load, ks_now_us, NULL };

#ifdef AM_EXT_DRIVES
#include "aminds/am_xd_config.h"
/*
 * R0571 (ADR-0092, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; specs/external_drives_board.txt 5.2, 7.2, 7.3) - DF1-DF3
 * ON THE BOARD. A medium and a disk I/O instance per external drive, statics like DF0's (the board has no allocator), for all three drives
 * whatever the profile; only the drives the configuration connects (1..g_xd_n) are wired and used. The card adapters carry the drive in
 * their ctx (an index cast through uintptr_t), so each drive's write and load reach its own storage record (ADR-0092 D4, D5.1); DF0's
 * adapters above are unchanged.
 */
static am_disk_medium_t g_xd_medium[3];
static am_disk_io_t     g_xd_io[3];
static uint32_t g_xd_ident[4];      /* [driver] per drive (0 = DF0): the identity (first data cluster) of what it holds or of its incoming
                                     * diskette while the countdown targets it; 0 when empty (ADR-0092 D7.2) */
static uint8_t  g_xd_n;             /* [driver] the configuration's N, the connected external drives; written by the boot stop only */
/* R0572 (ADR-0086 Amendment A3.7, RATIFIED by Francesco 2026-11-25; spec 4.2) - THE MENU'S PER-DRIVE WORDS for DF1-DF3 (index 0 unused: DF0's are
 * g_df0_drive and the catalogue's `current`, ADR-0092 D7.1a). Owner: the bus thread's boundary-time code ([driver]). Written at these places only
 * (tests/check_component_observation.sh row (13)): ks_xd_poweron (success -> CATALOGUED with the entry's index, failure -> EMPTY); ks_dm_apply_unit
 * (ARMED -> CATALOGUED with the requested index, EMPTY_LOAD and EMPTY_ARM -> EMPTY); ks_swap_boundary for a target unit >= 1. Wiring leaves them EMPTY / 0. */
static uint8_t  g_xd_drive[4];      /* [driver] am_dm_drive_t per unit: EMPTY or CATALOGUED (DF1-DF3 are never FOREIGN, ADR-0092 D5.2) */
static uint16_t g_xd_idx[4];        /* [driver] the catalogue index of what the drive holds, or of its incoming diskette; meaningful with CATALOGUED */
static am_xd_config_t g_xd_cfg;     /* the configuration as parsed (the names); written by the boot stop only */
static uint8_t  g_xd_cfg_buf[AM_XD_CFG_MAX];   /* /aminds/drives.txt's bytes (ADR-0092 D2.2) */
#ifndef AMINDS_BOARD_HASH
static uint8_t  g_swap_unit;        /* [driver] the countdown's target drive, written when it is armed (ADR-0092 D7.1; S1 a: one countdown) */
#endif

static int ks_card_write_u(void *ctx, const uint8_t *bytes, uint32_t first, uint32_t count)
{
    am_storage_medium_view_t v = { (uint8_t *)bytes, NULL, NULL, NULL };

    return am_storage_write_sectors_rec(&g_ks_bd, (unsigned)(uintptr_t)ctx, &v, first, count);
}

static int ks_card_load_u(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us)
{
    am_storage_medium_view_t v = { dst, NULL, NULL, NULL };

    return am_storage_load_rec(&g_ks_bd, &g_ks_env, (unsigned)(uintptr_t)ctx, name, &v, stop_start_us);
}

static const am_disk_io_card_t g_xd_card[3] = {
    { ks_card_write_u, ks_card_load_u, ks_now_us, (void *)(uintptr_t)1u },
    { ks_card_write_u, ks_card_load_u, ks_now_us, (void *)(uintptr_t)2u },
    { ks_card_write_u, ks_card_load_u, ks_now_us, (void *)(uintptr_t)3u }
};

/* the drive's instance: DF0's g_disk_io or DF1-DF3's */
static am_disk_io_t *ks_xd_io(uint8_t unit)
{
    return (unit == 0u) ? &g_disk_io : &g_xd_io[unit - 1u];
}

#ifndef AMINDS_BOARD_HASH   /* the swap's prints only: the hash image refuses the swap (ADR-0070 D1) */
/* ADR-0092 D8.1, spec 7.5: a line's tag, then `df<K> ` for DF1-DF3; DF0's lines are byte for byte today's */
static void ks_xd_tag(const char *tag, uint8_t unit)
{
    uart0_puts(tag);
    if (unit >= 1u) {
        uart0_puts("df");
        put_dec((uint64_t)unit);
        uart0_puts(" ");
    }
}
#endif

/* ADR-0092 D6.1, spec 7.1: ks_persist's body for drive `unit`'s instance, the governor re-anchored when the stop reached one field */
static void ks_xd_persist_unit(uint8_t unit)
{
    uint64_t stop_us = am_disk_io_persist(ks_xd_io(unit));

    if (stop_us >= (uint64_t)AM_KS_FIELD_US) {
        gov_prime();
    }
}
#endif /* AM_EXT_DRIVES */


/*
 * R0479 - THE CATALOGUE FILTER. A name is a diskette when it is not a
 * directory, ends in ".adf" or ".ADF", and does not begin with "._".
 *
 * The "._" rule is not tidiness: Francesco's own boot listing shows
 * `._Wb13_1.adf` and `._demo_Wb13_1.adf` at 4,096 bytes - macOS resource
 * forks, created whenever a card is written on a Mac. They end in .adf and
 * they are not diskettes, so a gesture that cycled onto one would eject a
 * working disk to load 4 KB of metadata.
 */
static void ks_catalog_entry(void *ctx, const char *name, int is_dir)
{
    am_disk_select_t *sel = (am_disk_select_t *)ctx;
    unsigned n = 0u;

    if (sel == NULL || name == NULL || is_dir != 0) {
        return;
    }
    if (name[0] == '.' && name[1] == '_') {
        return;
    }
    while (name[n] != '\0') {
        n++;
    }
    if (n < 5u) {
        return;                       /* shorter than "x.adf" */
    }
    if (name[n - 4u] != '.'
            || (name[n - 3u] != 'a' && name[n - 3u] != 'A')
            || (name[n - 2u] != 'd' && name[n - 2u] != 'D')
            || (name[n - 1u] != 'f' && name[n - 1u] != 'F')) {
        return;
    }
    if (am_disk_select_add(sel, name) == 0) {
        /* R0564 (ADR-0086 D6.2): every refusal prints, instead of R0479's silent drop; a name is refused, never truncated */
        int why = am_disk_select_refusal(sel, name);
        uart0_puts("[R0564] not in the catalogue: ");
        uart0_puts(name);
        uart0_puts((why == AM_DS_REFUSE_FULL) ? " (full)\n" : " (name too long)\n");
    }
}

/*
 * R0564 (ADR-0086 D6.4; spec 4.5, C-8) - THE CATALOGUE AT BOOT, factored out of ks_storage_load so the host tests reach it (T-SWAP): the
 * unit zeroed, the listing walk (R0479's filter above), then the SORT, right after the walk and before anything takes an index (the boot's
 * lookup is an index search, so a sort after it would leave `current` naming another entry), then the sorted catalogue printed once, 1-based
 * (G1-8), so that the capture, the gesture and the menu agree.
 */
static void ks_catalogue_boot(void)
{
    am_disk_select_t *sel = kbd_input_disk_select();
    uint32_t i;

    am_disk_select_init(sel);
    (void)am_storage_list_each(&g_ks_bd, &g_ks_env, ks_catalog_entry, sel);
    am_disk_select_sort(sel);
    for (i = 0u; i < sel->count; i++) {
        uart0_puts("[R0564] catalogue ");
        put_dec((uint64_t)(i + 1u));
        uart0_puts(": ");
        uart0_puts(sel->name[i]);
        uart0_puts("\n");
    }
}

/* R0564 (ADR-0086 D7.6): the boot's write of the drive word, after the insert's success test only: the lookup's result, which R0479
 * discarded, is kept for it. */
static void ks_catalogue_boot_drive(int found)
{
    g_df0_drive = (uint8_t)(found ? AM_DM_DRIVE_CATALOGUED : AM_DM_DRIVE_FOREIGN);
}


/*
 * Spec §6 / I-SD18: the block device's own failure, with the raw register
 * values that decided it. The unit never prints (spec §1.1), so this is the
 * ONLY place am_sd_rpi4_error_name's 25 spellings can reach a capture.
 */
static void ks_sd_error(const char *op)
{
    const am_sd_rpi4_error_t *e = &g_sd.last_error;

    ks_line("sd: ");
    uart0_puts(op);
    uart0_puts(" refused ");
    uart0_puts(am_sd_rpi4_error_name(e->code));
    uart0_puts(" step=");
    put_dec((uint64_t)(unsigned)e->step);
    uart0_puts(" cmd=");
    put_dec((uint64_t)e->cmd);
    uart0_puts(" present=");
    put_hex32(e->present_state);
    uart0_puts(" int=");
    put_hex32(e->int_status);
    uart0_puts(" resp=");
    put_hex32(e->response);
    uart0_puts(" reset=");
    put_dec((uint64_t)(unsigned)e->reset_timeout);
    uart0_puts("\n");
}
/*
 * R0592 (ADR-0097 D5, KS-6.1, RATIFIED by Francesco 2026-12-15, "a: ratifico (Recommended)"; ADR-0092 D3.1 and ADR-0059 Amendment A4 annotated) - THE CARD'S
 * FIRST STOP, in EVERY Kickstart image, BEFORE THE MACHINE IS COMPOSED (no machine exists, so ADR-0059 D3's definition holds). It was the first half of
 * ks_xd_boot_stop (R0571) and is that text, UNCHANGED, moved out: the first statement records the stop's start time; the four mailbox read-backs, the
 * as-found dump and the 1v8 line, the base clock, am_sd_rpi4_init with its lines. Returns 1 if the card initialised (g_xd_sd_ok = 1), 0 if not (ks_sd_error
 * already printed): that is the CARD refusal of ks_rom_step, and the board halts (ADR-0097 D6).
 */
static int ks_card_stop(void)
{
    uint32_t as_found[AM_SD_RPI4_AS_FOUND_WORDS];
    uint32_t fw = 0u;
    uint32_t rate = 0u;
    uint32_t meas = 0u;
    uint32_t power = 0u;
    int fw_ok;
    int rate_ok;
    int meas_ok;
    int power_ok;
    unsigned i;
    unsigned j;
    int rc;

    g_ks_stop_start_us = ks_now_us(NULL);

    /* The mailbox read-backs (ADR-0059 D7.3, D7.4), in sequence: g_mbox is
     * am_fb_rpi4.c's single message buffer and the ordering is ours (D2). */
    fw_ok = am_fb_rpi4_query_firmware_revision(&fw);
    rate_ok = am_fb_rpi4_query_clock_rate(AM_KS_MBOX_CLOCK_EMMC2, &rate);
    meas_ok = am_fb_rpi4_query_clock_rate_measured(AM_KS_MBOX_CLOCK_EMMC2, &meas);
    power_ok = am_fb_rpi4_query_power_state(AM_KS_MBOX_POWER_SD, &power);

    ks_line("sd: fw=");
    ks_put_query(fw_ok, fw);
    uart0_puts(" emmc2=");
    ks_put_query(rate_ok, rate);
    uart0_puts("Hz measured=");
    ks_put_query(meas_ok, meas);
    uart0_puts("Hz power0=");
    ks_put_query(power_ok, power);
    uart0_puts("\n");

    /* The as-found dump, BEFORE the first write to the controller (ADR-0059
     * D7.1, D7.2; spec §3.1): 64 words of 000h-0FFh, and the signalling
     * state, exactly as the firmware left them. */
    am_sd_rpi4_read_as_found(as_found);
    for (i = 0u; i < AM_SD_RPI4_AS_FOUND_WORDS; i += 8u) {
        ks_line("sd: asfound ");
        put_hex32(i * 4u);
        for (j = 0u; j < 8u; j++) {
            uart0_putc(' ');
            put_hex32(as_found[i + j]);
        }
        uart0_puts("\n");
    }
    ks_line("sd: signaling 1v8=");
    put_dec((uint64_t)AM_SD_AS_FOUND_1V8(as_found));
    uart0_puts("\n");

    /* The base clock is an INPUT (spec §1.1): the unit makes no mailbox call.
     * A failed query hands in 0, which spec §3.3 refuses only if
     * Capabilities' own base clock reads 0 as well. */
    g_sd.mbox_base_clock_hz = rate_ok ? rate : 0u;
    rc = am_sd_rpi4_init(&g_sd);
    if (rc != AM_SD_OK) {
        ks_sd_error("init");
        return 0;
    }
    ks_line("sd: init ok base=");
    put_dec((uint64_t)g_sd.base_clock_hz);
    uart0_puts("Hz mbox=");
    put_dec((uint64_t)(unsigned)g_sd.base_clock_from_mailbox);
    uart0_puts(" id=");
    put_dec((uint64_t)g_sd.id_clock_hz);
    uart0_puts("Hz data=");
    put_dec((uint64_t)g_sd.data_clock_hz);
    uart0_puts("Hz ver=");
    put_dec((uint64_t)g_sd.host_version);
    uart0_puts(" ocr=");
    put_hex32(g_sd.ocr);
    uart0_puts(" rca=");
    put_hex32(g_sd.rca);
    uart0_puts(" us=");
    put_dec(g_sd.init_us);
    uart0_puts("\n");
    g_xd_sd_ok = 1;
    return 1;
}

/*
 * R0592 (ADR-0097 D3, D4, D6; spec KS-2, KS-3, KS-8, KS-9) - THE ROM STEP, in EVERY Kickstart image, after ks_card_stop and before the composition. It
 * reads /aminds/ROM/Kickstart_A500.ROM (am_storage_read_rom: exactly 262,144 bytes, a wrong size refused before a byte is read), hashes the bytes
 * (am_sha256), checks size and digest against the known list (am_ksrom_check), and on OK hands the bytes to the stage (guest_set_kickstart_rom) and
 * returns 1. On ANY refusal - the card (`card_ok` 0, mount, not FAT32), the file absent, the wrong size, an unknown digest, a read error - it prints
 * the UART lines (every one prefixed "[KSROM] "), draws the Aminds logo and the message (am_fb_rpi4_stop_screen), drains the UART and returns 0: the
 * caller's Kickstart block ENDS there (KS-8.6): no machine is composed, the drives.txt is not read, nothing later runs. No ROM byte is ever printed.
 * The halted board is HARMLESS, not stopped (KS-6.6): cores 1-3 and the USB host were released earlier and run idle.
 */
static uint8_t g_ks_rom_buf[AM_KSROM_SIZE] __attribute__((aligned(64)));   /* the card's ROM, in .bss; written by the CPU (polled PIO), read once by am_memory_load_rom */
static char    g_ks_rom_hex[65];                                           /* its digest, 64 hex characters, handed to the stage for the banner's prefix */

static int ks_rom_step(int card_ok)
{
    uint32_t len = 0u;
    int rc;
    unsigned kind = AM_KSROM_MSG_READ;
    unsigned idx = 0u;
    unsigned i;
    unsigned nl;
    uint32_t msg_n = 0u;
    uint64_t t0;
    uint64_t t1;
    uint64_t t2;
    uint8_t digest[AM_SHA256_DIGEST_BYTES];
    am_sha256_t sha;
    char text[AM_KSROM_MAX_LINES][AM_KSROM_LINE_MAX];
    const char *lines[AM_KSROM_MAX_LINES];
    uint8_t accent[AM_KSROM_MAX_LINES];

    if (!card_ok) {
        uart0_puts("[KSROM] REFUSED card init detail=");
        uart0_puts(am_sd_rpi4_error_name(g_sd.last_error.code));
        uart0_puts("\n");
        kind = AM_KSROM_MSG_CARD;
        goto refuse;
    }
    uart0_puts("[KSROM] path=" AM_STORAGE_KS_ROM "\n");
    t0 = ks_now_us(NULL);
    rc = am_storage_read_rom(&g_ks_bd, &g_ks_env, g_ks_rom_buf, AM_KSROM_SIZE, AM_KSROM_SIZE, &len);
    t1 = ks_now_us(NULL);
    if (rc == AM_STORAGE_ERR_ABSENT) {
        uart0_puts("[KSROM] REFUSED absent fr=");
        put_dec((uint64_t)am_storage_last_fr());
        uart0_puts("\n");
        kind = AM_KSROM_MSG_ABSENT;
        goto refuse;
    }
    if (rc == AM_STORAGE_ERR_SIZE) {
        uart0_puts("[KSROM] REFUSED size=");
        put_dec((uint64_t)len);
        uart0_puts(" want=262144\n");
        msg_n = len;
        kind = AM_KSROM_MSG_SIZE;
        goto refuse;
    }
    if (rc == AM_STORAGE_ERR_MOUNT || rc == AM_STORAGE_ERR_NOT_FAT32) {
        uart0_puts(rc == AM_STORAGE_ERR_MOUNT ? "[KSROM] REFUSED card mount detail=" : "[KSROM] REFUSED card not-fat32 detail=");
        uart0_puts(am_storage_error_name(rc));
        uart0_puts("\n");
        kind = AM_KSROM_MSG_CARD;
        goto refuse;
    }
    if (rc != AM_STORAGE_OK) {
        uart0_puts("[KSROM] REFUSED read code=");
        uart0_puts(am_storage_error_name(rc));
        uart0_puts(" lba=");
        put_dec((uint64_t)g_sd.last_error.lba);
        uart0_puts("\n");
        kind = AM_KSROM_MSG_READ;
        goto refuse;
    }
    am_sha256_init(&sha);
    am_sha256_update(&sha, g_ks_rom_buf, (size_t)len);
    am_sha256_final(&sha, digest);
    t2 = ks_now_us(NULL);
    am_ksrom_hex(digest, g_ks_rom_hex);
    if (am_ksrom_check(len, digest, &idx) == AM_KSROM_BADSIZE) {   /* unreachable here: the reader refused a wrong size (KS-2.1) - a defence */
        uart0_puts("[KSROM] REFUSED size=");
        put_dec((uint64_t)len);
        uart0_puts(" want=262144\n");
        msg_n = len;
        kind = AM_KSROM_MSG_SIZE;
        goto refuse;
    }
    if (am_ksrom_check(len, digest, &idx) != AM_KSROM_OK) {
        uart0_puts("[KSROM] REFUSED unknown size=");
        put_dec((uint64_t)len);
        uart0_puts(" sha256=");
        uart0_puts(g_ks_rom_hex);
        uart0_puts("\n");
        kind = AM_KSROM_MSG_UNKNOWN;
        goto refuse;
    }
    uart0_puts("[KSROM] ok size=");
    put_dec((uint64_t)len);
    uart0_puts(" sha256=");
    uart0_puts(g_ks_rom_hex);
    uart0_puts(" rom=\"");
    uart0_puts(am_ksrom_name(idx));
    uart0_puts("\" read_us=");
    put_dec(t1 - t0);
    uart0_puts(" hash_us=");
    put_dec(t2 - t1);
    uart0_puts("\n");
    guest_set_kickstart_rom(g_ks_rom_buf, len, g_ks_rom_hex);
    return 1;

refuse:
    uart0_puts("[KSROM] STOPPED: no Kickstart ROM - the machine is not started. Halting.\n");
    nl = am_ksrom_message(kind, msg_n, text);
    for (i = 0u; i < nl; i++) {
        lines[i] = text[i];
        accent[i] = (uint8_t)(i == 0u);
    }
    am_fb_rpi4_stop_screen(&g_fb, lines, accent, nl);
    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */
    return 0;
}

#ifdef AM_EXT_DRIVES
/*
 * R0571 (ADR-0092 D3.1, D2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; spec 3.1, 2.2-2.6) - THE CONFIGURATION'S BOOT STOP, BEFORE THE
 * MACHINE IS COMPOSED (the boot order O1, R-XD-BOOTORDER). Called once, from kernel_main's Kickstart block after ks_card_stop and ks_rom_step (R0592,
 * ADR-0097 D5: only after the ROM step returned 1, so a refused ROM never reads drives.txt, KS-8.7) and before guest_run_kickstart: it reads and parses
 * /aminds/drives.txt once, prints its [XD] line, and hands the profile to the stage (guest_set_machine_profile). [R0592: the card's read-backs, the
 * as-found dump and am_sd_rpi4_init are ks_card_stop's now, in every image; this function no longer touches the mailbox.] Every outcome is a printed
 * line; none halts: a drives.txt refusal of any kind gives a500_pal (D2.5). In an XD image these lines print before the Kickstart banner (D3.1); this
 * stop prints its own duration on the line `[XD] boot stop=<n>us`, which runs from the card stop's start (g_ks_stop_start_us) and so covers the ROM
 * read and hash too (ADR-0097 KS-9.5).
 */
static void ks_xd_boot_stop(void)
{
    int rc;
    uint32_t len = 0u;
    char why[48];

    if (!g_xd_sd_ok) {
        g_xd_cfg.reason = AM_XD_R_UNREAD;                 /* defence: the stop is called only after the ROM step, which needs the card */
    } else {
        /* ADR-0092 D2.2: the configuration, read once; D2.5: every refusal is the DF0-only profile */
        rc = am_storage_read_config(&g_ks_bd, &g_ks_env, g_xd_cfg_buf, AM_XD_CFG_MAX, &len);
        if (rc == AM_STORAGE_OK) {
            (void)am_xd_config_parse(g_xd_cfg_buf, len, &g_xd_cfg);
        } else {
            g_xd_cfg.reason = (rc == AM_STORAGE_ERR_ABSENT) ? AM_XD_R_ABSENT
                            : (rc == AM_STORAGE_ERR_SIZE)   ? AM_XD_R_LONG : AM_XD_R_UNREAD;
        }
    }
    /* spec 2.6: the line, once, before the first step */
    uart0_puts("[XD] drives.txt: ");
    if (g_xd_cfg.reason == AM_XD_OK) {
        uart0_puts("external=");
        put_dec((uint64_t)g_xd_cfg.ext);
        uart0_puts(" profile=");
        uart0_puts(am_xd_config_profile_name(&g_xd_cfg));
        g_xd_n = g_xd_cfg.ext;
    } else {
        am_xd_config_reason_text(&g_xd_cfg, g_xd_cfg.reason, why, (uint32_t)sizeof why);
        uart0_puts(why);
        uart0_puts(" - profile a500_pal");
        g_xd_n = 0u;
    }
    uart0_puts("\n");
    guest_set_machine_profile(am_xd_config_profile(&g_xd_cfg));   /* a500_pal on any refusal (spec 2.5) */
    uart0_puts("[XD] boot stop=");
    put_dec(ks_now_us(NULL) - g_ks_stop_start_us);
    uart0_puts("us\n");
}

/*
 * R0571 (ADR-0092 D5.2, D5.3, D7.3; his B2 b, C-3 "a: si caricano comunque (Recommended)"; spec 6.1-6.2, 7.6) - DF1-DF3's POWER-ON
 * DISKETTES, after DF0's power-on path whatever its outcome, in drive order, between the reset and the first step. Each failure leaves the
 * drive connected and EMPTY with one printed line and the boot goes on; nothing here changes the profile. The catalogue is read directly
 * (s->count, s->name[]) by exact bytes, as DF0's power-on name is matched; `current` is not moved.
 */
static void ks_xd_poweron(am_machine_t *m)
{
    const am_disk_select_t *s = kbd_input_disk_select();
    uint8_t k;

    for (k = 1u; k <= g_xd_n; k++) {
        const char *name = g_xd_cfg.name[k - 1u];
        uint32_t id = 0u;
        uint32_t e;
        int in_cat = 0;
        int other = -1;
        uint8_t j;
        am_status_t st;

        g_xd_drive[k] = (uint8_t)AM_DM_DRIVE_EMPTY;               /* R0572 (spec 4.2): a failure below leaves the menu's word EMPTY */
        if (name[0] == '\0') {
            continue;                                             /* spec 6.2: unnamed, connected and empty */
        }
        for (e = 0u; e < s->count && !in_cat; e++) {             /* (a) by exact bytes */
            const char *a = s->name[e];
            const char *b = name;

            while (*a != '\0' && *a == *b) {
                a++;
                b++;
            }
            in_cat = (*a == '\0' && *b == '\0');
        }
        uart0_puts("[XD] df");
        put_dec((uint64_t)k);
        uart0_puts(" power-on: ");
        uart0_puts(name);
        if (!in_cat) {
            uart0_puts(" not in the catalogue\n");
            continue;
        }
        if (am_storage_identify(&g_ks_bd, &g_ks_env, name, &id) != AM_STORAGE_OK) {   /* (b) */
            uart0_puts(" cannot identify\n");
            continue;
        }
        for (j = 0u; j < k && other < 0; j++) {                   /* (c) DF0's identity and the lower drives' */
            if (g_xd_ident[j] != 0u && g_xd_ident[j] == id) {
                other = (int)j;
            }
        }
        if (other >= 0) {
            uart0_puts(" in DF");
            put_dec((uint64_t)(unsigned)other);
            uart0_puts("\n");
            continue;
        }
        if (am_disk_io_load(&g_xd_io[k - 1u], name, ks_now_us(NULL)) != 0) {           /* (d) */
            uart0_puts(" load failed\n");
            if (g_sd.last_error.code != AM_SD_OK) {
                ks_sd_error("io");
            }
            continue;
        }
#ifdef AMINDS_BOARD_HASH
        {
            /* spec 7.6 (ADR-0070 Amendment A2 D4): the drive's power-on medium and what it cost, after the insert's success only */
            char bm[AM_INREC_LINE_MAX];
            uint64_t t_ins = ks_now_us(NULL);

            st = am_disk_io_insert(&g_xd_io[k - 1u], m);                               /* (e) */
            t_ins = ks_now_us(NULL) - t_ins;
            if (st == AM_OK) {
                uart0_puts(" inserted\n");
                if (am_inrec_bm_format_unit(bm, sizeof bm, k, am_machine_medium_id_unit(m, k), (uint32_t)t_ins) > 0) {
                    uart0_puts(bm);
                    uart0_puts("\n");
                }
            }
        }
#else
        st = am_disk_io_insert(&g_xd_io[k - 1u], m);                                   /* (e) */
        if (st == AM_OK) {
            uart0_puts(" inserted\n");
        }
#endif
        if (st != AM_OK) {
            uart0_puts(" insert refused\n");
            continue;
        }
        g_xd_ident[k] = id;                                                            /* (f) */
        g_xd_drive[k] = (uint8_t)AM_DM_DRIVE_CATALOGUED;                               /* R0572 (spec 4.2): the menu's word and the entry's index */
        g_xd_idx[k] = (uint16_t)(e - 1u);
        ks_line("sd: inserted df");
        put_dec((uint64_t)k);
        uart0_puts(" generation=");
        put_dec((uint64_t)am_disk_io_published_generation(&g_xd_io[k - 1u]));
        uart0_puts("\n");
    }
}
#endif /* AM_EXT_DRIVES */

/*
 * THE LOAD STOP (spec §5.1, I-SD16). It returns nothing because every outcome
 * is a printed line: a refusal at any step leaves the machine with NO diskette
 * and the stage running. Halting would make a card fault an unbootable image,
 * and inserting anyway would hand the guest a blank diskette, since a refused
 * load leaves the bytes zeroed (I-SD11).
 */
static void ks_storage_load(am_machine_t *m)
{
    uint64_t stop_start_us;   /* R0571 (spec 3.3, review C-10): taken at the first remaining statement below; R0592: in EVERY image (ks_card_stop made the first part) */
    int rc;
    int found;   /* R0564: the boot lookup's result (ADR-0086 D7.6) */
    am_status_t st;

    /* R0571 (ADR-0092 D3.3; spec 3.3) and, in EVERY image from R0592 (ADR-0097 D5, KS-6.2): the read-backs, the dump and the SD's initialisation were made
     * by ks_card_stop before the composition (a refused initialisation never reaches here: the Kickstart block ended at the ROM step, KS-8.6); the guard
     * below stays as a defence, as `init refused` did in a default image. DF0's printed stop= therefore covers the catalogue and the load only. */
    stop_start_us = ks_now_us(NULL);
    if (!g_xd_sd_ok) {
        return;
    }

    /* R0525 (ADR-0068 A2.D2, D8): the unit's wiring replaces I-SD10's four
     * view assignments - no live `generation` pointer, no writes-quiet
     * callback. The buffer starts lent: nothing is inserted yet. */
    am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
#ifdef AM_EXT_DRIVES
    {   /* R0571 (spec 5.3): DF1..DFN wired, each with its medium, its record's adapters and its unit */
        uint8_t k;

        for (k = 1u; k <= g_xd_n; k++) {
            am_disk_io_init_unit(&g_xd_io[k - 1u], k, &g_xd_medium[k - 1u], &g_xd_card[k - 1u], (uint64_t)AM_KS_FIELD_US);
        }
    }
#endif
#ifndef AMINDS_BOARD_HASH
    /* R0529 (ADR-0071 D2): the interval is C-SW1's 100 fields, above the floor, which is the larger of two
     * bounds; both are asserted here, the second against the machine's own constants. 16,383 is DSKLEN's 14-bit
     * length field (AHRM node0192, Table 8-6), the longest DMA write, in words of AM_DRIVE_WORD_CCK colour clocks. */
    _Static_assert(AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS, "ADR-0071 D2: the interval is not below the floor");
    _Static_assert(AM_DISK_SWAP_WRITE_FIELDS >= (16383u * AM_DRIVE_WORD_CCK + AM_TIMING_CCK_PER_FRAME_PAL - 1u) / AM_TIMING_CCK_PER_FRAME_PAL,
                   "ADR-0071 D2 (b)(ii): the floor covers the longest DMA write at the machine's own word time and field");
    (void)am_disk_swap_init(&g_swap, AM_DISK_SWAP_INTERVAL_FIELDS);   /* OK by the asserts; an unwired unit refuses to arm (U5) */
#endif

    /* ADR-0059 D8 boot 1: the listing, then the load. */
    /*
     * R0479: the catalogue is built from the SAME walk that prints the
     * listing, so what a capture shows and what the gesture cycles through
     * cannot disagree. Directories are skipped, and so are macOS resource
     * forks - Francesco's own card carries `._Wb13_1.adf` and
     * `._demo_Wb13_1.adf`, 4,096 bytes each, which are not diskettes and
     * would fail to load if the gesture ever reached one (R-DS2).
     */
    ks_catalogue_boot();   /* R0564: the walk, the sort, the print (ADR-0086 D6.4) */
    rc = am_disk_io_load(&g_disk_io, AM_KS_DISK_IMAGE, stop_start_us);
    if (rc != 0) {
        if (g_sd.last_error.code != AM_SD_OK) {
            ks_sd_error("io");   /* a card error reaches the capture with its
                                  * registers, not as a bare dev= code */
        }
#ifdef AM_EXT_DRIVES
        ks_xd_poweron(m);        /* R0571 (C-3 a, spec 6.1): DF1-DF3's power-on loads whatever DF0's outcome */
#endif
        return;                  /* no diskette; the stage goes on (I-SD16) */
    }

    /* The insert, between the reset and the first step - the window ADR-0059
     * D3 asks for and ADR-0061 D6 requires of every caller. */
    /* R0479: so the FIRST gesture moves on from what is actually in the
     * drive, not from the top of the list. */
    /* R0564 (ADR-0086 D7.6): the result is kept - FOREIGN when the power-on name is not an entry (Context 13's four cases) */
    found = am_disk_select_set_current(kbd_input_disk_select(), AM_KS_DISK_IMAGE);
#ifdef AMINDS_BOARD_HASH
    {
        /*
         * R0522 (ADR-0070 D4; ADR-0069's delegated measurement): THE POWER-ON
         * MEDIUM'S IDENTITY AND WHAT IT COST. medium_id is FNV-1a 64 over the
         * 901,120 bytes, computed by the insert (ADR-0069 D4); insert_us is
         * the insert's wall time on the Pi. Printed directly, before the
         * loop: the tool compares it with `oracle fnv` of the ADF it replays.
         */
        char bm[AM_INREC_LINE_MAX];
        uint64_t t_ins = ks_now_us(NULL);

        st = am_disk_io_insert(&g_disk_io, m);   /* R0525: the insert and the mirror's seeding copy */
        t_ins = ks_now_us(NULL) - t_ins;
        if (st == AM_OK && am_inrec_bm_format(bm, sizeof bm, am_machine_medium_id(m),
                                              (uint32_t)t_ins) > 0) {
            uart0_puts(bm);
            uart0_puts("\n");
        }
    }
#else
    st = am_disk_io_insert(&g_disk_io, m);
#endif
    if (st != AM_OK) {
        ks_line("sd: insert refused status=");
        put_dec((uint64_t)(unsigned)st);
        uart0_puts("\n");
#ifdef AM_EXT_DRIVES
        ks_xd_poweron(m);             /* R0571 (C-3 a, spec 6.1) */
#endif
        return;
    }
    ks_catalogue_boot_drive(found);   /* R0564: after the insert's success test only */
    ks_line("sd: inserted df0 generation=");
    put_dec((uint64_t)am_disk_io_published_generation(&g_disk_io));
    uart0_puts("\n");
#ifdef AM_EXT_DRIVES
    g_xd_ident[0] = am_storage_rec_identity(0u);   /* R0571 (spec 7.3): DF0's identity, record 0's */
    ks_xd_poweron(m);                              /* R0571 (spec 6.1): DF1-DF3, after DF0's power-on path */
#endif
}

#ifdef AM_CORES_FLIP
/*
 * R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D3.8, D7.1, D7.3, D15.2; SPEC 4.3, 7.1): THE HANDOVER, THE TEARDOWN AND
 * THE STATUS BLOCK of the Kickstart flip image.
 *
 * fc_start runs in ks_on_start where vs_calibrate stood (the #else branch of #ifdef AMINDS_VSYNC_ALIGN, which a flip image always takes),
 * after ks_storage_load and gov_prime and after every other call that reaches the mailbox. If the grant is below five buffers (or its readback
 * is 0) it prints the refusal and returns: g_fc_active stays 0 and the image runs R0543's code (D3.8). Otherwise it fills ctl (with `shown`
 * from the driver's checked echo), stores back's initial value - ONCE, before ctl.start, never after (D3.2, Amends 3b) - enters the driver's
 * started mode, sets g_fc_active, closes core 0's mailbox and release-stores ctl.start. With the cut (AM_CORES_FLIP_CUT, Gate 3 part B) it installs
 * the cut hook ks_cut after g_fc_active is set and before the mailbox closes (specs/flip_core.md 4.3, M8).
 */
#ifdef AM_CORES_FLIP_CUT
/*
 * R0546 Gate 3 part B (ADR-0084 D6.1, D6.2; SPEC 6.2): THE CUT AT THE FIELD MARKER, the hook the driver's fb_on_frame calls immediately after the
 * marker row's on_line, in log order (not named ks_on_frame: R16 (g)). It reads the two log words ADR-0072 D6 lets the HAL read, hands the
 * sink the new field's parity so that the rows after the marker use it, and - under the lace gate of gov_present_gated, kept exactly (one cut
 * per field pair under LACE) - runs the cut of D4.3: D closes, the lowest free buffer becomes D, or none is free and the field is dropped
 * (cdrop). Non-blocking: one acquire load of `back`, no clean, no mailbox, no UART, no wait, no write to any machine object. It returns at once
 * while the flip core is not started (installed by fc_start only, after the grant was accepted; the guard is the not-started path's).
 *
 * > [Corrected 2026-11-17, R0564 Gate 3 (ADR-0086 D4.3, Amends row 23a; spec 6.4, C-12): a correction of this description, not a decision
 * > change.] With the disk menu (AMINDS_DISK_MENU) it also runs the panel's latch, am_fb_rpi4_panel_latch, inside the lace gate after
 * > fc0_cut. The latch writes core-0 words only: the two latched words (panel_top_x, panel_buf) on every latch; besides them `back` and
 * > `lseq` on a latch that follows a completed render; and, in the Inserting flow only, latched_mark, carried, published_nf and
 * > row_latch_head (one load of core 0's own fc.head). ADR-0084's annotation counted "two core-0 words, plus one load and one store of head";
 * > the count above is the exact one. Still no further load of a core-2 cell, no clean, no mailbox, no UART, no wait and no write to any
 * > machine object.
 * > [Corrected again 2026-11-18, ADR-0086 Amendment A1 (RATIFIED by Francesco 2026-11-18), A1.3 and Amends row 23a as rewritten:] the latch
 * > also stores THE SINK'S on_line MEMBER, on every latch: fb_on_line_panel while the panel is shown, else the sink's own (fb_on_line, or
 * > fb_on_line_c0p in probe images). That is one store to a HAL object (g_fb_sink); the machine's bus->display, the sink's on_frame and its
 * > ctx are untouched (ADR-0072 D4 as annotated, Amends 23b-23c).
 */
static void ks_cut(void *ctx)
{
    if (!g_fc_active) return;
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    unsigned lace = g_pres_log.field_lace & 1u;
    unsigned lof = g_pres_log.field_lof & 1u;

    am_fb_rpi4_set_field(fb, lace, lof);
    if (!lace || lof) {
        (void)fc0_cut(&fb->fc, &g_flip_shared.pub, &g_flip_shared.back);
#ifdef AMINDS_DISK_MENU
        am_fb_rpi4_panel_latch(fb);   /* R0564 (ADR-0086 D4.3): the panel's latch, once per presentation unit */
#endif
    }
}
#endif

static void fc_start(void)
{
    fc_ctl_t *c = &g_flip_shared.ctl;
    uint32_t shown;

    uart0_puts("[R0546] flip core: grant ");
    if (g_fb.fc_nbuf < AM_FB_RPI4_FC_NMIN) {
        uart0_puts("refused (virt_h=");
        put_dec((uint64_t)g_fb.fc_virt_h);
        uart0_puts(g_fb.fc_rerequest ? ", the 3072-row request failed: 1024 requested" : "");
        uart0_puts(")\n");
        return;
    }
    /* R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md CC-7.1, CC-7.4): the clean's
     * three words, through the pure helper the host test runs (T-RANGE); words that are not whole lines of the stride refuse the start, on the grant's own
     * line ("[R0546] flip core: grant refused (clean range)": the not-started path, core 0 keeps its clean in am_fb_rpi4_flip) */
    if (!fc_ctl_fill_clean(c, (uint64_t)(uintptr_t)g_fb.base, (uint64_t)am_fb_rpi4_clean_rows(&g_fb) * g_fb.pitch,
                           am_fb_rpi4_clean_stride(), g_fb.height, g_fb.pitch, g_fb.fc_nbuf)) {
        uart0_puts("refused (clean range)\n");
        return;
    }
    uart0_puts("ok (virt_h=");
    put_dec((uint64_t)g_fb.fc_virt_h);
    uart0_puts(")\n");
    shown = am_fb_rpi4_fc_shown(&g_fb);
    c->nbuf = g_fb.fc_nbuf;
    c->height = g_fb.height;
    c->pitch_bytes = (uint64_t)g_fb.pitch;
    c->hold_margin_us = AM_FC_MARGIN_US;
    c->phase_us = (uint32_t)(int32_t)AM_FC_PHASE_US;
    c->mode = FC_MODE_PRODUCT;
    c->health_ms = AM_FC_HEALTH_MS;
    c->reanchor0 = AM_FC_N1;
    c->h_guard_us = AM_FC_H_GUARD_US;
    c->l_late_us = AM_FC_L_LATE_US;
    c->win_ms = AM_FC_WIN_MS;
    c->shown = shown;
    atomic_store_explicit(&g_flip_shared.back.back, fc_pack(0u, 1u << shown), memory_order_relaxed);   /* once, before start (D3.2) */
    am_fb_rpi4_fc_start(&g_fb, shown);
    g_fc_last_tail = 0u;
    g_fc_stall_fields = 0u;
    g_fc_active = 1;
#ifdef AM_CORES_FLIP_CUT
    am_fb_rpi4_set_cut_hook(&g_fb, ks_cut, &g_fb);   /* R0546 part B (D3.2, D6.1): the only call site, once the flip core is started */
#endif
    g_fb_mbox_closed = 1;                 /* from here core 2 owns the property mailbox (D3.2, D3.3) */
    atomic_store_explicit(&c->start, 1u, memory_order_release);
    uart0_puts("[R0546] flip core: started (nbuf=");
    put_dec((uint64_t)g_fb.fc_nbuf);
    uart0_puts(AM_FC_CUT_TOKEN " phi=");
    put_signed((int64_t)AM_FC_PHASE_US);
    uart0_puts(" m=");
    put_dec((uint64_t)AM_FC_MARGIN_US);
    uart0_puts(")\n");
    /* R0582 (A-4, CC-11.2): the clean's words as core 2 reads them; the rule the build carries (L1, his ratification) */
    uart0_puts("[R0582] picture clean: core 2, rule L1, base=0x");
    put_hex64(c->fb_base);
    uart0_puts(", len=");
    put_dec(c->clean_len);
    uart0_puts(", stride=");
    put_dec((uint64_t)c->clean_stride);
    uart0_puts("\n");
}

/* the teardown (D15.2): at the Kickstart stage's end of run, outside any line - stop, then wait at most 100 ms of the counter for stat.ack */
static void fc_stop(void)
{
    uint64_t freq, t0, t;

    if (!g_fc_active) {
        return;
    }
    atomic_store_explicit(&g_flip_shared.ctl.stop, 1u, memory_order_release);
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t0) :: "memory");
    for (;;) {
        if (atomic_load_explicit(&g_flip_shared.stat.ack, memory_order_acquire) != 0u) {
            return;
        }
        __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t) :: "memory");
        if (t - t0 > (freq / 1000u) * AM_FC_STOP_MS) {
            uart0_puts("[R0546] flip core: stop timed out\n");
            return;
        }
    }
}

/* core 2's stack high-water mark (fstkhw): the worker painted its slice (g_smp_stack[1], core 2) above the canary; a diagnostic read */
static uint64_t fc_stack_high_water(void)
{
    const volatile uint64_t *w = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[1][8];
    const volatile uint64_t *top = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[1][SMP_STACK_SIZE];

    while (w < top && *w == SMP_STK_PATTERN) {
        w++;
    }
    return (uint64_t)((uintptr_t)top - (uintptr_t)w);
}

/* THE STATUS BLOCK (D7.1; SPEC 7.1), in the place of " vs: off" in flip images only; its snapshot also serves the health fields */
static int g_fc_snap_ok;
static uint64_t g_fc_snap[FS_NV];
static void fc_put_quad(uint64_t a, uint64_t b, uint64_t c, uint64_t d, int sgn)
{
    if (sgn) { put_signed((int64_t)a); uart0_puts("/"); put_signed((int64_t)b); uart0_puts("/"); put_signed((int64_t)c); uart0_puts("/"); put_signed((int64_t)d); }
    else { put_dec(a); uart0_puts("/"); put_dec(b); uart0_puts("/"); put_dec(c); uart0_puts("/"); put_dec(d); }
}
static void fc_status(void)
{
    const uint64_t *v = g_fc_snap;
    uint64_t freq, now, hage;

    g_fc_snap_ok = 0;
    if (!g_fc_active) {
        uart0_puts(" flip: refused");
        return;
    }
    if (!fc_read_stat(g_fc_snap)) {
        uart0_puts(" flip: torn");
        return;
    }
    g_fc_snap_ok = 1;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(now) :: "memory");
    hage = ((now - v[FS_TREAD]) * 1000u) / (freq ? freq : 1u);   /* the reading's age; before the first read t_read is 0: the uptime */
    uart0_puts(" flip: on n="); put_dec((uint64_t)g_fb.fc_nbuf);
    uart0_puts(AM_FC_CUT_TOKEN " mode=" AM_FC_MODE_TOKEN " phi="); put_signed((int64_t)AM_FC_PHASE_US);   /* mode: A-1 */
    uart0_puts(" m="); put_dec((uint64_t)AM_FC_MARGIN_US);
    uart0_puts(" fl="); put_dec(v[FS_FL]);
    uart0_puts(" fp="); put_dec(g_fb.fc.head);
    uart0_puts(" cdrop="); put_dec(g_fb.fc.cdrop);
    uart0_puts(" fdrop="); put_dec(v[FS_FDROP]);
    uart0_puts(" frep="); put_dec(v[FS_FREP]);
    uart0_puts(" fskip="); put_dec(v[FS_FSKIP]);
    uart0_puts(" fmis="); put_dec(v[FS_FMIS]);
    uart0_puts(" fage="); put_dec(v[FS_FAGE_MEAN]); uart0_puts("/"); put_dec(v[FS_FAGE_MAX]);
    uart0_puts(" fph="); put_dec(v[FS_PH5]); uart0_puts("/"); put_dec(v[FS_PH50]); uart0_puts("/"); put_dec(v[FS_PH95]);
    uart0_puts(" fcl="); put_dec(v[FS_CLN_LATE]);
    uart0_puts(" fcmax="); put_dec(v[FS_CLN_MAX]);   /* R0582 (A-4, CC-11.1): the clean's late takes, the window's longest clean (us) */
    uart0_puts(" fskew="); fc_put_quad(v[FS_SK_MIN], v[FS_SK_P50], v[FS_SK_P99], v[FS_SK_MAX], 1);
    uart0_puts(" frt="); fc_put_quad(v[FS_RT_MIN], v[FS_RT_P50], v[FS_RT_P99], v[FS_RT_MAX], 0);
    uart0_puts(" hrt="); put_dec(v[FS_HRT_MIN]); uart0_puts("/"); put_dec(v[FS_HRT_MAX]);
    uart0_puts(" hfail="); put_dec(v[FS_HFAIL]);
    uart0_puts(" fL="); put_dec(v[FS_FL_US]);
    uart0_puts(" fanc="); put_dec(v[FS_FANC_MAX]);
    uart0_puts(" fsync="); put_dec(v[FS_FSYNC]);
    uart0_puts(" fancbad="); put_dec(v[FS_FANCBAD]);
    uart0_puts(" fstall="); put_dec(g_fc_fstall);
    uart0_puts(" late="); put_dec(v[FS_LATE]);
    uart0_puts(" early="); put_dec(v[FS_EARLY]);
    uart0_puts(" mix="); put_dec(g_fb.fc_mix);   /* R0546 part B (D6.4): publications holding rows of the field after their marker */
    uart0_puts(" hage_ms="); put_dec(hage);
    uart0_puts(" fstkhw="); put_dec(fc_stack_high_water());
}
/* the health fields of the started mode: core 2's last reading (D3.6), " throttled=0x........ temp_mC=N" unchanged; none yet or torn: the
 * failure token today's line already uses */
static void fc_health_print(void)
{
    if (!g_fc_snap_ok || g_fc_snap[FS_TREAD] == 0u) {
        uart0_puts(" health=query-failed");
        return;
    }
    uart0_puts(" throttled=0x");
    put_hex32((uint32_t)g_fc_snap[FS_THR]);
    uart0_puts(" temp_mC=");
    put_dec(g_fc_snap[FS_TEMP]);
}
#endif /* AM_CORES_FLIP */
/*
 * R0520 (ADR-0068 D3) - THE /KBRST RE-ANCHOR, as the input port's
 * on_machine_reset callback (am_input_port_boundary calls it after a
 * successful am_machine_reset, before am_kbd_model_reset; it is skipped when
 * the reset fails, and ks_field then halts).
 *
 * R0475 GATE 4, FROM THE BOARD - THE GOVERNOR IS ANCHORED IN MACHINE TIME TOO,
 * AND THE REWIND UNMOORS IT. gov_deadline derives every deadline from
 * (cck_now - cck0) against a WALL stamp t0 taken at the run's first field.
 * The reset returns cck_now to zero and leaves t0 seventy-five seconds in the
 * past, so every later deadline lands far behind `now`, the throttle's wait
 * breaks immediately, and THE GOVERNOR SIMPLY STOPS PACING - not for a field,
 * but until machine time climbs back to where it was. Francesco's sitting
 * measured it: ratio=126 in the window after the reset and 115-124 for the
 * whole minute that followed, against 100 before.
 *
 * gov_prime() is the re-anchor the house already uses for a mid-run
 * discontinuity (ADR-0059 D3's D8 resume calls it and nothing else). Its
 * back_parity assignment is idempotent HERE by derivation, not by luck:
 * back_parity == last_flip_parity ^ 1 is an INVARIANT of the presenting path -
 * every flip records the half it presented and the toggle sets back_parity to
 * its complement, and a field that does NOT flip (R0488, ADR-0058 A2.D3 option
 * (b): the gated short field under LACE) changes neither side of it - so
 * gov_prime's recomputation of last_flip_parity ^ 1 yields the back_parity
 * already in force, whether or not this boundary flipped, and re-anchoring the
 * clock cannot disturb the field being drawn.
 *
 * FORBIDDEN here (ADR-0068 D3, check_input_boundary.sh check (6)):
 * am_machine_step, am_machine_line*, any model entry point.
 */
static void ks_kbrst_prime(void *ctx)
{
    (void)ctx;
    gov_prime();
}

static void ks_on_start(void *ctx)
{
    /* R0463 (ADR-0059 D3): THE LOAD STOP, before the prime. */
    ks_storage_load((am_machine_t *)ctx);

    /* R0479: D3 anchors the protected window at the PRIME, so this is
     * where it opens - not at the first field, and not at t=0. */
    g_d8_window_open = 1;
    g_d8_window_swaps = 0u;
    gov_prime();
#ifdef AMINDS_VSYNC_ALIGN
    /* R0510-B (2026-10-02 sitting: WITHDRAWN as default - see the release
     * document). Kept behind AMINDS_VSYNC_ALIGN=ON for a redesign: the board
     * showed every resync waiting a whole period (the tag returns >= 1.5 ms
     * after the vsync, so a call made inside that window misses it) and flips
     * late by up to a field whenever one machine step - a blit holding the
     * CPU's bus cycle - spans the predicted vsync; ratio fell to 98 and the
     * audio lead to -767 ms. Default OFF: immediate flips, as R0510-A. */
    vs_calibrate();
    uart0_puts("[R0510B] vsync "); uart0_puts(g_vs.calibrated ? "aligned, period_us=" : "tag refused: immediate flips");
    if (g_vs.calibrated) put_dec((g_vs.period * 1000000u) / g_vs.freq);
    uart0_puts("\n");
#else
    g_vs.calibrated = 0;    /* R0510-B withdrawn as default: immediate flips (R0510-A behaviour) */
#ifdef AM_CORES_FLIP
    fc_start();             /* R0546 (ADR-0084 D3.2): the handover, where vs_calibrate stood; after every call that reaches the mailbox */
#endif
#endif
    am_audio_rpi4_reset_counters(&g_audio);
    g_gapo_armed = 0;
    (void)am_audio_rpi4_pwm_flags_clear();
    /* R0454 (ADR-0056 D8): which delivery path this stage actually got.
     * Every other stage prints it; this one did not, which is half of the
     * gap the 2026-09-12 sitting exposed - see ks_on_status below. */
    print_audio_delivery("[R0454 KS]");

    /*
     * R0470 (specs/input_integration.md §2): THE KEYBOARD'S LAST WIRE.
     *
     * Until this release no shipped image bound the model to anything:
     * am_kbd_bind was called from nowhere in src/, so a keystroke was
     * decoded, framed, validated, posted into the model - and stopped
     * there, one call short of the machine. kbd_input_init was dead code
     * for the same reason.
     *
     * THE ORDER IS NORMATIVE (ADR-0034 D9, clause 1): init FIRST, because
     * it zeroes m->cia by design, then bind, and NOTHING between them.
     * tests/machine/test_kbd_cia_integration.c records what breaking it
     * cost: earlier revisions slipped am_kbd_model_reset in here - the
     * machine-reset entry point as a power-on workaround - and thereby
     * verified two Gate 2 repairs on a path no caller has.
     *
     * This is the run's one-time hook, so it is the right place: the poll
     * and the tick are per-frame and live in ks_field.
     */
    am_kbd_model_init(&g_kbd_model);
    am_kbd_bind(&g_kbd_model, &g_machine.chipset.cia_a);
    kbd_input_init(&g_kbd_model);

    /*
     * R0471 - the pointing/switch model, AFTER the keyboard's triple, which
     * leaves ADR-0034 D9's normative init-then-bind adjacency untouched.
     * Its binding is to the CHIPSET, not to CIA-A: it drives the two
     * controller ports, and reaches PA6/PA7 only through the one named
     * entry ADR-0055 D5 anticipated.
     *
     * The ports are a DECLARED CONVENTION (mouse left/J12, joystick
     * right/J11), declared under the 2026-09-19 ratification because no
     * source in the local corpus settles it. Owner: Francesco; changing it
     * is changing these two constants.
     */
    am_pointing_model_init(&g_pointing_model);
    am_pointing_bind(&g_pointing_model, &g_machine.chipset,
                     AM_PTR_PORT, AM_SW_PORT);
    kbd_input_bind_pointing(&g_pointing_model);

    /* R0520 (ADR-0068 D3): the governor's re-anchor is the port's /KBRST
     * on_machine_reset callback - called after a successful am_machine_reset
     * and before am_kbd_model_reset, the place ks_field called gov_prime. */
    kbd_input_port()->on_machine_reset = ks_kbrst_prime;
    kbd_input_port()->reset_ctx = NULL;
#ifdef AMINDS_BOARD_HASH
    /* R0522 (ADR-0070 D3, D4): the port's record sink, after kbd_input_init
     * (which clears the port's callbacks); the buffer's hooks - the wait
     * hook every core wait runs (ADR-0056 D7), the governor's re-anchor
     * after a wait of a field or more (ADR-0059 A3.2(4)), the clock. */
    kbd_input_bind_record();
    bh_set_hooks(hal_wait_cb, &g_audio, gov_prime, ks_now_us, (uint64_t)AM_KS_FIELD_US);
#endif
}

/*
 * ks_on_status: the HAL half of each 5 s status line - the FIFO starvation
 * counters (acceptance 7) and the SoC's throttle flags and temperature
 * (acceptance 5 asks throttled = 0x0 over the run, and a stage that never
 * ends has no "after" at which print_health could read it). One mailbox
 * round-trip per 5 s; the framebuffer driver's wait hook drains the audio
 * FIFO while it spins (R0447).
 */
static void ks_on_status(void *ctx, uint64_t seconds)
{
    uint64_t freq;
    uint32_t temp_mC = 0u;
    uint32_t thr = 0u;
    am_disk_io_stats_t wt;
#ifdef AM_CORES_USB_KBD
    am_input_bridge_t kb_cap;
    uint32_t wire_rd_cap;
#endif

    (void)ctx;
#ifdef AM_CORES_USB_KBD
    /* R0573 (KB-13.3, KB-13.5; Gate 2 attempt 3, M1): every word the status line prints or checks for the wire is read ONCE, here, BEFORE the first uart0_puts (uart0_puts
     * calls the wait hook when the TX ring is full, which drains the wire inside the line): the stat snapshot, then rd, then wr (usb0_kb_capture), then wire_rd, then the
     * bridge's counters (kbd_packets and the kbd_ words). The printed values are these. */
    usb0_kb_capture();
    wire_rd_cap = kbd_input_wire_rd();
    kb_cap = *kbd_input_bridge();
#endif
#ifdef AMINDS_SMP
    smp_rpi4_status_field();    /* R0535 (ADR-0074 D10): " smp=a/3 wk=..." and the latched WARNINGs, after pmu: */
#endif
#ifdef AMINDS_SMP_BARRIER
    smp_bar_status_field();     /* R0536 (ADR-0075 D10): " bar: ..." after " smp=..." and its latched WARNINGs, before " fifo_empty_drains=" */
#endif
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    uart0_puts(" fifo_empty_drains=");
    put_dec((uint64_t)g_audio.fifo_empty_drains);
    uart0_puts(" max_drain_gap_us=");
    put_dec((g_audio.max_drain_gap * 1000000u) / freq);
#ifdef AM_CORES_FLIP
    fc_status();            /* R0546 (ADR-0084 D7.1): the flip block in the place of " vs: off", in flip images only */
#ifdef AM_CORES_USB
    usb0_status_field();    /* R0568 (ADR-0090 D14.3; spec 3.3 (d) as corrected by G3-F1 a): " usb: ..." only; its whole lines after the newline */
#endif
#else
    vs_status();            /* R0510-B */
#ifdef AM_CORES_USB
    usb0_status_field();    /* R0577 (ADR-0090 A6; DS-5.9): the cores hash image with the host has no flip core - " usb: ..." after " vs: off", so its counters are printed */
#endif
#endif
    /*
     * R0489 (R-AUD1): THE AUDIO STATUS WINDOW - what the fields INSIDE this
     * 5 s window did, on the line whose `ratio` is only their average.
     * Francesco hears gaps with crackles at ratio=100 (2026-09-22) and
     * nothing here could say whether some fields ran late (the governor's
     * catch-up, ADR-0052 A2's subject), how low the ring got, or how far
     * the rate controller moved. The block is ADR-0056 A3.5's pure unit,
     * per window: taken and emptied here, so a window is exactly the
     * fields between two prints (specs/audio_status_window.md). Same
     * physical line (ADR-0059 D3); about 70 more characters on a polled
     * UART, ~6 ms per 5 s, disclosed in the spec.
     */
    {
        am_audio_status_window_t aw;

        am_audio_rs_window_status_take(&g_audio.rs, &aw);
        uart0_puts(" aw: fields=");
        put_dec((uint64_t)aw.fields);
        uart0_puts(" fill_min=");
        if (aw.fields == 0u) {
            uart0_puts("none");
        } else {
            put_dec((uint64_t)aw.fill_min);
        }
        uart0_puts(" rs_step=");    /* prefixed: the SD stage owns the bare step= spelling (its check counts it) */
        if (aw.fields == 0u) {
            uart0_puts("none");
        } else {
            put_dec((uint64_t)aw.step_min);
            uart0_puts("..");
            put_dec((uint64_t)aw.step_max);
        }
        uart0_puts(" lead_min_us=");
        if (aw.lead_n == 0u) {
            uart0_puts("none");
        } else {
            if (aw.lead_min_us < 0) {
                uart0_puts("-");
                put_dec((uint64_t)(-(int64_t)aw.lead_min_us));
            } else {
                put_dec((uint64_t)aw.lead_min_us);
            }
        }
        uart0_puts(" late=");
        put_dec((uint64_t)aw.late);
    }
    /*
     * R0470 Gate 4, first sitting (2026-09-18): THE KEYBOARD'S OWN COUNTERS,
     * on the line a Kickstart run actually prints.
     *
     * That sitting produced no characters and the capture could not say why.
     * These counters existed, but the only place printing them is the R0422
     * bring-up stage at the end of kernel_main - which a Kickstart run never
     * reaches, because guest_run_kickstart does not return. So the capture
     * could not separate "no byte ever arrived" (the wire, the RP2040, the
     * baud rate) from "bytes arrive and the guest does not see them" (this
     * release's own wiring). A sitting that cannot diagnose itself spends a
     * board session to learn nothing, and board sessions are the scarcest
     * thing this project has.
     *
     * They are read through kbd_input_bridge(), which is the bridge the
     * Kickstart poll actually feeds. main.c's own g_kbd_bridge belongs to the
     * R0422 stage and is untouched on this path: printing THAT one would have
     * added four fields that are zero by construction.
     *
     * bad_version is deliberately NOT printed. ADR-0034 records that it can
     * never move in v1 - the version nibble and the frame marker are the same
     * byte, so a wrong version is rejected as bad_sync at the marker - and a
     * field that cannot change is a field that says nothing.
     */
    {
#ifdef AM_CORES_USB_KBD
        const am_input_bridge_t *kb = &kb_cap;
#else
        const am_input_bridge_t *kb = kbd_input_bridge();
#endif

        uart0_puts(" kbd_present=");
        uart0_puts(kb->present ? "true" : "false");
        uart0_puts(" kbd_bad_sync=");
        put_dec((uint64_t)kb->bad_sync);
        uart0_puts(" kbd_bad_frame=");
        put_dec((uint64_t)kb->bad_frame);
        uart0_puts(" kbd_seq_gaps=");
        put_dec((uint64_t)kb->seq_gaps);
        /* R0564 (ADR-0086 D1.4): the HOST packets, accepted and reserved; unconditional (D8.2) */
        uart0_puts(" kbd_host=");
        put_dec((uint64_t)kb->host);
        uart0_puts(" kbd_host_reserved=");
        put_dec((uint64_t)kb->host_reserved);
#ifdef AMINDS_DISK_MENU
        {
            /* R0564 (ADR-0086 D2.10, D7.3; spec C-10): the filter's five counters (the one diagnostic read) and the bound's takes */
            am_dm_counters_t dc;

            am_disk_menu_counters(kbd_input_disk_menu(), &dc);
            uart0_puts(" dm_opens=");
            put_dec((uint64_t)dc.opens);
            uart0_puts(" dm_withheld=");
            put_dec((uint64_t)dc.withheld);
            uart0_puts(" dm_released=");
            put_dec((uint64_t)dc.released);
            uart0_puts(" dm_dropped=");
            put_dec((uint64_t)dc.dropped);
            uart0_puts(" dm_orphan=");
            put_dec((uint64_t)dc.orphan);
            uart0_puts(" dm_take_late=");
            put_dec((uint64_t)g_dm_take_late);
        }
#endif
        /* R0474: beside its own downstream shadow, so an overrun and the
         * bad frames it causes are read in one glance instead of inferred
         * from one another. */
        uart0_puts(" uart_rx_overruns=");
        put_dec((uint64_t)uart0_rx_overruns());
        /* R0520 (ADR-0068 D4): the input port's refusals, beside the UART's
         * overruns - nonzero is C-0068-Q's and R-0068-TA's trigger */
        uart0_puts(" in_refused=");
        put_dec((uint64_t)kbd_input_port()->refused);
        /* R0474: the positive counter. Without it "no errors" and "no
         * traffic" print identically, which is the ambiguity that cost
         * R0470 three sittings. */
        uart0_puts(" kbd_packets=");
        put_dec((uint64_t)kb->packets);
#ifdef AM_CORES_USB_KBD
        uart0_puts(" wire_rd=");
        put_dec((uint64_t)wire_rd_cap);
#endif
    }
    /* R0482: write-through reports HERE, on the line that is printed anyway,
     * instead of a line per commit - which cost ~15 ms of stopped machine to
     * announce a 3 ms write. wt_failures above 0 is the one that matters: it
     * means guest data is in RAM and not on the card. */
    am_disk_io_stats(&g_disk_io, &wt);       /* R0525: the host half's counters, by value */
    uart0_puts(" wt_commits=");
    put_dec((uint64_t)wt.commits);
    uart0_puts(" wt_sectors=");
    put_dec((uint64_t)wt.sectors);
    uart0_puts(" wt_failures=");
    put_dec((uint64_t)wt.failures);
    uart0_puts(" wt_max_stop_us=");
    put_dec(wt.max_stop_us);
    uart0_puts(" wt_first_stop_us=");
    put_dec(wt.first_stop_us);
    uart0_puts(" wt_last_stop_us=");
    put_dec(wt.last_stop_us);
    uart0_puts(" wt_long_stops=");
    put_dec((uint64_t)wt.long_stops);
    /* R0483: tx_stalls above 0 means a print found the ring full and the
     * machine stopped for it, as before this release; tx_max_fill says how
     * close the ring came to that. */
    uart0_puts(" tx_stalls=");
    put_dec((uint64_t)uart0_tx_stalls());
    uart0_puts(" tx_max_fill=");
    put_dec((uint64_t)uart0_tx_max_fill());
    /* R0528 (ADR-0072 D9): the presentation log's instrument words, in this same physical line (ADR-0059 D3):
     * pres_inline above 0 is R-PRES-FULL's trigger; the peaks are the log's highest fill, rows/samples. They are
     * read from the log - the HAL's own copy of the hand-off - and no machine object (R18 (c)). */
    uart0_puts(" pres_inline=");
    put_dec(g_pres_log.inline_drains);
    uart0_puts(" pres_peak=");
    put_dec((uint64_t)g_pres_log.row_peak);
    uart0_puts("/");
    put_dec((uint64_t)g_pres_log.smp_peak);
#ifdef AMINDS_BOARD_HASH
    {
        /* R0522 (ADR-0070 D4, R-0070-TX): the buffer's waits, the longest in
         * microseconds, and the lines it lost - above 0 in a compared window
         * is R-0070-TX's trigger */
        uint32_t bw;
        uint64_t bm;
        uint32_t bd;

        bh_counters(&bw, &bm, &bd);
        uart0_puts(" bh_waits=");
        put_dec((uint64_t)bw);
        uart0_puts(" bh_max=");
        put_dec(bm);
        uart0_puts(" bh_drops=");
        put_dec((uint64_t)bd);
    }
#endif
#ifdef AM_CORES_FLIP
    if (!g_fc_active) {     /* R0546 (ADR-0084 D3.6, D8.7): the not-started path queries on core 0, as today */
#endif
    if (am_fb_rpi4_query_health(&temp_mC, &thr)) {
        uart0_puts(" throttled=0x");
        put_hex32(thr);
        uart0_puts(" temp_mC=");
        put_dec((uint64_t)temp_mC);
    } else {
        uart0_puts(" health=query-failed");
    }
#ifdef AM_CORES_FLIP
    } else {
        fc_health_print();  /* R0546 (ADR-0084 D3.6): the health reading moved to core 2, read from the stat cell */
    }
#endif

    /*
     * R0454 (ADR-0056 D8, Amendment A2.2(1), RATIFIED 2026-09-11) - THE
     * KICKSTART STAGE'S DECLARED RUN END.
     *
     * D8's reading rule is pre-declared "for the scale, the R-PO +pacing
     * stage AND Kickstart 1.3's stage": items 2, 3, 4 and 5 name all
     * three. The other two stages end, so guest.c's run-end hook
     * snapshots them. THIS STAGE NEVER ENDS - guest_run_kickstart returns
     * only on failure - so A2.2(1) declared its end at the t = 60 s
     * status, and everything printed after it lies outside the window.
     *
     * Until 2026-09-12 that declaration existed in the ADR, in the Gate 3
     * addendum and in two run sheets, and NOWHERE IN THE CODE: there was
     * no Kickstart call of print_d8_line at all, so Francesco ran the
     * image twice - once to t = 55 s and once to t = 270 s - waiting for
     * a block that could not appear. This is that block. The defect was
     * a run sheet written from the specification instead of from the
     * code that has to produce the lines it promises.
     *
     * Snapshot FIRST, print after: the print itself runs the producer
     * through the UART's wait, and D8 puts that outside the window.
     */
    if (seconds == AM_KS_D8_RUN_END_SECONDS && !g_ks_d8_printed) {
        g_ks_d8_printed = 1;
        am_audio_rpi4_window_snapshot(&g_audio);
        uart0_puts("\n");
        /* print_d8_line ENDS by printing the delivery line itself (its
         * own last statement), which is why no second call belongs here.
         * The 2026-09-12 boot printed it twice because this function did
         * make one: cosmetic, the two lines were identical and the data
         * unaffected, corrected here and NOT worth re-cutting an image. */
        print_d8_line("[R0454 KS]");
    }

    /*
     * R0463 (ADR-0059 D3, D5; spec §5.2, I-SD17) - THE WRITE-BACK STOP.
     *
     * Sampled at EVERY status, because CONV-SD8 needs a PREVIOUS sample to
     * compare against and a call made only inside the window would spend the
     * first eligible status collecting instead of acting. Only the flag
     * moves: 65 > 60 (asserted where both are defined) is what keeps a stop
     * out of the t = 60 s status that has just printed ADR-0056 D8's block.
     *
     * With no diskette - a refused load, or no card at all - the unit holds
     * `not-loaded`, this returns 0 for ever, and the status line is exactly
     * today's.
     */
    /*
     * R0482 (ADR-0059 Amendment A3, PROPOSED) - THE PERIODIC WRITE-BACK IS
     * RETIRED. It was kept by Amendment A2 as a backstop "not removed by this
     * amendment", and the board then measured what it costs: `stop=355629us
     * bytes=901120` - a third of a second, and `ratio=93`, to rewrite an
     * image write-through had ALREADY made current. It covered exactly one
     * case, a span that failed after the guest's last write, and
     * ks_write_through now retries that case itself once a second.
     *
     * With it go the t = 65 s threshold and the two-quiet-sample rule as
     * anything the running machine depends on. am_storage_writeback and its
     * guards remain in the storage unit, host-tested and unreached from here.
     */
    (void)seconds;
}

/*
 * R0470 (specs/input_integration.md §3): the Kickstart run's per-frame hook,
 * composed HERE rather than in guest.c.
 *
 * Every seam guest_run_kickstart offers was already occupied - on_field by
 * gov_field_paced, drain by ks_drain at 32 steps (R0474: the audio
 * producer plus the UART drain), on_status at 5 s
 * (three orders too coarse for keystrokes), on_start one-time. Gate 0 weighed
 * three ways in and rejected two: taking on_field outright would displace the
 * governor and its ADR-0056 A3.5 field-lead instrument; adding a parameter to
 * guest_run_kickstart would be a §6.3 surface change for something a local
 * composition does just as well. gov_field_paced is a static of this file
 * passed by pointer to five run calls, so composing here costs guest.c
 * nothing and leaves the other four call sites untouched.
 *
 * THE ORDER IS NORMATIVE: the governor runs FIRST AND COMPLETE. It arms the
 * instrument, presents the frame and measures the field lead against a
 * deadline (ADR-0056 A3.5); input work must not sit between the arming and
 * that measurement.
 *
 * R0471 appends the pointing presentation LAST, after the poll that may
 * have delivered its packets in this very field. It presents the full pin
 * state of both ports every field, moving or still (A1.2(9)), and the whole
 * call is atomic with respect to the guest - the hook runs BETWEEN fields,
 * so no guest instruction interleaves with the phase expansion, which is
 * what makes the intermediate phases unobservable rather than merely
 * unlikely to be seen.
 *
 * [R0520 (ADR-0068 D3, D5, ratified): the tick, the hook and /KBRST moved
 * into am_input_port_boundary, which runs the hook BEFORE the queued events
 * (Manifest v2.1 Sec 17.3's order), so a pointer event popped at a
 * field-closing boundary reaches the next field's hook; and the ratified
 * ADR added the on_boundary parameter to guest_run_kickstart for the line
 * boundary (ks_boundary). The governor-first rule above is unchanged.]
 */
/*
 * R0474 - THE DRAIN, at the audio producer's cadence instead of the
 * field's.
 *
 * kbd_input_poll had ONE call site, ks_field, so UART0 was drained 50.08
 * times a second - ample for a keyboard, and not for a mouse. [R0565
 * (ADR-0040 A1): history of R0474 - 50.08 was the short field's rate;
 * since R0565 the non-interlaced field is long after Kickstart's VPOSW
 * write (49.92 Hz), and the drain runs at the audio producer's cadence.] Francesco's
 * sitting of 2026-09-20 lost 229 bytes while moving one: the firmware's
 * 8 ms floor is ~12.5 bytes per field drain, but a moving mouse sends up
 * to three packets per report at 125 reports/s, ~37 bytes per field,
 * against a receive FIFO shallower than that.
 *
 * The guest loop already calls this callback every DRAIN_EVERY = 32 steps
 * (guest.c:345) - about 28,300 times a second, 566 per field - and main.c
 * already owns what it binds there. So no seam moves and no signature
 * changes: this is a composition of two callbacks this file already
 * passes, the same shape ks_field itself is.
 *
 * ORDER IS NORMATIVE, for ks_field's reason: the audio producer refills a
 * DMA chain against a deadline, and input work must not sit inside that.
 */
static void ks_drain(void *ctx)
{
    audio_drain_cb(ctx);    /* unchanged, FIRST, in full */
#ifndef AM_CORES_FLIP   /* R0546 (ADR-0084 D8.6) */
    vs_poll();              /* R0510-B: the deferred flip at the display's vblank, ~28,000 polls/s */
#endif
    kbd_input_poll();       /* R0474 */
#ifdef AMINDS_BOARD_HASH
    /* R0522 (ADR-0070 D4): the hash image's buffer - whole lines into the
     * transmit ring while each fits, then the wait while the fill exceeds
     * capacity minus W (the only place it waits: outside any boundary) */
    bh_drain();
    bh_wait();
#endif
    /* R0483: the console's transmit ring leaves for the wire from here, at
     * the same ~28,000 calls/s, so a printed line no longer stops the
     * machine for its length on the wire. Last, after the audio producer and
     * the input drain, for the same reason those two are ordered: nothing
     * sits inside the audio producer's deadline. */
    (void)uart0_tx_drain();
}

/*
 * R0525 (ADR-0068 A2.D4) - THE HOST HALF's ONE CALLER. One write-through stop:
 * am_disk_io_persist writes the card from the unit's published mirror (the
 * comparison, the runs, the write by LBA, the retry and the counters are the
 * unit's: R0480, R0482), and this driver re-anchors the governor when the
 * stop was one field or more.
 *
 * R0482 (ADR-0059 Amendment A3, PROPOSED): A STOP SHORTER THAN ONE FIELD DOES
 * NOT RE-ANCHOR. gov_prime() DISCARDS the stop's wall time, so a few-
 * millisecond commit showed as `ratio=99` for ever after - the machine was
 * made to look slow in order to forgive a delay it could simply have
 * absorbed. The governor's deadline is absolute: a stop that fits inside one
 * field's slack is repaid by the following fields and `ratio` reads exactly
 * 100. A LONGER stop still re-anchors, as ADR-0059 D3 requires, rather than
 * sprinting.
 *
 * persist returns 0 when it attempted nothing, so no re-anchor follows a
 * no-op. The cadence's input is the unit's published frame: this function
 * passes nothing and names no machine object (check_component_observation.sh
 * row (13), R10 (j)).
 */
static void ks_persist(void)
{
    uint64_t stop_us = am_disk_io_persist(&g_disk_io);

    if (stop_us >= (uint64_t)AM_KS_FIELD_US) {
        gov_prime();
    }
}

/*
 * R0529 (ADR-0071) - THE SWAP IS TWO MACHINE-FACING STEPS AT TWO BOUNDARIES, N
 * FIELDS APART. This function makes the first: the eject, the write-back and
 * the load, at the gesture's boundary, exactly as R0479 and R0525 did, and
 * then arms the countdown instead of inserting. ks_swap_boundary makes the
 * insert N boundaries later; in between the drive is EMPTY, so the guest can
 * see the diskette leave (CHNG*, RDY*) and a write in flight at the eject is
 * lost from the outgoing diskette instead of landing on the incoming one - the
 * defect R0525's sitting found by the card's files (ADR-0071 Context 2). A
 * gesture while the drive is empty is refused, not queued (D6).
 *
 * R0479 - THE DISK SWAP, at a field boundary and nowhere else.
 *
 * THE ORDER IS NORMATIVE, and it is the model that fixed it: am_drive_insert
 * refuses over a present medium precisely so that "a swap is always eject ->
 * load -> insert, so that the outgoing diskette's pending track is decoded
 * into the image the caller is about to write back" (ADR-0061 D6).
 *
 * SO EJECT COMES BEFORE THE WRITE-BACK, not after. The eject is what decodes a
 * dirty track into the medium's bytes; writing the card first would write the
 * image WITHOUT the guest's last track. Getting this backwards is the one way
 * this release could lose a write, and Francesco's persistence requirement is
 * not negotiable.
 *
 * THE WRITE-BACK IS CONDITIONED ON `generation`, not on the 5-second
 * heuristic. am_storage_status asks the DRIVE, and after the eject the drive
 * holds no medium, so its answer would be meaningless here. `generation` is
 * the medium's own change indicator: zero means the guest never wrote, and
 * then the card's file is LEFT UNTOUCHED - which matters because these are
 * Francesco's original images.
 *
 * R0564 (ADR-0086 D7.1, D9; ADR-0071 D11 as annotated): it RETURNS ITS OUTCOME (am_dm_outcome_t) to ks_field instead of void - each return
 * names the row of ADR-0086 D7.2's table it is; its order, calls and prints are unchanged, and D6's restore inside it stays.
 */
#ifndef AMINDS_BOARD_HASH   /* R0522 (ADR-0070 D1): the hash image refuses the swap */
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D7.1, D7.1a, D8.1; ADR-0071 Amendment A1; spec 7.2, 7.2a, 7.3, 7.5): under AM_EXT_DRIVES the request names its target
 * drive (`unit`, DF0's callers pass 0): the drive's instance is acted on, every DF1-DF3 print carries `df<K> ` after its tag, the countdown's
 * target is recorded in g_swap_unit when it is armed, DF0's `current` and g_df0_drive are never written for a DF1-DF3 target, and the busy
 * branch's restore is made only when the pending target is DF0. DF0's order, calls and prints are today's. */
#endif
#ifdef AM_EXT_DRIVES
static am_dm_outcome_t ks_disk_swap(am_machine_t *m, uint8_t unit, const char *name)
#else
static am_dm_outcome_t ks_disk_swap(am_machine_t *m, const char *name)
#endif
{
    am_status_t st;
    int rc;

    if (am_disk_swap_busy(&g_swap)) {
        /* ADR-0071 D6: the incoming diskette is already on its way. Refused, not queued: no eject, no
         * window count, no change to the countdown. am_disk_select_take already advanced the catalogue index
         * and cleared the latch, so the index goes back to the incoming diskette, or the swap after the
         * insert would skip an entry. */
#ifdef AM_EXT_DRIVES
        ks_xd_tag("\n[R0529] ", g_swap_unit);      /* spec 7.2: refused for any unit; the line names the PENDING drive (D7.1a) */
        uart0_puts("disk change NOT taken at field ");
#else
        uart0_puts("\n[R0529] disk change NOT taken at field ");
#endif
        put_dec((uint64_t)am_disk_swap_fields(&g_swap));
        uart0_puts(": the drive is empty until field ");
        put_dec((uint64_t)am_disk_swap_due_field(&g_swap));
        uart0_puts("; requested ");
        uart0_puts(name);
        uart0_puts("\n");
#ifdef AM_EXT_DRIVES
        if (g_swap_unit == 0u) {   /* spec 7.2a: D6's restore only when the pending target is DF0 */
            (void)am_disk_select_set_current(kbd_input_disk_select(), am_disk_swap_name(&g_swap));
        }
#else
        (void)am_disk_select_set_current(kbd_input_disk_select(), am_disk_swap_name(&g_swap));
#endif
        return AM_DM_OUT_REFUSED_PENDING;
    }
    if (g_d8_window_open != 0) {
        /* Counted, not refused: see the note on g_d8_window_open. A demo that
         * wants disk 2 in its first minute must be able to have it. */
        g_d8_window_swaps++;
    }
#ifdef AM_EXT_DRIVES
    ks_xd_tag("\n[R0479] ", unit);
    uart0_puts("disk change requested: ");
#else
    uart0_puts("\n[R0479] disk change requested: ");
#endif
    uart0_puts(name);
    uart0_puts("\n");

#ifdef AM_EXT_DRIVES
    st = am_disk_io_eject(ks_xd_io(unit), m);   /* decodes the dirty track, publishes it, lends the buffer */
#else
    st = am_disk_io_eject(&g_disk_io, m);   /* decodes the dirty track, publishes it, lends the buffer */
#endif
    if (st != AM_OK) {
#ifdef AM_EXT_DRIVES
        ks_xd_tag("[R0479] ", unit);
        uart0_puts("eject refused - the diskette stays in\n");
#else
        uart0_puts("[R0479] eject refused - the diskette stays in\n");
#endif
        return AM_DM_OUT_REFUSED_EJECT;
    }
#ifdef AM_EXT_DRIVES
    ks_xd_tag("[R0529] ", unit);
    uart0_puts("eject at field ");
#else
    uart0_puts("[R0529] eject at field ");
#endif
    put_dec((uint64_t)am_disk_swap_fields(&g_swap));
    uart0_puts("\n");

    /*
     * R0482: THE WRITE-THROUGH IS THE SWAP'S WRITE-BACK. R0479 called the
     * whole-image write-back here, and on the board it printed `refused
     * not-due` - it carries the PERIODIC policy's guards, which a swap can
     * never satisfy. It is also no longer needed: everything the guest
     * committed is already on the card, and the one thing that may not be -
     * a track the EJECT just decoded - moves `generation`, so one comparison
     * now writes exactly those sectors. The order is unchanged and still
     * normative: eject first, THEN the card.
     */
#ifdef AM_EXT_DRIVES
    if (unit == 0u) {
        ks_persist();
    } else {
        ks_xd_persist_unit(unit);
    }
    if (am_disk_io_retry_pending(ks_xd_io(unit))) {
        ks_xd_tag("[R0479] ", unit);
        uart0_puts("WARNING: the outgoing diskette has sectors that did "
                   "NOT reach the card - the swap is REFUSED so they are not "
                   "lost; the diskette goes back in\n");
        (void)am_disk_io_reinsert(ks_xd_io(unit), m);
        return AM_DM_OUT_REFUSED_KEPT;
    }

    rc = am_disk_io_load(ks_xd_io(unit), name, ks_now_us(NULL));
#else
    ks_persist();
    if (am_disk_io_retry_pending(&g_disk_io)) {
        uart0_puts("[R0479] WARNING: the outgoing diskette has sectors that did "
                   "NOT reach the card - the swap is REFUSED so they are not "
                   "lost; the diskette goes back in\n");
        (void)am_disk_io_reinsert(&g_disk_io, m);
        return AM_DM_OUT_REFUSED_KEPT;
    }

    rc = am_disk_io_load(&g_disk_io, name, ks_now_us(NULL));
#endif
    if (rc != 0) {
        /*
         * A REFUSED LOAD LEAVES THE BYTES ZEROED (I-SD11), so re-inserting
         * would hand the guest a blank diskette that looks like a formatted
         * one. The drive is left EMPTY instead, which is what a real drive
         * with no diskette is, and the guest sees DSKCHANGE exactly as it
         * would.
         */
#ifdef AM_EXT_DRIVES
        ks_xd_tag("[R0479] ", unit);
        uart0_puts("load failed - the drive is left EMPTY rather than "
                   "holding a zeroed image\n");
        g_xd_ident[unit] = 0u;                  /* spec 7.3: cleared on EMPTY_LOAD */
#else
        uart0_puts("[R0479] load failed - the drive is left EMPTY rather than "
                   "holding a zeroed image\n");
#endif
        if (g_sd.last_error.code != AM_SD_OK) {
            ks_sd_error("io");
        }
        return AM_DM_OUT_EMPTY_LOAD;
    }

    /*
     * ADR-0071 D3: NO INSERT HERE. The countdown is armed only after a
     * successful load, so a failure never leaves an insert pending; the drive
     * stays empty and ks_swap_boundary inserts at this boundary + N. The load's
     * stop is far above one field, so the governor is re-anchored now, as
     * ADR-0059 D3 requires, rather than racing to recover it.
     */
#ifdef AM_EXT_DRIVES
    g_swap_unit = unit;                         /* spec 7.2: the countdown's target, set before it is armed */
    if (am_disk_swap_begin(&g_swap, name) != AM_DISK_SWAP_OK) {
        ks_xd_tag("[R0529] ", unit);
        uart0_puts("swap interval refused - the drive is left EMPTY\n");
        g_xd_ident[unit] = 0u;                  /* spec 7.3: cleared on EMPTY_ARM */
        return AM_DM_OUT_EMPTY_ARM;
    }
    g_xd_ident[unit] = am_storage_rec_identity(unit);   /* spec 7.3: the incoming's identity (its record's first cluster) */
    ks_xd_tag("[R0529] ", unit);
    uart0_puts("the drive stays empty for ");
#else
    if (am_disk_swap_begin(&g_swap, name) != AM_DISK_SWAP_OK) {
        uart0_puts("[R0529] swap interval refused - the drive is left EMPTY\n");
        return AM_DM_OUT_EMPTY_ARM;
    }
    uart0_puts("[R0529] the drive stays empty for ");
#endif
    put_dec((uint64_t)am_disk_swap_interval(&g_swap));
    uart0_puts(" fields: ");
    uart0_puts(name);
    uart0_puts(" is inserted at field ");
    put_dec((uint64_t)am_disk_swap_due_field(&g_swap));
    uart0_puts("\n");

    gov_prime();
    return AM_DM_OUT_ARMED;
}

#ifdef AM_EXT_DRIVES
/*
 * R0571 (ADR-0092 D7.4, D7.3; his S2 a; spec 7.4) - THE ONE-IMAGE RULE AT THE GESTURE, after the take and before ks_disk_swap: the wanted
 * image is identified (a card stop: an open and a close); if another drive holds it, or it cannot be identified, the change is refused, the
 * catalogue's `current` goes back on the entry before the take, and ks_disk_swap is not called. Returns 1 when refused. g_d8_window_swaps
 * counts taken requests only and does not count this stop (ADR-0071 "What does not change", as annotated by ADR-0086 row 14a).
 */
static int ks_xd_gesture_refused(const char *want, uint32_t prev)
{
    am_disk_select_t *s = kbd_input_disk_select();
    uint32_t id = 0u;
    uint64_t t0 = ks_now_us(NULL);
    int rc = am_storage_identify(&g_ks_bd, &g_ks_env, want, &id);
    int other = 0;
    uint8_t k;

    if (ks_now_us(NULL) - t0 >= (uint64_t)AM_KS_FIELD_US) {
        gov_prime();                                       /* ADR-0059 A3.2 (4): a stop of one field re-anchors */
    }
    for (k = 1u; k <= 3u && rc == AM_STORAGE_OK && other == 0; k++) {
        if (g_xd_ident[k] != 0u && g_xd_ident[k] == id) {
            other = (int)k;
        }
    }
    if (rc == AM_STORAGE_OK && other == 0) {
        return 0;
    }
    uart0_puts("[R0571] disk change NOT taken: ");
    uart0_puts(want);
    if (rc != AM_STORAGE_OK) {
        uart0_puts(" - cannot identify\n");
    } else {
        uart0_puts(" is in DF");
        put_dec((uint64_t)(unsigned)other);
        uart0_puts("\n");
    }
    if (prev < s->count) {
        (void)am_disk_select_set_current(s, s->name[prev]);
    }
    return 1;
}

/* spec 7.2a: a DF0 request refused because ANOTHER drive's countdown runs keeps no D6 restore; `current` goes back on prev */
static void ks_xd_pending_restore(uint32_t prev, am_dm_outcome_t o)
{
    am_disk_select_t *s = kbd_input_disk_select();

    if (o == AM_DM_OUT_REFUSED_PENDING && g_swap_unit != 0u && prev < s->count) {
        (void)am_disk_select_set_current(s, s->name[prev]);
    }
}
#endif /* AM_EXT_DRIVES */
/*
 * R0529 (ADR-0071 D4) - THE COUNTDOWN AND THE INSERT, once per field boundary,
 * after the port boundary and /KBRST and before the gesture is taken (ks_field).
 * The unit counts; when the insert is due this function makes it: the incoming
 * diskette, seeding the mirror and returning the lent buffer. The governor is
 * re-anchored only if the insert took one field (19,967 us) or more, as
 * ADR-0059 A3.2 (4) has it for every stop; the insert hashes 880 KB and seeds
 * the mirror, about 5 ms on the hash image's own insert, which the governor
 * absorbs. The N in the printed lines is the unit's own, never the macro's.
 */
static void ks_swap_boundary(am_machine_t *m)
{
    const char *name = NULL;
    uint64_t t0, us;
    am_status_t st;

    if (am_disk_swap_boundary(&g_swap, &name) != AM_DISK_SWAP_DUE) {
        return;
    }
    t0 = ks_now_us(NULL);
#ifdef AM_EXT_DRIVES
    st = am_disk_io_insert(ks_xd_io(g_swap_unit), m);   /* R0571 (spec 7.2): the pending target's instance */
#else
    st = am_disk_io_insert(&g_disk_io, m);   /* R0480: the new diskette is the new baseline (the mirror is seeded) */
#endif
    us = ks_now_us(NULL) - t0;
    if (st != AM_OK) {
#ifdef AM_EXT_DRIVES
        ks_xd_tag("[R0479] ", g_swap_unit);
        uart0_puts("insert refused\n");
        ks_xd_tag("[R0529] ", g_swap_unit);
        uart0_puts("the drive stays EMPTY\n");
        g_xd_ident[g_swap_unit] = 0u;                      /* ADR-0092 D7.2: 0 when empty */
        if (g_swap_unit == 0u) {                           /* spec 7.2a: DF0's drive word is DF0's */
            g_df0_drive = (uint8_t)AM_DM_DRIVE_EMPTY;      /* R0564 (ADR-0086 D7.6) */
        } else {
            g_xd_drive[g_swap_unit] = (uint8_t)AM_DM_DRIVE_EMPTY;   /* R0572 (spec 4.2): a refused insert leaves DF1-DF3's menu word EMPTY */
        }
#else
        uart0_puts("[R0479] insert refused\n");
        uart0_puts("[R0529] the drive stays EMPTY\n");
        g_df0_drive = (uint8_t)AM_DM_DRIVE_EMPTY;          /* R0564 (ADR-0086 D7.6) */
#endif
        return;
    }
#ifdef AM_EXT_DRIVES
    g_xd_ident[g_swap_unit] = am_storage_rec_identity(g_swap_unit);   /* spec 7.3: set at a successful insert */
    if (g_swap_unit == 0u) {                               /* spec 7.2a: never written for a DF1-DF3 target */
        (void)am_disk_select_set_current(kbd_input_disk_select(), name);
        g_df0_drive = (uint8_t)AM_DM_DRIVE_CATALOGUED;     /* R0564 (ADR-0086 D7.6) */
    } else {
        g_xd_drive[g_swap_unit] = (uint8_t)AM_DM_DRIVE_CATALOGUED;   /* R0572 (spec 4.2): the incoming's index was set when it was armed */
    }
    ks_xd_tag("[R0529] ", g_swap_unit);
    uart0_puts("insert at field ");
#else
    (void)am_disk_select_set_current(kbd_input_disk_select(), name);
    g_df0_drive = (uint8_t)AM_DM_DRIVE_CATALOGUED;         /* R0564 (ADR-0086 D7.6) */
    uart0_puts("[R0529] insert at field ");
#endif
    put_dec((uint64_t)am_disk_swap_fields(&g_swap));
    uart0_puts(": ");
    uart0_puts(name);
    uart0_puts(" (");
    put_dec((uint64_t)am_disk_swap_interval(&g_swap));
    uart0_puts(" fields empty) insert_us=");
    put_dec(us);
    uart0_puts("\n");
#ifdef AM_EXT_DRIVES
    ks_xd_tag("[R0479] ", g_swap_unit);
    uart0_puts("inserted: ");
#else
    uart0_puts("[R0479] inserted: ");
#endif
    uart0_puts(name);
    uart0_puts(" - DSKCHANGE stays low until the guest steps the heads "
               "(Table 8-5)\n");
    if (us >= (uint64_t)AM_KS_FIELD_US) {
        gov_prime();
    }
}
#endif /* !AMINDS_BOARD_HASH */
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D6.1; his W1 "a: tutti entro il campo (Recommended)"; spec 7.1): DF1..DFN at the field boundary, AFTER DF0's publication
 * and persistence, in drive order: each drive's publication, then its persistence, so every drive written in a field reaches the card in
 * that field; a failed persist on one drive retries on its own cadence and blocks no other (D6.3). */
static void ks_xd_field_tail(am_machine_t *m)
{
    uint8_t k;

    for (k = 1u; k <= g_xd_n; k++) {
        am_disk_io_publish(&g_xd_io[k - 1u], m);
        ks_xd_persist_unit(k);
    }
}
#endif /* AM_EXT_DRIVES */

/*
 * R0520 (ADR-0068 D5) - THE LINE BOUNDARY that does not close a field: the
 * live events the host-facing halves queued since the last boundary reach the
 * keyboard and pointing models here, between steps, after the step that
 * closed the line - never mid-line (ADR-0034 D2). With field_closed = 0 the
 * port neither ticks nor resets, so its status is always AM_OK.
 */
static void ks_boundary(void *ctx)
{
    (void)ctx;
#ifdef AM_CORES_FLIP_CUT
    /* R0555 (ADR-0085 D7.1, RATIFIED by Francesco 2026-11-09; ADR-0084 D6.1 as amended by Amends row 20): under D4 the field's marker - and
     * with it ks_cut - is drained after core 0's FIELD hook, so the buffers the cut closed are published at the first line boundary after
     * the cut, between steps, not a field later (F12). A no-op when nothing is closing; not the cut (ks_cut is unchanged); the clean is
     * the publication's fb_clean_lines_nohook (B1-HANG level 1). The FIELD hook's publication stays. */
    if (g_fc_active) {
        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);
    }
#endif
    (void)am_input_port_boundary(kbd_input_port(), &g_machine, 0, 0u);
#ifdef AMINDS_BOARD_HASH
    /* R0522 (ADR-0070 D2): the models' state, immediately after the port's
     * boundary - the only write of model_hash; guest.c's barriers follow */
    guest_line_terms()->model_hash =
        am_pointing_model_hash(&g_pointing_model, am_kbd_model_hash(&g_kbd_model, AM_LINE_FNV_INIT));
#endif
}

/*
 * R0564 (ADR-0086 D7.6, Question 15 (a)) - THE RESTORE RULE, for both requesters (the gesture and the menu), in every image: REFUSED_EJECT,
 * REFUSED_KEPT and REFUSED_HASH put `current` back on `prev` (the index before the take, restored by name: a FAT directory cannot hold two
 * names that differ only in case); REFUSED_PENDING keeps ADR-0071 D6's restore made inside ks_disk_swap; ARMED, EMPTY_LOAD and EMPTY_ARM keep
 * the incoming. It also writes the drive word: EMPTY on EMPTY_LOAD and EMPTY_ARM, CATALOGUED on ARMED, every other outcome leaves it.
 * (Named without "ks_disk_swap(" so tests/check_board_hash.sh (7) still finds none in the hash branch of ks_field.)
 */
static void ks_dm_apply(uint32_t prev, am_dm_outcome_t o)
{
    am_disk_select_t *s = kbd_input_disk_select();

    switch (o) {
    case AM_DM_OUT_REFUSED_EJECT:
    case AM_DM_OUT_REFUSED_KEPT:
    case AM_DM_OUT_REFUSED_HASH:
        if (prev < s->count) {
            (void)am_disk_select_set_current(s, s->name[prev]);
        }
        break;
    case AM_DM_OUT_EMPTY_LOAD:
    case AM_DM_OUT_EMPTY_ARM:
        g_df0_drive = (uint8_t)AM_DM_DRIVE_EMPTY;
        break;
    case AM_DM_OUT_ARMED:
        g_df0_drive = (uint8_t)AM_DM_DRIVE_CATALOGUED;
        break;
    default:
        break;
    }
}

#ifdef AMINDS_DISK_MENU
/*
 * R0564 (ADR-0086 D3.4, D7.1, D7.3; spec 4.5) - THE MENU'S DRIVER STEP, once per ks_field, right after the gesture's block. Every driver
 * decision is here. It reads the menu only through am_disk_menu_drv_poll and writes it only through drv_view / drv_outcome; it never pushes
 * into the port (the menu's close on ARMED or SAME is the host group's, from kbd_input_poll). Its words are its own (g_dm_*).
 */
/* its words (g_panel, g_dm_first_field, g_dm_fields, g_dm_take_late) are defined beside g_df0_drive */

_Static_assert(AM_DM_COLS == AM_FB_PANEL_COLS && AM_DM_ROWS == AM_FB_PANEL_ROWS && AM_DM_PAGE == AM_FB_PANEL_ROWS - 6u,
               "the menu's grid is the panel's (spec C-11)");
_Static_assert(AM_DM_ATTR_TEXT == AM_FB_PANEL_ATTR_TEXT && AM_DM_ATTR_BAR == AM_FB_PANEL_ATTR_BAR
               && AM_DM_ATTR_RULE == AM_FB_PANEL_ATTR_RULE, "the composer's attributes are the panel's");

/* The catalogue's names, for the composer (the menu unit never reads am_disk_select_t). */
static const char *ks_dm_entry(void *ctx, unsigned index)
{
    const am_disk_select_t *s = (const am_disk_select_t *)ctx;

    return (index < s->count) ? s->name[index] : "";
}

/* SAME (ADR-0086 D7.1, Question 8): the drive word CATALOGUED, ADR-0071's interval not running, and the requested index is `current`. */
static int ks_dm_same(const am_dm_hostview_t *hv, int busy)
{
    const am_disk_select_t *s = kbd_input_disk_select();

#ifdef AM_EXT_DRIVES
    if (hv->req_unit != 0u) {   /* R0572 (A3.7; spec 5.1 (1)): per unit - the drive's own word and index; DF0's `current` is DF0's */
        return g_xd_drive[hv->req_unit] == (uint8_t)AM_DM_DRIVE_CATALOGUED && !busy && hv->req_index_plus1 != 0u
            && (uint32_t)(hv->req_index_plus1 - 1u) == g_xd_idx[hv->req_unit];
    }
#endif
    return g_df0_drive == (uint8_t)AM_DM_DRIVE_CATALOGUED && !busy && hv->req_index_plus1 != 0u
        && (uint32_t)(hv->req_index_plus1 - 1u) == s->current;
}

static int ks_dm_busy(void)
{
#ifdef AMINDS_BOARD_HASH
    return 0;                                  /* the hash image has no countdown (C-4) */
#else
    return am_disk_swap_busy(&g_swap);
#endif
}
#ifdef AM_EXT_DRIVES
/*
 * R0572 (ADR-0086 Amendment A3.7, RATIFIED by Francesco 2026-11-25; spec 5.1 (4), 5.2, 5.2a, 5.6) - THE MENU'S PER-DRIVE TESTS AND WORDS.
 * ks_dm_holder: the connected drive other than `unit` that holds catalogue entry `idx` (its drive word CATALOGUED and its index equal; DF0's index is
 * `current`, the incoming diskette of an interval included), or -1. No card read. ks_dm_ident_check: for a request that no interval blocks, the index
 * refusal first (REFUSED_INDRIVE, no card stop), then the one-image rule of ADR-0092 D7.3 by the identity of D4.3 (a card stop: an open and a close, no
 * data read): a failure -> REFUSED_IDENT, an identity equal to another drive's -> REFUSED_INDRIVE; each prints one line, `[R0572] df<u> disk change NOT
 * taken: <name> is in DF<j>` or `... - cannot identify`, and sets g_dm_aux. Both precede any eject, so the requesting drive is as it was.
 * ks_dm_apply_unit: the words of DF1-DF3 after an outcome (ARMED -> CATALOGUED, the requested index; EMPTY_LOAD and EMPTY_ARM -> EMPTY; every
 * refusal leaves them); it never writes `current` or g_df0_drive (ADR-0092 D7.1a; spec 7.2a).
 */
#ifndef AMINDS_BOARD_HASH   /* the hash image refuses every swap at once (REFUSED_HASH): no holder test, no identity check, no per-drive apply */
static int ks_dm_holder(uint8_t unit, uint32_t idx)
{
    uint8_t k;

    for (k = 0u; k <= g_xd_n; k++) {
        if (k == unit) {
            continue;
        }
        if (k == 0u) {
            if (g_df0_drive == (uint8_t)AM_DM_DRIVE_CATALOGUED && kbd_input_disk_select()->current == idx) {
                return 0;
            }
        } else if (g_xd_drive[k] == (uint8_t)AM_DM_DRIVE_CATALOGUED && g_xd_idx[k] == idx) {
            return (int)k;
        }
    }
    return -1;
}

static am_dm_outcome_t ks_dm_ident_check(uint8_t unit, uint32_t idx)
{
    const am_disk_select_t *s = kbd_input_disk_select();
    const char *want = (idx < s->count) ? s->name[idx] : "";
    int other = ks_dm_holder(unit, idx);
    int rc = AM_STORAGE_OK;
    uint32_t id = 0u;
    uint8_t k;

    if (other < 0) {
        uint64_t t0 = ks_now_us(NULL);

        rc = am_storage_identify(&g_ks_bd, &g_ks_env, want, &id);
        if (ks_now_us(NULL) - t0 >= (uint64_t)AM_KS_FIELD_US) {
            gov_prime();                                   /* ADR-0059 A3.2 (4): a stop of one field re-anchors */
        }
        for (k = 0u; k < 4u && rc == AM_STORAGE_OK && other < 0; k++) {
            if (k != unit && g_xd_ident[k] != 0u && g_xd_ident[k] == id) {
                other = (int)k;
            }
        }
    }
    if (rc == AM_STORAGE_OK && other < 0) {
        return AM_DM_OUT_NONE;
    }
    uart0_puts("[R0572] df");
    put_dec((uint64_t)unit);
    uart0_puts(" disk change NOT taken: ");
    uart0_puts(want);
    if (rc != AM_STORAGE_OK) {
        uart0_puts(" - cannot identify\n");
        g_dm_aux = 0u;
        return AM_DM_OUT_REFUSED_IDENT;
    }
    uart0_puts(" is in DF");
    put_dec((uint64_t)(unsigned)other);
    uart0_puts("\n");
    g_dm_aux = (uint8_t)other;
    return AM_DM_OUT_REFUSED_INDRIVE;
}

static void ks_dm_apply_unit(uint8_t unit, uint32_t idx, am_dm_outcome_t o)
{
    switch (o) {
    case AM_DM_OUT_EMPTY_LOAD:
    case AM_DM_OUT_EMPTY_ARM:
        g_xd_drive[unit] = (uint8_t)AM_DM_DRIVE_EMPTY;
        break;
    case AM_DM_OUT_ARMED:
        g_xd_drive[unit] = (uint8_t)AM_DM_DRIVE_CATALOGUED;
        g_xd_idx[unit] = (uint16_t)idx;
        break;
    default:
        break;
    }
}
#endif /* !AMINDS_BOARD_HASH */

/* spec 4.3, 6.4: the view's per-unit block, once a field while the menu is not closed - the light is read here, for the connected drives only */
static void ks_dm_fill_units(am_machine_t *m, am_dm_view_t *v)
{
    const am_disk_select_t *s = kbd_input_disk_select();
    uint8_t u;

    v->pend_unit = 0xFFu;
#ifndef AMINDS_BOARD_HASH
    if (am_disk_swap_busy(&g_swap)) {
        v->pend_unit = g_swap_unit;
    }
#endif
    for (u = 0u; u < 4u; u++) {
        am_drive_light_t L;

        v->u[u].conn = (uint8_t)(u <= g_xd_n);
        v->u[u].drive = 0u;
        v->u[u].light = 0u;
        v->u[u].pad = 0u;
        v->u[u].idx = 0u;
        v->u[u].place = 0u;
        if (u > g_xd_n) {
            continue;
        }
        if (am_machine_drive_light_unit(m, u, &L) == AM_OK) {
            v->u[u].light = (uint8_t)am_dm_light_form(L.motor, L.last_write_cck, L.now_cck, g_dm_fields);
        }
        if (u == 0u) {
            v->u[0].drive = g_df0_drive;
            v->u[0].idx = (uint16_t)s->current;
        } else {
            v->u[u].drive = g_xd_drive[u];
            v->u[u].idx = g_xd_idx[u];
        }
        v->u[u].place = (uint16_t)((v->u[u].drive == (uint8_t)AM_DM_DRIVE_CATALOGUED) ? v->u[u].idx : 0u);
    }
}
#endif /* AM_EXT_DRIVES */

/* The take: `taken` written by drv_poll(take=1), then the tests of step 2 made again on this field's facts. Returns the outcome. */
static am_dm_outcome_t ks_dm_take(am_machine_t *m, am_disk_menu_t *dm, am_dm_hostview_t *hv)
{
    am_disk_select_t *s = kbd_input_disk_select();
    uint32_t prev = s->current;               /* before the take */
    uint32_t idx;

    am_disk_menu_drv_poll(dm, hv, 1);
    idx = (uint32_t)hv->req_index_plus1 - 1u;
#ifdef AM_EXT_DRIVES
    g_dm_aux = 0u;
#endif
    if (ks_dm_same(hv, ks_dm_busy())) {
        return AM_DM_OUT_SAME;
    }
#ifdef AMINDS_BOARD_HASH
    (void)m;
#ifdef AM_EXT_DRIVES
    uart0_puts("[R0522] ");
    if (hv->req_unit != 0u) {                                   /* R0572 (spec 5.1 (2)): the line names the drive after its tag */
        uart0_puts("df");
        put_dec((uint64_t)hv->req_unit);
        uart0_puts(" ");
    }
    uart0_puts("disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): ");
#else
    uart0_puts("[R0522] disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): ");
#endif
    uart0_puts((idx < s->count) ? s->name[idx] : "");
    uart0_puts("\n");
    ks_dm_apply(prev, AM_DM_OUT_REFUSED_HASH);
    return AM_DM_OUT_REFUSED_HASH;
#else
    {
        am_dm_outcome_t o;

#ifdef AM_EXT_DRIVES
        /* R0572 (A3.7; spec 5.2): while no interval runs, the index refusal and the identity refusal, before any write of `current` and any eject */
        if (!ks_dm_busy()) {
            o = ks_dm_ident_check(hv->req_unit, idx);
            if (o != AM_DM_OUT_NONE) {
                return o;
            }
        }
        if (hv->req_unit != 0u) {   /* DF1-DF3: `current` and g_df0_drive are never written (ADR-0092 D7.1a) */
            o = ks_disk_swap(m, hv->req_unit, s->name[idx]);
            if (o == AM_DM_OUT_REFUSED_PENDING) {
                g_dm_aux = g_swap_unit;
            }
            ks_dm_apply_unit(hv->req_unit, idx, o);
            return o;
        }
#endif
        if (idx < s->count) {
            (void)am_disk_select_set_current(s, s->name[idx]);
        }
#ifdef AM_EXT_DRIVES
        o = ks_disk_swap(m, 0u, s->name[s->current]);
        ks_dm_apply(prev, o);
        ks_xd_pending_restore(prev, o);                         /* spec 7.2a: another drive's interval keeps no D6 restore; `current` goes back on prev */
        if (o == AM_DM_OUT_REFUSED_PENDING) {
            g_dm_aux = g_swap_unit;
        }
#else
        o = ks_disk_swap(m, s->name[s->current]);
        ks_dm_apply(prev, o);
#endif
        return o;
    }
#endif
}

static void ks_menu_step(am_machine_t *m)
{
    am_disk_menu_t *dm = kbd_input_disk_menu();
    am_disk_select_t *s = kbd_input_disk_select();
    am_dm_hostview_t hv;
    am_dm_outcome_t o = AM_DM_OUT_NONE;
    uint16_t o_seq = 0u;
    int have_o = 0;
#ifdef AM_EXT_DRIVES
    unsigned aux = 0u;
#endif

    /* 1. the poll */
    g_dm_fields++;
    am_disk_menu_drv_poll(dm, &hv, 0);
    o_seq = hv.req_seq;
    /* 2-3. a request: decided at first sight on live facts, else taken when its Inserting frame is published or at the bound */
    if (hv.pending) {
        int take = 0;
        int first = (g_dm_first_field == 0u);

        if (first) {
            g_dm_first_field = g_dm_fields;
#ifdef AMINDS_BOARD_HASH
            take = 1;                                   /* SAME first, else REFUSED_HASH: no wait, no bound (C-4) */
#else
            take = ks_dm_same(&hv, ks_dm_busy()) || ks_dm_busy() || hv.state == AM_DM_CLOSED;   /* C-5 (b): closed by RESET */
#ifdef AM_EXT_DRIVES
            /* R0572 (spec 5.1 (4)): an entry another drive holds is refused at once, with no card stop and no wait for the Inserting frame */
            take = take || (hv.req_index_plus1 != 0u && ks_dm_holder(hv.req_unit, (uint32_t)hv.req_index_plus1 - 1u) >= 0);
#endif
#endif
        } else if (am_fb_rpi4_panel_row_published(&g_fb)) {
            take = 1;
        } else if (g_dm_fields - g_dm_first_field >= AM_DM_TAKE_BOUND_FIELDS) {
            take = 1;
            g_dm_take_late++;
        }
        if (take) {
            o = ks_dm_take(m, dm, &hv);
            have_o = 1;
            g_dm_first_field = 0u;
        }
    }
    /* 4. the view, then the outcome, then the render; 5. the prints */
    if (hv.state != AM_DM_CLOSED || g_panel.want) {
        am_dm_view_t v;
        int busy = ks_dm_busy();

        v.count = (uint16_t)s->count;
        v.current = (uint16_t)s->current;
        v.drive = g_df0_drive;
        v.busy = (uint8_t)busy;
        v.place = (uint16_t)((g_df0_drive == (uint8_t)AM_DM_DRIVE_CATALOGUED) ? s->current : 0u);
#ifdef AM_EXT_DRIVES
        ks_dm_fill_units(m, &v);            /* R0572 (spec 4.3): the per-unit block, the light read here and nowhere else */
#endif
        am_disk_menu_drv_view(dm, &v);
    }
    if (have_o) {
#ifdef AM_EXT_DRIVES
        am_disk_menu_drv_outcome(dm, o_seq, o, g_dm_aux);
#else
        am_disk_menu_drv_outcome(dm, o_seq, o);
#endif
    }
    if (hv.state != AM_DM_CLOSED) {
        am_dm_names_t names;
#ifdef AM_EXT_DRIVES
        am_dm_outcome_t answered = am_disk_menu_drv_answered(dm, hv.req_seq, &aux);
#else
        am_dm_outcome_t answered = am_disk_menu_drv_answered(dm, hv.req_seq);
#endif
        am_dm_view_t v = dm->view;
        int ins = (answered == AM_DM_OUT_NONE && hv.status == AM_DM_ST_INSERTING);
        int ins_changed = 0;
        unsigned r;

        if (!g_panel.want) {
            am_fb_panel_show(&g_panel);
            uart0_puts("[R0564] menu opened at field ");
            put_dec((uint64_t)g_dm_fields);
            uart0_puts("\n");
        }
        names.entry = ks_dm_entry;
        names.ctx = (void *)s;
        names.foreign = AM_KS_DISK_IMAGE;
        for (r = 0u; r < AM_DM_ROWS; r++) {
            char cells[AM_DM_COLS];
#ifdef AM_EXT_DRIVES
            am_dm_span_t span;
            unsigned attr = am_dm_row_text(&hv, &v, answered, aux, &names, r, cells, &span);
#else
            unsigned attr = am_dm_row_text(&hv, &v, answered, &names, r, cells);
#endif
            if (r == 14u && ins) {
                unsigned c;
                for (c = 0u; c < AM_DM_COLS; c++) {
                    if (g_panel.cell[r][c] != cells[c]) {
                        ins_changed = 1;
                    }
                }
            }
#ifdef AM_EXT_DRIVES
            am_fb_panel_set_row_span(&g_panel, r, cells, attr, span.c0, span.c1);
#else
            am_fb_panel_set_row(&g_panel, r, cells, attr);
#endif
        }
        (void)am_fb_panel_render(&g_panel);
        if (ins && ins_changed) {
            am_fb_panel_mark(&g_panel);                  /* a render drew a new Inserting row (spec revision 3, 6.5-6.6) */
        }
    } else if (g_panel.want) {
        am_fb_panel_hide(&g_panel);
        uart0_puts("[R0564] menu closed at field ");
        put_dec((uint64_t)g_dm_fields);
        uart0_puts("\n");
    }
}
#endif /* AMINDS_DISK_MENU */

static void ks_field(void *ctx)
{
    am_status_t st;

    /* R0528 (ADR-0072 D8, Form H - HEAD's picture): the governor runs here, first and complete, at the HAL's FIELD
     * hook, after the step's drain. The parity is the log's - the marker's, the new field's flops as they stood at the
     * wrap tick, published by the drain before on_frame - and the clock is the driver's own boundary read, as
     * gov_field_paced made it through `m`. This is the one machine read in ks_field (R16 (g)); ctx is the machine the
     * loop passes (unused: the Kickstart image has the one machine, g_machine). */
    (void)ctx;
    gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);
    kbd_input_poll();                      /* drain UART0 RX into the bridge (decode only) */
    /*
     * R0520 (ADR-0068 D3, D5): the field-closing boundary's HAL-side steps,
     * in Manifest v2.1 Sec 17.3's order, in one call that replaces this
     * function's former tick, hook and /KBRST block: the keyboard model's
     * tick, then the pointing model's field hook (R0471; a pointer event
     * popped here now reaches the NEXT field's hook), then the live events
     * queued since the last boundary, then the port's recovery if a refusal
     * is pending, then /KBRST.
     *
     * R0475 - CTRL-AMIGA-AMIGA. The RP2040 detects the combination and sends
     * one RESET packet; the bridge routes it; am_kbd_post_reset raises the
     * /KBRST line, and the port reads it here, on a field-closing boundary.
     * THE ORDER IS NORMATIVE and lives in am_input_port.c: the machine takes
     * the reset first (am_kbd_model_reset re-arms the keyboard, and doing that
     * first would clock power-up bits into a CIA am_chipset_reset is about to
     * clear); the governor re-anchors (ks_kbrst_prime, above); the keyboard
     * then resends its power-up stream, which is the one part of this path
     * node0179 does source ("The keyboard must resend the powerup key
     * stream!"), and am_kbd_model_reset is the only thing that clears
     * reset_asserted. The machine reset itself is a faithful WARM reset: RAM
     * survives, the ROM overlay returns, the diskette stays in with CHNG
     * latched, a write in flight is not lost, and the sinks stay attached
     * (ADR-0015 D8).
     *
     * ADR-0068 Decision 1(b): if the machine reset FAILS the port skips the
     * re-anchor, still resets the model, and returns the status; the machine
     * is no longer in a defined state, so this field prints its line and asks
     * the Kickstart loop to halt (it returns 2 after this callback). The rest
     * of this function then runs as on every field (specs/hal_boundary.md
     * Sec 3), the write-through included, so the guest's committed writes
     * reach the card before the halt.
     */
    st = am_input_port_boundary(kbd_input_port(), &g_machine, 1, AM_KS_FIELD_US);
#ifdef AMINDS_BOARD_HASH
    /* R0522 (ADR-0070 D2): the models' state, immediately after the port's
     * boundary (after /KBRST, before any print or model call) - the only
     * write of model_hash; guest.c's barriers follow this callback */
    guest_line_terms()->model_hash =
        am_pointing_model_hash(&g_pointing_model, am_kbd_model_hash(&g_kbd_model, AM_LINE_FNV_INIT));
#endif
    if (st != AM_OK) {
        uart0_puts("[R0520 KS] [FAIL] /KBRST am_machine_reset -> status ");
        put_dec((uint64_t)(unsigned)st);
        uart0_puts("\n");
        guest_request_halt();
    }

#ifndef AMINDS_BOARD_HASH
    ks_swap_boundary(&g_machine);          /* R0529 (ADR-0071 D4): the insert is due, or the count advances */
#endif

    /*
     * R0479: the disk change, taken AFTER the reset. A reset re-arms the
     * keyboard and a swap costs a card stop; doing both in one field is rare
     * but legal, and this order means the swap lands in the machine the reset
     * has already returned to its power-up posture rather than in the one it
     * is about to leave.
     */
    {
        const char *want = NULL;
        uint32_t prev = kbd_input_disk_select()->current;   /* R0564 (ADR-0086 D7.6): before the take advances it */

        if (am_disk_select_take(kbd_input_disk_select(), &want) != 0) {
#ifdef AMINDS_BOARD_HASH
            /* R0522 (ADR-0070 D1): the first comparison has no disk swap - the
             * power-on diskette is the only medium (R-0070-SWAP); the gesture
             * is refused, outside the port's boundary, and says so */
            uart0_puts("[R0522] disk change NOT taken - the hash image keeps the power-on diskette (ADR-0070 D1): ");
            uart0_puts(want);
            uart0_puts("\n");
            ks_dm_apply(prev, AM_DM_OUT_REFUSED_HASH);
#else
#ifdef AM_EXT_DRIVES
            if (!ks_xd_gesture_refused(want, prev)) {      /* R0571 (spec 7.4, S2 a): never an image another drive holds */
                am_dm_outcome_t o = ks_disk_swap(&g_machine, 0u, want);
                ks_dm_apply(prev, o);
                ks_xd_pending_restore(prev, o);            /* spec 7.2a */
            }
#else
            am_dm_outcome_t o = ks_disk_swap(&g_machine, want);
            ks_dm_apply(prev, o);
#endif
#endif
        }
    }
#ifdef AMINDS_DISK_MENU
    ks_menu_step(&g_machine);              /* R0564 (ADR-0086 D7.1): the menu's request, after the gesture's, its order unchanged */
#endif

    /*
     * R0480: LAST, and after the swap deliberately. A swap already writes the
     * outgoing image back and re-arms the shadow, so running this first would
     * do the same work twice; running it last means the only thing it can find
     * is a track the guest committed in THIS field.
     *
     * R0525 (ADR-0068 A2.D4): the two halves, in this order and last - the
     * machine half's publication (it reads the medium at the boundary, AFTER
     * the port boundary, because /KBRST's reset can end a run and write the
     * medium there), then the host half's persistence.
     */
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
#ifdef AM_EXT_DRIVES
    ks_xd_field_tail(&g_machine);          /* R0571 (spec 7.1): DF1..DFN after DF0, in drive order (W1 a) */
#endif
}
#endif /* AMINDS_KICKSTART */
#endif /* !AM_ENGINE_PROFILE */

/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/*
 * R0422 bring-up stage. Its state is static for the same ADR-0016 C10
 * reason g_machine is: nothing large lives on link.ld's 16 KiB stack.
 */
static am_input_bridge_t g_kbd_bridge;
/* g_kbd_model moved above #ifdef AMINDS_KICKSTART at R0470 - the Kickstart
 * wiring binds and ticks it from inside that block, which closes before this
 * point. It is shared; these two are not, and stay here. */
static uint32_t          g_events;

static void put_hex8(uint8_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    uart0_putc(digits[(v >> 4) & 0xFu]);
    uart0_putc(digits[v & 0xFu]);
}

/* Every decoded event, printed as it arrives, and posted into a real
 * keyboard model so the whole documented path runs and not just the
 * decoder. The model is deliberately UNBOUND (no CIA): it accepts and
 * queues events without a receiver, which is what lets this stage exist
 * outside a running machine. */
static void smoke_on_event(void *ctx, am_kbd_event_t ev)
{
    (void)ctx;
    g_events++;
    switch (ev.kind) {
    case AM_KBD_EV_MAKE:
        uart0_puts("  MAKE   raw=0x"); put_hex8(ev.code); break;
    case AM_KBD_EV_BREAK:
        uart0_puts("  BREAK  raw=0x"); put_hex8(ev.code); break;
    case AM_KBD_EV_STATUS:
        uart0_puts(ev.code != 0u ? "  STATUS attached" : "  STATUS detached");
        break;
    case AM_KBD_EV_RESET:
        uart0_puts("  RESET  (Ctrl-Amiga-Amiga)"); break;
    default:
        uart0_puts("  ??? unknown event kind"); break;
    }
    uart0_puts("\n");
    (void)am_kbd_post_event(&g_kbd_model, ev);
}

static void smoke_on_reset(void *ctx)
{
    (void)ctx;
    g_events++;
    uart0_puts("  RESET  delivered to the keyboard model\n");
    am_kbd_post_reset(&g_kbd_model);
}

/*
 * The counters are RUNNING TOTALS SINCE BOOT, and the label has to say
 * so. Francesco read a line of this stage on 2026-09-03 as if it were a
 * per-interval report and concluded that fast typing was producing
 * framing errors; the figures had in fact been standing still, at
 * values accumulated before the capture began while the line was still
 * floating. A counter whose label does not say "total" will be read as
 * a rate by whoever is holding the keyboard.
 */
static void print_counters(void)
{
    uart0_puts("  [totals since boot] events=");
    put_dec(g_events);
    uart0_puts("  bad_sync=");
    put_dec(g_kbd_bridge.bad_sync);
    uart0_puts("  bad_frame=");
    put_dec(g_kbd_bridge.bad_frame);
    uart0_puts("  bad_version=");
    put_dec(g_kbd_bridge.bad_version);
    uart0_puts("  seq_gaps=");
    put_dec(g_kbd_bridge.seq_gaps);
    uart0_puts("  present=");
    uart0_puts(g_kbd_bridge.present ? "true" : "false");
    uart0_puts("\n");
}

/*
 * The drain loop. Non-blocking on the UART exactly as kbd_input_poll is,
 * because a blocking read would make "nothing arrived" indistinguishable
 * from "the board hung" - which is the single most expensive confusion
 * available during a bring-up.
 */
static void kbd_ingest_loop(void)
{
    uint32_t idle = 0u;

    for (;;) {
        int c = uart0_getc_nb();

        if (c >= 0) {
            am_input_bridge_byte(&g_kbd_bridge, (uint8_t)c);
            continue;
        }
        idle++;
        if (idle >= 5000000u) {
            idle = 0u;
            print_counters();
        }
    }
}

#ifdef AM_ENGINE_PROFILE
/* R-PMU: print a milli-unit fixed-point value as "int.fff". */
static void put_milli(uint64_t m)
{
    uint64_t frac = m % 1000u;

    put_dec(m / 1000u);
    uart0_putc('.');
    uart0_putc((char)('0' + (frac / 100u)));
    uart0_putc((char)('0' + ((frac / 10u) % 10u)));
    uart0_putc((char)('0' + (frac % 10u)));
}
#endif

void kernel_main(uint64_t entry_exception_level)
{
    am_status_t status_init;
    am_status_t status_rom;
    am_status_t status_reset;
    am_status_t status_dump;
    int r0374_pass;
    uint64_t current_el;

    /* Stage 1-2. boot.S has already settled the exception level and
     * cleared .bss; C could not have run before either. This is the
     * first output of the release, and if it does not appear the fault
     * is firmware, SD card or UART clock - exactly as in R0123. */
    uart0_init();
    uart0_puts("\n");
    /* R0460, by Francesco's instruction (2026-09-12): the IMAGE'S OWN NAME,
     * first, before anything else. A sitting runs several images that
     * differ only in build options and print identically; a capture whose
     * image is inferred from the order of the boots is a capture that can
     * be attributed to the wrong one. The name is baked in at configure
     * time (AMINDS_IMAGE_NAME) and the build's own options are printed
     * beside it, so the line stands on its own even if the file is later
     * renamed. */
    uart0_puts("=== Aminds IMAGE: ");
    uart0_puts(AMINDS_IMAGE_NAME);
    uart0_puts(" [");
    uart0_puts(AMINDS_IMAGE_CONFIG);
#ifdef AMINDS_BOARD_HASH
    /* R0522 (ADR-0070 D2): the hash image says so, with its build identity
     * (the commit and a dirty flag, generated at build time); the comparison
     * tool checks it against `refexport_new --version` and refuses a
     * mismatch or a dirty build */
    uart0_puts(" board-hash=on id=" AM_BUILD_ID);
#endif
    uart0_puts("] ===\n");
    uart0_puts("=== Aminds R0374 - Target Configuration ===\n");

    uart0_puts("[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=");
    put_dec(entry_exception_level);
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(current_el));
    uart0_puts(", running at EL");
    put_dec((current_el >> 2) & 3u);
    uart0_puts("\n");

    marker("3 building translation tables, enabling MMU + D-cache + I-cache");

#ifdef AMINDS_SMP
    smp_rpi4_core0_vectors();   /* R0535 (ADR-0074 D6.5, Q2): from here a fault on core 0 is named, mmu_enable's own included */
#endif
    mmu_enable();

    /*
     * Stage 4. THE CRITICAL MARKER. This is the first output produced
     * through the new memory attributes; its appearance proves the
     * PL011 window is still mapped Device-nGnRnE and that execution
     * survived the translation regime change. Marker 3 printing and
     * marker 4 not is a page-table or attribute fault, and nothing else.
     */
    marker("4 MMU and caches ENABLED - this line came through the new mapping");

#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D1.2 (ADR-0081 D2.4's rule): the flip worker's descriptor, filled IMMEDIATELY
     * before the release by an address-of expression only (only the other descriptor fills lie between, R0542's below), in the Kickstart image and the
     * calibration image alike; core 2 reloads it in its wait */
    g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;
#endif
#ifdef AM_CORES_USB
    /* R0568 (ADR-0090 D3.2; spec 3.3 (b)): the USB worker's descriptor, after the flip core's and, as it, before the release by an
     * address-of expression only (smp_flip_ctx.h's form; only the other descriptor fills lie between it and the release) */
    g_usb_ctx.cells = (uint64_t)(uintptr_t)&g_usb_cells;
#endif
#ifdef AM_CORES
    /* R0542 (ADR-0081 D2.4): the worker's descriptor, filled IMMEDIATELY before the release by address-of expressions only - no machine state
     * is read (am_machine_init has not run). Core 1 reads it after the release (core 0's dsb sy and sev in the release order these stores);
     * g_machine stays static. */
    g_den_ctx.pub = (uint64_t)(uintptr_t)&g_machine.cores.P.pub;
    g_den_ctx.repl = (uint64_t)(uintptr_t)&g_machine.denise.replayed_serial;
    g_den_ctx.cores = (uint64_t)(uintptr_t)&g_machine.cores;
#endif
#ifdef AMINDS_SMP
    smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */
#endif
#ifdef AMINDS_SMP_BARRIER
    {   /* R0536 (ADR-0075 D12): the closed-record ring's geometry, from the compiler and the machine's own headers - addresses and sizes, no read of machine state */
        const smp_bar_ring_t ring = {
            (uint64_t)(uintptr_t)&g_machine.den_rec[0], (uint64_t)(uintptr_t)&g_machine.den_rec[1],
            offsetof(am_den_record_t, serial), offsetof(am_den_record_t, n), offsetof(am_den_record_t, n_words),
            offsetof(am_den_record_t, e), sizeof g_machine.den_rec[0].e[0],
            offsetof(am_den_record_t, words), sizeof g_machine.den_rec[0].words[0],
            AM_DEN_ENTRY_CAP, AM_DEN_WORDS_CAP,
            offsetof(am_den_record_t, words) + sizeof g_machine.den_rec[0].words, sizeof(am_den_record_t), 0u, 0u, 0u };
        /* the worker's fixed assumptions, tied here (ADR-0075 D12.2, C6): two slots, and the widths of its loads - ldr x for serial,
         * ldrh for n and n_words (smp_bar_worker.S; rule B15). A change to any of them stops the K-BAR build. */
        _Static_assert(sizeof g_machine.den_rec / sizeof g_machine.den_rec[0] == 2u, "R0536: the worker searches exactly two record slots");
        _Static_assert(sizeof g_machine.den_rec[0].serial == 8u, "R0536: the worker loads serial with a 64-bit ldr");
        _Static_assert(sizeof g_machine.den_rec[0].n == 2u && sizeof g_machine.den_rec[0].n_words == 2u, "R0536: the worker loads n and n_words with ldrh");
        smp_bar_register_ring(&ring);
    }
#endif
#ifdef AM_USB_PROBE
    usb_probe_run();    /* R0567 (ADR-0089 D6.4): core 0, before the machine's first stage and the mailbox's handover */
#endif
#ifdef AM_CORES_USB
    usb_boot_run();     /* R0568 (ADR-0090 D3.1; spec 3.3 (c)): core 0's B0-B9 at R0567's point - PCIe, the VL805, BAR0, the start word */
#endif

    marker("5 C environment live, machine model linked");

    status_init = am_machine_init(&g_machine);
    uart0_puts("[BOOT] 6 am_machine_init -> ");
    uart0_puts(status_name(status_init));
    uart0_puts("\n");
    if (status_init != AM_OK) {
        if (status_init == AM_ERROR_ALREADY_INITIALIZED) {
            uart0_puts("       *** This status means the .bss clear did not work. ***\n");
            uart0_puts("       am_machine_init cannot tell 'genuinely already\n");
            uart0_puts("       initialized' from 'storage never zeroed', so a\n");
            uart0_puts("       defective bss_clear_loop presents HERE, not as a\n");
            uart0_puts("       crash and not as garbage. Check __bss_start,\n");
            uart0_puts("       __bss_end and their alignment in link.ld.\n");
        }
        uart0_puts("*** R0374 FAILED at init ***\n");
        return;
    }

    status_rom = am_memory_load_rom(&g_machine.memory, k_synthetic_rom,
                                    (uint32_t)sizeof k_synthetic_rom);
    uart0_puts("[BOOT] 7 am_memory_load_rom -> ");
    uart0_puts(status_name(status_rom));
    uart0_puts("\n");
    if (status_rom != AM_OK) {
        uart0_puts("*** R0374 FAILED at ROM load ***\n");
        return;
    }

    status_reset = am_machine_reset(&g_machine);
    uart0_puts("[BOOT] 8 am_machine_reset -> ");
    uart0_puts(status_name(status_reset));
    uart0_puts("\n");
    if (status_reset != AM_OK) {
        uart0_puts("*** R0374 FAILED at reset ***\n");
        return;
    }

    /* ---- The result ---- */

    /*
     * R0497 (Francesco, 2026-09-24: "riduci al minimo le evidenze di boot"):
     * the register/timing/expected tables print only with the bring-up
     * stages built in (AMINDS_BRINGUP_STAGES) or on a MISMATCH, where the
     * diagnosis needs them. The check itself always runs and its verdict
     * line always prints: R0374's environment validation is one line on
     * a bench image, its full report on a bring-up image.
     */
    r0374_pass = (g_machine.cpu.ssp == SYNTHETIC_SSP
                  && g_machine.cpu.pc == SYNTHETIC_PC
                  && g_machine.timing.cck == 20u);
#ifndef AMINDS_BRINGUP_STAGES
    if (!r0374_pass) {
#endif
    uart0_puts("\n--- CPU state after reset ---\n");
    status_dump = am_cpu_dump_state(&g_machine.cpu, g_dump, sizeof g_dump);
    if (status_dump == AM_OK) {
        uart0_puts(g_dump);
    } else {
        uart0_puts("am_cpu_dump_state -> ");
        uart0_puts(status_name(status_dump));
        uart0_puts("\n");
    }

    uart0_puts("\n--- Timing after reset ---\n");
    uart0_puts("cck=");
    put_dec(g_machine.timing.cck);
    uart0_puts("  hpos=");
    put_dec((uint64_t)g_machine.timing.hpos);
    uart0_puts("  vpos=");
    put_dec((uint64_t)g_machine.timing.vpos);
    uart0_puts("  frame=");
    put_dec((uint64_t)g_machine.timing.frame);
    uart0_puts("\n");

    uart0_puts("\n--- Expected ---\n");
    uart0_puts("SSP=");
    put_hex32(SYNTHETIC_SSP);
    uart0_puts("  PC=");
    put_hex32(SYNTHETIC_PC);
    uart0_puts("  cck=20  hpos=20  vpos=0  frame=0\n");
#ifndef AMINDS_BRINGUP_STAGES
    }
#endif

    if (r0374_pass) {
        uart0_puts("\n*** R0374 PASS: the reset ran through the bus, the overlay\n");
        uart0_puts("    and the ROM window, on the target, with MMU and caches on.\n");
    } else {
        uart0_puts("\n*** R0374 MISMATCH - see the diagnosis table in the\n");
        uart0_puts("    validation report; do not interpret this yourself. ***\n");
    }

    /* ---------------------------------------------------------------
     * R0375. Everything above is R0374's environment validation and is
     * unchanged - its frozen report describes exactly that prefix. What
     * follows runs R0362's frozen guest binary on this hardware.
     *
     * The machine is shut down and handed to guest_run, which
     * reinitialises it: am_machine_shutdown is symmetric with
     * am_machine_init, and one 1.31 MB instance reused is better than
     * two linked side by side.
     * --------------------------------------------------------------- */
    (void)am_machine_shutdown(&g_machine);

#ifdef AMINDS_BRINGUP_STAGES
    /*
     * R0497: the bring-up stages - R0375's timed guest (38 s of Amiga
     * time), R0436's colour bands, R0438's tone, R0447's scale and R0459's
     * music - are BUILT IN only with -DAMINDS_BRINGUP_STAGES=ON. They were
     * proven on every sitting since their releases and cost Francesco
     * about a minute per boot; a bench image goes from the banner to the
     * Kickstart stage (or the R-PO stage) with nothing between. The one
     * thing the later stages took from these is the firmware's DMA
     * channel mask, queried in the #else branch below.
     */
    uart0_puts("\n=== Aminds R0375 - R0362's timed guest, on this board ===\n");
    /* R0460 (ADR-0057 D2): the counters are begun immediately before the
     * timed run and latched immediately after it, so that the cycle count
     * and R0375's own wall clock measure the same interval. */
    (void)am_pmu_rpi4_begin();
    uart0_puts("Same binary, same machine, different platform: any divergence\n");
    uart0_puts("below is a porting defect, because nothing else changed.\n\n");

    {
        int r0375_ok = (guest_run(&g_machine) == 0);

        print_pmu_reading();
        if (r0375_ok) {
            uart0_puts("\n*** R0375 PASS ***\n");
        } else {
            uart0_puts("\n*** R0375 FAILED - send the capture, do not interpret it ***\n");
        }
    }

    /* ---------------------------------------------------------------
     * R0436 (ADR-0044) BRING-UP STAGE - the VideoCore framebuffer, on the
     * board. THIS IS FRANCESCO'S BARE-METAL TARGET VALIDATION (D4, §34.5):
     * the mailbox tag sequence, the returned base/pitch/geometry and the
     * cache/bus-address coherency are confirmed HERE, on silicon. The host
     * mock (tests/machine/test_display_sink.c) already proved the model
     * side with no hardware; what this stage adds is the one thing that
     * cannot be host-tested - that the firmware yields a linear
     * framebuffer and Denise's picture reaches it.
     *
     * It wires the display sink through the machine layer (E3,
     * am_machine_attach_display_sink) - the same boundary the host mock
     * uses - so a green host run and this stage exercise one code path.
     * Free-running and ungoverned (D3): the machine is driven for a few
     * fields and each completed line is drawn straight into the single
     * framebuffer, tearing on scan-out by design. No pacing decision is
     * made here; measuring the refresh/tearing/latency this produces is
     * the pacing release's, and this stage is its instrument (F-PO3).
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0436 - Denise to the VideoCore framebuffer ===\n");
    (void)am_machine_shutdown(&g_machine);

    {
        int fb_status = am_fb_rpi4_init(&g_fb);

        uart0_puts("[R0436] mailbox framebuffer init -> ");
        if (fb_status == 0) {
            uart0_puts("OK (attempt ");
            put_dec((uint64_t)g_fb.attempt);
            uart0_puts(")  base=0x");
            put_hex64((uint64_t)(uintptr_t)g_fb.base);
            uart0_puts(" pitch=");
            put_dec((uint64_t)g_fb.pitch);
            uart0_puts(" ");
            put_dec((uint64_t)g_fb.width);
            uart0_putc('x');
            put_dec((uint64_t)g_fb.height);
            uart0_puts("@");
            put_dec((uint64_t)g_fb.depth);
            uart0_puts("bpp (granted geometry)\n");
        } else {
            uart0_puts("FAILED code=");
            put_dec((uint64_t)fb_status);
            uart0_puts(" - the mailbox VERIFY item (D4).\n");
        }
        /*
         * The firmware's OWN words, printed on both paths - this is the D4
         * capture. A response code of 0x80000000 is success, 0x80000001 is
         * "error parsing request buffer" (the request shape is wrong for
         * this firmware); a success code with base=0 means the allocate
         * gave no buffer (a display/mode problem, not a request problem).
         */
        uart0_puts("[R0436] D4: one-message resp=0x");
        put_hex64((uint64_t)g_fb.resp_combined);
        uart0_puts(" base=0x");
        put_hex64((uint64_t)g_fb.base_combined);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch_combined);
        uart0_puts("\n        split cfg-resp=0x");
        put_hex64((uint64_t)g_fb.resp_cfg);
        uart0_puts(" alloc-resp=0x");
        put_hex64((uint64_t)g_fb.resp_alloc);
        uart0_puts(" base=0x");
        put_hex64((uint64_t)g_fb.base_split);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch_split);
        uart0_puts("\n");

        if (fb_status == 0 && am_machine_init(&g_machine) == AM_OK) {
            /*
             * A VISIBLE, UNAMBIGUOUS bring-up pattern. A bare reset
             * machine emits COLOR00, which resets to $000 - black
             * (am_chipset.h "COLOR00 = $000 everywhere ... which is what
             * an unprogrammed machine shows"). A black field on the HDMI
             * output cannot be told apart from a framebuffer that never
             * drew, so the bare reset makes for an inconclusive session -
             * and a bare-metal session is the project's scarcest resource.
             *
             * So we paint HORIZONTAL COLOUR BANDS the faithful way: no
             * bitplanes, no guest program, just COLOR00 rewritten through
             * the real custom-register decode (am_chipset_custom_write_offset,
             * $180) between chunked field-elapses, exactly as a CPU write
             * to $DFF180 would reach it. With no bitplane DMA, Denise
             * emits COLOR00 across the whole line, so each band is a
             * stripe the full presented width.
             *
             * R0461 (ADR-0058 D1/D3) CHANGES WHAT THIS STAGE LOOKS LIKE,
             * and the change is written down here BEFORE the session so
             * the photograph is read against an expectation, not against
             * a memory. The bands are still chosen from the real vpos by
             * vpos*8/313, so their edges fall at vpos 40, 79, 118, 157,
             * 196, 235 and 274; the presented window is vpos 44..299.
             * Therefore:
             *   - RED (band 0, vpos 0..39) is entirely ABOVE the window
             *     and is NOT SHOWN. Seven bands appear, not eight.
             *   - GREEN is first and is PARTIAL: 35 of its 39 lines
             *     (vpos 44..78), 70 of the 512 rows.
             *   - blue, yellow, cyan, magenta and white appear whole,
             *     78 rows each.
             *   - ORANGE is last and is PARTIAL the other way: 26 of its
             *     39 lines (vpos 274..299), 52 rows, and it reaches the
             *     BOTTOM EDGE of the picture.
             * An eighth stripe, a red one anywhere, or orange not
             * touching the bottom would each mean the crop is wrong.
             *
             * Reading top to bottom, the bands prove three things at
             * once: pixels reach the display, the presented rectangle is
             * filled edge to edge (672x512 since R0550, 784x512 since R0579 with its last 32 columns black by design (ADR-0058 A5.D3), 640x512 on the fallback or unless the firmware granted
             * less - the rectangle's size IS the D4 datum), and vpos maps
             * to framebuffer rows IN ORDER. It does NOT prove per-column
             * playfield mapping - that needs real bitplane content and is
             * a later Platform Output release's.
             *
             * Single-buffered and free-running (ADR-0044 D3): tearing and
             * the real refresh rate are expected, not defects.
             */
            static const uint16_t k_band_hue[8] = {
                0x0F00u, 0x00F0u, 0x000Fu, 0x0FF0u,   /* R G B yellow  */
                0x00FFu, 0x0F0Fu, 0x0FFFu, 0x0F80u    /* cyan magenta white orange */
            };
            uint32_t start_frame;
            int32_t  last_line;
            uint32_t guard;

            g_fb_sink = am_fb_rpi4_sink(&g_fb);
            (void)am_machine_attach_display_sink(&g_machine, &g_fb_sink);
            (void)am_machine_reset(&g_machine);

            /*
             * Paint eight COLOR00 bands, LINE-ALIGNED and for EXACTLY ONE
             * field. The first bring-up elapsed a fixed 227*40 CCK per band
             * (8*40 = 320 lines), which overran the 312/313-line PAL field
             * so band 7 (orange) wrapped over row 0 (orange showing at the
             * top as well as the bottom), and changed COLOR00 mid-scanline
             * (the reset leaves hpos != 0), so every band boundary fell
             * mid-line and left a vertical seam. Instead: step the bus one
             * colour clock at a time, rewrite COLOR00 only when a NEW LINE
             * starts (vpos changed, so hpos ~ 0), pick the band from the
             * real vpos, and stop the instant the field wraps (frame ticks).
             * The band edges now land on line boundaries and none wraps. A
             * guard bounds the loop to two fields' worth of colour clocks.
             */
            start_frame = g_machine.timing.frame;
            last_line = -1;
            for (guard = 0u; guard < 2u * 313u * 227u; guard++) {
                int32_t vpos = (int32_t)g_machine.timing.vpos;
                if (vpos != last_line) {
                    uint32_t band = ((uint32_t)vpos * 8u) / 313u;
                    if (band > 7u) {
                        band = 7u;
                    }
                    (void)am_chipset_custom_write_offset(&g_machine.chipset,
                                                         0x180u, k_band_hue[band]);
                    last_line = vpos;
                }
                (void)am_bus_elapse(&g_machine.bus, 1u, &g_machine.memory);
                if (g_machine.timing.frame != start_frame) {
                    break;   /* exactly one field drawn */
                }
            }
            /* Push every drawn pixel out of the D-cache to scan-out RAM
             * (D4 coherency; the first capture showed torn/stale streaks
             * where cache lines had not yet been evicted). */
            am_fb_rpi4_flush(&g_fb);

            uart0_puts("[R0436] painted eight line-aligned COLOR00 bands over one\n");
            uart0_puts("        field with the framebuffer sink attached. R0461\n");
            uart0_puts("        presents ONLY the PAL window (vpos 44..299), so the\n");
            uart0_puts("        red band is above it and does NOT appear - expect\n");
            uart0_puts("        SEVEN clean horizontal stripes: green (short, 70 of\n");
            uart0_puts("        512 rows), blue, yellow, cyan, magenta, white (78\n");
            uart0_puts("        rows each), orange (short, 52 rows) reaching the\n");
            uart0_puts("        BOTTOM edge, no mid-line seam. Eight stripes, any\n");
            uart0_puts("        red, or orange short of the bottom = the crop is\n");
            uart0_puts("        wrong. That IS the pixel path; black means FAILED.\n");
            (void)am_machine_detach_display_sink(&g_machine);
            (void)am_machine_shutdown(&g_machine);
        }
    }

    /* ---------------------------------------------------------------
     * R0438 (ADR-0046) BRING-UP STAGE - the PWM audio device, on the
     * board. THIS IS FRANCESCO'S BARE-METAL TARGET VALIDATION (D5, §34.5):
     * the device choice (PWM-to-jack vs I2S vs HDMI), the clock divisor,
     * the sample range/format, the GPIO routing, and whether the
     * free-running rate is audibly acceptable are confirmed HERE, on
     * silicon. The host mock (tests/machine/test_audio_sink.c) already
     * proved the model side with no hardware; what this stage adds is the
     * one thing that cannot be host-tested - that Paula's audio reaches the
     * jack.
     *
     * It wires the audio sink through the machine layer (E3,
     * am_machine_attach_audio_sink) - the same boundary the host mock uses
     * - so a green host run and this stage exercise one code path.
     * Free-running and ungoverned (D3): the machine is driven, each tap
     * (cck % 64) writes one mixed stereo sample into the device's SPSC ring,
     * and the drain feeds the PWM FIFO, holding the last sample on underrun
     * (R1/C6 - an output-layer convention, not machine state). The rate,
     * latency and drift/underrun this produces are the measurements the
     * elastic release consumes (F-AS4); this stage is its instrument.
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0438 - Paula to the PWM audio device ===\n");
    {
        int au_status;

        /* R0454 (ADR-0056 D1): the DMA channel mask, once per boot - the
         * framebuffer driver's init ran in the stage above, and no other
         * mailbox message is in flight. */
        if (am_fb_rpi4_query_dma_mask(&g_dma_mask)) {
            uart0_puts("[R0454] firmware DMA channel mask (tag 0x00060001) = 0x");
            put_hex32(g_dma_mask);
            uart0_puts("\n");
        } else {
            g_dma_mask = 0u;
            uart0_puts("[R0454] firmware DMA channel mask query FAILED - no channel, audio stays polled\n");
        }
        au_status = am_audio_rpi4_init(&g_audio, g_dma_mask);

        uart0_puts("[R0438] PWM audio init -> ");
        if (au_status == 0) {
            /* R0447 (boot 10, C-AO-R1): from here on, EVERY mailbox wait
             * feeds the PWM FIFO. The flip's round-trip blocked the core
             * for up to 1,846 us against the FIFO's 144 us *[R0454: 64
             * words, about 577 us - ADR-0056 R-AD3; 144 us was the carried
             * 16-word figure]* (boot 10 B:
             * 7 empty-FIFO drains in 9 s, heard as crackles); with the
             * drain installed as the framebuffer driver's wait hook the
             * same run read 0 and a 29 us worst gap, and was clean by ear
             * (boot 10 F). The hook is installed once and stays: the
             * driver runs it whenever it spins, in every later stage. */
            install_wait_hooks();   /* R0497: the one site both boot paths share */
            uart0_puts("OK (ring cap=");
            put_dec((uint64_t)AM_AUDIO_RPI4_RING_CAP);
            uart0_puts(")\n");
            print_audio_delivery("[R0454]");
            /*
             * D5 diagnostics so a silent PWM is pinpointed, not guessed:
             * CM_PWMCTL bit 7 (0x80) is the clock BUSY/running flag - if it
             * is clear, the PWM has no clock and can never drain the FIFO
             * (that is the drained=32-and-stuck symptom). PWM_STA bit 0
             * (0x1) is FULL1.
             */
            uart0_puts("[R0438] D5: CM_PWMCTL=0x");
            put_hex32(g_audio.dbg_clk_ctl);
            uart0_puts(" (BUSY/running=");
            put_dec((uint64_t)((g_audio.dbg_clk_ctl >> 7) & 1u));
            uart0_puts(") CM_PWMDIV=0x");
            put_hex32(g_audio.dbg_clk_div);
            uart0_puts(" PWM_CTL=0x");
            put_hex32(g_audio.dbg_pwm_ctl);
            uart0_puts(" PWM_STA=0x");
            put_hex32(g_audio.dbg_pwm_sta);
            uart0_puts("\n");
        } else {
            uart0_puts("FAILED code=");
            put_dec((uint64_t)au_status);
            uart0_puts(" - the PWM/clock VERIFY item (D5).\n");
        }

        if (au_status == 0 && am_machine_init(&g_machine) == AM_OK) {
            /*
             * A KNOWN Paula waveform: channel 0 (a LEFT channel) plays
             * node02D9's sinewave, the same the host mock and the R0437
             * suite use, so a listener hears a steady tone the moment the
             * pixel/audio paths are both live. No guest program - just the
             * real custom-register decode driving Paula's DMA, exactly as a
             * CPU write to $DFFxxx would.
             *
             * node02D9's eight samples (0,90,127,90,0,-90,-127,-90), two
             * per word, laid at chip address 0x2000; the Copper parked so
             * it cannot reach the registers under test (the R0437 idiom).
             */
            static const uint16_t k_sine[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };
            uint32_t i;

            /* Reset FIRST, then arm the tone - so the reset does not wipe
             * the DMACON/AUD0 setup below (the first attempt reset after
             * the setup and produced silence). */
            (void)am_machine_reset(&g_machine);

            (void)am_memory_storage_write16(&g_machine.memory, 0x2800u, 0xFFFFu);
            (void)am_memory_storage_write16(&g_machine.memory, 0x2802u, 0xFFFEu);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_COP1LCL, 0x2800u);
            (void)am_chipset_custom_strobe(&g_machine.chipset,
                                           AM_CHIPSET_CUSTOM_COPJMP1);
            for (i = 0u; i < 4u; i++) {
                (void)am_memory_storage_write16(&g_machine.memory,
                                                0x2000u + 2u * i, k_sine[i]);
            }
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LCH, 0x0000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LCL, 0x2000u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0LEN, 4u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0PER, 447u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_AUD0VOL, 64u);
            (void)am_chipset_custom_write(&g_machine.chipset,
                                          AM_CHIPSET_CUSTOM_DMACON,
                                          (uint16_t)(0x8000u | 0x0200u | 0x0001u));

            g_audio_sink = am_audio_rpi4_sink(&g_audio);
            (void)am_machine_attach_audio_sink(&g_machine, &g_audio_sink);

            /*
             * PACE THE BRING-UP TO REAL TIME so a tone is actually
             * AUDIBLE. The first attempt drove ~8 fields in a tight CPU
             * loop, far faster than the PWM plays: the ring overflowed
             * (produced=4126, drained=31, dropped=4755) and only ~0.5 ms
             * of audio reached the jack. The PWM FIFO drains at the real
             * hardware rate, so it is the pace-maker: produce into the ring
             * ONLY while it has room, drain into the FIFO whenever it has
             * room, and run for a few wall-clock seconds off the ARM
             * generic timer (the same clock R0375 measures with). This is
             * crude BRING-UP pacing to make the VERIFY audible - NOT the
             * elastic resampler (still deferred, D3/§A.3).
             *
             * (Note the earlier draft reset the machine AFTER the tone
             * setup, wiping DMACON and the AUD0 registers, so the tap read
             * held zeros - silence. The reset now runs BEFORE the setup,
             * above, so AUD0 is actually playing when the tap samples it.)
             */
            {
                uint64_t freq;
                uint64_t now;
                uint64_t end;

                __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
                __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
                end = now + freq * 3u;   /* ~3 seconds of tone */

                do {
                    /* Refill the ring while it has room (each 64-CCK
                     * elapse crosses one cck%64 tap == one stereo sample).
                     * R0519 (ADR-0067 R-PA2): am_bus_elapse does not step,
                     * so the samples arrive at line closes, up to four at
                     * once (one record's TAPs) - refill only while four or
                     * more pairs are free, so a close never overruns the
                     * ring this stage paces against. */
                    while (am_audio_rpi4_ring_free(&g_audio) >= 4u) {
                        (void)am_bus_elapse(&g_machine.bus, 64u,
                                            &g_machine.memory);
                    }
                    /* Feed the PWM FIFO from the ring (real-time paced by
                     * the FIFO-full hardware flag inside the drain). */
                    am_audio_rpi4_drain(&g_audio);
                    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
                } while (now < end);
            }

            uart0_puts("[R0447] drain rate over the ~3 s = ");
            put_dec((uint64_t)g_audio.drained / 3u);
            uart0_puts(" pairs/s (target 55420: the tap's 3,546,895/64; R0438's 54MHz/2/1024 drained 26367; DIVI-1/974 drained 38)\n");
            uart0_puts("[R0438] paced ~3s with the audio sink attached: produced=");
            put_dec((uint64_t)g_audio.produced);
            uart0_puts(" drained=");
            put_dec((uint64_t)g_audio.drained);
            uart0_puts(" underruns=");
            put_dec((uint64_t)g_audio.underruns);
            uart0_puts(" dropped=");
            put_dec((uint64_t)g_audio.dropped);
            /* Live FIFO status after the loop: if PWM_STA bit 0 (FULL1) is
             * still 1 and drained is tiny, the PWM never consumed the FIFO
             * (clock not running) — the D5 root cause to chase next. */
            uart0_puts(" PWM_STA=0x");
            put_hex32(am_audio_rpi4_pwm_sta());
            uart0_puts("\n        ~3s tone on the LEFT channel of the 3.5mm jack"
                       " (AUD0 is a\n        LEFT-side channel). drained should be"
                       " large and dropped ~0 now\n        the loop is paced to the"
                       " PWM; rate/latency/drift are the elastic\n        release's"
                       " (D5, F-AS4).\n");
            (void)am_machine_detach_audio_sink(&g_machine);
            (void)am_machine_shutdown(&g_machine);
        }
    }
#else  /* !AMINDS_BRINGUP_STAGES - R0497: the bench image's short path */
    /* R0454 (ADR-0056 D1): the DMA channel mask, once per boot. With the
     * stages built out it is asked for here, by the same mailbox tag; the
     * framebuffer and audio devices are initialised by the stage that
     * follows, exactly as they were re-initialised by every stage before. */
    if (am_fb_rpi4_init(&g_fb) != 0) {
        uart0_puts("[R0497] framebuffer init FAILED - send the capture. Halting.\n");
        uart0_tx_flush();
        return;
    }
    if (am_fb_rpi4_query_dma_mask(&g_dma_mask)) {
        uart0_puts("[R0454] firmware DMA channel mask (tag 0x00060001) = 0x");
        put_hex32(g_dma_mask);
        uart0_puts("\n");
    } else {
        g_dma_mask = 0u;
        uart0_puts("[R0454] firmware DMA channel mask query FAILED - no channel, audio stays polled\n");
    }
    if (am_audio_rpi4_init(&g_audio, g_dma_mask) != 0) {
        uart0_puts("[R0497] PWM audio init FAILED - send the capture. Halting.\n");
        uart0_tx_flush();
        return;
    }
    install_wait_hooks();
    uart0_puts("[R0497] short path: framebuffer and audio up, wait hooks installed (ring cap=");
    put_dec((uint64_t)AM_AUDIO_RPI4_RING_CAP);
    uart0_puts("); bring-up stages built out - the stage follows\n");
#ifdef AMINDS_VSYNC_PROBE
    /*
     * R0510-B Gate 0 PROBE (2026-10-02): ten "set vsync" mailbox calls back
     * to back, each timed on the generic timer. If the firmware blocks until
     * the vertical blank, the deltas are the display period (20,000 us at
     * 50 Hz) with the first one shorter; if it returns at once, they are a
     * few tens of microseconds; if it refuses, the response word says so.
     * Printed once, before the machine starts; nothing acts on the result.
     */
    {
        uint32_t resp = 0u, val = 0u; uint64_t t0, t1, freq; unsigned n;
        __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq)); if (freq == 0u) freq = 1u;
        uart0_puts("[R0510B probe] set_vsync x10:");
        for (n = 0; n < 10u; n++) {
            __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t0));
            resp = am_fb_rpi4_set_vsync_once(&val);
            __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t1));
            uart0_puts(" "); put_dec((uint64_t)(((t1 - t0) * 1000000u) / freq)); /* generic timer -> us */
        }
        uart0_puts(" us; last resp=0x"); put_hex32(resp); uart0_puts(" val=0x"); put_hex32(val); uart0_puts("\n");
    }
#endif
#endif /* AMINDS_BRINGUP_STAGES */
#ifdef AM_CORES_FLIP_CAL
    /* R0546 (ADR-0084 D9, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; SPEC 9.2): THE CALIBRATION
     * IMAGE - the framebuffer is up (the 3,072-row request), the descriptor was filled before the release; the program never returns, and no
     * stage after it runs in this image (it has no Kickstart ROM and no machine run) */
    flip_cal_run(&g_fb);
#endif

#ifndef AM_ENGINE_PROFILE
    /* (skipped in the build-rpi4-pmu research image: measured twice already,
     * and the PMU runs carry their own ratio/MHz controls - ~5 min saved) */
    /* ---------------------------------------------------------------
     * R-PO MEASUREMENT STAGE - the Platform Output cost for RTF-3
     * (research/Platform_Output_Cost/design.md). Times the BUSY guest three
     * ways with the frozen R0375 method: no sinks (must reproduce ~130 =
     * R0435's 1.30x baseline), + the framebuffer sink, + the audio sink.
     * The +fb+audio ratio is the number RTF-3 closure reads: >= 125 (1.25x)
     * closes RTF-3, < 125 suspends it and opens E1's evaluation (Francesco's
     * condition). ADR-0046 R3: the framebuffer and audio costs measured
     * together. Each run re-inits the machine, so the three are independent
     * and like-for-like (same 134,782,603-CCK budget). This is the
     * measurement RUN Francesco captures; the numbers are the deliverable.
     */
#ifndef AM_ENGINE_PROFILE
#ifdef AMINDS_BRINGUP_STAGES   /* R0497: the scale and the music are bring-up stages too */
    /* ---------------------------------------------------------------
     * R0447 LISTEN - by Francesco's instruction (2026-09-09) as early as it
     * runs: right after the bring-up stages (the very-first position hung on
     * boot 5 before the run began; cause not yet located - the progress
     * prints below are the instrument), before every measurement stage. The
     * C-major scale on AUD0, paced to real time by the governor through the
     * R0447 path (tap -> ring -> resampling drain -> PWM), 10 s of Amiga
     * time, before any measurement stage. The ear is acceptance criterion 3.
     * --------------------------------------------------------------- */
    /* R0447 boot 10. Boot 9's verdict: C (HAL synth) and A (paced, no
     * flip) clean, B (paced, with the flip) crackles in the first notes of
     * each scale. The flip is one mailbox round-trip during which the core
     * spins and the 8-pair FIFO (144 us) runs dry *[R0454: the FIFO is 64
     * words = 32 pairs, about 577 us - ADR-0056 R-AD3]*. This boot measures the
     * gap (fifo_empty_drains, max_drain_gap, GAPO after a 1 s warm-up) and
     * tries the cure first: F = the flip with the audio drain installed as
     * the mailbox wait hook; B = boot 9's flip as the control. The scale
     * first, per Francesco's instruction. */
    /* The shipped form (boot 10 F): ONE paced scale, the flip with the
     * drain in the mailbox wait, the starvation counters printed. This is
     * the standing audio VERIFY of every image (Francesco: the diatonic
     * scale is the first test), not a diagnostic. */
    uart0_puts("\n=== Aminds R0447 LISTEN - C-major scale, paced, with the flip ===\n");
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0) {
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        print_audio_delivery("[R0454 scale]");
        {
            unsigned r_scale;
            uint32_t flags;
            uint64_t freq;
            __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
            uart0_puts("[R0447 LISTEN] LISTEN NOW (10 s)\n");
            am_audio_rpi4_reset_counters(&g_audio);
            g_gapo_armed = 0;
            (void)am_audio_rpi4_pwm_flags_clear();
            gov_prime();
            r_scale = guest_play_scale(&g_machine, &g_audio_sink, audio_drain_cb, &g_audio,
                                       gov_field_paced,
                                       &g_machine, (uint64_t)AM_TIMING_CCK_HZ_PAL * 10u);
            flags = am_audio_rpi4_pwm_flags_clear();
            uart0_puts("[R0447 LISTEN] ");
            uart0_puts("fifo_empty_drains=");
            put_dec((uint64_t)g_audio.fifo_empty_drains);
            uart0_puts(" max_drain_gap_us=");
            put_dec((g_audio.max_drain_gap * 1000000u) / freq);
            uart0_puts(" ");
            uart0_puts("paced ratio=");
            put_dec((uint64_t)r_scale);
            uart0_puts(" ring_dropped=");
            put_dec((uint64_t)g_audio.dropped);
            uart0_puts(" produced=");
            put_dec((uint64_t)g_audio.produced);
            uart0_puts(" drained=");
            put_dec((uint64_t)g_audio.drained);
            /* R0454: the ring alone, read after the prints (the register's
             * method bias); D8's final_fill below is the whole queue at the
             * run's end. */
            uart0_puts(" ring_fill_after_prints=");
            put_dec((uint64_t)am_audio_rpi4_ring_fill(&g_audio));
            uart0_puts(" underruns=");
            put_dec((uint64_t)g_audio.underruns);
            uart0_puts(" rs_step=");
            put_dec((uint64_t)g_audio.rs_step);
            uart0_puts(" half_pairs=");
            put_dec((uint64_t)g_audio.half_pairs);
            uart0_puts(" PWM_STA(after)=0x");
            put_hex32(flags);
            uart0_puts(" [GAPO cleared 1 s in; bit4 GAPO1 bit5 GAPO2 bit2 WERR bit3 RERR bit8 BERR]\n");
            print_d8_line("[R0454 scale]");
            /* R0454 (ADR-0056 D8.10): R-AD3's VERIFY at this stage's end -
             * the FIFO's FULL1 -> EMPT1 time. The stream stops here; the
             * next stage re-initialises the device. */
            {
                int method = am_audio_rpi4_fifo_depth_probe(&g_audio);

                uart0_puts("[R0454 D8.10] R-AD3 FIFO depth: FULL1->EMPT1 = ");
                put_dec((g_audio.fifo_probe_ticks * 1000000u) / freq);
                uart0_puts(" us, method=");
                uart0_puts(method == 1 ? "dma (ENAB=0 with the FIFO full)"
                         : (method == 2 ? "cpu-fill (FULL1 never seen under the DMA)"
                                        : "NOT MEASURED"));
                uart0_puts(" - expect ~577 us for 64 words (~144 us for 16)\n");
            }
        }
        print_health("after the scale");
    } else {
        uart0_puts("[R0447 LISTEN] fb/audio init failed - no scale.\n");
    }

    /* ---------------------------------------------------------------
     * R0459 MUSIC - by Francesco's instruction (2026-09-11): after the
     * scale, 30 s of music "in stereo with every voice Paula has". Wagner's
     * "Walkurenritt" (public domain), the project's own four-voice
     * reduction (tests/execution/valkyries.c): the theme on AUD0 and the
     * whirl on AUD3 (LEFT), the theme an octave down on AUD1 and the bass
     * on AUD2 (RIGHT). Paced to real time by the governor, through the
     * same delivery path as the scale; the guest times itself by the beam
     * and ends at 30.0 s of Amiga time. The ear is the acceptance: the
     * melody recognisable, in tune, in time, both sides sounding, clean.
     * --------------------------------------------------------------- */
#ifndef AMINDS_NO_MUSIC   /* R0460 candidate C5: the perturbation probe builds without it */
    uart0_puts("\n=== Aminds R0459 MUSIC - Wagner, Ride of the Valkyries (4 voices, stereo, 30 s) ===\n");
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0) {
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        {
            unsigned r_music;
            uint32_t flags;
            uint64_t freq;
            __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
            uart0_puts("[R0459 MUSIC] LISTEN NOW (30 s): theme LEFT and RIGHT (octave down), whirl LEFT, bass RIGHT\n");
            am_audio_rpi4_reset_counters(&g_audio);
            g_gapo_armed = 0;
            (void)am_audio_rpi4_pwm_flags_clear();
            gov_prime();
            r_music = guest_play_music(&g_machine, &g_audio_sink, audio_drain_cb, &g_audio,
                                       gov_field_paced,
                                       &g_machine, (uint64_t)AM_TIMING_CCK_HZ_PAL * 32u);
            flags = am_audio_rpi4_pwm_flags_clear();
            uart0_puts("[R0459 MUSIC] ");
            uart0_puts("fifo_empty_drains=");
            put_dec((uint64_t)g_audio.fifo_empty_drains);
            uart0_puts(" max_drain_gap_us=");
            put_dec((g_audio.max_drain_gap * 1000000u) / freq);
            uart0_puts(" paced ratio=");
            put_dec((uint64_t)r_music);
            uart0_puts(" ring_dropped=");
            put_dec((uint64_t)g_audio.dropped);
            uart0_puts(" produced=");
            put_dec((uint64_t)g_audio.produced);
            uart0_puts(" drained=");
            put_dec((uint64_t)g_audio.drained);
            uart0_puts(" underruns=");
            put_dec((uint64_t)g_audio.underruns);
            uart0_puts(" rs_step=");
            put_dec((uint64_t)g_audio.rs_step);
            uart0_puts(" PWM_STA(after)=0x");
            put_hex32(flags);
            uart0_puts("\n");
            /* R0454 (ADR-0056 A3.5, the review's C-6): these are the first
             * images to run the music stage on the DMA path, and a
             * fallback is STICKY for the rest of the boot (D7). Without
             * its own delivery line, a fallback that happened HERE would
             * first appear on R-PO's or Kickstart's line and be attributed
             * to the wrong stage. The stage's D8 counters are reported,
             * not binding: it is a listening object. */
            print_d8_line("[R0454 music]");
        }
        print_health("after the music");
    } else {
        uart0_puts("[R0459 MUSIC] fb/audio init failed - no music.\n");
    }
#endif /* !AMINDS_NO_MUSIC */
#endif /* R0497: AMINDS_BRINGUP_STAGES (the scale and the music) */
#endif /* !AM_ENGINE_PROFILE */

#ifdef AMINDS_KICKSTART
    /* ---------------------------------------------------------------
     * R0449 - THE KICKSTART STAGE, for ever (release document scope item
     * 3). Only in the image configured with AMINDS_KICKSTART_ROM: the
     * bring-up stages and the R0447 scale above run first (the scale is the
     * standing first test), then Kickstart 1.3 rev 34.5 from reset, paced
     * by the governor, drawing through the framebuffer sink and feeding the
     * audio sink, until power-off. The R-PO measurement stages below are
     * compiled out of this image (they are in every other one), and nothing
     * after this stage runs in it: guest_run_kickstart returns only on a
     * failure, and kernel_main then returns into boot.S's wfe loop.
     * --------------------------------------------------------------- */
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0) {
        int ks;

        /* R0592 (ADR-0097 D5, KS-6.1): the card's first stop and the ROM step, in EVERY image, before the composition. A refusal ends the block
         * here (KS-8.6): nothing after it runs - not the drives.txt read, not the sinks, not the stage. kernel_main returns to boot.S's wfe loop. */
        if (!ks_rom_step(ks_card_stop())) {
            return;
        }
#ifdef AM_EXT_DRIVES
        ks_xd_boot_stop();                    /* R0571 (ADR-0092 D3.1; spec 3.1): the drives.txt read, AFTER the ROM step (KS-6.1 step 4, KS-8.7) */
#endif
        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        guest_set_present_log(&g_pres_log);   /* R0528 (ADR-0072 D1): the machine gets it after the sinks attach */
        /* R0532 (ADR-0072 A1.D3): the copy range fb_on_line reads, from the constants it reads */
        /* R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D8, ADR-0072 A1.D3 annotated; spec VA-4.1, VA-4.4):
         * the sink reads periods [first, 908) of rows 44..299 (the head) and [0, tail) of rows 45..300 (the tail), so the declared copy range is ONE
         * contiguous range a row, (0, 908) over the 257 lines 44..300 on the WIDE and MID rungs, (258, 640) over 256 lines on STD. (R0550's
         * "the rectangle's end exceeds the log slot by 2 periods: the copy range is clipped" is deleted: the range is the whole line.) */
        _Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD < AM_CHIPSET_DEN_LINE_PERIODS,
                       "the WIDE rectangle must start inside the log slot's colour[912]");
        _Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS > AM_FB_RPI4_LINE_PERIODS
                       && AM_FB_RPI4_BLANK_START_PERIOD - AM_FB_RPI4_LINE_PERIODS < AM_FB_RPI4_PRES_FIRST_PERIOD
                       && AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS > AM_FB_RPI4_LINE_PERIODS,
                       "the WIDE and MID write ends exceed the line by their tails, which lie before the rectangle's first period in the next row");
        _Static_assert(AM_FB_RPI4_LINE_PERIODS <= AM_CHIPSET_DEN_LINE_PERIODS,
                       "the copy range (0, LINE_PERIODS) fits the log slot (ADR-0072 A1: first + periods <= the slot)");
        /* R0581 (ADR-0058 A6.D8; spec FH-4.1, FH-4.3): per frame - the 512 frames' window and the tail's line 300, and the tall frame's lines 29..312,
         * must fit the model's long field (no vpos 313 exists) */
        _Static_assert(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES + 1u <= AM_FB_RPI4_FIELD_LINES_LONG,
                       "the window and the tail's line 300 must fit the field");
        _Static_assert(AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES <= AM_FB_RPI4_FIELD_LINES_LONG,
                       "the tall frame's lines must fit the field");
        /* R0550 (spec 1.4), R0579 (spec VA-6.1): which rectangle this image presents and the grant's width and pitch, one line, from the fields init recorded - after am_fb_rpi4_init, so a fallback is already decided */
        am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32);
#ifdef AMINDS_DISK_MENU
        am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink);   /* R0564 (spec revision 3, 6.4): after the grant (`fits`) and the sink */
#endif
#ifndef AM_CORES_FRAME_HASH   /* R0542 (ADR-0081 D8.3, R-BF-WINDOW): the hash-cores images (H, W) declare no window - the exporter hashes whole rows */
        /* R0581 (ADR-0058 A6.D8, ADR-0072 A1.D3 annotated; spec FH-4.1): (29, 284, 0, 908) on the tall frame, (44, 257, 0, 908) on WIDE and MID, (44, 256, 258, 640) on STD */
        guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb),
                                 am_fb_rpi4_copy_first(&g_fb), am_fb_rpi4_copy_periods(&g_fb));
#endif
        ks = guest_run_kickstart(&g_machine, &g_fb_sink, &g_audio_sink,
                                 ks_drain, &g_audio,
                                 ks_on_start, ks_field, ks_boundary, ks_on_status,
                                 &g_machine);
#ifdef AM_CORES_FLIP
        fc_stop();          /* R0546 (ADR-0084 D15.2): after the stage's own cores stop, outside any line; bounded at 100 ms */
#endif
        uart0_puts("\n*** R0449: the Kickstart stage STOPPED (code ");
        put_dec((uint64_t)(unsigned)ks);
        uart0_puts(") - send the whole capture, do not interpret it. Halting. ***\n");
    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */
    } else {
        uart0_puts("[R0449] fb/audio init failed - no Kickstart stage. Halting.\n");
    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */
    }
    return;
#else
    uart0_puts("\n=== Aminds R-PO - Platform Output cost (RTF-3) ===\n");
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0) {
        unsigned r_hook;
        unsigned r_fb;
        unsigned r_all;

        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        print_audio_delivery("[R0454 R-PO]");

        /* Print the granted framebuffer base+pitch: if the fill cost is
         * anomalously high, the first question is whether this base maps
         * cached (first 3 GB = Normal WB) or lands in an uncached/device
         * region — the cache attribute decides whether ~70 ns/pixel is real. */
        uart0_puts("[R-PO] fb base=0x");
        put_hex64((uint64_t)(uintptr_t)g_fb.base);
        uart0_puts(" pitch=");
        put_dec((uint64_t)g_fb.pitch);
        uart0_puts(" ");
        put_dec((uint64_t)g_fb.width);
        uart0_putc('x');
        put_dec((uint64_t)g_fb.height);
        uart0_puts("\n");

        {
            /* THERMAL CONTROL. The A72 throttles under sustained load, so
             * back-to-back runs decay from heat, not only from the sink.
             * Interleave a `none` control BEFORE each config so each cost is
             * (config - its preceding none) at nearly the same temperature;
             * the four `none` values also trace the thermal decay directly. */
            am_display_sink_t null_sink;
            unsigned n0, n1, n2, n3;

            null_sink.on_line = nullfill_on_line;
            null_sink.on_frame = nullfill_on_frame;
            null_sink.ctx = (void *)0;

            print_health("before n0 (cold)");
            n0 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            print_health("after n0");
            r_hook = guest_measure_busy(&g_machine, &null_sink, NULL, NULL, NULL);
            print_health("after +hook");
            n1 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            r_fb = guest_measure_busy(&g_machine, &g_fb_sink, NULL, NULL, NULL);
            n2 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            r_all = guest_measure_busy(&g_machine, &g_fb_sink, &g_audio_sink,
                                       audio_drain_cb, &g_audio);
            n3 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);

            {
                am_display_sink_t eff_sink;
                unsigned r_fbeff;
                unsigned r_fbeff_aud;
                unsigned n4;

                eff_sink.on_line = efficient_on_line;
                eff_sink.on_frame = nullfill_on_frame;
                eff_sink.ctx = (void *)&g_fb;
                r_fbeff = guest_measure_busy(&g_machine, &eff_sink,
                                             NULL, NULL, NULL);
                r_fbeff_aud = guest_measure_busy(&g_machine, &eff_sink,
                                                 &g_audio_sink,
                                                 audio_drain_cb, &g_audio);
                n4 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
                uart0_puts("[R-PO] EFFICIENT (inline) fill: +fbeff=");
                put_dec((uint64_t)r_fbeff);
                uart0_puts("  +fbeff+audio=");
                put_dec((uint64_t)r_fbeff_aud);
                uart0_puts(" (vs none ");
                put_dec((uint64_t)n4);
                uart0_puts(")\n");

                {
                    /* R0442 (ADR-0050 D4): the colour-LUT path, SAME store
                     * discipline as +fbeff, table lookup vs arithmetic the
                     * only difference. +lut vs +fbeff isolates the lever. */
                    am_display_sink_t lut_sink;
                    unsigned r_lut;
                    unsigned r_lut_aud;
                    unsigned n5;

                    fill_rpo_lut();
                    lut_sink.on_line = lut_on_line;
                    lut_sink.on_frame = nullfill_on_frame;
                    lut_sink.ctx = (void *)&g_fb;
                    r_lut = guest_measure_busy(&g_machine, &lut_sink,
                                               NULL, NULL, NULL);
                    r_lut_aud = guest_measure_busy(&g_machine, &lut_sink,
                                                   &g_audio_sink,
                                                   audio_drain_cb, &g_audio);
                    n5 = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
                    uart0_puts("[R-PO] R0442 colour LUT: +lut=");
                    put_dec((uint64_t)r_lut);
                    uart0_puts("  +lut+audio=");
                    put_dec((uint64_t)r_lut_aud);
                    uart0_puts(" (vs none ");
                    put_dec((uint64_t)n5);
                    uart0_puts(", vs +fbeff ");
                    put_dec((uint64_t)r_fbeff);
                    uart0_puts(")\n        VALIDITY (D4): none flat within +/-1 AND"
                               " throttled=0x0 throughout (else void).\n"
                               "        SHIP (D3): +lut >= +fbeff (not a"
                               " regression) AND bands coherent.\n"
                               "        RTF-3 (D5): +lut+audio >=125 CLOSES;"
                               " 124-125 Francesco's margin; <124 opens"
                               " dirty-line skipping.\n");
                }
            }
            print_health("after n3 (end)");

            uart0_puts("[R-PO] thermal control - none x4 (run order): ");
            put_dec((uint64_t)n0);
            uart0_putc(' ');
            put_dec((uint64_t)n1);
            uart0_putc(' ');
            put_dec((uint64_t)n2);
            uart0_putc(' ');
            put_dec((uint64_t)n3);
            uart0_puts("\n        if these DECAY, the drops are heat, not the sink;\n"
                       "        if FLAT (~125), the sink costs below are real.\n");
            uart0_puts("[R-PO] config vs its PRECEDING none (thermal-matched):\n");
            uart0_puts("        +hook(no copy)=");
            put_dec((uint64_t)r_hook);
            uart0_puts(" (vs none ");
            put_dec((uint64_t)n0);
            uart0_puts(")   +fb=");
            put_dec((uint64_t)r_fb);
            uart0_puts(" (vs none ");
            put_dec((uint64_t)n1);
            uart0_puts(")   +fb+audio=");
            put_dec((uint64_t)r_all);
            uart0_puts(" (vs none ");
            put_dec((uint64_t)n2);
            uart0_puts(")\n        RTF-3 reads +fb+audio vs its none: the DELTA is the\n"
                       "        Platform Output cost; the ABSOLUTE closes(>=125)/suspends.\n");
        }
    } else {
        uart0_puts("[R-PO] device init failed - cannot measure (send the capture)\n");
    }

    /* ---------------------------------------------------------------
     * R-PO +pacing STAGE - the Real-Time Governor's capacity metric
     * (ADR-0052 D5, spec 4). THE COHERENT ACCEPTANCE: a running paced
     * machine reads ~1.0x by design (success, not failure), so the number
     * that decides RTF-3 is the residual CAPACITY - the busy guest run with
     * the FULL governor code path active (deadline arithmetic + the
     * zero-copy flip round-trip + the elastic controller, per field) but
     * EVERY real-time-sync idle EXCLUDED (no throttle-wait, no vblank-align,
     * ring in drop-on-overrun, N1). Pre-declared reading:
     *   capacity >= 1.15x (>=115)  <=>  governor overhead <= 0.03x (<=3)
     * ships and CLOSES RTF-3; below that -> NOT shipped, optimize the
     * governor first. Baseline busy+output = 1.18x is pinned (R0442 Boot 1);
     * this stage also RE-MEASURES busy+output in-session so the overhead
     * subtraction is like-for-like on this boot's temperature.
     *
     * These are the numbers Francesco captures on the board; the build only
     * proves the code path compiles and runs. The bring-up VERIFY items D4
     * (a: flip pages scan-out / 2x granted; b: vblank vs field-boundary
     * flip; c: paced rate holds real time; d: elastic underruns=0 over
     * minutes) remain the target session's.
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R-PO +pacing - Real-Time Governor capacity (ADR-0052 D5) ===\n");
    if (am_fb_rpi4_init(&g_fb) == 0 && am_audio_rpi4_init(&g_audio, g_dma_mask) == 0) {
        unsigned r_busyout;
        unsigned r_capacity;
        unsigned r_paced;

        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        print_audio_delivery("[R0454 R-PO+pacing]");

        /* D4(a): did the firmware grant a real 2x back buffer, or are we in
         * the single-buffer fallback (flip a no-op, capacity single-buffered)? */
        uart0_puts("[R-PO+pacing] fb ");
        put_dec((uint64_t)g_fb.width);
        uart0_putc('x');
        put_dec((uint64_t)g_fb.height);
        uart0_puts(" virt_h=");
        put_dec((uint64_t)g_fb.virt_height);
        uart0_puts(" double_buffered=");
        put_dec((uint64_t)(unsigned)g_fb.double_buffered);
        uart0_puts("\n");
        if (!g_fb.double_buffered) {
            uart0_puts("        SINGLE-BUFFER FALLBACK (D2 alt B): firmware refused a 2x\n"
                       "        virtual height; the flip is a no-op and the capacity below\n"
                       "        is single-buffered. Recorded, not silent.\n");
        }

        /* busy+output on the SHIPPED colour-LUT sink + audio: the baseline
         * the governor overhead subtracts from (same sink the pacing run
         * draws through, so the subtraction isolates the governor).
         * R0462 (ADR-0061 D4.6): this is the RTF-3 reading, and it is taken
         * with the drive tick live AND a diskette in DF0 - g_rpo_disk_pending
         * arms the one insert call for the run that is about to compose the
         * machine (see rpo_disk_drain_cb above for why it cannot be done
         * here). Each of the stage's three runs arms it again, because each
         * re-composes the machine and therefore empties the drive. */
        g_rpo_disk_pending = 1;
        r_busyout = guest_measure_busy(&g_machine, &g_fb_sink, &g_audio_sink,
                                       rpo_disk_drain_cb, &g_audio);

        /* D5 CAPACITY: governor code path active, throttle + all sync-waits
         * EXCLUDED, ring drop-on-overrun (N1). */
        am_audio_rpi4_set_measurement_mode(&g_audio, 1);
        gov_prime();
        g_rpo_disk_pending = 1;
        r_capacity = guest_measure_pacing(&g_machine, &g_fb_sink, &g_audio_sink,
                                          rpo_disk_drain_cb, &g_audio,
                                          gov_field_measure, &g_machine);
        am_audio_rpi4_set_measurement_mode(&g_audio, 0);

        /* D4(c) paced field-rate check: the governor THROTTLE ON. If pacing
         * holds real Amiga time this reads ~1.00x (100). R0447: counters
         * zeroed here so the figures printed below are the PACED run's own.
         * R0456 (ADR-0052 Amendment A1.3, N-6): g_gapo_armed is cleared
         * here too - after the LISTEN scale it stays SET (armed once, 1 s
         * in), so without this the paced run's gov_arm_instrument does
         * nothing and the counters below would be the scale's, not this
         * run's own. */
        am_audio_rpi4_reset_counters(&g_audio);
        /* R0454 (ADR-0056 D8): the prime re-armed for this reading stage -
         * the window opens 1 s of Amiga time into the paced run (the same
         * gap R0456's N-6 names). */
        g_gapo_armed = 0;
        gov_prime();
        g_rpo_disk_pending = 1;
        r_paced = guest_measure_pacing(&g_machine, &g_fb_sink, &g_audio_sink,
                                       rpo_disk_drain_cb, &g_audio,
                                       gov_field_paced, &g_machine);

        uart0_puts("[R-PO+pacing] busy+output=");
        put_dec((uint64_t)r_busyout);
        uart0_puts("  +pacing(capacity)=");
        put_dec((uint64_t)r_capacity);
        uart0_puts("  paced(throttle ON)=");
        put_dec((uint64_t)r_paced);
        /* A1.3: the audio reading on a drawing stage - fifo_empty_drains=0
         * and max_drain_gap_us<144 is the "designed to hold" rule read, not
         * assumed (g_gov.freq is CNTFRQ_EL0, just re-read by the gov_prime
         * above). */
        uart0_puts("  fifo_empty_drains=");
        put_dec((uint64_t)g_audio.fifo_empty_drains);
        uart0_puts(" max_drain_gap_us=");
        put_dec((g_audio.max_drain_gap * 1000000u) / g_gov.freq);
        uart0_puts("\n        governor overhead = (busy+output) - capacity = ");
        if (r_busyout >= r_capacity) {
            unsigned oh = r_busyout - r_capacity;
            put_dec((uint64_t)(oh / 100u));
            uart0_putc('.');
            put_dec((uint64_t)((oh / 10u) % 10u));
            put_dec((uint64_t)(oh % 10u));
            uart0_puts("x\n");
        } else {
            uart0_puts("0.00x (capacity >= busy+output: governor cost below the noise)\n");
        }
        /* D4(d): the elastic controller's activity and where the ring
         * settled - the input to tuning TARGET_FILL/gain on the board. */
        uart0_puts("        elastic (PACED run only, R0447): drops=");
        put_dec((uint64_t)g_audio.elastic_drops);
        uart0_puts(" dups=");
        put_dec((uint64_t)g_audio.elastic_dups);
        uart0_puts(" ring_dropped=");
        put_dec((uint64_t)g_audio.dropped);
        uart0_puts(" produced=");
        put_dec((uint64_t)g_audio.produced);
        uart0_puts(" drained=");
        put_dec((uint64_t)g_audio.drained);
        /* R0454: the ring alone, after the prints; D8's final_fill (the
         * whole queue at the run's end, target 2,304) is on the D8 line. */
        uart0_puts(" ring_fill_after_prints=");
        put_dec((uint64_t)am_audio_rpi4_ring_fill(&g_audio));
        uart0_puts(" underruns=");
        put_dec((uint64_t)g_audio.underruns);
        uart0_puts(" rs_step=");
        put_dec((uint64_t)g_audio.rs_step);
        uart0_puts("/65536");
        uart0_puts("\n        R0447 READ: ring_dropped ~0 and final_fill near 2048 = the PWM rate matches the tap;"
                   "\n        drops/dups small and steady = the elastic residual (+0.038 % -> ~21 dups/s expected).");
        uart0_puts("\n        flip readback: resp=0x");
        put_hex32(g_fb.flip_resp);
        uart0_puts(" yoff=");
        put_dec((uint64_t)g_fb.flip_yoff);
        uart0_puts("\n        PRE-DECLARED (A1.3, Francesco 2026-09-11): capacity >=115\n"
                   "        (1.15x) BINDING; overhead reported, not binding.\n"
                   "        -> SHIP + RTF-3 CLOSES if capacity >=115; below -> ships the\n"
                   "        clear only (A1.7-2), optimize the governor next release.\n"
                   "        paced(throttle ON) ~100 (1.00x) proves pacing holds real time (D4c).\n");
        print_d8_line("[R0454 R-PO+pacing]");
    } else {
        uart0_puts("[R-PO+pacing] device init failed - cannot measure (send the capture)\n");
    }
#endif /* AMINDS_KICKSTART */
#endif /* !AM_ENGINE_PROFILE */

#ifdef AM_ENGINE_PROFILE
    /* ---------------------------------------------------------------
     * R-PMU - THE PER-ENGINE, PER-CLASS CYCLE PROFILE OF am_chipset_tick
     * (research; research/Platform_Output_Cost/pmu_profile.md). E1's
     * evaluation was OPENED on 2026-09-06 by RTF-3's pre-declared
     * re-measure rule (busy+output 1.16x < 1.25x with the shippable
     * fill); E1's own rule quantifies its ADR from a per-engine profile
     * measured on the target, never from projection. Session 1 gave each
     * engine's TOTAL cost (Denise ~42% of the busy run); this session 2
     * adds the CLASS of every call - computed at the call site from the
     * machine state before the call, outside the measured interval - so
     * one boot yields both the idle FRACTIONS (calls per class) and the
     * per-class COSTS, and E1's recovery bound is a number, not a guess.
     * It exists only in the build-rpi4-pmu research image and neither
     * widens nor decides E1.
     *
     * METHOD. Ten busy-guest runs under the frozen R0375 method, ONE
     * engine wrapped per run. Run 0 wraps an EMPTY interval ('cal') = the
     * instrument's fixed per-call overhead (9.000 cycles on the A72 in
     * session 1), subtracted from every class. Every wrapped site runs
     * once per colour clock, so cycles/call IS cycles/CCK. 'contrib' is
     * the class's net cycles over the run's total PMCCNTR cycles. The
     * E1 bound sums the STRICTLY IDLE classes (the engine has nothing to
     * do: Denise vertical-closed, audio all-quiet, fetch idle or
     * gate-open-outside-DDF, Copper DMA-off or WAIT-not-met, CIA non-E);
     * Denise's BORDER is listed apart - it is not idle (every period still
     * emits the border colour) but a run of identical units is batchable.
     */
    uart0_puts("\n=== Aminds R-PMU/3 - per-slot per-class cycle profile: the"
               " unprofiled 40% + the nine engines ===\n");
    uart0_puts("[PMU] enabling the A72 cycle counter"
               " (PMCCFILTR/PMCNTENSET/PMCR.E|C|LC)...\n");
    if (am_pmu_rpi4_enable()) {
        static const char *const k_names[AM_ENGINE_PROF_COUNT] = {
            "cal", "cia", "aud", "dsk", "ser", "bpl", "cop", "spr", "den", "blt",
            "cpu", "cck", "tim", "chip", "dncol"
        };
        /* Session 3 runs FIRST after cal, so a short session yields the
         * unprofiled-40% datum in five runs; the engines follow. */
        static const int k_order[AM_ENGINE_PROF_COUNT] = {
            AM_ENGINE_PROF_CAL, AM_ENGINE_PROF_CPU, AM_ENGINE_PROF_CCK,
            AM_ENGINE_PROF_TIM, AM_ENGINE_PROF_CHIP,
            AM_ENGINE_PROF_CIA, AM_ENGINE_PROF_AUD, AM_ENGINE_PROF_DSK,
            AM_ENGINE_PROF_SER, AM_ENGINE_PROF_BPL, AM_ENGINE_PROF_COP,
            AM_ENGINE_PROF_SPR, AM_ENGINE_PROF_DEN, AM_ENGINE_PROF_DENCOL,
            AM_ENGINE_PROF_BLT
        };
        /* 1 = the slot's calls are NOT one per colour clock (cpu: one per
         * instruction), so cyc/CCK and %ofCCK are not printed for it. */
        static const unsigned k_percall[AM_ENGINE_PROF_COUNT] = {
            0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u
        };
        static const char *const k_cls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES] = {
            { "all",     "-",           "-",       "-"     },   /* cal */
            { "noE",     "Etick",       "-",       "-"     },   /* cia */
            { "quiet",   "1ch",         "2ch",     "3-4ch" },   /* aud */
            { "all",     "-",           "-",       "-"     },   /* dsk */
            { "all",     "-",           "-",       "-"     },   /* ser */
            { "idle",    "open-outDDF", "inDDF",   "-"     },   /* bpl */
            { "dmaoff",  "wait",        "active",  "-"     },   /* cop */
            { "all",     "-",           "-",       "-"     },   /* spr */
            /* R0446 (ADR-0054 D6): class 3 is ONE CALL PER QUIET RUN, not per
             * colour clock, so its %ofCCK and net_cyc/CCK columns count RUNS -
             * the clock-coverage line printed below the table is the figure to
             * read. And the POPULATION of classes 0-2 changes: the quiet clocks
             * leave vclosed/border for class 3, so pre-R0446 captures are NOT
             * comparable with post-R0446 ones (a break in the series). */
            { "vclosed", "border",      "window",  "quiet/RUN" },   /* den */
            { "all",     "-",           "-",       "-"     },   /* blt */
            { "instr",   "-",           "-",       "-"     },   /* cpu: per instruction, incl. its bus CCKs */
            { "elapse",  "grant",       "debt",    "-"     },   /* cck: by call site */
            { "all",     "-",           "-",       "-"     },   /* tim */
            { "all",     "-",           "-",       "-"     },   /* chip: the whole tick */
            { "outwin",  "inwin",       "-",       "-"     }    /* dncol: den_collide alone (R0442) */
        };
        /* Bit c set = class c is STRICTLY IDLE for E1 (engine has nothing to do). */
        static const unsigned k_idle[AM_ENGINE_PROF_COUNT] = {
            0u, 0x1u, 0x1u, 0u, 0u, 0x3u, 0x3u, 0u, 0x1u, 0u,
            0u, 0u, 0u, 0u, 0u
        };
        uint64_t cyc[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
        uint64_t calls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
        uint64_t run_cyc[AM_ENGINE_PROF_COUNT];
        unsigned ratio[AM_ENGINE_PROF_COUNT];
        uint64_t cal_m;          /* instrument overhead, milli-cycles/call */
        uint64_t idle_pct_m = 0u;    /* E1 bound, strictly idle classes, milli-% */
        uint64_t border_pct_m = 0u;  /* Denise border, batchable, milli-%       */
        uint64_t total_cck = 0u;
        int id;
        unsigned c;

        /* R0446 (ADR-0054 D6): "Fourteen" was a pre-existing one-word text
         * defect - R0443 added the DENCOL slot and made AM_ENGINE_PROF_COUNT
         * fifteen without touching this sentence. Fixed in passing and named
         * in the ADR, with the enumeration completed to match (run 13 is
         * dncol, run 14 blt - k_order's own tail). */
        uart0_puts("[PMU] counter advancing: yes. Fifteen busy-guest runs, one"
                   " slot each;\n      run 0 ('cal') wraps an EMPTY interval = the"
                   " instrument's overhead;\n      runs 1-4 (cpu, cck, tim, chip)"
                   " = SESSION 3, the unprofiled 40%;\n      runs 5-14 = the ten"
                   " engine slots (session 2's classes, dncol included).\n"
                   "      A short session may stop after run 4: each run's own"
                   " line carries its data.\n");
        print_health("before PMU runs");
        for (int k = 0; k < (int)AM_ENGINE_PROF_COUNT; k++) {
            uint64_t c0;
            uint64_t c1;

            id = k_order[k];
            am_engine_prof_reset();
            am_engine_prof_active = id;
            c0 = am_pmu_rpi4_cycles();
            ratio[id] = guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL);
            c1 = am_pmu_rpi4_cycles();
            am_engine_prof_active = -1;
            run_cyc[id] = c1 - c0;
            uart0_puts("[PMU] ");
            uart0_puts(k_names[id]);
            uart0_puts(": run_cycles=");
            put_dec(run_cyc[id]);
            uart0_puts(" ratio=");
            put_dec((uint64_t)ratio[id]);
            /* MHz = run_cycles / wall_us, wall_ms = 3,800,000 / ratio
             * (R0375's 38 s of Amiga time; ratio is x100). */
            uart0_puts(" MHz~");
            put_dec(ratio[id] != 0u
                    ? ((run_cyc[id] / 1000000u) * (uint64_t)ratio[id]) / 3800u
                    : 0u);
            for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
                cyc[id][c] = am_engine_prof_cycles[id][c];
                calls[id][c] = am_engine_prof_calls[id][c];
                if (calls[id][c] != 0u) {
                    uart0_puts("\n        ");
                    uart0_puts(k_cls[id][c]);
                    uart0_puts(": calls=");
                    put_dec(calls[id][c]);
                    uart0_puts(" cycles=");
                    put_dec(cyc[id][c]);
                }
            }
            uart0_puts("\n");
        }
        print_health("after PMU runs");

        /* R0446 (ADR-0054 D6): total_cck comes from the CHIP slot, the one
         * slot that is still exactly ONE CALL PER COLOUR CLOCK. Under the
         * deferred Denise the DEN slot's calls are replayed clocks PLUS one
         * call per quiet run (class 3), so it no longer counts CCKs. */
        for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
            total_cck += calls[AM_ENGINE_PROF_CHIP][c];
        }
        cal_m = (calls[AM_ENGINE_PROF_CAL][0] != 0u)
                ? (cyc[AM_ENGINE_PROF_CAL][0] * 1000u) / calls[AM_ENGINE_PROF_CAL][0]
                : 0u;
        uart0_puts("[PMU] instrument overhead ('cal') = ");
        put_milli(cal_m);
        uart0_puts(" cycles/call, subtracted from each class below; CCK/run=");
        put_dec(total_cck);
        uart0_puts("\n[PMU] engine:class   %ofCCK   net_cyc/CCK   net_ns/CCK   contrib_%run\n");
        for (id = 1; id < (int)AM_ENGINE_PROF_COUNT; id++) {
            for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
                uint64_t raw_m;
                uint64_t net_m;
                uint64_t net_cycles;
                uint64_t frac_m;
                uint64_t pct_m;

                if (calls[id][c] == 0u) {
                    continue;
                }
                raw_m = (cyc[id][c] * 1000u) / calls[id][c];
                net_m = (raw_m > cal_m) ? raw_m - cal_m : 0u;
                net_cycles = (net_m * calls[id][c]) / 1000u;
                frac_m = (total_cck != 0u && k_percall[id] == 0u)
                         ? (calls[id][c] * 100000u) / total_cck : 0u;
                pct_m = (run_cyc[id] != 0u) ? (net_cycles * 100000u) / run_cyc[id] : 0u;
                if ((k_idle[id] >> c) & 1u) {
                    idle_pct_m += pct_m;
                }
                if (id == (int)AM_ENGINE_PROF_DEN && c == 1u) {
                    border_pct_m = pct_m;
                }
                uart0_puts("[PMU] ");
                uart0_puts(k_names[id]);
                uart0_putc(':');
                uart0_puts(k_cls[id][c]);
                uart0_puts("   ");
                if (k_percall[id] != 0u) {
                    uart0_puts("(per call: calls=");
                    put_dec(calls[id][c]);
                    uart0_puts(" net_cyc/call=");
                    put_milli(net_m);
                    uart0_puts(")   ");
                } else {
                    put_milli(frac_m);
                    uart0_puts("%   ");
                    put_milli(net_m);
                    uart0_puts("   ");
                    put_milli((net_m * 2u) / 3u);          /* /1.5 GHz -> milli-ns */
                    uart0_puts("   ");
                }
                put_milli(pct_m);
                uart0_puts("%");
                if ((k_idle[id] >> c) & 1u) {
                    uart0_puts("  [idle]");
                }
                uart0_puts("\n");
            }
        }
        /* R0446 (ADR-0054 D6): class 3's clock COVERAGE, printed beside the
         * table because the table's own columns count runs. Reset per run by
         * am_engine_prof_reset, so it is directly comparable with total_cck,
         * which is per run too. */
        uart0_puts("[PMU] den:quiet/RUN covers ");
        put_dec(am_engine_prof_quiet_clocks);
        uart0_puts(" colour clocks in THIS run (reset per run; its %ofCCK"
                   " column counts RUNS, not clocks; ADR-0054 D6)\n");
        uart0_puts("[PMU] E1 BOUND (strictly idle classes summed) = ");
        put_milli(idle_pct_m);
        uart0_puts("% of the run\n[PMU] + Denise border (batchable, not idle) = ");
        put_milli(border_pct_m);
        uart0_puts("%  -> together ");
        put_milli(idle_pct_m + border_pct_m);
        uart0_puts("%\n        NEEDED: >= 7.2% (1.16x -> 1.25x, no margin). contrib_%run"
                   " uses the\n        instrumented run as denominator (~6.5% larger"
                   " against the real run).\n");
    } else {
        uart0_puts("[PMU] counter NOT advancing - PMU inaccessible at EL1; no profile.\n"
                   "      (send the capture)\n");
    }
#endif /* AM_ENGINE_PROFILE */

    /* ---------------------------------------------------------------
     * R0422 (R-c) BRING-UP STAGE - the UART-ingest check, on the board.
     *
     * WHY IT IS HERE AND NOT IN A RELEASE OF ITS OWN. R0422's own
     * hand-off names exactly this: "the one thing that cannot be
     * host-tested is that the RPi4's UART0 physically receives the
     * bytes the RP2040 sends", and it points at kbd_input_bridge()'s
     * counters "for a standalone smoke test". This is that smoke test.
     * It is a VALIDATION HARNESS, not the machine wiring: binding the
     * keyboard into a RUNNING Amiga (the poll site, the event
     * boundary) is R-e and is deliberately NOT done here.
     *
     * WHAT IT DOES NOT PROVE, stated so nobody reads more into a green
     * run than it carries: the sinks below are this stage's own, not
     * kbd_input.c's. They do what that driver's sinks do - post each
     * event into a real am_kbd_model_t - but they also print, which is
     * the only reason they exist. The decoder underneath IS the shipped
     * one (src/hal/am_input_bridge.c), byte for byte.
     * --------------------------------------------------------------- */
    uart0_puts("\n=== Aminds R0422 - keyboard UART ingest, on this board ===\n");
    uart0_puts("Wire the RP2040's UART TX to GPIO15 (RXD0), 115200 8N1,\n");
    uart0_puts("grounds common. Every decoded packet prints below.\n");
    uart0_puts("Counters print every 5,000,000 polls whatever happens, so\n");
    uart0_puts("silence is distinguishable from a hung loop. They are RUNNING\n");
    uart0_puts("TOTALS since boot, not per-interval: what matters is whether a\n");
    uart0_puts("figure MOVES while you type, never the figure itself.\n\n");

    am_kbd_model_init(&g_kbd_model);
    am_input_bridge_init(&g_kbd_bridge, smoke_on_event, smoke_on_reset,
                         /* no pointing model: this is the R0422 bring-up
                          * stage, a validation harness and not the machine
                          * wiring (R0470's R-KB2). It keeps behaving exactly
                          * as it does today. */
                         (am_input_on_pointing_fn)0,
                         (am_input_on_host_fn)0,   /* R0564: no menu in the smoke stage */
                         (void *)0);
    kbd_ingest_loop();

    uart0_puts("\n[BOOT] done. Halting.\n");
    uart0_tx_flush();   /* R0483: nothing drains the ring after this point */
    (void)put_hex64;
}
