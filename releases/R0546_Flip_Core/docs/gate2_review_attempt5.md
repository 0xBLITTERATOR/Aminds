# R0546 Flip Core - Gate 2 Architecture Review, attempt 5 (delta review)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). Francesco's Q10 set it ("Q10 sì, ADR-0084, Opus"), and Gate 0 decided the rule-13 escalation once (`R0546_Flip_Core.md:23`). It is also the frontmatter default of `gate-architecture-review`. Configured effort: **high** (`~/.claude/settings.json`: `modelSettings."claude-opus-5-5".effortLevel = "high"`). The repository's `.claude/settings.json` holds permissions only: no model and no effort. The Machine Timing override is closed (CLAUDE.md) and does not apply. I observed no fallback.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, *Human and AI Collaboration*; Roadmap section 3).

**What kind of review this is.** Attempt 4 (`docs/gate2_review_attempt4.md`, `514ba957`) recommended a **delta review** (its section 11), and that is what this is:
- the diff `git diff 514ba957 7aedb18e -- releases/R0546_Flip_Core/` read in full (546 lines; six files);
- every attempt-4 finding judged against it;
- the restored D12 read in full, against Francesco's answers, against the rest of the ADR, against revision 3's D12 (`eb7d6052`, extracted and compared clause by clause), and against ADR-0082 D3/D6 and ADR-0083 A4 (b), D1.4a, D1.7, D1.9, D2;
- the C1 fix checked against `src/hal/rpi4/main.c` and `am_bus.c`;
- the C2 restatement checked wherever it appears;
- A-Q1 and the Italian page checked for the delta.

I did not re-open settled areas. The delta touches nothing outside the release folder (`git diff --stat 514ba957 7aedb18e -- . ':!releases/R0546_Flip_Core'` is empty), and in `docs/prototype/` it touches only `README.md` (two added lines, nothing re-run). The prototype results attempt 4 reproduced byte for byte (P1, P3, P3c, P4) therefore stand unchanged.

**What was reviewed:** `main` at `7aedb18e`. Citation forms:
- `adr:n` is `docs/adr_0084.md` (rev 5, 116,019 bytes);
- `spec:n` is `specs/flip_core.md`;
- `it:n` is `docs/a_q1_domande.md`;
- `rd:n` is `R0546_Flip_Core.md`.

**Francesco's answers are normative and are not re-argued:**
- "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."
- "R0546 F-1 a; F-2 b; F-3 a": latency recorded, not judged; no Phase B, so a fixed-position tear is caught by his statement at (b); a grant of exactly five proceeds, with the measurement boot's figure shown first.

