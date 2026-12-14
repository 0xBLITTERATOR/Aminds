# R0589 specification (DRAFT, revision 2) - the unpaced image

Status: PROPOSED (Gate 1, Sonnet 5.5, 2026-12-14; revision 2 after the blind Gate 2 on Opus, `docs/gate2/review.txt`, PASS WITH CHANGES; each change is traced to its finding in
`docs/gate2/applied.txt`); not ratified; no code. Serves `docs/gate1/adr_draft.txt` (ADR-0095 draft: D1-D8) and cites `docs/gate0_research.txt` as G0.
Items are testable statements; each names the test that reads it (section 3). `file:line` are on main 2c89f06c.

## 1. The mechanism

- **AU-1 (the option; F6).** `src/hal/rpi4/CMakeLists.txt` gains `option(AMINDS_UNPACED ... OFF)`. It is not a term of the cores default (`_aminds_cores_default`, :312-319), the USB default
  (:365-373) or the drives default (:414-421), and no `set(AMINDS_UNPACED ...)` turns it ON. With it ON `add_compile_definitions(AM_CORES_UNPACED=1)`. The macro is named `AM_CORES_UNPACED` so
  that `tests/r0542_frozen_view.py` mechanism (1) (:97, only `AM_CORES*` conditionals resolve OFF) covers main.c: NO main.c declared patch; the only declared layer is the board CMakeLists.
- **AU-2 (ONE closed-world refusal; F2).** `AMINDS_UNPACED=ON` is refused (FATAL_ERROR text naming R0589, ONE message naming the FIRST mismatch, R0562 style, CMakeLists.txt:893-906) unless every
  option of the shipped configuration's computed chain (the predicate S, `_aminds_usb_default` plus the chain, CMakeLists.txt:364-403) has its shipped value: ON = AMINDS_SMP_CORES,
  AMINDS_FLIP_CORE, AMINDS_FLIP_CUT, AMINDS_USB_HOST, AMINDS_USB_KBD, AMINDS_USB_PTR, AMINDS_USB_PAD, AMINDS_USB_PAD2, AMINDS_EXT_DRIVES, AMINDS_DISK_MENU, AMINDS_R0583_SIMD_NEON, and
  AMINDS_KICKSTART_ROM set; AMINDS_LAYOUT default; OFF = AMINDS_BOARD_HASH, AMINDS_CORES_K, _K_ALLP, _K_PROBE, AMINDS_CORES_FORCE_WAIT, AMINDS_CORE0_PROBE, AMINDS_USB_PROBE, AMINDS_FLIP_DIAG,
  AMINDS_FLIP_CAL, AMINDS_ENGINE_PROFILE, AMINDS_NO_MUSIC, AMINDS_SMP_BARRIER, AMINDS_SUBSTRATE_PROBE, AMINDS_VSYNC_ALIGN, AMINDS_VSYNC_PROBE, AMINDS_BRINGUP_STAGES ("one instrument per image"
  is part of the condition). Gate 3 re-reads the current matrix at the code commit; the rule is "every option of the chain at its shipped value", so a later option is covered by construction.
  Also refused unless `AMINDS_IMAGE_NAME` matches `^r[0-9]{4}-u-` and does not contain `shipped`.
- **AU-3 (the one source edit; F14, F20).** `src/hal/rpi4/main.c`, `gov_field_at`: under `#ifdef AM_CORES_UNPACED` the exit test of the loop at :1730-1732 is replaced by an unconditional
  `break` after the body's first execution (the body: `am_audio_rpi4_drain`, and `vs_poll` where compiled). The `cntpct` read is KEPT as a volatile asm (the ON path stays the overrun path) and
  its value is discarded explicitly (a set-but-unused `now` is a -Werror failure, CMakeLists.txt:49-53). `gov_deadline`, the lead sample (:1692-1705) and everything before the loop are
  unchanged and run. With the macro undefined the text is the base's, byte for byte. This is the ONLY `src/hal` line changed (there is no boot line); no line of `src/machine`,
  `include/` or `reference/` changes.
