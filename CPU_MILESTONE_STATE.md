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

**R0062** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0061_CPU_Add_Address_Register_Indirect_Byte_Word**
(2026-08-13, commits `230a2f9` feature + `b4fe3f1` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0061)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4243 total checks (317 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0061) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (56 consecutive Releases,
R0006 through R0061).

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
- Plain Address Register Indirect: READ direction COMPLETE at all
  three sizes (R0059 `.L`, R0061 `.B/.W`). WRITE direction COMPLETE at
  `.L` only (R0060, confirmed read-modify-write). Byte/word WRITE wave
  NOT YET IMPLEMENTED — next candidate (R0062), will close this
  mechanism's own full matrix.
- Remaining, in the same order MOVE itself established each
  mechanism: postincrement; predecrement; displacement; indexed;
  absolute short/long; PC-relative displacement/indexed (read-only,
  per real hardware); immediate (read-only, `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn` (confirmed R0060 at `.L`).
  Every future ADD write-direction Release (byte/word for plain
  indirect — R0062, next — then postincrement, predecrement,
  displacement, indexed, absolute short/long) reuses this HANDLER
  SHAPE (read destination, compute, write back), but the address-
  computation mechanics must still be re-derived per mode, exactly as
  MOVE's own each mechanism required.
- **Byte/word forms use genuine narrow reads/writes** (`am_memory_read8`/
  `write8`, `read16`/`write16` directly at the effective address), not
  masked-down wide operations — confirmed via Musashi's own C decode
  logic at both R0061 (read) and expected to hold at R0062 (write),
  re-confirm don't assume.
- **CCR formula (N/V/C/X/Z bit tricks) is fully general**: works
  identically regardless of operand SOURCE (register/Memory) or ROLE
  (`src`/`dst` term assignment) or WIDTH (8/16/32-bit variants already
  proven R0010/R0013) — reused unchanged at every Release so far,
  always re-verified via a fresh four-quadrant boundary matrix.
- **`read_address_register`/`write_address_register`/
  `am_memory_read8..32`/`write8..32`** — the complete reusable
  primitive set for every future ADD (and eventually SUB/AND/OR)
  addressing-mode Release.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields (bits 11-9, 2-0) always wildcarded;
  MASK is always `0xF1F8`. A fully general, reusable template now.
- When SUB/AND/OR's own turn eventually comes, their own write
  directions are EXPECTED to also be read-modify-write (`<ea> = <ea>
  -/&/| Dn`) but this MUST be verified via Musashi's own C source per
  mnemonic, never assumed from ADD's own finding alone.

## Next Atomic Action

Open Gate 0 for **R0062**: research and plan `ADD.B/W Dn,(An)` — the
byte/word write-direction wave, mirroring R0026->R0028's own pattern,
closing ADD's own plain Address Register Indirect matrix completely
(all three sizes, both directions) — the SECOND ADD mechanism (after
none yet, since plain indirect is ADD's first) to reach that state.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: opmode `100`=byte/`101`=word for the `Dn,<ea>`
   direction (vs `110`=long, R0060) - expected
   `AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
   `AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`. Verify fresh against
   Musashi's own `add 8 re .`/`add 16 re .` rows (already partially
   cited during R0061's own Gate 0 as a byproduct - reuse, re-verify).
2. **Read-modify-write at narrower widths**: confirm via Musashi's own
   C decode logic (`M68KMAKE_OP(add, 8, re, .)` / `add, 16, re, .`,
   already fetched during R0061's own Gate 0 research) that both
   forms use genuine narrow reads/writes (`m68ki_read_8`/`write_8`,
   `m68ki_read_16`/`write_16`) at the effective address - NOT a wider
   read/write masked down.
3. **CCR at narrower width with roles swapped**: confirm R0013's own
   byte/word ADD formula composes correctly when the Memory-read value
   plays the `dst` role (not `src`), re-verified via a full four-
   quadrant boundary matrix per size, mirroring R0060's own `.L`-size
   confirmation.
4. **Two fallible operations per size, same address**: reuse R0060's
   own two-failure-test pattern (read failure; and the documented
   "successful read implies successful write, same shared bounds
   check" finding) at each narrower width.
5. **Non-collision**: against ADD.L Dn,(An) (different opmode),
   ADD.B/W (An),Dn (different opmode), ADD.B/W Dn,Dn (different
   ea-mode), ADDA (byte: none exists; word: opmode 011, unaffected),
   and MOVE's own byte/word write rows (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0062 closes ADD's own plain-indirect matrix (all sizes, both
directions - the mechanism's own FIRST complete state for ADD),
continue through postincrement (R0063+), predecrement, displacement,
indexed, absolute short/long, PC-relative (read-only), immediate
(read-only) - each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases each did.
Watch specifically for postincrement/predecrement's own A7 byte-size
exception (already proven for MOVE, R0031/R0035) needing
re-confirmation for ADD's own byte-sized forms too - this is the next
genuinely NEW fact expected somewhere in ADD's own remaining matrix,
since plain indirect never needed it (no auto-modify side effect).

Proceed through Gate 1-5 exactly as R0025-R0061 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0062 freezes, before opening R0063.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
