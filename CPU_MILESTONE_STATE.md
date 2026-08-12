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

**R0048** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0047_CPU_Move_Absolute_Short_Byte_Word**
(2026-08-12, commits `e3930ad` feature + `92b0519` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0047)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3311 total checks (1465 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0047) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (42 consecutive Releases,
R0006 through R0047).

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

Addressing-mode / instruction-set gaps, current as of R0047:

- **Absolute Short addressing — mode 111, register field 000 — now
  COMPLETE on the READ side at ALL THREE sizes** (`.L` R0045, `.B`/`.W`
  R0047) and COMPLETE at `.L` size on the WRITE side (R0046). Only the
  byte/word WRITE wave remains open for this mechanism. The MOVE
  instruction's own addressing-mode coverage is now: Dn direct, An
  direct (MOVEA forward-only), plain indirect, postincrement,
  predecrement, displacement, indexed (all full read/write x
  byte/word/long matrices), plus absolute short read (all three
  sizes) and absolute short write (`.L` only). Remaining for MOVE:
  Absolute Short's own byte/word WRITE wave; Absolute Long (mode
  111/001); PC-relative displacement (mode 111/010); PC-relative
  indexed (mode 111/011); immediate (mode 111/100).

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045's, R0046's, and
  now R0047's own freeze, per the open question flagged at R0043's own
  freeze)**: continue completing MOVE's own remaining addressing modes
  (absolute short's own byte/word WRITE wave, absolute long,
  PC-relative, immediate) BEFORE starting any non-MOVE instruction
  family's own `<ea>` support. Rationale unchanged: (1) MOVE's own
  remaining addressing-mode surface is small and well-scoped; (2)
  completing MOVE's own addressing-mode coverage FIRST means every
  subsequent non-MOVE instruction family's own `<ea>` support work can
  reuse ALREADY-PROVEN address-computation logic for every mode; (3)
  MOVE is this project's own most heavily-tested instruction (1465
  checks in `test_cpu_move.c` alone) precisely because every
  addressing mode's own correctness has been established here first.
  Working default, revisitable, not a permanent commitment.

- **Absolute Short — byte/word WRITE wave (`MOVE.B/W Dn,(xxx).W`)** —
  not yet implemented. Natural next release (R0048): `MOVE.B/W
  Dn,(xxx).W`, mirroring R0026->R0028's own pattern (and
  R0038->R0040's, R0042->R0044's own analogous patterns). Completing
  this closes the FULL read/write x byte/word/long matrix for Absolute
  Short - the SIXTH mechanism to reach that state (after plain
  indirect, postincrement, predecrement, displacement, indexed).
  Expect this to combine R0046's own no-register write-address
  computation with `am_memory_write8`/`write16` (already existing
  since R0028) and R0046's own destination-fields-fully-fixed MASK
  shape (`0xFFF8`, only size field substituted) - but RE-CONFIRM rather
  than assume "no new mechanism," per the standing discipline, checked
  fresh for this specific direction/width combination.
- **Absolute Long addressing — mode 111, register field 001** — not
  yet implemented; the extension word is a FULL 32-bit address (TWO
  16-bit extension words, read as one 32-bit value, no sign-extension
  needed) - a natural release once Absolute Short's own matrix is
  fully complete (after R0048).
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
- Absolute Short addressing (R0045/R0046/R0047) has NO register at all
  (base or index), at ANY size, on EITHER direction — A7 aliasing is
  NOT APPLICABLE to this mechanism, confirmed as the first addressing
  mode where this is true by construction rather than by
  hardware-behavior finding, now confirmed across all sizes tried so
  far.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far. R0045-
  R0047 confirmed the read-and-sign-extend half generalizes cleanly
  WITHOUT the "add to a register" half, across ALL THREE sizes on the
  read side and `.L` on the write side.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) - R0047
  reapplied it on the READ side at Absolute Short's own byte/word
  sizes with zero interaction-effect bugs (beyond one caught-and-fixed
  test-authoring arithmetic slip, not a production bug).
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  with the third having TWO SUB-VARIANTS: (a) size-marker top-nibble
  substitution for byte/word waves - R0047 reapplied this to R0045's
  own `0xF1FF`-shaped MASK unchanged, only the MATCH's own top nibble
  moving; (b) dest/source-mode-FIELD step arithmetic for new
  addressing-mode rows (source-mode step = `0x8`, dest-mode step =
  `0x40`, corrected at R0038); (c) FIXED (not wildcarded) low-bit
  sub-mode selector for mode-111 rows - R0045's own `0xF1FF` (source
  fixed, dest register wildcarded) and R0046's own `0xFFF8` (both dest
  fields fixed, source register wildcarded), the inverse arrangement
  of each other.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - prove a large-
  magnitude fact via a DELIBERATE, EXPECTED failure. Reapplied for
  sign-extension at EVERY size tried so far (R0045 `.L`, R0046 `.L`
  write, R0047 `.B`/`.W` read) - never assumed to transfer from a
  prior size without a fresh directed-failure test.
