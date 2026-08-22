# Release R0321
## CPU Address Error, data-access alignment — CCR/SR/extend slice

**Release ID:** R0321
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0321 is the data-access Address Error rollout campaign's eleventh
slice: MOVE to/from CCR/SR's own entire memory-form family plus
ADDX's/SUBX's own `-(Ay),-(Ax)` memory forms, CMPM's own `(Ay)+,
(Ax)+` forms, and UNLK's own single Memory pop - 32 handlers, 42 call
sites. This is the eighty-second Release executed under the CPU
Release Optimization Protocol.

---

# 2. Architectural Rationale

**MOVE SR's own existing privilege gate is correctly ordered before
the alignment check**: `handle_move_sr_ai` (and its siblings) call
`enforce_supervisor_or_raise_privilege_violation` (R0281) BEFORE
reading the source - confirmed by direct inspection, and exercised
by a test that sets Supervisor mode explicitly so the alignment trap,
not a privilege violation, is what actually fires. This is the same
"verify, don't assume" discipline this codebase has applied at every
release touching a handler with pre-existing gating logic.

**ADDX/SUBX's own `-(Ay),-(Ax)` and CMPM's own `(Ay)+,(Ax)+` forms
touch Memory on BOTH operand sides**: unlike the `Dy,Dx` register-
direct forms of the same mnemonics (untouched, no Memory access),
these Memory-form pairs read (or read-then-write) at TWO independently
computed addresses. Both are wrapped independently; an odd address on
EITHER side traps, confirmed by two separate tests (one exercising
the source side, one the destination side).

**No new mechanism**: reuses ADR-0011 unchanged.

**MOVEM's own 6 shared helpers are deliberately deferred**: their
function signature
(`movem_w_er_transfer(am_cpu_t*, am_memory_t*, uint16_t register_list,
uint32_t ea, uint32_t *out_final_ea)`) does not match the
`handle_*(am_cpu_t*, am_memory_t*, uint16_t opcode)` shape every
scripted conversion so far has assumed, and more importantly, a trap
occurring INSIDE the helper's own per-register loop must be signaled
back through the CALLING handler (which has its own `cpu->pc +=`
advance after the helper returns) - simply returning `AM_OK` from
inside the helper, as the established in-handler pattern does, would
let the caller overwrite the trap's own already-redirected `pc`. This
genuinely different propagation shape needs its own design
consideration (an `out_trapped` parameter threaded through the helper
AND up to all 28 calling handlers), deferred to a dedicated follow-up
Release rather than forced into this Release's own scripted batch.

**Zero regressions**: matching every prior wrapper-rollout Release,
the full `verify` target run immediately after the scripted
conversion - before any new test was written - found no pre-existing
test relying on odd-address tolerance for any of the 42 converted
call sites.

---

# 3. Engineering Goal

Extend the proven wrapper mechanism to MOVE to/from CCR/SR's own
entire memory-form family and to ADDX's/SUBX's/CMPM's own Memory-form
pairs and UNLK's own single pop, while correctly identifying and
deferring MOVEM's own genuinely different helper shape.

---

# 4. Scope

### Included

- Conversion of 32 handlers (MOVE to CCR: 9; MOVE to SR: 7 - privileged
  destination forms excluded from the count since `MOVE #imm,SR`/
  `MOVE Dn,SR` have no Memory access; MOVE from SR: 9; ADDX.W/L Memory
  form: 2; SUBX.W/L Memory form: 2; CMPM.W/L: 2; UNLK: 1) via the
  scripted mechanical transform, 42 call sites total
- New test file
  `tests/machine/test_cpu_address_error_ccr_sr_extend.c` (18 checks
  across 8 test functions)

### Excluded

- MOVEM's own 6 shared transfer-loop helpers (7 call sites,
  transitively affecting 28 opcode handlers) - deferred to a
  dedicated follow-up Release, per the architectural rationale above
- Byte-sized ADDX.B/SUBX.B/CMPM.B forms - included at word/long only
  per the established convention (byte forms exist too and are
  excluded from alignment checking, as always, since no alignment
  constraint applies to them)
