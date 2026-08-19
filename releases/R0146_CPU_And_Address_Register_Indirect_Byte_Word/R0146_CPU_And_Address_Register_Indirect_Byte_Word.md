# Release R0146
## CPU And: Address Register Indirect, Byte/Word (Read)

**Release ID:** R0146
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0146 decodes and executes `AND.B (An),Dn` and `AND.W (An),Dn` —
Address Register Indirect's own byte/word wave, READ direction,
mirroring ADD's own R0061/SUB's own R0089 establishment pattern.

---

# 2. Architectural Rationale

From AND.L (An),Dn's own R0144 `MATCH = 0xC090`, byte is opmode `000`
(`MATCH = 0xC010`, step `-0x80`) and word is opmode `001`
(`MATCH = 0xC050`, step `-0x40`) — reused from ADD's own R0061 finding
(`AM_CPU_OPCODE_ADD_B_AI_DN_MATCH = 0xD010`,
`AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`).

**No new ADR is introduced** — the 3rd consecutive Release in AND's
own fresh sub-streak (23rd overall since R0123's own ADR-0008).

`handle_and_b_ai_dn`/`handle_and_w_ai_dn` narrow R0144's own
address-computation shape to byte/word reads, combined with AND's own
forward-role, fixed-V/C-clear, X-untouched CCR shape at each width.
ONE fallible Memory operation per size. A7 aliasing NOT APPLICABLE (no
auto-modify), re-confirmed independently. Bundled into ONE Release for
the READ direction — the same bundling choice ADD's own R0061/SUB's
own R0089 each made (the write-direction byte/word wave is a separate
later Release, matching ADD's own R0062/SUB's own R0090).

`tests/machine/test_cpu_and.c` is **extended in place** with 36 new
tests. All 36 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (`.B`, `.W`; READ
direction) that each read a narrow value at the address held in the
source address register, AND it into the destination data register
(preserving its own upper bits), and set N/Z (V/C unconditionally
cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_B_AI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_AI_DN_MASK`/`MATCH` — public constants
- `handle_and_b_ai_dn`, `handle_and_w_ai_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  sixty-eight entries)
- Host-Side Automated Validation: 36 new tests added to
  `tests/machine/test_cpu_and.c` (extended, not forked)

### Excluded

- `AND.B/W Dn,(An)` (the write-direction byte/word wave)
- Every other AND addressing-mode mechanism beyond Address Register
  Indirect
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

R0144 (frozen, AND.L (An),Dn) — the Address Register Indirect
address-computation machinery, reused directly. R0019 (frozen,
AND.B/W Dn,Dn) — the narrow-width, two-sided-partial-width idiom.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_ADD_B_AI_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_AI_DN_MASK`/`MATCH` — the byte/word
  narrowing template, confirmed by direct inspection this Release

---

# 7. Outputs

- Two new table entries correctly decoding `AND.B (An),Dn` and
  `AND.W (An),Dn`, including correct `pc+=2` advancement, and
  non-collision proofs against AND.L (An),Dn (R0144), AND.B/W Dn,Dn
  (R0019), and MULU.W's own opmode-011 shape
- `tests/machine/test_cpu_and.c` extended with 36 new tests / 64 new
  checks (245 total in this suite)
- Address Register Indirect's own byte/word wave 100% complete, READ
  direction

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_B_AI_DN, AND_W_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_b_ai_dn, handle_and_w_ai_dn,
                    2 table rows)

tests/machine/
    test_cpu_and.c   (and_b_ai_opcode(), and_w_ai_opcode() helpers,
                       36 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_or.c`, and every other
pre-R0146 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0146 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_and` (245 checks, including R0016's/R0019's/
  R0144's/R0145's own 181 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0146 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- destination-upper-bits preservation is confirmed at both sizes;
- A7 aliasing confirmed at the source role (split across sizes: user
  mode at byte, supervisor mode at word);
- the single fallible read is confirmed at both sizes;
- non-collision is confirmed against AND.L (An),Dn (R0144), AND.B/W
  Dn,Dn (R0019), and, for `.W`, the sibling `.B` shape.

---

# 10. Observable Result

Given `AND.B (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
Memory[0x100]=0x0F, `D1` receives `0x0F` (low byte only; upper 24 bits
untouched), and `pc` advances by exactly 2.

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

As R0001-R0145: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`AND.B/W Dn,(An)`. Every other AND addressing-mode mechanism. OR/EOR's
own `<ea>` support. Every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is Address
Register Indirect's own byte/word wave, WRITE direction,
`AND.B/W Dn,(An)`, mirroring ADD's own R0062/SUB's own R0090
establishment pattern. Once complete, Address Register Indirect
reaches 100% completion at every size and direction, and AND's own
addressing-mode surface moves on to Postincrement. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0146_CPU_And_Address_Register_Indirect_Byte_Word/
    ├── R0146_CPU_And_Address_Register_Indirect_Byte_Word.md   (this
    │                                                           document)
    ├── specs/
    │   ├── and_ai_dn_semantics_bw.md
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
