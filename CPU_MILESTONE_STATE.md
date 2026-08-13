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

**R0055** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0054_CPU_Move_PC_Relative_Displacement_Byte_Word**
(2026-08-13, commits `478855c` feature + `653d2b2` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0054)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3766 total checks (1920 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0054) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (49 consecutive Releases,
R0006 through R0054).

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

Addressing-mode / instruction-set gaps, current as of R0054:

- **PC-relative Displacement addressing — mode 111, register field
  010 — now FULLY COMPLETE, permanently read-only**: `MOVE.L
  (d16,PC),Dn` (R0053) and `MOVE.B/W (d16,PC),Dn` (R0054) both
  implemented — all three MOVE sizes, no write direction ever (by
  real hardware construction). This is the EIGHTH addressing-mode
  mechanism to reach "complete" status, and the first to do so without
  ever having a write direction. The MOVE instruction's own
  addressing-mode coverage is now: Dn direct, An direct (MOVEA
  forward-only), plain indirect, postincrement, predecrement,
  displacement, indexed, absolute short, absolute long, PC-relative
  displacement — EIGHT mechanisms fully complete. Remaining for MOVE:
  PC-relative indexed (mode 111/011); immediate (mode 111/100) — the
  final TWO mode-111 sub-forms.

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0054's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes
  (PC-relative indexed, immediate) BEFORE starting any non-MOVE
  instruction family's own `<ea>` support. Rationale unchanged: (1)
  MOVE's own remaining addressing-mode surface is now down to exactly
  TWO sub-forms; (2) completing MOVE's own addressing-mode coverage
  FIRST means every subsequent non-MOVE instruction family's own
  `<ea>` support work can reuse ALREADY-PROVEN address-computation
  logic for every mode; (3) MOVE is this project's own most heavily-
  tested instruction (1920 checks in `test_cpu_move.c` alone)
  precisely because every addressing mode's own correctness has been
  established here first. Working default, revisitable, not a
  permanent commitment — with only two sub-forms left, finishing MOVE
  first is now essentially guaranteed to complete before any
  reconsideration would matter.

- **PC-relative Indexed addressing — mode 111, register field 011
  (`(d8,PC,Xn)`)** — not yet implemented. Natural next release
  (R0055): `MOVE.L (d8,PC,Xn),Dn`, establishing the mechanism first
  (and, per real MC68000 hardware, ONLY — same permanently-read-only
  reasoning as R0053's own `(d16,PC)` finding, to be re-confirmed
  fresh via Musashi's own table rather than assumed to transfer) at
  `.L` size. Reuses R0041's own Indexed arithmetic (brief-extension-
  word decode: index register type/number, W/L size, 8-bit
  displacement, three-term sum) with `cpu->pc + 2` substituted for
  `read_address_register(cpu, reg_an)` as the base — R0053's own
  already-verified base value, reused not re-derived, though the
  INDEXED mechanism's own additional facts (index decode, three-term
  sum) must still be verified fresh for this combination. This is the
  project's NINTH addressing-mode mechanism, and the most complex
  "first" Release since R0041 itself (Indexed's own original
  establishment) — combining TWO previously-separate complexities
  (brief-extension-word decoding AND a program-counter base) for the
  first time.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves
  - no Memory-address computation, no `read_address_register` call at
  all, and no SEPARATE effective-address read either (unlike every
  other addressing mode so far, which always has TWO Memory
  operations at minimum for its own first Release). Likely the
  simplest addressing-mode Release in the entire project once reached.
  Also READ-ONLY by construction (an immediate value can never be a
  destination). Once this and PC-relative Indexed both land, MOVE's
  own addressing-mode coverage will be 100% COMPLETE, and the
  milestone's own EXPLICIT SEQUENCING DECISION's own precondition will
  finally be satisfied — the next Release after that should open
  Gate 0 for the FIRST non-MOVE instruction family's own `<ea>`
  support, a genuinely new phase of this milestone.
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
  milestone once it begins — now imminent, with only TWO more
  Releases (R0055, R0056) expected before this phase can open.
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
- PC-relative Displacement (R0053-R0054) confirmed NOT APPLICABLE too,
  across its own complete matrix, for a THIRD distinct reason: the
  base is the program counter itself, not any data or address
  register at all.
- PC-relative Indexed (R0055+) is expected to be a MIXED case: the
  BASE is the program counter (not applicable, same as R0053/R0054),
  but the INDEX register (reused from R0041's own Indexed mechanism)
  COULD be A7 - this must be checked fresh, since R0041's own A7-as-
  index finding was established for an An-BASE mechanism, not a
  pc-BASE one; the index register's own role doesn't obviously depend
  on what the base is, but "obviously" is exactly the kind of
  assumption this project's own discipline requires re-verifying.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing or Immediate addressing (no
  register at all). Expected to be REUSED for PC-relative Indexed's
  own INDEX register role (R0055) even though it's NOT used for the
  BASE (which is `cpu->pc + 2` instead) - a mechanism combining both a
  "no register base" and a "real register index" for the first time.
