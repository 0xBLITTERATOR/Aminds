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

**R0058** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0057_CPU_Move_Immediate**
(2026-08-13, commits `2b7f9e6` feature + `61921e7` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0057)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3976 total checks (2130 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0057) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (52 consecutive Releases,
R0006 through R0057).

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

Addressing-mode / instruction-set gaps, current as of R0057:

- **Immediate addressing — mode 111, register field 100 — ESTABLISHED
  at R0057 (`.L` size, read only)**: `MOVE.L #imm,Dn` implemented, the
  FIRST addressing-mode handler with NO effective-address computation
  at all (verified via Musashi's own `OPER_I_32()`/
  `m68ki_read_imm_32()`, never through any `m68ki_get_ea_*` function),
  and the first with only ONE fallible Memory operation. Confirmed
  read-only by construction, for a THIRD distinct reason in this
  project's history (no address to write to at all). Byte/word wave
  (`MOVE.B/W #imm,Dn`) NOT YET IMPLEMENTED — the natural next
  candidate, and the LAST Release needed to close MOVE's own entire
  addressing-mode surface, since there is no write direction to wait
  for.
- **MOVE's own addressing-mode coverage, current tally**: TEN
  mechanisms now established (plain indirect, postincrement,
  predecrement, displacement, indexed, absolute short, absolute long,
  PC-relative displacement, PC-relative indexed — all NINE fully
  complete — plus Immediate, established at `.L` size only).
  Remaining: Immediate's own byte/word read wave (R0058) — the FINAL
  piece of MOVE's own addressing-mode surface.
- **EXPLICIT SEQUENCING DECISION, at its FINAL test**: complete
  Immediate's own byte/word wave (R0058) BEFORE starting any non-MOVE
  instruction family's own `<ea>` support. This is the LAST Release
  the sequencing decision itself governs — once R0058 freezes, its own
  precondition is satisfied for the first time in the milestone's
  history, and R0059 should open the milestone's next phase without
  any further sequencing question to resolve.
- **Immediate's own byte/word wave (R0058) — NOT YET IMPLEMENTED, the
  natural next candidate**: unlike every prior addressing mode's own
  byte/word wave, the byte-sized form has a genuinely new mechanism-
  specific fact (verified during R0057's own Gate 0, not yet
  implemented): per Musashi's own `m68ki_read_imm_8`
  (`MASK_OUT_ABOVE_8(m68ki_read_imm_16())`), a byte immediate is read
  as a FULL 16-bit extension word and masked to the low byte - NOT via
  `am_memory_read8` at an effective address, the way every other
  byte-sized MOVE handler in this project works. This must be
  implemented correctly (use `am_memory_read16` + mask, not
  `am_memory_read8`) - flagged explicitly so it isn't silently
  "simplified" into the wrong pattern by analogy to R0027's own byte
  handler.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory)** —
  explicitly excluded by every mask so far; proven by regression tests
  but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA implemented (R0008/R0009); the reverse (An-direct
  as SOURCE) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  — MOVE is the only mnemonic with any memory-addressing-mode coverage
  so far. Explicitly DEFERRED until MOVE's own addressing-mode
  coverage is complete, per the sequencing decision recorded above.
  This is THE LARGEST remaining body of work in the milestone, and
  will open immediately after R0058 freezes.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement, Indexed, Absolute Short, Absolute Long, PC-relative
  Displacement, and PC-relative Indexed have all confirmed their own
  A7-aliasing posture across their own complete matrices (see prior
  freeze notes for each).
- Immediate addressing (R0057) confirmed NOT APPLICABLE for a THIRD
  distinct reason: no register operand of ANY role whatsoever, not
  even an index. Expected to hold identically at the byte/word wave
  (R0058), since the fact is about the MECHANISM (no register at all),
  not the fetched value's own width — confirm fresh per this project's
  own standing discipline, but the underlying reason should transfer
  cleanly.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — NOT applicable to Immediate
  addressing at any size — the project's growing set of "no register
  at all" mechanisms now includes Absolute Short, Absolute Long, and
  Immediate.
- `am_memory_read32` — reused for Immediate's own `.L` read (R0057),
  mirroring Absolute Long's own R0049 shape at the primitive level
  (though the 32-bit value's own MEANING differs: there an address to
  dereference, here the value itself).
- `am_memory_read16` — expected to be REQUIRED (not `am_memory_read8`)
  for Immediate's own BYTE form (R0058), a genuine departure from
  every other byte-sized MOVE handler's own convention, per Musashi's
  own `m68ki_read_imm_8` finding (mask a 16-bit read to the low byte,
  since real hardware always fetches extension words at full width).
  This is the KEY new fact R0058 must implement correctly, not the
  usual "am_memory_read8 already exists" reasoning every prior byte
  wave has used.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) —
  expected to be reused for R0058's own destination-register handling
  (preserving stale upper bits), even though the SOURCE read itself
  breaks from the usual byte-read pattern.
