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
TEN mechanisms FULLY COMPLETE (plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long — all every size, both directions; PC-relative
Displacement, PC-relative Indexed — all every size, their own only
direction). ONLY ONE MECHANISM REMAINS: Immediate (read-only) — the
TENTH AND FINAL ADD addressing-mode mechanism. Closing it completes
ADD's own ENTIRE addressing-mode surface.

---

## Active Release

**R0085** — not yet started. Gate 0 (Planning) about to begin. This is
expected to be the Release that completes ADD's own entire
addressing-mode surface (pending Gate 0's own confirmation of scope —
Immediate may still require its own byte/word wave as a follow-up,
mirroring every mechanism's own established pattern, so "complete"
here means "established," not necessarily "every size done in one
Release").

Last frozen release: **R0084_CPU_Add_PC_Relative_Indexed_Byte_Word**
(2026-08-14, commits `4177793` feature + `a4016e7` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0084)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5906 total checks (1980 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0084) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (83 consecutive Releases,
R0006 through R0084).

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

**ADD's own addressing-mode surface — NINE of ten mechanisms fully
complete, ONE remaining (the final one):**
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
- PC-relative Indexed: COMPLETE, all three sizes, its own only
  direction (R0083-R0084).
- **Immediate** (sub-mode `100`, NOT YET STARTED): the TENTH AND FINAL
  ADD addressing-mode mechanism. Read-only, `<ea>,Dn` form only - the
  operand data itself follows the opcode word directly (source bytes
  ARE the extension word(s) themselves - CONFIRM the exact
  extension-word count per size via MOVE's own Immediate finding
  rather than assume; there may be a byte-size padding quirk on real
  hardware worth re-confirming, per a note carried in this project's
  own memory files referencing MOVE's own R0058 Immediate byte
  finding - LOCATE and READ that MOVE release's own doc comment
  directly before assuming a simple 1-word-per-size rule), no address
  computation or Memory read for the SOURCE side at all - genuinely
  different from every mechanism so far, all of which read Memory at
  a COMPUTED address. Locate MOVE's own Immediate precedent release(s)
  in `am_cpu.h` before writing any code (search for "Immediate" or
  "#imm" or "IMM").

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete (i.e., until R0085 or
its own successor closes Immediate addressing). SUB/AND/OR's own
eventual write directions are flagged as LIKELY also read-modify-
write (by analogy with ADD's own finding), but this must be verified
fresh per mnemonic against Musashi's own C decode logic when reached
— never assumed from ADD's own finding alone.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to Immediate addressing and
every future non-ADD addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at all seven
  mechanisms that HAVE a write direction. Immediate will make the
  THIRD mechanism with NO write direction at all (real hardware has
  no `ADD.L Dn,#imm` — immediate is never a legal destination for any
  instruction) - re-confirm this explicitly via Musashi's own table,
  don't assume it merely because PC-relative forms already
  established the pattern twice.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly, at every ea-mode reached so
  far. Immediate is DIFFERENT: there is no "read" at an effective
  address at all for the source, so this finding may not even apply
  in the same shape - re-derive what "byte/word form" even means for
  Immediate fresh (likely: the extension word's own WIDTH/interpretation
  changes per size, not a Memory access width).
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, every mechanism. Expected to hold for
  Immediate too (re-confirm, don't assume).
- **`read_address_register`/`write_address_register`** — NOT used for
  the BASE role by Absolute Short, Absolute Long, PC-relative
  Displacement, or PC-relative Indexed. Immediate is expected to use
  NEITHER at all - there is no address of any kind to compute, base or
  otherwise, for the source operand.
- **A "reuse across mnemonic boundary" pattern is well-established for
  facts that are properties of the ADDRESSING MODE ITSELF** (base
  formulas, "no write direction" facts, extension-word formats) —
  reused directly from MOVE's own findings without re-deriving them
  via fresh Musashi inspection each time. Apply this explicitly to
  Immediate: MOVE's own Immediate finding (extension-word count/
  layout per size, the byte-size padding quirk if confirmed) should be
  reused directly rather than re-derived from Musashi's source a
  second time.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. Sub-mode values increment
  by 1 in MATCH for each successive sub-form, confirmed across FOUR
  successive steps at both the MOVE and ADD mnemonic boundaries
  (`0xD0B8`→`0xD0B9`→`0xD0BA`→`0xD0BB`). **DO NOT ASSUME** a
  `0xD0BB`→`0xD0BC` step mechanically continues for Immediate —
  Immediate's own sub-mode value and MATCH derivation must be
  re-verified fresh via MOVE's own precedent and the cached Musashi
  source, since Immediate has no index/displacement variant the way
  PC-relative forms do and may not follow the same increment
  arithmetic at all.
- **Test-authoring pitfalls, now TWO independently-tracked
  categories**: (1) boundary/access-width literals must be re-derived
  exactly for the access width in play (R0077/R0078); (2) a test's own
  computed target address must not overlap the opcode/extension-word's
  own placement in Memory (R0081/R0083, proactively avoided at R0084).
  Both must be checked independently at every future Release's own
  Gate 4, including whatever form Immediate's own tests take (likely
  LESS at risk of category 2, since there is no separate "target
  address" to compute at all — the extension word IS the operand).

## Next Atomic Action

Open Gate 0 for **R0085**: research and plan `ADD.L #imm,Dn` — the
TENTH AND FINAL ADD addressing-mode mechanism, Immediate addressing,
MC68000 mode 111 sub-mode `100`. This Release, once frozen, is
expected to bring ADD's own entire addressing-mode surface to 100%
completion (or very close to it, pending whether a byte/word wave is
needed as a follow-up Release, mirroring every prior mechanism's own
two-Release "establish then wave" pattern).

Key research questions Gate 0 must resolve, not assume:

1. **Locate MOVE's own Immediate precedent release(s)** in `am_cpu.h`
   (search for "Immediate", "#imm", or "IMM") and read the FULL doc
   comment(s) before writing any code.
2. **Encoding**: mode-111 sub-mode `100`. Derive
   `AM_CPU_OPCODE_ADD_L_IMM_DN_MASK`/`MATCH` (or whatever name
   convention MOVE's own precedent uses) by direct bit construction —
   do NOT assume the MASK stays `0xF1FF` or that the sub-mode-
   increments-by-1 pattern continues mechanically; re-verify both
   against MOVE's own precedent and the cached Musashi opcode-table
   source.
3. **Extension-word count and layout per size**: confirm exactly how
   many extension words follow the opcode word for `.B`/`.W`/`.L`
   sizes (expected 1 word for byte/word, 2 words for `.L`, but VERIFY
   — there may be a documented byte-size padding quirk from MOVE's
   own R0058 finding, referenced in this project's own memory files;
   locate and read that finding directly).
4. **No address computation, no Memory read for the source at all**:
   confirm the extension word(s) themselves ARE the operand data — a
   structurally different shape from every ADD mechanism completed so
   far.
5. **Confirm read-only, `<ea>,Dn` form only**: no `ADD.L Dn,#imm` on
   real hardware (immediate is never a legal destination) — confirm
   via Musashi's own table for the absence of any such row, the same
   discipline applied at every prior read-only mechanism.
6. **CCR**: identical formula to R0059's own plain-indirect finding,
   re-confirmed rather than assumed.
7. **PC advancement**: `pc += 4` for byte/word (1 extension word),
   `pc += 6` for `.L` (2 extension words) — expected, but confirm via
   MOVE's own precedent.
8. **Non-collision**: against every prior ADD row and ADDA.
9. **New ADR needed?** Reason fresh — expected "no" (84th consecutive
   candidate).

Proceed through Gate 1-5 exactly as R0025-R0084 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0085 freezes, before opening R0086 (or
declaring ADD's own addressing-mode surface 100% complete, if R0085's
own scope closes it entirely). Continue this loop without stopping to
report until the entire CPU Architecture milestone is complete. Once
ADD's own addressing-mode surface reaches 100%, the natural next major
phase is beginning SUB/CMP/AND/OR/EOR's own `<ea>` support — this
transition deserves its own explicit MILESTONE MARKER update at that
point, not a silent continuation.
