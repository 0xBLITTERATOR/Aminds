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

**R0086** — FROZEN (2026-08-14, commits `a531c16` feature + `237e1c8`
freeze). `ADD.B/W #imm,Dn`, Immediate's own byte/word wave — the LAST
piece needed to close ADD's own entire addressing-mode surface. Reused
MOVE's own R0058 byte-size quirk (a byte-sized immediate is read via a
FULL 16-bit `am_memory_read16` and masked to its own low byte, not a
direct `am_memory_read8`), re-verified fresh rather than assumed. Same
`0xF1FF` MASK, `MATCH` values `0xD03C`/`0xD07C` via the established
`0x40`-per-opmode-step arithmetic. `pc += 4` both sizes. Only one
fallible Memory operation per size — no effective-address-read failure
category exists. 24 new tests / 48 new checks (2065 total in
`test_cpu_add`). Zero test-authoring bugs. No new ADR (85th
consecutive).

**R0087 not yet started.** Gate 0 (Planning) about to begin: the first
Release of the NEXT major phase — SUB/CMP/AND/OR/EOR's own `<ea>`
support. Candidate mnemonic and mechanism TBD by that Release's own
Gate 0 research.

## Host-Side / Target-Side Validation (as of last freeze, R0086)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5991 total checks (2065 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0086) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (85 consecutive Releases,
R0006 through R0086).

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

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
This is now the CPU Architecture milestone's own NEXT MAJOR PHASE.
Each currently supports Dn,Dn only (established earlier in this
milestone, before the ADD `<ea>` phase began). Key facts to carry
forward, all requiring per-mnemonic re-verification against Musashi's
own C decode logic, never assumed from ADD's own finding alone:
- SUB/AND/OR's own eventual write directions are flagged as LIKELY
  also read-modify-write (`<ea> = <ea> OP Dn`), by analogy with ADD's
  own finding.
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
- **Test-authoring pitfalls, two independently-tracked categories**:
  (1) boundary/access-width literals must be re-derived exactly for
  the access width in play; (2) a test's own computed target address
  must not overlap the opcode/extension-word's own placement in
  Memory. Both apply to every future addressing-mode Release,
  regardless of mnemonic.
- **Francesco's own mid-session verification request (2026-08-14)**:
  three technical claims investigated and reported back, none required
  a code change — see `aminds_dev_process.md` for full detail. DURABLE
  LESSON: when Francesco sends a verification request with explicit
  "only intervene if truly necessary," investigate each claim
  independently against the actual code/tests/architecture before
  changing anything.

## Next Atomic Action

Open Gate 0 for **R0087**: the FIRST Release of the CPU Architecture
milestone's own NEXT MAJOR PHASE — SUB/CMP/AND/OR/EOR's own `<ea>`
support, beyond each mnemonic's own current Dn,Dn-only state.

Key research questions Gate 0 must resolve, not assume:

1. **Choose the starting mnemonic and mechanism.** Recommended
   approach (not mandated): mirror ADD's own establishment order
   (plain Address Register Indirect first), and pick ONE mnemonic to
   carry all the way through its own full ten-mechanism matrix before
   starting the next (the same "one mnemonic's full matrix before the
   next" discipline this milestone has followed throughout), OR bundle
   the read-direction, plain-Address-Register-Indirect establishment
   across multiple mnemonics in one Release the way earlier Dn,Dn
   waves sometimes bundled AND+OR — reason this fresh, don't assume
   either approach without stating why.
2. **Confirm CMP's own write-direction absence FIRST**, before writing
   any CMP code at all, via direct inspection of the cached Musashi
   opcode-table source — this changes CMP's own entire addressing-mode
   matrix shape from the very first CMP `<ea>` Release onward (no
   "write" Release needed at any mechanism, unlike ADD/SUB/AND/OR).
3. **Confirm SUB/AND/OR's own read-modify-write shape** fresh via
   Musashi's own C decode logic for whichever mnemonic is chosen
   first — do not assume from ADD's own finding.
4. **Re-derive each mnemonic's own opcode-class top nibble and opmode
   assignment** from the Motorola PRM/Musashi source — SUB, CMP, AND,
   OR, EOR each have their own distinct top-nibble bit pattern (SUB's
   own Dn,Dn opcode class is already established in this codebase from
   earlier in the milestone; reuse that top nibble, don't re-derive
   from scratch, but DO re-derive the opmode-to-ea-mode MASK/MATCH
   arithmetic fresh for the new `<ea>` mechanisms).
5. **New ADR needed?** Reason fresh — expected "no" (86th consecutive
   candidate), since this is the same dispatch-table-row-per-opcode
   mechanism (ADR-0007) applied to a new mnemonic, not a new
   architectural pattern.

Proceed through Gate 1-5 exactly as R0025-R0086 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0087 freezes. Continue this loop without
stopping to report until the entire CPU Architecture milestone is
complete, or an actual bare-metal Raspberry Pi 4 validation step is
reached, or a genuinely insurmountable blocker occurs.
