# Release R0308
## CPU MOVEM.L, both directions, all fourteen forms

**Release ID:** R0308
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0308 extends `MOVEM` (R0306's own read direction, R0307's own write
direction) to 32-bit transfers, closing MOVEM's own entire scope:
both sizes, both directions, every legal addressing form. This is the
sixty-ninth Release executed under the CPU Release Optimization
Protocol, and the first MOVEM Release to batch all remaining forms
into a single Release rather than splitting by sub-mechanism.

---

# 2. Architectural Rationale

**Batched, not split, because no genuinely new mechanism exists**:
unlike R0306/R0307's own deliberate two-Release split (which existed
specifically to isolate predecrement's own then-unproven reversed-
bit-order sub-mechanism), this Release covers all fourteen forms in
one pass. Direct inspection of Musashi's own `movem, 32, ...` handlers
confirms the size change is purely a data-flow detail — the register-
list bit order, the ascending-vs-reversed distinction, the two-
extension-word ordering, and the disclosed non-atomic failure policy
are all identical to the word-size mechanism already proven. This
matches the CPU Release Optimization Protocol's own "batch
aggressively once a mechanism is proven" guidance directly.

**Encoding derived by the identical `mode << 3` formula, with the
size bit now set**: each `.L` form's own MATCH is its `.W` sibling's
own MATCH plus `0x40` (bit 6, the size bit). Re-verified against
Musashi's own compact table for two representative general-base rows
before trusting the substitution for the rest: `movem 32 re .`
(general write base) = `0x48C0` and `movem 32 er .` (general read
base) = `0x4CC0`, both exact matches for the `+0x40` prediction.
`MOVEM.L register-list,-(An)`'s own PD form lands at `0x48E0` — at
register 7 (`0x48E7`), this is the well-known real-world `MOVEM.L
D0-D7/A0-A6,-(SP)` constant ("save all registers"), now independently
corroborated through TWO separate derivation paths (this formula AND
direct Musashi table lookup) rather than recalled from memory alone —
directly resolving the earlier session's own discarded, unverified
`0x4880` guess by confirming the CORRECT related fact it was gesturing
toward.

**The one genuinely distinct quirk this Release exists to prove**:
predecrement's own long-size write is NOT a single 32-bit write — it
performs TWO SEPARATE 16-bit writes, the LOW word at `ea+2` FIRST,
then the HIGH word at `ea` SECOND (the opposite of address order).
Confirmed directly against Musashi's own `movem, 32, re, pd` handler
and preserved exactly, rather than simplified to one
`am_memory_write32` call, because it changes the OBSERVABLE partial-
failure state under this codebase's own disclosed non-atomic policy —
verified with a dedicated test that places an invalid boundary at
exactly the low word's own address while leaving the high word's own
address independently valid, then confirms the high word's own slot
was never touched (proving the write order directly, not merely
inferring it from the overall failure status).

**A shared helper reused across sizes without modification**:
`movem_w_read_register` (R0307) already returns the full 32-bit
register value regardless of transfer width, so it is reused
UNCHANGED for the write direction's own source read at both sizes —
no long-size-specific read accessor was needed.

---

# 3. Engineering Goal

Add fourteen new opcode rows (`MOVEM.L`, both directions, all legal
addressing forms), extending the already-proven MOVEM mechanism to
32-bit transfers and closing MOVEM's own entire scope.

---

# 4. Scope

### Included

- 14 new opcode constant pairs (`AM_CPU_OPCODE_MOVEM_L_ER_AI_MASK`/
  `MATCH` through `AM_CPU_OPCODE_MOVEM_L_RE_AL_MASK`/`MATCH`)
- 3 new file-local shared helpers (`movem_l_write_register`,
  `movem_l_er_transfer`, `movem_l_re_transfer`) plus 1 predecrement-
  specific helper (`movem_l_re_pd_transfer`)
- 14 new private handlers (`handle_movem_l_er_ai` through
  `handle_movem_l_re_al`)
- 14 new table rows in `k_opcode_table`
- New test file `tests/machine/test_cpu_movem_long.c` (47 checks)

