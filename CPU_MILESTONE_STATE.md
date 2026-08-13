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
ten mechanisms FULLY COMPLETE (plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long — all every size, both directions; PC-relative
Displacement — all three sizes, its own only direction, R0081-R0082).
Remaining TWO: PC-relative Indexed (read-only), Immediate (read-only).

---

## Active Release

**R0083** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0082_CPU_Add_PC_Relative_Displacement_Byte_Word**
(2026-08-14, commits `0f186fe` feature + `0dd571b` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0082)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5827 total checks (1901 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0082) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (81 consecutive Releases,
R0006 through R0082).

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

**ADD's own addressing-mode surface — EIGHT of ten mechanisms fully
complete, TWO remaining, both read-only:**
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
- **PC-relative Indexed** (sub-mode `011`, NOT YET STARTED): read-only,
  expected to combine R0081's own PC-as-base formula (`pc+2` as base)
  with Indexed's own (R0072) brief-extension-word index term. Locate
  MOVE's own PC-relative Indexed precedent release in `am_cpu.h`
  (search for "PCIX" or "PC-relative Indexed") and read its FULL doc
  comment before writing any code — do not assume the Indexed+PC-
  relative combination is a trivial splice; MOVE's own Gate 0 may have
  found subtleties (e.g. whether the index register itself can be PC,
  exact extension-word format differences).
- **Immediate** (sub-mode `100`, NOT YET STARTED): read-only, `<ea>,Dn`
  form only - the operand data itself follows the opcode word directly
  (source bytes ARE the extension word(s) themselves - CONFIRM the
  exact extension-word count per size via MOVE's own Immediate finding
  rather than assume; expected 1 word for byte/word, 2 words for
  `.L`), no address computation or Memory read for the SOURCE side at
  all - genuinely different from every mechanism so far, all of which
  read Memory at a COMPUTED address. Expected to be the SIMPLEST
  remaining ADD mechanism - a strong candidate for R0083 if PC-
  relative Indexed's own Gate 0 research turns up unexpected
  complexity.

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
  mechanisms that HAVE a write direction. PC-relative Displacement has
  NONE, by real hardware construction, permanently.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, at every ea-mode reached so
  far, including PC-relative Displacement's own (R0082).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, every mechanism.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — NOT used
  at all by Absolute Short, Absolute Long, or PC-relative Displacement.
  PC-relative mechanisms use `cpu->pc` directly as an arithmetic base
  instead.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: four distinct A7-independence reasons now
  catalogued (no auto-modify at all — displacement/indexed; no
  register operand whatsoever — absolute short/long; base is PC,
  architecturally separate from A0-A7 — PC-relative displacement).
- **A "reuse across mnemonic boundary" pattern is well-established for
  facts that are properties of the ADDRESSING MODE ITSELF** (e.g.
  PC-relative's own base formula and its own "no write direction"
  fact, both reused directly from MOVE's own R0053 finding at R0081
  AND R0082 without re-deriving them a second time) — **contrast with
  facts about what a SPECIFIC instruction does with the fetched
  value** (read-modify-write vs. overwrite, fallible-operation counts
  on write directions), which DO need fresh per-mnemonic verification
  every time. The distinguishing question, to ask explicitly at every
  future mechanism: "is this a fact about the addressing mode, or
  about this specific instruction's own semantics?"
- **Byte/word waves for mechanisms with no write direction add HALF
  the usual row count**: R0082 added only 2 rows (not 4), a direct,
  expected structural consequence of R0081's own "no write direction"
  finding — re-apply this expectation at PC-relative Indexed's own
  eventual byte/word wave too, if that mechanism is also confirmed
  read-only (expected, but re-verify).
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. Sub-mode values increment
  by 1 in MATCH for each successive sub-form, confirmed across THREE
  successive steps at both the MOVE and ADD mnemonic boundaries.
  Expect `0xD0BA`→`0xD0BB`-shaped step for PC-relative Indexed
  (sub-mode `011`), but RE-VERIFY against MOVE's own precedent and the
  cached Musashi source before committing to code.
- **Test-authoring pitfall, confirmed on FOUR separate releases
  (R0077, R0078, R0081's opcode-address-vs-cpu.pc mismatch): whenever
  a test uses a non-default `cpu.pc`, the opcode word's own placement
  address in Memory MUST be updated to match** — not automatic.

## Next Atomic Action

Open Gate 0 for **R0083**: research and plan the NINTH ADD addressing-
mode mechanism. Two candidates remain, per R0082's own "Next Release"
section: (a) `ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed, sub-mode
`011`); or (b) beginning Immediate addressing (sub-mode `100`,
expected to be the SIMPLEST remaining mechanism, since the source
bytes ARE the extension word(s) themselves — no address computation
or Memory read for the source side at all). Resolve which to do first
during R0083's own Gate 0 — recommend attempting PC-relative Indexed
first to keep completing mode-111 sub-forms in ascending sub-mode
order (matching the project's own established sequencing so far), but
this is R0083's own Research and Release Planning decision.

Key research questions Gate 0 must resolve, not assume:

**If PC-relative Indexed:**
1. Locate MOVE's own PC-relative Indexed precedent release in
   `am_cpu.h` and read its FULL doc comment before writing any code.
2. Sub-mode `011`. Derive MASK/MATCH by direct bit construction,
   cross-checked against MOVE's own precedent and the cached Musashi
   source.
3. Confirm read-only (expected, same reasoning as R0081, but
   re-verify against Musashi's own table for the absence of any
   write-direction row).
4. Effective-address formula: expected `(pc+2) + Xn(sign-extended per
   size bit) + disp8`, combining R0072's own three-term-sum Indexed
   formula with R0081's own PC-as-base substitution — but confirm this
   combination is correct via MOVE's own precedent, not assumed to be
   a trivial splice.
5. CCR, PC advancement, fallible-operation count: re-derive fresh via
   MOVE's own precedent.
6. Non-collision against every prior ADD row and ADDA.

**If Immediate instead:**
1. Locate MOVE's own Immediate precedent release(s) in `am_cpu.h`.
2. Sub-mode `100`. Confirm read-only, `<ea>,Dn` form only.
3. Confirm exact extension-word count per size (1 word for byte/word,
   2 words for `.L` — verify, don't assume).
4. Confirm NO Memory read for the source at all — the extension
   word(s) themselves ARE the operand.
5. CCR, PC advancement: re-derive fresh via MOVE's own precedent.

**Both paths:** No new ADR needed? Reason fresh — expected "no" (82nd
consecutive candidate).

Proceed through Gate 1-5 exactly as R0025-R0082 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0083 freezes, before opening R0084.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
