/*
 * flip_diag_watch.h - R0546 GATE 4 FINDING B1-HANG, OPTION A, the last diagnostic round: KERNEL D7 (Francesco, 2026-10-17: "a", the option put to
 * him as "un'ultima seduta di diagnosi, D6 e D7, insieme alla sonda e alla ricalibrazione"; core 3's use for D7's watchdog was disclosed to him as a
 * departure from ADR-0084 D1.1, "core 3 idle", for this diagnosis only). A DIAGNOSTIC kernel only, never a product: compiled only by
 * -DAMINDS_FLIP_DIAG=D7 (CMakeLists.txt, refusals (21)), which no shipped or other recipe sets; nothing is judged on it
 * (releases/R0546_Flip_Core/docs/gate4_diag3_kernels.md).
 *
 * D7 is D2 (cut on, phi 0, H_guard 12,000 us) with two additions that keep D2's .data/.bss layout byte for byte (the build proves it with nm):
 *   (1) BREADCRUMBS. Core 0 records events - (id << 32 | machine field, full 64-bit CNTPCT) - into a 64-entry ring, and the non-step events also
 *       into a last-of-kind table, in an AREA OUTSIDE .data/.bss at the fixed physical address FDW_BASE (16 MiB; the build checks that _stack_top,
 *       the end of everything the image places, lies below it; the MMU maps it as the rest of RAM, Normal write-back inner-shareable, mmu.c).
 *       The recorder is assembly (flip_diag_watch.c, in .text.boot) called by FDW_CRUMB / FDW_CRUMB_STEP below, one `bl` per site; it keeps
 *       every register but x16, x17 and x30, and writes nothing but the area and the 32 bytes it saves on core 0's stack.
 *   (2) THE WATCHDOG. Core 3 leaves smp_idle (smp_entry.S, under AM_CORES_FLIP_DIAG_WATCH only) for am_fdw_core3, on its own stack in the area's
 *       second page. It polls the crumb count every 10 ms; when the count has not moved for 500 ms it prints, polled, straight to the PL011, the
 *       last 64 crumbs, the last of each kind, the flip core's words and hex dumps of the neighbourhoods Addendum 2 names; once, then every 10 s
 *       while the count stays still. Core 3 writes nothing core 0, 1 or 2 reads (its stack page and the PL011's data register only).
 *
 * THE AREA (FDW_BASE .. FDW_BASE + 0x2000):
 *   page 0, core 0 writes, core 3 reads:
 *     0x000  magic (0 until fc_start arms the recorder; FDW_MAGIC after)        0x008  &g_machine.timing.frame (the recorder's field)
 *     0x010  &g_fc_active    0x018 &g_fb_mbox_closed  0x020 &g_fc_last_tail   0x028 &g_fc_stall_fields  0x030 &g_fc_fstall
 *     0x038  &g_fc_said_stall 0x040 &g_fb  0x048 sizeof g_fb  0x050 &g_flip_shared  0x058 sizeof g_flip_shared  0x060 offsetof(am_fb_rpi4_t, fc)
 *     0x068  CNTPCT at the arm
 *     0x080  the crumb count (the progress word core 3 polls), alone on its cache line
 *     0x100  the ring: 64 entries of 16 bytes {id << 32 | field, CNTPCT}, entry (count % 64)
 *     0x500  the last-of-kind table: 16 entries of 16 bytes, entry id (non-step events only)
 *   page 1 (0x1000-0x1FFF): core 3's stack; core 0 never touches it.
 *
 * KERNELS D10 AND D10R (Francesco, 2026-10-17: "R0546: D10."; releases/R0546_Flip_Core/docs/gate4_finding_b1_hang.md Addendum 4 D3;
 * docs/gate4_diag5_kernels.md) are D7 with AM_CORES_FLIP_DIAG_HOOK defined (D10 also AM_CORES_FLIP_DIAG_HOOKALL), D2's .data/.bss layout kept
 * (the build proves it with nm):
 *   (3) PC CRUMBS inside the wait hook's path: `bl am_fdw_pc` records { return address << 32 | field, CNTPCT } and `bl am_fdw_pcv` (the
 *       value in x15) records { (return address | 1 << 31) << 32 | the value's low 32 bits, CNTPCT }, ring only. The site is named by its
 *       address (the build lists every call site with its function); the "before" crumb of a register read sits immediately before the read,
 *       the "after" crumb carries the value read. D10R keeps only the crumbs around the DMA, PWM and UART register reads (FDW_RPC/FDW_RD32);
 *       D10 adds the others (FDW_HPC/FDW_HPCV: hal_wait_cb, the publication's clean with its line address at each hook call, the append,
 *       the cache cleans and barriers, the fallback path, the polled drain's entry and exit, kbd_input_poll, the register writes).
 *   (4) THE RING IS 128 ENTRIES (0x100-0x8FF) and the last-of-kind table moves to 0x900 (16 entries, D7's ids); core 0 writes at
 *       0x0C0-0x0E8 the addresses core 3 needs (g_clean_stride, g_fc_virt_req, g_wait_hook, g_wait_hook_ctx: am_fb_rpi4_fc_start; g_audio:
 *       kernel_main; the chain g_audio.dma held at fc_start).
 *   (5) THE TRIGGER IS THE MACHINE FIELD, not the crumb count (a loop that keeps calling the hook keeps recording): 500 ms without a field
 *       change -> a dump; the count is printed at its start and its end.
 *   (6) THE DUMP ADDS .data's neighbourhood, the hook words, g_chain, g_audio from its ring head on, the 17 control blocks, and then THE
 *       PROBES: core 3 prints a label, completes it with a dsb sy, then reads UART FR, PWM_STA, PWM_CTL, PWM_DMAC and the chain's channel's CS,
 *       CONBLK_AD, TXFR_LEN and DEBUG one at a time; a label left without a value names a register whose bus no longer answers.
 */
