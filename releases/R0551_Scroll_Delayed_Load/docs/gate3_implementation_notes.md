# R0551 - Gate 3 implementation notes (2026-11-02)

**Model in force: Opus 5.5** (`claude-opus-5-5`), effort **high**. Read from the settings in force: the user's `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`; the project's `.claude/settings.json` carries a `permissions` block only (no model pin). Run as the `gate-new-mechanism-implementation` subagent, as his Q5 (a) puts Gate 3 on Opus: **no deviation**.

**Bounds:** ADR-0037 Amendment A1 (revision 3, RATIFIED 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì"), A1.6, and `specs/scroll_delayed_load.md`. **Branch** `r0551-gate0`, worktree `/home/francesco/projects/r0551-wt`; build trees under `/home/francesco/aminds-build/r0551-gate3/` only.

**Commits:**
- `0a012dfe` (1): A1 applied to ADR-0037.
- `3a1b4d33` (2): the tests, the code in both trees, the re-derivations, pins, mutants and recipe.
- `7175eee1` (3): `golden/`.
- `00b7f207` (4): `verify`'s echo line fixed.
- `c1a3da9c` (5): no local alias for `den_dl`, and the text-dependent pins re-cut.
- `a55163eb` (6): a stray indentation left by commit 5, and the pins re-cut again.
- The documents commit after them.

**`verify` passed on `a55163eb`: exit 0** (section 10, which also records the earlier stops); the later commit changes documents only.

## 1. Order of work, tests first

1. **ADR-0037 amended** (`0a012dfe`): the status line; in-place annotations "Amendment A1 (R0551)" at D1 (`den_sr_left`, `den_hist`), D3 steps 0-3, the latency sentence, "Why a history tap", the ADR-0053 and ADR-0042 quotes inside D3, D8 obligation 6, D10 (C-DN1's BPLCON1 clause, C-DN7, C-DN10; **C-DN11 and C-DN12 added**), two Alternatives; the amendment appended as ratified (revision 3), headings one level down, in ADR-0036 A3's form. One-line annotations in ADR-0042, ADR-0053 and ADR-0080 (A1.6's Amends table). A first draft struck through a C-DN1 phrase that the original row never contained; it was corrected before the commit to quote what the row read through D3 and D8 obligation 6.
2. **The new test was written and run on the unchanged trees first** (`releases/R0551_Scroll_Delayed_Load/tests/host/test_scroll_delayed_load.c`; evidence `docs/gate3_evidence/tests_first_machine.txt`, `tests_first_ref.txt`). **66 checks, 25 failures in each tree:**
   - **the 22 R3 rows M10 names, exactly the specification's list, with the pixel values `docs/gate1_evidence/cases_rev.txt` / `cases_rev2.txt` record for today's code** (for example T-DASH `[170,180) [200,232)`, T-STALE-EDGE `[176,232)`);
   - both sweeps: today's code differs from the model on 274 of 400 general cases and 330 of 400 two-writer cases;
   - the state tests: "the pending-load state is present - state not present".
   - The nine rows equal to today's (T-CONST x 4, T-DEC-EARLY, T-HIRES-CONST d3, T-MIDWORD, T-ACROSS-HPOS0 and its variant) and T-EQUIV passed; **the embedded model reproduced all 31 rows of the table.**
3. **The machine**, then **the Reference** by the patch (sections 2-3). After the change: **machine 80 checks, Reference 81 checks** (the one more is `den_hist` unwritten), **0 failures**.
4. **The re-derivations and pins** (sections 4-5), **the mutants** (section 6), **the titles and `golden/`** (sections 7-8), `verify` (section 10), the images (section 11).

**The test.** One source built twice (`test_scroll_delayed_load`, `test_scroll_delayed_load_ref`; ctest and `verify`):
- **R3:** the 31 rows exactly (plane 1; plane 2 for T-ODDEVEN; both lines for T-ACROSS-HPOS0), each also through **the embedded per-period model** (R1-R2 written from the specification, sharing no code with either tree), which must give the table's intervals.
- **T-SWEEP:** the 800 cases of Gate 1, replayed exactly. Python's Mersenne Twister is not re-implemented in C: `gen_sweep_cases.py` runs `fuzz2.py`'s generator unchanged, seed 551, and emits `sweep_cases.inc`, which is committed (`python3 -I gen_sweep_cases.py | cmp - sweep_cases.inc` reproduces it).
- **T-EQUIV:** 192 runs (lores 0-15, hires 0-7, 8 landing phases, two words one word apart) placed at `pixel_period(k, d, hires)`.
- **T-QUIET:** d = 15, clocks 41-49 pending with both serializers dry (M-QUIET); quiet and staying quiet afterwards; `[200,232)` shown; in the Reference `den_hist` unwritten.
- **T-ACROSS-HPOS0 (state):** pending at hpos 1 and 4, loaded by 6.
- **T-RESET-MID:** see deviation 3 below.
- **T-PIN-STATE:** 90,400 clock samples over the 400 two-writer cases (at most 3 entries, `left[P]` at most 16, every age at most 69).

## 2. The machine (`src/machine/am_denise.c`, `include/aminds/am_denise.h`)

- **State (D7-A1, layout (a)).** `am_den_dl_t` (`uint16_t w[3][6]; uint8_t age[3], pend[3], n, left[2], pad[3]`, 48 bytes, `_Static_assert`) replaces `uint64_t den_hist[6]` in place, in both forms of `am_denise_t`. Constants: `AM_DEN_DL_DEPTH 3` (C-DN11, the queue depth, an invention), `AM_DEN_DL_OFFSET 6` (C-DN10 as rewritten), `AM_DEN_DL_STALE 68` (C-DN11, T_max 36 + W 32, an invention), each with its source in the comment.
- **The measured layout** (`docs/gate3_evidence/layout_figures.txt`, gcc 14.2.0):

  | | `sizeof(am_denise_t)` | `sizeof(am_machine_t)` | `den_dl` at | last own field ends at |
  |---|---|---|---|---|
  | OFF | **15,744** | **1,486,032** | 152 | 15,740 |
  | ON | **1,892,992** | **5,060,736** | 152 | 8,076 (116 bytes before cell D at 8,192) |

  Gate 1's figures, unchanged from today. `clx_cpf_lut` 200, `den_sr_left` 7,840, `spr_sr_a` 7,846 and `cur_key` 7,896 are the same as in `a22216d9`'s headers. **No measured size moves, no HAL file is touched.**
- **No local alias:** the state is written `den->den_dl.<member>`, because R0524's observation check (row 7, R2) admits only the receivers `den rec row e out` in `am_denise.c` (section 10).
- **`den_load_words` (R1):** appends `{words, age 0, pending both}`; a fourth landing discards the oldest; `den_pf_quiet = 0` kept, its comment annotated.
- **`den_shift_cck` (R2), the four periods at once.** Every entry is created at a colour clock's first period, so in period q every age is congruent to q mod 4; T is even and W a multiple of 4. **A load of parity P can therefore fall in one period of the clock only, q0 = T mod 4 (0 or 2).** The decision is taken once per parity per clock, on age + q0:
  - with "age + q0 <= 68", the per-period stale removal written as the condition it imposes;
  - the youngest match wins, and the loader and every older entry lose that parity's flag.
  - The serializer runs the old word before q0 and the new word from q0. The no-load path is R0484's arithmetic without the history push and tap (A1.6's cost requirement).
  - Ages advance by 4 and the removals (nothing pending, or age above 68) are done at the clock's end, which is equivalent because nothing reads the queue between two periods of one clock.
  - The header comment carries this argument. The proof is section 4's two equivalence tests plus T-SWEEP.
- **`den_sr_left`: Gate 3's choice is D7-A1's option 1 - kept, written as `max(left[0], left[1])`.** Reasons:
  - (i) no size, offset or field count moves (53; option 2 would make it 52 and, with the byte removed, move later offsets, a question to Francesco);
  - (ii) the quiescence predicate reads it unchanged, "both parities dry" being "the larger count is 0";
  - (iii) the state goldens' `den_sr_left` column keeps a meaning ("bits left in the fuller serializer");
  - (iv) it is the scratch instrument's form (`dl.inc`), so Gate 1's numbers were produced with exactly it;
  - (v) option 3 (dead state) would add a register row for a byte that has a natural value.
  - The cost is one byte kept in step, written at one site (`den_shift_cck`) and in the reset. The Reference's twin likewise.
- **The predicate** (D7-A1): `den_dl.n == 0` replaces the history term.
- **The reset:** `den->den_dl = k_den_dl_reset` (a static zero object, assigned by name: the structure checks require a reset line naming each member).
- **The self-test oracle `den_shift_reference`** (`AM_DENISE_HOISTS_SELFTEST`): re-derived as the specification's per-period model (his Q4 (a)). It removes dead entries wherever they stand.

## 3. The Reference (by base plus patch, ADR-0023 A1)

- **`reference/corrections/R0551_scroll_delayed_load.patch`**, sha256 **`f827ead56927485bcefeefd70441ca4132d8ad75035d78c4420c1c4e5d08debb`** (earlier cuts: `7355f1ff…` at commit 2, `0a2d13f0…` at commit 5 when the alias was removed, section 10; this one at commit 6, a stray indentation corrected), two files (`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`), 12 hunks. It is cut against the named commit plus R0530, R0531 and R0549 (R0549's reading of README step 1), and applies:
  - strictly in the sequential application, by `git apply` and by GNU `patch -p1 --fuzz=0` (no `.orig` left: R0549's lesson);
  - to the named commit alone, with an offset.
- **The code:** the same functions, carried over by ADR-0066's mechanical rename (`den->` to `chipset->`); like the machine, the state is written as `chipset->den_dl.<member>` with no local alias. **`den_hist` is kept**: zeroed by init and reset, written by no step (R-DNHIST-REF). `am_den_dl_t` is declared before the struct and **`den_dl` is the last member of `am_chipset_t`** (the header's own rule).
- **Sizes:** `sizeof(am_chipset_t)` **9,320 -> 9,368**; the Reference's `sizeof(am_machine_t)` **1,333,128 -> 1,333,176**. **See section 9.1: one assertion does pin this.**
- `reference/MANIFEST.sha256` regenerated (32 files), README row added (tag `frozen-reference-r0551` named for Gate 5, **not created**). `tests/check_reference_frozen.sh`: "plus 4 correction(s)".

## 4. Re-derived where they live (each annotated "R0551 / ADR-0037 A1")

| what | old | new |
|---|---|---|
| `test_denise_playfield.c` group 6, C-DN1's BPLCON1 clause | "inverts at 4w" | stable across the write; at the next plane-1 load L (4·w_L + 6, landings at 63 + 8k from D3/F-BP12) two periods of COLOR00, then the chequer one lores pixel later. The old assertion is kept in the comment |
| ... the three state asserts | sr = word and 16 bits at the write; 14 a clock later; a mid-word write replaces at once | queued (n 1, age 0, pending 3, `den_sr_left` 0); age 4; loaded at age 6 (`den_sr[0]` 0x01FE, 15 left); 13 a clock later; the second write queued, the old word shifting; at its load `0x1E1E`, 15 (C-DN7 as annotated) |
| ... group 11 | `den_hist[i] == 0` after reset | every byte of `den_dl` 0 |
| `test_denise_hoists.c` D1 (R0445) | `den_shift_cck` vs the preserved pre-R0445 block | vs the specification's per-period model, on random **reachable** queue states: **2,506,752 colour clocks equal** (bq, `den_sr`, `den_sr_left`, `den_out`, the live entries and both counts). D2 unchanged |
| `test_denise_serializer_step.c` (R0484) | the same oracle, with history families | the four families with the history replaced by pending words: **231,344 clocks equal** |
| `test_denise_quiescence.c` | predicate oracle with `den_hist`; two named cases | oracle "no word pending" (the `den_out` term no longer redundant); the DMA-wake witness is the pending entry; "STILL 0" is read one clock after the CPU write (pending, both dry), where dropping the pending term would gate |
| **10 state goldens** (the specification's ten exactly) | see `docs/gate3_evidence/state_and_trace_goldens_old_new.txt` | regenerated by `--generate`. **Every published line (`L` records) identical in all 24 files, `clxdat` and `den_hold` identical; only columns 4-5 (`den_out`, `den_sr_left`) move.** The other 14 files are byte-identical |
| `test_denise_trace.c` | hashes `den_hist` | hashes `den_dl` in its place: `busy` and `busyreal` move on 2,004 of 2,006 `S` samples (state-hash column only); **every `L` record and END identical; `rulez` byte-identical** |
| `test_cores_teardown.c` (R0541) | sentinels in `den_hist[0]`, `[5]` | the same eight bytes of `den_dl` by `memcpy` (same offset) |
| `test_cores_layout.c` T-LAYOUT (R0541) | the private image marked as one range | **`den_dl` also marked core 1's by name**: without it M-HIST (the state in cell R) **survived** (section 6) |
| `check_denise_structure.sh` (Reference) (5), (16) | `den_sr`/`den_sr_left` by `den_load_words` + `den_shift_cck`; `den_out`, `den_hist` by `den_shift_cck` | `den_sr`, `den_sr_left`, `den_out` by `den_shift_cck`; `den_hist` by nothing; `den_dl` (member by member) by `den_load_words` + `den_shift_cck`; (5) gains `den_dl` |
| `check_denise_process_structure.sh` (16) | as above, machine | the same rule; (5)(9) unchanged: **53 fields**, `den_dl` read by the parser |

## 5. Pins re-cut (each previous value recorded where it lives)

| pin | where | change |
|---|---|---|
| **B12** | `tests/check_smp_barrier.sh` | the R0549 table gains R0551's entries (final values, commit 6). `reference/src/machine/am_chipset.c` `1c691ebc…` -> `fcbe9d9c…`, `reference/MANIFEST.sha256` `bd4ae119…` -> `cd1b809b…`, `reference/README.md` `1691887f…` -> `654594d7…`, **new** `reference/include/aminds/am_chipset.h` `29a22d32…` and the patch `f827ead5…`. `am_denise.c`/`.h` stay R0541's exceptions (CS7). B12 PASS (56 files) |
| **CS7** | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` | base `09558f1d` + R0549's hunk **+ R0551's declared hunks** (`releases/R0551_Scroll_Delayed_Load/tests/host/declared/`, replayed on 09558f1d's text of the two files: the cores layout did not exist there). PASS: 14 units, 25 headers |
| **RB4/RB5** | `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` | regenerated by `--identity-only`: `patches=f2baed22,aa855b40,960cbd5d` -> `…,960cbd5d,f827ead5`, 31 -> 32 listed files |
| R0531's, R0549's guards | their own files | count four corrections; R0549's "base + patches" fact applies the fourth |
| **T-REFGUARD (new)** | `releases/R0551_Scroll_Delayed_Load/tests/host/check_reference_correction_r0551.sh`, in `verify` | R0549's harness extended to the fourth patch and its second file: 19 checks PASS (every tamper fails, strict application refused on an altered context line) |

## 6. Mutants (`tests/host/mutate_scroll_delayed_load.sh`; `docs/gate3_evidence/mutants_pass*.txt`)

Same edit in both trees by pattern (exit 3 if absent), the test built against each tree's sources with the libraries' flags. **M0 passes in both trees; every other mutant is killed in both trees by every case the specification names for it.** The measured kill sets, R3 rows (both trees identical; every mutant but M5, M6, M8, M12, M12b, M14b and M-RESET also fails a sweep):

| mutant | measured on the real code | against the specification |
|---|---|---|
| M1 offset 4 + delay 2 | T-DEC-MISS (high), T-HSW-UP d0, d5, T-HSW-DOWN d0, T-STALE, T-STALE-EDGE; + T-QUIET, T-ACROSS-HPOS0 (state) | **same picture cases** |
| M1b offset 0 + delay 6 | T-INC-WINDOW, T-DEC-EARLY, T-DEC-MISS (high), T-DEC-LAST, T-QUEUE-FOUR, T-LOST, T-REMOVE, T-HSW x 3, T-STALE, T-STALE-EDGE, T-DROP-TWO, T-ACROSS-HPOS0 (inc); + the two state tests | **same picture cases** |
| M2 level compare (per period) | T-DEC-MISS (both), T-DEC-LAST, T-QUEUE-FOUR, T-LOST, T-REMOVE, T-STALE, T-STALE-EDGE, T-DROP-TWO | **same** |
| M2c the same edit in the clock form | the above without T-DROP-TWO | extra, recorded (see below) |
| M3 one pending word | T-CONST d15, T-HIRES-INC, T-OVERFLOW; + T-EQUIV | same |
| M4 even planes read PF1H | T-ODDEVEN | same |
| M5 hires bit 3 not masked | T-HIRES-MASK d8 | same |
| M6 a missed word dropped | T-DEC-LAST, T-STALE-EDGE | same |
| M8 fourth landing dropped | T-OVERFLOW | same |
| M9 lores delay 3 bits | T-CONST d12, d15, T-OVERFLOW, T-STALE, T-STALE-EDGE, T-ACROSS-HPOS0 (and inc); + T-EQUIV, T-QUIET, state | same |
| M10 the old tap (the four files at `a22216d9`) | the 22 rows of the specification exactly; + state not present | same |
| M11 rate 6 periods late (per period) | T-HSW-UP d0, d5, T-HSW-DOWN d0 | same |
| M12 stale 128 | T-STALE | same |
| M12b stale 67 | T-STALE-EDGE | same |
| M13 older entry survives | T-LOST, T-DROP-TWO, T-REMOVE | same + T-REMOVE |
| M14 both parities dropped | T-OVERFLOW | same |
| M14b only the next-older | T-DROP-TWO | same |
| M-QUIET | T-QUIET, and 30 more rows (a pending word is never loaded once the gate closes) | same |
| M-RESET | T-RESET-MID | same |
| M-HIST (machine, cores layout) | T-LAYOUT (2): a 64-byte line holding words of core 0 and core 1 | **killed only after T-LAYOUT's re-derivation** |

**What the mutant runs found, recorded rather than smoothed:**
- **M-HIST survived the unchanged T-LAYOUT** (`[FAIL] M-HIST survives T-LAYOUT (rc 0)`). T-LAYOUT marks the private image as one range up to `cont_n`, so a `den_dl` declared in cell R is unmarked padding and passes rule (2); the four `sizeof` asserts do not move either (48 bytes fit in cell R's 128). **A gap in the cases, closed where it lives:** T-LAYOUT marks `den_dl` core 1's by name. The specification's "killed by T-LAYOUT and the four `sizeof` asserts" was true only after that line.
- **M2 and M11 are defined per period** (a level compare at the first period the age reaches T; a rate six periods late). The shipped step decides once per clock at q0, so the same edit there is a weaker mutant: M2c, the clock-form edit, is not killed by T-DROP-TWO, because there the youngest entry is exactly due at q0 and the picture coincides. They are therefore built as the per-period form of R2 (the hoists test proves the shipped form equal to it) with one expression edited. M2c is kept and recorded.
- **M1/M1b's first form was an artifact:** the output delay was a static outside the quiescence predicate, so a quiet run cut a word's tail and a stale carry leaked between machines. M1b was then "killed" by T-CONST d0 and every other constant case. The delay line was made state (counted by the predicate, cleared by the reset), as the instrument's `den_hist` was. M1 and M1b now kill exactly the specification's picture cases. The first pass is kept: `mutants_pass1_M0-M1b.txt`.
- **Runner bugs, fixed:**
  - M2's first keep-alive `(W | 1u) != 0u` tripped `-Wtautological-compare`.
  - M11's `% W` was rewritten by the edit helpers' `%` placeholder; it is now `& (W - 1u)`, the shipped spelling.
  - M14's conditional store tripped a GCC `-O3` `-Wstringop-overflow` false positive; it is now a separate, bounded loop.
  - Bash 5.2's `patsub_replacement` would have turned `&` in a replacement into the match; the replacements are quoted.
- **The final run** (`docs/gate3_evidence/mutants_final_c1a3da9c.txt`): the whole runner, once, on the final text (`c1a3da9c`, after the alias was removed). **M0 passes in both trees; all 20 mutants are killed** (19 in both trees, M-HIST in the machine). The 38 measured kill sets (19 mutants x 2 trees) equal those of the earlier passes 2-4.

## 7. The three titles and the Oracle (host, `docs/gate3_evidence/titles_three.txt`)

`refexport_new` (machine) and `refexport` (Reference) of `3a1b4d33`, every field, ROM and diskettes read in place:

| title | fields | Reference == machine | F lines vs `golden/` (today) | END |
|---|---|---|---|---|
| *State of the Art* | 12,800 | 12,800 | **0** | `a24f1cbf52f4a301` unchanged |
| *Capricorn One* | 12,000 | 12,000 | **804**, fields **3,673-4,689**, 16 stretches, **frame hash only** (audio, samples, lines, last column equal on all) | `15b04598f6018151` -> **`26f31b66fe4dd40a`** |
| *Workbench 1.3* | 6,000 | 6,000 | **0** | `e1ce9bfd845c532c` unchanged |

**The machine's F/END lines equal Gate 1's scratch instrument on every field of the three titles** (12,801, 12,001 and 6,001 lines). After commit 5 (the alias removed) the three titles were run again in both trees: F/END identical. **This is the host Oracle at epsilon = 0 for Gate 3:** per field, the frame hash and the audio hash of the corrected Reference equal the machine's on every field of the three titles. R0541's cores-schedule Oracle (`oracle_cores.sh`, the cores build against the Reference) is a ctest test, not part of `verify`, and is Gate 4's to run (specification section 9).

## 8. `golden/` (README step 6, regenerate and compare; `7175eee1`)

Only `golden/capricorn_one/manifest.txt` (the 804 F lines, END, the `machine` line `74c58ae4` -> `3a1b4d33`; the eight S anchors identical) and `profile_host.txt` (regenerated alone on an idle host; host time, not compared: 50.13 -> 50.37 host seconds for 240 Amiga seconds) change. `stages.txt`, `golden/state_of_the_art/` and `golden/workbench_13/` are untouched.

**An early cost indication, not Gate 4's measurement.** The machine's whole host run of *Capricorn One*, 12,000 fields, minimum of two runs each, idle host: **60.40 s before, 63.01 s after (+4.3 %)**. Gate 4 measures core 1's per-replay cycles on the heaviest phase against A1.6's estimate of about 30,000 cycles of margin.

## 9. Items for Francesco, and deviations

**9.1 For Francesco: R0540's Reference board images no longer build (A1.2's "pinned by no assertion" is wrong).**
- A1.2 (D7-A1) and the specification say the Reference's `sizeof(am_chipset_t)` "grows by about 48 bytes at the end, pinned by no assertion"; Gate 1 grepped `tests/`, `reference/` and `releases/*/tests`.
- **It is pinned:** R0540's recipe (`releases/R0540_Cores_Allocation/tests/target/build_reference_images.sh`, stage 5) compiles the HAL of `40be259d` (`reference_hal_commit.txt`) around the corrected Reference. That `src/hal/rpi4/main.c:195` asserts `sizeof(am_machine_t) == 1333128u`, and its `mmu.h:22` states the figure. **After R0551 the Reference's `am_machine_t` is 1,333,176, so the R images stop at compile.** **Measured, not inferred:** the recipe run against `c1a3da9c` passes stages 0-4 and stops at stage 5's first R image: `main.c:195:1: error: static assertion failed: "am_machine_t changed size: update the figure in this comment and in mmu.h, both of which state it (R0398/F-3)"` (`docs/gate3_evidence/r0540_reference_images_stage5.txt`).
- **What is not affected:**
  - R0551's sitting (F and H images are the machine; the board Oracle compares with host builds of the Reference, which carry no such assertion);
  - `verify` (RB4/RB5 run stages 0-4 only);
  - the machine.
- **What it affects:** any later sitting that needs a Reference board image (for example a re-reading of R0544's speedup against the corrected Reference).
- The ratified behaviour does not change, so Gate 3 did not stop. But the remedy edits a HAL file of the recipe's extract (a declared patch to that assertion, or a new HAL commit), which is his decision under section 6.3. Gate 3 changed nothing in R0540's recipe. **Proposed register row `R-REF-IMG-SIZE`** (Release Document).
- The alternative of giving the Reference the machine's in-place layout (no growth) contradicts A1's "den_hist kept, unwritten" and the pinned prefix, so it is not available without his word either.

**9.2 Owed: the sitting-reading script.** Specification 8.2 assigns `tests/target/scroll_sitting_reading.py` (with a second reader and `--selftest`) to Gate 3. **It is not written.** The run sheet's "Parte R" is drafted (`tests/target/run_sheet_parte_r.md`, with C17's R4/R5 split). The reading script, its second reader and its mutants are owed before the joint sheet goes to him (Gate 4, or the session's joint-sheet step). The reading rule itself is the ratified 8.2, unchanged.

**9.3 Deviations, each recorded:**
1. **The harness is restated, not `#include`d** (specification section 2 says "reused by `#include`"). `test_denise_playfield.c` reads `m->denise`, which the Reference's `am_machine_t` does not have, so it cannot be compiled against `aminds_reference`. The helper bodies are copied unchanged and the two tree-dependent reads go through a shim (R0549 restated R0496's harness the same way).
2. **T-SWEEP's cases are a generated, committed table** (no RNG port), produced by `fuzz2.py`'s generator, unchanged.
3. **T-RESET-MID uses d = 15.** The specification does not give the delay. With d = 0 the word loads at period 170, before the reset at clock 44 (period 176-179), so "no pixel of that word" would be false and M-RESET unkillable. With d = 15 it is pending at the reset. The machine's reset is `am_machine.c`'s (5b) clause exactly (`am_bus_den_reset_instr` then `am_chipset_reset`); the Reference's is `am_chipset_reset`.
4. **T-EQUIV's "every landing phase"** is read as eight phases (the lores word cadence), with two words one word apart.
5. **M2 and M11 run as the per-period form; M2c recorded** (section 6).
6. **The specification's sentence "the same 800 cases with draft 1's reading (M10) differ on 94"** names the wrong mutant: draft 1's reading is M13 (`sweep_rev.txt`, `mutants_rev.txt`), which is how the mutant table states it. Today's code (M10) differs on 604 of 800 (above).
7. **ADR-0042, ADR-0053 and ADR-0080 annotated** (one line each), beyond the task's ADR-0037 step, because A1.6's Amends table names them.

**9.4 Not done here, by the authority boundary:** no tag (`frozen-reference-r0551` is Gate 5's), no push, no merge, nothing in `/home/francesco/aminds-target-images/`, no board step.

## 10. `verify` on a clean clone

Each run: `git clone --no-hardlinks` of the branch, detached at the commit, `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, TMPDIR under the build area, the ROM and the diskettes read in place, nothing else running on the host. **Three earlier runs did not complete. Two stopped on test-authoring bugs of this Gate, recorded here and not smoothed over; the third was stopped by me when a later commit superseded it:**

1. **`7175eee1`: exit 2**, `/bin/sh: 1: Syntax error: Unterminated quoted string`, at the R0551 test's echo line. "BPLCON1's" left one apostrophe in the generated shell command (lines with two apostrophes, like R0410's, balance by accident). Reworded in commit 4 (`00b7f207`).
2. **`00b7f207`: exit 2**, at `tests/check_component_observation.sh` row (7): `R2: receivers outside [den rec row e out]: dl`. The code reached the state through a local alias. That check is pinned by B12 (`R0541_CCO_PIN`, which R0550 has also moved), so the check was not touched: **the code changed** (commit 5, `c1a3da9c`, both trees, no behaviour change), and the patch and every text-dependent pin were re-cut (sections 3, 5). Everything before row (7) passed (43,850 lines).

3. **`c1a3da9c`:** stopped by me, not failed. It had passed T-WAKE-LAT and CS1-CS10 when commit 6 (whitespace) superseded it.

**The final run, on `a55163eb`: `VERIFY_EXIT=0`**, from 21:25 to 22:22 (57 minutes).
- **32,760 `[PASS]`, 47,678 lines.** The 54 `[FAIL]` strings are mutant runners' and guards' quoted expected failures.
- **R0551's lines:**
  - `test_scroll_delayed_load`: 80 checks, 0 failures (machine); 81, 0 (Reference);
  - `check_reference_frozen`: "plus 4 correction(s)";
  - R0551's T-REFGUARD; R0531's and R0549's guards counting four;
  - B12 with R0551's pins; CS7 with R0551's declared hunks; the re-derived Denise suites (playfield, quiescence, trace, hoists, serializer step).
- **R0541's T-WAKE-LAT** passed on the quiet host: p90 333 ns, below 550 ns. **R0541's, R0542's, R0543's and R0546's mutant runners** passed with the tree's pins.
- **Not in `verify`:** ctest's `disk_io_diff` and `swap_diff` failed in the early, loaded ctest pre-check after about 600 s each (full 400-seed runs). `verify` runs the same two harnesses on seeds 1-100 (and `--slow 1 20`, `--noswap 1 100`), and they passed there. Neither touches Denise or the Reference (R0525's disk code against HEAD's), so they are left to Gate 4's ctest on a quiet host.

## 11. The images (recipe `tests/target/build_r0551_images.sh`)

`bash releases/R0551_Scroll_Delayed_Load/tests/target/build_r0551_images.sh a55163eb /home/francesco/aminds-build/r0551-gate3/images`, a clean clone outside every work tree, fresh named build directories, the ROM read in place. **R0551 IMAGES: ALL CHECKS PASS:**
- the machine diff against R0549's freeze (`827c2318`) is exactly R0551's seven declared files;
- configure witness, name, `disk=` and (H) `board-hash=on id=a55163eb84af` on every image;
- `tools/check_rpi4_boot_image.sh` 41 PASS on each;
- `refexport_new --version` of the comparison build is `a55163eb…`, the images' identity.

Table `tests/target/r0551_images.txt`:

| arm | image name | title | kernel8.img bytes | kernel8.img sha256 |
|---|---|---|---|---|
| F | `r0551-bench-f` | *State of the Art* | 937,220 | `b13080cadb77ac9cb9a9facc0a8d707f1e8d0eb5cc33d6cb010a62f085c39d25` |
| F | `r0551-bench-f` | *Capricorn One* | 937,204 | `5eb7e9d4acac558887b85c1289cf9adb36afb988346d21aab4c6a84bcc44c06d` |
| F | `r0551-bench-f` | *Workbench 1.3* | 937,172 | `ae8497bc6bdebbad35b1569d9e1a04e06d432581b217ce6b279ca048eb08541d` |
| H | `r0551-bench-h` | *Capricorn One* | 946,040 | `652585a9fd2d82fdddd9e01514c376de225c18022a9e3c9b0cae3f5a24b757e9` |
| H | `r0551-bench-h` | *Workbench 1.3* | 946,008 | `60bbff322ea25437384ccbe682d3dd7b14a57f1fda4e077d631e87d68282694e` |

- The comparison tools for the board Oracle (`refexport_new`, `oracle` of `a55163eb`) are in `build-r0551-cmp` beside the kernels.
- **Nothing was placed in `/home/francesco/aminds-target-images/`:** the session places the kernels when it composes the joint sheet with R0550's Part P (his Q7 (a)). The integrated image is **not** built here (section 12).
- The F images are 4,144 bytes larger than R0549's (933,076 for *State of the Art*), from the new step's code.

## 12. What the integration with R0550 must re-cut

The two branches overlap in two files only: `CMakeLists.txt` (separate registration regions) and `tests/check_smp_barrier.sh` (R0550 moved `R0541_CCO_PIN`, about line 991; R0551 the `R0549_PINS` table, about line 1014: separate hunks; no pin of either names the other's files).
- **The image recipes' machine-diff checks are per branch:** `build_r0551_images.sh` requires the diff against `827c2318` to be exactly R0551's seven files, and R0550's recipe checks its own declared HAL files. **The integrated image needs its own recipe (or one of the two with the union of the declared lists) and its own run of the identity and boot-image checks.**
- R0550's own frozen-view and declared-hunk material (`main.c`, `tests/r0542_frozen_view.py`, the mutant runners it edited) is untouched by R0551 and stands as R0550 cut it. B12 on the merged tree must hold both tables: re-run `check_smp_barrier.sh` B12 and R0536's unit runner on the integrated commit.
- **`verify` must be re-run whole on the integrated commit.** The board Oracle of the integrated H images compares with that commit's own `refexport_new` and `oracle`.
