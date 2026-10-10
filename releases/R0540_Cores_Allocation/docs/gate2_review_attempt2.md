# R0540 Cores Allocation - Gate 2 Architecture Review (blind), attempt 2

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This follows Gate 0's recorded escalation decision (Gate Model Policy rule 13; `R0540_Cores_Allocation.md:5`) and Francesco's answer **"Q11 Opus"** (`R0540_Cores_Allocation.md:68`). The `gate-architecture-review` agent's frontmatter default is also Opus. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.

I read the settings rather than assume them:
- `/home/francesco/projects/Aminds/.claude/settings.json` has only a `permissions` key: no `model` and no `fallbackModel`.
- `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel = "high"`. **The configured effort is therefore high, not max.** The effort actually served cannot be observed from inside the session.
- No fallback was observed.

**What I reviewed.** All at `main` `6739d6b9`:
- `releases/R0540_Cores_Allocation/docs/adr_0079.md` (ADR-0079 PROPOSED rev 2; cited `adr:n`);
- `specs/reference_baseline.md` rev 2 (cited `spec:n`);
- `docs/a_q_domande.md` (cited `aq:n`);
- the Gate 0 annotation (`gate0_research.md:351-363`);
- the Release Document (cited `RD:n`).

`git diff --quiet 3ad8061d HEAD -- src include tools tests CMakeLists.txt docs/adr` is empty, so the base claims still hold.

**What I ran.** Nothing in the repository was edited, committed or tagged. Nothing ran on the board. No ROM, ADF or firmware bytes appear here.
- `docs/sources/verify_quotes.sh`: **95 checks, ALL QUOTATIONS PRESENT**.
- `docs/sources/verify_quotes_gate1.sh`: **132 checks, ALL QUOTATIONS PRESENT**.
- **DDI 0487 M.d**: the sha256 of `/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf` equals the pinned `80d589a4...e3d5`. I extracted pdfminer pages 8065 and 7950 myself (`python3 -I`).
  - Both cuts of `ddi0487_md_d14_3_cpu_cycles_wfe.txt` are verbatim; only the bullet glyphs were dropped. Printed pages are D14-8066 and D13-7951.
  - A scan of indexes 7930-7974 for "WFI"/"WFE" found nothing. The PMU chapter has no more direct statement about `PMCCNTR_EL0` in WFE than cut 2, so the excerpt is the best available and it carries D5.2's claim (see N-12).
- **Scratch compile**, in `/home/francesco/projects/Aminds/.claude/worktrees/r0540-g2b/`, deleted afterwards (`git status` clean):
  - `am_denise.c` with the board flags, no LTO: **no `br` and no `blr`** in the object. W9 (3) is therefore satisfiable on today's code.
  - `offsetof` in `am_denise_t` (host aarch64, the same LP64 ABI): `ring_w` 15696, `ring_r` 15700, `rows_produced` 15704, `ring_overflow` 15720. All four sit in one 64-byte line (offsets 16-40 within it), so **B1's restated fact is true**.
- Code read for the claims: `am_bus.c` 95-135, 195-212, 1195-1360, 1400-1660; `am_machine.c` 250-360, 1298-1345; `am_denise.c` 2208-2233; `main.c` `gov_deadline` at HEAD and at `40be259d`; `am_audio_rs_window.{h,c}` (the meaning of `late`); R0539's F capture `03-f-capricorn.log` (`late == fields` holds at `t` = 185-205).

---

## 1. Closure of attempt 1's findings (checked against the evidence, not against the revision log)

