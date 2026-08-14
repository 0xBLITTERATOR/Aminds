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
complete (R0025-R0058); ADD's own addressing-mode surface has ALL TEN
mechanisms ESTABLISHED at `.L` size (plain Address Register Indirect,
Postincrement, Predecrement, Displacement, Indexed, Absolute Short,
Absolute Long, PC-relative Displacement, PC-relative Indexed,
Immediate). NINE of ten mechanisms are FULLY COMPLETE at all three
sizes; ONLY Immediate's own byte/word wave remains
(`ADD.B/W #imm,Dn`) to bring ADD's own entire addressing-mode surface
to 100% completion at every size.

---

## Active Release

**R0085** — FROZEN (2026-08-14, commits `4bdda7a` feature + `f7e087f`
freeze). Established `ADD.L #imm,Dn`, Immediate addressing — the
TENTH AND FINAL ADD addressing-mode mechanism. No effective address at
all: the two 16-bit extension words following the opcode ARE the
operand's own value (reused directly from MOVE's own R0057 finding).
Only ONE fallible Memory operation (the immediate read itself, via a
single `am_memory_read32`). No write direction, for a THIRD, genuinely
distinct reason from the two PC-relative modes: an immediate value has
no address at all to write back to. No register operand of ANY role —
the first ADD handler with trivial, by-construction A-register
isolation. `AM_CPU_OPCODE_ADD_L_IMM_DN_MASK = 0xF1FF`, `MATCH =
0xD0BC`, continuing the established mode-111 sub-selector increment
(`...→0xD0BA→0xD0BB→0xD0BC`). 20 new tests / 37 new checks (2017 total
in `test_cpu_add`). Zero test-authoring bugs. No new ADR (84th
consecutive).

**R0086 not yet started.** Gate 0 (Planning) about to begin:
`ADD.B/W #imm,Dn`, Immediate's own byte/word wave — expected to be the
LAST Release needed to bring ADD's own entire addressing-mode surface
to 100% completion at every size.

## Host-Side / Target-Side Validation (as of last freeze, R0085)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 5943 total checks (2017 in
  `test_cpu_add`, 3926 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0085) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (84 consecutive Releases,
R0006 through R0085).

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — deferred since R0003/
  R0004. Re-confirmed as an intentional, tracked gap in response to
  Francesco's own mid-session verification request (2026-08-14) — not
  an oversight; no code change made.
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — belongs to a future Machine Timing milestone.
- **The historical Amiga Chip RAM / full memory map** — interim
  1024-byte flat backing store (`AM_MEMORY_INTERIM_SIZE`). Belongs to
  a future Memory System milestone. The real 68000's 16-MB/24-bit
  address bus (and any associated bus masking) is explicitly deferred
  here, re-confirmed in response to Francesco's own mid-session
  verification request (2026-08-14) — not an oversight; no code
  change made.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005).
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available.

**MOVE's own addressing-mode surface: COMPLETE (R0025-R0058).**

**ADD's own addressing-mode surface — ALL TEN mechanisms established;
NINE fully complete at every size, ONE (Immediate) with only its own
byte/word wave remaining:**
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
- **Immediate: `.L` size COMPLETE (R0085). Byte/word wave NOT YET
  STARTED** — the LAST piece needed to close ADD's own entire
  addressing-mode surface. Expected to reuse MOVE's own R0058 finding:
  a byte-sized immediate must be read via a FULL 16-bit
  `am_memory_read16` call and masked to the low byte (NOT a direct
  `am_memory_read8` call) — real MC68000 hardware always fetches
  extension words at full 16-bit width. Word form needs no such
  adjustment. `pc += 4` for BOTH byte and word (one extension word).
  Re-confirm fresh against MOVE's own R0058 doc comment before coding
  — do not assume.

**SUB/CMP/AND/OR/EOR's own addressing-mode surface — NOT STARTED.**
Deferred until ADD's own full matrix is complete (i.e., until the
Immediate byte/word wave closes). SUB/AND/OR's own eventual write
directions are flagged as LIKELY also read-modify-write (by analogy
with ADD's own finding), but this must be verified fresh per mnemonic
against Musashi's own C decode logic when reached — never assumed from
ADD's own finding alone.

- **Every other non-MOVE instruction family's own addressing-mode
  support** — MOVEQ, CLR, NOT, SWAP, EXT (single-operand/immediate-
  only, `<ea>` applicability TBD); JMP, JSR, MOVEM, MOVEP, LEA, PEA
  (not started at all).

## Confirmed cross-cutting findings (apply to every future non-ADD
addressing-mode Release)

- **Read-modify-write, not plain overwrite**: ADD's own write
  direction is always `<ea> = <ea> + Dn`, confirmed at all seven
  mechanisms that HAVE a write direction. Immediate is the THIRD
  mechanism with NO write direction at all (real hardware has no
  `ADD.L Dn,#imm` — immediate is never a legal destination for any
  instruction, and not even semantically well-formed: there is no
  address at all to serve as a write target) — confirmed via Musashi's
  own table, not assumed from the two PC-relative modes' own
  precedent.
