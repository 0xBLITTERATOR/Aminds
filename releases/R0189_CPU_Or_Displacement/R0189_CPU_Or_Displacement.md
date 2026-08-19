# Release R0189
## CPU Or: Displacement

**Release ID:** R0189
**Status:** FROZEN (2026-08-19 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0189 decodes and executes `OR.L (d16,An),Dn` — OR's own FOURTH
addressing-mode mechanism, Displacement, mirroring AND's own R0156
establishment pattern (itself mirroring ADD's own R0069/SUB's own
R0099/CMP's own R0130).

---

# 2. Architectural Rationale

`MATCH = 0x80A8`, from OR.L (An),Dn's own R0177 `0x8090` via the
ea-mode `010` → `101` step (`+0x18`), cross-checked against AND's own
actual `AM_CPU_OPCODE_AND_L_DI_DN_MATCH = 0xC0A8` (from `0xC090`).

**No new ADR is introduced** — OR's own fresh sub-streak continues
unbroken since R0177's own re-entry into `<ea>` work.

**OR's own FIRST mechanism with an extension word.** Confirmed by
direct inspection of AND's own `handle_and_l_di_dn`: the 16-bit
displacement extension word is read FIRST, at `pc+2`, sign-extended to
32 bits; the effective address is `An + displacement`; only THEN is
the destination read. TWO fallible Memory operations (extension word,
then effective address) — on EITHER failure, `pc` is NOT advanced and
nothing commits, even if the extension word had already been
successfully read. No A7 exception (no auto-modify side effect, same
as every prior mnemonic's own finding at this mechanism).

CCR reuses OR.L (An),Dn's own R0177 formula unchanged. `pc += 4` for
the first time in OR's own history (opcode word + one 16-bit
extension word).

`tests/machine/test_cpu_or.c` is **extended in place** with 22 new
tests. All 22 passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with one handler that reads a 16-bit
displacement extension word, sign-extends it, adds it to the source
address register to compute the effective address, reads the 32-bit
value there, ORs it with the destination data register, and sets N/Z
(V/C unconditionally cleared, X untouched).

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_OR_L_DI_DN_MASK`/`MATCH` — public constants
- `handle_or_l_di_dn` — one new private handler
- One new table row in `k_opcode_table` (now three hundred and
  thirty-two entries)
- Host-Side Automated Validation: 22 new tests / 44 new checks added
  to `tests/machine/test_cpu_or.c` (extended, not forked)

### Excluded

- `OR.L Dn,(d16,An)` (the write direction)
- `OR.B/W (d16,An),Dn` / `OR.B/W Dn,(d16,An)` (the byte/word wave,
  both directions)
- Every other OR addressing-mode mechanism beyond Displacement
- EOR's own `<ea>` support
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction
  family's own addressing-mode support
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

R0177 (frozen, OR.L (An),Dn) — the CCR formula and MASK shape.
R0156 (frozen, AND.L (d16,An),Dn) — the Displacement extension-word-
first address-computation shape, reused directly.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own `AM_CPU_OPCODE_AND_L_DI_DN_MASK`/
  `MATCH` and `src/machine/am_cpu.c`'s own `handle_and_l_di_dn` — the
  Displacement template, confirmed by direct inspection this Release

---

# 7. Outputs

- One new table entry correctly decoding `OR.L (d16,An),Dn`,
  including correct `pc+=4` advancement, and non-collision proofs
  against OR.L (An),Dn (R0177), OR.L (An)+,Dn (R0181), OR.L
  -(An),Dn (R0185), OR.L Dn,Dn (R0016), and DIVU.W's own opmode-011
  shape
- `tests/machine/test_cpu_or.c` extended with 22 new tests / 44 new
  checks (845 total in this suite)
- OR's own Displacement mechanism established at `.L` size, its own
  only READ direction — the FOURTH of OR's own ten mechanisms

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add OR_L_DI_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_or_l_di_dn, 1 table row)

tests/machine/
    test_cpu_or.c   (or_l_di_opcode() helper, 22 new test functions,
                      updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, `tests/machine/test_cpu_and.c`, and every other
pre-R0189 test file are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0189 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_or` (845 checks, including R0016's/R0019's/
  R0177-R0188's own 801 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0189 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- A7 aliasing confirmed at the source role, in both privilege modes;
- BOTH fallible Memory operations (extension word, effective address)
  are documented, with the "nothing commits until both succeed"
  finding explicitly recorded;
- non-collision is confirmed against OR.L (An),Dn (R0177), OR.L
  (An)+,Dn (R0181), OR.L -(An),Dn (R0185), OR.L Dn,Dn (R0016), and
  DIVU.W's own opmode-011 shape.

---

# 10. Observable Result

Given `OR.L (8,A0),D1` at `pc=0x10` with `A0=0x100`,
`D1=0x0F000F00`, and Memory[0x108..0x10B]=0x00F000F0, `D1` receives
`0x0FF00FF0` and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_or` (see Section 9)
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

As R0001-R0188: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`OR.L Dn,(d16,An)` (write direction). `OR.B/W (d16,An),Dn` /
`OR.B/W Dn,(d16,An)` (byte/word wave, both directions). Every other OR
addressing-mode mechanism. EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is
Displacement's own write-direction mirror (`OR.L Dn,(d16,An)`),
mirroring AND's own R0157 establishment pattern, before Displacement's
own byte/word wave. The choice is made by that Release's own Research
and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0189_CPU_Or_Displacement/
    ├── R0189_CPU_Or_Displacement.md   (this document)
    ├── specs/
    │   ├── or_di_dn_semantics.md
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
