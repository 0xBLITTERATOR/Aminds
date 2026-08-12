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

**R0047** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0046_CPU_Move_Absolute_Short_Write**
(2026-08-12, commits `c87f6aa` feature + `665332e` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0046)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3231 total checks (1385 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0046) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (41 consecutive Releases,
R0006 through R0046).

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

Addressing-mode / instruction-set gaps, current as of R0046:

- **Absolute Short addressing — mode 111, register field 000 — now
  COMPLETE at `.L` size, BOTH directions**: `MOVE.L (xxx).W,Dn`
  (R0045, read) and `MOVE.L Dn,(xxx).W` (R0046, write) both
  implemented. The MOVE instruction's own addressing-mode coverage is
  now: Dn direct, An direct (MOVEA forward-only), plain indirect,
  postincrement, predecrement, displacement, indexed, absolute short
  (`.L`, both directions) — 8 of the 11 real MC68000 addressing forms,
  with Absolute Short's own byte/word waves still open. Remaining for
  MOVE: Absolute Short byte/word waves (both directions); Absolute
  Long (mode 111/001); PC-relative displacement (mode 111/010);
  PC-relative indexed (mode 111/011); immediate (mode 111/100).

- **EXPLICIT SEQUENCING DECISION (reaffirmed, made at R0045's own Gate
  0, per the open question flagged at R0043's own freeze, reaffirmed
  again at R0046's own freeze)**: continue completing MOVE's own
  remaining addressing modes (absolute short's own byte/word waves,
  absolute long, PC-relative, immediate) BEFORE starting any non-MOVE
  instruction family's own `<ea>` support. Rationale unchanged: (1)
  MOVE's own remaining addressing-mode surface is small and
  well-scoped; (2) completing MOVE's own addressing-mode coverage
  FIRST means every subsequent non-MOVE instruction family's own
  `<ea>` support work can reuse ALREADY-PROVEN address-computation
  logic for every mode; (3) MOVE is this project's own most
  heavily-tested instruction (1385 checks in `test_cpu_move.c` alone)
  precisely because every addressing mode's own correctness has been
  established here first. Working default, revisitable, not a
  permanent commitment.

- **Absolute Short — byte/word waves (both directions,
  `MOVE.B/W (xxx).W,Dn` / `MOVE.B/W Dn,(xxx).W`)** — not yet
  implemented. Natural next release (R0047): `MOVE.B/W (xxx).W,Dn`
  (the read-direction byte/word wave), mirroring R0025->R0027's own
  pattern (and R0037->R0039's, R0041->R0043's own analogous patterns).
  Expect this to reuse R0045's own sign-extend-as-address computation
  combined with `am_memory_read8`/`read16` (already existing since
  R0027) and R0009's own two-sided partial-width write idiom - but
  RE-CONFIRM rather than assume "no new mechanism," per the standing
  "reason the facts, don't assume from a same-shaped precedent"
  discipline (R0039's own lesson, reapplied at R0043, must be
  reapplied fresh here too - Absolute Short has no A7 exception at
  all, unlike Postincrement/Predecrement, so the facts likely point
  the same way, but must be checked for THIS mechanism specifically).
- **Absolute Long addressing — mode 111, register field 001** — not
  yet implemented; the extension word is a FULL 32-bit address (TWO
  16-bit extension words, read as one 32-bit value, no sign-extension
  needed) - a natural release once Absolute Short's own matrix is
  complete.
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
- Absolute Short addressing (R0045/R0046) has NO register at all (base
  or index), on EITHER direction — A7 aliasing is NOT APPLICABLE to
  this mechanism, confirmed as the first addressing mode where this is
  true by construction rather than by hardware-behavior finding, now
  confirmed on both read and write sides.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far. R0045/
  R0046 confirmed the read-and-sign-extend half generalizes cleanly
  WITHOUT the "add to a register" half, on BOTH read and write
  directions — the first addressing mode to use only part of this
  established idiom, on either side.
- Two-sided partial-width write/narrowing idiom (R0009/R0028).
- MATCH/MASK-derivation discipline: now THREE DISTINCT substitution
  kinds, with the third having TWO SUB-VARIANTS confirmed: (a)
  size-marker top-nibble substitution for byte/word waves; (b)
  dest/source-mode-FIELD step arithmetic for new addressing-mode rows
  (source-mode step = `0x8`, dest-mode step = `0x40`, corrected at
  R0038); (c) FIXED (not wildcarded) low-bit sub-mode selector for
  mode-111 rows sharing Absolute/PC-relative/Immediate - with TWO
  sub-shapes seen so far: R0045's own `0xF1FF` (source's own register/
  sub-mode field fixed, destination register still wildcarded) and
  R0046's own `0xFFF8` (destination's own BOTH fields fixed, only
  source register wildcarded) - the inverse arrangement of each other,
  not the same shape reapplied. Confirmed via direct bit construction
  AND independent Musashi opcode-table decode each time.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - prove a large-
  magnitude fact via a DELIBERATE, EXPECTED failure. R0045/R0046 both
  reapplied this for sign-extension (extension word `0x8000` sign-
  extends to `0xFFFF8000`, far out of range, proving sign- not zero-
  extension), independently re-verified on the write side rather than
  assumed to transfer.
