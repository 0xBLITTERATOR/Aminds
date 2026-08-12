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

**R0049** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0048_CPU_Move_Absolute_Short_Write_Byte_Word**
(2026-08-12, commits `2b6ad04` feature + `3b21bda` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0048)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3393 total checks (1547 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0048) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (43 consecutive Releases,
R0006 through R0048).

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

Addressing-mode / instruction-set gaps, current as of R0048:

- **Absolute Short addressing — mode 111, register field 000 — now
  FULLY COMPLETE**: all three MOVE sizes (`.L`/`.B`/`.W`), both
  directions (R0045 `.L` read, R0046 `.L` write, R0047 `.B`/`.W` read,
  R0048 `.B`/`.W` write). The SIXTH addressing-mode mechanism to reach
  a fully-complete read/write x byte/word/long matrix (after plain
  indirect, postincrement, predecrement, displacement, indexed) - and
  the first whose own matrix required ZERO register reads across all
  six of its own cells. The MOVE instruction's own addressing-mode
  coverage is now: Dn direct, An direct (MOVEA forward-only), plain
  indirect, postincrement, predecrement, displacement, indexed,
  absolute short - SIX mechanisms fully complete. Remaining for MOVE:
  Absolute Long (mode 111/001); PC-relative displacement (mode
  111/010); PC-relative indexed (mode 111/011); immediate (mode
  111/100) - all four still under the shared mode-111 umbrella.

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0048's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes (absolute
  long, PC-relative, immediate) BEFORE starting any non-MOVE
  instruction family's own `<ea>` support. Rationale unchanged: (1)
  MOVE's own remaining addressing-mode surface is now smaller than
  ever (4 sub-forms, all sharing mode 111); (2) completing MOVE's own
  addressing-mode coverage FIRST means every subsequent non-MOVE
  instruction family's own `<ea>` support work can reuse ALREADY-
  PROVEN address-computation logic for every mode; (3) MOVE is this
  project's own most heavily-tested instruction (1547 checks in
  `test_cpu_move.c` alone) precisely because every addressing mode's
  own correctness has been established here first. Working default,
  revisitable, not a permanent commitment - worth re-examining once
  MOVE's own remaining 4 sub-forms are scoped at R0049's own Gate 0,
  since Absolute Long/PC-relative/Immediate may turn out to be small
  enough to finish quickly, strengthening the case for continuing as
  planned.

