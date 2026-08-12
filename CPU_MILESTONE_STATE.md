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

**R0045** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0044_CPU_Move_Indexed_Write_Byte_Word**
(2026-08-12, commits `4a06f4c` feature + `d39a275` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0044)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3149 total checks (1303 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0044) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (39 consecutive Releases,
R0006 through R0044).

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

Addressing-mode / instruction-set gaps, current as of R0044:

- **FIVE addressing-mode mechanisms are now FULLY COMPLETE for MOVE**:
  plain Address Register Indirect (R0025-R0028), Postincrement
  (R0029-R0032), Predecrement (R0033-R0036), Displacement
  (R0037-R0040), Indexed (R0041-R0044) — each with its own full
  read/write × byte/word/long matrix. The MOVE instruction's own
  addressing-mode coverage is now: Dn direct, An direct (MOVEA
  forward-only), plain indirect, postincrement, predecrement,
  displacement, indexed — 7 of the 11 real MC68000 addressing forms.
  Remaining for MOVE: absolute short (mode 111/000), absolute long
  (mode 111/001), PC-relative displacement (mode 111/010),
  PC-relative indexed (mode 111/011), immediate (mode 111/100) — all
  under the shared mode-111 "extended" umbrella, register field
  selecting the specific sub-form.

- **EXPLICIT SEQUENCING DECISION, made at this Gate 0 (R0045), per
  the open question flagged at R0043's own freeze**: continue
  completing MOVE's own remaining addressing modes (absolute short/
  long, PC-relative, immediate) BEFORE starting any non-MOVE
  instruction family's own `<ea>` support. Rationale: (1) MOVE's own
  remaining addressing-mode surface is small and well-scoped (5 more
  sub-forms, all sharing mode 111, likely completable in a handful of
  Releases given how much machinery already exists to reuse -
  PC-relative directly reuses Displacement's/Indexed's own extension-
  word arithmetic with `pc` substituted for `An`; immediate needs no
  Memory-address computation at all); (2) completing MOVE's own
  addressing-mode coverage FIRST means every subsequent non-MOVE
  instruction family's own `<ea>` support work can reuse ALREADY-
  PROVEN address-computation logic for every mode, rather than
  needing to interleave "invent/debug a new addressing mode" with
  "invent/debug new arithmetic semantics" simultaneously - a smaller,
  more isolated risk surface per Release (Manifest Sec 4.2, "no
  magic," and the general preference for proving one new fact at a
  time already exercised throughout R0025-R0044); (3) MOVE is this
  project's own most heavily-tested instruction (over 1300 checks in
  `test_cpu_move.c` alone) precisely because every addressing mode's
  own correctness has been established here first - continuing that
  pattern to completion keeps the "addressing modes are proven on
  MOVE, then trusted everywhere else" property clean and simple to
  explain. This decision should be revisited if MOVE's own remaining
  5 sub-forms turn out to need substantially more Releases than
  expected (e.g. if the full 68020-style extended addressing modes
  turn out to have real-hardware-relevant sub-cases beyond what's
  already scoped) - not a permanent commitment, but the working
  default going forward.

- **Absolute Short addressing — mode 111, register field 000** — not
  yet implemented. Natural next release (R0045): `MOVE.L (xxx).W,Dn`
  - establishing this new mechanism first at `.L` size, read
  direction (mirroring every prior mechanism's own "establish first"
  pattern). This is the SIMPLEST remaining mechanism: no base
  register, no index register at all - the extension word (a single
  16-bit signed value, sign-extended to 32 bits to form the full
  address) directly IS the address. Expect this to reuse the
  extension-word-read-then-sign-extend idiom (R0037's own, at `.L`
  size) with NO register read at all - the simplest addressing-mode
  handler shape yet, likely simpler even than Displacement's own
  first Release.
