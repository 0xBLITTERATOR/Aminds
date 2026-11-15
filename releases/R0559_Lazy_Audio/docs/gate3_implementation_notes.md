# R0559 - Gate 3 implementation notes (the audio countdown deferred; ADR-0041 Amendment A1)

**Model in force: Claude Opus 5.5** (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent, as the Release Document's escalation verdict requires (Gate 3 on Opus, decided once at Gate 0). No fallback observed. **Bounds:** ADR-0041 Amendment A1, draft revision 4, **RATIFIED** by Francesco: *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"* (`docs/adr_0041_a1_draft.md`, `docs/domande_ratifica.md`). **Branch** `r0559-gate0`, worktree `/home/francesco/aminds-build/r0559-wt`; build trees and scratch under `/home/francesco/aminds-build/r0559-g3-*`; TMPDIR `/home/francesco/aminds-build/r0559-g3-tmp`. The unchanged machine for every comparison is `git archive 66f718b9` (the branch's head at Gate 3's start, whose `src/`, `include/`, `reference/`, `tests/`, `tools/` equal `main` `8259b2d8`'s).

**Commits on `r0559-gate0`:** `1563c649` (1) the tests first; `7bb9df81` (2) the code, the amendments where they live, the pins; `d50031f7` (3) the runners; then the evidence and these notes (section 12 lists every later commit). Nothing is tagged, merged or frozen; nothing was run on the board; nothing was written to `/home/francesco/aminds-target-images/`.

**Two record discrepancies.** (i) The ratified draft's status line carried both *"RATIFIED 2026-11-15"* and the pre-ratification sentence *"NOT RATIFIED: nothing here binds until Francesco ratifies it"* (`docs/adr_0041_a1_draft.md:3`). **Fixed at Gate 3 on the coordinator's instruction** (R0561's Gate 2 reviewer found it): the line now reads RATIFIED 2026-11-15 with his words verbatim, *"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*, and records the old text; the binding text (A1.1-A1.5) is untouched. The Release Document's status line (*"Nothing ratified. ... Gate 1 (the specification) follows his ratification"*) has the same staleness and is **left for the coordinator** (the Release Document stands above Gate 3's notes, Manifest §11.1). (ii) the records dated the ratification one day after this host's clock (2026-11-15 throughout Gate 3); the coordinator identified it as the coordinating session's dating error, and the branch's last commit corrects every such date to 2026-11-15 (section 13). The binding text (A1.2-A1.5) is unaffected by either.

**A stray kill on the host, checked (coordinator's heads-up, received during Gate 3).** Another session (R0561's Gate 0) ran `ps | grep aminds_reference.dir | xargs kill` at some point, which could have killed a compile of `aminds_reference` in this worktree's builds. What I checked: every build of mine ended `exit 0` with no compiler error (the unchanged tree `r0559-g3-base`, the candidate's full build `r0559-g3-build`, and each mutant's incremental build in `r0559-g3-mut/build`: no mutant row reads BUILD FAILED); and the three `libaminds_reference.a` (built at 08:49, 09:05 and 09:39 host time from the same, untouched `reference/`) are **byte-identical** (sha256 `94fed6499bf0bfa3...`; their extracted objects hash identically too), so no Reference object was truncated or stale in any run that used one (T2's reference traces, the mutants' T2). No run of mine stopped without a clear cause. The `verify` of section 7 and the images of section 8 are built from clean clones after the heads-up, so they do not depend on these trees at all.

## 1. Order of work, tests first (D8)

1. **The tests, written against the unchanged machine** (commit (1)), in R0559's own `tests/`:
   - `tests/host/test_audio_lazy_diff.c` - **T2**, one source built three ways: against `aminds_machine` (A1: the exact counters through `am_chipset_aud_percnt`, the three D2 invariants asserted), against `aminds_reference` (`R0559_TREE_REFERENCE`), and, for the tests-first run only, against the unchanged machine (`R0559_PRE_A1`: the unchanged header has neither the accessor nor the fields). `run_audio_diff.sh` runs two builds and compares their traces by `cmp`.
   - `tests/host/test_audio_lazy_copper.c` - **T2's machine-level case** (D7.5): the 68000 STOPped, a Copper MOVE that un-quiets a channel landing in the one-clock step that closes a line, the barrier read inside `on_barrier`; two variants (DMACON, O3; AUD1VOL, O2); its golden `r0559_copper_barriers.golden` (the barrier hash and the eight group hashes) was **recorded by the unchanged machine** (`--record`, the `R0559_PRE_A1` build on 66f718b9's tree).
   - `tests/host/test_audio_lazy_equal.c` - **M15's test** (O5): E1 positive (equal exact state, different payment histories, compares equal; the representations shown to differ), E2 negative (exact counters differing by one, every other byte equal, compares unequal), E3 (identical histories equal at each of 5,000 clocks).
   - `tests/check_audio_lazy_structure.sh` - **D6**, at its four levels, every count a stated number; and `tests/check_hash_coverage.sh` clause **(7)** (D6 (d)6), amended where it lives.
2. **Run against the unchanged tree** (`docs/gate3_evidence/tests_first_*.txt`):

| test | on the unchanged machine |
|---|---|
| T2, family R 400 x 400,000 and family L 16 x 600,000 | **PASS**: the unchanged machine's trace equals the Reference's byte for byte (grand `a8ff504ec29ef578` / `933ee73150874936`); the invariants are not evaluable (no fields) |
| the Copper case | **12 checks PASS** (the A1-only clause (5) is not compiled) |
| M15's test | **7 checks PASS** |
| T1 (the three audio suites, their goldens) | PASS (they are the existing suites) |
| the structural check | **14 FAIL, 19 PASS** - every failure names A1's code (the stored field, `aud_lazy_pay`, the two write sites' order, the new assignments, `am_chipset_state_equal`'s third `memcmp`, the new `sizeof`) |
| `check_hash_coverage.sh` (7) | **1 FAIL** (no accessor loop in `line_barrier`); (1)-(6) PASS |

   **Tests-first failure count: 15** (14 structural clauses and 1 hash clause), **all structural; every behavioural test passes on the unchanged machine**, as D8 requires (*"they test behaviour, not representation"*).
3. **Test-authoring bugs found and fixed, recorded:**
   - the structural check's first run on the unchanged tree: (c)4 stated **9** `aud_state` writers in `aud_arc` (there are **8**), and (a) stated that the T2 file names the stored field **2** times (it names it **4**: invariant 3 once, D3's formula three times). Both corrected before the tests-first record;
   - T2's first version claimed only 586 slots in 800,000 clocks: the initial play and three of four period writes used the seed's period family, so most seeds slowed to periods of thousands of colour clocks. Corrected (the initial play at 124-523, the seed's family one period write in four): **283,645 slot claims in 160 M clocks** (Gate 0's scratch version: 92,224 in 80 M);
   - T2's long-gap family as first written could not meet its own target: a parked beam never reaches the slot window, so the DMA never delivered and no channel entered 010; and a gap measured from the setup was too short once the start-up lines were counted. Corrected: a parking seed parks the beam only once channel 0 is in an output state, the gap is 140,000-210,000 clocks, and inside a parking gap ADKCON never attaches channel 0 (an attach delivery is an AUDx write, which pays and clears the horizon). The other three channels stay quiet during a gap, because a 65,534 horizon needs a single minimum. Re-run on the unchanged tree after the change (the record above is the final harness's);
   - the trace tool first called `am_cia_sync`, a function of R0545's CIA prototype that does not exist on `main`: removed.
4. **The code** (commit (2)), section 2; then the mutants (section 5), the proofs (section 6), `verify` (section 7) and the images (section 8).

## 2. The machine (D1-D5)

`include/aminds/am_chipset.h`: `aud_percnt` renamed **`aud_percnt_stored`** (D2: the rename is the structural guard), its documentation and the two new fields' documented beside it; **`aud_lazy_debt`** and **`aud_lazy_left`** (`uint32_t`) declared **after `clx_merged`, the struct's last member** (D2); the accessor **`uint16_t am_chipset_aud_percnt(const am_chipset_t *, unsigned)`** declared with its precondition `channel < 4` (R3-C14).

`src/machine/am_chipset.c`:
- **`aud_lazy_pay`** (D4): `static`, a forward declaration beside `aud_dat_write_event`'s, defined with the engine; for each channel whose quiet bit is clear, `stored -= debt` (modulo 2^16), then `debt = 0`; `left` untouched.
- **`am_chipset_aud_percnt`** (O7): stored for a quiet channel, `stored - debt` for a non-quiet one; non-mutating.
- **`aud_tick`** (D3), one function: the all-quiet return unchanged; then `if (left != 0 && (unsigned)(hpos - AM_CHIPSET_AUD_SLOT0) > 2u * (4u - 1u)) { left--; debt++; return; }` (the window bound spelled from the constants, C6/R2); then `aud_lazy_pay` (O1); the **existing loop, unchanged** (service, R0481's fast path, `aud_arc`, `aud_requiet`); then the horizon on the state the loop leaves: `min(stored) - 1` over the non-quiet channels, 0 if one is not in 010/011 or has counter 0, 0 if none is non-quiet.
- **O2** (the AUDx case) and **O3** (the DMACON clause): `aud_lazy_pay(chipset); chipset->aud_lazy_left = 0u;` immediately before the existing `aud_quiet` assignment, with a comment naming D7.5's coupling.
- **O6**: `aud_lazy_debt = 0u; aud_lazy_left = 0u;` on their own lines in `am_chipset_reset`, after `aud_quiet = 0x0Fu`; `am_chipset_init` by its `memset`.
- The rename in `aud_arc` (8), `aud_requiet` (1), `aud_dat_write_event` (1), the fast path (2) and reset (4). R0481's comment **annotated in place, not deleted** (A1 Amends (3), A1.4: *"nothing is deferred"* true of R0481 and false of R0559; *"at least 124 colour clocks"* is node0016's advice).
- A file-scope `_Static_assert` that `aud_lazy_left` ends the struct with no padding after it (`offsetof(aud_lazy_left) + 4 == sizeof(am_chipset_t)`): **a Gate 3 addition, deviation 1** (section 10).