**Judged against** Manifest v2.1 (§4.4; §6.3-6.5; §7.2; §7.3 in v2.1's order, with Performance third and scanline determinism above the order; §7.5; §11.1; §14.2-14.4; §15.6; §16.2-16.3; §17.3), ADR-0052 A1.1, ADR-0082 D3 and D6, and ADR-0083 A4 (b), D1.4a, D1.7, D1.9 and D2.

Nothing in the repository was edited except this file. Nothing was committed or pushed. No ROM, ADF or firmware byte was used, and the board was not touched. Nothing is left running.

## What I ran

| what | result |
|---|---|
| `docs/sources/verify_quotes.sh` | **ALL QUOTATIONS PRESENT (159 checks)** |
| `docs/sources/verify_quotes_gate1.sh` | **ALL QUOTATIONS PRESENT (367 checks)**, including "D12.2"-"D12.7 exists" and "D12.4 has ten rows". As attempt 4 said, a grep proves a passage exists, not that the rule is right; I read D12 in full (section 3). |
| revision 3's D12 (`git show eb7d6052:.../adr_0084.md`, 9,079 bytes) against revision 5's (10,615 bytes) | every clause compared; the deltas are attempt 4's seven, plus **one unrequested change in row 1** (C-A1 below) |
| `main.c:3612-3640`, `am_bus.c:1566-1582`, `am_fb_rpi4.c:326-343, 498-507` | `on_frame` is called by the presentation drain (`am_bus_present`, from `ks_drain`) on core 0; the sink is made at `:3620` and `guest_run_kickstart` is at `:3632`; `fb_post_virt_offset` records `flip_resp`, `flip_yoff` and `last_flip_parity` whatever the echo; a readback of 0 gives `2 x AM_FB_RPI4_REQ_HEIGHT` |
| prototype README's cited lines (`smp_flip_worker_main.c:238`, `:255`) | as the note says: B post `t2 = next + 2000u * mf`; `fanc_max` from the absolute value |

## 1. What is genuinely new, and the boundaries

Nothing new enters with revision 5. The architecture is attempt 4's section 1: the C worker on core 2 under F1-F10, the run-time owner change of the mailbox, the SPSC cells, the anchored schedule, the cut at the field marker, the not-started path behind `g_fc_active`, and the declared freeze mode. **No new CPU state** (F1 forbids every `msr`).

The delta's only architectural move is C1's: **the cut hook's installation moves from the sink's creation into `fc_start`**. On the boundaries:
- **§14.4 HAL boundaries and §16.3 No Hidden Coupling:** this **removes** the hidden coupling attempt 4 found. The hook now exists only in the started mode, and its dependence on `g_fc_active` is stated in D3.2, D3.8, D6.1 and D8.7 and checked by M8.
- **§15.6 State Ownership:** `shown` now comes from the checked echo (N3), not from a parity recorded whatever the echo said. Residue: condition C-B5.
- **Amends row 12** now names ADR-0052 A1.1 and the invariant `back_parity == last_flip_parity ^ 1` as replaced in the started mode (attempt 4's N8). It is correct, and it is a ratified rule of Francesco's; see C-A6.
- §14.2, §14.3, §16.2 and §17.3 are unaffected by the delta.

**Priority order (§7.3, v2.1).** The delta improves Historical Fidelity (it restores the rule that judges the picture), Architectural Correctness (C1) and Reproducibility (the rule is in the document he ratifies). **Scanline determinism is untouched**: nothing in `src/machine`, `include/` or `reference/` is touched by any decision in the delta.

**ADR (§7.5).** ADR-0084 is still required, for attempt 4's reasons. The five parts are present, and D12 is back where the Decision part needs it.

## 2. Attempt 4's findings, one by one

| finding | verdict | evidence / residue |
|---|---|---|
| **B1** D12 deleted | **Resolved** | D12 is back at `adr:192-218` with items 1-7. F1-F7 are defined at `adr:196-202` and mirrored in SPEC 11.3 (`spec:227`). The ten rows are at `adr:204-213`. The folded R0544 acceptance and its contingency are at `adr:215-216`, G at `adr:217`, and A-Q4 (a)/(c) at `adr:218`. All seven of attempt 4's deltas are applied (section 3). **Residues, all textual:** C-A1 to C-A5. |
| **C1** cut hook installed before the grant decision | **Resolved** | `adr:54` (installed by `fc_start`, after `g_fc_active` and `back`), `adr:65` (not-started row), `adr:99` (D6.1), `adr:123` (D8.7); `spec:118-119` (4.3), `spec:123` (M8 and its mutant), `spec:137` (6.2), `spec:140ff` (the T-CUT not-started case and two mutants). Correct in every image (section 5). Residue: C-B4 (the view M8 is evaluated in). |
| **C2** what `late` = 0 proves | **Resolved for O2; two scoping residues** | Option (i) was taken. The restatement is honest in D12.3 F2 (`adr:197`), the D11 table (`adr:181`), D13 (`adr:223`) and A-Q1 (xxiv). Residues: in three places the restatement is unscoped, so it reads as true in O1 too; and the Italian page's section 0 says "mezzo periodo" and "mai uno strappo" without "in O2" (C-A7). |
| **C3** SPEC/ADR residues | **Resolved** | `fanc` is unsigned everywhere (`adr` D7.1, `spec:5`, FG4); `fancbad` is in both grammars; the B-post note is in SPEC 4.2 and the README; D12 references resolve (section 4). |
| **C4** unclassified must print the O1 fit | **Resolved** | `adr:170`, `spec:173ff` (9.3): the best sub-threshold fit, *U* at that sigma, *J*, and a blurred-O1 selftest. |
| **C5** M re-run at (b) | **Resolved; one residue** | `adr:133`, `adr:194`, `spec:213` (11.2) and 11.6: run once, with a pause and the figure given before boot 1. Residue: on a second failure the session decides on its own that the F boots go on (C-A4). |
| **C6** A-Q1 and Italian page | **Partly resolved** | All eight of attempt 4's section-7 items are present (ADR inline as [r5]; Italian as group K). **But the two lists no longer correspond**, and the Italian page keeps three stale or misframed statements (C-A6, C-A8). |
| N1 freeze mode compared with today | resolved | `adr:69`, R-FLIP-FIRMWARE (`adr:310`), SPEC 4.3, `it:9` |
| N2 `fw_mbox` basis | resolved | `adr:53`, `spec:118`; the verify script's arithmetic gives 144 and 192 |
| N3 `shown` from the checked echo | resolved, with a residue | `adr:54`, SPEC 3.3. Residue C-B5: index validation, and the stated reason why the 0 fallback is safe. |
| N4 readback 0 | resolved | `adr:65`, SPEC 4.3; matches `am_fb_rpi4.c:505-506` |
| N5 `hage_ms` | resolved | `adr:58`, D11 table: [proposal]; the uptime before the first read; 0.4 % and one in five |
| N6 *d* = 0 | resolved, but it exposes an older gap | `adr:93`, SPEC 5. The cap is applied only at *d* = 0, not to small *d* (C-A5). |
| N7 first step of *X* | resolved | `adr:171`, SPEC 9.3. Trivial residue N3. |
| N8 Amends 12 | resolved | `adr:297`. A-Q1 does not flag it (C-A6). |
| N9 the apply-instant assumption | resolved | `adr:171` |
| N10 the wording for a latched display read as O1 | resolved | `adr:164` |
| N11 the extra sitting and the physics | resolved | `adr:140` (D10). Residue C-B7: what a waiver does. |
| N12 Release Document | partly | the size sentence is fixed (`rd:96`); new stale cells (N1 below) |

## 3. The restored D12, in full

**Against attempt 4's seven deltas.**
1. **F2** is `late` = 0 and `early` = 0 only. `fage`, `fskew` and `frt` are printed per window and per title, not judged, and the latency clause is gone (F-1 a). **Applied** (`adr:197`).
2. **F5** adds `hage_ms` <= 2 s after `t` = 30 s, else undetermined, which is row 8. It keeps "`throttled` above 0 on an F boot is hard". **Applied** (`adr:200`).
3. **Ten rows**, with tier 3 in row 1, `firmware_same: no` in row 2, and `lag_noticed` beside a PASS reading "PASS, Q5 reopened". **Applied** (`adr:204-213`).
4. **The precedence sentence and the repeat bound.** **Applied** (`adr:203`).
5. **D12.5 and the contingency**, verbatim minus the review tags. **Applied** (`adr:215-216`); the only loss is "D1.9, D2" from the paragraph's heading, which is immaterial.
6. **G.** **Applied** and named (`adr:217`).
7. **A-Q4 (a)/(c)'s text.** **Kept** (`adr:218`).

F7 also correctly drops revision 3's "later by 10 ms on average" (`adr:202`), which matches D13 as restated.

**F1-F7 mirrored in SPEC 11.3.** Yes, clause by clause (`spec:227`). Only `max_step_cck` "recorded" is not repeated, which is harmless.

**The ten rows: complete, exclusive, decidable; tier 3 can never PASS.**
- *Exclusive:* they are exclusive by construction ("the first row that applies decides").
- *Complete:* row 10 is "otherwise".
- *Decidable:* every predicate reads a printed counter, a tier, a V-rule or a fixed key of `statement.txt`.
- *Tier 3:* it is named in row 1 (`adr:204`), in SPEC 11.3's hard list and in SPEC 11.4. A tier-3 reading cannot reach row 10. **Verified.** A selftest case "tier 3 with an otherwise perfect statement gives STOP" is not named; C-B1 asks for it.
- **Four defects in the rows' text** (all textual; none can turn a failure into a PASS):
  - **C-A1:** row 1's "F5 failing" collides with row 8.
  - **C-A2:** row 8's parenthesis contradicts the sentence two lines above it.
  - **C-A3:** under A-Q4 (a), a judged F4 failure has no row and would fall to PASS.
  - The SPEC contradicts row 10 on `lag_noticed` (C-A8).

**"PASS, Q5 reopened": consistent with F-1 (a).**
- F-1 (a) makes the *instrument's* latency reading recorded, not judged. It also says "if he perceives lag at sitting (b), his statement says so".
- Routing his own perception back to the question he answered (Q5) judges nothing on the instrument's behalf. It is the "the session proposes, never chooses" discipline applied to his own words. It matches R-FLIP-LATENCY's trigger (`adr:311`) and Q8 (a) ("only on a pass plus his statement").
- SPEC 11.5 already excludes "the delay of about a field" from "picture and sound as usual", so lag cannot enter by row 5 and be double-counted.
- **Consistent.** Two documents still say the opposite (C-A8).

**The folded R0544 acceptance against ADR-0083 and A-Q5 (b).**
- **Consistent with A4 (b).** ADR-0083 A4 (b) puts "the speedup reading ... and the two H boots of D2" on R0546's final image with "the fresh S boot the control needs". D12.2/D12.5 provide:
  - three F boots as the C' arm;
  - three S boots as the fresh control, R0543's `6c5b1c34` image (ADR-0082's ratification commit, so the pre-flip serial image, which is what ADR-0083 D1.4's control compares against R0540's F arm);
  - two H boots on *Capricorn One* and *Workbench 1.3* under ADR-0083 D2's rule.
- **The 3,200-field host check and the host Oracle "come first"** (A4 (b)): this is SPEC 13.8, at Gate 4, before the sitting. Carried.
- **D1.7 read for the C' arm in both A-Q5 branches** (Amends 11): coherent. `speedup_reading.py` stays unedited, and the machine diff is restricted to `src/machine include tools third_party reference` plus the declared `src/hal` list and D8.5's byte-proof. A-Q5 (b)'s H-image identity proof is unchanged from attempt 4.
- **The speedup verdict does not change the table:** consistent with ADR-0083 (AMBIGUOUS is "reported to Francesco"). Row 8's parenthesis contradicts it (C-A2).

**The contingency** (`adr:216`): "if F7 does not pass, the shipped image stays the flip-off one ... the C' arm ... must be taken from *its* boots in a later short sitting".
- The consequence is right: the S boots are the serial image, not the shipped cores image, so they cannot be C'.
- **The trigger is too narrow.** The shipped image stays flip-off on **any** outcome other than a PASS that is followed by the freeze. That includes:
  - row 1 (for example `throttled` on an F boot with a perfect statement);
  - row 2;
  - every PARTIAL;
  - a "PASS, Q5 reopened" that Francesco then declines.

  In each of those cases the C' reading taken from the F boots is not a reading of the shipped machine. Yet the precedence sentence says it is "the milestone's acceptance reading ... whatever the outcome is" (C-A3).

**G** (`adr:217`, SPEC 11.2 boot 9, 11.5 `g_sota_tearing`): coherent. It is his call, it runs after the H boots, and it uses the cut-off F image already in the build table. That it changes no outcome is implied, not stated (C-B1).

**A-Q4 (a)'s text** (`adr:218`) is kept, and the Italian A-Q4 (a) (`it:100`) quotes it. The gap is its routing (C-A3).

**The repeat bound** (`adr:203`, `spec:227`): "repeated at most once per boot; a second invalid boot of the same kind is a STOP".
- "Per boot" and "of the same kind" admit two readings: the same boot repeated, or the same failure class anywhere in the sitting.
- The intended one is evidently the first. The row a second invalid boot lands in (row 1, "every other validity failure is hard") is implied.
- Mechanical (C-B3).

**The measurement boot's re-run** (D9.7 `adr:133`, D12.2 `adr:194`, SPEC 9.5, 11.2, 11.6):
- run once, first, with a pause;
- the figure given in a message before boot 1;
- "aspetti il mio messaggio" in the run sheet.

This meets F-3 (a) in the normal case. On a second failure, "the F boots go on without a figure and say so" is a choice the session makes for him. Yet F-3 (a) was recommended to him on the ground that "the measurement boot shows you the real figure before sitting (b), and you can veto there" (attempt 3, F-3). With five buffers, his veto then has no figure behind it (C-A4).

## 4. Every D12 reference resolves

Enumerated by grep over the ADR, the SPEC, the Release Document and the Italian page:
- `D12.2` (3 + 2 + 1), `D12.3` with F2, F4 and F7 (9 + 1), `D12.4` with rows 1, 4 and 9 (7 + 5 + 1 + 1), `D12.5` (6 + 1), `D12.6` (1), `D12.7` (1 + 1), and bare `D12` (12 + 1 + 11 + 3).
- Every item and every F-rule exists.
- The row numbers cited outside D12 match the rows:
  - D11's fixed-position tear → row 4 (`adr:151`);
  - F5's undetermined → row 8 (`adr:200`);
  - R-FLIP-POWER → rows 1 and 8;
  - R-FLIP-CADENCE, A-Q4 and D4.1 → row 9;
  - SPEC 11.3's `throttled` on an F boot → row 1.
- There is no reference to a D12.1-only item, no `D12.8`, and no stale `D9.8`.

**All resolve.**

## 5. The C1 fix, in every image

- **F (flip and cut on), grant accepted.** `fc_start` stores `back`, sets `g_fc_active`, installs the hook, closes the mailbox and release-stores `ctl.start`, all in core 0's program order.
  - `on_frame` is called only by the drain on core 0 (`am_bus.c:1579`, from `ks_drain`), so the hook pointer and `g_fc_active` are read by the thread that wrote them. No cross-core ordering is needed.
  - Before `fc_start`, `g_fc_active` is 0, the hook is absent and the governor's own cut is R0543's, so a drain before `ks_on_start` behaves as R0543.
  - **Correct.**
- **F, grant refused (the not-started path, in the shipped image too).** No hook exists and `ks_cut` would return if it were called. `draw_idx` follows R0543's `back_parity` (T-CUT not-started case). This is exactly what attempt 4 asked for. **Correct.**
- **M and G (flip on, cut off).** `AM_CORES_FLIP_CUT` is undefined, so neither `ks_cut` nor the installing call is compiled, and the governor cuts with `g_fc_active` set (D6.3). **Correct**, but M8 as worded ("exactly one call site, in `fc_start`") must be evaluated in view F, or it fails on these images (C-B4).
- **Calibration image.** Refusals (18) and (19) exclude the cut, so there is no hook. **Correct.**
- **Every image built without the options.** Nothing is compiled. OFF identity holds by construction, unchanged.
- **Teardown** (D15.2) does not clear `g_fc_active`, so `ks_cut` stays active until power-off. Consistent.

## 6. Findings

### BLOCKING

**None.** No finding makes the release unsafe or undecidable, or contradicts Francesco's answers in a way the text cannot repair in place:
- no reading of the rows can turn a failure into a PASS, except under A-Q4 (a), which is not the recommended answer and is closed by C-A3;
- the mechanism and sitting (a) are untouched by the delta.

### CONDITIONS A - text edits before the Italian page is shown (Gate 1 author, targeted; no attempt 6)

These change the text Francesco is asked to "ratify as written", so they belong before A-Q1 goes to him. Each is a few words at a named place. As with ADR-0082's and ADR-0083's attempt-1 passes, a confirmation read of the listed places (and the verify script extended to grep them) suffices; no further Gate 2 attempt is needed.

**C-A1 - Row 1's "F5 failing" swallows row 8.** (`adr:204` against `adr:211` and `adr:200`)
- Revision 3's row 1 read "F5 failing (R0543's validity rules V1-V4, V6-V8 or its tier 3)".
- Revision 5 dropped the parenthesis. F5 now also contains tier 1 (so tier 2 "fails" it) and the `hage_ms` clause.
- Under "the first row that applies decides", a tier-2 or undetermined reading is literally a row-1 STOP, and row 8's F5 clauses are dead. Yet F5 itself says "a PARTIAL, row 8".
- *Fix:* restore the parenthesis and add "tier 2 and an undetermined reading are row 8".

