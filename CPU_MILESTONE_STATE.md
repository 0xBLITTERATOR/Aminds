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
size each supports, both directions (R0059-R0074) — HALFWAY through
ADD's own ten-mechanism addressing-mode surface

---

## Active Release

**R0075** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0074_CPU_Add_Indexed_Byte_Word**
(2026-08-13, commits `80a6515` feature + `c7e977a` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0074)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5411 total checks (1485 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0074) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (73 consecutive Releases,
R0006 through R0074).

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

**ADD's own addressing-mode surface — HALFWAY DONE (5 of 10
mechanisms, every size each supports, both directions):**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Remaining FIVE mechanisms, all living in MC68000 addressing mode
  111 (the "extended" mode), which uses a DIFFERENT sub-selector
  scheme than modes 2-6 (the register field selects the SUB-FORM, not
  a size): absolute short (NEXT); absolute long; PC-relative
  displacement (read-only, per real hardware); PC-relative indexed
  (read-only); immediate (read-only, `<ea>,Dn` form only, no write
  direction at all).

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
  mechanisms completed so far, every size each supports.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every mode-2-through-6 addressing mode, AND at a SECOND
  distinct register role (index, not just base) within the same
  handler.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither, confirmed for both the base AND index register roles.
- **Extension-word shape**: a mechanism with an extension word fetches
  it FIRST (at `pc+2`), and on ANY subsequent fallible operation
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. TWO DISTINCT extension-word FORMATS confirmed genuinely
  different: Displacement's own simple 16-bit signed field, and
  Indexed's own brief format (index type/number/size + 8-bit
  displacement).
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
  sub-selector scheme, confirmed by MOVE's own R0045+ Releases. MASK
  values for mode-111 forms are `0xFFF8` or similar (register field
  narrowed to a fixed sub-form value, not wildcarded) - re-derive
  fresh per sub-form, never assume `mode_value * 8` applies.

## Next Atomic Action

Open Gate 0 for **R0075**: research and plan `ADD.L (xxx).W,Dn` — the
SIXTH ADD addressing-mode mechanism, Absolute Short, mirroring MOVE's
own R0045 establishment pattern. This is the FIRST ADD mechanism
living in MC68000 addressing mode 111.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: MC68000 Absolute Short addressing is mode 111,
   register-field sub-selector `000` (fixed, not wildcarded). Derive
   `AM_CPU_OPCODE_ADD_L_AW_DN_MASK`/`MATCH` by direct bit construction
   - expect MASK `0xFFF8` (both ea-mode AND register field fixed,
   only the opmode and destination-register fields vary) and MATCH
   with opmode `010` (long, `<ea>,Dn`) + ea-mode `111` + register
   `000` - confirm against the cached Musashi opcode-table row (legend
   `W` for absolute short) before committing to code. Do NOT assume
   the `+0x38` (mode 7 * 8) step from plain indirect applies the same
   way modes 2-6 did, since the register field is no longer
   wildcarded here - re-derive the FULL MASK fresh, not just the
   MATCH.
2. **Effective address computation**: reuse MOVE's own R0045 formula -
   the extension word IS the absolute address directly (sign-extended
   if MOVE's own R0045 found it needs to be - re-verify, don't
   assume), fetched at `pc+2`. No base register at all - a genuinely
   different shape from every mode-2-through-6 mechanism (which always
   used An as a base).
3. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed via a four-quadrant matrix.
4. **No A7 exception, no A7 involvement at all**: Absolute Short has
   NO register operand whatsoever (not even an index) - confirm this
   explicitly, a THIRD distinct reason (after "no auto-modify" for
   displacement/indexed) for A7-independence.
5. **Non-collision**: against ADD's own plain-indirect/postincrement/
   predecrement/displacement/indexed/Dn,Dn rows (different ea-mode)
   and ADDA (different opmode), AND against every future mode-111
   sub-form this Release doesn't yet implement (absolute long,
   PC-relative, immediate) - the register-field sub-selector must be
   checked carefully since mode-111's own register field is NOT
   wildcarded.
6. **New ADR needed?** Reason fresh - expected "no," but the
   genuinely different MASK shape (register field fixed, not
   wildcarded) is worth explicit consideration.

After R0075 (`.L` read) and its own write-direction mirror close ADD's
own Absolute Short mechanism at `.L` size, continue with the byte/word
waves, then absolute long, PC-relative (read-only), immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases each did.

Proceed through Gate 1-5 exactly as R0025-R0074 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0075 freezes, before opening R0076.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
