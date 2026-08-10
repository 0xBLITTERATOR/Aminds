# Release R0016
## CPU Logical: AND.L/OR.L Dn,Dn

**Release ID:** R0016
**Status:** FROZEN (2026-08-10 — Host-Side validation confirmed on Debian ARM64/UTM)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0016 decodes and executes AND.L Dn,Dn and OR.L Dn,Dn — the first
Logical-family instructions, following Francesco's deliberate choice
to proceed with the simpler instruction family after ADD/SUB/CMP's
completion (R0015), rather than the architecturally-richer Bcc this
session's own earlier recommendation had favored.

Gate-0 research (a ground-truth 68000 decode table, cross-checked
against direct per-instruction fetches) surfaced a real scope
correction: EOR, originally implied alongside AND/OR, has no forward
form at all and reverses the source/destination register roles every
other two-operand instruction uses. This is a genuinely new mechanism,
deferred to its own future Release rather than bundled here - see
Section 2.

It continues the Roadmap's CPU Architecture milestone with a new
instruction family, building on the two-operand mechanism (MOVE/ADD/
SUB/CMP) and the fixed-CCR-shape mechanism (CLR.L/NOT.L/SWAP, R0006).

---

# 2. Architectural Rationale

The dispatch mechanism (ADR-0007) is untouched: two more table rows.
**No new ADR is introduced** — the 11th consecutive Release reaching
this determination. AND.L/OR.L combine two already-proven idioms
(two-operand read-and-write-back; fixed V/C-clear CCR shape) with no
new interaction between them. See `docs/README.md`.

**EOR deliberately deferred, not bundled**: research this session
(ground-truth decode-table entries, a direct fetch confirming "Source
XOR Destination -> Destination" with `Dn` as source) found EOR has no
forward form - `EOR Dn,<ea>` is its only form, and for the `Dn,Dn`
case this **reverses the register roles** relative to MOVE/ADD/SUB/CMP
(bits 11-9 = source, not destination). This is isolated to its own
future Release, mirroring how ADD.L/SUB.L/CMP.L were each isolated for
introducing their own new mechanism. A related finding - a
documentation imprecision in R0012's frozen `test_cpu_cmp.c` (opcode
`0xB100`, labeled "CMPM's territory" but actually EOR.B Dn,Dn's real
future opcode) - is recorded in `specs/logical_semantics.md` for that
future Release, not acted on here.

Two new test files (`test_cpu_and.c`, `test_cpu_or.c`), one per
mnemonic, mirroring R0006's `test_cpu_clr.c`/`test_cpu_not.c`/
`test_cpu_swap.c` precedent for a bundled Release.

---

# 3. Engineering Goal

Extend the opcode dispatch table with two handlers that correctly AND/
OR one data register into another — computing N/Z from the result,
unconditionally clearing V/C, leaving X untouched — while correctly
excluding the adjacent MULU.W/DIVU.W opmode territory.

---

# 4. Scope

### Included

- `AM_CPU_OPCODE_AND_L_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_L_DN_DN_MASK`/`MATCH` — public constants
- `handle_and_l_dn_dn`, `handle_or_l_dn_dn` — two new private handlers
- Two new table rows in `k_opcode_table`
- Host-Side Automated Validation: two new files,
  `tests/machine/test_cpu_and.c` (34 checks) and
  `tests/machine/test_cpu_or.c` (34 checks)

### Excluded

- **EOR** (deliberately deferred - see Section 2 and
  `specs/logical_semantics.md`)
- AND.B/W, OR.B/W — natural "second waves" for a future Release
- ANDI/ORI/EORI (immediate forms)
- MULU/MULS, DIVU/DIVS (the adjacent opmode-011/111 instruction
  families)
- Any memory-addressing-mode form of AND/OR — Dn-direct only, both
  sides
- Odd-`pc` (Address Error) checking — unchanged posture
- Any change to `am_machine_step`, `am_machine.c`, or `am_machine.h`
  — zero diff, re-verified
- Interrupts, DMA, bus arbitration/contention, cycle-accurate timing
- The historical Amiga memory map
- A Machine Bus abstraction (ADR-0005's scope unchanged)
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

R0015 (frozen) — the dispatch table (ADR-0007) and the completed ADD/
SUB/CMP arithmetic trio. R0006 (frozen) — the fixed-CCR-shape pattern
(CLR.L/NOT.L/SWAP) reused directly for AND.L/OR.L's own CCR effects.

---

# 6. Inputs

- Aminds Development Manifest v1.3
- Aminds Strategic Roadmap v1.3
- A ground-truth MC68000 decode table (a working simulator's own
  instruction-decode entries) and direct per-instruction fetches,
  used to verify AND/OR's encoding and EOR's genuine asymmetry rather
  than assuming symmetry from surface similarity
- Motorola MC68000 Family Programmer's Reference Manual (Authorized
  Technical Ground Truth, Manifest Sec 4.3.1)