**C-A2 - Row 8 contradicts the precedence sentence.** (`adr:211` "(the AMBIGUOUS reading of ADR-0083, or an undetermined throttle reading)" against `adr:203` "The speedup reading's verdict (UNAMBIGUOUS, AMBIGUOUS exit 4) does not change this table")
- AMBIGUOUS is ADR-0083's speedup verdict, not an ADR-0082 tier. The text is inherited from revision 3.
- *Fix:* replace the parenthesis with "(ADR-0082 D6's `n(H) < 5`, or an undetermined throttle reading)". SPEC 11.4 already reads that way.

**C-A3 - Two routing gaps in the restored D12.**
- (a) **A-Q4 (a).** D12.7 makes F4 judged, but *Instrument* is "F1-F3 and F6" (`adr:203`), so a failed F4 matches no row before row 10, which is **PASS**.
  - *Fix:* "under A-Q4 (a), F4 joins *Instrument* (rows 6 and 8)". Say the same in one clause in the Italian A-Q4 (a) (`it:100`).
- (b) **The contingency's trigger** (`adr:216`).
  - *Fix:* replace "if F7 does not pass" with "if the outcome is not row 10, or row 10 with Q5 reopened is not followed by his approval of the freeze".
  - Also add to the precedence sentence's speedup clause: "in those cases the C' reading of this day is printed as 'not the shipped image' and the acceptance waits for the later short sitting".