- Non-collision-against-siblings idiom - per-size, per-direction
  sibling SETS, always confirm which set applies before writing tests.
  R0045 completed the first FIVE-sibling non-collision proof on the
  READ side (R0025/R0029/R0033/R0037/R0041's own `.L`-read rows).
  R0046 completed the first FIVE-sibling non-collision proof on the
  WRITE side (R0026/R0030/R0034/R0038/R0042's own `.L`-write rows).
  R0047 (byte/word read wave) will check against the byte/word-read
  sibling set instead (R0027/R0031/R0035/R0039/R0043).
- "Reuse findings, but re-verify before trusting" - R0046 reused
  R0045's own Gate-0-derived `0x21C0` MATCH value (a byproduct of
  decoding Musashi's own `move 32 aw d` row) rather than re-deriving
  from zero, while still re-verifying it fresh.
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone (confirmed again at R0046: the
  write direction needed zero new machinery beyond field-role swap).
- Test-authoring self-check, TWO distinct lessons now on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes) for large data-dependent offsets; (2, R0046, newly
  caught) when a test needs BOTH a source/index register AND wants to
  set that register to a value that would also serve as the datum
  being moved, use DISTINCT registers for the two roles - R0046's own
  indexed-shape non-collision test initially reused D0 as both the
  index register (in the extension word) and the source Dn, causing
  the index arithmetic to consume the "data" value and land out of
  range; fixed by using a distinct register (D2) for the index,
  matching R0042's own already-established pattern.

## Next Atomic Action

Open Gate 0 for **R0047**: research and plan `MOVE.B/W (xxx).W,Dn` —
Absolute Short's own byte/word read wave, mirroring R0025->R0027's own
pattern (and R0037->R0039's, R0041->R0043's own analogous patterns).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: apply the established size-marker top-nibble
   substitution to R0045's own `0x2038` MATCH (long) to get the byte/
   word forms - re-derive and cross-check against Musashi's own raw
   table rather than assume the substitution is purely mechanical.
2. **New mechanism or not?** Re-confirm the facts for THIS mechanism
   specifically (Absolute Short has no A7 exception at all, on either
   direction, since there's no register operand at all) rather than
   assuming R0039's/R0043's own "no new mechanism" conclusions (each
   reached for DIFFERENT mechanisms) transfer automatically.
3. **PC advancement**: `pc += 4`, same shape as R0045/R0046 (one
   extension word, byte/word size doesn't change extension-word count
   for Absolute Short, unlike some other addressing modes).
4. **New ADR needed?** Reason fresh, as always.
5. **Non-collision**: check against the byte/word-READ sibling set
   (R0027/R0031/R0035/R0039/R0043), not the `.L` sets R0045/R0046 used.

Proceed through Gate 1-5 exactly as R0025-R0046 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0047 freezes, before opening R0048.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
