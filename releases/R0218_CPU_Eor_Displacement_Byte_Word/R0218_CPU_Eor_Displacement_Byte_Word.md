# Release R0218
## CPU Eor: Displacement — Byte/Word

**Release ID:** R0218
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0218 decodes and executes `EOR.B Dn,(d16,An)` and `EOR.W Dn,(d16,An)`
— the byte/word wave completing EOR's own FOURTH addressing-mode
mechanism, Displacement, opened at R0217's own `.L` form. Mirroring
AND's own R0159/OR's own R0192 write-direction establishment pattern,
this single Release closes Displacement for EOR ENTIRELY (versus
AND's/OR's own four Releases apiece at this mechanism).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_DI_MATCH = 0xB128` and
`AM_CPU_OPCODE_EOR_W_DN_DI_MATCH = 0xB168`, derived from R0212's own
`EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the same
`+0x18` ea-mode step R0217 used at `.L`, re-derived fresh and
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_DI_MATCH = 0xC128`/
`AM_CPU_OPCODE_AND_W_DN_DI_MATCH = 0xC168` for the arithmetic step
shape (not EOR's own numeric result).
`AM_CPU_OPCODE_EOR_B_DN_DI_MASK`/`AM_CPU_OPCODE_EOR_W_DN_DI_MASK` are
both `0xF1F8` — identical shape to R0217's own mask.

**No new ADR is introduced.**

This Release combines two already-proven idioms: R0217's own
THREE-fallible-operation extension-word-first shape, and AND's/OR's
own narrow-width write-direction idiom. `handle_eor_b_dn_di`/
`handle_eor_w_dn_di` read the 16-bit displacement extension word
first, compute the effective address, read the narrow value at that
address, XOR it with the low-order byte/word of the source data
register, and write the result back. NO A7 exception at either size —
Displacement has no auto-modify side effect at all, the same finding
R0217's own `.L` size established.

`tests/machine/test_cpu_eor.c` is **extended in place** with 46 new
tests (23 byte + 23 word, mirroring AND's own R0159 test template with
EOR's own reversed roles and adjacency hazards substituted throughout
— dropping AND's own "does-not-misdecode-di-dn-shape" and
"does-not-misdecode-opmode-011-shaped" checks, which have no EOR
equivalent, and adding EOR's own established `does_not_misdecode_
l_dn_di_shape`/`dn_ai_shape`/`dn_dn_shape`/`cmpa_shaped`/`cmpm_shaped`
checks instead). Both `repeated_n_times_is_reproducible` tests were
written applying the R0217 lesson directly: since Displacement has no
auto-modify, all four loop iterations target the SAME fixed address,
so an even repeat count cancels back to the ORIGINAL value, not zero.

All 46 new tests passed on the first full build/test run — zero
test-authoring bugs (the R0217 lesson paid off immediately).

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
displacement extension word, compute a sign-extended effective
address, read an 8-bit or 16-bit value from that address, XOR it with
the corresponding low-order bits of a source data register, and write
the result back — correctly advancing `pc` by 4 and leaving `cpu`
completely unmodified on any of the three possible read/write
failures, at either size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_DI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_DI_MASK`/`MATCH` — public constants
- `handle_eor_b_dn_di`, `handle_eor_w_dn_di` — two new private
  handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, `read_address_register` unchanged
- Two new table rows in `k_opcode_table` (now three hundred and
  seventy-six entries)
- Host-Side Automated Validation: 46 new tests / 90 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- Every other EOR addressing-mode mechanism (Indexed, Absolute Short,
  Absolute Long)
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

R0217 (frozen) — the EOR.L Dn,(d16,An) three-fallible-operation shape
and MATCH-derivation base value, extended via opmode substitution.
R0212 (frozen) — the EOR.B/W Dn,(An) MATCH base values this Release's
own byte/word matches are derived from. R0159/R0192 (frozen, AND/OR) —
the Displacement byte/word write-direction establishment pattern.
R0017/R0018 (frozen) — the pre-existing `CMPA_L_SHAPE`/
`CMPM_B_SHAPE`/`CMPM_W_SHAPE` regression constants this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0217 `EOR_L_DN_DI` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_di` — the extension-
  word-first template extended by this Release
- `include/aminds/am_cpu.h`'s own R0159/R0192 `AND`/`OR` byte/word
  Displacement write-direction blocks — the narrow-width partial-write
  idiom template
- `tests/machine/test_cpu_and.c`'s own R0159 test block — the direct
  structural template for this Release's own 46 new tests, adapted for
  EOR's reversed roles and single-direction shape, with the
  `repeated_n_times` fixed-address lesson from R0217 applied directly

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,(d16,An)` and
  `EOR.W Dn,(d16,An)`, including A7 aliasing confirmed across both
  privilege modes and non-collision against `EOR.L Dn,(d16,An)`
  (R0217), `EOR.B/W Dn,(An)` (R0212), `EOR.B/W Dn,Dn` (R0018), the
  CMPA.L-shaped opcode, and the CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 46 new tests / 90 new
  checks (635 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Displacement mechanism is now CLOSED ENTIRELY — in just
  two Releases (R0217-R0218), versus AND's/OR's own four apiece

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_DI, EOR_W_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_di, handle_eor_w_dn_di, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_di_opcode()/eor_w_dn_di_opcode() helpers,
                       46 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0218 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0218 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (635 checks, including R0017's/R0018's/
  R0211's-R0217's own 545 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0218 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes;
- the base address register is confirmed completely unchanged at both
  sizes (no auto-modify);
- the byte-direction write is confirmed not to clobber the bytes
  immediately adjacent to the target address;
- A7 aliasing is confirmed at the base role across both privilege
  modes;
- all THREE independent failure points are confirmed at both sizes
  (extension-word read, destination read, destination write), with the
  shared-bounds-check finding explicitly recorded;
- non-collision against `EOR.L Dn,(d16,An)` (R0217), `EOR.B/W Dn,(An)`
  (R0212), `EOR.B/W Dn,Dn` (R0018), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes is confirmed.

---

# 10. Observable Result

Given `EOR.B D1,(8,A0)` at `pc=0x10` with `A0=0x100`, `D1=0xFF`, and
the byte value `0x0F` stored at address `0x108`, memory at `0x108`
becomes `0xF0` (the old memory byte XORed with D1's own low byte), the
memory at `0x100` (A0 alone) is untouched, and `pc` advances by
exactly 4. `EOR.W Dn,(d16,An)` behaves identically at 16-bit width.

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

As R0001-R0217: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

Every other EOR addressing-mode mechanism (Indexed, Absolute Short,
Absolute Long). Immediate-to-`<ea>` and PC-relative forms — permanently
out of scope. Every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND/
non-OR instruction family's own addressing-mode support. JMP, JSR. No
odd-address checking. No change to `am_machine_step`/`am_machine.c`/
`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No interrupts, DMA, bus
arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.L
Dn,(d8,An,Xn)` — Indexed's own establishment, the next of EOR's own
three remaining addressing-mode mechanisms, mirroring AND's own/OR's
own establishment pattern for this same mechanism. The choice is made
by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0218_CPU_Eor_Displacement_Byte_Word/
    ├── R0218_CPU_Eor_Displacement_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_di_semantics_bw.md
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
