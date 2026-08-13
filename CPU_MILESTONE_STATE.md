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
complete (R0025-R0058); the milestone's NEXT PHASE (non-MOVE `<ea>`
support) is under way, starting with ADD (R0059+)

---

## Active Release

**R0061** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0060_CPU_Add_Address_Register_Indirect_Write**
(2026-08-13, commits `7db7368` feature + `01ba179` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0060)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4159 total checks (233 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0060) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (55 consecutive Releases,
R0006 through R0060).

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

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface — IN PROGRESS:**
- Plain Address Register Indirect: `.L` size COMPLETE both directions
  (R0059 read, R0060 write - the write direction confirmed a genuine
  READ-MODIFY-WRITE, `<ea> = <ea> + Dn`, the first of its kind in this
  project). Byte/word waves NOT YET IMPLEMENTED — next candidate
  (R0061 read, R0062 write, or reason fresh whether to bundle).
- Remaining, in the same order MOVE itself established each
  mechanism: postincrement; predecrement; displacement; indexed;
  absolute short/long; PC-relative displacement/indexed (read-only,
  per real hardware); immediate (read-only, `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete (sequencing decision
reasoned at R0058's own freeze, preserved in git history).

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## *** CONFIRMED PATTERN FROM R0060: NOT EVERY WRITE DIRECTION IS A
PLAIN OVERWRITE — CHECK EACH MNEMONIC'S OWN SEMANTIC FRESH ***

ADD's own write direction (R0060) is a read-modify-write
(`<ea> = <ea> + Dn`), confirmed via Musashi's own C decode logic, not
assumed from the opcode table's row shape alone. This is the FIRST
read-modify-write pattern in the project's history — every one of
MOVE's own ten write-direction mechanisms was a pure overwrite. Every
future ADD addressing-mode Release's own write-direction wave (byte/
word, postincrement, predecrement, displacement, indexed, absolute
short/long) will ALSO be a read-modify-write, by the same real-
hardware semantic (`<ea> = <ea> + Dn` applies uniformly across every
addressing mode for ADD, not just plain indirect) - reuse R0060's own
handler SHAPE (read, compute, write) for each, but still re-verify the
specific address-computation mechanics fresh per mode, exactly as
MOVE's own each mechanism required. When SUB/AND/OR's own turn comes
(each also has a genuine `<ea>` destination form on real hardware),
their own write directions are LIKELY also read-modify-write (SUB:
`<ea> = <ea> - Dn`; AND: `<ea> = <ea> & Dn`; OR: `<ea> = <ea> | Dn`)
but this must be VERIFIED via Musashi's own C source for EACH
mnemonic when its own turn comes, never assumed from ADD's own
finding alone - a distinct mnemonic could in principle work
differently.

## Precedent Library

- `read_address_register`/`write_address_register` — confirmed
  reusable across a MNEMONIC boundary (R0059/R0060), not just within
  MOVE.
- `am_memory_read8`/`read16`/`read32` and `write8`/`write16`/`write32`
  — the complete Memory primitive set.
- R0010's own ADD CCR formula (N/V/C/X/Z bit-trick computations) —
  confirmed to compose correctly regardless of operand SOURCE
  (register vs Memory) or ROLE (which term is `src`, which is `dst`)
  — reused unchanged at R0059 and R0060 with different role
  assignments each time, always re-verified via a fresh four-quadrant
  boundary matrix rather than assumed.
- The read-modify-write HANDLER SHAPE (read destination, compute with
  register operand, write result back to the SAME address) — newly
  established at R0060, expected to be REUSED (not re-derived) for
  every future ADD write-direction Release at every addressing mode.
- MATCH/MASK derivation for ADD: opmode field (bits 8-6) selects
  size+direction (`000`/`001`/`010` = byte/word/long `<ea>,Dn`;
  `100`/`101`/`110` = byte/word/long `Dn,<ea>`), ea-mode field (bits
  5-3) selects the addressing mode, both register fields (bits 11-9,
  2-0) always wildcarded. This is now a fully general template for
  every remaining ADD encoding — confirm each specific MATCH value
  against Musashi's own table row, but the DERIVATION METHOD itself
  no longer needs re-discovering.
- Ground-truth citation discipline — when a write-direction Release's
  own semantic is genuinely in question (i.e. every mnemonic OTHER
  than MOVE, until proven otherwise), fetch Musashi's own C decode
  logic (`M68KMAKE_OP(...)` body), not just the opcode table row.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — will
  be needed for R0061/R0062's own byte/word forms.
- "Reuse findings, but re-verify before trusting," "re-confirm don't
  assume per-mechanism," and the full test-authoring self-check list
  — all carry forward.

## Next Atomic Action

Open Gate 0 for **R0061**: research and plan ADD's own byte/word wave
for plain Address Register Indirect - `ADD.B/W (An),Dn` (read
direction, mirroring R0027's own pattern) as the next candidate,
followed by `ADD.B/W Dn,(An)` (write direction, read-modify-write at
narrower widths, mirroring R0028's own pattern) as R0062 - reason
fresh at Gate 0 whether bundling read+write together in one Release
is justified (unlike every MOVE addressing mode, which always split
read/write into separate Releases, ADD's own byte/word forms might be
small enough to bundle - but do not default either way without
reasoning it through, the same discipline every sequencing choice in
this milestone has received).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: opmode `000`=byte/`001`=word for the `<ea>,Dn`
   direction (mirroring R0013's own byte/word derivation from R0010's
   own `.L` opmode `010`), combined with ea-mode `010` (Address
   Register Indirect) - expected `AM_CPU_OPCODE_ADD_B_AI_DN_MATCH =
   0xD010`, `AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050` (verify fresh,
   don't assume from arithmetic alone). For the write direction
   (`Dn,<ea>`), opmode `100`=byte/`101`=word - expected
   `AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
   `AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`.
2. **Byte-sized read-modify-write specifics**: confirm via Musashi's
   own C decode logic that the byte write form ALSO reads the
   destination's own current byte (not a wider read masked down, the
   way R0058's own Immediate byte form needed) before adding and
   writing back - expected to be a straightforward byte-width version
   of R0060's own read-modify-write shape, but verify fresh.
3. **CCR at narrower width**: confirm R0013's own byte/word ADD CCR
   formulas (computed AT the narrower width, not derived from a
   32-bit computation - R0013's own key finding) apply unchanged when
   one operand is Memory-sourced/Memory-destined.
4. **Non-collision**: against ADD.L's own AI/DN_AI rows (different
   opmode), ADD.B/W Dn,Dn's own rows (different ea-mode), ADDA (opmode
   `011`/`111`, unaffected), and MOVE's own byte/word AI rows
   (different top nibble).
5. **New ADR needed?** Reason fresh - expected "no," consistent with
   R0059/R0060's own reasoning.

After ADD's own plain-indirect matrix is fully complete (byte/word
read+write), continue through postincrement, predecrement,
displacement, indexed, absolute short/long, PC-relative (read-only),
immediate (read-only) — each Release re-confirming "no new mechanism"
or identifying what IS new, exactly as MOVE's own 34 Releases each
did, never defaulting either way. Watch specifically for postincrement/
predecrement's own A7 byte-size exception (already proven for MOVE,
R0031/R0035) needing re-confirmation for ADD's own byte-sized forms
too.

Proceed through Gate 1-5 exactly as R0025-R0060 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0061 freezes, before opening R0062.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
