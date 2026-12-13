# R0587 — Specification (Gate 1, revision 3, 2026-12-13: the question check's ten items fixed, `docs/gate2/applied.txt` section "Question check"; revision 2 was Gate 2's PASS WITH CHANGES applied)

Status: DRAFT for his ratification (`docs/gate1/ratification_questions.txt`). Model: Sonnet 5.5. Nothing here is implemented; Gate 3 writes the code and tests.
Governing: Manifest v2.2 (§4.5.1 real-time execution is Historical Fidelity; §7.3 priority order; §30.11 artifact reproducibility; §17.2 "the host processor clock does not define
Amiga time"), ADR-0049 D7 (the §4.5.1 ladder; `arm_freq` above 1.5 GHz recorded as a lever, "opened by nobody", Francesco the owner), his decision of 2026-12-13 (`docs/gate0/risposte.txt`).
Question numbering (fixed in revision 2): Q1 ADR placement, Q2 the declared dependency and heat, **Q3 the sitting**, Q4 this specification.

## 1. The change (AB-1)

**AB-1.1** `src/hal/rpi4/config.txt` gains ONE option line, `arm_boost=1`, placed immediately after `force_turbo=1` (the position the sitting used), under its own comment block, in the
file's own style (every option carries its comment and its release). Nothing else in the file changes except the header sentence (AB-1.3). No `arm_freq`, no `over_voltage*`, no
`initial_turbo`, no `core_freq`, no `gpu_freq`, no second boost line, and NO `[section]` filter line anywhere in the file (a filter above the line would make the firmware ignore it on a non-matching board).

**AB-1.2** The comment (English, as the file's others; the draft text, final at Gate 3 after his ratification fills the date). **The vendor's sentences are QUOTED, pinned** (revision 3, 2026-12-13; *Fixed, not worked around*:
revision 2 paraphrased them because Gate 0's fetch passed the page through a summariser and Gate 2's returned a bot-challenge page; the question check then read Raspberry Pi's documentation SOURCE, and the five
sentences were verified byte for byte against the files at commit `20d5b6f5` in `/home/francesco/aminds-build/tmp/r0587_rpidoc/` (sha256 `b038debb...0e4b0` common.adoc, `b19ff813...a5b9c` overclocking.adoc), as ADR-0058 A4 pins its quotations). Each quoted sentence is an exact
substring of the pinned file; the comment gives repository, commit, path and line:

```
# R0587 (ADR-0049 Amendment A1, RATIFIED <date>; his answer "a: Si', release prima di R0586 (Recommended)"): ask the firmware for the Pi 4's boost clock, 1.8 GHz
# instead of the 1.5 GHz that force_turbo=1 holds. Source: raspberrypi/documentation, commit 20d5b6f5, documentation/asciidoc/computers/config_txt/common.adoc:45,49,51 --
# "This option applies only to later Raspberry Pi 4B revisions, which include two-phase power delivery, and all revisions of Raspberry Pi 400." "Some Raspberry Pi devices
# have a second switch-mode power supply for the SoC voltage rail. When enabled, increases the default turbo-mode clock from 1.5 GHz to 1.8 GHz." "To disable, set `arm_boost=0`."
# On an earlier board the line is not honoured and the ARM stays at 1.5 GHz [inferred from the first sentence; not measured]. overclocking.adoc:9, same commit --
# "The overclock bit sets when `force_turbo` is set to `1` and any of the `over_voltage_*` options are set to a value of more than `0`." -- and overclocking.adoc:60, the
# force_turbo entry: "Forces turbo mode frequencies even when the Arm cores are not busy. Enabling this might set the warranty bit if `over_voltage_*` is also set."
# No over_voltage line is added here. Board reading (2026-12-13, his Pi 4B Rev. 1.5, Spooky Town, 77 windows): pmu cyc about 9.0e9 a 5 s window instead of 7.5e9,
# throttled=0x00000000 in every window, temp_mC 34.5 C at the first window (a run that started warm), peak 48.7 C at t=345, 44.8 C at the last window; rule L held with the worst
# margin +3,105 us instead of +7 us, picture and sound normal (his "a: Si', normali"). A host-platform setting, not Amiga behaviour: the machine's time is the generic timer's
# (Manifest 17.2). To return to 1.5 GHz, delete this line or write arm_boost=0.
arm_boost=1
```
(His own answers contain the accented "Si"; the file's comments are ASCII, so the file writes "Si'" and the record keeps his words. The quoted fragments of his words are his, verified in `docs/gate0/risposte.txt`.
The quoted vendor sentences are ASCII already; the backticks are the source's own AsciiDoc markup, kept so that each quotation stays an exact substring.)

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
AB-3.2 **`check_config_r0581.sh`: the reverse-apply shape (decided, Gate 2 finding 2).** The script keeps its base `f6cf921e` and C1-C6 UNCHANGED (*fixed 2026-12-13, not worked around*: any added line fails C5, which wants the exact R0581 header diff and block; C4, which wants the header
to say "the last change is R0581's", fails because AB-1.3 itself rewrites that sentence -- the question check ran the script on three scratch files to tell the two apart). A new **step 0** first reverse-applies R0587's declared patch (pinned by sha256, strictly, zero fuzz, as B12 does for R0554's
hunk) to a copy of the file under test, then runs C1-C6 on the result. A new base commit is rejected: it would make C5 vacuous about R0581's own block. The delivered form (first comment line, `kernel=`) is
used only by R0561's frozen build script in its own clone (`build_r0561_images.sh:168`); the amended script keeps it working by stripping the first line and restoring `kernel=kernel8.img` before step 0.
`--selftest`: M0 and the existing four mutants behave as today; new mutants: the patch missing; the patch differing from its pin; a file not carrying R0587's hunk. Each fails.

## 4. The tests (AB-4; all host-side; written at Gate 3, fail-first on the base)

T-AB1 `tests/host/check_config_r0587.sh [config.txt]` with `--selftest`, in the verify and in `ctest` (the R0581 form):
  A1 the FULL-LINE anchor `^arm_boost=1$` matches exactly once (no leading or trailing space, no CR, no other value: `arm_boost=2`, `arm_boost=10` fail);
  A2 `force_turbo=1` exactly once (the R-PO lock stays);
  A3 no `arm_boost=0`, no `arm_freq*`, no `over_voltage*` (this covers `over_voltage_delta`, `over_voltage_min`, `over_voltage_sdram*`), no `initial_turbo`, no `core_freq`, no `gpu_freq`, and NO line matching
     `^\[.*\]` (no section filter), anchored, uncommented, any spacing;
  A4 the comment block directly above the line names R0587 and ADR-0049 A1 and carries the pin `raspberrypi/documentation, commit 20d5b6f5` with the paths and lines `common.adoc:45,49,51`, `overclocking.adoc:9`, `overclocking.adoc:60`; each double-quoted vendor sentence in it is one of the five verified at that pin (a fixed list in the test; the test does not fetch);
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
  the reader lives, with R0587's own selftest in `releases/R0587_ARM_Boost/tests/host/`). It FAILs when the pmu-cyc median is under 8.25e9 (a refused boost; *fixed 2026-12-13, not worked around: revision 2 said 8.5e9, "the midpoint ... about 1e9 each way", which it is not*: the measured ranges are 7.47-7.51e9 unboosted and 8.96-9.01e9 boosted, the midpoint of the medians (7.50e9, 9.00e9) is 8.25e9, and 8.25e9 leaves about 0.74e9 above the unboosted maximum and about 0.71e9 below the boosted minimum; 8.5e9 would have left 0.99e9 and only 0.46e9), when throttled != 0 (a throttled-but-boosting board reads between the two and fails the throttled check first: accepted), and on a truncated capture.
  Selftest with three injected captures: cyc 7.5e9; throttled 0x20000; truncated; each shown distinguishable (AB-5.3) before any delivery. The Release Document states that R0586's Gate 4 invokes the flag (R0586's spec is
  amended at its rebase). Under Q3 option a, the made capture is read with the same flag.
Zero new host C tests: no source changes.

## 5. The sitting (AB-5), by his answer to Q3

AB-5.1 Q3 option (a) [the sitting already made is the row]: Gate 4 states, by script, that (i) the sat folder's `kernel8-r0585-f-spooky-boost.img` has sha256 `d4d2844f…0b9d`, the same as
`kernel8-r0585-f-spooky.img`; (ii) the option lines of the sat folder's `config.txt` equal the option lines of **the DELIVERED folder's `config.txt`** (the file that goes on the card, checked with its own
SHA256SUMS, not only the repository file; `kernel=` aside); (iii) the capture `logs/r0585_f_spooky_boost.log` (sha256 `7fc125b2…3f09`) reads rule L 77/77, throttled 0, cyc 8.96-9.01e9 through the `--expect-boost` flag.
No image is delivered for a sitting; the delivery is the shipped image with the new config. **The release records, as not covered: the shipped Workbench 1.3 image at 1.8 GHz, USB input events (at 1.8 GHz the hub, the Logitech receiver, the pad and the keyboard were enumerated and the pad polled all run, 47,058 reports, err 0 lost 0; keyboard and pointer reports 0 and pad state changes 0 in every window: nothing was used, `logs/r0585_f_spooky_boost.log`), a session longer than 385 s,
and the delivered file on a card.** *Fixed 2026-12-13, not worked around (question check item 1):* revision 2 said "R0586's board run is the first" rule L on the shipped image at 1.8 GHz; false: R0586's sitting rows are an F Spooky image and an H King's Quest I image, and its Workbench image is "NOT a sitting row". No run of the shipped Workbench 1.3 image at 1.8 GHz is planned anywhere unless Q3 row c is chosen (AB-5.2b). R0586's F row will be the first rule L from a release commit on the boosted machine.
AB-5.2 Q3 option (b) [one new row]: `kernel8-r0587-f-spooky` (the F image from R0587's commit, bytes = `kernel8-r0585-f-spooky.img` by AB-5.4's argument, config.txt of the commit), Spooky Town, menu closed; log
`r0587_f_spooky.log`; read: boost active (cyc), throttled 0, rule L, his eye and ear. Table form (his rule): kernel / log name / outcome to verify. It covers the delivered file on a card; the other three stay uncovered.
AB-5.2b Q3 option (c) [a Workbench row, added 2026-12-13 by the question check]: `kernel8-r0587-shipped` (the shipped image, bytes `685a583b...`, with R0587's config.txt) booting Workbench 1.3; log `r0587_wb13_boost.log`; read: boost active (cyc), throttled 0, no late field, his eye and ear. Whether rule L is readable on a Workbench run is NOT established here [not verified]; Gate 3 says. It covers the shipped image at 1.8 GHz and the delivered file on a card; a keyboard or mouse used during the run would also cover USB input events if the sitting sheet asks for it (his time to fix at Gate 4).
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
