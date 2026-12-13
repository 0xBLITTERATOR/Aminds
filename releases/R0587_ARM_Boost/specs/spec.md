# R0587 — Specification (Gate 1 draft, revision 1, 2026-12-13)

Status: DRAFT for his ratification (`docs/gate1/ratification_questions.txt`). Model: Sonnet 5.5. Nothing here is implemented; Gate 3 writes the code and tests.
Governing: Manifest v2.2 (§4.5.1 real-time execution is Historical Fidelity; §7.3 priority order; §30.11 artifact reproducibility; §17.2 "the host processor clock does not define
Amiga time"), ADR-0049 D7 (the §4.5.1 ladder; `arm_freq` above 1.5 GHz recorded as a lever, "opened by nobody", Francesco the owner), his decision of 2026-12-13 (`docs/gate0/risposte.txt`).

## 1. The change (AB-1)

**AB-1.1** `src/hal/rpi4/config.txt` gains ONE option line, `arm_boost=1`, placed immediately after `force_turbo=1` (the position the sitting used), under its own comment block, in the
file's own style (every option carries its comment and its release). Nothing else in the file changes except the header sentence (AB-1.3). No `arm_freq`, no `over_voltage*`, no
`initial_turbo`, no `core_freq`, no `gpu_freq`, no second boost line.

**AB-1.2** The comment (English, as the file's others; the draft text, final at Gate 3 after his ratification fills the date and words):

```
# R0587 (ADR-0049 Amendment A1, RATIFIED <date>; his answer "a: Si', release prima di R0586 (Recommended)"): ask the firmware for the Pi 4's boost clock, 1.8 GHz
# instead of the 1.5 GHz that force_turbo=1 holds. Raspberry Pi's config.txt documentation: "When enabled, increases the default turbo-mode clock from 1.5 GHz to
# 1.8 GHz"; "This option applies only to later Raspberry Pi 4B revisions, which include two-phase power delivery" - on an earlier board the line is not honoured and
# the ARM stays at 1.5 GHz. Raspberry Pi OS enables it by default on the boards that support it. No over_voltage line is added; the documentation sets its permanent
# overclock bit only when force_turbo=1 and an over_voltage_* option is above 0. Board reading (2026-12-13, his Pi 4B Rev. 1.5, Spooky Town, 77 windows): pmu cyc
# about 9.0e9 a 5 s window instead of 7.5e9, throttled=0x00000000 in every window, 34.5-48.7 C, rule L held with the worst margin +3,105 us instead of +7 us, picture and
# sound normal (his "a: Si', normali"). A host-platform setting, not Amiga behaviour: the machine's time is the generic timer's (Manifest 17.2). To return to 1.5 GHz,
# delete this line or write arm_boost=0.
arm_boost=1
```
(His own answers contain the accented "Sì"; the file's comments are ASCII, so the file writes "Si'" and the record keeps his words.)

**AB-1.3** The header sentence "the last change is R0581's (the virtual framebuffer's height, at the end of the file)" becomes "the last change is R0587's (the ARM boost clock, after force_turbo)"; the
R0581 block stays where it is (it is no longer the last, and is not moved: Smallest Correct Change).

## 2. What does not change (AB-2)

AB-2.1 No source file other than `config.txt`. The kernel images' bytes do not depend on `config.txt` (`docs/gate0_research.txt` 3.5).
AB-2.2 The Frozen Reference, the machine, the Oracle, every golden: untouched. No Reference correction (no twelfth patch, no tag).
AB-2.3 Amiga time: the governor's deadline reads CNTFRQ_EL0 (`main.c` `gov_deadline`); rule L is in microseconds.
AB-2.4 The shipped image's KERNEL bytes: `kernel8-r0587-shipped.img` is `kernel8-r0585-shipped.img` (sha256 `685a583b…`) under a new name with the new config.txt; Gate 3 proves it by a clean
rebuild and `cmp` (AB-5.4).

## 3. The declared-text layer and the older assertion (AB-3)

AB-3.1 `tests/r0542_frozen_view.py` gets R0587's declared patch as the TWENTY-SIXTH LAYER, first in `pre_r0542`, for `src/hal/rpi4/config.txt` only (`R0587_DECLARED`, pin = sha256 of
`releases/R0587_ARM_Boost/tests/host/declared/src__hal__rpi4__config.txt.patch`, cut against the base commit with `git diff --abbrev=7`), and `recut_declared_r0587.sh` (the pattern of R0581's
`recut_declared_r0581.sh`, with `--pin`). Without it `tests/check_smp_barrier.sh` B12 fails (the file differs from the base). R0586 renumbers its own layer to the twenty-seventh at its rebase (annotation only).
AB-3.2 `releases/R0581_Full_Height/tests/host/check_config_r0581.sh` C4/C5 are amended where they live: the base becomes the commit R0587 starts from, or the check accepts, in addition to R0581's block,
R0587's two changes (the header sentence AB-1.3 and the AB-1.1/AB-1.2 block), pinned by sha256 of the declared patch as B12 pins R0554's hunk. Its `--selftest` mutants still all fail; M0 passes.
The shape (a new base commit vs a pinned extra hunk) is Gate 2's to read; the first is simpler, the second does not move R0581's baseline. [uncertain: Gate 2]

## 4. The tests (AB-4; all host-side; written at Gate 3, fail-first on the base)

T-AB1 `tests/host/check_config_r0587.sh [config.txt]` with `--selftest`, in the verify and in `ctest` (the R0581 form):
  A1 `arm_boost=1` exactly once, uncommented, at the start of its line;
  A2 `force_turbo=1` exactly once (the R-PO lock stays);
  A3 no `arm_boost=0`, no `arm_freq*`, no `over_voltage*`, no `initial_turbo`, no `core_freq`, no `gpu_freq`, no `over_voltage_delta` line (anchored, uncommented, any spacing);
  A4 the comment block directly above the line names R0587 and ADR-0049 A1 and quotes the documentation sentence AB-1.2;
  A5 `arm_boost=1` is after `force_turbo=1` and before `hdmi_group=1`;
  A6 against the base: the only differences are the header sentence and the added block; every option line of the base present unchanged;
  A7 the delivered form (a folder's config.txt): the first comment line and `kernel=` aside, A1-A6 as above.
  FAIL-FIRST: on the base (main fed1f654's config.txt) A1 and A4 FAIL (no line); run and recorded before the edit, as R0585 did.
  SELFTEST mutants (each must fail): the line removed; `arm_boost=0`; `#arm_boost=1`; the line twice; `over_voltage=2` added; `arm_freq=1800` added; `force_turbo=1` removed; the block moved before `force_turbo=1`;
  a second option changed (`scaling_kernel=7`); the comment naming R0586. M0 (the tree's file) passes.
T-AB2 the amended `check_config_r0581.sh` and its selftest pass on the tree; B12 passes with the layer and FAILS without it (shown by running both).
T-AB3 `tests/target/build_r0587_images.sh` (the R0585 script's form, for the delivery only): clean clone of the commit; the shipped image from the R0585 recipe; `cmp` with `kernel8-r0585-shipped.img`
  (sha256 `685a583b…`) must be IDENTICAL; the delivered `config.txt` is `src/hal/rpi4/config.txt` with only `kernel=` changed plus a first comment line, and carries exactly one `arm_boost=1`; SHA256SUMS.
T-AB4 (the reader, under the sitting option chosen): `rule_l_reader.py`'s existing selftest stands; a small `boost_reader_r0587.py` (or the existing reader plus an added `--expect-cyc-min 8.5e9`) FAILs on a capture
  whose pmu-cyc median is under 8.5e9 (a refused boost), on throttled != 0, on a truncated capture; each foreseen failure injected on the PC and shown distinguishable (AB-5.3) before any delivery.
Zero new host C tests: no source changes.

## 5. The sitting (AB-5), by his answer to Q4

AB-5.1 Option (a) [the sitting already made is the row]: Gate 4 states, by script, that (i) the sat folder's `kernel8-r0585-f-spooky-boost.img` has sha256 `d4d2844f…0b9d`, the same as
`kernel8-r0585-f-spooky.img`; (ii) the option lines of the sat folder's `config.txt` equal the option lines of R0587's shipped `config.txt` (kernel= aside); (iii) the capture `logs/r0585_f_spooky_boost.log`
(sha256 `7fc125b2…3f09`) reads rule L 77/77, throttled 0, cyc 8.96-9.01e9. No image is delivered for a sitting; the delivery is the shipped image with the new config.
AB-5.2 Option (b) [one new row]: `kernel8-r0587-f-spooky` (the F image from R0587's commit, bytes = `kernel8-r0585-f-spooky.img` by AB-5.4's argument, config.txt of the commit), Spooky Town, menu closed; log
`r0587_f_spooky.log`; read: boost active (cyc), throttled 0, rule L, his eye and ear. Table form (his rule): kernel / log name / outcome to verify.
AB-5.3 Foreseen failures: `docs/gate0_research.txt` 5.3.
AB-5.4 The kernel bytes: Gate 3 builds the F and the shipped recipes from R0587's commit and `cmp`s them with `kernel8-r0585-f-spooky.img` (`d4d2844f…`) and `kernel8-r0585-shipped.img` (`685a583b…`).

## 6. Rollback and register (AB-6)

AB-6.1 Rollback: delete the line or `arm_boost=0` (no rebuild); or the card folder `kernel8-r0585-shipped` as it stands (the same kernel bytes, 1.5 GHz). The rollback order of CLAUDE.md item 1 gains R0587's
shipped folder at the head and keeps `kernel8-r0585-shipped` next.
AB-6.2 Register rows (`docs/gate1/register_row.txt`): R-ARM-BOOST-REV (the shipped configuration is board-revision-dependent: a board not honouring `arm_boost` runs at 1.5 GHz and has the margin of R0585);
R-BOOST-CYC (cycle-to-time conversions at 1.5 GHz in diagnostics and records, `main.c:5831` etc.).

## 7. Out of scope (AB-7, named)

Any other clock line (`arm_freq`, `over_voltage*`); thermal management (a fan, a heatsink change); editing the 1.5 GHz comments and conversions in source (R-BOOST-CYC); R0586's work; the idle-skip level B and
the lead research's other options (closed or his).
