# Gate 2 — Architecture Review, R0446 (Denise deferred + quiet run) — **ATTEMPT 4 (BLIND, CLOSURE-SCOPED)**

**Reviewer:** `gate-architecture-review` subagent, **model Opus (`claude-opus-5[1m]`)**, effort as invoked (Max). Recorded per `CONCURRENT_RELEASE_PROTOCOL.md` r14: this Gate sits **outside** the Machine Timing design phase (closed 2026-08-24, `CLAUDE.md`), so the frontmatter default applies, no `model: fable` override was called for, and **there is no substitution to record**. Settings actually read: `/home/francesco/projects/Aminds/.claude/settings.json` — a `permissions` block, **no model pin**; `~/.claude/settings.json:21` — `"model": "claude-fable-5-1[1m]"`, **no `effortLevel` key**.

**Scope:** closure verification of attempt 3's B1, C1–C9, M1–M9, plus one question (residual ambiguity/unpassability in D5, D3's check delta, D4's sync prescription). I had no part in the drafting or in attempts 1–3, and I did **not** re-litigate what the three prior attempts verified sound (the exactness argument, the two sweeps' criteria, the boundary readings, ADR necessity). **No file modified.** Every closure below was checked against the code/artefact, not read off the drafters' claim.

---

## 1. Verdict

**PASS WITH CONDITIONS** — recommendation for Francesco's approval, not a gate-pass (Manifest §6.3; Roadmap §3).

All nineteen items are **CLOSED**: B1 closed in full and correctly (the statistic is now `wall_ms`-based, defined for an even sample, the unit gloss no longer contradicts the percentage, and both validity checks are carried); C1–C9 and M1–M9 closed, two of them with a wording residue that changes nothing operationally. **No new blocking defect.** Three conditions and five minors below, all pre-boot or Gate-3-brief one-liners; none touches the design, the contract, or any boundary.

The direct answer to the question asked: **nothing in the revised D5, in D3's check delta, or in D4's sync prescription is unpassable as written.** I re-checked the check delta against `check_denise_structure.sh`'s actual idioms (its region variables, its three sed whitelists, check 5's two reset loops, check 1's engine-order grep under the narrowed `den_tick` signature and the new `hpos == 0` branch, check 3's count under `den_load_words`, check 8's `-A4` proximity window) and every prescribed edit is both necessary and sufficient. What remains ambiguous is **not the rule but the capture**: D5's statistic is computed from thirteen unlabelled `[run]` lines, and the project's own target-evidence habit has been discarding exactly those lines (N1, N2).

---

## 2. Closure table

