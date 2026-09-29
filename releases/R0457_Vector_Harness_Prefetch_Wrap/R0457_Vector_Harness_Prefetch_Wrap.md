# R0457 — The flat-memory harness wraps the opcode read: MCL68, the reference vectors and the frame instrument measure the CPU again

> *(R0502, 2026-09-29 — the Frozen Reference disposition sweep, Roadmap v2.0 §9B step (1): the status line below (*Gate 5 on merge*) is stale: the merge happened — `bfb4a180`; `release/r0457-vector-harness-prefetch-wrap` is merged into `main`; `HISTORICAL_BOOT_MILESTONE_STATE.md` :401 records **FROZEN 2026-09-11**. **Disposition: FROZEN 2026-09-11.** No other line is edited.)*

**Status:** Gates 0–4 (host) complete on `release/r0457-vector-harness-prefetch-wrap`;
Gate 5 on merge. Opened 2026-09-11.
- **Model:** Opus 5, the main session. The Gate Model Policy's default
  for a proven-pattern release is Sonnet. This release ran on the model
  already in force in the session, which is not an escalation of the
  policy's verdict: it is recorded here under rule 14.
- **No ADR.** The machine model, `src/`, the target image and every
  boundary are unchanged. Only test instruments change.

## Why this release exists (§28.3)

Francesco asked for the results of the external oracles (2026-09-11). To
answer with a current number, the session re-ran SingleStepTests/m68000 on
today's `main`. It read **32 of 317,500 cases** agreeing on all five fields,
against 254,887 at R0402. Even NOP disagreed in every case.

**The cause is an instrument defect, not a CPU regression:**
- `tests/vectors/vecmem.c` gives three instruments the whole 24-bit space
  as flat RAM. It does so by `--wrap` on the six timed accessors:
  `am68k_vectors`, `am68k_frames`, and `test_mcl68_suite`, which runs in
  `verify`.
- R0425 (ADR-0035) added a seventh accessor the CPU calls for every
  opcode: `am_memory_prefetch_read16`. Nobody wrapped it.
- Every opcode therefore came from the Amiga 500's map instead of the
  seeded array: $0000 outside chip RAM, which is a legal `ORI.B #imm,D0`.
  NOP read d0 |= $B0, N set, 8 cycles and PC + 4: exactly `ORI.B` with the
  next word as its immediate.
- R0367's own Gate 0 had measured this failure (NOP at 6 % with the map in
  the way). It came back silently because nothing tied the wrap list to
  the accessors the CPU calls.

**The consequence in `verify`:**
- `test_mcl68_suite` slid through `ORI.B` from $400 to a $FFFF word inside
  the image at $191C: 1,351 instructions, exactly 4 bytes each.
- Its SIMHALT branch printed "[PASS] the ENTIRE MCL68 suite passed", and
  it bypassed the frontier check.
- **So MCL68 has passed vacuously in `verify` from R0425 to today.** The
  real suite needs 1,611,724 instructions to reach `ALL_DONE`.

**Why a release:** §28.3, "new acceptance tests are required" (the
structural check below). A validated instrument's behaviour is restored.
No machine behaviour changes.

## Gate 0 — the sweep (blast radius)

**Every harness that interposes on `am_memory_*` (`CMakeLists.txt`,
`--wrap`):**

| harness | substitutes memory? | effect of the unwrapped opcode read since R0425 | disposition |
|---|---|---|---|
| `vecmem.c`: `am68k_vectors` | yes, flat 16 MiB | every case ran a different instruction; the numbers were meaningless | **fixed** |
| `vecmem.c`: `am68k_frames` | yes | the group-0 frame sweep was equally invalid | **fixed** |
| `vecmem.c`: `test_mcl68_suite` (in `verify`) | yes | **a vacuous PASS** (above) | **fixed**, and its SIMHALT branch is now a FAIL |
| `memfault.c`: the MEMFAULT_SUITES | no, it delegates to `__real_` | the opcode value comes from real storage, which is where these suites seed their programs. A fault the harness cannot reach any more fails its test loudly; it cannot pass vacuously, and `verify` is green | no change |
| `test_cpu_timing_access_count` | no, it delegates and counts the six | the opcode consume is uncharged by design (ADR-0035). R0425 adjusted this suite's counts, and `verify` is green | no change |

**Every `am_memory_*` function `src/machine/am_cpu.c` calls:**
- read8/16/32 and write8/16/32: wrapped since R0367;
- `prefetch_read16`: **the gap**;
- `iack_cycle` (R0451): it returns no memory value, and none of the three
  instruments raises an interrupt. Exempt, with that reason.
