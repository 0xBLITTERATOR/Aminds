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
complete (R0025-R0058); ADD's own FIRST FOUR addressing-mode
mechanisms (plain Address Register Indirect, Postincrement,
Predecrement, Displacement) are ALL 100% complete at every size they
support, both directions (R0059-R0071) — FOUR of ADD's own ten
mechanisms now fully closed

---

## Active Release

**R0072** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0071_CPU_Add_Displacement_Byte_Word**
(2026-08-13, commits `9089517` feature + `4eafcca` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0071)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5190 total checks (1264 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0071) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (69 consecutive Releases,
R0006 through R0071).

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
- Displacement: COMPLETE all sizes both directions (R0069-R0071).
- Remaining, in the same order MOVE itself established each
  mechanism: indexed (NEXT — expected to introduce its own
  brief-extension-word sub-format, a genuinely different shape from
  Displacement's own simple 16-bit field); absolute short/long;
  PC-relative displacement/indexed (read-only, per real hardware);
  immediate (read-only, `<ea>,Dn` form only).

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
  direction is always `<ea> = <ea> + Dn`, confirmed at all four
  mechanisms completed so far, every size each supports.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every addressing mode reached so far that has auto-modify.
- **THE A7 BYTE-SIZE EXCEPTIONS TRANSFER TO ADD, BUT ONLY WHERE
  AUTO-MODIFY EXISTS**: postincrement (R0065) and predecrement (R0068)
  both confirmed the exception transfers, in both directions and both
  privilege modes. Displacement (R0069-R0071) confirmed NEITHER
  exception applies, since it has no auto-modify side effect at all -
  this is not a contradiction but a confirmation that the exception is
  tied to the auto-modify arithmetic itself, not to A7 usage in
  general (A7-as-base with no modification, as in Displacement, is
  always exception-free).
- **Extension-word shape** (established R0069, re-confirmed R0070/
  R0071): a mechanism with an extension word fetches it FIRST (at
  `pc+2`), and on ANY subsequent fallible operation failing, `cpu` is
  left completely unmodified and `pc` is NOT advanced. `pc` advances
  by 4 (not 2) only on full success. R0070 extended this to THREE
  fallible operations for the write direction. This pattern now
  governs indexed's own upcoming Release too, though indexed's own
  extension word has a DIFFERENT internal format (brief: index
  register type/number/size + 8-bit displacement, per MOVE's own R0041
  finding) that must be re-derived, not assumed identical to
  Displacement's simple 16-bit field.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) = `0x10`, postincrement (mode 3) = `0x18`,
  predecrement (mode 4) = `0x20`, displacement (mode 5) = `0x28`.
  Indexed (mode 6) is expected to contribute `0x30` — to be confirmed
  fresh, not assumed, when reached.

## Next Atomic Action

Open Gate 0 for **R0072**: research and plan `ADD.L (d8,An,Xn),Dn` —
the FIFTH ADD addressing-mode mechanism, Indexed, mirroring MOVE's own
R0041 establishment pattern.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH` from R0059's
   own plain-indirect `.L` read match (`0xD090`) by the ea-mode
   substitution `010`→`110` (indexed) - expected `+0x20` step giving
   `0xD0B0` - confirm against the cached Musashi opcode-table source
   before committing to code.
2. **THE BRIEF EXTENSION WORD FORMAT**: reuse MOVE's own R0041 finding
   verbatim - the extension word is NOT a simple signed displacement
   like Displacement's own. It packs: bit 15 = index register type
   (0=Dn, 1=An), bits 14-12 = index register number, bit 11 = index
   size (0=sign-extended word, 1=full long), bits 7-0 = an 8-bit
   signed displacement. The effective address is `An + Xn(sign-
   extended or full, per bit 11) + sign-extend(8-bit displacement)`.
   Re-verify this bit layout fresh against the cached Musashi source
   rather than assuming MOVE's own R0041 citation covers ADD without
   re-checking.
3. **Effective address computation**: reuse MOVE's own R0041 formula
   unchanged - decode the index register selection/size from the
   extension word (read at pc+2), combine with the 8-bit displacement
   and the base address register, following R0041's own three-term-sum
   approach exactly.
4. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed via a four-quadrant matrix.
5. **No A7 exception on the BASE register** (no auto-modify), but the
   INDEX register can independently be A7 too - re-confirm MOVE's own
   R0041 finding on how A7-as-index resolves (usp/ssp aliasing) for
   ADD fresh.
6. **Non-collision**: against ADD's own plain-indirect/postincrement/
   predecrement/displacement/Dn,Dn rows (different ea-mode) and ADDA
   (different opmode).
7. **New ADR needed?** Reason fresh - expected "no," but the genuinely
   different extension-word sub-format is worth explicit
   consideration since it's structurally distinct from Displacement's
   own simple 16-bit field.

After R0072 (`.L` read) and its own write-direction mirror close ADD's
own Indexed mechanism at `.L` size, continue with the byte/word waves,
then absolute short/long, PC-relative (read-only), immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0071 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0072 freezes, before opening R0073.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
