# R0587 — Specification (Gate 1, revision 2, 2026-12-13: Gate 2's PASS WITH CHANGES applied, `docs/gate2/applied.txt`)

Status: DRAFT for his ratification (`docs/gate1/ratification_questions.txt`). Model: Sonnet 5.5. Nothing here is implemented; Gate 3 writes the code and tests.
Governing: Manifest v2.2 (§4.5.1 real-time execution is Historical Fidelity; §7.3 priority order; §30.11 artifact reproducibility; §17.2 "the host processor clock does not define
Amiga time"), ADR-0049 D7 (the §4.5.1 ladder; `arm_freq` above 1.5 GHz recorded as a lever, "opened by nobody", Francesco the owner), his decision of 2026-12-13 (`docs/gate0/risposte.txt`).
Question numbering (fixed in revision 2): Q1 ADR placement, Q2 the declared dependency and heat, **Q3 the sitting**, Q4 this specification.

## 1. The change (AB-1)

**AB-1.1** `src/hal/rpi4/config.txt` gains ONE option line, `arm_boost=1`, placed immediately after `force_turbo=1` (the position the sitting used), under its own comment block, in the
file's own style (every option carries its comment and its release). Nothing else in the file changes except the header sentence (AB-1.3). No `arm_freq`, no `over_voltage*`, no
`initial_turbo`, no `core_freq`, no `gpu_freq`, no second boost line, and NO `[section]` filter line anywhere in the file (a filter above the line would make the firmware ignore it on a non-matching board).

**AB-1.2** The comment (English, as the file's others; the draft text, final at Gate 3 after his ratification fills the date). **No quotation marks around the vendor's text**: Gate 0's fetch passed the page
through a summariser and Gate 2's verification fetch returned a bot-challenge page (`docs/gate0_research.txt`, note of 2026-12-13), so the sentences are paraphrased and marked "[documentation, summarised]":

```
# R0587 (ADR-0049 Amendment A1, RATIFIED <date>; his answer "a: Si', release prima di R0586 (Recommended)"): ask the firmware for the Pi 4's boost clock, 1.8 GHz
# instead of the 1.5 GHz that force_turbo=1 holds. [documentation, summarised] Raspberry Pi's config.txt page describes arm_boost as raising the default turbo clock from
# 1.5 to 1.8 GHz, limited to later Pi 4B revisions (two-phase power delivery) and all Pi 400: on an earlier board the line is not honoured and the ARM stays at 1.5 GHz.
# [documentation, summarised] Raspberry Pi OS enables it by default on supported boards, and the page says the permanent overclock bit is set only when force_turbo=1 and an
# over_voltage_* option is above 0; no over_voltage line is added here. Board reading (2026-12-13, his Pi 4B Rev. 1.5, Spooky Town, 77 windows): pmu cyc about 9.0e9 a 5 s
# window instead of 7.5e9, throttled=0x00000000 in every window, 34.5-48.7 C, rule L held with the worst margin +3,105 us instead of +7 us, picture and sound normal (his
# "a: Si', normali"). A host-platform setting, not Amiga behaviour: the machine's time is the generic timer's (Manifest 17.2). To return to 1.5 GHz, delete this line or
# write arm_boost=0.
arm_boost=1
```
(His own answers contain the accented "Sì"; the file's comments are ASCII, so the file writes "Si'" and the record keeps his words. The quoted fragments of his words are his, verified in `docs/gate0/risposte.txt`.)

**AB-1.3** The header sentence "the last change is R0581's (the virtual framebuffer's height, at the end of the file)" becomes "the last change is R0587's (the ARM boost clock, after force_turbo)"; the
R0581 block stays where it is (it is no longer the last, and is not moved: Smallest Correct Change).

## 2. What does not change (AB-2)

AB-2.1 No source file other than `config.txt`. The kernel images' bytes do not depend on `config.txt` (`docs/gate0_research.txt` 3.5; Gate 2 re-derived it from code).
AB-2.2 The Frozen Reference, the machine, the Oracle, every golden: untouched. No Reference correction (no twelfth-correction successor, no tag).
AB-2.3 Amiga time: the governor's deadline reads CNTFRQ_EL0 (`main.c` `gov_deadline`); rule L is in microseconds. Pacing code that reads the lead (governor, resampler, flip) holds Amiga time to the
generic timer; a faster core only adds idle in the steady state. The one exception is the point of the release: a core that was LATE (R0586's case) behaves, boosted, more like an on-time one.
AB-2.4 The shipped image's KERNEL bytes: `kernel8-r0587-shipped.img` is `kernel8-r0585-shipped.img` (sha256 `685a583b…`) under a new name with the new config.txt; Gate 3 proves it by a clean
rebuild and `cmp` (AB-5.4).
AB-2.5 `include/aminds/am_engine_profile.h:55` and its `reference/` copy keep their "1.5 GHz" comment: `reference/` is frozen and annotated only; the include's comment is R-BOOST-CYC's. No action.

## 3. The declared-text layer and the older assertions (AB-3)

AB-3.1 **The twenty-sixth layer, and every reader of the chain.** `tests/r0542_frozen_view.py` gets R0587's declared patch as the TWENTY-SIXTH LAYER, first in `pre_r0542`, for
`src/hal/rpi4/config.txt` only (`R0587_DECLARED`, pin = sha256 of `releases/R0587_ARM_Boost/tests/host/declared/src__hal__rpi4__config.txt.patch`, cut against the base commit with
`git diff --abbrev=7`), and `recut_declared_r0587.sh` (the pattern of R0581's `recut_declared_r0581.sh`, with `--pin`). Readers that must take the layer, each amended where it lives with a dated
"AMENDED BY NAME" note as the layers since R0574 did:
  - `tests/check_smp_barrier.sh` B12 (fails without the layer);
  - `tests/r0542_frozen_view.py` itself;
  - `releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh` (copy list ending "releases/R0583_NEON_Paths/tests/host/declared": R0587's declared directory is added; without it the unmutated copy fails B12 and the runner stops);
  - `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh` (same list, same addition).
R0586 adds its own directory to both lists and renumbers its layer to the twenty-seventh at its rebase (annotation only).
The layer is a "fire" of ADR-0078 D7.2 / R-FLIP-DECL (R0583 annotated it at `docs/adr/0078:290`): **R0587 annotates it likewise** (a one-line annotation at Gate 3, placed with A1), although it touches
only `config.txt` and no C file of `src/hal/rpi4`: the layer chain is what D7.2 governs.
AB-3.2 **`check_config_r0581.sh`: the reverse-apply shape (decided, Gate 2 finding 2).** The script keeps its base `f6cf921e` and C1-C6 UNCHANGED (C4 and C5 both fail today after AB-1.3: C4 wants the header
to say "the last change is R0581's"; C5 wants the exact R0581 header diff and block). A new **step 0** first reverse-applies R0587's declared patch (pinned by sha256, strictly, zero fuzz, as B12 does for R0554's
hunk) to a copy of the file under test, then runs C1-C6 on the result. A new base commit is rejected: it would make C5 vacuous about R0581's own block. The delivered form (first comment line, `kernel=`) is
used only by R0561's frozen build script in its own clone (`build_r0561_images.sh:168`); the amended script keeps it working by stripping the first line and restoring `kernel=kernel8.img` before step 0.
`--selftest`: M0 and the existing four mutants behave as today; new mutants: the patch missing; the patch differing from its pin; a file not carrying R0587's hunk. Each fails.

## 4. The tests (AB-4; all host-side; written at Gate 3, fail-first on the base)

T-AB1 `tests/host/check_config_r0587.sh [config.txt]` with `--selftest`, in the verify and in `ctest` (the R0581 form):
  A1 the FULL-LINE anchor `^arm_boost=1$` matches exactly once (no leading or trailing space, no CR, no other value: `arm_boost=2`, `arm_boost=10` fail);
  A2 `force_turbo=1` exactly once (the R-PO lock stays);
  A3 no `arm_boost=0`, no `arm_freq*`, no `over_voltage*` (this covers `over_voltage_delta`, `over_voltage_min`, `over_voltage_sdram*`), no `initial_turbo`, no `core_freq`, no `gpu_freq`, and NO line matching
     `^\[.*\]` (no section filter), anchored, uncommented, any spacing;
  A4 the comment block directly above the line names R0587 and ADR-0049 A1 and carries the "[documentation, summarised]" marks; it contains no double-quoted vendor sentence;
  A5 `arm_boost=1` is after `force_turbo=1` and before `hdmi_group=1`;
  A6 against the base: the only differences are the header sentence and the added block; every option line of the base present unchanged;
  A7 the delivered form (a folder's config.txt): the first comment line and `kernel=` aside, A1-A6 as above.
  FAIL-FIRST: on the base (main fed1f654's config.txt) A1, A4, A5 and A6 FAIL (no line; no block; no position; the header sentence differs from the amended one), run and recorded before the edit, listed in the log
  so the run shows all four, as R0585 did.
  SELFTEST mutants (fourteen; each must fail): (1) the line removed; (2) `arm_boost=0`; (3) `#arm_boost=1`; (4) the line twice; (5) `over_voltage=2` added; (6) `over_voltage_delta=1` or `over_voltage_min=1` added
  (a second over_voltage* mutant); (7) `arm_freq=1800` added; (8) `force_turbo=1` removed; (9) the block moved before `force_turbo=1`; (10) a second option changed (`scaling_kernel=7`); (11) the comment naming
  R0586; (12) a wrong value (`arm_boost=2`); (13) a trailing space or a CR on the line, and a leading space (`" arm_boost=1"`); (14) a `[pi4]` / `[all]` section header added above the line. M0 (the tree's file) passes.
T-AB2 the amended `check_config_r0581.sh` and its selftest pass on the tree; B12 passes with the layer and FAILS without it (shown by running both); **and the unmutated copy of both runners, `mutate_smp_bar.sh`
  and `mutate_default_flip.sh`, passes (their first step, or a full run if cheap)**, shown by running both.
T-AB3 `tests/target/build_r0587_images.sh` (the R0585 script's form, for the delivery only): clean clone of the commit; the shipped image from the R0585 recipe; `cmp` with `kernel8-r0585-shipped.img`
  (sha256 `685a583b…`) must be IDENTICAL; the delivered `config.txt` is `src/hal/rpi4/config.txt` with only `kernel=` changed plus a first comment line, and carries exactly one `arm_boost=1`; SHA256SUMS.
T-AB4 **the refused-boost check, a reader flag R0586's Gate 4 will invoke** (Gate 2 finding 9): the flag `--expect-boost` of the rule L reader (`rule_l_reader.py`; added by the minimal route Gate 3 finds, annotated by name where
  the reader lives, with R0587's own selftest in `releases/R0587_ARM_Boost/tests/host/`). It FAILs when the pmu-cyc median is under 8.5e9 (a refused boost; the threshold is the midpoint of the measured ranges
  7.47-7.51e9 and 8.96-9.01e9, about 1e9 of margin each way), when throttled != 0 (a throttled-but-boosting board reads between the two and fails the throttled check first: accepted), and on a truncated capture.
  Selftest with three injected captures: cyc 7.5e9; throttled 0x20000; truncated; each shown distinguishable (AB-5.3) before any delivery. The Release Document states that R0586's Gate 4 invokes the flag (R0586's spec is
  amended at its rebase). Under Q3 option a, the made capture is read with the same flag.
Zero new host C tests: no source changes.

## 5. The sitting (AB-5), by his answer to Q3

AB-5.1 Q3 option (a) [the sitting already made is the row]: Gate 4 states, by script, that (i) the sat folder's `kernel8-r0585-f-spooky-boost.img` has sha256 `d4d2844f…0b9d`, the same as
`kernel8-r0585-f-spooky.img`; (ii) the option lines of the sat folder's `config.txt` equal the option lines of **the DELIVERED folder's `config.txt`** (the file that goes on the card, checked with its own
SHA256SUMS, not only the repository file; `kernel=` aside); (iii) the capture `logs/r0585_f_spooky_boost.log` (sha256 `7fc125b2…3f09`) reads rule L 77/77, throttled 0, cyc 8.96-9.01e9 through the `--expect-boost` flag.
No image is delivered for a sitting; the delivery is the shipped image with the new config. **The release records, as not covered: the shipped Workbench 1.3 image at 1.8 GHz, USB devices in use, a session longer than 385 s,
and the delivered file on a card.** A rule L on the shipped image at 1.8 GHz is not on record; R0586's board run is the first.
AB-5.2 Q3 option (b) [one new row]: `kernel8-r0587-f-spooky` (the F image from R0587's commit, bytes = `kernel8-r0585-f-spooky.img` by AB-5.4's argument, config.txt of the commit), Spooky Town, menu closed; log
`r0587_f_spooky.log`; read: boost active (cyc), throttled 0, rule L, his eye and ear. Table form (his rule): kernel / log name / outcome to verify. It covers the delivered file on a card; the other three stay uncovered.
AB-5.3 Foreseen failures: `docs/gate0_research.txt` 5.3 and T-AB4.
AB-5.4 The kernel bytes: Gate 3 builds the F and the shipped recipes from R0587's commit and `cmp`s them with `kernel8-r0585-f-spooky.img` (`d4d2844f…`) and `kernel8-r0585-shipped.img` (`685a583b…`).

## 6. Rollback and register (AB-6)

AB-6.1 Rollback: delete the line or `arm_boost=0` (no rebuild); or the card folder `kernel8-r0585-shipped` as it stands (the same kernel bytes, 1.5 GHz). The rollback order of CLAUDE.md item 1 gains R0587's
shipped folder at the head and keeps `kernel8-r0585-shipped` next.
AB-6.2 Register rows (`docs/gate1/register_row.txt`): R-ARM-BOOST-REV (the shipped configuration is board-revision-dependent: a board not honouring `arm_boost` runs at 1.5 GHz and has the margin of R0585);
R-ARM-BOOST-THERM (heat; both temperature figures); R-BOOST-CYC (cycle-to-time conversions at 1.5 GHz in diagnostics, comments, ADRs and records, including the PMU counters' wrap period and ADR-0072's figures).

## 7. Out of scope (AB-7, named)

Any other clock line (`arm_freq`, `over_voltage*`); thermal management (a fan, a heatsink change); editing the 1.5 GHz comments and conversions in source (R-BOOST-CYC); R0586's work (it adds its own layer
directory to the two mutation runners, and invokes `--expect-boost`); the idle-skip level B and the lead research's other options (closed or his).
