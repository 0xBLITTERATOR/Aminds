R0567 - NATIVE USB INPUT, P2: THE BOARD PROBE (PCIe, the VL805's firmware, the xHCI)
=====================================================================================

Status (2026-11-23): DRAFT. Gate 0 DONE (docs/gate0_research.md and docs/gate0/);
one question for Francesco (D1, docs/gate0/domande.md). Branch r0567-gate0 from
origin/main 3e8e0856. No src/ change; nothing built; nothing on the board.

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P2 of six
(Roadmap v2.3 §9B). Release numbers are one sequence across Native USB Input and
SIMD Paths; R0566 is P1.

Model. Decided once at Gate 0 (rule 10): Opus at Gates 2, 3 and 4 (his Q10 a; rule
13), Gate 2 blind through gate-architecture-review; Sonnet at Gates 0, 1 and 5.
Gate 0 ran on Opus 5.5, the session in force: a recorded deviation (rule 14;
CLAUDE.md, "Model changes are never a reason to stop").

WHAT OPENS IT
- Roadmap v2.3 §9B, P2's row (quoted in docs/gate0_research.md §0), approved by
  him 2026-11-22 ("a: approvo (Recommended)"; N1-N7 "a: tutte raccomandate
  (Recommended)").
- R0566 (P1) FROZEN 2026-11-23 on r0566-gate0 (4e878305): ADR-0088 (the source
  ruling) and ADR-0034 A2 RATIFIED 2026-11-22; A2.4 names P2's two companion texts
  (ADR-0084 D3.5, the notify; the memory map, "a new ADR or an amendment, is P2's
  Gate 0's").
- His instruction, verbatim: "ok avvia automaticamente e non chiedermi conferma".
  Ratifications of new ADR text and the board sitting remain his.

SCOPE
1. ADR-0089 (new; Gate 1 writes it, Gate 2 reviews it blind, he ratifies it before
   any code): the PCIe path, the probe's memory map and the controller's memory;
   its Amends rows: ADR-0084 D3.5 (amended: the notify, an init-time caller on
   core 0 before the handover), ADR-0074 D4.5 (annotated: R-SMP-MAPCOUPLE's
   re-check), ADR-0034 A2.4 (annotated), ADR-0088 S3 (annotated: the mailbox wiki
   pinned). Outline: docs/gate0_research.md §4.
2. The probe, behind AMINDS_USB_PROBE (OFF by default; default images byte-identical):
   - mmu.c: two Device descriptors in the probe image (the 2 MiB block holding the
     root complex's registers at 0xFD50_0000; the 1 GiB block at 0x6_0000_0000
     holding the outbound window); the DMA memory per his D1 ((a) recommended:
     cacheable, maintained);
   - pcie_rpi4 (new HAL unit): the root complex read before it is touched, reset,
     its windows, PERST# and link-up, the bridge, configuration access to bus 1;
   - the notify through am_fb_rpi4.c's one transport (one new probe-only call),
     form A (request word 0) then B (4) only if needed, the tag's "recognised" bit;
   - usb_probe (new HAL unit, research): the VL805's identity and firmware word
     before and after the notify, BAR0, the xHCI's capability, operational, port
     and extended-capability registers, a controller reset, one command round trip
     (No Op, then Enable Slot) through rings in the new memory, read by polling,
     the ports after Run, the stop;
   - on core 0, at initialisation (kernel_main after the secondary release, before
     the machine's first stage); core 3 untouched (P3's);
   - every result printed to the UART, flushed before each risky access; ISR_EL1.A
     read at checkpoints, nothing unmasked.
   Design: docs/gate0/probe_design.md.
3. Host proofs (Gate 3/4): the default images byte-identical (F, H, bootstrap), the
   refusals, the register and TRB encoders, the sequence against a scripted fake
   controller (every failure branch), the tables with the option on/off, the
   structural checks (probe_design.md §7), with tests/check_smp_release.sh R8 and
   tests/check_flip_mbox.sh M1/M2 amended where they live.
4. Sitting S1: one boot of the probe image (docs/gate0/sitting_plan.md).

OUT OF SCOPE
- Core 3's worker, the hub, the TT, any device enumeration (P3); the virtual wire,
  HID, the LED (P4, P5); the default switch (P6).
- Interrupts: USBCMD.INTE = 0, IMAN.IE = 0, no GIC, nothing unmasked (G-GIC stays
  trigger-only; R-SMP-ASYNC does not fire).
- Re-initialising the VL805 at runtime (R-USB-REINIT). The SoC's own xHCI on USB-C
  (R-USB-INTXHCI).
- src/machine/, include/aminds/, reference/, the Oracle; moving MMU_DEVICE_BASE
  (R-MMU-LOWPERI records the pre-existing fact instead).

DEPENDENCIES (docs/gate0_research.md §3)
- Singleton (new architecture). Builds on main + R0566 frozen; Gate 3 starts after
  R0566's merge (rule 4). Declared regions listed; overlaps with R0566 (the syntax
  check, root CMakeLists.txt, the state file, CLAUDE.md) resolved by serial
  integration; with R0561 (held) disjoint in every source region, the root
  CMakeLists.txt's append-only insertion points and CLAUDE.md's status line aside.

GATES
| Gate | state | model | record |
| 0 research | DONE 2026-11-23 | Opus 5.5 (rule-14 deviation) | docs/gate0_research.md, docs/gate0/ |
| 1 specification | next, after his D1 | Sonnet (Opus if it cannot be arranged: a deviation) | ADR-0089 draft, specs/usb_probe.txt, his Italian sheet |
| 2 blind review, ratification | - | Opus (gate-architecture-review) | - |
| 3 tests and implementation | after ratification and R0566's merge | Opus | - |
| 4 acceptance (host + S1) | - | Opus; the sitting is his | - |
| 5 freeze | - | Sonnet | - |

ACCEPTANCE (to be fixed at Gate 1; draft)
- AT-1 ADR-0089 RATIFIED after a blind Gate 2, before any code.
- AT-2 with AMINDS_USB_PROBE=OFF, the F, H and bootstrap images are cmp-identical
  to the base (kernel8.img and ELF).
- AT-3 the probe image builds; every refusal fires with its message.
- AT-4 the encoders' host test (values derived in the spec) passes.
- AT-5 the sequence against the scripted fake controller: every branch prints its
  designed line and stops or continues as designed.
- AT-6 the tables with the option on and off differ in exactly two descriptors;
  R-SMP-MAPCOUPLE's coupled entries unchanged.
- AT-7 structural checks (check_smp_release.sh with its declared hunk,
  check_flip_mbox.sh amended, the worker scans on the probe image, no probe symbol
  in a default image).
- AT-8 the full verify, VERIFY_EXIT=0.
- AT-9 S1 (his): "[USBP] RESULT PASS" (link up, the VL805 present, the controller
  alive, No Op and Enable Slot completed with Success), isr_a=0 throughout, and
  Workbench 1.3 at the desktop with the pointer moving. Every hypothesis line
  recorded as confirmed or refuted (probe_design.md §5).
  A FAIL at S1 is not a failed release document: it is the probe's answer; the
  release records it and a corrective release follows (Roadmap §9B, Contingency).

ROLLBACK
Revert R0567's merge. The default images are unchanged by construction (AT-2).

REGISTER
- R-SMP-MAPCOUPLE (SIMD Paths'): FIRES (P2 edits mmu.c); re-checked, nothing it
  protects moves under D1 (a); stays open for the next mmu.c edit.
- R-MMU-LOWPERI (new): 0xFC00_0000..0xFDFF_FFFF, main peripherals in Low Peripheral
  mode (BCM2711 §1.2.2), is mapped Normal cacheable in every image (mmu.c, R0374;
  MMU_DEVICE_BASE 0xFE000000); no driver uses it today; P2 maps only the PCIe
  block's 2 MiB Device in the probe image. Owner: P6 (the switch) or the first
  release that uses another peripheral below 0xFE000000. Trigger: that release's
  Gate 0.
- ADR-0088's rows "HCIVERSION = 0x100 on the board's VL805" and "the PCI header
  layout on the board": owned by S1 (L7, L8, L11).
- ADR-0088's row "the mailbox wiki's pin": DISCHARGED at this Gate 0 (73641bb3,
  blob 5b80b6a8, sha256 1197d7f5..., equal to R0440's copy).
- R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET: unchanged.

NEXT
1. His answer to D1.
2. When R0566 is merged: NATIVE_USB_INPUT_MILESTONE_STATE.md's P2 row becomes
   "R0567, Gate 0 done" (not edited on this branch: the row is adjacent to R0566's
   edited P1 row and would conflict), and CLAUDE.md item 1 likewise.
3. Gate 1: ADR-0089 in full, specs/usb_probe.txt (the sequence of probe_design.md
   §3 register by register, the encoders' expected values, the fake controller's
   script, AT-1..AT-9), his Italian sheet.
