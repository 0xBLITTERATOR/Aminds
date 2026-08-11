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

## Active Release

**R0036** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0035_CPU_Move_Predecrement_Byte_Word**
(2026-08-11, commits `bb88d79` feature + `6fe1fc6` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0035)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2500 total checks (654 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0035) — hardware not yet available. Every
  Release's own `target/NOT_APPLICABLE.md` records this. Target
  validation resumes once the Pi 4 arrives and Raspberry Pi 4 Platform
  Bring-Up work begins (a distinct, not-yet-scheduled body of work,
  out of the CPU Architecture milestone's own scope).

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (CPU calls Memory directly, no Bus
  yet; still holds, re-verified every Release via empty
  `am_machine.c`/`am_machine.h` diff)
- ADR-0006 — CPU-Level Instruction Execution Primitive
  (`am_cpu_execute_instruction`, deliberately not wired into
  `am_machine_step`)
- ADR-0007 — Opcode Dispatch Table (one handler per exact opcode
  pattern, no shared/branching handlers deciding dispatch)

No new ADR has been required since R0006 (30 consecutive Releases,
R0006 through R0035, each reasoned fresh against Manifest Sec 7.5's
bar and found not to cross an existing boundary). This streak is
tracked, not assumed — every future Release re-evaluates the question
on its own facts.

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — no `pc`/operand-address
  alignment check anywhere in the CPU core. Deferred since R0003/R0004
  ("Known Architectural Gaps", re-affirmed after Francesco proposed
  adding it during R0004 planning and the proposal was declined: a
  generic rejection would conflate an Aminds-gap with the real
  MC68000 Address Error exception).
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — out of scope for every Release so far; belongs to a
  future Machine Timing milestone (explicitly NOT to be started under
  this grant).
- **The historical Amiga Chip RAM / full memory map** — the CPU core
  uses an interim 1024-byte flat backing store
  (`AM_MEMORY_INTERIM_SIZE`, matching the real MC68000 exception
  vector table size, not the Amiga's own map). Belongs to a future
  Memory System milestone.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005); no arbitration layer exists yet, none needed
  while CPU remains Memory's only caller.
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available; explicitly out of the CPU Architecture milestone's
  own scope regardless.

Addressing-mode / instruction-set gaps, current as of R0035:

- **MOVE.B/W Dn,-(An)** (predecrement's own byte/word WRITE direction)
  — not yet implemented. Natural next release (R0036), mirroring
  R0031→R0032's own read-then-write pattern for postincrement. The
  SAME A7 byte-size exception (predecrement_byte_amount, R0035) must
  be reapplied on the write-back side, the same way R0032 reapplied
  postincrement_byte_amount for postincrement's own write side.
  Completing this closes the FULL read/write x byte/word/long matrix
  for ALL THREE addressing-mode mechanisms built so far (plain
  indirect, postincrement, predecrement).
- **Displacement, indexed, absolute short/long, PC-relative, and
  immediate addressing modes** — not yet implemented at all, for any
  mnemonic.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory
  addressing, any combination)** — explicitly excluded by every
  plain-indirect/postincrement/predecrement Release's own mask; proven
  by dedicated regression tests but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA (Dn/An-source into An-direct) is implemented for
  all three sizes as part of the original Dn,Dn family (R0008/R0009);
  the reverse (An-direct as SOURCE into a Dn or another An) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  (ADD/SUB/CMP/AND/OR/EOR `<ea>,Dn` and `Dn,<ea>` forms beyond plain
  Dn,Dn; Scc/DBcc/Bcc's own `<ea>` forms where applicable) — MOVE is
  the only mnemonic with any memory-addressing-mode coverage so far.
  This is expected to be the single largest remaining body of work in
  the milestone.
- **JMP, JSR** — need a general effective-address mechanism beyond
  what MOVE's own addressing-mode work has built so far; not started.
- **MOVEM, MOVEP, LEA, PEA, and every other addressing-mode-consuming
  instruction not explicitly named above** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` (R0031, reused R0032) — correctly
  returns 2 for `reg==7`, 1 otherwise, proven correct on BOTH read and
  write-back sides for POSTINCREMENT.
- `predecrement_byte_amount(reg)` (R0035) — a deliberately SEPARATE
  function (identical magnitude, different name, per the naming-
  clarity-over-value-reuse precedent) - proven correct on the READ
  side for PREDECREMENT; write-back side (R0036) still pending.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write,
  proven across all three addressing-mode mechanisms (plain indirect,
  postincrement, predecrement) and both directions of each, without
  modification.
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — deliberately SEPARATE, same-shaped, same-magnitude
  helpers for the two opposite auto-modifying mechanisms' own A7
  exceptions. Any FUTURE auto-modifying addressing mode with its own
  A7 (or other register-specific) exception should get its own fresh,
  distinctly-named helper following this same shape, not attempt to
  generalize a single parameterized function across mechanisms.
- Two-sided partial-width write idiom (R0009, reused throughout) —
  narrow-width writes preserve the destination's stale upper bits;
  narrow-width reads use "widen-for-flags-only" for N/Z.
- Handler-initiated Memory write discipline (R0022, reused throughout)
  — compute address/value into locals, attempt the access, commit to
  `cpu`/`memory` only on success; local `const`-discard idiom for the
  shared handler typedef.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) — never
  a shared/branching handler deciding dispatch at runtime.
- MASK-derivation discipline (R0023's own critical lesson): for any
  "N separate rows, one per enumerated variant" family, MASK must fix
  the COMPLETE variant-selector field and wildcard ONLY the field(s)
  varying within one row's own instances — always re-derive from the
  actual bit-layout table, never pattern-match a prior instruction's
  mask shape.
- Ground-truth citation discipline (R0027's own finding): a Musashi
  opcode-table row's own label does not by itself reveal which operand
  is source vs destination — decode the bit pattern and cross-check
  the resulting MATCH value against an independently-known-correct
  anchor before citing it.
- Order-of-operations proof idiom (R0029/R0033): when an addressing
  mode's own defining fact is WHEN a side effect happens relative to
  the Memory access, prove it with a single test using DISTINCT poison
  values at the two candidate addresses.
- Non-collision-against-siblings idiom (R0026/R0028/R0029/R0030/R0033/
  R0034/R0035): whenever a new addressing-mode row is added alongside
  N already-real sibling rows for the same destination-mode/mnemonic
  pairing, test that EVERY existing sibling's own real opcode still
  decodes to its own real effect. Now routinely a TWO-sibling check
  (plain indirect + postincrement, or plain indirect + postincrement,
  for predecrement's own rows) - will grow to three, four, etc. as
  more addressing modes accumulate for MOVE.
- Naming-clarity-over-value-reuse precedent (R0033, honored in R0035):
  do not reuse a helper across two mechanisms just because their
  computed VALUES happen to coincide - reuse is justified by matching
  SEMANTIC ROLE, not numeric coincidence. Verify this mechanically
  (grep for cross-calls) during Gate 4, not just by inspection.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).

## Next Atomic Action

Open Gate 0 for **R0036**: research and plan `MOVE.B Dn,-(An)` and
`MOVE.W Dn,-(An)` (predecrement's own write-direction byte/word second
wave, mirroring R0032's own postincrement-write-byte/word completion).
Derive the encoding by substituting destination mode `100` and the
byte/word size markers into MOVE's own general field layout (cross-
check against Musashi's own explicitly-named `pd d` family at byte/
word sizes, which - per the citation-precision discipline - genuinely
does name this write direction, the same situation R0034 found at
long size). Reapply `predecrement_byte_amount` (R0035) UNCHANGED on
the destination register - the write-side reuse, mirroring R0032's
own reuse of `postincrement_byte_amount`. Word size hardcodes a flat
`-2`. Confirm no new mechanism/ADR is needed (expect "no", mirroring
R0032's own finding). Proceed through Gate 1-5 exactly as R0025-R0035
each did, including dual non-collision tests against R0028's own
already-real `MOVE.B/W Dn,(An)` and R0032's own already-real
`MOVE.B/W Dn,(An)+` sibling rows at each size. Completing R0036 closes
the FULL read/write x byte/word/long matrix for all three addressing-
mode mechanisms built so far. Update this file's "Active Release" and
"Known Architectural Gaps Registry" sections immediately after R0036
freezes, before opening R0037 (likely a new addressing mode -
displacement - or a new instruction family's own <ea> support).
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
