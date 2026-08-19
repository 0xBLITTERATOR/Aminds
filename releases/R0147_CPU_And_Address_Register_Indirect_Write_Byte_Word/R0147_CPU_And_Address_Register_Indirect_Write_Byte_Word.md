# Release R0147
## CPU And: Address Register Indirect, Byte/Word (Write)

**Release ID:** R0147
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0147 decodes and executes `AND.B Dn,(An)` and `AND.W Dn,(An)` —
Address Register Indirect's own byte/word wave, WRITE direction,
mirroring ADD's own R0062/SUB's own R0090 establishment pattern.
**This Release completes Address Register Indirect at every size and
direction — the FIRST of AND's own ten mechanisms fully done.**

---

# 2. Architectural Rationale

From AND.L Dn,(An)'s own R0145 `MATCH = 0xC190`, byte is opmode `100`
(`MATCH = 0xC110`, step `-0x80`) and word is opmode `101`
(`MATCH = 0xC150`, step `-0x40`) — reused from ADD's own R0062 finding
(`AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
`AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`).

**No new ADR is introduced** — the 4th consecutive Release in AND's
own fresh sub-streak (24th overall since R0123's own ADR-0008).

`handle_and_b_dn_ai`/`handle_and_w_dn_ai` narrow R0145's own
read-modify-write shape to byte/word: `am_memory_read8`/`read16` then
`am_memory_write8`/`write16` at the same address — the narrow write
functions naturally touch only their own width, so no manual
"preserve the untouched bytes" logic is needed, confirmed by direct
inspection of ADD's own `handle_add_b_dn_ai`. TWO fallible Memory
operations per size, same shared-bounds-check behavior as R0145's own
`.L`-size finding. CCR reuses R0145's own formula unchanged. A7
aliasing NOT APPLICABLE, re-confirmed independently.

`tests/machine/test_cpu_and.c` is **extended in place** with 38 new
tests, including a dedicated "does not clobber adjacent bytes" check
at each size proving the narrow write genuinely leaves neighboring
Memory bytes untouched. All 38 passed on the first full build/test
run — zero test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; WRITE
direction) that each read the old narrow value at the address held in
the destination address register, AND it with the source data
register, write the result back to the same address, and set N/Z (V/C
unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_DN_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DN_AI_MASK`/`MATCH` — public constants
- `handle_and_b_dn_ai`, `handle_and_w_dn_ai` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and seventy
  entries)
- Host-Side Automated Validation: 38 new tests added to
  `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- Every other AND addressing-mode mechanism beyond Address Register
  Indirect (now 100% complete)
- OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP instruction family's
  own addressing-mode support
- JMP, JSR
- Odd-`pc`/odd-address (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, `am_machine.h`,
  `am_status.h`, or `am_memory.h`/`.c` — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind (`src/hal/rpi4/`
  untouched)

---

# 5. Dependencies

R0145 (frozen, AND.L Dn,(An)) — the read-modify-write shape and CCR
formula. R0146 (frozen, AND.B/W (An),Dn) — the narrow-width read
template.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_DN_AI_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_add_b_dn_ai` — the
  byte/word write-direction template, confirmed by direct inspection
  this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B Dn,(An)` and
  `AND.W Dn,(An)`, including correct `pc+=2` advancement, and
  non-collision proofs against AND.B/W (An),Dn (R0146), AND.L Dn,(An)
  (R0145), and AND.B/W Dn,Dn (R0019)
- `tests/machine/test_cpu_and.c` extended with 38 new tests / 67 new
  checks (312 total in this suite)
- **Address Register Indirect 100% complete, every size and
  direction — the FIRST of AND's own ten mechanisms fully done**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_DN_AI, AND_W_DN_AI opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_dn_ai, handle_and_w_dn_ai,
                    2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_dn_ai_opcode(), and_w_dn_ai_opcode()
                       helpers, 38 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0147 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0147 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (312 checks, including R0016's/R0019's/
  R0144's/R0145's/R0146's own 245 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0147 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- adjacent-byte non-clobbering confirmed at both sizes via a directed
  test;
- A7 aliasing confirmed at the destination role (split across sizes:
  user mode at byte, supervisor mode at word);
- both fallible operations (read, write) documented, with the
  shared-bounds-check finding restated;
- non-collision confirmed against AND.B/W (An),Dn (R0146), AND.L
  Dn,(An) (R0145), and AND.B/W Dn,Dn (R0019).

---

# 10. Observable Result

Given `AND.B D1,(A0)` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
Memory[0x100]=0x0F, Memory[0x100] receives `0x0F`, the bytes at
`0xFF` and `0x101` are unaffected, `D1` remains unchanged, and `pc`
advances by exactly 2.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` (see Section 9)
  and the full regression suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 — Release Planning
- Gate 1 — Specification Approval
- Gate 2 — Architecture Review (no new ADR — see `docs/README.md`)
- Gate 3 — Implementation Readiness
- Gate 4 — Dual-Layer Validation (Host-Side satisfied; Bare-Metal
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0146: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other AND addressing-mode mechanism beyond Address Register
Indirect (now 100% complete). OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is AND's own
SECOND addressing-mode mechanism, Postincrement, mirroring ADD's own
R0063-R0065/SUB's own R0091-R0094 establishment sequence. The choice
is made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0147_CPU_And_Address_Register_Indirect_Write_Byte_Word/
    ├── R0147_CPU_And_Address_Register_Indirect_Write_Byte_Word.md
    │   (this document)
    ├── specs/
    │   ├── and_dn_ai_semantics_bw.md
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
