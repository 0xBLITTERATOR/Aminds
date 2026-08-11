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

**R0040** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0039_CPU_Move_Displacement_Byte_Word**
(2026-08-12, commits `64a53a3` feature + `c9f05b5` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0039)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2740 total checks (894 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0039) — hardware not yet available. Every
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

No new ADR has been required since R0006 (34 consecutive Releases,
R0006 through R0039, each reasoned fresh against Manifest Sec 7.5's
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

Addressing-mode / instruction-set gaps, current as of R0039:

- **Plain Address Register Indirect, Postincrement, and Predecrement
  addressing for MOVE are all FULLY COMPLETE** (R0025-R0036, full
  read/write x byte/word/long matrices, twelve cells total).
- **Displacement addressing `(d16,An)`, MC68000 mode 101 — the READ
  direction is now COMPLETE at every size** (R0037 `.L`, R0039
  `.B`/`.W`). The WRITE direction's own byte/word second wave
  (`MOVE.B/W Dn,(d16,An)`) is NOT yet implemented — only `.L` write
  exists (R0038). Natural next release (R0040):
  `MOVE.B/W Dn,(d16,An)`, mirroring R0026→R0028's own pattern (the
  write-direction mechanism's own byte/word second wave). Completing
  this would close the FULL read/write x byte/word/long matrix for
  Displacement addressing — the FOURTH mechanism to reach this state,
  after plain indirect, postincrement, and predecrement.
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110** — not yet
  implemented; needs Displacement's own extension-word-decoding
  machinery plus a second register field (Xn, itself sized/signed by
  its own extension-word bits) - a further new mechanism.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; simpler than Displacement/Indexed
  (no An involved at all) but still a new mechanism.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; combines Displacement's own extension-word
  arithmetic with `pc` instead of `An` as the base.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory
  addressing, any combination)** — explicitly excluded by every
  plain-indirect/postincrement/predecrement Release's own mask; proven
  by dedicated regression tests but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA (Dn/An-source into An-direct) is implemented for
  all three sizes as part of the original Dn,Dn family (R0008/R0009);
  the reverse (An-direct as SOURCE) is not.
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
- Displacement addressing has NO A7 byte-size exception at all, at any
  size, on either direction (An is only ever READ, never written back)
  — confirmed explicitly across R0037/R0038/R0039.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write.
  `read_address_register` reused UNCHANGED across four addressing-mode
  mechanisms and all three Displacement Releases so far;
  `write_address_register` across the three auto-modifying mechanisms
  only.
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — deliberately SEPARATE, same-shaped helpers, each
  REUSED UNCHANGED across its own mechanism's read and write sides.
  Displacement addressing needs neither, confirmed at all three sizes
  now (R0037/R0038/R0039).
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020) now has THREE distinct downstream data-flow roles: branch
  target, source-address computation, destination-address computation
  - all reusing the identical primitive and failure discipline.
  R0037's own `int64_t`-widen-then-truncate signed-arithmetic idiom
  reapplies unchanged at every width tried so far (.L/.B/.W).
- Two-sided partial-width write idiom (R0009) — now combined with the
  extension-word/sign-extension mechanism for the first time (R0039),
  confirmed to combine cleanly with no interaction effects.
- Handler-initiated Memory write discipline (R0022) — compute
  address/value into locals, attempt the access, commit to
  `cpu`/`memory` only on success.
- Two-step fallible-operation discipline (R0037, reapplied R0038/R0039
  at narrower widths and with a write as the second step) — when a
  handler has MORE THAN ONE fallible Memory access, each failure point
  must be tested SEPARATELY with a full `memcmp`.
- MATCH/MASK-derivation discipline, sharpened in R0038: different
  opcode FIELDS have different PLACE VALUES (source mode: bits 5-3,
  step=`0x8`; destination mode: bits 8-6, step=`0x40`) - a step size
  correct for one field must NEVER be reused for a different field
  without re-deriving from that field's own actual bit position.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline (R0027, extended R0037): decode
  bits and cross-check against an independently-known-correct anchor;
  when a web-mediated fetch of a fixed-width table produces an
  internally-inconsistent bit-string, suspect a TRANSCRIPTION artifact
  first and escalate to fetching the raw source directly.
