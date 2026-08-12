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

**R0042** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0041_CPU_Move_Indexed** (2026-08-12, commits
`33f17f5` feature + `305b5a9` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0041)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2880 total checks (1034 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0041) — hardware not yet available. Every
  Release's own `target/NOT_APPLICABLE.md` records this.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (36 consecutive Releases,
R0006 through R0041). This streak is tracked, not assumed — every
future Release re-evaluates the question on its own facts, INCLUDING
R0041 which was, by a wide margin, the most instruction-level-complex
Release since predecrement/displacement themselves and was still
reasoned through fresh rather than defaulted.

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

Addressing-mode / instruction-set gaps, current as of R0041:

- **FOUR addressing-mode mechanisms are FULLY COMPLETE for MOVE**:
  plain Address Register Indirect (R0025-R0028), Postincrement
  (R0029-R0032), Predecrement (R0033-R0036), Displacement
  (R0037-R0040) — each with its own full read/write × byte/word/long
  matrix.
- **Indexed addressing `(d8,An,Xn)`, MC68000 mode 110 — READ
  direction, `.L` size only, is now implemented** (R0041,
  `MOVE.L (d8,An,Xn),Dn`). The write direction and the byte/word waves
  are NOT yet implemented. Natural next release (R0042):
  `MOVE.L Dn,(d8,An,Xn)`, mirroring R0025→R0026's own exact
  "read direction first, write direction second" pattern, now applied
  to Indexed addressing. Expected encoding: MASK=0xF1F8,
  MATCH=`0x2180` — ALREADY independently confirmed during R0041's own
  Gate 0 research (decoded directly from Musashi's own explicitly-
  named `move 32 ix d` row; also cross-checked algebraically as
  `0x2140 + 0x40` from R0038's own dest-mode-step formula) - reuse
  this finding rather than re-deriving from scratch, but still
  independently re-verify before committing, per standing discipline.
  Expect a "no new mechanism" finding (pure combination of R0026's own
  write-path discipline + R0041's own extension-word-decode-plus-
  three-term-sum mechanism, applied to the destination address) -
  confirm fresh during R0042's own Gate 0, not assumed, per the
  "first vs mirror" pattern already confirmed six times for other
  mechanisms' own write-direction Releases.
- **Absolute short/long addressing — mode 111, register field
  000/001** — not yet implemented; simpler than Indexed (no base
  register, no index register - the extension word(s) directly ARE
  the address) but still a new mechanism. A viable alternative to
  R0042 if the write-direction mirror for Indexed is judged
  premature relative to completing more mechanisms breadth-first -
  this is a scope-sequencing judgment call, not yet made, revisit if
  R0042's own Gate 0 finds a reason to.
- **PC-relative addressing — mode 111, register field 010/011** — not
  yet implemented; `(d16,PC)` combines Displacement's own extension-
  word arithmetic with `pc` instead of `An` as the base; `(d8,PC,Xn)`
  combines THIS Release's own (R0041) index-decoding machinery the
  same way, with `pc` as the base instead of `An`.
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
  OR/EOR their own <ea> support now" as a genuine sequencing decision,
  not yet made.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0041 (Indexed's own confirmation covers BOTH the base AND
  index register roles).

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — `read_address_register` now reused
  UNCHANGED across FIVE addressing-mode mechanisms and THREE distinct
  call-site roles (source base, destination base, index register).
  This is the single most-reused piece of machinery in the project.
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — not applicable to Displacement or Indexed.
- The extension-word-read-at-pc-plus-2 primitive (`am_memory_read16`,
  BRA/R0020) — FOUR distinct downstream roles now: branch target,
  source-address computation (atomic d16), destination-address
  computation (atomic d16), and now sub-field-decoded computation
  (Indexed's own brief extension word, R0041). Any FUTURE addressing
  mode consuming its own extension word (absolute, PC-relative,
  immediate) should reuse this same read primitive and non-partial-
  update-on-failure discipline.
- The `int64_t`-widen-then-truncate signed-arithmetic idiom
  (`handle_bra`, R0020) — proven to generalize cleanly from a two-term
  sum (R0037's own base+displacement) to a three-term sum (R0041's own
  base+index+displacement) with no modification to the idiom itself,
  just one more addend.
- Two-sided partial-width write/narrowing idiom (R0009/R0028).
- Handler-initiated Memory write discipline (R0022).
- Two-step (and potentially more) fallible-operation discipline
  (R0037) — each failure point tested separately with full `memcmp`.
- MATCH/MASK-derivation discipline, sharpened R0038: different opcode
  FIELDS have different PLACE VALUES - re-derive step sizes from the
  actual bit position, never reuse across fields.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) - an
  internally-branching HANDLER (R0041's own index_is_an/index_is_long
  conditionals) does NOT violate this; ADR-0007 governs handler
  SELECTION (dispatch), not a selected handler's own internal data
  flow - this distinction was examined explicitly in R0041's own
  Gate 2/docs and should be cited directly (not re-derived) for any
  FUTURE handler with its own internal conditionals.
- Ground-truth citation discipline (R0027, extended R0037, R0041) -
  decode bits and cross-check against an independently-known-correct
  anchor; for a genuinely novel/complex bit-field layout (like
  Indexed's own brief extension word), cross-check against TWO
  independent sources (e.g. PRM prose AND a working reference
  emulator's own C source, not just the opcode table) before
  implementing - R0041 fetched Musashi's own `m68kcpu.h` directly for
  exactly this reason, not just `m68k_in.c`'s own opcode table.
- Directed-failure contrast test idiom (R0041, new this Release): when
  a fact can't be positively demonstrated within this project's own
  deliberately small 1024-byte interim Memory (e.g. "the full 32-bit
  register value is genuinely used, not just its low 16 bits"), prove
  it via a DELIBERATE, EXPECTED failure instead - same inputs except
  the one bit under test, where the "wrong" interpretation would
  succeed and the "right" one is expected to fail due to landing out
  of range. Reusable for any future test needing to prove a large-
  magnitude fact against this project's own small address space.
- Non-collision-against-siblings idiom - R0041 is this project's FIRST
  four-sibling check (against R0025/R0029/R0033/R0037). Expect a
  five-sibling check once Indexed's own write direction (R0042) adds a
  fifth already-real destination-mode row for a future mechanism's own
  non-collision test to check against, and expect the sibling count to
  keep growing for every future addressing mode added to MOVE.
- Naming-clarity-over-value-reuse precedent (R0033).
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (PLANNED) then
  `docs(release): freeze RXXXX ...` (FROZEN). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern - R0041 (Indexed's own first instruction)
  introduced substantially MORE new machinery than any prior "first"
  Release (extension-word sub-field decoding, three-term address sum,
  A7 aliasing at a new role) - confirming the pattern still holds but
  that its MAGNITUDE varies mechanism-by-mechanism, not just its
  presence/absence. R0042 (the expected write-direction mirror) is
  predicted to need NO new mechanism, per the same pattern's own
  write-direction half - confirm fresh, don't assume.
- Test-authoring self-check (R0037): confirm test addresses stay
  within `AM_MEMORY_INTERIM_SIZE` (1024 bytes).

## Next Atomic Action

Open Gate 0 for **R0042**: research and plan `MOVE.L Dn,(d8,An,Xn)` —
Indexed addressing's own write direction, mirroring R0025→R0026's own
exact pattern (the reverse direction of the mechanism's first
instruction). Encoding: `MASK=0xF1F8`, `MATCH=0x2180` — ALREADY
independently derived and confirmed during R0041's own Gate 0 research
(both algebraically, from R0038's own `0x2140 + 0x40` dest-mode-step
formula, AND by direct decode of Musashi's own explicitly-named
`move 32 ix d` row) — re-verify this finding rather than re-deriving
from scratch, but do not skip the verification step entirely; confirm
it still holds before committing to code.

Key research question Gate 0 must resolve, not assume: does the
write-direction mirror need any new mechanism? Per the "first vs
mirror" pattern (now confirmed SIX times for other mechanisms' own
write-direction Releases: R0026/R0030/R0034/R0038/R0040, all "no new
mechanism"), the expected answer is "no" - `handle_move_l_dn_ix` should
be a pure combination of R0026's own handler-initiated-write
discipline and R0041's own extension-word-decode-plus-three-term-sum
computation, applied to the DESTINATION address instead of the source.
Confirm this explicitly rather than assuming it transfers automatically
from R0041's own read-direction complexity - the read/write DIRECTION
is a different axis from the MECHANISM's own inherent complexity, and
R0038's own Gate 0 already demonstrated that write-direction mirrors
can still contain their own genuine surprises (the dest-mode step-size
arithmetic error, caught and corrected) even when the high-level "no
new mechanism" conclusion holds.

Two sequential fallible operations reapply, the second now a WRITE
(am_memory_write32) instead of a READ - confirm cpu AND memory both
stay completely unmodified on either failure, mirroring R0038's own
discipline.

Non-collision testing: this Release's own destination-mode-110 row
should be checked against R0026's, R0030's, and R0034's own already-
real `.L` write-direction sibling rows (mode 010/011/100) PLUS
confirm R0038's own already-real Displacement `.L` write row (mode
101) remains unaffected too - the SECOND five-sibling-scale check in
this project (source-mode field now has five real values: 010, 011,
100, 101, 110 all coexisting; the write-direction dest-mode field
mirrors this exactly).

Proceed through Gate 1-5 exactly as R0025-R0041 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0042 freezes, before opening R0043.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