- **AU-4 (the image says what it is; F14, F15).** `_img_cfg` gains `" unpaced=on"` after `" core0-probe=on"` and before `" disk-menu=on"` (CMakeLists.txt:529-532), only under AMINDS_UNPACED. No
  boot line. The image name is `r0590-u-<title>` (built at R0590's commit, AU-9) and obeys the name rule of AU-2.
- **AU-9 (same commit; F5).** The U images are built at the SAME COMMIT as R0590's F and H images (after R0591 lands). The identity proof (AT-3) is re-run at that commit against THAT commit's
  shipped image and its recorded sha256, read from the state file at the time; no fixed shipped file is named anywhere. The reading prints the build commit beside CLOCK.

## 2. The reading (the K reader, `tests/target/read_k_unpaced_r0589.py`, python3 -I -B, a release-local file)

- **AU-5 (validity, each an injected case).** Reads one capture (NULs removed to a scratch copy, the original untouched). INVALID: NO-BANNER; WRONG-IMAGE (no ` unpaced=on`, a shipped banner
  token missing from the FULL shipped token set, the wrong title's diskette, or an F/H banner; F2); SHORT (no status window at the title's stop: SotA t>=270, Capricorn One t>=205, Workbench
  t>=200; a capture whose lines stop with no FATAL is read as `SHORT, no line after t=..`, the WEDGE case); DAMAGED (a status line cut, lost or garbled, or t going back);
  INPUT (F1: defined on the tokens THIS image prints, the `kb:`/`pt:`/`pd:`/`px:` counters of the USB status block, usb_boot.c:1357-1449, e.g. kbwr, wr/rd, pt rep, pd rep, px walk,
  kbd_present: any increase of a counter that carries machine-bound events, first window to last, beyond the idle pattern; the idle pattern is calibrated on a committed paced no-input
  capture, `r0588_f_sota.log`, and stated before any U capture is read; [BI] lines exist only in the hash image and are NOT the test); FATAL, named `FATAL wait=<name>` (a `wait=fq` FATAL fires
  R-FQ-BOARD, F12); BOOST-REFUSED (CLOCK, below, under 1.65e9 at the median: the midpoint of 1.5 and 1.8, R0588's F reader's 8.25e9 / 5 s; F9); THROTTLED (F4: ANY `throttled` word != 0
  anywhere in the capture, bits 17-19 being sticky since boot, main.c:805-806, :2836-2847: INVALID, repeat the capture). The F reader's `BOOST_MIN_CYC = 8,250,000,000`
  (read_f_sota_r0588.py:45) is NOT used as a rule (valid at ratio 100 only); the K reader EMBEDS it as the contrast case of its own test (F17).
- **AU-6 (figures printed, per title).** Per window from t=5: t, frame, ratio, cyc, CLOCK, d_cdrop, d_fdrop, d_frep, lead_min_us, throttled, temp. Headline over t >= 30, windows named: median
  ratio, minimum ratio, the worst phase (the lowest run of consecutive windows, named by t), and the RUN MEAN, exact from the lead: `T_machine / (T_machine - lead_final)` (F10). CLOCK =
  cyc * ratio / 500 per second (the window lasts 500/ratio wall seconds), printed WITH its error bound, under +-0.8 % (+-14 MHz at 1.8 GHz; `|e|/5 + 0.5/ratio`, F9). The "clock-free cost
  cyc/5" is dropped; if printed it is labelled "core-0 cycles per machine second at <CLOCK>; not comparable across clocks". The cdrop+fdrop share per 1000 fields, the build commit. Last lines,
  fixed text: the clock ("at <CLOCK> GHz"); (F8) "capacity of this binary (commit, name); the shipped binary's may differ by up to the layout lottery (R0460: 6.3 % on one title), not
  necessarily the same on every title; differences between titles are this binary's"; (F12) "sustained-overrun throughput of the shipped pipeline; this image cannot attribute it to core 0
  or core 1"; "no bar (ADR-0083 D1.8)" (or the bar, with its stated lottery margin, if he has set one by amendment); and (F9) "ratio is an integer percent: +-0.5 point at every ratio; near
  1.0 the margin above real time is coarse; the run mean is exact". A re-anchor (the lead falling while ratio > 100) is printed `re-anchored at t=..`, not damage. A thermal note: this image draws
  more SoC power than the paced one (core 1 never idles); a throttle is R-FLIP-POWER's trigger and is named (F11). A warning `WARNING flip-stall` in the capture is counted and printed, not an
  invalidation.
- **AU-7 (consistency, derived; F10).** Per window the lead's change is compared with `5 s - 500/ratio` (wall seconds); the tolerance is DERIVED, not calibrated: `0.5 * 500 / ratio^2` (ratio
  rounding) + `|e|` (<= one maximum step, max_step_cck about 45,210 CCK = 12.7 ms) + `20 ms * (1 - 100/ratio)` (aw/status misalignment), about +-32 ms at ratio 130. A window outside it is printed
  as a note, not judged.
- **AU-8 (the twin witness; F13).** Under his Q4 (a) the twin is taken at no extra boot against R0590's paced F run on State of the Art (same commit, AU-9): `--twin <paced.log>`: for each t in
  both captures with the same title, the status tokens frame, pc, dmacon, bplcon0, color00, max_step_cck and the dsk block must be equal; the verdict lists any t that differs. Under his Q4 (b)
  also for Capricorn One and Workbench 1.3 with two extra paced runs.
