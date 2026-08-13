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
matrix is 100% complete (R0059-R0062); ADD's own Postincrement
mechanism is established at `.L` size, read direction (R0063)

---

## Active Release

**R0064** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0063_CPU_Add_Postincrement**
(2026-08-13, commits `e189e82` feature + `24018d3` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0063)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4379 total checks (453 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0063) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (58 consecutive Releases,
R0006 through R0063).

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
- Postincrement: established at `.L` size, READ direction only
  (R0063). Write direction and byte/word waves NOT YET IMPLEMENTED —
  next candidate (R0064+).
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
  (`.L` R0060, `.B/.W` R0062).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic at R0061/R0062.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`** — BOTH now
  confirmed reusable across the MOVE-to-ADD mnemonic boundary
  (R0059/R0060 for read, R0063 for write-back) - the complete
  auto-modify helper pair is proven mnemonic-agnostic.
- **Read-before-increment / write-before-increment ordering**: this
  project's own established CONVENTION (not necessarily identical to
  Musashi's own internal C timing, where the postincrement/
  predecrement side effect is bound to EA computation itself) is: the
  Memory operation happens FIRST, and the address register is only
  ever modified AFTER that operation succeeds - preserving the
  project's own "cpu completely untouched on any failure" invariant
  for the address register too, not just the data registers. This
  was established at R0029/R0030 (MOVE) and re-confirmed unchanged at
  R0063 (ADD, read direction). **R0064 (ADD's own postincrement WRITE
  direction) must apply this SAME convention**: since ADD's own write
  is a read-modify-write, BOTH the internal read AND the write happen
  at the CURRENT (pre-increment) address, and the increment happens
  only after the WRITE succeeds (the LAST operation) - reusing R0060's
  own two-fallible-operation shape, with the increment appended as a
  third, always-successful-if-reached step.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode (`011` = postincrement); both register fields always
  wildcarded; MASK always `0xF1F8`. For R0064: opmode `110` (long,
  `Dn,<ea>`, same as R0060) + ea-mode `011` (postincrement, same as
  R0063) - expected `AM_CPU_OPCODE_ADD_L_DN_PI_MATCH = 0xD198` (from
  R0060's own `0xD190` + R0063's own `+0x08` ea-mode step) - verify
  fresh against Musashi's own table before committing to code.

## Next Atomic Action

Open Gate 0 for **R0064**: research and plan `ADD.L Dn,(An)+` — the
write-direction mirror of R0063, mirroring MOVE's own R0029->R0030
pattern IN STRUCTURE ONLY (like R0059->R0060, this is a read-modify-
write, not a plain write - re-confirm, don't assume, exactly as R0060
did for plain indirect).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: confirm `0xD198`/`0xF1F8` against Musashi's own
   general `add 32 re .` catch-all row (already confirmed to include
   `+` in its own allowed-ea legend, per R0063's own Gate 0 research)
   and direct bit construction from the ea-mode-011/opmode-110 field
   values.
2. **Read-modify-write PLUS postincrement, ordering**: confirm via
   Musashi's own C decode logic (`M68KMAKE_OP(add, 32, re, .)`
   combined with how `M68KMAKE_GET_EA_AY_32` handles postincrement)
   that the read-modify-write happens at the CURRENT (pre-increment)
   address, exactly as R0063's own read-only postincrement already
   established - then apply THIS PROJECT'S OWN CONVENTION (not
   necessarily Musashi's own literal timing) that the increment
   happens only after the WRITE (the final, second Memory operation)
   succeeds - consistent with R0060's own "cpu completely untouched
   on either failure" invariant now extended to the address register.
3. **CCR**: identical formula to R0060's own finding, re-confirmed via
   a four-quadrant matrix, unaffected by the pending increment.
4. **Failure handling**: THREE distinct scenarios now: (a) the
   destination READ fails - cpu and address register both untouched;
   (b) the destination WRITE fails - cpu (including Dn, since it's
   pure source) and address register both untouched, EVEN THOUGH the
   read already succeeded; (c) success - Dn unchanged, Memory updated,
   address register incremented. All three need dedicated tests,
   mirroring R0060's own two-failure-test pattern extended by one.
5. **Non-collision**: against ADD.L (An)+,Dn (different opmode),
   ADD.L Dn,(An) (different ea-mode), ADDA (different opmode), MOVE's
   own Dn,(An)+ row (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0064 closes ADD's own Postincrement matrix at `.L` size (both
directions), continue with the byte/word waves (re-confirming the A7
byte-size exception for ADD, MOVE's own R0031/R0032 finding not yet
tested for ADD), then predecrement, displacement, indexed, absolute
short/long, PC-relative (read-only), immediate (read-only) — each
Release re-confirming "no new mechanism" or identifying what IS new,
exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0063 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0064 freezes, before opening R0065.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
