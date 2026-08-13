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
complete (R0025-R0058); the milestone's NEXT PHASE (non-MOVE `<ea>`
support) has now begun (R0059)

---

## Active Release

**R0060** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0059_CPU_Add_Address_Register_Indirect**
(2026-08-13, commits `4d3cd87` feature + `bb22f50` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0059)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4109 total checks (183 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0059) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (54 consecutive Releases,
R0006 through R0059).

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

**ADD's own addressing-mode surface — IN PROGRESS (started R0059):**
`ADD.L (An),Dn` established (read direction, plain Address Register
Indirect). Remaining for ADD, in the same order MOVE itself
established each mechanism: write direction for plain indirect
(R0060, next); byte/word waves for plain indirect (read then write);
postincrement; predecrement; displacement; indexed; absolute short/
long; PC-relative displacement/indexed (read-only, per real hardware —
same permanent exclusion MOVE's own two PC-relative mechanisms
established); immediate (read-only, `<ea>,Dn` form only — `ADD.L
Dn,#imm` is not a legal MC68000 instruction, an immediate can never be
a destination, same reasoning as MOVE's own R0057 finding).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Explicitly deferred until ADD's own full matrix is complete, per the
sequencing decision reasoned at R0058's own freeze (see the prior
version of this file, preserved in git history at commit `59b62ea`,
for the full reasoning).

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## *** KEY GATE-0 WARNING FOR R0060, DISCOVERED DURING R0059's OWN
RESEARCH: ADD's own write direction is NOT a simple overwrite like
MOVE's ***

MOVE's own write-direction handlers (R0026 and every mirror since)
perform a PLAIN WRITE — the source register's own value completely
REPLACES whatever was at the destination address, no read of the old
value needed. **ADD's own write direction is structurally different**:
per Musashi's own opcode table (`add 32 re . 1101...110......`, `re` =
"register to effective address"), the real MC68000 semantic is
`<ea> = <ea> + Dn` — the destination Memory location's OWN CURRENT
VALUE must be READ FIRST, added to Dn, and the SUM written back. This
is a genuine READ-MODIFY-WRITE pattern, the first of its kind in this
project's own history (every prior write-direction handler, across
all of MOVE's ten mechanisms, was a pure write with no preceding read
of the destination). `handle_add_l_dn_ai` (or however R0060 names it)
will need TWO Memory operations at the destination address (a read,
then a write) PLUS the address computation itself — do NOT copy
MOVE's own `handle_move_l_dn_ai`-shaped single-write handler and
merely swap the operation; the CCR (N/Z/V/C/X) must also be computed
from THIS read-modify-write sum, not from the Dn-side value alone.

## Precedent Library

- `read_address_register(cpu, reg)` / `write_address_register` — both
  confirmed reusable across a MNEMONIC boundary now (R0059), not just
  within MOVE. REUSE UNCHANGED for R0060 and every future non-MOVE
  `<ea>` handler needing a base/index register.
- `am_memory_read8`/`read16`/`read32` and `write8`/`write16`/`write32`
  — the complete Memory primitive set. R0060 will need BOTH a read
  AND a write at the SAME destination address (see the Gate-0 warning
  above) — the first handler in the project to call both a read and a
  write primitive at the identical address within one handler body.
- R0010's own ADD.L Dn,Dn CCR formula — confirmed (R0059) to compose
  cleanly with a Memory-sourced operand for the READ direction. R0060
  must re-confirm (not assume) this ALSO holds when the "second
  operand" is the Memory location's own PRE-EXISTING value (read back
  before the add), rather than assuming the formula's own inputs are
  interchangeable without checking.
- MATCH/MASK-derivation discipline — R0060's own encoding: opmode
  `110` (per Musashi's own `add re` row), ea-mode `010` (Address
  Register Indirect as destination). Expected
  `AM_CPU_OPCODE_ADD_L_DN_AI_MATCH` derived from opmode `110`<<6 =
  `0x1800`, combined with `0xD000` base and ea-mode `010`<<3=`0x010`:
  `0xD000 | 0x180 | 0x010 = 0xD190`. MASK expected `0xF1F8` (same
  shape, both register fields wildcarded, opmode+ea-mode both fixed) —
  verify fresh against Musashi's own row, don't assume the arithmetic
  alone is sufficient without cross-checking the bit-field derivation
  the way every MOVE Release always has.