- **AU-10 (pinned couplings; F16).** The reader's `--selftest` or a structure check pins by text `KS_STATUS_CCK = 5 * CCK_HZ_PAL` (guest.c:771), the ratio expression (guest.c:1258-1262) and
  the order of the status tokens read after `am_bus_cores_quiesce` (guest.c:1241-1274), so a change of guest.c fails a check instead of bending K.

## 3. Tests (all on the PC; written before the code and failing first; release-local under `tests/host/` and `tests/target/`)

| id | reads | what |
|---|---|---|
| AT-1 | AU-1, AU-2 | structure check (R0562's `check_r0562_instrument.sh` P1-P3d shape): the option is `option(... OFF)`, not a default term, no `set()` ON; each refusal configures to its FATAL text in a scratch directory outside every work tree; src/machine, include/, reference/ are byte-identical to the base; `--selftest` mutants each kill a rule, including one mutant each for the closed-world predicate (a chain option at a non-shipped value is accepted), the name rule, and the banner token set (F2) |
| AT-2 | AU-3 | the OFF preprocessor view (`tests/r0542_frozen_view.py`, main.c needing NO new layer, F6) of main.c equals the base's; the ON text differs only inside `#ifdef AM_CORES_UNPACED`; in the ON ELF the loop is located by a property that SURVIVES LTO inlining (gov_field_at is probably inlined into ks_field: the back-edge after the `mrs cntpct` in the function that calls `am_audio_rpi4_drain` from ks_field's body) and has no deadline compare feeding its exit, while the OFF ELF keeps it; a mutant that keeps the compare is killed (F20) |
| AT-2b | D3 | disassemble the ON and OFF ELFs, normalise addresses, LIST the functions whose bodies differ (expected: only those containing gov_field_at's loop); any machine function that differs is reported (not failed) and stated in the reading (F3) |
| AT-3 | AU-4, AU-9, D6 | build identity (R0576's `build_identity` shape; both builds under ONE image name): base vs code commit, every current image cmp-identical with the option OFF (kernel8.img and ELF, fixed SOURCE_DATE_EPOCH); the sha256 of the shipped image OF THE COMMIT BUILT AT, read from the state file, reproduced (F5); the ON image banner holds ` unpaced=on` and the OFF ones do not; the cache reads OFF; the delivery guard (AT-4) is run on the F image it builds (F7) |
| AT-4 | D6 | the delivery guard `check_not_shipped_r0589.sh <kernel>`: `strings` finds no `unpaced=on`; run on the shipped image (exit 0) and on the ON image (exit 1), a mutant that always exits 0 is killed; its standing home is a constraint in STATE_OF_THE_ART_MILESTONE_STATE.md and register row R-UNP-DELIVERY (F7) |
| AT-5 | AU-5, AU-6, AU-7 | the reader's injector (R0588's `inject_sitting_r0588.sh` shape): every INVALID class of AU-5 injected and read as declared, including WEDGE (lines stop, no FATAL), `FATAL wait=fq`, RE-ANCHOR (lead reset), the inverse CLOCK `cyc*500/ratio`, a banner missing one shipped token, THROTTLED in both forms (a current bit 0-3, and a sticky bit 17-19 with later windows clean), INPUT on the usb counters; a synthetic good capture at ratio 130, cyc 6.92e9 reads CLOCK 1.80 and a headline that equals the hand-computed answer and the exact run mean; the contrast case uses the absolute 8.25e9 rule EMBEDDED in the K reader (R0588's reader is on an unmerged branch, F17), which would refuse it |
| AT-6 | D6 | `tests/check_cores_default.sh` CD1 and CD7 and `r0542_frozen_view.py` run on the new text: the exemption entry (with its reason) is present and no stale exemption exists |
| AT-7 | R-FLIP-SCAN | the FP/SIMD scan of ADR-0078 run on the ON ELF as on any image |
| AT-8 | D4 | the repository's verify passes exit 0 with the release's checks registered in the root CMakeLists.txt as the precedents do |
| AT-9 | D3 (d), AU-8, AU-10 | a STRUCTURE check, not a PC demonstration of a board property (F13): the status tokens of AU-8 are read at a step boundary chosen by machine time (guest.c:1237) and color00 after `am_bus_cores_quiesce` (guest.c:1241-1274); the line numbers and the order are pinned by the check, not by prose |

## 4. Out of scope (named)

The Frozen Reference and its board image (R-REF-IMG-SIZE); any change to the machine, `src/machine`, `include/` or `reference/`; a hash stream from the unpaced image; any change to the
shipped `config.txt`; a bar on K; the F reader (annotated only once on main, not edited); R0590's sitting (his board time; the rows are drafted in `docs/gate1/domande_draft.txt`, Q3). R0589
has no board run of its own, so the tool's first board run is R0590's acceptance sitting; R0590's run sheet puts the U rows after F and H and a U failure returns R0589 to Gate 3 without voiding
F or H (F21).