- `am_memory_read32`'s own big-endian byte order — reused across all
  four of Absolute Long's own Releases (R0049-R0052).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — confirmed (R0053) to
  generalize cleanly to a PROGRAM-COUNTER base. R0055 will extend this
  to a THREE-term sum (base + index + displacement) with a
  program-counter base for the first time - reusing R0041's own
  three-term-sum idiom, R0053's own pc+2 base value, combined for the
  first time.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) - R0054
  confirmed it reapplies cleanly for PC-relative Displacement's own
  byte/word wave with zero interaction-effect bugs, all 42 tests
  passing on the first run.
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  now all confirmed stable across mode-111 sub-forms at every size
  tried. R0054 confirmed the SIZE-MARKER substitution kind applies to
  PC-relative Displacement's own `0xF1FF`-shaped MASK unchanged,
  exactly as R0047/R0051 already established for Absolute Short/Long.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout. R0055
  will need to re-verify (not assume) that PC-relative Indexed's own
  A7-as-index behavior transfers from R0041's own An-base finding,
  since the base itself is a structurally different kind of thing
  this time (the program counter, not a register).
- Directed-failure contrast test idiom (R0041) - R0055 is expected to
  need BOTH the sign-extension variant (displacement, reused from
  R0037/R0041/R0053) AND the index-size directed-contrast variant
  (Dn-index vs An-index, W vs L size, reused from R0041) - the first
  Release combining both directed-failure idiom variants together.
- Non-collision-against-siblings idiom - R0054 completed the project's
  first EIGHT-sibling non-collision proof against the byte/word-READ
  sibling set. R0055 (PC-relative Indexed, `.L` size) will need a
  NINE-sibling proof: the same eight `.L`-read/byte-word-read-adjacent
  siblings PLUS PC-relative Displacement's own now-real mode-111/
  register-010 row (R0053) - one more than any prior non-collision
  proof in this project's own history.
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. PC-relative Indexed (R0055) is
  expected to ALSO have no write direction, for the identical
  hardware-construction reason as PC-relative Displacement - confirm
  fresh via Musashi's own table, don't assume it transfers without
  checking.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043/R0047/R0051, confirmed proactively-applied
  at R0054) - to be reapplied at R0055 for PC-relative Indexed's own
  genuinely new combination of facts (index decode + pc-relative
  base).
- Test-authoring self-check, FOUR distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing; (4, R0053, successfully applied
  proactively at R0054) for PC-relative addressing specifically, a
  ZERO displacement makes the effective-address read OVERLAP the
  extension-word read - use a genuinely non-zero displacement from the
  start, and recompute displacements PER ITERATION in repeated-N-times
  tests since `pc` itself changes each iteration.

## Next Atomic Action

Open Gate 0 for **R0055**: research and plan `MOVE.L (d8,PC,Xn),Dn` —
PC-relative Indexed addressing, MC68000 mode 111, register field 011 -
the project's NINTH addressing-mode mechanism, establishing it first
(and, per real MC68000 hardware, likely ONLY - confirm fresh) at `.L`
size, read direction.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: source mode field = 111, source register field = 011
   (fixed). Re-derive the MASK fresh (expected to follow the
   established `0xF1FF` shape, but confirm) and the MATCH value,
   cross-checking against Musashi's own raw table.
2. **Base value**: reuse R0053's own already-verified `cpu->pc + 2`
   base - but confirm this is STILL the correct base when combined
   with an index register (i.e., that the base doesn't shift to
   account for the index's own encoding position) by checking
   Musashi's own `m68ki_get_ea_pcix` function directly (the PC-
   relative-indexed analog of `m68ki_get_ea_pcdi`, already referenced
   in R0053's own Gate 0 research as `EA_PCIX_8()` -> `m68ki_get_ea_pcix()`
   -> `m68ki_get_ea_ix(REG_PC)`), not assumed from `m68ki_get_ea_pcdi`
   alone.
3. **Index decode**: reuse R0041's own brief-extension-word decode
   (index register type/number, W/L size, 8-bit displacement) verbatim
   - this part is a register-role question, not a base-value question,
   so it should transfer unchanged, but confirm by reading
   `m68ki_get_ea_ix`'s own body when called with `REG_PC` as its own
   argument.
4. **A7 aliasing at the index role**: MIXED case - the base is `pc`
   (not applicable), but the index register (reused from R0041) COULD
   be A7 - confirm this transfers from R0041's own finding, don't
   assume.
5. **PC advancement**: expected `pc += 4` (opcode word + one 16-bit
   brief extension word), matching Indexed addressing's own R0041
   shape - confirm fresh.
6. **New ADR needed?** Reason fresh, as always.
7. **Non-collision**: this will be the project's first NINE-sibling
   non-collision proof - the eight prior `.L`-adjacent siblings PLUS
   PC-relative Displacement's own now-real mode-111/register-010 row
   (R0053).
8. **Write direction**: explicitly confirm and DOCUMENT (via Musashi's
   own opcode table, checked for the absence of any `pcix`-destination
   row) that `MOVE.L Dn,(d8,PC,Xn)` is NOT a legal MC68000 instruction,
   mirroring R0053's own explicit-exclusion documentation pattern.

Proceed through Gate 1-5 exactly as R0025-R0054 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0055 freezes, before opening R0056.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