**C-A4 - A second failure of the measurement boot is decided for him.** (`adr:194` "the F boots go on without a figure and say so"; `adr:133`; `spec:213`)
- *Fix:* the pause stays. The session tells him there is no measured figure, and that the model's 13.5-15.1 % (five buffers) or 3.4-4.7 % (six) stands in its place. **He** says whether boot 1 goes ahead.
- This keeps F-3 (a)'s veto. The A-Q1 (xxii) [r5] text and Italian (xxxv) follow.

**C-A5 - *n_1* under O1 is uncapped, so F3's "`fsync` >= 1 by `t` = 60 s" can fail by construction.** (`adr:93`, `adr:183`, `spec:125ff` against `adr:198`)
- The first re-anchor is at field *n_1*, and `t` = 60 s is about field 2,800 after the start.
- With *d* measured from integer-microsecond `fanc` over about 300-field steps, the smallest non-zero *d* is about 0.0033 us a field. Then *n_1* = *b* / (24 *d*) is about 12.5 *b*, which exceeds 2,800 for any *b* above about 224 us, inside O1's possible range.
- N6's fix (*d* = 0 gives 100) shows the intent. It applies only at exactly zero, so the rule is discontinuous.
- *Fix:* *n_1* = min(100, max(1, floor(*b* / (24 *d*)))), with *d* = 0 giving 100. A smaller *n_1* only re-anchors more often, so it tightens the drift guarantee, and its cost (1/(12 *n_1*)) is printed as before.
- O1 is expected to end in S3, so this is an edge. But it is a declared rule that would STOP a good image.

