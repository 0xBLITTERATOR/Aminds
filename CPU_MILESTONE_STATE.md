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

**R0038** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0037_CPU_Move_Displacement** (2026-08-12,
commits `37358a0` feature + `202b108` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0037)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2616 total checks (770 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0037) — hardware not yet available. Every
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

No new ADR has been required since R0006 (32 consecutive Releases,
R0006 through R0037, each reasoned fresh against Manifest Sec 7.5's
bar and found not to cross an existing boundary) - notably including
R0037, which was explicitly flagged in this file's own prior version
as a strong candidate to break the streak (the project's first
extension-word-as-address-computation-input mechanism) and was
reasoned through fresh rather than defaulted either way; see
`releases/R0037_CPU_Move_Displacement/docs/README.md` for the full
argument. This streak is tracked, not assumed — every future Release
re-evaluates the question on its own facts.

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

Addressing-mode / instruction-set gaps, current as of R0037:

- **Plain Address Register Indirect, Postincrement, and Predecrement
  addressing for MOVE are all FULLY COMPLETE** (R0025-R0036, full
  read/write x byte/word/long matrices, twelve cells total).
- **Displacement addressing `(d16,An)`, MC68000 mode 101 — READ
  direction, `.L` size only, is now implemented** (R0037,
  `MOVE.L (d16,An),Dn`). The write direction (`MOVE.L Dn,(d16,An)`)
  and the byte/word second wave (`MOVE.B/W (d16,An),Dn` and
  `MOVE.B/W Dn,(d16,An)`) are NOT yet implemented. Natural next
  release (R0038): `MOVE.L Dn,(d16,An)`, mirroring R0025→R0026's own
  exact "read direction first, write direction second" pattern -
  expected to be a pure combination of R0026's own write-path
  discipline and R0037's own extension-word-read-then-sign-extend-
  then-add mechanism, no new mechanism of its own (the same "no new
  mechanism" finding R0026/R0030/R0034 each already reached for their
  own mechanism's write-direction release).
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110** — not yet
  implemented; needs Displacement's own extension-word-decoding
  machinery plus a second register field (Xn, itself sized/signed by
  its own extension-word bits) - a further new mechanism once
  Displacement's own matrix is further along.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; simpler than Displacement/Indexed
  (no An involved at all, the extension word(s) directly ARE the
  address) but still a new mechanism (fixed-address effective-address
  computation, no register read at all).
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
  only ever READ, never written back) — confirmed explicitly in R0037,
  not merely assumed by omission.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write.
  `read_address_register` has now been reused UNCHANGED across FOUR
  addressing-mode mechanisms (plain indirect, postincrement,
  predecrement, displacement); `write_address_register` across the
  three auto-modifying ones. Expected to be reused again for R0038's
  own write direction.
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — deliberately SEPARATE, same-shaped, same-magnitude
  helpers for the two opposite auto-modifying mechanisms' own A7
  exceptions, each REUSED UNCHANGED across its own mechanism's read
  and write sides. Displacement addressing has NO such exception (no
  auto-modifying side effect at all) - confirmed this does not apply
  to R0037/R0038, not merely absent by omission.
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020, reused by Bcc/DBcc for branch targets and now by R0037
  for address computation) — a single Memory primitive with (at least)
  two distinct downstream data-flow roles across this project's
  history. Any FUTURE addressing mode consuming its own extension
  word (Indexed, absolute, PC-relative, immediate) should reuse this
  same primitive and the same non-partial-update-on-failure discipline
  R0037 reapplied, not reinvent it.
  R0037's own `int64_t`-widen-then-truncate signed-arithmetic idiom
  (from `handle_bra`) is the correct pattern for any future signed,
  data-dependent address-computation arithmetic (Indexed's own Xn
  index register value, PC-relative's own displacement).
- Two-sided partial-width write idiom (R0009, reused throughout) —
  narrow-width writes preserve the destination's stale upper bits;
  narrow-width reads use "widen-for-flags-only" for N/Z.
- Handler-initiated Memory write discipline (R0022, reused throughout)
  — compute address/value into locals, attempt the access, commit to
  `cpu`/`memory` only on success; local `const`-discard idiom for the
  shared handler typedef.
- Two-step fallible-read discipline (R0037, new this Release): when a
  handler has MORE THAN ONE fallible Memory access (e.g. an extension-
  word read followed by a data read), each failure point must be
  tested SEPARATELY with a full `memcmp`, confirming `cpu` is
  completely unmodified regardless of WHICH read fails, and confirming
  that a successful first read does not itself commit any partial
  state before the second read also succeeds.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) — never
  a shared/branching handler deciding dispatch at runtime.
