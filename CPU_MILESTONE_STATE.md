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

**R0054** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0053_CPU_Move_PC_Relative_Displacement**
(2026-08-13, commits `830c225` feature + `f623724` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0053)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 3682 total checks (1836 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0053) — hardware not yet available.

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (still holds)
- ADR-0006 — CPU-Level Instruction Execution Primitive
- ADR-0007 — Opcode Dispatch Table

No new ADR has been required since R0006 (48 consecutive Releases,
R0006 through R0053).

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

Addressing-mode / instruction-set gaps, current as of R0053:

- **PC-relative Displacement addressing — mode 111, register field
  010 — now ESTABLISHED, and PERMANENTLY READ-ONLY**: `MOVE.L
  (d16,PC),Dn` implemented (R0053). This is the project's EIGHTH
  addressing-mode mechanism, and the FIRST confirmed to have no write
  direction at all, by real MC68000 hardware construction (verified
  via Musashi's own opcode table - no `move ... pcdi d`-shaped
  destination row exists anywhere). The key new fact established: the
  PC-relative base is `cpu->pc + 2` (the extension word's own
  address), verified against Musashi's own `m68ki_get_ea_pcdi`. The
  MOVE instruction's own addressing-mode coverage is now: Dn direct,
  An direct (MOVEA forward-only), plain indirect, postincrement,
  predecrement, displacement, indexed, absolute short, absolute long
  (all fully complete), PC-relative displacement (`.L`/read only, and
  permanently so). Remaining for MOVE: PC-relative Displacement's own
  byte/word waves (read-only, since there's no write direction to
  wait for); PC-relative indexed (mode 111/011); immediate (mode
  111/100) — the final TWO mode-111 sub-forms plus PC-relative
  Displacement's own remaining widths.

- **EXPLICIT SEQUENCING DECISION (reaffirmed at R0045-R0053's own
  freezes, per the open question flagged at R0043's own freeze)**:
  continue completing MOVE's own remaining addressing modes
  (PC-relative displacement byte/word, PC-relative indexed, immediate)
  BEFORE starting any non-MOVE instruction family's own `<ea>`
  support. Rationale unchanged: (1) MOVE's own remaining addressing-
  mode surface is now genuinely small; (2) completing MOVE's own
  addressing-mode coverage FIRST means every subsequent non-MOVE
  instruction family's own `<ea>` support work can reuse ALREADY-
  PROVEN address-computation logic for every mode; (3) MOVE is this
  project's own most heavily-tested instruction (1836 checks in
  `test_cpu_move.c` alone) precisely because every addressing mode's
  own correctness has been established here first. Working default,
  revisitable, not a permanent commitment.

- **PC-relative Displacement — byte/word waves (`MOVE.B/W
  (d16,PC),Dn`)** — not yet implemented. Natural next release
  (R0054): `MOVE.B/W (d16,PC),Dn`, mirroring R0025->R0027's own
  pattern (and R0045->R0047's/R0049->R0051's own analogous patterns
  for Absolute Short/Long). Since this mechanism has no write
  direction, there is no analogous "byte/word WRITE wave" to plan for
  afterward - once R0054 lands, PC-relative Displacement's own
  addressing-mode coverage will be COMPLETE (all three read sizes, no
  write side ever). Expect this to reuse R0053's own `pc+2`-relative
  address computation combined with `am_memory_read8`/`read16`
  (already existing) and R0009's own two-sided partial-width write
  idiom - but RE-CONFIRM rather than assume "no new mechanism,"
  checked fresh for this specific mechanism. Also re-verify sign-
  extension at narrower widths via the directed-failure idiom, rather
  than assuming R0053's own `.L`-size finding transfers unchanged.
- **PC-relative Indexed addressing — mode 111, register field 011
  (`(d8,PC,Xn)`)** — not yet implemented; reuses R0041's own Indexed
  arithmetic (brief-extension-word decode, three-term sum) with
  `pc+2` substituted for `An` as the base (R0053's own now-verified
  base value). Also permanently READ-ONLY, same reasoning as
  `(d16,PC)` - confirm fresh via Musashi's own table rather than
  assume it transfers from R0053's own finding without checking.
