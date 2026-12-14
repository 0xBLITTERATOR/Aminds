# R0589 specification (DRAFT, revision 1) - the unpaced image

Status: PROPOSED (Gate 1, Sonnet 5.5, 2026-12-14); not ratified; no code. Serves `docs/gate1/adr_draft.txt` (ADR-0095 draft: D1-D8) and cites `docs/gate0_research.txt` as G0.
Items are testable statements; each names the test that reads it (section 3). `file:line` are on main 2c89f06c.

## 1. The mechanism

- **AU-1 (the option).** `src/hal/rpi4/CMakeLists.txt` gains `option(AMINDS_UNPACED ... OFF)`. It is not a term of the cores default (`_aminds_cores_default`, :312-319), the USB default
  (:365-373) or the drives default (:414-421), and no `set(AMINDS_UNPACED ...)` turns it ON. With it ON `add_compile_definitions(AM_UNPACED=1)`.
- **AU-2 (refusals, FATAL_ERROR text naming R0589 and the reason, one per line, in the R0562 style, CMakeLists.txt:893-906).** Without AMINDS_FLIP_CORE; without AMINDS_FLIP_CUT; without
  AMINDS_SMP_CORES; without AMINDS_KICKSTART_ROM; with AMINDS_BOARD_HASH; with AMINDS_CORES_K; with AMINDS_CORES_K_ALLP; with AMINDS_CORES_K_PROBE; with AMINDS_CORES_FORCE_WAIT; with
  AMINDS_CORE0_PROBE; with AMINDS_USB_PROBE; with AMINDS_FLIP_CAL; with AMINDS_ENGINE_PROFILE; with AMINDS_NO_MUSIC. (Gate 3 re-reads the current list of research options: any option
  added on main before the code commit that makes the image "not the shipped machine" is added.)
- **AU-3 (the one source edit).** `src/hal/rpi4/main.c`, `gov_field_at`: under `#ifdef AM_UNPACED` the exit test of the loop at :1730-1732 is replaced by an unconditional `break` after
  the body's first execution (the body: `am_audio_rpi4_drain`, and `vs_poll` where compiled). `gov_deadline`, the lead sample (:1692-1705) and everything before the loop are unchanged and
  run. With the macro undefined the text is the base's, byte for byte. No other `src/hal` line, and no line of `src/machine`, `include/` or `reference/`, changes.
- **AU-4 (the image says what it is).** `_img_cfg` gains `" unpaced=on"` after `" core0-probe=on"` and before `" disk-menu=on"` (CMakeLists.txt:529-532); one boot line, printed once at
  start by core 0 before the machine runs, `[R0589] UNPACED: the pacing wait is removed; ratio reads capacity; audio is not valid` (exact text fixed at Gate 3 and pinned by the reader).
  Both exist only under AMINDS_UNPACED. The image name is `r0589-u-<title>`.

## 2. The reading (the K reader, `tests/target/read_k_unpaced_r0589.py`, python3 -I -B, a release-local file)

- **AU-5 (validity, each an injected case).** Reads one capture (NULs removed to a scratch copy, the original untouched). INVALID: NO-BANNER; WRONG-IMAGE (banner without ` unpaced=on`, or
  the wrong title's diskette, or an F/H banner); NO-UNPACED-LINE (no `[R0589]` boot line); SHORT (no status window at the title's stop: SotA t>=270, Capricorn One t>=205, Workbench t>=200);
  DAMAGED (a status line cut, lost or garbled, or t going back); INPUT (a `[BI]` record that is not an idle status); FATAL; BOOST-REFUSED (CLOCK, below, under 1.7e9 at the median);
  THROTTLED (a window with throttled != 0: that window is excluded and named; all windows throttled = INVALID). The F reader's `BOOST_MIN_CYC = 8,250,000,000` (read_f_sota_r0588.py:45)
  is NOT used (it is valid at ratio 100 only).
