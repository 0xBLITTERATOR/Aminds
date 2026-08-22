# Release R0322
## CPU Address Error, data-access alignment — MOVEM slice, final

**Release ID:** R0322
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on Debian ARM64)
**Milestone:** CPU Architecture
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0322 closes the data-access Address Error rollout campaign's own
disclosed 871-call-site scope (R0311/ADR-0011): MOVEM's own 6 shared
transfer-loop helpers, 7 call sites, transitively fixing all 28 MOVEM
opcode handlers - the last piece deliberately deferred at R0321. This
is the eighty-third Release executed under the CPU Release
Optimization Protocol, and the twelfth and final slice of the
campaign.

---

# 2. Architectural Rationale

**A genuinely different trap-propagation shape, designed rather than
scripted**: every prior slice's own conversion reused the identical
in-handler idiom (`if (trapped) return AM_OK;` immediately after the
wrapped call, inside the SAME function that owns the `cpu->pc`
advance). MOVEM's own 6 helpers break this: the trap occurs inside
the helper's own per-register loop, but the `cpu->pc` advance lives
in the CALLING handler, which runs only after the helper returns.
R0321's own Gate 0 identified (by direct signature inspection, before
any code was written) that simply returning `AM_OK` from inside the
helper on a trap - mimicking the in-handler idiom verbatim - would
let the caller's own `cpu->pc += N;` silently execute AFTER the trap
had already redirected `cpu->pc` to the exception vector, corrupting
it. This Release's own solution: each helper gains a new `int
*out_trapped` output parameter, set on a trap before the helper
returns `AM_OK`; each of the 28 calling handlers is updated to check
this new parameter (via a newly-declared local `int trapped;`)
immediately after its own existing status check, returning `AM_OK`
before ever reaching its own `cpu->pc += N;` line.

**Proven on scratch copies first, both sides**: the helper-side
transform (6 functions, hand-edited given their distinct loop bodies)
and the caller-side transform (28 functions, scripted given their
100% uniform shape) were each proven correct on scratch copies before
touching the real file. The caller-side script's own first attempt
missed one handler (`handle_movem_w_er_pcdi`) because its own trailing
comment on the `return status;` line broke the script's single-line-
comment assumption - the SAME class of issue R0315 already fixed once
for the general wrapper script, now independently re-encountered and
fixed for this Release's own separate script, since the two scripts
share no code.

**`movem_l_re_pd_transfer`'s own two-write ordering preserved
exactly**: this helper performs TWO independent 16-bit writes per
register (low word at `ea+2` first, high word at `ea` second,
matching Musashi's own real write order, established at R0308). Both
writes are wrapped and checked independently - an odd address can, in
principle, cause either write to trap while the other already
succeeded, and the existing disclosed non-atomic partial-write policy
is preserved unchanged.

**A second R0284-class shell-quoting bug caught and fixed**: the new
`verify` target's own echo string initially read `"...MOVEM slice
(FINAL)..."` - the literal parenthesis broke the shell exactly as
R0284's own `<ea>` string did. Caught by the very first `verify` run
after the conversion and fixed before freezing, per this project's
own established discipline for this specific bug class.

**No new ADR**: reuses ADR-0011 unchanged - this Release designs a
propagation detail within the already-established wrapper mechanism,
not a new architectural decision.

**Zero regressions in every pre-existing test**: the full `verify`
target, including R0306's/R0307's/R0308's own original MOVEM test
suites, passes unchanged.

---

# 3. Engineering Goal

Close the campaign's own disclosed 871-call-site scope by converting
MOVEM's own 6 shared transfer-loop helpers, designing the necessary
trap-propagation mechanism for a shared-helper call shape.

---

# 4. Scope

### Included

- New `int *out_trapped` parameter on `movem_w_er_transfer`,
  `movem_w_re_transfer`, `movem_w_re_pd_transfer`,
  `movem_l_er_transfer`, `movem_l_re_transfer`, `movem_l_re_pd_
  transfer`
