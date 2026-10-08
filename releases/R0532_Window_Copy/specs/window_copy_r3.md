# R0532 — specification, revision 3, revision 2 of this file (a separate file; `specs/window_copy.md` revision 2 stays as ratified): the row buffers' 16-byte alignment, the PMU on the Kickstart status line, the tests, and the next board sitting (against ADR-0072 Amendment A2 revision 2, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gate 3 (return), 2026-10-08. Draft; nothing committed. Revision 1 of this file was drafted at `5da49174`; the blind Gate 2 of A2 and of that file returned FAIL (B1–B4, C1–C12, `docs/gate2_blind_review_a2_1.md`); this is the revision that applies every finding.

Authority: Manifest v2.1, ADR-0072, **A1 (ratified)**, **A2 revision 2 (`docs/adr_0072_a2.md`, Proposed, Francesco's)**, the Release Document, this file; revision 2 of the specification (`specs/window_copy.md`) governs everything this file does not change. Marks as in A2: [measured] / [read] / [inferred] / [hypothesis] / [unverified]. Every number below is from `docs/adr_0072_a2.md` and its logs `logs/r0532a2r2_*` unless marked.

## Revision 2 of this file — what changed, per finding

| finding | answered in |
|---|---|
| **B1** P3 unfalsifiable | **§6**: P1–P4 and the decision table rewritten. No IPC clause; `brmis` as an absolute count, `brmis(K) > brmis(C)` required for an excuse and `brmis(K) < brmis(C)` for a surplus flag (the share `brmis/brpred` moves by itself when the copy's branches leave the denominator); the bill at R0460's 10 to 20 cycles a mispredict against a **stated** interval prediction (+2.2 to +4.3 points, tolerance one point); symmetric; R-PRES-COPY stays open under P3. Worked thresholds in §6 |
| **B2** ADR-0057 not named; cadence; scope | §1.2 (the poll at each line boundary; image scope; the gap computed); A2 Amends 5 and 6, Q2 |
| **B3** structure check silenced | **§1.3** corrected ("nothing else changes" was wrong: seven further files change, named); **§1.1** the parser amendment; **§4** mutants M-B3a and M-B3b; `mutate_denise_alignas.sh` (HEAD 53 / D1 + fix 53 / mutant FAIL) |
| **B4** board-hash part dropped | **§6 Part 3**, a required part; the pass rule and the run-sheet text say so; **§5** K-hash; A2 *The hash part* (the 2026-10-08 sheet omitted it) |
| **C1** pin text | §1.1 "Pins" |
| **C2** `check_citations.py` | §1.1 "Pins"; **§2.5** (item 4 re-specified) |
| **C3** completeness claim | A2 *What does not change*; §3 |
| **C4** R-ROW-ALIGN | §1.1 (the asserts, prototyped, `_Alignof(am_present_log_t)` among them); **§4** (A-3d: the offsetof asserts pass by coincidence, the `sizeof`/`_Alignof` asserts and the tier check kill it) |
| **C5** `a64.py` loud | **§2.3** (raises; `--selftest`; `analyse.py` exits 3 on an unexpected call-site shape) |
| **C6** R-PRES-COPY closing | **§6 "Closing R-PRES-COPY"** (needs Part R) |
| **C7** R-LAYOUT-LOTTERY | A2 Register; §6 P3 |
| **C8** R's provenance | **§5** (the patch's sha256; the run sheet records it) |
| **C9** citations | corrected; `am_denise.h:61-70` and `:66-68`, `am_present.h:59`, `am_pmu_rpi4.h:18-26` |
| **C10**, **C11**, **C12** | A2 (D3, Context, Measured) |
| minor 1–4 | §1.2 (`begin()` first; the baseline snapshot; the backstop), §6 V and P2 ("mean over steady-state windows"; `max_step_cck` exactly equal) |

## 1. Changes (all behind A2)

### 1.1 D1 — alignment (headers), the pins, the structure check, the asserts

`include/aminds/am_denise.h`: `_Alignas(16)` on `colour`, `code`, `spr` of `am_den_row_t` (struct `:61-70`, the three arrays at `:66-68`) and on `den_line`, `den_code`, `den_spr` of `am_denise_t` (`:91-93`). `include/aminds/am_present.h:59`: `_Alignas(16)` on `am_pres_row_t.colour`. Comment at each: "R0532 A2.D1: 16-byte aligned so that the board's `memcpy` takes its 16-byte `ldp`/`stp` path; a performance contract, not a semantic one (R-ROW-ALIGN)". Resulting sizes [measured]: `am_den_row_t` 3,680 (`colour` 16, `code` 1,840, `spr` 2,752, `flags` 3,664); `am_denise_t` 15,744 (`den_line` 544, `den_code` 4,192, `den_spr` 6,016, `ring` 8,336); `am_machine_t` **1,486,032**; `am_pres_row_t` 1,856 (`colour` 32); `am_present_log_t` **966,704**.

**R-ROW-ALIGN, in the headers (prototyped in `ii16.patch`, C4).** `am_denise.h`: `offsetof(am_den_row_t, colour/code/spr) % 16 == 0`; `offsetof(am_denise_t, den_line/den_code/den_spr) % 16 == 0`; `sizeof(am_den_row_t) % 16 == 0` and the three line buffers' half-stride `% 16 == 0` (the second half is aligned only if the stride is); `_Alignof(am_den_row_t)` and `_Alignof(am_denise_t)` `% 16 == 0`. `am_present.h`: `offsetof(am_pres_row_t, colour) % 16 == 0`, `sizeof(am_pres_row_t) % 16 == 0`, **`_Alignof(am_pres_row_t)` and `_Alignof(am_present_log_t)` `% 16 == 0`** (the board's `g_pres_log` takes its alignment from its type). `am_machine.h`: `_Alignof(am_machine_t) % 16 == 0`. (Revision 1 of this file put the machine's assert in "`am_denise.h`/`am_present.h`" and did not prototype any.)

**Pins** (C1), each "R0532 A2.D1: was 1,486,008" as the earlier ones carry theirs, and **the text that prints the figure, not only the number**:
- `src/hal/rpi4/main.c:218` `_Static_assert(sizeof(am_machine_t) == 1486032u, …)`; and the history comment above it gains an R0532 paragraph (the R0528 paragraph at `:210` stays: it is history).
- `src/hal/rpi4/mmu.h:22`: "am_machine_t is 1,486,032 bytes since R0532 (…) - it was 1,486,008 bytes since R0528 (…)".
- `tests/machine/test_disk_drive.c:1405` (`CHECK` and its comment), **`:1406` the failure message "*** sizeof(am_machine_t) is 1,486,032 - …"** (it printed 1,486,008 inside a PASS line under the new figure in revision 1's candidate: `logs/r0532a2_verify.log:40297`), **`:1413` the history string** (R0532's sentence added), `:1417` (the second `CHECK` and its comment).
- `docs/check_citations.py:339-341` (C2, R0532's own checker): the layout sweep accepts the pre-A2 layouts on a pre-A2 tree and `[32, 1856, 16, 3680, 966704, 1486032, 544, 1840]` on a tree whose `am_present.h` carries `_Alignas(16)`.

**The structure check's parser** (B3). `tests/check_denise_process_structure.sh:135-138` (rule (5)(9)): strip `_Alignas(...)` before reading a member, **and** make a declaration that yields no member name a FAILURE ("declarations this check's parser could not read"), under the same "a ratified rule changed it" precedent the script records at `:142-149` (R0528: "amended where it lives because a ratified rule added the member"). [measured] HEAD 53 fields PASS; D1 with the old parser 50 fields PASS (three members silently dropped: `den_line`, `den_code`, `den_spr`); D1 with the new parser **53 PASS**; mutants in §4.

### 1.2 D2 — the instrument (HAL only; amends ADR-0057 D2.2 and D6.0)

`src/hal/rpi4/am_pmu_rpi4.h/.c`: `int am_pmu_rpi4_snapshot(uint64_t *cycles, uint64_t event[AM_PMU_RPI4_COUNTERS]);` — polls, reads `PMCCNTR_EL0` and the six counters, re-reads `PMOVSCLR_EL0` and loops while any overflow flag is set (so a wrap between poll and read is counted before the value is trusted); returns 1 when `begin` succeeded and the cycle counter's `w31` count is 0, else 0; and `uint32_t am_pmu_rpi4_wraps(unsigned i)` (each counter is printed beside its wrap count, ADR-0057 D2.2). Totals are `counter + (wraps << 32)` (`am_pmu_total`). The header's comment on `poll` ("never inside the model's step loop") is amended in the patch to say what is now true.

`src/hal/rpi4/guest.c`, `guest_run_kickstart`:
- `pmu_ok = am_pmu_rpi4_begin();` at the top of the stage, before `am_machine_init` (minor 1: the probe's spin is in no window). The first window's baseline is a `snapshot` taken straight after `mark_t = timer_now();`, and again in the rewind guard **after** its three baselines (`tests/check_kbd_reset.sh:116-121` reads `mark_cck=…; mark_t=timer_now(); am_line_watch_rebase(&watch,m);` as text; the first draft of this patch put the PMU re-baseline between them and failed that check).
- **The poll is `am_pmu_rpi4_poll();` as the first statement of the existing `if (b & AM_LINE_WATCH_LINE) {` block** (every line boundary, about 15,625 a machine-second), not every 4,096 steps (B2). The gap between two polls is one line plus the longest single step: 12.8 ms of machine time at the 45,210-CCK step (`logs/r0532_A2_recovered.txt:16`), at most about 17 ms of wall time at `ratio` 75, against 0.95 s (the core's 3-issue ceiling) and 1.33 s (`src/hal/rpi4/am_pmu_rpi4.h:19-21`): 56 and 78 times inside. §6 V requires `max_step_cck` ≤ 100,000 in every window of the sitting, which bounds it at 28 ms of machine time, 0.28 s of wall time even at `ratio` 10. A timer was considered and rejected (A2.D2 (b)).
- The status block takes the snapshot at the same instant as the line's `now = timer_now()`, and prints, before `on_status`: ` pmu: inst=<d> cyc=<d> brmis=<d> brpred=<d> l1d=<d> ipc_x100=<n> w=<six wrap counts, "/"-separated>` (deltas of the 64-bit totals since the previous status line's snapshot; ` pmu=void` when `begin` failed or `snapshot` returned 0). The status line stays one physical line (ADR-0059 D3). The two zero-initialised arrays of the first draft are not initialised (under `-flto` a 48-byte initialiser became a call to `memset`, which the image does not link — the build failed; the arrays are written whole by the baseline snapshot before any use).
- **Image scope:** every image that carries the Kickstart stage (bench, hash, write-and-reboot, shipped Kickstart). The R-PO and R0375 stages are unchanged. The patch is unconditional inside `guest_run_kickstart`, which is what this sentence says.
- The prototype is `docs/a2_prototypes/iii.patch` (3 files; applies to `445d0968`, and with offsets to `d5420e39`, the `r0528-bench` tree). **No model file changes.**
- *The snapshot assumes the overflow flag is visible to the following `mrs` without an `isb` after a wrap* (unsourced). The backstop is §6 V's IPC band: a lost wrap of 4.3 × 10⁹ in about 2 × 10¹⁰ instructions moves a window's IPC by about 0.57 [inferred], out of 1.5 to 2.5.
- **Not in the base: the copy bench** (`docs/a2_prototypes/bench.patch`, A2.D2 (c), Q2b): built, host-tested, boot-checked, refused by `tests/check_component_observation.sh` rows (8) and (17). If Francesco takes it, §6 is re-derived from its reading before the sitting.

### 1.3 What changes, and what is not changed (B3: revision 1 said "nothing else changes")

Files changed by A2, complete [measured: `git diff --stat` of the candidate]: `include/aminds/am_denise.h`, `am_present.h`, `am_machine.h` (D1 and its asserts); `src/hal/rpi4/main.c`, `mmu.h` (pins), `am_pmu_rpi4.c`, `am_pmu_rpi4.h`, `guest.c` (D2); `tests/machine/test_disk_drive.c` (pins); **`tests/check_denise_process_structure.sh` (the parser)**; `releases/R0532_Window_Copy/docs/check_citations.py` (the layout sweep). Not changed: `freestanding.c` (A1.D4 as ratified), the window, the log's statements, the drain, `fb_on_line`, the exporter, `reference/`, any other frozen release's tests.

## 2. Image checks (Gate 3 repeats on the committed tree)

1. `tools/check_rpi4_boot_image.sh` (toolchain's objdump/nm/readelf): 40 PASS 0 FAIL on `-bench`, `-hash` and the control [measured on the prototypes: 40/0 on all four rev-2 images and on revision 1's seven].
2. `tests/host/image_sweep.sh` on both: no `memcpy` call before `mmu_enable`; the clone has 0 `bl` inside [revision 1 measured; re-read on the rev-2 images].
3. **Tier check, new** (`tests/host/tier_check.sh`, to be written at Gate 3 from `analyse.py` and `a64.py`): for the candidate ELF, `analyse.py` finds the four call sites itself (the `bl` targets in `am_denise_replay*` and `am_bus_deliver_rows*`), resolves the function **each** calls (`memcpy.isra.0`, or a `memcpy.constprop.N.isra.0` clone — the image decides), executes it on the real addresses (`nm` + `offsetof`) for the four ring/slot parities, and requires: every destination byte written exactly once; Denise's three copies' destination and source **0 mod 16** in every combination; the instruction count of each **at most 600 / 320 / 320** (measured 486 / 258 / 258; the 8-byte tier would be about 1,150 / 590 / 590) and the log's copy **at most 1,000** (measured 881; the 4-byte tier is 1,629). **It fails loudly, never silently:** `a64.py` raises on any operand form it does not implement (`asr`, `ror`, `uxtw`, `sxtw`, a shifted operand of `cmp`/`tst`, …; `python3 a64.py --selftest` proves nine) and on any mnemonic it does not know; `analyse.py` exits 3 if the call sites are not three and one (an inlined copy: it then requires the region count instead, written at Gate 3); the coverage self-check stays as a second guard (C5). This is the check that keeps D1 from being silently undone (R-ROW-ALIGN). It does **not** apply to the `r0528` tree's image (inline loops).
4. Handler diff, recorded not gated: the number of `handle_*` functions that differ between control and candidate (101 on the prototypes).
5. **Gate 4 item 4 re-specified** (C2; rev 2 §7 item 4 said "`docs/check_citations.py` exit 0 after the final text"): at HEAD `445d0968` the checker already fails **nine** checks unrelated to A2 (four quotes and three line checks against `docs/adr/0072-presentation-detached.md`, whose text moved when A1 was ratified; the `memcpy` call-site sweep — `am_bus.c:1427` is now `:1439`; the Release Document's Gates row), so exit 0 cannot be reached by A2 alone. Item 4 becomes: run it on the committed tree; **its layout sweep must pass** (the amended assertion above), and every other failure is either fixed or recorded with its cause in the Gate 4 record.

## 3. Host tests of the candidate [measured on the scratch tree D1 + D2]

T-PICT-W (`tests/host/pict_window_run.sh`, base = HEAD tree, changed = D1+D2 tree): State of the Art 12,800 flips `4be2baf2c4716c47`, Capricorn One 11,265 `864df0cdceb7dd1d`, Workbench 1.3 6,000 `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows**; markers = fields_closed (`logs/r0532a2r2_pict_window.log`). `verify`, T-WIN, T-MEMCPY, the structure check and its mutants, the row-alignment mutants and the rest: A2 *Verification*. Gate 3 additionally runs T-DIFF (R0528's `diff_titles.sh`) and the Oracle (ε = 0) at Gate 4 as for A1.

## 4. Mutants (Gate 3 to build; each must be killed by the tier check or the asserts)

| mutant | killed by |
|---|---|
| A-1 remove `_Alignas(16)` from `den_line` (or from the row's three arrays) | tier check (Denise `colour` copy leaves the 16-byte path: ≥ 1,000 instr) and the `offsetof` / `sizeof` / `_Alignof` asserts [measured, `mutate_row_align.sh`] |
| A-1c remove it from `am_den_row_t.colour` **alone** | an **equivalent mutant**: `colour` is at offset 16 of a 16-aligned type, no byte moves; nothing kills it and nothing should |
| A-2 remove it from `am_pres_row_t.colour` | tier check (log copy ≥ 1,500) and the asserts [measured] |
| A-3d `_Alignas(8)` instead of 16 on Denise's six members | **the `offsetof % 16` asserts do not fire** (544, 4,192, 6,016, 16, 1,840 and 2,752 are multiples of 16 by coincidence: the review's finding C4, reproduced); killed by `sizeof(am_den_row_t) % 16`, the half-stride, and `_Alignof(am_denise_t)` / `_Alignof(am_machine_t)`, and by the tier check [measured] |
| A-3 `_Alignas(8)` on all seven | the same, and the log's `colour` lands at 24 (not a multiple of 16) and `_Alignof(am_present_log_t)` is 8 [measured] |
| A-4 stale size pin left at 1,486,008 | the existing `_Static_assert` (`main.c:218`) and `test_disk_drive` |
| A-5 `snapshot` without the re-read loop | not killable on the host (registers); killed by review and by the sitting's `w31`/IPC validity clauses (§6 V) — declared as not killable on the host |
| **M-B3a** under D1, `den_line`'s reset line removed from `am_denise_reset` | the amended structure check, rule (5)(9): FAIL naming `den_line` [measured]; the *old* parser passes this mutant over 50 fields |
| **M-B3b** a member in a form the parser cannot read (`__attribute__((aligned(16)))`) added to `am_denise_t` | the amended structure check's new guard: FAIL "could not read" [measured] |
| **M-C5** an operand form `a64.py` does not implement | `a64.py --selftest` (nine forms raise) and the tier check (exit non-zero) [measured] |

## 5. Sitting kernels (built at Gate 3 from the committed tree; paths, bytes and sha256 recorded then, never from the prototypes)

| | kernel | what it is |
|---|---|---|
| **C** | `r0532-ctl` | HEAD + D2: A1's tiered `memcpy`, the window, the instrument. **The control.** |
| **K** | `r0532-bench` (A2) | HEAD + D1 + D2. **The candidate.** `git diff --stat C K -- src include` must show only the D1 headers, the pins and the asserts. |
| **K-hash** | `r0532-hash` | **K as a hash image** (`AMINDS_BOARD_HASH=ON`, the same Kickstart ROM, the disk *State of the Art (Spaceballs).adf* — one disk on the card; the naming and options as the Gate 3 image `r0532-hash` had, `docs/gate3_implementation_notes.md:32`), built from the **same committed tree as K**, so that its `board-hash=on id=<commit>` banner is clean. **Required** (B4). |
| **R** (optional; needed to close R-PRES-COPY) | `r0528-ins` | the `r0528-bench` tree (`d5420e39`) + the same `iii.patch` (it applies with offsets): the original R-PRES-COPY control with the instrument. **R is not a committed tree** (C8): its provenance is `d5420e39` plus the patch, and **the run sheet records the patch's sha256** (prototype: `iii.patch` sha256 `62df53df195afb4b7fd7c3caf9deb10ce2c9c0e59391123f284b461535d90bc3`), the resulting `kernel8.img` sha256 and byte count, and `git diff --stat d5420e39 <K's commit> -- src include`. |

Prototype identities, **indicative only**: `ctl` 894,060 bytes sha256 `9066c17906841f44…`; `K` 891,996 bytes `4ab0bb435b1649e3…`; `K-hash` 912,048 bytes `a0d6ba07bfc63734…` (State of the Art); `R` 894,612 bytes `2a79bcd2a910b4c5…`. Handler diff [measured]: K against C **101**; R against C 106; R against `r0528-bench` 135.

## 6. The next board sitting (Francesco's; about 25 minutes; the run sheet in Italian is written at Gate 4 from this section)

**Standing preconditions, each with its gesture** (as `NEXT_BENCH_SITTING.md` states them, last 2026-10-08): Pico GP0 (pin 1) to Pi GPIO15 (pin 10); common grounds — Pico pin 3, Pi pin 6 and the adapter's ground (without them the keyboard link has no reference and the console shows garbage); the adapter's RX on the Pi's GPIO14 (pin 8); the Pi from its own supply, the Pico from the Pi; **keyboard plugged into the Pico before power**; each capture opened **before** power-on and kept open through power-off: `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_<name>.log` (a different name each time: the 2026-10-08 capture `r0532_A2.log` was overwritten by an empty session). **The card, once, before Part 1:** `/aminds/disks/` holds exactly `State of the Art (Spaceballs).adf` (the name all the kernels are built with) and nothing else that is not a copy — every other `.adf` moved into a subfolder first (folders are ignored); no disk of his can be touched. **Between parts:** (1) power off; (2) card out; (3) on the PC copy the next `kernel8.img` over the boot partition's; (4) card back; (5) open the next capture, then power on. The banner is read first: a wrong banner stops the part.

- **Part 1 — C (`r0532-ctl`), `r0532_S1.log`:** *State of the Art* from power-on, **2 minutes**, hands off. He looks and listens (tearing, the horizontal lines he saw on 2026-10-08, audio gaps).
- **Part 2 — K (`r0532-bench`), `r0532_S2.log`:** the same.
- **Part 3 — K-hash (`r0532-hash`), `r0532_S3.log`, REQUIRED:** *State of the Art* from power-on, hands off, until the capture shows 3,000 `[BH]` lines or five minutes, whichever is first. Then `tools/board_compare.sh r0532_S3.log <ROM> <the ADF>`, which must print **`PASS over n fields` with n ≥ 3,000** (R0522's passed over 17,702). It refuses a dirty build id, so the image is built from the committed tree. It is the only proof that the board's own struct layout (D1 moved it) produces the host's state.
- **Part 4 (optional, +3 minutes; required to close R-PRES-COPY) — R (`r0528-ins`), `r0532_S4.log`:** the same as Part 1.
- **Build provenance in the run sheet:** each image's commit and `git diff --stat C K -- src include` (K against C: D1 only), each sha256 and byte count, R's patch sha256.

**What is read, by me, from the captures (same `t=`, status lines 5 s apart, windows `t` = 65 to 120 for the steady state, N = 12):** `ratio`; `pmu:` `inst`, `cyc`, `brmis`, `brpred`, `ipc_x100`, `w=`; `max_step_cck` and `late` (the model's work, equal in every window if the machines are equal); `throttled`; `pres_inline`.

**The pass rule, written before the sitting.** Steady state = the windows with `t` ≥ 65 common to the parts (12 windows); every figure below is the **mean over those windows**, taken at the same `t` in the parts compared.

*Definitions.* `g` = `ratio`(K) − `ratio`(C), in points. `dI` = `inst`(C) − `inst`(K). `M` = `brmis`(K) − `brmis`(C), an **absolute count** a window (not the share `brmis/brpred`: when the copy's branches leave the denominator the share moves by itself). `u` = `cyc`(C) ÷ `ratio`(C), the cycles one point of `ratio` is worth (about 1.3 × 10⁸ at `ratio` 75). `b10(M)` = 10·M ÷ `u` and `b20(M)` = 20·M ÷ `u`, in points: the mispredict bill at **R0460's pre-declared 10 and 20 cycles a mispredict** (`releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md` §3). **The prediction** is the interval **[2.2, 4.3] points** of `ratio` for the copy's removal (A2, *Measured*: one to two cycles a byte against the cycles actually spent), **with a tolerance of one point** (the control's repeat spread: at most 1 point at one `t`, 0 elsewhere — `docs/gate4_board_sitting_partA.md`): so the interval the sitting must land in is **[1.2, 5.3]**.

- **V — validity first, else the part is void and repeated:** banners right (the hash part: `board-hash=on id=<commit>` without `-dirty`); `max_step_cck` **exactly equal** across the compared parts at every `t` of the steady state, and `late` within 1; **`max_step_cck` ≤ 100,000 in every window** (the poll-gap bound, §1.2); no `pmu=void` after `t` = 10; `throttled=0x0`; **`ipc_x100` between 150 and 250 in every window** (R0460 §1 saw 191 to 204; this is also the backstop for a lost wrap); `w=` printed; temperature recorded (the 2026-10-08 A2 ran 6 degrees warmer: recorded, not corrected). A void part is repeated; two void repeats stop the sitting and go to Francesco.
- **P1 — the copy is gone (instructions):** the prediction is `dI` = **1.685 × 10⁹** a window (21,703 instructions a line: Denise's 20,955 on 78,125 lines and the log's 748 on about 64,100; A2, *Measured*). **P1 holds if `dI` is within 1.0 and 2.4 × 10⁹** — the centre ± 0.7 × 10⁹, 3.5 % of the ~2 × 10¹⁰ instructions in a window, which bounds what the 101 regenerated handlers could move (asserted, not derived from a source). Outside: the model of the copy is wrong → **back to Gate 3, whatever `ratio` did.**
- **P2 — the time:** the gain `g` lands in the prediction interval widened by the tolerance, **1.2 ≤ g ≤ 5.3 points**. Inside: the time is as predicted. *(The one-point rule of revision 1, "more than 1 point", is its lower edge, 1.2, restated against the prediction.)*
- **P3 — attribution of a gap, in both directions, with the same price list:**
  - *A shortfall* (`g` < 1.2): `f` = 2.2 − `g` (> 1.0 point). **Attributed to layout state iff `M` > 0 (K mispredicts MORE than C, in absolute count) and `b10(M)` ≥ `f`.** If `M` > 0 and `b10(M)` < `f` ≤ `b20(M)` the attribution is **UNDETERMINED, as R0460 left its own, and is treated as not attributed.** If `M` ≤ 0, or `f` > `b20(M)`: not attributed.
  - *A surplus* (`g` > 5.3): `s` = `g` − 4.3. **Flagged as layout-assisted iff −`M` > 0 (K mispredicts LESS than C) and `b10(−M)` ≥ `s`.** Not flagged: the bracket under-estimated the gain; recorded.
  - *Neither gap*: nothing to attribute.
  - Worked sizes: at `ratio` 75, `u` ≈ 1.33 × 10⁸; a shortfall of 1.0 to 2.2 points needs `M` of about 13 to 29 × 10⁶ mispredicts a window at 10 cycles (6.7 to 15 × 10⁶ at 20). R0460's own 6.3 % flip was 42.6 × 10⁶ mispredicts in a 17.8 × 10⁹-cycle run, about 24 × 10⁶ per 10¹⁰ cycles (a window at `ratio` 75) [inferred: scaled].
- **P4 — nothing new to see or hear:** against Part 1: no artefact he does not already report; `pres_inline = 0`; `aw:`, `fifo_empty_drains` no worse.

*The decision table (every cell is determined by the captures):*

| P1 | P2 / P3 | outcome |
|---|---|---|
| fails | — | **back to Gate 3** (the model of the copy is wrong) |
| holds | `g` inside [1.2, 5.3] | the time is as predicted; with V, P4, Part 3 `PASS` and the checks: **the remedy works**; K may freeze; R-PRES-COPY per "Closing" below |
| holds | shortfall, attributed | K is **not returned to Gate 3 for it**; the gap is layout state (R0460); R-LAYOUT-LOTTERY recorded with `g`, `f`, `M`, `u`, `b10`, `b20`; **R-PRES-COPY stays open**; K freezes with the finding |
| holds | shortfall, undetermined or not attributed | **back to Gate 3** with the counters in the record, unless Francesco, shown the numbers, rules otherwise (his call) |
| holds | surplus, flagged | K is not worse for it, but the gain is **layout-assisted**: R-LAYOUT-LOTTERY recorded; **R-PRES-COPY stays open**; K may freeze |
| holds | surplus, not flagged | the bracket was too low; recorded; as "inside" |
| any | Part 3 does not print `PASS over n fields` (n ≥ 3,000) | **back to Gate 3** (a value differs on the board: the layout moved a state) |
| any | P4 fails | back to Gate 3 |

**Closing R-PRES-COPY (C6).** P2 compares K with C, a control inside the release; R-PRES-COPY's question is the cost against the pre-R0528 control. **R-PRES-COPY closes only if** P1, V, P4 and Part 3 hold, the outcome is "as predicted" (or an unflagged surplus), **and Part 4 (R) was run** with `ratio`(K) − `ratio`(R) > 1 point at the steady state **and** not (`brmis`(R) − `brmis`(K) > 0 with `b10` of that difference ≥ that gain) — the same flag, K against R. Otherwise it stays open, with the numbers recorded. The old closing text of rev 2 §9 ("at or above `r0528-bench`'s by more than the spread … not more than one point below `r0528_P1.log`") is replaced by this.

**Not covered:** the board has not run the instrument in the Kickstart stage ([unverified]); the first window after `begin` includes the stage's warm-up (only windows with `t` ≥ 65 are read). Rev 2's Part 4 (`r0532-wb`, the storage path through the new `memcpy`) is covered by R0531's Part B (`gate4_board_sitting_partA.md`, Addendum) and is not repeated.
