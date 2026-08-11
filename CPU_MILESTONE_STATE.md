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

**R0039** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0038_CPU_Move_Displacement_Write** (2026-08-12,
commits `e0a3c61` feature + `9a50d3c` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0038)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2660 total checks (814 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0038) — hardware not yet available. Every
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

No new ADR has been required since R0006 (33 consecutive Releases,
R0006 through R0038, each reasoned fresh against Manifest Sec 7.5's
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

Addressing-mode / instruction-set gaps, current as of R0038:

- **Plain Address Register Indirect, Postincrement, and Predecrement
  addressing for MOVE are all FULLY COMPLETE** (R0025-R0036, full
  read/write x byte/word/long matrices, twelve cells total).
- **Displacement addressing `(d16,An)`, MC68000 mode 101 — `.L` size,
  BOTH directions, is now implemented** (R0037 read, R0038 write). The
  byte/word second wave (`MOVE.B/W (d16,An),Dn` and
  `MOVE.B/W Dn,(d16,An)`) is NOT yet implemented. Natural next release
  (R0039): `MOVE.B/W (d16,An),Dn` (the read-direction byte/word second
  wave), mirroring R0025→R0027's own exact pattern (the `.L`-size
  mechanism's own first byte/word extension). Expect a "first byte-
  sized Release in its own family" shape (per the precedent that such
  Releases DO tend to introduce new machinery, e.g. R0027's own
  am_memory_read8/write8, R0031's own A7 exception) - confirm fresh,
  do not assume "no new mechanism" just because R0037/R0038 both
  found that for their own combinations.
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110** — not yet
  implemented; needs Displacement's own extension-word-decoding
  machinery plus a second register field (Xn, itself sized/signed by
  its own extension-word bits) - a further new mechanism.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; simpler than Displacement/Indexed
  (no An involved at all, the extension word(s) directly ARE the
  address) but still a new mechanism.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; combines Displacement's own extension-word
  arithmetic with `pc` instead of `An` as the base.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves,
  no Memory indirection at all.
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
- `predecrement_byte_amount(reg)` (R0035, reused R0036) — correctly
  returns 2 for `reg==7`, 1 otherwise, proven correct on BOTH read and
  write-back sides for PREDECREMENT.
- Displacement addressing has NO A7 byte-size exception at all (An is
  only ever READ, never written back, on EITHER direction as of
  R0037/R0038) — confirmed explicitly, not merely assumed by omission.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write.
  `read_address_register` has now been reused UNCHANGED across FOUR
  addressing-mode mechanisms and both directions of Displacement;
  `write_address_register` across the three auto-modifying ones only
  (Displacement never calls it).
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — deliberately SEPARATE, same-shaped, same-magnitude
  helpers for the two opposite auto-modifying mechanisms' own A7
  exceptions, each REUSED UNCHANGED across its own mechanism's read
  and write sides. Displacement addressing has NO such exception.
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020) now has THREE distinct downstream data-flow roles across
  this project's history: branch target (Bcc/DBcc), source-address
  computation (R0037), and destination-address computation (R0038).
  R0037's own `int64_t`-widen-then-truncate signed-arithmetic idiom
  (from `handle_bra`) is the correct pattern for any future signed,
  data-dependent address-computation arithmetic (Indexed's own Xn
  index register value, PC-relative's own displacement, and R0039's
  own byte/word forms).
- Two-sided partial-width write idiom (R0009, reused throughout) —
  narrow-width writes preserve the destination's stale upper bits;
  narrow-width reads use "widen-for-flags-only" for N/Z. Expected to
  combine with the extension-word/sign-extension mechanism for the
  first time in R0039.
- Handler-initiated Memory write discipline (R0022, reused throughout)
  — compute address/value into locals, attempt the access, commit to
  `cpu`/`memory` only on success; local `const`-discard idiom for the
  shared handler typedef.
- Two-step fallible-operation discipline (R0037, reapplied R0038 with
  the second step as a WRITE instead of a READ): when a handler has
  MORE THAN ONE fallible Memory access, each failure point must be
  tested SEPARATELY with a full `memcmp` (on `cpu` alone for a read-
  then-read handler; on BOTH `cpu` and `memory` when either step is a
  write), confirming nothing commits until ALL operations succeed.
- MATCH/MASK-derivation discipline, sharpened in R0038: different
  opcode FIELDS have different PLACE VALUES (source mode: bits 5-3,
  step=`0x8`; destination mode: bits 8-6, step=`0x40`) - a step size
  correct for one field must NEVER be reused for a different field
  without re-deriving from that field's own actual bit position. This
  generalizes R0023's own MASK-derivation lesson (fix the complete
  variant field, wildcard only what varies) to MATCH-value arithmetic
  specifically. Caught during R0038's own Gate 0, before any code was
  written.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) — never
  a shared/branching handler deciding dispatch at runtime.
