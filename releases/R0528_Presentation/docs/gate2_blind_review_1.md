# ADR-0072 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on Opus 5.5 (effort high), as
R0528's Gate 0 decided, blind, on 2026-10-06 against the draft at `20aa4d82`.
Recorded verbatim below (extracted from the subagent's own final message, not
retyped), followed by the dispositions. The reviewer's measurement programs
lived in the session scratchpad (`m/`); they are copied into
`docs/gate2_attempt1_measurements/` by revision 2 if still present.

---

# R0528 — Gate 2 Architecture Review, attempt 1 (blind): ADR-0072, presentation detached from the bus's clock

**Model and effort.** I ran on **Opus** (Opus 5.5, `claude-opus-5-5`), as R0528's Gate 0 decided and the `gate-architecture-review` default requires. Effort comes from the user-level `~/.claude/settings.json`, `modelSettings.claude-opus-5-5.effortLevel: "high"`, so it was **High, not Max**. The repository's `.claude/settings.json` has only a `permissions` block and pins no model. The Machine Timing override is closed and does not apply. I saw no fallback.

**Scope.** I reviewed `docs/adr_0072_draft.md` and `specs/presentation.md` against the tree at `20aa4d82`. I opened the cited code, ADRs and Manifest text, and ran the citation check. I also ran two experiments of my own in the session scratchpad, built against the Gate 0 scratch trees. Nothing in the repository was edited.

## Verdict: FAIL (B1), with conditions C1–C7 to apply in the same revision

The design is sound in shape:
- a caller-owned log;
- the delivery points unchanged;
- a drain at the step boundary;
- a marker that carries the new field's parity;
- the full-log exception named.

The exporter's side holds by construction, and the prototype confirms it (X1, X9).

**B1 is blocking.** The ADR, the Release Document and the Gate 0 record tell Francesco the board's picture is identical flip by flip, and that D8's difference (ii) is never reached by the measured titles. Both claims are false for the wiring D8 actually specifies. The evidence offered (X4) cannot support them: its harness did not run D8's wiring. Under §6.4 this is blocking.

## 1. What is genuinely new

1. **A published hand-off with a capacity and a failure policy.** `am_present_log_t` has single-writer counters and is owned by the caller.
2. **The sink call site leaves `enter_one_cck`** for logged machines. This amends ADR-0044 D2 and ADR-0046 D2.
3. **A change to the re-entrancy contract.** ADR-0067 D3 (iv) is withdrawn for logged machines, and the refusals are extended.
4. **The field parity travels with the data** on the marker row (F11), instead of out of band.
5. **A new class of reader**, the "driver instruments" (D9), sitting outside the literal (a)–(d) of §17.3.
6. **The board's per-field work moves into a sink callback** (D8). This is the new surface the evidence did not cover.

A new ADR is owed rather than amendments. Context 11's reasoning holds: a call site moves, a ratified admission is withdrawn, and a structure is added.

## 2. Priority order (§7.3, v2.0; scanline determinism above it)

- **Scanline determinism:** untouched. The drain reads no machine state and the hash is unchanged.
- **Historical fidelity:** the machine and the Oracle's field partition are preserved (X1, X9, X6). **The board's picture is not preserved** (B1). The change may be a fix, but it is a Platform Output behaviour change, and it has to be classified and put to Francesco under his standing rule.
- **Architectural correctness:** this is a real move toward §17.3. The one named exception is E-PRES-FULL. A second, unnamed one appears: the governor reads the machine's clock from inside a sink callback (C2).
- **Performance:** the host cost is 0–0.9 %. The board cost of 0.7–1.4 % is inferred against R-DN6, and the sitting cannot measure it as designed (C5).
- **Maintainability:** the opt-in dual schedule with a closed list of attach sites (R16 (e)) is reasonable.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** respected. The bus still owns the call site, and the drain is called by the machine layer.
- **§14.3 No Leakage:** the storage stays in the driver. However, `ks_on_frame` reads `g_machine.timing.cck`, a machine read inside a sink (C2).
- **§14.4 HAL boundaries:** the sink headers' contracts change (D4). This is a declared §6.3 change and is properly put to ratification.
- **§15.6 State Ownership:** the log's words each have one writer (R17), and the Denise latch is Denise's own. Sound.
- **§16.2 Component Isolation:** improved, because the log decouples the sinks from the clock.
- **§16.3 No Hidden Coupling:**
  - The governor's clock read inside `on_frame` is a hidden sink-to-machine coupling (C2).
  - Draining samples before rows couples the audio and display sinks through the board's controller. This one is declared (§6, PQ1) and acceptable.