| # | Attempt 3 item | Status | Evidence (file:line) |
|---|---|---|---|
| **B1** | A72 statistic undefined; "≈ 4 units" contradicts ≥ 3.5 %; `wall_ms` unused | **CLOSED** | See §2.1 below — all six sub-checks verified. |
| **C1** | Check 12's sed whitelist must gain `den_quiet_run` | **CLOSED** | `0054.md:250-252` ("the expected site list AND the check's sed function whitelist (which today maps only `den_tick(`) gain `den_quiet_run`"); the whitelist it names is `tests/check_denise_structure.sh:420`. Sorted `sort -u` output "den_quiet_run den_tick " matches the check's comparison idiom. |
| **C2** | Check 3's new clause: whitelist is `den_load` + `den_flush`, not `den_load_words` | **CLOSED** | `0054.md:275-277` ("the new clause's own sed whitelist names **`den_load` and `den_flush`** (not `den_load_words`, which is the callee)"). Verified the existing clause is unaffected: `check_denise_structure.sh:231` greps `den_load\(chipset\)`, which `den_load_words(chipset, chipset->bpl_dat)` cannot match. |
| **C3** | Check 18 population `*.c`/`*.h`; SELFTEST pattern anchored | **CLOSED** | `0054.md:292-305`: "over every tracked **`*.c`/`*.h`**… the population is source, not prose"; `^AM_[A-Z0-9_]*_SELFTEST$`. Verified against the three real macros: `test_denise_hoists.c:75` `AM_DENISE_HOISTS_SELFTEST` ✓ matches, `test_collision_lut.c:27` `AM_COLLISION_LUT_SELFTEST` ✓ matches, `firmware/rp2040/include/am_keymap.h:51` `AM_SPECIAL_SELFTEST_BAD` ✗ correctly excluded. |
| **C4** | The eight direct reads in `test_denise_quiescence.c` | **CLOSED** | `0054.md:340-343` ("**and a sync before each of the 8 direct reads**"). The eight reproduce exactly: `test_denise_quiescence.c:1840, 1845, 1854, 1968, 1976, 1978, 2036, 2080`. |
| **C5** | The 42 count (41 lines / 30 calls) | **CLOSED** (one wording residue, N6) | `0054.md:320-324`; release doc `:45` ("41/35/17/14/1"). Re-counted: 20 assertion **lines** carrying **30** `*_quiet(&g_m.chipset)` calls; 13 `c->` alias reads (`:374, 378, 390, 391, 432, 442, 521-525, 527, 530`); 8 direct = **41 lines** ✓. |
| **C6** | `den_emit` keeps `den_hold` outside the bound guard | **CLOSED** | `0054.md:232-236` ("**under** the `den_units` bound (check 8), and of `den_hold = rgb` **outside** it, unconditional"). Matches `src/machine/am_chipset.c:8293-8299` exactly (guard, three stores, `den_units++`; `den_hold = rgb;` at `:8299` outside). |
| **C7** | Log arrays reset by loop; the five memcmps argued | **CLOSED** (one label residue, N7) | `0054.md:134-138` (arrays reset "by loops over their own indices — R0427's recorded rendering… new D1-class state is not exempted from that rule by argument"); `:143-150` (the five memcmps + "identical pending runs AND identical log residue"). Passability verified: `check_denise_structure.sh:269-274` is a scalar loop (`chipset->F[[:space:]]*=`) and `:275-279` an array loop (`chipset->F\[`) — the four scalars and the two arrays fit their respective idioms. |
| **C8** | F-DD2's line numbers for the two harnesses | **CLOSED** | `research_gate0.md:60-62` now `:211 den_color[i]`, `:245 bplcon0`, `:247 bplcon2`, `:60/:128/:146 clxcon`. Spot-verified: `test_denise_hoists.c:211/245/247` and `test_collision_lut.c:60` carry exactly those assignments. |
| **C9** | Stale, contradictory register rows | **CLOSED** (one status residue, N9) | `CUSTOM_CHIPSET_MILESTONE_STATE.md:697` and `:698` both now carry the non-profile arms, the median-`wall_ms`-of-six statistic, ≤ 96.5 %, validity and identical-workload; `:30`'s R0446 narrative likewise. A repository-wide grep for `cal-run`, `529,900`, `0071b5a3`, `residual instrumentation bias` returns **only** `:30`'s attempt-1 *history* clause. |
| **M1** | Check 17's append anchor | **CLOSED** | `0054.md:286-288` ("the first token anchored to the line immediately preceding `den_flush(` — `am_chipset_tick` already contains an earlier `hpos == 0u` (the CIA TOD block)"). |
| **M2** | `am_ep_den_class` deleted with its `#else` | **CLOSED** | `0054.md:471-473`. |
| **M3** | Profile counter in the header + reset | **CLOSED** | `0054.md:468-470`; applied on research `b6fa322c`: `include/aminds/am_engine_profile.h:129` (extern beside the other globals) and `src/machine/am_engine_profile.c:18` (cleared in `am_engine_prof_reset`). See N4 for the consequence the ADR does not yet state. |
| **M4** | "Fifteen" — ships or stays on research | **CLOSED** | `0054.md:472-474` names it inside D6's bounds ("fixed in passing and named here"), i.e. it ships. |
| **M5** | Trace-golden floor 313 → 312 | **CLOSED** | `0054.md:371-374` ("≥ 312 distinct line hashes… 313 was rulez's observed value at 8M steps and would leave no headroom"). |
| **M6** | Research paths exist only on the branch | **CLOSED** (pointer now one commit stale — N3) | `0054.md:35-38`. |
| **M7** | `findings.md` §10's superseded cal-run paragraph | **CLOSED** | `b6fa322c:research/Denise_Cost/findings.md` §10: "**superseded 2026-09-09 by ADR-0054 D5 (Gate 2 attempts 2–3)**… the median `wall_ms` of each boot's six `none` runs, spike ≤ 96.5 % of base, `none` flat ±1, `throttled = 0x0`, identical `steps`/`cck`". |
| **M8** | `findings.md` §9's "57" landings | **CLOSED** | `b6fa322c:…/findings.md:326` ("capacity 64 > the 49 a hires line can carry under the DDF clamps (the earlier \"57\" ignored them)"). |
| **M9** | The guest swap is not in git | **CLOSED** | `0054.md:416-418` ("the guest swap is a generated `guest_image_busy.h` not in git — the two sha256s above and the recorded recipe are the pin"). |

