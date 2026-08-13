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

**R0056** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0055_CPU_Move_PC_Relative_Indexed**
(2026-08-13, commits `e9eaa1a` feature + `d3dd4fc` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0055)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3821 total checks (1975 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0055) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (50 consecutive Releases,
R0006 through R0055).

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

Addressing-mode / instruction-set gaps, current as of R0055:

- **PC-relative Indexed addressing — mode 111, register field 011 —
  ESTABLISHED at R0055 (`.L` size, read only)**: `MOVE.L
  (d8,PC,Xn),Dn` implemented, combining R0041's own brief-extension-
  word decode/three-term sum with R0053's own `cpu->pc + 2` base for
  the first time. Confirmed via Musashi's own opcode table to have NO
  write direction on real MC68000 hardware (checked fresh, not assumed
  to transfer from R0053's own `pcdi` finding) — the project's SECOND
  structurally read-only mechanism. Byte/word read wave (`MOVE.B/W
  (d8,PC,Xn),Dn`) not yet implemented — the natural next candidate to
  close this mechanism's own entire coverage, since there is no write
  direction to wait for.
- **MOVE's own addressing-mode coverage, current tally**: NINE
  mechanisms now established (plain indirect, postincrement,
  predecrement, displacement, indexed, absolute short, absolute long,
  PC-relative displacement — all EIGHT fully complete — plus
  PC-relative indexed, established but not yet byte/word-complete).
  Remaining: PC-relative indexed's own byte/word read wave; Immediate
  addressing (mode 111/100) — the tenth and FINAL MOVE addressing-mode
  sub-form.
- **EXPLICIT SEQUENCING DECISION (reaffirmed at every release's own
  freeze since R0044, most recently R0055)**: continue completing
  MOVE's own remaining addressing modes (PC-relative indexed byte/
  word, immediate) BEFORE starting any non-MOVE instruction family's
  own `<ea>` support. Rationale unchanged: (1) MOVE's own remaining
  addressing-mode surface is now down to exactly ONE-AND-A-HALF
  sub-forms (PCIX's own byte/word wave, plus immediate in full); (2)
  completing MOVE's own addressing-mode coverage FIRST means every
  subsequent non-MOVE instruction family's own `<ea>` support work can
  reuse ALREADY-PROVEN address-computation logic for every mode; (3)
  MOVE is this project's own most heavily-tested instruction (1975
  checks in `test_cpu_move.c` alone) precisely because every
  addressing mode's own correctness has been established here first.
  With only two Releases' worth of work left (R0056, R0057), this
  sequencing decision is now essentially guaranteed to complete before
  any reconsideration would matter.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves
  - no Memory-address computation at all, and no SEPARATE
  effective-address read either (unlike every other addressing mode so
  far, which always has TWO Memory operations at minimum for its own
  first Release). Likely the simplest addressing-mode Release in the
  entire project once reached. Also READ-ONLY by construction (an
  immediate value can never be a destination) — expected to be the
  project's THIRD structurally read-only mechanism, for a genuinely
  different reason than the two PC-relative mechanisms (there is no
  effective address to compute at all, vs. "real hardware forbids this
  addressing mode as a destination"). Once this and PC-relative
  Indexed's own byte/word wave both land, MOVE's own addressing-mode
  coverage will be 100% COMPLETE, and the milestone's own EXPLICIT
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
  milestone once it begins — now imminent, with only TWO more
  Releases (R0056, R0057) expected before this phase can open.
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
- PC-relative Indexed (R0055) confirmed to be a MIXED case, exactly as
  predicted: the BASE is NOT APPLICABLE (same reason as R0053), but
  the INDEX register (reused from R0041) CAN be A7 — confirmed fresh
  via dedicated tests in both privilege modes, transferring unchanged
  from R0041's own finding since the index-decode logic itself is
  unaffected by what the base is. The byte/word wave (R0056, when it
  lands) is expected to confirm this same mixed case at narrower
  widths, not requiring re-derivation of the mixed-case REASONING
  itself, only re-confirmation that it still applies.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and at a genuinely new call-site role at
  R0055 (INDEX register for a mechanism whose BASE is the program
  counter, not any register at all). NOT applicable to Absolute
  addressing or Immediate addressing (no register at all, in either
  role).
- `am_memory_read32`'s own big-endian byte order — reused across
  Absolute Long's four Releases and R0055's own `.L` PCIX read.
- The extension-word-read-at-pc-plus-2 primitive, the `int64_t`-widen-
  then-truncate signed-arithmetic idiom, and R0041's own three-term
  sum — all confirmed (R0055) to compose cleanly together for the
  FIRST time: a program-counter base (R0053) PLUS a real register
  index (R0041) in the SAME three-term sum. This is now a proven,
  reusable composition pattern, not just two separate ones.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) — not
  yet exercised for PCIX (R0055 was `.L` size only); expected to be
  needed for R0056's own byte/word wave, reapplying the same idiom
  R0054 already confirmed for PC-relative Displacement's own byte/word
  wave.
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds,
  now all confirmed stable across mode-111 sub-forms at every size and
  sub-form tried, including R0055's own FIXED-low-3-bits substitution
  (`010` -> `011`), the same kind R0053 already used relative to
  R0049.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline — R0055 extended this to a
  SEMANTIC/ARITHMETIC question answered by TWO separate Musashi C
  functions (`m68ki_get_ea_pcix` calling `m68ki_get_ea_ix`), not just
  one, since the question ("does the base transfer when an index is
  also present") could not be answered by re-reading R0053's own
  single-function citation alone.
- Directed-failure contrast test idiom (R0041) — reused unchanged at
  R0055 for BOTH the sign-extension variant (8-bit displacement) AND
  the index-size directed-contrast variant (Dn-index vs An-index, W vs
  L size) — the SAME combination R0053's own Gate 0 anticipated R0055
  would need.
- Non-collision-against-siblings idiom — R0055 completed the project's
  first NINE-sibling non-collision proof (against R0025/R0029/R0033/
  R0037/R0041/R0045/R0049/R0053's own eight already-real sibling
  rows). R0056 (PCIX byte/word, when it lands) will need to check
  against the byte/word-READ sibling set instead (a DIFFERENT,
  smaller-membered set than the `.L`-read set, per the standing
  "sibling sets are per-size, not universal" discipline).
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction — PC-relative Indexed (R0055)
  confirmed to ALSO have no write direction, for the identical
  hardware-construction reason as PC-relative Displacement — the
  SECOND mechanism in the project's history to permanently break the
  "read Release eventually gets a write mirror" pattern.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043/R0047/R0051/R0054, and again at R0055 for
  BOTH the base-value question and the A7-as-index question
  specifically) — to be reapplied at R0056 for the "does this byte-
  sized wave introduce new machinery" question, per the now-standard
  pattern.