## 4. Blocking finding

### B1 — D8's real wiring changes the board's picture on *State of the Art*, and the evidence presented cannot show it

**Where the record claims otherwise:**
- ADR D8, `adr_0072_draft.md:37`: "Two differences from HEAD, both unreached by the measured titles"; (ii) "not exercised by any title or test of this release".
- ADR Consequences, `:90`.
- Release Document Result 5, `R0528_Presentation.md:11`: "identical flip by flip with the detached wiring".
- Gate 0 S9, `gate0_research.md:231`: "no such case occurred in X4's three titles (the chains are equal)".
- Spec T-PICT, `presentation.md:225`: "Expect equal chains on the three titles".

**Why X4 cannot carry the claim.** X4's MODE_N (`gate0_scratch/pict.c:72-76`) runs the field work after the whole drain, with the last marker's parity. That puts rows and flips in the same order as MODE_H, so equal chains follow by construction whether or not wrap-spanning steps exist. Gate 1 noticed the harness differs from D8 (`R0528_Presentation.md:118`; ADR `:48`). It deferred the comparison to Gate 3 but kept the "unreached" and "identical" wording.

**What I measured** (session scratchpad; libraries from `/home/francesco/scratch_r0528/base` and `.../proto`, whose `src/` is the reviewed tree):

1. **Wrap-spanning steps, HEAD in-clock, full length.** On *State of the Art*, **1,074 steps** cross a field wrap and then, in the same step, deliver window rows (`vpos` 44..299) of the new field. That is 37,928 rows, up to 128 in one step. *Capricorn One* and *Workbench 1.3* have 0. Two-wrap steps are 0 on all three, and lace/lof at the wrap equals lace/lof at the step's end on all three (0 mismatches).
2. **X4's harness with D8's actual form.** I changed one thing: `present_gated` is called inside `on_frame`, in log order, with the marker's parity.
   - *State of the Art*: chain **`6eae654487e52c53`** against H/N `4be2baf2c4716c47`. **1,029 of 12,800 flips differ**, the first at flip 250.
   - *Capricorn One*: `864df0cdceb7dd1d`, equal to H.

So T-PICT as specified will fail at Gate 3 on *State of the Art*, and the Release Document already routes that outcome to escalation.

**What changes on the board, [inferred from the code path]:**
- **HEAD:** the new field's top rows are drawn in-clock into the back buffer before `gov_present_gated`'s flip (`main.c:1249-1253`, called after the step). The presented buffer mixes two fields, and the other buffer keeps stale rows for those lines.
- **D8's form:** those rows land after the flip, in the new back buffer, so each presented frame is coherent.

This difference is not R-IP1. R-IP1 concerns laced parity. This one is about which buffer the rows enter, on a non-laced title. The R-IP1 trigger as restated in the register (`:105`) also drops ADR-0058's "on a laced display". Without that qualifier it has already fired: steps of about 14 ms are on record (R0510).

**A missing alternative.** The ADR does not consider running the field work after the drain, whenever the drain consumed a marker, with the last marker's parity (X4's form). That form:
- reproduces HEAD's picture exactly;
- runs the field work once per step, so C-PRES-2WRAP disappears;
- still makes case (a) presentation's own rule.

