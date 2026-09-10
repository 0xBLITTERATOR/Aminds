# Gate 2 — Architecture Review, R0446 (Denise deferred + quiet run) — ATTEMPT 1 (BLIND)

**Reviewer:** `gate-architecture-review` subagent, **model Opus (`claude-opus-5[1m]`)**, effort Max as invoked. Recorded per the no-silent-escalation rule: this Gate is **outside** the Machine Timing design phase (closed 2026-08-24), so the frontmatter default Opus applies and no `model: fable` override was called for. Settings actually read: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `~/.claude/settings.json` carries `"model": "claude-fable-5-1[1m]"` (session-level) and **no `effortLevel` key** — CLAUDE.md's claim that the user settings "already force `effortLevel: max` globally" is not true of the file as it stands today (see M7).

**Under review:** ADR-0054 (PROPOSED), `releases/R0446_Denise_Deferred_Quiet_Run/R0446_Denise_Deferred_Quiet_Run.md`, `docs/research_gate0.md` (F-DD1…F-DD8). Prototype inspected on `research/denise-s2-defer`; main inspected at `1bf5ca75`. I did not modify any file; all builds were of exported headers in the scratchpad.

---

## 0. What is genuinely new, and which boundaries it touches

Genuinely new (Gate 0's finding, not re-litigated): **an observation contract** — Denise's per-clock work may execute later than its colour clock, bounded by five flush points; **new machine state** (a pending run + a per-line landing log, 840 bytes); **a public mutating hook** (`am_chipset_denise_sync`) that exists only for observers outside the model; and **the re-decision of a ratified single-site invariant** (check 12).

Boundaries touched, with my reading:

| Boundary | Touched? | Reading |
|---|---|---|
| §14.2 Layer Responsibility | No | Everything stays inside `src/machine/am_chipset.c`; no HAL change except the `sizeof` figure. |
| §14.3 No Leakage | No | Alternative (G) — a sync inside the `const` accessor — is correctly rejected; publication stays at the boundary and `am_bus.c:135` still reads a recorded fact (ADR-0026 D3 discipline intact). |
| §14.4 HAL boundaries | Only the `sizeof` sites | `main.c:140` `_Static_assert`, `main.c:132`, `mmu.h:22`. **But** the ADR omits the HAL-side *instrument* consequence — see B3/C4. |
| §15.6 State Ownership | Yes, correctly | The pending run is Denise-owned, declared after `den_hist` (I verified offsets: `den_hist` 608, `den_defer_n` 980), so `test_timing_master_clock.c:918`'s prefix memcmp is unaffected. |
| §16.2 Component Isolation | Yes | `den_flush` now executes inside `bpl_tick`, `cop_tick`→`custom_write`, `spr_tick`→`custom_write` and `am_memory.c:473`'s read path. No re-entrancy (nothing in the replay calls `custom_write`). |
| §16.3 No Hidden Coupling | **Partly named** | The temporal coupling is named (D1's five points). Three sub-couplings are **not**: the log's index semantics depend on `bpl_tick` < `cop_tick` (pinned only by `check_blitter_structure.sh`, unnamed here); `hpos0 + k` depends on `am_chipset_tick` being called exactly once per CCK in hpos order; and the contract's "every input write flushes first" silently assumes no writer outside `am_chipset_custom_write` — which is false in the tree today (B1). |

**§7.3 order:** correctly applied. Fidelity first (bit-identical at every observable instant, with a real oracle); Architectural Correctness above Performance is *explicitly* chosen in alternative (D) and D3 (helpers rather than duplicated sites, with the trade reserved to Francesco). Maintainability is where the ADR is thinnest — the check-script deltas are under-enumerated (C1–C3) and the shipped profiling instrument's fate is undecided (C4). Reproducibility: goldens + trace goldens, sound in shape, weakened by an unexplained 4× reduction in oracle length (C10). Performance is properly last and gated twice.

**A new ADR is required and ADR-0054 is the right vehicle** — this is not a variation the project has already resolved. The nearest precedents (R0439/ADR-0042 (J), ADR-0042 (G), ADR-0053) are all *within-clock* restructurings; nothing before this release has made Denise's execution instant differ from its colour clock, and nothing before has exposed a model-mutating hook for observers. The ADR's own framing of that is accurate.

---

## 1. Verdict

**FAIL.**

Three blocking findings. **None is a design fault** — I re-derived the exactness argument independently and it holds (§5); the mechanism is sound and the measured gain is credible. All three are defects in what the release *states* and *bounds*, of exactly the two families the project has previously failed Gate 2 for (ADR-0053 attempt 1's B1 was a misattributed citation; ADR-0042's own attempt 1 was a mis-sited invariant). Remediation for all three is textual plus one sweep, and a re-attempt should be quick.

---

## 2. BLOCKING findings

### B1 — D1's exactness contract is falsified by the repository as it stands: a Denise input is written directly, bypassing the flush

ADR-0054 D1 states, unconditionally:

> "no Denise input can change between a deferred clock and its replay (every input write flushes first)"

and F-DD2 supports it with: "Every register above is written **only through `am_chipset_custom_write`** … or by the plane-1 landing in `bpl_tick`".

**Evidence.** F-DD2's writer sweep covered `src/` only. I ran it over the whole tree. In `src/`, F-DD2 is correct — I confirmed that `bplcon0/1/2`, `diwstrt`, `diwstop`, `clxcon`, `spr_pos/ctl/data/datb` and `den_color[]` are assigned in exactly two functions, `am_chipset_custom_write` (10 sites) and `am_chipset_reset` (38), and that `bpl_dat[]` is read only by `den_load`. But outside `src/`:

- `tests/machine/test_interlace_timing.c:1269` — `g_m.chipset.den_color[1] = 0x0000u;      /* the probe, cleared */`, executed mid-run after arbitrary `am_machine_step`s, i.e. with a pending run live.

Under the deferred engine those pending clocks replay reading the *new* COLOR01, not the value in force at their own clocks. The test happens to survive (BPU = 0 in that scenario, so `den_pf_quiet` holds and COLOR01 is never read) — **luck, not design**, and precisely the kind of silent divergence C-DN1's "recomputed every colour clock" exists to make impossible.

**Why blocking.** The release's entire justification is "bit-identical at every observable instant". Its central invariant is stated without its precondition, and the precondition is violated in the tree. A future test (or the research profiler, which D4 also blesses as a direct observer) doing the same gets wrong Denise state with no diagnostic.

**Bounded remediation.**
1. Restate D1's contract with its actual scope: *inputs written through `am_chipset_custom_write`, the plane-1 landing, and reset*; anything writing a Denise input field directly must sync first, and is outside the contract.
2. Extend the Gate 0 sweep to **writers of Denise inputs outside `src/machine/am_chipset.c`** (I found one; the sweep should disposition all hits).
3. Fix `test_interlace_timing.c:1269` (route through `chip_write`, which the same file already uses, or sync before the direct write) and name it in D6's bounds.
4. Consider pinning it: a structural check in the idiom of checks 4/14/15 that no file outside `src/machine/am_chipset.c` assigns a Denise input field. Optional but cheap, and it is the only thing that makes the contract enforceable rather than remembered.

---

### B2 — F-DD6's sync sweep is materially wrong; the release's test-layer bound is understated by roughly 6× in one suite

F-DD6 records the suites needing `am_chipset_denise_sync` before observing as: `test_denise_playfield.c` (18 sites), `test_denise_sprites.c` (13), **`test_denise_collisions.c` (6)**, `test_timing_master_clock.c` (1), `test_denise_quiescence.c` (the record). D6 uses that enumeration as the change's bound.

**Evidence.** Comment-stripped count of lines reading Denise pipeline state (`den_out|den_sr_left|den_sr|den_hist|den_hold|den_units|den_line|den_code|den_spr|den_cur|den_done_*|clxdat|spr_out|spr_sr_*`) via `chipset.`:

| suite | recorded | measured |
|---|---:|---:|
| `test_denise_playfield.c` | 18 | 17 |
| `test_denise_sprites.c` | 13 | 14 |
| **`test_denise_collisions.c`** | **6** | **35** |
| `test_timing_master_clock.c` | 1 | 1 |
| `test_denise_quiescence.c` | (the record) | 8 |

Playfield and sprites are within ±1 (a different but defensible criterion). The collisions figure is not a criterion difference — that file reads `g_m.chipset.clxdat` **directly**, not through the read-and-clear path, at :246, :266, :286, :293, :317, :520, :527, :544, :559, :567, :622, :626, :633, :641, :643, :687, :738, :786, :797, :804, :931, :941, :952, :971, :1016, :1028 — every one of which needs a sync under D4. Two are worse than a count:

- `:231` hashes the **in-progress** buffer, `m->chipset.den_line[m->chipset.den_cur][u]` — the buffer whose content is precisely what the deferral has not computed yet.
- `:1008–1016` compares `den_line`/`den_code`/`den_spr` **and** `clxdat` **between two machine instances** and asserts `same_pixels && clxdat_a != clxdat_b`. Without a sync on *both* instances, both sides are identically un-computed and the assertion's meaning inverts (it can pass vacuously or fail spuriously depending on flush timing).

**Why blocking.** The Gate 0 protocol's completeness family exists for exactly this: a per-node enumeration with dispositions, reproducible from a stated criterion. Here the criterion is unstated ("sites" of what?) and one node's count is wrong by ~6×, which understates the release's scope and misleads Gate 3's bounds.

**Bounded remediation.** State the sweep's criterion; re-run it; correct F-DD6 and D6 with the real counts and with the two structurally special cases (`:231`, `:1008–1016`) named individually, since they are not "add a sync call" but "add a sync call *to each instance*, and re-argue what the assertion means".

---

### B3 — The A72 gate's metric is wrongly derived, unnamed, and biased by an instrumentation asymmetry the arms do not share

D5 pre-declares: *"Gate 3 opens iff the spike arm's model-only busy_real `ratio=` exceeds the base arm's by ≥ 3 % (about half the host's +7 %, **in the same terms R0445's threshold uses**)"*, and for the ship reading, *"the same two-arm rule as R0445 … kept iff `ratio=` ≥ +3 %"*.

Three separate defects:

1. **"the same terms R0445's threshold uses" is false.** ADR-0053 D4's metric is **`den:window` net cyc/CCK**, a per-slot figure, with an explicit arithmetic: host whole-run −4.4 % ÷ the slot's 30.66 % run share ≈ 14 % of the slot, half ≈ **7 % of `den:window`**. ADR-0054's metric is a **whole-run** figure (`ratio=`) compared against **half a whole-run host delta**. That is a coherent construction on its own, but it is a *different* one, and 7.0 % ÷ 2 = 3.5 %, not 3 %. §7.2: the constant does not trace to the reason given for it.

2. **The run is unnamed.** `src/hal/rpi4/main.c:1209–1232` runs the guest **fifteen times**, one profiled slot each, and prints a `ratio=` for **every** run. "The spike arm's … `ratio=`" does not identify which. It matters: `AM_ENGINE_PROF_BEGIN/END` (`am_engine_profile.h:144–157`) only reads the PMU when `am_engine_prof_active == id`, so in the `den` run the **base arm pays two PMU reads per colour clock that the spike arm does not pay at all** — the spike build deletes the DEN wrap entirely (`(void)&am_ep_den_class;`). Comparing that run's `ratio=` would manufacture a large spurious "gain".

3. **Even in the other fourteen runs the arms are not instrumentally identical.** The spike arm has one fewer inactive `if (am_engine_prof_active == …)` pair per CCK. Against a ~664 cyc/CCK budget that is small (~0.3–0.6 %) but it is a **systematic bias in the favoured direction**, unbounded and unmentioned, against a 3 % threshold. And `total_cck` in the report is taken from `calls[AM_ENGINE_PROF_DEN][*]` (`main.c:1256–1258`): with the DEN wrap gone it is **0**, so the whole `%ofCCK` column of the spike arm's capture prints `0.000%` and the E1/border summary degenerates. (`chip:all` **net cyc/CCK** survives — it is a per-call figure and CHIP is one call per CCK — so F-DD8's claim about `chip:all` is correct; the `%ofCCK` claim implicit in the capture is not.)

**Why blocking.** This reading is the *next irreversible step* after ratification and it consumes Francesco's scarcest resource. Under the condition-trigger discipline a numeric go/no-go must be unambiguous **before** the reading; here it is ambiguous, its stated derivation is wrong, and it can withdraw a sound ADR on a biased number (or ship one on a flattered one).

**Bounded remediation.** In D5: (a) name the run whose `ratio=` is compared, and exclude the `den` and `dncol` runs from comparability; (b) state the instrumentation asymmetry as a named bias term and either bound it (compare the `cal` run, where both arms' wraps are all inactive and the only difference is the two deleted branch tests) or remove it (rebuild the spike arm with the DEN wrap retained around the append/flush — see C4, which must be decided anyway); (c) restate the threshold in its own terms with correct arithmetic, and mark the number as **Francesco's to confirm at ratification**, as ADR-0053 D4 explicitly did for its 7 %; (d) record that both arms run the identical guest for an identical CCK budget, and that `ratio=` is an integer ×100 (resolution ≈ 0.13 % at 755).

---

## 3. Conditions (to apply before ratification)

**C1 — Check 15 breaks, and F-DD6 says it doesn't.** The prototype moves `chipset->den_pf_quiet = 0u;` into `den_load_words`. Check 15 (`tests/check_denise_structure.sh:484–511`) requires the clear's owning function to resolve to exactly `den_load`; its sed whitelist matches `den_load\(` and will not match `den_load_words(`, so `clear_fns` becomes the whole signature line and the check **fails**. F-DD6 dispositions check 15 as "*unchanged*"; D3/D6 do not name it. Name it, update the want-list to `den_load_words`, and restate the reason — which actually gets *stronger*: the clear now sits in the callee shared by the two wrapper call sites **and** the replay.

**C2 — Check 16's amendment is a replacement, not an addition.** D3 says check 16 "gains `den_load_words` **beside** `den_load` as a writer". Check 16 compares an exact sorted function list (`:558`, `want="den_load den_shift_cck "`). Once the body moves, `den_load` writes nothing; the want-list must become `den_load_words den_shift_cck`. As written, the ADR specifies a check that fails.

**C3 — The load's call-site count is no longer bounded.** Check 3 counts `den_load(chipset)` and will still read 2 (the wrapper's own body and the forward declaration do not match the regex — I verified the pattern). But there are now **three** sites that perform a plane-1 load: `am_chipset_custom_write`'s BPL1DAT case, `bpl_tick`'s overflow fallback, and `den_flush`'s replay. ADR-0037 D6's licence was "exactly two, argued not discovered"; D3's "check 3 unchanged in count" is true of the grep and false of the constraint. Add a clause counting `den_load_words`'s call sites (3, named), or the project's first cross-engine call loses the bound that was its whole justification.

**C4 — §6.3: the shipped profiling instrument's disposition is an architectural decision left to Gate 3.** Under deferral the `den` slot no longer wraps Denise's work; the prototype simply deletes the wrap and suppresses the now-unused `am_ep_den_class` with `(void)&`. Consequences: the `den:vclosed/border/window` classes — the instrument every subsequent chipset release's Gate 4 measurement rests on, and the instrument that produced this very ADR's Context figures — stop existing; `total_cck` collapses; the E1/border summary dies. Decide it **here**: keep per-clock DEN accounting by wrapping the replayed `den_tick` inside `den_flush` (classes preserved, one extra class `den:quiet` for the run), or redefine the slot and re-source `total_cck` from a slot that is genuinely one-per-CCK. Whichever, `src/hal/rpi4/main.c` enters D6's bounds for more than the `sizeof` figure.

**C5 — The "57 landings" figure is wrong; the model's own bound is 49.** D1 and the prototype comment justify capacity 64 with "a hires line carries at most 57" (= ⌈227/4⌉, i.e. the line length ignoring DDF). The model clamps the fetch window: `AM_CHIPSET_DDF_MIN 0x18`, `AM_CHIPSET_DDF_MAX 0xD8` (`am_chipset.c:3480–3481`), `w.start ≥ 24`, `w.end = last + unit ≤ 220` (`:3597–3618`), hires unit 4, plane 1 once per unit (`:3767–3776`). Maximum landings per line = (220 − 24)/4 = **49** (lores: ≤ 25). 64 is still safe and the overflow fallback makes the constant non-load-bearing — but §7.2 asks the constant to trace to a documented reason, and this one traces to a number the model cannot produce.

**C6 — ADR-0038 D6 is amended in substance and is not in the annotation list.** ADR-0038 D6 makes `den_sprites` the one place that computes the period's `present`; ADR-0042 D3 keeps that true even in the quiet case (`den_sprites`' first statement writes `*out_present = 0` and returns `rgb` — `am_chipset.c:7172–7175`). `den_quiet_run` produces `present ≡ 0` **without** `den_sprites`. F-DD6 dispositions this only as "check 10 unchanged (calls nothing)", which preserves the call *count* and not the *producer* rule. Name ADR-0038 D6, state that the second producer is licensed because its value is derived from the same predicate (`den_spr_quiet`) that governs `den_sprites`' own early-out, and add it to D6's annotation list.