- Ground-truth citation discipline (R0027, extended R0037): a Musashi
  opcode-table row's own label does not by itself reveal source vs
  destination — decode the bits and cross-check against an
  independently-known-correct anchor. When a web-mediated fetch of a
  fixed-width table produces an internally-inconsistent bit-string,
  suspect a TRANSCRIPTION artifact first and escalate to fetching the
  raw source directly (`curl` + `grep`) before concluding the
  underlying claim is wrong.
- Order-of-operations proof idiom (R0029/R0033): when an addressing
  mode's own defining fact is WHEN a side effect happens relative to
  the Memory access, prove it with a single test using DISTINCT poison
  values at the two candidate addresses.
- Non-collision-against-siblings idiom (R0026 onward): whenever a new
  addressing-mode row is added alongside N already-real sibling rows
  for the same destination-mode/mnemonic pairing, test that EVERY
  existing sibling's own real opcode still decodes to its own real
  effect. R0037 and R0038 are this project's first two THREE-sibling
  checks (one per direction); expect this count to keep growing.
- Naming-clarity-over-value-reuse precedent (R0033, honored in
  R0035/R0036): do not reuse a helper across two DIFFERENT mechanisms
  just because their computed VALUES happen to coincide - reuse is
  justified by matching SEMANTIC ROLE, not numeric coincidence. DO
  reuse a helper across the read/write sides of the SAME mechanism.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern (R0025/R0029/R0033/R0037 vs
  R0026/R0030/R0034/R0038): the FIRST instruction in a new addressing-
  mode mechanism introduces new correctness-critical machinery; the
  instruction completing that mechanism's own minimal read/write pair
  typically does not - confirmed six times now. R0039, as a "first
  byte-sized Release in its own family" (not a plain mirror), is
  EXPECTED to break this specific sub-pattern and introduce something
  new, per R0027/R0031's own precedent for byte-sized second waves -
  confirm fresh during R0039's own Gate 0.
- Test-authoring self-check (R0037): always confirm a test's own
  target address stays within `AM_MEMORY_INTERIM_SIZE` (1024 bytes)
  when using a large data-dependent offset - a "realistic" 68000-scale
  displacement can silently exceed this project's own deliberately
  small interim backing store.

## Next Atomic Action

Open Gate 0 for **R0039**: research and plan `MOVE.B (d16,An),Dn` and
`MOVE.W (d16,An),Dn` — Displacement addressing's own byte/word second
wave for the READ direction, mirroring R0025→R0027's own exact pattern
(the `.L`-size mechanism's own first byte/word extension). Derive the
encoding by substituting the byte/word size markers into R0037's own
already-verified `.L` formula (`0x2028`) — the same algebra R0027/
R0031/R0035 each already used for their own mechanism's byte/word read
waves. Cross-check against Musashi's own raw table source (fetch
directly, per the now-established discipline) for the general
`move 8 d .`/`move 16 d .` catch-all rows' own legend, confirming
displacement remains a legal source letter at these sizes (expected,
mirroring R0027's/R0031's/R0035's own findings that the READ direction
is never specifically named).

Key research question Gate 0 must resolve explicitly, not assume
either way: does this "byte/word second wave for a NEW (fourth)
addressing mechanism" introduce genuinely new machinery, the way
R0027 (am_memory_read8/write8) and R0031 (the A7 byte-size exception)
each did for THEIR OWN mechanism's first byte-sized Release? The
current expectation, reasoned from what's already proven: NO new
Memory primitive is needed (am_memory_read8/read16 already exist since
R0027/R0004), and NO A7 exception applies (Displacement has none at
any size, confirmed R0037/R0038) — so the combination may turn out to
need only R0037's own extension-word/sign-extension mechanism plus
R0009's own two-sided partial-width write idiom, jointly exercised for
the first time. Confirm this explicitly rather than assuming either
"of course it's new" (R0027/R0031's own precedent) or "of course it's
not" (R0037/R0038's own recent streak) — reason from the actual facts.

Proceed through Gate 1-5 exactly as R0025-R0038 each did, including
non-collision tests against R0027's/R0031's/R0035's own already-real
`MOVE.B/W (An),Dn` / `(An)+,Dn` / `-(An),Dn` sibling rows at each size
once proven (a THREE-sibling check per size, matching R0037's own
shape). Update this file's "Active Release" and "Known Architectural
Gaps Registry" sections immediately after R0039 freezes, before
opening R0040. Continue this loop without stopping to report until the
entire CPU Architecture milestone is complete.