| item | verdict | evidence |
|---|---|---|
| **B1** D2.3's false line claim | **MET** | adr:89-91: the claim is withdrawn and restated as a requirement on ADR-0080. `ring_r` is named, and so are `ring_w`, `rows_produced`, `rows_dropped` and `ring_overflow`. Offsets computed (above): one line. G0 F7 is marked in place (`gate0_research.md:120`) and annotated (`:355`). **The requirement is incomplete in one respect, which attempt 1 also missed:** the bus also *writes* the collision accumulators inside `am_denise_t`. See **C-A**. |
| **B2** liveness | **MET in kind; three residual defects (C-A, C-B, C-D)** | All four required elements are present. (1) The wait's exact position: adr:94, checked against `am_bus.c:119/120/123/211`. (2) hpos-0 delivery inside a step, as premise (ii), with the ring bound D <= D+1: adr:113. I re-derived it, and it holds at every instant Denise produces a row, not only at a full-queue wait (N-10). (3) Paula's cursor is in the table, and D2.8 is amended: adr:106, :112, :118. (4) The deadline is in per-progress form, on the named core-0 waits: adr:114. **Sub-questions:** the table is **not complete** (the accumulator lock is missing, C-A); the deadline does **not** cover every core-0 wait (the lock again, and the reset and sink-sync drains, C-A); the obligation (f) is **nearly** precise (C-D, N-3); the "returns to Francesco" stop is **not yet a real stop** (C-D). |
| **C1** (a)-(d) | **MET** | (a) "Second synchronisation point" is stated: adr:67, :95. (b) The difference from ADR-0072 Q4 is position only, and ADR-0080 is forbidden to place the wait after the tick (adr:94, :96; Q4 checked at `0072:139`). (c) Attribution: adr:97. (d) ADR-0066 D2 and R-DN4 are now an amendment: adr:277. |
| **C2** A-Q1 (xviii) | **MET** | adr:322: the literal conflict, §11.1, both precedents, and the reviewer's contrary view quoted. See also **C-C** on the Q3 premise. |
| **C3** `CPU_CYCLES` under `WFE` | **MET** | adr:88, :148-150. The excerpt is verified. The rule "no WFE/WFI on core 0 inside a counted field" plus the S-vs-P `PMCCNTR`/`CNTPCT` ratio check removes the vacuous pass. **Why:** if the A72 counts in WFE, T is right; if it does not, a WFE on core 0 lowers P's ratio, and the window is invalid. The aggregation is total over total (adr:150). Pacing cannot hide T in a valid window (`late == fields`: no field was paced). A too-fast P only invalidates windows (N7, recomputed: 2 x 96,450 - 125,938 = 66,962). I found no remaining path to a vacuous pass. Hygiene items: N-9 (a structural check for the rule) and N-6 (the shipped image may use WFE where the K image spins). |
| **C4** 3-of-4 tolerance | **MET** | adr:153: removed; an invalid window returns to Francesco; a repeat is his call. "Too few counted fields" has no number: **N-2**. |
| **C5** R-DN4 items | **MET** | adr:122 (1)-(5), adr:214: R-DN4 stays OPEN. |
| **C6** W3 under LTO | **MET** | adr:130, :136: an instruction scan, helpers named, and mutants. `-fno-lto` is considered with its reason. Today's non-LTO object has no `br`/`blr` (scratch compile). |
| **C7** floor predicate | **MET; correct and safe** | adr:175-181 and spec:109-113 agree. Exact iff `late == fields`; R paced gives no speedup; R exact with F paced gives a floor. **Why this is right:** `late` = "paced fields with `lead_us` < 0" (`am_audio_rs_window.h:102`, `.c:128-129`); the deadline is cumulative (`main.c:1229-1238` at HEAD, `:1188-1197` at `40be259d`, identical). Spec 4.5 case 2 kills the ratio-classification mutant in both directions, and the `fields - 1` case kills "almost all late". `late > fields` (the reset-lead edge) is classed paced, which is the safe side. One spec ambiguity: **N-8**. |
| **C8** `40be259d` reason | **MET** | Checked: `git diff 8aa205e5 40be259d -- src/machine include/aminds` is empty; `9e39f9f7` is the next commit on the first-parent line and changes the machine tree; `config.txt` is identical at `40be259d` and HEAD; the run sheet carries the statement (spec:165). |
| **C9** layout lottery in the denominators | **MET** | adr:181; spec:116 (last line), :194. |
| **C10** what cancels; 4.8 k | **MET** | adr:146, :154: 125,938 x 0.063 = 7,934, and 76,431 x 0.063 = 4,815, both checked. `T_P'` is added as a flag. |
| **C11** 229 measured | **MET** | adr:93; `0072:17`, `:37` and `0066:414` checked. 256 is kept with its reason, 512 is offered, and 4,095 is in Alternatives 4. The arithmetic is checked (3,420,160; 1,887,840; 27,361,280; 15,076,960). **The bound that rev 2 attaches to legal steps is wrong: BL-1.** |
| **C12** unlisted additions | **MET for the three named; rev 2 added two unlisted ones** | (xix)-(xxi) are listed. See **C-E**. |
| **C13** Gate 0 protocol gaps | **MET, with one defect carried into the annotation** | `gate0_research.md:351-363`. Annotation 4 repeats BL-1's misquote. |
| **N1** `:1308` | **MET** | `:1310` is correct. A sibling slip is new: **N-1**. |
| **N2** | **MET** | adr:228; `check_reference_frozen.sh:63-66` checked. |
| **N3** | **MET** | spec:50. |
| **N4** | **MET** | spec:116. |
| **N5** | **MET** | spec:96-97 (V2, V2b). |
| **N6** | **MET** | adr:92. |
| **N7** | **MET** | adr:151. |
| **N8** | **MET** | adr:152. |
| **N9** | **MET** | adr:121. The C11-atomics rule is not in A-Q1 (**C-E**). |
| **N10** | **n/a** | nothing was asked. |

