# Release R0222
## CPU Eor: Absolute Short — Byte/Word

**Release ID:** R0222
**Status:** FROZEN (2026-08-21 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0222 decodes and executes `EOR.B Dn,(xxx).W` and `EOR.W Dn,(xxx).W` —
the byte/word wave completing EOR's own SIXTH addressing-mode
mechanism, Absolute Short, opened at R0221's own `.L` form. Mirroring
AND's own R0167 write-direction establishment pattern, this single
Release closes Absolute Short for EOR ENTIRELY (versus AND's/OR's own
four Releases apiece at this mechanism). This is EOR's own
second-to-last Release before its entire addressing-mode surface
completes — only Absolute Long remains.

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
`AM_CPU_OPCODE_EOR_B_DN_AW_MATCH = 0xB138` and
`AM_CPU_OPCODE_EOR_W_DN_AW_MATCH = 0xB178`, derived from R0212's own
`EOR_B_DN_AI_MATCH = 0xB110`/`EOR_W_DN_AI_MATCH = 0xB150` via the same
`+0x28` ea-mode step R0221 used at `.L`, re-derived fresh and
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_AW_MATCH = 0xC138`/
`AM_CPU_OPCODE_AND_W_DN_AW_MATCH = 0xC178` (R0167) for the arithmetic
step shape. Same `0xF1FF` MASK shape as R0221 (re-confirmed at
byte/word width too — not assumed to revert to `0xF1F8`).

**No new ADR is introduced.**

This Release combines two already-proven idioms: R0221's own
no-base-register address computation, and AND's/OR's own narrow-width
write-direction idiom. `handle_eor_b_dn_aw`/`handle_eor_w_dn_aw` read
the 16-bit extension word, sign-extend it to the effective address (no
register read at all, at any size), read the narrow value there, XOR
it with the low-order byte/word of the source data register, and write
the result back. NO A7 exception at either size, by construction — no
register operand exists at all, the same finding R0221's own `.L` size
established.

`tests/machine/test_cpu_eor.c` is **extended in place** with 41 new
tests (20 byte + 21 word, mirroring AND's own R0167 test template with
EOR's own reversed roles and adjacency hazards substituted throughout
— dropping AND's own "does-not-misdecode-aw-dn-shape" and
"does-not-misdecode-opmode-011-shaped" checks, which have no EOR
equivalent, and adding EOR's own established `does_not_misdecode_
l_dn_aw_shape`/`dn_ai_shape`/`dn_dn_shape`/`cmpa_shaped`/`cmpm_shaped`
checks instead). Both `repeated_n_times_is_reproducible` tests confirm
the fixed-address property trivially — since Absolute Short has no
register operand at all, every loop iteration necessarily targets the
same fixed address.

All 41 new tests passed on the first full build/test run — zero
test-authoring bugs.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that read a 16-bit
extension word, sign-extend it to a full 32-bit absolute address (no
register read at all), read an 8-bit or 16-bit value from that
address, XOR it with the corresponding low-order bits of a source data
register, and write the result back — correctly advancing `pc` by 4
and leaving `cpu` completely unmodified on any of the three possible
read/write failures, at either size.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_EOR_B_DN_AW_MASK`/`MATCH` and
  `AM_CPU_OPCODE_EOR_W_DN_AW_MASK`/`MATCH` — public constants
  (`MASK = 0xF1FF` at both sizes)
- `handle_eor_b_dn_aw`, `handle_eor_w_dn_aw` — two new private
  handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16` unchanged, with NO
  `read_address_register` call at either size
- Two new table rows in `k_opcode_table` (now three hundred and
  eighty-two entries)
- Host-Side Automated Validation: 41 new tests / 77 new checks added
  to `tests/machine/test_cpu_eor.c` (extended, not forked)

### Excluded

- EOR's own Absolute Long mechanism — the LAST remaining EOR
  addressing-mode mechanism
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

R0221 (frozen) — the EOR.L Dn,(xxx).W no-base-register address
computation and MASK/MATCH-derivation base value, extended via opmode
substitution. R0212 (frozen) — the EOR.B/W Dn,(An) MATCH base values
this Release's own byte/word matches are derived from. R0167 (frozen,
AND) — the Absolute Short byte/word write-direction establishment
pattern. R0017/R0018 (frozen) — the pre-existing `CMPA_L_SHAPE`/
`CMPM_B_SHAPE`/`CMPM_W_SHAPE` regression constants this Release's own
non-collision tests check against.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- `include/aminds/am_cpu.h`'s own R0221 `EOR_L_DN_AW` block and
  `src/machine/am_cpu.c`'s own `handle_eor_l_dn_aw` — the
  no-base-register template extended by this Release
- `include/aminds/am_cpu.h`'s own R0167 `AND` byte/word Absolute Short
  write-direction block — the narrow-width partial-write idiom
  template
- `tests/machine/test_cpu_and.c`'s own R0167 test block — the direct
  structural template for this Release's own 41 new tests, adapted for
  EOR's reversed roles and single-direction shape

---

# 7. Outputs

- Two new table entries correctly decoding `EOR.B Dn,(xxx).W` and
  `EOR.W Dn,(xxx).W`, including sign-extension confirmed at both
  sizes, and non-collision against `EOR.L Dn,(xxx).W` (R0221), `EOR.L/
  B/W Dn,(An)` (R0211/R0212), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped
  opcode, and the CMPM.B/W-shaped opcodes
- `tests/machine/test_cpu_eor.c` extended with 41 new tests / 77 new
  checks (895 total in this suite)
- All other prior test files requiring zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- EOR's own Absolute Short mechanism is now CLOSED ENTIRELY — in just
  two Releases (R0221-R0222), versus AND's/OR's own four apiece

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add EOR_B_DN_AW, EOR_W_DN_AW opcode constants)

src/machine/
    am_cpu.c      (add handle_eor_b_dn_aw, handle_eor_w_dn_aw, 2 table rows)

tests/machine/
    test_cpu_eor.c   (eor_b_dn_aw_opcode()/eor_w_dn_aw_opcode() helpers,
                       41 new test functions, updated main())
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, and every other pre-R0222 test file are explicitly
NOT in this list.

---

# 9. Acceptance Criteria

R0222 is considered complete when:

- `aminds_machine` and all twenty test executables build successfully
  under the same warnings-as-errors configuration established in
  R0001;
- every check in `test_cpu_eor` (895 checks, including R0017's/R0018's/
  R0211's-R0221's own 818 unchanged) passes;
- all other prior test suites continue to pass unchanged;
- `git diff --stat` on every other pre-R0222 test file shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, and
  `CMakeLists.txt` is empty;
- the source register is confirmed completely unchanged at both sizes;
- every A register is confirmed completely untouched at both sizes —
  no register operand at all;
- sign-extension of a high 16-bit extension word to an out-of-range
  address is confirmed to fail cleanly at both sizes;
- all THREE independent failure points are confirmed at both sizes
  (extension-word read, destination read, destination write), with
  the shared-bounds-check finding explicitly recorded;
- non-collision against `EOR.L Dn,(xxx).W` (R0221), `EOR.L Dn,(An)`
  (R0211), `EOR.L Dn,Dn` (R0017), the CMPA.L-shaped opcode, and the
  CMPM.B/W-shaped opcodes is confirmed.

---

# 10. Observable Result

Given `EOR.B D1,(0x0100).W` at `pc=0x10` with `D1=0xFF`, and the byte
value `0x0F` stored at address `0x100`, memory at `0x100` becomes
`0xF0` (the old memory byte XORed with D1's own low byte), D1 itself
is unchanged, no address register is touched (none exists in this
instruction at all), and `pc` advances by exactly 4. `EOR.W
Dn,(xxx).W` behaves identically at 16-bit width.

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

As R0001-R0221: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

EOR's own Absolute Long mechanism — the LAST remaining EOR
addressing-mode mechanism. Immediate-to-`<ea>` and PC-relative forms —
permanently out of scope. Every other non-MOVE/non-ADD/non-SUB/non-CMP/
non-AND/non-OR instruction family's own addressing-mode support. JMP,
JSR. No odd-address checking. No change to `am_machine_step`/
`am_machine.c`/`am_machine.h`/`am_memory.*`/`src/hal/rpi4/`. No
interrupts, DMA, bus arbitration, or cycle timing. No historical Amiga
memory map. No Machine Bus. No Raspberry Pi 4 / bare-metal target
work.

---

# 15. Next Release

Not prescribed by this document. The natural candidate is `EOR.L
Dn,(xxx).L` — Absolute Long's own establishment, EOR's own SEVENTH and
FINAL addressing-mode mechanism, mirroring AND's own R0169
establishment pattern for this same mechanism. Once its own byte/word
wave also closes, EOR's own entire addressing-mode surface will be
100% COMPLETE. The choice is made by that Release's own Research and
Release Planning.

---

# 16. Release Directory Structure

```
releases/
└── R0222_CPU_Eor_Absolute_Short_Byte_Word/
    ├── R0222_CPU_Eor_Absolute_Short_Byte_Word.md   (this document)
    ├── specs/
    │   ├── eor_dn_aw_semantics_bw.md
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
