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

## *** MILESTONE MARKER: MOVE'S OWN ADDRESSING-MODE SURFACE IS 100%
COMPLETE (as of R0058) ***

R0025 through R0058 (34 consecutive Releases) built out MOVE's own
complete addressing-mode surface: ten mechanisms (plain Address
Register Indirect, Postincrement, Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long, PC-relative Displacement, PC-relative
Indexed, Immediate), every size each supports, both read and write
directions where real MC68000 hardware permits them. This is the
single largest, most thoroughly-proven body of address-computation
logic in the project, and it is now considered a STABLE, REUSABLE
FOUNDATION — every non-MOVE instruction family's own `<ea>` work from
this point forward should REUSE this already-proven address
computation, not re-derive it.

The EXPLICIT SEQUENCING DECISION (in effect since R0044's own freeze)
is now fully satisfied. The milestone's next phase begins: **the first
non-MOVE instruction family's own `<ea>` support.**

---

## Active Release

**R0059** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0058_CPU_Move_Immediate_Byte_Word**
(2026-08-13, commits `e37afc1` feature + `42fcf0b` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0058)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4065 total checks (2219 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0058) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (53 consecutive Releases,
R0006 through R0058).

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

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).** No
gaps remain for MOVE except the explicitly-excluded, permanently
out-of-scope forms already documented in each Release's own docs:
memory-to-memory MOVE (`(An),(An)` etc.), An-direct-as-source (the
reverse of MOVEA), and any write-direction form of the three
structurally read-only mechanisms (PC-relative Displacement,
PC-relative Indexed, Immediate).

**Every non-MOVE instruction family's own addressing-mode support —
NOW THE ACTIVE WORK, opening with R0059.** This is expected to be the
single largest remaining body of work in the CPU Architecture
milestone. Current state of non-MOVE mnemonics (all `Dn,Dn` forms
only, no `<ea>` support of any kind yet):

- **ADD** (R0010 `.L`, R0013 `.B/.W`) — real MC68000 hardware has
  BOTH `<ea>,Dn` (opmode 0dd, memory/register source) and `Dn,<ea>`
  (opmode 1dd, memory destination) forms, at every size.
- **SUB** (R0011 `.L`, R0014 `.B/.W`) — same two-direction shape as
  ADD.
- **CMP** (R0012 `.L`, R0015 `.B/.W`) — `<ea>,Dn` ONLY on real
  hardware (no memory-destination form; CMPM, memory-to-memory
  compare, is a separate, not-yet-implemented opcode family).
- **AND** (R0016 `.L`, R0019 `.B/.W`) — same two-direction shape as
  ADD/SUB.
- **OR** (R0016 `.L`, R0019 `.B/.W`) — same two-direction shape as
  ADD/SUB/AND.
- **EOR** (R0017 `.L`, R0018 `.B/.W`) — `Dn,<ea>` ONLY on real
  hardware (EOR's own forward `<ea>,Dn` form does not exist; a Dn
  operand is always the source, `<ea>` always the destination — this
  reversed-role shape was R0017's own key finding).
- **MOVEQ, CLR, NOT, SWAP, EXT** — single-operand or immediate-only
  mnemonics; `<ea>` support does not apply to these in the same way
  (CLR/NOT already operate on Dn only in this project; real hardware
  DOES support `<ea>` forms of CLR/NOT too, a separate future gap not
  yet flagged in detail here).
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started at all; LEA/PEA
  in particular are ADDRESS-COMPUTATION-ONLY instructions (no data
  read at the effective address, just the address itself loaded into
  An or pushed) — a genuinely different consumption pattern than every
  MOVE/ADD/SUB/etc. instruction built so far, worth flagging as a
  distinct future mechanism, not just "another mnemonic using the same
  <ea> computation."

## Precedent Library — MOVE's own addressing-mode work (COMPLETE, now
purely a reference for reuse — no longer actively growing via new
MOVE releases)

- `read_address_register(cpu, reg)` — the A7/usp/ssp-aliasing helper,
  proven across every base/index register role in every mechanism.
  REUSE THIS UNCHANGED for any future mnemonic's own `<ea>` handler
  that reads a base or index register.
- `write_address_register(cpu, reg, value)` — the write-back mirror,
  proven for postincrement/predecrement's own side effects. REUSE
  UNCHANGED for any future mnemonic's own postincrement/predecrement
  `<ea>` support (ADD/SUB/AND/OR/CMP's own `(An)+`/`-(An)` forms, when
  they arrive, should reuse this exactly as MOVE's own R0029/R0033
  did).
