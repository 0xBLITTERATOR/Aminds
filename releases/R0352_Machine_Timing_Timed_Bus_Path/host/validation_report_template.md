# R0352 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 3 — Acceptance Test Definition and Implementation. The numbers
below are Gate-4-style measurements taken by the implementing session so
that Gate 4 has something to reproduce rather than something to
discover; **Gate 4 itself remains a separate, explicit step**, and this
Release is NOT frozen (Gate 5 is separate again).
**Model in force:** Opus, via the `gate-new-mechanism-implementation`
subagent — the model decision both Gate 2 passes recorded (P2-R1). No
fallback was observed or engaged.

## Build

```
$ rm -rf build_g3
$ cmake -S . -B build_g3 -DCMAKE_BUILD_TYPE=Debug     # rc 0
$ cmake --build build_g3 --target verify              # rc 0
```

- **0 `warning:` lines, 0 `error:` lines** (in the `verify` output and
  in `verify_repository.sh`'s own nested `build_verify_*.log` files).
- **23,659 `[PASS]` lines.**
- **0 `[FAIL]` lines.**
- **117 suite "ALL CHECKS PASSED" banners** (116 before, plus the new
  suite).

### The count reconciles exactly

```
23,523   R0351's frozen baseline
  + 124  tests/machine/test_machine_timed_bus.c            (new suite)
  +   2  tests/machine/test_machine_skeleton.c             (22 -> 24 checks)
  +   8  tests/machine/test_timing_master_clock.c          (127 -> 135 checks)
  +   2  tests/check_bus_discipline.sh                     (new script)
-------
23,659
```

### First-run result

The new suite's checks **all passed on the first run**, with no
assertion corrected afterwards. Two failures did occur, both in the
revised `test_timing_master_clock.c` and both genuine test-authoring
bugs in this Release's own new code, recorded rather than silently
corrected — see `tests/README.md` and `docs/README.md`.

## Gate-4 scan 1 — every published `n` is EVEN (ADR-0015 Decision 5(ii))

Run over `src/machine/am_cpu.c`, which is at zero diff. The scan is a
regex extraction of every timing constant in the file:

```
$ python3 - <<'PY'
import re
src = open('src/machine/am_cpu.c').read()
cells  = re.findall(r'static const am_cpu_timing_cell_t\s+(\w+)\s*=\s*\{\s*(\d+)u?\s*,\s*(\d+)u?\s*,\s*(\d+)u?\s*\}', src)
coeffs = re.findall(r'static const am_cpu_movem_timing_t\s+(\w+)\s*=\s*\{' + r'\s*(\d+)u?\s*,'*5 + r'\s*(\d+)u?\s*\}', src)
odd = [(n,int(v)) for n,v,_,_ in cells if int(v)%2]
odd += [(c[0]+f, int(c[i])) for c in coeffs for i,f in ((1,'.n_base'),(2,'.n_per')) if int(c[i])%2]
print(len(cells), len(coeffs), odd)
PY
980 50 []
```

- 980 plain `n(r/w)` constants — the complete set (`grep -c "static
  const am_cpu_timing_cell_t"` = 980, so nothing escaped the regex).
- 50 coefficient-form constants (`am_cpu_movem_timing_t`, shared by
  MOVEM and by MULU/MULS), contributing 100 `n` coefficients: both
  `n_base` and `n_per` must be even for `n_base + n_per * count` to be
  even at EVERY count.
- **1,080 even-ness assertions, 0 odd values.**
- The Table 8-7 register formula is covered separately, because its
  constants are `#define`s: base 6 (byte/word) and 8 (long),
  per-count 2 — checked exhaustively over base x count 0..63,
  **128 cases, 0 violations**.

## Gate-4 scan 2 — every published cell satisfies `4*(r+w) <= n`

Same extraction, same coverage:

- **1,080 invariant assertions, 0 violations** (980 plain cells, plus
  base and per pairs of all 50 coefficient constants — checked
  coefficient-wise, which proves the invariant at every register count).
- The Table 8-7 formula: `4*(1+0) = 4 <= 6`, the smallest base, at every
  count.

**The invariant is TIGHT, not vacuous.** The extreme margin is exactly
`0` — cells such as `k_timing_unlk` `12(3/0)` and the whole
`k_timing_tst_w_*` family sit precisely at `4*(r+w) == n`. That matters:
it means the X-C6 branch is reachable exactly when a model execution
performs MORE real word cycles than the documented `r + w`, and the
existing access-count harness already establishes that this happens only
for a Group-0-consumed execution's pre-fault cycles. The zero-remainder
branch therefore cannot silently absorb a non-trapped divergence, which
is precisely the guarantee Decision 5(iii) asked for.

### On composed cells

Many published values are formed at publication time as a sum of an
instruction's base cell and a Table 8-1 effective-address cell, so they
are not themselves constants. No separate scan is needed, and this is an
argument rather than an omission: **both properties are closed under
addition.** A sum of even numbers is even; and if `4*(r_i + w_i) <= n_i`
holds for each summand then `4*(Sum r + Sum w) <= Sum n`. Verifying the
atoms verifies every composition of them.

## Structural checks (ADR-0015 Decision 13)

```
$ bash tests/check_bus_discipline.sh
  [PASS] am_cpu.c contains zero calls to am_memory_storage_* ...
  [PASS] am_chipset.c contains zero references to am_cpu ...
```

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h src/machine/am_cpu.c \
      include/aminds/am_status.h include/aminds/am_timing.h \
      src/machine/am_timing.c src/hal src/bootstrap docs .claude \
      MACHINE_TIMING_MILESTONE_STATE.md tests/verify_repository.sh \
      tests/check_no_dynamic_allocation.sh
(empty)
$ git diff --stat -- 'tests/machine/test_cpu_*.c'
(empty)
$ git status --porcelain -- releases
(empty at the time of the check; this folder's own new documents are
 the expected addition)
```

Confirmed empty, `include/aminds/am_cpu.h` and `src/machine/am_cpu.c`
included. Expected non-empty: `am_memory.*`, `am_machine.*`,
`am_chipset.*`, `am_bus.*` (new), `test_machine_skeleton.c`,
`test_timing_master_clock.c`, `CMakeLists.txt`, the new suite, the new
script, and this Release folder.

## Out-of-scope observation, unchanged

`CLAUDE.md` remains modified on disk from the same out-of-scope process
noted at R0328–R0351's own Gate 4 — the Machine Timing design-phase
model-override text, written during the milestone opening and never
committed. **Not touched by this Release, not reverted, and not bundled
into its commits.** (`.claude/settings.json` is no longer modified: the
milestone state file records the design-phase pin being removed from
disk at Gate 2's close.)

## Result

**Gate 3 PASS at the host-testing layer.** The timed bus path is
implemented and its eleven acceptance behaviours hold, including every
normative number ADR-0015 Decision 4 declared binding. Bare-Metal Target
Validation is Not Applicable. **Gate 4 and Gate 5 remain separate,
explicit steps and are not performed here.**
