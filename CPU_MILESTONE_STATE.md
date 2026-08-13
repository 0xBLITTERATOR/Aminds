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
mechanism is 100% complete at `.L` size, BOTH directions (R0063-R0064)

---

## Active Release

**R0065** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0064_CPU_Add_Postincrement_Write**
(2026-08-13, commits `9a5bfa9` feature + `7bc5e9d` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0064)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4430 total checks (504 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0064) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (59 consecutive Releases,
R0006 through R0064).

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
- Postincrement: COMPLETE at `.L` size, BOTH directions (R0063-R0064).
  Byte/word waves NOT YET IMPLEMENTED — next candidate (R0065+). MOVE's
  own A7 byte-size postincrement exception (R0031/R0032) has NOT yet
  been re-confirmed for ADD — must be tested fresh, not assumed.
- Remaining, in the same order MOVE itself established each
  mechanism: predecrement; displacement; indexed; absolute short/
  long; PC-relative displacement/indexed (read-only, per real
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
  (`.L` R0060, `.B/.W` R0062) and postincrement (`.L` R0064).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic at R0061/R0062.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`** — BOTH now
  confirmed reusable across the MOVE-to-ADD mnemonic boundary
  (R0059/R0060 for read, R0063 for write-back, R0064 for the
  read-modify-write-plus-postincrement combination) - the complete
  auto-modify helper pair is proven mnemonic-agnostic.
- **Read-before-increment / write-before-increment ordering**: this
  project's own established CONVENTION (not necessarily identical to
  Musashi's own internal C timing, where the postincrement/
  predecrement side effect is bound to EA computation itself) is: the
  Memory operation happens FIRST, and the address register is only
  ever modified AFTER that operation succeeds - preserving the
  project's own "cpu completely untouched on any failure" invariant
  for the address register too, not just the data registers. This
  was established at R0029/R0030 (MOVE), re-confirmed at R0063 (ADD,
  read direction), and re-confirmed again at R0064 for the
  read-modify-write case specifically: BOTH the internal read AND the
  write happen at the CURRENT (pre-increment) address, and the
  increment happens only after the WRITE (the LAST of two Memory
  operations) succeeds. This ordering pattern now governs every
  future auto-modify addressing-mode Release (predecrement, and
  eventually SUB/AND/OR's own auto-modify forms).
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode (`011` = postincrement); both register fields always
  wildcarded; MASK always `0xF1F8`. Confirmed pattern:
  `ADD_L_DN_PI_MATCH = 0xD198` (R0060's own `0xD190` + R0063's own
  `+0x08` ea-mode step) — this opmode/ea-mode composition rule is now
  proven across four ADD Releases (R0059/R0060/R0063/R0064) and
  applies directly to the byte/word postincrement waves next: expect
  opmode `100`/`101` (byte/word, `Dn,<ea>`) combined with ea-mode
  `011`, by direct analogy with R0061/R0062's own byte/word
  plain-indirect derivation — verify fresh against Musashi's own
  table before committing to code, never assume.

## Next Atomic Action

Open Gate 0 for **R0065**: research and plan `ADD.B/W (An)+,Dn` and
`ADD.B/W Dn,(An)+` — the byte/word postincrement waves, mirroring
MOVE's own R0031->R0032 pattern IN STRUCTURE ONLY (like R0061->R0062
did for plain indirect).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive byte/word MATCH values by opmode substitution
   from R0063's own `.L` read match (`0xD098`) and R0064's own `.L`
   write match (`0xD198`), the same way R0061/R0062 derived byte/word
   plain-indirect from R0059/R0060's own `.L` matches. Confirm against
   Musashi's own table, not assumed by pattern alone.
2. **The A7 byte-size postincrement exception**: MOVE's own R0031/
   R0032 established that byte-sized postincrement on A7 specifically
   increments by 2, not 1 (stack alignment). This has NOT yet been
   tested for ADD at any addressing mode. R0065 must confirm whether
   this exception transfers to ADD's own byte-sized postincrement
   read AND write directions, with dedicated tests exactly like
   MOVE's own A7 exception tests.
3. **Read-modify-write shape for the write direction**: re-confirm
   (not assume) that `ADD.B/W Dn,(An)+` follows R0064's own
   read-modify-write-plus-postincrement shape at narrow width, exactly
   as R0062 re-confirmed read-modify-write for plain-indirect byte/
   word.
4. **CCR**: identical narrow-width formula already proven at R0061/
   R0062, re-confirmed via boundary matrices at the new addressing
   mode.
5. **Non-collision**: against R0063's/R0064's own `.L` postincrement
   rows, R0061's/R0062's own byte/word plain-indirect rows, and MOVE's
   own byte/word postincrement rows (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0065 closes ADD's own Postincrement matrix at all three sizes,
both directions, continue with predecrement, displacement, indexed,
absolute short/long, PC-relative (read-only), immediate (read-only)
— each Release re-confirming "no new mechanism" or identifying what
IS new, exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0064 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0065 freezes, before opening R0066.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
