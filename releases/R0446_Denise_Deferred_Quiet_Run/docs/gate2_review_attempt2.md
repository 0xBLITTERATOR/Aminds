# Gate 2 — Architecture Review, R0446 (Denise deferred + quiet run) — ATTEMPT 2 (BLIND)

**Reviewer:** `gate-architecture-review` subagent, **model Opus (`claude-opus-5[1m]`)**, effort as invoked (Max). Recorded per the no-silent-escalation rule (`CONCURRENT_RELEASE_PROTOCOL.md` r14): this Gate sits **outside** the Machine Timing design phase (closed 2026-08-24), so the frontmatter default Opus applies and no `model: fable` override was called for. Settings actually read: `/home/francesco/projects/Aminds/.claude/settings.json` — a `permissions` block, **no model pin**; `~/.claude/settings.json` — `"model": "claude-fable-5-1[1m]"` (session level), **no `effortLevel` key** (see M7, still open).

**Under review:** ADR-0054 (PROPOSED), the R0446 Release Document, `docs/research_gate0.md` (F-DD1…F-DD8), against `research/Denise_Cost/findings.md` §3/§9/§10 and `report.md`. Prototype inspected on `research/denise-s2-defer` @ `22d31e9c`; tree inspected on `release/r0446-denise-deferred-quiet-run` (= main @ `159422df` + the release docs). I had no part in the drafting or in attempt 1. **No file modified.** Every sweep below was re-run by me from the stated criterion, not read off the record.

---

## 0. What is genuinely new; boundaries; §7.3; ADR necessity

