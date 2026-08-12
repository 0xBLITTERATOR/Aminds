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

**R0050** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0049_CPU_Move_Absolute_Long**
(2026-08-12, commits `99a38a4` feature + `71e2588` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0049)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3434 total checks (1588 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0049) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (44 consecutive Releases,
R0006 through R0049).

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

Addressing-mode / instruction-set gaps, current as of R0049:

- **Absolute Long addressing — mode 111, register field 001 — now
  STARTED**: `MOVE.L (xxx).L,Dn` implemented (R0049), establishing the
  mechanism at `.L` size, read direction. This is the project's
  SEVENTH addressing-mode mechanism. A single `am_memory_read32` call
  correctly forms the 32-bit address (its own existing byte order
  matches the real MC68000's own instruction-stream word order) - no
  sign-extension, only two fallible Memory operations. New `pc += 6`
  advancement amount, the first in this project to use it. The MOVE
  instruction's own addressing-mode coverage is now: Dn direct, An
  direct (MOVEA forward-only), plain indirect, postincrement,
  predecrement, displacement, indexed, absolute short (all complete),
  absolute long (`.L`/read only). Remaining for MOVE: Absolute Long's
  own write/byte/word waves; PC-relative displacement (mode 111/010);
  PC-relative indexed (mode 111/011); immediate (mode 111/100).

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0049's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes (absolute
  long's own write/byte/word waves, PC-relative, immediate) BEFORE
  starting any non-MOVE instruction family's own `<ea>` support.
  Rationale unchanged: (1) MOVE's own remaining addressing-mode
  surface is now small (Absolute Long's own remaining matrix cells,
  plus PC-relative and immediate); (2) completing MOVE's own
  addressing-mode coverage FIRST means every subsequent non-MOVE
  instruction family's own `<ea>` support work can reuse ALREADY-
  PROVEN address-computation logic for every mode; (3) MOVE is this
  project's own most heavily-tested instruction (1588 checks in
  `test_cpu_move.c` alone) precisely because every addressing mode's
  own correctness has been established here first. Working default,
  revisitable, not a permanent commitment.

- **Absolute Long — write direction (`MOVE.L Dn,(xxx).L`) and byte/
  word waves (both directions)** — not yet implemented. Natural next
  release (R0050): `MOVE.L Dn,(xxx).L`, mirroring the established
  read-then-write pattern (R0025→R0026, ..., R0045→R0046). Expect this
  to combine R0049's own single-32-bit-read address computation with
  the destination side of the write-path discipline, and a MASK shape
  analogous to R0046's own `0xFFF8` (both destination fields fixed,
  source register wildcarded) - re-derive fresh, but the Musashi row
  `move 32 al d` (already decoded during R0049's own Gate 0 as a
  byproduct - `0x23C0`) can be reused per "reuse findings, but
  re-verify before trusting."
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
- Absolute Short (R0045-R0048) and Absolute Long (R0049) both have NO
  register at all (base or index) — A7 aliasing is NOT APPLICABLE to
  either mechanism, confirmed by construction.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- `am_memory_read32`'s own big-endian byte order (most-significant-
  byte-first) - confirmed (R0049) to exactly match the real MC68000's
  own instruction-stream word order for a 32-bit value spanning two
  extension words, meaning a SINGLE call correctly forms a multi-word
  absolute address with no manual word-order assembly. Worth
  remembering for Absolute Long's own remaining Releases (write,
  byte/word) and for Immediate addressing's own `.L` form.
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far. NOT
  applicable to Absolute Long (no sign-extension, no register-add
  term at all - just a direct 32-bit read).
- Two-sided partial-width write/narrowing idiom (R0009/R0028) -
  expected to be needed again for Absolute Long's own byte/word waves.
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds.
  R0049 confirmed the "(c) FIXED low-bit sub-mode selector" kind
  generalizes to a SECOND mode-111 sub-form (register=001 for Absolute
  Long) using the EXACT SAME `0xF1FF` MASK shape R0045 established for
  register=000 (Absolute Short) - only the MATCH's own low 3 bits
  differ. This confirms the MASK shape is tied to "read direction,
  mode-111 sub-form" as a category, not to the specific sub-form
  itself.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - NOT applicable to
  Absolute Long's own address formation (no sign-extension to prove/
  disprove) - R0049 instead used a POSITIVE confirmation test (a
  high-bit-set 32-bit value used as-is, landing at an in-range address
  chosen to succeed) to prove the ABSENCE of sign-extension, a new
  variant of the idiom worth naming: "confirm a negative property via
  a value that would fail differently if the property were present."
- Non-collision-against-siblings idiom - per-size, per-direction
  sibling SETS, always confirm which set applies before writing tests.
  R0049 completed the project's first SIX-sibling non-collision proof
  (the five `.L`-read mode-010-through-110 siblings PLUS Absolute
  Short's own real mode-111/register-000 row) - the first time a
  non-collision proof included another mode-111 sub-form as a real
  sibling.
- "Reuse findings, but re-verify before trusting" - R0049 reused
  Musashi's own `move 32 al d` row decode (`0x23C0`) as a byproduct
  finding for the FUTURE write-direction Release (R0050) - worth
  looking up and reusing when R0050 opens.
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson) - to be reapplied at R0050 (write direction) and beyond
  (byte/word waves) for Absolute Long specifically.
- Test-authoring self-check, THREE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing.

## Next Atomic Action

Open Gate 0 for **R0050**: research and plan `MOVE.L Dn,(xxx).L` — the
write-direction mirror of R0049, reusing Absolute Long's own now-
proven single-32-bit-read address computation with the destination
side of the write-path discipline.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: apply the dest-fields-fully-fixed MASK shape (R0046's
   own `0xFFF8`) to Absolute Long's own sub-mode selector (`001`
   instead of `000`) - re-derive from the actual bit layout. Cross-
   check against Musashi's own `move 32 al d` row (already decoded
   during R0049's own Gate 0 as a byproduct - `0x23C0`) - reuse per
   the "reuse findings, but re-verify before trusting" discipline.
2. **PC advancement**: `pc += 6`, same shape as R0049.
3. **New ADR needed?** Reason fresh, as always.
4. **Non-collision**: check against the `.L`-write SIX-sibling set
   (R0026/R0030/R0034/R0038/R0042, plus R0046's own real Absolute
   Short write row) - the write-direction analog of R0049's own
   six-sibling proof.
5. **A7 aliasing**: expected NOT APPLICABLE, confirm fresh.

Proceed through Gate 1-5 exactly as R0025-R0049 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0050 freezes, before opening R0051.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
