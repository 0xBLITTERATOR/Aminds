# R0540 Cores Allocation - Gate 2 Architecture Review (blind), attempt 1

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), by Gate 0's recorded escalation decision (Gate Model Policy rule 13; `R0540_Cores_Allocation.md:5`, G0 section 13) and Francesco's answer **"Q11 Opus"** (`R0540_Cores_Allocation.md:68`). The `gate-architecture-review` agent's frontmatter default is also Opus. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply. Settings read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` has a `permissions` block and no `model`/`fallbackModel` key; `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel = "high"`. **The configured effort is therefore high, not max**; the effort actually served is not observable from inside the session. No fallback was observed.

**Reviewed:** `releases/R0540_Cores_Allocation/docs/adr_0079.md` (ADR-0079, PROPOSED, rev 1; cited `adr:n`) and `releases/R0540_Cores_Allocation/specs/reference_baseline.md` (cited `spec:n`), at `main` `0fbfa1f8`. `git diff --quiet 3ad8061d HEAD -- src include tools tests CMakeLists.txt docs/adr` is empty, so the ADR's base claim holds.

**What "blind" meant.** I formed a view of every decision from the Manifest, the ratified ADRs, the Gate 0 record, the code and my own rebuild before I opened `docs/prototype/README.md`, `proto_ref_result.txt` or `class_table_select.out`. I read those last, only to compare. They agree with what I reproduced.

**What I ran.** Nothing in the repository was touched, nothing was committed, nothing ran on the board, and no ROM, ADF or firmware bytes appear here.
- `docs/sources/verify_quotes.sh`: 95 checks, ALL QUOTATIONS PRESENT. `verify_quotes_gate1.sh`: 89 checks, ALL QUOTATIONS PRESENT.
- **The Reference recipe, rebuilt independently** in `/home/francesco/projects/Aminds/.claude/worktrees/r0540-g2/` (deleted afterwards; `git status` clean):
  - two `git archive 40be259d` extracts;
  - extract A: `git apply --check` then `git apply` for both patches, **rc 0 four times, and nothing changed**; `diff -r` against `reference/` differs in `am_chipset.c`, `am_drive.c` and `am_chipset.h`; `git apply --verbose --check` reports both files as skipped ("ignorata"); the repository tree was untouched;
  - extract B: `patch -p1 --fuzz=0 --dry-run` then apply; `diff -r` is empty for both trees; counts 11/17 on both sides; every file hashes to its line in `reference/MANIFEST.sha256`;
  - two builds in two fresh directories with the spec's options: **874,380 bytes, sha256 `a77e9aac...5e5` both times**, the prototype's value. The compile used the extract's patched `src/machine` (checked in the build files). The image's strings hold ` ratio=`, ` aw: fields=`, ` late=` and ` throttled=0x`, and hold no `pmu: ` and no ` smp=`. The extract's `tools/check_rpi4_boot_image.sh` gives **40 PASS, 0 FAIL**.
- The class table, by my own exhaustive search (`scratchpad/r0540-g2/table.py`): 448 words, 28 rotation classes. `SSPSSPSSPSSPPPPP` is the unique class with longest S run 2. Its pairs are SS/SP/PS/PP 4 each, it has 2 S and 2 P on each residue mod 4, and it has 4 S->P transitions.
- DDI 0487 M.d (sha256 as in `docs/sources/README.md`) read with pdfminer for the `CPU_CYCLES` definition (C3).
- R0539's committed F captures, read for the spec's F grammar (V3).

---

## 1. What is genuinely new

1. **The first machine process on a second core, with a cross-core consumer of the bus's records.** Denise's replay reads records the bus writes, and writes rows, collision accumulators and counters the bus reads (adr:41, :54).
2. **The first C code on a secondary.** This amends ADR-0074 D8.1-D8.2 for one worker (adr:65-77).
3. **The first back-pressure from a consumer onto the bus process**: the bus waits for Denise at a line start inside a multi-line step (adr:56). This is new in kind. Every earlier wait was at a step boundary (ADR-0063 D1 (1), `0063:51`; ADR-0066 D4, `0066:140`).
4. **A stop condition with an in-image control** for a release not yet written (adr:83-94). It settles ADR-0077 D4's two open points ahead of that release.
5. **A board baseline of the Frozen Reference**, rebuilt from base plus patches outside `reference/` (adr:106-113, spec).

