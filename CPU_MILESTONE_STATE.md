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
Short), every size each supports so far (Absolute Short still only at
`.L` size), both directions (R0059-R0076) — SIX of TEN total ADD
mechanisms now fully closed at `.L` size; Absolute Short's own
byte/word wave is the next step before ADD's remaining FOUR mode-111
sub-forms (absolute long, PC-relative displacement/indexed, immediate)

---

## Active Release

**R0077** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0076_CPU_Add_Absolute_Short_Write**
(2026-08-13, commits `682c3b8` feature + `bea5384` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0076)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5498 total checks (1572 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0076) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (75 consecutive Releases,
R0006 through R0076).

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
- Absolute Short: COMPLETE at `.L` size, both directions (R0075-R0076).
  Still needed: `.B`/`.W` both directions (the byte/word wave, mirroring
  R0061/R0062/R0065/R0068/R0071/R0074's own pattern for every prior
  mechanism).
- Remaining FOUR mechanisms, all living in MC68000 addressing mode 111
  alongside Absolute Short, each using the SAME fixed-sub-mode-
  selector MASK scheme (`0xF1FF`, register field selects the SUB-FORM,
  not a size), but each with its own distinct sub-mode value and own
  effective-address formula, to be re-derived fresh per sub-form:
  absolute long (sub-mode `001`); PC-relative displacement (sub-mode
  `010`, read-only, per real hardware); PC-relative indexed (sub-mode
  `011`, read-only); immediate (sub-mode `100`, read-only, `<ea>,Dn`
  form only, no write direction at all).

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
  mechanisms completed so far (at every size each supports), including
  Absolute Short (R0076) which combines this with a no-base-register
  address formula.
- **Byte/word forms use genuine narrow reads/writes**, confirmed via
  Musashi's own C decode logic repeatedly.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, including both directions of R0075/R0076's own
  mode-111 mechanism.
- **`read_address_register`/`write_address_register`/
  `postincrement_byte_amount`/`predecrement_byte_amount`** — ALL FOUR
  confirmed reusable across BOTH the MOVE-to-ADD mnemonic boundary AND
  across every mode-2-through-6 addressing mode, AND at a SECOND
  distinct register role (index, not just base) within the same
  handler. **NONE of the four are used at all by Absolute Short**, in
  EITHER direction (R0075 read, R0076 write) — the only two ADD
  addressing-mode handlers so far with zero register reads for their
  own address computation.
- **A7 byte-size exceptions are tied to auto-modify arithmetic, not to
  A7 usage in general**: postincrement/predecrement transfer the
  exception; displacement/indexed (no auto-modify at all) trigger
  neither; Absolute Short is A7-independent for a THIRD, structurally
  different reason — no register operand whatsoever, not even as an
  index or destination base, confirmed in BOTH directions.
- **Extension-word shape**: a mechanism with an extension word fetches
  it FIRST (at `pc+2`), and on ANY subsequent fallible operation
  failing, `cpu` is left completely unmodified and `pc` is NOT
  advanced. THREE DISTINCT extension-word FORMATS confirmed genuinely
  different: Displacement's own simple 16-bit signed field; Indexed's
  own brief format (index type/number/size + 8-bit displacement); and
  Absolute Short's own: the extension word itself, sign-extended to 32
  bits, directly IS the effective address — no base, no index, no
  register read at all, in EITHER direction.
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
  sub-selector scheme, confirmed by MOVE's own R0045+ Releases AND now
  independently re-confirmed by ADD's own R0075/R0076 in BOTH
  directions. **MASK for every mode-111 sub-form is `0xF1FF`**
  (register field narrowed to a fixed sub-form value, not wildcarded;
  opmode and destination/source-register fields remain wildcarded) —
  re-derive the MATCH's own sub-mode value and effective-address
  formula fresh per sub-form, never assume they transfer from Absolute
  Short's own finding.
- **UNLIKE MOVE, ADD's own MASK shape does NOT change between read and
  write direction, even at mode 111**: MOVE's own write-direction
  Absolute Short needed a genuinely different mask (`0xFFF8`) from its
  own read direction (`0xF1FF`) because MOVE's own opcode format packs
  TWO independent addressing fields (source AND destination) into one
  word. ADD only ever has ONE `<ea>` field plus one Dn field, with
  opmode alone selecting direction - confirmed once again at R0076
  (mask stays `0xF1FF`, only the MATCH's opmode nibble changes), the
  same pattern already established at every prior ADD write-direction
  mechanism (R0060/R0067/R0070/R0073). This is a recurring MOVE-vs-ADD
  distinction worth re-checking explicitly (not assuming either way)
  whenever a new mode-111 sub-form's own write direction (if any) is
  reached.

## Next Atomic Action

Open Gate 0 for **R0077**: research and plan `ADD.B/W (xxx).W,Dn` /
`ADD.B/W Dn,(xxx).W` — the byte/word second wave for Absolute Short,
mirroring R0061/R0062 (plain indirect), R0065 (postincrement), R0068
(predecrement), R0071 (displacement), and R0074 (indexed)'s own
analogous byte/word waves for every prior mechanism.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: same MASK `0xF1FF`/ea-mode-111/sub-mode-000 shape,
   opmode substituted for byte (`000`) and word (`001`) at both
   opmode-nibble positions already established (R0075's own `010`→
   `000`/`001` for read, R0076's own `110`→`100`/`101` for write) -
   derive all four MATCH values by direct bit construction from
   R0075's/R0076's own `0xD0B8`/`0xD1B8`, cross-checked against the
   cached Musashi opcode-table source.
2. **No A7 exception, no A7 involvement at all**: re-confirm
   explicitly (not assumed) that Absolute Short's own A7-independence
   (no register operand whatsoever) holds identically at narrower
   sizes too - expected trivially true, since there was never any
   register to begin with, but state it explicitly per the project's
   own established discipline of not silently omitting a check.
3. **CCR**: R0013's own byte/word ADD formula reused unchanged,
   re-confirmed via a full four-quadrant boundary matrix per size.
4. **Genuine narrow reads/writes**: confirm via Musashi's own C decode
   logic that both forms use genuine 8/16-bit Memory operations at the
   effective address, not a wider operation masked down - the same
   check already applied at every prior mechanism's own byte/word
   wave.
5. **Non-collision**: against every prior ADD row (all ea-modes, all
   opmodes, both R0075's and R0076's own `.L`-sized mode-111 rows) and
   ADDA.
6. **New ADR needed?** Reason fresh — expected "no" (76th consecutive
   candidate).

After R0077 closes ADD's own Absolute Short mechanism completely at
all three sizes, both directions - the SIXTH ADD mechanism to reach
that fully-complete state - continue with Absolute Long (sub-mode
`001`), PC-relative displacement/indexed (read-only, sub-modes `010`/
`011`), Immediate (read-only, `<ea>,Dn` only, sub-mode `100`) — each
Release re-confirming "no new mechanism" or identifying what IS new,
exactly as MOVE's own 34 Releases and ADD's own 18 Releases so far
each did.

Proceed through Gate 1-5 exactly as R0025-R0076 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0077 freezes, before opening R0078.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