- **Byte/word forms use genuine narrow reads/writes** at every
  ea-mode with an actual effective address. Immediate is DIFFERENT:
  there is no Memory access at a computed address at all — the
  "narrowing" instead applies to the extension word's own width/
  interpretation (per MOVE's own R0058 byte-size quirk: a byte
  immediate is still fetched as a full 16-bit word and masked, never
  as a standalone 8-bit read). Re-confirm this fresh at R0086 rather
  than assume.
- **CCR formula is fully general** — reused unchanged at every ADD
  Release so far, at every size, every mechanism, including R0085's
  own Immediate `.L` form.
- **`read_address_register`/`write_address_register`** — NOT used for
  the BASE role by Absolute Short, Absolute Long, PC-relative
  Displacement, PC-relative Indexed, or Immediate. Immediate uses
  NEITHER at all, nor any register of any role — confirmed at R0085.
- **A "reuse across mnemonic boundary" pattern is well-established for
  facts that are properties of the ADDRESSING MODE ITSELF** (base
  formulas, "no write direction" facts, extension-word formats,
  MOVE's own R0057/R0058 Immediate findings) — reused directly from
  MOVE's own findings without re-deriving them via fresh Musashi
  inspection each time, confirmed successfully yet again at R0085.
- **MATCH/MASK derivation for ADD, modes 2-6 ONLY**: MASK always
  `0xF1F8`. Mode 111: MASK always `0xF1FF`. Sub-mode values increment
  by 1 in MATCH for each successive sub-form, confirmed across FIVE
  successive steps at both the MOVE and ADD mnemonic boundaries
  (`0xD0B8`→`0xD0B9`→`0xD0BA`→`0xD0BB`→`0xD0BC`). This sequence is now
  CLOSED — Immediate (`100`) was the last sub-mode value in the
  mode-111 family; no further mode-111 ADD sub-forms exist.
- **Test-authoring pitfalls, now TWO independently-tracked
  categories**: (1) boundary/access-width literals must be re-derived
  exactly for the access width in play (R0077/R0078); (2) a test's own
  computed target address must not overlap the opcode/extension-word's
  own placement in Memory (R0081/R0083, proactively avoided at R0084
  and R0085 — R0085 was structurally immune, having no target address
  at all). Both must be checked independently at every future
  Release's own Gate 4, including the upcoming Immediate byte/word
  wave.
- **Francesco's own mid-session verification request (2026-08-14)**:
  three technical claims investigated and reported back, none required
  a code change: (1) `handle_move_w_dn_aw` is a complete, well-formed
  function, not truncated — full clean rebuild confirmed; (2) 24-bit
  bus masking is not applicable to this codebase's current interim
  flat-Memory architecture, and Musashi is never used as a runtime
  execution oracle for byte-for-byte state comparison per this
  project's own standing reference policy; (3) odd-address Address
  Error checking is an already-known, already-tracked deferred gap
  (see Known Architectural Gaps Registry above), not an oversight.

## Next Atomic Action

Open Gate 0 for **R0086**: research and plan `ADD.B/W #imm,Dn` —
Immediate's own byte/word wave, expected to be the LAST Release needed
to bring ADD's own entire addressing-mode surface to 100% completion
at every size.

Key research questions Gate 0 must resolve, not assume:

1. **Re-read MOVE's own R0058 doc comment** (`am_cpu.h`, MOVE.B/W
   Immediate) directly before coding — do not rely on this file's own
   summary alone.
2. **Byte-size quirk**: confirm a byte-sized immediate is read via a
   FULL 16-bit `am_memory_read16` call and masked to the low byte, NOT
   a direct `am_memory_read8` call — re-verify against MOVE's own
   R0058 finding fresh.
3. **PC advancement**: `pc += 4` for BOTH byte and word sizes (one
   extension word each) — expected, confirm via MOVE's own precedent.
4. **Encoding**: opmode substitution only (`000` byte, `001` word),
   same `0xF1FF` MASK, same `0xD0BC`-family MATCH base — derive
   `AM_CPU_OPCODE_ADD_B_IMM_DN`/`ADD_W_IMM_DN` MASK/MATCH by direct bit
   construction, cross-checked against the established opmode-to-MATCH
   arithmetic (`0x40` per step) already confirmed at three prior
   structurally different ea-modes.
5. **CCR**: identical narrow-width formula to every other ADD.B/W
   mechanism's own precedent (e.g. R0060/R0061's own byte/word
   Address-Register-Indirect forms).
6. **Non-collision**: against every prior ADD row (now seventeen
   ADD-family sibling rows) and ADDA.
7. **New ADR needed?** Reason fresh — expected "no" (85th consecutive
   candidate).

Proceed through Gate 1-5 exactly as R0025-R0085 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0086 freezes. Once R0086 freezes, ADD's
own entire addressing-mode surface reaches 100% completion at every
size — this MUST be marked with its own explicit MILESTONE MARKER
update, not a silent continuation, and is the trigger to begin the
next major phase: SUB/CMP/AND/OR/EOR's own `<ea>` support. Continue
this loop without stopping to report until the entire CPU Architecture
milestone is complete.