**C-A6 - A-Q1: the two lists no longer correspond, and three [r5] items are missing.** (`adr:326`; `it:56`, `it:64`, `it:78`)
- The Italian page numbers revision 5's additions as a new group K, items (xxx)-(xxxvii). **The ADR's A-Q1 has no group K and no items (xxx)-(xxxvii)**: it marks the same content inline as [r5] inside (vi), (ix), (xv), (xxi), (xxii), (xxiv), (xxv), (xxvi) and (xxvii).
- An answer "A-Q1 sì tranne xxxiii" (the form `it:82` offers) would name an item the ratified text does not have. `it:56`'s "la lista segue riga per riga quella dell'ADR" is then false.
- *Fix:* add the same group K, with the same numbers, to the ADR's A-Q1 (keeping or dropping the inline marks), and add to both lists:
  - (xxxviii) `shown` derived from the checked echo, not from the recorded parity;
  - (xxxix) in the not-started path a readback of 0 behaves as today (1,024 rows, double-buffered);
  - (xl) **Amends 12: in the started mode ADR-0052 A1.1's "gov_prime starts on the other half" and the invariant `back_parity == last_flip_parity ^ 1` are replaced** by "D is none of busy, reserved, closing". A1.1 is a rule he ratified (R0456). Group J's "nessuna cambia una tua decisione, salvo la 3a, la 3b e l'11" (`it:78`) must add 12, or say why it does not change his decision.

**C-A7 - C2's restatement, scoped.** (`adr:13`, `rd:79`: "costs latency only"; `it:9`: "non è mai rimasto indietro di mezzo periodo ... mai uno strappo")
- These read as true in both branches. In O1, *L_late* is *b*/2, not half a period. A round trip above the sweep's `frt` max is not judged by `late` either; it can tear, and his statement catches it (row 4 or 7).
- *Fix:*
  - add "(O2)" in the three places;
  - add to F2 (`adr:197`) one sentence on O1: "in O1 a round trip above the sweep's `frt` max is not judged either; `frt` max is printed per window, and a tear it causes is caught by his statement".
- D12.3 F2, the D11 table, D13 and A-Q1 (xxiv) are already honest.

