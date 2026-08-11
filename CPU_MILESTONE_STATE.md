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

**R0033** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0032_CPU_Move_Postincrement_Write_Byte_Word**
(2026-08-11, commits `20c22ca` feature + `38971d9` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0032)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2355 total checks (509 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0032) — hardware not yet available. Every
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

No new ADR has been required since R0006 (27 consecutive Releases,
R0006 through R0032, each reasoned fresh against Manifest Sec 7.5's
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

Addressing-mode / instruction-set gaps, current as of R0032:

- **Predecrement addressing (`-(An)`)** — not yet implemented at any
  size, for any mnemonic. Its own A7 exception (decrement by 2 for a
  byte operand, symmetric in spirit to postincrement's own `+2`
  exception but a DIFFERENT, not-yet-derived computation) is not yet
  implemented either — do not assume `postincrement_byte_amount`
  generalizes; predecrement needs its own helper, derived fresh.
- **Displacement, indexed, absolute short/long, PC-relative, and
  immediate addressing modes** — not yet implemented at all, for any
  mnemonic.
- **MOVE.L/B/W (An),(An) and (An)+,(An)+ (memory-to-memory
  addressing)** — explicitly excluded by every plain-indirect and
  postincrement Release's own mask; proven by dedicated regression
  tests (`OPCODE_MOVE_*_AI_AI_SHAPE` family) but not implemented.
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
- **MOVE.B/W (An),(An) reversed/mixed-mode combinations, MOVEM,
  MOVEP, LEA, PEA, and every other addressing-mode-consuming
  instruction not explicitly named above** — not started.

Byte-size A7 alignment exception, resolved so far for postincrement
only:

- `postincrement_byte_amount(reg)` (introduced R0031, reused R0032)
  correctly returns 2 for `reg==7`, 1 otherwise, and is proven correct
  on BOTH the read-side and write-back-side call sites. Predecrement's
  own equivalent (decrement by 2 for A7 at byte size) is a fresh,
  separate implementation task — explicitly NOT assumed to fall out of
  reusing this same helper.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write,
  reusable by any future addressing mode touching an An field.
- `postincrement_byte_amount(reg)` (R0031) — the postincrement-
  specific A7 byte exception; NOT reusable as-is for predecrement
  (different arithmetic direction), but is the reference shape for
  deriving predecrement's own equivalent.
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
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).

## Next Atomic Action

Open Gate 0 for **R0033**: research and plan Predecrement addressing,
starting with `MOVE.L -(An),Dn` (mirroring R0025's own "long read
first, new mechanism in isolation" pattern for a brand-new addressing
mode). Derive the encoding (source mode `100`), determine whether a
new `predecrement_byte_amount`-shaped helper is needed for the A7
byte-size exception on the DECREMENT side, confirm no new ADR is
required (reasoned fresh, not assumed), then proceed through Gate 1-5
exactly as R0025-R0032 each did. Update this file's "Active Release"
and "Known Architectural Gaps Registry" sections immediately after
R0033 freezes, before opening R0034.
