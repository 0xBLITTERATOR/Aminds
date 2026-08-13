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
complete (R0025-R0058); ADD's own FIRST FIVE addressing-mode
mechanisms (plain Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed) are ALL 100% complete at `.L`
size, both directions (R0059-R0073) — FIVE of ADD's own ten mechanisms
now fully closed at `.L` size (HALFWAY through ADD's own addressing-
mode surface)

---

## Active Release

**R0074** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0073_CPU_Add_Indexed_Write**
(2026-08-13, commits `4d36217` feature + `4c651b7` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0073)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5292 total checks (1366 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0073) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (71 consecutive Releases,
R0006 through R0073).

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

**ADD's own addressing-mode surface — HALFWAY DONE:**
- Plain Address Register Indirect: COMPLETE all sizes both directions
  (R0059-R0062).
- Postincrement: COMPLETE all sizes both directions (R0063-R0065).
- Predecrement: COMPLETE all sizes both directions (R0066-R0068).
- Displacement: COMPLETE all sizes both directions (R0069-R0071).
- Indexed: COMPLETE at `.L` size, both directions (R0072-R0073). Byte/
  word waves NOT YET IMPLEMENTED — next candidate (R0074+).
- Remaining, in the same order MOVE itself established each
  mechanism: absolute short; absolute long; PC-relative displacement/
  indexed (read-only, per real hardware); immediate (read-only,
  `<ea>,Dn` form only).

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete. SUB/AND/OR's own
eventual write directions are flagged as LIKELY also read-modify-
write (by analogy with ADD's own finding), but this must be verified
fresh per mnemonic against Musashi's own C decode logic when reached
— never assumed from ADD's own finding alone.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at all five
  mechanisms completed so far.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every addressing mode reached so far, AND (R0072/R0073)
  reusable at a SECOND distinct register role (index, not just base)
  within the same handler, in both directions.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither, confirmed for both the base AND index register roles.
- **Extension-word shape**: a mechanism with an extension word fetches
  it FIRST (at `pc+2`), and on ANY subsequent fallible operation
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. `pc` advances by 4 (not 2) only on full success. TWO
  DISTINCT extension-word FORMATS confirmed genuinely different:
  Displacement's own simple 16-bit signed field, and Indexed's own
  brief format (index type/number/size + 8-bit displacement).
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode (modes 2-6 only - plain indirect through indexed); both
  register fields always wildcarded; MASK always `0xF1F8`. The
  ea-mode field's own raw contribution is `mode_value * 8`: mode 2 =
  `0x10` through mode 6 = `0x30`, confirmed at every mechanism, both
  directions, for the FULL mode-2-through-6 span. Mode 7 (the
  "extended" mode-111 space - absolute short/long, PC-relative,
  immediate) uses a DIFFERENT sub-selector scheme (the register field
  selects the sub-form, not a size), per MOVE's own R0045+ findings -
  to be re-derived fresh when reached, NOT assumed to follow the
  simple `mode_value * 8` rule that governed every mechanism so far.

## Next Atomic Action

Open Gate 0 for **R0074**: research and plan `ADD.B/W (d8,An,Xn),Dn`
and `ADD.B/W Dn,(d8,An,Xn)` — the byte/word indexed waves, mirroring
MOVE's own R0043->R0044 pattern (like R0061/R0065/R0068/R0071 did for
the prior mechanisms).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: derive byte/word MATCH values by opmode substitution
   from R0072's own `.L` read match (`0xD0B0`) and R0073's own `.L`
   write match (`0xD1B0`), the same way R0061/R0065/R0068/R0071
   derived byte/word from their own `.L` matches. Confirm against the
   cached Musashi opcode-table source before committing to code.
2. **No A7 exception**: re-confirm (trivially, since Indexed has no
   auto-modify at all) that neither byte-size exception applies here,
   for either the base or index register, for completeness of the
   record.
3. **Read-modify-write shape for the write direction**: re-confirm
   that `ADD.B/W Dn,(d8,An,Xn)` follows R0073's own three-fallible-
   operation shape at narrow width.
4. **CCR**: identical narrow-width formula already proven, re-
   confirmed via boundary matrices at the new addressing mode.
5. **Non-collision**: against R0072's/R0073's own `.L` indexed rows,
   other byte/word rows at other mechanisms, and MOVE's own byte/word
   indexed rows (different top nibble).
6. **New ADR needed?** Reason fresh - expected "no."

After R0074 closes ADD's own Indexed matrix at all three sizes, both
directions — completing ADD's own FIRST FIVE mechanisms fully, at
every size — continue with absolute short/long, PC-relative
(read-only), immediate (read-only). Absolute short/long/PC-relative/
immediate all live in mode-111's own DIFFERENT sub-selector scheme
(register field selects sub-form, not size) — re-derive fresh from
MOVE's own R0045+ findings, do not assume the simple `mode_value * 8`
rule transfers.

Proceed through Gate 1-5 exactly as R0025-R0073 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0074 freezes, before opening R0075.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