#ifndef AMINDS_HAL_RPI4_FLIP_DIAG_WATCH_H
#define AMINDS_HAL_RPI4_FLIP_DIAG_WATCH_H

#define FDW_BASE        0x01000000u      /* 16 MiB: above _stack_top (checked by the build), below the VideoCore's memory */
#define FDW_SIZE        0x2000u
#define FDW_MAGIC_OFF   0x000u
#define FDW_FRAMEP_OFF  0x008u
#define FDW_ACTIVE_OFF  0x010u
#define FDW_MBOXC_OFF   0x018u
#define FDW_LTAIL_OFF   0x020u
#define FDW_SFIELDS_OFF 0x028u
#define FDW_FSTALL_OFF  0x030u
#define FDW_SAIDST_OFF  0x038u
#define FDW_FB_OFF      0x040u
#define FDW_FBSZ_OFF    0x048u
#define FDW_SH_OFF      0x050u
#define FDW_SHSZ_OFF    0x058u
#define FDW_FCOFF_OFF   0x060u
#define FDW_ARMT_OFF    0x068u
#define FDW_COUNT_OFF   0x080u
#define FDW_RING_OFF    0x100u
#ifndef AM_CORES_FLIP_DIAG_HOOK
#define FDW_RING_N      64u
#define FDW_LAST_OFF    0x500u
#else
#define FDW_RING_N      128u             /* D10: 0x100-0x8FF */
#define FDW_LAST_OFF    0x900u           /* D10: 0x900-0x9FF */
#define FDW_STRIDEP_OFF 0x0C0u           /* D10: &g_clean_stride (am_fb_rpi4_fc_start) */
#define FDW_VIRTP_OFF   0x0C8u           /* D10: &g_fc_virt_req */
#define FDW_HOOKP_OFF   0x0D0u           /* D10: &g_wait_hook */
#define FDW_HOOKCP_OFF  0x0D8u           /* D10: &g_wait_hook_ctx */
#define FDW_AUDIO_OFF   0x0E0u           /* D10: &g_audio (kernel_main) */
#define FDW_CHAIN_OFF   0x0E8u           /* D10: g_audio.dma at fc_start (the chain, &g_chain; 0 if the polled drain was already in force) */
#endif
#define FDW_LAST_N      16u
#define FDW_STACK_TOP   0x2000u          /* core 3's sp: FDW_BASE + FDW_STACK_TOP, growing down into page 1 */
#define FDW_MAGIC       0x4644573741524D44ull   /* "FDW7ARMD" */

