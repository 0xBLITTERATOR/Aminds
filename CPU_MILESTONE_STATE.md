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

**R0037** — not yet started. Gate 0 (Planning) about to begin.

Last frozen release: **R0036_CPU_Move_Predecrement_Write_Byte_Word**
(2026-08-12, commits `369427d` feature + `5101932` freeze).

## Host-Side / Target-Side Validation (as of last freeze, R0036)

- Host-Side: `cmake --build build --target verify` — ALL CHECKS
  PASSED across all twenty test executables + repository verification
  + static allocation check. 2576 total checks (730 in
  `test_cpu_move`, 1846 across the other nineteen suites).
- Target-Side (bare-metal Raspberry Pi 4): Not applicable to any
  Release so far (R0001-R0036) — hardware not yet available. Every
  Release's own `target/NOT_APPLICABLE.md` records this. Target
  validation resumes once the Pi 4 arrives and Raspberry Pi 4 Platform
  Bring-Up work begins (a distinct, not-yet-scheduled body of work,
  out of the CPU Architecture milestone's own scope).

## Active ADRs

- ADR-0001 — Implementation Language and Build System
- ADR-0002 — Reference Target Platform Change
- ADR-0003 — Machine Skeleton Decomposition
- ADR-0004 — Deferred Machine Bus
- ADR-0005 — CPU-Memory Interaction (CPU calls Memory directly, no Bus
  yet; still holds, re-verified every Release via empty
  `am_machine.c`/`am_machine.h` diff)
- ADR-0006 — CPU-Level Instruction Execution Primitive
  (`am_cpu_execute_instruction`, deliberately not wired into
  `am_machine_step`)
- ADR-0007 — Opcode Dispatch Table (one handler per exact opcode
  pattern, no shared/branching handlers deciding dispatch)

No new ADR has been required since R0006 (31 consecutive Releases,
R0006 through R0036, each reasoned fresh against Manifest Sec 7.5's
bar and found not to cross an existing boundary). This streak is
tracked, not assumed — every future Release re-evaluates the question
on its own facts. **R0037 is a strong candidate to break this streak**
if it opens Displacement addressing (a genuinely new "extension word
as address-computation input" mechanism) — see "Next Atomic Action"
below.

## Known Architectural Gaps Registry (deferred, tracked per Manifest
Sec 5.3 Scope Discipline)

Inherited, unchanged since their own origin Release, still open:

- **Odd-address (Address Error) checking** — no `pc`/operand-address
  alignment check anywhere in the CPU core. Deferred since R0003/R0004
  ("Known Architectural Gaps", re-affirmed after Francesco proposed
  adding it during R0004 planning and the proposal was declined: a
  generic rejection would conflate an Aminds-gap with the real
  MC68000 Address Error exception).
- **Interrupts, DMA, bus arbitration/contention, cycle-accurate
  timing** — out of scope for every Release so far; belongs to a
  future Machine Timing milestone (explicitly NOT to be started under
  this grant).
- **The historical Amiga Chip RAM / full memory map** — the CPU core
  uses an interim 1024-byte flat backing store
  (`AM_MEMORY_INTERIM_SIZE`, matching the real MC68000 exception
  vector table size, not the Amiga's own map). Belongs to a future
  Memory System milestone.
- **A Machine Bus abstraction** (ADR-0004) — CPU still calls Memory
  directly (ADR-0005); no arbitration layer exists yet, none needed
  while CPU remains Memory's only caller.
- **Raspberry Pi 4 bare-metal target work of any kind** — hardware not
  yet available; explicitly out of the CPU Architecture milestone's
  own scope regardless.

Addressing-mode / instruction-set gaps, current as of R0036:

- **The full read/write × byte/word/long matrix for plain Address
  Register Indirect, Postincrement, and Predecrement addressing is
  now COMPLETE** (twelve cells: 3 mechanisms × read/write × 2 size
  groups, R0025 through R0036). This is the first structural
  milestone reached within the CPU Architecture milestone's own
  addressing-mode work.
- **Displacement addressing — `(d16,An)`, MC68000 mode `101`** — not
  yet implemented. Natural next release (R0037): reads a 16-bit
  extension word as a signed displacement, adds it to An's own value
  (via `read_address_register`, A7-aware, reused unchanged), and uses
  the sum as the effective address. This is a genuinely NEW mechanism
  (no prior MOVE addressing mode has consumed an extension word as an
  address-computation input — BRA/Bcc/DBcc consume one as a
  *branch*-target input, a related but distinct role) and may warrant
  its own ADR; Gate 0 must reason this fresh, not assume "no new ADR"
  by default.
- **Indexed addressing — `(d8,An,Xn)`, MC68000 mode `110`** — not yet
  implemented; needs Displacement's own extension-word-decoding
  machinery plus a second register field (Xn, itself sized/signed by
  its own extension-word bits) - a further new mechanism once
  Displacement lands.
- **Absolute short/long addressing — mode `111`, register field `000`/
  `001`** — not yet implemented; simpler than Displacement/Indexed (no
  An involved at all, the extension word(s) directly ARE the address)
  but still a new mechanism (fixed-address effective-address
  computation).
- **PC-relative addressing — mode `111`, register field `010`/`011`**
  — not yet implemented; combines Displacement's own extension-word
  arithmetic with `pc` instead of `An` as the base.
- **Immediate addressing — mode `111`, register field `100`** — not
  yet implemented; the source operand IS the extension word(s)
  themselves, no Memory indirection at all.
- **MOVE.L/B/W (An),(An) and (An)+/-,(An)+/- (memory-to-memory
  addressing, any combination)** — explicitly excluded by every
  plain-indirect/postincrement/predecrement Release's own mask; proven
  by dedicated regression tests but not implemented.
- **MOVE.L/B/W Dn,An / An,Dn (Address Register Direct as the OTHER
  operand)** — MOVEA (Dn/An-source into An-direct) is implemented for
  all three sizes as part of the original Dn,Dn family (R0008/R0009);
  the reverse (An-direct as SOURCE into a Dn or another An) is not.
- **Every non-MOVE instruction family's own addressing-mode support**
  (ADD/SUB/CMP/AND/OR/EOR `<ea>,Dn` and `Dn,<ea>` forms beyond plain
  Dn,Dn; Scc/DBcc/Bcc's own `<ea>` forms where applicable) — MOVE is
  the only mnemonic with any memory-addressing-mode coverage so far.
  This is expected to be the single largest remaining body of work in
  the milestone.
- **JMP, JSR** — need a general effective-address mechanism beyond
  what MOVE's own addressing-mode work has built so far; not started.
- **MOVEM, MOVEP, LEA, PEA, and every other addressing-mode-consuming
  instruction not explicitly named above** — not started.

Byte-size A7 alignment exception, resolved so far:

- `postincrement_byte_amount(reg)` (R0031, reused R0032) — correctly
  returns 2 for `reg==7`, 1 otherwise, proven correct on BOTH read and
  write-back sides for POSTINCREMENT.
- `predecrement_byte_amount(reg)` (R0035, reused R0036) — correctly
  returns 2 for `reg==7`, 1 otherwise, proven correct on BOTH read and
  write-back sides for PREDECREMENT. R0036 confirmed this reuse is
  correct (same mechanism, opposite call-site direction), in contrast
  to the deliberate non-reuse across POSTINCREMENT and PREDECREMENT
  established in R0033/R0035.

## Precedent Library (established patterns to reuse, not re-derive)

- `read_address_register(cpu, reg)` / `write_address_register(cpu,
  reg, value)` (R0025/R0029) — A7-aware address-register read/write,
  proven across all three addressing-mode mechanisms (plain indirect,
  postincrement, predecrement) and both directions of each, without
  modification. Expected to be reused again for Displacement (R0037),
  since `(d16,An)` still reads An's own value via this same helper
  before adding the displacement.
- `postincrement_byte_amount(reg)` / `predecrement_byte_amount(reg)`
  (R0031/R0035) — deliberately SEPARATE, same-shaped, same-magnitude
  helpers for the two opposite auto-modifying mechanisms' own A7
  exceptions, each REUSED UNCHANGED across its own mechanism's read
  and write sides (R0032, R0036). Any FUTURE auto-modifying addressing
  mode with its own A7 (or other register-specific) exception should
  get its own fresh, distinctly-named helper following this same
  shape, not attempt to generalize a single parameterized function
  across mechanisms - but SHOULD reuse that one fresh helper across
  its own mechanism's read and write directions once introduced.
  Displacement addressing has no auto-modifying side effect at all
  (An is read, never written), so this precedent may not even apply to
  R0037 - confirm fresh rather than assume.
- Two-sided partial-width write idiom (R0009, reused throughout) —
  narrow-width writes preserve the destination's stale upper bits;
  narrow-width reads use "widen-for-flags-only" for N/Z.
- Handler-initiated Memory write discipline (R0022, reused throughout)
  — compute address/value into locals, attempt the access, commit to
  `cpu`/`memory` only on success; local `const`-discard idiom for the
  shared handler typedef.
- "One dispatch-table row per exact opcode pattern" (ADR-0007) — never
  a shared/branching handler deciding dispatch at runtime.
- MASK-derivation discipline (R0023's own critical lesson): for any
  "N separate rows, one per enumerated variant" family, MASK must fix
  the COMPLETE variant-selector field and wildcard ONLY the field(s)
  varying within one row's own instances — always re-derive from the
  actual bit-layout table, never pattern-match a prior instruction's
  mask shape.
- Ground-truth citation discipline (R0027's own finding): a Musashi
  opcode-table row's own label does not by itself reveal which operand
  is source vs destination — decode the bit pattern and cross-check
  the resulting MATCH value against an independently-known-correct
  anchor before citing it.
- Order-of-operations proof idiom (R0029/R0033): when an addressing
  mode's own defining fact is WHEN a side effect happens relative to
  the Memory access, prove it with a single test using DISTINCT poison
  values at the two candidate addresses.
- Non-collision-against-siblings idiom (R0026/R0028/R0029/R0030/R0033/
  R0034/R0035/R0036): whenever a new addressing-mode row is added
  alongside N already-real sibling rows for the same
  destination-mode/mnemonic pairing, test that EVERY existing
  sibling's own real opcode still decodes to its own real effect. Now
  routinely a TWO-sibling check (plain indirect + postincrement, or
  plain indirect + postincrement, for predecrement's own rows) - will
  grow to three, four, etc. as more addressing modes accumulate for
  MOVE. R0037 (Displacement) will be the first Release needing a
  THREE-sibling check (plain indirect + postincrement + predecrement).
- Naming-clarity-over-value-reuse precedent (R0033, honored in
  R0035/R0036): do not reuse a helper across two DIFFERENT mechanisms
  just because their computed VALUES happen to coincide - reuse is
  justified by matching SEMANTIC ROLE, not numeric coincidence. DO
  reuse a helper across the read/write sides of the SAME mechanism
  (confirmed correct direction of this same precedent, R0031→R0032 and
  R0035→R0036). Verify mechanically (grep for cross-calls) during Gate
  4, not just by inspection.
- Two-commit freeze pattern: `feat(machine): RXXXX ...` (Status:
  PLANNED) then `docs(release): freeze RXXXX ...` (Status: FROZEN,
  real host validation report filled in). `compile_commands.json`
  regenerated after every freeze (gitignored, not committed).
- "First vs. mirror" pattern (R0030/R0032/R0034's own docs): the FIRST
  instruction in a new addressing-mode mechanism introduces new
  correctness-critical machinery; the instruction completing that
  mechanism's own minimal read/write pair typically does not. R0036
  confirmed this a fourth time. Displacement (R0037) will be a "first"
  Release by this classification - expect genuinely new machinery,
  not a pure combination.

## Next Atomic Action

Open Gate 0 for **R0037**: research and plan `(d16,An)` Displacement
addressing, MC68000 mode `101` — starting with `MOVE.L (d16,An),Dn`
(read direction, long size, the same "establish the mechanism at `.L`
first" shape R0025/R0029/R0033 each already used for their own first
instruction in a new mechanism).

Key research questions Gate 0 must resolve, not assume:
1. **Encoding**: the opcode word's own An field (mode `101`) is
   followed by a SEPARATE 16-bit extension word holding a *signed*
   displacement (-32768..+32767). Confirm the exact bit layout against
   the Motorola PRM and cross-check the resulting MATCH value against
   Musashi's own explicitly-or-generally-named rows for this mode,
   per the ground-truth citation discipline (R0027).
2. **PC advancement**: unlike every prior addressing mode so far
   (opcode word only, `pc += 2`), this instruction must consume a
   SECOND word (the displacement), so `pc += 4` - the same shape
   Bcc/DBcc already use for their own extension word, but for a
   different purpose (address computation, not branch target).
3. **Sign-extension of the displacement**: the 16-bit extension word
   must be sign-extended to 32 bits before being added to An's own
   32-bit value - a new arithmetic fact not yet exercised by any
   addressing-mode handler (postincrement/predecrement's own deltas
   are small fixed unsigned constants, not a data-dependent signed
   16-bit field).
4. **A7 involvement**: unlike postincrement/predecrement, Displacement
   has NO auto-modifying side effect - An is only READ, never
   overwritten. Confirm whether `read_address_register`'s own existing
   A7-aliasing behavior (usp/ssp) is the ONLY A7-specific fact that
   applies here (expected: yes, no new A7 exception, since nothing is
   written back).
5. **New ADR needed?** Reason fresh against Manifest Sec 7.5. The
   extension-word-as-address-computation-input mechanism is genuinely
   new (distinct from Bcc/DBcc's own extension-word-as-branch-target
   role), but may still not cross an ADR-relevant boundary (ADR-0005
   CPU-Memory interaction and ADR-0007 dispatch table both plausibly
   remain unaffected) - do not assume the answer either way before
   actually reasoning it through in the Release's own `docs/README.md`.

Proceed through Gate 1-5 exactly as R0025-R0036 each did, including a
THREE-sibling non-collision test (against R0027's plain indirect,
R0031's postincrement, and R0033's predecrement `.L` read rows) once
`.L` is proven, before considering the mechanism established enough to
extend to byte/word and to the write direction in later Releases.
Update this file's "Active Release" and "Known Architectural Gaps
Registry" sections immediately after R0037 freezes, before opening
R0038. Continue this loop without stopping to report until the entire
CPU Architecture milestone is complete.
