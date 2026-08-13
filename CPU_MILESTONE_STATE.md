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

## Active Release

**R0057** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0056_CPU_Move_PC_Relative_Indexed_Byte_Word**
(2026-08-13, commits `fb77f7a` feature + `6d0e20a` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0056)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3933 total checks (2087 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0056) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (51 consecutive Releases,
R0006 through R0056).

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

Addressing-mode / instruction-set gaps, current as of R0056:

- **PC-relative Indexed addressing — mode 111, register field 011 —
  NOW FULLY COMPLETE (R0055-R0056), permanently read-only**: all
  three MOVE sizes implemented. This is the NINTH addressing-mode
  mechanism to reach complete status, and the SECOND (after
  PC-relative Displacement) to do so without ever having a write
  direction.
- **MOVE's own addressing-mode coverage, current tally**: NINE
  mechanisms fully complete (plain indirect, postincrement,
  predecrement, displacement, indexed, absolute short, absolute long,
  PC-relative displacement, PC-relative indexed). Remaining: Immediate
  addressing (mode 111/100) — the TENTH and FINAL MOVE addressing-mode
  sub-form. Once this lands, MOVE's own addressing-mode coverage will
  be 100% COMPLETE.
- **EXPLICIT SEQUENCING DECISION (reaffirmed at every release's own
  freeze since R0044, most recently R0056)**: complete Immediate
  addressing BEFORE starting any non-MOVE instruction family's own
  `<ea>` support. Rationale unchanged, now at its final test: (1) only
  ONE sub-form remains; (2) completing MOVE's own addressing-mode
  coverage FIRST means every subsequent non-MOVE instruction family's
  own `<ea>` support work can reuse ALREADY-PROVEN address-computation
  logic for every mode; (3) MOVE is this project's own most heavily-
  tested instruction (2087 checks in `test_cpu_move.c` alone) precisely
  because every addressing mode's own correctness has been established
  here first. With R0057 expected to close this out, the sequencing
  decision's own precondition is about to be satisfied for the first
  time in the milestone's history.
- **Immediate addressing — mode 111, register field 100 — NOT YET
  IMPLEMENTED, the natural next candidate (R0057)**: the source
  operand IS the extension word(s) themselves — no effective-address
  computation at all, and (at `.B`/`.W` size) only ONE fallible Memory
  operation total (the extension word read itself), the FEWEST of any
  addressing mode in the project so far (every prior mode has had at
  least TWO: an extension-word read plus a separate effective-address
  read, or two extension-word reads for Absolute Long). Expected to be
  the simplest addressing-mode Release in the entire project.
  READ-ONLY by construction (an immediate value can never be a
  destination) — expected to be the project's THIRD structurally
  read-only mechanism, for a genuinely different reason than the two
  PC-relative mechanisms (there is no effective address to compute at
  all, vs. "real hardware forbids this addressing mode as a
  destination"). Once this lands, the milestone's own EXPLICIT
  SEQUENCING DECISION's own precondition will finally be satisfied —
  the next Release after that should open Gate 0 for the FIRST
  non-MOVE instruction family's own `<ea>` support, a genuinely new
  phase of this milestone.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory)** —
  explicitly excluded by every mask so far; proven by regression tests
  but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA implemented (R0008/R0009); the reverse (An-direct
  as SOURCE) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  — MOVE is the only mnemonic with any memory-addressing-mode coverage
  so far. Explicitly DEFERRED until MOVE's own addressing-mode
  coverage is complete, per the sequencing decision recorded above.
  Expected to be the single largest remaining body of work in the
  milestone once it begins — now imminent, with only ONE more Release
  (R0057) expected before this phase can open.
- **JMP, JSR, MOVEM, MOVEP, LEA, PEA** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — correct on both read and write-back sides for their
  own mechanisms.
- Displacement and Indexed addressing have NO A7 byte-size exception
  at all, at any size/direction/register-role — confirmed across
  R0037-R0044.
- Absolute Short (R0045-R0048) and Absolute Long (R0049-R0052) both
  have NO register at all (base or index), at ANY size, on EITHER
  direction — A7 aliasing is NOT APPLICABLE to either mechanism.
- PC-relative Displacement (R0053-R0054) confirmed NOT APPLICABLE too,
  across its own complete matrix, since the base is the program
  counter, not any register.
- PC-relative Indexed (R0055-R0056), now fully complete, confirmed a
  MIXED case at every size: the BASE is NOT APPLICABLE (same reason as
  R0053), but the INDEX register (reused from R0041) CAN be A7 —
  confirmed via dedicated tests in both privilege modes at every size.