- **Immediate addressing — mode 111, register field 100** — not yet
  implemented; the source operand IS the extension word(s) themselves
  - no Memory-address computation, no `read_address_register` call at
  all, and no SEPARATE effective-address read either (unlike every
  other addressing mode so far, which always has TWO Memory
  operations at minimum for its own first Release). Likely the
  simplest addressing-mode Release in the entire project once reached.
  Also READ-ONLY by construction (an immediate value can never be a
  destination).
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
  milestone once it begins — now visibly very close, with only
  PC-relative Indexed and Immediate remaining as genuinely new
  mechanisms after R0054's own byte/word wave lands.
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
  direction — A7 aliasing is NOT APPLICABLE to either mechanism,
  confirmed by construction across their own complete matrices.
- PC-relative Displacement (R0053) confirmed NOT APPLICABLE too, for a
  THIRD distinct reason: the base is the program counter itself, not
  any data or address register at all - a genuinely different
  "not applicable" category from Absolute Short's/Long's own "no
  register of any kind" reasoning.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` — reused UNCHANGED across FIVE
  addressing-mode mechanisms and THREE distinct call-site roles. NOT
  applicable to Absolute addressing, Immediate addressing, or
  PC-relative addressing (none of the three have an An operand).
- `am_memory_read32`'s own big-endian byte order — reused across all
  four of Absolute Long's own Releases (R0049-R0052).
- The extension-word-read-at-pc-plus-2 primitive and the `int64_t`-
  widen-then-truncate signed-arithmetic idiom — confirmed (R0053) to
  generalize cleanly to a PROGRAM-COUNTER base, not just An registers
  - the same idiom, unchanged, with `cpu->pc + 2` substituted for
  `read_address_register(cpu, reg_an)`.
- **NEW (R0053): `cpu->pc` as an arithmetic base, not just a Memory-
  access location.** Every prior handler already READ `cpu->pc` (to
  locate its own extension word); R0053 is the first to also use that
  same value in an ADDITION for effective-address computation. Worth
  remembering for PC-relative Indexed (R0054+): the same `cpu->pc + 2`
  base value applies there too, already verified, reuse don't re-
  derive - but still re-verify the INDEXED mechanism's own additional
  facts (index decode, three-term sum) fresh.
- Two-sided partial-width write/narrowing idiom (R0009/R0028) -
  expected to be needed again for PC-relative Displacement's own
  byte/word wave (R0054).
- MATCH/MASK-derivation discipline: THREE DISTINCT substitution kinds.
  R0053 confirmed the "(c) FIXED low-bit sub-mode selector, read
  variant" kind generalizes to a THIRD mode-111 sub-form (register=010
  for PC-relative Displacement) using the EXACT SAME `0xF1FF` MASK
  shape R0045/R0049 established - only the MATCH's own low 3 bits
  differ each time. R0054 is expected to confirm the SIZE-MARKER
  substitution kind applies here too (top-nibble-only, `0xF1FF`
  unchanged) - the same pattern R0047/R0051 already established for
  Absolute Short/Long's own byte/word waves.
- "One dispatch-table row per exact opcode pattern" (ADR-0007).
- Ground-truth citation discipline - cross-check against TWO
  independent sources for any genuinely novel bit-field layout. R0053
  used Musashi's own C DECODE LOGIC (`m68ki_get_ea_pcdi`), not just
  its opcode TABLE, to resolve a genuinely novel semantic question
  ("which pc value") that the opcode table alone couldn't answer -
  worth remembering as a category of question (arithmetic/semantic
  behavior, not just bit-layout) that needs the C source, not the
  table.
- Directed-failure contrast test idiom (R0041) - re-applicable to
  PC-relative Displacement's own byte/word wave (R0054), reusing
  R0037's own sign-extension test shape at narrower widths.
