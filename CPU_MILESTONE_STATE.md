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

## MILESTONE MARKER: MOVE's own addressing-mode surface is 100%
complete (R0025-R0058). **ADD's own addressing-mode surface is now
ALSO 100% COMPLETE (R0059-R0086)** — all TEN mechanisms (plain Address
Register Indirect, Postincrement, Predecrement, Displacement, Indexed,
Absolute Short, Absolute Long, PC-relative Displacement, PC-relative
Indexed, Immediate), every size each supports, both directions where
real hardware has one. **This is the second of the CPU Architecture
milestone's own multi-mnemonic `<ea>` surfaces to close entirely.**
The next major phase is SUB/CMP/AND/OR/EOR's own `<ea>` support,
starting from Dn,Dn only (their own current state, inherited from the
Dn,Dn arithmetic/logical family established earlier in this
milestone).

---

## Active Release

**R0096** — FROZEN (2026-08-14, commits `0e90c10` feature + `0bbb0c4`
freeze). `SUB.L Dn,-(An)` — R0095's own write-direction mirror,
completing SUB's own Predecrement mechanism at `.L` size across both
directions, mirroring ADD's own R0067 establishment pattern. Same
`0xF1F8` MASK shape; `MATCH = 0x91A0` (from `0x90A0`, the established
`+0x100` opmode step). Reuses R0095's own decrement-before-access
ordering and R0088's own SUB write-direction read-modify-write shape
(re-confirmed fresh via Musashi inspection), with write-back-only-on-
success. Two fallible Memory operations (destination read, destination
write); on either failure the address register is NOT decremented. 21
new tests / 46 new checks (707 total in `test_cpu_sub`). TWO
test-authoring bugs found and fixed during Gate 4 (both subtraction-
operand-order literal mistakes copy-adapted from ADD's own commutative
test set, not defects in the handler — see
`releases/R0096_CPU_Sub_Predecrement_Write/tests/README.md`). No new
ADR (95th consecutive).

**R0097 not yet started.** Gate 0 (Planning) about to begin: the
natural candidate is `SUB.B/W -(An),Dn` (Predecrement's own byte/word
read wave, mirroring ADD's own R0068, including re-confirming the A7
byte-size predecrement exception fresh for SUB).

## Host-Side / Target-Side Validation (as of last freeze, R0096)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 6580 total checks (707 in
  `test_cpu_sub`, 5873 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0096) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (95 consecutive Releases,
R0006 through R0096).

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004.
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone.
- **The historical Amiga Chip RAM / full memory map** — interim
  1024-byte flat backing store (`AM_MEMORY_INTERIM_SIZE`). Belongs to
  a future Memory System milestone. The real 68000's 16-MB/24-bit
  address bus (and any associated bus masking) is explicitly deferred
  here.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005).
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available.

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface: COMPLETE (R0059-R0086).** All ten
mechanisms, every size, both directions where real hardware has one:
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE (R0075-R0077).
- Absolute Long: COMPLETE (R0078-R0080).
- PC-relative Displacement: COMPLETE, its own only direction
  (R0081-R0082).
- PC-relative Indexed: COMPLETE, its own only direction
  (R0083-R0084).
- Immediate: COMPLETE, its own only direction (R0085-R0086).

**SUB's own addressing-mode surface — TWO of ten mechanisms 100%
COMPLETE: plain Address Register Indirect (R0087-R0090) and
Postincrement (R0091-R0094), both at all three sizes, both
directions. Predecrement ESTABLISHED at `.L` size, BOTH directions
(R0095 read, R0096 write) — the THIRD mechanism, `.L` size complete,
byte/word wave still outstanding. SEVEN further mechanisms/waves still
remain (Predecrement's own byte/word wave, Displacement, Indexed,
Absolute Short, Absolute Long, PC-relative Displacement, PC-relative
Indexed, Immediate) to reach the same full completion ADD's own
surface has.**

**CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.** Each
currently supports Dn,Dn only (established earlier in this milestone,
before the ADD/SUB `<ea>` phases began). Key facts to carry forward,
all requiring per-mnemonic re-verification against Musashi's own C
decode logic, never assumed from ADD's own finding alone:
- SUB's own write direction is CONFIRMED read-modify-write
  (`<ea> = <ea> - Dn`), verified directly via the cached Musashi
  source at R0087's own Gate 0 (`M68KMAKE_OP(sub, 32, re, .)`) - not
  merely assumed by analogy with ADD. AND/OR's own eventual write
  directions are still flagged as LIKELY also read-modify-write, by
  analogy, but NOT YET independently confirmed - verify fresh via
  Musashi's own source when either mnemonic's own `<ea>` work begins.
- CMP has NO write direction at all on real hardware (it only sets
  flags) - this is a near-certainty worth confirming immediately at
  Gate 0 of whichever Release first addresses CMP's own `<ea>`
  support, since it changes the shape of that mnemonic's entire
  addressing-mode matrix from the start (no "write" Release needed at
  any mechanism).
- EOR has a role-reversal quirk already documented at MOVE-adjacent
  work (see EOR's own R0017/R0018 history) - re-confirm whether the
  same reversed-role shape applies once EOR gains `<ea>` support
  beyond Dn,Dn.
- The MASK/MATCH derivation scheme (modes 2-6: `0xF1F8`, `mode_value *
  8`; mode 111: `0xF1FF`, sub-mode increments by 1 per sub-form) is
  expected to hold for every one of these mnemonics too, since it is a
  property of the MC68000's own opcode encoding, not of ADD
  specifically - but each mnemonic's own opcode-class top nibble and
  opmode assignment must be freshly derived from the Motorola PRM/
  Musashi source, not guessed.

- **Every other non-MOVE/non-ADD instruction family's own
  addressing-mode support** — MOVEQ, CLR, NOT, SWAP, EXT
  (single-operand/immediate-only, `<ea>` applicability TBD); JMP, JSR,
  MOVEM, MOVEP, LEA, PEA (not started at all).

## Confirmed cross-cutting findings (apply to every future non-ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at all seven
  mechanisms that HAVE a write direction (Immediate and both
  PC-relative mechanisms permanently have none, for three distinct
  reasons — hardware-forbidden destination, hardware-forbidden
  destination, and "not even semantically well-formed,"
  respectively).
- **Byte/word forms use genuine narrow reads/writes** at every ea-mode
  with an actual effective address. Immediate is the sole exception:
  the "narrowing" instead applies to the extension word's own width/
  interpretation (byte-size quirk: fetched as a full 16-bit word,
  masked to the low byte — reused from MOVE's own R0058 finding).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release, every size, every mechanism, across the ENTIRE addressing-
  mode surface now that it's complete.
- **`read_address_register`/`write_address_register`** — NOT used for
  the BASE role by Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, or Immediate.
- **A "reuse across mnemonic boundary" pattern**: facts that are
  properties of the ADDRESSING MODE ITSELF (base formulas, "no write
  direction" facts, extension-word formats, byte-size quirks) are
  safely reused directly from MOVE's own findings without re-deriving
  via fresh Musashi inspection each time — confirmed successfully
  across ADD's ENTIRE addressing-mode surface (R0059-R0086). Facts
  about a SPECIFIC INSTRUCTION's own semantics (read-modify-write vs.
  overwrite, fallible-operation counts on writes, whether a write
  direction exists at all) must always be re-verified fresh per
  mnemonic — this distinction is expected to matter MORE, not less,
  once SUB/CMP/AND/OR/EOR begin, since their own write-direction facts
  are explicitly flagged above as "likely but unverified."
- **MATCH/MASK derivation for ADD, modes 2-6**: MASK always `0xF1F8`.
  Mode 111: MASK always `0xF1FF`, sub-mode values increment by 1 per
  sub-form — this sequence is now CLOSED for ADD (Immediate, sub-mode
  100, was the last sub-form). The SAME derivation scheme is expected
  to apply to SUB/CMP/AND/OR/EOR's own future `<ea>` mechanisms, but
  each mnemonic's own opcode-class top nibble/opmode assignment must
  be freshly derived, never assumed to match ADD's own numeric values.
- **Test-authoring pitfalls, four independently-tracked categories**:
  (1) boundary/access-width literals must be re-derived exactly for
  the access width in play; (2) a test's own computed target address
  must not overlap the opcode/extension-word's own placement in
  Memory; (3) this project's warnings-as-errors build config catches
  some test mistakes (e.g. out-of-bounds array indexing) at COMPILE
  time, before any test executable runs; (4) [R0096] for a
  non-commutative operation (SUB's `dst - src`, unlike ADD's
  commutative `dst + src`), test literals copy-adapted from a
  commutative mnemonic's own test set must have their operand roles
  re-checked, not copied verbatim — the established pattern for
  "poisoned register participates in the computation" tests is to set
  the OTHER operand to `<poisoned_value> <op> <desired_result>` (e.g.
  `0xDEAD0005u + 4u` for a subtraction expected to yield `4u`), never
  a plain arbitrary literal. All four apply to every future
  addressing-mode Release, regardless of mnemonic.
- **Francesco's own mid-session verification request (2026-08-14)**:
  three technical claims investigated and reported back, none required
  a code change — see `aminds_dev_process.md` for full detail. DURABLE
  LESSON: when Francesco sends a verification request with explicit
  "only intervene if truly necessary," investigate each claim
  independently against the actual code/tests/architecture before
  changing anything.

## Next Atomic Action

Open Gate 0 for **R0097**: the natural candidate is `SUB.B/W -(An),Dn`
(Predecrement's own byte/word read wave, mirroring ADD's own R0068).

Key research questions Gate 0 must resolve, not assume:

1. **Re-confirm the A7 byte-size predecrement exception fresh for
   SUB** — MOVE's own R0035 finding (A7 always decrements by 2, not 1,
   for a byte-sized predecrement, to keep the stack word-aligned) is
   expected to apply unchanged, but this is the FIRST SUB Release
   where it becomes observable (R0095/R0096 were `.L`-only) — verify
   with a dedicated test, not by assumption.
2. **MATCH derivation**: opmode `000`/`001` (byte/word read) at
   ea-mode `100` (predecrement) — expected via the established
   `mode_value * 8` arithmetic already closed for modes 2-6, re-derive
   via direct bit construction rather than assumed from `.L`'s own
   `0x90A0`.
3. **Byte/word narrow-read shape**: expected a genuine narrow
   (1-byte/2-byte) Memory read at the decremented address, mirroring
   every prior byte/word wave's own finding — re-verify fresh per the
   R0087→R0088 documentation-correction lesson (always re-read the
   actual cited handler, never pattern-match blindly).
4. **New ADR needed?** Reason fresh — expected "no" (96th consecutive
   candidate).

Continue through SUB's own remaining mechanisms/waves (Predecrement's
own byte/word wave, Displacement, Indexed, Absolute Short, Absolute
Long, PC-relative Displacement, PC-relative Indexed, Immediate) one at
a time, each mirroring ADD's own R0066-R0086 sequence but with SUB's
own CCR formula and (once independently confirmed rather than
assumed) write-direction shape. Once SUB's own entire addressing-mode
surface reaches 100% completion,
mirroring ADD's own R0086 milestone, move to the next mnemonic in this
phase (CMP, AND, OR, or EOR — chosen fresh by that transition's own
Gate 0, with CMP's own write-direction absence confirmed via Musashi's
own table BEFORE any CMP `<ea>` code is written, since it changes that
mnemonic's entire addressing-mode matrix shape from the start).

Proceed through Gate 1-5 exactly as R0025-R0095 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after every freeze. Continue this loop without
stopping to report until the entire CPU Architecture milestone is
complete, or an actual bare-metal Raspberry Pi 4 validation step is
reached, or a genuinely insurmountable blocker occurs.
