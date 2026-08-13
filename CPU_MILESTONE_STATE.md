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
complete (R0025-R0058); ADD's own addressing-mode surface has EIGHT of
ten mechanisms established (seven fully complete at every size: plain
Address Register Indirect, Postincrement, Predecrement, Displacement,
Indexed, Absolute Short, Absolute Long; PC-relative Displacement
established at `.L` size, read-only — its own only direction, R0081).
Remaining TWO: PC-relative Indexed (read-only), Immediate (read-only).

---

## Active Release

**R0082** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0081_CPU_Add_PC_Relative_Displacement**
(2026-08-14, commits `944e75f` feature + `96d5b13` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0081)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5783 total checks (1857 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0081) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (80 consecutive Releases,
R0006 through R0081).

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

**ADD's own addressing-mode surface — SEVEN mechanisms fully complete
at every size, ONE established read-only-final (PC-relative
Displacement), TWO remaining:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Absolute Long: COMPLETE, all three sizes, both directions
  (R0078-R0080).
- **PC-relative Displacement: COMPLETE (R0081)** — `.L` size,
  read-only, PERMANENTLY (no write direction exists on real hardware,
  confirmed via Musashi's own opcode table). Byte/word waves
  (`ADD.B/W (d16,PC),Dn`) are the ONLY remaining sub-wave for this
  mechanism, since there is no write-direction byte/word wave either.
- **PC-relative Indexed** (sub-mode `011`, NOT YET STARTED): read-only,
  expected to combine R0081's own PC-as-base formula (`pc+2` as base)
  with Indexed's own (R0072) brief-extension-word index term. Verify
  fresh via MOVE's own precedent (search for "PC-relative Indexed" or
  "PCIX" in am_cpu.h) rather than assume the combination is trivial —
  MOVE's own Gate 0 for its own PC-relative Indexed release should be
  read directly, not re-derived from first principles.
- **Immediate** (sub-mode `100`, NOT YET STARTED): read-only, `<ea>,Dn`
  form only - the operand data itself follows the opcode word directly
  (source bytes ARE the extension word(s) themselves - CONFIRM the
  exact extension-word count per size via MOVE's own Immediate finding
  rather than assume; expected 1 word for byte/word, 2 words for
  `.L`), no address computation or Memory read for the SOURCE side at
  all - genuinely different from every mechanism so far, all of which
  read Memory at a COMPUTED address. This is expected to be the
  SIMPLEST remaining ADD mechanism.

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
  mechanisms that HAVE a write direction. NOTE: PC-relative
  Displacement (R0081) is the FIRST ADD mechanism confirmed to have NO
  write direction at all, by real hardware construction — this
  finding is simply inapplicable to it, not "not yet reached."
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, at every ea-mode reached so
  far except PC-relative Displacement's own byte/word wave (not yet
  attempted).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, every mechanism, including PC-
  relative Displacement's own program-counter-as-base variant.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — NOT used
  at all by Absolute Short, Absolute Long, or PC-relative Displacement.
  PC-relative mechanisms use `cpu->pc` directly as an arithmetic base
  instead — confirmed a genuinely NEW register role for ADD at R0081,
  reused directly from MOVE's own R0053 finding rather than
  re-derived.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short/Long are A7-independent for a THIRD reason
  (no register operand whatsoever); PC-relative Displacement is A7-
  independent for a FOURTH, distinct reason (the base is the program
  counter, architecturally separate from the A0-A7 file entirely, not
  merely "no register operand" the way Absolute Short/Long are).
- **Extension-word shape — FOUR DISTINCT FORMATS now in active use for
  ADD** (Displacement's simple 16-bit field reused unchanged as PC-
  relative Displacement's own format too, just with a different base;
  Indexed's brief format; Absolute Short's single sign-extended 16-bit
  word AS the address; Absolute Long's single 32-bit value AS the
  address). PC-relative Displacement's own extension-word FORMAT is
  IDENTICAL to plain Displacement's (R0069) — the format and the
  base-register-vs-pc choice are independent axes, confirmed
  explicitly at R0081.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. **Sub-mode values increment
  by 1 in MATCH for each successive sub-form** — now confirmed across
  THREE successive steps at BOTH the MOVE (`0x2038`→`0x2039`→`0x203A`)
  and ADD (`0xD0B8`→`0xD0B9`→`0xD0BA`) mnemonic boundaries. Expect
  `0xD0BA`→`0xD0BB` for PC-relative Indexed (sub-mode `011`) to
  continue this pattern, but RE-VERIFY against MOVE's own precedent
  and the cached Musashi source before committing to code, per
  standing practice.
