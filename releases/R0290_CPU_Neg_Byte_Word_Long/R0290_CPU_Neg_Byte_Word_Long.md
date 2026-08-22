# Release R0290
## CPU Arithmetic: NEG.B/.W/.L, Dn AND all seven data-alterable memory forms

**Release ID:** R0290
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0290 implements `NEG.B/.W/.L` across Dn and all seven data-alterable
`<ea>` memory forms — the next standing candidate off
`CPU_MILESTONE_STATE.md`'s own list after R0289's LINK/UNLK closed the
Program Control family. NEG occupies the genuinely untouched
`0100 010 0` row of the same single-operand top-nibble family CLR
(`0100 001 0`) and NOT (`0100 011 0`) already fully occupy — NEGX
(`0100 000 0`) remains the only sibling in this four-slot family still
unimplemented. Batched as ALL 24 forms in one Release, following
R0264's own precedent of bundling CLR's/NOT's entire memory-form wave
at once, per the CPU Release Optimization Protocol's own "batch
aggressively when a pattern is proven" clause. This is the fifty-first
Release executed under the Protocol.

---

# 2. Architectural Rationale

**Encoding derived by direct cross-check, not fresh derivation**:
NEG's own base (`0x4400`) was obtained by inspecting CLR's
(`0x4200`)/NOT's (`0x4600`) own already-frozen constants directly —
same `+0x40`-per-size-step and `+0x10`-per-addressing-mode ladder
R0006/R0104/R0264 already established for this exact family shape.

**No adjacency hazard, confirmed by direct inspection of a specific
already-implemented neighbor**: NEG's own size field only ever encodes
`00`/`01`/`10` (byte/word/long); the fourth value, `11`, in this exact
opcode row (`0x44C0`-`0x44FF`) already belongs to `MOVE <ea>,CCR`
(R0284) — confirmed by reading that block's own doc comment directly,
not merely asserted. A regression test encodes this cross-check
permanently (`test_neg_l_does_not_misdecode_size_variants_or_move_ccr`).

**Genuinely new CCR territory for this single-operand family**: CLR
forces a fixed result; NOT/SWAP/EXT leave V/C unconditionally
cleared/unaffected. NEG is architecturally a subtraction from a fixed
zero minuend, so it reuses SUB's own already-proven borrow/overflow
formula verbatim (`handle_sub_b_dn_dn`/`handle_sub_l_dn_dn`, R0011/
R0014) with the minuend fixed at 0: `is_borrow = (operand != 0)`,
`is_overflow = (operand & result & sign_bit) != 0` (true only when
negating the width's own most-negative value, since that value's
negation cannot be represented), and `X` set identically to `C` (`X:
Set to the value of C`, per the Motorola manual). This is the first
time this exact "clean memory-form write, real borrow/overflow, X
mirrors C" combination has been needed since SUB's own Dn,Dn forms —
unlike CMPM.B/W/L (R0287), which reused CMP's flag formula but never
wrote back a result, NEG both reuses SUB's flag formula AND performs a
genuine read-modify-write, memory-form included.

**Memory forms reuse R0264's own CLR/NOT clean-write template
verbatim**: genuine read, compute, genuine write — fallible at either
step, `cpu` left completely untouched on failure, identical ordering
discipline to every prior memory-destination handler in this
codebase.

---

# 3. Engineering Goal

Add twenty-four new opcode rows (`NEG.B`/`.W`/`.L` × Dn + seven
data-alterable memory forms) computing a genuine two's-complement
negation with SUB-derived borrow/overflow/X flags.

---

# 4. Scope

### Included

- 24 new opcode constant pairs (`AM_CPU_OPCODE_NEG_B_MASK`/`MATCH`
  through `AM_CPU_OPCODE_NEG_L_AL_MASK`/`MATCH`)
- 24 new private handlers (`handle_neg_b`/`_w`/`_l` for Dn, plus
  `_ai`/`_pi`/`_pd`/`_di`/`_ix`/`_aw`/`_al` at each of the three sizes)