### 2.1 B1 in detail — verified against `guest.c` and `main.c`

| Sub-check | Result |
|---|---|
| Six `none` runs per boot exist and are the ones named | **YES.** `main.c:1015 (n0), 1019 (n1), 1021 (n2), 1024 (n3), 1040 (n4), 1067 (n5)` — exactly the ADR's "n0–n3 in the thermal-control line, n4 and n5 inside the EFFICIENT and LUT lines" (`0054.md:419-421`). All six are `guest_measure_busy(&g_machine, NULL, NULL, NULL, NULL)` = model-only. The stage is `#ifndef AM_ENGINE_PROFILE` (`main.c:963`), so both arms carry it and neither carries a wrap. Only **thirteen** `guest_measure_busy` calls exist in a non-profile boot (the fourteenth, `main.c:1218`, is inside the `AM_ENGINE_PROFILE` stage). |
| Every run prints `[run] steps=… cck=… wall_ms=…` | **YES**, unconditionally and before the `ms == 0` early return: `src/hal/rpi4/guest.c:384-390`. |
| "median of six = mean of 3rd and 4th" stated | **YES.** `0054.md:422-424`. |
| "spike ≤ 96.5 % of base" unambiguous | **YES.** `0054.md:425-426`, binding clause in wall-time terms; the after-Gate-4 reading uses the same sense ("median `wall_ms` … ≥ 3.5 % lower", `:445-447`). The parenthetical "(≥ 3.5 % faster)" is the same number read as wall reduction — consistent, not a second rule. |
| Validity criteria stated | **YES.** `0054.md:431-433`: "`none` flat within ±1 and `throttled = 0x0` throughout", the criterion R0442 actually applied (`releases/R0442_Display_Colour_LUT/tests/target/01-R0442_target.log:11-13`: "none x4 (run order): 123 123 123 123 -> FLAT … throttled=0x0 THROUGHOUT"). Empirically passable over six: R0441's capture shows the fifth (`n4`) at the same 123 (`01-R0441_target.log:17, 20`). `print_health` is the source of `throttled=` (`main.c:301-319`). |
| Identical-workload check stated | **YES.** `0054.md:432-434` ("`steps` and `cck` equal across the two arms' runs (else the reading is void, not re-read)"), both printed per run by `guest.c:384-390`. |
| Integer-unit gloss no longer contradicts | **YES.** `0054.md:428-430`: "≥ 5 units… four units never clears it", and explicitly **corroboration only**. Re-derived both ways: 3.5 % wall reduction is +3.63 % on the ratio (`ratio = 38000*100/ms`, `guest.c:394`), i.e. **+4.17 to +4.53 units** over a 115–125 base — so ≥ 5 integer units is the correct and conservative corroborator, and 4 units clears neither reading. The attempt-3 contradiction is gone. |

---

## 3. New findings

### BLOCKING
**None.**

### Conditions (pre-boot / pre-Gate-3; each is one sentence of text)

**N1 — D5's statistic is computable only from the RAW capture, and the project's own target-evidence habit discards exactly those lines.** The `[run] steps=/cck=/wall_ms=` diagnostic has existed since `03b24a9d` (2026-09-06), i.e. before the R0441 and R0442 boots — yet **neither `releases/R0441_Display_16bpp/tests/target/01-R0441_target.log` nor `releases/R0442_Display_Colour_LUT/tests/target/01-R0442_target.log` contains a single `[run]` line**; both record the human summary only. If the R0446 boot is written up in that style, the pre-declared statistic is unrecoverable and a scarce target session is spent for nothing. D5 should require the **raw UART capture (all thirteen `[run]` lines per arm, plus the `[health …]` lines)** to be committed as the release's target evidence — the measurement-discipline rule that a capture, not a summary, is the evidence.

