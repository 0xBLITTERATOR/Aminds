# CPU Architecture Milestone — Persistent State

This file is the resumption point for autonomous work on the "CPU
Architecture" milestone (Aminds Strategic Roadmap v1.3, Sec 7-9), per
Francesco's standing COMPREHENSIVE AUTONOMY grant. On any restart or
new session, read this file together with the Manifest, Roadmap, ADRs,
and the frozen release history, then resume from "Next Atomic Action"
below without asking for confirmation (the sole named exception being
an actual bare-metal Raspberry Pi 4 target-validation step).

Do not stop to report between individual releases. Only stop when the
entire CPU Architecture milestone reaches 100% completion (final
release past Gate 5), or when an actual bare-metal validation step is
reached, or on a genuinely insurmountable blocker.

---

## MILESTONE MARKER: MOVE's own addressing-mode surface is 100%
complete (R0025-R0058); ADD's own plain Address Register Indirect,
Postincrement, Predecrement, AND Displacement mechanisms are ALL 100%
complete at `.L` size, both directions (R0059-R0070) — FOUR of ADD's
own ten mechanisms now fully closed at `.L` size

---

## Active Release

**R0071** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0070_CPU_Add_Displacement_Write**
(2026-08-13, commits `78a164c` feature + `4fd5dc3` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0070)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5027 total checks (1101 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0070) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (67 consecutive Releases,
R0006 through R0070).

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004.
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone.
- **The historical Amiga Chip RAM / full memory map** — interim
  1024-byte flat backing store. Belongs to a future Memory System
  milestone.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005).
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available.

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface — IN PROGRESS:**
- Plain Address Register Indirect: COMPLETE all sizes both directions
  (R0059-R0062).
- Postincrement: COMPLETE all sizes both directions (R0063-R0065).
- Predecrement: COMPLETE all sizes both directions (R0066-R0068).
- Displacement: COMPLETE at `.L` size, both directions (R0069-R0070).
  Byte/word waves NOT YET IMPLEMENTED — next candidate (R0071+).
- Remaining, in the same order MOVE itself established each
  mechanism: indexed; absolute short/long; PC-relative displacement/
  indexed (read-only, per real hardware); immediate (read-only,
  `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete. SUB/AND/OR's own
eventual write directions are flagged as LIKELY also read-modify-
write (by analogy with ADD's own finding), but this must be verified
fresh per mnemonic against Musashi's own C decode logic when reached
— never assumed from ADD's own finding alone.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at plain indirect,
  postincrement, predecrement (all sizes), and displacement (`.L`,
  R0070).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every addressing mode reached so far.
- **THE A7 BYTE-SIZE EXCEPTIONS TRANSFER TO ADD** (postincrement:
  R0065; predecrement: R0068): confirmed in both directions and both
  privilege modes for both auto-modify mechanisms - established as a
  property of the A7 register itself, not any mnemonic. Displacement
  has NO auto-modify side effect, so neither exception applies there
  (confirmed explicitly at R0069/R0070).
- **Extension-word shape** (established R0069, re-confirmed R0070):
  a mechanism with an extension word fetches it FIRST (at `pc+2`), and
  on EITHER/ANY subsequent fallible operation failing, `cpu` is left
  completely unmodified and `pc` is NOT advanced. `pc` advances by 4
  (not 2) only on full success. R0070 extended this to THREE fallible
  operations (extension word, destination read, destination write) -
  the first ADD handler with three. This pattern now governs every
  future ADD Release involving an extension word (indexed, absolute
  short/long).
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) = `0x10`, postincrement (mode 3) = `0x18`,
  predecrement (mode 4) = `0x20`, displacement (mode 5) = `0x28`. This
  `+0x18`-from-plain-indirect step is now confirmed at both directions
  (`ADD_L_DI_DN_MATCH=0xD0A8`, `ADD_L_DN_DI_MATCH=0xD1A8`). Indexed
  (mode 6) is expected to contribute `0x30` — to be confirmed fresh,
  not assumed, when reached; indexed also has its OWN extension-word
  sub-format (brief vs full, per MOVE's own R0041 finding) that must
  be re-derived, not assumed identical to displacement's simple
  16-bit field.

## Next Atomic Action

Open Gate 0 for **R0071**: research and plan `ADD.B/W (d16,An),Dn` and
`ADD.B/W Dn,(d16,An)` — the byte/word displacement waves, mirroring
MOVE's own R0039->R0040 pattern (like R0061/R0065/R0068 did for the
prior mechanisms).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive byte/word MATCH values by opmode substitution
   from R0069's own `.L` read match (`0xD0A8`) and R0070's own `.L`
   write match (`0xD1A8`), the same way R0061/R0065/R0068 derived
   byte/word from their own `.L` matches. Confirm against the cached
   Musashi opcode-table source before committing to code.
2. **No A7 exception**: re-confirm (trivially, since Displacement has
   no auto-modify at all) that neither byte-size exception applies
   here, for completeness of the record even though the answer is
   expected "not applicable."
3. **Read-modify-write shape for the write direction**: re-confirm
   that `ADD.B/W Dn,(d16,An)` follows R0070's own three-fallible-
   operation shape at narrow width.
4. **CCR**: identical narrow-width formula already proven, re-
   confirmed via boundary matrices at the new addressing mode.
5. **Non-collision**: against R0069's/R0070's own `.L` displacement
   rows, other byte/word rows at other mechanisms, and MOVE's own
   byte/word displacement rows (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0071 closes ADD's own Displacement matrix at all three sizes,
both directions, continue with indexed (the next genuinely new
mechanism, with its own brief-extension-word sub-format per MOVE's own
R0041 finding), absolute short/long, PC-relative (read-only), immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0070 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0071 freezes, before opening R0072.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
