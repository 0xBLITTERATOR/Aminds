# Release R0026
## CPU Move: To Address Register Indirect

**Release ID:** R0026
**Status:** FROZEN (2026-08-11 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0026 decodes and executes `MOVE.L Dn,(An)` — the reverse direction of
R0025's own `MOVE.L (An),Dn`. Where R0025 was the CPU Architecture
milestone's first instruction whose operand VALUE came from a
computed Memory address, R0026 is the first `MOVE` handler — and only
this mnemonic's second handler overall, after R0022's `BSR` — whose
own DESTINATION is Memory rather than a register. It completes plain
Address Register Indirect addressing's own read/write pair for `MOVE`.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row,
reusing MOVE's own dest-reg/dest-mode/src-mode/src-reg field layout
(R0008) exactly — this time with the DESTINATION mode field fixed at
`010` (Address Register Indirect) and the SOURCE mode field fixed at
`000` (Data Register Direct), the mirror image of R0025's own field
assignment. `MASK = 0xF1F8`, re-derived precisely for this field
layout (not assumed from R0025's superficially similar mask — the
wildcarded register fields occupy the same bit positions, but which
field is destination and which is source is reversed relative to a
naive read). **No new ADR is introduced** — the 21st consecutive
Release reaching this determination.

**No new correctness-critical helper is required.** `read_address_
register` (R0025) is reused unchanged to resolve the destination
address register's own value, including the A7-aliasing case — this
Release is the first to reuse that helper on the DESTINATION side
rather than the source side, and the reuse is confirmed byte-for-byte
identical to R0025's own call shape, not re-derived.

**The Memory write itself is a genuinely new fact for MOVE, but not
for the project.** `handle_move_l_dn_ai` is `MOVE`'s own first
handler-initiated Memory write (`am_memory_write32`) — the same
established pattern R0022's `BSR` already introduced for
handler-initiated Memory access, including the local `const`-discard
idiom (`(am_memory_t *)memory`) that keeps the shared handler typedef
`const`-correct for every OTHER handler that only reads. No new
architectural boundary is crossed. `handle_move_l_dn_ai` reapplies the
established non-partial-update discipline: all values are computed
into locals first, the write is attempted, and `cpu` fields are only
written after the write succeeds — verified via full `memcmp` on the
failure path, extended this Release to also `memcmp` the entire
`am_memory_t` (not just `cpu`), since this is the project's first
WRITE-path failure-atomicity test rather than a read-path one.

`tests/machine/test_cpu_move.c` is **extended in place** (R0008+
R0009+R0025+R0026 joint ownership, the same mnemonic).

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that resolves a
destination address register's own current value (correctly handling
A7, reusing `read_address_register`), stores a 32-bit value from a
source Dn into Memory at that address, and otherwise reuses MOVE.L
Dn,Dn's own N/Z/V/C shape exactly — with the address register itself
left completely unmodified and, on a failed write, both `cpu` and
`memory` left completely unmodified.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_MOVE_L_DN_AI_MASK`/`MATCH` — public constants
- `handle_move_l_dn_ai` — one new private handler (reuses
  `read_address_register` unchanged; MOVE's own first
  handler-initiated Memory write)
- One new table row in `k_opcode_table`
- Host-Side Automated Validation: 35 new checks added to
  `tests/machine/test_cpu_move.c` (extended, not forked), including
  dedicated user-mode/supervisor-mode A7 coverage on the destination
  side and a write-failure atomicity check covering both `cpu` and
  `memory`

### Excluded

- MOVE.B/W Dn,(An) (this mnemonic's own byte/word "second wave" —
  deferred, following the established `.L`-first pattern)
- MOVE.L (An),(An) (memory-to-memory addressing — a distinct, more
  complex mechanism of its own, deferred; excluded by this Release's
  own mask and proven by a dedicated regression test)
- MOVE.L Dn,An (Address Register Direct as destination — a different,
  still-unimplemented addressing mode combination)
- Postincrement, predecrement, displacement, indexed, absolute, and
  PC-relative addressing modes — all deferred to their own future
  Releases, each reusing `read_address_register` where applicable
- JMP, JSR (need a general effective-address mechanism, unrelated to
  this Release's own write path)
- Any other memory-addressing-mode form of anything
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0008 (frozen) — MOVE's own dest-reg/dest-mode/src-mode/src-reg field
layout and N/Z/V/C shape, reused directly. R0025 (frozen) —
`read_address_register`, reused unchanged for the destination side.
R0022 (frozen) — the handler-initiated-Memory-write pattern and the
local `const`-discard idiom, both reused directly. R0003 (frozen) —
`am_memory_write32`, reused for the actual store.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)
- Ground-truth-verified via the same MOVE field layout R0008 and
  R0025 already independently confirmed (destination register bits
  11-9, destination mode bits 8-6, source mode bits 5-3, source
  register bits 2-0) — this Release substitutes destination mode
  `010` and source mode `000`, the mirror image of R0025's own
  substitution, re-derived directly from the bit layout rather than
  assumed from R0025's mask

---

# 7. Outputs

- One new table entry correctly decoding `MOVE.L Dn,(An)`, including
  the A7-aliasing destination address resolution, the Memory store,
  and the MOVEA/memory-to-memory exclusions
- `tests/machine/test_cpu_move.c` extended with 35 new checks (160
  total in this suite)
- All eighteen other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add MOVE_L_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_move_l_dn_ai, 1 table row)

tests/machine/
    test_cpu_move.c   (extended: move_l_dn_ai_opcode() helper,
                        OPCODE_MOVE_L_AI_AI_SHAPE regression constant,
                        18 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all eighteen other pre-R0026 test files
are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0026 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_move` (160 checks, including R0008's,
  R0009's, and R0025's own 125 unchanged) passes;