`src/machine/am_machine.c`: **O4** - `line_barrier` reads the four exact counters through the accessor in a loop over channels 0-3 into a local `uint16_t aud_percnt_exact[4]`, hashed in the stored array's place (`LH(cs->aud_lencnt); LH(aud_percnt_exact); LH(cs->aud_outbuf);`, the same 8 bytes); **O5** - `am_chipset_state_equal` compares `[0, aud_percnt_stored)`, `[after it, den_rec)`, `[after den_rec, aud_lazy_debt)` by `memcmp` and the four exact counters through the accessor (D6 (a)'s natural form: `aud_percnt_stored` named twice, `aud_lazy_debt` once, `aud_lazy_left` not at all); the HASH-EXCLUSIONS table gains the three fields with their reasons (D6 (d)6).

**Not changed, as the brief requires:** `reference/` (this is not a Reference correction; B12 confirms `reference/` equals its pins); the R0556 `bpl_tick` remedy; no other engine. The CIA is untouched (D11).

**The sizes, measured (D8 T6; ADR-0041 D5's rule):** `am_chipset_t` 560 -> **568** (`clx_merged` at 556, `aud_lazy_debt` at 560, `aud_lazy_left` at 564: no tail padding); **`am_machine_t` OFF 1,486,032 -> 1,486,048 (+16)**: the member that follows the chipset keeps its alignment; **`am_machine_t` with `AM_CORES` (the shipped cores image) 5,060,736 -> 5,060,736, unchanged** (the 8 bytes fall in existing padding). The host compiler's figures; the board compiler's agree (the cores image's `_Static_assert` held in `check_cores_default.sh`'s CD6 build of the shipped image C, and in section 8's two images).

## 3. Amended where they live, and the pins

