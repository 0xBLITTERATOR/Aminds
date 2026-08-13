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
complete for its FIRST SIX mechanisms (plain Address Register
Indirect, Postincrement, Predecrement, Displacement, Indexed, Absolute
Short), every size each supports, both directions (R0059-R0077) — SIX
of TEN total ADD mechanisms now fully closed at EVERY size. Remaining:
Absolute Long, PC-relative displacement/indexed (read-only), Immediate
(read-only) — all four living in MC68000 addressing mode 111 alongside
Absolute Short, sharing its `0xF1FF` MASK scheme.

---

## Active Release

**R0078** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0077_CPU_Add_Absolute_Short_Byte_Word**
(2026-08-13, commits `b640b6a` feature + `35a79ce` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0077)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5584 total checks (1658 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0077) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (76 consecutive Releases,
R0006 through R0077).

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

**ADD's own addressing-mode surface — SIX of ten mechanisms fully
complete at EVERY size, four remaining:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Remaining FOUR mechanisms, all living in MC68000 addressing mode 111
  alongside Absolute Short, each using the SAME fixed-sub-mode-
  selector MASK scheme (`0xF1FF`, register field selects the SUB-FORM,
  not a size), but each with its own distinct sub-mode value and own
  effective-address formula, to be re-derived fresh per sub-form:
  **absolute long** (sub-mode `001`, NEXT — expected to reuse Absolute
  Short's own "no register read at all" shape but with a 32-bit
  two-word extension instead of a 16-bit sign-extended one, per MOVE's
  own Absolute Long finding, to be verified fresh not assumed);
  **PC-relative displacement** (sub-mode `010`, read-only, per real
  hardware); **PC-relative indexed** (sub-mode `011`, read-only);
  **immediate** (sub-mode `100`, read-only, `<ea>,Dn` form only, no
  write direction at all).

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
  direction is always `<ea> = <ea> + Dn`, confirmed at all six
  mechanisms completed so far, every size each supports.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, including Absolute Short's
  own byte/word wave (R0077).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, both directions.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every mode-2-through-6 addressing mode, AND at a SECOND
  distinct register role (index, not just base) within the same
  handler. **NONE of the four are used at all by Absolute Short**, at
  ANY size, in EITHER direction — the only ADD mechanism so far with
  zero register reads for its own address computation, confirmed at
  all three sizes.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short is A7-independent for a THIRD, structurally
  different reason — no register operand whatsoever, confirmed
  explicitly (not by silent omission) at every size, both directions.
- **Extension-word shape**: a mechanism with an extension word fetches
  it FIRST (at `pc+2`), and on ANY subsequent fallible operation
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. THREE DISTINCT extension-word FORMATS confirmed genuinely
  different: Displacement's own simple 16-bit signed field; Indexed's
  own brief format (index type/number/size + 8-bit displacement); and
  Absolute Short's own: the extension word itself, sign-extended to 32
  bits, directly IS the effective address.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: opmode field
  (bits 8-6) selects size+direction; ea-mode field (bits 5-3) selects
  the addressing mode; both register fields always wildcarded; MASK
  always `0xF1F8`. The ea-mode field's own raw contribution is
  `mode_value * 8`, confirmed at every mechanism, both directions, for
  the FULL mode-2-through-6 span. *** THIS RULE DOES NOT EXTEND TO
  MODE 111 ***: absolute short/long, PC-relative displacement/indexed,
  and immediate all share ea-mode `111`, distinguished from EACH OTHER
  by the REGISTER field (bits 2-0) instead - confirmed by MOVE's own
  R0045+ Releases AND now fully re-confirmed by ADD's own R0075-R0077
  at all three sizes, both directions. **MASK for every mode-111
  sub-form is `0xF1FF`** — re-derive the MATCH's own sub-mode value and
  effective-address formula fresh per sub-form, never assume they
  transfer from Absolute Short's own finding.
