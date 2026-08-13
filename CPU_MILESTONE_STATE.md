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
complete (R0025-R0058); ADD's own plain Address Register Indirect
matrix is 100% complete (R0059-R0062, the FIRST ADD mechanism to
reach that state)

---

## Active Release

**R0063** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word**
(2026-08-13, commits `6ae6747` feature + `f2e58a5` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0062)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4330 total checks (404 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0062) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (57 consecutive Releases,
R0006 through R0062).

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
- Plain Address Register Indirect: COMPLETE at all three sizes, both
  directions (R0059-R0062) — the FIRST ADD mechanism to reach that
  state.
- Postincrement: NOT YET IMPLEMENTED — next candidate (R0063+),
  mirroring MOVE's own R0029-R0032.
- Remaining, in the same order MOVE itself established each
  mechanism: predecrement; displacement; indexed; absolute short/
  long; PC-relative displacement/indexed (read-only, per real
  hardware); immediate (read-only, `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at plain indirect
  (`.L` R0060, `.B/.W` R0062). Every future ADD write-direction
  Release reuses this HANDLER SHAPE, but address-computation mechanics
  must still be re-derived per mode.
- **Byte/word forms use genuine narrow reads/writes**, not masked-down
  wide operations — confirmed via Musashi's own C decode logic at
  R0061 (read) and R0062 (write, at both sizes).
- **CCR formula (N/V/C/X/Z bit tricks) is fully general** — works
  identically regardless of operand SOURCE, ROLE, or WIDTH. Reused
  unchanged at every ADD Release so far, always re-verified via a
  fresh four-quadrant boundary matrix.
- **`read_address_register`/`write_address_register`/
  `am_memory_read8..32`/`write8..32`** — the complete reusable
  primitive set.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  For POSTINCREMENT specifically, ea-mode becomes `011` (vs `010` for
  plain indirect) - expected `AM_CPU_OPCODE_ADD_L_PI_DN_MATCH =
  0xD098` (0xD000 | opmode-010<<6=0x80 | ea-mode-011<<3=0x18) - verify
  fresh against Musashi's own table (already spot-checked as a Gate-0
  byproduct: the general `add 32 er .` catch-all row's own legend
  includes `+`, confirming postincrement as a legal source class, no
  dedicated named row needed, mirroring every prior "first Release of
  a mechanism" situation).
- When SUB/AND/OR's own turn eventually comes, their own write
  directions are EXPECTED to also be read-modify-write but this MUST
  be verified via Musashi's own C source per mnemonic, never assumed.

## Next Atomic Action

Open Gate 0 for **R0063**: research and plan `ADD.L (An)+,Dn` —
Postincrement addressing, the SECOND ADD addressing-mode mechanism,
mirroring MOVE's own R0029 (which itself introduced
`write_address_register`, already available for reuse here unchanged).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: ea-mode `011` (postincrement) replacing `010` (plain
   indirect), opmode `010` (long, `<ea>,Dn`) unchanged - expected
   `AM_CPU_OPCODE_ADD_L_PI_DN_MATCH = 0xD098`, `MASK = 0xF1F8`. Already
   spot-checked as a Gate-0 byproduct during R0062's own research
   (general catch-all row's own legend includes `+`) - re-verify fully
   before committing to code.
2. **Postincrement mechanics**: reuse `read_address_register` for the
   fetch address (BEFORE increment, per MOVE's own R0029 finding: the
   value is read first, THEN the register is incremented) and
   `write_address_register` for the post-fetch increment - both
   already proven mnemonic-agnostic (R0059/R0060 already reused
   `read_address_register` across a mnemonic boundary; postincrement
   will be the first ADD Release to also reuse `write_address_register`
   across that same boundary).
3. **A7 byte-size exception**: NOT YET RELEVANT at `.L` size (MOVE's
   own R0031 finding only applies to the byte-sized wave) - but flag
   explicitly for ADD's own eventual byte/word postincrement wave to
   re-confirm this exception transfers across the mnemonic boundary
   too, exactly as A7-as-base/A7-as-index already have.
4. **CCR**: identical formula, operand now fetched from the
   PRE-increment address - re-confirm via a four-quadrant matrix.
5. **Non-collision**: against ADD.L (An),Dn/Dn,(An) (different
   ea-mode), ADD.L Dn,Dn (different ea-mode), ADDA (different opmode),
   MOVE's own postincrement rows (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0063 (read) and its own write-direction mirror (R0064,
`ADD.L Dn,(An)+`) and byte/word waves, continue through predecrement,
displacement, indexed, absolute short/long, PC-relative (read-only),
immediate (read-only) — each Release re-confirming "no new mechanism"
or identifying what IS new, exactly as MOVE's own 34 Releases each
did.

Proceed through Gate 1-5 exactly as R0025-R0062 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0063 freezes, before opening R0064.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
