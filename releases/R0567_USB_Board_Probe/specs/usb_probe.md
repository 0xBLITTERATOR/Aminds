SPEC - R0567 *The USB board probe* (P2 of Native USB Input): Gate 1's technical specification
============================================================================================

Status: revision 5, 2026-11-23, after sitting S1 FAILED (docs/gate4/s1_record.txt) and ADR-0089 Amendment A1
(A1.1-A1.12), RATIFIED by Francesco 2026-11-23 with this revision (D1 "a: ratifico (Recommended)"; D-B1 "a: spegni
sempre (Recommended)"; docs/gate4/risposte.txt): S0 reads SW_INIT_1 alone; the other root-complex reads move after the
bridge's release (S1r), each behind its marker; no root-complex offset other than 0x9210 is accessed while SW_INIT_1
bit 1 may be set; the device is taken off the bus after any FAIL once a notify was sent, and (a.2) its Command written
0 before S8 sizes its BAR (A1.11 a); H7's comparison is the Command half; H15 corrected; five isr_a checkpoints added.
Applied from specs/usb_probe_rev5_delta.txt (draft 4, dd1690fa; its option (a) items; A35, option (b)'s, not applied)
at R0567's reopened Gate 1 (his D3 "a: R0567 torna al Gate 1 (Recommended)"). Revision 4 (2026-11-23, after Gate 2
attempt 3) is the text S1 ran; its history follows unchanged: Status: revision 4, 2026-11-23, after Gate 2 attempt 3 (BLOCKED on the wording defect B-5 only:
docs/gate2/blind_review_3.md; every finding applied, docs/gate2/response_3.md; the reviewer: a mechanical check of the
changed lines suffices, no further blind attempt). Revision 3 followed attempt 2 (docs/gate2/blind_review_2.md,
docs/gate2/response_2.md), revision 2 attempt 1 (docs/gate2/blind_review_1.md, docs/gate2/response_1.md). PROPOSED
with ADR-0089 revision 4 (docs/adr_0089_draft.md). Input of the coordinator's mechanical check and, once he ratifies
ADR-0089, of Gate 3 (Opus). Model in force
for this Gate 1: Opus 5.5, a recorded deviation (rule 14; the policy says Sonnet at Gate 1).

Authority (Manifest §11.1): ADR-0089, once ratified, governs this spec; where they disagree the ADR wins and this file
is fixed. Citation forms are ADR-0089's ("R1.n", "E<n>", file:line at main 3e8e0856; the S2 sources at their ADR-0088
pins: Linux = drivers/pci/controller/pcie-brcmstb.c at adc21867, blob 9321280f; U-Boot = drivers/pci/pcie_brcmstb.c
at 55084065, blob 1b03b0a7; Circle = lib/bcmpciehostbridge.cpp, lib/usb/xhcidevice.cpp at 7a81e1b4). xHCI = Intel
868295 rev 1.2c (ADR-0088 S1), printed page numbers. No line of an S2 source is copied, translated or paraphrased line
by line ("decisione b"; ADR-0088 S2, S7): this spec states register facts (offset, bit, value) in its own words, each
cited, and Gate 3 writes the code from them.

Base. Gate 3 starts on main AFTER R0566's merge (CONCURRENT_RELEASE_PROTOCOL.md rule 4; R0566 < R0567): R0566 is
FROZEN and merged at 09a66ad7, merged into r0567-gate0 at revision 2. ADR-0088 and ADR-0034 A2 are cited on main.
Line numbers below are at 3e8e0856 for src/ and tests/ (R0566 changed none of the cited lines in them); Gate 3 re-reads each against its base before editing and records any shift.

Contents
  1  Files and declared regions
  2  The build option
  3  The memory map edit
  4  The DMA block
  5  The hardware seam (usb_probe_hw.h) and the new mailbox function
  6  The sequence S0-S13: every register, value, readback and bounded wait
  7  The [USBP] output, line by line, and what each line means
  8  The sitting's reader (read_s1.py)
  9  The byte-identity proof of the default images
  10 The frozen checks, amended where they live; R-SMP-MAPCOUPLE's re-check
  11 The host tests
  12 The mutants
  13 Acceptance AT-1..AT-9
  14 Gate 3's order of work
  15 Open items


1. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

New (all built only with AMINDS_USB_PROBE=ON):
  src/hal/rpi4/pcie_rpi4.c, pcie_rpi4.h      the root complex (S0-S5 and configuration access)
  src/hal/rpi4/usb_probe.c, usb_probe.h      the probe (S6-S13), its DMA block, usb_probe_run(void)
  src/hal/rpi4/usb_probe_hw.h                the seam (section 5)
Edited, every added line under #ifdef AM_USB_PROBE (C) or inside if(AMINDS_USB_PROBE) (CMake), no line removed:
  src/hal/rpi4/mmu.c           build_tables: two descriptors and their constants, with the pointer to ADR-0089 D3 in
                               the block's own comment (section 3; ADR-0089 row 5). mmu.h is NOT edited.
  src/hal/rpi4/am_fb_rpi4.c,.h am_fb_rpi4_probe_property (section 5.2)
  src/hal/rpi4/main.c          #include "usb_probe.h" and one call in kernel_main (section 6.0)
  src/hal/rpi4/CMakeLists.txt  the option, its refusals, its banner token, its definition, its sources (section 2)
