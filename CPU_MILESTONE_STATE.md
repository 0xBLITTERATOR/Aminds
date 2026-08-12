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

**R0043** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0042_CPU_Move_Indexed_Write** (2026-08-12,
commits `c12b660` feature + `0cbf7fa` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0042)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2935 total checks (1089 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0042) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (37 consecutive Releases,
R0006 through R0042).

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

Addressing-mode / instruction-set gaps, current as of R0042:

- **FOUR addressing-mode mechanisms are FULLY COMPLETE for MOVE**:
  plain Address Register Indirect (R0025-R0028), Postincrement
  (R0029-R0032), Predecrement (R0033-R0036), Displacement
  (R0037-R0040).
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110 — `.L` size,
  BOTH directions, is now implemented** (R0041 read, R0042 write). The
  byte/word waves (`MOVE.B/W (d8,An,Xn),Dn` and
  `MOVE.B/W Dn,(d8,An,Xn)`) are NOT yet implemented. Natural next
  release (R0043): `MOVE.B/W (d8,An,Xn),Dn` (the read-direction
  byte/word wave), mirroring R0025→R0027's own pattern and R0037→
  R0039's own pattern (Displacement's own analogous byte/word wave).
  Per R0039's own precedent (Displacement's byte/word wave needed NO
  new mechanism because the underlying Memory primitives and A7
  exceptions were already resolved at `.L` size), the EXPECTED finding
  here is likewise "no new mechanism" - `am_memory_read8` already
  exists (R0027), no A7 exception applies to Indexed addressing at any
  width (confirmed R0041/R0042, same as Displacement) - but confirm
  this explicitly during R0043's own Gate 0, per the now-established
  "reason the facts, don't assume from a same-shaped precedent" rule
  R0039 itself introduced.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; no base or index register at all -
  a genuinely different mechanism (fixed-address effective-address
  computation). A viable alternative to continuing Indexed's own
  byte/word wave if a breadth-first sequencing is preferred - not yet
  decided, revisit if useful.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; `(d16,PC)` and `(d8,PC,Xn)` would each reuse
  already-proven machinery (Displacement's/Indexed's own extension-
  word handling) with `pc` instead of `An` as the base.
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
  OR/EOR their own <ea> support now" - not yet decided.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0042.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles
  (source base, destination base, index register).
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — not applicable to Displacement or Indexed.
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020) — FOUR distinct downstream roles: branch target, atomic-
  value source/destination address computation, and sub-field-decoded
  computation (Indexed's own brief extension word).
- The `int64_t`-widen-then-truncate signed-arithmetic idiom
  (`handle_bra`, R0020) — proven to generalize from two-term to
  three-term sums with zero modification to the idiom itself.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — not
  yet combined with Indexed addressing's own three-term sum; expected
  to combine cleanly at R0043, per R0039's own precedent of combining
  it cleanly with Displacement's own extension-word mechanism.
- Handler-initiated Memory write discipline (R0022).
- Two-step (and potentially more) fallible-operation discipline
  (R0037) — each failure point tested separately with full `memcmp`.
- MATCH/MASK-derivation discipline, sharpened R0038: different opcode
  FIELDS have different PLACE VALUES - re-derive step sizes from the
  actual bit position, never reuse across fields. For BYTE/WORD size
  waves specifically, the substitution is always the SIMPLER top-
  nibble-only substitution (R0027/R0031/R0035/R0039's own shape), not
  the dest/source-mode-field step arithmetic - keep these two
  substitution kinds distinct.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) - an
  internally-branching HANDLER does not violate this; ADR-0007 governs
  handler SELECTION, not a selected handler's own internal data flow
  (established explicitly R0041, reusable citation for any future
  handler with its own internal conditionals).
- Ground-truth citation discipline (R0027, extended R0037/R0041) -
  for a genuinely novel/complex bit-field layout, cross-check against
  TWO independent sources (opcode table AND a working reference
  emulator's own CPU-core C source) before implementing.
- Directed-failure contrast test idiom (R0041) - prove a large-
  magnitude fact via a DELIBERATE, EXPECTED failure when this
  project's own small 1024-byte interim Memory can't positively
  demonstrate it otherwise.
- Non-collision-against-siblings idiom - now includes TWO four-sibling
  checks (R0041 read, R0042 write). R0043 (Indexed's own byte/word
  read wave) will need a four-sibling check AT EACH SIZE (mirroring
  R0039's own dual four-... actually three-sibling checks at each
  size for Displacement) - re-confirm the exact sibling count fresh,
  since Indexed's own byte/word wave checks against R0027/R0031/R0035/
  R0039's own byte/word siblings, a DIFFERENT set of four rows than
  the .L-size siblings R0041/R0042 checked against.
- Naming-clarity-over-value-reuse precedent (R0033).
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (PLANNED) then
  `docs(release): freeze RXXXX ...` (FROZEN). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern, with the DIRECTION-vs-MECHANISM
  distinction made explicit in R0042's own docs: new machinery tracks
  the MECHANISM (present at a mechanism's own FIRST instruction and,
  separately, at a mechanism's own FIRST BYTE-SIZED instruction if
  that width has its own real hardware-specific behavior), never the
  DIRECTION alone (read vs write mirrors have never independently
  needed new machinery in this project, six-for-six so far).
- Test-authoring self-check (R0037): confirm test addresses stay
  within `AM_MEMORY_INTERIM_SIZE` (1024 bytes).

## Next Atomic Action

Open Gate 0 for **R0043**: research and plan `MOVE.B (d8,An,Xn),Dn`
and `MOVE.W (d8,An,Xn),Dn` — Indexed addressing's own byte/word read
wave, mirroring R0025→R0027's own pattern (and R0037→R0039's own
analogous pattern for Displacement). Derive the encoding by
substituting the byte/word size markers into R0041's own already-
verified `.L` formula (`0x2030`) — the same simple top-nibble-only
substitution R0027/R0031/R0035/R0039 each already used (NOT the dest/
source-mode-field step arithmetic R0038 had to correct — keep these
two kinds of substitution distinct, per the Precedent Library's own
note above). Expected: `MASK=0xF1F8`, `MATCH=0x1030` (byte),
`MATCH=0x3030` (word) — derive and verify against Musashi's own raw
table (the general `move 8/16 d .` catch-all rows' own `x` legend
letter, already confirmed present at both sizes since R0039's own
Gate 0) before committing.

Key research question Gate 0 must resolve explicitly, not assume from
R0039's own same-shaped precedent alone: does Indexed addressing's own
byte-sized read wave need any new mechanism? Reasoned in advance from
what's already proven: `am_memory_read8` exists (R0027), no A7
exception applies to Indexed addressing at any width (confirmed
R0041/R0042) - so the expected answer is "no new mechanism," a
four-way combination of R0041's own extension-word-decode-plus-three-
term-sum mechanism, `am_memory_read8`/`read16` (already existing), and
R0009's own two-sided partial-width write idiom. Confirm this
explicitly rather than treating R0039's own conclusion (for a
DIFFERENT mechanism, Displacement) as automatically transferable to
Indexed addressing.

Non-collision testing: at each size, check against R0027's, R0031's,
and R0035's own already-real `MOVE.B/W (An),Dn` / `(An)+,Dn` /
`-(An),Dn` sibling rows, PLUS R0039's own already-real
`MOVE.B/W (d16,An),Dn` Displacement sibling rows - a FOUR-sibling
check at each size (mirroring R0041's own four-sibling check, but
against the byte/word-size sibling set, not the `.L`-size one).

Proceed through Gate 1-5 exactly as R0025-R0042 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0043 freezes, before opening R0044.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