**C7 — Alternative (G)'s objections are not "each answered".** (G) (`docs/adr/0042…:424–432`) lists: a second window spelling / a third `bpl_vertical_open` caller (check 6); a fourth `den_spr` assignment (check 8); a second `den_hold` site (check 11); **a third `clxdat` writer (check 14)**; and **"a second producer of presence and collision bits against ADR-0038 D6 and ADR-0039 D3"**. ADR-0054 claims "six objections each answered in D3", but D3 answers checks 6, 8, 11 and 12 only. Check 14 *is* preserved (the quiet run routes through `den_collide` rather than ORing `clxdat` itself) — say so; the producer objection is C6 and is currently unanswered. Also reconcile the count: (G)'s text supports five or six depending on how the first is split.

**C8 — Pin the quiet run's preconditions structurally, not only in code.** Two invariants carry the whole re-decision of check 12 and are unguarded:
- `den_quiet_run` may run only with `den_pf_quiet && den_spr_quiet && next_load > k`. If a future change ever calls it otherwise, check 12's "the ordering reason is vacuous there" becomes false and the second `den_collide` site silently evaluates a stale `present`. Check 17 should assert that the one call site is guarded by both flags (the idiom of check 15's "SETTER, never a clearer").
- `den_quiet_run` implements no `hpos == 0` boundary. Its correctness rests on the append site being strictly the `else` branch of `hpos == 0` in `am_chipset_tick`. Pin that too, or a run containing hpos 0 would silently skip a line publication.