| what | where | change |
|---|---|---|
| the two audio suites | `tests/machine/test_audio_quiescence.c`, `tests/machine/test_audio_dma.c` | every reader of `aud_percnt` reads `am_chipset_aud_percnt` (the oracle predicate, the golden dump, the countdown checks); a `[R0559 / ...]` note in each; **what they assert and the goldens are unchanged** (T1) |
| the OFF size figure (D8 T6: seven files) | `src/hal/rpi4/main.c` (the `#else` assertion and its history paragraph), `src/hal/rpi4/mmu.h` (annotation), `tests/machine/test_disk_drive.c` (both OFF pins), `tools/check_rpi4_boot_image.sh` (the bound's constant 1486032 -> 1486048, so the non-cores bound is still 8 MiB exactly), `tests/check_cores_default.sh` (CD4), root `CMakeLists.txt` (the frame guard's arithmetic, still under 4,500,000) | 1,486,032 -> **1,486,048**; the cores figure 5,060,736 stays everywhere. `src/hal/rpi4/CMakeLists.txt`, the seventh file D8 T6 lists, states only the cores figure and is **unchanged** (deviation 2) |
| the mutant patterns that name the OFF figure | `releases/R0532_Window_Copy/tests/host/mutate_tier_check.sh`, `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh` (CD4-script, CD6-growth-dropped) | the literal moves with the figure (a pattern that names a vanished literal is a vacuous mutant) |
| ADR-0041 D4, ADR-0029 D1, R0481's paragraph | `docs/adr/0041-audio-quiescence-gate.md`, `docs/adr/0029-audio-dma.md`, `releases/R0481_Audio_Event_Scheduling/R0481_Audio_Countdown_Fast_Path.md` | dated annotations in place (A1's Amends bullet), nothing deleted |
| the research tool | `tools/research/run_guest_hash.c` | folds the exact counters through the accessor (O7); **it does not build on `main` for an older reason** (it names Denise's fields, which left the chipset at R0518; it is not wired into CMake): recorded, not repaired (deviation 3) |
| **B12** | `tests/check_smp_barrier.sh` (`R0549_PINS`) | `src/machine/am_chipset.c` and `include/aminds/am_chipset.h` move to R0559's text, each previous value on its line; `am_machine.c` is R0541's exception, held by CS7 |
| **CS7** | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` | R0559's declared hunks (`tests/host/declared/src__machine__am_chipset.c.patch`, `src__machine__am_machine.c.patch`, `include__aminds__am_chipset.h.patch`), cut against 09558f1d plus every earlier declared hunk by applying the release's own diff to that sequence and taking `git diff --no-index`, applied strictly last; the OFF preprocessing of the patched sequence equals the tree's (checked file by file before the cut) |
| **B11** and the frozen view | `tests/r0542_frozen_view.py` | an **eighth layer**, very first: R0559's declared patches of `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` (`tests/host/declared/src__hal__rpi4__*.patch`, cut against 66f718b9, pinned by sha256, reverse-applied with zero fuzz); B11 failed without it (main.c's OFF assertion is not under an AM_CORES conditional) and B12 failed on mmu.h. R0558's S7 (its layer before R0555's) still holds |
| CMake | root `CMakeLists.txt` | `test_audio_lazy_diff` and `_ref`, `test_audio_lazy_copper`, `test_audio_lazy_equal` built; ctest `r0559_audio_diff` (40 x 200,000 and 4 x 600,000), `r0559_audio_copper`, `r0559_audio_equal`, `r0559_audio_lazy_structure`; `verify` runs the same four (the echo strings screened for apostrophes and parentheses, R0557's lesson) |

**Not re-baselined, deviation 4:** D9 says R0541's `baseline_hashes.txt` and the identity guards (`offbuild_identity.sh`, `check_smp_flip.sh`) are re-baselined by the release. `check_smp_flip.sh` passes unchanged on the candidate (10 rules, 0 failed) and needed nothing. R0541's `offbuild_identity.sh` is registered DISABLED (not in ctest's run, not in `verify`), and its `baseline_hashes.txt` was recorded at R0541's base `d24ccda7` and has not been moved by any release since (R0542-R0558 all changed the images): re-baselining it is a separate act that no gate here depends on, and I did not do it.

## 4. T4 - the structural check's mutants (`tests/host/mutate_structure_r0559.sh`; `docs/gate3_evidence/t4_structure_mutants.txt`)

Each of D6's mutants (a)-(n) is an edit of a scratch copy of `src/`, `include/`, `tools/`, `tests/` and `releases/*/tests/`; the check is run on the copy. **M0 passes; all eighteen are killed**, each at the level D6 assigns it: (a) a reader in a new `src/` function - (a); (a) in a `tests/` file - (a); (b) a second `aud_arc(` call - (b); (c) a second `aud_requiet(` caller - (b); (d) a second `aud_lazy_pay(` site - (b); (e) the pay removed from the AUDx case - (b), two clauses; (f) the pay after the `aud_quiet` assignment in the DMACON clause - (b), and in the AUDx case - (b); (g) a writer of `aud_state` in a new function - (c); (h) a writer of `aud_quiet` - (c); (i) a `memcpy(` of a chipset in `src/` under an unlisted spelling - (d), an `fwrite(` in `tools/` - (d); (j) `->aud_percnt_stored` in `line_barrier` - (a) (and `check_hash_coverage.sh` (7), a separate script); (k) a count's stated number dropped - (b); (l) the stored field mentioned before the pay in `aud_tick` - (a), two clauses; (m) `aud_tick` split - (a); (n) a writer of `aud_per` - (c).

## 5. T3 - the mutants (`tests/host/mutate_r0559.sh`; `docs/gate3_evidence/t3_mutants.txt`)

Each mutant is an edit of a scratch tree (`git archive` of the code commit), built incrementally, and read by **T1** (the three audio suites and their goldens), **T2** (`run_audio_diff.sh` at R 200 x 400,000 and L 16 x 600,000 against the Reference's trace, invariants asserted), **T2m** (the Copper case against the unchanged machine's golden; `D n`/`A n` are its checks), **M15t**, **S** (the structural check) and **H** (the per-line hash: `refexport_new --barriers --barrier-groups`, 1,200 fields, against the unchanged machine's barrier files, `oracle barriers`; the number is the first differing barrier).

| | mutant | killed by |
|---|---|---|
| M0 | control: a comment | **passes every instrument** |
| M1 | the slot window removed | T1 (all three), T2 (both traces; D3 skip rule), T2m (A4, D4), H (305,459 / 131,370 / 124,387) |
| M2 | left = min | T1 (all three), T2 (traces; inv. 2; D3 formula), H |
| M3 | no payment at the DMACON write | **T2** (traces; inv. 1 and 2), **T2m (D2, D4, D5)**, **S** (2 clauses); **the titles' per-line hash passes**, as Gate 0 measured |
| M4 | no payment at an AUDx write | **T2**, **T2m (A2, A4, A5)**, **S**; H passes |
| M5 | writes do not clear left (R0545's first-version bug) | T1, T2, T2m (A5, D5), S, H (305,464 on *Capricorn One*: R0545's own barrier) |
| M6 | the payment leaves the debt | T1, T2, T2m (all), M15t (E1), S, H |
| M7 | the payment charges quiet channels | T1, T2 (inv. 3), T2m (A2, A4, D2, D4), M15t (E1), H |
| M8 | the barrier hashes the stored counter | **S** (1 clause), **H** (305,458 / 131,369 / 124,386) only - a defect of the hash, as D8 says; T2m does not see it because at that barrier the write has just paid (debt 0) |
| **M9** | reset leaves the debt and left | **EQUIVALENT IN EFFECT**: no behavioural instrument sees it (T1, both T2 traces, T2m, M15t and H all pass); it is seen only as **representation**, by T2's invariant (1) as stated (1,684 and 77 violations: a reset must leave (0, 0)) and by S (2 clauses: the reset's assignments). The reason is D8 T3's: after a reset every channel is quiet; the next un-quieting event is an AUDx or DMACON write, which pays to nobody and clears left; and the accessor ignores the debt of a quiet channel |
| M10 | counter 0 in the horizon, **the literal edit in this code** (the `== 0u` exclusion removed) | **T2's assertions** (inv. 2: 112 and 1,603 violations; D3 formula: 112 and 1,566) and **S**; **both traces are identical to the Reference's**. See the note below |
| M10b | counter 0 in the horizon, **Gate 0's semantics** (0 - 1 taken as the horizon) | **T2 (both traces)**, inv. 2, D3 formula |
| M11 | the horizon from the largest counter | T1, T2, H |
| M13 | the AUDx payment after the quiet-bit clear | **T2 (traces)**, **T2m (A2, A4)**, **S**; H passes |
| M14 | the accessor ignores the debt | T1, T2, T2m (A3, D3), M15t (E1), H |
| M15 | `am_chipset_state_equal` drops the counter comparison | **M15t (E2)** alone, as designed (first row BUILD FAILED: a test-authoring bug, section 1) |
| M16 | the window narrowed by one at `$13` | T1 (test_audio_dma), T2, H (330,107 / 148,261 / 124,387) |
| M17 | the accessor charges quiet channels | T1, T2, M15t (E1), H |

**Every mutant is caught; M9 is the one equivalent in effect, with its reason. The note on M10, which I must not hide:** in this code's form the horizon is `p - 1` compared against an initial `UINT32_MAX`, so the literal edit makes a counter-0 channel contribute `0 - 1 = 0xFFFFFFFF`, which never wins the minimum: the channel **drops out** of the minimum instead of entering it at 0. That is **behaviourally exact**: a counter of 0 needs 65,535 decrements to reach 1, and any other channel's horizon is at most 65,534, so its arc is never skipped (and if it is the only non-quiet channel the horizon is 0). The literal M10 therefore violates D2's invariant 2 as stated (an exact counter of 0 is less than `left + 1`) and D3's formula, which T2 asserts and S counts, but no trace shows it. M10b reproduces the defect Gate 0's M10 named (the horizon taken as `0 - 1`) and both traces catch it. **So, measured by behaviour alone, there are two equivalent mutants in this code (M9, and M10 in its literal form), not one**; I report it rather than re-spell the mutant to fit the brief. The ratified design (D3: counter 0 excluded explicitly, `left = 0`) is what the code implements, and the invariant holds on the correct code over 169.6 M colour clocks.

## 6. The proofs (T1, T2, T5) - all on the host

**T1 - the goldens.** `test_audio_quiescence` (119 checks), `test_audio_dma` (294), `test_audio_output` (38) pass on A1 reading the counter through the accessor; `tests/machine/frozen/audio_state_*.golden` (15) and `audio_output_sineramp.golden` are **byte for byte unchanged** (not regenerated; `git diff 66f718b9 -- tests/machine/frozen` is empty).

**T2 - the differential harness, full size** (`docs/gate3_evidence/t2_a1_full.txt`; Q1 a): the A1 machine against the Frozen Reference, **byte-identical traces** on family R (400 seeds x 400,000 colour clocks, grand `a8ff504ec29ef578`) and family L (16 x 600,000, grand `933ee73150874936`) - the **same grands as the unchanged machine's** (section 1). **Invariants (1), (2), (3), the all-quiet clock and both D3 checks: 0 violations.** Coverage: 169.6 M colour clocks; family R 155.4 M with a channel in 010/011, 1.47 M in 001/101, **283,645 slot claims**, 3,878 ticks with a NULL storage view (dedicated seeds), 4,110 chipset resets (3,362 with `debt + left > 0`), 32.7 M register writes, AUDxPER written 0: 35,659, 1: 35,711, 2: 35,750, 3: 36,191, 4-123: 149,006, 124-65535: 4.30 M, AUDxLEN 0/1/2/3+ all present, 117,663 AUDxDAT writes with the channel's DMA off (direct mode), 382,098 DMA clears mid-output, **all 256 ADKCON attach combinations** seen with a channel in output; family L: **max left 65,534, max debt 65,534, 19 full 65,534-clock horizons (every seed at least one), 9 debts of 65,534 paid at one evaluated clock** (every parking seed at least one), R3-C5's target met. ctest and `verify` run a reduced size (40 x 200,000 and 4 x 600,000).

**T2's machine-level case** (`test_audio_lazy_copper`): on A1 **16 checks PASS** - the WAIT `$40,$E0` puts the Copper MOVE in the one-clock line-closing step at hpos 0, the 68000 stopped; at the barrier channels 1-3 read their periods (400, 500, 600) and channel 0 reads 712 (one countdown on); **the barrier hash and its eight group hashes equal the unchanged machine's golden** in both variants; a debt of 207 colour clocks was owed before the step and debt = left = 0 after it.

**M15's test** (`test_audio_lazy_equal`): 8 checks PASS on A1 (E1's representations differ: debt 2 against 76).

**T5 - the machine against the unchanged machine and the Reference** (`tests/host/oracle_r0559.sh`; `docs/gate3_evidence/t5_oracle.txt`), the candidate's binaries built from the code commit's tree, the unchanged machine's from 66f718b9, the ROM and the diskettes read in place:

| title (fields) | manifest, rows, raw audio, barriers with groups vs the unchanged machine | `oracle barriers` | F lines vs golden | `oracle frames` / `oracle audio` vs the Reference | cores schedule |
|---|---|---|---|---|---|
| *State of the Art* (12,800) | **byte-identical** (barriers 351,436,832 bytes, `e835dc73...`) | PASS identical at 3,993,600 | 12,800 equal; S and END equal | VERDICT PASS, 0 differing / 14,164,800 samples, 0 differing | seeds 1, 2: barriers, rows and audio byte-equal prefixes; F/S/END equal; ww = mw = 0 |
| *Capricorn One* (12,000) | byte-identical (329,536,712 bytes, `01ac9497...`) | PASS identical at 3,744,735 | 12,000 equal | PASS / 13,282,107 samples, 0 differing | seeds 1, 2 (and 3, 4: below) |
| *Workbench 1.3* (6,000) | byte-identical (164,736,032 bytes, `fda7aa30...`) | PASS identical at 1,872,000 | 6,000 equal | PASS / 6,639,750, 0 differing | seeds 1, 2 |
| *Spooky Town* (18,500) | byte-identical (507,936,032 bytes, `026483e6...`, the same file Gate 0's E2 produced; rows `726217ae...`, audio `e364717b...`) | PASS identical at 5,772,000 | (no golden) | PASS 18,500 fields exact / 20,472,562 samples, 0 differing (the Reference run without a stages file, as `oracle_r0555.sh` does) | seeds 1, 2 (and 3, 4: below) |

**`R0559 T5: PASS (epsilon = 0, byte-identical to the unchanged machine; cores seeds 1 2)`.** The barrier counts equal Gate 0's and R0545's. **The PC pictures and sound are identical to main's; no golden changed** (D9's claim, measured).

**The cores schedule on the final form, more seeds** (D8's bounds paragraph; the brief: several seeds, at least *Spooky Town* and *Capricorn One*): a second pass of the same script on *Spooky Town* and *Capricorn One* with **delay seeds 3 and 4** (each title's serial comparison repeated too): **`R0559 T5: PASS ... spooky capricorn_one; cores seeds 3 4`**. So the cores schedule holds the serial candidate's barriers, rows and audio as byte-equal prefixes, with equal F/S/END lines and ww = mw = 0, at **seeds 1-4 on *Spooky Town* and *Capricorn One*, and seeds 1-2 on *State of the Art* and *Workbench 1.3***; no cores run was INVALID (no watchdog repeat). 110 `[PASS]`, no `[FAIL]` over both passes.

**T5 - the per-cycle bus trace and the end state** (`tests/host/run_bus_trace_r0559.sh`; `docs/gate3_evidence/t5_bus_trace.txt`): the unchanged machine against the candidate, **every digest equal**: the bus trace (`-t`) *Spooky Town* 2,500 fields `d62530d75b8f80c9` (61,449,686 records), *Capricorn One* `fe0986615f6a7055` (83,984,316), *State of the Art* `5943f7bfeb7e4e4a` (68,179,228), *Workbench 1.3* 1,500 fields `fad911cf859186ce` (19,738,998), 0 dropped - the same four digests Gate 0 measured; the end-state digest at the Oracle's length (the exact counters through the accessor) `b47e47fc6b53fac7`, `a5ec5cd47a0c28b4`, `b7d76eed478f92db`, `199a7e95f577bf31` - again Gate 0's figures - and the rows+audio stream digests equal.

**Timings and load:** no timing is measured or claimed by this Gate (the host gain is Gate 0's, section 5 of the findings; the board's is an estimate until the sitting). Every run above is an exactness proof, unaffected by load; the host's load average ran 6-20 during Gate 3 (4 vCPUs, other agents active), and the long runs ran under `nice -n 19` from the coordinator's timing rule on.

## 7. `verify` on a clean clone

`git clone --no-hardlinks` of **`9d66c5b8`** (the last commit that changes a build or `verify` input; the later commits are evidence, notes and the date correction), detached, `git status` clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, TMPDIR outside the clone - R0557's and R0558's invocation. **Result: `VERIFY_EXIT=0`, 33,437 `[PASS]` lines, 47,883 lines, no line beginning `[FAIL]`** (12:07-13:15 UTC, load 2.8-3.4, under the timing lock at normal priority). Recorded in `tests/host/verify_record.txt`. R0559's lines in it: the OFF size pin 1,486,048, B11/B12, CS7 with R0559's hunks, T2 (both families PASS, invariants hold), the Copper case (16 checks), M15's test, the structural check PASS, `check_hash_coverage.sh` (7), R0543's runner (76 of 76).

**Four earlier attempts, none hidden** (`verify_record.txt`): (1) on `e106a949`, stopped by me (R0543's runner, a `verify` step, would fail: fixed in `9d66c5b8`); (2) under `nice -n 19` at load 6-12, R0536's thread-timing unit tests T10/T11 failed (T10 fails the same way on the unchanged tree); (3) at load 9-11, R0541's `mutate_cores.sh` selftest hung on T-STALL (180 s) on the unmutated scratch tree; (4) at load about 4, `test_bf_e2e`'s `run_r_reset` on the cores schedule, *"BF: 28 lines equal, 1 not compared"* - R0558's recorded flake. To settle whether (4) is mine I ran that test **interleaved, unchanged tree against candidate, three times each, under the timing lock** (`docs/gate3_evidence/bf_e2e_ab.txt`): **the unchanged tree failed once in three with the same signature; the candidate passed three of three.** All four are host-scheduling flakes of threaded cores tests under the load other agents put on the host; no source changed between attempts 2 and 5.

## 8. The board images (`tests/target/build_r0559_images.sh`; `tests/target/r0559_images.txt`, `build_r0559_images.out`)

From a clean clone of the verified commit **`9d66c5b8`**, built with `aarch64-none-elf-gcc` (Arm GNU Toolchain 15.2.Rel1, 15.2.1 20251203) through the absolute `CMAKE_TOOLCHAIN_FILE`, into `/home/francesco/aminds-build/r0559-g4-images/` (nothing in `/home/francesco/aminds-target-images/`):

| arm | kernel | disk | kernel8.img bytes | kernel8.img sha256 | ELF sha256 | checks |
|---|---|---|---:|---|---|---|
| **F** (shipped configuration: cores on, flip on core 2, the cut) | `build-r0559-f-spooky/kernel8.img`, name `r0559-bench-f` | `spooky_town_fixed.adf` | 941,812 | `d83e24d92f3f83cc867ef0fe63f045ab1fffc2e0790a2e2db60d9c3716923e97` | `5342b459621e79edf70d1f0b23f279d24e4475fea85b67dfe1b4a227b3594a5e` | configure tokens, name, disk; `check_rpi4_boot_image.sh` 41 PASS; .bss 10,064,136 (g_machine 5,060,736) |
| **S1** (R0558's K all-P + probe: `AMINDS_SMP_CORES`, `_CORES_K`, `_K_ALLP`, `_K_PROBE`, VSYNC probe/align off) | `build-r0559-s1-spooky/kernel8.img`, name `r0559-bench-s1` | `spooky_town_fixed.adf` | 949,308 | `7ee9da3e16ac8dedc3ddf0d0d799cdeceef23ba55afd009756213c844c594cc0` | `182078a78ce6983a47aa3dc89b30647f7033d7bc89cddf7f0f612431ab714e44` | tokens `cores-k=on cores-k-allp=on cores-k-probe=on`; 41 PASS; .bss 10,138,240 |

`refexport_new --version` from the same clone reads `9d66c5b8...`, the images' identity. **No H image and no board Oracle row** (his *"Oracolo no"*). The board's compiler held both `_Static_assert`s on `am_machine_t` (the cores figure 5,060,736 in both images). **Bare-Metal Target Validation is Francesco's**: the sitting (F by rule L, then S1) is Gate 4's sheet, which leads with the table kernel / log name / outcome to verify.

## 9. ctest (the whole suite, a diagnostic before `verify`)

A full `ctest -j3` on the candidate's build tree (`r0559-g3-build`, 330 tests), run as a diagnostic before `verify`, under host load 9-20 (other agents active). It was **killed at test 243 by something outside this session** (deviation 10); the rest (244-330) and the tests in flight were run afterwards (`-j2`, `nice -n 19`). Results:
- **Every R0559 entry passes**: `r0559_audio_diff`, `r0559_audio_copper`, `r0559_audio_equal`, `r0559_audio_lazy_structure`; and every frozen suite that touches the change (`audio_dma`, `audio_quiescence`, `audio_output`, `disk_drive`'s size pins, `smp_barrier_check` (B11, B12), `smp_release_check`, `flip_check`, `cores_off_preprocessed_identity` (CS7), `cores_default_check` (CD4, and CD6 built the shipped image with the board compiler: .bss 10,064,160, g_machine 5,060,736), `hash_coverage`).
- **One real failure, mine, fixed:** `r0543_default_flip_mutants` - R0543's runner copies the frozen view's declared directories into its scratch tree and lacked R0559's (section 3). Fixed in `9d66c5b8`: **76 mutants, 76 killed** (`docs/gate3_evidence/r0543_runner_after_fix.txt`).
- **Host-timing failures, not this release's, each re-run:** `smp_barrier_unit` (T10; R0536's thread-timing unit test) fails **identically on the unchanged tree** (`r0559-g3-base-src`: T10 FAIL, the same message), as R0557's notes recorded it; `cores_teardown` passed on re-run; `cores_wake_lat` (a latency measurement) passed on re-run **under the timing lock at load 7.9**; `cores_mutants` passed on re-run (1,248 s); `r0542_a1_den_worker_asm_w32` (in flight at the kill) passed on re-run (2,248 s); **`r0542_bf_e2e` failed on all three runs** (load 7-15, the last two under `nice -n 19`) with the signature R0558's verify record names as a cores-schedule timing flake: *"BF: 28 lines equal, 1 not compared"* on `run_r_reset`, cores schedule (and in the third run the same "1 not compared" on two title runs, cores schedule); every serial-schedule run of it passes. It compares board-frame lines, not audio state; its outcome in `verify` is section 7's.

## 10. Deviations, each recorded

1. **A file-scope `_Static_assert` in `am_chipset.c`** that `aud_lazy_debt`/`aud_lazy_left` are the struct's last bytes with no padding after them. Not in the draft. Reason: O5's three ranges end at `aud_lazy_debt`, so a member (or padding) added after `aud_lazy_left` would fall outside `am_chipset_state_equal` unseen; the assertion makes that a build failure. It names `aud_lazy_left` once at file scope in `am_chipset.c` (no D6 count is affected; the structural check lists its `sizeof` in (d)).
2. **`src/hal/rpi4/CMakeLists.txt`**, the seventh file of D8 T6's list, is not edited: it states only the cores figure, which did not move.
3. **`tools/research/run_guest_hash.c`** moved to the accessor as D9 says, but it does not build on `main` for a reason older than R0559 (it names Denise's fields, which left the chipset at R0518; it is not in CMake). Not repaired: Smallest Correct Change.
4. **R0541's `baseline_hashes.txt` not re-baselined** (D9 names it): section 3.
5. **T2's per-colour-clock record is folded into a hash chain** (written every 256 clocks and at each seed's end) rather than written whole: D8 T2 says "each writing a per-colour-clock record ... compared by `cmp`". 169.6 M records of about 100 bytes would be 17 GB per build. Equality of the chains is equality of every record up to a 64-bit FNV collision; a difference is localised to 256 clocks by the first differing line.
6. **D6 (d) in `tests/`**: the list holds every `memcmp(`/`memcpy(`/`fwrite(` whose operand is a whole or prefix chipset or machine object (15 rows, by an operand pattern named in the script as a blind spot), not every `memcmp` of every test (there are thousands, of CPU registers and buffers); `memset(` zeroings in `tests/` are not listed (they read nothing). In `src/` and `tools/` the list is unfiltered, as D6 requires (53 rows).
7. **The machine-level Copper case compares the barrier against the unchanged machine's recorded golden**, not against the Reference: the Reference has no line barrier. Its own checks (2), (3) are independent of the golden.
8. **M10's literal edit is behaviourally equivalent in this code's form** (section 5): measured by behaviour, two mutants are equivalent (M9 and literal M10), where the brief allowed only M9. Both are caught by T2's invariant assertions and by the structural check; M10b, Gate 0's semantics, is caught by the traces.
9. **Three older test scripts amended where they live** because the frozen view gained a layer or the OFF figure moved: R0532's and R0543's mutant patterns (the figure), R0543's and R0536's runners (R0559's declared directory copied). R0536's `mutate_smp_bar.sh` and R0535's/R0539's runners are not in ctest or `verify` and were **not run**; R0535's and R0539's copy lists were not amended (they lack R0555's and R0558's directories too).
10. **Interrupted runs, recorded.** The first ctest run and the first mutant run were killed at about 10:24 host time by something outside this session (both background tasks report `[killed]`; neither my commands nor a timeout); R0543's runner was killed once more mid-run (its log ends at 48 of 76 mutants with no summary). I resumed the mutants from M10b on a scratch tree restored to the code commit's two files, ran the remaining ctest entries (244-330 and the four in flight), and re-ran R0543's runner to completion (76 of 76). A first `verify` (on `e106a949`) was **stopped by me** when ctest showed that R0543's runner, a `verify` step, would fail; `verify` was restarted on `9d66c5b8`.
11. **A transient push failure** (`remote rejected ... (failed)`) on the first push; the retry succeeded with nothing changed.

## 11. Not done here, by the authority boundary or the brief

- No Bare-Metal Target Validation; no sitting sheet (Gate 4's); no tag, no merge, no freeze; nothing in `/home/francesco/aminds-target-images/`.
- The live register's new rows **R-LA-OBS** and **R-LA-CLOCK** (A1.4) and the ledger (`SIMD_PATHS_MILESTONE_STATE.md`, R-BUS-LAZY, R-SPEED-SPOOKY) are freeze-time edits: carried, not made.
- The Release Document's stale status line (section 0): the coordinator's.
- No host timing was measured (none is owed by Gate 3).

## 12. Files and commits

**Commits on `r0559-gate0`** (pushed to `origin`): `1563c649` (1) the tests first; `7bb9df81` (2) the code, the in-place amendments, the pins, the CMake wiring; `d50031f7` (3) the runners; `e106a949` (4) the M15 mutant's build fix; **`9d66c5b8` (5) R0543's and R0536's runners copy R0559's declared directory - the verified commit, and the commit the board images are built from**; then (6) the evidence, these notes, the verify record, the image table and the draft's status-line fix; then (7) the coordinator's date correction (*"Dates: 2026-11-15 corrected to 2026-11-15 (the session's dating error)"*), with the pins it forces (section 13). The final head is the report's.

**New:** `tests/check_audio_lazy_structure.sh`; in `releases/R0559_Lazy_Audio/tests/host/`: `test_audio_lazy_diff.c`, `run_audio_diff.sh`, `test_audio_lazy_copper.c`, `r0559_copper_barriers.golden`, `test_audio_lazy_equal.c`, `mutate_r0559.sh`, `mutate_structure_r0559.sh`, `oracle_r0559.sh`, `bus_trace_r0559.c`, `run_bus_trace_r0559.sh`, `verify_record.txt`, `declared/` (five patches: three for CS7, two for the frozen view); in `tests/target/`: `build_r0559_images.sh`, `build_r0559_images.out`, `r0559_images.txt`; `docs/gate3_evidence/` (text only: no ROM, ADF or firmware byte, no ADF-derived pixel). **Amended where they live:** section 3's table.

## 13. The date correction (the coordinator's instruction, the last commit)

Every occurrence of the coordinating session's mistaken date (one day after 2026-11-15) on `r0559-gate0` was replaced with **2026-11-15** by the prescribed `git grep -l ... | xargs sed -i` (40 files: the release's documents and tests, the ADR annotations, comments in `src/machine/am_chipset.c`, `am_machine.c`, `include/aminds/am_chipset.h`, `src/hal/rpi4/mmu.h`, the checks and four of R0559's declared patches). **No code changed: every edited line in a source file is a comment.** Because a pinned file's bytes and a declared patch's text change together, the commit also moves exactly the pins that name them, and nothing else: B12's sha256 for `src/machine/am_chipset.c` and `include/aminds/am_chipset.h` (`tests/check_smp_barrier.sh`), and the frozen view's sha256 for R0559's `mmu.h` patch (`tests/r0542_frozen_view.py`; the `main.c` patch carried no date and its pin is unchanged). CS7's three patches change only in added comment lines, still apply strictly to the base sequence, and the OFF preprocessing is unaffected. **Re-checked on the final head:** `check_smp_barrier.sh` (B11, B12), `off_preprocessed_identity.sh` (CS7), `check_audio_lazy_structure.sh`, `check_hash_coverage.sh`, `check_r0558_structure.sh`, R0543's runner and the R0559 ctest entries: **all pass** (B11, B12 and 19 of 19 rules; CS7; the structural check; the hash check; R0558's S1-S7; `check_cores_default.sh`; R0543's runner 76 of 76; the four R0559 entries and the audio and size suites, 9 of 9, rebuilt). `verify` stands on `9d66c5b8` (section 7); the board images, built from `9d66c5b8`, are unaffected (their bytes are the code's).

## 14. Rework after the 2026-11-15 visit (P1)

**Model in force: Claude Opus 5.5** (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent on the coordinator's brief; no fallback observed. **Why:** at the board visit of 2026-11-15, R0559 made *Spooky Town*'s t = 10 window worse (F: `lead_min_us` -1.3 ms -> -37 ms, 77 late fields; S1: `tmax` 100,817 -> 106,510 cycles) while saving a median of 8,050 cycles a line elsewhere. **His decision, as received:** *"Q1 a; Q2 b; Q3 b"*; his Q1 a, as the session wrote it: *"Prima capisco t=10 sul PC, senza scheda, poi ti chiedo il congelamento. Se la causa è nel codice di R0559, la correzione va dentro R0559 prima di renderla l'immagine di serie, non dopo."* **The cause** is the research on branch `research-t10`, `c15c7539` (`docs/research/t10_spooky/findings.md`, `p1_horizon_break.patch`): in about 79 fields all four channels run at AUDxPER = 1, every counter is 1, the horizon is 0 on every colour clock, nothing is skipped, and R0559's horizon pass walked all four channels after reaching 0 on the first. **The fix is P1**, the smallest correct change: the pass stops when the horizon reaches 0. **P2** (a flag, or the horizon folded into the channel loop) is **not implemented**; it needs its own decision.

### 14.1 Against the ratified text: nothing changes

- **D3** (`adr_0041_a1_draft.md`) states the horizon's **value**: *"left = (...) ? min(counter) - 1 : 0"*, and *"counter 1 gives min - 1 = 0 by the formula"*. It does not state the loop's shape. A horizon of 0 cannot be lowered: a later channel either passes the update's test `stored - 1 < 0`, which is false for any stored value of at least 1 (0 is excluded by the other branch first), or takes the other branch, which sets 0 and exits anyway. The value is the same on every state, and the final `aud_lazy_left = (horizon == UINT32_MAX) ? 0u : horizon` reads 0 in both forms.
- **D6 and the structural check** did not pin the loop's shape. The (a) count of `aud_percnt_stored` in `aud_tick` (5) and the (c)4 assignment counts are unchanged by a `break`. No ratified sentence is contradicted, so I implemented P1. The check gains a **clause (e)**, added in place with a dated note citing this rework and his Q1 a. It is **outside D6's four closure levels and amends none of them** (the header says so). It exists only because no behavioural test can see the exit.
- **No text of ADR-0041, of A1's draft, of the Release Document or of `reference/` is edited.**

### 14.2 Tests first (commit `b7959983`, on `b329a372`'s code)

| test | what it is | on `b329a372`'s code (before P1) |
|---|---|---|
| **T2 family P** (`test_audio_lazy_diff.c`, `run_audio_diff.sh`) | Spooky Town's t = 10 state: four channels by DMA at AUDxPER = 1 on the real beam, storage present. Sparse writes keep every masked channel at period 1 (VOL, LEN, PER rewritten to its own value, DAT, DMACON re-enabling play, INTREQ, INTENA, ADKCON clearing attach); no reset, no attach. Three seeds in four are all-four; the fourth is a random mask with the other channels at 0-5 or 124-523, so the counter-1 channel sits before, between and after channels in other states. Same record and same `cmp` against the Frozen Reference as R and L. Coverage target, every build: in each all-four seed at least 9/10 of the clocks on P1's path; in each mixed seed P1's exit passes over a later channel at least once | **PASS**: 64 x 600,000 (2,643 lines a seed), grand `e363040b60b68e09` = the Reference's; 30,085,887 clocks on P1's path with all four non-quiet; 38,384,690 clocks on which the exit would pass over a later non-quiet channel; invariants 0 violations. R and L unchanged: `a8ff504ec29ef578`, `933ee73150874936` (Gate 3's grands) |
| **structural check (e)** (`tests/check_audio_lazy_structure.sh`) | in `aud_tick` the minimum's update is followed at once (inside its block or right after it) by `if (horizon == 0u) { break; }`; `aud_tick` holds exactly two `break` statements | **2 FAIL** (the two (e) clauses), the other 32 PASS. The research patch's placement (after the block) also passes (e) on a scratch copy |
| **T4 (o)** (`mutate_structure_r0559.sh`) | P1's exit removed | (run after the code, section 14.4) |
| **T3 M18, M19** (`mutate_r0559.sh`) | M18: the exit removed (P1 undone), predicted equivalent in effect, like M9; M19: the exit at a horizon of 1, a wrong floor | (run after the code) |

**The tests-first reading:** the behavioural test passes before P1 and must pass after it with the same trace, because P1 changes no value. The structural clause fails before P1. Evidence: `docs/gate3_evidence/p1_tests_first_t2.txt`, `p1_tests_first_structure.txt`. ctest and `verify` now run T2 at `40 200000 4 600000 16 600000`, so family P is 16 x 600,000 (CMake, both sites).

**Test-authoring bugs found and fixed, recorded:**
1. Clause (e)'s first draft failed on P1's own code. The comment stripper leaves a line marker (`# 6013 "src/machine/am_chipset.c"`) where P1's multi-line comment stood, between `{` and `break;`. The clause now drops line markers from the joined body before matching, in (e) only; the shared `fbody` is untouched. The tests-first reading was re-taken with the final check (the same 2 FAIL / 32 PASS).
2. Mutant (o) and M18/M19 were first keyed on `if (horizon == 0u) {` followed by `break;`, and P1's comment sits between them: the first T4 run stopped with `MUTANT PATTERN ABSENT` (exit 3, the runner's guard against vacuous mutants). Re-keyed on the assignment line plus the `if` line, which is unique in `am_chipset.c` (checked: 1).
3. I first drafted clause (e) to require the exit inside the update's block only. That would have pinned the placement beyond what the exit needs, so I loosened it to admit the research patch's placement too. This was a drafting choice, not a failure.

### 14.3 The change (commit `a7079bb0`)

`src/machine/am_chipset.c`, `aud_tick`, the horizon pass: inside the minimum's update, `if (horizon == 0u) { break; }`, with a comment citing the board finding, his Q1 a and the research. Pins that move with the file's bytes, each previous value on its line: **B12** (`tests/check_smp_barrier.sh`, `src/machine/am_chipset.c` `a5f84b2f...` -> `35bf48e6...`), and **CS7**'s declared hunk (`tests/host/declared/src__machine__am_chipset.c.patch`). I re-cut CS7's hunk the way Gate 3 cut it: 09558f1d plus R0549's, R0556's and R0557's hunks (blob `2754529`, the old hunk's base), then R0559's hunk, then P1's diff, then `git diff --no-index`. The new hunk differs from the old one by P1's lines alone. B11/B12 (19 rules, 0 failed) and CS7 PASS.

**A further zero-risk reduction, described and not applied:** after P1, R0559 adds 17 instructions a clock on the period-1 path (section 14.5). One change would stay inside D3's text: fold counter 1 into the branch that already exits for counter 0 (`stored <= 1u` there). Counter 1 would then exit at its first test, saving at most one instruction a clock (`cbz`, `subs`, `b.eq` become `cmp`, `b.ls`), at the price of re-spelling M10's pattern and clause (e). Not worth a change. Everything larger (reusing the loop's knowledge of each channel, or a flag set at the AUDxPER write) is P2.

### 14.4 The proofs, re-run on `a7079bb0` (host; under `nice -n 19`)

The unchanged machine is again `git archive 66f718b9`, built afresh (`/home/francesco/aminds-build/r0559-p1-base-{src,build}`; Gate 3's base trees no longer exist). The candidate is the worktree's build at `a7079bb0` (`/home/francesco/aminds-build/r0559-p1-build`), with the ROM and the diskettes read in place.

| proof | result | evidence |
|---|---|---|
| **T2 at full size** (R 400 x 400,000, L 16 x 600,000, P 64 x 600,000) | **PASS**: every trace byte-identical to the Reference's; grands R `a8ff504ec29ef578`, L `933ee73150874936`, P `e363040b60b68e09`, **the same as before P1** (section 14.2) and, for R and L, as Gate 3's; invariants (1)-(3), the all-quiet clock and both D3 checks: 0 violations in every family | `p1_t2_full.txt` |
| **T1** (`audio_quiescence`, `audio_dma`, `audio_output`, their frozen goldens) and the R0559 ctest entries (`r0559_audio_diff` with family P, `_copper`, `_equal`, `_lazy_structure`), `smp_barrier_check`, `cores_off_preprocessed_identity`, `check_hash_coverage.sh` | PASS (ctest 9 of 9; hash coverage (1)-(7) PASS); `tests/machine/frozen` unchanged | (ctest output) |
| **T5, the Oracle at epsilon = 0** (`oracle_r0559.sh`, four titles, cores seeds 1 2) | **`R0559 T5: PASS`**, 74 PASS, 0 FAIL. Manifest, rows, raw audio and the barrier stream with groups byte-identical to the unchanged machine's: barriers sha256 `e835dc73...` / `01ac9497...` / `fda7aa30...` / `026483e6...` (*State of the Art* / *Capricorn One* / *Workbench 1.3* / *Spooky Town*), Gate 3's figures; `oracle barriers` identical at 3,993,600 / 3,744,735 / 1,872,000 / 5,772,000; `oracle frames` and `oracle audio` against the Reference VERDICT PASS, 0 differing (14,164,800 / 13,282,107 / 6,639,750 / 20,472,562 samples); the cores schedule at seeds 1 and 2 byte-equal prefixes, ww = mw = 0 | `p1_t5_oracle.txt` |
| **T5, the bus trace and the end state** (`run_bus_trace_r0559.sh`) | **PASS**, every digest equal to the unchanged machine's and to Gate 3's: trace `d62530d75b8f80c9` / `fe0986615f6a7055` / `5943f7bfeb7e4e4a` / `fad911cf859186ce` (0 dropped); end state `b47e47fc6b53fac7` / `a5ec5cd47a0c28b4` / `b7d76eed478f92db` / `199a7e95f577bf31` (Spooky / Capricorn / SotA / WB 1.3) | `p1_t5_bus_trace.txt` |
| **T3, the mutants** (`mutate_r0559.sh`, all 20, the horizon mutants first; T2 now includes family P) | **M0 passes; every mutant caught, as predicted**: M2, M10b, M11 by the traces (M2 and M11 in all three families, and P's coverage target fails under M2); literal M10 by T2's invariant (2) and D3 assertions and by S (its traces equal, as Gate 3 recorded); **M18 (P1's exit removed) EQUIVALENT in effect, seen only by S's clause (e)**, as predicted; **M19 (the exit at a horizon of 1) killed** by T2 (traces of R, L and P; inv. 2), S, and H on the three titles; M9 seen only as representation (inv. 1 and S), as before; M1, M3-M8, M13-M17 as in section 5. M2, M10 and M11 now also fail S's clause (e), because they edit the assignment the exit follows | `p1_t3_mutants.txt` |
| **T4, the structural check's mutants** (`mutate_structure_r0559.sh`) | **M0 passes; all 18 killed**, (o) at clause (e). (Section 4 says "all eighteen are killed"; its evidence file `t4_structure_mutants.txt` has **17** killed rows plus M0. That was a miscount in section 4, recorded here and not corrected there. The 18 are now 17 + (o).) | `p1_t4_structure_mutants.txt` |

**So the barrier stream and the bus trace are identical to the previous digests, and the PC output is unchanged.** P1 changes nothing a guest, the Oracle or the per-line hash can observe.

### 14.5 The board's instruction count on the period-1 path (static; `docs/gate3_evidence/p1_instruction_count.txt`)

I built R0559's F image at `b329a372` and at `a7079bb0` with `build_r0559_images.sh` (`/home/francesco/aminds-build/r0559-p1-images/{before-b329a372,after-a7079bb0}`). The `b329a372` F and S1 `kernel8.img` are **byte-identical to Gate 3's `9d66c5b8` images** (`d83e24d9...`, `7ee9da3e...`), so "before" is the binary sat on 2026-11-15. I disassembled `enter_one_cck.part.0` with `aarch64-none-elf-objdump`, located the inlined `aud_tick` by `am_chipset_t`'s offsets (aud_quiet 272, aud_percnt_stored 232-238, aud_state 248-251, debt 560, left 564), and followed the one straight path where every channel is non-quiet, in 010/011, with counter 1. On that path left = debt = 0, every channel's arc runs every clock, and channel 3's arc enters the pass through the inlined `aud_requiet`.

| on the period-1 path, per colour clock | before (`b329a372`) | after (`a7079bb0`) |
|---|---:|---:|
| R0559's preamble (`ldr`/`cbnz` left, `ldr`/`cbz` debt; the window test is not reached at left = 0; the pay at debt 0 is inlined as a load and a branch) | 4 | 4 |
| **the horizon pass**, fully unrolled by the compiler (a quiet test, then four channels' state, zero and minimum tests, then the store of left) | **43** (1 + 42, straight, no branch taken) | **13** (1 + 9 to the `b.eq` taken at channel 0's counter of 1 + `mov`, `str`, `b`) |
| R0559's additions on this path | 47 | **17** |
| per line (227 colour clocks) | 10,669 | 3,859 (**-6,810**) |

The rest of the function: a multiset comparison of the two functions' instructions shows, besides the pass, only register and stack-slot renames, operand swaps, a moved `mov`, branch inversions with block reordering, and four more alignment `nop`s. The two arc blocks this path runs have the same counts before and after. **Not established:** whether a new `nop` or an inverted branch lies on the per-clock path of the other engines inlined in `enter_one_cck` (of the order of one instruction a clock); and **any cycle figure**, which is the board's to read (S1's `tmax` at t = 10). The research's estimate from the S1 columns was about 42 added instructions per evaluated clock. The static 47 is of that size, and it does not confirm the research's field split.

### 14.6 `verify` and the board images

**`verify`** on a clean clone of **`2ad515b8`** (the commit that carried sections 14.1-14.5; the next commit changes only `verify_record.txt`, the image table and this section, all text outside every build and `verify` input). It ran under the timing lock at normal priority, as Gate 3's recorded run did. **`VERIFY_EXIT=0` at the first attempt**: 33,440 `[PASS]` lines (Gate 3's 33,437, plus clause (e)'s two and family P's one), 48,759 lines, no line beginning `[FAIL]`, 17:28-18:28 UTC, load 0.43-1.36. **No flake occurred**, so none of the recorded host-load flakes (R0536 T10/T11, R0541's T-STALL, `test_bf_e2e`'s "1 not compared") had to be handled. Recorded in `tests/host/verify_record.txt`. **Deviation:** the brief asks for everything under `nice -n 19`; `verify` ran at normal priority under the lock, because Gate 3's attempt 2 showed that `nice -n 19` makes R0536's thread-timing tests fail. Everything else in this section ran under `nice -n 19`.

**The board images** (`build_r0559_images.sh 2ad515b8`, into `/home/francesco/aminds-build/r0559-p1-images/final-2ad515b8/`; nothing in `/home/francesco/aminds-target-images/`); every check PASS, and `refexport_new --version` reads `2ad515b8...`:

| arm | kernel8.img bytes | kernel8.img sha256 | ELF sha256 |
|---|---:|---|---|
| **F** `r0559-bench-f`, *Spooky Town* | 941,812 | `bce861ef6d4118b260e5ed1849bfc15aa01056f3805a342c0d3fa191b00b5389` | `6047b251c20d0c86bc62b7072255b813c05683107e40d65bbef77e0db76e08d6` |
| **S1** `r0559-bench-s1`, *Spooky Town* | 949,308 | `6ec3d714c0f0c42f4065e886b49417d79ccb691b4286a1ac31f6cb740c0b0e28` | `04ea7c35ae90b8aee001f2143f2bb361bf1d699116e0f983a12a88ef47a0949a` |

They are byte-identical to the images built from P1's code commit `a7079bb0`, the ones whose disassembly section 14.5 counts. They **replace** section 8's images (F `d83e24d9...`, S1 `7ee9da3e...`, from `9d66c5b8`, which `b329a372` reproduces byte for byte) in `tests/target/r0559_images.txt`. Section 8's table is history. **Bare-Metal Target Validation is Francesco's**: the sitting (F by rule L at t = 10 above all, then S1's `tmax` there) is Gate 4's sheet, and nothing was run on the board.

### 14.7 Commits, and what this rework did not do

`b7959983` (1) the tests first; `a7079bb0` (2) P1 and its pins; `2ad515b8` (3) the evidence and sections 14.1-14.5 (the verified commit, and the images' commit); then (4) this section, the verify record and the image table. Pushed to `origin r0559-gate0`. **Not done:** P2; the further reduction of section 14.3; any edit of ratified text; any tag, merge or freeze; anything in `/home/francesco/aminds-target-images/`; any board run. **Not established:** the cycle effect on the board (the static count is not a cycle count); whether layout changes elsewhere in `enter_one_cck` touch the per-clock path of the other engines; whether t = 120's lateness has the same cause (the research did not look at it either).


## 15. Rework after the F1 research boot (F1)

**Model in force: Claude Opus 5.5** (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent on the coordinator's brief; no fallback observed. **Why:** P1 (section 14) removed R0559's added instructions from *Spooky Town*'s period-1 fields, but the board's t = 10 window stayed late. The second research round, on branch `research-t10b` (`d610df52`; `docs/research/t10_spooky_b/findings.md`, `codegen.txt`), found the cause in the code layout, not in the instructions. With R0559's code, GCC's loop splitting (`-fsplit-loops`, on at `-O3`) splits `aud_tick`'s channel loop at `channel == 3`. The split point is `aud_attach`'s `if (channel >= 3u)`, inlined through `aud_arc -> aud_pbufld1/2`. The result is two copies of the arc path (`aud_arc` 145 -> 288 instructions in `enter_one_cck.part.0`), and at period 1 both copies run every colour clock. **The research boot** of the stack with F1 (`kernel8-t10b-f1-spooky.img`, `872e33ac`; `docs/research/t10_spooky_b/sitting_2026-11-15/reading.md`, as committed at `d610df52`) read:

| image | t = 10 `lead_min_us` | late | `fill_min` |
|---|---:|---:|---:|
| R0557 F | -1,350 | 22 | 1,836 |
| R0559 + P1 + R0562 A F | -33,025 | 76 | 572 |
| **+ F1** (research image) | **-1,810** | 46 | 1,787 |

On that boot rule L held over all 75 windows (0 fail). The worst windows were t = 315 (-2,546 us), t = 165 (-2,534), t = 340 (-2,533), t = 120 (-2,204, 56 late) and t = 10 (-1,810). By the reading declared before the sitting, the hypothesis was confirmed: the split was the cost. **His decision** *"Q1 a"* (*"la correzione va dentro R0559"*) puts the fix inside R0559, as it put P1 there. That research image was the **stack** (`c89a304c`, R0559 + P1 + R0562 A) with F1. R0559's own F1 image (section 15.6) **has not been sat**.

### 15.1 Against the ratified text: nothing changes

- `aud_attach`'s guard is **not R0559's code**: it is not in R0559's diff against `66f718b9` (`git diff 66f718b9 -- src/machine/am_chipset.c` does not touch it); `git blame` puts it at `7ff57e8b` (R0413, the audio DMA, 2026-08-28; ADR-0029).
- No ratified text names its spelling. ADR-0041's own bullet (*"channel x's `aud_attach` delivers to channel x + 1 (never to itself; channel 3 delivers to nothing)"*) and ADR-0029's *"Channel 3 attaches to nothing"* state the **behaviour**. A1's draft (`adr_0041_a1_draft.md`) names `aud_attach` only as a writer reaching the AUDx case (O2). F1 keeps every one of these sentences true.
- **No text of ADR-0041, ADR-0029, A1's draft, the Release Document or `reference/` is edited.**

### 15.2 Tests first (commit `3eb725d7`, on `59f0aaa3`'s code)

**The build check's design, and why it was chosen** (`tests/target/check_audio_loop_split.sh`). The brief offered two instruments: GCC's loop-split record (`-fdump-tree-lsplit-details`), or a DWARF count of `aud_arc`'s instructions in the board image. **I chose the compiler's own record, read at the LTO link of the images themselves**, for three reasons:

1. **It reads the cause, not a symptom.** The record states *"loop split"* at the split point's source line. An instruction count needs a threshold (145 against 288: where is the line?), and a threshold is an unexplained constant (No Magic). The DWARF route also needs a `-g` build assumed equal to the image, and a heuristic regex mapping source lines to functions.
2. **It reads the shipped compilation, not a proxy.** With `-flto` the loop passes run at the link, in the ltrans units. A compile of `am_chipset.c` alone (the brief's first wording) is a different compilation: it happened to agree with the image in every variant the research tried, but it could miss a split that only cross-unit inlining creates. GCC writes the record of the ltrans units when the flag is on the **link** (`CMAKE_EXE_LINKER_FLAGS`). The coordinator relayed an independent read-only study that came to the same conclusion and the same allowance: `research-r0561-codegen`, `96b832d4`, `docs/research/r0561_codegen/findings.md`. Its result: on `main` `c0f6f000` the only am_chipset.c split is blt_line_pixel's, R0559 adds the audio one at 5299, and F1 removes it. I did not read that branch myself; I cite it as reported.
3. **It is cheap enough for `verify`.** On this host the four board builds take about 30 s, and it needs only what `check_cores_default.sh` already needs there (the board compiler, the ROM read in place).

The DWARF count is kept as a **one-time confirmation** of the image (section 15.5), not as the gate.

The check's clauses:

| clause | what it holds |
|---|---|
| **LS0** the guard's domain (F1's equivalence, structurally) | **The callers, shown on every run:** `aud_attach` is called twice, from `aud_pbufld1` (`chipset, channel, 0`) and `aud_pbufld2` (`chipset, channel, 1`). `aud_pbufld1` is called from `aud_dat_write_event` once and from `aud_arc` twice; `aud_pbufld2` from `aud_arc` once, each with `channel`. `aud_arc` is called once, from `aud_tick`, whose only assignments to `channel` are its two loop headers `for (channel = 0u; channel < 4u; channel++)`. `aud_dat_write_event` is called once, from `am_chipset_custom_write`'s AUDx case: 24 labels, `AUD0LCH`..`AUD3DAT` = 88..111 in `am_chipset.h`, contiguous, with `channel = (reg - 88) / 6u`, hence 0..3. None of the five functions on the way assigns its `channel` parameter. **And the two predicates agree on 0..31**, the shift's whole defined domain, not only on 0..3 |
| **LS1** the record is the shipped compile's | for F and for S1 (the options `build_r0559_images.sh` types), the image linked with the dump flag is **byte-identical** to the plain image |
| **LS2** the record was read | at least one ltrans record, and the witness split, blt_line_pixel's, is found and placed inside `blt_line_pixel` (a reader that sees nothing would otherwise pass) |
| **LS3** the guard | no performed split in `src/machine/am_chipset.c` lies inside an audio function (`aud_*`, `am_chipset_aud_percnt`). That covers `aud_tick`'s channel loop and its horizon pass, and every function inlined into them, `aud_attach` first |
| **LS4** the closed world | every performed split in `am_chipset.c` is in an allowed function, each with its reason. The list has one entry: **`blt_line_pixel`** (the line mode's `for (i = 0; i < 2; i++)` split at `i == 0`; present on the unchanged machine, R0557's :7084, research `codegen.txt`). A new chipset split fails here until it is classified |

**The selftest** (`--selftest`):
- S0-S7 feed the reader synthetic records: the witness alone; no record; a split at `aud_attach`'s guard, inside `aud_tick`, inside `aud_lazy_pay` (all LS3); in another chipset function (LS4); in another file, and a split found but not performed (both allowed).
- L0a-L0c are LS0's mutants: a caller passing `channel + 1u`; `aud_tick`'s first loop bound widened to `< 5u`; a second `aud_attach` caller.
- **M-F1, the old guard back** (`if (channel >= 3u) {`), runs in a scratch copy of the tree on configuration F; the check must fail at LS3 naming `aud_attach`. Each mutant's pattern must occur exactly once (exit 3 otherwise).

Registered in ctest (`r0559_audio_loop_split`, `r0559_audio_loop_split_selftest`) and in `verify`, after the structural check.

**The tests-first readings** (`f1_tests_first_check.txt`, `f1_tests_first_selftest.txt`):
- On `59f0aaa3`'s code, **LS3 fails in F and S1 at `aud_attach` (am_chipset.c:5299)**, the split the research found. LS0, LS1 (the images `bce861ef...` and `6ec3d714...`, P1's F and S1 byte for byte), LS2 and LS4 pass, and blt_line_pixel's split sits at :7282.
- The selftest's S and L cases pass, and M-F1 exits 3: its pattern is F1's spelling, not yet in the code.

**Test-authoring bugs found and fixed, recorded:**
1. LS0's first draft expected **three** `aud_pbufld1` calls from `aud_arc`. I had taken *"All three aud_pbufld1 call sites"* from the source comment, but those three sites include `aud_dat_write_event`'s. The code has two in `aud_arc` and one there, and LS0 failed on the unchanged code. The expectation now names the real sites, and the header says so.
2. The selftest's S4 locator matched `aud_lazy_pay`'s **prototype** (line 1330) instead of its definition, so the synthetic record fell outside every function. The reader classified that correctly (LS4, unclassified) but not as S4 intended. The locator now requires the definition.
3. Before the first run I also removed a broken leftover `sed` edit in M-F1 (the Python edit is the one that runs) and corrected M-F1's grep, which did not allow for the configuration-tagged rule names (`LS3 F:`). These were found on rereading, not by a failure.

### 15.3 The change (commit `32e6b36c`)

`src/machine/am_chipset.c`, `aud_attach`: `if (channel >= 3u)` becomes **`if (((0x7u >> channel) & 1u) == 0u)`**, the research patch's expression (`f1_attach_guard.patch`). A comment gives the reason: the board finding, his Q1 a, the research, and the check that holds it. The pins that move with the file's bytes, each previous value on its line:
- **B12** (`tests/check_smp_barrier.sh`, `src/machine/am_chipset.c` `35bf48e6...` -> `f6d3fc1b...`).
- **CS7**'s declared hunk (`tests/host/declared/src__machine__am_chipset.c.patch`). I re-cut it the way P1 did: 09558f1d plus R0549's, R0556's and R0557's hunks (blob `2754529`), then R0559's hunk, then F1's diff, then `git diff --no-index --no-prefix`. **I first re-ran the procedure without F1: it reproduced the committed hunk byte for byte.** The new hunk differs from the old one by F1's lines and the later hunks' offsets alone.

Results on the change: B11/B12 (19 rules, 0 failed), CS7, the structural check (34 of 34) and `check_hash_coverage.sh` pass. The loop-split check passes: in F and S1 the only am_chipset.c split is blt_line_pixel's (now at :7297). Its selftest kills M-F1 (`aud_attach`, line 5314). Evidence: `f1_check_after.txt`, `f1_selftest_after.txt`.

### 15.4 The proofs, re-run on `32e6b36c` (host; under `nice -n 19`)

The unchanged machine is P1's `git archive 66f718b9` tree and build (`/home/francesco/aminds-build/r0559-p1-base-{src,build}`). The candidate is the worktree's build at `32e6b36c` (`/home/francesco/aminds-build/r0559-f1-build`). The ROM and the diskettes are read in place.

| proof | result | evidence |
|---|---|---|
| **T2 at full size** (R 400 x 400,000, L 16 x 600,000, P 64 x 600,000) | **PASS**. Every trace is byte-identical to the Reference's, with grands R `a8ff504ec29ef578`, L `933ee73150874936`, P `e363040b60b68e09`, **the same as P1's and, for R and L, Gate 3's**. Invariants (1)-(3), the all-quiet clock and both D3 checks: 0 violations in every family. Families R and L each drive all 256 ADKCON low bytes with a channel in output (P drives 1 of 256: it clears attach by design), so F1's guard is exercised on the traces | `f1_t2_full.txt` |
| **T5, the Oracle at epsilon = 0** (`oracle_r0559.sh`, four titles, cores seeds 1 2) | **`R0559 T5: PASS`**, **74 PASS, 0 FAIL**, as in P1's run. Manifest, rows, raw audio and the barrier stream with groups are byte-identical to the unchanged machine's: barriers `e835dc73...` / `01ac9497...` / `fda7aa30...` / `026483e6...` (*State of the Art* / *Capricorn One* / *Workbench 1.3* / *Spooky Town*), Gate 3's and P1's figures. `oracle barriers` is identical at 3,993,600 / 3,744,735 / 1,872,000 / 5,772,000. `oracle frames` and `oracle audio` against the Reference read VERDICT PASS, 0 differing. The cores schedule at seeds 1 and 2 gives byte-equal prefixes, ww = mw = 0 | `f1_t5_oracle.txt` |
| **T5, the bus trace and the end state** (`run_bus_trace_r0559.sh`) | **PASS**. Every digest equals the unchanged machine's, Gate 3's and P1's: trace `d62530d75b8f80c9` / `fe0986615f6a7055` / `5943f7bfeb7e4e4a` / `fad911cf859186ce` (0 dropped); end state `b47e47fc6b53fac7` / `a5ec5cd47a0c28b4` / `b7d76eed478f92db` / `199a7e95f577bf31`; streams `7878d3b1da7fc023` / `d3bd7c09fd8f97f5` / `1d0909944215a38a` / `66fa254982b5cfbb` (Spooky / Capricorn / SotA / WB 1.3) | `f1_t5_bus_trace.txt` |
| **T3, the mutants** (`mutate_r0559.sh`, all 20, on `HEAD` = `32e6b36c`) | **M0 passes and every mutant is caught. The 20 rows are identical to P1's** (`p1_t3_mutants.txt`, sorted: every instrument's reading and every first differing barrier the same; only the order differs, because P1 ran the horizon mutants first). M9 and M18 are again seen only by representation and by S, as predicted. F1 adds no T3 mutant: the old guard is behaviourally equivalent by construction (15.2, LS0), so no behavioural instrument could kill it, and its one killer is the loop-split check's M-F1 | `f1_t3_mutants.txt` |
| **T4, the structural check's mutants** (`mutate_structure_r0559.sh`) | **M0 passes; all 18 killed**, (o) at clause (e), as in P1's run | `f1_t4_structure_mutants.txt` |
| **ctest**, the entries that touch the change, in the candidate's build tree | **15 of 15 pass**: `r0559_audio_diff`, `_copper`, `_equal`, `_lazy_structure`, **`r0559_audio_loop_split` (61 s), `r0559_audio_loop_split_selftest` (33 s)**, `audio_dma`, `audio_quiescence`, `audio_output`, `audio_output_filter`, `disk_drive`, `smp_barrier_check` (B11, B12), `cores_off_preprocessed_identity` (CS7), `cores_default_check`, `r0543_default_flip_mutants` (815 s). `tests/machine/frozen` is unchanged | (ctest output) |

**So the barrier stream, the bus trace, the end state and the Oracle are identical to P1's and Gate 3's digests, and the PC output is unchanged.** F1 changes nothing a guest, the Oracle or the per-line hash can observe. What it changes is the board compiler's code layout, which only section 15.5 and the board can see.

### 15.5 The board image: a single arc copy (`tests/target/count_arc_copies.sh`; `docs/gate3_evidence/f1_arc_count.txt`)

`count_arc_copies.sh` builds the F image of a commit again with `-g` (DWARF only), **fails unless that build's `kernel8.img` is byte-identical to the image judged**, and then attributes every instruction to its innermost inlined source line. It is adapted from research-t10b's `build_g.sh`, `linemap.py` and `attrib.py`. It is evidence, run once, not a gate.

| F image | kernel8.img | `-g` build identical | `aud_arc` in `enter_one_cck.part.0` | `enter_one_cck.part.0` bytes | `aud_pbufld1` / `aud_requiet` / `aud_service` |
|---|---|---|---:|---:|---|
| R0557 (research-t10b `codegen.txt`) | `bff44bc3...` | yes (research) | 145 | 10,532 | 7 / 11 / 35 |
| P1, `2ad515b8` (section 14.6) | `bce861ef...` | **yes** | **286** | 12,160 | 14 / 21 / 82 |
| **F1, `32e6b36c`** | **`367872a5...`** | **yes** | **150** | 11,040 | 7 / 8 / 35 |

**The F1 image has one copy of the arc path.** `aud_arc` is attributed 150 instructions, R0557's size (145) plus R0559's few additions, where P1's image has 286, two copies. The inlined helpers the split had doubled fall back too. The research measured 285 for P1 over the stack (`c89a304c`). The 286 here is R0559's own P1 image, a different link, so the two figures need not be equal. `aud_arc` is attributed to one containing symbol only (`enter_one_cck.part.0`) in both images. The figure of 150 is the one research-t10b's F1 image over the stack had. **Not established:** any cycle figure. That is the board's to read (rule L at t = 10, S1's `tmax`), and R0559's own F1 image has not been sat.

### 15.6 `verify` and the board images

**`verify`** ran on a clean clone of **`6fddfe6a`**. That commit carries sections 15.1-15.5, every proof's evidence and the echo fix below. The next commit changes only `verify_record.txt`, the image table and this section, all text outside every build and `verify` input. It ran under the timing lock at normal priority, as Gate 3's and P1's did. **`VERIFY_EXIT=0`**: 33,461 `[PASS]` lines (P1's 33,440 plus the loop-split check's 9 clauses and its selftest's 12 cases), 48,797 lines, no line beginning `[FAIL]`, 22:53-23:54 UTC, load 0.95-1.50. No host-load flake occurred. **Deviation, as P1's:** the brief asks for everything under `nice -n 19`; `verify` ran at normal priority under the lock, because `nice -n 19` makes R0536's T10/T11 thread-timing tests fail (Gate 3's attempt 2). Everything else in this section ran under `nice -n 19`.

**One failed attempt, mine, recorded** (`verify_record.txt`). The first run, on `f286e69b`, ended `VERIFY_EXIT=2`. Every step before the loop-split check had passed (32,787 `[PASS]` lines, none beginning `[FAIL]`); then `/bin/sh` stopped with *"Syntax error: Unterminated quoted string"*. My new `verify` echo line held one apostrophe (*"the board compiler's loop-split record"*). That is exactly the case R0557's lesson names, and Gate 3 had applied the lesson to its own lines (section 3, the CMake row); I did not apply it to mine. ctest does not run the echo, so it had passed there. **Test-authoring bug 4 of this rework**, fixed in `6fddfe6a`: re-worded, and every R0559 echo line screened (none holds an apostrophe or a parenthesis). Three older lines elsewhere in the file hold two apostrophes each, which the shell reads as a balanced quoted span, so they work by accident. I did not touch them (Smallest Correct Change); this note is the record.

**The board images** (`build_r0559_images.sh 6fddfe6a`, into `/home/francesco/aminds-build/r0559-f1-images/`; nothing in `/home/francesco/aminds-target-images/`). Every check passes, and `refexport_new --version` reads `6fddfe6a...`:

| arm | kernel8.img bytes | kernel8.img sha256 | ELF sha256 |
|---|---:|---|---|
| **F** `r0559-bench-f`, *Spooky Town* | 941,812 | `367872a5a71234e33af0d1fda5d408a982efb952fd3fd3496403201b0e675514` | `2d14469bda4309ae0d7ac9021d5d030419ef5bcdc3f3bd0c9348015a2ebbd81d` |
| **S1** `r0559-bench-s1`, *Spooky Town* | 947,260 | `a4b7df4162c30737b8a1166cc94b780c671a7185868f257f64fc7f53b4aa7eeb` | `763e99b41f14e595b9cc5308d9d8fb011fe796537e7779ee716e520b6dd98202` |

- **They are byte-identical to the images built from F1's code commit `32e6b36c`**, the ones the loop-split check reads (LS1 names the same two hashes) and whose F image section 15.5 counts: **one arc copy, `aud_arc` = 150**.
- They **replace** section 14.6's P1 images (F `bce861ef...`, S1 `6ec3d714...`) in `tests/target/r0559_images.txt`. Section 14.6's table is history.
- S1's `.bss` reads 10,140,288 bytes, against P1's 10,138,240 (+2,048), with `g_machine` unchanged at 5,060,736. That is a layout change of the K instrument's image, read by `check_rpi4_boot_image.sh`'s bound (PASS). I have not attributed it further.
- **Bare-Metal Target Validation is Francesco's.** The sitting is Gate 4's sheet: F by rule L, t = 10 above all, where the research image read -1,810 us; then S1's `tmax` there. Nothing was run on the board.

### 15.7 Commits, and what this rework did not do

The commits on `r0559-gate0`:
1. `3eb725d7`: the tests first.
2. `32e6b36c`: F1 and its pins.
3. `f286e69b`: the evidence and sections 15.1-15.5.
4. `6fddfe6a`: the echo fix; the verified commit, and the images' commit.
5. This section, the verify record and the image table.

Pushed to `origin r0559-gate0`.

**Test-authoring bugs of this rework, four, all recorded:** LS0's caller count (15.2, 1); S4's locator (15.2, 2); M-F1's leftover edit and grep, found on rereading (15.2, 3); the `verify` echo apostrophe (15.6).

**Not done:**
- **F1'** (`-fno-split-loops` on the whole board build): it changes the shipped build flags, so it is his to decide; research cross-check only.
- **F2**, a cheaper period-1 path: it needs its own decision.
- **I1**, printing L1I refills.
- P2, and section 14.3's further reduction.
- Any edit of ratified text; any tag, merge or freeze; anything in `/home/francesco/aminds-target-images/`; any board run.

**Not established:**
- the cycle effect of R0559's own F1 image on the board: it has not been sat, and the research boot was the stack's image;
- the hardware mechanism by which the split cost time (the research did not see it in the board's counters);
- whether a future compiler or flag change brings a split back somewhere the check does not look. The check watches `src/machine/am_chipset.c` only, with a closed list there; a split in another unit's per-clock code (in the LTO record of `59f0aaa3`'s F image, read during this rework: `am_bus.c` three "semi-invariant" split records, at lines 1713, 1741 and 1750; `am_denise.c` five, at lines 1261, 1307 and 1330; F1 does not touch either file) is outside its scope, as the brief set it;
- t = 120's lateness (-2,204 us on the research boot, 56 late fields, within rule L).