/* the event ids (1..15): the ring holds every event, the last-of-kind table every one but the two step events */
#define FDW_EV_FIELD     1u   /* ks_field's entry: the HAL's field hook, after the step that closed the field (core 0's field start) */
#define FDW_EV_MARK      2u   /* fb_on_frame at the field marker, before the call through the cut hook (inside the step's drain) */
#define FDW_EV_CUT_IN    3u   /* ks_cut entered (after its g_fc_active guard) */
#define FDW_EV_CUT_OUT   4u   /* ks_cut about to return (after set_field and fc0_cut) */
#define FDW_EV_GOV_IN    5u   /* gov_present_gated's cut branch entered */
#define FDW_EV_PUB_IN    6u   /* am_fb_rpi4_fc_publish_closing about to run */
#define FDW_EV_PUB_OUT   7u   /* it returned */
#define FDW_EV_GOV_OUT   8u   /* fc_field returned; the cut branch about to return */
#define FDW_EV_DRAIN_IN  9u   /* ks_drain entered (the HAL's drain: audio producer, input, UART) */
#define FDW_EV_DRAIN_OUT 10u  /* ks_drain about to return */
#define FDW_EV_STAT_IN   11u  /* ks_on_status entered (the status line) */
#define FDW_EV_STAT_OUT  12u  /* ks_on_status about to return */
#define FDW_EV_STEP_IN   13u  /* guest.c: before am_machine_step (ring only) */
#define FDW_EV_STEP_OUT  14u  /* guest.c: am_machine_step returned (ring only) */

#ifndef __ASSEMBLER__
#include <stdint.h>

/* one store into the area's page 0 (core 0 only: the descriptor's fill before the release, in kernel_main) */
#define FDW_W(off, v)   (*(volatile uint64_t *)(uintptr_t)(FDW_BASE + (off)) = (uint64_t)(v))

/* a crumb: ONE instruction at the call site, `bl am_fdw_crumb_<id>`; that entry puts the id in x16 and branches to the recorder, which keeps
 * every register but x16, x17 and x30 (it saves what else it uses on core 0's stack). One instruction, not `mov x16, #id; bl`: with the two-
 * instruction form the compiler's size estimate of main.c's callbacks moved LTO's partitioning, and with it fifteen small .bss objects
 * (g_sd_wait_hook behind the others, D5's first-build shift); with one instruction D7's data layout is D2's (docs/gate4_diag3_kernels.md). */
#define FDW_CRUMB(id)      __asm__ volatile("bl am_fdw_crumb_%c0" :: "i"(id) : "x16", "x17", "x30", "cc", "memory")
#define FDW_CRUMB_STEP(id) FDW_CRUMB(id)   /* ids 13 and 14: the entries branch to am_fdw_crumb_step (the ring only) */

#ifdef AM_CORES_FLIP_DIAG_HOOK
/* D10/D10R: the pc crumbs - ONE `bl` (FDW_PC) or a mov into x15 and one `bl` (FDW_PCV); the recorder keeps every register but x16, x17, x30 */
#define FDW_PC()   __asm__ volatile("bl am_fdw_pc" ::: "x16", "x17", "x30", "cc", "memory")
#define FDW_PCV(v) do { \
        register uint64_t fdw_v15_ __asm__("x15") = (uint64_t)(v); \
        __asm__ volatile("bl am_fdw_pcv" :: "r"(fdw_v15_) : "x16", "x17", "x30", "cc", "memory"); \
    } while (0)
/* a register read with its two crumbs: before it (its site's address) and after it (the value read) - D10 and D10R */
#define FDW_RPC()  FDW_PC()
#define FDW_RD32(a) __extension__({ \
        uintptr_t fdw_ra_ = (uintptr_t)(a); uint32_t fdw_rv_; \
        FDW_PC(); fdw_rv_ = *(volatile uint32_t *)fdw_ra_; FDW_PCV(fdw_rv_); fdw_rv_; })
#ifdef AM_CORES_FLIP_DIAG_HOOKALL
/* D10 only: the crumbs that are not around a register read */
#define FDW_HPC()   FDW_PC()
#define FDW_HPCV(v) FDW_PCV(v)
#else
#define FDW_HPC()   ((void)0)
#define FDW_HPCV(v) ((void)0)
#endif
#endif

void am_fdw_reset(void);   /* core 0, kernel_main, before the release: the area's page 0 zeroed (magic 0: the recorder off) */
void am_fdw_arm(void);     /* core 0, fc_start, once the flip core is started: CNTPCT at the arm, then the magic (the recorder on) */
#endif

#endif /* AMINDS_HAL_RPI4_FLIP_DIAG_WATCH_H */
