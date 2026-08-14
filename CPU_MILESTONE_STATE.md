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
complete (R0025-R0058); ADD's own addressing-mode surface has NINE of
ten mechanisms established (seven fully complete at every size, both
directions; PC-relative Displacement complete at every size, its own
only direction; PC-relative Indexed established at `.L` size, its own
only direction, R0083). Remaining ONE: Immediate (read-only) — the
FINAL ADD addressing-mode mechanism.

---

## Active Release

**R0084** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0083_CPU_Add_PC_Relative_Indexed**
(2026-08-14, commits `9baa45f` feature + `221f25b` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0083)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5860 total checks (1934 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0083) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (82 consecutive Releases,
R0006 through R0083).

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

**ADD's own addressing-mode surface — NINE of ten mechanisms
established, ONE remaining:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Absolute Long: COMPLETE, all three sizes, both directions
  (R0078-R0080).
- PC-relative Displacement: COMPLETE, all three sizes, its own only
  direction (R0081-R0082).
- PC-relative Indexed: `.L` size established, its own only direction
  (R0083). Still needed: `.B`/`.W` byte/word wave
  (`ADD.B/W (d8,PC,Xn),Dn` — no write-direction wave, since this
  mechanism has none).
- **Immediate** (sub-mode `100`, NOT YET STARTED): the TENTH and FINAL
  ADD addressing-mode mechanism. Read-only, `<ea>,Dn` form only - the
  operand data itself follows the opcode word directly (source bytes
  ARE the extension word(s) themselves - CONFIRM the exact
  extension-word count per size via MOVE's own Immediate finding
  rather than assume; expected 1 word for byte/word, 2 words for `.L`
  — but MOVE's own byte-size Immediate may have a padding quirk
  already documented elsewhere in this project, e.g. R0058's own
  "Immediate byte quirk" mentioned in earlier memory notes — RE-READ
  that finding directly before assuming a simple 1-word-per-size
  rule), no address computation or Memory read for the SOURCE side at
  all - genuinely different from every mechanism so far, all of which
  read Memory at a COMPUTED address. Locate MOVE's own Immediate
  precedent release(s) in `am_cpu.h` before writing any code.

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
  mechanisms that HAVE a write direction. Two mechanisms (PC-relative
  Displacement, PC-relative Indexed) permanently have none. Immediate
  will be the THIRD - real hardware has no `ADD.L Dn,#imm` either
  (immediate is never a legal destination for any instruction).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, at every ea-mode reached so
  far.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, every mechanism.
- **`read_address_register`/`write_address_register`** — NOT used for
  the BASE role by Absolute Short, Absolute Long, PC-relative
  Displacement, or PC-relative Indexed. `read_address_register` IS
  still used for the INDEX role at Indexed and PC-relative Indexed —
  confirmed this is a genuinely separate register-role question from
  the base question.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: FOUR distinct A7-independence reasons now
  catalogued (no auto-modify; no register operand whatsoever; base is
  PC; combination of "no base register" with "A7 CAN still be a valid
  index," confirmed at R0083).
- **A "reuse across mnemonic boundary" pattern is well-established for
  facts that are properties of the ADDRESSING MODE ITSELF** (base
  formulas, "no write direction" facts) — reused directly from MOVE's
  own findings at R0081/R0082/R0083 without re-deriving them via fresh
  Musashi inspection each time, since these facts do not depend on
  which mnemonic is asking. Contrast with facts about a SPECIFIC
  instruction's own semantics (read-modify-write vs. overwrite,
  fallible-operation counts on write directions), which DO need fresh
  per-mnemonic verification every time.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. Sub-mode values increment
  by 1 in MATCH for each successive sub-form, now confirmed across
  FOUR successive steps at both the MOVE and ADD mnemonic boundaries
  (`0xD0B8`→`0xD0B9`→`0xD0BA`→`0xD0BB`). Expect a `0xD0BB`→`0xD0BC`-
  shaped step is NOT applicable to Immediate — Immediate's own
  encoding may follow a genuinely different pattern (register field
  might not simply increment again, since Immediate has no "index" or
  "displacement" variant the way PC-relative forms do) - RE-VERIFY
  fresh via MOVE's own precedent, do not assume the increment-by-1
  pattern mechanically continues.
- **Test-authoring pitfall, confirmed on FIVE separate releases now
  (R0077, R0078, R0081, R0083's own target-address/opcode-overlap
  variant): whenever a test computes its own target address from a
  small base plus a small offset, explicitly verify the resulting
  address range does not overlap the opcode/extension-word's own
  placement** — not just Memory's own outer bounds. This is now a
  DISTINCT, recurring category from the earlier "boundary width"
  pitfall (R0077/R0078) - both must be checked independently at every
  future Release's own Gate 4.

## Next Atomic Action

Open Gate 0 for **R0084**: research and plan the mechanism after
PC-relative Indexed. Two candidates remain, per R0083's own "Next
Release" section: (a) `ADD.B/W (d8,PC,Xn),Dn` (PC-relative Indexed's
own byte/word wave — its ONLY remaining wave, since it has no write
direction); or (b) beginning Immediate addressing (sub-mode `100`,
the TENTH and FINAL ADD addressing-mode mechanism). Resolve which to
do first during R0084's own Gate 0 — recommend closing PC-relative
Indexed's own matrix first (matching this project's own established
"close one mechanism before opening the next" practice), leaving
Immediate as the natural final Release completing ADD's own ENTIRE
addressing-mode surface.

Key research questions Gate 0 must resolve, not assume:

**If PC-relative Indexed byte/word wave:**
1. Same MASK `0xF1FF`/ea-mode-111/sub-mode-011 shape, opmode
   substituted for byte (`000`) and word (`001`) — derive MATCH values
   by direct bit construction from R0083's own `0xD0BB`, cross-checked
   against the cached Musashi source and MOVE's own byte/word
   PC-relative-indexed precedent (search `am_cpu.h` for `PCIX` byte/
   word constants).
2. Base/index formula unchanged (`pc+2` base, R0072's own index
   decode).
3. CCR: R0013's own byte/word formula, one representative overflow
   quadrant.
4. Genuine narrow reads, confirmed via Musashi's own C decode logic.
5. Only TWO new rows expected (not four), same structural consequence
   R0082 already established for a no-write-direction mechanism's own
   byte/word wave.
6. Boundary-address test literals AND target-address/opcode-overlap:
   re-derive fresh per test, per the now-twice-independently-confirmed
   lessons.

**If Immediate instead:**
1. Locate MOVE's own Immediate precedent release(s) in `am_cpu.h`.
2. Sub-mode `100`. Confirm read-only, `<ea>,Dn` form only.
3. Confirm exact extension-word count/layout per size — RE-READ this
   project's own prior notes about a possible "Immediate byte quirk"
   (referenced in memory files from MOVE's own R0058) before assuming
   a simple 1-word-per-size rule.
4. Confirm NO Memory read for the source at all — the extension
   word(s) themselves ARE the operand.
5. CCR, PC advancement: re-derive fresh via MOVE's own precedent.
6. MATCH derivation: do NOT assume the sub-mode-increments-by-1
   pattern mechanically continues from PC-relative Indexed's own
   `0xD0BB` — re-verify fresh.

**Both paths:** No new ADR needed? Reason fresh — expected "no" (83rd
consecutive candidate).

Proceed through Gate 1-5 exactly as R0025-R0083 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0084 freezes, before opening R0085.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete. Once Immediate addressing closes,
ADD's own ENTIRE addressing-mode surface will be complete — a major
milestone worth its own explicit marker at that point.