- Every OTHER remaining word/long data-access call site in the
  codebase (the 7 MOVEM call sites plus the 21 ambiguous SP-relative
  sites) - continuing/pending rollout
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32`/`data_write16`/`data_write32` and
`am_cpu_raise_address_error` (R0311/R0310, reused verbatim).
`enforce_supervisor_or_raise_privilege_violation` (R0281, unchanged,
its own existing ordering confirmed correct relative to the new
alignment check).

---

# 6. Inputs

- The R0312 Gate 0 inventory, updated for R0313-R0320's own progress
- The existing `handle_move_ccr_*`/`handle_move_sr_*`/`handle_addx_*`/
  `handle_subx_*`/`handle_cmpm_*`/`handle_unlk` handler implementations
- The `movem_w_er_transfer`/`movem_w_re_transfer`/`movem_w_re_pd_
  transfer`/`movem_l_er_transfer`/`movem_l_re_transfer`/`movem_l_re_
  pd_transfer` helper signatures, inspected to confirm they do NOT
  match the scripted conversion's own function-signature assumption

---

# 7. Outputs

- 32 handlers correctly trap Address Error on an odd computed address
- `tests/machine/test_cpu_address_error_ccr_sr_extend.c` - 18 checks,
  all passing
- Zero regressions in the pre-existing suite
- A passing static check confirming no dynamic allocation was
  introduced
- An explicit, documented deferral of MOVEM's own 6 helpers to a
  dedicated follow-up Release

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (32 handlers converted to the wrapper pattern)

tests/machine/
    test_cpu_address_error_ccr_sr_extend.c   (NEW FILE, 18 checks)

CMakeLists.txt   (new test_cpu_address_error_ccr_sr_extend executable
                  + verify target wiring)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 18 new checks pass; all other
suites pass unchanged; `check_no_dynamic_allocation.sh` passes;
boundary-file diffs are empty; a dedicated test confirms MOVE ea,CCR
traps on an odd source; a dedicated test confirms MOVE ea,SR traps on
an odd source WHILE in Supervisor mode (proving the alignment check,
not a privilege violation, is what fires); a dedicated test confirms
MOVE SR,ea traps on an odd destination before any write; dedicated
tests confirm ADDX's own source-side trap and SUBX's own destination-
side trap; a dedicated test confirms CMPM's own trap leaves the
postincrement uncommitted; a dedicated test confirms UNLK traps on an
odd frame-pointer address; a dedicated test confirms even-address
non-interference.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_ccr_sr_extend`'s own 18
checks, all passing.

---

# 11. Validation

- **Host-Side Automated Validation:**
  `test_cpu_address_error_ccr_sr_extend` and the full regression
  suite, plus `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (MOVEM's own 6 helper signatures inspected
  directly and confirmed to require a different propagation design,
  BEFORE attempting the scripted conversion against them - the
  deferral decision was made proactively, not discovered as a script
  failure; Gate Model Policy: Sonnet throughout, per rule 11)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011; the
  MOVEM deferral is a scoping decision, not an architectural change)
- Gate 3 - Implementation Readiness (script reused unchanged from
  R0320, applied to six new handler-name prefixes; MOVE SR's own
  privilege-gate ordering verified by direct inspection before the
  corresponding test was written)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after conversion, zero
  regressions; all 18 new checks passed on the first run
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release.

---

# 14. Out of Scope

MOVEM's own 6 shared transfer-loop helpers (deferred, 7 call sites).
The 21 ambiguous SP-relative implicit push/pop sites (their own scope
decision still pending). Byte-access alignment. Raspberry Pi 4 /
bare-metal target work.

---

# 15. Next Release

MOVEM's own 6 shared helpers - the last piece of the campaign's own
disclosed 871-call-site scope. Requires a small design step (an
`out_trapped` output parameter threaded through each helper and its
own calling handlers) before the mechanical part can proceed.

---

# 16. Release Directory Structure

```
releases/
└── R0321_CPU_Address_Error_Data_Access_Ccr_Sr_Extend/
    ├── R0321_CPU_Address_Error_Data_Access_Ccr_Sr_Extend.md
    ├── specs/
    │   ├── data_access_alignment_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