---

# 7. Outputs

- Two new table entries correctly decoding AND.L Dn,Dn and OR.L Dn,Dn,
  including the fixed V/C-clear CCR computation and the MULU.W/DIVU.W
  exclusions
- Two new test files, 68 checks total (780 across all fourteen suites)
- All twelve prior test files (including `test_cpu_cmp.c`) requiring
  zero source edits
- A passing static check confirming no dynamic allocation was
  introduced
- A documented, precise record of the EOR-deferral reasoning and the
  related `test_cpu_cmp.c` documentation finding, for the future EOR
  Release's own Gate 0

---

# 8. Deliverables

```
include/aminds/
    am_cpu.h      (add AND_L_DN_DN / OR_L_DN_DN opcode constants)

src/machine/
    am_cpu.c      (add handle_and_l_dn_dn, handle_or_l_dn_dn, 2 table rows)

tests/machine/
    test_cpu_and.c   (new file, 34 checks)
    test_cpu_or.c    (new file, 34 checks)
```

No new ADR. `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and all twelve pre-R0016 test files
(including `test_cpu_cmp.c`) are explicitly NOT in this list.

---

# 9. Acceptance Criteria

R0016 is considered complete when:

- `aminds_machine` and all fourteen test executables build
  successfully under the same warnings-as-errors configuration
  established in R0001;
- every check in `test_cpu_and` and `test_cpu_or` (34 each, 68 total)
  passes;
- all twelve prior test suites continue to pass unchanged, including
  `test_cpu_cmp.c`'s own opcode-`0xB100` regression (still correctly
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - this Release does not implement
  EOR);
- `git diff --stat` on all twelve pre-R0016 test files shows zero
  changes;
- `check_no_dynamic_allocation.sh` passes;
- R0001's own `verify_repository.sh` and `amcheck` continue to pass
  unchanged;
- `git diff` on `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
  `include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
  `src/machine/am_memory.c` is empty;
- the same-register case (`AND.L D3,D3`/`OR.L D3,D3`) is confirmed to
  leave the value numerically unchanged while still recomputing flags
  from a poisoned starting `sr`.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints the results of
R0001's through R0015's checks, `test_cpu_and`'s and `test_cpu_or`'s
34-check suites each, and the static allocation check — all passing
(780 total). Given `D1 = 0xFF00FF00` and `D0 = 0x0FF00FF0`, `AND.L
D0,D1` sets `D1 = 0x0F000F00` with `V=0, C=0` (always); `OR.L D0,D1`
(same operands) sets `D1 = 0xFFF0FFF0`, same fixed `V=0, C=0`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_and` and `test_cpu_or`
  (see Section 9) and the full regression suite, plus
  `check_no_dynamic_allocation.sh`.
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

As R0001-R0015: all acceptance criteria satisfied, validation evidence
recorded, documentation updated, all deliverables committed.

---

# 14. Out of Scope

EOR (deferred - see Section 2). AND.B/W, OR.B/W. ANDI/ORI/EORI. MULU/
MULS, DIVU/DIVS. No memory-addressing forms of AND/OR. No odd-address
checking. No change to
`am_machine_step`/`am_machine.c`/`am_machine.h`. No interrupts, DMA,
bus arbitration, or cycle timing. No historical Amiga memory map. No
Machine Bus. No Raspberry Pi 4 / bare-metal target work.

---

# 15. Next Release

Not prescribed by this document. Strongly indicated by this Release's
own findings: **EOR.L Dn,Dn**, isolated given its reversed-role
mechanism, with the `test_cpu_cmp.c` documentation correction folded
into that Release's own Gate 0 work (see `specs/logical_semantics.md`).
Also viable: AND.B/W and OR.B/W (the byte/word "second wave," mirroring
MOVE/ADD/SUB/CMP's own pattern); or the deferred Raspberry Pi 4
Platform Bring-Up once the ordered hardware arrives. The choice is
made by that Release's own Research and Release Planning.

---

# 16. Release Directory Structure

Follows the Manifest's Standard Release Directory Structure (Sec 30.2),
as in R0001-R0015:

```
releases/
└── R0016_CPU_Logical_And_Or_Long/
    ├── R0016_CPU_Logical_And_Or_Long.md   (this document)
    ├── specs/
    │   ├── logical_semantics.md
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
