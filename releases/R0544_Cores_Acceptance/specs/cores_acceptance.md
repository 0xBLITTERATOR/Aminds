# R0544 - specification: the acceptance reading, the board Oracle on three titles, the audit outline

**Status:** Gate 1, revision 1 (2026-10-15), Sonnet 5.5. Authority: ADR-0083 (PROPOSED) D1-D5. Nothing here is built until the ADR is ratified. **No `src/`, `include/`, root `tests/`, `tools/`, `CMakeLists.txt`, `reference/` or `docs/adr/` change is expected.** If Gate 3 finds one is needed, it stops and says so. Everything new lives under `releases/R0544_Cores_Acceptance/tests/` and `docs/`. Paths below are relative to that directory unless they start with `tools/`, `tests/` (root) or `releases/R05..`.

## 1. Files Gate 3 writes

| file | what |
|---|---|
| `tests/host/speedup_reading.py` | the reading (section 2) |
| `tests/host/speedup_reading_2.sh` | its second reader (Perl, `Math::BigRat`, shares no code with the first but the grammar checkers) |
| `tests/host/mutate_speedup_reading.sh` | the mutant runner (2.7) |
| `tests/host/board_oracle_rule.py`, `board_oracle_rule_2.sh` | the verdict of D2 (section 4), first and second reader |
| `tests/target/build_hash_images.sh` | the H recipe (section 3); PROTO `p1_build_hash_images.sh` is its draft |
| `tests/target/control_identity.sh` | the control-identity proof (2.5); PROTO `p1_control_identity.sh` |
| `tests/target/bench_images_r0544.txt`, captures, rule outputs | Gate 4's evidence |
| `docs/closure_audit_draft.md` | section 6 |
| the Italian run sheet | section 5, as a section of `NEXT_BENCH_SITTING.md` (the project's convention) |

The frozen scripts are **imported, never edited**: R0540's `reference_sitting_rule.py` by path (`importlib`, as PROTO does), R0540's `check_reference_grammar.sh`, R0543's two grammar checkers through `tests/check_cores_log_grammar.sh` and `releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh`, `tools/board_compare_exit.sh`, `tests/check_den_worker.sh`.

## 2. The reading (ADR-0083 D1)

### 2.1 Command
`python3 -I -B speedup_reading.py [--identity-proof FILE] [--firmware-note "R=<words>" "C=<words>"] [--c-name r0543-bench-f] [--s-name r0543-bench-s] [--shipped-commit <commit>] [--out FILE] CAPTURE x12`, and `--selftest`.

### 2.2 Inputs and roles
Twelve captures, any order; **each role from its banner** (`=== Aminds IMAGE: <name> [...] ===`), never from the file name; the title from `disk=`. R = `r0540-bench-r`, P = `r0540-bench-f`, S = `--s-name` (default `r0543-bench-s`), C = `--c-name` (default `r0543-bench-f`). Exactly one capture per (title, role). A leading block of `# ` lines (the provenance header of a committed copy) is skipped. **`--c-name` and `--s-name` are the parameters that let R0546 reuse the script on its final image (ADR-0083 D1.9); R and P stay R0540's.** The committed set is: R `01-r-sota`, `04-r-capricorn`, `05-r-wb13`; P `02-f-sota`, `03-f-capricorn`, `06-f-wb13` (all `releases/R0540_Cores_Allocation/tests/target/`); S `r0543_1_s_sota`, `r0543_4_s_capricorn`, `r0543_5_s_wb13`; C `r0543_2_f_sota`, `r0543_3_f_capricorn`, `r0543_6_f_wb13` (`releases/R0543_Cores_Default_Flip/tests/target/`).

### 2.3 What is computed
Per title (stop 180 / 205 / 200), windows as R0540 defines them (`windows_of`: `30 <= t <= stop`, every field read, `throttled` 0, `fields > 0`).
1. **R against C** by `t`: `row_of` of R0540 unchanged (exact/paced by `late == fields`; labels "speedup x", "speedup x F paced: floor", "R paced: no speedup"). Printed: every window where either arm is exact, plus *Capricorn One* t=185-205; counts; `ratio_C` median/min/max; C exact count.
2. **Headline** (ADR-0083 D1.3): *State of the Art* the floors of its R-exact windows; *Capricorn One* heavy phase, if all four windows t=185,190,195,200 are R exact and C paced: mean `ratio_R`, mean `ratio_C`, **floor = mean_C / mean_R** (exact `Fraction`, 3 decimals, half up) and the median of the four floors; else "no heavy-phase floor"; *Workbench 1.3* "no speedup figure: R paced in every common window" or the floors. A floor below 1.000 carries the words "no speedup shown (C is paced)".
3. **Control** (D1.4): on windows where P and S are **both exact**, `d = ratio_S - ratio_P`; per title: count, median, min, max; the verdict "holds" iff count >= 5, `|median| <= 1` and every `|d| <= 2`.
4. **READING line:** `UNAMBIGUOUS` or `AMBIGUOUS: A1 <title> ...; A2 <title> ...` (A1: control fails or fewer than 5 windows; A2: C exact in a common window). Last line: the "not judged" text of R0540 (layout lottery, no bar) plus "R0460's 6.3 % is not cancelled; one R boot per title".

### 2.4 Validity (before any reading); exit codes as R0540's
- **V1** each capture complete to its stop, `t` in steps of 5, no gap or duplicate; the grammar: R and P by R0540's `check_reference_grammar.sh`, C and S by R0543's two checkers on the capture with picocom's text removed (its `run_grammar`). One rejected line is damage (INVALID, repeated); every line rejected is a STOP.
- **V2** banners: known image names; `disk=` equal across the four roles of a title and equal to the recipe's name; R without any `smp` token; P and C with ` smp=on`, C with ` smp-cores=on`, P and S without it; none with a research token, `board-hash=on`, `cores-k=on`, `cores-fw=on`, `cores-depth=`.
- **V3** P, S, C: exactly one G6 line, no other `[SMP]` line, ` smp=3/3` on every status line; C: no `cores:` block; R: no `[SMP]` line.
- **V4** `throttled=0x00000000` on every status line.
- **V5** the firmware statements (R and P: R0540's; S and C: R0543's), printed, not checkable; absent: printed "NOT STATED" on the verdict.
- **V6** the identity of R (R0540's `reference_identity.out`, `check_identity` imported); with `--shipped-commit`, `git diff --quiet f4a805f8 <commit> -- src include tools third_party reference` (C is the shipped machine); with `bench_images_r0543.txt`, the C and S rows quoted.
- **V7** a WARNING, FATAL or `[FAIL]`, an empty capture, a banner with no status line, a second banner: STOP.
Exit: 0 unambiguous; **4 ambiguous** (valid; goes to Francesco); 1 INVALID (repeat); 3 STOP; 2 usage.

### 2.5 `control_identity.sh`
Clones R0540's F commit `90ec97ed` and R0543's S commit `6c5b1c34`, builds each with one image name and the same diskette (*State of the Art*, *Workbench 1.3*), and prints IDENTICAL/DIFFER for `kernel8.img` and the ELF. PROTO: all four IDENTICAL (913,188 and 913,140 bytes). A DIFFER is not a failure of the reading: the control then compares two different machines and the READING line says so ("control premise not proved").

### 2.6 `--selftest`
Synthetic captures built in the script (R0540's `status_line`/`capture_text` pattern), through both readers. Cases, each stated: C1 the PROTO figures reproduced on a synthetic set (R 95/95/95/98 against C 100 gives 1.044 and the median 1.053); C2 a floor below 1 prints the "no speedup shown" words; C3 both-exact prints the quotient; C4 R paced prints no speedup; C5 alignment by `t` (a window with `fields=0` dropped); C6 roles from banners with swapped file names; C7 the control at its edges (median +1 holds, median 2 fails; one window at -2 holds, at -3 fails; 4 windows indeterminate) and A2; C8 validity cases V1-V7 of R0540's C5-C9; C9 a `# ` header skipped; C10 `--c-name` for another image; C11 usage (fewer than twelve is exit 2); the exit code 4.

### 2.7 Mutants (each must change the verdict or a printed figure, killed by its target)
M1 `late == fields` to `late >= fields - 1`; M2 floor computed `ratio_R/ratio_C`; M3 headline as the median instead of the mean quotient; M4 control tolerance 1 to 3; M5 control windows taken where either is exact; M6 A2 removed; M7 min windows 5 to 1; M8 role by file name; M9 the heavy-phase window set 185-200 to 185-205; M10 `fields > 0` removed; M11 V6 git check removed; M12 the "no speedup shown" words removed; M13 R paced still prints a quotient. The unmutated copy passes first; an anchor not found is a runner error (exit 2). The second reader must agree with the first on every case and on the real captures (PROTO's Perl reader already does on the figures: `p1_speedup_reading_2.out`).

### 2.8 PROTO result (the figures the script would print, on the committed captures)
*State of the Art*: R exact in 3 of 31 windows: floors **0.990** (t=90, R 101), **1.010** (t=100, R 99), **1.000** (t=105); no speedup in the other 28. *Capricorn One*: R exact in 5 of 36: floors 1.053, 1.053, 1.053, 1.020 (t=185-200) and 0.877 (t=205, R 114); **heavy-phase floor 100.00 / 95.75 = 1.044** (400/383), median of the four 1.053. *Workbench 1.3*: no figure (R paced in 35 of 35). C exact in no window; `ratio_C` is 100 in all 102 windows. Control: *State of the Art* 31 windows, median 0, range -1..+1; *Capricorn One* 14, median 0, -1..0 (heavy phase identical: 76, 76, 76, 78 on both days); *Workbench 1.3* 35, median 0, -1..+1: holds. **READING: UNAMBIGUOUS.** Limits of PROTO: no grammar checker, no `--selftest`, no identity proof.

## 3. The H recipe (D2.1, D2.4)

`tests/target/build_hash_images.sh <commit> [out-dir]` (draft: PROTO `p1_build_hash_images.sh`, R0542's H branch). `<commit>` is a commit of `main` or of R0544's branch whose `src include third_party reference` equal `f4a805f8`'s. Steps: a clean `git clone --no-checkout` at the commit outside every work tree (so the build identity is the commit, not `unknown-dirty`; R0542's recorded deviation from `git archive`); two images, fresh named directories, `-DAMINDS_IMAGE_NAME=r0544-bench-h` (13 characters, as `r0542-bench-h`), `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF`, the Kickstart ROM read in place:
`build-r0544-h-capricorn` with "Capricorn One (Cydonia).adf", `build-r0544-h-wb13` with "Wb13_1.adf". Checks per image: the configure prints `R0542 cores: ON` and `FORCE_WAIT: OFF`; the banner holds `smp-cores=on`, `board-hash=on id=<commit>` without `-dirty`, `disk=<name>`, the image name, and none of `cores-k=on`, `cores-fw=on`, `cores-depth=`, `smp-bar=on`, `smp-fault-test=on`, `line-profile=on`; `tests/check_den_worker.sh <elf> H` and its `--selftest`. One check on the tree: the `git diff` above empty. **The comparison tools** from the same clone: `cmake -S <clone> -B build-r0544-cmp -DCMAKE_BUILD_TYPE=Release; cmake --build ... --target refexport_new oracle`, and `refexport_new --version` must print `refexport id=<commit>` (board_compare refuses otherwise). Output `build-r0544-cmp/bench_images_r0544.txt` (sizes, sha256 of images and ELFs).
**PROTO** (commit `d5be7717`, scratch, deleted): all checks PASS; *Capricorn One* 941,928 bytes sha256 `e605a993...`, *Workbench 1.3* 941,896 bytes `40c946fa...`; the host exporter wrote 3,200 `F` lines for each title (14.7 s, 16.4 s). Gate 3 repeats on its own commit; the sha256 above is not the sitting's.
**Pre-sitting host check (A-Q1 (vii)):** `refexport_new --rom ROM --adf ADF --fields 3200` runs clean for each title; `board_compare.sh --selftest` passes.

## 4. The verdict of D2 (`board_oracle_rule.py`, second reader `board_oracle_rule_2.sh`)
Inputs: the two captures, the two `board_compare_exit.sh` outputs (the `EXIT n` line is written by the tool), the grammar outputs. Per boot (role: the banner's disk; boot 1 *Capricorn One*, boot 2 *Workbench 1.3*): banner `r0544-bench-h`, `smp-cores=on`, `board-hash=on id=<the exporter's id>`; `PASS over n fields`, n >= 3,000, EXIT 0; the `BF:` line with `<k>` equal and `<u>` printed; no `FATAL`/`WARNING`/`[FAIL]`; `check_cores_log_grammar.sh` passes (its one `[FAIL]` on a cut `[BF]` tail is the cut tail set aside: the tools say so, as in `sitting_b2/gram_1_h.out`); at least 3,100 `[BH]` lines or the 205 s stop. Verdict `BOARD ORACLE: PASS | FAIL | DAMAGED | STOP`; exit 0, 1, 3, 4. Mutants: a `[BH]` digit, n = 2,999, a missing `BF:` line, a `FATAL`, the roles swapped, the wrong disk. V5 firmware: Francesco's words, printed.

## 5. The Italian run sheet (content; one section of `NEXT_BENCH_SITTING.md`, about 10 minutes)
- **Che cosa e perché**: la scheda calcola, con Denise sul core 1, quello che calcola l'host, ora anche su *Capricorn One* e *Workbench 1.3*; due avvii a freddo, circa 3.100 quadri ciascuno (circa un minuto e mezzo di cattura); dichiarato: si vede il primo minuto, non la fase pesante.
- **Immagini pronte** (le costruisce la sessione): tabella con avvio 1 *Capricorn One* e avvio 2 *Workbench 1.3*, kernel da copiare come `kernel8.img`, byte, sha256, disco, nome della cattura, "fermati a 3.100 righe `[BH]`"; ordine rispettato.
- **Collegamenti**: RX adattatore su GPIO14 (pin 8), masse comuni, HDMI come sempre, niente Pico/tastiera/mouse/joystick; **la SD**: in `/aminds/disks/` solo il disco dell'avvio, con il nome esatto (`Capricorn One (Cydonia).adf`, poi `Wb13_1.adf`); gli altri nella cartella `parcheggio`; firmware `start4.elf` del 18/06/2026 senza `armstub*.bin` (conferma a parole tue, riportate così come sono); `config.txt` invariato.
- **Per avvio**: copia il kernel giusto; apri picocom (115200, `/dev/ttyUSB0`) salvando con il nome della tabella (le righe di picocom le tolgono gli strumenti: tua decisione "D1 a"); `watch -n 5 "grep -ac '^\[BH\]' <cattura>"`; avvio a freddo (stacca, 5 secondi, riattacca, cronometro); non toccare niente; fermati a **almeno 3.100** righe o a **205 secondi**; stacca, chiudi la cattura.
- **Normale**: una riga `[SMP] cores 1-3 arrived 3/3 ... core0-fp=ok`, righe `[BH]`/`[BF]`, in coda alla riga di stato ` cores: kind=h ...`; ultima riga tagliata dallo spegnimento (tua decisione "riga tagliata: a.").
- **Fermati-e-dimmelo, non ripetere**: `FATAL`, `WARNING`, `[FAIL]`, blocco, cattura vuota o ferma a `[BOOT] 3`, riga `[SMP]` mancante; si ripete solo su indicazione (byte perso, disco o kernel sbagliato).
- **La regola esatta** (D2.2) e in parole semplici; **dopo**: dischi rimessi, catture in `logs/`, conferma del firmware, e (non si giudica) se lo schermo o l'audio sono sembrati diversi.
- La sessione si ferma al sitting (CLAUDE.md): la validazione sulla scheda è di Francesco soltanto.

## 6. The closure audit: outline and draft (D5)
`docs/closure_audit_draft.md`, written at R0544's Gate 5 and brought up to date at R0546's; **put to Francesco only after R0546**. Outline: (1) what the milestone was asked (the objective and the acceptance, quoted); (2) the evidence per sentence: the Oracle on host (R0541, R0543 Gate 4: epsilon = 0 on three titles) and on board (R0542 (b), R0544 D2), the speedup lines of D1 with their limits, the tripwire (met, closed); (3) the placements made (Denise on core 1; presentation, R0546) and not made, with the reasons; (4) the register, row by row, with the proposed disposition and who owns it next (the table of G0 4.3 updated: E-PRES-FULL per D3 and R0546, R-DN6, R-FLIP-L1D, R-FQ-BOARD, R-C-OUTPUT, G-GIC, R-SMP-PREFETCH offered once, the presentation and HAL-half rows re-homed, the Reference's residual rows listed); (5) the context line in cycles, labelled; (6) the effect of R0546 on D1.9 (R-ACC-REPEAT); (7) what he decides: the words "Chiudo ..." and the row answers. R0544's draft covers (1), (2) as far as R0544's evidence goes, (4) as it stands, and marks every row R0546 may change.

## 7. Gates
Gate 2: blind, Sonnet (recorded deviation). Gate 3: sections 1-5, host checks (`--selftest` both readers, mutants, the frozen checks unchanged, `verify_quotes.sh` both). Gate 4: **Francesco's two boots, his alone**; the session stops there, then runs the readings on the committed copies and a second reader on a fresh clone. Gate 5: freeze with the audit draft; the milestone stays open for R0546. If the reading is AMBIGUOUS the session reports and does not run Q3 (b).