**What re-attempting Gate 2 needs:**
1. Restate D8 (ii) as reached on *State of the Art*, with the counts.
2. Add the alternative above.
3. Add a Question for Francesco: HEAD's picture, or coherent frames. Classify the answer as a Platform Output convention.
4. Re-measure T-PICT on the chosen form and set its expectation per title.
5. Fix R-IP1's trigger and add a register row for HEAD's mixed frames, with owner and trigger.
6. Rewrite the sitting's look-and-listen and its passing line. "Nothing new to see" is wrong if D8's form is chosen.

## 5. Conditions (apply with the B1 repair)

**C1 — The citation check fails at the reviewed commit.**
- `python3 releases/R0528_Presentation/docs/check_citations.py` exits 1 with "SW7: 29 … the ADR says 28" and "27 … about 26".
- The population now includes the checker itself and R0527's new `test_paula_flag.c`. Gate 0's `x5_machine_member_patch.py` was always counted among the "frozen tests and evidence programs".
- Fix the count and its classification. Re-state "exit 0" (`R0528_Presentation.md:118`) against the commit being reviewed. Context 10's "uncommitted R0527 files" is stale.

**C2 — The governor's machine reads move into a sink callback, unclassified.**
- `ks_on_frame` (spec `:71`) runs `gov_deadline(m->timing.cck)` (`main.c:1317`) and `gov_arm_instrument` (`:1305`) through `g_machine`. The sink's `ctx` is `&g_fb`.
- Under E-PRES-FULL this read happens mid-step. On cores it would be a live cross-core read.
- Neither R17 nor R18 covers `ks_on_frame`. "The drain reads no machine state" (`:43`) is true of `am_bus_present` but not of the sink it calls.
- Required: carry the clock in the log, or name the read as an exception with an expiry; pin it (R16/R18); add a register row.

**C3 — D9's definition contradicts its own list.**
- "Output to the UART, never an input to the machine, a hash or another process" (`:38`). Yet `timing.vpos` (spec `:200`) feeds the board-hash key (`guest.c:950`, `bh_boundary_key`; ADR-0070 [BK]). And `timing.cck` drives the watch's rebase and `next_status` (`guest.c:1013-1016`).
- Spec §2.5 (3)'s argument "a loop local" (`:125`) is wrong for `g_ks_key_line`.
- Separate the driver's own step bookkeeping (already ratified elsewhere — cite it) from UART-only instruments.

**C4 — The parity plumbing is inconsistent across three texts.**
- D6 (`:35`) gives the per-field function a parity argument.
- R16 (g) (`:94`) requires `ks_on_frame` to contain exactly one `gov_field_paced(`.
- `check_input_integration.sh`'s N_DEF pattern `^static void gov_field_paced(void \*ctx)`, and the three stage sites that pass `gov_field_paced` as `void(*)(void*)`, rule out changing that signature.
- Choose one form (for example, a parity-taking body that both callers share) and align R16 (g) and spec §4's clause (3) with it.

**C5 — The sitting cannot evaluate its own cost criterion.**
- `r0530-bench` boots `disk=wbtest.adf` (`NEXT_BENCH_SITTING.md:17-18`), and Part 1 runs Workbench only. So there is no *State of the Art* control at the same moment, and R-PRES-COPY's trigger and R-DN6 cannot be read.
- Add a *State of the Art* run on `r0530-bench`, with its gesture (swap, then Ctrl-Amiga-Amiga, then 90 s), or state the comparison basis.
- Spell out the card handling between the parts with gestures: power off, card out, swap `kernel8.img`, a fresh `wbtest.adf` after Part 1's `makedir`s, the other disks parked.
- R-PRES-COPY's owner should be a release, not "this release's sitting".

