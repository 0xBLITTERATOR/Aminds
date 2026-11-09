# R0556 — Gate 3 implementation notes (2026-11-08)

**Model in force: Opus 5.5** (`claude-opus-5-5`), effort **high**, read from the settings in force: the user's `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`; the project's `.claude/settings.json` carries a `permissions` block only (no model pin). Run as the `gate-new-mechanism-implementation` subagent, as his R5 (a) puts Gate 3 on Opus: **no deviation**.

**Bounds:** ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2, RATIFIED 2026-11-08 (*"R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"*); the blind Gate 2 review's conditions as the ratified texts discharge them; `specs/spooky_pictures.md` (written at this Gate, before the implementation). **Branch** `r0556-gate0`, worktree `/home/francesco/aminds-build/r0556-wt`; build trees and scratch under `/home/francesco/aminds-build/r0556-g3-*` only; TMPDIR `/home/francesco/aminds-build/r0556-g3-tmp`.

**Commits:**
- `d6e51d47` (1): the amendments applied to ADR-0036 (A4), ADR-0026 and ADR-0037 (A2), with the in-place annotations (ADR-0039, ADR-0053 included).
- `5ba5a33e` (2): the specification, before any test or code.
- `12d14c8b` (3): the test, the machine, the Reference by base plus patch, the tests amended where they live, the guards and pins, the mutant runner, the counters instrument, the Oracle script.
- `87b8e184` (4): the counters instrument fixed; mutant and Oracle evidence.
- `5f3ff291` (5): R0445's `test_denise_hoists` D2(a) chain re-derived where it lives (section 8). **`verify` passed on it (exit 0).**
- The documents commit after them (these notes, the verify and counters evidence, the Release Document).

## 1. Order of work, tests first

