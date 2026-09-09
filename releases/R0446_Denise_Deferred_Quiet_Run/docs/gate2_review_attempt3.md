# Gate 2 — Architecture Review, R0446 (Denise deferred + quiet run) — ATTEMPT 3 (BLIND)

**Reviewer:** `gate-architecture-review` subagent, **model Opus (`claude-opus-5[1m]`)**, effort as invoked (Max). Recorded per the no-silent-escalation rule (`CONCURRENT_RELEASE_PROTOCOL.md` r14): this Gate sits **outside** the Machine Timing design phase (closed 2026-08-24, `CLAUDE.md`), so the frontmatter default Opus applies, no `model: fable` override was called for, and there is **no substitution to record**. Settings actually read: `/home/francesco/projects/Aminds/.claude/settings.json` — a `permissions` block, **no model pin**; `~/.claude/settings.json` — `"model": "claude-fable-5-1[1m]"`, **no `effortLevel` key** (CLAUDE.md:185 now says exactly that — attempt 2's M7 is closed).

**Under review:** ADR-0054 (PROPOSED), the R0446 Release Document, `docs/research_gate0.md` (F-DD1…F-DD8), against `research/Denise_Cost/findings.md` §3/§9/§10 and `report.md` (both read from `research/denise-s2-defer`). Prototype inspected at `c5449e66`; tree at `release/r0446-denise-deferred-quiet-run` (= main `1bf5ca75` + docs; `git diff --stat main HEAD` = docs only, and `git diff 3e5f10c5 main -- src/ include/ tests/ CMakeLists.txt` is **empty**, so the arms' base *is* main today). I had no part in the drafting or in attempts 1–2. **No file modified.** Both sweeps were re-run by me from the ADR's stated criteria, not read off the record.

---

## 0. What is genuinely new; boundaries; §7.3; ADR necessity

Genuinely new (Gate 0's finding, not re-litigated): **an observation contract** — Denise's per-clock work may execute later than its colour clock, bounded by five flush points; **new machine state** (a pending run + a per-line landing log, +840 B); **a public mutating hook** (`am_chipset_denise_sync`) whose only callers are outside the model; **the re-decision of a ratified single-site invariant** (check 12).

| Boundary | Touched | Reading |
|---|---|---|
| §14.2 Layer Responsibility | Marginally | Mechanism entirely inside `src/machine/am_chipset.c`. The one hazard the release *creates* — a public mutating entry point the HAL can reach — is answered by check 17's "no caller in `src/`" (D3). Adequate. |
| §14.3 No Leakage | No | Alternative (G) (sync inside the `const` accessor) correctly rejected. Independently verified that the const read path **cannot** observe Denise: `am_chipset_custom_read` rejects the CLXDAT select with `AM_ERROR_INVALID_ARGUMENT` (`test_denise_collisions.c:917-926`), CLXDAT is `CLASS_READ_EFFECT` and routes through `am_memory.c:473` alone. D1's flush point 3 is complete. |
| §14.4 HAL boundaries | `sizeof` + the research instrument | Both inside D6's bounds. One wart: `am_engine_prof_quiet_clocks` is declared `extern` **inside a main.c function body**, where every other profile global lives in `include/aminds/am_engine_profile.h:124-128` (M3). |
| §15.6 State Ownership | Yes, correctly | Fields declared after `den_hist` (`am_chipset.h:2619` vs the insertion at `:2635`), so **both** prefix memcmps hold — `test_timing_master_clock.c:918` (cited) and `test_denise_collisions.c:1251` (not cited). The three **full-struct** cross-instance memcmps hold too, for a reason the ADR does not state (C7). |
| §16.2 Component Isolation | Yes | `den_flush` executes inside `bpl_tick`, `cop_tick`→`custom_write`, `spr_tick`→`custom_write`, the CLXDAT read path and `am_chipset_tick`. Re-verified no re-entrancy, and nothing after the den slot in `am_chipset_tick` (extract lines 124-134) reads Denise state. |
| §16.3 No Hidden Coupling | Yes, named | D1 names the engine-order and once-per-CCK/hpos-order couplings. Two remain unnamed: the log arrays' *deliberate* exemption from reset (C7) and check 18's population/exclusion pattern (C3). |

**§7.3:** correctly ordered. Fidelity first, with a real oracle and no tolerances; Architectural Correctness above Performance chosen explicitly in (D)/D3, with the trade reserved to Francesco; Maintainability is still the thin edge (the check delta is under-specified for the third time — C1, C2, C3); Reproducibility sound; Performance properly last, gated twice.

**A new ADR is required and ADR-0054 is the right vehicle.** No prior release has made Denise's execution instant differ from its colour clock or exposed a model-mutating hook for observers; ADR-0042 (J)/R0439, ADR-0042 (G) and ADR-0053 are all within-clock restructurings. Concur with the ADR's framing.

---

## 1. Verdict

**FAIL** — **one** BLOCKING finding, in the same D5 paragraph that blocked attempts 1 and 2, and again about metrology rather than design. I re-derived the exactness argument independently for the third time and it holds (§6); the mechanism is sound and the host gain credible.

The blocking item is narrow: the pre-declared A72 statistic is **undefined** (a median of an even number of readings), and its stated unit equivalence ("≈ 4 units") **contradicts** its binding percentage across the whole band the ADR itself gives. Both are settled by one paragraph, and both must be settled before a boot the ADR forbids re-interpreting afterwards. I say plainly, in §9, that ratifying with this as a hard pre-boot condition is a defensible alternative to a fourth Gate 2 attempt.

---

## 2. Closure of attempt 2's findings

| # | Status | Evidence |
|---|---|---|
| **B1** writer sweep incl. `releases/`, object-keyed | **CLOSED in substance** | I re-ran it over all 242 tracked `*.c/*.h`, comment-stripped, object-keyed. **Exactly three files**, matching the record's line numbers: `tests/machine/test_interlace_timing.c:1269`; `releases/R0445…/test_denise_hoists.c:211,245,247`; `releases/R0443…/test_collision_lut.c:60,128,146`. `test_bitplane_dma.c:392-393,1098-1099,1137-1156` is `bpl_setup_t`, correctly excluded (verified at `:385-395`). The exclusion argument **verified independently**: neither harness contains `am_chipset_tick`, `am_machine_step`, `am_bus_elapse` or any `am_*` call but CIA/memory/timing stubs — they call `den_shift_cck`/`den_cpath`/`den_colour`/`den_collide` directly. CMake enrolment confirmed (`CMakeLists.txt:1096, 1103`). Residuals → C3, C8. |
| **B2** observer sweep alias-aware | **CLOSED in criterion and conclusion; one sub-count does not reproduce** | Reproduced exactly: collisions **35**, playfield **17**, sprites **14**, master clock **1**, quiescence **8 direct + 13 alias**. **D4's central claim verified against the code**: `sample()` (`test_denise_quiescence.c:1577-1621`) is the single funnel — MODE_PROGRAM reaches it at `:1685`, MODE_REGISTER at `:1705`; the four predicates are read at `:1581-1584` *before* `format_line_record`/`format_clock_record` at `:1614/:1618`; so one sync at its head does cover all 24 goldens **and** the four safety/liveness invariants. The "21 predicate-helper call sites" does not reproduce (→ C5), and the remediation omits a class it counts (→ C4). |
| **B3** A72 bias, resolution, instrument | **PARTIALLY** | **388 cyc/CCK: verified, twice.** Solving the three DEN contributions for a common budget gives 387.7 with s_window = 58.2 % — and the log's own arithmetic confirms the percentages are contribution-to-run (`5.463 % + 5.84 % = 11.301 %`, `03-R0443_pmu_busyreal.log:24-25`). **The instrument is valid**: the R-PO stage is `#ifndef AM_ENGINE_PROFILE` (`main.c:963`), `none` = `guest_measure_busy(m, NULL, NULL, NULL, NULL)` — model-only, no sinks; both arms run the identical guest for an identical CCK budget. **The resolution figure is now right** (1 unit = 1/120 ≈ 0.83 %, from `guest.c:394`). **Not closed:** the repeat count is six, not "several"; the median is undefined for six; "≈ 4 units" contradicts "≥ +3.5 %" → **BLOCKING B1**. |
| **C1** check 5 gains the pending-run scalars | **CLOSED** (D3, ADR:249-250; the four scalars fit check 5's scalar loop at `check_denise_structure.sh:269-274`). The two log **arrays** were exempted by argument instead → C7. |
| **C2** sed whitelists for checks 3/15/16 | **PARTIALLY** | 15 and 16 named correctly (want-list **and** whitelist; and the sorted want `den_load_words den_shift_cck` is right). Check 3's new clause is given the **wrong** edit → C2. Check 12's own whitelist is not mentioned at all → **C1**. |
| **C3** sync hook has no caller in `src/` | **CLOSED** (D3, ADR:266-267). |
| **C4** check 17's third conjunct + idiom | **CLOSED** | The three-conjunct guard and the append's ordered sequence are pinned, and they match the prototype's actual text verbatim (`den_pf_quiet != 0u`, `den_spr_quiet != 0u`, `next_load > k`, `den_quiet_run(`; `hpos == 0u`, `den_flush(`, `den_tick(chipset, 0u`, `else`, `den_defer_n++`). One anchoring weakness → M1. |
| **C5** failure branch's structural price | **CLOSED** (D5, ADR:349-355 — check 11 would FAIL, check 8 would be EVADED, and an evaded check is worse than an amended one). |
| **C6** R0446 register row | **CLOSED** (`CUSTOM_CHIPSET_MILESTONE_STATE.md:698`, with owner and trigger). But two **stale, contradictory** descriptions of the same reading survive at `:697` and `:30` → C9. |
| **C7** instrument qualifications | **CLOSED** | D6 states the population break and the class-3 column caveat; the research head prints the coverage line (`main.c@c5449e66:1313-1318`, "its %ofCCK column counts RUNS, not clocks"). |
| **M1** 57→49 in the header | **CLOSED** (`am_chipset.h@c5449e66`: "64 > the 49 landings a hires line can carry"). `findings.md` §9 still says 57 → M8. |
| **M2** stale tick-site rationale | **CLOSED** (replaced with the correct `#else`-branch reason). |
| **M3** F-DD6 "six objections" | **CLOSED** — now "five", and (G) (`0042:424-432`) does list exactly those five; each is answered. |
| **M4** `am_bus.c:135-148` | **CLOSED** (F-DD1 now 135-147). |
| **M5** ADR-0038 D4/D5/D6/D8 | **CLOSED** (header and D6's annotation list agree). |
| **M6** R0445 "~4 %" unlabelled | **CLOSED** (`host, MEASURED ON QEMU/M1`). |
| **M7** release doc "checks 17/17" | **CLOSED** ("the eighteen structural checks"; the script has 16 today, +17, +18 = 18 ✓). |
| **M7** CLAUDE.md effortLevel | **CLOSED** (`CLAUDE.md:185` now records that the key is absent and says "read it, do not assume it"). |
| **M8** main.c "Fourteen" runs | **CLOSED on the research branch only** (`main.c@c5449e66:1203` = "Fifteen"; main still "Fourteen") — and outside D6's bounds → M4. |
| **M9** trace-golden floors | **CLOSED** (reasoning, sizes, and "the binding floor" all stated; the vpos point restated correctly). One residual → M5. |

---

## 3. BLOCKING

### B1 — The A72 gate's statistic is undefined, and its stated unit equivalence contradicts its binding percentage

D5: *"the **median of the boot's `none` readings** (integer ×100; on the A72 one unit is ≈ 0.8–0.9 % at a ratio of ~115–125, so the threshold below is ≈ 4 units). **Gate 3 opens iff the spike's median is ≥ +3.5 % over the base's**"* — and *"may not move after the reading."*

What I verified about the instrument (all of it good): `none` is model-only (`main.c:1015, 1019, 1021, 1024, 1040, 1067` — `guest_measure_busy` with both sinks NULL); the R-PO stage exists only in non-profile builds (`main.c:963`), so neither arm carries a wrap; both arms run the identical guest image for an identical CCK budget; the busy_real swap affects `none` exactly as intended (it replaces `k_guest_image_busy`, `guest.c:315-317`) and affects both arms identically. The figure is `(38000*100)/ms` (`guest.c:394`), so one unit at a ratio of 120 is 0.83 % — the ADR's resolution figure is now correct.

Three defects remain, all in the decision rule:

1. **"≈ 4 units" is wrong everywhere in the ADR's own band.** +3.5 % of 115 is 4.03 units; of 120, 4.20; of 125, 4.375. **Four integer units is +3.48 % at 115 and +3.33 % at 120 — it clears +3.5 % nowhere.** The most likely close reading (base + 4) is a PASS by the parenthetical and a WITHDRAWAL by the binding clause, in the same sentence. R0442 Boot 1 measured `none = 123` on *busy*; busy_real is ~2 % slower on the host, so a base near 120 is the expected case — i.e. exactly where the two clauses disagree.
2. **The median is undefined for the sample it is taken over.** There are **six** `none` readings per boot, not "several": n0–n3 in the thermal-control line and n4, n5 embedded in the EFFICIENT and LUT lines (`main.c:1015-1067`). The median of six is the mean of the two middle values — a half unit, 0.42 %, i.e. 12 % of the whole margin. The ADR neither says six nor says which convention.
3. **A 250×-finer figure is printed on the same line and is not used.** `guest.c:384-390` prints `[run] steps=… cck=… wall_ms=…` for every run. At ~31,700 ms, wall_ms resolves to ~0.003 % and removes the quantisation entirely; `steps` and `cck` supply the identical-workload check the measurement discipline requires. Choosing a 4-unit-wide integer when a millisecond figure is in the same capture is a metrology choice the ADR does not make explicitly.

**Why blocking.** This reading is irreversible, gates Gate 3, can withdraw a sound ADR, and consumes the project's scarcest resource; the ADR itself forbids moving the number afterwards. Under the condition-trigger discipline a pre-declared numeric go/no-go must be unambiguous *before* the boot, and Francesco cannot confirm at ratification a threshold whose statistic is undefined and whose own unit gloss points the other way.

**Bounded remediation (one paragraph).** Pre-declare the comparison on **`wall_ms`** (median of the boot's six `none` wall_ms; spike ≥ 3.5 % lower), with the integer ratio recorded as corroboration; say there are six readings and name them; define the median for an even count; carry R0442's validity criterion (`none` flat within ±1 **and** `throttled = 0x0` throughout — `01-R0442_target.log:11-13`) into D5; and pre-declare the identical-workload check (`steps` and `cck` equal across arms).

---

## 4. Conditions (before ratification)

**C1 — Check 12's sed function whitelist must gain `den_quiet_run`; as re-decided the check cannot pass.** `check_denise_structure.sh:420` maps the containing-function signature through `s/.*[^a-zA-Z_](den_tick)\(.*/\1/`. For `static void den_quiet_run(...)` nothing substitutes, so `sites` becomes the whole signature line and the comparison against `"den_quiet_run den_tick "` fails. This is the identical defect attempt 2 raised as C2 for checks 15/16 — applied there, missed here — and it sits on the one **ratified invariant this release re-decides**. Nothing in ADR-0054, the Release Document or the Gate 0 record mentions it.

**C2 — Check 3's new clause needs its own whitelist, and it is not `den_load_words`.** D6 and F-DD6 say the sed whitelists of "checks 3/15/16 gain `den_load_words`". For 15 and 16 that is right. For check 3's *new* clause the containing functions of the three `den_load_words(` calls are **`den_load` and `den_flush`** — `den_flush` is what must be added. (Check 3's existing count is safe: `den_load_words(chipset, chipset->bpl_dat)` does not match `den_load\(chipset\)`, and the definition line does not either — verified.)

**C3 — Check 18's population and its exclusion pattern must both be pinned.** (a) The literal string `chipset.den_color[1] = 0x0000u` occurs in **two tracked `.md` files** — `releases/R0446…/docs/research_gate0.md` and `docs/gate2_review_attempt1.md` — so a check written over "every tracked source" rather than `*.c`/`*.h` fails on the ADR's own paperwork. (b) The exclusion "files that define an `AM_*_SELFTEST` macro" must be anchored to the whole macro name (`AM_[A-Z0-9_]*_SELFTEST$`): `firmware/rp2040/include/am_keymap.h:51` and `releases/R0424…/am_keymap.as_supplied.h:51` define `AM_SPECIAL_SELFTEST_BAD`, which an unanchored pattern admits into the exempt population. Harmless today; an exclusion that silently widens is not.

**C4 — D4's remediation for `test_denise_quiescence.c` omits the third class it itself counts.** D4 prescribes exactly two edits: one sync at `sample()`'s head, and a wrapper for the predicate assertions. That leaves the **8 direct reads** — `:1840, :1845, :1854` (`spr_sr_left[6]`, `spr_armed[6]`, `spr_out[6]` mid-scenario), `:1968, :1976, :1978, :2036` (`clxdat`), `:2080` (`den_sr_left`) — unsynced, and at least `:1978`, `:2036` and `:2080` observe mid-line after an `elapse1`. They are inside the 42 but outside both remedies. Say "and a sync before each of the eight direct reads", as D4 already says for the other four suites. (Not blocking: these fail loudly as ordinary CHECKs rather than corrupting an oracle — unlike attempt 2's golden claim.)

**C5 — The "21 predicate-helper call sites" does not reproduce, so neither does 42.** Under the ADR's own criterion I count **20 assertion lines** carrying **30** calls of `pf_quiet`/`spr_quiet`/`oracle_*` with `&g_m.chipset` (`:1826, 1832, 1866, 1880, 1891, 1906, 1911, 1925, 1928, 1942, 1950, 2061, 2066, 2075, 2118, 2124, 2132, 2189, 2197, 2201`), plus **4** more through the `c` alias inside `sample()` (`:1581-1584`, covered by the head sync). Totals are 41 (lines) or 51 (calls), not 42. The remediation is unaffected; the recorded number is not reproducible from the stated criterion, which is the standard two prior attempts were failed against.

**C6 — `den_emit` must keep `den_hold = rgb` OUTSIDE the bound guard.** On main (`am_chipset.c:8293-8299`) the three stores and `den_units++` are inside `if (den_units < AM_CHIPSET_DEN_LINE_PERIODS)` and `chipset->den_hold = rgb;` is **outside** it. D3's sentence — "the one site of the three buffer stores under the `den_units` bound (check 8), `den_units++`, and `den_hold = rgb` (check 11)" — reads as if all four are under the bound. Putting the hold inside changes behaviour on a saturated line; check 11 counts sites, not placement, so it would not catch it. One clause.

**C7 — The log arrays' exemption from reset contradicts the project's own rendering precedent, and the memcmp claim cites the weaker of the two idioms.** (a) The reset paragraph exempts `den_defer_load_idx`/`den_defer_load_dat` because "the index and data arrays are dead once `nload` is 0". `den_line`/`den_code`/`den_spr` are equally dead once `den_units` is 0 and are nonetheless reset by loops — that is R0427's recorded rendering and what checks 5 and 9 exist to spell (`check_denise_structure.sh:52-59, 85-88`). Either reset the two arrays (448 entries, against the 1,824-entry buffers reset already) or distinguish the precedent explicitly; do not exempt new D1-class state from a rule by silence. (b) D1 cites only `test_timing_master_clock.c:918`'s **prefix** memcmp. The **full-struct** cross-instance memcmps at `test_denise_sprites.c:2218`, `test_denise_playfield.c:1969`, `test_denise_collisions.c:1309` and `test_timing_master_clock.c:212` are the stronger constraint on the new fields, and a second prefix memcmp lives at `test_denise_collisions.c:1251`. All five hold — the full ones because identical trajectories carry identical pending runs *and identical log residue* — but that is the argument the ADR owes, and it is exactly the argument the array exemption rests on.

**C8 — F-DD2's line citations for the two harnesses point at unrelated lines.** F-DD2 gives `test_denise_hoists.c:132/:166/:168` and `test_collision_lut.c:36/:104/:122`; the actual assignments are at `:211/:245/:247` and `:60/:128/:146`, and the cited lines carry a brace, a declaration, a `printf` and an `am_cia_reset` stub. The *claim* is true and I verified it independently; the *pointers* are not, in the one record whose purpose is that a reader can re-run the sweep. (Attempt 2's B1 carried the correct numbers.)

**C9 — The live register carries two contradictory descriptions of the same pending reading.** `CUSTOM_CHIPSET_MILESTONE_STATE.md:698` is the current row (non-profile arms, ≥ +3.5 %); `:697` still pre-declares the **cal-run comparator**, the `kernel8-S2-spike-arm.img` at `22d31e9c`/529,900 B, and "residual instrumentation bias < 0.5 %", and the R0446 narrative at `:30` still says "model-only `ratio=` ≥ +3 %". Francesco plans the boot from this file. Supersede both in place.

---

## 5. Minor

**M1** — Check 17's ordered-sequence for the append is not anchored at its first token: `am_chipset_tick` already contains one `if (timing->hpos == 0u)` (the CIA TOD block) before the den slot, so that token can be matched early. The rest is tight — the den slot is at extract lines 122-124 and the only `else`s (57, 72, 74) precede it, so `else` after `den_tick(chipset, 0u` really is the append's. Anchor the first token (e.g. require it on the line preceding `den_flush(`) and the pin becomes what D1 needs it to be.

**M2** — Once the `#else` branch disappears at Gate 3, `am_ep_den_class` (the timing-taking wrapper, kept alive in the prototype by `(void)&am_ep_den_class;`) is unused under `AM_ENGINE_PROFILE` and will trip `-Werror=unused-function`. D6 does not say it is deleted.

**M3** — `am_engine_prof_quiet_clocks` is declared `extern` inside a main.c function body (`main.c@c5449e66:1315`); `am_engine_prof_active`/`cycles`/`calls` are all declared in `include/aminds/am_engine_profile.h:124-128`. It is also not cleared by `am_engine_prof_reset()`, hence "over all runs" — honestly printed, but the header is where the declaration belongs.

**M4** — `main.c:1203` "Fourteen"→"Fifteen" is fixed on the research branch only and is outside D6's bounds. Say whether it ships with R0446 or stays on the research branch (§6.5).

**M5** — The trace-golden floor "≥ 313 distinct line hashes" is set **at** the value observed at 8,000,000 steps for rulez, with zero headroom, for a run cut 4×. The other two floors carry 9 % and 0.3 %. Either say 312 (a full PAL field) or confirm 313 at 2 M before pre-declaring it.

**M6** — The ADR's Release line cites `research/Denise_Cost/report.md` and `findings.md §9–§10`; neither exists on main or on this branch — both are only on `research/denise-s2-defer`. The Gate 0 record names the branch; the ADR's own line reads as a repository path.

**M7** — `findings.md` §10's closing paragraph (at the research head `c5449e66`) still pre-declares the **cal-run** comparator, `kernel8-S2-spike-arm.img` 529,900 B / `0071b5a3`, and "residual bias < 0.5 %". D5 has superseded all of it, and the research record is the ADR's own cited source.

**M8** — `findings.md` §9 still says "capacity 64 ≥ a hires line's 57"; the ADR and the header now say 49.

**M9** — Neither arm's guest swap is in git: `guest_image_busy.h` is generated by `tools/embed_guest.py` and its committed content is the *busy* guest. "They differ by the spike alone" rests on the two sha256s and on the builder's discipline, not on anything the repository pins. Worth one sentence, since it is the premise of the whole reading.

---

## 6. Verified sound (re-derived or re-run independently)

- **The observation contract is complete.** CLXDAT is the only mid-line-observable output, and the *const* read path provably cannot see it (`AM_ERROR_INVALID_ARGUMENT`, asserted at `test_denise_collisions.c:917-926`); every program read routes through `CLASS_READ_EFFECT` → `am_chipset_custom_read_effect` (`am_memory.c:440-473`).
- **`den_input_select` covers every input.** `spr_armed` — the one non-obvious reader — is written only at `am_chipset.c:1731/1735`, inside the SPRx case (covered), and in reset. BPL2–6DAT correctly does *not* flush: `bpl_dat` is read only by `den_load`, and the log snapshots all six words at the landing.
- **The landing log's index and origin.** The `(den_defer_n == 0 && li == 0)` guard, the mid-tick `n == 0, nl == 1` case (trailing loop applies the landing, then the append re-sets the origin to the same hpos), and the hpos-0 case (a landing at hpos 0 is impossible under the DDF clamps, and would be correct anyway) all traced and correct.
- **Order preserved.** `bpl_tick` < `cop_tick` means a logged landing replays before a same-clock Copper BPL1DAT MOVE, which is the real clock's order; the boundary flush + immediate `den_tick(0)` publish at the instant ADR-0037 D5 fixes, and `am_bus.c:135-147` still reads a recorded fact after the tick.
- **The quiet run's window formula** `vertical_open && 2h < hstop && 2(h+cnt) > hstart` is exact for `{2h … 2(h+cnt)−1}`, including odd `hstart` and a run ending on the edge, and cannot degenerate (`hstart ≤ 255 < 256 ≤ hstop`).
- **Flag constancy and the mid-flush transition.** `den_pf_quiet`'s re-derivation is not hpos-guarded, so it fires on every replayed clock; `den_spr_quiet`'s is hpos-0-guarded and therefore never fires inside a run. Both match D2's text.
- **`den_hold` equivalence in the quiet run** (constant `rgb`, unconditional on main, once in the run) and `den_units` saturation arithmetic (`m = min(4·cnt, PERIODS − units)`).
- **State placement**: `den_hist` at `am_chipset.h:2619`, the new fields after `clx_sp_lut` at `:2635` — both prefix memcmps untouched; +840 B reconciles field-by-field.
- **388 cyc/CCK and 58 % in-window**, re-derived from the R0443 log and cross-checked against the log's own additive arithmetic and the display geometry.
- **The instrument**: R-PO absent from profile builds; `none` model-only; identical guest and CCK on both arms; 1 unit = 0.83 %; `wall_ms`/`steps`/`cck` printed per run.
- **The base commit**: `3e5f10c5` is the merge base, contains R0445 (`eb883876`), and main's `src/`, `include/`, `tests/` and `CMakeLists.txt` are byte-identical to it today.
- **The exclusion argument for check 18** and **`sample()`'s coverage of all 24 goldens** — both re-derived from the code, both correct.

---

## 7. Citations checked

| Claim | Source | Result |
|---|---|---|
| `den:window` 204.3 (30.66 %), `den:border` 94.9 (5.84 %), `den:vclosed` 78.4 (3.63 %), den total ~40.1 % | `03-R0443_pmu_busyreal.log:17-19` | **OK** |
| Percentages are contribution-to-run; budget ≈ 388 cyc/CCK; 58 % in window | same log `:24-25`; re-derived | **OK — verified independently** |
| One A72 unit ≈ 0.8–0.9 % at ~115–125 | `guest.c:394` | **OK** |
| "the threshold below is ≈ 4 units" | arithmetic over 115–125 | **WRONG** — 4.03–4.375; four units never clears 3.5 % (B1) |
| `none` = model-only busy_real, several per boot, no wraps in either arm | `main.c:963, 1015-1067` | **OK**, and the count is **six** |
| Three direct writers of Denise inputs outside the model | re-run over all tracked `*.c/*.h` | **OK — exactly three** |
| F-DD2's line numbers for the two harnesses (`:132/:166/:168`, `:36/:104/:122`) | the files | **WRONG** — `:211/:245/:247`, `:60/:128/:146` (C8) |
| Neither harness ever ticks a chipset (directly or indirectly) | both files, full `am_*` call list | **OK — verified** |
| `releases/*/tests/host` is live, CMake-enrolled code | `CMakeLists.txt:1096, 1103` | **OK** |
| Sync sweep 42 / 35 / 17 / 14 / 1 | re-run alias-aware | **35/17/14/1 OK**; 42 = **41 or 51** (C5) |
| All 24 goldens pass through `sample()`; one sync at its head covers them and the invariants | `test_denise_quiescence.c:1577-1621, 1685, 1705` | **OK — verified** |
| 24 `denise_state_*` goldens; `tests/machine/frozen/` = 24 MB | filesystem | **OK** |
| 49 landings; header comment now 49 | `am_chipset.h@c5449e66` | **OK** (findings §9 still 57 — M8) |
| `sizeof` 1,320,176 = 1,319,336 + 840; `am_chipset_t` 8,376 → 9,216 | field layout | **OK** (9,216 − 8,376 = 840) |
| Fields after `den_hist`; both prefix memcmps untouched | `am_chipset.h:2619/2635`; `:918`, `:1251` | **OK** |
| ADR-0042 (G)'s five objections, each answered | `0042:424-432` | **OK** |
| CLXDAT is the only pipeline output a program can read; const path rejects it | `test_denise_collisions.c:917-926`; `am_memory.c:440-473` | **OK — verified** |
| RTF-3 1.15×; busy+output 1.18× (R0442 Boot 1); R0445 ~4 % | state file `:29, :26-28`; `:30` | **OK** |
| R0439: 194.0 → 218.2, run ~5 % slower | ADR-0042 (J); state file | **OK** |
| Host +7.0 % / +8.1 % / +43 %; coverage 36.8/41.9/100 %; oracle identical at 8 M steps | `findings.md` §9–§10 (research branch) | **OK**, labelled |
| `research/Denise_Cost/report.md`, `findings.md §9–§10` | not on main or this branch | **OK only on `research/denise-s2-defer`** (M6) |
| Base = main `3e5f10c5`, R0445 included; arms differ by the spike alone | `git merge-base`, `git diff 3e5f10c5 main` | **OK** for the commits; the guest swap is not in git (M9) |
| Image sizes/sha256 (518,472 `3c6d3c5b`; 522,600 `5eff1e00`; 530,076 `e2511f32`) | Francesco's staging | **NOT CHECKED** |
| CLAUDE.md M7 corrected on main | `CLAUDE.md:185` | **DONE** |

---

## 8. Gate 3 model judgement

**Concur: Gate 3 by `gate-new-mechanism-implementation` (Opus).** The trigger holds independently of Gate 0's finding — a new mechanism, new machine state, two extractions that must land without disturbing four ratified single-site invariants, and a check-script delta across 3/5/6/12/15/16/17/18. `model: fable` is **not** indicated: the Machine Timing design-phase override is closed and its own scope boundary excluded Gate 3 explicitly.

Five items the Gate 3 brief must carry, because Gate 1 still under-names them: (i) **check 12's sed whitelist** (C1) and **check 3's own whitelist, `den_flush` not `den_load_words`** (C2); (ii) check 18's population restricted to `*.c`/`*.h` and its `AM_*_SELFTEST` pattern anchored (C3); (iii) the **eight direct reads** in `test_denise_quiescence.c` alongside the `sample()` sync and the predicate wrapper (C4); (iv) `den_emit` keeps `den_hold = rgb` outside the bound guard (C6); (v) `am_ep_den_class`'s disposition once the `#else` branch goes (M2).

---

## 9. What Francesco has to decide

1. **Whether a fourth Gate 2 attempt is the right instrument.** My verdict is FAIL on B1, and B1 is one paragraph. But the design has now been independently re-derived sound three times by three blind reviews, and every FAIL has been artefact accounting. Ratifying with **B1 as a hard pre-boot condition** — the D5 paragraph rewritten and re-read by you before the reading, C1–C9 applied at Gate 3 — is a defensible alternative to another round, and it is your call, not mine.
2. **The A72 metric, before the boot.** My recommendation: read `wall_ms` (median of the boot's six `none` runs; spike ≥ 3.5 % lower), keep the integer ratio as corroboration, and carry R0442's validity criterion (`none` flat ±1, `throttled = 0x0`) plus the `steps`/`cck` identical-workload check. That removes the quantisation, the undefined median and the "4 units" contradiction in one stroke, at no extra boot.
3. **The 3.5 % itself**, on ADR-0053 D4's terms — your number to confirm at ratification and unmovable after the reading. Confirm it against corrected arithmetic: in integer-ratio terms it is **≥ 5 units** at any base in 115–125, never 4.
4. **Check 18's two exclusions and the log arrays' reset exemption** (C3, C7). Both are structural-invariant decisions under §6.3: one exempts two files from a new check, the other exempts two new D1-class arrays from check 5's own rule against the project's standing rendering precedent. Neither is an implementation detail.
5. **Already reserved to you by D5, unchanged:** if the helper form comes in under +5 % busy_real, the choice between the prototype's duplicated loop — which breaks check 11 and evades check 8 — and not shipping.

**Recommendation, not an approval (Gate 2 approval is yours — Manifest §6.3, Roadmap §3): FAIL; B1 must be settled before the target reading, and C1–C9 before Gate 3.** The architecture is sound and, on everything I could re-derive independently, exact. What fails again is one paragraph of metrology and, in the check delta, one more instance of the pattern the last two attempts named: a check specified in the ADR that cannot pass as written.

---

**Files referenced (absolute):**
- `/home/francesco/projects/Aminds/docs/adr/0054-denise-deferred-quiet-run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/R0446_Denise_Deferred_Quiet_Run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_review_attempt1.md`, `.../gate2_review_attempt2.md`
- `/home/francesco/projects/Aminds/tests/check_denise_structure.sh` (`:269-279`, `:303-321`, `:345-348`, `:399-401`, `:415-441` incl. `:420`, `:481-529` incl. `:494`, `:545-568` incl. `:563`)
- `/home/francesco/projects/Aminds/tests/machine/test_denise_quiescence.c` (`:374-391`, `:432/:442`, `:514-533`, `:1577-1621`, `:1685`, `:1705`, `:1840-1854`, `:1968-1978`, `:2036`, `:2080`)
- `/home/francesco/projects/Aminds/tests/machine/test_denise_collisions.c` (`:231`, `:917-926`, `:1008-1016`, `:1245-1251`, `:1309`, `:1359-1363`)
- `/home/francesco/projects/Aminds/tests/machine/test_denise_sprites.c:2218`, `/home/francesco/projects/Aminds/tests/machine/test_denise_playfield.c:1969`
- `/home/francesco/projects/Aminds/tests/machine/test_timing_master_clock.c` (`:212`, `:846`, `:918`)
- `/home/francesco/projects/Aminds/tests/machine/test_interlace_timing.c:1269`
- `/home/francesco/projects/Aminds/releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (`:75`, `:211`, `:245-247`)
- `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c` (`:27`, `:60`, `:128`, `:146`)
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (`:1715-1740`, `:8293-8299`, `:8330-8360`)
- `/home/francesco/projects/Aminds/include/aminds/am_chipset.h` (`:2619`, `:2635`)
- `/home/francesco/projects/Aminds/src/machine/am_memory.c` (`:440-478`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c` (`:963`, `:1015-1067`, `:1203`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c` (`:298-395`, esp. `:384-394`)
- `/home/francesco/projects/Aminds/include/aminds/am_engine_profile.h:124-128`
- `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log`
- `/home/francesco/projects/Aminds/releases/R0442_Display_Colour_LUT/tests/target/01-R0442_target.log:11-13`
- `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md` (`:30`, `:697`, `:698`)
- `/home/francesco/projects/Aminds/CMakeLists.txt` (`:1096`, `:1103`, `:2397-2424`)
- `/home/francesco/projects/Aminds/CLAUDE.md:185`
