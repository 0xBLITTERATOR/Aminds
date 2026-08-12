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

**R0051** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0050_CPU_Move_Absolute_Long_Write**
(2026-08-12, commits `9f36627` feature + `f237947` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0050)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3477 total checks (1631 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0050) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (45 consecutive Releases,
R0006 through R0050).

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

Addressing-mode / instruction-set gaps, current as of R0050:

- **Absolute Long addressing — mode 111, register field 001 — now
  COMPLETE at `.L` size, BOTH directions**: `MOVE.L (xxx).L,Dn`
  (R0049, read) and `MOVE.L Dn,(xxx).L` (R0050, write) both
  implemented. The MOVE instruction's own addressing-mode coverage is
  now: Dn direct, An direct (MOVEA forward-only), plain indirect,
  postincrement, predecrement, displacement, indexed, absolute short
  (all complete), absolute long (`.L`, both directions). Remaining for
  MOVE: Absolute Long's own byte/word waves (both directions);
  PC-relative displacement (mode 111/010); PC-relative indexed (mode
  111/011); immediate (mode 111/100).

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0050's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes (absolute
  long's own byte/word waves, PC-relative, immediate) BEFORE starting
  any non-MOVE instruction family's own `<ea>` support. Rationale
  unchanged: (1) MOVE's own remaining addressing-mode surface is now
  small; (2) completing MOVE's own addressing-mode coverage FIRST
  means every subsequent non-MOVE instruction family's own `<ea>`
  support work can reuse ALREADY-PROVEN address-computation logic for
  every mode; (3) MOVE is this project's own most heavily-tested
  instruction (1631 checks in `test_cpu_move.c` alone) precisely
  because every addressing mode's own correctness has been established
  here first. Working default, revisitable, not a permanent
  commitment.

- **Absolute Long — byte/word waves (both directions,
  `MOVE.B/W (xxx).L,Dn` / `MOVE.B/W Dn,(xxx).L`)** — not yet
  implemented. Natural next release (R0051): `MOVE.B/W (xxx).L,Dn`
  (the read-direction byte/word wave), mirroring R0025->R0027's own
  pattern (and R0045->R0047's own analogous pattern for Absolute
  Short). Expect this to reuse R0049's own single-32-bit-read address
  computation combined with `am_memory_read8`/`read16` (already
  existing) and R0009's own two-sided partial-width write idiom - but
  RE-CONFIRM rather than assume "no new mechanism," per the standing
  "reason the facts, don't assume from a same-shaped precedent"
  discipline, checked fresh for Absolute Long specifically.
- **PC-relative addressing — mode 111, register field 010 (`(d16,PC)`)
  and 011 (`(d8,PC,Xn)`)** — not yet implemented; each reuses already-
  proven machinery (R0037's own Displacement arithmetic / R0041's own
  Indexed arithmetic) with `pc` substituted for `An` as the base -
  expect a NEW fact: the base value used is `pc` AT THE START OF THE
  EXTENSION WORD being read (i.e. the address of the extension word
  itself, NOT the address after it) - this must be verified precisely
  against the Motorola PRM before implementing, as an easy off-by-2
  trap given how many of this project's own base-plus-displacement
  computations use "address after the opcode" as their own base.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves
  - no Memory-address computation, no `read_address_register` call at
  all. Likely the simplest addressing-mode Release in the entire
  project once reached.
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
  milestone once it begins.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0044.
- Absolute Short (R0045-R0048) and Absolute Long (R0049-R0050) both
  have NO register at all (base or index) — A7 aliasing is NOT
  APPLICABLE to either mechanism, confirmed by construction.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- `am_memory_read32`'s own big-endian byte order (most-significant-
  byte-first) - confirmed (R0049) to exactly match the real MC68000's
  own instruction-stream word order for a 32-bit value spanning two
  extension words, meaning a SINGLE call correctly forms a multi-word
  absolute address with no manual word-order assembly. R0050 reused
  this unchanged for the WRITE address too.
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — NOT applicable to
  Absolute Long (no sign-extension, no register-add term at all).
- Two-sided partial-width write/narrowing idiom (R0009/R0028) -
  expected to be needed again for Absolute Long's own byte/word waves
  (R0051+).
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds.
  R0050 confirmed the "(c) FIXED low-bit sub-mode selector, write
  variant" (R0046's own `0xFFF8` shape) generalizes to a SECOND
  mode-111 sub-form (register=001 for Absolute Long) exactly as R0049
  already confirmed for the read-direction `0xF1FF` shape - only the
  MATCH's own low 3 bits differ, on both directions now.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - NOT applicable to
  Absolute Long (no sign-extension). R0049/R0050 both used a POSITIVE
  confirmation test instead (a high-bit-set 32-bit value used as-is,
  landing at an in-range address chosen to succeed) to prove the
  ABSENCE of sign-extension - reapplied on the write side (R0050)
  exactly as the read side (R0049) established, not merely assumed to
  transfer.
- Non-collision-against-siblings idiom - R0049 completed the project's
  first SIX-sibling non-collision proof on the READ side. R0050
  completed the analogous SIX-sibling proof on the WRITE side (five
  `.L`-write mode-010-through-110 siblings plus Absolute Short's own
  real mode-111/register-000 write row, R0046) - confirming the
  six-sibling pattern generalizes to both directions.
- "Reuse findings, but re-verify before trusting" - R0050 reused
  Musashi's own `move 32 al d` row decode (`0x23C0`), already found
  during R0049's own Gate 0, re-verified fresh before use.
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. Confirmed again at R0050 - the
  write direction needed zero new machinery beyond field-role swap.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson) - to be reapplied at R0051 (Absolute Long's own first byte-
  sized Release) rather than assumed from R0047's own Absolute-Short
  conclusion.
- Test-authoring self-check, THREE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing.

## Next Atomic Action

Open Gate 0 for **R0051**: research and plan `MOVE.B/W (xxx).L,Dn` —
Absolute Long's own byte/word read wave, mirroring R0025->R0027's own
pattern (and R0045->R0047's own analogous pattern for Absolute Short).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: apply the established size-marker top-nibble
   substitution to R0049's own `0x2039` MATCH (long) to get the byte/
   word forms - re-derive and cross-check against Musashi's own raw
   table rather than assume the substitution is purely mechanical.
2. **New mechanism or not?** Re-confirm the facts for Absolute Long
   specifically (am_memory_read8/read16 already exist; no A7 exception
   since there's no register operand at all) rather than assuming
   R0047's own "no new mechanism" conclusion (reached for Absolute
   SHORT, a different mechanism) transfers automatically.
3. **PC advancement**: `pc += 6`, same shape as R0049/R0050 - the
   32-bit ADDRESS is always read in full regardless of the FETCHED
   VALUE's own width, unlike some other addressing modes where size
   affects extension-word count.
4. **New ADR needed?** Reason fresh, as always.
5. **Non-collision**: check against the byte/word-READ sibling set
   (R0027/R0031/R0035/R0039/R0043), PLUS Absolute Short's own real
   mode-111/register-000 byte/word-read rows (R0047) - a SEVEN-sibling
   proof, one more than R0049's own six-sibling proof, since Absolute
   Long must now also avoid colliding with Absolute Short's own
   already-real byte/word rows in addition to the original five.

Proceed through Gate 1-5 exactly as R0025-R0050 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0051 freezes, before opening R0052.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