- `am_memory_read8`/`read16`/`read32` and `write8`/`write16`/`write32`
  — the complete Memory primitive set, already covering every width
  this project needs.
- The extension-word-read-at-pc-plus-2 primitive, the `int64_t`-widen-
  then-truncate signed-arithmetic idiom, R0041's own three-term sum
  (base+index+displacement), and R0053's own `cpu->pc+2` PC-relative
  base — ALL of MOVE's own address-computation ARITHMETIC is proven
  and reusable verbatim. A future mnemonic's own `<ea>` handler should
  never need to re-derive HOW to compute an effective address for any
  of the ten mechanisms — only how to consume the value once fetched
  (which for arithmetic/logical mnemonics means combining it with a
  Dn operand per that mnemonic's own already-established R0010-R0019
  CCR formula, not deriving a new CCR formula).
- MATCH/MASK-derivation discipline: three distinct substitution kinds
  (size-marker top-nibble, dest-mode-field step arithmetic, fixed-low-
  3-bits mode-111 sub-selector) — all directly reusable for deriving
  ADD/SUB/CMP/AND/OR/EOR's own `<ea>` opcode encodings, since the
  EFFECTIVE-ADDRESS FIELD (bits 5-0 for the `<ea>,Dn` opmodes) occupies
  the exact same bit positions MOVE's own SOURCE field always did.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — reuse
  for any future mnemonic's own byte/word `<ea>`-sourced form that
  writes back to a narrower-than-32-bit destination.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) — still
  the governing pattern; expect the dispatch table to grow
  substantially (potentially several hundred more rows) as non-MOVE
  `<ea>` support is built out across six-plus mnemonics × ten
  mechanisms × up to three sizes × up to two directions. Revisit
  ADR-0007's own "linear scan is fine" conclusion if/when the table
  size genuinely becomes a measured performance concern — not
  preemptively.
- Ground-truth citation discipline, "reuse findings but re-verify
  before trusting," "re-confirm don't assume per-mechanism," and the
  full seven-lesson test-authoring self-check list — ALL carry forward
  unchanged into the non-MOVE phase.

## Next Atomic Action

**Open Gate 0 for R0059**, the FIRST Release of the CPU Architecture
milestone's new phase: non-MOVE instruction family `<ea>` support.

### The starting-mnemonic decision, reasoned fresh (not defaulted)

Two broad sequencing strategies were weighed explicitly:

**(A) One mnemonic, full addressing-mode matrix, before moving to the
next mnemonic** — mirrors exactly how MOVE itself was built
(R0025-R0058, one mechanism established thoroughly, then reused).

**(B) One addressing mode, across all six ready mnemonics (ADD/SUB/
CMP/AND/OR/EOR), before moving to the next addressing mode** — would
keep every mnemonic simultaneously partially complete for a long
stretch.

**Decision: (A).** Rationale: MOVE's own 34-Release buildout was large
because it had to PROVE the address-computation arithmetic itself for
ten genuinely distinct mechanisms — that work is now DONE and
reusable verbatim. What remains unproven for any non-MOVE mnemonic is
a much narrower question: how does an `<ea>`-sourced (or `<ea>`-
destined) operand compose with THAT MNEMONIC's OWN CCR formula
(already established for its own `Dn,Dn` form, R0010-R0019)? Proving
this thoroughly ONCE, for one mnemonic across its own full addressing-
mode matrix, is expected to answer the SAME question for every other
mnemonic almost immediately by direct analogy (much as R0026 already
proved "write-direction is a pure combination, no new mechanism" once
and every subsequent mechanism's own write-direction Release reused
that finding). Strategy (B) would instead re-scatter this same open
question six times in parallel with no mnemonic ever reaching a
reassuring "fully proven" state — worse for both reasoning clarity and
the Manifest's own "Smallest Correct Change" / incremental-proof
discipline this milestone has followed throughout.

### Which mnemonic to start with, reasoned fresh