- Immediate addressing (R0057, when it lands) is expected to be NOT
  APPLICABLE for an entirely new reason: there is no register operand
  of ANY role (no base, no index) — the extension word(s) themselves
  ARE the value, unlike Absolute Short/Long's own "no register"
  finding which was about the ADDRESS, not the value itself. Confirm
  fresh rather than assume this transfers from the Absolute mechanisms'
  own reasoning.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms. NOT applicable to Absolute addressing,
  PC-relative addressing's own base, or (expected) Immediate
  addressing at all — the project's growing set of "no register"
  mechanisms.
- `am_memory_read32`'s own big-endian byte order — reused across
  Absolute Long's four Releases and R0055's own `.L` PCIX read.
  Expected to be reused AGAIN for Immediate's own `.L` form (R0057),
  reading the 32-bit immediate value directly, mirroring Absolute
  Long's own "single wide read, no manual word assembly" finding.
- The extension-word-read-at-pc-plus-2 primitive, the `int64_t`-widen-
  then-truncate signed-arithmetic idiom, and R0041's own three-term
  sum — all confirmed (R0055-R0056) to compose cleanly across every
  size. NOT applicable to Immediate addressing, which has no
  arithmetic sum at all — the extension word's own VALUE is the
  result, not an address to dereference.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) —
  reused unchanged at R0056's own byte/word wave; expected to be
  needed again for Immediate's own byte/word forms (R0057).
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  now all confirmed stable across mode-111 sub-forms at every size and
  sub-form tried, including R0055/R0056's own FIXED-low-3-bits
  substitution. Immediate addressing (R0057) is expected to use the
  SAME `0xF1FF` MASK shape and the SAME low-3-bit substitution kind
  (`100`, giving `MATCH = 0x203C` at `.L` size by direct extrapolation
  from R0045/R0049/R0053/R0055's own `0x2038/0x2039/0x203A/0x203B`
  sequence) — to be verified fresh against Musashi's own table, not
  assumed from the arithmetic pattern alone.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline — every mode-111 sub-form so far
  has needed at least one fresh Musashi citation; Immediate addressing
  is expected to need Musashi's own decode logic (not just the opcode
  table) to resolve exactly how many extension words each size
  consumes and whether the byte-sized immediate's own extension word
  has any unusual padding convention (real MC68000 hardware pads a
  byte immediate to a full 16-bit word, high byte typically zero, but
  this must be verified, not assumed).
- Directed-failure contrast test idiom (R0041) — NOT applicable to
  Immediate addressing (no index/base register to contrast at
  different sizes).