- **Absolute Long addressing — mode 111, register field 001** — not
  yet implemented; the extension word is a FULL 32-bit address (TWO
  16-bit extension words, read as one 32-bit value, no sign-extension
  needed) - a natural second Release once Absolute Short is proven.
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
- Absolute addressing (R0045+) has NO register at all (base or index)
  - A7 aliasing is NOT APPLICABLE to this mechanism, the first
  addressing mode where this is true by construction rather than by
  hardware-behavior finding.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing (no register at all) or Immediate
  addressing (no Memory address at all).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — both proven to
  generalize across every width and term-count tried so far. Absolute
  Short will reuse the read-and-sign-extend half without the "add to
  a register" half - the first addressing mode to use ONLY part of
  this established idiom.
- Two-sided partial-width write/narrowing idiom (R0009/R0028).
- MATCH/MASK-derivation discipline: TWO DISTINCT substitution kinds
  (size-marker top-nibble substitution for byte/word waves; dest/
  source-mode-FIELD step arithmetic for new addressing-mode rows).
  Absolute/PC-relative/Immediate all share mode 111 with a REGISTER
  FIELD selecting the sub-form (000/001/010/011/100) rather than a
  MODE field - this is a THIRD distinct substitution shape, not yet
  encountered, and must be derived fresh rather than assumed to
  follow either established pattern.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout.
- Directed-failure contrast test idiom (R0041) - prove a large-
  magnitude fact via a DELIBERATE, EXPECTED failure.
- Non-collision-against-siblings idiom - per-size, per-direction
  sibling SETS, always confirm which set applies before writing tests.
  Absolute Short (R0045) will need to check against ALL FIVE existing
  `.L`-read-direction siblings (mode 010/011/100/101/110) - the first
  FIVE-sibling non-collision proof.
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone (six-for-six... now more,
  confirmed again R0044).
- Test-authoring self-check (R0037): confirm test addresses stay
  within `AM_MEMORY_INTERIM_SIZE` (1024 bytes). Absolute addressing's
  own 16-bit signed extension word can reach negative addresses when
  sign-extended (same as Displacement's own d16) - reuse the same
  wraparound-aware failure-test shape already proven for Displacement.

## Next Atomic Action

Open Gate 0 for **R0045**: research and plan `MOVE.L (xxx).W,Dn` —
the project's SIXTH addressing-mode mechanism, Absolute Short (MC68000
mode 111, register field 000), establishing the mechanism first at
`.L` size, read direction.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: source mode field = 111, source REGISTER field = 000
   (not a variable register - this specific 3-bit pattern IS the
   "absolute short" selector, fixed, not wildcarded). This means the
   MASK must FIX the entire 6-bit source `<ea>` field (mode+register)
   to `111000`, unlike every prior addressing-mode row where only the
   3-bit mode was fixed and the 3-bit register was wildcarded (since
   Absolute Short has no register operand to vary) - re-derive the
   MASK from scratch, do not assume `0xF1F8` carries over unchanged
   (the low 3 bits, previously wildcarded for the source register,
   must now likely be FIXED too, changing the MASK's own low nibble).
2. **Effective address**: the 16-bit extension word, SIGN-EXTENDED to
   32 bits (per the real MC68000 - absolute short addresses the
   bottom AND top 32KB of the 32-bit address space via sign extension,
   a real historical hardware fact worth documenting precisely, not
   just implementing).
3. **PC advancement**: `pc += 4` (opcode word + one 16-bit absolute
   address extension word) - same shape as every other one-extension-
   word addressing mode so far.
4. **New ADR needed?** Reason fresh. No base/index register at all is
   a structurally different shape from every mechanism so far (all
   five prior mechanisms read at least one register) - examine
   whether this crosses ADR-0005/ADR-0007 or needs a new one, rather
   than assuming the streak continues.
5. **Non-collision**: this will be the first FIVE-sibling non-
   collision proof (against R0025/R0029/R0033/R0037/R0041's own
   already-real `.L` read rows).

Proceed through Gate 1-5 exactly as R0025-R0044 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0045 freezes, before opening R0046.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
