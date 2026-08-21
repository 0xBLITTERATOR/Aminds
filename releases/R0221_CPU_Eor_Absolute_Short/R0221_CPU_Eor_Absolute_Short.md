# Release R0221
## CPU Eor: Absolute Short

**Release ID:** R0221
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0221 decodes and executes `EOR.L Dn,(xxx).W` — EOR's own SIXTH
addressing-mode mechanism, Absolute Short, its own only direction,
mirroring AND's own R0165 write-direction establishment pattern at
this same mechanism. EOR has no separate read-direction Absolute
Short Release to also implement, per its own established
single-direction shape. This is the FIRST EOR mechanism living in
MC68000 addressing mode 111 (the "extended" mode).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.

*** A NEW MASK SHAPE FOR EOR, RE-VERIFIED VIA DIRECT INSPECTION OF
AND'S OWN R0164/R0165 FINDING BEFORE WRITING ANY CODE: *** unlike
every prior EOR addressing-mode row (ea-mode `010` through `110`),
whose own low 3 bits (the An register field) were always WILDCARDED,
this mode's own low 3 bits are a SUB-MODE SELECTOR (`000` = absolute
short, `001` = absolute long, `010`/`011` = PC-relative forms, `100` =
immediate) — a FIXED part of the pattern, not a variable register.
`MASK = 0xF1FF` (not `0xF1F8`).

`MATCH = 0xB1B8`, from EOR.L Dn,(An)'s own `0xB190` (R0211) via the
`+0x28` ea-mode step (five mode-field steps of `+0x08` each, `010` →
`111`) — re-derived fresh from EOR's own actual `0xB190` base value,
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8` (from `0xC190`) for the
arithmetic step shape.

**No new ADR is introduced.**

Combines R0217's/R0219's own extension-word-first read-modify-write
ordering with AND's own no-base-register address computation
(effective address = sign-extend(16-bit extension word) to 32 bits —
no `read_address_register` call at all, the first EOR addressing-mode
handler with zero register reads for its own address computation).
THREE fallible Memory operations (extension word, destination read,
destination write), identical count to R0217's/R0219's own finding.

A7 ALIASING: NOT APPLICABLE. This is the first EOR addressing mode
where this is true by construction (no register operand at all) — a
THIRD distinct reason (after "no auto-modify" for Displacement/
Indexed) for A7-independence, reused from AND's own R0164/R0165
finding.

CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. `pc += 4`
(opcode word + one 16-bit extension word).

`tests/machine/test_cpu_eor.c` is **extended in place** with 21 new
tests, mirroring AND's own R0165 test template (the write-direction
Absolute Short establishment) with EOR's own reversed roles
substituted throughout. Unlike AND's own template, this Release drops
the "does-not-misdecode-aw-dn-shape" and "does-not-misdecode-opmode-
011-shaped" checks (no EOR equivalent) and adds the CMPA-shaped/
CMPM-shaped regression checks EOR's own R0211-R0220 already
established. The `repeated_n_times_is_reproducible` test applies the
fixed-address lesson from R0217/R0219 directly (no register operand
means every loop iteration necessarily targets the same fixed
address).

All 21 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
extension word, sign-extends it to a full 32-bit absolute address (no
base register read at all), reads a 32-bit value from that address,
XORs it with a source data register, and writes the result back —
correctly advancing `pc` by 4 and leaving `cpu` completely unmodified
on any of the three possible read/write failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_AW_MASK`/`MATCH` — public constants
  (`MASK = 0xF1FF`, a new shape for EOR)
- `handle_eor_l_dn_aw` — one new private handler, reusing
  `am_memory_read16`/`read32`/`write32` unchanged, with NO
  `read_address_register` call
- One new table row in `k_opcode_table` (now three hundred and
  eighty entries)
- Host-Side Automated Validation: 21 new tests / 40 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(xxx).W` (the byte/word wave)
- Every other EOR addressing-mode mechanism (Absolute Long)
- Immediate-to-`<ea>` and PC-relative forms — **permanently out of
  scope for EOR**
- Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
  instruction family's own addressing-mode support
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

R0211 (frozen) — the EOR.L Dn,(An) read-modify-write-at-`<ea>` shape
and MATCH-derivation base value. R0217/R0219 (frozen) — the
three-fallible-operation extension-word-first shape. R0165 (frozen,
AND) — the Absolute Short write-direction establishment pattern at
the structural level, including the no-base-register address
computation and the new `0xF1FF` MASK shape. R0017 (frozen) — the
pre-existing `CMPA_L_SHAPE`/`CMPM_L_SHAPE` regression constants this
Release's own non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0164/R0165 `AND_L_AW_DN`/
  `AND_L_DN_AW` blocks and `src/machine/am_cpu.c`'s own
  `handle_and_l_dn_aw` — the no-base-register address-computation
  template, confirmed by direct inspection this Release
- `tests/machine/test_cpu_and.c`'s own R0165 test block — the direct
  structural template for this Release's own 21 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(xxx).W`, including
  sign-extension of high 16-bit addresses to out-of-range failures,
  the zero-address boundary case, and non-collision against `EOR.L
  Dn,Dn` (R0017), `EOR.L Dn,(An)` (R0211), the CMPA.L-shaped opcode,
  and the CMPM.L-shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 21 new tests / 40 new
  checks (818 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Absolute Short mechanism is now open at `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_aw, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_aw_opcode() helper, 21 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0221 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0221 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (818 checks, including R0017's/R0018's/
  R0211's-R0220's own 778 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0221 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged;
- every A register is confirmed completely untouched — no register
  operand at all;
- sign-extension of a high 16-bit extension word to an out-of-range
  address is confirmed to fail cleanly;
- the zero-address boundary case is confirmed to work correctly;
- all THREE independent failure points are confirmed (extension-word
  read, destination read, destination write), with the shared-bounds-
  check finding explicitly recorded;
- non-collision against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)`
  (R0211), the CMPA.L-shaped opcode, and the CMPM.L-shaped opcode is
  confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(0x0100).W` at `pc=0x10` with `D1=0xFF`, and the byte
value `0x0F` stored at address `0x100`, memory at `0x100` becomes
`0xF0` (the old memory value XORed with D1), D1 itself is unchanged,
no address register is touched (none exists in this instruction at
all), and `pc` advances by exactly 4.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_eor` (see Section 9)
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
  Target Not Applicable to this Release)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0220: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(xxx).W` (byte/word wave). EOR's own Absolute Long
mechanism. Immediate-to-`<ea>` and PC-relative forms — permanently out
of scope. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR
instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(xxx).W` — Absolute Short's own byte/word wave, expected to close
EOR's own Absolute Short mechanism entirely (a single Release, since
EOR has no write-direction mirror to split against). The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0221_CPU_Eor_Absolute_Short/
    ├── R0221_CPU_Eor_Absolute_Short.md   (this document)
    ├── specs/
    │   ├── eor_dn_aw_semantics.md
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