### The design change for B2: Paula processed at each line's close on core 0

- **Is it a legitimate consequence of the answers? Yes. I agree that no A-Q2 is needed for it.** My reasons:
  - **(1)** Q2 says only "Paula's output stays on core 0". *Where* in core 0's schedule she runs is a schedule detail that Gate 0 never fixed. G0 F2 defines "the deferred shape" as "records queued, replayed elsewhere" (`gate0_research.md:114`), not "Paula at the boundary". The boundary placement came from rev 1's D2.8 wording, not from anything Francesco answered.
  - **(2)** Given Q3 (i), Paula-at-the-boundary is unsound (attempt 1 B2 (b)). Moving her inside the step is forced by his own answer, not chosen against it.
  - **(3)** It is the more conservative choice for ε = 0: it **is** the serial schedule's Paula (`am_bus.c:1274`, `bus_pa_through(bus, rec->serial, 0)` at the close).
  - **(4)** A-Q1 (i) (adr:290) and Gruppo 1 (a) (aq:18) put it before him explicitly, to ratify or strike.
- **ε = 0 and §4.4.**
  - Paula's sample *content* depends only on closed records and her own state. It is identical on any schedule that processes records in serial order (ADR-0067 D3 (a)).
  - With Paula on the bus's core, ADR-0067 D3 clause (b) (open-record reads "while the bus process is stopped") still holds unchanged, so C-0067-CORES's open-record question does not arise for this placement.
  - On the logged machine, samples and rows already go to separate rings, and the drain calls all samples before all rows (`am_bus.c:1521-1544`). The cross-stream interleaving is not part of any published output today.
  - **The output therefore stays identical to the serial schedule's, on one condition that the text does not yet state.** Paula must keep the serial schedule *whole*: the close, the end-of-step open prefix and the sync points. Processing at the close alone is not enough (**C-B**).

---

## 2. New findings

**BLOCKING** means a citation that does not carry its claim (Manifest §6.4), or a defect that stops Gate 2 passing forward. **CONDITION** means it must be fixed in revision 3 before A-Q1 goes to Francesco. **NOTE** means accuracy or hygiene, with no gate effect.

### BLOCKING