**C9 — The host numbers are unlabelled.** ADR-0053 labels its host measurements `MEASURED ON QEMU/M1` (twice); `findings.md` §9/§10 label theirs. ADR-0054, the release document and the Gate 0 record quote +7.0 % / +8.1 % / +43 % and 7.55× → 8.12× with **zero** environment labels. Add them (the standing measurement discipline, and the project's own convention).

**C10 — The trace oracle is silently weakened 4×.** The research verified identity over **8,000,000 steps per guest** (176,675 lines, 8,024 samples, 377/547/313 distinct line hashes). D5 promotes it at **2,000,000 steps** with no reason given and no non-degeneracy criterion. State the reason (host runtime / golden size), and pre-declare the coverage the shorter run must still show — minimum published lines, minimum samples, minimum distinct line hashes — otherwise a degenerate trace (e.g. a guest that stops early) reproduces trivially. Also state the golden's expected size; ~2 MB across three guests is in-family with `tests/machine/frozen/` (24 MB today) but should not be a surprise at Gate 3.

**C11 — "the nineteen `denise_state_*` goldens": there are 24.** Nineteen is the count of `MODE_REGISTER` scenarios (`test_denise_quiescence.c:1441–1479`); five more are `MODE_PROGRAM` (`lores`, `hires0`, `hires1`, `ham`, `sprmove`) and their per-line records must also reproduce (they need no sync — they read through the publication path — which is worth saying). State: *all twenty-four reproduce; the nineteen per-clock scenarios record after a sync.*

**C12 — Reset's drop-equivalence is asserted, not argued.** "Reset clears the run" is correct, but only because `am_chipset_reset` zeroes **every** field the discarded clocks would have written (`den_line/code/spr`, `den_units`, `den_cur`, `den_done_*`, `den_line_vpos`, `den_sr`, `den_sr_left`, `den_out`, `den_hist`, `den_hold`, `clxdat`, `spr_sr_*`, `spr_out`, and both flags to 1). Say so, and note that the argument is guarded by checks 5/9/13/15 — which is the reason those checks now protect something they did not protect before.

**C13 — Name the two couplings §16.3 requires.** (a) The log's index semantics ("the pending clock it precedes") depend on `bpl_tick` running before the `den` slot and on `bpl_tick` < `cop_tick`; the guard is `check_blitter_structure.sh`'s seven-engine order (which check 2 of the Denise script asserts is untouched) — name it. (b) `hpos0 + k` reconstructs each clock's hpos only because `am_chipset_tick` is called exactly once per colour clock in hpos order (ADR-0015's contract) — state it as the precondition it is. Also document the observation contract at the new fields' declarations in `am_chipset.h`, as ADR-0042 D1 did for the two flags.