### Excluded

- `MOVEP` — an entirely unrelated mnemonic, not bundled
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

R0306/R0307 (`MOVEM.W`, both directions, the word-size mechanism this
Release extends unchanged in shape). `read_address_register`/
`write_address_register` (reused for An access including A7-aliasing
correctness). Musashi (the approved secondary cross-check reference),
consulted directly for this Release's own encoding and semantics
before any constant was written.

---

# 6. Inputs

- R0307's own doc comment, naming `.L` size explicitly as the last
  remaining MOVEM scope gap
- Musashi's own cached opcode table and `M68KMAKE_OP(movem, 32, ...)`
  handler source, consulted directly at Gate 0
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- `MOVEM.L`, both directions, correctly decoded and wired across all
  fourteen addressing forms
- `tests/machine/test_cpu_movem_long.c` — 47 checks, all passing
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h        (add 14 opcode constant pairs, inserted after
                     R0307's own MOVEM_W_RE_AL block, before SBCD's
                     own block)

src/machine/
    am_cpu.c        (add 4 shared helpers + 14 handlers adjacent to
                     handle_movem_w_re_al; 14 table rows; entry-count
                     comment bump 1147 -> 1161)

tests/machine/
    test_cpu_movem_long.c   (NEW FILE, 47 checks)

CMakeLists.txt   (new test_cpu_movem_long executable + verify target
                  wiring)
```

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0308 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0308 is considered complete when:

- `aminds_machine` and all test executables build successfully under
  the same warnings-as-errors configuration established in R0001;
- all 47 new checks pass;
- all other prior test suites continue to pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- a dedicated test confirms full 32-bit values transfer correctly in
  both directions via the AI form, with the correct per-register
  address increment (4 bytes);
- a dedicated test confirms predecrement's own split-word write
  reassembles into the correct full 32-bit value when read back as a
  unit;
- a dedicated test confirms the split-word write ORDER directly (low
  word first, high word second), by isolating exactly which slot gets
  written before a failure occurs;
- a dedicated test re-confirms predecrement's own reversed bit order
  at a second data point (two registers, not just one);
- one basic correctness test per remaining addressing form (both
  directions) confirms address computation and `pc` advancement;
- misdecode regression tests confirm no collision with MOVEM.W's own
  rows or EXT.L's own real opcode.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
every prior Release's checks plus `test_cpu_movem_long`'s own 47
checks, all passing. Given `cpu->a[0] = 0x200` and `cpu->d[0] =
0x12345678`, with a register-list mask selecting D0: executing
`MOVEM.L D0,-(A0)` writes `0x1234` at `0x1FC` and `0x5678` at `0x1FE`
(two separate 16-bit writes, low word first), leaving `cpu->a[0] =
0x1FC` and the full 32-bit value `0x12345678` readable as one unit at
that address.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_movem_long` (see
  Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning (Musashi's own opcode table and long-size
  handler source consulted directly; two general-base rows verified
  before trusting the `+0x40` substitution; the split-word write
  quirk confirmed directly, not assumed)
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11) — both
  mechanisms sanity-checked via standalone debug programs before the
  full test file was written; all 47 checks passed on the first test
  run; full `verify` target confirmed zero regressions across every
  other prior suite
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVEP. Address Error, Interrupts/autovectoring. Odd-address checking.
No change to `am_machine_step`/`am_machine.c`/`am_machine.h`. No DMA,
bus arbitration, or cycle timing beyond what already exists. No
historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not fully prescribed by this document. Per the Release Optimization
Protocol, the next Release's own scope will be determined from the
actual repository state at that time. Standing candidates: `MOVEP` (a
separate, unrelated mechanism, now the sole remaining named "not yet
started" mnemonic in the milestone's own longstanding tracking list),
Address Error (vector 3), Interrupts/autovectoring (blocked until the
Machine Timing milestone).

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2):

```
releases/
└── R0308_CPU_Movem_Long/
    ├── R0308_CPU_Movem_Long.md
    ├── specs/
    │   ├── movem_long_semantics.md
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