**BL-1 - "at most 1,155 line ends in one step" is attributed to ADR-0066 D2, which says the opposite, and it contradicts the ADR's own argument.**
- **Where:** adr:70 (Context 6 (b): "at least 577 and at most 1,155 line ends in one step (`0066:98`)"); adr:93 (D2.4: "at most 1,155 [read, `0066:98`]"); adr:246 (Alternatives 4: "no capacity failure on a legal step of up to 1,155 lines"); `gate0_research.md:361` (annotation 4, the same text).
- **What `0066:98` actually says:** a maximal blit is "131,072-262,144 colour clocks, **at least 577-1,155 line ends in one step, more under display and other DMA**". The 1,155 is the lower bound at 4 slots a word. It is not an upper bound.
- **The ratified text says there is no bound at all.** R-0068-FIFO, which the ADR cites in the same sentence: "No hardware bound exists ... a Copper list can starve it for as long as it runs" (`0066:320`).
- **Why the verification script passed:** `verify_quotes_gate1.sh:154` checks the string "at least 577-1,155 line ends in one step", which exists. It does not check the paraphrase, which is not in the source.
- **This is load-bearing, not cosmetic.** With an upper bound of 1,155, "no depth can meet a legal program" (adr:70, :93; the C13 support) would be false: a 1,156-deep queue would meet every legal program. Alternatives 4's rejection of the 4,095-deep queue ("it would add a failure the board does not have") would also lose its reason, because 4,095 > 1,155 would never fail. As written, the text tells Francesco both things at once.
- **Required:**
  - Write "at least 577-1,155, more under display and other DMA; no hardware bound exists (R-0068-FIFO)" in all four places.
  - In Alternatives 4, write "the plain board image runs a legal step of any length with no capacity failure (the host schedule replays inline)".
  - D2.6 (f) (6)'s synthetic step "of at least 1,155 lines" may stay as a test size.
  - Add a check line for the corrected paraphrase.

### CONDITIONS

**C-A - The collision accumulators' lock (ADR-0066 D4) is missing from the ownership rule, the wait-for table and the deadline list.**
- **Ratified text:** "The accumulators have **three writers** - Denise's fold ..., a reset's clear ..., the bus's read-and-clear at the merge - and they are three short critical sections **under one lock**" (`0066:140`). In code, the bus side is `am_denise_take_merge` (`am_denise.c:2208-2221`, called from `am_machine.c:320`), which writes `clx_due`, `due_key`, `clx_last`, `last_serial` and `last_key` inside `am_denise_t`.
- **Three conflicts in rev 2:**
  - **(a)** D2.3 requires "Every cell shared between cores has **one writer**" (adr:89). That is incompatible with a ratified three-writer, lock-protected cell, and Amends does not name ADR-0066 D4.
  - **(b)** adr:91 lists the accumulators among "Denise-written word[s] the bus reads". The bus also writes them, so they also fall under B1's requirement ("any word the bus writes", adr:90), which names only `ring_r`.
  - **(c)** The wait-for table (adr:102-109) and its acyclicity sentence ("core 1 waits only for a published record", adr:111) omit the lock, which both cores can spin on. The deadline's list of "**every** core-0 wait" (adr:114) omits it too. A worker that stops inside its critical section hangs core 0 at the merge with no `FATAL`. Acyclicity survives, but for a different reason: "no waiting inside" the critical sections (`0066:140`).
- Other core-0 waits that exist in ratified text and are not listed: any drain a machine reset or a sink attach/detach needs on cores (ADR-0066 D4: "a reset-only record is processed synchronously at `am_machine_reset` on the host"; C-0067-CORES: "the machine reset between barriers").
- **Required:**
  - D2.3 either (i) excepts the lock-protected accumulators by name, as a mutual-exclusion cell with its own ordering and spacing, or (ii) requires ADR-0080 to replace them with a single-writer form, which would amend ADR-0066 D4 (add an Amends row).
  - Add the lock, with both directions, to the table.
  - Mark (e)'s list as non-exhaustive and add the lock (its Δ bounded by the critical section, not by a replay) and the reset and sync drains.
  - Correct the acyclicity sentence.
  - Name the accumulators in B1's requirement.