Items 1-3 need an ADR under Manifest §7.5, and they touch §6.3: secondaries' HAL rules, the cores schedule and a reading of §17.3. ADR-0079 is that ADR. **"No new ADR" is not a possible conclusion here.** ADR-0080 (R0541) is correctly named as the second one.

## 2. Manifest §7.3 priority order (v2.1)

- **Scanline determinism (above the order).** The wait changes when things happen, never what is published. Nothing the bus reads inside a step depends on wall time. The merge stays at the boundary under ADR-0066 D4's schedule-independent rule. The collision accumulators fold without capacity. I found nothing in D2.5 that breaks §4.4 or ε = 0. **Two schedule-dependent observations survive from the host design** and are ADR-0080's (C5): the bus's read of `ring_overflow` at the hand-off, and which step fails on an overflow.
- **Historical Fidelity.** Q3 (i) keeps "a legal program runs" (no hardware bound exists on a step's line ends: ADR-0066 A1, R-0068-FIFO, `0066:320`). It ranks above (ii), which stops the board on a long blit the host runs. This holds **only if the liveness clause is sound**, and as written it is not (B2).
- **Architectural Correctness.** The wait creates a second synchronisation point, and its standing against §17.3's text is misdescribed (C1, C2). D3 is right in kind; one enforcement gap (C6).
- **Performance.** This is the milestone's reason. D5 is the right kind of instrument. Its counter and aggregation are unstated (C3), and two claims about what the control cancels are wrong (C10).
- **Maintainability / Reproducibility.** The recipe is reproducible to the byte (I rebuilt it). The S/P switch adds machine code that only K images use (N9).
- **Development Convenience** is not used as a reason anywhere.

## 3. Boundaries

| boundary | touched? | how, and verdict |
|---|---|---|
| §14.2 Layer responsibility | yes | Machine code (`am_denise_replay`) runs on core 1, entered from a HAL assembly shim (W2). The cores schedule stays in `src/machine` (G0 12). OK. |
| §14.3 No leakage | yes, latent | The queue's ordering in `src/machine` must be C11 atomics, not ARM barriers, so that the host pthread proof runs the same code (N9). |
| §14.4 HAL / ADR-0008, ADR-0074 D8 | yes | D8.1-D8.2 are amended for one worker, with W6's PMU carve-out deferred to ADR-0080. Put to Francesco. The enforcement gap is C6. |
| §15.6 State ownership | yes | D2.3 states one writer per cell. Its factual claim about `am_denise_t` is false at HEAD (B1). R-DN4's A1 ownership items are not all carried (C5). |
| §16.2 Component isolation | yes | Denise reads only her record (ADR-0066 A1 R12). Unchanged. OK. |
| §16.3 No hidden coupling | yes | **The full-queue wait couples the bus to Paula's cursor through two-consumer slot reuse. D2.6 does not name that coupling** (B2 (b)). |
| §6.3 Architectural Authority | yes | Allocation, the secondaries' rules, the reading of §17.3 and the hash-refusal lift all go to Francesco (A-Q1). The Manifest, the Roadmap and CLAUDE.md are not edited. OK. |

## 4. Findings

**BLOCKING** = a citation that does not carry its claim, or a defect that stops Gate 2 passing forward. **CONDITION** = must be fixed in revision 2 before A-Q1 goes to Francesco, unless a later point is stated. **NOTE** = accuracy or hygiene, no gate effect.

### BLOCKING

**B1 - D2.3 states a false fact about Denise's image, and cites G0 for it.** At adr:54: "Denise's private image shares no line with a word the bus writes (G0 F6, F7)." G0 F7 (`gate0_research.md:119`) asserts the same with no evidence. The code refutes it. In `include/aminds/am_denise.h:111-117`, `am_denise_t` declares `ring_w` ("written only by the replay"), then **`ring_r` ("the bus's read index ... written only by the release function, which only am_bus.c calls")**, then `rows_produced` and `rows_dropped`, all contiguous, so on one 64-byte line. ADR-0066 A1 Alternatives 11 (`0066:393`) left `ring_r`'s placement to *Components on Cores* (R-DN4 restated, `0066:420`). **Required:** restate this as a requirement on ADR-0080: every bus-written word inside `am_denise_t` (today `ring_r`) is moved or given its own 128-byte cell, and ADR-0080 decides where. Correct G0 F7 at revision, or annotate it.

**B2 - D2.6's liveness clause is unsound as written, and the FATAL can fire on a legal program** (adr:57). This answers attack item 1's last question: **as written, yes**.
- **(a) The cited theorem does not cover the new wait.** D2.6 quotes ADR-0066 D3: "Denise never blocks on a full ring is a theorem: the bus delivers at every barrier before it waits on Denise". That premise concerns the boundary wait. A line start inside a multi-line step is not a barrier: ADR-0063 D1 says "the barrier is the first step boundary at or after that point" (`0063:42`). The ring bound under D2.5 actually rests on a different clause, delivery "at its `hpos` 0 hook" (`0066:108`; `am_bus.c:207-212`). In the same `enter_one_cck`, that delivery runs *after* `bus_den_open` (`am_bus.c:118-120`), which is where D2.5's wait would sit. I derived the bound myself: at the wait, at most depth undelivered rows exist, and the ring is depth+1. It holds **only if** (i) the wait sits at the record open, before clock 0's tick, and (ii) on cores the bus keeps delivering rows at every hpos-0 hook. D2.6 fixes neither. Also, on cores a full ring is not a block but a **terminal latch** (ADR-0066 A1.D2 (d), `0066:304`; "every capacity failure is permanent", `0066:433`). A wrong bound is therefore a stop on a legal program, not a slow line.
- **(b) The wait-for graph omits Paula's cursor.** D2.7 gates slot reuse on Paula as well as Denise (`am_bus.c:1243-1251`). On the host schedule Paula processes at the close, on core 0 (`am_bus.c:1274`). In the deferred schedule, which D2.8 says the logged machine "takes", Paula processes **only in `am_bus_den_wait`, at the boundary** (`am_bus.c:1334`). Take D2.8 literally and a mid-step line-start wait on core 0 waits for a cursor that only core 0 advances, and only after the step. That is a self-deadlock on any step longer than the queue: R0522's frozen 585-line test, or ADR-0066's legal blit of 577 lines or more (`0066:98`). It ends in D2.6's FATAL, or in `bus_den_open`'s existing failed step. Either way it is the outcome Q3 (i) was chosen to avoid ("a legal program never stops the machine", `R0540_Cores_Allocation.md:48`). D2.6's sentence "no worker waits for presentation" does not cover Paula's output.
- **(c) The deadline covers one of four waits.** A stuck worker is far likelier to hang core 0 at the boundary merge wait (ADR-0066 D4, every boundary), at the P->S drain (G0 F9) or at a slot-return check than at the rare full-queue wait. D2.6 gives none of those a deadline, so "cannot be silent" is not met. The deadline also needs a stated form that no legal program can reach: **per freed slot (reset whenever Denise's cursor advances), derived from a bound on one record's replay** (at most 320 entries, 227 clocks), never per step.
- **Required (revision 2):**
  - D2.6 states the wait's exact position (after record N closes, before line N+1's first `am_chipset_tick`).
  - It requires hpos-0 row delivery on cores, and states the ring-depth bound with that premise.
  - It names Paula's cursor in the wait-for graph and requires her processing at each line close on core 0 inside the step. D2.8 is amended so that "the deferred shape" does not carry Paula into the boundary wait.
  - It extends the deadline and the named FATAL to every core-0 wait on a worker, in the per-progress form.
  - With these, the FATAL cannot fire on a legal program.

### CONDITIONS

**C1 - D2.5's framing of the reading** (adr:33, :56).
- (a) "Not settled by any text" is inaccurate. ADR-0063 D1 defines the barrier as a step boundary (`0063:42`), and calls the k-line boundary's replays "a wait at the barrier, not inside a line" (`0063:51`). So the line-start wait is **a second synchronisation point**, which the literal §17.3 excludes ("the barrier at its end is the machine's only synchronisation point"). The defensible reading is narrower and should be written as such: *between two lines is not inside a line; "only synchronisation point" governs publication and merge, not flow control.* "A wait at a line's start is a barrier" should be dropped.
- (b) **ADR-0072 Q4** (`0072:139`, ratified) reads "on cores it would be a wait, which §17.3 forbids". It says this of the inline drain at the **in-clock hpos-0 push** (`am_bus_deliver_rows` -> `bus_pres_push_row`, `am_bus.c:207-212`), which is also a line start. D2.5 differs only by position: before clock 0's tick versus after it. D2.5 must say so, and forbid ADR-0080 from placing the wait after the tick. Otherwise it reverses a ratified reading, and the Gate 0 protocol's B-iv requires that reversal to be reopened explicitly. Today the ADR dismisses Q4 as "about the presentation log".
- (c) Attribution. The reading was proposed by Gate 0 as its recommendation and adopted by "Q3 i". Calling it "Francesco's reading" is right as to authority. It should also say who proposed it; the Release Document both recommends it and says "This is your reading of 17.3, not mine" (`R0540_Cores_Allocation.md:48`).
- (d) Amends row 8 (adr:208) files ADR-0066 D2's "the record queue's depth must cover a maximal step's line ends, or records without entries must be compact" (`0066:98`), and R-DN4's constraint "no back-pressure inside a line" (`0066:262`), as annotations. D2.5 adds a third branch to a ratified either/or. That is an amendment and should be labelled one.

**C2 - A-Q1 (xviii), the Manifest** (adr:239). Present the literal conflict of C1 (a). Present §11.1's authority order (Manifest above ADR). Present the precedent for option (a): ADR-0066 A1's reading (b), "a ratified reading, not an audit result ... outside the literal of Manifest §17.3" (`0066:438`). My view: both options are defensible, and (b) is the cleaner given §11.1. The decision is Francesco's alone. The recommendation should not rest on "not settled by any text".

**C3 - T must be read from a counter that counts core 0's waits** (D5.2, adr:88). DDI 0487 M.d D14, `0x0011 CPU_CYCLES` (pdfminer page index 8065): "The counter increments on every cycle when the PE is not in WFI or WFE state. When the PE is in WFI or WFE state: If FEAT_PMUv3p9 is implemented, then the counter does not count. Otherwise, it is IMPLEMENTATION SPECIFIC whether the counter counts." Arm recommends that `PMCCNTR_EL0` follow the same boundary conditions (index 7950).
- R0536's T was valid because core 0 **spins** (`smp_bar.c:217-235`, an `ldar` loop). D2.2 makes the *worker* wait with `WFE`, and the core-0 waits' mechanism is ADR-0080's. If core 0 waits with `WFE`, the stall may be uncounted and P's T reads low. **That is a vacuous pass of the stop test.**
- D5.2 must fix it: in K images core 0 executes no `WFE`/`WFI` during counted fields, or T is read from `CNTPCT_EL0`.
- It must also fix the aggregation: the window's T is total cycles over total lines of the counted P fields (R0536's `cpl`), not a mean of per-field ratios.

