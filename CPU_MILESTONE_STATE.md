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

**R0053** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0052_CPU_Move_Absolute_Long_Write_Byte_Word**
(2026-08-13, commits `d36cb8f` feature + `ae2a308` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0052)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3639 total checks (1793 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0052) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (47 consecutive Releases,
R0006 through R0052).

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

Addressing-mode / instruction-set gaps, current as of R0052:

- **Absolute Long addressing — mode 111, register field 001 — now
  FULLY COMPLETE**: all three MOVE sizes (`.L`/`.B`/`.W`), both
  directions (R0049 `.L` read, R0050 `.L` write, R0051 `.B`/`.W` read,
  R0052 `.B`/`.W` write). The SEVENTH addressing-mode mechanism to
  reach a fully-complete read/write x byte/word/long matrix (after
  plain indirect, postincrement, predecrement, displacement, indexed,
  absolute short) — and the SECOND (after Absolute Short) whose own
  matrix required zero register reads across all six of its own
  cells. The MOVE instruction's own addressing-mode coverage is now:
  Dn direct, An direct (MOVEA forward-only), plain indirect,
  postincrement, predecrement, displacement, indexed, absolute short,
  absolute long — SEVEN mechanisms fully complete. Remaining for MOVE:
  PC-relative displacement (mode 111/010); PC-relative indexed (mode
  111/011); immediate (mode 111/100) — the final THREE mode-111
  sub-forms.

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0052's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes
  (PC-relative displacement/indexed, immediate) BEFORE starting any
  non-MOVE instruction family's own `<ea>` support. Rationale
  unchanged: (1) MOVE's own remaining addressing-mode surface is now
  down to exactly three sub-forms, all sharing mode 111; (2)
  completing MOVE's own addressing-mode coverage FIRST means every
  subsequent non-MOVE instruction family's own `<ea>` support work can
  reuse ALREADY-PROVEN address-computation logic for every mode; (3)
  MOVE is this project's own most heavily-tested instruction (1793
  checks in `test_cpu_move.c` alone) precisely because every
  addressing mode's own correctness has been established here first.
  Working default, revisitable, not a permanent commitment — but with
  only three sub-forms left, the case for finishing MOVE's own
  addressing-mode coverage before moving on is now very strong.

- **PC-relative Displacement addressing — mode 111, register field
  010 (`(d16,PC)`)** — not yet implemented. Natural next release
  (R0053): `MOVE.L (d16,PC),Dn`, establishing the mechanism first at
  `.L` size, read direction (mirroring every prior mechanism's own
  "establish first" pattern). This mechanism is READ-ONLY on real
  MC68000 hardware — `(d16,PC)` cannot be a destination `<ea>` for any
  instruction (the PRM does not permit PC-relative modes as a
  destination), so this mechanism will NOT have a write-direction
  Release the way every prior mechanism has - a genuinely new
  structural fact worth confirming explicitly at Gate 0, not assumed.
  KEY NEW FACT to verify precisely against the Motorola PRM: the base
  value used is `pc` AT THE START OF THE EXTENSION WORD being read
  (i.e. the address of the extension word itself, NOT the address
  after it, and NOT `cpu->pc` as this project's own struct currently
  holds it before the instruction executes) - this is a fact about
  which "the PC" the real 68000 uses for PC-relative EA calculation
  that must be nailed down before implementing, as an easy off-by-2
  trap given how many of this project's own base-plus-displacement
  computations use "address after the opcode" as their own base.
  Otherwise reuses R0037's own Displacement arithmetic
  (sign-extend-and-add) directly, with `pc`'s own correct value
  substituted for `An`.
- **PC-relative Indexed addressing — mode 111, register field 011
  (`(d8,PC,Xn)`)** — not yet implemented; reuses R0041's own Indexed
  arithmetic (brief-extension-word decode, three-term sum) with `pc`
  substituted for `An` as the base, once R0053 has nailed down exactly
  which `pc` value real MC68000 hardware uses. Also READ-ONLY, same as
  `(d16,PC)`.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves
  - no Memory-address computation, no `read_address_register` call at
  all, and no SEPARATE effective-address read either (unlike every
  other addressing mode so far, which always has TWO Memory
  operations at minimum for its own first Release - extension word
  then effective address). Likely the simplest addressing-mode Release
  in the entire project once reached. Also READ-ONLY by construction
  (an immediate value can never be a destination).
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
  Expected to be the single largest remaining body of work in the
  milestone once it begins — now visibly closer, with only three
  MOVE sub-forms left before that phase can start.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0044.
- Absolute Short (R0045-R0048) and Absolute Long (R0049-R0052) both
  have NO register at all (base or index), at ANY size, on EITHER
  direction — A7 aliasing is NOT APPLICABLE to either mechanism,
  confirmed by construction across their own complete matrices.
- PC-relative addressing (R0053+) will use `pc` as its own base, never
  an An - A7 aliasing is expected NOT APPLICABLE here too, but for yet
  ANOTHER reason (the base is the program counter, not any data or
  address register at all) - confirm fresh, don't assume the same
  proof carries over unchanged.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing, Immediate addressing, or
  PC-relative addressing (none of the three have an An operand).
