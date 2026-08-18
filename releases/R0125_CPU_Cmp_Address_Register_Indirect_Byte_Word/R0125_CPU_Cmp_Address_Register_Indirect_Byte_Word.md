# Release R0125
## CPU Cmp: Address Register Indirect Byte/Word

**Release ID:** R0125
**Status:** FROZEN (2026-08-18 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0125 decodes and executes `CMP.B (An),Dn` / `CMP.W (An),Dn` —
Address Register Indirect's own byte/word wave, CMP's own only
direction at this mechanism, mirroring ADD's own R0061/SUB's own R0089
read-direction pattern. With this pair, CMP's own Address Register
Indirect mechanism reaches 100% completion — the FIRST of CMP's own
ten addressing-mode mechanisms to do so.

---

# 2. Architectural Rationale

Same `0xF1F8` MASK shape as R0124 — only the opmode field's own top
nibble changes: `000`=byte, `001`=word (vs `010`=long, R0124), mode
stays `010` (Address Register Indirect). `MATCH = 0xB010` (byte, from
CMP.B Dn,Dn's own `0xB000`, the established `+0x10` mode step) and
`MATCH = 0xB050` (word, from CMP.W Dn,Dn's own `0xB040`).

**No new ADR is introduced** — the 2nd consecutive Release reaching
this determination since R0123's own ADR-0008 reset the count.

**RELEASE GRANULARITY**: unlike ADD/SUB, where bundling byte and word
into one Release was a release-granularity CHOICE (reused from
precedent because no write direction existed to split against at that
particular mechanism), for CMP this bundling is a STRUCTURAL
GUARANTEE — R0124's own Gate 0 independently confirmed via direct
Musashi inspection that CMP has no write direction at ANY mechanism,
ever. This means every future CMP Release, at every one of its
remaining nine mechanisms, will bundle byte and word (or however many
sizes that mechanism supports) into one Release by construction, not
by a case-by-case judgment call.

`handle_cmp_b_ai_dn`/`handle_cmp_w_ai_dn` combine SUB's own R0089
narrow-read address-computation shape with CMP's own
compute-but-never-store, X-never-touched CCR shape (R0012/R0015/
R0124), both re-confirmed unchanged at this narrower width.

`tests/machine/test_cpu_cmp.c` is **extended in place** with 41 new
tests (20 byte, 21 word — one extra cross-size misdecode check for the
word form). All 41 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers (byte, word — CMP's
own only direction at either size) that each read a narrow value from
the address held in an address register, compute
destination-minus-source purely to set N/Z/V/C, and store the result
nowhere.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_CMP_B_AI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CMP_W_AI_DN_MASK`/`MATCH` — public constants
- `handle_cmp_b_ai_dn`, `handle_cmp_w_ai_dn` — two new private handlers
- Two new table rows in `k_opcode_table` (now two hundred and
  thirty-seven entries)
- Host-Side Automated Validation: 41 new tests / 73 new checks added
  to `tests/machine/test_cpu_cmp.c` (extended, not forked)

### Excluded

- Any write-direction form (does not exist for CMP at any mechanism)
- Every other CMP addressing-mode mechanism beyond Address Register
  Indirect (now 100% complete at this one)
- AND/OR/EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB instruction family's own
  addressing-mode support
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

R0015 (frozen) — CMP.B/W Dn,Dn's own CCR formula. R0089 (frozen, SUB) —
the byte/word Address Register Indirect narrow-read machinery. R0124
(frozen, CMP) — the `.L`-size Address Register Indirect base finding
and the permanent "CMP has no write direction, ever" structural fact.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- The cached Musashi opcode-table source (`m68k_in.c`) — re-confirmed
  no `re` row exists for CMP at byte/word size either, consistent with
  R0124's own `.L`-size finding

---

# 7. Outputs

- Two new table entries correctly decoding `CMP.B (An),Dn` and
  `CMP.W (An),Dn`, including correct `pc+=2` advancement at either
  size, and a non-collision proof against CMP.L (An),Dn (R0124), CMP.B/
  W Dn,Dn (R0015), and CMP.B vs CMP.W's own cross-size non-collision
- `tests/machine/test_cpu_cmp.c` extended with 41 new tests / 73 new
  checks (228 total in this suite)
- **CMP's own Address Register Indirect mechanism 100% COMPLETE — the
  FIRST of CMP's own ten mechanisms to reach that state**

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add CMP_B/W_AI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_cmp_b_ai_dn, handle_cmp_w_ai_dn,
                    2 table rows)

tests/machine/
    test_cpu_cmp.c   (cmp_b_ai_opcode()/cmp_w_ai_opcode() helpers,
                       41 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0125 test file are explicitly NOT
in this list.

---

# 9. Acceptance Criteria

R0125 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_cmp` (228 checks, including R0012's/R0015's/
  R0124's own 155 unchanged) passes;
- all other prior test suites continue to pass unchanged (8184 total
  checks across twenty suites);
- `git diff --stat` on every other pre-R0125 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the computed comparison is confirmed NEVER stored anywhere at either
  size;
- X is confirmed NEVER touched at either size;
- full isolation confirms every register untouched except flags;
- a full four-quadrant V/C (borrow/overflow) boundary matrix is
  confirmed at both sizes;
- non-collision is confirmed against CMP.L (An),Dn (R0124), CMP.B/W
  Dn,Dn (R0015), and CMP.B vs CMP.W's own cross-size non-collision.

---

# 10. Observable Result

Given `CMP.B (A0),D1` at `pc=0x10` with `A0=0x100`, `D1=12`, and
Memory[0x100]=7, `D1` remains `12` (unchanged), `Z` is clear (12 ≠ 7),
and `pc` advances by exactly 2. Identically for `CMP.W` at word width.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_cmp` (see Section 9)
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

As R0001-R0124: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Any write-direction form (does not exist for CMP). Every other CMP
addressing-mode mechanism. AND/OR/EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB instruction family's own addressing-mode
support. JMP, JSR. No odd-address checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is CMP's own
SECOND addressing-mode mechanism — Postincrement (`CMP.L (An)+,Dn`,
mirroring ADD's own R0063/SUB's own R0091) — continuing CMP's own
addressing-mode surface toward its full ten-mechanism matrix, expected
at roughly half the Release count ADD's/SUB's own equivalent surfaces
each needed. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0125_CPU_Cmp_Address_Register_Indirect_Byte_Word/
    ├── R0125_CPU_Cmp_Address_Register_Indirect_Byte_Word.md   (this document)
    ├── specs/
    │   ├── cmp_ai_dn_semantics_bw.md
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