**C-A8 - `lag_noticed` and three stale Italian statements.**
- (a) `spec:227`: "The speedup reading's verdict **and `lag_noticed`** are printed beside the outcome and do not change it" contradicts row 10 and SPEC 11.4. Remove "and `lag_noticed`", and add "(beside row 10 it reads 'PASS, Q5 reopened', A84 D12.4)".
- (b) `it:16`: "(non cambia l'esito, ti viene riferito)" contradicts `it:9` and K (xxxi). *Fix:* "accanto a un PASS l'esito è 'PASS, Q5 riaperta' e il congelamento aspetta la tua risposta; accanto a ogni altro esito si stampa e basta".
- (c) `it:31`: "ora sono circa **98 KB**" is stale. The ADR is 116 KB, and he asked for a short one. Say 116 KB and why: D12 came back, plus the findings.
- (d) `it:50`: "a dispersioni grandi la lettura dice 'non classificata' e la release si ferma" is attempt 4's section 7 item 8, still in place. K (xxxvii) adds the truth beside it but does not correct it. *Fix:* "... si spende la seduta in più (a cui puoi rinunciare) e poi la release si ferma".

### CONDITIONS B - carried by Gate 3 (mechanical)

- **C-B1 - Selftest and outcome cases for the rule script.**
  - A tier-3 capture with an otherwise perfect statement gives STOP (row 1).
  - Tier 2, and `hage_ms` > 2 s, each give row 8 once C-A1 is applied.
  - Under A-Q4 (a), an F4 failure gives row 6 or 8.
  - G's capture and `g_sota_tearing` change no outcome. State that in SPEC 11.2.
- **C-B2 - Exit codes, one per outcome class.** `spec:227`'s "0 PASS (pending his words if absent)" contradicts row 3 (no `statement.txt` is not a pass), and "4 PARTIAL/AMBIGUOUS" mixes the table with the speedup verdict, which must not change it. Give separate codes, or a printed label with a code, to:
  - row 2 (not read);
  - row 3 (not a pass);
  - "PASS, Q5 reopened";
  - AMBIGUOUS, printed beside the outcome, not as it.
- **C-B3 - The repeat bound.**
  - Define "per boot" as the same boot (arm and title): its repeat, if invalid again, is a STOP in row 1. A different boot's first invalid capture is repeated once.
  - The V-rule "the firmware is his word" is satisfied by the key's presence; its value `no` is row 2, not row 1's "any other V-rule failure".
- **C-B4 - M8's view.** M8 is evaluated in view F (`AM_CORES_FLIP` and `AM_CORES_FLIP_CUT` defined). In the cut-off flip views (M, G), zero call sites and no `ks_cut` are the expected result, not a failure. The mutant "hook installed where `g_fb_sink` is made" runs in view F.
- **C-B5 - `am_fb_rpi4_fc_shown()`.**
  - Accept `flip_yoff / height` only if `flip_yoff % height == 0` and the index is below `nbuf`; otherwise return 0.
  - Verify and state why 0 is safe. The likely reason, to be confirmed from the code at Gate 3, not assumed: in the Kickstart image the measurement stages are compiled out (`main.c:3611-3615`), so the only post before `fc_start` would be the init's own `y = 0`, and a failed message leaves the allocation's offset 0 on the screen. If any other post can precede `fc_start`, the fallback must be the last successfully echoed index instead.
  - Add a host test of the accessor's three cases.
- **C-B6 - The board Oracle's FAIL on time** (fewer than 3,000 fields at 205 s, ADR-0083 D2.3) is an *instrument* failure (rows 6 and 8), not row 1. A hash difference is row 1. Add one selftest case each.
- **C-B7 - D10's waiver.** If Francesco waives the extra sitting, an unclassified reading is S4 at once. `flip_cal_reading.py` is then run with `--second-sitting`. Say so in D9/SPEC 9.3's exit codes (one clause).

### NOTES

- **N1 - Release Document.** `rd:32` still reads "revision 5 DONE ... (not committed by the Gate)", but it is committed at `7aedb18e`. Its evidence cell still says "(rev 4)", `rd:33` says "the three review files" (there are four, and five with this one), and `rd:101` is headed "after Gate 2 attempt 4". Attempt 4's N12 recurs.
- **N2 - `main.c:3631`** in `adr:99` and `spec:137` is `:3632` at the pin (`guest_run_kickstart`). The verify script greps the string, so nothing breaks.
- **N3 - D11's uniqueness bound** (`adr:171`): uniqueness needs only *L_max* <= 10, which is what gives "*J* below about 7.9 ms" (with *s_max* about 2.1 ms). "Below 10" gives about 6.9 ms. Pick one.
- **N4 - `verify_quotes_gate1.sh`** lists PIN5 above PIN4 in its header comment. This is cosmetic.
- **N5 - D3.2's "installs the cut hook"** should say "(in a cut-on image)", as SPEC 4.3 already does.

## 7. A-Q1 and the Italian page

- **Coverage of the delta.**
  - Attempt 4's eight omissions are all present.
  - The delta's own changes with substance are not all flagged: `shown` from the echo, readback 0 and Amends 12 (C-A6).
  - The trivial ones need no item: `fancbad` printed, *d* = 0 and the [proposal] tag on 2 s.
