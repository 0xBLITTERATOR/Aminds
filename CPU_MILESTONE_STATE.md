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
(R0063-R0065); ADD's own Predecrement mechanism is 100% complete at
`.L` size, both directions (R0066-R0067)

---

## Active Release

**R0068** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0067_CPU_Add_Predecrement_Write**
(2026-08-13, commits `8a0f5fe` feature + `41a5201` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0067)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4723 total checks (797 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0067) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (63 consecutive Releases,
R0006 through R0067).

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
- Predecrement: COMPLETE at `.L` size, both directions (R0066-R0067).
  Byte/word waves NOT YET IMPLEMENTED — next candidate (R0068+). The
  A7 PREdecrement exception (MOVE's own R0035 finding) has NOT yet
  been re-confirmed for ADD.
- Remaining, in the same order MOVE itself established each
  mechanism: displacement; indexed; absolute short/long; PC-relative
  displacement/indexed (read-only, per real hardware); immediate
  (read-only, `<ea>,Dn` form only).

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
  (`.L` R0060, `.B/.W` R0062), postincrement (all three sizes,
  R0064-R0065), and predecrement (`.L`, R0067).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic at R0061/R0062 and re-confirmed at
  R0065.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`** — confirmed reusable across BOTH the
  MOVE-to-ADD mnemonic boundary AND across addressing modes
  (`read_address_register`/`write_address_register` now proven at
  plain indirect, postincrement, AND predecrement).
- **Predecrement's own failure invariant matches postincrement's**:
  the address register is untouched on ANY failure (read or write),
  identical to postincrement's own "only on success" rule, re-
  confirmed for the write-direction read-modify-write case at R0067.
- **THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION TRANSFERS TO ADD**
  (R0065): confirmed in both directions and both privilege modes -
  expect (not yet verified) the mirror A7 PREdecrement exception
  (MOVE's own R0035 finding, -2 not -1) to transfer similarly once
  ADD's own byte/word predecrement wave is reached (R0068+).
- **Ordering convention**: the address register is only ever modified
  AFTER the relevant Memory operation(s) succeed - postincrement
  accesses at the CURRENT address then increments; predecrement
  computes the NEW (decremented) address FIRST and accesses there, but
  STILL only commits the address register after success. Established
  at R0029/R0030/R0033/R0034 (MOVE), re-confirmed at R0063-R0067
  (ADD). This ordering pattern now governs every future auto-modify
  addressing-mode Release.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) contributes `0x10`, postincrement (mode 3)
  contributes `0x18`, predecrement (mode 4) contributes `0x20`. This
  derivation rule is now confirmed at every mechanism, both
  directions: `ADD_L_PD_DN_MATCH = 0xD0A0` (R0066), `ADD_L_DN_PD_MATCH
  = 0xD1A0` (R0067) - the SAME `+0x10` step applied to either
  direction's own plain-indirect match (`0xD090` read / `0xD190`
  write).

## Next Atomic Action

Open Gate 0 for **R0068**: research and plan `ADD.B/W -(An),Dn` and
`ADD.B/W Dn,-(An)` — the byte/word predecrement waves, mirroring
MOVE's own R0035->R0036 pattern (like R0065 did for postincrement).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive byte/word MATCH values by opmode substitution
   from R0066's own `.L` read match (`0xD0A0`) and R0067's own `.L`
   write match (`0xD1A0`), the same way R0065 derived byte/word
   postincrement from R0063's/R0064's own `.L` matches. Confirm
   against the cached Musashi opcode-table source
   (`/tmp/claude-1000/.../scratchpad/m68k_in.c`) before committing to
   code.
2. **The A7 byte-size PREdecrement exception**: MOVE's own R0035
   established that byte-sized predecrement on A7 specifically
   decrements by 2, not 1 (stack alignment) - the mirror of R0031's
   own postincrement finding. This has NOT yet been tested for ADD at
   any addressing mode. R0068 must confirm whether this exception
   transfers to ADD's own byte-sized predecrement read AND write
   directions, reusing `predecrement_byte_amount` (R0035, file-local
   to `am_cpu.c`, already exists) unchanged - mirroring R0065's own
   re-confirmation of the POSTincrement exception.
3. **Read-modify-write shape for the write direction**: re-confirm
   (not assume) that `ADD.B/W Dn,-(An)` follows R0067's own
   read-modify-write-plus-decrement shape at narrow width, exactly as
   R0062/R0065 re-confirmed read-modify-write for their own narrower
   waves.
4. **CCR**: identical narrow-width formula already proven at R0061/
   R0062/R0065, re-confirmed via boundary matrices at the new
   addressing mode.
5. **Non-collision**: against R0066's/R0067's own `.L` predecrement
   rows, R0061's/R0062's/R0065's own byte/word rows at other
   mechanisms, and MOVE's own byte/word predecrement rows (different
   top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0068 closes ADD's own Predecrement matrix at all three sizes,
both directions, continue with displacement, indexed, absolute
short/long, PC-relative (read-only), immediate (read-only) — each
Release re-confirming "no new mechanism" or identifying what IS new,
exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0067 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0068 freezes, before opening R0069.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