- `set_overlay`: the OVL latch, not a read. Exempt.

## Gate 1 — the specification (smallest correct change)

1. `tests/vectors/vecmem.c` defines `__wrap_am_memory_prefetch_read16`: flat
   memory, no charge, the same value as `__wrap_am_memory_read16`.
2. `CMakeLists.txt` adds `-Wl,--wrap=am_memory_prefetch_read16` to
   `am68k_vectors`, `am68k_frames` and `test_mcl68_suite`.
3. `tests/mcl68/mcl68_run.c`: reaching a $FFFF word is a **FAIL**. The
   suite's only SIMHALT sits past `jmp ALL_DONE` and is never reached, so
   success is `ALL_DONE` plus the frontier, nothing else.
4. `tests/check_vecmem_wraps.sh`, in `verify`: every `am_memory_*` function
   `am_cpu.c` calls, outside a named exemption list with reasons, must have
   a `__wrap_` definition in `vecmem.c` and a `--wrap` in each of the three
   targets' link options. Comments do not count as calls.

**Acceptance:**
- (a) `verify` green, with `test_mcl68_suite` reaching `ALL_DONE` at
  1,611,724;
- (b) each mutation below caught;
- (c) the corpus back to R0402's figures;
- (d) the frame sweep consistent with its record.

## Gate 2 — review (main session)

The change is confined to test instruments. `src/`, the model, the HAL and
the target image are untouched (`git diff --stat main` shows only tests,
`CMakeLists.txt` and this folder).
- The wrap mirrors ADR-0035's own definition of the accessor: "Mirrors
  am_memory_read16's own value read … minus the charge" (`am_memory.c`,
  `am_memory_prefetch_read16`).
- The MCL68 change removes a success path that its own source says is
  unreachable (`MCL68_ALL_DONE`'s comment).
- PASS.

## Gates 3–4 — implemented and verified (host)

- **`verify`:** exit 0, 0 `[FAIL]`. `test_mcl68_suite` reached "ALL_DONE
  after 1611724 instructions", and the new check passes: 7 accessors × 3
  targets, plus 1 exemption.
- **Mutations** (`tests/check_vecmem_wraps.sh`, via its override
  variables):
  - (a) `vecmem.c` without the new wrap: FAIL, exit 1;
  - (b) `am68k_frames` without `--wrap=am_memory_prefetch_read16`: FAIL;
  - (c) a new call `am_memory_future_read16(…)` in `am_cpu.c`: FAIL (4
    lines);
  - (d) the same name in a comment only: PASS, not counted.
  - (e) `test_mcl68_suite` linked with the six wraps only, as before this
    release: **"[FAIL] a $FFFF word (SIMHALT) was reached at pc=0x00191C
    after 1351 instructions"**, exit 1. The vacuous pass is now a failure.
- **SingleStepTests/m68000**, all 127 families, 317,500 cases, 0 refused,
  0 decode gaps:
  - **ALL FIVE 254,887 (80.28 %)**;
  - EXACT equal 252,924, EXACT differs 7,930;
  - MAXIMUM exceeded 0, UNAVAILABLE 0;
  - QUARANTINED 2,108 (TAS, the corpus's own README);
  - registers 93.10 %, SR 96.15 %, PC 97.08 %, memory 82.12 %, cycles
    97.50 %.

  ALL FIVE and EXACT-differs are **identical to R0402's**. R0425's prefetch
  placement and R0451's IACK change nothing this corpus measures.
  **Without the fix,** the same build reads ALL FIVE 32 (0.01 %).
- **The group-0 frame sweep:** 317,500 cases. There are 47,405 comparable
  frames:
  - SSW defined bits and the access address agree 100 %;
  - the SR agrees in 97.8 %, the same 1,047 cases the register records;
  - IR, PC and the SSW's undefined bits read 0 %, as they have since R0378,
    because they are architecturally undefined and reported apart.
- **The corpus is fetched, never committed** (`tools/fetch_vectors.sh`;
  R0367's rule).

## Consequences

- Every MCL68 PASS printed by `verify` from R0425 (2026-09-02) up to this
  release was vacuous. The CPU work in that window was also guarded by the
  per-instruction host suites, which were not affected. The corpus now
  shows no change against R0402, so no CPU regression hid behind the
  vacuous pass.
- The frozen releases of that window are not edited (§36.2). Their MCL68
  lines are read through this record and the register row.