- **The Italian page is not ready to show yet.** It becomes ready once:
  - **C-A6**: the numbering matches the ADR, and the three items are added;
  - **C-A8 (b)-(d)**: the contradiction on `lag_noticed`, the stale 98 KB and the misframed large-spread sentence are fixed;
  - **C-A7**: "in O2" is added in section 0;
  - **C-A3 (a) and C-A4**: one clause each is carried to A-Q4 (a) and K (xxxv).
- Everything else on it is accurate against the ADR:
  - section 0's account of revision 5;
  - group K's content;
  - the A-Q4, A-Q5 and A-Q6 texts;
  - the one-line answer.

## 8. Size

- The ADR is **116,019 bytes** (revision 4: 97,767), above attempt 4's 104-105 KB estimate. The growth is:
  - D12, 10.5 KB, against revision 3's 9.1 KB: a tenth row, `hage_ms`, `lag_noticed`, `firmware_same`, the M pause and the C2 sentence;
  - A-Q1, now 7.4 KB, the largest paragraph in the file;
  - the revision 5 log entry, 1.7 KB;
  - about 4 KB of the N-fixes.
- Ratified ADRs of this milestone run 98-231 KB.
- **No trim is owed before ratification**, and I recommend none. Attempt 4's B1 was a trim that removed a rule, and every remaining paragraph is cited by a rule or by A-Q1.
- The conditions above add perhaps 1 KB.
- When the ADR moves to `docs/adr/` at ratification, the Status bullet and the revisions 4-5 log entries may be compressed to their commit hashes, as the house does. That is optional, and not a condition.

## 9. Convergence

- **The mechanism** has been reproduced in three reviews and is untouched by the delta.
- **Sitting (a)'s decision rule** converged at attempt 4 and is untouched by the delta, apart from wording.
- **Sitting (b)'s rule** is back, with every one of attempt 4's deltas applied.
- **Every remaining defect is a few words at a named place.** None can make a failed sitting pass under the recommended answers. The single path to a false PASS (A-Q4 (a)) is closed by C-A3.
- **What goes back:**
  - the A conditions, to the Gate 1 author, before the page is shown;
  - the B conditions, to Gate 3 with the release;
  - nothing to Gate 0.

## Questions Francesco must answer

**No new question.** Every condition takes its disposition from text the ADR already states, or from his answers. A-Q1, A-Q4, A-Q5 and A-Q6 stand, to be shown once the A conditions are applied.

---

## Verdict: **PASS WITH CONDITIONS** (recommendation for Francesco's approval, not a gate-pass)

**No BLOCKING finding.**
- B1 is resolved: D12 is restored, with F1-F7 in the ADR and mirrored in the SPEC, and ten ordered rows in which tier 3 can never pass.
- C1 is resolved in every image.
- C3, C4 and N1-N11 are resolved.
- C2, C5, C6 and N12 are resolved with residues.

**Conditions A (text, before A-Q1 and the Italian page go to Francesco; a confirmation read, no attempt 6):**
- C-A1: row 1's "F5 failing" parenthesis restored, so tier 2 and undetermined go to row 8.
- C-A2: row 8's "AMBIGUOUS reading of ADR-0083" removed.
- C-A3: (a) under A-Q4 (a), F4 joins *Instrument*; (b) the contingency's trigger becomes "not row 10 followed by the freeze".
- C-A4: on M's second failure, Francesco decides whether to go on.
- C-A5: *n_1* capped at 100 under O1.
- C-A6: A-Q1's group K mirrored in the ADR, plus three items (`shown` from the echo, readback 0, Amends 12 / ADR-0052 A1.1).
- C-A7: C2's restatement scoped to O2 in three places, plus one O1 sentence in F2.
- C-A8: the `lag_noticed` contradiction in SPEC 11.3 and `it:16`; the stale 98 KB; the misframed `it:50`.

**Conditions B (Gate 3 carries):**
- C-B1: selftest cases (tier 3 gives STOP; tier 2 and `hage_ms` give row 8; F4 under (a); G changes nothing).
- C-B2: exit codes per outcome class, with AMBIGUOUS kept apart.
- C-B3: the repeat bound per boot; the firmware V-rule routed to row 2.
- C-B4: M8 evaluated in view F.
- C-B5: the `fc_shown` index validated, and the 0 fallback justified.
- C-B6: the Oracle's time-FAIL is an instrument failure.
- C-B7: a waived extra sitting is S4 at once.

**The Italian A-Q page:** not ready to show today. It is ready once C-A3 (a), C-A4, C-A6, C-A7 and C-A8 (b)-(d) are applied to it.

---

## Confirmation read (conditions A and notes, applied at `dddead98`)

**Model:** Opus 5.5 (`claude-opus-5-5`), effort high, as above. **Read:** `git diff b85363f9 dddead98 -- releases/R0546_Flip_Core/` (five files; the review file itself is unchanged), the amended D12 in full, the ADR's A-Q1 groups D and K, SPEC 5, 9.3, 9.5, 11.2-11.6 and 14, and the whole Italian page. **Ran:** `verify_quotes.sh` gives **ALL QUOTATIONS PRESENT (159 checks)**, and `verify_quotes_gate1.sh` gives **ALL QUOTATIONS PRESENT (419 checks)**. Nothing was edited but this section. Nothing was committed, and nothing is left running.