- Ground-truth citation discipline — R0060 should re-fetch Musashi's
  own `add re` row detail (already partially cited during R0059's own
  Gate 0 as a byproduct) and, CRITICALLY, find Musashi's own C DECODE
  LOGIC for this opmode (not just the opcode table) to confirm the
  read-modify-write semantic beyond the table's own row legend alone —
  the same "table can't answer semantic questions, C source can"
  discipline R0053 first established for MOVE.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — will
  be needed for ADD's own future byte/word waves at every addressing
  mode, exactly as it was for MOVE's own.
- "Reuse findings, but re-verify before trusting," "re-confirm don't
  assume per-mechanism," and the full test-authoring self-check list
  (seven lessons plus R0059's own "always set cpu.pc before executing
  in a freshly-written test" reminder, though this is more a basic
  test-hygiene point than a new formal lesson) — all carry forward.

## Next Atomic Action

Open Gate 0 for **R0060**: research and plan `ADD.L Dn,(An)` — the
write-direction mirror of R0059, mirroring MOVE's own R0025->R0026
pattern IN STRUCTURE ONLY. **Read the Gate-0 warning above before
starting implementation** — this is NOT a simple mirror the way every
MOVE write-direction Release was; it is a read-modify-write.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: confirm `0xD190`/`0xF1F8` (or correct if the
   arithmetic above has an error) against Musashi's own `add 32 re .`
   row, `1101...110......` bit pattern, cross-checked with direct bit
   construction from the ea-mode-010/opmode-110 field values.
2. **THE READ-MODIFY-WRITE SEMANTIC** — confirm via Musashi's own C
   decode logic (not just the table row) that the destination Memory
   value is read, added to Dn, and the result written back — and that
   Dn itself is NEVER modified by this instruction (the register is
   pure source, unlike the `<ea>,Dn` direction where Dn is both
   operand and destination).
3. **CCR computation timing/inputs** — confirm N/Z/V/C/X are computed
   from `old_memory_value + Dn`, using the identical bit-trick formulas
   already proven (R0010/R0059), with no new formula needed — only the
   INPUT SOURCE differs (both operands now come from "elsewhere",
   neither is the register being modified, since the register isn't
   modified at all here).
4. **Failure handling** — with TWO Memory operations (read then
   write) at the SAME address, there are now potentially THREE
   distinct fallible points if the base register itself needs
   resolving first (though address resolution via
   `read_address_register` doesn't itself fail) — confirm exactly
   which operations can independently fail and add a dedicated failure
   test for each, mirroring the discipline every two-fallible-operation
   MOVE handler already established, now extended to what may be a
   three-step sequence (address resolve — infallible; read — fallible;
   write — fallible).
5. **Non-collision**: check against ADD.L Dn,Dn / ADD.L (An),Dn's own
   rows (different opmode, trivially distinct) and MOVE's own
   `Dn,(An)` row (different top nibble, trivially distinct) — low risk,
   but state the check explicitly per this project's own standing
   discipline.
6. **New ADR needed?** Reason fresh. The read-modify-write pattern IS
   genuinely new (first of its kind), but likely still doesn't cross
   ADR-0005's own boundary (still just `am_memory_read32`/`write32`,
   called twice instead of once) or ADR-0007's own boundary (still one
   dispatch row) — reason this through explicitly rather than
   assuming "genuinely new pattern" automatically means "needs an
   ADR."

After R0060, continue ADD's own matrix in the same order MOVE
established: byte/word waves for plain indirect (R0061 read, R0062
write — or bundled, reason fresh), then postincrement, predecrement,
displacement, indexed, absolute short/long, PC-relative (read-only),
immediate (read-only) — each Release re-confirming "no new mechanism"
or identifying what IS new, exactly as MOVE's own 34 Releases each
did, never defaulting either way.

Proceed through Gate 1-5 exactly as R0025-R0059 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0060 freezes, before opening R0061.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