**C6 — Some mutant claims are wrong.**
- "The marker's parity read at every row's append → killed by T-PICT" (spec `:238`) is an equivalent mutant: only the marker's parity is consumed, and the marker is that last row. Declare it.
- "`row_r` advanced before the callback → T-FULL" (`:239`) cannot be observed on one core, because nothing appends during a callback. Declare it, or design a test that can see it.
- P08 (`:146`) cannot fail R14 (a), since the token order is unchanged. R16 (d) alone catches it.

**C7 — Wording.**
- Release Document P8 (`:27`) says "structural expiry"; the ADR and spec say "organisational".
- Gates row 2 (`:119`) says "Questions 1–6", but Question 5 is decided.
- Question 3 (`:123`): the refusal is what protects the inline path, because E-PRES-FULL runs sinks inside the step. It does not just codify a fact.
- D5's "unreachable" holds only through the refused machine API. A callback calling `am_bus_paula_sync` reaches the overflow flag. That is not a drop, but it should be said.
- D6's "exactly what `gov_present_gated` reads today" is true only absent a LACE write between the wrap and the step end (ADR-0058 C-IP2: `timing.lace` is republished every clock). I measured 0 such cases on the three titles; state it.
- C-PRES-ERR: HEAD delivered a failed step's rows at its hooks, while the log withholds the whole step.
- "3.55 samples per row, the acceptance set" is *State of the Art*'s figure. All three titles are about 3.547.

## 6. Notes (not conditions)

- **Spot-checked and held:** the field partition, a reset at a step's end, attach/detach, samples drained before rows, `on_frame` after its `on_line`, the controller sample point (all of a step's samples precede the marker's field work), case (a), the latch's lifetime, and the `check_input_integration.sh` (2) amendment's rationale (the governor still completes before the poll).
- **D8 (i) is now measured:** no two-wrap step occurs on the three titles. The arithmetic behind "[inferred]" is in fact deductive.
- **E-PRES-FULL** is framed honestly: one call, and its expiry rests on organisation, not on a check. It is unreachable at 512 rows on the acceptance set. On the board, the governor's busy-wait would run inside the clock when it is reached; R-PRES-FULL says so.
- **R16 (a)** does not see a call through `sink.on_line(` or a bare function pointer. Add it to §2.5.
- **Question 6's alternative** conflates the bus's `on_frame` guard with the board's own trigger: a raw-wrap flag for the board alone would leave the exporter untouched. Minor, since case (a) occurs in no title.
- **Questions 1, 2 and 4** are fairly framed. Question 2 should say that the list includes reads of Denise's private `colour[0]` and the live medium, which on cores are races beyond R-IC-PORTCORE's `refused`.
- **Question 5** is reported honestly as decided and reversible.
- **The citations I opened carry their claims:** Manifest :1972 and :1977; ADR-0058 :824-826 and :887-890; ADR-0066 :108, :112, :119, :368, :370, :420; ADR-0067 :31-32, :223-224, :544-545; ADR-0068 :417, :421-422, :958; ADR-0069 :440-443; ADR-0070 :205; the code lines in `am_bus.c`, `am_machine.c`, `main.c`, `guest.c`, `am_denise.c`, `am_audio_rpi4.h`; R0522's T3 log. The exception is the X4-based claim in B1.

**Recommendation for Francesco: FAIL.** Gate 2 can be re-attempted once B1's re-measurement and the new Question are in place and C1–C7 are applied. The approval is his.