1. **ADR texts** (`d6e51d47`). A4 appended to `docs/adr/0036-blitter.md`, headings one level down, with in-place annotations at the Status, D4 step 6, A1's D4 step 6, A1's C-BL21 residue and A1.3's alternative (A4.4 item 5). **The one A2 text is appended whole to both ADR-0026 and ADR-0037** (it was ratified as one text; each copy names its own part, "D-A2 item 1 and CC-14" / "items 2-5 and C-DN3", A2's own allocation), with the annotations A2.4 item 3 lists: ADR-0026 Status (CC-14's mid-line clause), `:190`, item 5, `:436`; ADR-0037 Status, D3 step 3, D4 step 3, the C-DN3 row; ADR-0053 `:134`, `:188`, `:390`; ADR-0039's C-CX6 row. The register rows (A4.3, A2.3) are the freeze's.
2. **The specification** (`5ba5a33e`): the rules as code reads them, every test with its input, expected value and the mutant it kills; section 1.1 records, before any measurement, why two of A4.4's mutants cannot be killed by the probes A4.4 names (section 5 below).
3. **The test, run on the unchanged trees first.** `tests/host/test_spooky_pictures.c`, one source built twice: **42 checks, 17 failures in each tree, the same 17** (`gate3_evidence/tests_first_machine.txt`, `tests_first_reference.txt`): every starred family-B probe but T-TIMING; T-A7-SLOTS (three checks) and the three edges; T-HAM7, T-EHB7, T-DPF7, T-COLL7. The checks that pass on the old trees pass by construction there (T-TIMING; T-A7-KEEP and T-A7-HIRES, where "nothing fetched" already holds; T-HIRES7; planes 5 and 6 not moving).
4. **The machine, then the Reference** (sections 2, 3). After both: **42 checks, 0 failures, in both trees.**
5. The tests amended where they live, the guards and pins (section 4), the mutants (section 5), README step 6 and the Oracle (section 6), the counters (section 7), `verify` (section 8).

## 2. The machine

**`src/machine/am_chipset.c`:**
- **`blt_line_pixel`'s last statement is `chipset->blt_pt[3] = chipset->blt_pt[2];`** with a comment stating D4-A4, its base and its open residue. It is placed after the write (or its suppression), after C's advance, the SIGN recomputation and the texture rotation: "at the end of every pixel step" (A4.2).
- **The three D moves are kept as dead stores** (R3 a), each marked `/* dead store: D4-A4 */`, and the two step comments (horizontal and vertical) are annotated in place, not rewritten.
- **`bpl_tick`:** `if (bpu == 7u && !hires) { bpu = 4u; }` after the declarations, so the gate, the plane test and the modulo boundary all read 4 (A2.2 item 1, the prototype's shape). The gate's own `bpu != 7u` stays and still shuts hires 7. The five-step gate comment (step 2) is annotated.
- **`am_ep_bpl_class`** (the research profile classifier, `AM_ENGINE_PROFILE` only): its gate reads `(bpu != 7u || !hires)`, the engine's expression.

**`src/machine/am_denise.c`:**
- `den_cpath`: EHB when `!homod && (bpu == 6u || (bpu == 7u && !hires))`, with the AHRM's wording and the hypothesis it rests on in the comment. HAM's `bpu >= 5u` already admits 7 (unchanged).
- `den_shift_cck`'s mask: `shown = (bpu == 7u) ? (hires ? 0u : 6u) : bpu`.
- The two self-test copies (`den_colour_reference`'s EHB, `den_shift_reference`'s mask) carry the same rule (A2.4 item 2).

**Decisions Gate 3 took inside the ratified text:**
- **The modulo at the window's end after a mid-line BPU change** is decided by the boundary clock's BPU, as it already was for every BPU change (a 6 → 4 change also leaves planes 5 and 6 without modulo). The ratified edges (A2.2, "stops planes 5 and 6 at the next slot") say nothing more; the remap gives this reading and the tests pin the slot moves, with modulos 0 in the edge cases.
- **Collision needs no code:** C-CX6's "planes above BPU" reads the masked code, so `shown = 6` puts planes 5 and 6 inside it (A2.2 item 5). T-COLL7 pins it.

## 3. The Reference (base plus patch, ADR-0023 A1; R4 a)

- **`reference/corrections/R0556_spooky_pictures.patch`**, sha256 **`7f06f2bcbb67183424bf877afab53fd5aa4b6b2fc264541ff6344e9ba1cbdfa9`**, one file (`src/machine/am_chipset.c`), **12 hunks**: `bpl_tick` (comment, remap), `blt_line_pixel` (two comments, three dead-store marks, the assignment), `den_colour_reference`, `den_cpath`, the `shown` mask, `den_shift_reference`, `am_ep_bpl_class`.
- **How it was made.** The named commit `8aa205e5` extracted (`git archive`) and the four corrections applied in order: equal to `reference/` before the change. The machine's diff was carried to that copy **by content** (each hunk's old block located by text, exactly once; Denise's `den->` read as the Reference's `chipset->`, ADR-0066's rename); the 12 hunks applied. The patch is the `git diff --no-index` of the two copies, paths `a/src/machine/am_chipset.c`.
- **How it applies:**
  - strictly in the sequential application, by `git apply --check` / `git apply` and by GNU `patch -p1 --fuzz=0` (no `.orig`, no `.rej`), the result equal to the edited copy;
  - **not to the named commit alone** (hunks 10 and 11 fail: they change `den_shift_cck`'s `shown` line and `den_shift_reference`'s mask, both inside code R0551 introduced). R0549's and R0551's patches applied alone with an offset; this one cannot, for any correct cut. README step 1 says "a unified diff against the named commit"; R0549 and R0551 read it as "cut against the named commit plus the previous corrections, exact for the sequential application", which `check_reference_frozen.sh` (d) checks and which this patch meets. **Recorded as a deviation from my own specification's sentence "applying also to the named commit alone", not from the README or a ratified text**; T-REFGUARD records the refusal as a fact.
- `reference/src/machine/am_chipset.c` made equal to the result; `reference/MANIFEST.sha256` regenerated (33 files); the README row added (tag **`frozen-reference-r0556` named for Gate 5, not created**, as at R0551's Gate 3). `check_reference_frozen.sh`: "plus 5 correction(s) ... (33 listed files)".
- **Sizes:** no state is added in either tree (A4.7, A2.7), so no `sizeof` moves; R0540's Reference board-image recipe (R-REF-IMG-SIZE) is neither helped nor hurt.

## 4. Amended where they live, and the pins (each annotated "R0556 / ADR-...")

| what | where | change |
|---|---|---|
| the C-BL21 C ≠ D probe | `tests/machine/test_blitter_line_kickstart.c` group 3 | rewritten to assert D4-A4 (pixel 0 at BLTDPT, later pixels at C's address; D's raster holds exactly pixel 0's word, C's raster the rest). `apply_line` places pixel 0 at BLTDPT and later pixels at C's address (for C = D, the 28 Kickstart programs and every other probe, the same placement as before). The header's C-BL21 line annotated. The old assertions are quoted in the comment |
| clause (6) | `tests/check_blitter_structure.sh` | the rationale annotated; **a clause added**: exactly one `chipset->blt_pt[3] = chipset->blt_pt[2]` in `blt_line_pixel`'s comment-stripped body, on a line after every `chipset->blt_pt[2] =` there |
| `expected_plane`, group 8 | `tests/machine/test_bitplane_dma.c` | the oracle: lores BPU 7 claims as BPU 4, hires 7 nothing; group 8: both CHECKs rewritten (80 odd claims; BPL1DAT takes plane 1's twentieth word $1213, the pointer 20 words + modulo on, planes 5 and 6 frozen, BPL5/6DAT keep $7777/$CCCC), plus a hires BPU 7 CHECK (nothing) |
| group 10, BPU = 7 | `tests/machine/test_denise_playfield.c` | lores: the first pixel carries code $3F and EHB's COLOR31 halved ($0765), the next pixel background; hires: background and code 0 across the line |
| the guards' counts | R0531's, R0549's, R0551's `check_reference_correction_*.sh` | "plus 5 correction"; R0549's and R0551's "base + patches" facts apply R0556's patch too |
| **T-REFGUARD (new)** | `tests/host/check_reference_correction_r0556.sh`, in `verify` | R0551's harness extended to the fifth patch: 19 checks PASS (every tamper fails; strict application refused on an altered context line; GNU patch clean; the named commit alone refuses it) |
| **CS7** | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` | R0556's declared hunks (`tests/host/declared/src__machine__am_chipset.c.patch`, `src__machine__am_denise.c.patch`), cut against `09558f1d` plus R0549's, R0551's and R0553's hunks, applied strictly after them. PASS, 14 units, 25 headers, objects equal (`--objects`) |
| **B12** | `tests/check_smp_barrier.sh` | `R0549_PINS`: the machine's `am_chipset.c` `481004e0…` → `296634be…`, the Reference's `am_chipset.c` `fcbe9d9c…` → `33a401ec…`, the manifest `cd1b809b…` → `df5cc79a…`, the README `654594d7…` → `f035648a…` (each previous value on its line), the new patch `7f06f2bc…` added. B12 PASS (56 files) |
| **RB5** | `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` | regenerated by `--identity-only`: `patches=…,f827ead5` → `…,f827ead5,7f06f2bc`, 32 → 33 listed files |
| CMake | `CMakeLists.txt` | `test_spooky_pictures` and `_ref` (ctest and `verify`), T-REFGUARD in `verify` |

## 5. Mutants (`tests/host/mutate_spooky_pictures.sh`; `gate3_evidence/mutants_pass1.txt`, `mutants_final.txt`)

Same edit in both trees by pattern (exit 3 if absent), the test built against each tree's sources with the libraries' flags. **Final run: M0 passes in both trees; all 11 mutants are killed in both trees by every case named; the measured kill sets are identical in the two trees.** For the B mutants `check_blitter_structure.sh` was also run on the variant's machine tree.

| mutant | named (spec) | measured (both trees) | clause (6) |
|---|---|---|---|
| MB1 D not reassigned (A1) | the six probes | T-STEEP, T-SHALLOW, T-SING, T-READBACK, T-ONEPX, T-NOUSEC | fails |
| MB2 D := C before the write | T-STEEP | T-STEEP, T-SHALLOW, T-SING, T-ONEPX | fails |
| MB3 only on vertical steps | T-SHALLOW | T-SHALLOW | passes |
| MB4 only when written | **T-NOUSEC** | T-NOUSEC | passes |
| MB5 omitted at the last pixel | **T-ONEPX** | T-ONEPX | passes |
| MA1 clamp-to-6 | T-A7-SLOTS, T-EDGE-67 | + T-A7-KEEP, T-EDGE-76, T-EDGE-7H | — |
| MA2 planes 5, 6 masked | T-HAM7, T-EHB7, T-DPF7, T-COLL7 | the same | — |
| MA3 hires 7 fetching | T-A7-HIRES, T-EDGE-7H | the same | — |
| MA4 EHB not at BPU 7 | T-EHB7 | the same | — |
| MA5 HAM not at BPU 7 | T-HAM7 | the same | — |
| MA6 7 → 6 not restarting | T-EDGE-76 | + T-A7-KEEP, T-EDGE-67 (the mutant's static latch leaks across machines) | — |

**What the runs found, recorded rather than smoothed:**
- **A4.4's table names the SING probe for "D reassigned only when the pixel was written" and "the read-back probe" for "D := C omitted at the last pixel". With the dead D stores kept (R3 a), neither probe can kill them:** once D has taken C's value after pixel 0, the kept moves step D exactly as C, so later assignments change nothing; pixel 0 is always written when USEC = 1 (BLTSIZE clears ONEDOT), and a line of two or more pixels ends with D = C either way. Specification 1.1 stated this before the runs; the runs confirm it. **T-NOUSEC** (USEC = 0: nothing written, D must still end at C's final value; it also pins A4.2 (a)'s "pixels not written because USEC is clear") and **T-ONEPX** (a one-pixel line, a read-back probe) kill them. A deviation in the test mapping, not in the rule; Gate 4 may confirm the reading.
- **Clause (6) kills MB1 and MB2 only.** MB3-MB5 keep exactly one assignment after the last C store in the text; the probes kill them. The specification claims nothing more.
- **Pass 1: MA6 survived** (`mutants_pass1.txt`): the edge cases took their expectation from the tree's own pure BPU 4 and BPU 6 lines, and MA6 (a static latch) corrupted those lines too, so the edge run equalled a wrong expectation; only an unstarred sanity check failed. **A test-authoring weakness, fixed in the test:** the edges now read Figure 6-11's cells (F-BP12) from the test's own table (`lores_move`), and the pure lines are checked against the same table. MA6 was also redefined to latch within the line (any lores-7 clock until hpos 0) instead of at hpos 0, whose tick the harness's first line never runs. Both trees then kill it.
- **Two other test-authoring bugs, fixed before the tests-first run:** the HAM/EHB/DPF messages printed the first bad pixel before computing it (`snprintf` before the comparison); and the collision read: in the machine tree CLXDAT is merged from Denise only at a step's barrier (ADR-0068 D1), which a bus-only harness never reaches, so T-COLL7 read 0 even for BPU 6. The machine shim takes Denise's accumulated mask through `am_denise_take_merge` after `am_machine_denise_continue`; the Reference's reads CLXDAT after `am_chipset_denise_sync`, as `test_denise_collisions.c` does.

## 6. README step 6 and the Oracle (`tests/host/oracle_r0556.sh`; `gate3_evidence/oracle_r0556.txt`)

`bash oracle_r0556.sh /home/francesco/aminds-build/r0556-g3-build <work>` at `12d14c8b` (`refexport id=12d14c8b…`): `refexport` is the **patched** Reference, `refexport_new` the machine (serial schedule); every field of each title, the ROM and diskettes read in place. **R0556 STEP 6 AND ORACLE: PASS.**

| title | fields | (G) patched Reference's F lines vs `golden/` | END | (O) `oracle frames` | (O) `oracle audio` |
|---|---|---|---|---|---|
| *State of the Art* | 12,800 | **identical** | `a24f1cbf52f4a301` unchanged | VERDICT PASS, 12,800 exact | VERDICT PASS, 14,164,800 samples, 0 differing |
| *Capricorn One* | 12,000 | **identical** | `26f31b66fe4dd40a` unchanged | VERDICT PASS, 12,000 exact | VERDICT PASS, 13,282,107 samples, 0 differing |
| *Workbench 1.3* | 6,000 | **identical** | `e1ce9bfd845c532c` unchanged | VERDICT PASS, 6,000 exact | VERDICT PASS, 6,639,750 samples, 0 differing |
| *Spooky Town* | 18,500 | (no golden) | `52cddd7c14b56f46` | VERDICT PASS, 18,500 exact | VERDICT PASS, 20,472,562 samples, 0 differing |

- **README step 6: no committed golden file changes**, and none is regenerated: the comparison shows no difference (the stop condition did not fire).
- **The workload exercises both rules.** Against the pre-R0556 machine's Spooky Town run (R0553 Gate 3's `base.manifest`, END `9d71030eb4a36c18`), **5,190 fields** differ in frame hash and **2,512** in audio hash, in nine runs of fields: t ≈ 97-114.5 (the first BPU = 7 stretch; the first changed field is 4,856, four after F3's write at 4,852), 120-135 (the cathedral, then on), 138-151 (the crystal), 151-166.5 (the second stretch), 197-214.5 (the third), 243-258 (the runner) and 280-296 (the dancer). Nothing changes elsewhere. Hashes only (`gate3_evidence/oracle_r0556.txt`); no pixel was looked at or committed by this Gate: the pictures are his eye's, at the sitting.
- R0541's cores-schedule Oracle (`oracle_cores.sh`) and R0553's `oracle_spooky_r0553.sh` (serial against cores, barriers, delay seeds) were **not** run at Gate 3: they are Gate 4's, as at R0551 (their outputs need 3-5 GB of scratch, about the free disk). The serial Oracle above is what A4.5 and A2.5 name.

## 7. The counters (`tests/host/counters/`; `gate3_evidence/counters.txt`)

`run_counters.sh 12d14c8b <scratch>`: a scratch archive of `12d14c8b`, `instrument.py` applied to both trees' `am_chipset.c`, `refexport` and `refexport_new` built there, every field of each title. The two trees count the same on every title, and the instrumented F lines equal the golden ones (and, on *Spooky Town*, the uninstrumented machine's): the instrument changes nothing.

| title | LINE blits | of which BLTCPT ≠ BLTDPT at BLTSIZE | BPLCON0 writes | with BPU = 7 (lores / hires) |
|---|---|---|---|---|
| *State of the Art* | 244,020 | **0** | 17,867 | **0 / 0** |
| *Capricorn One* | 0 | **0** | 1,917 | **0 / 0** |
| *Workbench 1.3* | 8 | **0** | 16,436 | **0 / 0** |
| *Spooky Town* | 135,627 | **108,597** | 26 | **3 / 0** |

- **As A4.5 and A2.5 expect:** 0 and 0 on the three acceptance titles, so neither rule can move them (which section 6 shows directly).
- *Spooky Town*: 108,597 divergent LINE blits over the whole run (F1 counted 48,750 in its three scene windows only; the cathedral's scene and the windows' margins were outside them), and **three** lores BPU = 7 writes, so F3's third write, [inferred] from the frames, is now measured.
- **The first attempt stopped at the Reference's compile**: the instrument used `BLT_LINE`, which `am_chipset.c` defines after the write path. An instrument bug, fixed with the literal bit (BLTCON1 bit 0, node001A); the scratch is now removed whatever the outcome.

## 8. `verify` on a clean clone

Each run: `git clone --no-hardlinks` of the branch into `/home/francesco/aminds-build/r0556-g3-verify/vclone`, detached at the commit, `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, TMPDIR outside the clone, the ROM and the diskettes read in place, nothing else running on the host.

1. **`87b8e184`: exit 2** at 00:00, seven minutes in, at R0445's `test_denise_hoists`: **"D2a bplcon0=0x7000: den_cpath 3 != chain 0"**, 1,024 failures - every bplcon0 with BPU = 7, HIRES = 0, HOMOD = 0, DBLPF = 0. The test's own copy of the pre-R0445 precedence chain (`ref_chain`, the D2(a) oracle) still had EHB at BPU = 6 only; D2(b), against `den_colour_reference` (re-derived in the machine at commit 3), passed. **Not a defect of the rule: a fourth copy of the precedence, in a test, missed by my specification's "run to confirm" list** (which named the hoists test's self-test copies but not its own chain). Re-derived where it lives (`5f3ff291`), annotated with the old head. Everything before it passed: 31,533 `[PASS]`, including both trees' `test_spooky_pictures`, the amended blitter, bitplane and playfield suites, `check_reference_frozen` ("plus 5 correction(s)"), the four guards (R0531, R0549, R0551, and R0556's T-REFGUARD), CS7, B12 and the blitter structure check.
2. **Pre-screen of the rest** (not a verify run; `run_rest.sh`): the 193 commands after the one that stopped, run in the same clone with the fix copied in, each whatever the previous gave, so that a second stop would not cost another hour. **All 193 returned 0; 1,573 `[PASS]`, no top-level `[FAIL]`** (the hoists test itself, rebuilt with the fix, passed: D1 2,506,752 colour clocks, D2 on all 65,536 bplcon0 and 50,331,648 colour cases). Log sha256 `b96559f1…`, not committed.
3. **The final run, on `5f3ff291` (the last code commit): `VERIFY_EXIT=0`**, 00:53:03 to 01:50:35 (57 min 32 s), a fresh clone. **33,108 `[PASS]`, 48,153 lines, no top-level `[FAIL]`**; the 54 `[FAIL]` strings are mutant runners' and guards' quoted expected failures. Log sha256 `f55b7598…`, not committed (`gate3_evidence/verify_summary.txt`).
   - R0556's lines: `test_spooky_pictures` 42 checks, 0 failures, in each tree; `check_reference_frozen` "plus 5 correction(s)"; T-REFGUARD and the three earlier guards PASS counting five; the C-BL21 probe as rewritten; clause (6)'s D := C clause; group 8's CC-14 and group 10's C-DN3 as rewritten; `test_denise_hoists` D2 on all 65,536 bplcon0; B12 with R0556's pins; RB4/RB5 with `patches=…,7f06f2bc`; CS7 with R0556's declared hunks.
   - R0541's T-WAKE-LAT on the quiet host: p90 375 ns, below 550 ns; the cores, flip and observation mutant runners passed with the tree's pins.
   - Later commits change documents only.

## 9. Deviations, each recorded

1. **A4.4's mutant table:** MB4 and MB5 are killed by T-NOUSEC and T-ONEPX, not by the SING and multi-pixel read-back probes (section 5). Two probes added to the four A4.4 lists.
2. **The patch does not apply to the named commit alone** (section 3); it applies strictly in the sequential application the guard checks. My specification said otherwise; README and the ratified texts do not require it.
3. **The counters are an edit script, not a `.patch`** (`counters/instrument.py`, applied by pattern to a scratch archive by `run_counters.sh`): one script edits both trees' differing texts; the specification said "r0556_counters.patch".
4. **The machine's collision read in T-COLL7** goes through Denise's merge accessor (section 5), not CLXDAT: the tree's CLXDAT is a barrier product.
5. The A2 text is appended whole to both ADRs rather than split (section 1).
6. **My specification's "run to confirm" list missed `test_denise_hoists`' own precedence chain** (section 8): the first verify stopped there. Re-derived where it lives; the rule did not change.

## 10. Evidence and files

- `docs/gate3_evidence/`: `tests_first_machine.txt`, `tests_first_reference.txt`, `mutants_pass1.txt`, `mutants_final.txt`, `oracle_r0556.txt`, `counters.txt`, `verify_summary.txt` (text only; no ADF-derived pixel or byte).
- Amended in another release's directory (where the assertion lives): `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (D2(a)'s chain), the three guards, CS7's script, R0540's identity output.
- New: `specs/spooky_pictures.md`; `tests/host/test_spooky_pictures.c`, `mutate_spooky_pictures.sh`, `check_reference_correction_r0556.sh`, `oracle_r0556.sh`, `declared/` (two hunks), `counters/instrument.py`, `counters/run_counters.sh`; `reference/corrections/R0556_spooky_pictures.patch`.
- **Not done here, by the authority boundary:** no tag (`frozen-reference-r0556` is Gate 5's), no merge, no board image, nothing in `/home/francesco/aminds-target-images/`, no board step. Bare-Metal Target Validation is Francesco's.

## 11. For Gate 4

- **The board images are built by the session** (the six-kernel sitting of his R6 a). The shipped image changes for every title (A2.5); the machine diff against R0553/R0554's `main` is `src/machine/am_chipset.c` and `src/machine/am_denise.c` (plus `reference/`, tests and documents).
- **The Oracles not run here:** R0541's `oracle_cores.sh` (the cores schedule on the three titles) and R0553's `oracle_spooky_r0553.sh` (serial against cores on *Spooky Town*), against the patched Reference; 3-5 GB of scratch each.
- **His eye and ear on the board** (A2.5): the three BPU = 7 stretches (t ≈ 100-110, 155-165, 200-210) against pictures 4, 5, 6, 9, his ear inside them; the four LINE scenes (t ≈ 121-127, 136-150, 252-264, 283-296) against pictures 1, 2, 7, 8; `ratio`, `throttled` and the core waits inside the stretches (G2 C12); the three acceptance titles' F images and the H board Oracle on *Capricorn One* and *Workbench 1.3*.
- **R0555's *Spooky Town* readings** (K and F) are to be re-taken on the integrated tree (G2 C12): R0556 changes 5,190 of its 18,500 fields.
- **At the freeze:** the tag `frozen-reference-r0556`; the register rows (A4.3's C-BL21, A2.3's CC-14, C-DN3, C-CX6; R-BPU7 closes); `CLAUDE.md` and the state file.
- **Open, recorded:** C-BL21's residue (whether pixel 0 is written) and the A2 hypotheses (OCS = ECS, HAM, DPF, collision, frozen pointers and modulo, mid-line edges) stand as the ratified texts name them; nothing at this Gate bears on them.