**N2 — The six `none` runs are not labelled in the capture; say which of the thirteen `[run]` lines they are.** `guest_measure_busy` prints the same unlabelled line for all thirteen runs; the six `none` runs are at print positions **1, 3, 5, 7, 10, 13** (bracketed at the start by `[health before n0 (cold)]` / `[health after n0]`, `main.c:1014-1016`). It is derivable a second way (each `none`'s integer ratio is printed — n0–n3 in the thermal-control line `main.c:1086-1093`, n4 and n5 in the EFFICIENT and LUT lines — and `ms` inverts from it), but a one-shot, irreversible reading should not require the reader to reconstruct the mapping under time pressure. One clause in D5.

**N3 — The ADR's research pointer is one commit stale, and the stale revision is the one carrying the superseded text.** `0054.md:35-38` and `:414-415` name `c5449e66` as "the research branch head"; the head is now **`b6fa322c`**, which is where M7 (findings §10's superseded cal-run paragraph) and M8 (§9's 49 landings) actually live. A reader following the ADR's own pointer lands on the *pre-correction* record. Cite `b6fa322c` as the head and `c5449e66` as the commit the staged arms were built from — and the arms' validity survives that split cleanly, which is worth stating: `git diff c5449e66 b6fa322c` touches only `include/aminds/am_engine_profile.h` (an `extern` declaration, no codegen), `src/machine/am_engine_profile.c` (inside `#ifdef AM_ENGINE_PROFILE`), a comment in `src/machine/am_chipset.c`, one deleted local `extern` in `src/hal/rpi4/main.c`, and `findings.md`. **The two non-profile arms are therefore byte-equivalent to the head's model code**; only the optional profile arm's counter semantics changed (N4).

### Minor

**N4 — M3's fix changes the profile counter's meaning, and D6's printed sentence is now wrong.** `am_engine_prof_reset()` is called **once per profiled run** (`main.c:1215`), so with the counter cleared there (`b6fa322c:src/machine/am_engine_profile.c:18`) the printed figure is a **per-run** count, while the line still reads "covers N colour clocks **over all runs**" (`b6fa322c:src/hal/rpi4/main.c:1316-1317`). Per-run is the better figure (it is directly comparable to `total_cck`, which is per run) — the wording must follow it. One line in the Gate 3 brief; the optional profile arm image, built at `c5449e66` before the reset, is correctly described by its own "over all runs" text.

**N5 — `check_denise_structure.sh`'s own banner is stale and R0446 makes it more so.** The header says "**FIFTEEN** facts about the SOURCE" (`:7`, and "fifteenth" at `:121`) while the script already carries **sixteen** checks (`# --- (16)`, R0445); R0446 takes it to eighteen. D6 fixes exactly this class of one-word defect in `main.c` ("Fourteen" → "Fifteen") and names it; the same treatment for the script it is already editing costs nothing and keeps §7.2 honest.

**N6 — D4's "41 lines" enumerates components that read as 45.** `0054.md:320-324` gives "41 lines (8 direct reads, 13 through the `c` alias …, 20 assertion lines carrying 30 predicate-helper calls …, plus 4 alias reads inside `sample()` itself)". The sum of the first three is 41 ✓; the "plus 4" (`test_denise_quiescence.c:1580-1583`) are helper calls through the alias `c`, **outside** D4's own stated criterion (which counts helper calls made with `&g_m.chipset`/`&m->chipset`) and covered by the head sync. Mark them as outside the count, or the number stops reproducing from the criterion for a fourth time.

**N7 — "the five full-struct cross-instance memcmps" mislabels one of the five.** `0054.md:143-147` lists four full-struct sites and then "**and the second prefix** at `test_denise_collisions.c:1251`" under the heading "five full-struct". Four full-struct + two prefix is the true shape; the argument itself is right and holds for both kinds.

**N8 — Neither boot order nor the disposition of a void reading is fixed.** D5 says "One boot each, same session" (`:416`) without naming which arm boots first; the validity criteria are within-boot, and the second boot starts from the first boot's thermal state (R0442 saw 33.0 → 40.4 °C **within** one boot at `throttled=0x0`). The residual cross-boot bias is bounded by the same ±1 unit (≈ 0.8 %, under a quarter of the 3.5 % margin) and R0441/R0442 show the ratio flat across a 7 °C rise, so this does not threaten the reading — but recording the order and the `[health]` temperatures with the capture costs nothing, and "void, not re-read" is stated only for the workload check, not for a validity failure. Say what happens if `none` is not flat.

**N9 — The state file's R0446 narrative still reads "Attempt 2 in progress."** `CUSTOM_CHIPSET_MILESTONE_STATE.md:30`. Its D5 description is current and rows `:697`/`:698` are correct, so nothing misleads a boot; but that line is the resumption point, and attempts 2–4 are not in it.

---

## 4. Citations checked

| Claim | Source | Result |
|---|---|---|
| Six `none` runs, model-only, named n0–n5 | `src/hal/rpi4/main.c:1015, 1019, 1021, 1024, 1040, 1067`; stage guard `:963` | **OK** |
| Every run prints `[run] steps=/cck=/wall_ms=` | `src/hal/rpi4/guest.c:384-390` | **OK** (all thirteen runs, unlabelled — N1/N2) |
| One integer unit ≈ 0.83 % at ratio ~120; ≥ 5 units, four never clears | `guest.c:394`; arithmetic re-derived both wall- and ratio-relative | **OK — the attempt-3 contradiction is gone** |
| R0442's validity criterion (`none` flat ±1, `throttled = 0x0`) | `releases/R0442_Display_Colour_LUT/tests/target/01-R0442_target.log:11-13`; `main.c:301-319` | **OK** |
| Six-`none` flatness is empirically attainable | `releases/R0441_Display_16bpp/tests/target/01-R0441_target.log:17, 20` (n0–n3 and n4 all 123) | **OK** |
| No `[run]` lines in any committed target log | R0440–R0443 `tests/target/*.log` | **CONFIRMED ABSENT** (N1) |
| Check 12's sed maps only `den_tick` | `tests/check_denise_structure.sh:420` | **OK — C1's edit is required and sufficient** |
| Check 3's existing count is immune to `den_load_words` | `check_denise_structure.sh:231-236` | **OK** |
| Check 5's two idioms (scalar line / array loop) accept the four scalars and two arrays | `check_denise_structure.sh:269-279` | **OK — passable as prescribed** |
| Check 1 survives the narrowed signature and the new `hpos == 0` branch | `check_denise_structure.sh:191-197` (greps `den_tick\(chipset`, one occurrence in `am_chipset_tick`) | **OK — not in the delta, and does not need to be** |
| Check 8's `-A4` proximity window | `check_denise_structure.sh:389-394` | **OK**, but it is a *shape* constraint on `den_emit` (guard, then `den_spr[…]` within four lines) — Gate 3 brief item |
| Checks 8/11/12/14 are counted over the whole file minus reset | `check_denise_structure.sh:188-189` (`engine=`) | **OK — the extractions into `den_emit`/`den_window` cannot break the counts** |
| The eight direct reads; 20 lines / 30 calls; 13 alias reads | `test_denise_quiescence.c` (re-counted) | **OK — 41 reproduces** |
| F-DD2's harness line numbers | `test_denise_hoists.c:211/245/247`; `test_collision_lut.c:60` | **OK** |
| `den_hold = rgb` outside the bound today | `src/machine/am_chipset.c:8293-8299` | **OK** |
| SELFTEST macro names vs the anchored pattern | `test_denise_hoists.c:75`; `test_collision_lut.c:27`; `firmware/rp2040/include/am_keymap.h:51` | **OK — two admitted, one correctly excluded** |
| M3 applied on research; `am_engine_prof_reset` per run | `b6fa322c` diff; `main.c:1215` | **OK — and it makes the printed wording stale (N4)** |
| M7/M8 applied on research | `b6fa322c:research/Denise_Cost/findings.md` §9 (`:326`), §10 | **OK** |
| Research branch head | `git log research/denise-s2-defer` = `b6fa322c` | **ADR says `c5449e66` (N3)** |
| Non-profile arms unaffected by `c5449e66 → b6fa322c` | `git diff` of the five files | **OK — verified, no model codegen change** |
| State-file rows superseded | `CUSTOM_CHIPSET_MILESTONE_STATE.md:30, 697, 698` | **OK** (status line stale — N9) |
| Script check count vs its banner | `check_denise_structure.sh` (16 checks; banner "FIFTEEN") | **STALE (N5)** |
| Image sizes/sha256 (518,472 `3c6d3c5b`; 522,600 `5eff1e00`; 530,076 `e2511f32`) | Francesco's staging | **NOT CHECKED** (outside the repository) |

---

## 5. Gate 3 model judgement, and what is Francesco's

**Gate 3 by `gate-new-mechanism-implementation` (Opus): concur**, unchanged from attempt 3's reasoning — new mechanism, new machine state, two extractions that must land without disturbing four ratified single-site invariants, and an eight-check script delta. `model: fable` is **not** indicated (the Machine Timing design-phase override is closed and excluded Gate 3 explicitly). The brief should carry, beyond attempt 3's five items (all now written into the ADR): **(i)** `den_emit`'s *shape* constraint for check 8 — the `den_spr[…]` store within four lines of the bound guard (`check_denise_structure.sh:389-394`); **(ii)** the profile counter's per-run wording (N4); **(iii)** the script banner (N5).

**Francesco's decisions:**

1. **The 3.5 % / ≤ 96.5 % threshold, on ADR-0053 D4's terms** — his number to confirm at ratification, unmovable after the reading (`0054.md:436-437`). It is now internally consistent in all three renderings: wall-time ≤ 96.5 %, half the host's whole-run +7.0 %, and ≥ 5 integer `none` units as corroboration. Nothing about it is ambiguous any more; only the confirmation is outstanding.
2. **Whether N1/N2 are applied before the boot or accepted as capture discipline on the night.** My recommendation: apply them — they cost one sentence each and they are the difference between a reading that survives in the repository and one that lives in a summary that has, three times running, dropped the very lines the statistic needs.
3. **Check 18's two argued exclusions and the log arrays' reset** (attempt 3's C3/C7): both are now decided the conservative way — the arrays are reset by loops under R0427's precedent rather than exempted, and the exclusion is anchored and argued in the script. These remain §6.3 structural-invariant decisions and are his to ratify, but there is no open question left in them.
4. **Already reserved to him by D5, unchanged:** if the helper form comes in under +5 % busy_real on the host, the choice between the prototype's duplicated loop (which breaks check 11 and would *evade* check 8) and not shipping.
5. **Whether a fourth FAIL was ever the right instrument** is now moot: B1 was one paragraph, it is closed, and the design has been independently re-derived sound four times. My recommendation is to **ratify with N1–N3 as pre-boot conditions and N4–N9 carried into Gate 3 / the state file**, rather than a fifth attempt.

**Recommendation, not an approval (Gate 2 approval is Francesco's — Manifest §6.3, Roadmap §3): PASS WITH CONDITIONS (N1, N2, N3), minors N4–N9.**

---

**Files referenced (absolute):**
- `/home/francesco/projects/Aminds/docs/adr/0054-denise-deferred-quiet-run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/R0446_Denise_Deferred_Quiet_Run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_review_attempt3.md`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c` (`:301-319`, `:963`, `:1014-1067`, `:1086-1093`, `:1215`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c` (`:298-395`, esp. `:384-394`)
- `/home/francesco/projects/Aminds/tests/check_denise_structure.sh` (`:7`, `:121`, `:188-189`, `:191-197`, `:231-236`, `:269-279`, `:389-394`, `:397-411`, `:415-441`, `:481-529`, `:531+`)
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c:8293-8299`
- `/home/francesco/projects/Aminds/tests/machine/test_denise_quiescence.c` (`:374-391`, `:432`, `:442`, `:521-530`, `:1577-1621`, `:1840`, `:1845`, `:1854`, `:1968`, `:1976`, `:1978`, `:2036`, `:2080`)
- `/home/francesco/projects/Aminds/releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (`:75`, `:211`, `:245-247`)
- `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c` (`:27`, `:60`)
- `/home/francesco/projects/Aminds/firmware/rp2040/include/am_keymap.h:51`
- `/home/francesco/projects/Aminds/include/aminds/am_engine_profile.h` (`:124-129` at `b6fa322c`)
- `/home/francesco/projects/Aminds/src/machine/am_engine_profile.c` (`:16-18` at `b6fa322c`)
- `/home/francesco/projects/Aminds/releases/R0442_Display_Colour_LUT/tests/target/01-R0442_target.log:11-13`
- `/home/francesco/projects/Aminds/releases/R0441_Display_16bpp/tests/target/01-R0441_target.log:17, 20`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md` (`:30`, `:697`, `:698`)
- `research/Denise_Cost/findings.md` §9–§10 at `b6fa322c` (branch `research/denise-s2-defer`, not on main)