- Non-collision-against-siblings idiom - per-size, per-direction
  sibling SETS, always confirm which set applies before writing tests.
  R0045: `.L`-read five-sibling set (R0025/R0029/R0033/R0037/R0041).
  R0046: `.L`-write five-sibling set
  (R0026/R0030/R0034/R0038/R0042). R0047: byte/word-READ five-sibling
  set (R0027/R0031/R0035/R0039/R0043) - a genuinely different set,
  reused per size correctly rather than assumed universal. R0048 will
  need the byte/word-WRITE five-sibling set instead
  (R0028/R0032/R0036/R0040/R0044).
- "Reuse findings, but re-verify before trusting" - R0046 reused
  R0045's own Gate-0-derived `0x21C0` MATCH value; R0047 reused
  R0045's own `0xF1FF` MASK shape unchanged. Both re-verified fresh
  before committing to code rather than blindly copied.
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. R0047 re-confirmed this at a
  new size (byte/word) rather than assuming it automatically transfers
  from `.L`.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043, reapplied again R0047): a mechanism's own
  first byte-sized Release does NOT automatically introduce new
  machinery - the determining factor is the actual unmet need at that
  width for THAT mechanism, checked fresh every time. R0047 confirmed
  Absolute Short's own byte/word read wave needs nothing new
  (am_memory_read8 already exists; no A7 exception since there's no
  register at all).
- Test-authoring self-check, now THREE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role and
  a source/data role in the same test; (3, R0047, newly caught) when
  asserting a poisoned register's own stale upper bits after a narrow
  write, compute the expected masked value directly from the actual
  poison pattern (`0xDEAD00XX` for `Dn`) rather than guessing - an
  initial byte-size assertion used the wrong expected value
  (`0xDEAD0500` instead of the correct `0xDEAD0000`) and was caught on
  first test run.

## Next Atomic Action

Open Gate 0 for **R0048**: research and plan `MOVE.B/W Dn,(xxx).W` —
Absolute Short's own byte/word WRITE wave, mirroring R0026->R0028's
own pattern (and R0038->R0040's, R0042->R0044's own analogous
patterns). Completing this closes the FULL read/write x byte/word/
long matrix for Absolute Short addressing.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: apply the established size-marker top-nibble
   substitution to R0046's own `0x21C0` MATCH (long write) to get the
   byte/word forms - re-derive and cross-check against Musashi's own
   raw table rather than assume the substitution is purely mechanical.
2. **New mechanism or not?** Re-confirm the facts for THIS specific
   direction/width combination (Absolute Short write has no A7
   exception at all, on any width, since there's no register operand)
   rather than assuming R0040's/R0044's own "no new mechanism"
   conclusions (each reached for DIFFERENT mechanisms) transfer
   automatically.
3. **PC advancement**: `pc += 4`, same shape as R0045-R0047.
4. **New ADR needed?** Reason fresh, as always.
5. **Non-collision**: check against the byte/word-WRITE sibling set
   (R0028/R0032/R0036/R0040/R0044), not the read-direction or `.L`
   sets prior Absolute Short releases used.

Proceed through Gate 1-5 exactly as R0025-R0047 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0048 freezes, before opening R0049.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