- `am_memory_read32`'s own big-endian byte order (most-significant-
  byte-first) - confirmed (R0049) to exactly match the real MC68000's
  own instruction-stream word order for a 32-bit value spanning two
  extension words. Reused across all four of Absolute Long's own
  Releases (R0049-R0052).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — expected to be reused
  directly for PC-relative Displacement (R0053), with `pc`'s own
  correct base value substituted for `An` - the exact substitution
  that makes this mechanism a natural "MOVE-family capstone" once its
  own correct `pc` semantics are nailed down.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) -
  reapplied across Absolute Long's own byte/word cells on both
  directions (R0051 read, R0052 write) with zero interaction-effect
  bugs across the ENTIRE project's own two Absolute mechanisms now.
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  ALL now exercised across TWO COMPLETE mechanisms' own full matrices
  (Absolute Short, Absolute Long) - (a) size-marker top-nibble
  substitution; (b) dest/source-mode-FIELD step arithmetic; (c) FIXED
  low-bit sub-mode selector, with its own two sub-variants (source
  fixed/dest wildcarded for read, dest-both-fixed/source-wildcarded
  for write) each confirmed stable across their own direction's entire
  byte/word/long span.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout. For
  R0053, the "which pc value" question is exactly this kind of
  genuinely novel fact and must be verified against the Motorola PRM
  directly, not assumed from this project's own existing pc+2/pc+4
  patterns which were never established for PC-RELATIVE addressing
  specifically (only for reading extension words, a different role).
- Directed-failure contrast test idiom (R0041) - re-applicable to
  PC-relative Displacement (R0053), reusing R0037's own sign-extension
  test shape, since `(d16,PC)` DOES sign-extend its own displacement
  (unlike Absolute Long, which does not).
- Non-collision-against-siblings idiom - R0053 will need to check
  against ALL SEVEN prior real mode-111 sub-form-adjacent siblings at
  `.L` size (the five `.L`-read mode-010-through-110 rows, PLUS
  Absolute Short's AND Absolute Long's own now-real mode-111 rows,
  registers 000 and 001) - an EIGHT-sibling non-collision proof, one
  more than R0049's/R0051's own seven-sibling proofs, since a THIRD
  real mode-111 sub-form now exists to avoid colliding with.
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. NOTE: PC-relative addressing
  is expected to BREAK this pattern's own usual "and a write-direction
  mirror follows" continuation, since real MC68000 hardware does not
  permit PC-relative destinations at all - the "first" Release for
  this mechanism will need to say so explicitly, not silently omit the
  write direction the way every prior mechanism's own docs implicitly
  planned toward one.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043/R0047/R0051, now confirmed on both
  directions at R0052): a mechanism's own first byte-sized Release,
  and its own write-direction byte/word wave, do NOT automatically
  introduce new machinery - the determining factor is the actual unmet
  need at that specific width/direction for THAT mechanism, checked
  fresh every time.
- Test-authoring self-check, THREE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing.

## Next Atomic Action

Open Gate 0 for **R0053**: research and plan `MOVE.L (d16,PC),Dn` —
PC-relative Displacement addressing, MC68000 mode 111, register field
010 - the project's EIGHTH addressing-mode mechanism, establishing it
first at `.L` size, read direction (the ONLY direction this mechanism
will ever have, per real MC68000 hardware constraints - confirm this
explicitly, don't just implement read and silently defer write the
way every prior mechanism's own docs did).

Key research questions Gate 0 must resolve, not assume:

1. **Which `pc` value, precisely?** The Motorola PRM defines PC-
   relative addressing's own base as the value of the program counter
   AT THE START OF THE EXTENSION WORD (i.e., pointing at the extension
   word itself, not the address after it, and not the address of the
   opcode word either). Verify this precisely - both against the PRM's
   own prose AND against Musashi's own decode logic for `(d16,PC)` -
   before writing any code. This project's own `cpu->pc` holds the
   address of the CURRENTLY EXECUTING opcode word throughout
   `am_cpu_execute_instruction`'s own body (confirmed by every prior
   handler's own `cpu->pc + 2` extension-word-read pattern) - so the
   base for PC-relative addressing is expected to be `cpu->pc + 2`
   (the extension word's own address), matching the SAME value already
   used for the extension-word read location - but this equivalence
   must be verified explicitly, not assumed just because the numbers
   happen to match.
2. **Encoding**: source mode field = 111, source register field = 010
   (fixed). Re-derive the MASK fresh (expected to follow R0045's own
   `0xF1FF` shape, but confirm) and the MATCH value, cross-checking
   against Musashi's own raw table.
3. **Sign-extension**: the 16-bit displacement IS sign-extended (a
   real, well-documented MC68000 fact, unlike Absolute Long's own
   no-sign-extension finding) - verify and test via the established
   directed-failure idiom.
4. **PC advancement**: expected `pc += 4` (opcode word + one 16-bit
   displacement extension word), matching Displacement addressing's
   own R0037 shape - confirm fresh.
5. **New ADR needed?** Reason fresh, as always - a genuinely new BASE
   VALUE SOURCE (the program counter itself, not any register in the
   `cpu->d[]`/`cpu->a[]` arrays) is a new instruction-semantics fact,
   but confirm this doesn't cross ADR-0005's or ADR-0007's own actual
   boundaries before concluding "no new ADR."
6. **Non-collision**: this will be the project's first EIGHT-sibling
   non-collision proof - against the five `.L`-read mode-010-through-
   110 siblings, PLUS Absolute Short's (R0045) AND Absolute Long's
   (R0049) own now-real mode-111 rows.
7. **A7 aliasing**: NOT APPLICABLE by construction (no An/Dn register
   operand of any kind - the base is `pc` itself) - confirm this
   reasoning explicitly rather than silently assuming it copies from
   Absolute Short's/Long's own findings.
8. **Write direction**: explicitly confirm and DOCUMENT that
   `MOVE.L Dn,(d16,PC)` is NOT a legal MC68000 instruction (PC-relative
   modes cannot be a destination `<ea>`) - this Release's own docs
   should state this explicitly as a permanent exclusion, not a
   deferred "not yet implemented" item the way every prior mechanism's
   write direction was tracked.

Proceed through Gate 1-5 exactly as R0025-R0052 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0053 freezes, before opening R0054.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