- 24 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_neg.c` (60 checks)

### Excluded

- `NEGX` — the fourth, still-unimplemented sibling in this same
  top-nibble family; genuinely different (consumes the incoming X
  flag, first "extend" instruction in this codebase), deliberately
  scoped to its own future Release rather than bundled here
- Address Error, Interrupts/autovectoring — ADR-0009's own two
  remaining named candidates, unaffected by this Release
- Odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0006/R0104 (CLR/NOT Dn byte/word) and R0264 (CLR/NOT memory forms) —
the exact 24-slot family template (opcode ladder, clean-write memory
handler shape) reused verbatim. R0011/R0014 (SUB.L/SUB.B/W Dn,Dn) —
the borrow/overflow/X-mirrors-C flag formula reused verbatim with the
minuend fixed at 0. R0284 (MOVE `<ea>`,CCR) — confirms the size=`11`
slot in this same opcode row is already claimed, ruling out an
adjacency hazard by direct inspection rather than fresh derivation.

---

# 6. Inputs

- `CPU_MILESTONE_STATE.md`'s own standing candidate list (NEG/NEGX
  named explicitly, NEG scoped alone this Release)
- Direct cross-check against CLR's/NOT's own already-frozen opcode
  constants and R0264's own memory-form handler bodies
- Direct cross-check against SUB's own already-proven flag formula
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `NEG.B/.W/.L` correctly decoded and wired across Dn and all seven
  data-alterable memory forms
- `tests/machine/test_cpu_neg.c` — 60 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 24 opcode constant pairs, inserted after the
                     CLR/NOT memory-form block, before EXT.W/EXT.L)

src/machine/
    am_cpu.c        (add 24 handlers adjacent to NOT's own memory-form
                     handlers, 24 table rows, entry-count comment bump
                     991 -> 1015)

tests/machine/
    test_cpu_neg.c    (NEW FILE, 60 checks)

CMakeLists.txt   (new test_cpu_neg executable + verify target wiring;
                  COMMENT/echo wording updated)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0290 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0290 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 60 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- dedicated tests confirm the four (is_borrow, is_overflow) boundary
  combinations NEG can ever produce (zero, one, the width's own
  most-negative value, an ordinary mid-range value) at Dn width for
  all three sizes;
- a dedicated test confirms X mirrors C at every boundary above;
- a dedicated test confirms the upper, untouched bits of a Dn
  register are preserved unchanged at byte/word width;
- a dedicated test confirms the size=`11` slot in this opcode row
  (already claimed by `MOVE <ea>,CCR`) does not collide with NEG.L;
- dedicated tests confirm all seven memory addressing forms for
  `.L`, plus basic coverage for `.B`/`.W` (An)-indirect, mirroring
  R0264's own economy for the smaller memory-form sizes;
- a dedicated test confirms a fallible destination read leaves `cpu`
  and `memory` completely unchanged, with the write never attempted.

### Note: fifty-first consecutive Release, encoding and flag formula both derived by direct cross-check

Both the opcode encoding (against CLR/NOT) and the CCR formula
(against SUB) were obtained by direct inspection of already-frozen
code in this codebase, not fresh derivation from the Motorola manual
alone — consistent with this milestone's own standing cross-check
discipline. All 60 checks in the resulting test file passed on the
first run.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_neg`'s own 60 checks, all
passing. Given `cpu->d[3] = 0x00000064` (100): executing `NEG.L D3`
leaves `cpu->d[3] = 0xFFFFFF9C` (-100), with `V=0`, `C=1`, `X=1`,
`N=1`, `Z=0`. Given `cpu->d[3] = 0x80000000`: executing `NEG.L D3`
leaves `cpu->d[3] = 0x80000000` unchanged in value, but with `V=1`
(overflow — this value's own negation cannot be represented).

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_neg` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (direct cross-check against CLR's/NOT's
  own already-frozen opcode constants and memory-form handler
  templates, and against SUB's own already-proven flag formula; no
  background research agent required, since every element reuses an
  already-verified sibling in this codebase)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — all 60
  checks passed on the first test run; full `verify` target confirmed
  zero regressions across every other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

NEGX. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. ADR-0009's own Future
Implications section names two remaining candidates for extending
`am_cpu_raise_exception` itself: Address Error (vector 3 — a
materially larger Release touching every fallible Memory-access
handler) and Interrupts/autovectoring (blocked until the Machine
Timing milestone). Other standing candidates: `NEGX` (the natural
sibling this Release deliberately deferred — first "extend"
instruction, consumes the incoming X flag), MULU/MULS/DIVU/DIVS,
ABCD/SBCD/NBCD, `RESET`/`STOP` as real instructions (privileged, ready
to reuse R0281's own helper), MOVEM/MOVEP/EXG, ADDX/SUBX, TAS,
RTR/TRAPV/CHK.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0290_CPU_Neg_Byte_Word_Long/
    ├── R0290_CPU_Neg_Byte_Word_Long.md
    ├── specs/
    │   ├── neg_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