**C-B - "Paula at each line's close" must be "Paula keeps the serial schedule whole on core 0".**
- adr:112 and :118 name only the close (`am_bus.c:1274`). The serial schedule also processes Paula's **open prefix at the end of every step**: "so every tap's sample reaches the sink by the end of the step that executed the tap - the Reference's timing, which the exporter's field partition (refexport.c) and the board's per-field audio controller (ADR-0056 A3.5) both rest on" (`am_machine.c:285-296`).
- That processing is gated off whenever `den_defer` is set (`am_machine.c:348`, `if (!machine->bus.den_defer && ...)`). A cores schedule that sets the deferred flag and adds only the close would deliver an open record's samples up to one line late.
- The exporter's partition is the Oracle's input, and samples may move across a field partition (ADR-0067 R-PA1 keys it on the step boundary after the wrap). That is a live ε = 0 risk on host and board. The text currently leaves it to ADR-0080's proof to discover.
- **Required:** D2.6 (c) and D2.8 should state that **on a cores schedule Paula's output runs exactly the serial schedule's processing points on core 0**:
  - the close (D3 (a));
  - the end of every successful step, open prefix (D3 (ii));
  - every sync point (reset, sink attach/detach, D3 (iv)).
  Only Denise's replay is deferred. Name the gate at `am_machine.c:348` as one ADR-0080 must split. Then Paula's samples *and their delivery points* equal the serial schedule's by identity. This also makes it explicit that ADR-0067 D3 (b) continues to apply because Paula stays on the bus's core.

**C-C - Two of Francesco's answers were given on premises that revision 2 withdraws; the ratification page must say so and let him reconfirm.**
- **Q3.** The reason he was given for (i) was "a wait at a line's start, **which is a barrier**" (RD:48, recorded as his reading at RD:71). Rev 2 withdraws that: it is "a second synchronisation point" that "the literal of Manifest 17.3 ... excludes" (adr:95).
  - A-Q1 (xviii) and aq:66-73 then offer only (a) or (b) for the Manifest. Both presuppose (i), and the text attributes to him a *new* reading he never stated ("Your reading of 'Q3 i' is that ...", adr:322; "La tua risposta Q3 (i) la legge così", aq:66).
  - aq:5 and aq:77 tell him "Le tue risposte non cambiano" and "Nessuna [A-Q2]".
  - Attempt 1 §6 said A-Q1 is the place to reconsider Q3 once the standing is described honestly. Rev 2's Consequences already names the alternatives (adr:262).
- **Q7.** His answer was "(a) a floor where capped" (RD:56, :75), on the premise that where R reads >= 100 the speedup is a floor. C7 showed the premise is wrong. Under rev 2 a paced R gives **no speedup at all**.
  - aq:41 explains the rule change honestly, but not its consequence: the windows where the Reference is paced (R0510-A: 99-102 on *State of the Art*) may yield no speedup figure for that title.
  - Q7 (c), the unpaced harness, is the alternative that would give one.
- **Required:**
  - Add one explicit line to A-Q1 and to the Italian page: "When you answered Q3 (i) I described the wait as a barrier; it is not, it is a second synchronisation point. Do you keep (i)? Alternatives: (ii), (iii), a 4,095-deep queue."
  - Add a similar line for Q7, with the consequence stated.
  - Mark RD:71's paraphrase with a rev note.
- I do **not** think this needs a new Gate 0 question or a block: it is the same decision with corrected premises, and it is his.