- Order-of-operations proof idiom (R0029/R0033).
- Non-collision-against-siblings idiom, now up to FOUR three-sibling
  checks (R0037 `.L` read, R0038 `.L` write, R0039 `.B`/`.W` read x2)
  — expect this count to keep growing as more addressing modes
  accumulate for MOVE.
- Naming-clarity-over-value-reuse precedent (R0033, honored
  throughout): don't reuse a helper across DIFFERENT mechanisms just
  because values coincide; DO reuse across the read/write sides of the
  SAME mechanism.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern, WITH the important R0039 refinement: the
  determining factor for whether a Release introduces new machinery is
  never "which numbered slot in the sequence" (first/mirror/byte-word-
  wave) - it's whether THIS SPECIFIC mechanism has an ACTUAL UNMET
  NEED at THIS SPECIFIC width/direction, checked fresh every time.
  R0027/R0031 needed new machinery at byte size (new Memory primitive,
  real A7 exception); R0039 didn't, because Displacement addressing
  had no equivalent unmet need. Never assume from the shape of the
  precedent alone.
- Test-authoring self-check (R0037): always confirm a test's own
  target address stays within `AM_MEMORY_INTERIM_SIZE` (1024 bytes)
  when using a large data-dependent offset.

## Next Atomic Action

Open Gate 0 for **R0040**: research and plan `MOVE.B Dn,(d16,An)` and
`MOVE.W Dn,(d16,An)` — Displacement addressing's own write-direction
byte/word second wave, mirroring R0026→R0028's own pattern (the write
mechanism's own byte/word extension). Derive the encoding by
substituting the byte/word size markers into R0038's own already-
verified `.L` write formula (`0x2140`) — the same algebra R0028/R0032/
R0036 each used for their own mechanism's write-direction byte/word
waves. Cross-check against Musashi's own raw table source: the
`move 8 di d`/`move 16 di d` rows were ALREADY fetched and confirmed
explicitly named during R0039's own Gate 0 research (see
`releases/R0039_CPU_Move_Displacement_Byte_Word/specs/
move_di_dn_semantics_bw.md`) — reuse that finding rather than
re-fetching, but still independently verify the concrete MATCH values
against it.

Key research question Gate 0 must resolve explicitly: does this
Release (a byte/word second wave for the WRITE direction of a
mechanism whose READ-direction byte/word wave, R0039, needed no new
machinery) also need nothing new? Reasoned in advance from what's
already proven: `am_memory_write8` exists since R0028, no A7 exception
applies to Displacement addressing at any width/direction (confirmed
R0037/R0038/R0039) - so the expected answer is "no new mechanism," a
three-way combination of R0038's own write-path-plus-extension-word
mechanism, `am_memory_write8`/`write16` (both already existing), and
R0028's own two-sided partial-width write idiom (source-side
narrowing). Confirm this explicitly during R0040's own Gate 0 rather
than skip the check because the answer seems obvious - the same
"reason the facts, don't assume from precedent shape" discipline R0039
established.

Completing R0040 closes the FULL read/write x byte/word/long matrix
for Displacement addressing - the fourth addressing-mode mechanism to
reach this state. Proceed through Gate 1-5 exactly as R0025-R0039 each
did, including non-collision tests against R0028's/R0032's/R0036's own
already-real `MOVE.B/W Dn,(An)` / `Dn,(An)+` / `Dn,-(An)` sibling rows
at each size (the fifth and sixth three-sibling checks in this
project). Update this file's "Active Release" and "Known Architectural
Gaps Registry" sections immediately after R0040 freezes, before
opening R0041. Continue this loop without stopping to report until the
entire CPU Architecture milestone is complete.