- Test-authoring self-check, FIVE distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing; (4, R0053, successfully applied
  proactively at R0054) for PC-relative addressing specifically, a
  ZERO displacement/index makes the effective-address read OVERLAP the
  extension-word read — use a genuinely non-zero value from the start;
  (5, R0055, newly caught) when a repeated-N-times test needs a large,
  data-dependent per-iteration offset, check which field can actually
  HOLD the needed range before choosing where to carry it — an 8-bit
  signed displacement field (range -128..127) cannot carry an offset a
  16-bit displacement field could, so the varying term must go in a
  full-width register (the index) instead when the field chosen for a
  structurally-similar-looking prior mechanism's own test cannot reach
  far enough.

## Next Atomic Action

Open Gate 0 for **R0056**: research and plan `MOVE.B/W
(d8,PC,Xn),Dn` — PC-relative Indexed's own byte/word read wave,
completing this mechanism's own entire coverage since there is no
write direction to wait for (mirrors R0025->R0027/R0045->R0047/
R0049->R0051/R0053->R0054's own analogous patterns).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: reuse R0055's own `0xF1FF` MASK shape (expected to
   apply unchanged, per the size-marker substitution kind already
   confirmed five times), substituting the size field's own top
   nibble into R0055's own `0x203B` MATCH (`0x103B` byte, `0x303B`
   word) — cross-check against Musashi's own general "move 8/16 d ."
   catch-all rows (legend confirms lowercase `x`, PC-relative index,
   as a legal source letter at both narrower sizes, mirroring R0054's
   own `d`-letter confirmation).
2. **Re-confirm, don't assume, "no new mechanism" for this specific
   byte-sized wave**: check the actual facts (am_memory_read8/read16
   already exist; the mixed A7-aliasing case established at R0055
   should transfer, but confirm fresh) rather than pattern-matching
   R0054's own conclusion, reached for a DIFFERENT mechanism
   (PC-relative Displacement, no index register at all).
3. **Non-collision**: check against the byte/word-READ sibling set
   (R0027/R0031/R0035/R0039/R0043/R0047/R0051/R0054 — EIGHT siblings,
   since PC-relative Displacement's own byte/word rows are now real
   too), a DIFFERENT and larger set than R0055's own `.L`-read set.
4. **Write direction**: re-confirm (via Musashi's own opcode table,
   checking the byte/16-bit-sized destination rows too, not just the
   `.L` ones already checked at R0055) that no write-direction form
   exists at these narrower sizes either — expected to hold, per
   R0054's own analogous re-confirmation for PC-relative Displacement,
   but check fresh per this project's own standing discipline.
5. **Test-authoring**: apply BOTH the zero-overlap self-check (lesson
   4) AND the field-range self-check for the repeated-N-times test
   (lesson 5, discovered at R0055) proactively from the start.

After R0056, the LAST remaining MOVE addressing-mode sub-form will be
Immediate addressing (mode 111/100) — likely R0057, the simplest
addressing-mode Release in the project (no effective-address
computation at all). Completing it will close MOVE's own entire
addressing-mode coverage and satisfy the EXPLICIT SEQUENCING
DECISION's own precondition, opening the next phase of the milestone:
the first non-MOVE instruction family's own `<ea>` support.

Proceed through Gate 1-5 exactly as R0025-R0055 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0056 freezes, before opening R0057.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
