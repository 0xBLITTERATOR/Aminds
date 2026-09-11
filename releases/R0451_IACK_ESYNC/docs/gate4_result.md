# R0451 — Gate 4 result (2026-09-11)

**Model:** `gate-new-mechanism-implementation` subagent, Opus 5, host
only. **Bare-Metal Target Validation is not part of this release**
(`blast_radius.md` §6: no target-visible effect) and was not attempted.
**Code measured:** the branch library at `4b42d1e7`. `src/`, `include/`
and `CMakeLists.txt` are byte-identical at the branch head (checked with
`git diff 4b42d1e7 HEAD -- src include CMakeLists.txt`, empty). The later
commits change tests, release documents and evidence only.
**Base:** `f41d1cd9`, the release's merge base. Main moved during Gate 4
with documentation only (R0454, then R0455's release-folder documents),
so the base's code is what the release merges onto.
Evidence: `evidence/gate4/`.

## Verdict

| item | result |
|---|---|
| Host `verify` | **PASS** — 171 commands (main: 170; +1 = `test_iack_esync`), exit 0, 0 `[FAIL]` lines |
| A1.5 item 13 (the guard, by mutation) | **PASS** — every expectation held; main's script shown blind to the same mutation |
| Removing the acknowledge call | **PASS** — the new suite (27 checks) and R0353's revised suite (9) fail |
| Further code mutants (M2–M10) | **all killed**, after one test-authoring gap (M2) was found and fixed |
| A1.5 item 14, Kickstart 1.3 | **PASS** — hand frame 394 = base; frame hash at 400/700/1000 = base (`8cb947e0d0f569ed`) |
| Frozen guests, wall time | measured: no change beyond run-to-run spread; outputs identical to base |
| `execution68k` | **PASS** — both guests match their goldens, base and branch |

No golden was regenerated, and none needed to be.

## 1. Host `verify`

Debug, `-Wall -Wextra -Werror`, run with `cmake --build <dir> --target
verify` on the final tree. Exit 0, `Built target verify`, 0 `[FAIL]`
lines, 133 suite `ALL CHECKS PASSED` lines. The command count is 171,
counted the way Gate 0 counted main's 170 (`evidence/tools/gen_runner.py`
over the `verify` target; main at `f41d1cd9` gives 170). The three suites
A1 touches: `test_iack_esync` 100/100, `test_machine_boundary_poll`
135/135, `test_cpu_timing_exposure` 86/86.
Evidence: `evidence/gate4/verify_summary.txt`.

## 2. Mutation runs

**A1.5 item 13** (`tests/host/mutate_bus_discipline.sh`, a scratch copy of
`src/machine` and the script, one mutation at a time;
`evidence/gate4/mutate_bus_discipline.txt`):

| mutation | expected | result |
|---|---|---|
| none (control) | exit 0 | as expected |
| a call in participant `am_chipset.c` | check (3) fails | as expected (check (7) also fires) |
| a call in participant `am_cia.c` | check (3) fails | as expected |
| a call in `am_machine.c` | check (7) fails | as expected |
| a call in `am_bus.c` | check (7) fails | as expected |
| a call in a new `src/machine` TU | check (7) fails (the directory is swept) | as expected |
| the name in comments only | no failure (comments stripped) | as expected |
| a second call in `am_cpu.c` | no failure (the licensed TU) | as expected |
| no comment stripper (`CC=/nonexistent/cc`) | fails loudly | as expected |

**The blind spot A1.2.2 closes, shown:** main's pre-R0451 script, run on
a copy with calls in `am_chipset.c` and `am_machine.c`, exits 0 with zero
`[FAIL]` lines (`evidence/gate4/bus_discipline_blind_spot_main.txt`).

**Code mutants** (`tests/host/mutate_iack_code.py`: the machine library
and the three suites rebuilt from a scratch copy per mutant). **First run:
nine of ten killed; M2 SURVIVED** (`evidence/gate4/mutate_iack_code_run1_M2_survived.txt`).

- **M2, the acknowledge's status ignored.** Test 8 injects a *sticky*
  participant failure. With the status ignored, the vector read re-raises
  it one colour clock later, and every observable test 8 checked was
  unchanged: the test bounded the instant (`cck < anchor`) instead of
  pinning it. **This was a test-authoring gap.** Test 8(a) now asserts
  `cck == tap + 1`, derived from ADR-0015 D4's per-CCK order: the clock
  ticks, then the participant fails, and the status is returned at once.
  Fixed in `522d50ff`.

**Second run: all ten killed** (`evidence/gate4/mutate_iack_code_run2.txt`).
FAIL counts are given as (new / R0353 / R0326 suite):