**C4 - D5.4's tolerance is an unlisted addition, and it drops throttled windows silently** (adr:90). "Fewer than three valid windows remain on a boot" is not in Q4 as asked or as answered ("the four windows ... each <= 96,450 with `throttled` = 0", `R0540_Cores_Allocation.md:50`, `:72`), and A-Q1 does not list it. It also lets a window invalidated by `throttled` != 0 vanish. Yet thermal throttling is something the parallel configuration itself can cause, with two busy cores. Make `throttled` != 0 inside t = 185-200 a return to Francesco, or a repeat with a stated limit, and list the tolerance in A-Q1.

**C5 - R-DN4's A1 items are not all carried** (D2.12 adr:63; D10 adr:145). ADR-0066 A1 restated R-DN4 (`0066:264`, `:420`). Its items are:
- the ring's depth and its release/acquire ordering;
- `ring_r`'s placement;
- the lend's lifetime across cores;
- `replayed_serial` as the slot-return counter;
- **the move of the one flag read to the barrier**: `ring_overflow` is read at the hand-off (`am_bus.c:1227-1229`), which is schedule-dependent on cores.

D10 calls R-DN4 "decided for Denise". Name each item as ADR-0080's and keep R-DN4 open until then.

**C6 - D3 W9 cannot enforce W3 on an LTO image by a call-graph walk alone** (adr:71, :77). The board compiles and links with `-flto` (`src/hal/rpi4/CMakeLists.txt:76-77`), and the project already records that "the link inlines `uart0.c` into the probe" (`:690`). A walk over the linked ELF sees only the `bl` edges that survive. A forbidden callee inlined into the worker leaves no edge. W9 needs an LTO-proof form, for example:
- the worker's translation unit built with `-fno-lto`, with the walk over its relocations; or
- an instruction scan of the worker's reachable address range: no `msr`/`mrs` except `cntpct_el0` (plus the named PMU pair in K images), no `svc`/`hvc`/`smc`/`sev`/`wfi`, no `blr`/`br` outside the allow-list, no literal load of a UART, mailbox or PMU MMIO base.