**Decision: ADD.** Rationale: ADD is this project's own first
arithmetic mnemonic (R0010), has the FULLEST real-hardware form set of
any ready candidate (both `<ea>,Dn` AND `Dn,<ea>` directions, all
three sizes — the same "read direction first, then write direction"
shape MOVE's own mechanisms all followed), and its own CCR computation
(genuine signed-overflow V and unsigned-carry C, X mirroring C) is the
MOST complex of the six ready mnemonics. Establishing "how does
`<ea>`-sourced data compose with a genuinely data-dependent CCR
formula" using the hardest case first means SUB (a structurally
similar V/C formula) becomes a near-immediate reuse, CMP (ADD/SUB's
own formula shape but read-only, no X) becomes a straightforward
simplification, and AND/OR/EOR (trivial V/C-clear CCR shape, already
the simplest of the six) become close to mechanical extensions once
the general pattern is proven. This mirrors R0041's own precedent
(tackling Indexed addressing, the most complex mechanism, deliberately
before the remaining simpler ones) rather than starting with the
easiest case and hoping the pattern generalizes upward.

### R0059 itself: `ADD.L (An),Dn`

Mirrors R0025's own `MOVE.L (An),Dn` exactly in structure — the first
Release of a new addressing-mode mechanism for a new mnemonic reuses
`read_address_register` unchanged for the base register, reuses
`am_memory_read32` unchanged for the fetched value, and combines that
fetched value with R0010's own already-proven ADD.L CCR formula
(genuine V/C computation), with the DESTINATION register (not the
source) always being the two-operand instruction's own `Dn,Dn`-style
second operand-and-result, per real MC68000 opmode-000 semantics
(`<ea> + Dn -> Dn`).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: ADD's own opmode field (bits 8-6) already
   distinguishes size AND direction for `Dn,Dn` (R0010's own
   `1101 DDD 010 000 SSS`, opmode `010` = long, `<ea>+Dn->Dn`, `<ea>`
   fixed at mode 000/Dn-direct). For `<ea>,Dn` with `<ea>` = plain
   Address Register Indirect (mode 010), the encoding becomes
   `1101 DDD 010 010 AAA` — verify this against Musashi's own table
   fresh (the "add" mnemonic's own general `<ea>,Dn` catch-all rows),
   don't assume from MOVE's own analogous derivation alone since ADD's
   own opmode field placement differs from MOVE's own mode/register
   split.
2. **MASK derivation**: expect `0xF1F8`-shaped (opmode fixed at `010`,
   `<ea>` mode fixed at `010`, register field wildcarded) — re-derive
   from ADD's own actual bit layout, don't assume MOVE's own mask
   shapes transfer numerically (they won't, since ADD's own opmode
   field occupies bits 8-6, not MOVE's own bits 13-12).
3. **CCR computation with a Memory-sourced operand**: confirm R0010's
   own V/C formulas (already proven for two REGISTER operands) apply
   unchanged when one operand is Memory-sourced instead - the
   arithmetic itself shouldn't care where the operand came from, but
   this must be confirmed, not assumed, per the standing discipline.
4. **New ADR needed?** Reason fresh. Strong expectation: NO - ADR-0007
   still governs (one more row), ADR-0005 still governs (reused Memory
   primitives) - a new MNEMONIC combined with an ALREADY-PROVEN
   addressing mechanism is not a new architectural boundary, mirroring
   every "mirror release" finding throughout MOVE's own history. State
   this reasoning explicitly rather than defaulting.
5. **Non-collision**: ADD's own opcode space (top nibble `1101`) is
   already partially populated by R0010/R0013's own `Dn,Dn` rows and
   ADDA (if any exists yet - check) - verify no collision with
   existing ADD-family rows, MULU/MULS's own opmode-011/111 exclusion
   (already documented in R0010's own docs, re-confirm it still holds
   for the new `<ea>,Dn` opmode `010` row), and every OTHER mnemonic's
   own top-nibble space (no collision expected, different top nibble
   entirely, but confirm).

After R0059 establishes ADD's own plain-indirect read form, the
natural sequence (mirroring MOVE's own R0025-R0028 exactly) is: ADD.L
Dn,(An) (write direction, R0060), ADD.B/W (An),Dn (byte/word read
wave, R0061), ADD.B/W Dn,(An) (byte/word write wave, R0062) - closing
ADD's own plain-indirect matrix - then continuing through
postincrement, predecrement, displacement, indexed, absolute short/
long, PC-relative displacement/indexed, and immediate (read-only,
`<ea>,Dn` form only, no write-direction release needed) in the same
order MOVE itself established them. This is a PROJECTED sequence, not
a locked-in one - reassess at each Release's own Gate 0 whether the
"no new mechanism, pure reuse" expectation continues to hold, exactly
as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0058 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0059 freezes, before opening R0060.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