---

## 4. Minor

**M1 —** The `den_defer_hpos0` initialisation guard `(den_defer_n == 0u && li == 0u)` is correct only because two landings cannot both precede any appended clock (one plane-1 landing per CCK, and any two clocks are separated by an append unless hpos 0 intervened, which flushes). State the invariant — "whichever of the landing log or the clock append first observes an empty run sets its origin" — rather than leaving it to be re-derived.

**M2 —** `den_quiet_run`'s single `den_collide` call sits outside the `AM_ENGINE_PROF_BEGIN(DENCOL, …)` wrap that its `den_tick` sibling carries (`am_chipset.c:8265–8267`). Under profiling the `dncol` slot silently under-counts. Decide with C4.

**M3 —** F-DD3's "(8M steps each, 176,675 lines, 8,024 samples)" reads as a total; findings §9 gives 176,675 lines **per guest** and 8,024 samples **per guest**. Harmless, but restate.

**M4 —** D5's host acceptance "busy_real ≥ +5 % (the prototype's +7.0 % less a helper allowance)" leaves the allowance unquantified. Acceptable because the failure branch is declared and reserved to Francesco — but note the real risk: `den_emit` per period reintroduces a bound test, a `den_units` store and a `den_hold` store per period into the loop the quiet run exists to collapse, and it writes through `chipset` (aliasing). The +5 % floor may well be the binding constraint, not a formality.