- all eighteen other prior test suites continue to pass unchanged;
- `git diff --stat` on all eighteen other pre-R0026 test files shows
  zero changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- `read_address_register`'s own reuse on the destination side is
  verified in BOTH user mode (`usp`) and supervisor mode (`ssp`);
- a failed Memory write is confirmed to leave BOTH `cpu` and `memory`
  completely unmodified (full `memcmp` on each) — the project's first
  write-path failure-atomicity test, a strictly stronger requirement
  than R0025's own read-path version, which only needed to check
  `cpu`;
- the destination address register itself is confirmed unmodified
  after a successful write (plain indirect addressing has no side
  effect, the identical fact R0025 established for the read side).

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0025's checks, `test_cpu_move`'s extended 160-check
suite, and the static allocation check — all passing. Given
`MOVE.L D0,(A1)` with `A1 = 0x00000100` and `D0 = 0x12345678`, the
32-bit value `0x12345678` is stored at address `0x100` in Memory, `D0`
and `A1` remain unchanged, and `pc` advances by 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_move` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release, per Section 11)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0025: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

MOVE.B/W Dn,(An). MOVE.L (An),(An) (memory-to-memory). MOVE.L Dn,An
(Address Register Direct as destination). Postincrement, predecrement,
displacement, indexed, absolute, and PC-relative addressing modes.
JMP, JSR. Any other memory-addressing-mode form of anything. No
odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Natural candidates: `MOVE.B/W
Dn,(An)` (this mnemonic's own byte/word second wave, on the write
side); postincrement/predecrement addressing (particularly useful
since they are prerequisites for many common code patterns, and both
directly extend `read_address_register`'s own future-reuse design);
or beginning a new instruction family entirely. The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0025:

```
releases/
└── R0026_CPU_Move_To_Address_Register_Indirect/
    ├── R0026_CPU_Move_To_Address_Register_Indirect.md   (this document)
    ├── specs/
    │   ├── move_dn_ai_semantics.md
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
