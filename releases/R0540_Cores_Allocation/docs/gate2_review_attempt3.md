# R0540 Cores Allocation - Gate 2 Architecture Review, attempt 3 (convergence pass)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), per Gate 0's recorded rule-13 escalation (`R0540_Cores_Allocation.md:11`) and Francesco's answer "Q11 Opus" (`R0540_Cores_Allocation.md:68`). The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.

I read the settings rather than assume them:
- `.claude/settings.json` holds only `permissions`: no `model` and no `fallbackModel`.
- `~/.claude/settings.json` sets `claude-opus-5-5.effortLevel = "high"`, so **the configured effort is high, not max**.
- No fallback was observed.

**What I reviewed.** `main` at `399c4212`:
- `docs/adr_0079.md` rev 3, cited `adr:n`;
- `specs/reference_baseline.md` rev 3, cited `spec:n`;
- `docs/a_q_domande.md`, cited `aq:n`;
- `docs/gate0_research.md` annotations 4 and 6 (`:361`, `:363`);
- the Release Document, cited `RD:n`;
- `docs/q_domande.md`, the Italian page Francesco answered on 2026-10-10, cited `qd:n`;
- `git diff 76d4b6d5 HEAD`, which covers six files and nothing outside `releases/R0540_Cores_Allocation/`.

`git diff --quiet 3ad8061d HEAD -- src include tools tests CMakeLists.txt docs/adr` is empty, so the base claims still hold.

**What I ran.**
- `verify_quotes.sh`: **95 checks, ALL QUOTATIONS PRESENT**, rc 0.
- `verify_quotes_gate1.sh`: **160 checks, ALL QUOTATIONS PRESENT**, rc 0.
- Mutation tests of `checkwn` and `checkrc` on a scratch copy at `.claude/worktrees/r0540-g2c/`, deleted afterwards. Run from that path, two `checkgn` lines fail only because the pathspecs resolve relative to the subdirectory, so I excluded them from the comparison.
- Code read: `am_bus.c` 105-212, 1225-1280, 1328-1340, 1363-1388; `am_machine.c` 285-360, 1315-1335; `am_denise.c` 2199-2221; every `den_defer` site.
- Ratified text read: ADR-0066 `:98`, `:108`, `:140`, `:262-264`, `:316-320`, `:393`, `:414`, `:438`; ADR-0067 `:118-170`, `:190-260`, `:604-617`; `reference/README.md`.

`git status` is clean. Nothing was edited, committed or tagged. Nothing ran on the board. No ROM, ADF or firmware bytes appear here.

---

## 1. Closure (checked against the evidence, not against the revision log)

