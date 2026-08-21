# Release R0217
## CPU Eor: Displacement

**Release ID:** R0217
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0217 decodes and executes `EOR.L Dn,(d16,An)` — EOR's own FOURTH
addressing-mode mechanism, Displacement, its own only direction,
mirroring AND's own R0157/OR's own R0190 write-direction establishment
pattern at this same mechanism. EOR has no separate read-direction
Displacement Release to also implement, per its own established
single-direction shape.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: one more table row.
`MATCH = 0xB1A8`, from EOR.L Dn,(An)'s own `0xB190` (R0211) via the
`+0x18` ea-mode step (three mode-field steps of `+0x08` each, `010` →
`101`) — re-derived fresh from EOR's own actual `0xB190` base value,
cross-checked by direct bit assembly (`1011 000 110 101 000 =
0xB1A8`).

**No new ADR is introduced.**

*** GENUINELY NEW FALLIBLE-OPERATION COUNT, CONFIRMED BY DIRECT
INSPECTION OF AND'S OWN `handle_and_l_dn_di` BEFORE WRITING ANY CODE:
*** EXTENSION-WORD-FIRST READ-MODIFY-WRITE. The 16-bit displacement
extension word is read FIRST (fallible operation #1), the effective
address is computed (`An + sign_extend(displacement)`, no fallible
operation), THEN the destination is read (fallible operation #2) and
written (fallible operation #3) at that SAME computed address. THREE
FALLIBLE MEMORY OPERATIONS — the first time EOR's own `<ea>` phase has
exceeded R0211's own established TWO (destination read, destination
write), because Displacement is the first EOR mechanism with an
extension word at all. This is not a new structural shape beyond what
AND/OR already established at their own equivalent Release — EOR
simply inherits the same three-operation ordering, combined with its
own already-proven reversed-role read-modify-write.

CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. No A7
exception (Displacement has no auto-modify side effect at all, so
there is nothing to correct for stack alignment — same finding as
AND's/OR's own equivalent Release). `pc += 4` (opcode word + one
16-bit displacement extension word, versus the `+= 2` every prior EOR
mechanism used).

`tests/machine/test_cpu_eor.c` is **extended in place** with 23 new
tests, mirroring AND's own R0157 test template (the write-direction
Displacement establishment) with EOR's own reversed roles substituted
throughout. Unlike AND's own template, this Release drops the
"does-not-misdecode-di-dn-shape" and "does-not-misdecode-opmode-011-
shaped-opcode" checks (no EOR equivalent) and adds the CMPA-shaped/
CMPM-shaped regression checks EOR's own R0211-R0216 already
established.

**One test-authoring bug caught and fixed during Gate 4**: the
`repeated_n_times_is_reproducible` test initially asserted the
post-loop memory value would settle to `0x00` after four repeated
EORs, copying the cancellation framing from Postincrement's/
Predecrement's own equivalent tests — but Displacement addressing has
NO auto-modify side effect, so all four instructions in the loop
target the exact SAME fixed address, unlike Postincrement's/
Predecrement's own walking-address loops. An EVEN count (4) of XORs
against the same fixed source value cancels back to the ORIGINAL
value (`0xFF`), not zero. Caught on the first test run and corrected
before freeze.

---

# 3. Engineering Goal

Extend the opcode dispatch table with a handler that reads a 16-bit
displacement extension word, computes a sign-extended effective
address from a base address register plus that displacement, reads a
32-bit value from that address, XORs it with a source data register,
and writes the result back to that same address — correctly advancing
`pc` by 4 and leaving `cpu` completely unmodified on any of the three
possible read/write failures.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_L_DN_DI_MASK`/`MATCH` — public constants
- `handle_eor_l_dn_di` — one new private handler, reusing
  `am_memory_read16`/`read32`/`write32`/`read_address_register`
  unchanged
- One new table row in `k_opcode_table` (now three hundred and
  seventy-four entries)
- Host-Side Automated Validation: 23 new tests / 45 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- `EOR.B/W Dn,(d16,An)` (the byte/word wave)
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

R0211 (frozen) — the EOR.L Dn,(An) read-modify-write-at-`<ea>` shape
and MATCH-derivation base value, extended via mode substitution.
R0156/R0157 (frozen, AND) and R0189/R0190 (frozen, OR) — the
Displacement read/write-direction establishment pattern at the
structural level, including the extension-word-first three-operation
ordering. R0017 (frozen) — the pre-existing `CMPA_L_SHAPE`/
`CMPM_L_SHAPE` regression constants this Release's own non-collision
tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0157/R0190 `AND_L_DN_DI`/
  `OR_L_DN_DI` blocks and `src/machine/am_cpu.c`'s own
  `handle_and_l_dn_di` — the extension-word-first template, confirmed
  by direct inspection this Release
- `tests/machine/test_cpu_and.c`'s own R0157 test block — the direct
  structural template for this Release's own 23 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- One new table entry correctly decoding `EOR.L Dn,(d16,An)`,
  including A7 aliasing confirmed in both privilege modes,
  sign-extension of negative displacements, and non-collision against
  `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)` (R0211), the CMPA.L-shaped
  opcode, and the CMPM.L-shaped opcode
- `tests/machine/test_cpu_eor.c` extended with 23 new tests / 45 new
  checks (545 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Displacement mechanism is now open at `.L` size

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_L_DN_DI opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_l_dn_di, 1 table row)

tests/machine/
    test_cpu_eor.c   (eor_l_dn_di_opcode() helper, 23 new test
                       functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0217 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0217 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (545 checks, including R0017's/R0018's/
  R0211's-R0216's own 500 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0217 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged;
- the base address register is confirmed completely unchanged (no
  auto-modify);
- negative displacement sign-extension is confirmed;
- A7 aliasing is confirmed at the destination role, in both privilege
  modes;
- all THREE independent failure points are confirmed (extension-word
  read, destination read, destination write), with the shared-bounds-
  check finding explicitly recorded for the destination read/write
  pair;
- non-collision against `EOR.L Dn,Dn` (R0017), `EOR.L Dn,(An)`
  (R0211), the CMPA.L-shaped opcode, and the CMPM.L-shaped opcode is
  confirmed.

---

# 10. Observable Result

Given `EOR.L D1,(8,A0)` at `pc=0x10` with `A0=0x100`,
`D1=0xFF00FF00`, and the long value `0xFFFF0000` stored at address
`0x108`, memory at `0x108` becomes `0x00FFFF00` (the old memory value
XORed with D1), the memory at `0x100` (A0 alone) is untouched, D1 and
A0 are both unchanged, and `pc` advances by exactly 4.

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
  Target Not Applicable to this Release; one test-authoring bug caught
  and fixed — see Section 2)
- Gate 5 — Release Freeze

---

# 13. Freeze Conditions

As R0001-R0216: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

`EOR.B/W Dn,(d16,An)` (byte/word wave). Every other EOR addressing-mode
mechanism (Indexed, Absolute Short, Absolute Long). Immediate-to-`<ea>`
and PC-relative forms — permanently out of scope. Every other non-
MOVE/non-ADD/non-SUB/non-CMP/non-AND/non-OR instruction family's own
addressing-mode support. JMP, JSR. No odd-address checking. No change
to `am_machine_step`/`am_machine.c`/`am_machine.h`/`am_memory.*`/
`src/hal/rpi4/`. No interrupts, DMA, bus arbitration, or cycle timing.
No historical Amiga memory map. No Machine Bus. No Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.B/W
Dn,(d16,An)` — Displacement's own byte/word wave, expected to close
EOR's own Displacement mechanism entirely (a single Release, since EOR
has no write-direction mirror to split against). The choice is made by
that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0217_CPU_Eor_Displacement/
    ├── R0217_CPU_Eor_Displacement.md   (this document)
    ├── specs/
    │   ├── eor_dn_di_semantics.md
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