- **Absolute Long addressing — mode 111, register field 001** — not
  yet implemented. Natural next release (R0049): `MOVE.L (xxx).L,Dn`,
  establishing the mechanism first at `.L` size, read direction
  (mirroring every prior mechanism's own "establish first" pattern).
  KEY NEW FACT to verify at Gate 0: the extension word is a FULL
  32-bit address, requiring TWO 16-bit extension words read and
  combined (high word first per Motorola's own big-endian instruction
  stream convention, matching how this project's own multi-word
  fetches have always been ordered) - no sign-extension needed, unlike
  every Absolute Short handler. This means `pc += 6` (opcode word +
  two 32-bit-forming extension words), a new PC-advancement amount
  never used before in this project (every prior addressing mode used
  `pc += 2` or `pc += 4` only). Expect the MASK to reuse Absolute
  Short's own `0xF1FF`-style shape (source's own sub-mode field fixed
  at `001` instead of `000`, destination register still wildcarded) -
  re-derive fresh, do not assume unchanged.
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
- Absolute Short addressing (R0045-R0048) has NO register at all (base
  or index), at ANY size, on EITHER direction — A7 aliasing is NOT
  APPLICABLE to this mechanism, confirmed across its own complete
  matrix. Absolute Long is expected to share this same property, to be
  confirmed fresh at R0049's own Gate 0.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far. Absolute
  Short's own complete matrix (R0045-R0048) confirmed the read-and-
  sign-extend half generalizes cleanly WITHOUT the "add to a register"
  half, across all three sizes and both directions.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) -
  reapplied across Absolute Short's own byte/word cells on both
  directions (R0047 read, R0048 write) with zero interaction-effect
  bugs.
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  with the third having TWO SUB-VARIANTS, both now exercised across a
  COMPLETE mechanism's own matrix: (a) size-marker top-nibble
  substitution for byte/word waves; (b) dest/source-mode-FIELD step
  arithmetic for new addressing-mode rows (source-mode step = `0x8`,
  dest-mode step = `0x40`, corrected at R0038); (c) FIXED (not
  wildcarded) low-bit sub-mode selector for mode-111 rows - R0045's
  own `0xF1FF` (source fixed, dest register wildcarded, used for BOTH
  R0045 and R0047's own read-direction rows) and R0046's own `0xFFF8`
  (both dest fields fixed, source register wildcarded, used for BOTH
  R0046 and R0048's own write-direction rows) - each shape stable
  across its own direction's byte/word wave, only the MATCH's own size
  nibble changing.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - prove a large-
  magnitude fact via a DELIBERATE, EXPECTED failure. Reapplied for
  sign-extension at EVERY Absolute Short cell (R0045-R0048, all four)
  - never assumed to transfer from a prior size/direction without a
  fresh directed-failure test. NOT applicable to Absolute Long (no
  sign-extension - the address is already a full 32-bit value).
- Non-collision-against-siblings idiom - per-size, per-direction
  sibling SETS, always confirm which set applies before writing tests.
  Absolute Short's own four Releases each required a DIFFERENT sibling
  set: R0045 `.L`-read (R0025/R0029/R0033/R0037/R0041), R0046
  `.L`-write (R0026/R0030/R0034/R0038/R0042), R0047 byte/word-read
  (R0027/R0031/R0035/R0039/R0043), R0048 byte/word-write
  (R0028/R0032/R0036/R0040/R0044) - no two sets share a single row,
  the most exhaustive demonstration yet that sibling sets are
  per-size, per-direction, never universal, even within one
  mechanism's own complete matrix. Absolute Long (R0049) will need
  a SIXTH sibling set: mode-111/register-000 (Absolute Short itself,
  now a real implemented sibling) plus the existing five `.L`-read
  siblings - the first six-sibling non-collision proof.
- "Reuse findings, but re-verify before trusting" - reapplied
  throughout R0046-R0048, each reusing a prior Release's own
  Gate-0-derived MATCH/MASK value while still re-verifying fresh.
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. Confirmed across Absolute
  Short's own complete matrix - the write direction (R0046, R0048)
  never independently needed new machinery beyond field-role swap.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043, R0047, R0048): a mechanism's own first
  byte-sized Release, and its own write-direction byte/word wave, do
  NOT automatically introduce new machinery - the determining factor
  is the actual unmet need at that specific width/direction for THAT
  mechanism, checked fresh every time.
- Test-authoring self-check, now THREE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role and
  a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing.

## Next Atomic Action

Open Gate 0 for **R0049**: research and plan `MOVE.L (xxx).L,Dn` —
Absolute Long addressing, MC68000 mode 111, register field 001 - the
project's SEVENTH addressing-mode mechanism, establishing it first at
`.L` size, read direction (mirroring every prior mechanism's own
"establish first" pattern).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: source mode field = 111, source register field = 001
   (fixed, the Absolute Long sub-mode selector - distinct from
   Absolute Short's own `000`). Re-derive the MASK fresh - confirm
   whether it's the exact same `0xF1FF` shape R0045 used (destination
   register wildcarded, source's own low 3 bits fixed) with only the
   MATCH's own low 3 bits changing from `000` to `001`, or whether
   something else differs.
2. **Two extension words, no sign-extension**: the 32-bit absolute
   address is held across TWO 16-bit extension words (high word at
   pc+2, low word at pc+4, per Motorola's own big-endian instruction-
   stream convention) - verify the exact word order against the PRM
   and against Musashi's own decode logic before implementing. Unlike
   every Absolute Short handler, there is NO sign-extension - the
   32-bit value read directly IS the address.
3. **PC advancement**: `pc += 6` (opcode word + two 16-bit extension
   words forming the 32-bit address) - a NEW advancement amount, never
   used before in this project (every prior addressing mode used only
   `pc += 2` or `pc += 4`).
4. **Three sequential fallible Memory operations**: TWO extension-word
   reads (high, then low) plus the effective-address read itself -
   the first addressing-mode handler in this project with THREE
   independently-fallible steps rather than two. Each needs its own
   dedicated failure test.
5. **New ADR needed?** Reason fresh, as always - three fallible steps
   instead of two is more handler-internal complexity, but (per
   R0041's own already-established finding) internal branching/
   sequencing within one handler does not by itself cross ADR-0007's
   own boundary; reason through explicitly rather than assume.
6. **Non-collision**: this will be the project's first SIX-sibling
   non-collision proof - against R0025/R0029/R0033/R0037/R0041's own
   `.L`-read rows (mode 010-110) AND R0045's own now-real Absolute
   Short row (mode 111/register 000), since Absolute Long's own mode
   111/register 001 must not collide with any of them.
7. **A7 aliasing**: expected NOT APPLICABLE, same as Absolute Short -
   confirm fresh rather than assume, since there is still no register
   operand of any kind.

Proceed through Gate 1-5 exactly as R0025-R0048 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0049 freezes, before opening R0050.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