**M5 —** `sizeof`: **verified exactly.** `am_chipset_t` 8,376 → 9,216 (**+840**), `am_machine_t` 1,319,336 → **1,320,176**, on this host with the prototype's field placement. The figure is right — but `main.c:88–106` records twice that an ADR-predicted figure was 4 and then 8 bytes short of the compiler's, so keep D5's oracle phrased as "the compiler's figure, recorded at Gate 3, asserted at all three sites" rather than as a pre-committed constant.

**M6 —** D6 says the fields go "after `den_hist` — the prefix memcmp rule". Correct and already true of the prototype (offsets: `den_hist` 608, `den_defer_n` 980). Worth citing the assertion it protects: `test_timing_master_clock.c:918–919`.

**M7 —** Outside this ADR: CLAUDE.md's Machine Timing section asserts "This user's own `~/.claude/settings.json` already forces `effortLevel: max` globally". Neither settings file contains an `effortLevel` key today. The phase is closed so nothing binds, but the sentence is stale in a document whose whole purpose is that model/effort claims are read rather than assumed.

---

## 5. Verified sound (what I traced or ran independently)

- **The observation contract (A).** Swept every reader of `den_*`/`spr_*` pipeline state in `src/`: the only consumers outside Denise's own functions are `am_chipset_display_line` (published buffer) and `am_chipset_custom_read_effect` (CLXDAT). `spr_armed` is written only in `custom_write:1731/1735` and read only by `den_sprites`/`den_tick` — `spr_tick` does **not** read it, so sprite DMA carries no intra-clock dependency on deferred work. `bpl_dat` is read only by `den_load`, which is what makes BPL2–6DAT writes safely non-flushing given the log's snapshot. **F-DD1/F-DD2 are correct within `src/`.**
- **Ordering.** `am_chipset_tick` order confirmed: `aud, dsk, ser, bpl(8917), cop(8937), spr(8967), den(9020), blt(9065)`. The landing precedes a same-clock Copper MOVE, as claimed. The append happens exactly where `den_tick` was called, so every flush trigger — whether it fires before or after the den slot within a tick — replays precisely the clocks whose `den_tick` had conceptually run. **C-CX3 is preserved exactly**, including a CLXDAT read in the same colour clock as a landing (the landing is trailing-applied before the read reports) and as a Copper write.
- **The display hook** runs after the tick (`am_bus.c:96–147`), and at hpos 0 the flush + immediate `den_tick(0)` publish at the same instant ADR-0037 D5 fixes. Every custom read, byte or word, reaches `am_chipset_custom_read_effect` through `custom_read_word` (`am_memory.c:420–478`, `:551–556`, `:702–706`) — there is no byte-read path that would see stale `clxdat`.
- **The quiet run's equivalence (C).** Traced the per-period tail on main (`am_chipset.c:8168–8305`) under both flags: `den_shift_cck` early-outs with `bq[] = 0` (`:7821–7822`); in-window `rgb = den_color[0]` by the ADR-0042 D3 skip and out-of-window `rgb = den_color[0]`, `code = 0` both ways; `den_sprites` returns `rgb` with `present = 0` (`:7172–7175`); `den_collide(0, 0, 1)` reduces to `clxdat |= g_clx_hits_lut[(clx_cpf_lut[0]<<4)|clx_sp_lut[0]]` — a pure idempotent OR of a `clxcon`-constant word, writing nothing else (`:7672–7695`); `den_hold = rgb` is **outside** the `den_units` bound guard on main, and the prototype sets it unconditionally too. `den_units` arithmetic (`m = min(4·cnt, PERIODS − units)`) is equivalent to the per-period guard.
- **The window formula.** `p = 2·hpos + (q ≥ 2)` gives the run the contiguous set {2h … 2(h+cnt)−1}, so `any_in ⇔ vertical_open && 2h < hstop && 2(h+cnt) > hstart` is exact — including odd `hstart` and a run ending on the window edge — and cannot degenerate, because `hstart ≤ 255 < 256 ≤ hstop` by construction (`diwstop & 0xFF + 256`).
- **Flag constancy.** `den_pf_quiet` is cleared only inside the load body and set only by the end-of-tick re-derivation; the flush loop re-tests before each clock, so a mid-run 0→1 transition is handled correctly (the remaining clocks go quiet, which is exactly what the per-clock engine produces). `den_spr_quiet` is set only at the end of the hpos-0 tick, which under deferral runs immediately and never inside a run.
- **The helpers against the checks (D).** Read the greps: `den_window` keeps check 6 at "1 definition, 2 callers, 1 complement spelling"; `den_emit` keeps check 8 (`grep -A4` after the bound line still sees the `den_spr` store) and check 11 (`chipset->den_hold = rgb;`, one site) provided the parameter is named `rgb`; check 10 is untouched; check 1's `den_tick(chipset` grep still matches the single hpos-0 call inside `am_chipset_tick`. Check 12's re-decision is expressible. **Check 17 is enumerable**: five `den_flush` sites, one `den_quiet_run` site.
- **The oracle (E).** Read `denise_trace.c`: the `S` record's CLXDAT read *is* the flush, so `hash_state` is taken on fully-replayed state — the oracle is valid, and its validity is the same argument D4's sync formalises. `hash_state` does not cover the in-progress line buffers, which the `L` record covers at publication. Sync is observationally neutral (replay of [a,b) then [b,c) ≡ replay of [a,c)), so calling it at instants the model never would cannot change any later observable — worth stating in D4, since the harness will do exactly that.
- **Reset/init** equivalence traced (see C12) — dropping a pending run is exact, for a reason the ADR does not yet give.
- **`sizeof`** measured, not assumed (M5).

