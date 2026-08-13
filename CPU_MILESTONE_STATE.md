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
ten mechanisms fully complete (plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short —
all every size; Absolute Long — `.L` only, both directions, R0079).
Remaining: Absolute Long's own byte/word wave (question open: is it
even meaningfully distinct?), then PC-relative displacement/indexed
(read-only), Immediate (read-only) — all sharing the `0xF1FF` MASK
scheme.

---

## Active Release

**R0080** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0079_CPU_Add_Absolute_Long_Write**
(2026-08-14, commits `a8ced10` feature + `7c58fc1` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0079)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5661 total checks (1735 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0079) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (78 consecutive Releases,
R0006 through R0079).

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
established, three remaining:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Absolute Long: COMPLETE at `.L` size, both directions (R0078-R0079).
  Byte/word wave NOT YET DECIDED - open question (see below).
- **OPEN QUESTION for R0080's own Gate 0**: does Absolute Long even
  have a meaningfully DISTINCT byte/word wave from Absolute Short's
  own byte/word wave (R0077)? Absolute Long's own addressing FIELD is
  always 32-bit regardless of operand size (unlike Absolute Short's
  16-bit field), so the only difference between `ADD.B (xxx).L,Dn` and
  `ADD.B (xxx).W,Dn` is the width of the ADDRESS extension, not the
  operand - real MC68000 hardware DOES support both as genuinely
  distinct encodings (sub-mode 000 vs 001, both legal at every
  operand size), so this is expected to still be a real, separate
  Release - but confirm via the cached Musashi opcode-table source
  before assuming, rather than skipping it as "redundant."
- Remaining THREE mechanisms, all living in MC68000 addressing mode
  111 alongside Absolute Short/Long, sharing the SAME fixed-sub-mode-
  selector MASK scheme (`0xF1FF`), but each with its own distinct
  sub-mode value and own effective-address formula, to be re-derived
  fresh per sub-form: **PC-relative displacement** (sub-mode `010`,
  read-only, per real hardware); **PC-relative indexed** (sub-mode
  `011`, read-only); **immediate** (sub-mode `100`, read-only,
  `<ea>,Dn` form only, no write direction at all).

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
  complete mechanisms so far, including Absolute Long's own
  single-32-bit-read variant (R0079).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, both directions.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — NOT used
  at all by either Absolute Short or Absolute Long, at any size or
  direction reached so far.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short/Long are A7-independent for a THIRD,
  structurally different reason — no register operand whatsoever.
- **Extension-word shape — FOUR DISTINCT FORMATS confirmed**:
  Displacement's own simple 16-bit signed field; Indexed's own brief
  format; Absolute Short's own single 16-bit sign-extended word AS the
  address; Absolute Long's own single 32-bit value (two consecutive
  big-endian extension words, read via ONE `am_memory_read32` call, NO
  sign-extension) AS the address.
- **Read-direction fallible-operation count stays at TWO even for a
  32-bit (two-extension-word) address** — a single wide read composing
  two extension words does not multiply the failure-point count
  (R0078, corrected from an earlier speculation).
- **Write-direction fallible-operation count is a fact of ADD's own
  read-modify-write semantics (always 3: address/extension read,
  destination read, destination write), NOT inherited from MOVE's own
  count at the same addressing mode** — MOVE's own write directions
  often have only 2 operations (no destination read, since MOVE
  overwrites rather than modifies) — re-verified explicitly at R0079
  rather than assumed to transfer from R0076's own matching count.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. *** DOES NOT EXTEND TO MODE 111 ***: all five mode-111
  sub-forms share MASK `0xF1FF`. **Sub-mode values increment by 1 in
  MATCH for each successive sub-form** (Absolute Short `000`→Absolute
  Long `001` is a `+1`/bit-0-flip step), confirmed identically at BOTH
  the MOVE (`0x2038`→`0x2039`) and ADD (`0xD0B8`→`0xD0B9`) mnemonic
  boundary.
- **UNLIKE MOVE, ADD's own MASK shape does NOT change between read and
  write direction, even at mode 111 — confirmed at BOTH mode-111
  sub-forms reached so far (Absolute Short R0076/R0077, Absolute Long
  R0079)**: this is now a doubly-confirmed pattern specific to ADD's
  own single-`<ea>`-field opcode format, expected (but still worth
  re-checking fresh, not skipping) to hold at PC-relative/immediate
  too when reached (though those are read-only, so the question may
  not even arise).
- **Test-authoring pitfall, confirmed on THREE separate releases now
  (R0077, R0078, R0079's own Gate 4 was clean but the PATTERN from
  R0077/R0078 was proactively applied and caught nothing new to fix):
  boundary address literals must be re-derived exactly for the access
  width in play, never approximated "near the edge" or copied from a
  different width's own literal.** Applying this proactively at R0079
  (choosing `0x00000400` deliberately rather than an eyeballed
  near-boundary value) is credited with R0079's own zero-test-bug
  Gate 4 run.

## Next Atomic Action

Open Gate 0 for **R0080**: research and plan `ADD.B/W (xxx).L,Dn` /
`ADD.B/W Dn,(xxx).L` — the byte/word second wave for Absolute Long,
mirroring R0077's own analogous wave for Absolute Short, BUT FIRST
resolve the open question above: is this a real, distinct mechanism
on actual MC68000 hardware, or a redundant encoding? Check the cached
Musashi opcode-table source directly (do not reason from first
principles alone) before writing any code - if Musashi's own table
shows byte/word Absolute Long as legally distinct opcodes with their
own MATCH values (expected), proceed exactly as R0077 did; if not,
document why and pivot directly to PC-relative displacement instead.

Key research questions Gate 0 must resolve, not assume (assuming the
above confirms a real byte/word wave exists):

1. **Encoding**: same MASK `0xF1FF`/ea-mode-111/sub-mode-001 shape,
   opmode substituted for byte (`000`/`100`) and word (`001`/`101`) at
   the positions already established (R0078's own `010`→`000`/`001`
   for read, R0079's own `110`→`100`/`101` for write) - derive all
   four MATCH values by direct bit construction from R0078's/R0079's
   own `0xD0B9`/`0xD1B9`, cross-checked against the cached Musashi
   opcode-table source.
2. **No A7 exception, no A7 involvement at all**: re-confirm
   explicitly at narrower sizes.
3. **CCR**: R0013's own byte/word ADD formula reused unchanged,
   re-confirmed via a representative overflow quadrant per size (per
   the project's own established byte/word-wave economy).
4. **Genuine narrow reads/writes**: confirm via Musashi's own C decode
   logic.
5. **Non-collision**: against every prior ADD row and ADDA.
6. **Boundary-address test literals**: re-derive fresh per size, per
   the now-thrice-confirmed lesson above - do not copy the `.L`-size
   version's own literals.
7. **New ADR needed?** Reason fresh — expected "no" (79th consecutive
   candidate).

After R0080 (or its pivot to PC-relative displacement if the byte/word
wave turns out not to be distinct), continue with the remaining
mode-111 sub-forms (PC-relative displacement/indexed, immediate),
each Release re-confirming "no new mechanism" or identifying what IS
new.

Proceed through Gate 1-5 exactly as R0025-R0079 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0080 freezes, before opening R0081.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
