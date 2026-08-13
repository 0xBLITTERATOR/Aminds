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
complete (R0025-R0058); ADD's own addressing-mode surface has SIX of
ten mechanisms fully complete at EVERY size (plain Address Register
Indirect, Postincrement, Predecrement, Displacement, Indexed, Absolute
Short), and its SEVENTH mechanism, Absolute Long, is now established
at `.L` size, read direction (R0078). Remaining: Absolute Long's own
write direction + byte/word wave, then PC-relative displacement/
indexed (read-only), Immediate (read-only) — all sharing the `0xF1FF`
MASK scheme.

---

## Active Release

**R0079** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0078_CPU_Add_Absolute_Long**
(2026-08-13, commits `b8ad03c` feature + `c590421` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0078)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5621 total checks (1695 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0078) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (77 consecutive Releases,
R0006 through R0078).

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

**ADD's own addressing-mode surface — SIX mechanisms fully complete at
every size, SEVENTH established at `.L` read, three remaining:**
- Plain Address Register Indirect: COMPLETE (R0059-R0062).
- Postincrement: COMPLETE (R0063-R0065).
- Predecrement: COMPLETE (R0066-R0068).
- Displacement: COMPLETE (R0069-R0071).
- Indexed: COMPLETE (R0072-R0074).
- Absolute Short: COMPLETE, all three sizes, both directions
  (R0075-R0077).
- Absolute Long: `.L` size, READ direction only established (R0078).
  Still needed: `.L` write direction (`ADD.L Dn,(xxx).L`), then
  `.B`/`.W` byte/word waves (confirm fresh whether byte/word forms are
  even meaningful for Absolute Long the same way they are for
  Absolute Short — expected yes by analogy, but the addressing FIELD
  is always 32-bit regardless of operand size, so re-verify this
  isn't a distinction without a difference before writing code).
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
  direction is always `<ea> = <ea> + Dn`, confirmed at all six
  complete mechanisms so far (Absolute Long's own write direction not
  yet reached).
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, both directions, including Absolute
  Long's own no-sign-extension variant.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — NOT used
  at all by either Absolute Short or Absolute Long, at any size or
  direction reached so far — both mode-111 sub-forms confirmed to have
  zero register reads for their own address computation.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short/Long are A7-independent for a THIRD,
  structurally different reason — no register operand whatsoever.
- **Extension-word shape — FOUR DISTINCT FORMATS now confirmed**:
  Displacement's own simple 16-bit signed field; Indexed's own brief
  format; Absolute Short's own single 16-bit sign-extended word AS the
  address; and now Absolute Long's own single 32-bit value (two
  consecutive big-endian extension words, read via ONE
  `am_memory_read32` call, no separate word-order assembly, NO
  sign-extension since the value is already full-width) AS the
  address.
- **Read-direction fallible-operation COUNT stays at TWO even for a
  32-bit (two-extension-word) address**: re-verified via direct
  inspection of MOVE's own R0049 finding rather than assumed - a
  single wide read composing two extension words does not multiply the
  failure-point count. This corrected an earlier (R0077-era)
  speculation in this very file that assumed three.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`, ea-mode field contributes `mode_value * 8`. *** DOES NOT
  EXTEND TO MODE 111 ***: all five mode-111 sub-forms share MASK
  `0xF1FF`, distinguished from each other by the register/sub-mode
  field (bits 2-0), confirmed at Absolute Short (R0075-R0077) AND now
  Absolute Long (R0078) — **sub-mode values increment by 1 in MATCH
  for each successive sub-form** (Absolute Short `000`→Absolute Long
  `001` is a `+1`/bit-0-flip step), confirmed identically at BOTH the
  MOVE (`0x2038`→`0x2039`) and ADD (`0xD0B8`→`0xD0B9`) mnemonic
  boundary — the SAME increment rule holds across mnemonics, not just
  within one.
- **UNLIKE MOVE, ADD's own MASK shape does NOT change between read and
  write direction, even at mode 111**: confirmed at Absolute Short's
  own R0076 AND independently re-confirmed at R0077's own byte/word
  wave. Still to be confirmed (not yet reached) at Absolute Long's own
  write direction (R0079+) — expected to hold by the same reasoning
  (ADD's own single-`<ea>`-field opcode format), but re-verify fresh
  rather than assume.
- **Test-authoring pitfall, confirmed TWICE now (R0077, R0078): boundary
  address literals must be re-derived exactly for the access width in
  play, never approximated or copied from a different width's own
  literal.** R0077 caught this narrowing `.L`→byte; R0078 caught a
  variant of the SAME pitfall even within `.L`-to-`.L` (a literal
  chosen "near the edge" by eyeballing turned out to still be
  in-range for a 4-byte read) — re-derive the exact boundary
  arithmetic explicitly every time, never estimate.

## Next Atomic Action

Open Gate 0 for **R0079**: research and plan `ADD.L Dn,(xxx).L` — the
write-direction mirror of R0078's own Absolute Long mechanism,
mirroring MOVE's own Absolute-Long-write establishment pattern (locate
and cite the exact MOVE precedent release number during Gate 0).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: opmode `110` (long, `Dn,<ea>` write direction) +
   ea-mode `111` + sub-mode `001` (absolute long, same sub-mode as
   R0078's own read direction). Derive
   `AM_CPU_OPCODE_ADD_L_DN_AL_MASK`/`MATCH` by direct bit construction
   - expect MASK `0xF1FF` (same fixed-sub-mode-selector shape) and
   MATCH derived from R0078's own `0xD0B9` by the identical `+0x100`
   opmode step R0076 already used - confirm against the cached
   Musashi opcode-table row before committing to code.
2. **Read-modify-write**: verify fresh (not assumed) that this write
   direction follows ADD's own established `<ea> = <ea> + Dn` shape.
3. **Effective address**: identical single-32-bit-read formula to
   R0078's own read direction - no separate word-order assembly, no
   sign-extension.
4. **Fallible-operation count**: re-verify explicitly whether this is
   THREE (address word, destination read, destination write) - the
   same count R0076's own Absolute-Short-write mechanism used - by
   direct inspection of MOVE's own Absolute-Long-write handler, not
   assumed from R0076's own count alone.
5. **CCR**: identical formula, re-confirmed via a four-quadrant
   matrix.
6. **No A7 exception, no A7 involvement at all**: same reason as
   R0078's own read direction.
7. **Non-collision**: against every prior ADD row (all ea-modes, all
   opmodes) and ADDA, plus explicitly against R0078's own new
   read-direction row.
8. **MASK-shape-unchanged-between-directions**: explicitly re-confirm
   (not assume) that ADD's own mask stays `0xF1FF` for this write
   direction too, the same finding R0076/R0077 already established at
   Absolute Short - do not assume it merely because it held at a
   sibling sub-form.
9. **New ADR needed?** Reason fresh — expected "no" (78th consecutive
   candidate).

After R0079 closes ADD's own Absolute Long mechanism at `.L` size,
both directions, continue with the byte/word wave (confirming first
whether it is even a meaningful distinct wave for Absolute Long, per
the open question in the Known Architectural Gaps Registry above),
then PC-relative displacement/indexed (read-only), Immediate
(read-only) — each Release re-confirming "no new mechanism" or
identifying what IS new.

Proceed through Gate 1-5 exactly as R0025-R0078 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0079 freezes, before opening R0080.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