- Non-collision-against-siblings idiom — R0057 (Immediate) will need
  its own fresh count against whichever sibling set applies at each
  size — expected to be the LARGEST non-collision proof yet, since
  Immediate is the tenth and final mode-111 sub-form to become real.
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction — Immediate addressing is
  expected to be READ-ONLY BY CONSTRUCTION at the CPU-architecture
  level (not merely "real hardware forbids it" the way PC-relative
  modes are) — an immediate VALUE has no address to write back to at
  all, a distinct category of "no write direction" from either
  PC-relative mechanism's own reasoning. State this distinction
  explicitly in R0057's own docs rather than reusing PC-relative's own
  phrasing verbatim.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied at every mechanism's own byte-sized wave through
  R0056) — to be reapplied at R0057 for whatever "no new mechanism"
  question arises, though R0057 is expected to be the FIRST Release in
  a long while to introduce something genuinely new (a
  single-fallible-operation handler shape, unlike every prior
  addressing mode's own two-plus).
- Test-authoring self-check, FIVE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing; (4, R0053) for PC-relative addressing
  specifically, a ZERO displacement/index makes the effective-address
  read OVERLAP the extension-word read — use a genuinely non-zero
  value from the start; (5, R0055) when a repeated-N-times test needs
  a large, data-dependent per-iteration offset, check which field can
  actually HOLD the needed range before choosing where to carry it. A
  SIXTH lesson, discovered at R0056: when a test deliberately exploits
  an address overlap between a WIDE write and a NARROW read, the byte
  OFFSET within the wide value that the narrow read actually lands on
  must be traced explicitly against the Memory primitive's own byte
  order (big-endian: offset 0 is the MOST-significant byte, not the
  least), not assumed by analogy to the wide value's own numeric
  appearance.

## Next Atomic Action

Open Gate 0 for **R0057**: research and plan `MOVE.L #imm,Dn` /
`MOVE.B #imm,Dn` / `MOVE.W #imm,Dn` — Immediate addressing, MC68000
mode 111, register field 100 — the project's TENTH and FINAL MOVE
addressing-mode mechanism. Given the mechanism's own expected
simplicity (no effective-address computation at all), this Release may
plausibly bundle all three sizes together in a single Release (a
genuine departure from the "establish `.L` first, then a dedicated
byte/word wave" pattern every mode-111 sub-form has followed so far) —
this sequencing question must be decided fresh during R0057's own Gate
0, not defaulted either way.

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: source mode field = 111, source register field = 100
   (fixed). Re-derive the MASK fresh (expected `0xF1FF`, matching every
   prior mode-111 sub-form) and the MATCH value for each size
   (`.L` expected `0x203C`, by direct extrapolation from R0045/R0049/
   R0053/R0055's own `0x2038/0x2039/0x203A/0x203B` sequence — confirm
   against Musashi's own table, not assumed from the arithmetic
   pattern alone).
2. **How many extension words per size, and their own exact bit
   layout**: `.B`/`.W` expected to consume ONE 16-bit extension word
   (with the byte form's own value living in the LOW 8 bits — verify
   whether the high byte is architecturally required to be zero, or
   merely conventionally zero, per the Motorola PRM and/or Musashi's
   own decode logic); `.L` expected to consume TWO 16-bit extension
   words forming the full 32-bit value (reusing `am_memory_read32`'s
   own already-verified big-endian word order, per Absolute Long's own
   R0049 finding) — confirm fresh via Musashi's own
   `m68ki_get_ea_pcdi`-equivalent for immediate (likely
   `m68ki_read_imm_16`/`m68ki_read_imm_32` called directly from the
   MOVE opcode handler, not through an `m68ki_get_ea_*` function at
   all, since there is no effective address to compute).
3. **PC advancement**: `.B`/`.W` expected `pc += 4` (opcode + one
   extension word); `.L` expected `pc += 6` (opcode + two extension
   words, matching Absolute Long's own R0049 advancement amount) —
   confirm fresh.
4. **Single-fallible-operation handler shape**: unlike every prior
   addressing mode (which has always had AT LEAST TWO fallible Memory
   operations — an extension-word read plus a separate effective-
   address read, or two extension-word reads), Immediate addressing at
   `.B`/`.W` size has only ONE fallible Memory operation total (the
   extension-word read itself IS the value fetch). This is a
   genuinely new handler SHAPE - reason explicitly whether this
   crosses an ADR boundary (expected: no, since ADR-0005's own
   CPU-Memory interaction contract doesn't mandate a minimum operation
   count) or needs special test-suite treatment (expected: the
   "effective address read failure" test category simply doesn't
   apply here, only the extension-word read failure does).
5. **Write direction**: explicitly confirm and DOCUMENT (via Musashi's
   own opcode table, checking for the absence of any immediate-
   destination row, which should be uncontroversial since an immediate
   value has no address to write to by definition) that
   `MOVE.L Dn,#imm` is not a legal MC68000 instruction — but state the
   REASONING as "no address to write to at all" rather than reusing
   PC-relative's own "real hardware forbids this as a destination"
   phrasing, since the underlying reason is different (see the
   Precedent Library entry above).
6. **New ADR needed?** Reason fresh, as always - the single-fallible-
   operation shape is the most likely candidate to actually need one
   in a long while, but the working expectation (to be confirmed, not
   assumed) is still "no," per the same ADR-0005/ADR-0007 boundary
   analysis every prior Release has used.
7. **Non-collision**: this will be the project's LARGEST non-collision
   proof yet — all NINE prior mode-010-through-111 siblings (at
   whichever sizes are relevant) must be checked, since Immediate is
   the final mode-111 sub-form to become real.

After R0057 closes MOVE's own addressing-mode coverage, the EXPLICIT
SEQUENCING DECISION's own precondition is satisfied for the first time
in the milestone's history. R0058 should open Gate 0 for the FIRST
non-MOVE instruction family's own `<ea>` support — a genuinely new
phase of the CPU Architecture milestone, and likely the single largest
remaining body of work in it. Which non-MOVE mnemonic to start with
(ADD/SUB/CMP/AND/OR/EOR's own `<ea>`-as-source forms are natural
candidates, since their own Dn,Dn forms are already complete) is an
open question for R0058's own Gate 0 to decide fresh, not to be
defaulted.

Proceed through Gate 1-5 exactly as R0025-R0056 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0057 freezes, before opening R0058.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
