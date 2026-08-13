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
complete (R0025-R0058); ADD's own addressing-mode surface has SEVEN of
ten mechanisms fully complete at EVERY size (plain Address Register
Indirect, Postincrement, Predecrement, Displacement, Indexed, Absolute
Short, Absolute Long). Remaining THREE: PC-relative displacement
(read-only), PC-relative indexed (read-only), Immediate (read-only) —
all sharing the `0xF1FF` MASK scheme, all read-only per real MC68000
hardware (no write-direction mirror exists for any of the three).

---

## Active Release

**R0081** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0080_CPU_Add_Absolute_Long_Byte_Word**
(2026-08-14, commits `761db5b` feature + `847b1d7` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0080)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5747 total checks (1821 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0080) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (79 consecutive Releases,
R0006 through R0080).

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

**ADD's own addressing-mode surface — SEVEN of ten mechanisms fully
complete at every size, THREE remaining, all read-only:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Absolute Long: COMPLETE, all three sizes, both directions
  (R0078-R0080).
- **PC-relative Displacement** (sub-mode `010`, NOT YET STARTED):
  read-only per real MC68000 hardware — there is no `ADD.L Dn,(d16,PC)`
  on real silicon (writing relative to PC makes no architectural
  sense - PC-relative addressing exists specifically for
  position-independent CODE/DATA reads). Expected to reuse
  Displacement's own (R0069) extension-word-plus-signed-16-bit-offset
  formula, but the BASE is `pc` (specifically `pc` AT THE EXTENSION
  WORD's own address, i.e. `pc+2` at the time of the read - MOVE's own
  precedent release should be located and its EXACT base-address
  convention re-derived fresh, not assumed to be simply "cpu->pc").
- **PC-relative Indexed** (sub-mode `011`, NOT YET STARTED): read-only,
  expected to combine PC-relative Displacement's own PC-as-base
  formula with Indexed's own (R0072) brief-extension-word index
  term - re-verify fresh via MOVE's own precedent.
