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

**R0044** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0043_CPU_Move_Indexed_Byte_Word** (2026-08-12,
commits `b19ba71` feature + `5e1d3b8` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0043)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3039 total checks (1193 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0043) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (38 consecutive Releases,
R0006 through R0043).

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

Addressing-mode / instruction-set gaps, current as of R0043:

- **FOUR addressing-mode mechanisms are FULLY COMPLETE for MOVE**:
  plain Address Register Indirect (R0025-R0028), Postincrement
  (R0029-R0032), Predecrement (R0033-R0036), Displacement
  (R0037-R0040).
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110 — the READ
  direction is now COMPLETE at every size** (R0041 `.L`, R0043
  `.B`/`.W`). The WRITE direction's own byte/word wave is NOT yet
  implemented — only `.L` write exists (R0042). Natural next release
  (R0044): `MOVE.B/W Dn,(d8,An,Xn)`, mirroring R0026→R0028's own
  pattern. Completing this would close the FULL read/write ×
  byte/word/long matrix for Indexed addressing — the FIFTH mechanism
  to reach this state. Expected encoding: `MASK=0xF1F8`,
  `MATCH=0x1180` (byte), `MATCH=0x3180` (word) — ALREADY independently
  derived and confirmed during R0041's own AND R0043's own Gate 0
  research (Musashi's own explicitly-named `move 8 ix d`/`move 16 ix
  d` rows) - reuse this finding, but still re-verify before committing.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; no base or index register at all -
  a genuinely different mechanism. A viable alternative to continuing
  Indexed's own write-direction byte/word wave if a breadth-first
  sequencing is preferred - not yet decided.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; `(d16,PC)` and `(d8,PC,Xn)` would each reuse
  already-proven machinery with `pc` instead of `An` as the base.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory)** —
  explicitly excluded by every mask so far; proven by regression tests
  but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA implemented (R0008/R0009); the reverse (An-direct
  as SOURCE) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  — MOVE is the only mnemonic with any memory-addressing-mode coverage
  so far. Expected to be the single largest remaining body of work in
  the milestone; a future Gate 0 should explicitly weigh "finish every
  MOVE addressing mode first" against "start giving ADD/SUB/CMP/AND/
  OR/EOR their own <ea> support now" - not yet decided. Given the
  milestone is now deep into MOVE's own fifth addressing mechanism
  (five mechanisms, ~43 releases), this sequencing question is
  becoming increasingly material and should be revisited explicitly
  at the next natural decision point (e.g. once Indexed addressing's
  own matrix is fully closed, R0044).
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0043.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles.
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) —
  confirmed to combine cleanly with Indexed addressing's own
  three-term sum (R0043), zero interaction-effect bugs.
- MATCH/MASK-derivation discipline: TWO DISTINCT substitution kinds
  used throughout this project - (a) simple top-nibble-only size-
  marker substitution for byte/word waves (R0027/R0031/R0035/R0039/
  R0043), and (b) dest/source-mode-FIELD step arithmetic for new
  addressing-mode rows (R0029/R0033/R0037/R0038/R0041/R0042, step
  sizes 0x8 for source-mode-field, 0x40 for dest-mode-field) - always
  identify which kind applies before deriving a new MATCH value.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) - an
  internally-branching HANDLER does not violate this.
- Ground-truth citation discipline - for a genuinely novel/complex
  bit-field layout, cross-check against TWO independent sources.
- Directed-failure contrast test idiom (R0041, reused R0043) - prove a
  large-magnitude fact via a DELIBERATE, EXPECTED failure.
- Non-collision-against-siblings idiom - now includes distinct sibling
  SETS per size (the `.L`-size set: R0025/R0029/R0033/R0037/R0038; the
  byte/word-size set: R0027/R0031/R0035/R0039) - always confirm which
  set applies to a given Release's own size before writing non-
  collision tests, don't assume the `.L`-size siblings transfer to
  byte/word Releases or vice versa.
- "Reuse findings, but re-verify before trusting" - established R0042,
  reused R0043's own Gate 0 (reusing R0041's own write-direction
  byte/word MATCH derivation, 0x1180/0x3180, without re-deriving from
  scratch, while still confirming it before committing to code).
- Direction-vs-mechanism distinction (R0042's own docs) - new
  machinery tracks the MECHANISM (present at a mechanism's own FIRST
  instruction and, separately, at a mechanism's own FIRST BYTE-SIZED
  instruction if that width has its own real hardware-specific
  behavior), never the DIRECTION alone.
- Test-authoring self-check (R0037): confirm test addresses stay
  within `AM_MEMORY_INTERIM_SIZE` (1024 bytes).

## Next Atomic Action

Open Gate 0 for **R0044**: research and plan `MOVE.B Dn,(d8,An,Xn)`
and `MOVE.W Dn,(d8,An,Xn)` — Indexed addressing's own write-direction
byte/word wave, mirroring R0026→R0028's own pattern. Expected encoding
(`MASK=0xF1F8`, `MATCH=0x1180`/`0x3180`) was ALREADY independently
derived and confirmed during R0041's own AND R0043's own Gate 0
research (Musashi's own explicitly-named `move 8 ix d`/`move 16 ix d`
rows) — reuse this finding, but re-verify before committing to code,
per the now-established "reuse findings, re-verify before trusting"
discipline (R0042/R0043).

Key research question Gate 0 must resolve explicitly: does this
Release need any new mechanism? Expected answer, per the direction-
vs-mechanism distinction (confirmed six-for-six for prior mechanisms'
own write-direction Releases, and now once for Indexed specifically
via R0042): NO — a combination of R0028's own source-side narrowing
idiom, R0042's own extension-word-decode-plus-three-term-sum
computation (applied to the destination address), and
`am_memory_write8`/`write16` (already existing). Confirm this
explicitly rather than skipping the check.

Completing R0044 would close the FULL read/write × byte/word/long
matrix for Indexed addressing — the FIFTH addressing-mode mechanism to
reach this state, after plain indirect, postincrement, predecrement,
and Displacement. Non-collision testing: at each size, check against
R0028's, R0032's, R0036's, and R0040's own already-real
`MOVE.B/W Dn,(An)` / `Dn,(An)+` / `Dn,-(An)` / `Dn,(d16,An)` sibling
rows — the write-direction byte/word sibling set (distinct from
R0027/R0031/R0035/R0039's own read-direction byte/word set).

**Also revisit explicitly at this decision point** (per the Known
Architectural Gaps Registry's own note above): whether to continue
completing every remaining MOVE addressing mode (absolute, PC-
relative, immediate) before starting any non-MOVE instruction family's
own `<ea>` support, or to begin breadth-first work on ADD/SUB/CMP/AND/
OR/EOR's own addressing-mode coverage now that MOVE has proven the
mechanism five times over. This is a genuine sequencing judgment call
for R0044's own Gate 0 to make explicitly and record, not silently
default either way.

Proceed through Gate 1-5 exactly as R0025-R0043 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0044 freezes, before opening R0045.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