| item | verdict | evidence |
|---|---|---|
| **BL-1** | **MET** | **All four places are corrected:**<br>- Context 6 (b), adr:97;<br>- D2.4, adr:121 (it now gives "at least 577–1,155 ... more under display and other DMA" plus "no hardware bound exists");<br>- Alternatives 4, adr:280 (the reason restated as "the plain board image ... runs a legal step of any length with no capacity failure", which `0066:320` supports: "with no line attached nothing is retained and the plain board image is not exposed");<br>- G0 annotation 4, annotated in place (`gate0_research.md:361`).<br>**Every argument that leaned on the bound now rests on the right premise.** D2.4 says "the full-queue wait is reachable ... at any depth". D2.6 (f) (5) says the same, and A-Q2 (iv) says the 4,095-deep queue "still fails a legal program beyond 4,095 lines".<br>**The arithmetic is right.** The 1,155 is the 4-slots-a-word floor: 262,144 / 227 = 1,155, and 131,072 / 227 = 577. The only remaining "1,155" in the ADR is (f) (6)'s test size (adr:146), which is labelled "not a bound". The check lines exist, and mutants show they bite (section 2.3). |
| **C-A** | **MET** | **D2.3:** the named exception, with the requirement on ADR-0080 (adr:116-117).<br>**The written-words list** names all five fields `am_denise_take_merge` writes (adr:118). That matches the code: `am_denise.c:2208-2221` writes `clx_due`, `due_key`, `clx_last`, `last_serial` and `last_key`.<br>**The table** has the lock row, both directions (adr:134), and the reset and sink drains on the replay cursor (adr:132).<br>**Acyclicity** now rests on "no critical section contains a wait" (adr:140), which is `0066:140`'s own words.<br>**The deadline list** is non-exhaustive, with (5) the lock (Δ_lock) and (6) the drains (adr:145).<br>**Also present:** Amends row 12 (adr:315), D2.12 item 6 and A-Q1 (xxx).<br>Residuals are wording only (N3-4, N3-12; C3-5 on row 12's form). |
| **C-B** | **MET** | D2.6 (c) (adr:141-143) and D2.8 (adr:150) require exactly the serial schedule's four processing points. I verified the labels against `0067:197-213`. "Only Denise's replay is deferred." The `:348` gate is named, and the `checkl` line passes. The delivery-point test is stated, with four mutants. D2.10 and D2.12 item 7 carry it. ADR-0067 clause (b) (`0067:134`) still applies.<br>**One gap of naming:** the close is gated on `den_defer` too (`am_bus.c:1274`) and is not named as a gate (N3-1). The requirement and the "Paula only at the boundary" mutant cover it in kind. |
| **C-C** | **MET in form; two new defects in the text that meets it** | A-Q2 (adr:369-373) and A-Q3 (adr:375-380) exist, with options and recommendations. (xviii) is conditional on A-Q2 (i). The RD carries rev notes (RD:71, :75). The Italian page asks for reconfirmation (aq:7-11).<br>**But** A-Q2's "what changed" misstates what Francesco was told (**C3-1**, new evidence: `qd:25-32`), and its option (ii) is mis-described (**C3-2**). A-Q3's case against (c) contradicts the Reference's own definition (**C3-3**). |
| **C-D** | **MET** | R-Q3-RETURN (adr:260) has an owner (ADR-0080's Gate 2 reader), a router and three triggers. (6) is inside the stop (adr:147). The split is in place: Part 1 is logical liveness, by a predicate with the deadline disabled; Part 2 is Δ and Δ_lock, from the replay bound and the K image's worst field, with an injected clock (adr:146). D11 carries "returns Q3" (adr:268). **Judgeable: yes** (section 2.4), with two precisions (N3-5). |
| **C-E** | **MET** | (xxviii) adr:357; (xxix) adr:358; D10 adr:245. |
| N-1 | MET | adr:122: `:1232` is the signature; the refusal is `:1236-1241` (`checkl` passes). |
| N-2 | MET | adr:185, :268, (xxxiv). |
| N-3 | MET | adr:146 (f) (2). |
| N-4 | MET | adr:145, :153. |
| N-5 | MET | adr:144. The general form needs one refinement for resets (N3-3). |
| N-6 | MET | adr:115, (xxxiii). |
| N-7 | MET | (ii)'s alternative at aq:66; the P -> S drain at aq:47; the direction at aq:55; striking a single item at aq:13; the glosses at aq:24-25. |
| N-8 | MET | spec 4.5 case 1. |
| N-9 | MET | adr:180-181, (xxxiii), (xxxiv). |
| N-10 | MET | adr:135. |
| N-11 | MET | (i) at adr:325 and (e) at adr:145 list the same six waits. |
| N-12 | MET | adr:180. |

### The author's four judgement calls

1. **The lock as a named exception keeping ADR-0066 D4, rather than a single-writer replacement: agreed.**
   - D4 is ratified and carries its own interleaving proof that the merged set is schedule-independent (`0066:140`).
   - D4 itself rules out the obvious single-writer forms. A hand-off keyed on S+k-2 is impossible ("Denise cannot know k before the step ends"), and "a pause after each replay would deadlock at k ≥ 3".
   - The remaining single-writer form is a per-serial delta queue. That reintroduces the bounded capacity D2 chose against ("No queue of deltas and no bound to exceed", `0066:98`), which matters all the more now that no hardware bound exists (BL-1).
   - Mutual exclusion with no wait inside a critical section cannot form a cycle. Keeping D4 is therefore Architectural Correctness at no Fidelity cost, and the smallest change (§6.5).
   - The replacement stays open to ADR-0080 behind a further Amends row.
   - The RMW atomics the lock needs on core 1 are already provided for in W3 (the outline-atomic helpers, or `-mno-outline-atomics`).
2. **ADR-0067 D3 (i)-(iv) labels: correct.** They are the host schedule's four processing points as ADR-0067 numbers them (`0067:197-213`). Clause (b), the open record, is `0067:134`. Attempt 2's own "D3 (a)" for the close was the mislabel; the author's "(i)" is right.
3. **`checkrc` and `checkwn`** (mutants in section 2.3):
   - **`checkrc` fails closed on a mutated quote** (two mutants, both killed). But it is **redundant**: `plain()` already deletes every `*` (`verify_quotes_gate1.sh:14`), so plain `checkr` matches the same multi-line comment. I confirmed this by swapping `checkrc` for `checkr`: it still passes. That is harmless (N3-6).
   - **`checkwn` kills every exact regression to rev 2's phrasings**: "at most 1,155", including bold and across a line break; "up to 1,155 lines"; "an upper bound of 1,155 is"; and the full rev 2 sentence.
   - **It does not catch paraphrases**: "no more than 1,155", "1,155 ... at most", "at most 1155", "≤ 1,155", "at most 577–1,155".
   - That is what a fixed-string absence check can do. It is a regression guard, not a semantic one, and it is adequate given that the text was read semantically here.
4. **Amends row 12: the substance is right, the form sentence is wrong.**
   - "Annotates" is the right kind: D4's decision is unchanged.
   - Rev 3 inserted "row 12 ... annotates ADR-0066 D4" *between* "rows 7 and 8 are amendments" and "written `[Amended by ADR-0079 ...]`" (adr:300; rev 2's sentence at `76d4b6d5:...adr_0079.md:266` had no row 12). Row 12 now reads as if it were applied with the **Amended** label. That contradicts its own "annotates" (adr:315) and A-Q1 (xxx)'s "kept as written". **C3-5.**
   - The substance could also say how D4's "no waiting inside or outside them" reads on cores (N3-12).

---

## 2. New findings

**Definitions.**
- **BLOCKING**: a citation that does not carry its claim (§6.4), or a defect that stops Gate 2.
- **CONDITION**: must be fixed before Francesco sees A-Q1 to A-Q3.
- **NOTE**: may be fixed in the same pass or carried to ADR-0080 or R0541's Gate 1/3.

### BLOCKING

None.

### CONDITIONS

**C3-1 - A-Q2, (xviii) and the Italian page tell Francesco he was told "a barrier". The page he answered from never said that.**
- **Where:** adr:370 ("When you answered Q3 (i) on 2026-10-10 I described the wait ... as 'a barrier'"); adr:367 ("you did not state that reading (you answered Q3 (i) on the premise 'a barrier')"); aq:8, aq:83, aq:94.
- **Evidence:**
  - `docs/q_domande.md` contains the word "barrier" nowhere (`grep -n barrier` is empty).
  - Its Q3 (`qd:25-32`) says: "(i) il core 0 aspetta un attimo all'inizio della riga successiva ... Questo però è una *tua lettura* del Manifest §17.3 ("nessuna attesa tra core dentro una riga"): io la leggo così, per l'ADR-0072 invece sarebbe (ii)."
  - His recorded answer, "R0540: Q1 a, Q2 sì, Q3 i, ...", follows that page's one-line form (`qd:85`, Italian "sì"). The English RD (RD:48), the only text with "which is a barrier", offers no answer line.
- **Consequence:**
  - The premise he actually received was, in substance, the *narrower* reading D2.5 needs: a wait at the start of the next line is not "inside a line".
  - What he was **not** told is that 17.3 also says the barrier is "the machine's only synchronisation point", which this wait breaks literally (ADR-0063 D1), and that ADR-0072 Q4 called a wait at a line start forbidden, a difference of position only.
  - Reconfirmation is still owed (C-C stands). But "I described it to you as a barrier" and "you did not state that reading" are statements to the decision-maker about his own record that his record does not bear out. Attempt 2 prescribed the "barrier" sentence from RD:48 without checking `q_domande.md`. This is new evidence, not a reopening.
- **Required:** rewrite "What changed" in A-Q2, the parenthesis in (xviii), and aq:8/:83/:94 along these lines:
  - "The Italian question presented (i) as a reading of 'no cross-core wait inside a line'. It did not tell you that §17.3 also says the barrier is the only synchronisation point, which this wait breaks literally, nor that ADR-0072 Q4 called a similar wait forbidden. The English Release Document called it 'a barrier', which is wrong."
  - Keep the reconfirmation question unchanged.
  - Mark RD:71's rev note accordingly: it says he "answered 'Q3 i' to a question that called the wait 'a barrier'", which is true of RD:48 but not of the page he answered.

**C3-2 - A-Q2 option (ii) is mis-described: it does not remove "the deadline machinery".**
- **Where:** adr:371 ("(ii) ... no second synchronisation point and no deadline machinery"); aq:98 ("nessun limite di tempo da costruire").
- **Evidence:** D2.6 (e)'s waits (2)-(6) exist on any cores schedule whatever Q3 says:
  - the boundary merge wait (ADR-0066 D4);
  - the P -> S drain (F9);
  - the accumulators' lock;
  - the reset and sink drains.
  
  A-Q1 (i) puts the per-progress deadline on all of them. Part 1 of (f) (the wait-for graph, the progress sources, the wake protocol) also applies to them.
- **What (ii) removes:** the full-queue wait, the second synchronisation point and its standing (Amends 7, 8, (xviii), R-QUEUE-WAIT-READING), and R-Q3-RETURN.
- **Required:**
  - State that in A-Q2 (ii) and aq:98.
  - Optionally say that (ii) would fail R0522's frozen 585-line step on a cores schedule (D2.4).
  - A-Q2's recommendation (adr:372, aq:102), "the only option under which no legal program stops the board", should read "the only option designed here under which ..., given ADR-0080's proof". (iii) is not designed (N3-11).

**C3-3 - A-Q3's case against (c) contradicts the Frozen Reference's definition.**
- **Where:** adr:378 ("(c) ... changes both images, so the baseline stops being the Reference (Alternatives 10)"); adr:379 ("(c) would replace the Reference with something else"); adr:286; aq:114, :117.
- **Evidence:**
  - `reference/README.md:3-8`: the Frozen Reference is "the machine tree (`src/machine`) and its headers (`include/aminds`) ... and nothing else". The HAL is not part of it.
  - D7.1 itself chose `40be259d`'s HAL as "the latest HAL the Reference machine ran with", which is a choice about the R arm, not the Reference.
  - An unpaced governor is a HAL change. The machine tree would still pass D7.2's identity proof.
- **Why it matters now:** under the corrected rule (A-Q3's own consequence), (c) is the only option that yields a speedup on every title, including *State of the Art*. That makes its stated cost decision-relevant. This is new evidence plus a new question, not a reopening of C7.
- **The true costs are real:**
  - the R arm no longer runs the HAL the Reference ran with;
  - the F arm is not the image that ships;
  - two purpose-built images with their own builds and checks;
  - the layout lottery is unchanged.
- **Required:** state those costs in A-Q3 (c), Alternatives 10 and aq:114/117, instead of "stops being the Reference". The recommendation (a) can stand on its other reason (the rule is the safe one, and the missing figure is a fact about pacing).

**C3-4 - The answers can contradict each other, and the page does not say what happens then.**
- **Where:** aq:13, :29-33, :122; adr:323, :296.
- **What presupposes A-Q2 (i):**
  - A-Q1 group 1: (i), (xxx)-(xxxii), D2.5-D2.6, "the wait at the next line's start";
  - (xxii) "with the wait a shallow queue costs only time";
  - Amends rows 7-8, R-QUEUE-WAIT-READING and R-Q3-RETURN.
- **The problem:** the page asks A-Q1 first and offers the one-liner "A-Q1: sì a tutti i gruppi ...; A-Q2: (i)". An answer such as "A-Q1 gruppo 1: sì; A-Q2: (ii)" has no stated resolution.
- **Required:** one sentence in A-Q1 and on the page: "If A-Q2 is not (i), group 1, (xxii), Amends 7-8 and the two register rows are not ratified as written; the ADR returns for a revision on the branch you choose before ratification." Better still, put A-Q2 before group 1 on the page.

**C3-5 - Amends row 12's ratification label.**
- **Where:** adr:300.
- **Required:** reword so rows 7 and 8 take `[Amended by ADR-0079 ...]` and row 12 takes `[Annotated by ADR-0079 ...]`, matching row 12's kind (adr:315) and A-Q1 (xxx). See judgement call 4.

### NOTES

- **N3-1** C-B names one `den_defer` gate (adr:142, D2.12 item 7, (xxxi), aq:19). Point (i) is gated too: `am_bus.c:1274`, `if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }`. D2.6 (c) cites `:1274` as the host's close without saying it is skipped when deferred. Name both gates (`am_bus.c:1274`, `am_machine.c:348`). Points (iii) and (iv) are not gated. Owner: ADR-0080.
- **N3-2** `bus_den_open` has a second caller outside the hpos-0 clock: `am_bus_den_machine_reset_end` (`am_bus.c:1384-1388`; the third, `:1303`, follows the pool reset at `:1300` and cannot refuse). D2.5 places the wait at `:120` only. ADR-0080 must state whether the reset drain (D2.6 (e) (6)) empties the pool first, so this open never refuses, or whether the wait applies there too.
- **N3-3** N-5's general form says "at most one record closes between a hook and the next". A machine reset closes a record between hooks (`am_bus.c:1370-1381`). That record is `reset_only` and produces no row (`am_bus.c:1378`, `am_denise.c:2150`), so the row bound holds. ADR-0080 should state the form as "at most one *row-producing* record".
- **N3-4** The acyclicity sentence (adr:140) lists the wait types but not why core 1's wait for a record and core 0's wait for the replay cursor cannot be active together. The reason is that the queue cannot be empty and full at once, and that the boundary merge waits for serial ≤ S+k-2 while core 1 idles only once every closed serial ≤ S+k-1 is replayed. ADR-0080's (f) (1)-(2) must give it; the predicate in (6) would catch a violation.
- **N3-5** In (f) (6), "delayed **without bound**" should read "arbitrary finite delays, unbounded relative to Δ", so that the test terminates. Its mutant "a per-step deadline" cannot be killed with the deadline disabled; move it to (8), where a long step of short replays kills it with the injected clock.
- **N3-6** `checkrc` is redundant, as described in judgement call 3. `verify_quotes_gate1.sh:5`: the rev 3 sentence was spliced into the middle of the header comment ("emphasis markers Revision 3 (...) ... (asterisks, backticks)").
- **N3-7** spec:9 still cites "PROPOSED revision 2". Spec 4.5 case 2b (spec:126), "a median over the exact ones only", should read "over the windows where both arms are exact" (spec 4.4). The output for "R exact in some windows but no window where both arms are exact" (floors only) is unstated. Both are Gate 3's to settle.
- **N3-8** Italian page:
  - aq:5 "Le ho fatte tutte" does not agree with "errori" ("Li ho corretti tutti").
  - aq:11 says Q10 "non cambia", while group 6, (xxix), changes a Q10 disposition.
  - aq:20 says a `FATAL` on a legal program returns Q3 "prima che si scriva codice". Only trigger (a) is before code; a `FATAL` comes from the host proof or a sitting, after it.
  - One gloss for "punto di sincronizzazione" (a moment where one core stops until the other catches up) would help him judge A-Q2.
- **N3-9** A-Q3:
  - (d) is distinct from (a) only as **pre-registration**: naming the speedup's title before the sitting. "You can add it after the sitting" (adr:379, aq:117) removes that value. Either offer it as pre-registration or drop it.
  - A real option is missing: where R is paced, print the **labelled upper bound**. An "at most" below 1 proves the new machine slower than the Reference, even where no speedup can be claimed (cf. Q7 (b)'s example). Offer it or say why not.
- **N3-10** adr:142: "ADR-0067 D3 rejected the closed-records reading" is ADR-0067 **Decision (1)** (`0067:604-617`). The quotation itself is correct.
- **N3-11** See C3-2's last bullet.
- **N3-12** Row 12, and adr:134 for the core assignment:
  - Say how D4's "no waiting inside or outside them" reads on cores: the acquire spin is the lock itself, bounded by one critical section, and no other wait surrounds the sections.
  - The table assigns "a reset's clear" to core 1. If ADR-0080's reset drain processes the reset-only record on core 0, the clear is core 0's. "Either core" already covers it; say so.

### 2.3 Mutation record (scratch copy, deleted)

| mutant | result |
|---|---|
| ADR gains "at most 1,155" / "\*\*at most\*\* 1,155" / "at most⏎1,155" | `checkwn` FAIL (killed) |
| ADR gains "up to 1,155 lines" / "an upper bound of 1,155 is" | FAIL (killed) |
| ADR's corrected phrase reverted to rev 2's "at least 577 and at most 1,155 line ends in one step" | two FAILs (presence and absence; killed) |
| G0 annotation "1,155 is a floor ... not a ceiling" altered | `checkw` FAIL (killed) |
| `checkrc` quote: "step" -> "line"; "rest" -> "rests" | FAIL (killed) |
| `checkrc` replaced by `checkr` on the same quote | still PASS (redundant, not wrong) |
| paraphrases: "no more than 1,155", "1,155 ... at most", "at most 1155", "≤ 1,155", "at most 577–1,155" | not caught (expected of a fixed-string check) |

### 2.4 Is the liveness obligation judgeable?

**Yes.**
- **Part 1** is a predicate a Gate 2 reader can check edge by edge: "the producer of the awaited progress is runnable and is not itself blocked on the waiter", evaluated at every wait entry and every poll. With two cores, every cycle has length at most 2, so a one-step predicate is a complete deadlock detector. It needs per-thread state instrumentation in the pthread proof, which is implementable.
- **Part 2** has a judgeable criterion: Δ ≥ the derived one-record replay bound times a stated margin, checked against the K image's worst field. "Fires only on a stopped core" is a target bounded by that derivation. With `DAIF` masked and no OS, a replay's time is bounded by the record caps and the worst memory latency.
- **R-Q3-RETURN** makes failure route to Francesco: item by item, after one revision, before R0541's Gate 3.
- **Precisions:** N3-4, N3-5.

### 2.5 Are A-Q1 (i)-(xxxiv) complete?

**Yes.** I enumerated every rev 3 change that binds ADR-0080 or R0541 beyond Gate 0's text and the answers:
- the D2.2 shipped spins;
- the D2.3 lock cell;
- D2.6 (b), (c), (e) (5)-(6) and (f) (1)-(8);
- the D2.6 stop;
- the D2.8 split;
- D2.10's delivery-point test;
- D2.11's atomics and the HAL timer;
- D2.12 items 6-7;
- D5.2's structural check and tolerance;
- D5.4's minimum;
- D10's R-BAR-SPACING, R-DN4 extension and R-Q3-RETURN;
- D11;
- Amends 12.

Each maps to an item in (xiv), (xv) or (xxviii)-(xxxiv). D7.5's consequence is A-Q3. Spec case 2b applies (xii). The Italian groups cover all 34 items once each, with (xviii) separate.

### 2.6 The Italian page

- **Faithful to the ADR** except where the ADR itself is wrong (C3-1, C3-2, C3-3) and in N3-8's slips.
- **Understandable to a non-developer at the level of his earlier ratifications.** The groups, the one-line answers and the glosses work. "Sezione critica", "vivezza logica" and "predicato" are new, but each is explained by its own sentence (aq:18, :20).

---

## 3. Boundaries (rev 3 deltas only)

| boundary | delta |
|---|---|
| §15.6 State ownership | The three-writer cell is now named, kept and required in a cell of its own (C-A met). |
| §16.3 No hidden coupling | The lock's coupling and both Paula gates. The second gate is unnamed (N3-1). |
| §4.4 / §17.8 (ε = 0) | Paula's samples and delivery points match the serial schedule by identity once both gates are split. |
| §14.3 No leakage | The timer and the print go through the HAL (N-4 met). |
| §6.3 / Francesco's authority | Reconfirmation is asked (C-C). The description of what he was told is wrong (C3-1), and the options and costs are mis-stated (C3-2, C3-3). These are fairness defects, not authority defects: the Manifest is untouched. |

## 4. Scope

Nothing sends the release back to Gate 0, and nothing changes Gate 1's architecture. Every condition is a text correction in A-Q2, A-Q3, A-Q1's preamble, the Amends intro and the Italian page. None needs research, a build or the board.

## Gate 2 verdict (a recommendation for Francesco's approval, not a gate-pass)

**PASS WITH CONDITIONS, attempt 3.**
- BL-1, C-A to C-E and N-1 to N-12 are met.
- No new BLOCKING finding.
- The architecture is unchanged and sound in kind, as attempts 1 and 2 found.

**Must be met before Francesco sees A-Q1, A-Q2 and A-Q3** (and the Italian page):
- **C3-1:** what he was told at Q3 (the Italian page never said "barrier").
- **C3-2:** (ii) does not remove the deadline machinery; "only option" qualified.
- **C3-3:** (c)'s cost stated against the Reference's actual definition.
- **C3-4:** what happens if A-Q2 is not (i).
- **C3-5:** row 12's label.

These are text edits. A reader can check them by diff without a fourth full Gate 2 attempt: re-run both quote scripts, and add `checkw` lines for the new A-Q2 wording if wanted.

**Can wait** (same pass if convenient, else ADR-0080, R0541's Gate 1, or R0540/R0541's Gate 3):
- N3-1 to N3-5, N3-10 and N3-12: ADR-0080 and R0541's Gate 1. N3-1 is a one-line naming fix worth doing now.
- N3-6 and N3-7: R0540's Gate 3, with the spec and the script.
- N3-8 and N3-9: with the C3 edits to the Italian page, before it is shown, since that page is being touched anyway.
