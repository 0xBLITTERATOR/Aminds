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
Postincrement, AND Predecrement mechanisms are ALL 100% complete, all
three sizes, both directions (R0059-R0068); ADD's own Displacement
mechanism is ESTABLISHED at `.L` size, read direction only (R0069) —
the first ADD mechanism to require an extension word

---

## Active Release

**R0070** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0069_CPU_Add_Displacement**
(2026-08-13, commits `435efe5` feature + `392a52b` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0069)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4973 total checks (1047 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0069) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (66 consecutive Releases,
R0006 through R0069).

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
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE at all three sizes, both directions
  (R0063-R0065).
- Predecrement: COMPLETE at all three sizes, both directions
  (R0066-R0068).
- Displacement: ESTABLISHED at `.L` size, read direction only
  (R0069). Write direction and byte/word waves NOT YET IMPLEMENTED —
  next candidate (R0070+). This is the FIRST ADD mechanism with an
  extension word (pc += 4, two fallible Memory reads).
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
  direction is always `<ea> = <ea> + Dn`, confirmed at every mechanism
  and size reached so far except Displacement's own write direction
  (R0070, not yet done — expected but not assumed to follow the same
  pattern).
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
  property of the A7 register itself, not any mnemonic.
- **Ordering convention** (for auto-modify mechanisms): the address
  register is only ever modified AFTER the relevant Memory
  operation(s) succeed. Established at MOVE R0029-R0035, re-confirmed
  at every ADD auto-modify Release from R0059 through R0068.
- **Extension-word shape, established for the FIRST time at R0069**:
  a mechanism with an extension word fetches it FIRST (at `pc+2`),
  and on EITHER that read OR the subsequent effective-address read
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. `pc` advances by 4 (not 2) only on full success. This
  pattern, reused unchanged from MOVE's own R0037/R0038, now governs
  every future ADD Release involving an extension word (displacement's
  own write direction, indexed, absolute short/long).
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) = `0x10`, postincrement (mode 3) = `0x18`,
  predecrement (mode 4) = `0x20`, displacement (mode 5) = `0x28`
  (confirmed at R0069: `ADD_L_DI_DN_MATCH = 0xD0A8` from `0xD090` +
  `0x18`). Indexed (mode 6) is expected to contribute `0x30` — a
  `+0x20` step from plain indirect — to be confirmed fresh, not
  assumed, when reached.

## Next Atomic Action

Open Gate 0 for **R0070**: research and plan `ADD.L Dn,(d16,An)` — the
write-direction mirror of R0069, mirroring MOVE's own R0037->R0038
pattern IN STRUCTURE ONLY (like R0059->R0060, R0063->R0064, and
R0066->R0067, this is expected to be a read-modify-write, not a plain
write - re-confirm, don't assume, exactly as each prior write-direction
Release did).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive `AM_CPU_OPCODE_ADD_L_DN_DI_MATCH` from R0060's
   own write-direction plain-indirect match (`0xD190`) by the same
   `+0x18` ea-mode step R0069 already used (`010`→`101`), giving an
   expected `0xD1A8` - confirm against the cached Musashi opcode-table
   row (general `add 32 re .` catch-all, legend `D` for `(d16,An)` as
   a legal destination) before committing to code.
2. **Read-modify-write PLUS extension word, ordering**: confirm via
   the cached Musashi source (or MOVE's own R0038 finding) that the
   read-modify-write happens at the extension-word-derived effective
   address, with the extension-word read attempted FIRST (its own
   failure detected before any other work), then the destination read,
   then the destination write - THREE fallible Memory operations
   total, a genuinely new count for ADD. On ANY of the three failing,
   `cpu` is left completely unmodified and `pc` is NOT advanced.
3. **CCR**: identical formula to R0060's own finding, re-confirmed via
   a four-quadrant matrix.
4. **Failure handling**: THREE distinct scenarios now - extension-word
   read fails; destination read fails (extension word already
   consumed); destination write fails (read already succeeded, mirrors
   R0060's/R0064's own "read succeeds implies write succeeds in this
   project's own flat Memory model" finding, so document rather than
   fabricate a genuinely separate write-only failure).
5. **Non-collision**: against ADD.L (d16,An),Dn (R0069, different
   opmode), ADD.L Dn,(An) (R0060, different ea-mode), ADDA (different
   opmode), ADD.L Dn,Dn (different ea-mode).
6. **New ADR needed?** Reason fresh - expected "no."

After R0070 closes ADD's own Displacement mechanism at `.L` size (both
directions), continue with the byte/word waves, then indexed, absolute
short/long, PC-relative (read-only), immediate (read-only) — each
Release re-confirming "no new mechanism" or identifying what IS new,
exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0069 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0070 freezes, before opening R0071.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
