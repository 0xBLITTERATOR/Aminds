SPEC - R0568 *USB enumeration on core 3* (P3 of Native USB Input): Gate 1's technical specification
===================================================================================================

Status: revision 7, 2026-11-25, after S2b (FAIL (T4, T5) on the joystick's naming, docs/gate4/s2b_record.md), RATIFIED 2026-11-25 ("a: ratifico (Recommended)";
docs/gate4/ratifica_rev7.md; draft 5 at c32d4d3a); revision 7 = revision 6 plus specs/usb_host_rev7_delta.txt (R7.0-R7.7), applied here at
Gate 3 (2026-11-25) as dated notes where each item stands. It changes the reader read_s2.py and its self-test only; no device-side code.
Revision 6's status, as its history:
Status: revision 6, 2026-11-25, after S2 (FAIL (T3, T5), docs/gate4/s2_record.md) and ADR-0090 Amendment A2, RATIFIED by
Francesco 2026-11-25 ("a: ratifico (Recommended)"; draft 3 at e8ff0e39; his Q2 "a: no, niente richiesta in P3 (Recommended)", Q3 "c: T3 sempre sui
tre (Recommended)"; docs/gate4/risposte_s2.md); revision 6 = revision 5 plus specs/usb_host_rev6_delta.txt (A1-A24,
B5-B9), applied here at Gate 3 (2026-11-25) as dated notes where each item stands; A25 (E15a SET_PROTOCOL, N50, K101) NOT
applied, by his Q2 a. Revision 5's status, as its history:
Status: revision 5, 2026-11-24, after Gate 3 step 1 (docs/gate3/a1_impact.md) and ADR-0090 Amendment A1, RATIFIED by
Francesco 2026-11-24 ("a: ratifico (Recommended)"; draft 3 at 1aeed184, with the two dated changes after it: his N-9 "b: tollerare 14h
(Recommended)" and the N-9 change's check C-7 fix (a), C-8, with his "a: confermo le due letture (Recommended)");
revision 5 = revision 4 plus specs/usb_host_rev5_delta.txt (A0-A37), applied here at Gate 3 (2026-11-24). Revision 4 was
the text ratified with ADR-0090 on 2026-11-23 ("a: ratifico (Recommended)", 48c9159a); its history follows.
Revision 4's status, as its history:
  Status: revision 4, 2026-11-23, after Gate 2 attempt 3 (narrow; BLOCKED on B3-1, conditions C3-1..C3-6, notes N3-1..N3-6:
  docs/gate2/blind_review_3.md; every fix applied exactly as the review specifies it, docs/gate2/response_3.md). Revision 3
  followed attempt 2 (narrow; BLOCKED on B2-1 and B2-2, conditions C2-1..C2-7, notes
  N2-1..N2-8: docs/gate2/blind_review_2.md; every finding applied, docs/gate2/response_2.md). Revision 2 followed attempt
  1 (BLOCKED on B-1 (a)-(d), conditions C-1..C-15, notes N-1..N-13:
  docs/gate2/blind_review_1.md; every finding applied, docs/gate2/response_1.md). PROPOSED with ADR-0090 revision 3
  (docs/adr_0090_draft.md) and ADR-0088 Addendum A1 (docs/adr_0088_a1_draft.md). Input of the third narrow blind re-review (Opus)
  and, once he ratifies ADR-0090 and A1, of Gate 3 (Opus). Model in force for this Gate 1: Opus 5.5, a recorded deviation (rule 14; the policy says Sonnet at Gate 1).

Authority (Manifest §11.1): ADR-0090, once ratified, governs this spec; where they disagree the ADR wins and this file is
fixed. Citation forms are ADR-0090's ("G0 n.m", "E<n.m>", "X<n>"; "P2 SPEC <n>" = R0567's specs/usb_probe.md revision 4 on
branch r0567-gate0, EXCEPT in 6.1 B1-B4 and 7.1's boot rc lines, where it is revision 5 as merged to main (ADR-0089 A1; ADR-0090 A1.7 I-1); "89A1" = ADR-0089 Amendment A1; "A1.n" = ADR-0090 Amendment A1; xHCI = Intel 868295 rev 1.2c, document pages; USB 2.0 = the usb.org package, PDF pages; USB3 §8.9 =
USB 3.2 r1.1 §8.9 by ADR-0088 A1). No line of an S2 source is copied, translated or paraphrased line by line ("decisione
b"; ADR-0088 S2, S7): register and protocol facts are stated in this file's own words, each cited, and Gate 3 writes the
code from them.

Base. Gate 3 runs on r0568-gate0 at 13b013fe or later, main 405589f7 merged in (R0569 and R0567 FROZEN; R0567's
code there is S1b's, 1b35b5ad). S1 FAILED and its corrective, R0567 itself returned to Gate 1 by 89A1, sat S1b and
PASSED before P3 is built: ADR-0090 D15.4's case, not the stacked case (A1.7 I-6). Line numbers below are at main
09a66ad7 for files R0567 does not touch; Gate 3 re-reads every cited line at its base and records each shift before
editing (14.1).

Contents
  1  Files and declared regions
  2  The build option
  3  The shared edits of R0567's lines (mmu.c, am_fb_rpi4.c) and main.c's hunks
  4  The DMA block, the private state and the shared cells (layouts)
  5  The seam (usb_host_hw.h); the worker's rule-set check (check_usb_worker.sh) and its self-test mutants
  6  The sequences: core 0's boot B0-B9; core 3's start W0-W14; the poll; commands; control transfers; enumeration E1-E16;
     the hub H1-H14; interrupt endpoints; hot-plug and removal; error recovery; DEAD
  7  The S2 log format: the [USBH] lines, the records, the status field
  8  The sitting's reader (read_s2.py)
  9  The byte-identity proof of the default images
  10 The frozen checks, amended where they live; R-SMP-MAPCOUPLE; rule L on core 0 (check_cck_structure)
  11 The host tests, the fake xHCI and the hub model
  12 The mutants
  13 Acceptance AT-1..AT-12
  14 Gate 3's order of work, and the S1 dependency
  15 Open items
  16 Revision log


1. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

New (all built only with AMINDS_USB_HOST=ON; ADR-0090 D1.1):
  src/hal/rpi4/usb_boot.c, usb_boot.h        core 0: B0-B9 (section 6.1), the status field and the log drain (7.3),
                                              DEAD's configuration half (6.12); usb_boot_run(void), usb0_status_field(void)
                                              [DATED CORRECTION, 2026-11-24, G3-F1 a (3.3 (e)): and usb0_after_status(void)]
  src/hal/rpi4/smp_usb_ctx.c, smp_usb_ctx.h  g_usb_ctx (one 8-byte word) and g_usb_cells (section 4.3)
  src/hal/rpi4/usb_cells.h                   the shared block's layout, _Static_assert'ed
  src/hal/rpi4/smp_usb_worker.S              core 3's entry (section 5.2, U2)
  src/hal/rpi4/usb_worker.c                  usbh_worker_step, the scheduler, the timers, stat, the log producer
  src/hal/rpi4/usb_xhci.c                    the controller (W0-W14, rings, commands, events, maintenance, quirks); usbh_dma
  src/hal/rpi4/usb_enum.c                    chapter 9 (E1-E16, the descriptor walk)
  src/hal/rpi4/usb_hub.c                     chapter 11 (H1-H14)
  src/hal/rpi4/usb_host.h                    the worker's internal types and declarations
  src/hal/rpi4/usb_host_hw.h                 the seam (section 5.1)
Edited, every added line under #ifdef AM_CORES_USB (C, assembly) or inside if(AMINDS_USB_HOST) (CMake), except the two
directive lines of section 3 (R0567's, widened), no line removed:
  src/hal/rpi4/smp_entry.S     smp_idle: the core-3 branch (U1)
  src/hal/rpi4/main.c          the includes; g_usb_ctx's fill before smp_rpi4_release_all; usb_boot_run's call;
                               usb0_status_field's call in ks_on_status (section 3.3)
  src/hal/rpi4/mmu.c           R0567's two #ifdef AM_USB_PROBE directives widened (section 3.1)
  src/hal/rpi4/am_fb_rpi4.c,.h am_fb_rpi4_probe_property's #ifdef widened (section 3.2)
  src/hal/rpi4/CMakeLists.txt  the option, its refusals, banner token, definition, sources and their flags (section 2)
  src/hal/rpi4/guest.c         [DATED CORRECTION, 2026-11-24, G3-F1 a] the include of usb_boot.h and one call, usb0_after_status(),
                               just after the status line's newline (section 3.3 (e)); guest.c leaves "every other src/hal/rpi4 file"
                               of the list below. The text above is not removed.
Tests and tools (sections 10, 11):
  tests/check_usb_worker.sh and tests/usb_worker_scan.py (new, in verify), tests/r0542_frozen_view.py (a layer),
  tests/check_cores_default.sh (CD1's chain), tests/check_flip_mbox.sh (M2, M3, M9), tests/check_smp_release.sh (R13,
  R15), tests/check_cores_board_structure.sh (S1's WFE_OK), tools/check_rpi4_driver_syntax.sh (passes added), R0567's
  own checks where section 10.6 names them, CMakeLists.txt (root; append-only, after the last frozen release's block),
  releases/R0568_USB_Enumeration/** (tests/host/, tests/target/, docs/), docs/adr/0090-*.md (from the draft), ADR-0088's
  Addendum A1 (from its draft), the dated notes of ADR-0090's Amends table, SIMD_PATHS_MILESTONE_STATE.md's
  R-SMP-MAPCOUPLE and R-PRES-CORE3 rows (annotations), NATIVE_USB_INPUT_MILESTONE_STATE.md, CLAUDE.md item 1 (at the
  freeze).
Not touched: src/machine/, include/aminds/, reference/, firmware/, src/hal/usbhid/, link.ld, boot.S, smp_rpi4.{c,h},
  smp_layout.h, smp_den_*, smp_flip_*, uart0.*, config.txt, pcie_rpi4.{c,h}, usb_probe.{c,h}, usb_probe_hw.h, every other
  src/hal/rpi4 file.

Naming (spelled once each): worker C identifiers usbh_ (macros USBH_); core 0's usb0_ (USB0_); the assembly's labels
smp_usb_worker, uw_wait, uw_pause, uw_go, uw_loop, uw_idle; the shared objects g_usb_ctx, g_usb_cells; the DMA block
usbh_dma; the private state usbh_state. Every register offset, bit, request code and descriptor field is a named macro
with its citation beside it (No Magic). No decimal literal 242, 672, 913, 914 or 666 appears
(tests/check_display_window_spelling.sh (3b)). No memset/memcpy call (tests/check_audio_lazy_structure.sh (d)): zeroing
is a loop of volatile 32-bit stores, copies byte loops through volatile pointers.

Declared regions shared with other releases (rule 4, serialised integration, the second integrator re-amends):
  with R0567 (merged before Gate 3): mmu.c and am_fb_rpi4.c's directive lines; main.c; src/hal/rpi4/CMakeLists.txt;
  tests/check_flip_mbox.sh; tests/r0542_frozen_view.py; tests/check_cores_default.sh; tools/check_rpi4_driver_syntax.sh;
  R0567's check_usbp_structure.sh and build_identity_r0567.sh (section 10.6).
  with R0561 (held, SIMD Paths): the root CMakeLists.txt (different regions); tests/check_smp_barrier.sh B12 through the
  frozen view (the second integrator re-checks B12). No semantic overlap (R0561 is machine-side).
  with R0569 (Disk Menu long names): src/hal/rpi4/CMakeLists.txt in different regions; main.c if R0569 edits it (its own
  record says disjoint in src/; Gate 3 re-checks).


2. THE BUILD OPTION (src/hal/rpi4/CMakeLists.txt)
-------------------------------------------------

- After R0567's AMINDS_USB_PROBE option:
    option(AMINDS_USB_HOST "R0568 (ADR-0090): the USB host on core 3 - core 0 brings up PCIe and the VL805 at
    initialisation, core 3 runs the xHCI, the internal hub and enumeration, polled on its own event stream; no device is
    passed to the guest (P4); research only (needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; OFF = byte-identical images)" OFF)
- Refusals, after R0567's, each message(FATAL_ERROR ...) in the file's form, naming the fix:
    R0568-1 AMINDS_USB_HOST=ON with AMINDS_USB_PROBE=ON is refused - one USB instrument per image; both take the init slot
            after the secondary release (ADR-0090 D2.2). Type -DAMINDS_USB_PROBE=OFF.
    R0568-2 AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON - the image is the shipped configuration plus the host, and core 3's
            branch follows core 2's (ADR-0090 D2.2, D4 U1). Type -DAMINDS_FLIP_CORE=ON (or leave it out).
    R0568-3 AMINDS_USB_HOST=ON needs AMINDS_KICKSTART_ROM - the machine runs beside the host, so the same boot reads it
            undisturbed. Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.
    R0568-4 AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused - the hash image must not be perturbed.
            Type -DAMINDS_BOARD_HASH=OFF. (also implied by R0546's refusal (16); stated for its own reason)
    R0568-5 AMINDS_USB_HOST=ON with AMINDS_CORES_K=ON is refused - one research instrument per image. Type -DAMINDS_CORES_K=OFF.
    R0568-6 AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE=ON is refused - one research instrument per image.
            Type -DAMINDS_CORE0_PROBE=OFF.
- if(AMINDS_USB_HOST): add_compile_definitions(AM_CORES_USB=1); the sources of section 1 (new) appended to the board's
  source list beside R0567's, with pcie_rpi4.c; set_source_files_properties on usb_worker.c, usb_xhci.c, usb_enum.c,
  usb_hub.c: COMPILE_OPTIONS -fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion (the image-wide
  -mgeneral-regs-only stays; the last two: ADR-0090 D1.1, Gate 2 C-7 and C2-3) - the flip worker's
  form (ADR-0084 D1.2). usb_boot.c and smp_usb_ctx.c -fno-lto too (ADR-0090 D1.1).
- Banner: string(APPEND _img_cfg " usb-host=on") at R0567's " usb-probe=on" place (after " disk-menu=on", before " disk=").
- Configure line: message(STATUS "R0568 usb host: ON") when ON (the build scripts' witness, R-CORES-STALEDIR's form).
- check_cores_default.sh CD1's TERMS do NOT gain a term: the USB-host image keeps the cores and the flip core.


3. THE SHARED EDITS OF R0567's LINES, AND MAIN.C's HUNKS
-------------------------------------------------------

3.1 mmu.c. R0567 (P2 SPEC 3) puts two blocks under #ifdef AM_USB_PROBE: the derived constants (USBP_RC_BLOCK_PA,
  USBP_L2_RC_INDEX, USBP_WIN_BLOCK_PA, USBP_L1_WIN_INDEX, their _Static_asserts, the include of pcie_rpi4.h) and the two
  assignments in build_tables. R0568 changes ONLY the two directive lines, each to
      #if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 7): the probe or the USB host */
  and adds nothing else; the block comment's pointer to ADR-0089 D3 stays. Result: a USB-host image's tables equal a probe
  image's (T-MMU-U, section 11). The R0568 layer of the frozen view (10.1) takes the two directive edits off, restoring
  R0567's text, before R0567's layer takes the rest.
3.2 am_fb_rpi4.c and am_fb_rpi4.h. am_fb_rpi4_probe_property's definition and declaration (P2 SPEC 5.2) move from #ifdef
  AM_USB_PROBE to the same widened condition; its body is unchanged. Its one caller in a USB-host image is usb0_prop
  (section 6.1, B6); usbp_prop does not exist there (usb_probe.c is not built).
3.3 main.c (every hunk under #ifdef AM_CORES_USB, beside R0567's AM_USB_PROBE hunks, never inside them):
  (a) #include "usb_boot.h" and "smp_usb_ctx.h".
  (b) IMMEDIATELY before `smp_rpi4_release_all();` (main.c:3577), after the flip core's g_flip_ctx fill:
        g_usb_ctx = (uint64_t)(uintptr_t)&g_usb_cells;   /* R0568 (ADR-0090 D3.2): address-of only, before the release */
      (the descriptor's type follows smp_flip_ctx.h's form for g_flip_ctx; Gate 3 copies that form, not this line's cast,
      if they differ).
  (c) At R0567's point - after the release's #endif and before `marker("5 ...")` (main.c:3597) - `usb_boot_run();`.
  (d) In ks_on_status (main.c:2478), immediately after `fc_status();` inside its #ifdef AM_CORES_FLIP (a USB-host image
      always has the flip core, R0568-2): `usb0_status_field();` under #ifdef AM_CORES_USB. Nothing else in ks_on_status
      moves.
  Every other line of main.c is unchanged; no per-line function of the field loop gains a call (10.8 (c)).
  DATED CORRECTION, 2026-11-24, his answer as received to Gate 3 finding G3-F1 (docs/gate3_record.md section 4; docs/gate3/risposte_a1_impact.md): "a: subito dopo la riga di stato (Recommended)" - "Un nuovo punto di chiamata appena dopo l'a capo della riga di stato (in guest.c). Lì si fanno sia la scrittura nel log delle righe USB sia lo spegnimento del controller, con il segnale "> D disable" stampato prima della scrittura, come richiede C3-6. Stessa cadenza, nessuna riga spezzata.". Gate 3 found that (d) as written splits
  the status line: ks_on_status runs in the MIDDLE of the line (guest.c prints its newline after on_status returns, and the
  aw: block and the fields after it follow the usb field), so every "[USBH] ..." line printed there - the drained records,
  6.12's "> D disable" marker and its "boot disable ..." / "boot disable pending ..." lines, 7.2's lost line - would cut the
  line (ADR-0059 D3: the status line is not split). Hence, by his answer:
  (d) as corrected: usb0_status_field() prints the " usb:" field ONLY (7.3) and evaluates 6.12's triggers (a), (c), (d) from
      the stat it has just read; it prints no whole line.
  (e) new: src/hal/rpi4/guest.c, guest_run_kickstart, IMMEDIATELY AFTER THE STATUS LINE'S NEWLINE - after the #endif that closes
      the newline's two forms (the cores: block's and the plain one) and before #ifdef AM_CORES_C0P (R0568-6 refuses the probe with
      this option) - under #ifdef AM_CORES_USB: `usb0_after_status();`, which runs, in this order, (1) 7.2's lost line when stat.lost
      has grown, (2) CORE 0's DISABLE of 6.12 when it is due and not done: the link read; up -> "[USBH] > D disable" and
      uart0_tx_flush, then the Command write, read back, its "boot disable" line; down -> the pending line by 6.12's rule - so the
      marker is printed and flushed BEFORE the write (C3-6), and (3) the log drain of 7.3. guest.c includes usb_boot.h under
      #ifdef AM_CORES_USB. The same cadence (once per status line); no line split. The text above is not removed.
3.4 smp_entry.S, smp_idle (smp_entry.S:241-262), after the #ifdef AM_CORES_FLIP block and before #ifdef
  AMINDS_SMP_BARRIER:
      #ifdef AM_CORES_USB
          /* R0568 (ADR-0090 D4 U1): in a USB-host image core 3 leaves the idle loop for the USB worker (smp_usb_worker.S),
           * after the core-2 branch; AMINDS_SMP_BARRIER is refused with AMINDS_FLIP_CORE, so never with this. */
          cmp     x21, #3
          b.eq    smp_usb_worker
      #endif
  The idle loop below is unchanged. CMake adds smp_usb_worker.S only with the option (the den worker's rule, R0542).


4. THE DMA BLOCK, THE PRIVATE STATE AND THE SHARED CELLS
--------------------------------------------------------

4.1 usbh_dma (usb_xhci.c), ADR-0090 D6.1:
    #define USBH_PAGE        4096u
    #define USBH_SLOTS       8u           /* MaxSlotsEn, ADR-0090 D6.1 [CONV] */
    #define USBH_SLOT_PAGES  6u
    #define USBH_SP_RESERVE  128u         /* ADR-0089 D7.5's reserve, carried */
    #define USBH_PAGES       (5u + USBH_SLOTS * USBH_SLOT_PAGES + USBH_SP_RESERVE)     /* 181 */
    static volatile uint32_t usbh_dma[USBH_PAGES * USBH_PAGE / 4u] __attribute__((aligned(65536)));   /* 741,376 bytes */

| page | structure | used | rule (xHCI Table 6-1, p.403-404, unless named) |
| 0 | DCBAA: entry 0 = the scratchpad array's address (0 if the count is 0); entries 1..8 the slots' Output Device Contexts or 0 | 72 bytes | 64-byte aligned, no PAGESIZE crossing |
| 1 | Scratchpad Buffer Array: entry k = page (53 + k)'s address, k < count | 8 x count | count <= 128 -> 1 KiB, no crossing |
| 2 | ERST: entry 0 = {event ring's address, size 128} | 16 bytes | 64-byte aligned |
| 3 | command ring: 128 TRBs, TRB 127 a Link TRB to TRB 0 with Toggle Cycle; page bytes 2048-4095 zero, never written | 2 KiB | 64-byte aligned, no 64 KB crossing; TRB_OVERFETCH |
| 4 | event ring: 128 TRBs; bytes 2048-4095 zero | 2 KiB | as page 3 |
| 5 + 6s + 0 | slot s (0..7): Output Device Context (32 contexts x 32 or 64 bytes by CSZ) | <= 2,048 bytes | 64-byte aligned (Table 6-1: Device Context) |
| 5 + 6s + 1 | slot s: Input Context (Input Control Context + 32 contexts) | <= 2,112 bytes | 64-byte aligned |
| 5 + 6s + 2 | slot s: EP0's transfer ring, 128 TRBs with a toggling Link; upper half zero | 2 KiB | 16-byte aligned (Table 6-1: Transfer Ring segment), page-aligned here |
| 5 + 6s + 3 | slot s: interrupt ring A (the hub's status endpoint, or the first HID interface's) | 2 KiB | as above |
| 5 + 6s + 4 | slot s: interrupt ring B (the second HID interface's) | 2 KiB | as above |
| 5 + 6s + 5 | slot s: buffer page: [0, 2048) control data; [2048, 3072) ring A's report buffer; [3072, 4096) ring B's | 4 KiB | data buffers have no alignment rule; 64-byte aligned here (one line never shared by two buffers) |
| 53..180 | scratchpad buffers (the first `count` handed over) | 4 KiB each | page-aligned (PAGESIZE = 4 KiB, [P2:H11]) |

  Slot s of this table is the worker's slot index; the xHC's Slot ID (from Enable Slot) maps to it by a table in
  usbh_state (Slot IDs 1..8 when MaxSlotsEn = 8; xHCI §4.6.3: the Slot ID is in 1..MaxSlotsEn [PRIMARY: Gate 3 re-reads
  p.96 for the range before relying on it; if a Slot ID above 8 can be returned, the map refuses it, logged]).
  W0 (6.2) FAILs ("dma window") if &usbh_dma[0] + sizeof usbh_dma > PCIE_RPI4_DMA_LIMIT (0xC000_0000, ADR-0089 D4.4,
  [P2:H13]), checked through usbh_hw_dma_ok so the fake can test both outcomes. Its address is logged in the up record.
  [Revision 6 (A2.3), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A2 as ratified:]
    A2  4.1 the DMA block (:190-217): the defines (:193, :195-196) USBH_SLOT_PAGES 6 -> 8; USBH_PAGES (5u + USBH_SLOTS *
        USBH_SLOT_PAGES + USBH_SP_RESERVE) = 197; the array 806,912 bytes; the table's slot rows (:204-209): 5 + 8s + 0 Output
        Device Context; + 1 Input Context; + 2 EP0's ring; + 3 ring A (the hub's status endpoint, or the first armed HID
        interface's); + 4 ring B; + 5 ring C; + 6 ring D (the second to fourth armed HID interfaces'); + 7 the buffer page: [0,
        2048) control data, [2048 + 512k, 2560 + 512k) ring k's report area, k = 0..3 (A..D). The scratchpad array's row (:200)
        and the scratchpad buffers' row (:210): pages 69..196 (were 53..180); entry k = page (69 + k)'s address. (A2.3)

4.2 usbh_state (usb_worker.c, core 3 only; `_Alignas(128)`, its size padded to a multiple of 128 bytes and
  _Static_assert'ed, an nm row of T-ID2 checking both on U's ELF: ADR-0090 D6.3, Gate 2 C-6): the slot map; per slot {state,
  parent slot, parent port, route, root port, speed, VID, PID, class triples, EP0 ring {base, enqueue index, producer
  cycle}, rings A and B likewise plus their DCI, endpoint state and reset counts, transfer count, last length, last code,
  rd_dropped}; the port queue (the ports awaiting enumeration, in order); the timers (absolute counter deadlines); the
  command ring's state and the pending command; the event ring's dequeue index and consumer cycle; the dropped VID:PID
  list (at most 8); the start parameters. Its size is printed by nm at Gate 3; no bound beyond the .bss check (section 9).
  [Revision 6 (A2.1, A2.3, A2.4), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A3 as ratified:]
    A3  4.2 usbh_state (:218-225): per slot four pipe records (were two): rings A-D with their DCI, endpoint state, reset
        counts, the completion count since arming (n, for epst) and the last completion code; per SLOT the late drop's
        input, its "rd=stall seen" bit (a slot's, not a port's: review attempt 2 N-6); the size stays a multiple of 128, _Static_assert'ed. (A2.1, A2.3, A2.4)

4.3 g_usb_cells (smp_usb_ctx.c), Normal WB, coherent, no maintenance; each cell 128-byte aligned and a multiple of 128
  bytes, one (writer, reader) pair, no other object on its lines (ADR-0075 D5 as AMENDED by ADR-0090 Amends row 11, the
  rule restated in ADR-0079 D2.3; ADR-0090 D6.4; Gate 2 N2-2); offsets _Static_assert'ed in usb_cells.h:
    ctl  (offset 0, 128 bytes; writer core 0 before start, reader core 3):
         u32 start at OFFSET 0 (0, then 1 or 2; written last, stlr; read by the assembly's `ldar w0, [x19]`, LDAR taking
         a base register only: Gate 2 C-8); u32 w50; u32 form (1 = A, 2 = B); u32 pad; u64 xhci_cpu_base; u64 bar_size;
         padding. USB_CTL_START = 0, _Static_assert'ed.
    stat (offset 128, 384 bytes; writer core 3, reader core 0): u32 seq (even = stable; incremented by a plain load and a
         plain store, ADR-0084 D4.2); u32 state (0 START, 1 RUN, 2 DEAD); u32 dead_why; u32 polls; u32 events; u32
         commands; u32 errors; u32 lost; u32 late; u32 ttq (the TT quirk's waits that reached the bound); u32 stk_hw; u32
         ndev; u32 nhub; u32 xfer[8] (per worker slot); u8 slot_id[8] (the xHC's Slot ID per worker slot, 0 = free);
         padding.
    logw (offset 512, 8,320 bytes = 65 x 128; writer core 3, reader core 0): u32 head (records written, mod 2^32), in
         its own 128 bytes; then rec[256] of 32 bytes.
    logr (offset 8,832, 128 bytes; writer core 0, reader core 3): u32 tail (records consumed, mod 2^32).
    Total 8,960 bytes.
  Record (32 bytes): u32 seq; u32 t_ms; u8 type; u8 slot (worker slot, 0xFF none); u16 a; u32 b, c, d, e, f. The payload
  of each type is the table of section 7.2. Producer: if head - tail (ldar of logr.tail) >= 256, lost++ and the record is
  dropped; else rec[head % 256] written, then stlr head. Consumer: ldar head; for each record up to the budget, format and
  print; then stlr tail.
  The stat seqlock: writer: seq+1 (odd), dmb ishst, the fields, dmb ishst, seq+1 (even) - written as plain stores with
  explicit barriers so no read-modify-write instruction appears (U8); reader: ldar seq; if odd retry; the fields; dmb
  ishld; load seq; equal -> accept; at most 8 tries, then " usb: torn" (ADR-0084 D7.2's model). Gate 3 takes the exact
  barrier sequence from smp_flip_worker_main.c's stat writer and fc_status's reader, which hold on the board today, and
  cites them; it does not invent a new one.


5. THE SEAM, AND THE WORKER'S RULE-SET CHECK
-------------------------------------------

5.1 usb_host_hw.h. Every hardware touch of the four worker units goes through these names and nothing else (T-STRUCT-U
  (b)):
    uint32_t usbh_hw_rd32(uint64_t pa);                 /* volatile 32-bit load; guard: inside the controller's window */
    void     usbh_hw_wr32(uint64_t pa, uint32_t v);     /* volatile 32-bit store; same guard */
    uint64_t usbh_hw_now(void);                         /* isb; mrs CNTPCT_EL0 */
    uint64_t usbh_hw_freq(void);                        /* mrs CNTFRQ_EL0 */
    void     usbh_hw_clean(const volatile void *p, uint32_t n);   /* dc cvac per 64-byte line of [p, p+n); dsb sy; guard: inside usbh_dma */
    void     usbh_hw_civac(const volatile void *p, uint32_t n);   /* dc civac per line; dsb sy; same guard */
    int      usbh_hw_dma_ok(uint64_t pa, uint64_t len);
    uint64_t usbh_hw_pa(const volatile void *p);        /* the identity: (uint64_t)(uintptr_t)p (ADR-0089 D4.4);
                                                           [P2:H13] (the inbound window PCIe 0 -> CPU 0; Gate 2 N-8;
                                                           revision 2's H17 was a mislabel, C2-2) */
  On the board (no USBH_HOST_FAKE) each is a static inline function; the two maintenance helpers and the two MMIO
  accessors are `static __attribute__((noinline))` functions in usb_xhci.c instead, so U7's "only inside the two helpers"
  is checkable on the ELF (they are the only places dc appears) and the guard runs once per call. A failed guard sets DEAD
  "guard" through a flag the step reads, and the access is not made. Microseconds are (now - t0) * 1,000,000 / freq.
  With -DUSBH_HOST_FAKE the header only declares them, and section 11's fake defines them.
  The 64-byte stride is the A72's line as every existing sweep takes it (am_fb_rpi4.c:128) [REPO; OBS].

5.2 smp_usb_worker.S (U2), in this order:
    smp_usb_worker:
        paint core 3's own stack (SMP_STK_PATTERN) as smp_den_worker.S does, above the canary;
        adr/ldr of &g_usb_ctx into x9;
    uw_wait:  ldr x19, [x9]; cbz x19, uw_pause; ldar w0, [x19]; cbnz w0, uw_go      (ctl.start at offset 0: C-8)
    uw_pause: yield; b uw_wait
    uw_go:    cmp w0, #1; b.ne uw_idle
              mrs x0, cntkctl_el1; bic x0, x0, #USB_CNTKCTL_CLR_LO; bic x0, x0, #USB_CNTKCTL_CLR_EVNTIS;
              mov x1, #USB_CNTKCTL_SET; orr x0, x0, x1; msr cntkctl_el1, x0; isb
              (USB_CNTKCTL_CLR_LO 0xfc, USB_CNTKCTL_CLR_EVNTIS 0x20000, USB_CNTKCTL_SET 0xb4: usb_cells.h's constants,
              shared under __ASSEMBLER__ with the C side, so T-ENC-U checks the values the .S assembles: Gate 2 N2-4.
              The disassembler prints the two bics as `and x0, x0, #0xffffffffffffff03` and `and x0, x0,
              #0xfffffffffffdffff`: the reviewer assembled the sequence, Gate 2 C2-4)
              (bits [7:2] := EVNTI 11 (0xb0), EVNTDIR 0, EVNTEN 1 (0x4); bit 17 EVNTIS := 0; DDI 0487 D24.10,
              D24.10.15; ADR-0090 D5.2; Gate 2 B-1 (a). Both immediates assemble (confirmed by the reviewer's
              assembly, Gate 2 attempt 2))
    uw_loop:  mov x0, x19; bl usbh_worker_step; cbnz w0, uw_idle; wfe; b uw_loop
    uw_idle:  wfe; b uw_idle
  usb_cells.h's offsets are shared with the C side by a header both include (the assembly includes it under
  __ASSEMBLER__ guards, as smp_layout.h is); the wait needs none, start being at offset 0. The fallback of ADR-0090 D5.5, if chosen: the uw_go line loses mrs..isb,
  uw_loop's wfe and uw_idle's wfe become yield, and U5/U6 read as D5.5 says.

5.3 tests/check_usb_worker.sh + tests/usb_worker_scan.py (new; ctest r0568_usb_worker, r0568_usb_worker_selftest, both in
  verify), the den and flip scans' form: aarch64-none-elf-objdump -d of the given ELF; the range = every function reachable
  from usbh_worker_step by direct branches (b, bl, b.cond, cbz/cbnz, tbz/tbnz), clone suffixes (.constprop.N, .isra.N,
  .part.N, .cold) resolved; the assembly = the functions whose names are smp_usb_worker and the uw_* labels; one line per
  rule, [PASS]/[FAIL]; exit 1 on a failure, 2 on usage. Rules exactly ADR-0090 D4 U1-U12, as:
    U1  in smp_entry.S preprocessed with -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1: smp_idle's first six instructions
        are "cmp x21, #1; b.eq smp_den_worker; cmp x21, #2; b.eq smp_flip_worker; cmp x21, #3; b.eq smp_usb_worker", then
        the unchanged loop; preprocessed without AM_CORES_USB the file equals its pre-R0568 text (the frozen view's
        mechanism (1) gives it) - and in the ELF, smp_idle branches to smp_usb_worker exactly once.
    U2  the assembly's CONTROL-FLOW SKELETON matches 5.2 (the paint loop's form read as smp_den_worker.S's; the wait; the
        start test; the loop; the idle), one bl, to usbh_worker_step; wfe only at uw_loop and uw_idle; every branch target
        a label of the file. The instructions between uw_go's b.ne and the uw_loop label are NOT read by U2's skeleton
        match (they are U5's), so MU5b, MU5c and MU5d fail U5 alone (Gate 2 C2-4); U2's FILE-WIDE COUNTS - exactly one
        bl, to usbh_worker_step, and every branch target a label of the file - are counted over the WHOLE file, that
        block included (revision 4, Gate 2 C3-2).
    U3  every branch target leaving its function is a symbol beginning usbh_ defined in usb_worker.c, usb_xhci.c,
        usb_enum.c or usb_hub.c (the map from the four objects' nm in the build directory, given with --objs); no memset,
        memcpy, __aarch64_* in the range.
    U4  (sources) the four units' #include lines are exactly within the set of D4 U4; none names a forbidden prefix; none
        defines a const-qualified object of static storage duration, holds a string literal, an automatic aggregate with a
        non-zero constant initialiser, or a zero-initialised (`= {0}` / `= {}`) automatic aggregate above 16 bytes (Gate 2
        C-7, C2-3; the source clause is a GUARD, not the proof: at -O3 -mcpu=cortex-a72, the units' real flags, a
        never-written non-const `static uint8_t tab[8] = {...}` and a compound-literal store `*p = (struct ctx){1..8}`
        also land in .rodata, and `(struct s){0}` of 64 bytes calls memset - all caught below or by U3, U10: Gate 2
        N3-1); and (objects) `objdump -h` of each of the four objects lists every section whose name begins .rodata with
        size 0 (revision 3, C2-3: nm sees symbols, not the anonymous .LC blobs a constant-initialised array produces).
    U5  the range: every mrs reads cntpct_el0 or cntfrq_el0; no msr. The assembly, AS DISASSEMBLED (Gate 2 C2-4): the
        block from uw_go's b.ne to the uw_loop label is EXACTLY SEVEN instructions, in this order - `mrs xN,
        cntkctl_el1`, `and xN, xN, #0xffffffffffffff03`, `and xN, xN, #0xfffffffffffdffff`, `mov xM, #0xb4`, `orr xN, xN,
        xM`, `msr cntkctl_el1, xN`, `isb` - with nothing before the mrs and nothing after the isb (revision 4, Gate 2
        C3-2); EMPTY under ADR-0090 D5.5's fallback; no other system register anywhere in the assembly. The literals are
        FIXED IN THE CHECK, not read from usb_cells.h (C3-3), and the matcher strips objdump's trailing comment, e.g.
        `mov x1, #0xb4 // #180` (N3-6). (EVNTIS cleared: Gate 2 B-1 (a).)
    U6  no svc, hvc, smc, sev, sevl, wfi in the range or the assembly; no wfe in the range; wfe in the assembly only at
        uw_loop and uw_idle (ADR-0090 D4 U6's clause; revision 4, Gate 2 C3-2); no br, blr in the range.
    U7  every dc in the range is cvac or civac and lies in usbh_hw_clean or usbh_hw_civac; no ic, tlbi, at.
    U8  no ldxr/stxr/ldaxr/stlxr/ldxp/stxp/cas*/ldadd*/swp*/ldclr*/ldset*/ldeor* (and the byte, half-word and pair forms) in
        the range or the assembly.
    U9  no adrp page and no movz/movk-built literal in [0xFC000000, 0x100000000) in the range or the assembly.
    U10 every adrp (+ add, or as a load/store base) of the range resolves inside [sym, sym + size] of usbh_dma or
        usbh_state (nm -S), STRICT: no allow-list for .rodata (C-7: there is none to reach); an address inside U9's
        window [0xFC000000, 0x100000000) is U9's and is not judged here (C-9); usbh_dma's address % 65536 == 0;
        usbh_state's % 128 == 0.
    U11 A SUMMARY RULE (ADR-0090 D4 U11; Gate 2 C-9): no uart0_ symbol in the range; no msr daif*, no __bss_*,
        mmu_enable, build_tables reference in the range; the four units name no uart0_. Its ELF clauses are also U3's,
        U5's and U10's, so its mutant fails a named SET.
    U12 the largest sum of "sub sp, sp, #N" / "stp ..., [sp, #-N]!" frames along any path of the reachable call tree (a
        DAG: recursion FAILS the rule) <= 4,096.
  --selftest plants, in an in-memory copy of the disassembly or the sources, one mutant per rule and requires its named
  rule AND NO OTHER to fail - for MU11 its named set {U3, U11} and no other (C-9); the unmodified input must pass:
    MU1 smp_idle's core-3 branch moved before the core-2 branch;  MU2 a second bl (to usbh_worker_step) in uw_loop;
    MU3 a bl memset in a range function;  MU4 #include "uart0.h" in usb_hub.c;  MU5a an msr tpidr_el1 in the range,
    MU5b a second msr cntkctl_el1 in the assembly;  MU6a a wfe in the range, MU6b a blr in the range;
    MU7 a dc cvac in usbh_enum_* ;  MU8 an ldaxr in the range;  MU9 an adrp of page 0xfe201000;  MU10 an adrp of g_mbox;
    MU11 a bl uart0_putc (named set {U3, U11});  MU12 a frame of 5,000 bytes;  MU4b a `static const uint8_t t[4]` in
    usb_enum.c (U4);  MU4c an objdump -h listing of usb_enum.c.obj with .rodata.cst16 of size 0x30 (U4);  MU5c the
    `and x0, x0, #0xfffffffffffdffff` line removed from the disassembled assembly (U5 alone, U2 not reading that block:
    C2-4);  MU5d the `isb` after the msr cntkctl_el1 removed (U5 alone: revision 4, Gate 2 C3-2);  MU10b an adrp of a
    .rodata symbol (U10).
    MU9's page 0xfe201000 lies in U9's window, so U10 does not judge it (C-9): MU9 fails U9 alone.
  Run on the USB-host ELF at Gate 3 and Gate 4; in verify on a fixture: the self-test always; the ELF rules when
  USBH_ELF names an image (the build scripts set it), else SKIP, stated (the den scan's form).


6. THE SEQUENCES
----------------

Symbols: XB = ctl.xhci_cpu_base (= PCIE_RPI4_OUT_CPU, 0x6_0000_0000, [P2:H1-H5]); caplen, OP = XB + caplen, RT = XB +
RTSOFF, DB = XB + DBOFF; "bounded W by P" = poll every P until the condition or W since the first poll; every timer is an
absolute counter deadline checked at each step, never a busy wait inside the step EXCEPT the waits named "in-step"
(at most 200 us each: the TT quirk; and the bounded MMIO waits of W1-W4, made in-step because nothing else can run before
the controller is up).

6.1 Core 0's boot, usb_boot_run (ADR-0090 D3.1), each step after a marker "[USBH] > B<n> <text>" and uart0_tx_flush():
  B0 USBH_DMA check is core 3's (W0); core 0 checks nothing of usbh_dma.
  B1-B4 pcie_rpi4's bring-up exactly as P2 SPEC 6 S0-S5 at REVISION 5 performs it (89A1.1-A1.5), through pcie_rpi4's
     own functions as merged: S0 reads SW_INIT_1 (RC+0x9210) ALONE, after its marker; S1 asserts and releases the
     bridge reset (pcie_rpi4_reset) and tests its readback BEFORE any other root-complex offset is touched - released
     = 0 -> "[USBH] boot rc reset ... hdbg=none ok=0", then FAIL B1 "bridge reset" (no notify sent: nothing to
     disable, B9); S1r's seven reads (REVISION, STATUS, HARD_DEBUG, MISC_CTRL, RC+0x00, +0x08, +0x0C), each after its
     marker, INFO only; S2-S5 as revision 5 (S5's comparison of RC+0x04 on its Command half, PCIE_RPI4_CMD_HALF). THE
     RULE (89A1.2, inherited by R-USBP-RCRESET): no root-complex offset other than 0x9210 is accessed from usb_boot_run's
     start until a SW_INIT_1 read after S1's release write shows bit 1 = 0, and no later write sets bit 1. The
     readbacks are printed in the boot lines of 7.1 [P2:H1-H5, H13; resting on S1b's RESULT PASS with P2's code
     unchanged, ADR-0090 D15.4; H17 printed only]. Core 0 takes no isr_a sample (A1.7, THE SESSION'S CHOICE (A1-vii)).
  B5 the device: id at bus 1 (1 ms polls up to 1,000 ms) == 0x34831106 [P2:H6]; w50pre read.
  B6 the notify, ADR-0089 D6.2's rule unchanged: after the marker "> B6 notify A", THE NOTIFY-SENT FLAG is set
     (A1.1), then form A through usb0_prop(0x00030058, 0, 0x00100000, ...); the 1 ms delay with the link watched; the
     root complex's window and bridge registers re-read and compared (ADR-0089 D6.4); id and w50 re-read; evidence :=
     (id and w50 both != 0xFFFFFFFF) AND (w50 != w50pre OR w50 >= 0x000138C0); if the tag was unrecognised or evidence
     = 0: form B (req word 4), the same; no evidence after B -> FAIL "no firmware evidence" [P2:H8, H9a, H9b]. Then
     the device's Command register read (configuration offset 0x04, the link checked; "none" with it down) for the
     notify line's cmd= (A1.2, THE SESSION'S CHOICE (A1-ii); S1 and S1b: 0x00100146, D-6), INFO.
  B7 the device's Command register written 0x00000000 (configuration space, the link checked first) and read back,
     BEFORE BAR0/BAR1 are sized (89A1.11 (a.2); A1.2): memory decode and bus master off while the BAR is sized; a
     readback with bits 1-2 not clear is printed, NOT a FAIL (sizing proceeds). Then BAR0 sized and placed at
     PCIE_RPI4_OUT_PCIE (CPU XB), refused above 64 MB (ADR-0089 conventions); then the Command register written
     memory space and bus master on (not the handler's 0x146: 89A1.11 (a.2)'s form). The bar0 line (7.1, A16) is
     printed once the pre-sizing write is made, after B7 ends or FAILs; with the link down at B7's first access:
     FAIL B7 "link lost", no bar0 line (REV C-7).
  B7a the Command register read back: memory space (bit 1) and bus master (bit 2) both 1, else FAIL "cmd readback"; B8
     rests on this readback, not on the write (Gate 2 N-12).
  B8 ctl filled (w50, form, xhci_cpu_base, bar_size), then stlr ctl.start = 1.
  B9 on any FAIL in B1-B7a (B7a's "cmd readback" included: Gate 2 N2-5): "[USBH] boot FAIL B<n> reason=<...> t_us=<n>"; if THE NOTIFY-SENT FLAG is set (B6; A1.1), the
     configuration half of ADR-0089 D8.4 as amended by 89A1.11 (a.1) (Command = 0 through configuration space, the link checked first, read back; why=start2); then stlr
     ctl.start = 2; if the link is down at that moment the disable is left pending for the status line (6.12 (b), C2-1).
     usb_boot_run returns in every case except a synchronous abort (core 0's FATAL path).
     The FAILs it then covers include B6's "no firmware evidence" (two unrecognised forms included) and B7's "bar size"
     and "bar type" (before B7's memory-and-bus-master write: REV C-7); a FAIL of B1-B5 (B1's "bridge reset" included)
     writes nothing (revision 5, A6).
  Core 0 never reads XB. usb0_prop is defined in usb_boot.c (#ifndef USBH_HOST_FAKE) as a call of
  am_fb_rpi4_probe_property, usb_boot.c being a .c file that check_flip_mbox.sh M2 reads (P2 SPEC 10.3's reason).

6.2 Core 3's start (usb_xhci.c), at its first executed poll after start = 1; each failure -> DEAD with the why in
  brackets (6.12):
  W0  the DMA window (usbh_hw_dma_ok) [dma]; usbh_dma zeroed by volatile stores and civac'd whole (once).
  W1  caplen dword at XB + 0: caplen = bits 7:0, hciver = bits 31:16; the validity test (caplen >= 0x20, % 4 == 0, hciver
      not 0x0000/0xFFFF) BEFORE any other read [caplen] (ADR-0089 conventions, its C-9 reason); HCSPARAMS1/2, HCCPARAMS1,
      DBOFF, RTSOFF read; DBOFF and RTSOFF inside BAR0 [bar].
  W2  USBSTS.CNR (bit 11) = 0, bounded 2,000 ms by 1 ms, in-step [cnr]; an all-ones USBSTS [unreadable].
  W3  HCH (bit 0) = 1 required; if 0: USBCMD.R/S = 0, HCH bounded 100 ms [hch]; then USBCMD.HCRST (bit 1) = 1; HCRST = 0
      bounded 1,000 ms, then CNR = 0 bounded 1,000 ms, in-step [hcrst]. [P2: S1's S10, the same HCRST after the notify,
      Gate 2 N-8]
  W4  PAGESIZE bit 0 [pagesize]; MaxSlots (HCSPARAMS1 7:0) >= 8 [slots]; the scratchpad count (HCSPARAMS2 Max Scratchpad
      Bufs Hi 25:21 << 5 | Lo 31:27) <= 128 [spb]; CSZ (HCCPARAMS1 bit 2) recorded; MaxPorts (HCSPARAMS1 31:24); PPC
      (HCCPARAMS1 bit 3). [P2:H11] Gate 3 re-reads each field's bits at its page (xHCI §5.3, p.348-356) and cites them in
      the macros.
  W5  the extended capabilities walked from HCCPARAMS1's xECP (at most 32 entries [xecp]): every Supported Protocol
      capability (ID 2): major revision, Compatible Port Offset and Count, PSIC, Protocol Slot Type, and its Next
      pointer (d0 15:8, dwords); the USB 2 one required [usb2]; USB Legacy Support printed only, never written
      (ADR-0089 D7.7). THE USB 2 SPEED IDs (A1.3; ADR-0090 D10.4 as amended):
      (a) PSIC = 0: HS 3, FS 1, LS 2 (Table 7-13, p.485) [PRIMARY].
      (b) PSIC != 0: if the Next pointer is non-zero and 10h + 4 x PSIC exceeds 4 x Next [xecp] (the capability's own
          extent, A1.3.2, THE SESSION'S CHOICE (A1-iii)); else the PSIC dwords from offset 10h STRICTLY read (32-bit
          MMIO, through usbh_hw_rd32; a [CONV] on contested text, A1.3.2 (REV2 N-7): Figure 7-1's first row
          "13-10H" [PRIMARY for that row only], the lineage [HYP] and his N-9 "a: fermare il controller
          (Recommended)"; p.481 and Figure 7-1's last row read 14h, which the witness keeps observable), and, when fewer than four are logged and the Next pointer is non-zero and the
          dword lies inside the extent, the one dword after them (the witness, never used); with Next = 0 NO
          witness is read (REV N-7); then the rules below, the "psi" record (7.2) written after the selection, before
          DEAD is declared (the N-9 change's check N-10):
          - exactly one dword with PLT (7:6) = 0, PSIV (3:0) != 0 and PSIM (31:16) x 1000^PSIE (5:4) = 480,000,000
            b/s, else [psic]; HS := its PSIV [PRIMARY, p.481-482];
          - no dword (any PLT) with PSIV 1 or 2, else [psic] (A1.3.3 (ii), his C-4 "a: fermare il controller
            (Recommended)": the controller's IDs would collide with the convention's);
          - no dword (any PLT) whose bit rate is 12,000,000 or 1,500,000 b/s, else [psic] (A1.3.3 (iii), THE
            SESSION'S CHOICE (A1-iv): the controller defines LS/FS itself, outside the convention);
          - FS := 1, LS := 2 for devices behind a hub [CONV, A1.3.5: xHCI 1.2c does not define them when PSIC !=
            0; grounded on the pre-1.2 text of Appendix I.4.8 and the lineage, HYP by ADR-0088 Addendum A2; H31];
            a HS device behind a hub takes the HS PSIV [CONV, REV N-4].
      DATED CHANGE, 2026-11-24, his N-9 "b: tollerare 14h (Recommended)" (A1.3.2): the rules above are applied
      first to the PSIC dwords from 10h for the SELECTION (the first rule above): exactly one symmetric 480 Mb/s
      dword -> the 10h reading is used; more than one -> [psic]; NONE -> the 14h reading is tried - the PSIC dwords
      from 14h - provided its dwords lie inside the extent (Next != 0) and PSIC <= 3 (so all are in the psi record:
      the 10h set plus the witness), and if it holds exactly one symmetric 480 Mb/s dword it is used, the psi record
      carries at=14 and a note what=psi14 n=<the PSIV> is logged. The guards (ii) and (iii) then judge ONLY THE
      READING USED; a guard that fires, or no reading selected, is [psic]. (Second dated change, 2026-11-24: C-7 fix
      (a) of the N-9 change's mechanical check - the 10h set's guards no longer stop the 14h reading; his two
      readings confirmed, "a: confermo le due letture (Recommended)".) No MMIO read is added: the 14h reading is the
      10h set's dwords after the first, plus the witness, all read already.
      The rate is computed by a loop of at most three multiplications by 1,000 in 64 bits (no table, no division: U4,
      U3). The Speed IDs are kept in usbh_state; the up record's psic= is unchanged.
  W6  CONFIG.MaxSlotsEn = 8.
  W7  DCBAA (page 0) entry 0 = scratchpad array or 0; the array (page 1) filled; all cleaned (usbh_hw_clean); DCBAAP low
      then high (32-bit accesses, low dword first, p.337/389/396).
  W8  the command ring (page 3): TRB 127 = a Link TRB to page 3 with Toggle Cycle 1; TRBs 0-126 zero (cycle bit 0, so the
      controller, whose cycle state starts at RCS = 1, sees nothing produced); the producer cycle starts at 1, and the Link
      TRB's cycle bit is written with the producer cycle when the enqueue reaches it, after which the producer cycle
      toggles [CONV; Gate 3 re-reads xHCI §4.9.2's ring-management rules and cites them]; cleaned; CRCR = page 3 | RCS 1
      (low, high).
  W9  ERST (page 2) entry 0 = {page 4, 128}; cleaned; IMAN.IE = 0 (and IP written 1 to clear, RW1C); ERSTSZ = 1; ERDP =
      page 4; ERSTBA = page 2 (P2 SPEC 6 S11's order: ERSTSZ, ERDP, ERSTBA last, low then high).
  W10 readback (ADR-0089 D4.3, carried): DCBAA[0], ERST[0], the command ring's Link TRB read back after civac and compared
      [mem].
  W11 USBCMD = R/S 1, INTE 0, HSEE 0; HCH = 0 bounded 100 ms [run]. The "up" record logged (hciver, slots, ports, csz,
      spb, ppc, the USB 2 port range, slot type, psic, IMAN, USBSTS, w50, usbh_dma's address).
  W12 every USB 2 root port's PORTSC read; PP = 0 with PPC = 1: PORTSC PP written (6.10's PRESERVE rule) and the port's
      timer set 20 ms (p.371); CCS = 1: the port queued as connected (6.10); every change bit found set (CSC among them)
      cleared by the same PRESERVE rule in this initial scan, so a Port Status Change Event already on the ring, or one
      the clear produces, finds the port queued and does not queue it again: a port holds one queue entry at most and a
      device is never enumerated twice (Gate 2 N-7).
  W13 every USB 3 root port's change bits cleared (PRESERVE rule) and an "ss" note logged if CCS = 1.
  W14 stat.state = RUN.

6.3 The poll, usbh_worker_step(ctx) (ADR-0090 D5.4, D7.3): if now - last_poll < 64 us return 0; last_poll = now; polls++;
  if state == START run W0-W14 and return; if the DEAD flag is set (a guard, a start failure) do 6.12 and return 1; read
  ONE line at the event ring's dequeue: usbh_hw_civac of the 64-byte line (dc civac, dsb sy), the 16-byte TRB read;
  usbh_hw_civac again, the TRB read again; the two equal (Gate 2 C-5: each read has its own civac, else both read one
  cached copy); while the
  TRB's cycle == the consumer cycle and fewer than 32 consumed: dispatch it (6.4-6.11), advance (wrap at 128, toggle the
  consumer cycle), civac the next line when the index crosses a line; if any consumed: ERDP = the new dequeue | EHB (bit
  3) = 1. Then the due timers (in deadline order); then the port queue (one enumeration step if the device at the default
  address, if any, has nothing pending); then, once a second, USBSTS (6.12). Return 0. The step never blocks except the
  in-step waits named above.

6.4 Commands (usb_xhci.c): at most one pending. Issue: the TRB written at the command ring's enqueue with the producer
  cycle (cycle bit last, as the dword holding it is written last), cleaned (64-byte line), dsb, DB[0] = 0; the deadline
  1 s (ADR-0090 D13.5; Gate 2 N-6). Completion: a Command Completion Event (type 33) whose Command TRB Pointer equals the pending TRB's address; its
  completion code and Slot ID go to the waiting state machine. Timeout: CRCR.CA (bit 2, RW1S, p.368) = 1, the other bits as
  CRCR's field rules require (p.367-369; Gate 3 re-reads them); the completions "Command Ring Stopped" and "Command
  Aborted" (p.93-94; their codes from Table 6-90, re-read at Gate 3); CRR (CRCR bit 3) = 0 bounded 5 s, else DEAD [cmd]
  ("Software should time the completion of all xHCI commands, including the Command Abort", p.94). After the abort: the
  aborted command's waiter is resolved FROM ITS OWN COMPLETION EVENT (Gate 2 N2-6; xHCI §4.6.1.2, p.93-94): a Command
  Completion Event whose Command TRB Pointer is its TRB, whatever its code, resolves it with that code (a command that
  completed while the abort was asserted completed: "Only if a command is 'blocked' will it be aborted", p.94) - Command
  Aborted meaning failed; if instead a Command Ring Stopped event arrives whose pointer names its TRB and no completion of
  its own has come, it never executed, and is failed (the p.94 note: an abort "between the execution of two commands"
  may post no Command Aborted). Then the next pending command (if any) is written at the enqueue and DB[0] rung, the xHC restarting "at the current Dequeue Pointer value,
  i.e. the TRB following the last command executed (or aborted)" (p.93); CRCR is not rewritten. TRB type codes (Table 6-91, p.470-471): Enable Slot 9 (Slot Type 20:16), Disable Slot 10, Address Device 11
  (BSR bit 9 = 0), Configure Endpoint 12, Evaluate Context 13, Reset Endpoint 14 (TSP bit 9 = 0), Stop Endpoint 15,
  Set TR Dequeue Pointer 16, No Op 23 (used only by T-ENUM's start scenario, never at run time).

6.5 Control transfers (ADR-0090 D7.5; xHCI p.73-74, Table 4-7 p.193): Setup Stage TRB {dword 0: bmRequestType | bRequest
  << 8 | wValue << 16; dword 1: wIndex | wLength << 16; dword 2: TRB Transfer Length 8; dword 3: cycle, IDT (bit 6) = 1,
  type 2 << 10, TRT (17:16) = 3 if wLength > 0 else 0}; Data Stage TRB {buffer = slot page 5's control area; length =
  wLength; type 3; DIR (bit 16) = 1; ISP = 1} when wLength > 0; Status Stage TRB {type 4; DIR = 0 after an IN data stage,
  1 with none; IOC (bit 5) = 1}; written in order, the Setup's cycle bit written LAST (so the controller cannot start a
  partial TD) [CONV], cleaned, dsb; the IN buffer civac'd BEFORE the doorbell (D6.2); doorbell DB[slot] = 1 (DCI 1).
  Completion: the Status TRB's Transfer Event (or an earlier Data TRB's event with a non-success code, or a Short Packet
  event on the Data TRB followed by the Status's); the received length = wLength - the residual of the Data TRB's event;
  the buffer civac'd then read. Timeouts, PER DATA PACKET (ADR-0090 D13.5; Gate 2 B-1 (b), B2-2), with MPS = EP0's Max
  Packet Size and n = ceil(wLength / MPS): to a hub, standard or class, no data stage 50 ms, else the Data TRB 50 ms x n
  then the Status TRB 50 ms (USB 2.0 §11.24.1 p.447); to any other device, no data stage 50 ms, else the Data TRB 500 ms
  x n then the Status TRB 50 ms (§9.2.6.4 p.274); a Short Packet event on the Data TRB starts the Status bound at once.
  Each is the source's own figure (no 5 s overall bound: §9.2.6.4 gives it only for data sent to the device - a reading
  [INF] of §9.2.6.1, p.274, "USB sets an upper limit of 5 seconds as the upper limit for any command to be processed.
  This limit is not applicable in all instances. The limitations are described in the following sections."), AND EACH
  IS CAPPED [CONV] (revision 4, Gate 2 C3-1): the bound used is the LOWER of the per-packet figure (50 ms x n to a hub,
  500 ms x n to any other device, each + 50 ms for the Status TRB) and 10 s - twice §9.2.6.1's 5 s, so a device meeting
  that limit is never cut, while a stuck one holds D8.1's queue at most 10 s a try, 20 s with the retry. Worst case
  disclosed: 2,048 bytes at an 8-byte EP0, n = 256, would be 128 s uncapped. Every bound's clock starts at the
  transfer's doorbell write; the host's own scheduling (the xHC's ring service, the TT's splits) falls inside it;
  on timeout: Stop Endpoint (DCI 1), Set TR Dequeue Pointer to the TRB after the Status TRB (past a Link TRB, cycle from
  the ring's own state: D7.6), the step's retry. The TT quirk (D7.6) runs before the doorbell when ctl.w50 < 0x0138C0, the
  device is full speed and its route is a single non-zero field: read RT + 0 (MFINDEX), wait in-step while bits 2:0 == 0,
  10 us steps, at most 200 us; a wait reaching 200 us increments stat.ttq.
  P3 builds NO request with an OUT data stage; no SET_FEATURE with wValue 2 to a device (TEST_MODE); no SetPortFeature
  PORT_TEST (21); no request with bRequest 12 (SET_AND_TEST) or selectors 10 / 23 (sources_r0568.md §2.1-2.4) - the
  request builder has no path that forms them, and T-ENUM's fake flags any.

6.6 Enumeration, per device (usb_enum.c; ADR-0090 D8), one device past E3 at a time:
  E1  the port's connection seen (6.10); debounce timer 100 ms; a disconnect within it restarts it on the next connect.
      [Revision 6 (A2.1), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A24 as ratified:]
        A24 6.6 E1 (:537): gains "(and at a slot's free, 6.10)".
  E1a the global "default-address" token taken (one holder), BEFORE the reset: a device answers at address 0 from the
      end of its port reset (Gate 2 C-2). A port whose debounce ends while the token is held waits in the queue.
  E2  reset: root port: PORTSC PR = 1 (PRESERVE rule), a Port Status Change Event with PRC within 500 ms [CONV]; PRC
      cleared (RW1C, PED written 0); PED must read 1; speed = PORTSC 13:10. With the USB 2 capability's PSIC != 0, that value must equal W5's HS PSIV, else the device is abandoned (its port disabled first, the token being held; an err record step=E2 cc=0 act=abandon and a note what=speed; A1.3.4, THE SESSION'S CHOICE (A1-v)); with PSIC = 0 any of 1, 2, 3 as before. The Slot Context Speed (E5) of a root-port device is that PSIV. Hub port: H8.
  E3  10 ms (TRSTRCY); the token stays held.
  E4  Enable Slot (slot type from W5); Slot ID mapped to a free worker slot [slot-full -> abandoned, logged]; the slot's
      stat.xfer[slot] zeroed (Gate 2 N-9: a reused slot starts its count at 0; the gone record carries the final count).
  E5  the slot's pages zeroed, civac'd; Input Context: Input Control Context A0 = A1 = 1; Slot Context (D10: route, speed,
      Context Entries 1, root port, parent slot ID and port, MTT 0, Interrupter Target 0); EP0 context (EP Type 4, CErr 3,
      Max Packet Size 8 LS/FS or 64 HS, TR Dequeue = EP0 ring | DCS 1, Average TRB Length 8); cleaned; DCBAA[slot id] =
      Output Device Context, cleaned.
      Speed = the Speed ID of the device's class by W5: a root-port device W5's HS (PSIC != 0) or its PORTSC value
      (PSIC = 0); a hub-port device HS, FS or LS from the hub's wPortStatus (H8: bit 9 LS, else bit 10 HS, else FS; USB
      2.0 Table 11-21) mapped to W5's HS, FS, LS (revision 5, A10).
  E6  Address Device (BSR 0); on code != 1: Disable Slot, Enable Slot, E5 again, one retry (xHCI p.102), then abandoned.
  E7  2 ms (SetAddress recovery). The Output Slot Context civac'd and read: Slot State 2 (Addressed) and USB Device
      Address != 0, else abandoned [H26]; then the addr record (7.2, revision 5 A18b).
  E8  the token released.
  E9  GET_DESCRIPTOR(device, wLength 8); bMaxPacketSize0 in {8, 16, 32, 64} else abandoned; for FS and != 8: Input
      Context A0 = 0, A1 = 1, EP0's Max Packet Size updated; Evaluate Context.
  E10 GET_DESCRIPTOR(device, 18): bLength 18, bDescriptorType 1, else abandoned. VID, PID, bcdUSB, class triple,
      bNumConfigurations kept.
  E11 GET_DESCRIPTOR(configuration, index 0, 9); wTotalLength in [9, 2048] else abandoned; GET_DESCRIPTOR(configuration,
      wTotalLength).
  E12 the walk (D8.3): interface descriptors (type 4: number, alternate, class triple), endpoint descriptors (type 5),
      HID descriptors (type 0x21: wDescriptorLength of its report descriptor), hub class (class 9 at device level or in
      the interface), skipping 9, 10, 11 and unknown types; only alternate 0 of each interface is bound [CONV].
  E13 a hub: H1. Otherwise: for each of the first two HID interfaces with an interrupt-IN endpoint in alternate 0, the
      endpoint chosen (its first interrupt IN); Input Context A0 = 1 (Context Entries = largest DCI), A(DCI) for each,
      their Endpoint Contexts (D11.1); Configure Endpoint; on failure: no SET_CONFIGURATION, abandoned.
      [Revision 6 (A2.3), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A4 as ratified:]
        A4  6.6 E12-E13 (:562-567): E13's "for each of the first two HID interfaces" (:565) -> "for each of the first FOUR HID
            interfaces (class 3) of alternate 0 with an interrupt-IN endpoint, the endpoint chosen (its first interrupt IN) if its
            wMaxPacketSize is at most 512 (else not armed, note what=mpsmax n=<MPS>); a fifth or later HID interface: not armed,
            one note what=ifmax n=<the device's HID interface count> (replacing note if3)". Context Entries = the largest DCI
            armed. (A2.3)
  E14 SET_CONFIGURATION(bConfigurationValue of configuration 0).
  E15 for each armed HID interface: unless the VID:PID is in the dropped list, GET_DESCRIPTOR(HID report, interface,
      min(wDescriptorLength, 2048)); its length and a 32-bit sum logged; a STALL logged as rd=stall; a disconnect within
      1 s of the request: rd=dropped, the VID:PID added to the dropped list (D11.4).
      [Revision 6 (A2.1 rule 2), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A5 as ratified:]
        A5  6.6 E15 (:569-571), REPLACED by:
            "E15 for each armed HID interface: unless the VID:PID is in the dropped list (then "rd=skip"), GET_DESCRIPTOR(HID report,
                interface, min(wDescriptorLength, 2048)). Outcomes:
                - success: its length and a 32-bit sum logged (rdlen=, rdsum=);
                - a failure other than STALL (a timeout, a transaction error), OR - when the device is LS/FS behind a HS hub (its
                  Slot Context's Parent Hub Slot ID != 0) - a STALL (cc 6, after 6.11's control-pipe reset): the wait-for-
                  disconnect: up to 1 s (USBH_DROP_MS) from the request for a disconnect of the device - a disconnect record, or
                  by H9r a connection change on its port. A disconnect within it: rd=dropped cc=<the request's completion code>,
                  the VID:PID added to the dropped list (D11.4; at most 8), the slot removed (reason detach); none by the bound:
                  for a STALL, rd=stall cc=6, the device kept and the next interface asked; for a timeout or a transaction error,
                  revision 5's outcome, unchanged;
                - a STALL from a device NOT behind a TT (a root-port device): rd=stall cc=6 at once, the device kept (USB 2.0 §9.4,
                  PDF p.280: "If an unsupported or invalid request is made to a USB device, the device responds by returning STALL
                  in the Data or Status stage of the request"; the Request Error, §9.2.7, PDF p.275).
                Ground: USB 2.0 §11.17.1, PDF p.392 (three transaction errors through a TT are reflected "as a stall status
                result"). The cost of a genuine STALL behind a TT: 1 s per armed interface, at most 4 s per device, the engine
                serialised meanwhile. (A2.1 rule 2)"
            [DATED CORRECTION, 2026-11-25, draft 2, review B-1: draft 1 cited "§9.2.7, p.280" and "§11.17.1, p.364" (a folio).
            Fixed, not worked around.]
      [Revision 6, 2026-11-25: the delta's A25 (an E15a sending SET_PROTOCOL to the boot-subclass interfaces, N50, K101) is NOT
      APPLIED: his answer to A2-vi, "a: no, niente richiesta in P3 (Recommended)"; P3 sends no HID class request (A2.6 (a)).]
  E16 rings A/B: one Normal TRB each (6.8); the dev record and the if records logged; ndev++.
      [Revision 6 (A2.3, A2.4), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A6 as ratified:]
        A6  6.6 E16 (:572): "rings A/B: one Normal TRB each" -> "rings A-D: one Normal TRB on each armed one"; and after the if
            records, one "ifx" record (7.2) for every alternate-0 interface not armed. (A2.3, A2.4)
  "Abandoned" = the slot removed (6.10's removal), an err record with the step and code, the port left as it is until its
  next connection change - EXCEPT while the device holds the default-address token (E4's slot-full, E6 after its retry,
  E7; any E1a-E8 failure): its port is DISABLED FIRST - a root port by PORTSC PED written 1 (xHCI p.372, under 6.10's
  PRESERVE rule), a hub port by ClearPortFeature(PORT_ENABLE) (23h, 1, 1, port, 0; USB 2.0 p.451) - and only then is the
  token released, so no device is left at address 0 on an enabled port (ADR-0090 D8.1; Gate 2 C2-5). The disabled port
  is re-enumerated only on its next connection change. IF THE DISABLE FAILS (revision 4, Gate 2 C3-5): a hub port whose
  ClearPortFeature(PORT_ENABLE) fails after its one retry, or a hub abandoned while one of its children holds the token
  -> the hub and its whole subtree are abandoned (6.10's removal) and the hub's OWN upstream port is disabled by this
  same rule, recursively up the path, ending at most at a root port's PED write; then the token is released. A root
  port: after PED is written 1, PORTSC is read back; PED still 1 -> DEAD [ped] (6.12), the token never released.

6.7 The hub (usb_hub.c; ADR-0090 D9):
  H1  bDeviceClass 9 or an interface of class 9: SET_CONFIGURATION(1) with the slot Addressed and EP0 alone (D9.3 (1)).
  H2  GetHubDescriptor (bmRequestType A0h, bRequest 6, wValue 0x2900, wLength 71 - the descriptor's largest size for 255
      ports: 7 + 2 x 32 [INF from Table 11-13's variable fields]); bDescLength >= 9 and type 0x29 else abandoned (no
      further request; Disable Slot); bNbrPorts in 1..14 enumerated as below; a hub reporting MORE THAN 14 ports is
      configured (H3, H4) but its ports are not powered and nothing below it is enumerated, a port16 note logged (ADR-0090
      D8.4: agrees with xHCI footnote 106 under either reading; Gate 2 N2-1) [CONV]; wHubCharacteristics; bPwrOn2PwrGood.
  H3  the hub's status endpoint from E12 (the one interrupt IN); Input Context A0 = 1, A(DCI) = 1; Slot Context: Hub 1,
      Number of Ports = bNbrPorts, TTT = wHubCharacteristics 6:5 if HS else 0, MTT 0, Context Entries = DCI; the endpoint
      (Interval by D9.2 / D11.1); Configure Endpoint (D9.3 (3)). On failure: NO request of any kind to the hub; Disable
      Slot; abandoned (D9.3 (4); Gate 2 C-3).
  H4  the hub record logged (nports, chars, ttt, p2pg_ms, protocol, the endpoint's interval, both completion codes);
      nhub++.
  H5  SetPortFeature(PORT_POWER) to every port 1..nports; timer bPwrOn2PwrGood x 2 ms.
  H6  ring A armed on the status endpoint (6.8), length = wMaxPacketSize.
  H7  on a status-endpoint completion: for each set bit n of the bitmap (bit 0 the hub): GetPortStatus(n) (A3h, 0, 0, n,
      4) or GetHubStatus (A0h, 0, 0, 0, 4); ClearPortFeature for each set C_ bit (16..20), ClearHubFeature for C_HUB_*;
      wPortStatus/wPortChange bit 5 masked; the port's change acted on (H9-H11); ring A re-armed after the clears.
      [Revision 6 (A2.1), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A8 as ratified:]
        A8  6.7 H10 (:607): gains "(H9r covers the change that reads connected)". H7 (:599-601): gains "a C_PORT_CONNECTION read at
            H8's GetPortStatus (HR_GPS) is left set by H8 and is acted on by H7's next read of the port, under H9r (the hub
            returns its bitmap whenever 'any of the Status Changed bits are non-zero', USB 2.0 §11.12.4, PDF p.367)".
  H8  reset (the token of E1a taken first): SetPortFeature(PORT_RESET); C_PORT_RESET awaited (H7's path) within 500 ms; ClearPortFeature(C_PORT_RESET);
      PORT_ENABLE (bit 1) == 1 else abandoned; speed: bit 9 LS, else bit 10 HS, else FS; then E3.
  H9  a connection (bit 0 set, C_PORT_CONNECTION seen): E1's debounce, then H8 and E3-E16 with route = the hub's route |
      (port << (4 x the hub's depth)), parent fields by D10.5, root port inherited. A sixth hub in a path: not enumerated, a
      deep note (a hub of more than 14 ports never reaches H9: H2).
      [Revision 6 (A2.1 rule 1), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A7 as ratified:]
        A7  6.7 H9 (:604-606), gains before its text (the name H9r, because "H9a" is already a hypothesis name in section 8, :816,
            :823): "H9r (A2.1 rule 1): a C_PORT_CONNECTION with PORT_CONNECTION 1 and PORT_ENABLE 0 on a port whose child is live
            is a DETACH then an ATTACH: the child's removal queued as by H10 (reason detach; recursively for a hub), an enumeration
            in progress on that port aborted as on a disconnect (E15's wait then ends rd=dropped), then the attach: E1's debounce,
            the enumeration queued at its end once the child is gone, or at the child's free (6.10). With PORT_ENABLE 1 the change
            predates the port's last reset: cleared (H7), a note what=cconn n=<port>, the child kept. Applied on the hub's change
            path and at E15's wait's port read (U7; usb_hub.c HB_W_CLR), which revision 5 acts on only for a disconnect. Ground:
            USB 2.0 §11.24.2.7.2.1, PDF p.459 (C_PORT_CONNECTION is set on an attach or a detach); §11.24.2.7.1.2, PDF p.456
            (PORT_ENABLE set only by a reset, cleared by 'Disconnect detection')."
            [DATED CORRECTION, 2026-11-25, draft 2: draft 1 named the rule H9a, a name section 8 already uses (review B-4's
            re-reading), gave no enable condition (C-1) and cited "p.431" (a folio, B-1). Fixed, not worked around.]
  H10 a disconnect (bit 0 clear with C_PORT_CONNECTION): the device below the port removed (6.10), recursively for a hub.
  H11 over-current (bit 3 / C_PORT_OVER_CURRENT): a port record ev=oc; the port is not re-powered (D9.8).
  H12 ClearTTBuffer (23h, 8, wValue per Table 11-18 = endpoint number | device address << 4 | type << 11 | direction << 15,
      bits 14:13 zero, wIndex 1, wLength 0) to the parent HS hub after a halted control pipe of a LS/FS child (6.11). For
      EP0: endpoint number 0, type 0, device address = the Output Slot Context's USB Device Address, direction = that of
      the stage whose transaction failed, from the TRB the failing Transfer Event names: 0 for the Setup TRB or an OUT
      stage, 1 for an IN Data TRB or an IN Status TRB (ADR-0090 D9.7; USB 2.0 p.452; Gate 2 C-4). E.g. address 5, an IN
      data stage: wValue 0x8050.
  H13 a multiple-TT hub (protocol 2): nothing different (alternate 0, MTT 0; no SET_INTERFACE).
  H14 a hub request that STALLs: one retry, then the hub is abandoned with its subtree.

6.8 Interrupt endpoints: one Normal TRB {buffer = the ring's report area; length = Max Packet Size (<= 1,024); IOC 1, ISP 1;
  type 1} at the ring's enqueue, cleaned; the report area civac'd; DB[slot] = DCI. On its Transfer Event (Success or Short
  Packet): civac, the length kept (= requested - residual), stat.xfer[slot]++ (hubs: the bitmap acted on, H7), a new TRB
  at the next enqueue (past the Link, cycle toggled), doorbell. On another code: 6.11.
  [Revision 6 (A2.3, A2.4), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A10 as ratified:]
    A10 6.8 interrupt endpoints (:618-621): "the ring's report area; length = Max Packet Size (<= 1,024)" -> "its ring's 512-byte
        report area (A..D); length = Max Packet Size (<= 512)"; the completion count n per pipe kept (for epst). (A2.3, A2.4)

6.9 The Interval (D11.1) as one pure function usbh_ival(speed, bInterval): FS/LS: v = bInterval x 8; i = floor(log2(v));
  clamp to [3, 10]; HS: clamp(bInterval, 1, 16) - 1. A HS hub status endpoint with bInterval 0xFF: 12 first (D9.2), so 11.
  T-INTV (section 11) proves it over 1..255 and the HS values against the hand table: 1 -> 3, 2 -> 4, 3 -> 4, 4 -> 5, 8 ->
  6, 10 -> 6, 16 -> 7, 32 -> 8, 64 -> 9, 128 -> 10, 255 -> 10 (2040 -> 10 by the clamp); HS 1 -> 0, 4 -> 3, 12 -> 11, 16 ->
  15, 0xFF (hub) -> 11.

6.10 Ports, hot-plug and removal (D12):
  Root ports: a Port Status Change Event (type 34, Port ID dword 0 31:24) -> PORTSC read -> the change bits written back as
  1 (RW1C) with PRESERVE = the RWS fields PLS (8:5, ignored unless LWS = 1, p.374), PP (9, p.375), PIC (15:14, p.376), WCE,
  WDE, WOE (25-27, p.379), and with PED (1), PR (4), LWS (16, "RW", p.376) and every RW1C change bit (17-23) written 0
  except the ones being cleared -> CCS acted on.
  Every PORTSC write is (read & PRESERVE) | intended (T-ENUM checks every write against this rule).
  Removal of a worker slot: if it is a hub, its children first (deepest first); each running endpoint: Stop Endpoint (code
  1 or 19 accepted); Disable Slot; DCBAA[slot id] = 0, cleaned; the slot's six pages zeroed and civac'd; the map entry
  freed; the gone record (reason detach, abandon or parent); ndev or nhub decremented. A Transfer Event naming a free slot:
  stat.late++, dropped. The internal hub's own disconnect: the whole tree removed (D12.5).
  [Revision 6 (A2.1), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A9 as ratified:]
    A9  6.10 (:629-639): root ports (:630-633) gain "A Port Status Change Event whose PORTSC has CSC = 1, CCS = 1 and PED = 0 on
        a port whose child is live: H9r's rule (CSC = 'Change in CCS', xHCI Table 5-27, p.376; PED 'shall automatically be
        cleared to 0 by a disconnect event', p.372); with PED = 1: as H9r's enabled case". The removal of a worker slot
        (:635-638) gains: "its pipes' n cleared and the queued jobs naming it dropped (usbh_job_purge, Gate 3's G3-F7,
        unchanged); then, ONLY IF THE REMOVAL IS H9r's (reason detach, queued by rule 1), if the port it held reads connection
        1 with its debounce over, not queued and now without a child, the port's J_ENUM is queued (the debounce's end is
        one-shot: A2.1); an abandon's, a parent's or a disconnect's removal queues nothing (an abandoned device's port is left
        as it is until its next connection change, T6; review attempt 2 C-1); if the slot's enumeration had ended rd=stall on
        some interface and its pipes counted zero reports, and the removal is H9r's, its VID:PID is added to the dropped list
        (the late drop, THE SESSION'S CHOICE (A2-vii))". And: "no J_REMOVE is queued for a child whose J_REMOVE is queued or
        is the running job (idempotence)". (A2.1)

6.11 Error recovery (D13):
  - Interrupt IN, code 4 (Transaction), 36 (Split Transaction), 3 (Babble), 6 (Stall) - 23 (Missed Service) is counted
    only, no halt [Gate 3 re-reads whether Missed Service halts the ring, p.181-183]: xHCI p.116's "reset a pipe" WHATEVER
    THE CODE (Gate 2 C-1): Reset Endpoint (TSP 0); ClearFeature(ENDPOINT_HALT, the endpoint address) to the device (it
    resets the device's toggle, as TSP 0 resets the host's); Set TR Dequeue Pointer to the next TRB with the ring's cycle
    (D7.6); re-arm. No ClearTTBuffer (an interrupt endpoint is periodic, p.451). More than 3 resets of one endpoint in 10 s:
    disarmed, err record act=disarm.
    [Revision 6 (A2.2), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A11 as ratified:]
      A11 6.11 (:640-652): unchanged but one sentence after its first bullet (:641-646): "The parent port is not read on cc 36 /
          cc 4 before the reset (A2.2, THE SESSION'S CHOICE (A2-ii)); a departed device's dead pipe is removed with its slot by
          H9r or H10." (A2.2)
  - Control (EP0), every halting code (6, 4, 36, 3): Reset Endpoint (TSP 0); for a LS/FS device behind a TT, ClearTTBuffer
    (H12) to its parent HS hub - a STALL included (ADR-0090 D9.7, Gate 2 C2-7: harmless, "a functional no-operation" for
    an unbuffered transaction, USB 2.0 p.452, and one rule for every halt); Set TR Dequeue Pointer to the next free TRB.
    Then, for code 6, a Request Error (USB 2.0 p.280): the request's caller is told "stall" (no ClearFeature); for codes
    4/36/3, the step's one retry.
  - Event Ring Full (a Host Controller Event, type 37, code 21): a note erf; nothing else (6.3's ERDP write empties it).

6.12 DEAD (D13.6, D13.7): the why is one of: dma, caplen, bar, cnr, unreadable, hch, hcrst, pagesize, slots, spb, xecp,
  usb2, psic, mem, run, cmd, hse, hce, halted, guard, ped (C3-5). (Revision 5, A11: psic now means A1.3.3's failures (no single symmetric 480 Mb/s PSI, or a PSI defining LS or FS); xecp also the PSI dwords crossing the capability's extent.) The worker: R/S = 0 only if, in this order, caplen passed W1, USBSTS
  read now != 0xFFFFFFFF with CNR = 0, USBCMD read now != 0xFFFFFFFF with HCRST = 0; then HCH bounded 100 ms (an all-ones
  read is "unreadable", never HCH = 1); stat.dead_why, stat.state = DEAD; a dead record {why, rs=done|skipped,
  hch=0|1|unreadable}; returns 1 for ever.
  CORE 0's DISABLE (ADR-0090 D13.7; Gate 2 C-10), usb0_status_field at each status line, one latched flag
  [DATED CORRECTION, 2026-11-24, G3-F1 a (3.3 (d), (e)): the triggers below are latched in usb0_status_field; the link read, the
  marker, the Command write and every line of this paragraph run in usb0_after_status, just after the status line's newline]
  disable_due set by the first of: (a) stat.state == DEAD (read under the seqlock); (b) start = 2 with the notify-sent flag set (B6, A1.1)
  (set in usb_boot_run, which writes Command = 0 at once if the link is up; if the link is down, the flag stays and
  the status line carries on below: Gate 2 C2-1); (c) core 3's fault latched in its smp late area (the same word core 0
  reads for " smp=", ADR-0074 D10; core 0 already reads it at this status line); (d) ONLY WITH ctl.start == 1 (C2-1):
  stat.polls equal at three consecutive status lines whose stat reads were not torn (a torn read is neither equal nor
  different; that line is skipped in the count) while stat.state != DEAD. Core 3 publishes stat (polls included) once a
  second in RUN - with its once-a-second USBSTS read - and at every state change; during START only at START's entry and
  end, START being one step of up to about 4.2 s (revision 4, Gate 2 N3-2). While disable_due and not done: read the
  link (STATUS & 0x30 == 0x30, through pcie_rpi4); up -> the marker "[USBH] > D disable" and uart0_tx_flush, IMMEDIATELY
  BEFORE the Command write (Gate 2 N2-8; placed after the link reads up, as ADR-0090 D13.7 says: revision 4, C3-6; so no
  marker and no flush at a pending status line), then Command = 0 through configuration space, read back, done = 1, the line
  "[USBH] boot disable cmd=0x%08x why=<dead|start2|fault|stalled>"; down -> "[USBH] boot disable pending why=<...>
  link=down", printed only when the pending state is entered or its link reading changes (C2-1), and try again at the
  next status line. With start = 2 before the notify-sent flag is set (a FAIL of B1-B5) there is nothing to disable and disable_due is never set: no notify, so no handler has touched the device [INF from D-6]. Core 0 never touches the xHCI's registers in any
  case. Once done, never again.

6.13 THE EPST SNAPSHOTS (new in revision 6; A2.4 (2), THE SESSION'S CHOICE (A2-iii)):
  [Revision 6 (A2.4), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A12 as ratified:]
    A12 New 6.13 THE EPST SNAPSHOTS (A2.4 (2)), after 6.12 (:654-678): "At core 3's times 60 s, 120 s, ..., 600 s from its start
        (its own counter, the first poll after each), for every armed interrupt pipe of every used slot, in slot then ring
        order: usbh_hw_civac of the pipe's Output Endpoint Context (one 64-byte line), then one epst record {slot, DCI, EP
        State (dword 0 bits 2:0, xHCI Table 6-8, p.413), the ring's enqueue index, n, the last completion code, and the TR
        Dequeue Pointer's low dword (dword 2 & ~0xF, p.416) as INFORMATION ONLY: undefined unless EP State is 2 (Halted) or 3
        (Stopped), Table 6-10, p.416}. At most 32 records a snapshot, drained at 5 to 7 a status line (D14.3's 512 bytes). No
        MMIO read." THE SESSION'S CHOICE (A2-iii).
        [DATED CORRECTION, 2026-11-25, draft 2, review B-2, C-7. Fixed, not worked around.]


7. THE S2 LOG FORMAT (fixed before the sitting; the reader of section 8 and T-READ2 hold it)
-----------------------------------------------------------------------------------------

7.1 Core 0's boot lines (at initialisation, in this order; values hex 0x%08x unless named; decimals plain):
    [USBH] > B<n> <text>                         (markers, flushed before each risky access)
    [USBH] boot rc pre swinit=0x%08x t_us=<n>                       (S0: P2 SPEC5 L2's keys, no isr_a)
    [USBH] boot rc reset swinit=0x%08x hdbg=<0x%08x|none> ok=<0|1>  (S1: L3's keys; hdbg=none ok=0 before FAIL B1)
    [USBH] boot rc released rev=0x%08x status=0x%08x hdbg=0x%08x miscctl=0x%08x id=0x%08x class=0x%08x hdr=0x%08x t_us=<n>   (S1r: L3r's keys)
    [USBH] boot rc <the readbacks of S2-S5: the names and values P2 SPEC5's L4-L7 print, same keys>
    [USBH] boot link=<up|down> t_us=<n> speed=<n> width=<n>
    [USBH] boot dev id=0x%08x w50pre=0x%08x t_us=<n>
    [USBH] boot notify form=<A|B> code=0x%08x tagw=0x%08x id=0x%08x w50=0x%08x cmd=<0x%08x|none> evidence=<0|1> pre=<0|1> link=<up|down|bounced> rc=<same|diff:<names>>
    [USBH] boot bar0 cmd0=0x%08x/0x%08x pcie=<0x%08x|-> size=<0x%08x|-> cmd=<0x%08x|->
          (cmd0 = the pre-sizing write and its readback, 6.1 B7. Printed once the pre-sizing write is made, after B7
          ends or FAILs; every value not reached "-" (e.g. "bar size": "boot bar0 cmd0=0x00000000/0x00100000 pcie=-
          size=<the sized value> cmd=-", then "boot FAIL B7 reason=bar size"); not printed at all on B7's "link lost"
          before that write (REV C-7). Revision 5, A16.)
    [USBH] boot start=<1|2>                       (the last boot line)
    [USBH] boot FAIL B<n> reason=<...> t_us=<n>  (before start=2, only on a FAIL)
    [USBH] boot disable cmd=0x%08x why=<dead|start2|fault|stalled>   (after a FAIL past the notify, or at a status line, 6.12; A1.1)
    [USBH] boot disable pending why=<...> link=down                   (6.12, on entering the pending state or a change)
    [USBH] > D disable                                                (6.12's marker, after the link reads up, just before the Command write: C3-6)
7.2 The records, printed by core 0 from logw as "[USBH] <type> t=<ms> <fields>" (t = ms since core 3's start; 32-byte
  packing in brackets: a = u16, b..f = u32):
    up    hciver=0x%04x slots=<n> ports=<n> csz=<0|1> spb=<n> ppc=<0|1> usb2=<first>-<last> stype=<n> psic=<n> iman=0x%08x usbsts=0x%08x w50=0x%08x dma=0x%08x
          [a hciver; b slots | ports << 8 | csz << 16 | ppc << 17 | spb << 20; c usb2 first | last << 8 | stype << 16 | psic << 24; d iman; e usbsts; f w50] (dma from a second up record, "up2 dma=")
    psi   psic=<n> d=<0x%08x[,0x%08x...]> past=<0x%08x|-> hs=<n|-> fs=<n|-> ls=<n|-> at=<10|14|->
          [a psic | nlogged << 4 | haspast << 7 | hs << 8 | fs << 12; b..e the logged PSI dwords (at most four), then
          past; f ls | at14 << 4 (at=: the reading the HS PSIV came from, his N-9 b)] (only when the USB 2 capability's PSIC != 0; written at W5 after the selection, before DEAD is declared (N-10), so it precedes a
          "dead why=psic"; past only when fewer than four dwords are logged and it lies inside the extent; "-" for a
          value not found; A1.5)
    addr  slot=<s> addr=<n> speed=<ls|fs|hs> sctx=<n> port=<root=<p>|hub=<s>.<p>>
          [a addr; b sctx | class << 4 (1 FS, 2 LS, 3 HS); c hub slot | port << 8 | hub-flag << 15] (written by core 3 at
          E7 when the Output Slot Context reads Addressed with a non-zero USB Device Address; sctx = the Slot Context
          Speed written at E5; A1.5, REV C-2: the dev record of E16 is absent for a device addressed and then lost
          before configuration, the Competition Pro's rd=dropped path among them)
    port  <root=<p>|hub=<slot>.<p>> ev=<connect|disconnect|reset|enable|oc|debounce> speed=<ls|fs|hs|ss|-> st=0x%04x ch=0x%04x
          [a port | hub-flag << 15; b status; c change; d ev code | speed << 8]
    dev   slot=<s> id=<slot id> addr=<n> speed=<ls|fs|hs> root=<r> route=0x%05x parent=<s>.<p>|- vid=0x%04x pid=0x%04x bcd=0x%04x cls=<c>/<s>/<p> mps0=<n> cfg=<n> len=<n>
          [a vid; b pid | bcd << 16; c route | speed << 20 | root << 24; d parent slot | parent port << 8 | addr << 16 | id << 24; e class triple; f mps0 | cfg << 8 | len << 16]
    if    slot=<s> if=<n> cls=<c>/<s>/<p> ep=0x%02x mps=<n> bint=<n> ival=<n> ring=<A|B|-> ce=<cc>
    hub   slot=<s> nports=<n> chars=0x%04x ttt=<n> p2pg_ms=<n> proto=<n> ival=<n> cfg_cc=<n> ce_cc=<n>
    hid   slot=<s> if=<n> <rdlen=<n> rdsum=0x%08x|rd=dropped|rd=stall|rd=skip>
    gone  slot=<s> reason=<detach|abandon|parent> xfer=<the slot's final count>
    err   slot=<s> step=<E<n>|H<n>|X> cc=<n> try=<n> act=<retry|abandon|reset|disarm|stall>
    note  what=<ttq|debounce|late|erf|ss|psic|deep|port16|cfglong|if3|speed|psi14> n=<n>
    dead  why=<...> rs=<done|skipped> hch=<0|1|unreadable>
    lost  n=<n>                                    (core 0, when stat.lost has grown since its last line)
  Every record line ends " #<seq>" (the record's sequence number) [CONV], so G1 can see a gap that no lost line explains.
  [Revision 6 (A2.1, A2.3, A2.4), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A13 as ratified:]
    A13 7.2 the records (:701-727):
        - if (:719): "ring=<A|B|C|D|->" (was A|B|-);
        - hid (:721): "<rdlen=<n> rdsum=0x%08x|rd=dropped cc=<n>|rd=stall cc=<n>|rd=skip>" (the completion code of the request
          in a word these outcomes leave unused; review C-3);
        - NEW ifx: "ifx slot=<s> if=<n> cls=<c>/<s>/<p> neps=<n> ep=<0x%02x|-> attr=<0x%02x|-> mps=<n|-> bint=<n|->"
          [a if | neps << 8; b class triple; c ep | attr << 8 | bint << 16; d mps]; the endpoint fields "-" when neps = 0 or
          ep = 0 (review N-3);
        - NEW epst: "epst slot=<s> dci=<n> st=<0-7> enq=<n> n=<n> cc=<n> deq=0x%08x" [a dci | st << 8; b deq; c enq; d n; e
          cc]; deq printed last, as information (A12);
        - note (:724) what= gains ifmax, mpsmax, cconn; if3 kept in the grammar for revision-5 captures, never written in
          revision 6.
        (A2.1, A2.3, A2.4)
7.3 The status field (after fc_status's flip block, ADR-0090 D14.3):
    " usb: st=<start|run|dead|none> dev=<n> hub=<n> ev=<n> cmd=<n> err=<n> lost=<n> late=<n> polls=<n> ttq=<n> stk=<n> x=<s>:<n>[,<s>:<n>...]|x=-"
  "none" when ctl.start = 2; " usb: torn" when the seqlock read exhausts its 8 tries. Then the drain: while records remain,
  [DATED CORRECTION, 2026-11-24, G3-F1 a (3.3 (e)): "then" = in usb0_after_status, just after the status line's newline, after
  the lost line and 6.12's disable; the text above is not removed]
  the 512-byte budget is not spent, and uart0_tx_room() >= 1,024 + the next line's length, one record line.
  rule_l_reader.py (releases/R0558_Spooky_Core0/tests/target/) and every key=value reader are run on a synthetic status
  line carrying the field at Gate 3 and must read it unchanged (T-READ2 (d)).


8. THE SITTING'S READER (releases/R0568_USB_Enumeration/tests/target/read_s2.py)
--------------------------------------------------------------------------------

Usage: python3 -I -B read_s2.py <capture> --demo si|no [--s1 <S1 capture, or the stacked visit's boot-1 capture>]
       [--s1-reader <that release's read_s1.py>] [--cck SAME|DIFFERS] [--selftest].
Reads the capture (r0568_s2_usbhost.log), strips CR, and prints one line per row:
    <row> <PASS|FAIL|CONFIRMED|REFUTED|NOT-REACHED|INFO> <meaning, with the values>
then "S2 VERDICT PASS", "S2 VERDICT FAIL (<rows>)", "S2 VERDICT INVALID (<reason>)" or "S2 VERDICT VOID (<row>: <its FAIL
detail> | rests on <part> <REFUTED|NOT-REACHED> at boot 1[; ...])" (revision 4, Gate 2 N3-5: parts, not hypotheses). Exit codes 0 PASS, 1 FAIL, 3 INVALID, 4 VOID, 2 a malformed capture (with "S2 VERDICT INVALID (malformed at line <n>)" printed first: for the sitting a malformed capture
IS INVALID, R0567's C-11 form).
  INVALID when: no "[USBH] boot start=" line; two "=== Aminds IMAGE" lines (a reboot); the banner lacks " usb-host=on" or
    " flip-core=on" (the wrong image); the capture ends before 120 s of Amiga time with no FATAL and no marker as its last
    [USBH] line (a lost capture); G1 malformed.
  G1  grammar: the boot lines in 7.1's order (markers interleaved), then records and status lines; every [USBH] line
      parses by 7.2; record seq strictly increasing, every gap explained by a lost line; every status line after the
      first carries " usb:".
      Revision 5 (A21): the boot lines of 7.1 (the bar0 line's "-" values included), and "boot disable ... why=start2"
      between "boot FAIL" and "boot start=2" (A1.1); the psi record before the up record or before "dead why=psic"; an
      addr record before its device's dev record, if any; every record of 7.2 as revision 5 gives it.
  B1  no "[SMP] FATAL"; core 3 reports no fault in the smp status field (fault=none or its absence for core 3, the field
      as ADR-0074 D10 prints it); no "WARNING flip-mbox", no other WARNING of the flip core.             PASS rule
  B2  the machine ran: status lines through t >= 120 s, ratio present in each (the existing status grammar).  PASS rule
  P1  the PCIe path and the VL805's firmware as at S1: link=up, id=0x34831106, evidence=1, start=1; with --s1, w50 and the
      notify form equal to S1's (else INFO "differs from S1: <...>").                                       PASS rule
  C1  the controller: an up record; st=run from the first status line after it to the last; no dead record.  PASS rule
  C2  the worker alive: polls grows in every status window IN WHICH st=run (a window with st=dead or start is not
      counted: revision 4, Gate 2 B3-1) (INFO: polls per Amiga second, against 13,184 expected).               PASS rule
  C3  stk <= 4,096 at the last status line (U12).                                                            PASS rule
  T1  the internal hub: a dev record with cls 9/*/* on a root port at hs, and its hub record with ce_cc=1.   PASS rule
  T2  the three devices: THREE DISTINCT HID DEVICES (distinct slots alive at once, each with at least one if record of
      class 3), each a dev record behind the hub (parent = the hub's slot, route = its port), with address, speed and
      VID:PID; fewer than three: FAIL naming the count (Gate 2 C-12: a boot-protocol mouse is not assumed). The names
      are INFO: keyboard = an if of 3/1/1, mouse = 3/1/2, joystick = VID:PID 0079:181C or the remaining one; the reader
      prints which it guessed and why. T3-T5 use the joystick as named here (0079:181C if present, else the device he
      unplugged: the one with a gone record of reason detach).                                                PASS rule
      [Revision 7 (R7.0, R7.2), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.0, R7.2 as ratified:]
        R7.0  WHAT WIDENS AND WHAT IT DOES NOT COVER, said plainly (reviews R-2, S-5).
              Revision 6 tied the replug to the unplugged joystick by one thing: the same VID:PID. Revision 7 adds two more
              record-borne links (R7.2 (b) and (c)):
              - the device's re-enumeration on its own port after a fold;
              - a skipped report descriptor tied to the boot's single drop of an unrecorded identity.
              T3 sums a device's count over its whole lineage. Without one of these links nothing is tied. His word ("stesso
              joystick") corroborates the link but is not one of them: the reader decides on records alone.
              What T3-T6 require of a device does not change:
              - count > 0;
              - an unplug at t > 20 s;
              - a re-enumeration with reports;
              - not abandoned.
              T4 is made STRICTER: the unplug must show a disconnect record, so a fold cannot pass for an unplug (R7.4).
              Limits that stay:
              - Link (a) cannot tell two identical devices apart. The sheet attaches one of each, and two instances of one lineage
                alive at once FAIL T2 (R7.2).
              - Link (c) cannot tell which device a skip belongs to when the boot holds more than one candidate drop, or when
                records were lost before the skip, so it then ties nothing.
              - Every enumeration read here is behind the single hub of T1 (the VL805's internal hub). The sheet attaches nothing
                to a root port.

        R7.2  T2's devices and names (:875-880). Replace "The names are INFO: keyboard = ... (0079:181C if present, else the
              device he unplugged: the one with a gone record of reason detach)." with:
              "DEVICES ARE LINEAGES.
              Records are ordered by their position in the capture, not by t (S-8).
              An ENUMERATION is an addr record behind the hub, together with its slot's later hid, dev and gone records. It ends
              at the first gone record or the next addr record for that slot (read_s2.py enumerations(), :168-181). An
              enumeration with a dev record is an INSTANCE, with its VID:PID. An instance is ALIVE from its addr record
              (inclusive) to the end of its enumeration (exclusive), or to the capture's end.
              Two enumerations belong to the same lineage when one of these links joins them:
              (a) THE SAME VID:PID: two instances with equal VID:PID. This is revision 6's link.
              (b) A FOLD ON ONE PORT. On port P there is a port record that H33 reads as folded (read_s2.py folded(), :192-194:
                  connected, not enabled, C_PORT_CONNECTION). Enumeration A was live on P at that record, and its gone record
                  (reason detach) comes after it. Enumeration B is the next addr record on P after A's gone record. Between the
                  folded record and B's addr record there is NO connect or disconnect record on P (H33's own condition, :238-241).
                  This is the device re-enumerating where it is, as at S2b #29-#33. A real unplug logs a disconnect record and
                  breaks this link (S-4).
              (c) A SKIP TIED TO THE SINGLE CANDIDATE DROP. All three of these must hold:
                  - B is behind the hub (as every enumeration here) and ANY of its hid records is rd=skip;
                  - B's VID:PID is that of NO earlier instance (otherwise (a) decides);
                  - before B, the capture holds EXACTLY ONE candidate enumeration A.
                  A CANDIDATE is an enumeration behind the hub with no dev record, whose hid record is rd=dropped or rd=stall,
                  and whose enumeration ended with a gone record (reason detach). Then B joins A's lineage.
                  Why "candidate" (S-2): rd=skip means that B's VID:PID is on the drop list (usb_enum.c usbh_enum_e15_next,
                  :895-912). The list gains entries in three places (usbh_drop_add, :1226 and :1266 on an rd=dropped; :573 on the
                  late drop after an rd=stall). An enumeration with a dev record leaves its VID:PID in the records, and link (a)
                  then ties any skip that matches it. Only an enumeration WITHOUT a dev record can have put an unrecorded VID:PID
                  on the list, and that is what a candidate is. With two or more candidates, (c) ties nothing.
                  Corners (U-6):
                  - A candidate ties at most ONE enumeration, the first B that meets the conditions. Once it has tied one, it is no
                    longer counted, so a later skip of another unrecorded VID:PID meets "exactly one" only if a new candidate has
                    appeared.
                  - If, before B, any status line reports lost > 0 or any "[USBH] lost" record appears, (c) ties nothing: a lost
                    record could have been a candidate.
              Lineages are the closure of these links. A lineage is an HID lineage when one of its instances has an if of class 3
              behind the hub (parent = the hub's slot).
              Names, INFO as in revision 6:
              - keyboard = the HID lineage with an if of 3/1/1. It takes precedence: a lineage with both 3/1/1 and 3/1/2 is the
                keyboard (R-5).
              - mouse = the HID lineage with an if of 3/1/2 that is not the keyboard.
              - joystick = the HID lineage containing an instance of 0079:181C. If there is none, the HID lineage, other than the
                keyboard and the mouse, that meets THE UNPLUG CONDITION: an instance whose gone record (reason detach, t > 20 s)
                is preceded on its port, after its addr record, by a port record ev=disconnect. This condition is defined here
                once, and R7.4's T4 applies it to the joystick lineage (U-7, MC-6). If several lineages meet it, the first by
                first addr record is taken. If there is none of those either, the first remaining HID lineage,
                by its first addr record, as revision 6.
              - Any other HID lineage is 'device <its VID:PIDs>', as revision 6 (the non-boot mouse).
              T2 PASSES when:
              - at some record position, instances of three distinct HID lineages are alive at once; AND
              - no lineage has two instances alive at once.
              If a lineage has two instances alive at once, T2 FAILs "<lineage>: two instances alive at once (<VID:PIDs>)": that is
              two identical devices joined by (a), which the sheet does not attach.
              The reader prints each HID lineage with its VID:PIDs and the links (a)/(b)/(c) that joined it."
  T3  reports: for each of the three devices, its count > 0, a device's count being the sum over its slots of the gone
      record's xfer= for a slot it left and the last status line's x= for a slot it holds (stat.xfer is zeroed when a
      slot is allocated, so a reused slot never carries another device's count: Gate 2 N-9). Zero for one: FAIL naming
      it (he used all three).                                                                                PASS rule
      [Revision 7 (R7.3), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.3 as ratified:]
        R7.3  The three devices: T3, T6 and H23 (:881-884, :889-890; read_s2.py `three` :394).
              THE THREE DEVICES ARE THE FIRST THREE HID LINEAGES, by first addr record. They are lineages, not the first three
              VID:PIDs. At S2b `ids[:3]` left the replugged 0079:181c out (R-3). The names stay INFO, so a non-boot mouse is one of
              the three under its 'device <id>' name (S-1, as revision 6).
              - T3: a device's count is the sum over its lineage's slots, by the per-slot rule: a gone record's xfer= for a slot
                it left, and the last status line's x= for a slot it holds.
              - T6: covers every instance of the three lineages.
              - H23: prints the same counts.
  T4  the unplug: a gone record (reason detach) for the joystick's slot at t > 20 s.                         PASS rule
  T5  the replug: after T4's record, a new enumeration - a dev record with the joystick's VID:PID (or, without one, its
      class triples) - and its reports after the replug > 0 (its new slot's count). The hub port it lands on is NOT a
      PASS condition (that is H22's own fact: Gate 2 C-12); a different port is read in H22's row.         PASS rule
      [Revision 7 (R7.4), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.4 as ratified:]
        R7.4  T4 and T5 (:885-888).
              - T4: "the joystick lineage meets THE UNPLUG CONDITION (R7.2): a gone record (reason detach) at t > 20 s for one of
                its instances, with a port record ev=disconnect on its port between that instance's addr record and its gone
                record". This is STRICTER than
                revision 6 (S-5): a fold, which logs no disconnect, cannot pass for the unplug. At S2b it is #47 before #48.
              - T5: "after T4's gone record, an instance of the joystick lineage with a later addr record, and that instance's
                reports > 0".
              The hub port is still not a PASS condition (H22). Revision 6's "(or, without one, its class triples)" is retired:
              an instance always has a VID:PID, and the lineage's links make the tie.
  T6  none of the three abandoned (no gone reason=abandon for their slots; err records with act=retry that succeeded are
      INFO).                                                                                                 PASS rule
  U7  the Competition Pro: "rd=dropped" -> INFO "dropped after report descriptor (U7: as on the Pico)"; a rdlen -> INFO
      "answers its report descriptor on the VL805 (rdlen=<n>)"; absent (another joystick) -> NOT-REACHED.
  L   rule L on Spooky Town: rule_l_reader.py's reading (lead_min_us >= -5,000 in every window) - INFO by default
      (R-USB-RULEL-S2); a PASS rule when --cck DIFFERS (ADR-0090 D15.2, D16.3).
  D   his report: --demo si -> PASS; no -> FAIL "demo" (core 3 disturbed the machine).
  CMDN INFO the notify's effect on the device's Command register: the notify line's cmd=, bits 1-2 printed ("11" at
       S1 and S1b, D-6); "not applicable" with cmd=none.
  CMD0 INFO the pre-sizing write's readback (bar0 line's cmd0= read half), bits 1-2 printed ("00" expected; S1b
       0x00100000); not a verdict term (89A1.11 (a.2)'s reading).
  PSI  INFO the psi record: psic, the dwords, past, hs, fs, ls; "absent (PSIC = 0)" when there is none.
  H18-H31 each CONFIRMED / REFUTED / NOT-REACHED (or NOT SEPARABLE: H20, H31; INFO "mixed": H31) by ADR-0090's register's S2 check column, with the values; none is a PASS
      rule (the verdict is the rows above). H22: CONFIRMED when each device's hub port matches the socket of the plan
      (upper black, upper blue, lower black, then lower blue) one to one and the replug lands on a different port;
      REFUTED otherwise, with the ports printed.
      H30: CONFIRMED when the psi record has psic=1 and its dword at 10h is symmetric, 480 Mb/s, PSIV 3, hs=3 (other
      fields printed, not judged); REFUTED otherwise, the values printed, with TWO SIGNATURES (the first by his N-9 b):
      'REFUTED (at 14h, tolerated by N-9 b)' when the psi record has at=14 and a note what=psi14 (the controller runs;
      C1 judged as usual); 'REFUTED (dead)' when 'dead why=psic' follows a psi record (C1 then FAILS).
      H31: each LS/FS device is a hub-port reset record 'port hub=<s>.<p> ev=reset speed=ls|fs'; the records up to the
      next reset record belong to it (D8.1). CONFIRMED when every LS/FS device has its addr record (sctx 1 for FS, 2 for
      LS). 'H20/H31 NOT SEPARABLE' - printed on BOTH rows, H20's and H31's, with the meaning 'the VL805 refusing the
      convention (H31), not routing by the Route String (H20), the TT path (H23) or the TT parent fields (D10.5): one
      observation, no separator' (his C-1 a; R0567's 'H8/H9b NOT SEPARABLE' form) - when NO LS/FS device has an addr
      record, at least one is abandoned at E6 after its retry (err step=E6 try=2 act=abandon, then gone
      reason=abandon), and the hub's own addr and hub records are present: THE SIGNATURE (T2 then FAILS). INFO 'mixed'
      otherwise, each LS/FS device listed: addressed, abandoned at E<n>, or detached (A1.6).
  V   THE STACKED CASE (ADR-0090 D15.5; Gate 2 C-11), only with --s1: the given read_s1.py is run on the --s1 capture and
      its H1-H16 rows and its RESULT line read (H17 is not a P3 dependency: C2-2). Each PASS rule above USES these PARTS
      (the table is fixed here; ADR-0090 D15.4-D15.5; Gate 3 re-records it against the real reader's row names):
        P1      -> "RESULT PASS with P2's code unchanged" (the B steps rest on that alone, not on H1-H9b, H13 row by row);
        C1      -> H11.MaxSlots>=8, H11.spb<=128, H11.PAGESIZE-4K, H12.USB2-protocol-present, H12.PSIC=0, H14; (dated note, 2026-11-24: not applied: V is the stacked case's, which did not arise at R0568 (A1.7 I-6); A1.3 replaces the part; REV N-6)
        C2      -> C1's parts;
        T1      -> C1's parts + H12.USB2-protocol-present, H15;
        T2, T3, T5 -> T1's parts + H14, H15, H9a.w50-is-version (the TT quirk's selector, ADR-0090 D7.6, H27: revision
                   4, Gate 2 C3-4);
        T4, T6  -> T1's parts + H14, H15;
        B1, B2, C3, D, L -> none.
      THE CLOSURE RULE (revision 4, Gate 2 B3-1): a row that needs the controller running uses C1's parts, and a row that
      needs the hub uses T1's, because a refuted controller part makes the controller DEAD (polls stop, nothing is
      enumerated) and every such row then fails as a consequence; the table above is that rule applied.
      H9a.w50-is-version counts as standing ONLY when H9a is CONFIRMED; INFO, REFUTED and NOT-REACHED count as not standing.
      (Coordinating session's correction at the mechanical check, 2026-11-23: INFO is R0567's reading "one boot cannot tell an
      older firmware from a word that is not the version", so whether the TT-quirk selection matches this VL805 is not
      established; a T2/T3/T5 failure then rests on a P2 fact, which is what Gate 2 C3-4 asked the table to void. The VOID
      line still prints P3's own failure detail, so a real P3 fault in the full-speed path is shown, not hidden.)
      How a reading counts for a part: CONFIRMED -> stands; INFO -> its printed value, standing if it meets the part's
      condition, REFUTED for P3 if not; REFUTED -> refuted only if the printed value fails the part's condition (H11
      refuted by MaxPorts = 4 leaves H11.MaxSlots>=8 standing); NOT-REACHED -> not standing; for P1, the RESULT line
      alone ("H8/H9b NOT SEPARABLE", H9a INFO and H9b NOT-REACHED with pre = 1 do not affect it).
      A row that FAILS is VOID only if a part it USES does not stand; if every failing row is VOID the verdict is VOID
      (exit 4: not a reading of P3, neither PASS nor FAIL; P3 rebuilt on that reading; not repeated in that visit); a
      failing row whose parts all stand keeps the verdict FAIL. The VOID line prints, for each VOID row, its own FAIL
      detail beside the part that voids it - "S2 VERDICT VOID (C1: dead why=slots ... | rests on H11.MaxSlots>=8 REFUTED
      (MaxSlots=4) at boot 1)" - so a P3 fault under a VOID stays visible (C2-2). Without --s1 there is no VOID. With an S1 capture that ended PASS (the unstacked case), V prints INFO
      "unstacked" and changes nothing.
  E   INFO: the tree, printed indented by parent (slot, address, speed, port, route, VID:PID, class, reports); the
      ttq/late/err/lost counts; the hub's wHubCharacteristics and bPwrOn2PwrGood.
  --selftest: section 11's T-READ2 captures; each named row's expected outcome; the reader's mutants K30-K33, K42, K51, K53, K64, K65, K70 and K74
  (section 12; revision 4, Gate 2 N3-5; revision 5, A24).
  [Revision 7 (R7.7), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"): --selftest gains the cases (t1)-(t14) and (m) amended (11.2c), and the reader's mutants
  K102-K113 (section 12).]
  [Revision 6 (A2.5, A2.7), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A14 as ratified:]
    A14 8 the reader (:738-843):
        - usage (:741-742): "--demo si|no" -> "--demo si|no --kbd si|no", BOTH REQUIRED (review N-8); --kbd is his statement
          "tastiera accesa, associata e usata" (A2.5); a capture read without it is exit 2 with "usage: --kbd required";
        - KBD INFO the statement;
        - T3 (:773-776): unchanged ("for each of the three devices"), under A2-v (c). [If he chooses (a): "for each device:
          with --kbd no the keyboard NOT-REACHED, T3 judged on the mouse and the joystick". If (b): the INVALID rules (:748)
          gain "--kbd no".]
        - U7 (:783-784): "rd=dropped" -> "rd=dropped cc=<n>", the cc printed;
        - H18-H31 (:793) -> H18-H35; H22 INFO (the ports printed beside the sheet's sockets and his replug answer); H23 as T3;
        - H32-H35 by A2.7's checks: H32's CONFIRMED requires cc=6, its REFUTED in two branches ("genuine STALL", "late drop");
          H33's CONFIRMED requires the reset, a NEW addr record and a dev record with the same VID:PID on the same port, its
          REFUTED a failed reset or address; H32's two REFUTED branches exclusive by one 10 s window from the request (N-3);
          H34 from its two FS witnesses (W1 the joystick's pipe after a correct enumeration, W2 the receiver's if0), REFUTED
          only from the cc 36 branch (W1's cc 36 at least twice with no port change within the following second, AND W2 at
          EP State 1, n = 0 in two successive snapshots, the mouse counting > 0), NOT SEPARABLE when W1 is at EP State 1, n =
          0 with no cc 36 (an unmoved joystick is legitimate, HID 1.11 §7.2.4) or when one witness is not reached (the
          coordinating session's choice, review attempt 2 C-4); H35 from the counts whatever --kbd says, "no TD completed" from the capture's last two epst
          snapshots at t >= 120 s (EP State 1, n = 0, enq one past its arming, no err record; deq NEVER used), "halted" from
          a state >= 2, NOT-REACHED "capture short" with fewer than two snapshots at t >= 120 s (review C-6);
        - E prints the ifx and epst records;
        - G1 parses ifx, epst, hid's cc, the new notes and ring=C|D; the INVALID rules unchanged (under A2-v (c));
        - --selftest gains A15's cases.
        [Revision 7 (R7.5), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.5 as ratified:]
          R7.5  The H rows that read the joystick (R-6, R-7, S-3, S-9):
                - H32 reads the joystick lineage's FIRST enumeration, its earliest addr record, on its port P. It is NOT-REACHED when
                  there is no joystick lineage. Its "next enumeration" is the next addr record on P after that enumeration's gone
                  record (revision 6's meaning). Only in the rd=dropped cc=6 branch: if that first enumeration never ended (no
                  gone record), H32 prints INFO "the joystick's first enumeration did not end" (U-8, MC-7). The rd=stall branches
                  and the "answers its report descriptor" INFO are unchanged. Its CONFIRMED is unchanged: rd=dropped cc=6 within 1 s of the addr record, gone
                  detach, a reset of P, and the next enumeration with rd=skip. If instead the next enumeration's hid record is
                  rdlen=<n>, H32 prints INFO "rd=dropped cc=6, then re-enumerated as <VID:PID> with its descriptor asked
                  (rdlen=<n>): neither CONFIRMED nor REFUTED". Its REFUTED branches are unchanged.
                - H33's "same VID:PID" (usb_host.md :961; read_s2.py :247-249). When the enumeration before the fold has no dev
                  record, its identity is not in the records. H33 then prints INFO "#<seq> on <port>: re-enumerated as <VID:PID>;
                  the identity before the change not recorded". It no longer prints CONFIRMED. This was a test-authoring defect of
                  revision 6, found by the question check. It moves the existing case (m) (N36) from H33 CONFIRMED to this INFO,
                  and (m)'s expected row is amended where it stands, as a ratified rule changed.
                - H34's W1 (read_s2.py :196 `joy`, :271) reads the joystick lineage's instances, no longer the 0079:181C instances
                  alone.
                - H22 prints the replug's port from T5's instance. At S2b it printed "None", because T5 had failed.
                - U7 and H24 keep 0079:181C. They concern the Competition Pro by its identity, and do not name the joystick.

        [Revision 7 (R7.6), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.6 as ratified:]
          R7.6  The output (R-10). The reader's first line names the revision: "read_s2.py revision 7 (lineages)". Its T2 line
                prints each lineage with its VID:PIDs and links. The re-reading of S2b goes to docs/gate4/s2b_reader_output_rev7.txt,
                beside the revision 6 output s2b_reader_output.txt, which stays as it is.


9. THE BYTE-IDENTITY PROOF OF THE DEFAULT IMAGES
-----------------------------------------------

releases/R0568_USB_Enumeration/tests/host/build_identity_r0568.sh <B> <R> <out-dir>, R0566's and R0567's method (their
build_identity_*.sh, cited by line for every step it takes over; a new file, since neither is a library):
  - B = main at the commit Gate 3 branches from (R0567 merged; or the corrective P2 release's head, stacked, section 14);
    R = R0568's code commit; each extracted by git archive into ONE fixed directory outside every repository and built
    into the SAME build-directory paths, B first, outputs copied out and the directories removed, then R (equal debug
    information and AM_BUILD_ID, R0566 Gate 2 B-2).
  - SOURCE_DATE_EPOCH=1795003200; nice -n 19; -j2; TMPDIR under /home/francesco/aminds-build/tmp; the toolchain
    aarch64-none-elf-gcc 15.2.rel1 from ~/.local/opt; the ROM read in place; nothing written to
    /home/francesco/aminds-target-images/.
  - FOUR images, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R: F = the current shipped recipe (name
    read from the newest build_shipped_r*.sh at B, as R0566's Gate 4 adaptation does - at 13b013fe releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, F name r0569-f - and F's kernel8.img is also cmp-equal to the delivered /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a; read only; A1.7 I-8; Gate 3 reads the delivered file's exact path at its base and records it); H = the board-hash image; the
    bootstrap default (no ROM); P = R0567's probe image (F's recipe plus -DAMINDS_USB_PROBE=ON): R0568's widened
    directives must leave it byte for byte.
  - At R: nm of each of F, H, bootstrap and P holds no symbol matching usbh_|usb0_|smp_usb|g_usb_|uw_ .
  - At R, on U: usbh_state's address % 128 == 0 and its size % 128 == 0 (Gate 2 C-6); no symbol of the four worker
    objects in .rodata (U4).
  - At R: the USB-host image U (F's recipe plus -DAMINDS_USB_HOST=ON) builds; its banner holds " usb-host=on"; nm shows
    usbh_dma 64 KiB-aligned with size 741,376 and g_usb_cells 128-aligned with size 8,960; tools/check_rpi4_boot_image.sh
    passes on it (the .bss bound, :163-201: the shipped .bss plus about 750 KB stays below its BSS_MAX of 8,388,608 +
    g_machine - 1,486,096 [INF, arithmetic, read at Gate 3]); tests/check_usb_worker.sh passes on U's ELF; the den and flip
    scans pass on U's ELF unchanged; check_cores_board_structure.sh (amended, 10.5) passes on U's ELF.
  - R0568-1..R0568-6 fire at configure time with their messages (T-REF2, a scratch configure each, no build).
  - Output: identity_record.txt (sha256 of every file compared, PASS/FAIL per row). Not in verify (it builds images, as
    R0566's and R0567's); run at Gate 3 and Gate 4.
  [Revision 6 (A2.3), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A16 as ratified:]
    A16 9 the identity (:844-872): "usbh_dma ... size 741,376" -> "806,912"; the .bss bound row reads A2.3's arithmetic.


10. THE FROZEN CHECKS, AMENDED WHERE THEY LIVE
----------------------------------------------

10.1 tests/r0542_frozen_view.py - a layer after R0567's (R0567 adds the twelfth; this is the thirteenth unless a release
  integrated between them adds one first: Gate 3 counts at its base):
    R0568_DECLARED = { "src/hal/rpi4/mmu.c": <sha256>, "src/hal/rpi4/main.c": <sha256>,
                       "src/hal/rpi4/CMakeLists.txt": <sha256> }  (and am_fb_rpi4.c only if a frozen check views it through
                       pre_r0542; Gate 3 sweeps the callers)
  each patch in releases/R0568_USB_Enumeration/tests/host/declared/<rel with / as __>.patch, the whole of R0568's edit of
  that file, cut by git diff --abbrev=7 against Gate 3's base text (R0563's method), reverse-applied with patch -R -F 0,
  coming off FIRST in pre_r0542 (before R0567's), a dated annotation above it in the file's form naming R8, B12 and F3 as
  its readers, RE-CUT in any commit that edits the file, the previous pin recorded where it moves. smp_entry.S needs no
  layer: its one hunk is under AM_CORES_USB, which mechanism (1) resolves OFF (ADR-0090 D2.1). check_smp_release.sh's text
  is edited for R13/R15 (10.4), so R0568's layer also carries tests/check_smp_release.sh if B12 or another check compares
  it with a base through the view (R0542's DECLARED holds it today, r0542_frozen_view.py:34); Gate 3 resolves which by
  sweeping, and records it.
10.2 tests/check_cores_default.sh CD1: its own chain for src/hal/rpi4/CMakeLists.txt gains R0568's layer first, before
  R0567's, with its dated annotation. TERMS unchanged.
10.3 tests/check_flip_mbox.sh (ADR-0084 D3.5's check; ADR-0090 Amends row 5), on R0567's merged text:
  - M1: unchanged (am_fb_rpi4_probe_property is already R0567's tenth function).
  - M2: P2_CALLERS gains "usb0_prop" (defined in usb_boot.c, a .c file the row reads).
  - M3: BOOT gains "usb0_prop" (an init-time caller; the views resolve only AM_CORES* and AMINDS_VSYNC_ALIGN, so it would
    otherwise read as a run-phase caller - R0567's B-2 reason).
  - M9 (R0567's), each clause read for both images: (a) am_fb_rpi4_probe_property's definition and declaration lie inside
    `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)`; (b) its only callers are usb_probe.c's usbp_prop and
    usb_boot.c's usb0_prop; (c) usb_boot_run is called exactly once, from kernel_main, under #ifdef AM_CORES_USB, after
    `smp_rpi4_release_all();` and before `marker("5`, as usb_probe_run is; (d) both precede am_machine_init; (e) every
    function of usb_boot.c other than usb_boot_run, usb0_prop and usb0_status_field is static, and usb0_prop is named in no
    file of the set other than usb_boot.c and its declaration (usb_boot.h), so the only way to it is through usb_boot_run;
    usb0_status_field reaches no mailbox function (its call graph in the source names none) [the new clause (f)].
    [GATE 3 READING, 2026-11-24, FOR HIS CONFIRMATION (finding G3-F5, docs/gate3_record.md): G3-F1 a's new call site in guest.c
    needs one more non-static function of usb_boot.c, usb0_after_status (3.3 (e)); (e)'s list as written cannot hold it. Read as:
    (e)'s exceptions are usb_boot_run, usb0_prop, usb0_status_field and usb0_after_status, and (f) holds for usb0_after_status too
    (it reaches no mailbox function). His G3-F3 a is applied as written: usb0_format_rec and usb0_drain are static. The text
    above is not removed.]
    [CONFIRMED, 2026-11-25, G3-F5: his "a: sì, si aggiunge alla lista (Recommended)" (2026-11-25, recorded verbatim at f5c3d5d5 in docs/gate3/risposte_a1_impact.md): (e)'s exceptions are usb_boot_run, usb0_prop, usb0_status_field and
    usb0_after_status, and (f) holds for usb0_after_status too. Nothing in the image changes.]
  - --selftest gains K9f (a run-phase function calls usb0_prop: M9 (e)), K9g (usb0_status_field calls
    am_fb_rpi4_probe_property: M9 (f) and M2), K9h (usb_boot_run called after marker 5: M9 (c)).
  - Its callers (check_publish_clean.sh, run_flip_cut_tests.sh, ctest r0546_flip_mbox, verify) re-run; Gate 3 sweeps the
    tree for every reference to the file and its row names first.
  - R0567's self-test mutant K9c (am_fb_rpi4_probe_property moved outside its #ifdef) finds its edit by anchoring on the
    text "#ifdef AM_USB_PROBE" (tests/check_flip_mbox.sh:387 on r0567-gate0, Gate 2 N-3), which R0568 widens: K9c's
    anchor is re-cut to the widened directive `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)`, the mutant made
    non-vacuous again (it must still fail M9 (a)), with a dated annotation; every other R0567 mutant whose anchor names
    a widened line is re-cut the same way (Gate 3 sweeps).
10.4 tests/check_smp_release.sh: R13's second findall and R15's _dws read smp_usb_worker.S too (as they read
  smp_den_worker.S, :826-829, :855-857), with a dated annotation naming ADR-0090 D4; R4 and R14 UNCHANGED (their
  variants define AM_CORES alone - the header :25-30 says so, and the variants themselves are built at :322, Gate 2 N-2 -
  so the AM_CORES_USB branch is outside them; U1 holds it); R12 UNCHANGED (it reads
  smp_entry.S, whose step 9 does not change; ADR-0090 D5.3).
10.5 tests/check_cores_board_structure.sh S1 (:7-10, WFE_OK at :64): WFE_OK gains "uw_loop" and "uw_idle", with a dated
  annotation (ADR-0090 Amends row 4b); S1's second half (the stage reaches neither smp_idle nor a worker) gains
  smp_usb_worker and usbh_worker_step to the set the stage must not reach. --selftest gains a mutant: a wfe in a wait of
  core 0's path in a USB-host listing (S1 must fail it).
10.6 R0567's own checks, as merged (each re-read at Gate 3; amended only where R0568's widened lines touch them):
  T-STRUCT (check_usbp_structure.sh) (a) "every edited existing file's added lines are under #ifdef AM_USB_PROBE" and (f)
  "the literals ... in mmu.c and am_fb_rpi4.c ONLY INSIDE their #ifdef AM_USB_PROBE blocks" accept the widened directive
  as the same block; R0567's T-MMU and T-ID unchanged (T-ID runs on default images); R0567's mutants re-run. Each change is
  a dated annotation where the check lives.
10.7 Still holding, re-run, amended only if one rejects: check_smp_release.sh R7 (kernel_main's keys: the two new calls
  add none), R8 (through 10.1), R26; check_smp_barrier.sh B12 (through 10.1); check_smp_flip.sh F3 (through 10.1);
  check_den_worker.sh on U's ELF: R0568 ADDS NO NEW REJECTION - each rule's result on U equals its result on B's F ELF (today 8 PASS and 1 FAIL, W9-4, on both: F-1, carried, not R0568's; A1.4); check_flip_worker.sh on U's ELF passes (unchanged, as ratified; REV C-5) (their ranges do not reach the USB worker; their
  whole-image censuses see no exclusive or LSE instruction added, U8); check_display_window_spelling.sh (3b);
  check_audio_lazy_structure.sh (d); check_component_observation.sh (on main.c's edit); check_board_hash.sh (the new code
  is never in a hash image, R0568-4); check_pmu_confinement.sh (no PMU register); tools/check_rpi4_boot_image.sh on U.
  R-SMP-MAPCOUPLE (ADR-0074 D4.5): T-MMU-U (section 11) asserts that the tables with AM_CORES_USB equal the tables with
  AM_USB_PROBE, g_level1[0] = normal_block(0), g_level1[64] = 0; the row annotated, stays OPEN.
10.8 RULE L ON CORE 0 (ADR-0090 D16.3):
  (a) releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --verify (in verify as r0563_cck_structure)
      on R's tree: Gate 3 reads the line "check_cck_structure: PASS" (SAME STRUCTURE) against the base the script pins
      AT GATE 3's BASE COMMIT - today R0565's sat c3 F Spooky image 8d83b210 (BASE_COMMIT 836a7801, BASE_ELF cf3d89b7, the
      script's :88-90); if a freeze between now and Gate 3 moves the pin (D-A3.8 item 4 (g)), the pin at the base commit
      is the one used and recorded (Gate 2 C-13) - and records it; --verify is
      report-only (it exits 0 on a difference), so its exit code proves nothing. Implied by section 9's F row: DIFFERS here
      means the identity failed, and the release stops.
  (b) the same script in strict mode: `check_cck_structure.sh <B's F ELF> <U's ELF>`, B's F ELF being the one T-ID2 builds
      at B (the F image as shipped at Gate 3's base; not a pinned hash that a freeze may have made stale: Gate 2 C-13):
      SC1 and SC2 must read SAME STRUCTURE; a function missing from either ELF counts as DIFFERS (the script already
      FAILS it; Gate 3 records it as DIFFERS for the rule below). A DIFFERS makes S2's rule-L row a
      criterion (read_s2.py --cck DIFFERS; ADR-0090 D15.2) and is recorded in the sitting plan's table; it does not stop
      the release.
  (c) an ELF row of T-STRUCT-U: in U's ELF, the functions reachable by direct branches from enter_one_cck.part.0 and from
      the field loop's per-line hand-overs (check_cck_structure.sh's SC1 and SC2 list) name no usbh_, usb0_ or smp_usb
      symbol; usb0_status_field is reached only from ks_on_status.


11. THE HOST TESTS (releases/R0568_USB_Enumeration/tests/host/; registered in the root CMakeLists.txt after the last frozen
    release's block, set(R0568_TESTS ...), each add_test also a COMMAND of verify and a DEPENDS entry)
---------------------------------------------------------------------------------------------------------------------

11.1 The fake (fake_xhc_u.c + fake_hub_u.c + fake_dev_u.c, linked with the four worker units built -DUSBH_HOST_FAKE):
  - Time: a fake counter at 54 MHz; the harness calls usbh_worker_step once per 4,096 ticks (the event stream's period)
    and advances the controller model to the new time first; usbh_hw_now returns the fake counter plus a per-call
    increment of 1 tick (so in-step waits advance).
  - Registers: capability (caplen, hciver 0x0100, HCSPARAMS1/2, HCCPARAMS1 with CSZ and PPC per scenario, xECP chain with
    a USB 2 protocol on port 1 and a USB 3 one on ports 2-5, PSIC 1 with one PSI dword at 10h, 0x01E00023 (PSIV 3, PLT 0, PFD 0, PSIE 2, PSIM 480: the p.482-483 note's form), 0Ch = 0x00000000, 14h = 0x00000000, Next 8 dwords (S1b L14's capability 0xB0 [OBS]; the PSI dword itself [HYP H30]); PSIC per scenario (N33); revision 5, A27), operational (USBCMD, USBSTS with CNR/HCH behaviour,
    PAGESIZE, DCBAAP, CRCR with CRR/CA, CONFIG, PORTSC per port with RW1C/RW1S/RWS semantics), runtime (MFINDEX advancing
    every 125 us, IMAN, ERSTSZ, ERDP, ERSTBA), doorbells.
  - NON-COHERENT DMA (R0567's model, extended): the controller reads only the "DRAM" image that usbh_hw_clean or
    usbh_hw_civac has pushed, line by line; its writes reach the DRAM image and become visible to the CPU only after
    usbh_hw_civac of the line; a CPU line that is dirty (written, not cleaned) when the controller writes the same line
    and is later written back over it is detected and recorded; the controller samples a ring's memory AT THE DOORBELL
    write (a clean made after it is not seen).
  - Commands: Enable/Disable Slot, Address Device (BSR 0: SET_ADDRESS to the device model), Configure Endpoint (with the
    hub-field rule: the Output Slot Context's Hub/NumPorts/TTT/MTT taken only at the first Addressed -> Configured
    transition; a later change refused with Parameter Error, as p.85 says), Evaluate Context (A0 evaluates only Interrupter
    Target and Max Exit Latency; A1 EP0's MPS), Reset Endpoint, Stop Endpoint, Set TR Dequeue Pointer, No Op; Command Abort.
  - Transfers: control TDs run against the device models; interrupt TDs complete when a device model has a report (or
    the hub model a change bitmap) at an Interval-multiple time; split transactions through the hub model's TT (below).
  - The VL805 models: TRB_OVERFETCH (the controller reads the TRB after the segment's last and fails the scenario if that
    page area is non-zero); EP_CTX_BROKEN_DCS (the DCS written back in Output Endpoint Contexts is inverted, so a worker
    that takes it fails); AVOID_DQ_ON_LINK (a dequeue pointer naming a Link TRB fails the scenario); VLI_HUB_TT_QUIRK
    (with scenario w50 < 0x0138C0: a control TD rung for a FS device on an internal-hub port while MFINDEX & 7 == 0
    completes with Babble).
  - The hub model (fake_hub_u.c): a HS hub with N ports (default 4), single TT (protocol 1) or multiple (protocol 2), TTT,
    power switching mode, bPwrOn2PwrGood, its status endpoint bInterval (0Ch, 10h, FFh), port state per USB 2.0 Table
    11-21/11-22 (connection, enable, reset taking 15 ms, power, speed bits, change bits held until cleared); GetHubDescriptor
    answered with garbage while unconfigured ("undefined", and recorded as a violation); its TT: a LS/FS transaction to a
    child is delivered ONLY if the child's Slot Context has Parent Hub Slot ID = the hub's slot, Parent Port Number = the
    child's port, MTT = 0 and Route String = the path (USB3 §8.9 format), and the hub's own slot has Hub = 1 with Number of
    Ports and TTT equal to its descriptor's; otherwise the transaction fails (Split Transaction Error 36). An external FS
    hub model on an internal-hub port, routed by the second field.
  - Device models (fake_dev_u.c): a LS boot keyboard (two HID interfaces: 3/1/1 and 3/0/0, reports every 10 ms of
    "activity" and every 500 ms idle), a LS boot mouse (3/1/2, reports only when "moved"), the Competition Pro (FS,
    0079:181C, bMaxPacketSize0 64, 3/0/0; variant D drops off the bus 2 ms after a GET_DESCRIPTOR(report) request, variant
    A answers it), a FS external hub, a device with an IAD and unknown descriptor types, a device with a short descriptor,
    a device with bMaxPacketSize0 7, a device whose configuration is 3,000 bytes; each STALLs unknown requests.
  - Revision 2's models (Gate 2):
    THE DEVICE TOGGLE (C-1): each device model keeps a data toggle per endpoint; a host-side Reset Endpoint with TSP 0
    resets the host's; a ClearFeature(ENDPOINT_HALT) resets the device's; a mismatch makes the device model drop the
    next report as a repeated toggle (USB 2.0 §8.6's behaviour as modelled, the fake's own convention), so a pipe reset
    without the ClearFeature loses reports and its scenario fails.
    TWO DEVICES AT ADDRESS 0 (C-2): the fake marks a device "at address 0" from the end of its port reset (root or hub)
    until its SET_ADDRESS completes OR ITS PORT IS DISABLED (PED written 1 on a root port, ClearPortFeature(PORT_ENABLE) on
    a hub port: Gate 2 C2-5), and records a violation when two are, behind any hub or root ports.
    NO REQUEST AFTER A FAILED HUB CONFIGURE ENDPOINT (C-3): any control transfer to a hub whose Configure Endpoint
    failed is a violation.
    THE TT's BUSY BUFFER (C-4): a control split to a LS/FS child that the scenario makes fail leaves the TT's non-periodic
    buffer busy; every later control split through that TT then fails (Split Transaction Error) until a ClearTTBuffer
    arrives with wIndex 1 and wValue equal to Table 11-18's encoding of the failed transaction (endpoint 0, the child's
    address, type 0, the failed stage's direction); a wrong wValue is a violation.
    THE TORN EVENT (C-5): in its scenario the controller writes an event's cycle dword BEFORE its other three (PCIe
    write ordering within a line is not stated by any source held, ADR-0089 D4.3), at times straddling the worker's
    first read; the CPU's view of the line is its cached copy until a civac.
    CORE 0's DISABLE (C-10): T-BOOT's status-line harness holds a fake late area with a fault word, the stat cell, and the
    link; scenarios: DEAD; start 2 after B7 with the link up (written in usb_boot_run) and with it down (pending, written
    at the first status line with the link up, the pending line printed once); start 2 BEFORE B7 (nothing written, the
    stall trigger never fires although polls never move: C2-1); a latched core-3 fault with state RUN; polls frozen over
    three status lines; polls frozen over three lines with one torn read among them (not yet stalled at the third; at the
    fourth); the link down at the first status line after DEAD and up at the third.
  - Violations recorded (each fails its scenario): an Operational write before CNR = 0 or while HCRST = 1; HCRST with HCH
    = 0; ERSTBA written with HCH = 0; a doorbell before Run; a doorbell to an endpoint not enabled, or with a command
    pending on it; two commands pending; two slots in Default at once; a slot command before its Enable Slot completed;
    SET_CONFIGURATION after a failed Configure Endpoint; GetHubDescriptor to an unconfigured hub; a hub-field change after
    configuration; any request to a hub after its failed Configure Endpoint (C-3); two devices at address 0 at once (C-2);
    a ClearTTBuffer with a wValue not of the failed transaction (C-4); a toggle mismatch (C-1); an OUT data stage; SET_FEATURE(TEST_MODE), PORT_TEST, SET_AND_TEST, selectors 10/23; a PORTSC write that
    clears a change bit or PED the worker did not intend (the fake compares each write with read & PRESERVE | intended);
    a dequeue pointer on a Link TRB; a Set TR Dequeue DCS different from the ring's true cycle; a controller access to an
    address outside usbh_dma; any access by the worker to XB when start = 2; a read of the upper half of a ring page that
    is non-zero; a dirty-line write-back over controller data.

11.1a Revision 5's fake (A28; the delta's B1-B3, carried here as written):
  B1 The worker's fake (fake_xhc_u.c), A27-A30:
     - the xECP chain per scenario: the USB 2 capability's d0 (Next), d2 (PSIC) and the dwords from 10h on, as N33 lists
       (draft 1's "read past the capability" violation is DROPPED, REV N-8: with Next 8 the next capability's dwords are
       read legitimately by the walk, so an address cannot decide it; K63 is killed by N33 (e)'s golden);
     - port 1 after HCRST and Run: 0x400202E1 (CCS 1, PED 0, PLS 7, PP 1, CSC 1, WDE 1) with one Port Status Change Event
       for port 1 (S1b L22, L19 [OBS]; 89A1.6); after the worker's PR = 1: PED 1, PRC, speed 3 (N34 overrides it to 1);
     - the convention model (B2).
  B2 The convention model, in the fake's Address Device: for a slot whose Slot Context names a parent HS hub (Parent Hub
     Slot ID != 0) the fake accepts Speed = 2 for its LS device models and 1 for its FS ones and answers any other value with
     Parameter Error (17); a HS device takes 3 [the fake encodes A1.3.5, not the VL805: T-ENUM proves the worker writes the
     convention, S2 proves the VL805 accepts it]. Option lsfs_refuse (N35): every LS/FS Address Device answers 17 whatever
     the Speed (the board refusing the convention).
  B3 Goldens (tests/host/golden/): N1-N32 regenerated under A27 (the psi and addr records; REV2 N-1); N33-N35 new; each reviewed by hand
     against 6-7 and pinned by sha256, as revision 4 says.

11.1b Revision 6's fake (A17; the delta's B9, carried here as written):
  [Revision 6 (A2.8), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A17, B9 as ratified:]
    A17 11.1a the fake (:1035-1050): gains B9 (below).
    B9  The fake's new models (fake_xhc_u.c, fake_hub_u.c, fake_dev_u.c), each a recorded mechanism built from the primary
        texts and S2's observations, no ADR-0088 S2 (secondary) source used (review N-6):
        F1 an LS/FS control transfer behind a TT that the device leaves unanswered (it departs) completes with STALL, cc 6,
           on its Data or Status TRB (USB 2.0 §11.17.1, PDF p.392) - replacing the "pending, then a Transaction Error at
           detach" of fake_xhc_u.c:621-626, :693-696 for a device behind a TT; a root-port device keeps the old behaviour;
        F2 a detach and an attach folded into one hub status period: the port's conn stays 1, en 0, c_conn 1 (st 0x0101,
           ch 0x0001), the device in the Default state (address 0, to be reset) - a scenario field gives the delay; and its
           root-port form (PORTSC CSC 1, CCS 1, PED 0) for N44;
        F3 an interrupt IN to an absent device behind a TT completes cc 36 (Split Transaction Error, xHCI Table 6-90, p.469),
           not cc 4 [CONV, from S2's one boot: the observation's cause INF, candidate (c) not excluded];
        F4 an FS receiver (DK_RECV): three HID interfaces 3/1/1 ep 0x81 mps 8 bInterval 1, 3/0/0 ep 0x82 mps 16 bInterval 1
           (S2's two, #24-#25 [OBS]), 3/0/0 ep 0x83 mps 8 bInterval 1 (the third's triple and endpoint the fake's own [CONV]:
           S2 logged none; its configuration 84 bytes as #23); by default conforming to HID 1.11 F.3 (if0 completes a report
           at every Interval when polled); a scenario field names the interface carrying the keys; a NAK variant NAKs every IN;
        F5 FS periodic TDs behind the TT never completed (the fake never schedules them; LS periodic and every control
           transfer unaffected) [CONV, not a model of a mechanism]; it only produces T-READ2 (p3)'s input, never a T-ENUM
           golden and never a mutant's killer (review attempt 2 C-2);
        and the fake's Output Endpoint Context write-back for interrupt endpoints (today written only for EP0 at Address
        Device), which epst needs: EP State written on every change; TR Dequeue written only on entering Halted or Stopped,
        and while Running a value that changes at every write-back, unrelated to progress [CONV] (review B-2). Plus a device
        kind with five HID interfaces (DK_HID5) for N40 and a HS HID device with a 1,024-byte endpoint (DK_HIDBIG) for N46.
        The fake's hub reports a port in its status-change bitmap whenever any of that port's C_ bits is set (USB 2.0
        §11.12.4, PDF p.367), which N47 needs; Gate 3 re-reads fake_hub_u.c for it and records whether it already does (the
        review's "not verified" item).

11.2 The tests:
| name | file | asserts | pass rule |
| T-ENC-U | test_usbh_encode.c | (revision 5: and 11.2a B4) the encoders against hand-derived literals: for GET_DESCRIPTOR(device, 8) the Setup TRB {0x01000680, 0x00080000, 8, cycle | 0x40 (IDT) | 2 << 10 | 3 << 16 (TRT IN)}, the Data TRB {buf lo, buf hi, 8, cycle | 0x4 (ISP) | 3 << 10 | 1 << 16 (DIR IN)}, the Status TRB {0, 0, 0, cycle | 0x20 (IOC) | 4 << 10} (DIR 0); a no-data request's Setup with TRT 0 and its Status with 1 << 16 (DIR IN); Link {lo, hi, 0, 6 << 10 | 0x2 (TC) | cycle}; Enable Slot with slot type 0 and 3; Address Device (BSR 0); Configure Endpoint; Normal TRB; Slot Context words for a device on internal port 3 at LS behind hub slot 1 (route 0x00003, speed 2, root 1, parent 1.3) and for one on port 2 of an external hub on port 4 (route 0x00024); the hub's Slot Context (Hub 1, ports 4, TTT 1); EP contexts (interrupt IN, MPS 8, Interval 6); ClearTTBuffer's wValue for address 5, EP0 control, an IN data stage (0x8050) and a Setup stage (0x0050); the MFINDEX test; the CNTKCTL value from usb_cells.h's USB_CNTKCTL_CLR_LO, USB_CNTKCTL_CLR_EVNTIS and USB_CNTKCTL_SET, the constants the .S assembles (Gate 2 N2-4): (read & ~(CLR_LO | CLR_EVNTIS)) | SET = (read & ~0x000200FC) | 0x000000B4, for read = 0xFFFFFFFF -> 0xFFFDFFB7, for read = 0x00020000 -> 0x000000B4 (EVNTIS cleared: Gate 2 B-1 (a)); the hub and standard per-packet bounds of 6.5 for (wLength, MPS) = (9, 8) -> 100 + 50 ms and 500 x 2 + 50 ms, (18, 64) -> 50 + 50 and 500 + 50, (0, -) -> 50 (B2-2) | 0 failures |
| T-INTV | test_usbh_interval.c | section 6.9's table and the whole 1..255 sweep against floor(log2(8b)) clamped | 0 failures |
| T-ENUM | test_usbh_enum.c + the fake | the scenarios below, each with its golden transcript (the [USBH] record lines core 0 would print, generated by the test's formatter of section 7, reviewed by hand against sections 6-7 at Gate 3, pinned by sha256) and no violation | every scenario's transcript equals its expected lines; no violation |
| T-MMU-U | test_usbh_mmu.c (R0567's extract_mmu_tables.sh method) | tables with -DAM_CORES_USB equal tables with -DAM_USB_PROBE; both differ from the option-off build in exactly g_level2_top[490] and g_level1[24]; g_level1[0] = normal_block(0); g_level1[64] = 0 | 0 failures |
| T-CELLS | test_usbh_cells.c | usb_cells.h's offsets and sizes (ctl 0/128, stat 128/384, logw 512/8,320, logr 8,832/128, total 8,960); every cell 128-aligned; the log ring's SPSC protocol under an interleaving harness (producer/consumer steps alternated in every order up to 3 records, the ring full, the wrap of head mod 2^32 at 0xFFFFFFF0); lost counted; the seqlock reader rejects a torn read in every interleaving of a writer's six stores | 0 failures |
| T-BOOT | (revision 5: as 11.2a B5) test_usb0_boot.c + R0567's T-SEQ fake for the PCIe path (and, revision 2, the status-line harness of 11.1 for core 0's disable: the five scenarios there, each ending with Command = 0 written exactly once and only with the link up; Gate 2 C-10) (by inclusion, with usb0_prop bound to its mailbox fake) | B1-B9 on R0567's scenarios that end before S8 (link never up, id never present, no evidence after B, BAR too big) each end with start=2 and the right FAIL line and DISABLE where due; the nominal run ends start=1 with ctl filled and NO access to XB by core 0 (the fake fails any) | every scenario as expected |
| T-WORKER | check_usb_worker.sh --selftest, and on U's ELF at Gate 3/4 | section 5.3 | every rule PASS; every mutant fails its rule alone |
| T-READ2 | read_s2.py --selftest | (revision 5: and 11.2a B6) (a) the T-ENUM nominal transcript wrapped in a synthetic capture (banner, boot lines, status lines with ratio and the usb field) -> PASS with --demo si, FAIL with --demo no; (b) hand-made captures: the joystick never reporting (T3 FAIL), no replug (T5 FAIL), a replug with zero reports after it (T5 FAIL), a replug on the same port (T5 PASS, H22 REFUTED: Gate 2 C-12), a mouse that is not a boot mouse (T2 PASS, its name INFO), a dead record (C1 FAIL), "[SMP] FATAL" (B1 FAIL), "WARNING flip-mbox" (B1 FAIL), two banners (INVALID), no " usb-host=on" (INVALID), a truncated capture at 60 s (INVALID), a record seq gap with no lost line (G1, exit 2), rd=dropped (U7 INFO, PASS), --cck DIFFERS with a window at -6,000 us (L FAIL) and without the flag (L INFO, PASS); (c) H-rows on the nominal capture; (e) the stacked case (Gate 2 C-11, C2-2, B3-1): a boot-1 capture ending RESULT PASS with H11 REFUTED by MaxSlots = 4, and a boot-2 capture BUILT FROM T-ENUM N23's MaxSlots-4 TRANSCRIPT (dead why=slots at start, polls frozen from then, nothing enumerated), so C1, C2, T1, T2, T3, T4, T5 and T6 all fail -> every one VOID by the closure rule, the verdict VOID (exit 4), the VOID line carrying each row's own FAIL detail (revision 4: revision 3's synthetic capture failed C1 alone); the same boot 1 but H11 REFUTED only by MaxPorts = 4 and boot 2 failing C1 -> FAIL (the part C1 uses stands); boot 2 failing T3 for the mouse only, H14 and H15 CONFIRMED -> FAIL; a boot 1 with H9a INFO, "H8/H9b NOT SEPARABLE" or pre = 1 and RESULT PASS, boot 2 failing P1 -> FAIL (P1 rests on RESULT alone); no --s1 -> never VOID; (d) rule_l_reader.py and every status-line key=value reader read a status line carrying " usb:" unchanged | every expected row |
| T-REF2 | check_usbh_refusals.sh | R0568-1..6 each fire at configure time with their message; the U configuration configures | 7 of 7 |
| T-STRUCT-U | check_usbh_structure.sh | (a) every edited existing file's added lines are under #ifdef AM_CORES_USB / if(AMINDS_USB_HOST), the two widened directives of section 3 excepted and named, none removed (diff against B); (b) the four worker units name no MMIO, asm or mrs/msr outside usb_host_hw.h and the two noinline helpers; usb_boot.c touches the hardware only through pcie_rpi4's functions and usb0_prop; (c) no msr daif, daifclr, daifset, ISR_EL1 write, or interrupt-unmasking msr in any new file; USBCMD's written constants have INTE (bit 2) and HSEE (bit 3) clear, IMAN's IE (bit 1) clear; (d) no exclusive or LSE instruction in the new units' objects; (e) no memset/memcpy call in them; (f) no literal of the PCIe path (0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000, 0xC0000000) in any new file (they come from pcie_rpi4.h or ctl); (g) section 10.8 (c)'s ELF row on U | every row PASS |
| T-ID2 | build_identity_r0568.sh (section 9) | the four images cmp-identical; no USB symbol in them; U builds and passes its scans | every row PASS (Gate 3 and Gate 4; not in verify) |
| T-FROZEN | the checks of section 10, as verify runs them | section 10 | every row PASS |

11.2a Revision 5's rows (A29; the delta's B4-B6 and B8, carried here as written):
  B4 T-ENC-U (test_usbh_encode.c) gains, against hand-derived literals: the PSI decoder (PSIV, PSIE, PLT, PFD, PSIM, the
     rate) - 0x01E00023 -> PSIV 3, PLT 0, 480,000,000 b/s; 0x000C0021 -> PSIV 1, PSIE 2, PSIM 12, 12,000,000 b/s;
     0x05DC0012 -> PSIV 2, PSIE 1, PSIM 1500, 1,500,000 b/s; 0x01E000A3 -> PLT 2 (not symmetric); 0x00000000 -> PSIV 0
     (reserved, never selected); 0x01E00021 -> PSIV 1 (the C-4 guard); 0x00050032 -> PSIV 2, 5,000,000,000 b/s (the C-4
     guard); the selector over N33's sets -> HS 3 / DEAD psic as N33 expects; the Slot Context dword 0
     for the LS keyboard on internal port 3 (unchanged: route 0x00003, speed 2) and for the FS joystick on port 3 (speed 1),
     and for the hub on root port 1 (route 0, speed 3).
  B5 T-BOOT (test_usb0_boot.c + R0567's fake_xhc.c by inclusion, as merged, NOT EDITED: it already models the handler's
     0x146 on a recognised notify (fake_xhc.c:625), the "BAR sized with memory decode on" violation (:494), the bridge-reset
     violations (:513, :555) and the stuck bridge; 13b013fe anchors). usb0_prop is bound to R0568's OWN mailbox fake, in
     test_usb0_boot.c (REV C-6): on a recognised reply it forwards the message to R0567's fake's property model
     (fake_xhc.c:606-631), so the handler's 0x146 is set as at S1/S1b; a scenario field makes it answer form A, form B or
     both unrecognised without forwarding. Its end rule: R0567's fake_end_check (:641) states R0567's probe, which always
     ends disabled; T-BOOT applies it only to scenarios that end with a disable due, and asserts Command = 0x00000006 at the
     end of a start = 1 scenario with none due. Scenarios added or changed (each with its expected boot lines, the bar0
     line's form per A16):
     - nominal: cmd= 0x00100146 on the notify line; "boot bar0 cmd0=0x00000000/0x00100000 pcie=0xf8000000 size=<n>
       cmd=0x00100006"; start=1, no violation, no core-0 access to XB;
     - EACH SCENARIO HAS ONE MECHANISM (REV2 N-6): evidence 0 by R0567's S.w50_still (fake_xhc.h:40); both forms
       unrecognised by R0568's mailbox-fake field alone; R0567's S.unrecognised_a (fake_xhc.h:39) is not used by T-BOOT;
     - FAIL B6 "no firmware evidence" (evidence 0 after both forms: S.w50_still = 1 with S.w50_pre = 0x00000000, below
       0x0138C0, so w50 neither changes nor reaches the threshold, fake_xhc.c:476; the mechanical check's N-8), the link up: "> D disable", "boot disable
       cmd=0x00000000 why=start2", start=2; Command 0 at the end;
     - FAIL B6 with BOTH forms answered unrecognised by R0568's mailbox-fake field (REV C-6): the same expected lines; R0567's end rule
       does not see this one (the handler set nothing), the expected lines do;
     - FAIL B6 with the link down at the FAIL: start=2, the pending line once, Command written at the first status line
       with the link up;
     - FAIL B7 "bar size" (BAR0 above 64 MB) after the pre-sizing write: "boot bar0 cmd0=0x00000000/0x00100000 pcie=-
       size=<the sized value> cmd=-", "boot FAIL B7 reason=bar size", then disabled as above (REV C-7);
     - FAIL B1 "bridge reset" (the fake's stuck bridge): "boot rc reset ... hdbg=none ok=0", start=2, nothing written, no
       pending line, no violation;
     - FAIL B5 (id never present): start=2, nothing written (as revision 4);
     - revision 4's "start 2 BEFORE B7" scenario is REPLACED by the ones above (B6 and B7 after the notify: disabled; B1 and
       B5 before it: nothing).
  B6 T-READ2 (read_s2.py --selftest) gains: (a) the nominal capture regenerated (A14-A18b lines; REV2 N-1; CMDN "11", CMD0 "00", PSI,
     H30 CONFIRMED, H31 CONFIRMED); (f) N35's transcript wrapped -> T2 FAIL, "H20/H31 NOT SEPARABLE" on both rows (the signature), the verdict FAIL;
     (g) N33 (c)'s transcript wrapped -> C1 FAIL, H30 REFUTED, PSI printing d=0x00000000 past=0x01E00023; (h) one LS device
     abandoned at E6, the others enumerated -> T2 FAIL, H31 INFO "mixed"; (i) a start=2 capture after a B6 FAIL with
     "boot disable cmd=0x00000000 why=start2" -> G1 parses it, C1 FAIL; (j) N2's transcript wrapped (the Competition Pro
     addressed, then dropped after its report-descriptor request, re-enumerated without it) -> H31 CONFIRMED (REV C-2);
     (k) a "bar size" start=2 capture with the bar0 line's "-" values -> G1 parses it; (l) N33 (c)'s transcript wrapped
     (at=14, note psi14) -> H30 "REFUTED (at 14h, tolerated by N-9 b)", C1 PASS (his N-9 b). Reader mutants K64, K65, K70,
     K74 (B7).
  B8 Not changed: T-INTV, T-CELLS, T-MMU-U, T-WORKER and its self-test (no new instruction class: the PSI read is
     usbh_hw_rd32; the rate loop is integer), T-REF2, T-STRUCT-U (its rows cover the new code as they stand: (b) the seam,
     (f) no PCIe literal), T-ID2, section 10's frozen checks (A26's reading aside).

11.2b Revision 6's rows (the delta's A15, B5 and B7, carried here as written):
  [Revision 6 (A2.7, A2.8), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A15, B5, B7 as ratified:]
    A15 11.2 T-READ2 (:1060) gains: (m) N36's transcript wrapped -> T3 PASS for the joystick, H32 CONFIRMED (cc=6), H33
        CONFIRMED; (n) N38's (keys on if2) with --kbd si -> H35 CONFIRMED naming DCI 7, H34 CONFIRMED; (o) N38u's with --kbd si
        -> H35 "no TD completed", T3 FAIL; the same with --kbd no -> H35 "no TD completed" listing the keyboard's state among
        its NOT SEPARABLE causes, T3 FAIL (A2-v (c)); (o2) N38u's with every epst deq edited to differ between snapshots ->
        H35 unchanged (deq not used: K98); (p) a hand-made capture (not F5's) with cc 36 recurring on the joystick's re-enumerated pipe and no port
        change, the receiver's pipes at n = 0, the mouse delivering -> H34 REFUTED "(c) not excluded"; (p2) the same but the
        receiver's if0 counting > 0 -> H34 CONFIRMED, the joystick's zero read with H32 (K99); (p3) F5's transcript (B9): both
        FS witnesses at EP State 1 with n = 0, no cc 36, the mouse delivering -> H34 NOT SEPARABLE, H35 "no TD completed"
        (review attempt 2 C-2, C-4); (q) S2's own [USBH] records
        (docs/gate4/s2_usbh_records.txt) wrapped, with --kbd no -> T3, T5 FAIL, H32 REFUTED "genuine STALL"-or-"late drop"
        read as INFO "revision 5 capture: no cc field, branch not decided", H33 INFO "a folded change not acted on" (#35), H34
        NOT SEPARABLE with INFO "revision 5 capture" (W1 not reached: the joystick's cc 36 was followed about 147 ms later by
        its port's change, #34 -> #35; W2 needs epst records, which a revision-5 capture has none of; review attempt 2 C-3),
        H35 NOT-REACHED (no epst records) - the reader's reading of S2 itself; (r) N36's transcript with the hid
        record's cc edited to 4 -> H32 INFO "drop not as STALL" (K97); (s) a capture without --kbd -> exit 2.
    B5  T-BOOT: unchanged (core 0 untouched). T-CELLS: unchanged. T-ENC-U gains the epst and ifx record packings, hid's cc and
        the 512-byte area offsets (2048 + 512k).
    B7  T-READ2: A15's cases (m)-(s), (o2), (p2), (p3); the reader's mutants K88-K90, K97-K99.

11.2c Revision 7's cases (the delta's R7.7, carried here as written):
  [Revision 7 (R7.7), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"; docs/gate4/ratifica_rev7.md); the delta's R7.7 as ratified:]
    R7.7  T-READ2 (:1221) gains these cases. Section 12, the --selftest sentence (:948-949) and the B7 line gain these mutants.
          K102-K113 are checked free in the table at Gate 3. K101 stays reserved to the unapplied A25.
          Every case is required. (t1) is the result the rule was fitted to, so the negative cases carry the evidence.
          THE S2b CAPTURE: the lines of docs/gate4/s2b_usbh_records.txt that carry a " #<seq>" record number, from "psi" on.
          The boot lines are left out, as they crash wrap() (S-7). It is wrapped as (q) is, with end=495. Its status lines
          carry x= by xs(t) = "0:9,1:802,2:138,3:<n>":
          - <n> = 0 before t = 140;
          - <n> = 43447 from t = 140 on.
          These are the real capture's last values (status line t=495 s, x=0:9,1:802,2:138,3:43447). They give the joystick
          count 14,354 (gone #48's xfer=) + 43,447 = 57,801.
          (t1) THE S2b CAPTURE, --demo si --kbd si. Expected:
               - T2 PASS, the joystick lineage {0738:2217, 0079:181c}, joined by (b) (#29-#33) and (c) (#57 to the single
                 candidate #28-#31);
               - T3 PASS: joystick 57,801 exactly, mouse 802, keyboard 138;
               - T4 PASS at 119293, with #47 the disconnect;
               - T5 PASS, the replug on hub port 2;
               - T6 PASS;
               - H22 "the replug on 2";
               - H32 INFO "re-enumerated as 0738:2217 with its descriptor asked (rdlen=49)";
               - H33 INFO "the identity before the change not recorded";
               - S2 VERDICT PASS.
          (t2) (t1) with xs's 3:<n> at 0 throughout -> T5 FAIL "the replugged joystick sent no report".
          (t3) (t1) cut after #46, end=120, with xs's 3:<n> = 14354 from t = 115 (the slot still held by 0738:2217) -> T3
               PASS, T4 FAIL, T5 FAIL, VERDICT FAIL (T4, T5) (MC-1).
               With end=118 the capture would be INVALID (it ends before 120 s), which proves nothing about T4 (U-2).
          (t4) (t1) with the mouse's first enumeration given a second candidate: after #14 (its addr), a record
               "hid t=<#14's t> slot=1 if=0 rd=dropped cc=6", followed by its gone and a re-enumeration of the mouse
               that keeps its hid record rdlen=52 (not rd=skip: for that variant see (t13)). The records are renumbered to keep
               the sequence whole (G1).
               -> two candidates, so (c) ties nothing. The replug 0079:181c is its own lineage and the joystick by name. T4
               FAILs (no unplug of that lineage) and T5 FAILs. Asserted besides, because K104 changes only these (U-3):
               - T2's line carries "device 0738:2217={0738:2217} links b" and "joystick={0079:181c} links -";
               - T3's line is "mouse 802, keyboard 138, device 0738:2217 14354".
          (t5) the nominal capture (case (a)) with the MOUSE unplugged and replugged at t > 20 s (a disconnect, its gone
               detach, a reconnect and its re-enumeration with reports), and the joystick never unplugged -> T4 FAIL, T5
               FAIL. The mouse's replug does not satisfy the joystick's.
          (t6) the existing non-boot mouse case (:1221) with its joystick replaced by (t1)'s joystick records -> T2 PASS, T3
               PASS (three lineages: keyboard, joystick, 'device <the mouse's id>'), T4 PASS, T5 PASS, S2 VERDICT PASS. The
               existing non-boot mouse case itself stays T2 PASS, T3 PASS and VERDICT PASS, unchanged.
          (t7) (t1) with the replug's slot ending in gone reason=abandon after its reports -> T6 FAIL naming the joystick.
          (t8) a fold at t > 20 s with its re-enumeration, and no disconnect record (the nominal capture with #29-#33's shape
               moved to t = 30 s on the joystick's port) -> T4 FAIL: a fold is not an unplug (R7.4).
          (t9) a fold whose next enumeration has no addr record -> H33 REFUTED "no addr record" (revision 6's text).
          (t10) two identical devices: (t1) with a second 0738:2217 instance on a free port, alive at the same time as the
               first -> T2 FAIL "two instances alive at once".
          (m) amended: H33 INFO "the identity before the change not recorded" (R7.5). (q), S2's records, and every other
          existing case keep their expected rows. The nominal capture (0079:181C alone) still names it the joystick.
          Mutants, each with its killing case:
          K102 the joystick named by revision 6's rule (0079:181C's instances only): (t1), T4 FAIL.
          K103 T3 counting one identity of a lineage only: (t1), the count 57,801 asserted exactly.
          K104 link (c) without the single-candidate condition: (t4).
          K105 H33's "same" taken as true when the earlier dev record is missing: (t1) and (m).
          K106 T6 over the first three VID:PIDs (revision 6's `three`): (t7).
          K107 the three devices as the keyboard, mouse and joystick lineages (draft 2's R7.3): the existing non-boot mouse
               case and (t6), T3 FAIL.
          K108 T5 accepting a later instance of ANY lineage: (t5).
          K109 T4 without its disconnect condition: (t8).
          K110 link (b) without its "no connect or disconnect" condition: (t11).
          (t11) a stranger after a real unplug (review 3's t11b, the S-4 scenario). Take THE S2b CAPTURE, remove #32-#36 and
               #47-#48 (so the fold's re-enumeration and the unplug are absent), and add after #31, on hub=0.4, a port record
               ev=disconnect, then a connect. A new 3/0/0 device (abcd:0001) is then enumerated there on slot 4 (slot 3 stays the replug's): reset, addr,
               dev, if, with reports. Records are renumbered (G1).
               -> the new device's lineage carries "links -". It does NOT join #28's lineage, because the disconnect breaks
               link (b). Asserted on its T2 line.
          (t12) a late-dropped device with its own dev record (review 2's S-2 case, review 3's t4b). Take (t1), and add a device
               Y on hub port 2, free until the joystick's replug at t = 140 s, with golden N45's signature: rd=stall, a folded connect, gone detach xfer=0, and a replug with
               rd=skip. All of it falls between t = 20 s and t = 119 s, so it comes before the joystick's replug #57. Then, under
               K111, Y's replug would consume #28's candidate and the joystick's replug would find none. Records are
               renumbered.
               -> Y is its own lineage, links "ab" (its replug tied by (a), its VID:PID being recorded). The joystick lineage is
               unchanged, {0738:2217, 0079:181c} links "bc". T2-T6 and VERDICT PASS.
          (t13) (t4) with the mouse's re-enumeration logging rd=skip, as a real device on the drop list does (MC-2). The mouse's
               skip comes at a point with exactly one candidate, its own drop, so it ties there and consumes it. The joystick's
               replug #57 then finds one candidate, #28, and ties. -> mouse lineage links "c", joystick lineage {0738:2217,
               0079:181c} links "bc", T2-T6 PASS, VERDICT PASS.
          (t14) (t1) with a status line at t = 130 reporting lost=1 (before #57) -> (c) ties nothing. The replug is its own
               lineage, and T4 and T5 FAIL.
          K112 the consumption corner removed (a candidate counted after it has tied): (t13), #57 finds two candidates, T4 and
               T5 FAIL.
          K113 the lost corner removed: (t14), PASS where FAIL is expected.
          K111 link (c) applied even when B's VID:PID matches an earlier instance: (t12). Y's replug joins #28's lineage (T2's
               line), and the joystick's replug is left untied (T5 FAIL).
  [Revision 7 (B7), 2026-11-25: T-READ2 (read_s2.py --selftest): R7.7's cases (t1)-(t14), (m) amended; the reader's mutants K102-K113.]

11.3 T-ENUM's scenarios (each a script for the fake; the nominal topology is the S2 plan's: the internal hub HS on root
  port 1 with 4 ports, the keyboard LS on port 1, the mouse LS on port 2, the Competition Pro FS on port 3, port 4 free;
  w50 = 0x000138C0 unless named):
  N1  nominal, variant A joystick: the whole tree, every if/hid record, reports counted for the three; no err. Revision 5 (A30): under the fake's PSIC 1 (A27) the transcript gains the psi record (psic=1 d=0x01E00023 past=0x00000000 hs=3 fs=1 ls=2) before up, and an addr record per device (the hub sctx=3, the keyboard and mouse sctx=2, the joystick sctx=1).
  N2  nominal, variant D joystick: rd=dropped; its re-connection by the fake 1 s later; no second report request; reports
      counted after.
  N3  hot-plug: the joystick unplugged at t = 40 s (gone), replugged on port 4 at t = 50 s (new slot, route 4, parent 1.4).
  N4  an external FS hub on port 4 with a LS device on its port 2: route 0x00024, parent = the internal hub's slot, port 4
      (footnote 108's rule); the TT model delivers only with these fields.
  N5  the hub's status bInterval FFh (-> 11), 10h (-> 15), 0Ch (-> 11).
  N6  a multiple-TT hub (protocol 2): MTT 0, no SET_INTERFACE, the tree as N1.
  N7  PPC = 1 with PP = 0 on root port 1: PP written, 20 ms, then the connect; PPC = 0: no PP write.
  N8  w50 = 0x000137AD: the TT quirk waits before each control TD to the FS joystick (no Babble); the same with the quirk
      mutated off: Babble (K12).
  N9  a disconnect during enumeration (after E7): the slot removed, the token released, the next port proceeds.
  N10 debounce: connect, disconnect at 50 ms, connect: one enumeration, a debounce note.
  N11 STALL on a hub class request: one retry then the hub abandoned with its subtree (H14); STALL on GET_DESCRIPTOR(report):
      rd=stall, the device kept.
  N12 a transaction error on an interrupt IN: reset, re-armed, counted; four in 10 s: disarmed.
  N13 Address Device failing once (code 4): Disable, Enable, retry, success; failing twice: abandoned WITH ITS PORT
      DISABLED BEFORE THE TOKEN IS RELEASED (C2-5), on a hub port (ClearPortFeature(PORT_ENABLE)) and, in a variant, on a
      root port (PED written 1), and the next queued device then enumerates with no two-at-address-0 violation; and the
      disable failing (C3-5): a hub port's ClearPortFeature(PORT_ENABLE) STALLing twice -> the hub and its subtree
      abandoned, the hub's upstream root port disabled (PED 1), then the token released; a root port whose PED reads back
      1 after the write -> DEAD why=ped, the token never released.
  N14 FS bMaxPacketSize0 64 (Evaluate Context A1), and 7 (abandoned).
  N15 descriptors: an IAD and unknown types skipped; a short interface descriptor (abandoned); a configuration of 3,000
      bytes (abandoned, cfglong note); a third HID interface (if3 note, not armed).
  N16 depth: six hubs in a chain (the sixth not enumerated, deep note); a 15-port hub (configured; no port powered,
      nothing below it enumerated, a port16 note: N2-1).
  N17 over-current on a hub port (port record ev=oc; nothing re-powered).
  N18 Event Ring Full: 140 events between two polls (erf note; the run continues).
  N19 ring wraps: 300 interrupt reports on one ring (the transfer ring wraps twice); 200 events (the event ring wraps);
      140 commands (the command ring wraps) by repeated plug/unplug.
  N20 late events: Transfer Events for a slot after its Disable Slot (late counted, dropped).
  N21 the internal hub disconnects: the whole tree removed; it reconnects: re-enumerated.
  N22 a USB 3 root port change (ss note; cleared; nothing else).
  N23 start failures, each DEAD with its why and the R/S guard as 6.12: caplen 0xFF (all-ones dword; no USBSTS read, no
      unaligned access), CNR stuck, HCH 0 then stuck, HCRST stuck, PAGESIZE without bit 0, MaxSlots 4, spb 129, xECP of 33,
      no USB 2 protocol, (the PSI failures are N33), DMA readback differs, Run stuck.
  N24 run-time DEAD: an all-ones MMIO read; USBSTS.HSE; a command timeout with CRR stuck (abort, 5 s, DEAD); the guard
      (a maintenance call outside usbh_dma, planted by the harness); and an abort RACE (N2-6): the command's own Success completion
      arrives after CA is written - the waiter is resolved Success, the ring restarted, no DEAD
  N25 start = 2: the worker never touches XB (the fake fails any access) and returns 1.
  N26 the log ring full (300 records with core 0 not draining): 256 kept, lost 44, the transcript's first 256 equal N1's
      prefix.
  N28 the torn event (C-5): the event of 11.1's torn model is accepted only with its final contents; never a stale one.
  N29 ClearTTBuffer (C-4): a control split to the LS keyboard fails once at its IN data stage (transaction error): Reset
      Endpoint, ClearTTBuffer with wValue 0x8000 | addr << 4 to the internal hub, Set TR Dequeue, the retry succeeds and
      the mouse's next control transfer through the same TT succeeds; a variant with a STALL (code 6) on the LS keyboard's
      GET_DESCRIPTOR(HID report), N11's case (revision 4, Gate 2 N3-4: a class request to it was not reachable as
      written): ClearTTBuffer sent too (the busy-TT model treats it as a no-operation), rd=stall logged (C2-7).
  N30 the toggle (C-1): a transaction error on the keyboard's interrupt IN: the pipe reset with ClearFeature; the next
      reports arrive and are counted.
  N31 a failed hub Configure Endpoint (C-3): Disable Slot, abandoned, no request to the hub after the failure.
  N32 two connects at once (C-2): the mouse and the joystick connect in the same poll; the second is reset only after the
      first's E8.
  N33 the PSI at start (A1.3; the PSIs at 10h strictly, his N-9 a): (a) PSIC 2, 0x00050034 (PSIV 4, 5 Gb/s) and 0x000A0035 (PSIV 5, 10 Gb/s), 18h = 0x00000000 (so the 14h reading,
      0x000A0035 and 0x00000000, holds no 480 Mb/s either): no 480 Mb/s, no PSIV 1 or 2, no 1.5 or 12
      Mb/s, so only guard (i) decides it (REV2 C-3) -> DEAD psic, the psi record before the dead record;
      (b) PSIC 1, the dword asymmetric (PLT 2, 0x01E000A3), 14h = 0x00000000 -> DEAD psic; (c) PSIC 1, 10h = 0x00000000 and 14h =
      0x01E00023 -> RUN by the 14h reading (his N-9 b): HS 3, the psi record with d=0x00000000 past=0x01E00023
      hs=3 at=14, a note what=psi14 n=3, the tree as N1 (H30's "tolerated" transcript; in draft 3 this case was
      DEAD psic); (d)
      PSIC 3 defining 1.5, 12 and 480 Mb/s with PSIVs 5, 6, 3 (0x05DC0015, 0x000C0026, 0x01E00023) -> DEAD psic
      (A1.3.3 (iii); PSIVs other than 1 and 2, so the C-4 guard does not fire first and K60 is decided by this case); (e) PSIC 9
      with Next 8 -> DEAD xecp; (f) PSIC 2, 0x01E00023 and 0x01E00024 (two 480 Mb/s dwords, PSIVs 3 and 4; only (i)'s "more than one" decides it)
      -> DEAD psic; (g) PSIC 0 -> the defaults, no psi
      record, the tree as N1 (revision 4's nominal); (h) PSIC 1, one 480 Mb/s PSI with PSIV 1 (0x01E00021) -> DEAD psic
      (his C-4 a); (i) PSIC 2, 0x01E00023 and a 5 Gb/s PSI with PSIV 2 (0x00050032) -> DEAD psic (his C-4 a); (j) Next
      = 0 with PSIC 1 at 10h -> RUN, the psi record with past=- (no witness read: REV N-7). DATED CHANGE, his N-9 b:
      (k) PSIC 1, 10h = 0x00000000 and 14h = 0x00000000 -> DEAD psic (neither reading); (l) Next = 0, PSIC 1, 10h =
      0x00000000, 14h = 0x01E00023 -> DEAD psic (no 14h reading where the extent is unknown; the fake fails any read
      of 14h in this case); (n) PSIC 1, 10h = 0x00050031 (PSIV 1, 5 Gb/s: not 480, so no selection at 10h) and 14h =
      0x01E00023 -> RUN via 14h, at=14 (C-7 fix (a): the 10h set's guard does not stop the 14h reading); (o) PSIC 2,
      10h = 0x00000000, 14h = 0x01E00023, 18h = 0x000C0026 (12 Mb/s, PSIV 6) -> DEAD psic (guard (iii) on the 14h
      reading; the check's N-9); (m) PSIC 1, 10h = 0x00000000, 14h = 0x01E00021 (PSIV 1) -> DEAD psic (the guards apply to
      the 14h reading too).
  N34 the root-port speed check (A1.3.4): PSIC 1, the internal hub's port reporting speed 1 after its reset ->
      abandoned, PED written 1 BEFORE the token is released, err step=E2 cc=0 act=abandon, note what=speed; the same
      port under PSIC 0 -> enumerated as FS.
  N35 the convention refused (the fake's lsfs_refuse, B2): every Address Device of an LS/FS slot completes with
      Parameter Error (17) -> each LS/FS device abandoned after its one retry (E6), its port disabled first; the hub
      enumerated and kept; no violation. Its transcript is T-READ2 (f)'s capture (the "H20/H31 NOT SEPARABLE" signature; REV2 N-1).
  N27 the maintenance (the non-coherent model's point; also run as mutants K1-K5): the nominal run fails if any clean of a
      TRB, an Input Context or a DCBAA entry, or any civac of an event line, an Output Context or an IN buffer, is removed.
  [Revision 6 (A2.8), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A18, B6 as ratified:]
    A18 11.3 T-ENUM (:1114-1201): gains N36-N49 (B6); N15's "a third HID interface (if3 note, not armed)" (:1140-1141) -> "a
        fifth HID interface (ifmax)"; N1's golden regenerated (no ifx record: every S2-like device's interfaces armed; the
        nominal LS keyboard's two HID interfaces unchanged), every golden whose device gains an armed interface, an ifx record
        or an epst record re-cut and reviewed.
    B6  T-ENUM's new scenarios (each with its golden, reviewed by hand, pinned):
        N36 S2'S JOYSTICK: the Competition Pro, variant T, on hub port 4: its report request unanswered, the control TD
            completes STALL (F1); its folded change (F2) is read 237 ms after the STALL completes (S2's #28 t = 1,021 to #35
            t = 1,258; review N-10), at E15's wait's port read (HB_W_CLR) -> rd=dropped cc=6, gone reason=detach, a reset of
            port 4, the re-enumeration with rd=skip, its reports counted; no cc 36 record.
        N37 THE FOLDED CHANGE ALONE: the LS mouse departs and returns within one hub status period while configured (F2) ->
            gone reason=detach, a reset of its port, a new addr and dev record, reports counted after.
        N38 THE RECEIVER (F4), conforming, keys on if2: all three HID interfaces armed (rings A-C), reports counted on DCI 3
            (if0, F.3: every Interval) and DCI 7 (if2, the keys); two epst snapshots (the scenario runs 130 s), deq not
            compared.
        N38u THE RECEIVER, NAK VARIANT: every IN NAKed -> no report; the epst records: st=1, n=0, enq one past its arming, on
            all three pipes; deq the fake's running value (B9).
        N39 A DEPARTURE WITH THE PIPE ARMED: a configured FS device departs and returns 600 ms later as two status changes
            (not folded): cc 36 on its interrupt IN (F3), the bounded reset loop, then the disconnect -> removal; the queued
            pipe reset dropped with the slot; then the attach -> re-enumeration.
        N40 FIVE HID INTERFACES: four armed (A-D), one note ifmax n=5, one ifx record for the fifth.
        N41 A ROOT-PORT FS DEVICE WHOSE REPORT DESCRIPTOR GENUINELY STALLS (no hub: no TT): rd=stall cc=6 at once, no 1 s wait,
            reports counted.
        N42 A GENUINE STALL BEHIND THE TT: the device stays: the 1 s wait, then rd=stall cc=6, the device kept, its reports
            counted.
        N43 THE REMOVAL AFTER THE DEBOUNCE (review C-1): a folded change on port 3 while a J_ENUM of port 4 waits 1 s under U7,
            so port 3's child's J_REMOVE runs after port 3's 100 ms debounce has ended -> at the child's free, port 3's J_ENUM
            is queued; the re-attached device enumerated.
        N44 A ROOT-PORT FOLDED CHANGE (review C-1): a root-port FS device; a Port Status Change Event with CSC = 1, CCS = 1, PED
            = 0 on its port while configured -> gone reason=detach, a port reset, a new addr and dev record.
        N45 THE LATE DROP (review C-2): the Competition Pro's folded change read 1,200 ms after its request (later than the 1 s
            bound) -> rd=stall cc=6, the pipe armed, cc 36 and its resets, the rule-1 detach -> the VID:PID on the dropped list
            (A2-vii) -> the re-enumeration with rd=skip, reports counted; exactly one report-descriptor request per attach,
            two in all.
        N46 AN ENDPOINT ABOVE 512 BYTES (review N-7): a HS HID device with a 1,024-byte interrupt-IN endpoint -> not armed, note
            mpsmax n=1024, its ifx record; its other HID interface armed.
        N47 THE CHANGE LEFT FROM THE RESET (review C-1): a C_PORT_CONNECTION set during H8 (the fake raises it at the reset's
            start) and read after the enumeration with PORT_ENABLE 1 -> note cconn, cleared, the child kept, no gone record.
        N48 IDEMPOTENCE (review C-1): two folded changes on one port, the second read while the child's J_REMOVE is the
            running job -> one gone record, one re-enumeration.
        N49 AN ABANDONED DEVICE IS NOT RE-ENUMERATED AT ITS FREE (review attempt 2 C-1): an FS device whose E6 fails twice on
            a hub port (abandoned, its port disabled first, conn left 1) -> one gone reason=abandon, no second enumeration of
            that port until its next connection change; then a folded change on it -> rule 1 is not applied (no child), the
            attach enumerates it once.
        N-epst-civac: within N38u, the fake's controller writes each Output Endpoint Context's EP State only to DRAM (D6.2's
            model): a read without the civac sees the zeroed page (K85).


12. THE MUTANTS (releases/R0568_USB_Enumeration/tests/host/mutate_usbh.sh; registered DISABLED TRUE and run by name, the
    R0562/R0564/R0567 pattern; each a scratch copy; each must make at least the named test fail; a mutant that passes is a
    FAIL)
-----------------------------------------------------------------------------------------------------------------------

| id | the mutation | killed by |
| K1 | usbh_hw_clean of a command TRB removed | T-ENUM N27 (command timeout under the non-coherent model) |
| K2 | usbh_hw_civac before the event reads removed | T-ENUM N27 (no event seen) |
| K3 | the Input Context's clean removed before Address Device | T-ENUM N27 (the fake reads a zero context: Parameter Error) |
| K4 | the IN buffer's civac before the doorbell removed | T-ENUM N27 (the dirty-line write-back violation) |
| K5 | the civac of the Output Slot Context before E7's read removed | T-ENUM N27 (a stale Slot State: abandoned) |
| K6 | the hub order: GetHubDescriptor before SET_CONFIGURATION | T-ENUM N1 (the fake's "undefined" violation) |
| K7 | the hub fields set by Evaluate Context after Configure Endpoint | T-ENUM N1 (Parameter Error; the TT model refuses the children) |
| K8 | Parent Hub Slot ID left 0 for LS/FS children | T-ENUM N1 (split errors), T-ENC-U |
| K9 | the Route String with the internal hub's field shifted (port << 4) | T-ENUM N1, N4, T-ENC-U |
| K10 | the token taken after the port reset (E3, revision 1's place) instead of before it | T-ENUM N32 (the fake's two-at-address-0 violation, Gate 2 C-2) |
| K11 | the debounce removed | T-ENUM N10 |
| K12 | the TT quirk removed | T-ENUM N8 (Babble) |
| K13 | the cycle state taken from the Output Endpoint Context in Set TR Dequeue | T-ENUM N12 (EP_CTX_BROKEN_DCS model) |
| K14 | a dequeue pointer set to a Link TRB | T-ENUM N19 with N12 at the wrap (AVOID_DQ_ON_LINK model) |
| K15 | a TRB written into the upper half of a ring page | T-ENUM N19 (TRB_OVERFETCH model) |
| K16 | ERDP written after every poll, empty or not | T-ENUM (the fake records two equal ERDP writes, p.166) |
| K17 | the consumer cycle not toggled at the event ring's wrap | T-ENUM N19 |
| K18 | SET_CONFIGURATION(0) sent to a hub after its failed Configure Endpoint (revision 1's text) | T-ENUM N31 (Gate 2 C-3) |
| K19 | the PORTSC write without the PRESERVE mask (read value written back) | T-ENUM N7/N3 (the fake's PORTSC violation) |
| K20 | Disable Slot before Stop Endpoint on removal | T-ENUM N3 (the fake's "endpoints Stopped or idle" check) |
| K21 | a late event dereferencing the freed slot (the late check removed) | T-ENUM N20 |
| K22 | the R/S guard removed (USBCMD written with CNR stuck) | T-ENUM N23 |
| K23 | the 64 us floor removed | T-ENUM (a scenario with spurious wakes: polls per fake second above 15,625 fail the pace assertion) |
| K24 | the step polling MMIO (USBSTS) every poll | T-ENUM (the fake counts MMIO reads per idle poll: > 0 fails) |
| K25 | the report descriptor asked again after rd=dropped | T-ENUM N2 |
| K26 | a TEST_MODE SET_FEATURE built for a device | T-ENUM (the violation), T-STRUCT-U |
| K27 | the core-3 branch in smp_idle before the core-2 branch | check_usb_worker.sh U1 |
| K28 | a call of uart0_puts in usb_hub.c | check_usb_worker.sh U4/U11, T-STRUCT-U |
| K29 | the drain not checking uart0_tx_room | T-CELLS's drain harness (the UART model's synchronous-drain counter > 0) |
| K30 | the reader judging a capture with zero joystick reports as PASS | T-READ2 |
| K31 | the reader ignoring "WARNING flip-mbox" | T-READ2 |
| K32 | the reader accepting a replug with zero reports after it | T-READ2 (Gate 2 C-12) |
| K33 | the reader treating rule L as a criterion without --cck DIFFERS | T-READ2 |
| K34 | R0568-1 removed | T-REF2 |
| K35 | R0568's declared mmu.c patch one line short | check_smp_release.sh R8 and B12 (the view cannot be made) |
| K36 | usb_boot_run reading XB once (a capability read on core 0) | T-BOOT (the fake fails a core-0 access to XB) |
| K37 | g_usb_ctx filled after smp_rpi4_release_all | check_cores_board_structure-style source row in T-STRUCT-U (a) and T-BOOT's order assertion |
| K38 | the second civac of the event double-read removed | T-ENUM N28 (a stale event accepted; Gate 2 C-5) |
| K39 | core 0's disable on a latched core-3 fault removed | T-BOOT (Gate 2 C-10) |
| K40 | core 0's disable on a frozen poll counter removed | T-BOOT (Gate 2 C-10) |
| K41 | core 0's disable written with the link down | T-BOOT (the fake records a configuration write without link) |
| K42 | the reader never returning VOID (a stacked FAIL resting on a refuted H11 read as FAIL), and its twin, always VOID | T-READ2 (Gate 2 C-11) |
| K43 | ClearTTBuffer removed from the control pipe reset | T-ENUM N29 (the TT stays busy; Gate 2 C-4) |
| K44 | ClearFeature(ENDPOINT_HALT) sent only after a Stall (revision 1's rule) | T-ENUM N30 (the toggle model; Gate 2 C-1) |
| K45 | USB_CNTKCTL_CLR_EVNTIS set to 0x10000 in usb_cells.h (revision 4, Gate 2 C3-3: 0 does not assemble, "immediate out of range"; 0x10000 assembles as `and x0, x0, #0xfffffffffffeffff`) | T-ENC-U (the header's value), check_usb_worker.sh U5 on the rebuilt ELF (U5 compares against its fixed literal `#0xfffffffffffdffff`, not the header) (Gate 2 B-1 (a), N2-4, C3-3) |
| K45b | the bic of USB_CNTKCTL_CLR_EVNTIS deleted from smp_usb_worker.S | check_usb_worker.sh U5 on the rebuilt ELF (T-ENC-U cannot see the .S: N2-4) |
| K46 | -fno-jump-tables removed from one unit holding a dense switch | check_usb_worker.sh U6 (br) or U10 (.rodata adrp) on the rebuilt ELF (Gate 2 C-7) |
| K46b | -fno-tree-switch-conversion removed from a unit holding a value-returning switch | check_usb_worker.sh U4 (.rodata* size > 0: CSWTCH) on the rebuilt objects (Gate 2 C2-3) |
| K46c | a local `uint32_t t[12] = {...}` added to usb_enum.c | U4 (source clause and .rodata* size > 0: the .LC blob) (C2-3) |
| K46d | a local `struct` of 64 bytes initialised `= {0}` added to usb_hub.c | U4 (source clause), U3 (memset) (C2-3) |
| K47 | the port disable removed from an abandonment that holds the token | T-ENUM N13 (two at address 0; Gate 2 C2-5) |
| K48 | core 0's stall trigger not restricted to start == 1 | T-BOOT (start 2 before the notify writes or prints pending; Gate 2 C2-1) |
| K49 | a torn stat read counted as "equal" | T-BOOT (the torn scenario trips at the third line; C2-1) |
| K50 | ClearTTBuffer skipped on a control STALL | T-ENUM N29's STALL variant (Gate 2 C2-7) |
| K51 | the reader VOIDing on a whole hypothesis (H11 refuted by MaxPorts voids C1) | T-READ2 (C2-2) |
| K52 | the waiter of an aborted command failed although its own Success completion arrived | T-ENUM N24's abort variant (Gate 2 N2-6) |
| K53 | the V table not closed (revision 3's table: C2 on "none", T1-T6 without C1's / T1's parts) | T-READ2 (e) (the N23 MaxSlots-4 boot 2 reads FAIL, not VOID; Gate 2 B3-1) |
| K54 | a failed hub-port disable releasing the token anyway, and its twin, a root port's PED not read back | T-ENUM N13's C3-5 variants (two at address 0; no DEAD ped) (Gate 2 C3-5) |
| K55 | core 0's disable latched at B7's Command write (revision 4's rule) | T-BOOT (FAIL B6 with the link up: Command 0x146 left, R0567's end rule) |
| K56 | B7's pre-sizing Command 0 write skipped | T-BOOT nominal (the fake's "BAR sized with memory decode on") |
| K57 | W5's 480 Mb/s requirement removed | T-ENUM N33 (a) (DEAD psic expected) |
| K58 | the PSI dwords read from 0Ch | T-ENUM N1's golden (0Ch = 0, then its "14h" reading finds 10h's dword: the psi record reads d=0x00000000 at=14 instead of d=0x01E00023 at=10) |
| K59 | LS/FS Slot Context Speed written as the HS PSIV | T-ENUM N1 (the convention model's Parameter Error), T-ENC-U |
| K60 | A1.3.3's LS/FS guard removed | T-ENUM N33 (d) |
| K61 | E2's root-port speed check removed | T-ENUM N34 |
| K62 | the psi record written after W5's checks | T-ENUM N33 (a)'s golden (no psi record before dead) |
| K63 | the PSI read not bounded by the capability's extent | T-ENUM N33 (e)'s golden (DEAD xecp expected) |
| K64 | the reader reading H31 CONFIRMED (or REFUTED) on the signature capture, not NOT SEPARABLE | T-READ2 (f) |
| K65 | the reader's G1 rejecting the revision-5 boot lines | T-READ2 (a) |
| K66 | usb_boot_run continuing after pcie_rpi4_reset's released = 0 | T-BOOT FAIL B1 (the fake's bridge-reset violation) |
| K67 | S0 restored to revision 4's seven reads before S1 | T-BOOT nominal (the same violation) |
| K68 | A1.3.3 (ii)'s PSIV 1/2 guard removed | T-ENUM N33 (h), (i) (DEAD psic expected) |
| K69 | the notify flag set only on a recognised reply | T-BOOT's both-unrecognised scenario (no "> D disable" line) |
| K70 | the reader keying H31 on dev records, not addr records | T-READ2 (j) (it would read "mixed") |
| K71 | the 14h reading removed (draft 3's DEAD) | T-ENUM N33 (c) (RUN expected; his N-9 b) |
| K72 | the 14h reading taken with Next = 0 | T-ENUM N33 (l) (the fake's 14h-read failure; DEAD psic expected) |
| K73 | the guards (ii), (iii) not applied to the 14h reading | T-ENUM N33 (m) (DEAD psic expected) |
| K74 | the reader reading H30 CONFIRMED on at=14 | T-READ2 (l) |
| K75 | the withdrawn narrowing restored: a 10h set that trips (ii) or (iii) is DEAD before 14h is tried | T-ENUM N33 (n) (RUN expected) |
| K76 | guard (iii) alone not applied to the 14h reading | T-ENUM N33 (o) (DEAD psic expected) |
Not a mutant: the notify flag set unconditionally AFTER usb0_prop returns (no scenario distinguishes it from before:
every path after the call reaches the flag; an equivalent mutant, recorded). Its conditional variant is K69.

[Revision 6 (A2.8), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A19, B8 as ratified:]
  A19 12 the mutants (:1202-1291): gains K77-K100 (B8).
  B8  The mutants (each must make at least the named test fail):
      | K77 | H9r removed (a connected change on a live child only debounces) | T-ENUM N36, N37 |
      | K78 | H9r not applied while the child's own enumeration is in progress on that port (HB_W_CLR's case) | T-ENUM N36 |
      | K79 | E15's STALL behind a TT kept as rd=stall (rule 2 removed) | T-ENUM N36 |
      | K80 | rule 2 applied without the TT condition | T-ENUM N41 (the 1 s wait changes its golden) |
      | K81 | rule 2's dropped-list entry omitted | T-ENUM N36 (the re-enumeration asks again: no rd=skip) |
      | K82 | rule 2's timeout recorded rd=dropped, not rd=stall | T-ENUM N42 |
      | K83 | the arming bound back to two | T-ENUM N38 (no report on DCI 7: if2 unarmed) |
      | K84 | the bound five (past the slot's ring pages) | T-ENUM N40 (the golden; a ring page outside the slot's) |
      | K85 | the epst read without its civac | T-ENUM N38u (st=0: the stale page) |
      | K86 | epst's EP State read from the Input Context | T-ENUM N38u |
      | K87 | the ifx record omitted | T-ENUM N40 |
      | K88 | the reader accepting a capture without --kbd | T-READ2 (s) |
      | K89 | the reader reading H33 CONFIRMED without the reset, the new addr and the dev record that follow | T-READ2 (q), (m) |
      | K90 | the reader reading H35 "no TD completed" from one snapshot, not two | T-READ2 (o) |
      | K91 | the slot-free J_ENUM omitted | T-ENUM N43 (the re-attached device never enumerated) |
      | K92 | H9r not applied at root ports | T-ENUM N44 |
      | K93 | the late-drop dropped-list entry omitted (A2-vii) | T-ENUM N45 (a third report-descriptor request) |
      | K94 | the mpsmax check removed | T-ENUM N46 (a TRB length of 1,024 over a 512-byte area: the golden) |
      | K95 | H9r without its PORT_ENABLE condition | T-ENUM N47 (a gone record for a live child) |
      | K96 | the idempotence guard not extended to the running J_REMOVE | T-ENUM N48 (two gone records) |
      | K97 | the reader reading H32 CONFIRMED without cc=6 | T-READ2 (r) |
      | K98 | the reader requiring an unmoved deq for "no TD completed" | T-READ2 (o2) |
      | K99 | the reader reading H34 from the joystick's witness alone | T-READ2 (p2) |
      | K100 | the slot-free J_ENUM queued for every removal, not only H9r's | T-ENUM N49 (the abandoned device enumerated again, without end within the scenario's bound) |

      [Revision 7 (R7.7), 2026-11-25, RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's mutants K102-K113 as ratified (K101 stays reserved to the unapplied A25):]
      | K102 | the reader: the joystick named by revision 6's rule (0079:181C's instances only) | T-READ2 (t1), T4 FAIL |
      | K103 | the reader: T3 counting one identity of a lineage only | T-READ2 (t1), the count 57,801 asserted exactly |
      | K104 | the reader: link (c) without the single-candidate condition | T-READ2 (t4) |
      | K105 | the reader: H33's "same" taken as true when the earlier dev record is missing | T-READ2 (t1) and (m) |
      | K106 | the reader: T6 over the first three VID:PIDs (revision 6's `three`) | T-READ2 (t7) |
      | K107 | the reader: the three devices as the keyboard, mouse and joystick lineages (draft 2's R7.3) | T-READ2 the existing non-boot mouse case and (t6), T3 FAIL |
      | K108 | the reader: T5 accepting a later instance of ANY lineage | T-READ2 (t5) |
      | K109 | the reader: T4 without its disconnect condition | T-READ2 (t8) |
      | K110 | the reader: link (b) without its "no connect or disconnect" condition | T-READ2 (t11) |
      | K111 | the reader: link (c) applied even when B's VID:PID matches an earlier instance | T-READ2 (t12) |
      | K112 | the reader: the consumption corner removed (a candidate counted after it has tied) | T-READ2 (t13), #57 finds two candidates, T4 and T5 FAIL |
      | K113 | the reader: the lost corner removed | T-READ2 (t14), PASS where FAIL is expected |


13. ACCEPTANCE (final; the Release Document carries the same list)
------------------------------------------------------------------

AT-1  ADR-0090 and ADR-0088 Addendum A1 RATIFIED after a blind Gate 2, before any code; placed at Gate 3 unchanged below
      their status lines.
AT-1b ADR-0090 Amendment A1 and ADR-0088 Addendum A2 RATIFIED after a blind Gate 2, before any code of A1's; placed at
      Gate 3 below ADR-0090's text and after ADR-0088's Addendum A1.
AT-2  With AMINDS_USB_HOST=OFF the F, H, bootstrap and probe (P) images are cmp-identical to B's (kernel8.img and ELF); no
      default ELF holds a USB-host symbol (T-ID2).
AT-3  Rule L on core 0 does not move: check_cck_structure.sh --verify prints "check_cck_structure: PASS" against 8d83b210
      (10.8 (a)); the strict comparison of U's ELF against the base ELF reads SAME at SC1 and SC2, or its DIFFERS is
      recorded and S2's rule-L row becomes a criterion (10.8 (b)); T-STRUCT-U (g) (10.8 (c)).
AT-4  U builds; R0568-1..6 fire (T-REF2); check_rpi4_boot_image.sh, check_usb_worker.sh, the den scan adding no new rejection on U's ELF (its per-rule results equal B's F ELF's; F-1, W9-4 on the shipped ELF, recorded separately; A1.4), the flip scan and the
      amended check_cores_board_structure.sh pass on U's ELF; and U4 passes ON THE REAL UNITS' OBJECTS: every .rodata*
      section of usb_worker.c.obj, usb_xhci.c.obj, usb_enum.c.obj and usb_hub.c.obj of size 0 (objdump -h), recorded
      (ADR-0090 D1.1; Gate 2 C2-3).
AT-5  T-ENC-U, T-INTV, T-CELLS, T-BOOT pass, with revision 5's scenarios (B4, B5).
AT-6  T-ENUM passes, N1-N35 (N33 (a)-(o)): every scenario's transcript equals its pinned golden lines; no violation recorded.
AT-7  T-MMU-U passes (R-SMP-MAPCOUPLE's re-check).
AT-8  T-STRUCT-U, T-WORKER (with its self-test), section 10's amended and still-holding checks; every mutant of section 12, K1-K76,
      killed; T-READ2.
AT-9  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock (the R0566
      freeze form).
AT-10 S2 (his): read_s2.py on r0568_s2_usbhost.log with his --demo answer prints "S2 VERDICT PASS"; every H18-H31 row
      recorded CONFIRMED, REFUTED or NOT-REACHED. An INVALID verdict is repeated once and is not a reading. A FAIL is the
      board's answer: the release records it and a corrective release follows (Roadmap §9B, Contingency).
AT-11 ADR-0088's owed row (the four USB 2.0 package files) discharged, the Gate 2 reviewer accepting
      docs/gate0/sources_r0568.md §2.
AT-12 Every [P2:Hn] of ADR-0090 re-read against S1's reading and recorded (ADR-0090 D15.4) before the S2 image is built;
      in the stacked case of his D2 (a), the tolerance rule of ADR-0090 D15.5 (a) applied and recorded instead, and
      read_s2.py run with --s1 on boot 1's capture (D15.5 (c)).
      Done at Gate 3 step 1 against S1b (docs/gate3/a1_impact.md §4): every [P2:Hn] stands but [P2:H12]'s part
      "PSIC = 0", replaced by A1.3; D15.5's stacked rule does not apply (A1.7 I-6). (Revision 5, A32.)
      [Revision 6 (A2), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A20 as ratified:]
        A20 13 acceptance (:1292-1326): AT-1c "ADR-0090 Amendment A2 RATIFIED after a blind Gate 2, before any code of A2's"; AT-6
            "N1-N35" -> "N1-N49"; AT-10 (:1315) reads S2b: "read_s2.py on r0568_s2b_usbhost.log with his --demo and --kbd answers
            prints S2 VERDICT PASS; every H18-H35 row recorded".


14. GATE 3's ORDER OF WORK, AND THE S1 DEPENDENCY (Opus, gate-new-mechanism-implementation)
------------------------------------------------------------------------------------------

0. Preconditions: ADR-0090, ADR-0088 A1, ADR-0090 A1 and ADR-0088 Addendum A2 ratified (REV2 C-5); R0567 FROZEN and merged to main (S1 FAILED, S1b
   PASSED, its Gate 4 passed); main merged into r0568-gate0 (13b013fe). The stacked case did not arise (A1.7 I-6);
   S2 is one boot of its own (docs/gate3/sitting_plan_a1.txt).
1. Re-read every cited line at the base; record the shifts; read R0567's merged texts (pcie_rpi4's interface, usb_probe's
   lines, check_flip_mbox.sh M9, the frozen view's twelfth layer, check_usbp_structure.sh).
2. AT-12: done at step 1 (docs/gate3/a1_impact.md §4), against S1b's read_s1.py output; Gate 3 re-checks it unchanged
   (revision 5, A34).
3. Tests first: T-ENC-U, T-INTV, T-CELLS, T-MMU-U (fails on the base), the fake and T-ENUM with its golden transcripts,
   T-BOOT, T-READ2, T-REF2, T-STRUCT-U, check_usb_worker.sh with its self-test; each must fail or not build on the base, or
   be declared a guard.
4. The units, the shared edits, CMake.
5. The frozen checks of section 10, the declared patches and their pins; the syntax check's passes.
6. The identity (T-ID2), U and its scans, check_cck_structure (10.8 (a), (b)); the mutants; the full verify on a clean
   clone.
7. The S2 image into /home/francesco/aminds-build/r0568-images/kernel8-r0568-s2-usbhost/ (the coordinator delivers it;
   A1.7 I-15), built twice from a git archive of the code commit, the two cmp-identical; config.txt =
   src/hal/rpi4/config.txt with only kernel= changed and a first comment line in Italian naming the image and the log;
   SHA256SUMS; docs/gate3/sitting_plan_a1.txt finalised with the image's sha256 and 10.8 (b)'s reading, and STOP: the
   sitting is his (revision 5, A35).
   [Revision 6 (A2.5), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A21 as ratified:]
     A21 14 order of work (:1327-1350): step 7 (:1344) names S2b (kernel8-r0568-s2b-usbhost, r0568_s2b_usbhost.log,
         docs/gate4/sitting_plan_s2b.txt).


15. OPEN ITEMS
--------------

- None for him (docs/gate1/ratifica.md: "DA DECIDERE: niente" beyond the ratification, with the session's choices he may
  change).
- For Gate 3, named here so they are not forgotten (each a re-read at a cited page, not a design question): the Slot ID
  range (p.96); the CRCR writable bits during a run (p.367-369) and the two abort codes (Table 6-90); the ring-management
  rule for a Link TRB's cycle bit (§4.9.2); PORTSC's RWS set as 6.10 names it (p.374-379); whether Missed Service halts an interrupt ring (p.181-183); the HCSPARAMS field bits (p.348-356);
  the stat seqlock's barrier sequence taken from the flip worker's. If a re-read contradicts this spec, the spec is fixed
  and the change is recorded (Manifest §11.1); if it contradicts ADR-0090, it goes back to him. Revision 5 (A36): the Supported Protocol capability's Next pointer unit (dwords, xHCI §7, the extended capability header) and PLT's values (Table 7-10, p.482), before W5's code; A1.3.
- For Gate 2: the session's choices (i)-(xi) of ADR-0090's status; the hub order (D9.3, H21) as an inference from three
  primary texts; the event stream's amendment of ADR-0074 D3 step 9; the frozen check Gate 0 did not name
  (check_cores_board_structure.sh S1); the rule-L method (10.8).
  [Revision 6 (A2's Register), 2026-11-25, ADR-0090 Amendment A2 RATIFIED 2026-11-25 ("a: ratifico (Recommended)"); the delta's A22 as ratified:]
    A22 15 open items (:1351-1365): gains R-USB-KBD-SILENT, R-USB-HID-CLASSREQ, R-USB-FS-PERIODIC, R-USB-PIPE-PARENT (the
        amendment's Register).


16. REVISION LOG
----------------

- Revision 7 (2026-11-25, RATIFIED 2026-11-25, "a: ratifico (Recommended)"; draft 5 at c32d4d3a): R7.0-R7.7 of specs/usb_host_rev7_delta.txt, each a dated note where it stands,
  the text above it not removed (R7.0 and R7.2 at T2; R7.3 at T3; R7.4 at T5; R7.5 and R7.6 at the reader's A14 note; R7.7 as 11.2c and section
  12's K102-K113). It changes read_s2.py and its self-test only. Part B of the delta, carried as written: - The device-side code, the image, and S2b's verdict as read under revision 6. That verdict stays in s2b_record.md. - These rows: G1, B1, B2, P1, C1-C3, T1, U7, L, D, KBD, H18-H21, H23's rule (its counts are by R7.3), H24-H31 and H35. H22, H32, H33 and H34's W1 change by R7.5. T4 is stricter by R7.4. - No new sitting. The re-reading is the same command on the same log (sha256 ae62532b...71d7a1), by R7.6. - The two identities are P5's question, not P3's: why the device switches, and which report format the Amiga reads.
  Applied at Gate 3 by a script, every anchor checked against revision 6's line and text (docs/gate3_rev7/apply_rev7_script.py.txt).

- Revision 6 (2026-11-25, ADR-0090 A2 ratified 2026-11-25, "a: ratifico (Recommended)"; Q2 "a: no, niente richiesta in P3
  (Recommended)", Q3 "c: T3 sempre sui tre (Recommended)"): A1-A24 and B5-B9 of specs/usb_host_rev6_delta.txt (draft 3),
  each a dated note where it stands, the text above it not removed; Part B carried as 11.1b (B9), 11.2b (A15, B5, B7),
  11.3's N36-N49 (B6) and section 12's K77-K100 (B8). A25 not applied (his Q2 a). Applied at Gate 3 by a script,
  every anchor checked against revision 5's line and text (docs/gate3_a2/apply_rev6_script.py.txt).

- Revision 5, dated corrections at Gate 3 (2026-11-24): G3-F1, his "a: subito dopo la riga di stato (Recommended)" - sections
  1, 3.3 (d) and (e) (new), 6.12, 7.3; G3-F5, the Gate 3 reading of 10.3 M9 (e) it implies, for his confirmation. G3-F3, his "a:
  i test includono usb_boot.c (Recommended)", changes no text (the host tests #include usb_boot.c; usb0_format_rec and usb0_drain
  static).
- Revision 5 (2026-11-24, ADR-0090 A1 ratified 2026-11-24, "a: ratifico (Recommended)"): A0-A37 of specs/usb_host_rev5_delta.txt; X-1 (A4, A6,
  A12, A13, A17), X-2 (A5, A16), X-3 (A7, A8, A10, A11, A18-A23, A27, A30), F-1 (A26, A32), the class (i) items (A1-A3,
  A14, A25, A33-A35); draft 2's dispositions of the blind Gate 2 attempt 1 (docs/gate3/a1_response_1.md); Part B carried
  as 11.1a (B1-B3), 11.2a (B4-B6, B8) and section 12's K55-K76 (B7). Applied at Gate 3 by a script, every anchor checked
  against revision 4's line and text (A9 and A19 withdrawn in the delta itself).
- Revision 4 (2026-11-23, after Gate 2 attempt 3; docs/gate2/response_3.md; every fix as the review specifies it): B3-1
  (8 C2, V's table and closure rule, T-READ2 (e), K53); C3-1 (6.5); C3-2 (U2, U5, U6, MU5d); C3-3 (U5, K45); C3-4 (8 V);
  C3-5 (6.6, 6.12, N13, K54); C3-6 (6.12, 7.1); N3-1 (U4); N3-2 (6.12); N3-4 (N29); N3-5 (8's VOID header, the selftest's
  mutant list, N24's typo); N3-6 (U5).
- Revision 3 (2026-11-23, after Gate 2 attempt 2; docs/gate2/response_2.md): B2-1 (ADR D15.5 only); B2-2 the per-packet
  bounds (6.5, T-ENC-U); C2-1 (6.1 B9, 6.12, 7.1, T-BOOT, K48, K49); C2-2 (5.1, 6.1, 8 V, K51); C2-3 (2, U4, MU4c, AT-4,
  K46b-K46d); C2-4 (5.2, U2, U5, MU5c); C2-5 (6.6, the fake, N13, K47); C2-7 (6.11, N29, K50); N2-1 (H2, H9, N16); N2-2
  (4.3); N2-4 (5.2, T-ENC-U, K45, K45b); N2-5 (B9); N2-6 (6.4, K52); N2-8 (6.12, 7.1). Scenarios stay N1-N32 (the new
  cases are variants of N13, N16, N24, N29).
- Revision 2 (2026-11-23, after Gate 2 attempt 1; docs/gate2/response_1.md): B-1 (a) EVNTIS (5.2, 5.3 U5, T-ENC-U, MU5c,
  K45); B-1 (b) 50 ms per stage (6.5); C-1 the pipe reset (6.11, the toggle model, N30, K44); C-2 the token (E1a, E3, H8,
  the fake, N32, K10); C-3 (H2, H3, the fake, N31, K18); C-4 ClearTTBuffer (H12, the busy-TT model, N29, K43, T-ENC-U);
  C-5 the double read (6.3, the torn model, N28, K38); C-6 (4.2, 9); C-7 (2, U4, U10, MU4b, MU10b, K46); C-8 (4.3, 5.2);
  C-9 (U10, U11, the self-test); C-10 (6.12, 7.1, T-BOOT, K39-K41); C-11 (8 V, AT-12, 14.0, K42); C-12 (T2, T3, T5, H22,
  K32); C-13 (10.8); N-2 (10.4); N-3 (10.3); N-6 (6.4); N-7 (W12); N-8 (5.1, W3); N-9 (E4, 7.2, T3); N-12 (B7a).
- Revision 1 (2026-11-23, R0568 Gate 1): first text, from R0568 Gate 0's design (gate0_research.md §1-§4), his D1 "A" and
  D2 (a).