**Files:**
- Reviewed: `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/adr_0072_draft.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/specs/presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/R0528_Presentation.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate0_research.md`, `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate0_scratch/pict.c`.
- My measurements (session scratchpad, not in the repository): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/m/` — `wrapspan.c` with outputs `sota.out`, `cap.out`, `wb.out`; `pict_d8.c` with outputs `d8.out`, `n.out`, `d8cap.out`, `d8.flips`, `n.flips`.

---

## Dispositions

Applied in **ADR-0072 Revision 2, 2026-10-06** (`docs/adr_0072_draft.md`, `specs/presentation.md`, the Release Document, `docs/gate0_research.md` corrected in place and marked). **Attempt 2 is next.** The reviewer's measurement programs are in `docs/gate2_attempt1_measurements/` (copied; they were still present). Revision 2's own measurements: `docs/gate0_scratch/x10_wrapspan_head.txt` (X10), `x11_pict_forms.txt` (X11, X12), their sources `x10_wrapspan.c`, `x11_pict_forms.c`, `x11_compare.py`, `x11_run.sh`, `x11_run2.sh`, `x12_clock_in_log.patch`; logs `logs/r0528_rev2_x10_x11_run.log`, `logs/r0528_rev2_x11b_run.log`. Method: the Gate 0 scratch trees rebuilt (`base` = HEAD's `src`, `include`, `tools`, diff empty; `proto` = the Gate 0 prototype), libraries up to date, the three titles at full length (12,800 / 12,000 / 6,000 fields).

- **B1 — applied, and the reviewer's numbers reproduced by my own runs.** *Census* (X10: the reviewer's program run again; and independently by the counter inside `x11_pict_forms.c`'s HEAD mode): *State of the Art* **1,074** steps of 12,800 wraps, 37,928 rows, up to 128 in one step; *Capricorn One* 0; *Workbench 1.3* 0; two-wrap steps 0; parity at the wrap equals parity at the step's end on all 30,800 wraps. *Chains* (X11): HEAD `4be2baf2c4716c47` / `864df0cdceb7dd1d` / `94c8e9d2640d11e7`; D8's wiring (now **Form C**): *State of the Art* `6eae654487e52c53`, **1,029 of 12,800 flips differ, first at flip 250** (72,104 buffer rows, all within rows 0–255; 1,011 are stale-row frames — the buffer presented next, which missed its top rows — and 18 carry the new field's rows over the old), the other two equal; the alternative (**Form H**, the field work after the drain with the last marker's parity): equal to HEAD on all three, **0 differing flips in 30,065**, both in the reviewer's trigger form (markers consumed) and in the board's realisation (the HAL's FIELD hook with the log's parity). D8 (ii) is restated as **reached**, with the counts (Context 12, D8); the alternative is added (D8 Form H, Alternatives 14; Form C is Alternatives 13); **Question 7** added (the board's picture, a Platform Output convention, C-PRES-PICT; known against inferred stated; cost of each; recommendation Form H); T-PICT's expectation set per title for each form (spec §5, the Release Document's evidence plan); R-IP1's trigger restored to ADR-0058's "on a laced display" and **C-PRES-MIX** added (owner Platform Output, trigger stated); the sitting's look-and-listen and passing line rewritten for each answer (spec §9). Gate 0's wrong claims are corrected in place and marked (`gate0_research.md` S0 (5), (6), S3.4, S5.2, S9). *One deliberate difference from the reviewer's sketch:* under Form H the board's trigger is the HAL's FIELD hook, as today, not "whenever the drain consumed a marker" — it needs no new hook and leaves case (a) and C-0069-FLD as ratified; both triggers were measured and are equal on the three titles.
- **C1 — applied.** SW7 is now counted **by directory**: 25 frozen files outside this release's directory (R0525's `refexport_head.c` and R0527's `test_paula_flag.c` among them), the exporter, and this release's own files named and not counted (they grow with the release, which is what broke revision 1's count: 31 files at HEAD against the ADR's 28). The ADR's wording and Context preamble are restated against the commit under review (HEAD `f15349d2` plus this revision's files; R0527's files are committed). `docs/check_citations.py` **exits 0** (re-run after the last edit of the text; new sweeps SW1b, SW10, SW11 and the X10–X12 records).
- **C2 — applied: the clock is carried in the log (Form C).** One 8-byte word, `clock`, written by the drain from `bus->timing->cck` before any callback (prototype `x12_clock_in_log.patch`); on the three titles at full length it equals `m.timing.cck` at every `on_frame` (0 differences in 30,800) and the chains of the carried clocks equal HEAD's governor reads' (`6ac446f388c7d3e6`, `64e031eaf9228b0c`, `61f459bd632c0171`). Pinned: R17 (`clock` written only in `am_bus_present`), R16 (g) and a new R16 (h) (the governor's body names no machine object), mutants P27–P29; register: R-PRES-CORES extended (the writer on cores), R-PRES-FULL restated. Under Form H no callback reads the machine, so the clock is not carried (962,600 bytes against 962,608).
- **C3 — applied.** D9 is split: **class (I)**, 28 sites, UART-only instruments; **class (B)**, 11 sites, the driver's own step bookkeeping, **already ratified** (`0068-hal-models-at-the-barrier.md:399-400`; the board hash's key, `0070-board-hash-against-host-run.md:66-67`), `timing.vpos` being a hash input by that design through `g_ks_key_line`. Spec §2.5 (3)'s "a loop local" is withdrawn; R18 gains (e) (the one file-scope destination, assigned once and read twice — `guest.c:787` and `:951`, which revision 1 would also have misstated) and a class column in §3.1, recomputed by the check (lines included).
- **C4 — applied: one form.** `gov_field_at(lace, lof, cck)` is the shared body and names no machine object; `gov_field_paced(void *ctx)` keeps its signature, definition line and three stage sites as the thin wrapper; the Kickstart caller is `ks_field` (Form H) or `ks_on_frame` (Form C). R16 (g) is stated per form and aligned with the body, spec §4's clauses (2) and (3) with `check_input_integration.sh`'s patterns (clause (3) still counts 3 because `N_SELF` becomes 0 — verified by running the unamended script on scratch copies of `main.c` carrying each form's edit: `docs/gate0_scratch/x13_input_integration_sim.txt`).
- **C5 — applied.** Part 1 now ends with a *State of the Art* control on `r0530-bench` (swap gesture, then Ctrl-Amiga-Amiga after `insert at field …`, then 90 s); comparisons are at the same `t=`; the card handling between the parts is spelled out with gestures (supply off, card out, `kernel8.img` replaced, a fresh `wbtest.adf`, exactly two disks, card back, new capture); the sitting is about 30 minutes, two captures. **R-PRES-COPY's owner is R0528** (Gate 4 reads the sitting, the freeze records the figure), the remedy a release of its own.
- **C6 — applied.** The "marker's parity at every row's append" mutant is declared **equivalent** (PQ4); "parity read at the drain" is declared (PQ5, nothing kills it: 0 LACE writes in the window); "`row_r` advanced before the callback" is now **killed by a test that can see it** — T-FULL (d) reads the log's own `row_r`/`smp_r` inside the callback; P08 now fails **R16 (d) alone**.
- **C7 — applied.** P8 says "organisational" expiry; Gates row 2 names the questions (1, 2, 3, 4, 7, with 6 under Form C and 5 decided); Question 3 says the refusal protects the inline path (E-PRES-FULL runs sinks inside a step); D5 says the "still full" branch is unreachable only through the refused machine API and reachable from a callback calling a bus function such as `am_bus_paula_sync` (loudly, never silently; no caller outside `src/machine`: SW11); D6 states that the marker's parity equals HEAD's read only absent a LACE write between wrap and step end (0 in 30,800, by measurement); C-PRES-ERR says HEAD delivered a failed step's rows at its hooks; 3.547 samples per row on all three titles (not 3.55 for the acceptance set).
- **Notes — applied where they asked for text.** R16 (a)'s blind spot (a call through `sink.on_line(` or a function pointer) is in spec §2.5 (10) with a sweep (SW1b); Question 2 says the list includes Denise's private `colour[0]` and the live medium's `generation`, races on cores beyond `refused` (R-PRES-INSTR-CORES); Question 6's alternative is separated (a raw-wrap flag for the board alone leaves the exporter untouched; not proposed); D8 (i) is now measured (0 two-wrap steps); the held items need no change.