---

## 6. Citations checked

| Claim | Source | Result |
|---|---|---|
| `den:window` 204 cyc/CCK (30.7 %), `den:border` 95 (5.8 %), `den:vclosed` 78 (3.6 %), Boot 3 busy_real | `releases/R0443…/tests/target/03-R0443_pmu_busyreal.log:17–19` (78.4 / 94.9 / 204.3; 3.63 / 5.84 / 30.66 %) | **OK** |
| "Denise ~40 % of the A72 run" | same log, "den total ~40.1%" | **OK** |
| RTF-3 criterion 1.15×, Francesco's §4.5.1 decision 2026-09-08 | `CUSTOM_CHIPSET_MILESTONE_STATE.md:29` | **OK** |
| busy+output 1.18× (R0442 Boot 1) | `CUSTOM_CHIPSET_MILESTONE_STATE.md:26,28` | **OK** |
| R0439: `den:window` +24 cyc/CCK, run ~5 % slower | ADR-0042 (J): 194.0 → 218.2 (= +24.2); `cal` 49.6e9 → 52.1e9 (= +5.0 %) | **OK** |
| Host: busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez +43 % | `findings.md` §10 table | **OK** (environment label missing — C9) |
| Coverage 36.8 / 41.9 / 100 % | `findings.md` §10 | **OK** |
| Deferral alone −1.4 % / −2.3 %, mean run 209 | `findings.md` §9 second form (208.6) | **OK** |
| Oracle identical, 8M steps, 176,675 lines, 8,024 samples | `findings.md` §9 | **OK** (per-guest vs total wording — M3) |
| busy/busy_real 134,784,170 CCK; rulez 134,782,603 | state file, `guest.c:287`, `busy.c:37` | **OK** |
| `am_bus.c:135-148` display hook after the tick | actual block 135–147 | **OK** |
| AHRM node0060 direction column; DENISEID `~07C` ECS and unclaimed; JOYxDAT/POTx outside the pipeline | ADR-0039:131, :240 (C-CX3 verbatim) | **OK** (via ADR-0039's ratified reading; the AHRM node itself not independently re-read) |
| `sizeof(am_machine_t)` 1,320,176; `am_chipset_t` +840 | measured: 1,319,336 → 1,320,176; 8,376 → 9,216 | **OK — verified** |
| Fields "after `den_hist`", prefix memcmp | offsets 608 vs 980; `test_timing_master_clock.c:918` | **OK** |
| "a hires line carries at most 57" landings | model's own DDF clamps give **49** | **WRONG** (C5) |
| "the nineteen `denise_state_*` goldens" | 24 golden files; 19 `MODE_REGISTER` scenarios | **WRONG as stated** (C11) |
| F-DD6: `test_denise_collisions.c` (6 sites) | 35 direct reads | **WRONG** (B2) |
| F-DD6: check 15 "unchanged" | breaks — clear moves to `den_load_words` | **WRONG** (C1) |
| F-DD2: Denise inputs written only via `custom_write`/landing | true in `src/`; false in `tests/` (`test_interlace_timing.c:1269`) | **WRONG as scoped** (B1) |
| "3 % … in the same terms R0445's threshold uses" | ADR-0053 D4 uses `den:window` net cyc/CCK at 7 % | **WRONG** (B3) |
| "(G)'s six objections each answered" | (G) lists 5–6; checks 14 and the producer objection unanswered | **PARTLY WRONG** (C6/C7) |
| `main.c` `#ifdef AM_ENGINE_PROFILE` prints `ratio=` per run | `main.c:1226`, 15 runs | **OK**, but see B3 |
| `kernel8-S2-spike-arm.img` 530,220 b, sha `769fbcf0…` | `findings.md` §10 | **NOT CHECKED** (image not in repo; Francesco's staging area) |

---

## 7. Gate 3 model judgement

**Concur with the ADR: Gate 3 by `gate-new-mechanism-implementation` (Opus).** The trigger is met independently of Gate 0's finding — a new mechanism (`den_flush`/`den_quiet_run`/the log), new machine state, two extractions that must land *without* disturbing four ratified single-site invariants, and a check-script delta touching checks 3, 12, 15, 16 and a new 17. `model: fable` is **not** indicated: the Machine Timing design-phase override is closed and its scope boundary explicitly excluded Gate 3 anyway.

Two instructions the Gate 3 brief should carry explicitly, because Gate 1 currently under-names them: (i) the **exact** check-script delta list (3, 6, 12, 15, 16, 17 — not the ADR's current 3, 6, 12, 16, 17), with the want-list corrections of C1/C2; (ii) the profiling-instrument decision of C4, which is HAL-side and is currently invisible in D6's bounds.

---

## 8. What Francesco has to decide

1. **Whether to send R0446 back to Gates 0/1** for B1–B3 (my recommendation), or to ratify with them as conditions. My reading: B1 and B2 are Gate 0 sweep defects — they belong upstream of the ADR, not in a condition list — and B3 must be settled *before* the target boot, because after the reading any change to the threshold is a rationalisation.
2. **The A72 threshold: the number and the metric.** ADR-0053 D4 made its 7 % explicitly "Francesco's number to confirm at ratification, and it may not be moved after the reading". ADR-0054's 3 % should be handed over on the same terms, with a corrected derivation and a named run (B3).
3. **The `den` profiling slot** (C4): preserve per-clock DEN accounting inside the flush at some model cost, or accept losing the instrument that has driven every Denise decision since R0439 — including this ADR's own Context. This is a measurement-continuity decision, not an implementation detail.
4. **Already reserved to you by D5, unchanged:** if the helper form comes in under +5 % busy_real, the choice between the prototype's duplicated loop (with check 17 pinning it) and not shipping. The ADR is right that the invariant is not traded silently.

**Recommendation (not an approval — Gate 2 approval is yours, Manifest §6.3 / Roadmap §3): FAIL, re-attempt after B1–B3 and the conditions are applied.** The architecture itself is sound and, on the evidence I could re-derive independently, exact; what fails here is the release's own accounting of what it touches and how it will be measured.