W3's allow-list must also name any compiler-emitted helper, such as outline atomics if a read-modify-write atomic is used. Otherwise the walk fails closed on a correct build.

**C7 - The floor predicate in D7.5 and spec 4.4 is wrong** (adr:112; spec:106-107). The governor's deadline is cumulative from `gov_prime` (`main.c:1229-1238`). Two consequences follow:
- (i) A window with `late == fields` and `ratio` >= 100 is a catch-up window, and it is an **exact** capacity reading, not a cap.
- (ii) A window with `late < fields` and `ratio` < 100 is partly paced. `ratio_R` then understates the Reference's capacity, so **`ratio_F / ratio_R` is an upper bound, not a floor**. That is the unsafe direction for a milestone denominator.

Classify each arm's window by `late == fields`. This is R0538's predicate (ADR-0077 D1.1), and D5.2 already uses it. The R image prints both fields (`aw: fields=`, ` late=`; verified in the rebuilt image's strings, and `40be259d main.c:1161-1171` prints ` vs: off` with ALIGN off, so ` late=` is unique). A window is exact if every field is late, and a lower bound on capacity otherwise. Report a speedup only where R is exact. Mark F's lower-bound windows "floor". Add selftest cases and mutants for both directions.

**C8 - D7.1's and Alternatives 9's reason for `40be259d` does not hold for the image** (adr:108, :182). "R0510-A's 50 Hz configuration" is `config.txt` (`git diff 8aa205e5 40be259d`: `+hdmi_group=1`, `+hdmi_mode=19`). That file lives on the card and is **identical at `40be259d` and HEAD** (`git diff` empty). What the kernel images actually differ in is OFF-gated R0510-B code and the ` vs:` status token. Restate the reason, for example: the latest HAL the Reference machine ran with on the board, and the ` vs:` token the grammar expects. The run sheet must state that `config.txt` stays unchanged across the six boots.

**C9 - The baseline carries the layout lottery, undisclosed** (D7.4-D7.5, spec 4.4). R vs F is cross-image: one build per arm is one layout sample, and R0460's 6.3 % applies. D5.1 says this for the tripwire. D7.5 and the rule script's last line must say it for the denominators.

**C10 - What the control does and does not cancel** (adr:87; Q4's reason, `R0540_Cores_Allocation.md:50`). The stop test is absolute: P's T <= 96,450. Nothing cancels in an absolute bar. The S class (a) keeps the machine behind real time and (b) bounds layout luck through the `T_S` check. Say so. Separately, D5.5's tolerance "the 6.3 % lottery's own 4.8 k" is a mis-transferred figure:
- 4,815 is ADR-0077's c8 allowance, 6.3 % of T = 76,431 (`0077:76`);
- 6.3 % of S = 125,938 is 7,934.

Fix the figure. Recommended addition: record a layout-normalised `T_P' = T_P x S_R0537 / T_S` beside `T_P`, as a flag.

**C11 - The queue is sized from an inferred peak when a measured one is on record** (D2.4 adr:55; G0 :46, :78, :115). G0 lists ADR-0072 as searched. ADR-0072 Context 6 and D5 (`0072:17`, `:37`) and ADR-0066 A1 (`0066:320`) record a **measured 229 lines in one step** on *State of the Art* (host, full length). The 199 is inferred from board window maxima that stop at t = 180 s. 229 governs. 256 then leaves 27 records (12 %), against ADR-0072 D5's own convention of the next power of two above twice the peak (512). Either keep 256 and give the reason (with D2.5 a shallow queue costs only time), or follow the convention. R-QUEUE-WAIT-READING's expectation should be restated either way.

**C12 - Unlisted additions** (attack item 6). The eighteen items are each real. I found three more that A-Q1 does not list:
- (a) C4's 3-of-4 tolerance.
- (b) D4's "the hash image carries no class control: its worker is always P", and D5.1's "the shipped and hash images carry no table" (adr:81, :87). This has a consequence: the S/P switch (F9's "undefer") runs on the board only in the K image, and no hash sitting compares that image. ADR-0080 must state how the switch's correctness is proved, with a host test at minimum.
- (c) D5.3's index, "the machine's field number modulo 16" (minor).

List them as (xix)-(xxi).

**C13 - Gate 0 record against the protocol** (`GATE0_RESEARCH_PROTOCOL.md` A-i, B-ii, B-iv).
- The Family-B row on the full-queue rule (`gate0_research.md:59`) does not weigh ADR-0063 D1's definition of the barrier (C1 (a)) or ADR-0072 Q4's position (C1 (b)).
- The record does not carry the measured 229 (C11).
- "a sizing constraint that no depth can meet for a legal program" is right, but unsupported in the record. Its support is ADR-0066 A1's "No hardware bound exists" (`0066:320`).

Carry these into the ADR's Context 3, or annotate G0 at revision.

### NOTES

- **N1** D2.8 cites `am_bus.c:1308`, which is the opening brace of `am_bus_den_defer`. The refusal is at `:1310`. The content is verified by `verify_quotes.sh:84`.
- **N2** R-REF-APPLY's trigger ("any other script that applies a Reference patch") already has a member: `tests/check_reference_frozen.sh:63-66` applies with `git apply` in `mktemp -d`. It is safe while `TMPDIR` lies outside every repository, and its `diff -r` fails closed. Name it in the row.
- **N3** Spec stage 3's "outside every repository" depends on `TMPDIR`. This is harmless with `patch`, and RB9 can only check the form.
- **N4** Spec 4.4 calls the *Capricorn One* 185-200 mean "the denominator D5 and D7 will use". D5's stop is absolute and uses no Reference denominator.
- **N5** Spec V2 (spec:94) reads as self-contradictory ("an invalid boot, except a second banner, which is a stop"). Split it into two rows.
- **N6** Records (6,680 B) and rows (3,680 B, 57.5 lines) are not multiples of 128 B, so adjacent slots share a line between a writer and a reader. Correctness is unaffected (coherent Write-Back memory). D2.3 should say whether records and rows count as "cells".
- **N7** A too-fast P cannot defeat the validity predicate. The window mean drops below the bar only if `T_P` < 2 x 96,450 - 125,938 = 66,962, while the bus process alone costs B-bar = 75,521 (R0538 R4). Cite this, and cite the cumulative deadline (`main.c:1229-1238`), which is what makes `late == fields` hold once the heavy phase's lag accrues.
- **N8** F9's P->S drain should be charged to the P class, or reported. The bias is at most about one replay per transition, roughly 60 cycles a line averaged over P fields, but it should not favour P.
- **N9** The S/P "undefer" is machine API used only by K images (§6.5, §7.2). ADR-0080 should keep it out of shipped images or justify it, and should express queue ordering with C11 atomics (§14.3).
- **N10** Checked and fine: the 304-byte stack chain (96 + 176 + 16 + 16, `stack_usage_denise.out`). `am_denise_replay` reaches `am_denise_process_reset_only` (`am_denise.c:2150`), so W3's allow-list covers reset-only records. The V3 G6 regex and ` smp=3/3` match R0539's committed F capture (`02-f-sota.log`). The ADR-0075 D5 quote in D2.3 is verbatim.

## 5. The seven attack items, answered

1. **D2.5 / D2.6.**
   - Honesty: the reading is recorded as Francesco's, but its standing is misdescribed, and the position overlap with ADR-0072 Q4 is unnamed (C1).
   - The residue holds, and is in fact stronger than stated: ratified text already says a mid-step line start is not a barrier.
   - ε = 0 and §4.4 survive the wait itself.
   - **The liveness clause is unsound as written, and its FATAL can fire on a legal program** (B2).
2. **The five findings** (F1-F5; G0 3.3):
   - F1 -> D3, with an enforcement gap (C6).
   - F2 -> D2.8 / ADR-0080, owner R0541 Gate 1, but D2.8's literal wording creates B2 (b).
   - F3 -> D2.4-D2.6 (B2, C11).
   - F4 -> D4 (C12 (b)).
   - F5 -> D2.7 / ADR-0080.
   - F6-F9 are deferred with owners, apart from B1 and C5.
3. **D3 against ADR-0074 D8.**
   - W1-W8 are a faithful one-worker amendment (D8.1's "no C", D8.2's list kept by W7).
   - W6's PMU carve-out is deferred properly.
   - The include set is checkable.
   - **The closed call graph is not enforceable on an LTO ELF by a walk alone** (C6).
4. **D5.**
   - The table is balanced as claimed (reproduced).
   - The governor's pacing cannot deflate busy T in a valid window, and a too-fast P only invalidates windows (N7).
   - **A `WFE`-waiting core 0 could make P's T read below the bar without the machine being faster** (C3).
   - A mis-classed drain is small (N8).
   - The 3-of-4 tolerance loosens the test (C4).
   - Layout luck is not cancelled (C10).
   - T is not yet well-defined: counter and aggregation (C3).
   - ADR-0077 D4's two open points are settled: (i) the window mean, (ii) *Components on Cores*.
5. **D7 and the spec.**
   - The identity proof was reproduced, the `git apply` silent no-op was reproduced, `patch -p1 --fuzz=0` was proved, and the image was reproduced to the byte with the boot check at 40/0.
   - The rule script judges no pass bar.
   - **Its floor predicate is wrong in the unsafe direction** (C7).
   - The validity checks are sound, apart from N5.
   - The run sheet must also pin `config.txt` (C8).
6. **A-Q1.** The eighteen items are real. Three are unlisted (C12).
7. **Manifest.**
   - §6.4: B1 is a citation that does not carry its claim, and B2 (a) cites a theorem whose premise does not apply. Every other `file:line` I opened carries its claim, except N1's off-by-two.
   - §6.5: respected (no `src/` change; delete-only first commit; option default OFF).
   - §6.3: respected.
   - (xviii) is Francesco's alone (C2).

## 6. Scope

Nothing here sends the release back to Gate 0, and Q1-Q11 stand. Two things change the ADR's content: B2 changes D2.6 and D2.8, and C7 changes the spec's reading rule. If Francesco wants to reconsider Q3 once D2.5's standing is described as in C1-C2, A-Q1 is the place. The alternatives would be (ii), (iii), or a queue sized to ADR-0066's chosen bound (4,095, `0066:320`) with terminal failure beyond it. That last option is not in Alternatives 4, and it should be listed with its reason for rejection: the plain board image is exposed today to no capacity failure at all, and no hardware bound exists.

## Gate 2 verdict (a recommendation for Francesco's approval, not a gate-pass)

**FAIL**, attempt 1. **Gate 2 can be re-attempted after revision 2** has:
- **B1:** restated D2.3's line claim as a requirement on ADR-0080, naming `ring_r`;
- **B2:** rewritten D2.6 (the wait's position, hpos-0 delivery and the ring bound, Paula's cursor at the close, the deadline on every core-0 wait in per-progress form) and amended D2.8 accordingly;
- applied C1-C13, with C3, C4 and C7 essential to the stop test and the denominators.

Neither BLOCKING finding needs new research or a board run. Both are corrections of the contract's text against code and ratified ADRs that already exist. The architecture itself is sound in kind: Denise on core 1 first, the line-start wait for timing only, the one-worker C amendment, an in-image control, and a Reference rebuilt by base plus patch.