- **A "reuse across mnemonic boundary" pattern is now well-established
  specifically for facts that are properties of the ADDRESSING MODE
  ITSELF, not of any one mnemonic**: PC-relative Displacement's own
  base formula (`pc+2`) and its own "no write direction" fact were
  BOTH reused directly from MOVE's own R0053 finding without
  re-deriving them from Musashi's own source a second time — this is
  a DELIBERATE efficiency, justified explicitly (not silently
  skipped), because these are facts about MC68000 PC-relative
  addressing in general. Contrast with facts that DO need re-
  verification per mnemonic (e.g. read-modify-write vs. plain
  overwrite, fallible-operation counts on write directions) - the
  distinguishing question is always "is this a property of the
  addressing mode, or of what the specific instruction DOES with the
  fetched value?"
- **Test-authoring pitfall, confirmed on FOUR separate releases now
  (R0077, R0078, R0081's own opcode-address-vs-cpu.pc mismatch — a
  NEW variant): whenever a test uses a non-default `cpu.pc` value
  (needed for R0081 to keep a negative-displacement target address
  in-range), the opcode word's own placement address in Memory MUST be
  updated to match `cpu.pc` — the file's usual `0x10` placement
  convention is not automatic.**

## Next Atomic Action

Open Gate 0 for **R0082**: research and plan the NINTH ADD addressing-
mode mechanism. Two candidates, per R0081's own "Next Release" section:
(a) `ADD.B/W (d16,PC),Dn` (PC-relative Displacement's own byte/word
wave — the mechanism's ONLY remaining wave, since it has no write
direction to wave either); or (b) `ADD.L (d8,PC,Xn),Dn` (PC-relative
Indexed, a genuinely new mechanism, sub-mode `011`). Either is a valid
next step; resolve which to do first during R0082's own Gate 0 (the
byte/word wave is likely the smaller, faster win, consistent with this
project's own established practice of closing a mechanism's full
matrix before opening the next one — recommend doing (a) first,
matching the pattern every other `.L`-established mechanism has
followed, but this is R0082's own Research and Release Planning
decision to make explicitly, not pre-decided here).

Key research questions Gate 0 must resolve, not assume (for whichever
path is chosen):

**If (a), byte/word wave:**
1. Same MASK `0xF1FF`/ea-mode-111/sub-mode-010 shape, opmode
   substituted for byte (`000`) and word (`001`) — derive MATCH values
   by direct bit construction from R0081's own `0xD0BA`, cross-checked
   against the cached Musashi source and MOVE's own byte/word
   PC-relative-displacement precedent (search am_cpu.h for
   `PCDI` byte/word constants).
2. Base formula unchanged (`pc+2` + sign-extended displacement).
3. CCR: R0013's own byte/word formula, one representative overflow
   quadrant.
4. Genuine narrow reads, confirmed via Musashi's own C decode logic.
5. Boundary-address test literals: re-derive fresh per size.

**If (b), PC-relative Indexed:**
1. Sub-mode `011`. Locate MOVE's own PC-relative Indexed precedent
   release in am_cpu.h and read its FULL doc comment before writing
   any code — do not assume the Indexed (R0072) + PC-relative (R0081)
   combination is a trivial splice; MOVE's own Gate 0 may have found
   subtleties (e.g. exact base value, extension-word format
   differences for PC-relative vs. An-based indexing).
2. Confirm read-only (no write direction), same reasoning as R0081.
3. CCR, PC advancement, fallible-operation count: re-derive fresh via
   MOVE's own precedent.

**Both paths:** No new ADR needed? Reason fresh — expected "no" (81st
consecutive candidate).

Proceed through Gate 1-5 exactly as R0025-R0081 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0082 freezes, before opening R0083.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
