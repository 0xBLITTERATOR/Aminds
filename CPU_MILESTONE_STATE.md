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
complete (R0025-R0058); ADD's own addressing-mode surface is 100%
complete for its FIRST FIVE mechanisms (plain Address Register
Indirect, Postincrement, Predecrement, Displacement, Indexed), every
size each supports, both directions (R0059-R0074); ADD's own SIXTH
mechanism, Absolute Short, is now established at `.L` size, read
direction (R0075) — the FIRST ADD mechanism living in MC68000
addressing mode 111, confirming a genuinely different MASK-derivation
rule than modes 010-110

---

## Active Release

**R0076** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0075_CPU_Add_Absolute_Short**
(2026-08-13, commits `82bc21c` feature + `e498bfd` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0075)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5454 total checks (1528 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0075) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (74 consecutive Releases,
R0006 through R0075).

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

**ADD's own addressing-mode surface — SIX of ten mechanisms open or
complete:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: `.L` size, READ direction only established
  (R0075). Still needed: `.L` write direction (`ADD.L Dn,(xxx).W`),
  then `.B`/`.W` both directions.
- Remaining FOUR mechanisms, all living in MC68000 addressing mode
  111 alongside Absolute Short, each using the SAME fixed-sub-mode-
  selector MASK scheme (register field selects the SUB-FORM, not a
  size), but each with its own distinct sub-mode value and own
  effective-address formula, to be re-derived fresh per sub-form:
  absolute long (sub-mode `001`, NEXT after Absolute Short's own
  matrix closes); PC-relative displacement (sub-mode `010`,
  read-only, per real hardware); PC-relative indexed (sub-mode `011`,
  read-only); immediate (sub-mode `100`, read-only, `<ea>,Dn` form
  only, no write direction at all).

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
  mechanisms completed so far (write direction not yet reached for
  Absolute Short), every size each supports.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, including R0075's own mode-111 mechanism.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every mode-2-through-6 addressing mode, AND at a SECOND
  distinct register role (index, not just base) within the same
  handler. **NONE of the four are used at all by Absolute Short
  (R0075)** — the first ADD addressing-mode handler with zero
  register reads for its own address computation.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short is A7-independent for a THIRD, structurally
  different reason — no register operand whatsoever, not even as an
  index.
- **Extension-word shape**: a mechanism with an extension word fetches
  it FIRST (at `pc+2`), and on ANY subsequent fallible operation
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. THREE DISTINCT extension-word FORMATS now confirmed
  genuinely different: Displacement's own simple 16-bit signed field;
  Indexed's own brief format (index type/number/size + 8-bit
  displacement); and Absolute Short's own: the extension word itself,
  sign-extended to 32 bits, directly IS the effective address — no
  base, no index, no register read at all.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: opmode field
  (bits 8-6) selects size+direction; ea-mode field (bits 5-3) selects
  the addressing mode; both register fields always wildcarded; MASK
  always `0xF1F8`. The ea-mode field's own raw contribution is
  `mode_value * 8`: mode 2 = `0x10` through mode 6 = `0x30`, confirmed
  at every mechanism, both directions, for the FULL mode-2-through-6
  span. *** THIS RULE DOES NOT EXTEND TO MODE 111 ***: absolute
  short/long, PC-relative displacement/indexed, and immediate all
  share ea-mode `111`, and are distinguished from EACH OTHER by the
  REGISTER field (bits 2-0) instead - a completely different
  sub-selector scheme, confirmed by MOVE's own R0045+ Releases AND
  now independently re-confirmed by ADD's own R0075. **MASK for every
  mode-111 sub-form is `0xF1FF`** (register field narrowed to a fixed
  sub-form value, not wildcarded; opmode and destination-register
  fields remain wildcarded) — re-derive the MATCH's own sub-mode value
  and effective-address formula fresh per sub-form, never assume they
  transfer from Absolute Short's own finding.

## Next Atomic Action

Open Gate 0 for **R0076**: research and plan `ADD.L Dn,(xxx).W` — the
write-direction mirror of R0075's own Absolute Short mechanism,
mirroring MOVE's own R0046-shaped establishment pattern (verify the
exact MOVE precedent release number before writing code).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: opmode `110` (long, `Dn,<ea>` — the write-direction
   opmode ADD has used at every prior mechanism) + ea-mode `111` +
   sub-mode `000` (absolute short, same sub-mode as R0075's own read
   direction). Derive `AM_CPU_OPCODE_ADD_L_DN_AW_MASK`/`MATCH` by
   direct bit construction — expect MASK `0xF1FF` (same fixed-
   sub-mode-selector shape R0075 established) — confirm against the
   cached Musashi opcode-table row before committing to code.
2. **Read-modify-write**: verify fresh (not assumed) that this write
   direction follows ADD's own established `<ea> = <ea> + Dn` shape —
   expected yes, by strong analogy with R0060/R0067/R0070/R0073, but
   confirm via Musashi's own C decode logic per the project's own
   standing discipline.
3. **Effective address**: identical formula to R0075's own read
   direction — the sign-extended extension word IS the address, no
   base register at all.
4. **Three fallible Memory operations**: extension word, destination
   read (for the read-modify part), destination write — mirroring the
   shape every prior ADD write-direction mechanism with an extension
   word has used (R0070, R0073).
5. **CCR**: identical formula, re-confirmed via a four-quadrant
   matrix.
6. **No A7 exception, no A7 involvement at all**: same THIRD reason as
   R0075's own read direction — no register operand whatsoever.
7. **Non-collision**: against every prior ADD row (all ea-modes, all
   opmodes) and ADDA, plus explicitly against R0075's own new
   read-direction row (same ea-mode/sub-mode, different opmode).
8. **New ADR needed?** Reason fresh — expected "no."

After R0076 closes ADD's own Absolute Short mechanism at `.L` size,
both directions, continue with the byte/word waves (mirroring R0074's
own pattern), then Absolute Long (sub-mode `001`), PC-relative
displacement/indexed (read-only, sub-modes `010`/`011`), Immediate
(read-only, `<ea>,Dn` only, sub-mode `100`) — each Release
re-confirming "no new mechanism" or identifying what IS new, exactly
as MOVE's own 34 Releases and ADD's own 17 Releases so far each did.

Proceed through Gate 1-5 exactly as R0025-R0075 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0076 freezes, before opening R0077.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