- MATCH/MASK-derivation discipline: the SAME `0xF1FF` MASK shape and
  low-3-bit substitution kind, now confirmed at EVERY mode-111
  sub-form including Immediate's own `.L` row (R0057, `0x203C`).
  R0058's own byte/word MATCH values follow directly: `0x103C` byte,
  `0x303C` word (from R0057's own `0x203C`, changing only bits 13-12).
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline — R0057 needed Musashi's own
  `OPER_I_8()`/`m68ki_read_imm_8()` (already fetched during R0057's
  own Gate 0 as a byproduct) to resolve the byte-immediate's own read
  width; R0058 should REUSE this finding, not re-fetch it, per "reuse
  findings, but re-verify before trusting."
- Directed-failure contrast test idiom (R0041) — NOT applicable to
  Immediate addressing at any size (no index/base register to
  contrast).
- Non-collision-against-siblings idiom — R0057 completed the
  project's LARGEST `.L`-read non-collision proof (nine siblings,
  MOVE's own final one at `.L` size). R0058 will need its own
  NINE-sibling proof against the byte/word-READ sibling set (R0027/
  R0031/R0035/R0039/R0043/R0047/R0051/R0054/R0056) — the project's
  own FINAL non-collision proof for MOVE altogether, since after
  R0058 there is no more mode-111 surface left to collide with.
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction — Immediate addressing confirmed
  read-only BY CONSTRUCTION (not merely by hardware convention) at
  `.L` size (R0057); expected to hold identically at byte/word size,
  confirm fresh via Musashi's own table at those sizes too.
- "Re-confirm, don't assume, per-mechanism" discipline — R0058 must
  re-derive, not assume, whether "no new mechanism" applies to
  Immediate's own byte-sized wave; the ANSWER is expected to be
  "actually yes, one new fact" (the 16-bit-read-then-mask convention)
  - a rare case where the standing discipline's own answer breaks from
  the "no new mechanism" pattern every recent byte/word wave has
  reached, worth stating explicitly rather than defaulting to "no new
  mechanism" out of habit.
- Test-authoring self-check, SIX distinct lessons on record (see
  R0056's own freeze note for lessons 1-6; lesson 6 concerns tracing
  byte offsets against big-endian storage explicitly). A SEVENTH
  lesson, discovered at R0057: even a MISDECODE-regression test (not
  just a dedicated mechanism-specific test) can trigger the zero-
  offset-overlap bug (lesson 4) if it reuses another mechanism's own
  opcode with a zero index/displacement - the self-check must be
  applied to EVERY test that touches PC-relative-family opcodes, not
  just the release's own dedicated tests for that mechanism.

## Next Atomic Action

Open Gate 0 for **R0058**: research and plan `MOVE.B #imm,Dn` /
`MOVE.W #imm,Dn` — Immediate addressing's own byte/word read wave,
mirroring R0025->R0027/R0045->R0047/R0049->R0051/R0053->R0054/
R0055->R0056's own analogous patterns. This is the LAST Release
needed to close MOVE's own entire addressing-mode surface.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: reuse the `0xF1FF` MASK shape (confirmed at every
   mode-111 sub-form so far), substituting the size field's own top
   nibble into R0057's own `0x203C` MATCH (`0x103C` byte, `0x303C`
   word).
2. **THE KEY FACT, already discovered during R0057's own Gate 0 as a
   byproduct, to be REUSED not re-derived**: the byte-sized immediate
   must be read via `am_memory_read16` (a full 16-bit extension word)
   and then masked to its own low byte - NOT via `am_memory_read8` at
   an effective address, unlike every other byte-sized MOVE handler in
   this project. Re-verify this fact fresh against Musashi's own
   `m68ki_read_imm_8` before committing to code, per "reuse findings,
   but re-verify before trusting" - do not assume the byproduct
   citation from R0057 is still accurate without re-checking it.
3. **Word form**: expected to be a straightforward `am_memory_read16`
   direct read, no masking needed (the full 16-bit word IS the value)
   - confirm this is NOT also somehow special.
4. **PC advancement**: both byte and word forms expected `pc += 4`
   (opcode + one 16-bit extension word) - confirm fresh, don't assume
   from the `.L` form's own `pc += 6`.
5. **Non-collision**: the project's FINAL non-collision proof for
   MOVE - check against the byte/word-READ sibling set (R0027/R0031/
   R0035/R0039/R0043/R0047/R0051/R0054/R0056 - NINE siblings).
6. **Write direction**: re-confirm (via Musashi's own opcode table at
   these narrower sizes) that no write-direction form exists - expected
   to hold for the identical "not even semantically well-formed"
   reason as R0057's own `.L` finding.
7. **New ADR needed?** Reason fresh, as always - the byte form's own
   genuinely new read-width convention is the most likely candidate to
   need one, but the working expectation (to be confirmed) is still
   "no," since it's an instruction-semantics fact, not an ADR-0005/
   ADR-0007 boundary change.

After R0058 freezes, MOVE's own addressing-mode coverage will be
100% COMPLETE for the first time in the milestone's history, and the
EXPLICIT SEQUENCING DECISION's own precondition will finally be
satisfied. **R0059 should open Gate 0 for the FIRST non-MOVE
instruction family's own `<ea>` support** - a genuinely new phase of
the CPU Architecture milestone, and likely the single largest
remaining body of work in it. Natural candidates for R0059's own Gate
0 to weigh (not yet decided, must be reasoned fresh): ADD/SUB/CMP/AND/
OR/EOR's own `<ea>`-as-source forms (their own Dn,Dn forms are already
complete, and every addressing-mode computation MOVE has already
proven can likely be reused directly for these, since the underlying
`<ea>` decode is mnemonic-independent) - or possibly starting with a
single mnemonic's own FULL addressing-mode matrix (mirroring how MOVE
itself was built one mechanism at a time) to keep proving one new
mnemonic-level fact (e.g. how CCR computation composes with a Memory-
sourced operand) before spreading across many mnemonics at once. This
is a genuine, open architectural decision for R0059's own Gate 0 - do
NOT default either way without reasoning it through explicitly, the
same rigor every addressing-mode sequencing decision in this milestone
has received so far.

Proceed through Gate 1-5 exactly as R0025-R0057 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0058 freezes, before opening R0059 -
this will be the last such update focused on MOVE's own addressing-
mode surface; from R0059 onward, this file's own structure may need
its own light restructuring to track non-MOVE `<ea>` progress instead,
reasoned fresh at that time rather than assumed.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