- Non-collision-against-siblings idiom - R0053 completed the project's
  first EIGHT-sibling non-collision proof (the five `.L`-read
  mode-010-through-110 siblings, PLUS Absolute Short's AND Absolute
  Long's own now-real mode-111 rows). R0054 (byte/word wave) will need
  the analogous EIGHT-sibling proof against the byte/word-READ sibling
  set instead (R0027/R0031/R0035/R0039/R0043, plus Absolute Short's
  AND Absolute Long's own real byte/word rows, R0047/R0051).
- "Reuse findings, but re-verify before trusting."
- Direction-vs-mechanism distinction - new machinery tracks the
  MECHANISM, never the DIRECTION alone. CONFIRMED BROKEN, exactly as
  predicted, for PC-relative addressing: this mechanism has NO write
  direction at all, by real hardware construction - the first genuine
  exception to the "read Release eventually gets a write mirror"
  pattern in this project's own history. R0054 (byte/word wave)
  continues the READ side only, with no write-direction counterpart
  ever expected.
- "Re-confirm, don't assume, per-mechanism" discipline (R0039's own
  lesson, reapplied R0043/R0047/R0051) - to be reapplied at R0054 for
  PC-relative Displacement's own first byte-sized Release.
- Test-authoring self-check, now FOUR distinct lessons on record: (1,
  R0037) confirm test addresses stay within `AM_MEMORY_INTERIM_SIZE`
  (1024 bytes); (2, R0046) use DISTINCT registers for an index role
  and a source/data role in the same test; (3, R0047) when asserting a
  poisoned register's own stale upper bits after a narrow write,
  compute the expected masked value directly from the actual poison
  pattern rather than guessing; (4, R0053, newly caught) for
  PC-relative addressing specifically, a ZERO displacement makes the
  effective-address read OVERLAP the extension-word read (both start
  at `pc+2`) - either choose a target value whose own top 16 bits
  already match the intended displacement, or use a genuinely
  non-zero displacement so the two reads land at distinct addresses;
  and for repeated-N-times tests, the displacement must be recomputed
  PER ITERATION (not held fixed) to keep hitting the same shared
  target address, since `pc` itself changes each iteration for a
  PC-relative computation - unlike every prior addressing mode's own
  repeated-N-times test, which could reuse a single fixed displacement
  across all N iterations.

## Next Atomic Action

Open Gate 0 for **R0054**: research and plan `MOVE.B/W (d16,PC),Dn` —
PC-relative Displacement's own byte/word read wave, mirroring
R0025->R0027's own pattern (and R0045->R0047's/R0049->R0051's own
analogous patterns for Absolute Short/Long). Since this mechanism has
no write direction, completing this Release closes PC-relative
Displacement's own ENTIRE addressing-mode coverage (all three sizes,
read only, permanently).

Key research questions Gate 0 must resolve, not assume:

1. **Encoding**: apply the established size-marker top-nibble
   substitution to R0053's own `0x203A` MATCH (long) to get the byte/
   word forms - re-derive and cross-check against Musashi's own raw
   table rather than assume the substitution is purely mechanical.
2. **New mechanism or not?** Re-confirm the facts for PC-relative
   Displacement specifically (am_memory_read8/read16 already exist;
   no A7 exception since the base is the program counter, not any
   register) rather than assuming R0047's/R0051's own "no new
   mechanism" conclusions (each reached for a DIFFERENT mechanism)
   transfer automatically.
3. **Sign-extension at narrower widths**: re-verify via the
   directed-failure idiom that the 16-bit displacement is still
   sign-extended correctly when the FETCHED VALUE's own width is byte
   or word - the displacement's own width never changes, only the
   value read from the resulting address does.
4. **PC advancement**: `pc += 4`, same shape as R0053 (the
   displacement is always one 16-bit extension word regardless of the
   fetched value's own width).
5. **New ADR needed?** Reason fresh, as always.
6. **Non-collision**: check against the byte/word-READ sibling set
   (R0027/R0031/R0035/R0039/R0043), PLUS Absolute Short's AND Absolute
   Long's own real byte/word-read rows (R0047/R0051) - an EIGHT-
   sibling proof, the byte/word-read analog of R0053's own `.L`-read
   eight-sibling proof.
7. **Test-authoring**: apply the zero-displacement-overlap self-check
   (R0053's own newly-caught lesson) from the start this time, rather
   than discovering it via failing tests again.

Proceed through Gate 1-5 exactly as R0025-R0053 each did. Update this
file's "Active Release" and "Known Architectural Gaps Registry"
sections immediately after R0054 freezes, before opening R0055.
Continue this loop without stopping to report until the entire CPU
Architecture milestone is complete.