| mutant | new | R0353 | R0326 |
|---|---|---|---|
| M1 the acknowledge call removed (the brief's) | 27 | 9 | 0 |
| M2 the acknowledge's status ignored | 1 | 0 | 0 |
| M3 the acknowledge after the frame, not at P0 | 15 | 5 | 0 |
| M4 the cell published CONVENTION | 2 | 2 | 1 |
| M5 the acknowledge UNCONDITIONED (the map's ROM class) | 20 | 7 | 0 |
| M6 the acknowledge ARBITRATED | 22 | 7 | 0 |
| M7 the level missing from A3–A1 | 3 | 0 | 0 |
| M8 a level outside 1..7 masked | 5 | 0 | 0 |
| M9 the level validated before initialization | 1 | 0 | 0 |
| M10 the acknowledge a write cycle | 3 | 0 | 0 |

Under M1, R0326's suite passes, as it should: its one revised check is the
cell's kind, which removing the call does not change (and at its bench
posture the acknowledge is a no-op anyway). M4 is the mutant that kills it.
The brief's requirement is met: removing the call fails the new tests and
R0353's revised suite.

## 3. A1.5 item 14 — Kickstart 1.3

`evidence/kickstart/ks_iack_rev2.c`, byte-identical in both trees, built
against each Release library (`-O3 -DNDEBUG`). The ROM was read in place
from `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`
(sha256 `ee05862d…`), never copied. 1000 PAL frames each.
Outputs: `evidence/gate4/ks13_base_f41d1cd9_1000fr.out`,
`evidence/gate4/ks13_branch_4b42d1e7_1000fr.out`.

| | base `f41d1cd9` | branch | rule |
|---|---|---|---|
| display enable (the hand) | frame 394 | **frame 394** | must equal base: **PASS** |
| frame hash at 400 | `8cb947e0d0f569ed` | **`8cb947e0d0f569ed`** | must equal base: **PASS** |
| frame hash at 700 | `8cb947e0d0f569ed` | **`8cb947e0d0f569ed`** | must equal base: **PASS** |
| frame hash at 1000 | `8cb947e0d0f569ed` | **`8cb947e0d0f569ed`** | must equal base: **PASS** |
| first bitplane-DMA switch-off | frame 321 | frame 326 | intermediate event (A1.4) |
| entries (L1/L2/L3) | 1064 (157/16/891) | 1066 (159/16/891) | A1.4: 1,066 |
| uncontended entries (16–31 CCK) | 730, mean 22.04 | 717, mean 27.63 | A1.4: 717, 27.63 |
| entry-step histogram | 22:702 23:27 24:1 51:2 52:10 63:322 | 25:1 26:255 27:10 28:318 29:7 30:126 55:1 56:3 58:7 60:2 63:336 | — |
| starved entries (≈ 35,000–37,000 CCK) | 2 | 4 | A1.4: 4 |
| wall, 1000 frames (single run, measurement) | 2.568 s | 2.537 s | — |

**Verdict: PASS under the pre-declared rule.** The hand frame and all three
hashes equal the base's, so the release does not go back to Gate 1.

**Nothing to update in A1.4.** Both outputs are line-identical, apart from
the wall-clock figure, to the ratified measurements on `main` at
`633cf84e`: the branch to `rev2_main_633cf84e_p0.out` (the P0 scratch)
and the base to `rev2_main_633cf84e_base.out`. So the shipped
implementation reproduces the scratch the amendment was ratified on
exactly, on the release's actual merge base. The switch-off at frame 326,
1,066 entries and the uncontended mean of 27.63 are A1.4's own figures.

## 4. The frozen guests — wall time (measurements)

`am68k_timed_check`, Release (`-O3 -DNDEBUG`), this host (Debian arm64,
4 cores). Five runs per guest, base and branch alternating.
Raw figures: `evidence/gate4/guest_walls_alternating.txt`.

| guest | base mean (min–max) | branch mean (min–max) |
|---|---|---|
| `rulez68k` | 2.064 s (2.047–2.088) | 2.038 s (2.034–2.042) |
| `busy68k` | 4.825 s (4.806–4.885) | 4.815 s (4.797–4.856) |
| `busyreal68k` | 4.949 s (4.935–4.993) | 4.931 s (4.924–4.939) |

These are measurements, not a performance claim. The guests take zero
interrupts, so the code path they run is the same, and the workload is
identical. The guest binaries are byte-identical between the trees, and
each output is identical to the base's except the wall-clock line
(`evidence/gate4/guest_*_{base,branch}.out`):
- `rulez68k`: 26,916,013 steps, 134,782,603 CCK;
- `busy68k` and `busyreal68k`: 26,885,971 steps, 134,784,170 CCK each;
- all 20 line timestamps equal.

`timed68k`'s R0365 identity assertion passes on the branch. The branch's
lower means lie within the base's spread for `busy68k`. For `rulez68k`
they sit just below it, which is attributed to code layout, not to
behaviour; this is not investigated further, since the expectation was
no change.

## 5. `execution68k`

The m68k cross toolchain is present (`~/m68k-cross`). Both trees:
- smoke program: STOP after 85 steps, cck 754;
- CPU test suite: STOP after 224,517 steps, cck 1,026,550;
- "both guests matched their golden output".

Evidence: `evidence/gate4/execution68k_{base,branch}.txt`.

## 6. Deviations and limits

- **One test-authoring gap was found by mutation** (M2, §2) and fixed.
  Two smaller authoring defects were fixed before any run (`gate3_notes.md`
  §5).
- **Beyond the brief:** the ten code mutants (the brief requires only M1).
- **Mutation harnesses stay outside `verify`** (`gate3_notes.md` J9).
- **The Kickstart and guest base was built from a `git archive` of
  `f41d1cd9`,** not a worktree (tmpfs space).
- **Scratch build trees were removed** after the runs.

Gate 5 (merge, the ADR's clean text with its history moved to
`docs/adr_history.md`, the register: H-6 and X-C7 discharged, C-IA1 and
HYP-VPA1 entered, X-P16's remainder, `gate3_notes.md` J13's observation)
is the session's.