- **Opmode-to-MATCH arithmetic is uniform and composable**: the opmode
  field occupies bits 8-6 (weight `0x40` per step: byte-read=`000`,
  word-read=`001`, long-read=`010`, byte-write=`100`, word-write=`101`,
  long-write=`110`). Confirmed to hold IDENTICALLY at TWO structurally
  different ea-modes (plain indirect's own `0xF1F8` rows, R0059-R0062;
  Absolute Short's own `0xF1FF` rows, R0075-R0077) - a property of the
  opmode field itself, independent of which ea-mode/sub-mode it's
  combined with.
- **UNLIKE MOVE, ADD's own MASK shape does NOT change between read and
  write direction, even at mode 111**: MOVE's own write-direction
  Absolute Short needed a genuinely different mask (`0xFFF8`) from its
  own read direction (`0xF1FF`) because MOVE's own opcode format packs
  TWO independent addressing fields into one word. ADD only ever has
  ONE `<ea>` field plus one Dn field, with opmode alone selecting
  direction - confirmed at R0076 AND independently re-confirmed at
  R0077's own byte/word wave (mask stays `0xF1FF` at every size, only
  the MATCH's opmode nibble changes) - worth re-checking explicitly
  (never assuming either way) whenever a new mode-111 sub-form's own
  write direction (if any) is reached.
- **Test-authoring pitfall to re-check per size, not copy from a wider
  size**: an out-of-range Memory address literal chosen for a WIDER
  access (e.g. a `.L`-size failure test) does not automatically stay
  out-of-range when the SAME literal is reused for a NARROWER access
  (byte/word) - R0077 caught this directly (`0x03FF` is a valid byte
  offset in this project's own 1024-byte Memory, even though it's
  out-of-range for a 4-byte access). Re-derive the boundary arithmetic
  explicitly per size at every future byte/word wave.

## Next Atomic Action

Open Gate 0 for **R0078**: research and plan `ADD.L (xxx).L,Dn` — the
SEVENTH ADD addressing-mode mechanism, Absolute Long, mirroring MOVE's
own establishment pattern for Absolute Long (find and cite the exact
MOVE precedent release number during Gate 0, not assumed here).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: mode-111 sub-mode `001` (absolute long). Derive
   `AM_CPU_OPCODE_ADD_L_AL_DN_MASK`/`MATCH` by direct bit construction
   - expect the SAME `0xF1FF` mask shape (sub-mode fixed, not
   wildcarded) already established at Absolute Short, with MATCH's
   own low 3 bits becoming `001` instead of `000` - confirm against
   the cached Musashi opcode-table row before committing to code.
2. **Effective address**: Absolute Long uses a FULL 32-BIT (two-word)
   extension, not Absolute Short's own single 16-bit sign-extended
   word - re-verify this fresh via MOVE's own Absolute Long finding
   (locate and cite the exact release), including how the two
   extension words combine (high word first, at `pc+2`; low word
   second, at `pc+4`, per real MC68000 byte order) and whether `pc`
   advances by 6 instead of 4 as a result.
3. **No register operand at all**: expected to hold, same as Absolute
   Short, but confirm explicitly rather than assume it transfers
   merely because both are mode-111 sub-forms with no base register in
   MOVE's own finding.
4. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed via a four-quadrant matrix.
5. **Two or three fallible Memory operations**: TWO extension-word
   reads plus the effective-address read (read direction) - a
   genuinely NEW shape (three total fallible reads for the READ
   direction alone, unlike every prior ADD mechanism's own read
   direction which had at most two) - confirm the exact ordering and
   the "cpu completely untouched on any failure" invariant across all
   three.
6. **Non-collision**: against every prior ADD row (all ea-modes, all
   opmodes, Absolute Short's own six rows) and ADDA.
7. **New ADR needed?** Reason fresh — expected "no" (77th consecutive
   candidate), but the THREE-fallible-read shape for a READ direction
   is worth explicit consideration.

After R0078 (`.L` read) and its own write-direction mirror close ADD's
own Absolute Long mechanism at `.L` size, continue with the byte/word
waves, then PC-relative displacement/indexed (read-only), Immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new, exactly as MOVE's own 34 Releases and ADD's
own 19 Releases so far each did.

Proceed through Gate 1-5 exactly as R0025-R0077 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0078 freezes, before opening R0079.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