| item | verdict | where checked |
|---|---|---|
| **C-A1** row 1's "F5 failing" | **CONFIRMED** | D12.4 row 1 spells out V1-V4, V6-V8 or tier 3, and sends tier 2, an undetermined reading and `hage_ms` > 2 s to row 8. This agrees with F5's "(a PARTIAL, row 8)" and with SPEC 11.4. |
| **C-A2** row 8's parenthesis | **CONFIRMED** | Row 8 now reads "(ADR-0082 D6's `n(H) < 5`, or an undetermined throttle reading)". No "AMBIGUOUS reading of ADR-0083" is left in any file. |
| **C-A3** (a) F4 under A-Q4 (a); (b) the contingency's trigger | **CONFIRMED** | (a) The D12.4 precedence sentence, ADR A-Q4 (a), Italian A-Q4 (a) and SPEC 11.4. (b) The D12.5 contingency now triggers on "not row 10, or row 10 with Q5 reopened not followed by his approval of the freeze", and the speedup clause prints "not the shipped image". Also in SPEC 11.4, A-Q1 (xxvii) and Italian (xxvii). There is no "F7 does not pass" left. |
| **C-A4** a second failure of M | **CONFIRMED** | D12.2 and D9.7, SPEC 9.5, 11.2 row (M) and 11.6, A-Q1 (xxii) and (xxxv), and Italian section 0, 0bis F-3 and (xxii)/(xxxv). The pause stays, the model's figures are named, and **he** decides whether boot 1 goes ahead. |
| **C-A5** *n_1* capped at 100 | **NOT CONFIRMED: one place missed** | It is correct in D5.3 (`adr:93`), SPEC 5, SPEC 9.3's annotation A-1 and the Italian group D. **But the D11 numbers table, `adr:183`, still reads "O1: floor(*b* / (24 *d*)), at least 1"**, which is uncapped. That place was named in C-A5. Being the table of "the numbers and who sets them", it now contradicts D5.3. Separately, A-Q1 group D (`adr:326`) reads "min(100, floor(b / 24 d))", without the floor of 1. *Fix:* in both places write "min(100, max(1, floor(*b* / (24 *d*)))), *d* = 0 giving 100 (D5.3)". |
| **C-A6** A-Q1 numbering and three items | **CONFIRMED** | The ADR's A-Q1 has group K (xxx)-(xl) with the same numbers and content as the Italian group K (eleven items). (xxxviii) `shown`, (xxxix) readback 0 and (xl) Amends 12 are in both, and (xl) is declared as changing his R0456 decision. Italian group J names 12. |
| **C-A7** C2 scoped to O2 | **CONFIRMED** | "in O2" is in the ADR's answers paragraph, in `rd:79` and in the Italian section 0 (O2 and O1 each get a sentence). D12.3 F2 carries the O1 sentence (`frt` max printed, a tear caught by his statement, rows 4 and 7). |
| **C-A8** `lag_noticed`, size, large spread | **CONFIRMED** | (a) SPEC 11.3 now prints `lag_noticed` beside every outcome and reads "PASS, Q5 reopened" beside row 10. (b) `it:16` matches row 10. (c) The Italian page says 120 KB, with the reason (the ADR is 120,059 bytes). (d) The large-spread sentence now spends the extra sitting, which he may waive, before the stop. |
| **N1** Release Document | **CONFIRMED** | STATUS, Gates rows 1 and 2, the evidence cell, "the five review files" and the questions heading are fixed. One new stale phrase of the same kind: the heading "Gate 2 attempt 5 conditions A applied (... text only, nothing committed)", though it is committed at `dddead98`. This is cosmetic and not a condition. |
| **N2** `main.c:3632` | **CONFIRMED** | ADR D6.1 and SPEC 6.2. No `:3631` is left. |
| **N3** uniqueness bound | **CONFIRMED** | ADR D11 "*L_max* is at most 10, that is *J* below about 7.9 ms"; SPEC 9.3 "<= 10". |
| **N4** script header | **CONFIRMED** | PIN, PIN0, PIN2-PIN6 in order. |
| **N5** "in a cut-on image" | **CONFIRMED** | ADR D3.2. |

**New defects:** none of substance. The conditions B are carried verbatim, both in SPEC 14 and in the Release Document. The status lines were updated consistently. The precedence sentence, rows 1-10, the contingency and the A-Q1 groups read coherently together. No reference broke: the script checks every D12 item, and I re-checked the rows cited from outside D12.

**The Italian page** (`docs/a_q1_domande.md`):
- Its own content is correct and complete against the ADR: status "PRONTA DA MOSTRARE", section 0's account of the conditions, groups A-K, A-Q4/A-Q5/A-Q6.
- The answer line reads exactly `R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b`.
- **It needs no edit.** It should be shown once `adr:183` (and A-Q1 group D's floor of 1) are fixed. A-Q1 asks him to ratify D1-D17 *as written*, and the ADR must not then disagree with itself on *n_1*.

**Overall: NOT CONFIRMED, on C-A5 alone.**
- The remaining fix is a one-cell edit (two places), with nothing to decide.
- After it, a grep for "floor(" in `docs/adr_0084.md` suffices as confirmation (every hit must carry `min(100, max(1,`); no further review is needed.
- Everything else is confirmed, and the page is then ready to show Francesco.