- Conversion of each helper's own internal `am_memory_read16/read32/
  write16/write32` call(s) to the corresponding `data_*` wrapper
- Update of all 28 calling `handle_movem_*` handlers to declare a
  local `trapped`, pass it through, and check it before their own pc
  advance
- New test file `tests/machine/test_cpu_address_error_movem.c` (12
  checks across 4 test functions)
- A shell-quoting fix in `CMakeLists.txt`'s own new echo string

### Excluded

- The 21 ambiguous SP-relative implicit push/pop sites (PEA/JSR/BSR/
  RTS/RTR/RTE/LINK) - a SEPARATE, still-open scope decision, never
  part of the 871-site count this Release closes
- Byte-sized accesses of any kind - MOVEM has no byte-sized form on
  real hardware, unaffected regardless
- Any change to `include/aminds/am_cpu.h`, `am_memory.h`/`.c`,
  `am_machine.c`/`.h`, `am_status.h` - zero diff, verified
- Raspberry Pi 4 / bare-metal target work of any kind

---

# 5. Dependencies

`data_read16`/`data_read32`/`data_write16`/`data_write32` and
`am_cpu_raise_address_error` (R0311/R0310, reused verbatim, zero
changes to their own signatures or behavior).

---

# 6. Inputs

- R0321's own explicit deferral note and the signature-inspection
  finding that motivated it
- The 6 helper functions' own existing bodies (`movem_w_er_transfer`
  and siblings, R0306-R0308)
- The 28 calling handlers' own existing bodies

---

# 7. Outputs

- MOVEM's own data-access alignment coverage is now 100% complete
  across every addressing mode, both directions, both sizes
- **The data-access Address Error rollout campaign's own disclosed
  871-call-site scope is now 100% COMPLETE**
- `tests/machine/test_cpu_address_error_movem.c` - 12 checks, all
  passing
- Zero regressions in the pre-existing suite, including MOVEM's own
  original R0306/R0307/R0308 test suites
- A passing static check confirming no dynamic allocation was
  introduced

---

# 8. Deliverables

```
src/machine/
    am_cpu.c        (6 helper signatures + bodies changed; 28 calling
                     handlers updated to check the new out_trapped
                     parameter)

tests/machine/
    test_cpu_address_error_movem.c   (NEW FILE, 12 checks)

CMakeLists.txt   (new test_cpu_address_error_movem executable + verify
                  target wiring; one shell-quoting fix)
```

---

# 9. Acceptance Criteria

Build succeeds warnings-as-errors; all 12 new checks pass; all other
suites pass unchanged, including R0306/R0307/R0308's own original
MOVEM suites; `check_no_dynamic_allocation.sh` passes; boundary-file
diffs are empty; a dedicated test confirms an odd STARTING address
traps before any register is transferred; a dedicated test confirms
the calling handler's own `pc` advance does NOT execute after the
helper's own trap (the central correctness property this Release
exists to establish); a positive-control test confirms `pc` DOES
advance when the entire transfer succeeds; a dedicated test confirms
the write-direction Predecrement form traps correctly with the same
caller-non-advance property; a dedicated test confirms the `.L` read
direction traps correctly.

---

# 10. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus `test_cpu_address_error_movem`'s own 12 checks,
all passing. Given `cpu->a[0] = 0x101` (odd) and a register list
selecting D0 and D1: `MOVEM.W (A0),D0-D1` traps with BOTH D0 and D1
completely unchanged, and `cpu->pc` loaded from vector 3's own handler
address - not advanced by the caller's own now-correctly-skipped
`cpu->pc += 4u;`.

---

# 11. Validation

- **Host-Side Automated Validation:** `test_cpu_address_error_movem`
  (see Section 9), the full regression suite (including MOVEM's own
  original R0306/R0307/R0308 suites), and
  `check_no_dynamic_allocation.sh`.
- **Bare-Metal Target Validation:** Not applicable - see
  `target/NOT_APPLICABLE.md`.

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- Gate 0 - Release Planning (the propagation design - an `out_trapped`
  parameter threaded through helper and callers - was decided here,
  continuing R0321's own deferral; Gate Model Policy: Sonnet
  throughout, per rule 11 - this Release designs a propagation detail
  within an established mechanism, not new architecture)
- Gate 1 - Specification Approval
- Gate 2 - Architecture Review (no new ADR - reuses ADR-0011)
- Gate 3 - Implementation Readiness (6 helpers hand-edited given their
  distinct bodies; 28 callers converted via a small dedicated script,
  proven on a scratch copy first - a trailing-comment regex mismatch
  on one handler was caught and fixed before the real file was
  touched)
- Gate 4 - Dual-Layer Validation (Host-Side satisfied; Target Not
  Applicable) - `verify` run immediately after the conversion; one
  shell-quoting bug (literal parentheses in a new echo string) was
  caught by this very run and fixed before the suite passed cleanly;
  all 12 new checks passed on the first run after the fix
- Gate 5 - Release Freeze

---

# 13. Freeze Conditions

As every prior Release, plus: confirmation that the campaign's own
871-call-site scope (R0312's own Gate 0 inventory) is fully closed.

---

# 14. Out of Scope

The 21 ambiguous SP-relative implicit push/pop sites (PEA/JSR/BSR/
RTS/RTR/RTE/LINK) - their own scope decision remains open,
deliberately separate from the 871-site campaign this Release closes.
Raspberry Pi 4 / bare-metal target work of any kind.

---

# 15. Next Release

Not fully prescribed by this document. The data-access Address Error
rollout campaign proper is complete. Standing candidates for the next
Release: the 21 ambiguous SP-relative sites' own scope decision (does
alignment checking extend to implicit stack pushes/pops, and if so,
how does the trap machinery's own SP-relative pushes avoid a
reentrancy question when THEY are the ones that could fault?), or
Interrupts/autovectoring (blocked until the Machine Timing milestone).

---

# 16. Release Directory Structure

```
releases/
└── R0322_CPU_Address_Error_Data_Access_Movem_Final/
    ├── R0322_CPU_Address_Error_Data_Access_Movem_Final.md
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