- **Immediate** (sub-mode `100`, NOT YET STARTED): read-only, `<ea>,Dn`
  form only - the operand data itself follows the opcode word directly
  (1 extension word for byte/word forms per real hardware's own
  padding convention - CONFIRM this via MOVE's own Immediate finding
  rather than assume; 2 extension words for `.L`), no address
  computation or Memory read for the SOURCE side at all (the source
  bytes ARE the extension word(s) themselves) - genuinely different
  from every mechanism so far, all of which read Memory at a computed
  address.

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
  direction is always `<ea> = <ea> + Dn`, confirmed at all seven
  complete mechanisms. NOTE: this finding is IRRELEVANT to all three
  remaining mechanisms (PC-relative displacement/indexed, immediate),
  since NONE of them have a write direction on real hardware.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, including at THREE
  structurally different ea-modes now (plain indirect R0061, Absolute
  Short R0077, Absolute Long R0080) — the `0x40`-per-opmode-step MATCH
  arithmetic confirmed identical at all three.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, both directions.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — NOT used
  at all by either Absolute Short or Absolute Long, at any size or
  direction. NOTE: PC-relative mechanisms will need `cpu->pc` itself as
  a base (a genuinely NEW register role never used by ADD before -
  `read_address_register` only ever handled A0-A7, never PC) - do not
  assume `read_address_register` applies; PC is architecturally
  distinct from the address-register file.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short/Long are A7-independent for a THIRD,
  structurally different reason — no register operand whatsoever. PC-
  relative mechanisms will be A7-independent for a FOURTH reason (PC
  is not part of the A0-A7 file at all, so the question of "is An
  really A7" never even arises).
- **Extension-word shape — FOUR DISTINCT FORMATS confirmed** so far
  (Displacement's simple 16-bit field; Indexed's brief format;
  Absolute Short's single sign-extended 16-bit word AS the address;
  Absolute Long's single 32-bit value AS the address). PC-relative
  Displacement is expected to reuse Displacement's OWN extension-word
  FORMAT (signed 16-bit) but with a DIFFERENT BASE (pc, not An) - the
  format and the base-register choice are independent axes, confirm
  this distinction explicitly when implementing.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. **Sub-mode values increment
  by 1 in MATCH for each successive sub-form** (confirmed 000→001 at
  both MOVE and ADD mnemonic boundaries) — expect 001→010 (Absolute
  Long → PC-relative Displacement) to continue the SAME pattern, but
  RE-VERIFY against MOVE's own precedent and the cached Musashi source
  before committing to code, since PC-relative's own opmode set may be
  narrower (read-only) than the mode-2-6/Absolute-Short/Long precedent
  suggests - do not assume all six opmode values (byte/word/long ×
  read/write) exist for PC-relative the way they did for Absolute
  Short/Long.
- **UNLIKE MOVE, ADD's own MASK shape does NOT change between read and
  write direction, even at mode 111** — confirmed at BOTH mode-111
  sub-forms with a write direction (Absolute Short, Absolute Long).
  NOT APPLICABLE to the three remaining mechanisms (no write direction
  exists to compare against).
- **Test-authoring pitfall, confirmed on THREE separate releases
  (R0077, R0078, proactively avoided at R0079/R0080): boundary address
  literals must be re-derived exactly for the access width in play,
  never approximated or copied from a different width's own literal.**

## Next Atomic Action

Open Gate 0 for **R0081**: research and plan `ADD.L (d16,PC),Dn` — the
EIGHTH ADD addressing-mode mechanism, PC-relative Displacement,
mirroring MOVE's own establishment pattern (locate and cite the exact
MOVE precedent release number during Gate 0 — search for "PC-relative"
or "(d16,PC)" in am_cpu.h). Deliberately scoped to `.L` size, read
direction only — this mechanism has NO write direction on real
hardware, so there is no "R0081+1 write mirror" to plan for
afterward, unlike every mechanism since R0059.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: mode-111 sub-mode `010`. Derive
   `AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK`/`MATCH` (or whatever name
   convention MOVE's own precedent uses — check its own naming first)
   by direct bit construction — expect MASK `0xF1FF` continuing the
   established mode-111 pattern, confirm against the cached Musashi
   opcode-table row and MOVE's own precedent before committing to
   code.
2. **Effective address base**: `pc`, NOT an address register — locate
   MOVE's own handler and read EXACTLY which `pc` value it uses as the
   base (the opcode word's own address? `pc+2`, the extension word's
   own address, at the time of the read? re-derive precisely, don't
   guess) plus the sign-extended 16-bit displacement.
3. **No register operand from the A0-A7 file at all**: re-confirm A7
   aliasing is NOT APPLICABLE for yet another distinct reason (PC is
   architecturally separate from An).
4. **CCR**: identical formula to R0059's own plain-indirect finding.
5. **Fallible Memory operations and pc advancement**: re-derive fresh
   via MOVE's own precedent — expect two fallible reads (extension
   word, effective address) and `pc += 4`, mirroring Displacement's
   own R0069 shape, but confirm rather than assume.
6. **Read-only confirmed**: verify via the cached Musashi source that
   NO write-direction encoding exists for PC-relative forms at all
   (real 68000 hardware has no `ADD.L Dn,(d16,PC)`) — if confirmed,
   explicitly document this as the reason no R0082-write-mirror will
   ever be planned for this specific mechanism.
7. **Non-collision**: against every prior ADD row and ADDA.
8. **New ADR needed?** Reason fresh — expected "no" (80th consecutive
   candidate).

After R0081 (`.L` read, the ONLY direction this mechanism will ever
have) closes ADD's own PC-relative Displacement mechanism, continue
with its own byte/word wave (R0082?), then PC-relative Indexed
(read-only), then Immediate (read-only) — each Release re-confirming
"no new mechanism" or identifying what IS new.

Proceed through Gate 1-5 exactly as R0025-R0080 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0081 freezes, before opening R0082.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