**C-D - "Q3 (i) returns to Francesco" is not yet a real stop, and (f) needs two precisions.**
- **(1) Who judges, and when, is not stated.** R-WORKER-DEADLINE (adr:226) has an owner (ADR-0080) and no trigger that routes to him. As written, ADR-0080's Gate 2 can FAIL on an unmet item and be revised around it, without ever declaring "cannot meet".
  - **Required:** the row's trigger reads: "ADR-0080's Gate 2 records D2.6 (f) (1)-(6) item by item as met or unmet; any item unmet after one revision returns Q3 to Francesco before R0541's Gate 3. A `FATAL` on a legal program in R0541's host proof or in any sitting returns Q3 to Francesco (not a repeat)".
  - D11's sitting rule already makes a `FATAL` "a stop with a finding". Add "and Q3 returns".
- **(2) The stop covers (1)-(5) only (adr:115).** Item (6), the host proof and its mutants, is the only *evidence* in the list. Its failure should return Q3 too.
- **(3) Item (6) asks for "the `FATAL` never firing" under adversarial delays.** A wall-clock Δ fires under any injected delay longer than Δ. ADR-0080 must split the obligation:
  - **logical liveness**: on host with unbounded adversarial delays, no wait is ever entered with no progress possible, shown by a predicate, not a timer;
  - **Δ's sufficiency**: derived for the board.
  Otherwise (6) is unsatisfiable, or satisfiable only by a host Δ that hides a deadlock.

**C-E - Two additions of revision 2 are not in A-Q1.**
- **(a)** D2.11 (adr:121): "Queue ordering is expressed with C11 atomics in `src/machine`, not ARM barriers". This is a binding constraint on ADR-0080, from attempt 1's N9, and is beyond Gate 0's text and the answers.
- **(b)** D10's R-BAR-SPACING row (adr:212): "its trigger fires in the form of D2.3's requirement". This changes a disposition Q10 approved as G0 section 14 had it ("stays").
- List both as (xxviii) and (xxix), and carry them into the Italian page.

### NOTES

- **N-1** adr:94 cites `am_bus.c:1232` as "where `bus_den_open` already refuses a full pool". `:1232` is the function's signature. The refusal is `:1236-1241`. This is N1's sibling.
- **N-2** D5.4 (adr:153) makes "too few counted fields" an invalidity, but gives no number. A print voids 32 fields, about 16 of the roughly 125 P fields a window. The threshold must be declared before any capture (D11 (c)). Name it for ADR-0080 or R0541's Gate 1.
- **N-3** The obligation does not name the worker's wake protocol as a premise. A lost wake would let the deadline fire on a legal program. R0536 closed R-BAR-LOSTWAKE for `LDAXR`+`WFE` on the control line. ADR-0080 must keep the worker's monitored word identical to the word core 0 stores when it publishes a record. Add it to (f) (2).
- **N-4** §14.3: the deadline's timer (`CNTPCT_EL0`) and the `FATAL` print belong to the HAL. A wait placed in `enter_one_cck` (`src/machine`) needs them through a hook or a returned status, never as inline system-register reads. D2.11's C11-atomics rule implies this; say it.
- **N-5** D2.6 (d)'s bound is derived "at a full-queue wait". It holds at every instant Denise produces a row, which is what the latch needs. At most D-1 records are unreplayed at the last hook, and at most one record closes between a hook and the next, in the same clock. State it that way, so ADR-0080 proves the general form.
- **N-6** D2.2 makes core 0's waits spins in tripwire images only (adr:88). If the shipped image's core 0 waits with `WFE`, the K image's P class differs from the shipped schedule in that detail. That is D6's own argument against a profiled control. Use spins in both, or disclose the difference.
- **N-7** Italian page: (ii)'s alternative ("ON as soon as R0541 freezes") is missing from Gruppo 5 (aq:52), yet it is a choice that is his. (xxvii)'s "P -> S drain charged to P" appears in no group. aq:41 calls the speedup "il rapporto Reference/nuova macchina", but it is `ratio_F / ratio_R` (new over Reference). The page never tells him he may strike a single item inside a group (A-Q1 asks "ratify or strike each"). The vocabulary (`FATAL`, `-flto`, PMU, `WFE`, p95, layout) is the vocabulary he has ratified in at least five earlier releases. It is understandable at that level; one gloss each for "per progresso" and "salto indiretto" would help.
- **N-8** Spec 4.5 case 1 ("R 90, F 80 -> speedup 0.889", spec:122) must build windows with `late == fields` on both arms, or under the rev 2 rule the speedup is not printed and the case contradicts itself. Say so.
- **N-9** D5.2's rule (no `WFE`/`WFI` on core 0 in a counted field) is policed only by the run-time cross-check. Add a structural check in R0541's Gate 3, with its mutant: in the K image, no `wfe`/`wfi` reachable from core 0's field loop outside the named park and halt routines. Also state that the cross-check's tolerance is derived before any capture.
- **N-10** The table row "Paula's cursor ... core 0: `bus_den_open`'s slot-reuse guard" (adr:106) describes a refusal that fails the step, not a wait. With C-B in force it never trips. Say "guard (never a wait)".
- **N-11** A-Q1 (i) (adr:290) lists three waits. D2.6 (e) lists four. Align them once C-A extends the list.
- **N-12** Cut 2 of the new DDI excerpt sits in the "permitted inaccuracy" text ("boundary condition effects ... should apply in the same way to the cycle counter PMCCNTR_EL0. However, this is not required"). D5.2's "Arm recommends" is a fair reading. My scan of D13's cycle-counter pages found no stronger statement. The rule is conservative whatever the reading, so the citation carries what it is used for.

