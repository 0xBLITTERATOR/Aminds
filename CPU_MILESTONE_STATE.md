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
complete (R0025-R0058); ADD's own plain Address Register Indirect,
Postincrement, AND Predecrement mechanisms are ALL 100% complete, all
three sizes, both directions (R0059-R0068) — THREE of ADD's own ten
mechanisms now fully closed

---

## Active Release

**R0069** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0068_CPU_Add_Predecrement_Byte_Word**
(2026-08-13, commits `fdd72e3` feature + `9158002` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0068)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 4917 total checks (991 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0068) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (65 consecutive Releases,
R0006 through R0068).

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
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE at all three sizes, both directions
  (R0063-R0065). MOVE's own A7 byte-size postincrement exception
  (R0031/R0032) CONFIRMED to transfer to ADD, both directions.
- Predecrement: COMPLETE at all three sizes, both directions
  (R0066-R0068). MOVE's own A7 byte-size PREdecrement exception
  (R0035/R0036) CONFIRMED to transfer to ADD, both directions.
- Remaining, in the same order MOVE itself established each
  mechanism: displacement (NEXT); indexed; absolute short/long;
  PC-relative displacement/indexed (read-only, per real hardware);
  immediate (read-only, `<ea>,Dn` form only).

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
  direction is always `<ea> = <ea> + Dn`, confirmed at every mechanism
  and size reached so far (plain indirect, postincrement, predecrement
  — all three sizes each).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every addressing mode reached so far.
- **THE A7 BYTE-SIZE EXCEPTIONS TRANSFER TO ADD** (postincrement:
  R0065; predecrement: R0068): confirmed in both directions and both
  privilege modes for both auto-modify mechanisms. This is now
  established as a property of the A7 REGISTER ITSELF (aliased
  identically regardless of which opcode manipulates it), not of any
  particular mnemonic — high confidence (not yet verified) this
  transfers to SUB/AND/OR's own eventual auto-modify forms too, to be
  confirmed fresh when reached.
- **Ordering convention**: the address register is only ever modified
  AFTER the relevant Memory operation(s) succeed. Established at
  R0029/R0030/R0031/R0033/R0034/R0035 (MOVE), re-confirmed at every
  ADD Release from R0059 through R0068. This ordering pattern now
  governs every future auto-modify addressing-mode Release.
- **MATCH/MASK derivation for ADD**: opmode field (bits 8-6) selects
  size+direction; ea-mode field (bits 5-3) selects the addressing
  mode; both register fields always wildcarded; MASK always `0xF1F8`.
  The ea-mode field's own raw contribution is `mode_value * 8`: plain
  indirect (mode 2) = `0x10`, postincrement (mode 3) = `0x18`,
  predecrement (mode 4) = `0x20`. Displacement is mode 5, contributing
  `0x28` — a `+0x18` step from plain indirect's own match (predicted,
  not yet verified for R0069).

## Next Atomic Action

Open Gate 0 for **R0069**: research and plan `ADD.L (d16,An),Dn` — the
FOURTH ADD addressing-mode mechanism, Displacement, mirroring MOVE's
own R0037 establishment pattern.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: MC68000 Displacement addressing (mode 101) has ONE
   16-bit extension word holding the signed displacement - a
   genuinely different shape from every mechanism ADD has used so far
   (all of which had NO extension word). Derive
   `AM_CPU_OPCODE_ADD_L_DI_DN_MATCH` from R0059's own plain-indirect
   `.L` read match (`0xD090`) by the ea-mode substitution `010`→`101`
   (displacement) - expected `+0x18` step giving `0xD0A8` - confirm
   against the cached Musashi opcode-table row before committing to
   code, mirroring MOVE's own R0037 derivation.
2. **Effective address computation**: reuse MOVE's own R0037 formula
   unchanged - `read_address_register(cpu, reg_an) + sign_extend(displacement)`
   - where the displacement is read via `am_memory_read16` at
   `cpu->pc + 2` (the extension word immediately following the opcode
   word). This is the FIRST ADD mechanism with an extension word - pc
   advancement becomes `+= 4`, not `+= 2`.
3. **Two fallible Memory operations**: the extension-word read AND the
   effective-address read (or read-modify-write pair for the write
   direction) - re-derive the correct failure/success semantics fresh,
   mirroring MOVE's own R0037/R0038 findings, since this is
   structurally different from every prior ADD mechanism (which had at
   most one address-computation step, no separate extension-word
   fetch).
4. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed via a four-quadrant matrix.
5. **No A7 exception**: displacement addressing has NO auto-modify
   side effect, so neither the postincrement nor predecrement A7
   exceptions apply - confirm this explicitly rather than silently
   omitting it.
6. **Non-collision**: against ADD's own plain-indirect/postincrement/
   predecrement/Dn,Dn rows (different ea-mode) and ADDA (different
   opmode).
7. **New ADR needed?** Reason fresh - expected "no," but the
   extension-word shape is worth explicit consideration since it's
   the first time ADD has needed one.

After R0069 (`.L` read) and its own write-direction mirror close ADD's
own Displacement mechanism at `.L` size, continue with the byte/word
waves, then indexed, absolute short/long, PC-relative (read-only),
immediate (read-only) — each Release re-confirming "no new mechanism"
or identifying what IS new, exactly as MOVE's own 34 Releases each
did.

Proceed through Gate 1-5 exactly as R0025-R0068 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0069 freezes, before opening R0070.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