Genuinely new (Gate 0's finding, not re-litigated): **an observation contract** — Denise's per-clock work may execute later than its colour clock, bounded by five flush points; **new machine state** (a pending run + a per-line landing log, +840 B); **a public mutating hook** (`am_chipset_denise_sync`) whose only callers are outside the model; and **the re-decision of a ratified single-site invariant** (check 12).

| Boundary | Touched | My reading |
|---|---|---|
| §14.2 Layer Responsibility | No | The mechanism is entirely inside `src/machine/am_chipset.c`. |
| §14.3 No Leakage | No | Alternative (G) (sync inside the `const` accessor) is correctly rejected; `am_bus.c:135-147` still reads a recorded fact after the tick (verified). |
| §14.4 HAL boundaries | `sizeof` + the research instrument | Both now inside D6's bounds. **But** the public `am_chipset_denise_sync` is callable from `src/hal` and nothing forbids it (Condition C4). |
| §15.6 State Ownership | Yes, correctly | The run is Denise-owned and declared after `den_hist`, so `test_timing_master_clock.c:918`'s `offsetof(am_chipset_t, den_hist)` prefix memcmp is untouched (verified at the assertion). |
| §16.2 Component Isolation | Yes | `den_flush` executes inside `bpl_tick`, `cop_tick`→`custom_write`, `spr_tick`→`custom_write`, the CLXDAT read path and `am_chipset_tick`. I re-verified no re-entrancy: nothing in the replay calls `custom_write`, and nothing after the den slot in `am_chipset_tick` (lines 9022–9094) reads Denise state. |
| §16.3 No Hidden Coupling | Yes, now named | D1 names the engine-order coupling and the once-per-CCK/hpos-order coupling. Two *new* couplings introduced by the revisions are still unnamed: the check-18 exclusion for white-box harnesses, and the DEN/DENCOL wrap asymmetry that the A72 comparator inherits (B1, B3). |

**§7.3:** correctly ordered. Fidelity first (bit-identical at every observable instant, with a real oracle); Architectural Correctness above Performance is chosen explicitly in (D)/D3 with the trade reserved to Francesco; Maintainability remains the thin edge (the check deltas are still under-specified — C2, C3, C5); Reproducibility is sound in shape; Performance is properly last and gated twice.

**A new ADR is required and ADR-0054 is the right vehicle.** No prior release has made Denise's execution instant differ from its colour clock or exposed a model-mutating hook for observers; the nearest precedents (ADR-0042 (J)/R0439, ADR-0042 (G), ADR-0053) are all within-clock restructurings. Concur with the ADR's own framing.

---

## 1. Verdict

**FAIL** — three BLOCKING findings, all of them *new*, none of them a design fault. I re-derived the exactness argument independently once more and it holds (§6); the mechanism is sound and the measured host gain is credible.

The three blocking findings are the **second-order recurrence of attempt 1's own B1 and B2**: the two sweeps were corrected at the instances attempt 1 named, but neither was re-run as a *method*. One layer out, both are wrong again — the writer sweep still excludes a live part of the tree (`releases/*/tests/host`, which CMake enrols), and the observer sweep's newly-stated criterion is blind to the dominant idiom (`const am_chipset_t *c = &m->chipset`) in the very suite that owns ADR-0042's goldens. The third is the A72 metrology: the run and the derivation are now right, but the bias term and the resolution figure are numerically wrong, one of them by ~1.7× on a quantity taken from the wrong column of the R0443 log.

Remediation for all three is one sweep, one arithmetic correction and text. A re-attempt should be quick.

---

## 2. Closure of attempt 1's findings

| # | Status | Evidence |
|---|---|---|
| **B1** contract precondition | **PARTIALLY** | Contract scoped correctly (`ADR-0054` D1, l.83–95); `check 18` added (l.232–235); the one live-machine writer named and routed (`research_gate0.md` F-DD2, l.49–58). **But** the "tree-wide" sweep excluded `releases/`; two more direct writers exist and check 18 is unpassable as written — **new B1 below**. |
| **B2** sync sweep counts | **PARTIALLY** | Criterion now stated and the counts reproduce **exactly** under it (I re-ran it: 35/17/14/8/1). **But** the criterion itself misses pointer-alias reads — **new B2 below**. |
| **B3** A72 metric | **PARTIALLY** | (a) run named — **CLOSED**: `cal` is the right comparator (`am_engine_profile.h:144-157` evaluates the class and reads the PMU only when `am_engine_prof_active == id`, so in run 0 every other slot's wrap is two inactive branch tests on both arms; `main.c:1210-1218` runs 15 slots, `cal` first, wrapping an empty interval at `am_chipset.c:8774-8775`). (c) derivation restated in its own terms with 7.0/2 = **3.5 %** and marked Francesco's to confirm — **CLOSED**. (d) identical guest/CCK stated — **CLOSED**. (b) bias *named* but **mis-derived**, and the resolution figure is the host's — **new B3 below**. |
| **C1** check 15 | **PARTIALLY** | D3 l.216–219 names the want-list. The check's *sed function whitelist* (`check_denise_structure.sh:494`) also matches only `den_load\(` and must gain `den_load_words`; as specified the check still fails. → C2. |
| **C2** check 16 replacement | **CLOSED** in substance (D3 l.220–221, "the writer list becomes `den_load_words` + `den_shift_cck`"); same whitelist caveat at `:563`. → C2. |
| **C3** `den_load_words` bound | **CLOSED** | D3 l.222–227; three sites verified in the prototype (`den_load`'s body; `den_flush`'s in-run replay; its trailing replay). Check 3's own count of `den_load(chipset)` stays 2 (regex verified). |
| **C4** instrument disposition | **PARTIALLY** | Decided in D6 (l.337–346), implemented at `1c2fad4c`/`22d31e9c`: classes per replayed clock via `am_ep_den_class_hv`, class 3 for the run, DENCOL wrap in the quiet run, `total_cck` from CHIP. `total_cck` **is** correct (`am_bus.c:96-98` — CHIP wraps `am_chipset_tick`, exactly one call per colour clock). Residual defects → C7. |
| **C5** 49 landings | **CLOSED** | D1 l.129–134. Independently re-derived from `am_chipset.c:3480-3481` and `:3598-3618`: hires unit 4, `start ≥ 24`, `end ≤ 220` ⇒ (220−24)/4 = **49**; lores unit 8 ⇒ (224−24)/8 = **25**. Both figures correct. (The prototype header comment still says 57 — Minor.) |
| **C6** ADR-0038 D6 producer | **CLOSED** | D3 l.209–215 licenses the second producer on the shared predicate and annotates D6 in place; D6's annotation list carries ADR-0038 D6. |
| **C7** (G)'s objections | **CLOSED** in the ADR (Alternatives, l.392–399: five objections, each answered). Gate 0 still says "six" (F-DD6 l.114–115) — Minor. |
| **C8** pin the guard/append | **CLOSED** in shape (check 17, D3 l.228–231); the pinned guard omits the third conjunct → C5. |
| **C9** host labels | **CLOSED** | `MEASURED ON QEMU/M1` in Context l.47–49, the release doc, F-DD4, F-DD7. R0445's "~4 %" in Context l.33 is still unlabelled — Minor. |
| **C10** trace oracle | **CLOSED** | D5 l.271–279: reason, size and pre-declared non-degeneracy. My assessment of the numbers is in §5 (they are safe; the binding floor is the sample count). |
| **C11** 24 goldens | **CLOSED as a count** (24 files in `tests/machine/frozen/`, 19 `MODE_REGISTER` + 5 `MODE_PROGRAM` at `test_denise_quiescence.c:1442-1490` — verified). **The reason attached to it is false** → new B2. |
| **C12** reset equivalence | **CLOSED** as an argument (D1 l.105–111); the checks it invokes do not cover the *new* fields → C3. |
| **C13** couplings | **CLOSED** | D1 l.113–123. |
| **M1** origin invariant | **CLOSED** (D1 l.134–138); matches the prototype's two guards (`den_defer_n == 0 && li == 0` at the landing; `den_defer_n == 0` at the append). |
| **M2** DENCOL in the quiet run | **CLOSED** (prototype `den_quiet_run`, `AM_ENGINE_PROF_BEGIN(DENCOL, 1u)`). |
| **M3** per-guest wording | **CLOSED** (F-DD3 l.68–70: "PER GUEST"). |
| **M4** helper allowance | **CLOSED** (D3 l.197–201 names the binding risk). |
| **M5** `sizeof` phrasing | **CLOSED** (D5 l.279–282: "the compiler's figure, recorded at Gate 3"). |
| **M6** prefix memcmp | **CLOSED** (D1 l.99–100; assertion verified at `test_timing_master_clock.c:918-919`). |
| **M7** CLAUDE.md effort claim | **NOT CLOSED** | `CLAUDE.md:185` still reads "`~/.claude/settings.json` already forces `effortLevel: max`"; the file contains `permissions`, `model`, `agentPushNotifEnabled` and no `effortLevel`. `git log -- CLAUDE.md` shows no commit since `19a2d693`; working tree clean. The brief's statement that this was "corrected on main" does not hold. |

---

## 3. BLOCKING findings (new)

### B1 — The "tree-wide" writer sweep still excludes a live part of the tree, and check 18 as specified cannot pass

F-DD2 (l.49–51) states: *"Tree-wide, the same sweep (`src`, `tests`, `research`) finds exactly ONE direct writer outside the model."* `releases/` is not in that list — and `releases/*/tests/host/*.c` is **live, enrolled code** (`CMakeLists.txt:1096, 1103, 2691-2692, 3100`).

I re-ran the sweep over every tracked `*.c/*.h/*.sh`. Three files assign a Denise input field on an `am_chipset_t`:

- `tests/machine/test_interlace_timing.c:1269` — the one the record names (live machine, real violation, correctly routed through `chip_write` at Gate 3).
- `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c:211, 245, 247` — `g_a.den_color[i]`, `g_a.bplcon0`, `g_a.bplcon2` on `static am_chipset_t g_a` (`:109`), in a white-box harness that `#include "am_chipset.c"` (`:80`).
- `releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c:60, 128, 146` — `c->clxcon`, `chip.clxcon`, same shape (`:32`).

The two harnesses are **behaviourally safe** — neither ever calls `am_chipset_tick`, so no pending run can exist — but that is a *disposition*, and the record contains none. Two consequences:

1. **Check 18, as D3 specifies it** ("no file outside `src/machine/am_chipset.c` assigns a Denise input field"), fails on both of them the moment it is written. Gate 3 would have to invent the exclusion — and an exclusion from a structural invariant is an architectural decision (§6.3), which this project has always argued *in the ADR* (check 6 carries exactly such an argued `AM_ENGINE_PROFILE` exclusion, recorded at `check_denise_structure.sh:291-302` and in the state file as a test-layer deviation).
2. A naive field-name grep also collides with unrelated code: `tests/machine/test_bitplane_dma.c:392-393, 1098-1099, 1137-1156` assigns `diwstrt`/`diwstop` **on a test-local `bpl_setup_t`**, not a chipset. Check 18 must key on the chipset object (`chipset.`/`chipset->`/an `am_chipset_t` operand), not on the field names alone.

**Why blocking.** This is the same defect as attempt 1's B1 one layer out: the sweep's *scope* was corrected for the instance named, not re-derived. The standing blast-radius rule is that the whole repository is swept and every hit dispositioned, never enumerated from knowledge.

**Bounded remediation.** Re-run the writer sweep over `src`, `tests`, `tools`, `research` **and `releases`**; disposition all three files (one fix, two argued exclusions: "a chipset that is never ticked carries no pending run"); restate check 18 with its object-keyed criterion and its whitelist, in check 6's idiom.

### B2 — The observer sweep's criterion is blind to pointer aliases, and D4's claim about the five `MODE_PROGRAM` goldens is false

The criterion D4 states (l.243–246) counts source lines reading pipeline state **through `chipset.`**. Under it the counts reproduce exactly (I re-ran it: 35/17/14/8/1). But `test_denise_quiescence.c` — the suite that owns ADR-0042 D4/D5's goldens — does not use that idiom:

- `:1580-1584` — `const am_chipset_t *c = &g_m.chipset; int pf = pf_quiet(c); ... oracle_spr_quiet(c);` inside `sample()`, the function that records **and** asserts the safety/liveness invariants;
- `:516` — `format_clock_record()`: `const am_chipset_t *c = &m->chipset;` then `c->clxdat, c->den_hold, c->den_units, c->den_out, c->den_sr_left, c->spr_out[], c->spr_sr_left[]`;
- `:374-391, :432, :442` — the four quiescence helpers read `c->den_sr_left, c->den_out, c->den_hist[], c->spr_sr_left[], c->spr_out[], c->den_pf_quiet, c->den_spr_quiet` through the same alias;
- **20** call sites of the form `pf_quiet(&g_m.chipset)` / `spr_quiet(&g_m.chipset)` (comment-stripped count), e.g. `:1826, 1866, 1906, 1928, 2061, 2118, 2189`.

None of these is in the "8". Under deferral they are exactly the affected observations: `den_pf_quiet` is cleared inside the load body, and the plane-1 landing is now **logged, not executed**, so an assertion like `:1928` — `CHECK(elapse1(&g_m) && !pf_quiet(&g_m.chipset), ...)` — observes the flag one flush too early.

Worse, the correction attempt 1 asked for (C11) was applied with a false reason. D4 l.256–261 says the five `MODE_PROGRAM` scenarios *"reproduce through the publication path with no sync at all — that reproduction is the proof that every inter-tick value the goldens fix is unchanged."* The runner says otherwise:

- `:1685` — MODE_PROGRAM calls `sample(sc, r, out, golden, 1)`;
- `:1613-1619` — `sample()` emits the line record **and then, unconditionally, `format_clock_record`** — the same per-clock quantities the nineteen record;
- `:1672-1689` — the sampling instant is reached by `advance_one()` = `am_machine_step` (`:1316-1322`), i.e. **instruction granularity**, so hpos is arbitrary and a pending run is live.

So all **twenty-four** scenarios record per-clock state at mid-line instants and all twenty-four need the sync; the five are not a control group, and the sentence that calls their reproduction "the proof" is unsupported. (The remediation is small — one sync at the head of `sample()` covers every scenario and every invariant check — but the ADR's stated bound and its stated proof are both wrong, and a Gate 3 that follows the text literally will produce five failing goldens and face the temptation alternative (E) exists to forbid.)

**Bounded remediation.** Extend the criterion to reads through an alias (`->` forms and helper parameters of type `const am_chipset_t *`), re-run it over `tests/` and `releases/*/tests/`, restate the counts; correct D4/F-DD6/C11's resolution to "all twenty-four record per-clock state; one sync at the head of `sample()`"; and say what actually proves the goldens' claim (the per-clock records reproduce *after* a sync, and sync is observationally neutral — which D1 l.101–103 already argues correctly).

### B3 — The A72 gate's bias term and resolution figure are numerically wrong

The run and the derivation are now right. Two numbers attached to them are not.

**(i) The bias undercounts the wraps by 5× and uses a per-CCK budget that is ~1.7× too large.** D5 l.302–306: *"the spike arm executes fewer inactive wrap tests per colour clock … ≤ 2 branch tests × ~37 % of clocks against a ~664 cyc/CCK budget, i.e. < 0.5 % … the threshold is seven times that."*

- The DEN wrap (`am_chipset.c:9019-9021`) is one pair per clock — 2 tests. But the **DENCOL wrap sits inside the per-period loop** (`:8252-8254`) and `den_collide` is called unconditionally for all four periods, quiet clocks included. A quiet clock therefore costs the base arm **10** inactive tests (2 + 4×2); the spike arm pays 4 for the *whole run*. The count is 10, not 2 — and D6 knows the DENCOL wrap exists, because it puts one in the quiet run.
- **664 cyc/CCK is not the budget.** It is `204.3 / 0.3066`, which conflates `net_cyc/CCK` with `contrib_%run`. The parenthesised percentages in `releases/R0443…/tests/target/03-R0443_pmu_busyreal.log:17-19` are the **contribution-to-run** column, not `%ofCCK` — proved by the log's own arithmetic two lines down (`5.463 % + 5.84 % = 11.301 %`, and `border_pct_m` is assigned from `pct_m` at `main.c:1281-1283`), and by the three DEN classes summing to 40.13 %, not 100 %. Solving the three contributions for a common budget gives **≈ 388 cyc/CCK** with an in-window clock share of 58 % — which matches the display geometry (0.82 vertical × 0.70 horizontal ≈ 0.58) and matches R0439's measured profile ratio of 1.14× (388 cyc/CCK at 1.5 GHz = 3.87 M CCK/s = 1.09×). 
- Recomputed: 10 tests × ~0.5–1.5 cyc × 36.8 % of clocks ÷ 388 = **0.5 %–1.4 %** in the spike's favour, i.e. up to 40 % of the 3.5 % threshold, not "one seventh" of it. There is an offsetting term the ADR does not claim: the `cal` wrap's ~9 cyc/CCK, present in both arms, dilutes the measured gain by ~2 % *relative*. Both terms belong in the record, with signs.

**(ii) The resolution figure is the host's, not the target's.** D5 l.306: *"`ratio=` is an integer ×100 (resolution ≈ 0.13 % at 755)."* 755 is the QEMU/M1 busy_real figure. On the A72 the profile-build ratio is ~109–114 (R0439's own capture), so one integer unit is **≈ 0.9 %**, and the 3.5 % gate is ~4 units wide, with the bias worth ~1 unit. That is workable — but it is a different metrology from the one stated, and it is the same class of error as attempt 1's B3: a number carried across from a context where it does not apply.

**Why blocking.** Under the condition-trigger discipline a pre-declared numeric go/no-go must be unambiguous *before* the reading, and this reading consumes the project's scarcest resource. After the boot, any correction to the bias or the resolution is a rationalisation.

**Bounded remediation.** (a) Recount the wraps (2 DEN + 8 DENCOL per quiet clock) and re-derive against ≈ 388 cyc/CCK, showing the arithmetic; state both bias terms with signs. (b) Replace the resolution figure with the target's (~0.9 % per unit at ratio ≈ 110) and state the threshold in units as well as per cent. (c) **Consider removing the bias entirely instead of bounding it:** `main.c:1015-1024` prints model-only busy_real ratios (`n0…n5`) in the ordinary, non-profile boot. A base/spike pair built **without** `AMINDS_ENGINE_PROFILE` has no wraps in either arm, gives repeated readings rather than one, and costs the same two boots. It needs two images built rather than one, since the staged base is a profile build — Francesco's call, but it is strictly the cleaner instrument for a whole-run comparison, and D5 does not consider it.

---

## 4. Conditions (before ratification)

**C1 — Extend check 5 (or 17) to the new machine state.** D1 l.105–111 argues reset-drop equivalence and says "checks 5/9/13/15 now guard that equivalence". They guard the *old* fields: `check_denise_structure.sh:269-279` enumerates a fixed list that does not contain `den_defer_n/hpos0/vpos/nload/load_idx[]/load_dat[]`. New machine state with no reset-line guard is exactly what ADR-0042 D1's precedent added check 5 for. Add the six fields to the list and name it in D6.

**C2 — The check amendments are two edits each, not one.** For check 15 the *sed function whitelist* at `:494` matches `den_load\(` and will not match `den_load_words(`; for check 16 the same at `:563`. As the ADR specifies them (want-list only), both checks still fail. Name both edits, and check 3's own whitelist for the new `den_load_words` clause.

**C3 — Pin `am_chipset_denise_sync`'s absence from `src/`.** D4 asserts "the model never calls it". Nothing enforces it, and the hook is a public mutating entry point in the shipped header that `src/hal` can reach — the §14.2/§14.4 hazard this release actually creates. One clause in check 17 ("no caller in `src/`") makes it enforced rather than remembered, which is check 18's own stated rationale.

**C4 — Check 17's quiet-run guard must carry its third conjunct.** D3 l.228–231 pins `den_pf_quiet != 0 && den_spr_quiet != 0`; the prototype's guard is `… && next_load > k`, and *that* conjunct is what makes "no landing inside the run" true — the load-bearing half of D2's equivalence. Also restate "on the same line" in the script's real idiom: within `den_flush`'s body, the ordered token sequence (`den_quiet_run` preceded within *n* lines by both flags) or, cleaner, an ordered-sequence assertion over `am_chipset_tick`'s body (`den_flush`, `den_tick`, `den_defer_n++`) for the append's placement — both are expressible in checks 1/12's idiom.

**C5 — D5's failure branch is under-specified.** "The prototype's own loop (with check 17 pinning it)" is not cost-free structurally: the prototype writes `chipset->den_hold = rgb` a second time (check 11 at `:399-401` counts sites and would **fail**), and it writes the three buffers through pointer aliases (`line[i]`, `code[i]`, `spr[i]`), which **evades** check 8's `chipset->den_spr[..][..] =` regex rather than re-deciding it. If that branch is ever taken, say which invariants are re-decided and how — an evaded check is worse than an amended one.

**C6 — Add the R0446 row to the live register.** Two target readings are pending with an owner (Francesco's boot) and a pre-declared withdrawal trigger; `CUSTOM_CHIPSET_MILESTONE_STATE.md` contains no R0446 row. The standing rule is that every residual and pre-declared trigger lives in the register with owner and trigger, not only in the release document.

**C7 — Say what the preserved instrument does and does not preserve.** D6 l.337–346 claims `den:vclosed/border/window` "keep meaning what they meant". Two qualifications are needed, both checkable in the arm image at `22d31e9c`:
- The **population changes**: under deferral the quiet clocks leave classes 0–2 for class 3, so `den:vclosed`/`den:border` measure only the non-quiet residue. The classifier is the same; the time series has a break. Pre-R0446 captures are not comparable, which matters for every subsequent Gate 4 that uses this instrument.
- **Class 3's columns mislabel runs as clocks.** `frac_m = calls/total_cck` (`main.c:1275-1276`) prints a "%ofCCK" that is runs-per-CCK (≈ 0.45 % where the clock share is 36.8 %), and `net_cyc/CCK` for class 3 is cycles per *run*. `k_percall` is per slot, not per class, so it cannot suppress them. D6 promises "its clock count reported beside it" — the arm image does not implement that (the clock counter lives only under the separate `AM_RESEARCH_DENISE_DEFER_STATS` knob, absent from the image). Either implement it or state that the column is not to be read.

---

## 5. Minor

**M1** — The prototype's header comment still says "64 ≥ the 57 landings a hires line can carry" (`include/aminds/am_chipset.h`, research branch); the ADR now says 49. Gate 3's text must follow the ADR.

**M2** — The prototype's tick site still carries the *rejected* rationale of alternative (H): `/* the per-class DEN wrap cannot measure a deferred call … */ (void)&am_ep_den_class;`, immediately above the code that now does measure it. Stale in the artifact the arm image was built from.

**M3** — F-DD6 l.114–115 still says "(G)'s six objections"; the ADR lists five, each answered. Reconcile.

**M4** — F-DD1 cites `am_bus.c:135-148`; the block is 135–147 (D1 has it right).

**M5** — The ADR header amends "ADR-0038 D4/D5/D6/D8"; D6's annotation list has "ADR-0038 D4/D6/D8" (D5 = check 8, touched by `den_emit`). Reconcile.

**M6** — Context l.33 "R0445 shipped ~4 % on the model side" is unlabelled; every other host figure now carries `MEASURED ON QEMU/M1`.

**M7** — The release document's Completion criteria says "checks 17/17"; there are eighteen (D5 says "the eighteen structural checks").

**M8** — `main.c:1203` still announces "Fourteen busy-guest runs" where the loop runs `AM_ENGINE_PROF_COUNT` = 15 (pre-existing, not this release's; D5's "fifteen" is correct).

**M9** — On the trace goldens' floors (asked explicitly): they are **safe**, and the binding one is not the one it looks like. At 2,000,000 steps ≈ 2.8 s Amiga ≈ 141 frames, the research's 8 M-step figures scale to ≈ 44,169 lines (floor 40,000 — 9 % headroom) and, at period 997, to a maximum of 2,006 samples (floor 2,000 — 0.3 % headroom: *this* is the floor that actually detects an early-stopping guest). "≥ 300 distinct line hashes" is safe but nearly vacuous: the line hash covers `vpos`, so a PAL field alone supplies ~312 distinct values — which is why the 8 M figures are 377/547/**313** and why rulez, a display-less guest, still reaches 313. Say what it is testing (that a full field was published), not "content variety".

---

## 6. Verified sound (re-derived or re-run independently)

- **Ordering and the flush points.** `am_chipset_tick`'s engine order and the append site (`else` of `hpos == 0`); the landing log is taken **after** `chipset->bpl_dat[plane-1] = word` (research branch, `bpl_tick`), so the snapshot carries the just-fetched word; a same-clock Copper BPL1DAT MOVE flushes and replays the logged landing first, the order the real clock has; a mid-tick flush with `n == 0, nl == 1` applies the landing through the trailing loop and leaves the origin correct for the subsequent append.
- **Nothing observes Denise after the den slot.** Lines 9022–9094 of `am_chipset_tick` contain no read of `den_*`/`clxdat`/`spr_*`.
- **No strobe writes a Denise input.** `am_chipset_custom_strobe` handles COPJMP1/2 only.
- **The display path.** `am_bus.c:96-98` (CHIP wrap, one call per CCK — which is what makes `total_cck` from CHIP correct) and `:135-147` (hook after the tick, at `hpos == 0`, guarded on `units > 0`).
- **The 49-landing bound**, re-derived from `AM_CHIPSET_DDF_MIN/MAX` and the clamp at `:3598-3618`; and the log's index/`hpos0` widths are safe for a 228-clock line (`uint8_t` ≤ 227).
- **The quiet run's window formula** `any_in ⇔ vertical_open && 2h < hstop && 2(h+cnt) > hstart` is exact for the contiguous period set `p = 2·hpos + (q ≥ 2)`, including odd `hstart` and a run ending on the edge, and cannot degenerate (`hstart ≤ 255 < 256 ≤ hstop` by construction).
- **Flag constancy across a run** (`den_pf_quiet` cleared only in the load body, re-tested before each replayed clock; `den_spr_quiet` set only at the end of the `hpos == 0` tick, which under deferral runs immediately).
- **Reset drop equivalence**, and the `sizeof`/offset placement after `den_hist` against `test_timing_master_clock.c:918-919`.
- **The sync sweep's stated criterion reproduces exactly** (35/17/14/8/1) — its counts are right; its *reach* is not (B2).
- **`cal` is the right comparator** (`am_engine_profile.h:144-157`, `main.c:1210-1218`), and excluding the `den`/`dncol` runs is correct.
- **The 24/19/5 golden split**, the 24 MB `tests/machine/frozen/` context, and the Boot-3 class figures.

---

## 7. Citations checked

| Claim | Source | Result |
|---|---|---|
| `den:window` 204.3 (30.66 %), `den:border` 94.9 (5.84 %), `den:vclosed` 78.4 (3.63 %), den total ~40.1 % | `releases/R0443…/tests/target/03-R0443_pmu_busyreal.log:17-19` | **OK** — but these are `contrib_%run`, not `%ofCCK` (see B3) |
| "~664 cyc/CCK budget" | derived from the same log | **WRONG** — ≈ 388 (B3) |
| "resolution ≈ 0.13 % at 755" for the A72 reading | host figure | **WRONG for the target** — ≈ 0.9 %/unit (B3) |
| "≤ 2 branch tests" of instrumentation asymmetry | `am_chipset.c:8252-8254`, `:9019-9021` | **WRONG** — 10 per quiet clock (B3) |
| `am_bus.c` display hook after the tick | `am_bus.c:135-147` | **OK** (F-DD1's "135-148" off by one) |
| `test_timing_master_clock.c:918` prefix memcmp | verified at the assertion (`offsetof(am_chipset_t, den_hist)`) | **OK** |
| 49 landings from `AM_CHIPSET_DDF_MIN/MAX` + hires unit | `am_chipset.c:3480-3481, 3598-3618` | **OK — re-derived** (lores 25 also correct) |
| `sizeof(am_machine_t)` 1,320,176 = 1,319,336 + 840; `am_chipset_t` 8,376 → 9,216 | prototype `_Static_assert` (`main.c:140`); field layout | **OK** (field-by-field 838 B + alignment = 840) |
| 24 `denise_state_*` goldens; 19 `MODE_REGISTER` + 5 `MODE_PROGRAM` | `tests/machine/frozen/`, `test_denise_quiescence.c:1442-1490` | **OK as a count**; the *reason* attached is **WRONG** (B2) |
| Sync sweep 35 / 17 / 14 / 8 / 1 | re-run with the stated criterion | **OK** — criterion under-reaches (B2) |
| "Tree-wide … exactly ONE direct writer outside the model" | re-run over all tracked sources incl. `releases/` | **WRONG** — three (B1) |
| R0439: `den:window` 194.0 → 218.2, run ~5 % slower | ADR-0042 (J); state file ("ratio 114 → 109") | **OK** |
| Host +7.0 % (7.55× → 8.12×), +8.1 %, +43 %; coverage 36.8/41.9/100 %; mean run 209 | `findings.md` §9–§10 | **OK**, labelled |
| Oracle identical, 8 M steps/guest, 176,675 lines, 8,024 samples, 377/547/313 hashes | `findings.md` §9 | **OK** |
| busy/busy_real 134,784,170 CCK; rulez 134,782,603 | state file / guests | **OK** |
| Base arm `kernel8-E-r0445-arm.img` 527,340 b `26f6f75d…` | state file (commit `3e5f10c5`) | **OK** |
| Spike arm 529,900 b sha `0071b5a3…` @ research `22d31e9c` | not in the repository (Francesco's staging) | **NOT CHECKED** |
| CLAUDE.md M7 "corrected on main" | `CLAUDE.md:185`; `git log -- CLAUDE.md` | **NOT DONE** |

---

## 8. Gate 3 model judgement

**Concur: Gate 3 by `gate-new-mechanism-implementation` (Opus).** The trigger holds independently of Gate 0's finding — a new mechanism (`den_flush`/`den_quiet_run`/the log), new machine state, two extractions that must land without disturbing four ratified single-site invariants, and a check-script delta across 3/5/6/12/15/16/17/18. `model: fable` is **not** indicated: the Machine Timing design-phase override is closed and its scope boundary excluded Gate 3 explicitly.

Three instructions the Gate 3 brief should carry, because Gate 1 still under-names them: (i) the **exact** check delta including **check 5** (C1) and the sed-whitelist edits (C2); (ii) the single sync at the head of `test_denise_quiescence.c`'s `sample()` covering all twenty-four scenarios and the invariant assertions (B2); (iii) check 18's object-keyed criterion and its two argued exclusions (B1).

---

## 9. What Francesco has to decide

1. **Send R0446 back to Gate 0/1 for B1–B3 (my recommendation), or ratify with them as conditions.** B1 and B2 are sweep defects and belong upstream of the ADR; B3 must be settled before the boot, because after the reading any change to the bias or the resolution is a rationalisation. None of the three touches the design: the mechanism is exact, and I re-derived that independently again.
2. **The A72 instrument.** Either keep the `cal`-run comparator with a corrected bias (0.5–1.4 % in the spike's favour, ~1.5 units of a ~113-unit ratio) — or drop the instrument from both arms and read the ordinary boot's model-only busy_real ratios (`main.c:1015-1024`), which removes the bias entirely and gives repeated readings for the same two boots, at the cost of building two fresh images. This is a metrology choice, and it is yours before the session, not after.
3. **The 3.5 % threshold**, on ADR-0053 D4's terms: your number to confirm at ratification, unmovable after the reading — now to be confirmed against the corrected arithmetic and stated in integer units as well as per cent.
4. **Check 18's exclusions** (B1): whether `test_denise_hoists` and `test_collision_lut` are excluded by argued whitelist, as check 6 excludes the profile classifiers, or whether the check is re-scoped to chipsets that are ticked. This is a structural-invariant decision under §6.3, not an implementation detail.
5. **Already reserved to you by D5, unchanged**, but now with its structural price named (C5): if the helper form comes in under +5 % busy_real, the choice between the prototype's duplicated loop — which breaks check 11 and evades check 8 — and not shipping.

**Recommendation, not an approval (Gate 2 approval is yours — Manifest §6.3, Roadmap §3): FAIL; re-attempt after B1–B3 and the conditions are applied.** The architecture is sound and, on everything I could re-derive independently, exact. What fails again is the release's own accounting of what it touches and how it will be measured — the same two sweeps and the same threshold, one layer out.

---

**Files referenced (absolute):**
- `/home/francesco/projects/Aminds/docs/adr/0054-denise-deferred-quiet-run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/R0446_Denise_Deferred_Quiet_Run.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md`
- `/home/francesco/projects/Aminds/releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_review_attempt1.md`
- `/home/francesco/projects/Aminds/tests/machine/test_denise_quiescence.c` (`:516`, `:1316-1322`, `:1580-1619`, `:1672-1689`)
- `/home/francesco/projects/Aminds/tests/check_denise_structure.sh` (`:269-279`, `:345-348`, `:399-400`, `:494`, `:563`)
- `/home/francesco/projects/Aminds/releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c` (`:80`, `:109`, `:211`, `:245-247`)
- `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c` (`:32`, `:60`, `:128`, `:146`)
- `/home/francesco/projects/Aminds/tests/machine/test_interlace_timing.c:1269`
- `/home/francesco/projects/Aminds/src/machine/am_chipset.c` (`:3480-3481`, `:3598-3618`, `:8252-8254`, `:9019-9021`)
- `/home/francesco/projects/Aminds/src/machine/am_bus.c` (`:96-98`, `:135-147`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c` (`:1015-1024`, `:1210-1218`, `:1250-1283`)
- `/home/francesco/projects/Aminds/include/aminds/am_engine_profile.h:144-157`
- `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log`
- `/home/francesco/projects/Aminds/CLAUDE.md:185`