---

## 3. Boundaries (rev 2 deltas only; attempt 1's table otherwise stands)

| boundary | delta |
|---|---|
| §15.6 State ownership | **Touched by C-A.** D2.3's one-writer rule meets a ratified three-writer cell. |
| §16.3 No hidden coupling | Paula's coupling is now named (adr:106, :112). **The lock's coupling is not (C-A).** |
| §4.4 / §17.8 (ε = 0) | The wait remains when-not-what. Paula is identical to the serial schedule **once C-B is stated**. |
| §14.3 No leakage | C11 atomics are named (adr:121). The timer and print through the HAL (N-4). |
| §6.3 / Francesco's authority | Q3's and Q7's premises changed; reconfirmation is owed (C-C). The Manifest is untouched. |

## 4. Scope

Nothing here sends the release back to Gate 0. The architecture is sound in kind, as attempt 1 said:
- Denise on core 1 first;
- the line-start wait, timing only;
- Paula on core 0;
- the one-worker C amendment, with an LTO-proof scan;
- an in-image S/P control, with a counter rule that closes the vacuous pass;
- the Reference rebuilt by base plus patch and read by `late == fields`.

BL-1 is a text correction in four places. C-A to C-E are text and register changes. None needs new research or a board run. Francesco may still reopen Q3 or Q7 at C-C's line; that is his, not a gate outcome.

## Gate 2 verdict (a recommendation for Francesco's approval, not a gate-pass)

**FAIL, attempt 2**, on one BLOCKING finding:
- **BL-1:** a [read] citation of `0066:98` that does not carry "at most 1,155". Its contradiction of "No hardware bound exists" undercuts the queue rationale presented to Francesco.

**Gate 2 can be re-attempted after revision 3** has:
- corrected BL-1 in adr:70, :93, :246 and `gate0_research.md:361`, with a check line for the corrected paraphrase;
- applied **C-A** (the accumulator lock in D2.3, the table, the deadline list and Amends), **C-B** (Paula keeps the serial schedule whole), **C-C** (Q3 and Q7 reconfirmation lines in A-Q1 and the Italian page), **C-D** (the stop registered with a trigger; (6) included; logical liveness separated from Δ) and **C-E** ((xxviii) and (xxix));
- updated the Italian page to match, including N-7.

Attempt 3 can be **scoped** to BL-1 and C-A to C-E: every attempt-1 item is met (table above), and nothing else in revision 2 needs re-review.