Tests and tools (section 10, 11):
  tests/r0542_frozen_view.py, tests/check_cores_default.sh, tests/check_flip_mbox.sh,
  tools/check_rpi4_driver_syntax.sh, CMakeLists.txt (root; append-only, after the last frozen release's block),
  releases/R0567_USB_Board_Probe/** (tests/host/, tests/target/, docs/), docs/adr/0089-*.md (from the draft), the dated
  notes of ADR-0089's Amends table (ADR-0084, ADR-0074, ADR-0034, ADR-0088), SIMD_PATHS_MILESTONE_STATE.md's
  R-SMP-MAPCOUPLE row (annotation), NATIVE_USB_INPUT_MILESTONE_STATE.md, CLAUDE.md item 1 (at the freeze).
Not touched: src/machine/, include/aminds/, reference/, firmware/, src/hal/usbhid/, link.ld, boot.S, smp_*.{c,S,h},
  uart0.*, config.txt, every other src/hal/rpi4 file.

Naming (spelled once each): the probe's C identifiers begin usbp_ (usb_probe.c) or pcie_rpi4_ (pcie_rpi4.c); macros
USBP_ and PCIE_RPI4_; the one exported mailbox function am_fb_rpi4_probe_property; its one caller, the seam's mailbox
binding, usbp_prop (ONE name, Gate 2 N-7: declared in usb_probe_hw.h, defined on the board in usb_probe.c and on the
host in fake_xhc.c). Every register offset and bit is a
named macro in pcie_rpi4.h or usb_probe.c with its citation beside it (No Magic). No decimal literal 242, 672, 913,
914 or 666 appears (tests/check_display_window_spelling.sh (3b) scans src/hal/rpi4). No memset/memcpy call
(tests/check_audio_lazy_structure.sh (d) lists every one in src/): zeroing is a loop of volatile 32-bit stores, which
the compiler cannot turn into a call.


2. THE BUILD OPTION (src/hal/rpi4/CMakeLists.txt)
-------------------------------------------------

- After AMINDS_DISK_MENU's option (:326):
    option(AMINDS_USB_PROBE "R0567 (ADR-0089): the USB board probe - on core 0 at initialisation, the BCM2711 PCIe
    root complex, the VL805 notify, the xHCI registers and one command round trip, every result printed as [USBP]
    lines; research only (needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; OFF = byte-identical images)" OFF)
- Refusals, after R0564's (:803-808), each message(FATAL_ERROR ...) in the file's form, naming the fix:
    R0567-1 AMINDS_USB_PROBE=ON needs AMINDS_FLIP_CORE=ON - the probe image is the shipped configuration plus the
            probe (ADR-0089 D2.2). Type -DAMINDS_FLIP_CORE=ON (or leave it out: it defaults to ON in the shipped
            configuration).
    R0567-2 AMINDS_USB_PROBE=ON needs AMINDS_KICKSTART_ROM - the Kickstart stage runs after the probe, so the same boot
            shows the machine undisturbed (ADR-0089 D2.2). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.
    R0567-3 AMINDS_USB_PROBE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image must not be perturbed.
            Type -DAMINDS_BOARD_HASH=OFF.   (also implied by R0546's refusal at :720; stated for its own reason)
    R0567-4 AMINDS_USB_PROBE=ON with AMINDS_CORES_K=ON is refused - one research instrument per image.
            Type -DAMINDS_CORES_K=OFF.      (also implied by :723)
    R0567-5 AMINDS_USB_PROBE=ON with AMINDS_CORE0_PROBE=ON is refused - one research instrument per image.
            Type -DAMINDS_CORE0_PROBE=OFF.
- if(AMINDS_USB_PROBE) add_compile_definitions(AM_USB_PROBE=1) and the three new sources appended to the board's
  source list beside am_disk_menu.c (the R0479 rule, CMakeLists.txt comment at the source list: a unit registered in
  one target only fails at the link of the image that ships; the units have no host target other than section 11's).
- Banner: string(APPEND _img_cfg " usb-probe=on") after " disk-menu=on" (:434), before " disk=" (:469).
- The cores and flip defaults' deny lists (tests/check_cores_default.sh CD1's TERMS) do NOT gain a term: the probe image
  keeps the cores and the flip core.


3. THE MEMORY MAP EDIT (src/hal/rpi4/mmu.c, build_tables, :99-126)
------------------------------------------------------------------

After `g_level1[3] = (uint64_t)(uintptr_t)g_level2_top | DESC_TYPE_TABLE;` (:125) and before the closing brace:

    #ifdef AM_USB_PROBE
        /* R0567 (ADR-0089 D3): the probe image only - the PCIe root complex's 2 MiB block and the 1 GiB block
         * holding the outbound window, Device-nGnRnE like every peripheral */
        g_level2_top[USBP_L2_RC_INDEX] = device_block(USBP_RC_BLOCK_PA);   /* 490: 0xFD400000 */
        g_level1[USBP_L1_WIN_INDEX]    = device_block(USBP_WIN_BLOCK_PA);  /* 24:  0x600000000 */
    #endif

with, in mmu.c under the same #ifdef above build_tables, every value DERIVED from pcie_rpi4.h's one definition of
each address (Gate 2 C-4; Manifest §16.3, §7.2):
  pcie_rpi4.h (the only place a number of the path is spelled):
    PCIE_RPI4_RC_BASE   0xFD500000ull   (H1: Linux bcm2711.dtsi:555-557 through §1.2.4's rule)
    PCIE_RPI4_RC_SIZE   0x9310ull       (the same DT reg)
    PCIE_RPI4_OUT_CPU   0x600000000ull  (BCM2711 Figure 1; the DT ranges, bcm2711.dtsi:577-578)
    PCIE_RPI4_OUT_PCIE  0xF8000000ull   (the DT ranges)
    PCIE_RPI4_OUT_SIZE  0x04000000ull   (64 MB, the DT ranges)
    PCIE_RPI4_IN_SIZE   0x100000000ull  (4 GiB, ADR-0089 D5.3)
    PCIE_RPI4_DMA_LIMIT 0xC0000000ull   (the DT dma-ranges, 3 GB, bcm2711.dtsi:584-585; ADR-0089 D4.4)
  mmu.c:
    USBP_RC_BLOCK_PA  (PCIE_RPI4_RC_BASE & ~(2ull * MB - 1ull))      = 0xFD400000
    USBP_L2_RC_INDEX  ((USBP_RC_BLOCK_PA - 3ull * GB) / (2ull * MB)) = 490
    USBP_WIN_BLOCK_PA (PCIE_RPI4_OUT_CPU & ~(GB - 1ull))             = 0x600000000
    USBP_L1_WIN_INDEX (USBP_WIN_BLOCK_PA / GB)                       = 24
  _Static_assert lines: USBP_L2_RC_INDEX == 490; PCIE_RPI4_RC_BASE + PCIE_RPI4_RC_SIZE <= USBP_RC_BLOCK_PA + 2 MiB;
  USBP_RC_BLOCK_PA >= 3 GB and < MMU_DEVICE_BASE (so the entry is one the loop above set Normal);
  PCIE_RPI4_OUT_CPU + PCIE_RPI4_OUT_SIZE <= USBP_WIN_BLOCK_PA + GB; USBP_L1_WIN_INDEX < ENTRIES and != 64
  (R-SMP-MAPCOUPLE: entry 64 is the fault test's and stays invalid) and >= 4 (beyond the RAM and the top gigabyte).
mmu.c includes pcie_rpi4.h under the #ifdef (the one new include of mmu.c, under the option). The probe's XB (6.2) is
PCIE_RPI4_OUT_CPU, the window registers' values (S2) are computed from OUT_CPU, OUT_PCIE and OUT_SIZE by pcie_rpi4.c's
encoders, and the bridge's memory window (S5) from OUT_PCIE and OUT_SIZE; T-ENC checks every derived value against
the hand-derived literals of section 6.

Resulting descriptors (DDI 0487 stage-1 block; mmu.c:34-45's fields): device_block(pa) = pa | 0x1 (block) | AttrIndx 0
<< 2 | AP 0 << 6 | SH 0 << 8 | AF 1 << 10 | NS 1 << 5 | PXN 1 << 53 | UXN 1 << 54, so
    g_level2_top[490] = 0x0060_0000_FD40_0421
    g_level1[24]      = 0x0060_0006_0000_0421
(host test T-MMU asserts both values, and that every other entry of both tables equals the option-off build's).


4. THE DMA BLOCK (usb_probe.c)
------------------------------

    #define USBP_PAGE        4096u
    #define USBP_SP_RESERVE  128u      /* ADR-0089 D7.5 */
    #define USBP_PAGES       (5u + USBP_SP_RESERVE)          /* 133 pages, 544,768 bytes */
    static volatile uint32_t usbp_dma[USBP_PAGES * USBP_PAGE / 4u] __attribute__((aligned(65536)));

| page | structure | size used | alignment rule it meets (xHCI Table 6-1, p.403-404) |
| 0 | Device Context Base Address Array: entry 0 = the scratchpad array's address (0 if the count is 0), entry 1 = 0 | 16 bytes | 64-byte aligned, no PAGESIZE crossing |
| 1 | Scratchpad Buffer Array: entry k = page (5 + k)'s address, k < count | 8 x count | PAGESIZE crossing none (count <= 128 -> 1 KiB) |
| 2 | Event Ring Segment Table: entry 0 = {event ring's address, size 64} | 16 bytes | 64-byte aligned |
| 3 | command ring: 16 TRBs; TRB 15 a Link TRB to TRB 0; the rest of the page zero (TRB_OVERFETCH) | 256 bytes | 64-byte aligned, no 64 KB crossing |
| 4 | event ring: 64 TRBs; the rest of the page zero | 1,024 bytes | 64-byte aligned, no 64 KB crossing |
| 5..132 | scratchpad buffers (the first `count` of them handed over) | 4 KiB each | page-aligned |

The block is 64 KiB-aligned, so pages 0-4 lie in one 64 KB region. Its address (an identity address, ADR-0089 D4.4) is
printed on L0 and L17. S0 FAILs ("dma window") if &usbp_dma[0] + sizeof usbp_dma > PCIE_RPI4_DMA_LIMIT (the DT's
3 GB DMA range, inside the 4 GiB inbound window of S2) - checked through usbp_hw_dma_ok() (section 5) so the host fake
can test both outcomes.

Maintenance (ADR-0089 D4.3), through two seam functions, each over [p, p + n) rounded out to 64-byte lines:
    usbp_hw_clean(p, n):     for each line: dc cvac; then dsb sy.          (CPU wrote -> the controller reads)
    usbp_hw_civac(p, n):     for each line: dc civac; then dsb sy.         (the controller wrote -> the CPU reads)
Where each is called is section 6's S11 and S12.


5. THE HARDWARE SEAM, AND THE NEW MAILBOX FUNCTION
--------------------------------------------------

5.1 usb_probe_hw.h. Every hardware touch of pcie_rpi4.c and usb_probe.c goes through these names and nothing else
(T-STRUCT checks: no MMIO32, no asm, no uart0_ outside this header):

    uint32_t usbp_hw_rd32(uint64_t pa);               /* volatile 32-bit load  */
    void     usbp_hw_wr32(uint64_t pa, uint32_t v);   /* volatile 32-bit store */
    uint64_t usbp_hw_now(void);                       /* isb; mrs CNTPCT_EL0   */
    uint64_t usbp_hw_now_sync(void);                  /* dsb sy; isb; mrs CNTPCT_EL0 (revision 5, A1.8: the second
                                                         timestamp of a read's own duration, after the load completes) */
    uint64_t usbp_hw_freq(void);                      /* mrs CNTFRQ_EL0        */
    uint32_t usbp_hw_isr(void);                       /* mrs ISR_EL1 (read only; DDI 0487 D24.2.117, E21) */
    void     usbp_hw_clean(const volatile void *p, uint32_t n);
    void     usbp_hw_civac(const volatile void *p, uint32_t n);
    int      usbp_hw_dma_ok(uint64_t pa, uint64_t len);
    int      usbp_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word,
                       uint32_t *value_out);      /* the one mailbox binding; see below */
    void     usbp_hw_puts(const char *s);             /* uart0_puts */
    void     usbp_hw_flush(void);                     /* uart0_tx_flush */
    uint64_t usbp_hw_pa(const volatile void *p);      /* the identity: (uint64_t)(uintptr_t)p */

On the board (no USBP_HOST_FAKE defined) each is a static inline function on the register, instruction or call named,
EXCEPT usbp_prop, which the header only declares: it is defined in usb_probe.c's board branch as a call of
am_fb_rpi4_probe_property, because tests/check_flip_mbox.sh M2/M3 read calls in .c files (section 10.3), and on the
host in fake_xhc.c. One name in both (Gate 2 N-7).
Microseconds are (usbp_hw_now() - t0) * 1,000,000 / usbp_hw_freq() (no frequency constant; the repository reads
CNTFRQ_EL0 the same way, main.c ks_on_status, am_audio_rpi4.c:299). A wait of W us is a loop on usbp_hw_now(); a poll
"every P up to B" reads the register, then waits P, until the condition or B has elapsed since the first read.
With -DUSBP_HOST_FAKE the header only declares them (extern), and section 11's fake defines them.

5.2 am_fb_rpi4_probe_property (am_fb_rpi4.c, under #ifdef AM_USB_PROBE, declared in am_fb_rpi4.h likewise):

    int am_fb_rpi4_probe_property(uint32_t tag, uint32_t req_word, uint32_t value_in,
                                  uint32_t *out_code, uint32_t *out_tag_word, uint32_t *out_value);

  builds, from mbox_begin(), [tag, 4 (value buffer bytes), req_word, value_in] and the end tag, posts it with
  mbox_post's framing (g_mbox[0] = size, end tag), and calls mbox_call(); then, WHETHER OR NOT mbox_call reported
  success, copies g_mbox[1] (the overall code), g_mbox[4] (the tag's third word) and g_mbox[5] (the value) out.
  Returns 0 only if the transport refused (the flip core's guard, g_fb_mbox_closed: never at the probe's point, M9),
  else 1. Uses for the probe: (0x00010002, 0, 0) "get board revision" (E3: request length 0, response 4); (0x00030058, 0,
  0x00100000) form A; (0x00030058, 4, 0x00100000) form B; (0x00000001, 0, 0) "get firmware revision" (the existing
  query's tag and shape, am_fb_rpi4.c:1569-1570, :1589-1605). The probe does NOT call am_fb_rpi4_query_firmware_revision
  (Gate 2 B-2): every mailbox message of the probe goes through usbp_prop, so the closed world gains one caller and the
  host fake sees every message.


6. THE SEQUENCE S0-S13
----------------------

6.0 Where. kernel_main (main.c), after `smp_rpi4_release_all();`'s #endif (:3578) and after the AMINDS_SMP_BARRIER
block (:3579-3595; never built with the probe, R0546's refusal), immediately before `marker("5 ...")` (:3597):

    #ifdef AM_USB_PROBE
        usb_probe_run();    /* R0567 (ADR-0089 D6.4): core 0, before the machine's first stage and the mailbox's handover */
    #endif

and `#include "usb_probe.h"` alone under #ifdef AM_USB_PROBE beside the other includes. usb_probe_run returns in every
case except a synchronous abort (which halts through core 0's FATAL path). It leaves no state the rest of the boot
reads. At that point: MMU and caches on with section 3's descriptors; core 0's vectors installed; the UART up; the
property mailbox core 0's; no audio DMA; no machine stage begun.

6.1 Mapping to Gate 0's design (probe_design.md §3): S0 = P0+P1; S1 = P2; S2 = P3; S3 = P4; S4 = P5+P6; S5 = P7;
S6 = P8; S7 = P9 (and P11's form-B retry when the tag is unrecognised); S8 = P10+P11; S9 = P12-P15; S10 = P16;
S11 = P17+P18; S12 = P19+P20; S13 = P21-P23. R1.1's root-complex labels (S0-S13 of the Gate 0 record) are cited below
as "R1.1 S<n>".

6.2 Symbols. RC = PCIE_RPI4_RC_BASE = 0xFD50_0000 (H1). XB = PCIE_RPI4_OUT_CPU = 0x6_0000_0000, the CPU address of
PCIe PCIE_RPI4_OUT_PCIE = 0xF800_0000, where BAR0 is placed (S8). "rmw(a, mask, val)" =
w := (rd32(a) & ~mask) | (val & mask); wr32(a, w); r := rd32(a); print w and r. "check(name)" adds name to the line's
diff list when r != w. For the dword at RC + 0x04 (S5) and only there, check compares the Command half: (w &
PCIE_RPI4_CMD_HALF) != (r & PCIE_RPI4_CMD_HALF), PCIE_RPI4_CMD_HALF = 0x0000FFFF (Command at 04h, 2 bytes; Status at
06h, 2 bytes: Intel 615212-003 Table 14-1, PDF p.336 [VENDOR, ADR-0088 S3: positions]; xHCI 1.2c Figure 5-1, p.340,
for the Type 0 layout [PRIMARY]). The Status half is printed, not compared: the probe compares the register it wrote
(A1.5). Every value printed in hex is 0x and 8 lowercase digits (16 for addresses); decimals plain.
"marker" = usbp_hw_puts("[USBP] > S<n> <text>\n") then usbp_hw_flush(), before the step's first access. In S0 and in
S1r a marker precedes EACH register read, so the last line of a stall names the register (A1.1, A1.4).
"FAIL(n, reason)" = print "[USBP] FAIL S<n> reason=<reason> t_us=<us since the step began>"; then, if a notify has been
sent, DISABLE (below; A1.11 (a)); then L24's FAIL form, then "[USBP] end", and return. "A notify has been sent" = the
flag set immediately BEFORE the first usbp_prop call of tag 0x00030058 (form A), after the "> S7 notify A" marker,
matching G1's "past M(S7 notify A)"; a refused or failed transport therefore also runs DISABLE (harmless: the link is
checked first) (REV attempt 2 C-4). Gate 3's site: usbp_fail's DISABLE condition (usb_probe.c:323-336) and
usbp_notify, between the marker (:667) and usbp_prop (:669) (REV attempt 3 N-3).
"DISABLE" (ADR-0089 D8.4; Gate 2 C-1, its guard narrowed by Gate 2 B-3) = two halves, each guarded:
  (1) THE MMIO HALF runs only if ALL of these hold, EVALUATED IN THIS ORDER; the first clause that fails names LD's
      why= and NO LATER ACCESS of the guard is made (Gate 2 C-17): (i) the link is up (STATUS & 0x30 == 0x30, read now;
      why=link); (ii) caplen passed S8's validity test (caplen >= 0x20, caplen % 4 == 0, hciver not in {0x0000,
      0xFFFF}; a recorded value, no access; why=caplen); (iii) USBSTS, READ NOW, is not 0xFFFFFFFF (why=unreadable)
      and has CNR (bit 11) = 0 (why=cnr) - a present reading, not S8's past observation, because S10's HCRST can
      re-assert CNR (Gate 2 C-16); (iv) USBCMD, read now, is not 0xFFFFFFFF (why=unreadable) and has bit 1 (HCRST) = 0
      (why=hcrst). Each read is made only after the clauses before it passed, so USBSTS is never read at an invalid
      caplen or with the link down, and USBCMD never with CNR = 1. Then
      rmw(USBCMD, 0x1, 0) and poll USBSTS every 1 ms up to 100 ms until HCH (bit 0) = 1, a read of 0xFFFFFFFF counting
      as UNREADABLE, never as HCH = 1. Otherwise the half is not run and LD says rs=skipped. Reason: xHCI forbids any
      Operational write while CNR = 1 (p.365, E18) or while HCRST = 1 (p.360, E18), so a FAIL S8 with CNR stuck and a
      FAIL S10 with HCRST stuck must not write USBCMD; and an all-ones read is a dead path, not a halted controller.
      Before S8's validity test (S7's FAILs, and S8's "link lost", "bar size", "bar type"), with the link up, clause
      (ii) fails (no caplen has passed S8's validity test): rs=skipped why=caplen hch=skipped; with the link down,
      clause (i): rs=skipped why=link hch=skipped, and the configuration half prints cmd=link-lost (A1.11 (a)).
  (2) THE CONFIGURATION HALF runs whenever a notify has been sent (the firmware's handler sets Memory Space and Bus
      Master: S1's L8 0x00100000, L9 0x00100146; A1.11 (a)): the link checked as for every bus-1
      access, wr32(CFG1 0x04, 0x00000000) (memory space and bus master off; the Status half written 0) and read it back;
      with the link down, cmd=link-lost. Configuration writes are not Operational writes: xHCI's CNR and HCRST rules do
      not bind them, so bus mastering is turned off even when (1) is skipped.
  Print LD. A timeout, an unreadable status or a lost link is printed on LD and does not stop the rest of DISABLE.

The root complex's registers (offsets from RC; every one [HYP], H2; Linux line of the definition):
  REVISION 0x406C (:109)   STATUS 0x4068 (:103-107: PORT bit 7, DL_ACTIVE bit 5, PHYLINKUP bit 4)
  SW_INIT_1 0x9210 (:1661 pcie_offsets[RGR1_SW_INIT_1], bcm2711_cfg uses pcie_offsets :1699-1705; PERST# bit 0 :152,
            bridge reset bit 1 :155)
  HARD_DEBUG 0x4204 (:1664; SERDES_IDDQ bit 27, mask 0x08000000, :131)
  MISC_CTRL 0x4008 (:58-65: RCB_64B 0x80, RCB_MPS 0x400, SCB_ACCESS_EN 0x1000, CFG_READ_UR_MODE 0x2000, MAX_BURST
            0x300000 (0 = 128 bytes on BCM2711, :1076), SCB0_SIZE 0xF8000000)
  RC_BAR1_LO 0x402C, size 4:0 (:86-87); RC_BAR2_LO 0x4034 / HI 0x4038, RC_BAR3_LO 0x403C (brcm_bar_reg_offset
            :971-977: 0x402C + 8 * (bar - 1)); the size encoding log2(size) - 15 for 64 KB..32 GB (:305-317)
  PRIV1_ID_VAL3 0x043C, class 23:0 (:45-46)   PRIV1_LINK_CAPABILITY 0x04DC, ASPM 11:10 (:48-49)
  VENDOR_SPECIFIC_REG1 0x0188, endian 3:2 (:41-43)
  WIN0_LO 0x400C, WIN0_HI 0x4010 (:70-75); BASE_LIMIT 0x4070 (limit 31:20, base 15:4, :113-115); BASE_HI 0x4080 (7:0),
            LIMIT_HI 0x4084 (7:0) (:119-126); programming :415-457
  MDIO_ADDR 0x1100, MDIO_WR 0x1104, MDIO_RD 0x1108 (:54-56; packet: port 19:16, regad 15:0, cmd 31:20, read 1, write
            0; done bit 31, :174-183)
  PCIe capability 0x00AC (:38); its Link Status half-word at +0x12 = bits 31:16 of the dword at 0x00BC [HYP, H17]
  EXT_CFG_INDEX 0x9000, EXT_CFG_DATA 0x8000 (:149-150; brcm_pcie_map_bus :703-722; index = bus << 20 | devfn << 12,
            include/linux/pci-ecam.h:23-34)
  The root port's own header is at RC + 0x0000.. (bus 0, devfn 0, "Accesses to the RC go right to the RC registers",
            :710-712).
  Bus-1 configuration read of offset o: wr32(RC + 0x9000, 0x00100000); r := rd32(RC + 0x8000 + o); write likewise.
            BEFORE EVERY bus-1 access: STATUS & 0x30 == 0x30, else FAIL(n, "link lost") without the access ("An access
            to our HW w/o link-up will cause a CPU Abort", Linux :714).
THE BRIDGE-RESET RULE (A1.2) [CONV]. (i) From the probe's start until a read of SW_INIT_1 that follows S1's own
release write shows bit 1 = 0, no read and no write is made of any offset of RC + 0x0000..0x930F other than 0x9210;
(ii) after that read, no write of SW_INIT_1 sets bit 1 (S3's rmw(SW_INIT_1, 0x1, 0) writes bit 1 back as read, 0,
and complies). Reason: the lineage's order. Before the release every access of each implementation is to SW_INIT_1:
Linux :764-766 (from :1846, :1039), PERST# :1045 through bcm2711_cfg :1699-1705 to perst_set_generic :813-820, the
release :1054-1055, the first other access :1059; U-Boot :217-222 at :606 and :618, PERST# :610 through
bcm2711_cfg :858-862 to :152-160, the first other access :621-622; Circle (RASPPI == 4) :911-918 at :422 and :432,
:926-931 at :426, the first other access :434. Linux states it for HARD_DEBUG ("Take bridge out of reset so we can
access the SERDES reg", :1584, then :1588) [HYP, one witness]. Not claimed: which offsets answer with the bridge in
reset (no source read names them; the BCM2711 datasheet is silent). S1 read seven other offsets first and they
read 0 (docs/gate4/s1_record.txt 5.1) [OBS].

S0 - board facts, the DMA window, the reset register read before it is touched (U10)
  - L0: start line (section 7). usbp_hw_dma_ok(pa(usbp_dma), sizeof usbp_dma) else FAIL(0, "dma window").
  - L1: usbp_prop(0x00000001, 0, 0) (firmware revision); usbp_prop(0x00010002, 0, 0) (board revision). Never a
    FAIL. L1 carries isr_a (after the DMA check and the two mailbox calls; A1.7).
  - marker "S0 rd swinit"; t := now; read SW_INIT_1 (RC + 0x9210) ALONE; t_us := usbp_hw_now_sync() - t, in us.
    L2 (with isr_a). No other root-complex access in S0 (the bridge-reset rule, 6.2). No branch on the value: S1
    asserts and releases the reset whatever L2 reads. A stall or FATAL after this marker = the reset register
    itself does not answer. U10 is answered for an SD-card handover only (A1.1).

S1 - reset (R1.1 S1-S2)
  - marker "S1 reset"; rmw(SW_INIT_1, 0x3, 0x3) (bridge reset and PERST# asserted; Linux asserts PERST# explicitly
    on BCM2711 because "some bootloaders may deassert it", :1043-1050); wait 200 us.
  - rmw(SW_INIT_1, 0x2, 0x0) (bridge reset released, PERST# still asserted). ITS READBACK r IS TESTED FIRST (A1.3,
    [CONV]): if r & 0x2 != 0, print L3 with hdbg=none ok=0, then FAIL(1, "bridge reset"); no other root-complex
    access is made (the rule of 6.2), and no DISABLE (no notify has been sent). Otherwise rmw(HARD_DEBUG,
    0x08000000, 0); wait 200 us (Linux :1052-1066; U-Boot :605-625).
  - L3 (with isr_a): ok=1 iff SW_INIT_1 & 0x3 == 0x1 and HARD_DEBUG & 0x08000000 == 0. Not a FAIL except "bridge
    reset" (a refuted bit is a finding; S3 decides whether the link comes up). HARD_DEBUG's CLKREQ bits (0x00200002,
    Linux :129-135) are not written; their value is on L3 and L3r (Gate 2 N-1).

S1r - the root complex read after its release (post-reset values; markers carry step 1)
  - For each register, in this order: marker "S1 rd <name>"; t := usbp_hw_now(); one read; d := usbp_hw_now_sync()
    - t (DSB SY before the second timestamp, A1.8); t_us += d in us:
      rev REVISION RC+0x406C; status STATUS RC+0x4068; hdbg HARD_DEBUG RC+0x4204; miscctl MISC_CTRL RC+0x4008;
      id RC+0x00; class RC+0x08; hdr RC+0x0C   (the three header dwords last: no source reads them before link-up;
      their region is: Linux :1136, :1145, :1182 read RC_CFG offsets before PERST# release [HYP]; Circle's
      RASPPI == 4 build reads 0xB8 and 0xDC there, set_gen :591 -> :1022-1032, before PERST# release at :638, all
      unconditional [HYP]; S1's L4 read Linux's three back with PERST# asserted [OBS]; root-bus accesses are not
      link-guarded, Linux :710-712)
  - L3r (with t_us and isr_a). INFO; never a FAIL; no value compared. These are NOT the firmware's handover state
    (that is L2): the bridge is released, PERST# asserted, nothing configured. RC+0x08's class may read the "EP
    mode" default before S2 writes ID_VAL3 (Linux :1141-1143) [HYP; no row].

S2 - configuration of the root complex's own block, no link needed (R1.1 S3-S8)
  - marker "S2 rc cfg";
  - rmw(MISC_CTRL, 0xF8303480, 0x88003480)   (SCB_ACCESS_EN | CFG_READ_UR_MODE | RCB_MPS | RCB_64B set, MAX_BURST 0,
                                               SCB0_SIZE 17 = ilog2(4 GiB) - 15: 17 << 27 = 0x88000000; Linux
                                               :1085-1114; ADR-0089 D5.3, Gate 2 B-1). ONE write, before the
                                               windows: U-Boot's order (:642-665: the bits, then SCB0, then the
                                               windows), the variant chosen; Linux writes the bits at :1085-1092 and
                                               SCB0 after the inbound windows, :1105-1116 (Gate 2 N-8)
  - rmw(RC_BAR1_LO, 0x1F, 0)                  (disabled; U-Boot :691-693)
  - wr32(RC_BAR2_LO, 0x00000011); wr32(RC_BAR2_HI, 0)   (PCIe offset 0, size 4 GiB, encoding 32 - 15 = 17 = 0x11,
                                               :305-317; the 4 GiB from the DT's 3 GB rounded up, :895-916; Linux
                                               set_inbound_win_registers :987-1006; printed as w/r)
  - rmw(RC_BAR3_LO, 0x1F, 0)                  (disabled; U-Boot :695-697)
  - rmw(PRIV1_LINK_CAPABILITY, 0xC00, 0)      (ASPM unadvertised; U-Boot :778-786; ADR-0089 D5.3)
  - rmw(PRIV1_ID_VAL3, 0x00FFFFFF, 0x00060400) (class PCI-to-PCI bridge; Linux :1140-1148)
  - wr32(WIN0_LO, 0xF8000000); wr32(WIN0_HI, 0);
    rmw(BASE_LIMIT, 0xFFF0FFF0, 0x03F00000)   (base MB 0x6000 & 0xFFF = 0 in 15:4; limit MB 0x603F & 0xFFF = 0x03F in
                                               31:20; CPU 0x6_0000_0000..0x6_03FF_FFFF; Linux :424-433)
    rmw(BASE_HI, 0xFF, 0x06); rmw(LIMIT_HI, 0xFF, 0x06)   (0x6000 >> 12 = 6, 0x603F >> 12 = 6; Linux :438-456)
  - rmw(VENDOR_SPECIFIC_REG1, 0xC, 0)         (inbound little endian; Linux :1181-1186)
  - after the last write: read STATUS; mode = rc iff bit 7 is set (Linux :684-692, checked there after the inbound
    windows too). L4 with every w/r pair, the status, the diff list and isr_a; then, if mode = ep, FAIL(2, "endpoint"). Only
    "endpoint" FAILs here (every write of S2 is to the root complex's own block and needs no link).

S3 - the link (R1.1 S9)
  - marker "S3 perst release"; rmw(SW_INIT_1, 0x1, 0); t0 := now; wait 100 ms; then poll STATUS every 1 ms, up to
    1,000 ms more, until STATUS & 0x30 == 0x30.
  - L5 (t_us from t0). Down after 1,100 ms: FAIL(3, "link down"). ISR checkpoint on L5.

S4 - spread spectrum (non-fatal) and the link status (R1.1 S10-S11)
  - marker "S4 ssc"; MDIO write (regad 0x1F, data 0x1100): wr32(MDIO_ADDR, 0x0000001F); rd32(MDIO_ADDR);
    wr32(MDIO_WR, 0x80001100); poll MDIO_WR every 10 us up to 100 us until bit 31 = 0.
    MDIO read (regad 0x2): wr32(MDIO_ADDR, 0x00100002); rd32(MDIO_ADDR); poll MDIO_RD every 10 us up to 100 us until bit
    31 = 1; c := MDIO_RD & 0x7FFFFFFF. MDIO write (regad 0x2, data (c | 0xC000) & 0xFFFF: the write takes a 16-bit
    value, brcm_pcie_mdio_write's u16 wrdata, Linux :347-348; Gate 2 N-2) as above. Wait 2 ms (the top of Linux's
    usleep_range(1000, 2000), :390). MDIO read (regad 0x1) -> s; ssc = s bit 10, pll = s bit 11 (Linux :184-191,
    :367-401; U-Boot :376-411). Any MDIO timeout: set=err, the step goes on.
  - read RC + 0x00BC; lnksta = bits 31:16 (printed raw; decoded only by the reader, H17).
  - L6. Never a FAIL. The board's DT asks for SSC ("brcm,enable-ssc", bcm2711.dtsi:586) [HYP].

S5 - the bridge header (bus 0, Type 1; [S4-HYP]: Intel 615212-003 Table 14-1 for the Type 1 fields, ADR-0088 S3/S4)
  - marker "S5 bridge"; read RC+0x00 (IDs), RC+0x08 (class/revision), RC+0x0C (header type = bits 23:16).
  - rmw(RC+0x18, 0x00FFFFFF, 0x00010100)      (primary 0, secondary 1, subordinate 1)
  - wr32(RC+0x20, 0xFBF0F800)                 (memory base 0xF800 = address 31:20 of 0xF800_0000 in bits 15:4, limit
                                               0xFBF0 = of 0xFBF0_0000 in bits 31:20, i.e. up to 0xFBFF_FFFF)
  - c := rd32(RC+0x04); wr32(RC+0x04, (c & 0xFFFF) | 0x0006); r := rd32(RC+0x04)   (memory space bit 1, bus master bit
    2; the Status half written 0 so that no status bit is cleared whatever its kind [CONV]). The check of cmd compares the
    Command half (6.2's rule for RC + 0x04); the full w/r is printed.
  - L7 with w/r and diff. Never a FAIL (S6 decides).

S6 - the VL805 before the notify
  - marker "S6 vl805 id"; t0 := now; read CFG1 0x00 every 1 ms while it reads 0xFFFFFFFF (CFG_READ_UR_MODE's
    unsupported-request answer [HYP, Linux :62]), up to 1,000 ms. Still all-ones: print L8 with id=0xffffffff, then
    FAIL(6, "no device").
  - read CFG1 0x08, 0x0C, 0x10, 0x14, 0x04, 0x50, 0x60 (xHCI 1.2c §5.2, Figure 5-1, p.340 for the Type 0 layout
    [PRIMARY]; 0x50 the vendor's firmware word [HYP, H9a]; 0x60 SBRN in 7:0, FLADJ in 15:8 [PRIMARY layout]).
  - L8; ISR checkpoint.

S7 - the notify (ADR-0089 D6). w50_0 := S6's CFG1 0x50 (before any notify).
  NOTIFY(form, req) =
    - marker "S7 notify <form>"; t0 := now; usbp_prop(0x00030058, req, 0x00100000, &code, &tagw, &val); rt := us since
      t0; recognised := (code == 0x80000000) && (tagw & 0x80000000);
    - LINK WATCH (Gate 2 C-2 (b)): from the reply, read STATUS every 10 us for 1 ms; record t_down (the first read with
      STATUS & 0x30 != 0x30, in us from the reply, or none) and whether it was up again at the 1 ms mark; if down at
      the 1 ms mark, keep polling every 1 ms up to 100 ms more for it to come back (t_up). link := up | bounced | down.
    - link = down: print L9 (or L10) with id=none cmd=none w50=none evidence=none (no bus-1 access without link; Gate 2
      N-4), then FAIL(7, "link lost").
    - Otherwise read CFG1 0x00 (id), 0x04 (cmd: the device's Command register; S1 read 0x00100146 after the notify,
      Memory Space and Bus Master set by the handler (D-6), which refuted D8.4's "cannot master"; the reader flags
      bits 1-2, E2) and 0x50 (w50);
      evidence := (id != 0xFFFFFFFF) && (w50 != 0xFFFFFFFF) && ((w50 != w50_0) || (w50 >= 0x000138C0)) (ADR-0089 D6.2:
      H9a and the convention H9b; an all-ones id or w50 after the notify is an unsupported-request answer, never
      evidence, Gate 2 C-18); pre := (w50_0 >= 0x000138C0 && w50_0 != 0xFFFFFFFF) (Gate 2 C-8: the word met the threshold before any
      notify). L9 (form A) or L10 (form B), with isr_a.
    - Then RC POST (Gate 2 C-2 (a)): re-read RC_BAR2_LO/HI, WIN0_LO/HI, BASE_LIMIT, BASE_HI, LIMIT_HI, MISC_CTRL and the
      bridge dwords RC+0x18, RC+0x20, RC+0x04; compare each with its S2/S5 readback; print L9b with the diff list. A
      difference is a FINDING (the notify's handler touched the root complex), printed, not repaired, not a FAIL.
      (Order, one everywhere: L9 or L10, then its L9b; Gate 2 C-12.)
  - NOTIFY(A, 0). If recognised == 0 or evidence == 0: NOTIFY(B, 4), L10's reason=unrecognised or no-evidence.
  - After the last notify sent: evidence == 0 -> FAIL(7, "no firmware evidence"). NO READ OF THE CONTROLLER'S MEMORY
    SPACE HAS BEEN MADE before this decision, and none is made without evidence (Gate 2 C-3). What this buys is
    narrower than "the boot cannot hang": the evidence rests on H9a (a hypothesis) and H9b (a convention), and with
    pre = 1 the evidence is met without any change, so the read is authorised without a proven load (Gate 2 C-8;
    ADR-0089 D6.2 consequence (4)). The accepted costs are declared in the sitting plan (ADR-0089 R-USBP-FWEVID).

S8 - BAR0, the controller alive
  - marker "S8 bar0"; wr32(CFG1 0x04, 0x00000000) and read it back (memory decode and bus master off while the BAR
    is sized; the link checked as for every bus-1 access; a readback with bits 1-2 set is printed, not a FAIL; A1.11
    (a.2)). Its form [CONV], beyond Linux (REV attempt 3 C-1): Linux clears only memory and I/O decode while sizing,
    keeps Bus Master and restores the old value (drivers/pci/probe.c at adc21867, blob f1615805, :188-194, :250-251,
    [S4-HYP]); this write clears the whole dword (Bus Master and bits 6 and 8 too), and S8 later writes 0x00000006,
    not the old 0x146; reason A1.11 (a.1), the device off the bus until the probe itself enables it.
    c0 := CFG1 0x10, c1 := CFG1 0x14; type := (c0 >> 1) & 3.
    type 2 (64-bit): wr32 0xFFFFFFFF to 0x10 and 0x14; r0 := rd 0x10, r1 := rd 0x14; restore c0, c1. r1 != 0xFFFFFFFF:
    FAIL(8, "bar size") (4 GB or more). size := (~(r0 & 0xFFFFFFF0) + 1) mod 2^32.
    type 0 (32-bit): the same on 0x10 alone. type 1 or 3: FAIL(8, "bar type").
    size > 0x04000000 (64 MB): FAIL(8, "bar size").
    wr32(0x10, PCIE_RPI4_OUT_PCIE) (0xF8000000); if type 2, wr32(0x14, 0); wr32(0x04, 0x00000006) (memory space, bus
    master; ADR-0089 D7.4); read each back. Every FAIL from the first notify on runs DISABLE (6.2; A1.11 (a)).
  - marker "S8 xhci alive"; d := rd32(XB + 0x00); caplen := d & 0xFF; hciver := d >> 16.
    VALIDITY FIRST (Gate 2 C-9): caplen >= 0x20 and caplen % 4 == 0 and hciver not in {0x0000, 0xFFFF}, else L11 with
    cnr_us=notpolled alive=0 and FAIL(8, "controller silent") - no further XB access (an all-ones d gives caplen 0xFF,
    and XB + 0xFF + 0x04 would be an unaligned access to Device memory, which by DDI 0487 M.d B2.8.2 MAY be an
    Alignment fault: always if the location cannot support unaligned accesses, IMPLEMENTATION DEFINED otherwise
    (releases/R0535_Secondary_Release/docs/sources/ddi0487_md_b2_8_alignment_device.txt:5-11); which case applies to
    the outbound window is not stated by any source read: a possible FATAL where a FAIL is designed) [CONV for the
    0x20: the capability block is 0x20 bytes, Table 5-9 p.348; PRIMARY for the alignment rule; Gate 2 B-5].
    Then t0 := now; poll rd32(XB + caplen + 0x04) (USBSTS) every 1 ms up to 2,000 ms until bit 11 (CNR) = 0 (xHCI p.365,
    E18), a read of 0xFFFFFFFF counting as not ready. alive := the validity test passed and CNR cleared.
  - L11 (form = A, or B if S7 sent B). Not alive: FAIL(8, "controller silent") (with DISABLE: the Command register
    is written by then). There is no form-B retry here any more: S7 decided it from configuration space (revision 2,
    Gate 2 C-3). A controller is never written before CNR = 0, and before CNR = 0 its BAR is read only through
    XB + 0x00 and USBSTS.

S9 - the dumps, and the refusals before any controller write
  - marker "S9 caps"; read XB + 0x04 (HCSPARAMS1), 0x08 (HCSPARAMS2), 0x0C (HCSPARAMS3), 0x10 (HCCPARAMS1),
    0x14 (DBOFF), 0x18 (RTSOFF), 0x1C (HCCPARAMS2, printed raw, not interpreted: a 1.1 field on a 1.0 controller,
    ADR-0088 S1). Decode (Tables 5-10, 5-11, 5-13, p.349-353): slots 7:0, intrs 18:8, ports 31:24; ist 3:0,
    erstmax 7:4, spb = (25:21 << 5) | 31:27, spr 26; ac64 0, csz 2, ppc 3, xecp 31:16; db := DBOFF & ~0x3;
    rt := RTSOFF & ~0x1F. L12.
  - read OP = XB + caplen: 0x00 USBCMD, 0x04 USBSTS, 0x08 PAGESIZE, 0x18 CRCR low, 0x30 DCBAAP low, 0x38 CONFIG. L13.
  - Refusals, in this order, each FAIL(9, reason): PAGESIZE bit 0 clear "pagesize"; slots == 0 "slots";
    spb > 128 "scratchpad"; ports == 0 or ports > 255 or db >= size or rt + 0x40 > size "offsets".
  - marker "S9 xcap"; if xecp != 0: walk from XB + (xecp << 2): at each, d0..d3 := four dwords; print L14; next :=
    (d0 >> 8) & 0xFF; stop at next == 0, after 32 entries, or if the next offset >= size. For ID 2 (Supported Protocol,
    Tables 7-6..7-9 p.480-481; Table 7-15 p.488) decode major d0 31:24, minor 23:16, name d1 (four ASCII bytes), port
    offset d2 7:0, count 15:8, HSO d2 bit 17, IHI 18, HLC 19, BLC 20, PSIC 31:28, slot type d3 4:0. ID 1 (USB Legacy
    Support, p.477) printed raw; nothing written. slottype_used := the slot type of the first ID 2 with major 2, else 0
    (footnote 117, p.481: "the Protocol Slot Type value of '0' is ... reserved for the USB Protocol Device Slot type").
    L14's end line.
  - marker "S9 ports"; PORTSC n = OP + 0x400 + 0x10 * (n - 1), n = 1..ports, read only. L15.

S10 - controller reset (xHCI p.360, E18)
  - marker "S10 hcrst"; if USBSTS bit 0 (HCH) = 0: rmw(USBCMD, 0x1, 0) and poll HCH = 1 every 1 ms up to 100 ms
    (else FAIL(10, "halt")). rmw(USBCMD, 0x2, 0x2); poll every 1 ms up to 1,000 ms until USBCMD bit 1 = 0 and USBSTS
    bit 11 = 0, with no other Operational or Runtime write meanwhile. Else FAIL(10, "reset"). L16.

S11 - the structures, the registers, Run
  - marker "S11 mem"; zero all 133 pages with volatile stores; write (section 4):
      DCBAA[0] := spb > 0 ? pa(page 1) : 0 (lo, hi dwords), DCBAA[1] := 0;
      SPARR[k] := pa(page 5 + k), k < spb;
      command ring TRB 15 := { pa(page 3) lo, hi, 0, 0x00001802 }   (Link: type 6 << 10, Toggle Cycle bit 1, cycle 0;
                                                                     Table 6-86 p.464);
      ERST[0] := { pa(page 4) lo, hi, 64, 0 }                       (Table 6-94/6-95 p.474);
    usbp_hw_civac over all 133 pages (clean AND invalidate: from here the CPU holds no line of the block; the
    scratchpad pages are never touched again).
  - L17 (the addresses), then READBACK (ADR-0089 D4.3; Gate 2 C-1): read DCBAA[0] (two dwords), SPARR[0] (if
    spb > 0), ERST[0] (four dwords) and the command ring's TRB 15 (four dwords) - each load refills from memory after
    the civac - and compare with what was written. A difference: print L17r with the names, then FAIL(11, "mem
    readback") (with DISABLE), before any of the writes below. Otherwise L17r with diff=none. (Order, one everywhere:
    L17 then L17r; Gate 2 C-12.)
  - write (no Operational write before CNR = 0 holds: S10 ended on CNR = 0):
      rmw(OP + 0x38 CONFIG, 0xFF, 1)                   MaxSlotsEn 1 (p.370)
      wr32(OP + 0x30, pa(page 0) lo); wr32(OP + 0x34, hi)   DCBAAP, low dword first (p.337, E14)
      wr32(OP + 0x18, pa(page 3) lo | 1); wr32(OP + 0x1C, hi)   CRCR, RCS = 1 (p.367)
      IR0 = XB + rt + 0x20: wr32(IR0 + 0x00, 0)        IMAN: IE 0 (IP is RW1C, written 0) (p.391)
      rmw(IR0 + 0x08, 0xFFFF, 1)                       ERSTSZ 1 (p.393)
      wr32(IR0 + 0x18, pa(page 4) lo); wr32(IR0 + 0x1C, hi)   ERDP = the ring's start, DESI 0, EHB 0 (p.394-395)
      wr32(IR0 + 0x10, pa(page 2) lo); wr32(IR0 + 0x14, hi)   ERSTBA last (p.393-394: it starts the interrupter's
                                                             use of the table)
    "All registers of the Primary Interrupter shall be initialized before setting the Run/Stop (RS) flag" (p.391, E24).
  - marker "S11 run"; rmw(USBCMD, 0x0D, 0x01) (R/S 1; INTE bit 2 and HSEE bit 3 written 0); poll USBSTS HCH = 0 every
    1 ms up to 100 ms. Else FAIL(11, "run"). L18 with isr_a.

S12 - the round trip
  - Event consumption (xHCI §4.9.4, p.162-164, E19): deq := 0, ccs := 1. poll(): t := deq's TRB; usbp_hw_civac(t, 16);
    read its four dwords; usbp_hw_civac(t, 16); read again; the two reads differ: not taken this pass. Taken when
    (dw3 & 1) == ccs: print L19, deq := deq + 1, at 64 deq := 0 and ccs := ccs ^ 1. After a pass that took at least one
    event: wr32(IR0 + 0x18, pa(event ring) + 16 * deq | 0x8) (EHB written 1 to clear it, RW1C; DESI 0); wr32(IR0 + 0x1C,
    hi). Never two equal ERDP writes in a row (p.164): ERDP is written only after a pass that moved deq.
  - No Op: marker "S12 noop"; TRB 0 := {0, 0, 0, 0x00005C01} (type 23 << 10, cycle 1; Table 6-91 p.471);
    usbp_hw_clean(TRB 0, 16); wr32(XB + db + 0, 0) (doorbell 0, target 0 = the command ring, Table 5-43 p.396).
    Poll every 10 us up to 100 ms; events of other types are printed (L19) and passed over; the first Command
    Completion Event (type (dw3 >> 10) & 0x3F == 33) ends the wait: code := dw2 >> 24, slot := dw3 >> 24, ptr :=
    (dw1 << 32 | dw0) & ~0xF (Tables 6-40..6-42, p.441-442). L20. No event in 100 ms: FAIL(12, "noop timeout").
    code != 1 (Success, Table 6-90 p.466): FAIL(12, "noop code").
  - Enable Slot: marker "S12 enslot"; TRB 1 := {0, 0, 0, 0x00002401 | slottype_used << 16} (type 9 << 10, Slot Type
    20:16, cycle 1; Table 6-59 p.450); clean; doorbell 0 := 0; the same poll. L21. Timeout FAIL(12, "enslot timeout");
    code != 1 FAIL(12, "enslot code") (9 = No Slots Available, p.468).
    (The pointer and slot are judged by the reader, not by the probe: ptr = cr + 0 and slot 0 for No Op; ptr = cr + 16
    and slot in 1..1 for Enable Slot, p.442, E22.)

S13 - the ports after Run, Stop, the verdict
  - marker "S13 ports"; poll the event ring every 10 us for 100 ms (L19 for each); then PORTSC 1..ports as S9. L22.
  - marker "S13 stop"; rmw(USBCMD, 0x1, 0); poll HCH = 1 every 1 ms up to 100 ms (xHCI: within 16 ms, p.359). L23 (a
    timeout is printed t_us=timeout and is NOT a FAIL: the controller's DMA can reach only the probe's block, which
    nothing reuses). PERST# is not re-asserted.
  - DISABLE (6.2), both halves under their guards: the MMIO half finds R/S already 0 (or is skipped, with its reason),
    the configuration half writes the Command register 0, bus mastering off at the end of every run. LD.
  - L24: RESULT PASS iff S3, S6, S7 (evidence), S8, S12 passed (every step ran to S13) and every isr_a printed after
    L0 was 0. If L0's isr_a was 1 (an SError pending before the probe touched anything, Gate 2 C-6), the SError
    criterion is UNREADABLE for this boot: the RESULT does not use it and says isr_base=1. Otherwise RESULT FAIL
    step=S<the first failing step> (or "serror" with the first checkpoint that read 1 after a 0 at L0). The checkpoints
    after L0 are L1, L2, L3, L3r, L4, L5, L8, L9 and, if sent, L10, L18 and L24. A checkpoint reading 1 shows
    that an SError was PENDING BY that checkpoint: an SError is asynchronous, no source read bounds its delivery, and
    every segment also holds UART writes, so the cause lies in the accesses made before it, not necessarily in the
    segment just before it. ISR_EL1.A stays 1 once an SError is pending (DAIF.A masked; S1's capture: L5 to L24 all
    1), so only the FIRST SError is shown; the RESULT's step is that of the last marker before the first 1, and the
    reader's SE row names the line (A1.7). Then
    "[USBP] end". Return.

Worst case on the board: about 4.95 s (the eight markers of S0 and S1r add about 2 ms each; S3 1.1 s, S6 1 s, S7 2 x 0.1 s, S8 2 s, S10 1.1 s, DISABLE 0.1 s, the rest
under 0.5 s); typical about 0.3 s [arithmetic of the bounds]. The unbounded waits are mbox_call's (each notify).


7. THE [USBP] OUTPUT, LINE BY LINE
----------------------------------

Grammar: every probe line begins "[USBP] ", then a keyword (or "> S<n>" for a marker), then space-separated
key=value tokens in the order given; "w/r" values are "0x<written>/0x<read>"; isr_a=<0|1> is ISR_EL1 bit 8 read when
the line is printed (on L2 and L3r, after the line's last register read). Each line below: its exact form, then what it means (PASS = the step may go on; FAIL = the probe
stops there; INFO = recorded; HYP = judged by the reader, section 8).

L0  [USBP] start r0567 rc=0x00000000fd500000 xb=0x0000000600000000 dma=0x<16> dma_len=<dec> cntfrq=<dec> isr_a=<b>
      The probe image is the one booted; dma is the block's address. isr_a here is the baseline: a 1 means an SError
      pending before the probe touched anything, and then the SError criterion is UNREADABLE for this boot (Gate 2
      C-6; section 8). FAIL S0 "dma window" follows if the block is not below 0xC000_0000 (PCIE_RPI4_DMA_LIMIT).
L1  [USBP] board fw=0x<8> fw_code=0x<8> fw_tag=0x<8> rev=0x<8> rev_code=0x<8> rev_tag=0x<8> isr_a=<b>
      (both read through usbp_prop: tags 0x00000001 and 0x00010002; Gate 2 B-2)
      isr_a: the first checkpoint after L0's baseline (A1.7).
      INFO; HYP H16 (the reader decodes rev by the field layout of revision-codes.adoc:135-371: bit 23 new-style,
      memory 22:20 (2 = 1 GB), manufacturer 19:16, processor 15:12 (3 = BCM2711), type 11:4 (0x11 = 4B), revision
      3:0 (5)). Expected 0x00a03115 if the manufacturer field is 0; no 1 GB 1.5 code is in the vendor's table
      (ADR-0089 H16 note).
L2  [USBP] rc pre swinit=0x<8> t_us=<dec> isr_a=<b>
      INFO. U10 answered for an SD-card handover: the reset register as the firmware leaves it (bit 1 the bridge
      reset, bit 0 PERST#; S1's capture read 0x00000003). HYP H18: bits 1:0 = 11. t_us = the read's own duration.
      Its absence after the "S0 rd swinit" marker = the reset register does not answer (a stall, or the FATAL line).
L3  [USBP] rc reset swinit=0x<8> hdbg=<0x<8>|none> ok=<b> isr_a=<b>
      HYP H3/H2: ok=1 = the reset bits read as written. hdbg=none = the release did not take (bit 1 still 1): FAIL S1
      "bridge reset" follows, and nothing else of the block was touched.
L3r [USBP] rc released rev=0x<8> status=0x<8> hdbg=0x<8> miscctl=0x<8> id=0x<8> class=0x<8> hdr=0x<8> t_us=<dec>
    isr_a=<b>
      INFO: the block after its release, before S2. HYP H1 (with L2). A stall after a "> S1 rd <name>" marker names
      that register. (Named L3r after L3, as L17r follows L17; "rc post" stays L9b's.)
L4  [USBP] rc cfg miscctl=<w/r> bar1=<w/r> bar2=<w/r> bar2hi=<w/r> bar3=<w/r> linkcap=<w/r> idval3=<w/r> win0lo=<w/r>
    win0hi=<w/r> bl=<w/r> bh=<w/r> lh=<w/r> vreg1=<w/r> status=0x<8> mode=<rc|ep> diff=<names,|none> isr_a=<b>
      HYP H2: each pair equal (diff=none) confirms that register fact; a name in diff REFUTES it. mode=ep = FAIL S2.
L5  [USBP] link up=<b> t_us=<dec> status=0x<8> isr_a=<b>
      PASS iff up=1 (status & 0x30 = 0x30). HYP H4; the reader also records "within 200 ms" (the lineage's
      100 + 100 ms) or later. up=0 = FAIL S3 "link down".
L6  [USBP] ssc set=<1|0|err> ssc=<b> pll=<b> lnksta=0x<4>
      INFO; HYP H17. The lineage reads the speed and width through PCI_EXP_LNKSTA_CLS and _NLW (U-Boot :764-766;
      Linux :1316-1318), whose values live in include/uapi/linux/pci_regs.h, NOT read at the pin (sources_r0567.md E);
      so the reader prints lnksta raw and its decode (speed 3:0, width 9:4, the conventional PCIe positions) is
      labelled UNCONFIRMED; expected speed 2 (5 GT/s), width 1 [INF: VL805 a PCIe 2.0 x1 part, research F1.5].
      Nothing is built on it at P2. Never a FAIL.
L7  [USBP] bridge id=0x<8> class=0x<8> hdr=0x<8> bus=<w/r> mem=<w/r> cmd=<w/r> diff=<...>
      HYP H7 (the Type 1 layout): hdr bits 23:16 = 0x01 and class bits 31:8 = 0x060400 and diff=none (cmd compared on its Command half, 6.2) confirm it for
      the root port (ADR-0088's register row "the PCI header layout on the board", root-port half).
L8  [USBP] vl805 pre id=0x<8> t_us=<dec> class=0x<8> hdr=0x<8> bar0=0x<8> bar1=0x<8> cmd=0x<8> w50=0x<8>
    w60=0x<8> pre=<b> isr_a=<b>
      PASS iff id != 0xffffffff. HYP H6 id = 0x34831106; H7 (Type 0 half): class 31:8 = 0x0c0330 (xHCI §5.2.2: what an
      xHC "shall" implement), hdr 23:16 = 0x00. w50 before the notify: no expectation (Gate 0 recorded "before it,
      UNKNOWN", gate0_research.md:492-493); it is H9b's first term. pre=1 = w50 already meets the threshold before any
      notify (Gate 2 C-8): the reader flags it. id all-ones = FAIL S6.
L9  [USBP] notify form=A req=0 code=0x<8> tag=0x<8> val=0x<8> rt_us=<dec> recognised=<b> link=<up|bounced|down>
    t_down_us=<dec|none> t_up_us=<dec|none> status=0x<8> id=<0x<8>|none> cmd=<0x<8>|none> w50=<0x<8>|none>
    evidence=<b|none> pre=<b> isr_a=<b>
      recognised=1 = the firmware set the tag's response bit (E2). link: the 10-us watch of S7 (Gate 2 C-2 (b));
      bounced = it dropped and came back (a finding: the VideoCore's load touches the link); down = FAIL S7 "link
      lost", and then id, cmd, w50 and evidence read "none" (nothing was read on bus 1; Gate 2 N-4). cmd = the device's
      Command register after the notify (S1: 0x00100146, Memory Space and Bus Master set by the notify's handler, D-6;
      flagged E2, not judged).
      evidence: the rule of ADR-0089 D6.2 (H9a, H9b). pre as on L8. HYP H8 (form A suffices: judged with L10-L11);
      H9b judged by the reader (section 8) from L8, L9/L10 and L11 (Gate 2 B-4, C-20).
      Printed BEFORE its L9b (one order; Gate 2 C-12).
L9b [USBP] rc post form=<A|B> bar2=0x<8> bar2hi=0x<8> win0lo=0x<8> win0hi=0x<8> bl=0x<8> bh=0x<8> lh=0x<8>
    miscctl=0x<8> bus=0x<8> mem=0x<8> cmd=0x<8> diff=<names,|none>
      After each notify, before any outbound access (Gate 2 C-2 (a)): diff=none = the notify's handler left the root
      complex as S2/S5 set it; a name in diff = it changed that register (a FINDING for P3 and for the attribution of
      any later failure; not a FAIL, not repaired).
L10 [USBP] notify form=B req=4 reason=<unrecognised|no-evidence> code=... (the rest as L9), then its L9b
      Printed only if form A was unrecognised or left no configuration-space evidence. Its absence with L11 alive=1 =
      "A suffices". Its presence with L11 alive=1 = "B was sent and the controller lives" - which does NOT prove that
      B was needed (ADR-0089 D6.2 (1)); the reader records "B sent, need not shown" when reason=no-evidence and form
      A's recognised=1. Then evidence=0 on L10 = FAIL S7 "no firmware evidence", the controller never read.
L11 [USBP] xhci form=<A|B> cmd0=<w/r> bar0_size=<dec> bar0=<w/r> bar1=<w/r> cmd=<w/r> caplen=0x<2> hciver=0x<4>
    cnr_us=<dec|timeout|notpolled> alive=<b>
      cmd0 = the pre-sizing Command write and its readback (A1.11 (a.2)); bits 1-2 of the readback expected clear
      [CONV: the write's own readback, D5.2]; INFO, not a verdict term: printed and recorded by the reader's cmd0 row
      (REV attempt 3 C-3). Not printed when S8 FAILs before L11 ("link lost", "bar size", "bar type"; C-4).
      PASS iff alive=1: U2 retired (the firmware loaded, the controller answers). HYP H10 hciver = 0x0100 (ADR-0088's
      row closed either way, its value recorded). FAIL S8 "controller silent"; "bar size"/"bar type". Printed once.
      cnr_us=notpolled = the capability dword failed S8's validity test (caplen >= 0x20, caplen % 4 == 0, hciver not
      0x0000/0xFFFF), so USBSTS was never read (Gate 2 C-9).
L12 [USBP] caps hcs1=0x<8> hcs2=0x<8> hcs3=0x<8> hcc1=0x<8> dboff=0x<8> rtsoff=0x<8> hcc2=0x<8> slots=<d> intrs=<d>
    ports=<d> ist=<d> erstmax=<d> spb=<d> spr=<b> ac64=<b> csz=<b> ppc=<b> xecp=0x<4>
      HYP H11: ports=5, slots>=32, csz=0, spb>0. INFO for the rest (P3's facts: ac64, ppc, spb).
L13 [USBP] op usbcmd=0x<8> usbsts=0x<8> pagesize=0x<8> crcr=0x<8> dcbaap=0x<8> config=0x<8>
      INFO (revision 2, Gate 2 C-5: before S10 the controller may still be running from the firmware, which S10
      tolerates by halting it; so no verdict here). HYP H11 pagesize bit 0. The refusals of S9 follow it as FAIL S9.
L14 [USBP] xcap n=<d> id=<d> off=0x<4> d0=0x<8> d1=0x<8> d2=0x<8> d3=0x<8> [major=<d> minor=<d> name=<4 chars>
    port=<d> count=<d> hso=<b> ihi=<b> hlc=<b> blc=<b> psic=<d> slottype=<d>]   (the bracket only for id=2)
    [USBP] xcap end n=<d> slottype_used=<d>
      HYP H12: one id=2 with major=2 port=1 count=1 hso=1 ihi=1 hlc=0; one id=2 with major=3 port=2 count=4; slottype=0.
      ihi=1 is the controller's own statement that a USB 2.0 hub is integrated (xHCI §4.24.2.1, p.329), the fact P3 is
      built around.
L15 [USBP] ports pre n=<d> p1=0x<8> ... pN=0x<8>
      INFO (the reader decodes CCS 0, PED 1, OCA 3, PR 4, PLS 8:5, PP 9, speed 13:10; xHCI p.371-376).
L16 [USBP] hcrst t_us=<dec> usbcmd=0x<8> usbsts=0x<8>
      PASS (the reader, Gate 2 C-5): usbsts HCH (bit 0) = 1, HSE (bit 2) = 0, HCE (bit 12) = 0, CNR (bit 11) = 0;
      "reset"/"halt" = FAIL S10.
L17 [USBP] mem dcbaa=0x<16> sparr=0x<16> sp=<d> cr=0x<16> er=0x<16> erst=0x<16>
      INFO: the physical addresses given to the controller.
L17r [USBP] mem readback dcbaa0=0x<16> sparr0=0x<16> erst0=0x<8>/0x<8>/0x<8>/0x<8> link=0x<8>/0x<8>/0x<8>/0x<8>
     diff=<names,|none>
      PASS iff diff=none (Gate 2 C-1): what the controller will fetch is what was written. Else FAIL S11 "mem
      readback", nothing handed over.
L18 [USBP] run t_us=<dec> usbsts=0x<8> isr_a=<b>
      PASS (the reader, Gate 2 C-5): HCH = 0, HSE = 0, HCE = 0; "run" = FAIL S11.
L19 [USBP] ev idx=<d> type=<d> d0=0x<8> d1=0x<8> d2=0x<8> d3=0x<8>          (zero or more, after L18)
      INFO; for type 34 the reader prints the port (d0 31:24) and code (d2 31:24). HYP H15: a type 34 for port 1.
L20 [USBP] noop code=<d> slot=<d> ptr=0x<16> t_us=<dec>
      PASS iff code=1; the reader also requires slot=0 and ptr = cr (L17). U1's first half retired; H13 and H14
      CONFIRMED (the controller read our command ring through the inbound window and wrote our event ring, and the
      maintenance of ADR-0089 D4 sufficed). FAIL S12 "noop timeout" / "noop code".
L21 [USBP] enslot code=<d> slot=<d> ptr=0x<16> t_us=<dec>
      PASS iff code=1; the reader requires slot=1 and ptr = cr + 16. The "hang at the first Enable Slot" (U1) retired;
      the DCBAA and the scratchpad reached the controller. FAIL S12 "enslot timeout" / "enslot code".
L22 [USBP] ports post n=<d> p1=0x<8> ... pN=0x<8>
      INFO; HYP H15 (A1.6): after S10's HCRST reset PORTSC (xHCI p.371: "only reset by ... a cold reset or in
      response to a Host Controller Reset (HCRST)"), p1 CCS = 1, PED = 0, PR = 0, PLS = 7, PP = 1 - port 1, the USB 2
      protocol port (L14), shows the internal hub connected and the port Disabled awaiting a port reset, which the
      probe does not make (p.371 footnote 81, p.372, p.373, p.380 Table 5-28 footnote 99) [PRIMARY rule; the VL805's
      behaviour HYP]; the speed field is NOT judged: "This field is invalid on a USB2 protocol port until after the
      port is reset" (p.376). DR (bit 30) printed by the reader (p.379: '1' = non-removable), INFO. p2..p5 CCS = 0
      (nothing in the sockets).
L23 [USBP] stop t_us=<dec|timeout> usbsts=0x<8>
      INFO (a timeout is a finding for P3, not a FAIL).
LD  [USBP] disable rs=<0|skipped> why=<none|link|caplen|cnr|hcrst|unreadable> hch=<1|timeout|unreadable|skipped>
    cmd=<w/r|link-lost> t_us=<dec>
      After every FAIL from the first notify on, and at the end of S13 (Gate 2 C-1; guard B-3; A1.11 (a)); before
      S8's validity test (S7's FAILs, and S8's "link lost", "bar size", "bar type"): rs=skipped why=caplen hch=skipped
      with the link up; rs=skipped why=link hch=skipped cmd=link-lost with it down (REV attempt 2 C-1). rs=skipped with its
      why = the MMIO half was not run because xHCI forbids the write then (cnr: CNR = 1 in USBSTS read now; hcrst:
      USBCMD bit 1 set) or the path is dead (link, caplen, unreadable: USBSTS or USBCMD read 0xFFFFFFFF); why= names the
      FIRST failing clause of 6.2's order (Gate 2 C-16, C-17). hch=unreadable = USBSTS read
      0xFFFFFFFF (never counted as halted). PASS iff (rs=0 and hch=1, or rs=skipped) and cmd's readback has bits 1 and 2
      clear. A failed DISABLE is a FINDING (the controller may still master the bus); it does not change the RESULT,
      which the step decided; it does make the S1 VERDICT FAIL (section 8).
L24 [USBP] RESULT PASS isr_a=0 isr_base=<b>      or      [USBP] RESULT FAIL step=S<n> reason=<r> isr_a=<b> isr_base=<b>
    [USBP] end
      The probe's verdict. isr_base = L0's isr_a; with isr_base=1 the SError criterion was not used (UNREADABLE).
LF  [USBP] FAIL S<n> reason=<r> t_us=<dec>
      Immediately before a RESULT FAIL. Its reasons include "bridge reset" (S1; A1.3).
LM  [USBP] > S<n> <text>
      A marker; the LAST line of a log that stops here names the access that hung (in S0 and S1r, the register).
After "[USBP] end": the boot's usual lines; the Kickstart stage; Workbench 1.3.
Outside the probe: "[SMP] FATAL core 0 ... far=<addr> ..." = a synchronous abort at the last marker's access (F2).


8. THE SITTING'S READER (releases/R0567_USB_Board_Probe/tests/target/read_s1.py)
--------------------------------------------------------------------------------

Usage: python3 -I -B read_s1.py <capture> [--selftest]. Reads the capture (r0567_s1b_usbprobe.log; S1's r0567_s1_usbprobe.log
and r0567_s1_p2_usbprobe.log were read by revision 4's reader), strips CR, ignores
lines that are not the probe's except the four boot rows below, and prints one line per row:
    <row> <PASS|FAIL|CONFIRMED|REFUTED|NOT-REACHED|INFO> <the meaning fixed in section 7, with the values>
then "S1 VERDICT PASS", "S1 VERDICT FAIL (<rows>)" or "S1 VERDICT INVALID (<reason>)". Exit codes: 0 PASS, 1 FAIL,
3 INVALID, 2 a malformed capture (with the line number); for the sitting a malformed capture IS INVALID: the reader
prints "S1 VERDICT INVALID (malformed at line <n>)" before exiting 2 (Gate 2 C-11). The rows:
  - G1 grammar, an EXPLICIT STATE MACHINE (Gate 2 N-9). States, in order (revision 5, A1.4): START -> L0 -> L1 ->
    M(S0 rd swinit) -> L2 -> M(S1 reset) -> L3 -> M(S1 rd rev) -> M(S1 rd status) -> M(S1 rd hdbg) -> M(S1 rd miscctl)
    -> M(S1 rd id) -> M(S1 rd class) -> M(S1 rd hdr) -> L3r -> M(S2) -> L4 -> M(S3) -> L5 -> M(S4) -> L6 -> M(S5) -> L7 -> M(S6) -> L8 -> M(S7 notify A) -> L9 -> L9b
    -> [M(S7 notify B) -> L10 -> L9b] -> M(S8 bar0) -> M(S8 xhci alive) -> L11 -> M(S9 caps) -> L12 -> L13 ->
    M(S9 xcap) -> L14* -> L14end -> M(S9 ports) -> L15 -> M(S10) -> L16 -> M(S11 mem) -> L17 -> L17r -> M(S11 run)
    -> L18 -> M(S12 noop) -> L19* -> L20 -> M(S12 enslot) -> L19* -> L21 -> M(S13 ports) -> L19* -> L22 ->
    M(S13 stop) -> L23 -> LD -> L24 -> END. From L3 a transition to LF (reason "bridge reset") -> L24(FAIL) -> END
    is allowed (no LD: no notify sent). From any other state a transition to LF -> [LD, only if past M(S7 notify A)]
    -> L24(FAIL) -> END is allowed (A1.11 (a)); L0's FAIL S0 "dma window" goes LF -> L24 directly. L14 and L19 may repeat
    (L14 at most 32). Any other line or order: G1 FAIL, the capture malformed (exit 2). A capture whose last probe
    line is a marker M(...) ends in state HANG(<marker>).
  - L0..L24 as section 7: PASS/FAIL for the PASS rules, INFO otherwise.
  - H1..H16 and H18 (ADR-0089's hypothesis register; H9 read as H9a and H9b, Gate 2 B-4): CONFIRMED, REFUTED (with the value
    read) or NOT-REACHED (the probe stopped before the line). H9a and H9b (Gate 2 C-20, N-11):
      H9a CONFIRMED if evidence was met, L11 alive=1 and w50 >= 0x000138c0 on that notify line; INFO, with the values,
      in every other case reached (e.g. alive=1 with w50 below the threshold: one boot cannot tell an older firmware
      from a word that is not the version, so no REFUTED is claimed); NOT-REACHED if no notify line was printed.
      H9b CONFIRMED only if pre=0, w50 differs between L8 and a notify line, and L11 alive=1 (the load is shown by the
      controller living, not by the word alone). pre=0 with no change on any notify line: "H8/H9b NOT SEPARABLE" (the
      firmware may not have loaded - H8 - or the word may not move with the load - H9b; one boot cannot tell which).
      NOT-REACHED in every other case (pre=1 included).
    Revision 5 (A1):
      H1 CONFIRMED iff L2 and L3r are printed; REFUTED with the register named if the capture ends in HANG at an
         "S0 rd ..." or "S1 rd ..." marker, or a FATAL follows one; NOT-REACHED otherwise (FAIL S1 "bridge reset"
         included: L3r is never printed). (Revision 4's "L2 printed" read CONFIRMED on S1's all-zero L2: s1_record.txt
         D-4.)
      H3 on FAIL S1 "bridge reset": REFUTED, "bit 1 written 0 read back 1" with L3's swinit (REV N-11); otherwise as
         revision 4.
      H7 unchanged in its rule (hdr 0x01 and class 0x060400 and diff=none for the root port; class 0x0c0330, hdr 0x00 for
         the device); diff is now the Command half's (6.2, L7).
      H15 CONFIRMED iff L22's p1 has CCS 1, PED 0, PR 0, PLS 7, PP 1 and an L19 type 34 with port 1 (d0 31:24) exists;
         REFUTED with the decoded fields otherwise; the speed is printed, never judged. (The state's rule is PRIMARY,
         the event's HYP, A1.6; one row, the reader prints which half failed.)
      H18 CONFIRMED iff L2's swinit & 0x3 == 0x3; REFUTED with the value otherwise; never in the verdict, never steers
         the probe.
      SE names the first line after L0 whose isr_a is 1, worded "an SError pending by L<k>" (A1.7).
      E2 (new flag, A1.11): on L9 and L10, "the notify set the device's memory space / bus master (cmd bits
         1-2 = <b><b>)"; INFO, not a verdict term (S1: 11, L9 cmd 0x00100146); "not applicable" when the line prints
         cmd=none (the link down, nothing read on bus 1).
      cmd0 (INFO row, A1.11 (a.2)): "the pre-sizing Command write read back <r>, bits 1-2 = <b><b>"; never a verdict
         term.
  - H17 is INFO or NOT-REACHED only (its decode rests on masks not read at the pin; Gate 2 attempt 1 N-9).
  - E1 EVIDENCE PRE-EXISTING (Gate 2 C-8): pre=1 on L8 -> the row reads "evidence pre-existing: the controller was
    read without a proven load (ADR-0089 D6.2 (4))". A flag, not a verdict term.
  - B1 no "[SMP] FATAL" line; B2 no "WARNING flip-mbox" line (the handover still works after the probe: U3);
    B3 at least three Kickstart status lines (containing " fifo_empty_drains=", ks_on_status, main.c) after
    "[USBP] end" (the machine ran after the probe: U8); B4 the image banner ("=== Aminds IMAGE: ") contains
    " usb-probe=on".
  - S1 VERDICT INVALID (Gate 2 C-6) - the boot is not a reading of the probe, and is repeated ONCE (the sitting
    plan): (i) no L0 line; (ii) not exactly one image banner ("=== Aminds IMAGE: "; two = a reboot inside the
    capture); (iii) the banner lacks " usb-probe=on" (the wrong image); (iv) the capture ends in HANG(<marker>) while
    he reports the Workbench desktop (the capture lost lines; a hang at a marker cannot reach the desktop); (v) the
    capture ends with no "[USBP] end", no marker last and no FATAL (cut short). The reader takes his report as an
    argument (--desktop yes|no --pointer yes|no) for (iv) and for the verdict below.
  - S1 VERDICT PASS iff not INVALID, L24 is RESULT PASS, the reader's own PASS rules of L16, L17r, L18, L20, L21 and
    LD hold, B1-B4 PASS, and he reports the desktop and the pointer (U8). The SError rows: if L0's isr_a = 1 the row
    reads "SError UNREADABLE (pending before the probe)" and does not enter the verdict; otherwise every isr_a after
    L0 must be 0. The hypotheses do not enter the verdict (a refuted hypothesis is a finding for P3, ADR-0089 D8.6).
  - S1 VERDICT FAIL otherwise, naming the first failing row: RESULT FAIL step=S<n> (the probe's answer), HANG(<marker>)
    with no desktop (a stall at that access), FATAL (a synchronous abort, far= printed), or B1-B4 / his report with
    RESULT PASS (the machine disturbed). Every FAIL is a valid reading: nothing is repeated.
His two observations (Workbench at the desktop; the pointer moving) are recorded from his words in the Gate 4 record
beside the reader's output; the reader does not invent them.
--selftest runs the reader on the transcripts of T-SEQ (section 11) with boot lines appended, and on hand-made
captures, each with its expected rows and exit code: a hang after the "S0 rd swinit" marker (no: FAIL, H1 REFUTED;
yes: INVALID); a hang after "S1 rd id" (FAIL, H1 REFUTED naming id); a FATAL after the S6 marker; isr_a=1 on L18; isr_a=1 on L0 (SError UNREADABLE, the rest
PASS); a missing status line; a WARNING flip-mbox; a grammar error; no L0; two banners; no " usb-probe=on"; a capture
cut short; FAIL S7 "no firmware evidence"; B sent with reason=no-evidence and the controller alive ("need not
shown"); FAIL S1 bridge reset (H3 REFUTED, H1 NOT-REACHED, no LD); isr_a=1 first on L1; isr_a=1 first on L3r; L7 with
cmd w/r 0x00000006/0x00100006 and diff=none (H7 CONFIRMED); L9 cmd 0x00100146 (E2 11); FAIL S7 "no firmware evidence"
followed by LD why=caplen (grammar PASS) and without LD (G1 FAIL); FAIL S7 "link lost" followed by LD rs=skipped
why=link hch=skipped cmd=link-lost (grammar PASS; the LD row reads FAIL, cmd=link-lost: the device could not be taken
off the bus, read_s1.py:305, spec :608; REV attempt 3 N-5); L11 with cmd0=0x00000000/0x00100000 (the cmd0 INFO row,
bits 1-2 clear) and with cmd0=0x00000000/0x00100006 (the INFO row shows bits 1-2 set; the verdict unchanged; REV attempt
3 C-3); FAIL S8 "bar size" before L11, followed by LD why=caplen and no cmd0 anywhere (grammar PASS; C-4); a revision-4
capture (S1's grammar) read as malformed (B5); any difference fails.


9. THE BYTE-IDENTITY PROOF OF THE DEFAULT IMAGES
-----------------------------------------------

releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh <B> <R> <out-dir>, R0566's method (releases/
R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh, on main after R0566's merge), its P-1 part taken as the
model; its P-2 (the RP2040 image) and P-3 (R0566's renames) are R0566's own and are not run (R0567 touches neither the
firmware nor the moved units). R0566's script is not a library (its P-2 and P-3 would fail on R0567's diff), so
R0567's script is a new file that cites R0566's by line for every step it takes over:
  - B = main at the commit Gate 3 branches from (R0566 merged); R = R0567's code commit. Each is extracted by git
    archive into ONE fixed directory outside every repository and built into the SAME build-directory paths, B first,
    its outputs copied out and the directories removed, then R (so debug information and AM_BUILD_ID, "unknown-dirty"
    outside a repository, are equal: R0566 Gate 2 attempt 1, B-2).
  - SOURCE_DATE_EPOCH=1795003200 (R0566's value); nice -n 19; -j2; TMPDIR under /home/francesco/aminds-build/tmp; the
    toolchain aarch64-none-elf-gcc 15.2.rel1 from ~/.local/opt; the ROM read in place; nothing written to
    /home/francesco/aminds-target-images/.
  - The three images, each kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R: F = the current shipped recipe
    (R0565's, releases/R0565_Games_Corrections/tests/target/build_shipped_r0565.sh, name read from it as R0566's
    Gate 4 adaptation does; a later recipe at B refuses, naming it); H = the board-hash image (name r0567-h); the
    bootstrap default (no ROM).
  - At R: nm of each default ELF holds no symbol matching usbp_|usb_probe|pcie_rpi4|am_fb_rpi4_probe_property.
  - At R: the probe image (F's recipe plus -DAMINDS_USB_PROBE=ON) builds; its banner holds " usb-probe=on"; nm shows
    usbp_dma 64 KiB-aligned with size 544,768; tools/check_rpi4_boot_image.sh passes on it (the .bss bound,
    :162-200).
  - Output: identity_record.txt (sha256 of every file compared, PASS/FAIL per row).


10. THE FROZEN CHECKS, AMENDED WHERE THEY LIVE; R-SMP-MAPCOUPLE'S RE-CHECK
------------------------------------------------------------------------

10.1 tests/r0542_frozen_view.py - A TWELFTH LAYER (the mechanism R8 and B12 already use)
  - check_smp_release.sh R8 (:680-704) compares mmu.c, mmu.h, boot.S, link.ld, uart0.c, uart0.h with R0535's base
    through unflip() (:91-113), which takes each file through pre_r0542() first; check_smp_barrier.sh B12 (:971-998)
    compares mmu.c and mmu.h the same way; check_smp_flip.sh F3 (:303-330) reads its declared files (src/hal/rpi4/
    CMakeLists.txt among them) through pre_r0542 too. R0559, R0563 and R0565 amended exactly these comparisons for
    mmu.h and main.c by adding a declared layer to pre_r0542 (r0542_frozen_view.py:248-379), and R0562/R0564 for
    src/hal/rpi4/CMakeLists.txt. R0567 does the same:
      R0567_DECLARED = { "src/hal/rpi4/mmu.c": <sha256>, "src/hal/rpi4/main.c": <sha256>,
                         "src/hal/rpi4/CMakeLists.txt": <sha256> }
    each patch in releases/R0567_USB_Board_Probe/tests/host/declared/<rel with / as __>.patch, the whole of R0567's
    edit of that file, cut by git diff --abbrev=7 against Gate 3's base text (R0563's method, :323-338), reverse-applied
    with patch -R -F 0, coming off FIRST in pre_r0542 (before R0565's), a dated annotation above it in the file's form,
    and RE-CUT in any commit that edits the file, the previous pin recorded where it moves.
  - Why R8 is amended through the view and not by editing check_smp_release.sh: R8 is where the comparison is made,
    and the view is where every later release has declared its hunks to R8 (the header comments, :1-32); editing
    check_smp_release.sh itself would also move B12's comparison of that very file with the base (check_smp_barrier.sh
    :1021-1026, through unflip) and would need a declared patch of its own. So check_smp_release.sh's text is not
    edited, and R8 reads PASS on the probe-carrying tree because the view takes R0567's declared mmu.c hunk off. This is stated in the layer's annotation, naming R8 and B12.
10.2 tests/check_cores_default.sh CD1 (:60-198): its own chain for src/hal/rpi4/CMakeLists.txt gains R0567's layer
  first, before R0564's (:82-95's form: the patch's sha256 read from R0567_DECLARED, reverse-applied with zero fuzz),
  with its dated annotation. TERMS unchanged (section 2).
10.3 tests/check_flip_mbox.sh (ADR-0084 D3.5's check; ADR-0089 Amends row 1):
  - M1: P2_API (:48-49) gains "am_fb_rpi4_probe_property" (ten); the title "is P2's nine" becomes "is P2's nine and R0567's
    probe call"; the header comment (:14) annotated.
  - M2: P2_CALLERS gains "usbp_prop", the one function that calls am_fb_rpi4_probe_property (and, after B-2, the
    probe's only mailbox caller: the firmware revision goes through it too, section 5.2). M2 scans function bodies in
    src/hal/rpi4/*.c (:158-164), so the call stands in a .c file: usbp_prop is defined IN usb_probe.c, in its board
    branch (#ifndef USBP_HOST_FAKE); usb_probe_hw.h declares it; one name (Gate 2 N-7).
  - M3 (Gate 2 B-2): BOOT (:51) gains "usbp_prop". Reason: the views F, M and CAL resolve only AM_CORES* and
    AMINDS_VSYNC_ALIGN (:46-51, :165-178), so usbp_prop is visible in them and, outside BOOT and the two named run-phase
    functions, M3 would report it as a run-phase caller. It is an init-time caller (M9 (c)-(d) prove it), which is
    what BOOT means. The row's header comment (:17-21) annotated.
  - M9 (new), every clause SCOPED TO src/hal/rpi4/*.c AND *.h, the set the check already reads (Gate 2 C-10: the host
    tests under releases/R0567_USB_Board_Probe/tests/host/, which call these functions by design, are outside it):
    (a) am_fb_rpi4_probe_property's definition and declaration each lie inside #ifdef AM_USB_PROBE; (b) in that set its
    only caller is usb_probe.c's usbp_prop; (c) in that set usb_probe_run is called exactly once, from kernel_main,
    under #ifdef AM_USB_PROBE, after `smp_rpi4_release_all();` and before `marker("5`; (d) kernel_main's call to
    usb_probe_run precedes am_machine_init and therefore every Kickstart-stage call (fc_start is reached only from
    ks_on_start, M4); (e) THE CHAIN CLOSED: every function defined in usb_probe.c other than usb_probe_run and usbp_prop
    is static, and usbp_prop is named in no file of the set, .c or .h, other than usb_probe.c and its one declaration
    in usb_probe_hw.h (Gate 2 N-10: a static inline in another header could otherwise call it), so the only way into
    usbp_prop from the image is through usb_probe_run.
  - --selftest gains four mutants (section 12: K9a-K9d), each failing M9 (and M2 where named); K9d: a run-phase
    function (ks_on_status) calls usbp_prop - M9 (e) must fail it (M3 no longer can, since usbp_prop is in BOOT; M9 (b)
    no longer covers it after the C-10 rework, since (b) speaks of am_fb_rpi4_probe_property's callers; Gate 2 C-21).
  - K9d is killed by M9 (e) alone (a function of main.c naming usbp_prop; Gate 2 C-21).
  - Its callers (releases/R0546_Flip_Core/tests/host/check_publish_clean.sh, run_flip_cut_tests.sh, the root
    CMakeLists' r0546_flip_mbox test and verify's COMMAND, :4222 and :5076 on main after R0566's merge; Gate 2 N-6) are
    re-run; Gate 3 sweeps the tree for every
    reference to the file and to its row names before editing.
10.4 tools/check_rpi4_driver_syntax.sh (as rewritten by R0566): two passes added, the R0534 form, freestanding syntax
  checks of pcie_rpi4.c and usb_probe.c with -DAM_USB_PROBE=1, and one of am_fb_rpi4.c with -DAM_USB_PROBE=1 (its new
  function is otherwise compiled only in the probe image).
10.5 Still holding, re-run, amended only if one rejects (each a Gate 3 row): check_smp_release.sh R7 (kernel_main's
  six keys, once each, in order: the probe call adds none of them), R13 and R26 (SCTLR fields untouched);
  check_display_window_spelling.sh (3b); check_audio_lazy_structure.sh (d) (no memset/memcpy added);
  check_component_observation.sh (on main.c's edit); check_board_hash.sh, which scans main.c AND am_fb_rpi4.c
  (:61, :274, :336; Gate 2 N-8): the new function is outside every AMINDS_BOARD_HASH conditional and is never
  compiled in a hash image (R0567-3 refuses the combination), so (8)'s and (12)'s rules hold; re-run; check_den_worker.sh and
  check_flip_worker.sh ON THE PROBE ELF as well as the shipped ones (F5's peripheral-window rule, F7's whole-image
  census: the probe adds no exclusive or LSE instruction); tools/check_rpi4_boot_image.sh on the probe image.
10.5b releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh (in verify as r0563_cck_structure,
  CMakeLists.txt:4118-4119): its base moved at R0566's freeze to R0565's sat c3 F Spooky image (BASE_IMG 8d83b210...,
  BASE_COMMIT 836a7801, name r0565-f; the script's :67-68, :88-89). Gate 3 compares R0567's shipped (F) image, built
  with AMINDS_USB_PROBE OFF, against that base: it must read SAME STRUCTURE, which is IMPLIED BY AT-2's CONSTRUCTION
  (the option is off by default, so the F configuration that --verify builds for itself from R's tree is the B
  configuration byte for byte, and B's F reads SAME STRUCTURE since R0566's freeze); a DIFFERENT reading therefore
  means AT-2 has failed and the release stops there. --verify is REPORT-ONLY (it exits 0 on a shape difference, the
  script's :35, :220-221), so its exit code proves nothing: Gate 3 reads the line "check_cck_structure: PASS" in its
  output itself and records it (Gate 2 attempt 2, §10.5b). The probe image is not compared: it is a research image never shipped, and no
  rule-L criterion applies to it (R-DM-PROBE-L). No Spooky Town row is owed.
10.6 R-SMP-MAPCOUPLE's re-check (ADR-0089 D3.4), mechanical: T-MMU (section 11) asserts, with the option ON, that
  g_level1[0] == normal_block(0) (the spin line 0xC0's block, Normal Write-Back Inner Shareable), g_level1[64] == 0,
  and that the only differences from the option-OFF tables are g_level2_top[490] and g_level1[24]; VA_BITS == 39 and
  TCR_VALUE are compared as text in the two preprocessed views (equal). The register row is annotated (SIMD_PATHS
  state file :117; ADR-0074 :269): re-checked at R0567, stays OPEN.


11. THE HOST TESTS (releases/R0567_USB_Board_Probe/tests/host/; registered in the root CMakeLists.txt after the last
    frozen release's block, set(R0567_TESTS ...), each add_test also a COMMAND of verify and a DEPENDS entry, the
    R0564/R0565 pattern)
---------------------------------------------------------------------------------------------------------------------

| name | file | what it asserts | pass rule |
| T-ENC | test_usbp_encode.c (links usb_probe.c and pcie_rpi4.c with -DUSBP_HOST_FAKE) | the values of section 6 computed by the units' own encoders, against literals derived by hand in this spec: MISC_CTRL mask/value 0xF8303480/0x88003480 (SCB0 17); RC_BAR2_LO 0x00000011 (4 GiB; Gate 2 B-1); WIN0_LO 0xF8000000; the bridge memory dword and BASE_LIMIT/BASE_HI/LIMIT_HI computed by the encoders from pcie_rpi4.h's OUT_CPU/OUT_PCIE/OUT_SIZE (Gate 2 C-4); BASE_LIMIT field 0x03F00000; BASE_HI/LIMIT_HI 6/6; the config index 0x00100000; the bridge dwords 0x00010100, 0xFBF0F800; the MDIO packets 0x0000001F, 0x00100002, 0x00100001 and write data 0x80001100; the SSC_CNTL write data (c | 0xC000) & 0xFFFF for c = 0x7FFF0000 | 0x1234 (gives 0xD234; Gate 2 N-2); the firmware-evidence rule of S7 on (w50_0, w50) = (0, 0) -> 0, (0, 0x138C0) -> 1, (5, 5) -> 0, (0x138C0, 0x138C0) -> 1, (0, 0xFFFFFFFF) -> 0 (pinned: an all-ones word after the notify is never evidence, Gate 2 C-18), and with id = 0xFFFFFFFF and w50 = 0x138C0 -> 0; TRBs No Op {0,0,0,0x00005C01}, Enable Slot {0,0,0,0x00002401 | st << 16} for st 0 and 3, Link {lo,hi,0,0x00001802}; ERST {lo,hi,64,0}; CRCR low |1; ERDP low |8; the decoders of HCSPARAMS1/2, HCCPARAMS1, the Supported Protocol dwords and the CCE fields on hand-made words | 0 failures |
| T-MBOX | test_usbp_mbox.c + run_usbp_mbox.sh (R0550's harness by inclusion: releases/R0550_Presented_Area/tests/host/common.sh build_driver, the scratch copy of am_fb_rpi4.c with mbox_call forwarded to am_test_mbox, :17-27; built with -DAM_USB_PROBE; aarch64 host, as R0550's) | am_fb_rpi4_probe_property posts exactly {0x0000001C, 0, tag, 4, req_word, value_in, 0} (seven words: mbox_begin's two, the tag's four, the end tag; size 28 bytes, am_fb_rpi4.c:356-368) for (0x00000001, 0, 0) (the firmware revision, Gate 2 N-2), (0x00010002, 0, 0), (0x00030058, 0, 0x00100000) and (0x00030058, 4, 0x00100000); it copies out words 1, 4 and 5 both when the fake firmware answers 0x80000000 and when it answers 0x80000001 or leaves the tag's bit 31 clear; it returns 0 and posts nothing when g_fb_mbox_closed is set (built with -DAM_CORES_FLIP) | 0 failures |
| T-SEQ | test_usbp_seq.c + fake_xhc.c (the seam of section 5 bound to a scripted fake: an RC register file with per-register write masks, a link that comes up after a scripted delay, a bus-1 config space, a VideoCore that answers or ignores each form, a VL805 whose w50 changes only after a recognised notify of a scripted form and whose memory space ABORTS the test (the fake's rd32 on XB fails the scenario) if read before a notify with evidence (Gate 2 C-3), and a NON-COHERENT DMA model: the fake controller reads only what usbp_hw_clean or usbp_hw_civac has pushed to its "DRAM" image and its writes become visible to the CPU only after usbp_hw_civac of the line) | the whole of section 6 runs to RESULT PASS on the nominal script, printing exactly section 7's lines in order (a golden transcript, generated once at Gate 3 and reviewed by hand against section 7, then pinned by sha256); and each branch: dma window refused; rc block readback differing (diff list, the run continues); endpoint; link never up (FAIL S3 after 1,100 ms of fake time); link up at 150 ms and at 900 ms (PASS, t_us printed); MDIO timeout (set=err, continues); id all-ones then present at 300 ms; id never present; link lost after the notify (down through the 100 ms); link bouncing during the 1 ms watch (link=bounced, continues); the notify's handler changing BASE_LIMIT (L9b diff, continues); tag unrecognised in A -> B sent at once; A recognised but w50 unchanged -> B (reason=no-evidence), w50 changes, alive; no evidence after B (FAIL S7 "no firmware evidence", no XB read; revision 5 (a): then LD rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000, where revision 4 had "no DISABLE"); evidence but the controller silent (FAIL S8 "controller silent" with DISABLE); w50 meeting the threshold BEFORE the notify, the controller alive (pre=1 on L8 and L9, the reader's E1 flag, RESULT PASS; Gate 2 C-8); XB + 0x00 reading 0xFFFFFFFF (caplen 0xFF: L11 cnr_us=notpolled, FAIL S8 "controller silent", no USBSTS read and no unaligned access - the fake fails any XB access that is not 4-byte aligned; Gate 2 C-9); CNR stuck after a valid caplen (FAIL S8, LD rs=skipped why=cnr, the Command register cleared; Gate 2 B-3; the one CNR-stuck scenario, merged, Gate 2 N-9); HCRST stuck (FAIL S10, LD rs=skipped why=hcrst, Command cleared; the one HCRST-stuck scenario, merged); CNR re-asserted by HCRST and stuck, HCRST itself cleared (FAIL S10 "reset", LD rs=skipped why=cnr from the present USBSTS read, no USBCMD read or write; Gate 2 C-16); the link lost after S8 (FAIL at the next bus-1 or step check, LD rs=skipped why=link with NO USBSTS or USBCMD read, cmd=link-lost; Gate 2 C-17); XB valid but the notify A's id and w50 read 0xFFFFFFFF (evidence=0, form B sent; Gate 2 C-18); USBSTS reading 0xFFFFFFFF during DISABLE (hch=unreadable, never PASS); the link down after the notify (L9 with id/cmd/w50/evidence = none, no bus-1 access; Gate 2 N-4); BAR 64-bit, 32-bit, type 1, size 128 MB, size >= 4 GB; caplen 0x10; pagesize without bit 0; spb 129; slots 0; DBOFF past the BAR; an xECP chain of 33 entries; HCH 0 before reset; Run stuck; Port Status Change Events before the CCE; an event ring wrap (the fake emits 70 events before the CCE); a torn event (two reads differ once); a DMA-structure readback differing (FAIL S11 "mem readback", no DCBAAP write, DISABLE); No Op timeout; No Op code 5; Enable Slot code 9; Stop timeout (INFO, RESULT PASS); isr_a = 1 at S11 (RESULT FAIL serror); isr_a = 1 at L0 (isr_base=1, RESULT PASS without the SError criterion); DISABLE after every FAIL from S8 on and at the end (the fake checks R/S = 0 and Command = 0 at the end of every scenario that reached S8; revision 5 (a): "R/S = 0 if S8 was reached, and Command = 0, at the end of every scenario that sent a notify, unless the link is down at the end"); and the round trip FAILS when any usbp_hw_clean of S11-S12 or usbp_hw_civac of S12 is removed (the non-coherent model's point: run as the mutants K1-K3) | every scenario's transcript equals its expected lines; the fake records as a violation, and the test fails on any: an Operational register written before CNR = 0 or while HCRST = 1; HCRST set while HCH = 0 (xHCI p.360, E18: "Software shall not set this bit to '1' when the HCHalted (HCH) bit ... is a '0'"); ERSTBA written while HCH = 0 (p.394: "For the Primary Interrupter: This field shall not be modified if HCHalted (HCH) = '0'"); a doorbell before Run; a read of XB before evidence; a bus-1 access without link (Gate 2 N-5). The fake samples a ring's memory AT THE DOORBELL write, so a clean made after the doorbell is not seen (K21). REVISION 5 (A1.9; every value from S1's capture C2 [OBS]): the fake starts with SW_INIT_1 = 0x00000003; records a VIOLATION "a root-complex access at 0x<off> with the bridge in reset" on any read or write of an offset other than 0x9210 while its SW_INIT_1 bit 1 is set, checked FIRST in the RC branches of rd32 and wr32 (before STATUS, MDIO and EXT_CFG), a read then returning 0 and setting the fake's ISR_EL1.A (a model of the association, not a fact); a VIOLATION on any write of SW_INIT_1 that sets bit 1 after the guard read; the Status half's bit 20 read-only 1 at RC + 0x04; the VL805's Command = 0x00000146 after a recognised notify; port 1 after Run = 0x400202E1 and one type 34 event for port 1 (code 1); a VIOLATION "BAR sized with memory decode on" on a write of 0xFFFFFFFF to the device's 0x10/0x14 while its Command bit 1 is set. Scenarios added: the handover with SW_INIT_1 = 0 (the same lines, L2's value 0); the bridge reset stuck (bit 1 ignores the clear: FAIL S1 "bridge reset", L3 hdbg=none ok=0, no violation, no DISABLE); an SError at the mailbox (pending by L1, RESULT FAIL step=S0 serror); an SError at the SW_INIT_1 read (pending by L2). Scenarios changed: "no evidence after B" (above); "link lost after the notify" (the link still down) ends "LD rs=skipped why=link hch=skipped cmd=link-lost" with no configuration access; the BAR scenarios "type 1" and "size 128 MB" / "size >= 4 GB" end "FAIL S8, LD rs=skipped why=caplen hch=skipped cmd=0x00000000/0x00100000" (they return before L11, usb_probe.c:961, :969, :974, so no cmd0 is printed; REV attempt 3 C-4); every scenario that reaches L11 shows cmd0=0x00000000/0x00100000 (the pre-sizing write and its readback, Status bit 20 modelled). The list of violations the test fails on gains both bridge-reset rules and the BAR-sizing rule. Every golden is regenerated, reviewed by hand against section 7, re-pinned (golden/SHA256SUMS) |
| T-MMU | test_usbp_mmu.c + extract_mmu_tables.sh (R0529's extraction method, releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh: mmu.c's text from its MAIR block (:20) through build_tables' closing brace (:126) extracted verbatim at build time, so no asm is compiled on the host), built twice, -DAM_USB_PROBE and without; the harness includes src/hal/rpi4/pcie_rpi4.h (and mmu.h) before the extracted text, as mmu.c does under the option (Gate 2 N-6) | section 3's two values; every other entry of g_level1 and g_level2_top equal between the two builds; g_level1[0] = normal_block(0); g_level1[64] = 0 (section 10.6) | 0 failures |
| T-READ | read_s1.py --selftest (section 8) | the reader's rows on T-SEQ's transcripts and the hand-made captures of section 8 | every expected row |
| T-ID | build_identity_r0567.sh (section 9) | the three default images cmp-identical; no probe symbol; the probe image builds | every row PASS (Gate 3 and Gate 4; not in verify: it builds images, as R0566's) |
| T-REF | check_usbp_refusals.sh | each of R0567-1..R0567-5 fires at configure time with its message (a scratch configure per refusal, no build), and the probe configuration configures | 6 of 6 |
| T-STRUCT | check_usbp_structure.sh | (a) every edited existing file's added lines are under #ifdef AM_USB_PROBE / if(AMINDS_USB_PROBE), none removed (diff against B); (b) the three new files name no MMIO32, uart0_, asm or mrs/msr outside usb_probe_hw.h (and the usbp_prop wrapper of 10.3); (c) no "msr daif", "daifclr", "daifset", no write to ISR_EL1 or any interrupt-unmasking msr, anywhere in the three files; the constants written to USBCMD and IMAN have INTE (bit 2) and IE (bit 1) clear; (d) no ldxr/stxr/ldaxr/stlxr/cas/ldadd/swp in the three files' objects (objdump of the probe image's symbols usbp_*, pcie_rpi4_*); (e) no memset/memcpy call in the three files' objects; (f) every address of the path is spelled once (Gate 2 C-4): each PCIE_RPI4_* constant of section 3 is #defined exactly once, in pcie_rpi4.h; the literals 0xFD500000, 0x9310, 0x600000000, 0xF8000000, 0x04000000, 0x100000000 and 0xC0000000 appear in no other file of the probe's - in usb_probe.c, usb_probe.h, pcie_rpi4.c and usb_probe_hw.h anywhere (usb_probe.h added, Gate 2 N-13), and in mmu.c and am_fb_rpi4.c ONLY INSIDE their #ifdef AM_USB_PROBE blocks (Gate 2 C-7: am_fb_rpi4.c:102 already spells 0xC0000000u as the VideoCore bus alias, ARM_TO_VC_BUS, outside the option, which is not an address of the path) - comment-blind, as check_display_window_spelling.sh (3b) reads; mmu.c's USBP_* are derived (section 3); (g) no call of am_fb_rpi4_query_firmware_revision in usb_probe.c (Gate 2 B-2) | every row PASS |
| T-FROZEN | the existing checks of section 10, run as verify runs them | as section 10 | every row PASS |


12. THE MUTANTS (releases/R0567_USB_Board_Probe/tests/host/mutate_usbp.sh; registered DISABLED TRUE and run by name, the
    R0562/R0564 pattern; each a scratch copy, each must make at least the named test fail; a mutant that passes is a
    FAIL)
-----------------------------------------------------------------------------------------------------------------------

| id | the mutation | killed by |
| K1 | usbp_hw_clean of the No Op TRB removed | T-SEQ (noop timeout under the non-coherent model) |
| K2 | usbp_hw_civac before the event reads removed | T-SEQ (the CCE never seen) |
| K3 | the S11 civac of the structures removed | T-SEQ (the controller reads stale DCBAA/ERST) |
| K4 | form B sent first | T-SEQ (nominal transcript differs), T-ENC |
| K5 | form B never sent | T-SEQ (unrecognised and no-evidence scenarios) |
| K5b | the evidence rule removed (XB read after form A whatever w50 says) | T-SEQ (the fake fails a read of XB before evidence) |
| K6 | the CNR poll removed (S8) | T-SEQ (fake records an Operational write before CNR = 0) |
| K7 | ERDP written after every poll pass | T-SEQ (fake records two equal ERDP writes) |
| K8 | CCS not toggled at the wrap | T-SEQ (wrap scenario) |
| K9a | usb_probe_run called after marker 5 | check_flip_mbox.sh M9 |
| K9b | a second caller of am_fb_rpi4_probe_property, planted as a NEW function zz_probe_caller in main.c (a name not in P2_CALLERS) | M2, M9 (b) (Gate 2 N-1: the call site named, since a call inside an existing caller would not move M2) |
| K9c | am_fb_rpi4_probe_property outside #ifdef AM_USB_PROBE | M9, T-ID (a probe symbol in a default ELF) |
| K9d | a run-phase function (ks_on_status) calls usbp_prop | M9 (e) (Gate 2 B-2's mutant; M3 cannot, usbp_prop being in BOOT; M9 (b) does not cover it, Gate 2 C-21) |
| K9e | usb_probe_run (a name not in P2_CALLERS) calls am_fb_rpi4_query_firmware_revision | M2, T-STRUCT (g) (Gate 2 N-1: the site named; inside usbp_prop only T-STRUCT (g) would kill it) |
| K10 | device_block -> normal_block for entry 490 | T-MMU |
| K11 | entry 24 written as 64 | T-MMU, the _Static_assert |
| K12 | the link poll's bound removed (unbounded) | T-SEQ (a per-test time limit in ctest, 60 s, ends it as a fail) |
| K13 | the bus-1 link check removed | T-SEQ (the fake aborts on a bus-1 access without link: the scenario "link lost after the notify") |
| K14 | BAR size not refused above 64 MB | T-SEQ (128 MB scenario) |
| K15 | USBCMD written with INTE set at Run | T-STRUCT (c), T-SEQ (fake records INTE) |
| K16 | a memset in usbp's zeroing | T-STRUCT (e), check_audio_lazy_structure.sh (d) |
| K17 | the reader judging a RESULT FAIL capture as S1 PASS | T-READ |
| K18 | the reader ignoring a WARNING flip-mbox | T-READ |
| K19 | the probe option's refusal R0567-3 removed | T-REF |
| K20 | R0567's declared mmu.c patch one line short | R8 and B12 (the view cannot be made) |
| K21 | the No Op TRB cleaned AFTER the doorbell write | T-SEQ (the fake samples at the doorbell: noop timeout; Gate 2 N-5) |
| K22 | DISABLE skipped on FAIL | T-SEQ (the end-of-scenario check: R/S and Command) |
| K23 | the S11 readback skipped | T-SEQ (the readback-differs scenario reaches DCBAAP) |
| K24 | the post-notify RC re-read removed | T-SEQ (the BASE_LIMIT scenario's L9b missing; G1 of the reader) |
| K25 | the inbound window back to 1 GiB (RC_BAR2_LO 0x0F, SCB0 15) | T-ENC |
| K26 | DISABLE's MMIO half without its guard (USBCMD written with CNR stuck or HCRST set) | T-SEQ (the fake's CNR/HCRST violation; Gate 2 B-3) |
| K27 | S8's validity test after the CNR poll instead of before it | T-SEQ (the all-ones scenario: the fake fails the unaligned XB access; Gate 2 C-9) |
| K28 | an all-ones USBSTS counted as HCH = 1 in DISABLE | T-SEQ (hch must read unreadable), T-READ (LD not PASS) |
| K29 | S0 as revision 4 (REVISION, STATUS, SW_INIT_1, HARD_DEBUG, MISC_CTRL, RC+0x00/08/0C before S1) | T-SEQ (the bridge-reset violation, nominal) |
| K30 | S1r placed before S1's release write | T-SEQ (the violation) |
| K31 | S1's release-readback guard removed | T-SEQ (the stuck scenario: HARD_DEBUG touched in reset) |
| K32 | S5's Command-half mask removed | T-SEQ (the nominal golden: diff=cmd) |
| K33 | the "S1 rd id" marker removed | T-SEQ (golden), T-READ (G1) |
| K34 | the reader's H15 rule restored to "CCS 1 and speed 3" | T-READ (H15 REFUTED on the nominal transcript) |
| K35 | DISABLE skipped on a FAIL after the notify and before S8 | T-SEQ (the end rule: Command 0x146 left; "no evidence after B") |
| K36 | S3's release written rmw(SW_INIT_1, 0x3, 0x2) (bit 1 set again) | T-SEQ (the rule's second half) |
| K37 | only the STATUS read moved before S1's release | T-SEQ (the violation; the check precedes the STATUS special case) |
| K38 | S8's pre-sizing Command write skipped | T-SEQ ("BAR sized with memory decode on", nominal: the handler's 0x146) |


13. ACCEPTANCE (final; the Release Document carries the same list)
------------------------------------------------------------------

AT-1 ADR-0089 RATIFIED after a blind Gate 2, before any code (D4's (a) or his change of it).
AT-1b ADR-0089 Amendment A1 RATIFIED after a blind Gate 2, before any code of the corrective (REV N-5).
AT-2 With AMINDS_USB_PROBE=OFF, the F, H and bootstrap images are cmp-identical to B's (kernel8.img and ELF); B is
     main with R0569 merged (d8918716 or later); F's kernel8.img equals kernel8-r0569-shipped.img (sha256
     daf1645b...) built by R0569's recipe (name r0569-f) (A1.12); the F
     image reads SAME STRUCTURE in check_cck_structure.sh against its base 8d83b210 (10.5b); and no
     default ELF holds a probe symbol (T-ID).
AT-3 The probe image builds; R0567-1..R0567-5 each fire with their message (T-REF); tools/check_rpi4_boot_image.sh and
     the two worker scans pass on the probe ELF.
AT-4 T-ENC and T-MBOX pass.
AT-5 T-SEQ passes: every scenario prints its designed lines and stops or continues as designed; no protocol violation
     recorded by the fake.
AT-6 T-MMU passes: the tables differ from the option-off build in exactly the two descriptors of section 3, with the
     values of section 3; R-SMP-MAPCOUPLE's entries unchanged.
AT-7 The structural and frozen checks: T-STRUCT; section 10's amended checks (the twelfth layer, CD1, check_flip_mbox.sh
     M1/M2/M3/M9 with its selftest) and the still-holding ones; every mutant of section 12 killed; T-READ.
AT-8 The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit (the R0566 freeze form).
AT-9 S1b (his): read_s1.py on r0567_s1b_usbprobe.log, given his report (--desktop, --pointer), prints "S1 VERDICT
     PASS" (as revision 4 lists - RESULT PASS: link up, the VL805 present, firmware evidence, the controller alive,
     No Op and Enable Slot completed with Success and the right slot and pointer, the structures read back, DISABLE
     done; isr_a = 0 after L0, or the SError criterion UNREADABLE when L0 read 1; no FATAL; no WARNING flip-mbox; the
     machine ran after the probe - and L2 and L3r printed); and his words: Workbench 1.3 at the desktop, the pointer
     moving with the mouse. An INVALID verdict is repeated once and is not a reading. Every hypothesis row recorded
     CONFIRMED, REFUTED or NOT-REACHED. S1 (2026-11-23, r0567_s1_p2_usbprobe.log) read FAIL (docs/gate4/
     s1_record.txt); that reading stands as S1's record. A FAIL at S1b is the probe's answer: it is recorded and
     goes back to him (Roadmap v2.3 §9B, Contingency).
     (Revision 4's AT-9, S1 on r0567_s1_usbprobe.log, "a corrective release follows", is the text S1 ran; by his D3 a
     the corrective is R0567 itself, returned to Gate 1.)


14. GATE 3'S ORDER OF WORK (on main after R0566's merge; Opus)
--------------------------------------------------------------

For the corrective (revision 5, A1; R0567's Gate 3 after its reopened Gate 1):
1. Merge main (d8918716 or later, R0569 frozen) into the corrective's branch; re-read every anchor; 2. tests first:
the fake's model (11, T-SEQ's revision-5 text), the new scenarios and mutants, the reader, each failing on
8b2642d9's units or declared a guard; 3. the units: usb_probe.c's S0, S1r, L1-L4, DISABLE's scope under (a) (S0 at
usb_probe.c:797-808, S1's line :810-817, S2's line :825-832, S5's diff :875 and :883, usbp_fail's DISABLE
condition, the "notify sent" flag between the marker :667 and usbp_prop :669, S8's pre-sizing write after the
marker :950 and before the BAR reads :951, L11's print :1012-1018), pcie_rpi4.c's reset (:176-188: the guard between
the release rmw and HARD_DEBUG), pcie_rpi4.h's citation at PCIE_RPI4_CMD_HALF (:100), usb_probe_hw.h's
usbp_hw_now_sync; 4. build_identity_r0567.sh amended where it lives (B9 of the delta); the declared patches re-cut
only if a declared file changes (none expected); 5. T-ID, the probe image, its scans, every mutant, the full verify
on a clean clone; 6. the S1b image (R0567 alone on that main) into /home/francesco/aminds-target-images/
kernel8-r0567-s1b-usbprobe/ (its config.txt with kernel= set, SHA256SUMS), the sheet of the sitting plan's S1b part
given the image's sha256 and its banner name r0567-s1b-usbprobe, and STOP: the sitting is his.

Revision 4's order (the first Gate 3), kept as it was:

1. Re-read every cited line at the new base; record shifts.
2. Tests first: T-ENC, T-MMU (fails on the base: no descriptors), T-SEQ with the fake and its golden transcript,
   T-READ, T-REF, T-STRUCT; each must fail or not build on the base, or be declared a guard.
3. The units (pcie_rpi4, usb_probe, usb_probe_hw.h), am_fb_rpi4_probe_property, the mmu.c and main.c hunks, CMake.
4. The frozen checks (section 10), the declared patches and their pins; the syntax check.
5. The identity (T-ID), the probe image, its scans; the mutants; the full verify on a clean clone.
6. The S1 image into /home/francesco/aminds-target-images/kernel8-r0567-s1-usbprobe/ (its own config.txt with
   kernel= set, SHA256SUMS), the sitting plan finalised with the image's sha256, and STOP: the sitting is his.


15. OPEN ITEMS
--------------

- None for him (docs/gate1/ratifica.md: "DA DECIDERE: niente" beyond the ratification and D4's confirmation).
- Revision 5: his questions D-B1, D1, D2, D3 (docs/gate4/domande.txt), answered 2026-11-23 (docs/gate4/risposte.txt);
  nothing in A1 depends on D2.
- Gate 2 attempt 1 judged sound (N-10): the twelfth layer (10.1), the placement of usbp_prop, the 128-page reserve,
  the two-read event rule, R-MMU-LOWPERI. For the re-review: the four choices the session made under his instruction
  at revision 2 (ADR-0089 status: B-1's 4 GiB, C-3's evidence rule, C-1's DISABLE and readback, B-2/N-7's usbp_prop).
- A correction made here to the brief: check_smp_barrier.sh B12 also compares mmu.c (and mmu.h) with the base
  (:971-998); the twelfth layer serves it as it serves R8. Gate 0's sweep X6 named R8 and R26 only.


16. REVISION LOG
----------------

- Revision 5 (2026-11-23, after sitting S1 FAILED; ADR-0089 Amendment A1, RATIFIED the same day): the delta
  specs/usb_probe_rev5_delta.txt (draft 4, after the blind Gate 2 attempts 1-3 on its drafts, docs/gate4/
  a1_blind_review_1.md .. _3.md, a1_response_1.txt .. _3.txt) applied, items A0-A34 and A36-A37 (option (a), his D-B1
  "a: spegni sempre (Recommended)"); A35 (option (b)'s) not applied; B8's seam addition in 5.1.
- Revision 4 (2026-11-23, after Gate 2 attempt 3, BLOCKED on the wording defect B-5): B-5 S8's alignment sentence
  ("may", IMPLEMENTATION DEFINED, which case unstated); C-16/C-17 DISABLE's guard reads USBSTS now and evaluates in
  order, two T-SEQ scenarios; C-18 all-ones id or w50 after the notify is not evidence, T-ENC pinned, a T-SEQ scenario;
  C-20 the reader's H9b rule (and L9's text); C-21 K9d's killer M9 (e) named in three places; N-9 the duplicated
  T-SEQ scenarios merged; N-10 M9 (e) over *.h; N-11 the reader's H9a INFO rule; N-13 usb_probe.h in T-STRUCT (f).
  No design change. Dispositions: docs/gate2/response_3.md.
- Revision 3 (2026-11-23, after Gate 2 attempt 2, BLOCKED on B-3 and B-4): B-3 DISABLE's two guarded halves (6.2),
  LD's skipped/unreadable forms, T-SEQ's stuck-CNR/HCRST and all-ones cases, K26, K28; B-4 H9 split into H9a/H9b
  (S7, L8, L9, the reader); C-7 T-STRUCT (f) scoped; C-8 pre=1 on L8/L9, the reader's E1, a T-SEQ case, the softened
  wording in S7; C-9 S8's validity before the CNR poll, cnr_us=notpolled, K27; C-10 M9 scoped and its chain closed (e);
  C-11 the malformed capture is INVALID; C-12 one order (L9 then L9b; L17 then L17r); C-14 AT-2 in the Release
  Document; N-1 K9b/K9e sites; N-2 T-MBOX's firmware case; N-3 CFG1 0x04 after the notify; N-4 the none forms; N-6
  :5076; N-8 S2's order cited; §10.5b's two refinements. Dispositions: docs/gate2/response_2.md.
- Revision 2 (2026-11-23, after Gate 2 attempt 1, BLOCKED): B-1 (S2's MISC_CTRL 0x88003480 and RC_BAR2_LO 0x11, T-ENC,
  K25); B-2 (5.1, 5.2, S0, 10.3 M2/M3/M9, K9d, K9e, T-STRUCT (g)); C-1 (6.2 DISABLE, S8, S11 READBACK, S13, LD, L17r,
  K22, K23; the sitting plan's ADF copy); C-2 (S7's LINK WATCH and RC POST, L9, L9b, K24); C-3 (S7's evidence rule, S8's
  retry removed, L10, the fake's XB rule, K5b; the sitting plan's accepted cost); C-4 (section 3's one definition, 6.2,
  T-STRUCT (f)); C-5 (L13 INFO, L16 and L18 verdicts); C-6 (section 8's INVALID, the L0 SError rule, L24's isr_base,
  the sitting plan's table); N-1 (S1); N-2, N-3 (S4); N-5 (T-SEQ's rules, K21); N-6 (T-MMU); N-7 (one name, usbp_prop);
  N-8 (10.5); N-9 (H17 INFO; G1's state machine). Dispositions: docs/gate2/response_1.md.
- Revision 1 (2026-11-23, Gate 1).