- **AU-6 (figures printed, per title).** Per window from t=5: t, frame, ratio, cyc, CLOCK, cyc/5, d_cdrop, d_fdrop, d_frep, lead_min_us, throttled, temp. Headline over t >= 30, windows
  named: median ratio, minimum ratio, the worst phase (the lowest run of consecutive windows, named by t), and the same three for the clock-free cost. CLOCK = cyc * ratio / 500 per second
  (the window lasts 500/ratio wall seconds, since ratio is machine over wall x 100 and the window is 5 machine seconds). The cdrop+fdrop share per 1000 fields. Last lines, fixed text: the
  clock ("at <CLOCK> GHz"), "capacity of this binary, layout lottery not cancelled, a difference under about 6 % between titles is not a difference", "no bar (ADR-0083 D1.8)" (or the bar,
  if he has set one by amendment), and "ratio is an integer percent: coarse below about 1.05". A warning `WARNING flip-stall` in the capture is counted and printed, not an invalidation.
- **AU-7 (consistency note, not judged).** The slope of lead_min_us against the cumulative (500/ratio - 5) differences, printed beside the figures; a large disagreement is printed as a note.
  (Tolerance NOT fixed here: calibrated at Gate 3 on a synthetic and stated before any capture is read.)
- **AU-8 (the twin witness, only if his Q4 takes it).** `--twin <paced.log>`: for each t in both captures with the same title, the status tokens frame, pc, dmacon, bplcon0, color00 and the
  dsk block must be equal; the verdict lists any t that differs (the machine is deterministic to the status boundary; the PC check of that premise is AT-9).

## 3. Tests (all on the PC; written before the code and failing first; release-local under `tests/host/` and `tests/target/`)

| id | reads | what |
|---|---|---|
| AT-1 | AU-1, AU-2 | structure check (R0562's `check_r0562_instrument.sh` P1-P3d shape): the option is `option(... OFF)`, not a default term, no `set()` ON; each refusal configures to its FATAL text in a scratch directory outside every work tree; src/machine, include/, reference/ are byte-identical to the base; `--selftest` mutants each kill a rule |
| AT-2 | AU-3 | the OFF preprocessor view (`tests/r0542_frozen_view.py` with the next layer) of main.c equals the base's; the ON text differs only inside `#ifdef AM_UNPACED`; the objdump of `gov_field_at` in the ON ELF holds no deadline compare feeding the loop's exit and the OFF ELF keeps it |
| AT-3 | AU-4, D6 | build identity (R0576's `build_identity` shape): base vs code commit, every current image cmp-identical with the option OFF (kernel8.img and ELF, fixed SOURCE_DATE_EPOCH); the shipped sha256 reproduced; ON image banner holds ` unpaced=on` and the OFF ones do not; the cache reads OFF |
| AT-4 | D6 | the delivery guard `check_not_shipped_r0589.sh <kernel>`: `strings` finds neither `unpaced=on` nor `[R0589] UNPACED`; run on the shipped image (exit 0) and on the ON image (exit 1), a mutant that always exits 0 is killed |
| AT-5 | AU-5, AU-6 | the reader's injector (R0588's `inject_sitting_r0588.sh` shape): every INVALID class of AU-5 injected and read as declared; a synthetic good capture at ratio 130, cyc 6.92e9 reads CLOCK 1.80 and a headline that equals the hand-computed answer; the same capture read with the F reader's rule would be refused (the case that proves the normalisation matters) |
| AT-6 | D6 | `tests/check_cores_default.sh` CD1 and CD7 and `r0542_frozen_view.py` run on the new text: the exemption entry (with its reason) is present and no stale exemption exists |
| AT-7 | R-FLIP-SCAN | the FP/SIMD scan of ADR-0078 run on the ON ELF as on any image |
| AT-8 | D4 | the repository's verify passes exit 0 with the release's checks registered in the root CMakeLists.txt as the precedents do |
| AT-9 | D3 (d) | only if his Q4 takes the twin: the premise that the status tokens of AU-8 are machine-time functions, shown on the PC (the host exporter or two runs of the paced machine under different load); a premise that fails removes AU-8 and says so |

## 4. Out of scope (named)

The Frozen Reference and its board image (R-REF-IMG-SIZE); any change to the machine, `src/machine`, `include/` or `reference/`; a hash stream from the unpaced image; any change to the
shipped `config.txt`; a bar on K; the F reader (annotated, not edited); R0590's sitting (his board time; the rows are drafted in `docs/gate1/domande_draft.txt`, Q4).
