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
mechanism is 100% complete at ALL THREE SIZES, both directions
(R0063-R0065)

---

## Active Release

**R0066** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0065_CPU_Add_Postincrement_Byte_Word**
(2026-08-13, commits `9be78d1` feature + `ac8f0e9` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0065)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4619 total checks (693 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0065) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (61 consecutive Releases,
R0006 through R0065).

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
  (R0063-R0065). MOVE's own A7 byte-size postincrement exception
  (R0031/R0032) is CONFIRMED to transfer to ADD, for both the
  pure-read and the read-modify-write direction.
- Remaining, in the same order MOVE itself established each
  mechanism: predecrement (NEXT); displacement; indexed; absolute
  short/long; PC-relative displacement/indexed (read-only, per real
  hardware); immediate (read-only, `<ea>,Dn` form only).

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
  direction is always `<ea> = <ea> + Dn`, confirmed at plain indirect
  (`.L` R0060, `.B/.W` R0062) and postincrement (all three sizes,
  R0064-R0065).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic at R0061/R0062 and re-confirmed at
  R0065.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`** — ALL THREE now confirmed reusable
  across the MOVE-to-ADD mnemonic boundary (R0059/R0060 for the first
  pair, R0065 for the third) - every auto-modify helper this project
  has is now proven mnemonic-agnostic, not just addressing-mode-
  agnostic.
- **THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION TRANSFERS TO ADD**
  (R0065): MOVE's own R0031/R0032 finding (a byte-sized postincrement
  of A7 advances by 2, not 1, to keep the stack pointer word-aligned)
  applies identically to ADD's own byte-sized postincrement, confirmed
  in BOTH directions (including the read-modify-write direction, the
  FIRST read-modify-write handler in this project's history to need
  this exception) and both privilege modes. This confirms the
  exception is a property of the A7 REGISTER ITSELF (aliased
  identically regardless of which opcode manipulates it), not of any
  particular mnemonic - expect this to transfer again, unverified per
  mnemonic but with high confidence, to SUB/AND/OR's own eventual
  postincrement forms, and to PREdecrement's own analogous exception
  (MOVE's own R0035 finding, advance by -2 not -1) once ADD's own
  predecrement wave is reached.
- **Read-before-increment / write-before-increment ordering**: this
  project's own established CONVENTION (not necessarily identical to
  Musashi's own internal C timing, where the postincrement/
  predecrement side effect is bound to EA computation itself) is: the
  Memory operation happens FIRST, and the address register is only
  ever modified AFTER that operation succeeds - preserving the
  project's own "cpu completely untouched on any failure" invariant
  for the address register too, not just the data registers. This was
  established at R0029/R0030 (MOVE), re-confirmed at R0063/R0064 (ADD,
  `.L` size, both directions), and re-confirmed again at R0065 for the
  byte/word read-modify-write case specifically, now combined with the
  A7-aware increment amount. This ordering pattern now governs every
  future auto-modify addressing-mode Release (predecrement, and
  eventually SUB/AND/OR's own auto-modify forms).
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The `+0x08` ea-mode-011 step (from the corresponding plain-indirect
  ea-mode-010 MATCH) is now confirmed at all three sizes, both
  directions (R0059→R0063, R0060→R0064, R0061→R0065's read pair,
  R0062→R0065's write pair) - a fully general derivation rule for this
  mechanism, ready to reapply to predecrement's own ea-mode `100`
  field the same way MOVE's own R0033 first established it.

## Next Atomic Action

Open Gate 0 for **R0066**: research and plan `ADD.L -(An),Dn` — the
THIRD ADD addressing-mode mechanism, Predecrement, mirroring MOVE's
own R0033 establishment pattern (like R0059 did for plain indirect and
R0063 did for postincrement).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH` from
   R0059's own plain-indirect `.L` read match (`0xD090`) by the
   ea-mode substitution `010`→`100` (predecrement) - confirm against
   Musashi's own opcode-table row (general `add 32 er .` catch-all,
   legend `-` for predecrement) before committing to code, mirroring
   MOVE's own R0033 derivation exactly.
2. **Predecrement ordering**: MOVE's own R0033/R0034 established that
   predecrement computes the NEW (decremented) address FIRST, and the
   Memory operation is performed AT that new address - the OPPOSITE of
   postincrement's own "access at the CURRENT address, then increment"
   ordering. Re-confirm this fresh for ADD via Musashi's own C decode
   logic (`M68KMAKE_GET_EA_AY_32` for the `-` ea-mode case) rather than
   assuming it transfers unchanged from MOVE, though it is expected to.
3. **Failure handling, VERIFIED BY DIRECT INSPECTION OF
   `handle_move_l_pd_dn`/`handle_move_l_dn_pd` (correcting an earlier,
   WRONG assumption recorded in this file's own prior revision)**: the
   decremented address is computed into a LOCAL variable first, but
   `write_address_register` is only called AFTER the Memory operation
   succeeds - so on a FAILED read (or write), the address register is
   NOT decremented, the SAME "cpu completely untouched on any failure"
   invariant postincrement already follows, not a different one. Any
   prior note claiming predecrement has a structurally different
   failure invariant was incorrect and must not be propagated into
   R0066's own design.
4. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed via a four-quadrant matrix.
5. **A7 byte-size PREdecrement exception**: MOVE's own R0035 found
   that a byte-sized predecrement of A7 decrements by 2, not 1 (the
   mirror of R0031's own postincrement finding) - re-confirm for ADD
   once the byte/word predecrement wave is reached (deferred past
   R0066's own `.L`-size Release, mirroring the postincrement
   sequencing R0063→R0065 already used).
6. **Non-collision**: against ADD's own plain-indirect/postincrement/
   Dn,Dn rows (different ea-mode) and ADDA (different opmode).
7. **New ADR needed?** Reason fresh - expected "no."

After R0066 (`.L` read) and its own write-direction mirror close
ADD's own Predecrement mechanism at `.L` size, continue with the
byte/word waves (re-confirming the A7 PREdecrement exception), then
displacement, indexed, absolute short/long, PC-relative (read-only),
immediate (read-only) — each Release re-confirming "no new mechanism"
or identifying what IS new, exactly as MOVE's own 34 Releases each
did.

Proceed through Gate 1-5 exactly as R0025-R0065 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0066 freezes, before opening R0067.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