- MASK-derivation discipline (R0023's own critical lesson): for any
  "N separate rows, one per enumerated variant" family, MASK must fix
  the COMPLETE variant-selector field and wildcard ONLY the field(s)
  varying within one row's own instances — always re-derive from the
  actual bit-layout table, never pattern-match a prior instruction's
  mask shape.
- Ground-truth citation discipline (R0027's own finding, reused and
  extended in R0037): a Musashi opcode-table row's own label does not
  by itself reveal which operand is source vs destination — decode the
  bit pattern and cross-check the resulting MATCH value against an
  independently-known-correct anchor before citing it. R0037 further
  established: when a web-mediated fetch of a fixed-width/monospace
  table produces a bit-string that doesn't reconcile against known-good
  anchors, don't assume the CLAIM is wrong — first suspect a
  TRANSCRIPTION/formatting artifact of the AI-mediated conversion, and
  escalate to fetching the raw source directly (e.g. `curl` + `grep`)
  before concluding either way.
- Order-of-operations proof idiom (R0029/R0033): when an addressing
  mode's own defining fact is WHEN a side effect happens relative to
  the Memory access, prove it with a single test using DISTINCT poison
  values at the two candidate addresses.
- Non-collision-against-siblings idiom (R0026 onward, now including
  R0037): whenever a new addressing-mode row is added alongside N
  already-real sibling rows for the same destination-mode/mnemonic
  pairing, test that EVERY existing sibling's own real opcode still
  decodes to its own real effect. R0037 is the first Release needing a
  THREE-sibling check (plain indirect + postincrement + predecrement);
  expect this count to keep growing as more addressing modes
  accumulate for MOVE.
- Naming-clarity-over-value-reuse precedent (R0033, honored in
  R0035/R0036): do not reuse a helper across two DIFFERENT mechanisms
  just because their computed VALUES happen to coincide - reuse is
  justified by matching SEMANTIC ROLE, not numeric coincidence. DO
  reuse a helper across the read/write sides of the SAME mechanism.
  Verify mechanically (grep for cross-calls) during Gate 4, not just
  by inspection.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern (R0025/R0029/R0033/R0037's own docs): the
  FIRST instruction in a new addressing-mode mechanism introduces new
  correctness-critical machinery; the instruction completing that
  mechanism's own minimal read/write pair typically does not. R0038
  (the expected write-direction mirror of R0037) is predicted, per
  this pattern, to introduce no new mechanism of its own - confirm
  this fresh during R0038's own Gate 0 rather than assume it.
- Test-authoring self-check: R0037's own "positive displacement" test
  initially used an out-of-Memory-bounds poison address (the 1024-byte
  interim store can't reach a +32767 displacement from a low base) -
  the poison write itself silently failed, and the test failed
  correctly on first run. Fixed by choosing an in-bounds positive
  displacement instead. Worth remembering for any FUTURE test
  involving a large data-dependent offset: always confirm the target
  address stays within `AM_MEMORY_INTERIM_SIZE` (1024 bytes), don't
  assume a "realistic" 68000-scale offset is automatically safe against
  this project's own deliberately small interim backing store.

## Next Atomic Action

Open Gate 0 for **R0038**: research and plan `MOVE.L Dn,(d16,An)` —
Displacement addressing's own write direction, mirroring R0025→R0026's
exact pattern (the reverse direction of the mechanism's first
instruction). Encoding: substitute destination mode `101` for R0026's
own already-verified destination mode `010` in its `0x2080` formula
(the mirror-image substitution of R0037's own read-direction change),
expected `MASK=0xF1F8`, expected `MATCH=0x2080 + (0b101-0b010)*8 =
0x2080 + 0x18 = 0x2098` — verify this algebraically AND against
Musashi's own raw table source (fetched directly, per R0037's own
established discipline) before trusting it; per R0034's own finding for
predecrement's write direction, this direction is likely to be an
EXPLICITLY-NAMED Musashi row this time (`move 32 di d` at the SOURCE
column position, i.e. read the row's own dest/source convention
carefully per R0027's finding), unlike R0037's own unnamed read
direction — do not assume, confirm.

Key research question Gate 0 must resolve: does the destination-mode
version of Displacement addressing need its own new mechanism, or is
it a pure combination of R0026's own handler-initiated-write discipline
and R0037's own extension-word-read-then-sign-extend-then-add
computation (now applied to the DESTINATION address instead of the
source)? Per the "first vs mirror" pattern (R0026/R0030/R0034 each
already confirmed no new mechanism for their own write-direction
release), the expected answer is "no new mechanism," but this must be
confirmed fresh, not assumed. Two sequential fallible operations will
again apply, but this time the SECOND one is a WRITE (not a read) -
confirm the same non-partial-update discipline still holds (extension
word read succeeds, but the write fails: cpu AND memory both left
completely unmodified, pc NOT advanced).

Proceed through Gate 1-5 exactly as R0025-R0037 each did, including
non-collision tests against R0026's own already-real
`MOVE.L Dn,(An)` (mode 010) and R0030's own already-real
`MOVE.L Dn,(An)+` (mode 011) and R0034's own already-real
`MOVE.L Dn,-(An)` (mode 100) sibling rows once `.L` write is proven -
this will be the SECOND three-sibling non-collision check in the
project (after R0037's own read-direction one). Update this file's
"Active Release" and "Known Architectural Gaps Registry" sections
immediately after R0038 freezes, before opening R0039. Continue this
loop without stopping to report until the entire CPU Architecture
milestone is complete.
