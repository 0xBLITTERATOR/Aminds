# R0546 Flip Core - Gate 2 Architecture Review, attempt 4 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). Francesco's Q10 set it ("Q10 sì, ADR-0084, Opus"), and Gate 0 decided the rule-13 escalation once (`R0546_Flip_Core.md:23`). It is also the frontmatter default of `gate-architecture-review`. Configured effort: **high** (`~/.claude/settings.json`: `modelSettings."claude-opus-5-5".effortLevel = "high"`). The repository's `.claude/settings.json` holds permissions only: no model and no effort. The Machine Timing override is closed (CLAUDE.md) and does not apply. I observed no fallback.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, *Human and AI Collaboration*; Roadmap section 3).

**How "blind" was kept.**
- I read attempt 3's findings first, because judging whether they are resolved is part of the task.
- I then formed my reading of revision 4 from the sources, the HAL code, my own rebuilds and my own derivations.
- Only after that did I read the prototype README's conclusions, the Release Document's "Gate 1 revision 4" section and the ADR's revision log. I did not treat the author's self-assessment as evidence.

**What was reviewed:** `main` at `df7884b9`. Citation forms:
- `adr:n` is `docs/adr_0084.md` (rev 4);
- `spec:n` is `specs/flip_core.md`;
- `it:n` is `docs/a_q1_domande.md`;
- `rd:n` is `R0546_Flip_Core.md`;
- `proto/<file>:n` is a file in `docs/prototype/`.

**Francesco's answers are normative and are not re-argued:**
- "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."
- "R0546 F-1 a; F-2 b; F-3 a": latency recorded, not judged; no Phase B, so a fixed-position tear is caught by his statement at (b); a grant of five proceeds.

**What it was judged against:**
- Manifest v2.1:
  - §4.4 and §6.3-6.5;
  - §7.2, and §7.3 in **v2.1's order** (Historical Fidelity, Architectural Correctness, **Performance**, Maintainability, Reproducibility, Development Convenience, with scanline determinism above the order). The brief quotes v1.3's order; v2.1 governs;
  - §7.5, §14.2-14.4, §15.6, §16.2-16.3, §17.2-17.3, §17.8, §28.3.
- ADRs:
  - ADR-0072 Context 12, D6, Q4 and Q7;
  - ADR-0073 S5;
  - ADR-0075 D5;
  - ADR-0079 D2.3 and D3;
  - ADR-0081 D2.4 and D4;
  - ADR-0082 D1, D3 (the tiers: "tier 3 (STOP) = an adverse unit not covered") and D11.4;
  - ADR-0083 D1.7, D1.9 and A4 (b).
- `src/hal/rpi4/`:
  - `main.c`: `gov_prime` `:1230-1235`; `ks_on_start` `:1919-1945`; the Kickstart stage `:3605-3640`; mid-run `gov_prime` calls `:2357, 2486, 2531`;
  - `am_fb_rpi4.c`: `mbox_call` `:186-217`; `fb_post_virt_offset` `:326-343`; the grant `:410-545`.
- R0510's register row and R0544's frozen tools.

Nothing in the repository was edited except this file. Nothing was committed or pushed. No ROM, ADF or firmware byte was used, and the board was not touched. The scratch tree `/home/francesco/projects/r0546-g2d-scratch/` was deleted, and nothing is left running.

## What I ran

| what | result |
|---|---|
| `docs/sources/verify_quotes.sh` | **ALL QUOTATIONS PRESENT (159 checks)** |
| `docs/sources/verify_quotes_gate1.sh` | **ALL QUOTATIONS PRESENT (324 checks)**. A grep shows that a passage exists. **It cannot show that a section is missing** (B1). |
| **P3**: `git archive df7884b9` (`git diff 62c53946 df7884b9 -- src include tools third_party tests CMakeLists.txt` is empty), the wiring patch, the five `smp_flip_*` files, `aarch64-none-elf-gcc` 15.2.1, `-DAMINDS_SMP=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON` | builds; the only warnings are pre-existing LTO ones in `freestanding.c`/`am_sha256.c`. `flip_worker_scan.py --selftest`: **byte-identical to `p3_flip_scan.out`**, with F1-F8 and F10 PASS and **17 mutants each failing its own rule alone**. Frame `sub sp, sp, #0x290` = **656 bytes**. **`fw_mbox` is 0xc0 = 192 bytes at `0x714bc0`** (64-byte aligned); `fw_hist` 0xc80 at `0x714c80`. The real `check_den_worker.sh` and its `--selftest` both **PASS** on the image that holds both workers. |
| **P3c**: the same tree plus `p3c_cal_like_wiring.patch`, `-DAMINDS_SMP_CORES=OFF` | builds; F-scan with selftest **byte-identical to `p3c_flip_scan_cal_like.out`**. **Exclusive/LSE census: 0 instructions.** `fw_mbox` 192 bytes at `0x3aaec0`. The listing is 148,321 lines against the README's 147,002, which is immaterial. |
| **P4**: `p4_reading_null.py 1000 300` | **byte-identical** to `p4_reading_null.out` (62 s on 4 cores) |
| **P1 spot-check**: `e_n5_p2_o2s2`, `u_n5_p1_o2s2`, `m5_MUT_NO_BUSY` rebuilt from `p1_explore.c` (inputs unchanged since revision 3: `git diff eb7d6052 df7884b9` touches neither `fc_cells.h` nor `p1_explore.c`) | **all three byte-identical**: 7,303,876 states and 0 violations; 478,869 violating runs (first M4); 27,672 violating runs |
| Reviewer derivation 1 (the O2 span bound and the region-based *phi*) | correct; see section 9 |
| Reviewer read of `main.c` (where the sink, and therefore the cut hook, is made against `fc_start`) | the hook would be installed **before** the grant decision (C1) |

## 1. What is genuinely new

Gate 0's escalation is not re-litigated. The new architecture is unchanged since attempt 3:
- a second C worker on a secondary core, whose rules F1-F10 are the inverse of W1-W9;
- a peripheral (the property mailbox) that changes owner at run time;
- a lock-free single-producer/single-consumer publication protocol;
- presentation scheduled from a prediction anchored by an undocumented firmware tag;
- the cut at the field marker;
- photographs used as evidence that sets numbers.

Revision 4 adds three things:
- **a not-started path compiled into the flip image behind a run-time word `g_fc_active`** (D3.8, D8.7);
- **a declared freeze mode in the shipped image** (a hung core-2 transaction freezes the picture; there is no hand-back);
- **one initialisation exception to one-writer-per-cell** (Amends 3b).

**No new CPU state**: F1 forbids every `msr`, and `DAIF` stays all 1 (re-verified on the rebuilt image).

## 2. Against the Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4): untouched.** No process waits on the cells, the hold is outside the line schedule, and nothing in `src/machine`, `include/` or `reference/` changes (D15.3-D15.4).
- **Historical Fidelity:**
  - Whole frames, one field per frame, are what the tube showed.
  - The latency is now stated per branch and correctly (D13).
  - The cadence cost of five buffers is now stated as events (13.5-15.1 %).
- **Architectural Correctness:**
  - The mechanism has now been reproduced in three consecutive reviews.
  - Revision 4's subtraction removed the clusters where attempts 2 and 3 found blocking defects: Phase B, the exact locator and the latency clause.
  - **But the product sitting's decision rule (D12) was deleted with them** (B1).
- **Performance:**
  - A third core spins (R-FLIP-POWER).
  - Its throttle reading can no longer go stale silently (`hage_ms`, `hfail`).
- **Maintainability:**
  - Smaller and simpler.
  - The size claim is partly an artefact: 9.0 KB of the 27 KB removed is the missing D12 (section 10).
- **Reproducibility:** the prototype is byte-reproducible (P3, P3c, P4 and three P1 runs, all reproduced here). The Oracle at ε = 0 is unaffected by construction.
- **Development Convenience** plays no role.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** HAL only. There is one new reader site of `field_lace`/`field_lof` (`ks_cut`), under ADR-0072 Q7 as Francesco reopened it.
- **§14.3 No Leakage:**
  - F9 polices the includes.
  - F10 polices data addresses, and **now also `fw_mbox`'s line alignment and whole-line size**. I reproduced this, including the two new mutants.
- **§14.4 HAL boundaries:**
  - The mailbox's ownership is now consistent with D3.8: there is no core-0 flip after the start. **Attempt 3's C1 is resolved.**
  - **A new seam:** the cut hook in the not-started path (C1 below).
- **§15.6 State Ownership:**
  - `back`'s initial value written by core 0 is named (Amends 3b).
  - `ctl.shown` carries the on-screen index to core 2.
  - Residue: `shown` is derived from a parity recorded without checking the echo (N3).
- **§16.2 Component Isolation:** F1-F10 and the unchanged Denise scan, reproduced.
- **§16.3 No Hidden Coupling:**
  - F5's dependence on core 2's health query is now explicit (`hage_ms`).
  - The cut hook's dependence on `g_fc_active` is not stated (C1).
- **§17.3:** the cells are not a synchronisation point. Teardown waits outside any line.

## 4. Does it need an ADR (§7.5)?

**Yes, ADR-0084.** The reasons stand:
- a placement;
- amendments of ADR-0074 D8.1-D8.2, ADR-0075 D5 (3a) and ADR-0079 D2.3 (3b, new);
- the reopening of ADR-0072 Q7;
- the formal amendment of ADR-0072 Q4.

The five §7.5 parts are present. The Alternatives are now design alternatives only (13 is Phase B, dropped by F-2).

**One invariant is replaced without an Amends row:** ADR-0052 Amendment A1.1's "the back buffer starts on the half other than the one last flipped" and the invariant `back_parity == last_flip_parity ^ 1` (`main.c:1901-1906`). In the started mode they are replaced by "D is none of busy, reserved, closing" (SPEC 3.3). See N8.

## 5. Attempt 3's findings, one by one

| finding | verdict | evidence / residue |
|---|---|---|
| **B1** F2's latency clause cannot be met; D13's model is wrong | **Resolved in content; its home is gone** | F2 is reduced to `late` = 0 and `early` = 0 (`spec:226`). D13 is restated per branch (`adr:194-197`); O2 "about *J* plus the region's width" matches my derivation. `it:15` is corrected. **But F2 is defined only in the SPEC: `adr:197` points to "D12.3 F2", which no longer exists (B1 below).** *L_late*'s O2 basis overstates what `late` = 0 proves (C2). |
| **B2** the O2 latch locator ignores jitter | **Resolved** | The region rule (`adr:161`): *X* = the readable steps reading A, `band` or `mixed`, in a span of at most ceil((*s_max* + *J*)/1 ms). I derived the bound and the safety of *phi* = *phi_1,first* - *J* independently (section 9); both are correct. "Needs no statistics" and "whatever its timing" are gone. P4 gives the residual chances. |
| **C1** no immediate-flip fallback can exist | **Resolved; one new seam** | D3.8's table is complete for the mailbox. **The cut hook is installed where `g_fb_sink` is made (`spec:137`), which in the Kickstart stage precedes the grant decision (`main.c:3620` before `:3631`).** This contradicts D3.8's "no cut hook" in the not-started row (C1 below). |
| **C2** cost of five understated | **Resolved** | Stated as events in D4.1, Consequences, A-Q4, A-Q6, `it:23`, `it:92`, `it:116`. Matches `p1_timed.out` table C. |
| **C3** outcome table classifies the same failure two ways | **Partly resolved, in the SPEC only** | The precedence sentence, `firmware_same: no` and the repeat bound are in `spec:226-230`. **The ADR has no rows (B1). The SPEC's ten-row summary maps no row for R0543's tier 3**, which ADR-0082 D3 makes a STOP and revision 3 had in row 1. A tier-3 reading would therefore fall to row 10, PASS (B1). `firmware_same: no` is "not a pass" with no next step (B1). |
| **C4** stale throttle reading | **Resolved** | `hage_ms` <= 2 s after `t` = 30 s, else undetermined (row 8). `hfail` is published (`proto/smp_flip_worker_main.c:199`). Residue N5. |
| **C5** SPEC carries revision 2's text | **Resolved for the named items; new dangling references** | `spec:36`, `spec:260`, A2's "three options", refusals (14)-(20), the calibration ELF's scan set (`spec:160`). **The SPEC now defers to "A84 D12.2/D12.3/D12.4/D12.5", eight references to a section that does not exist (B1).** SPEC 4.2 still says the prototype "carries all of it", but its B post is still timed from the target (`proto/smp_flip_worker_main.c:238`) while SPEC 9.2 times it from A's issue (C3). |
| **C6** A-Q1 omissions | **Mostly resolved** | All twelve of attempt 3's items are present or gone with Phase B. New omissions are in section 7. |
| N1 `fw_mbox` lines | resolved | reproduced: 192 bytes, 64-aligned, F10 plus 2 mutants |
| N2 initial `back`, s0 | resolved | Amends 3b; `ctl.shown` (`proto/...main.c:173-175`). Residue N3. |
| N3 O1 ends in S3 | resolved | `adr:170` |
| N4 edge count | resolved | V >= 16 (P4 `vmin`, reproduced) |
| N5 thresholds | resolved | the remaining [proposal]s carry reasons; residue N5/N6 |
| N6 `fskip` cost | resolved | `adr:93`; residue N6 (*d* = 0) |
| N7 M boot decoupled | resolved | `adr:133`; new sequencing gap (C5) |
| N8 Part A values | resolved | `adr:127` |
| N9-N12 | resolved | |
| N13 readback 0 | resolved | residue N4 (the not-started geometry) |
| N14 *N_max* | resolved | |
| N15 teardown | resolved | confirmed: the Kickstart stage "runs until power-off" and nothing on core 0 calls the mailbox after it (`main.c:3605-3640`), so no `WARNING flip-mbox` can end an F capture |
| N16 RD | resolved | `rd:32` says revision 4 is "not committed by the Gate", but it is committed at `df7884b9` (N12) |
| N17-N20 | resolved | |

## 6. Findings

### BLOCKING

**B1 - Revision 4 deleted D12 whole. The product sitting therefore has no pass rule, no outcome rows and no folded R0544 acceptance in the document Francesco ratifies. The ADR cites the missing section 29 times and the SPEC 8 times.**
(`adr:22-220`: the headings run D11 at `:149`, then D13 at `:192`; revision 3 had "D12 - The product image and sitting (b)", 9,032 bytes, `eb7d6052`.)

*What is missing* (each item is cited but defined nowhere in revision 4):
- **F1 alive**: `fstall` = 0, no `flip: refused`, `fmis` = 0, no `WARNING`/`FATAL`, `Delta fl` >= 1 per window. Cited at `adr:65` "F1 fails".
- **F3 anchored**: `fanc` <= *b*/2 and "at least one re-anchor by `t` = 60 s". The first clause survives only in D11's table; the second is lost.
- **F6**: `mix` = 0 with the cut on.
- **F2, F4, F5, F7** are cited (`adr:13, 58, 80, 151, 197`), but their text exists only in `spec:226-234`.
- **The outcome table** "D12.4 rows 1-10". It is cited from D3.3, D4.1, D11, Consequences, R-FLIP-CADENCE, R-FLIP-POWER and A-Q4. The SPEC holds a one-line summary (`spec:230`) that itself says "the ten ordered rows of A84 D12.4 are the rule".
- **D12.2**: the boots and their stops.
- **D12.5**: the folded acceptance of ADR-0083 A4 (b). This covers the C' arm, the S control, the H boots and the reading of ADR-0083 D1.7 that Amends 11 and both branches of A-Q5 rely on (`adr:267, 305`), plus the contingency if F7 does not pass.
- **D12.6**: the optional diagnostic boot G (`adr:101`; `spec:220` boot 9).
- **D12.7**: A-Q4 (a)'s formula and (c)'s consequences (`adr:303`; `it:94` still quotes the formula).

*Why it is blocking:*
- **It makes the release undecidable at sitting (b).** Q4 ("judged by a rule declared before capture"), Q6 ("the pass rule's structure ... your statement deciding") and Q8 (a) ("only if sitting (b) passes") all depend on a rule that the authoritative document (Manifest §11.1: the ADR wins over the SPEC) no longer contains.
- **It is contrary to Q4 and Q9.** The folded acceptance sittings of ADR-0083 A4 (b) have no decision text.
- **A-Q1 asks Francesco to "ratify D1-D17 as written"** (`adr:297`, `it:52`), and items (xxv)-(xxvii) describe content that is not written.
- **The SPEC's summary, the only surviving text, has a gap that can accept a regression.** R0543's tier 3 (ADR-0082 D3: STOP) appears in no row: SPEC 11.3's hard list ends at "any other V-rule failure", and tier 3 is a tier, not a V-rule. A tier-3 reading therefore falls to row 10, **PASS**.
- **Gate 3 cannot fix this mechanically.** It is normative text Francesco must ratify, and the ten rows have never existed in ADR form.
- **The quotation scripts could not catch it.** They prove that passages exist, not that sections do.

*Required fix (Gate 1, a bounded restoration, not a redesign).* Restore D12 from revision 3 (`eb7d6052`, `adr` lines 190-217 there) with only these deltas:
1. **F2** as `spec:226` has it: `late` = 0 and `early` = 0. `fage`, `fskew` and `frt` are printed per window and per title with the outcome. The latency clause is gone (F-1 a).
2. **F5** adds `hage_ms` <= 2 s in every window after `t` = 30 s, else "undetermined". It keeps "`throttled` above 0 on an F boot is hard".
3. **The ten rows** in the order of `spec:230`, with three additions:
   - **row 1 (hard) includes R0543's tier 3**, as revision 3's row 1 did;
   - **row 2, `firmware_same: no`**: the sitting is not read, R-FLIP-FIRMWARE's trigger has fired (sitting (a)'s numbers are void), and the release returns to Francesco. The session may propose re-running (a) but never chooses;
   - **`lag_noticed: yes` beside a PASS** is reported as "PASS, Q5 reopened (R-FLIP-LATENCY)", and the freeze waits for his answer. This is what `adr:284` already states as the row's trigger.
4. The precedence sentence and the repeat bound of `spec:226`.
5. D12.5 and the contingency, verbatim from revision 3, minus the review tags.
6. D12.6 unchanged.
7. D12.7: either keep A-Q4 (a)/(c)'s text, or withdraw A-Q4 (a) from `it:94`.

Then re-check that SPEC 11.2-11.6 agrees line by line. Expected size: about 6-7 KB, which brings the ADR to about 104-105 KB. **A delta review of this section and of the conditions below should suffice for attempt 5** (section 11).

### CONDITIONS (to be met in the revision, before A-Q1 goes to Francesco)

**C1 - In the not-started path, the cut hook would be installed and would run.** (`adr:65` "no cut hook", `adr:123` D8.7; `spec:137` "installed by `am_fb_rpi4_set_cut_hook` where `g_fb_sink` is made"; `main.c:3620` makes the Kickstart sink before `guest_run_kickstart` at `:3631`, whose `ks_on_start` calls `fc_start`.)

- In an F image whose grant is refused, the hook as specified is already installed. `ks_cut` would then:
  - call `set_field`;
  - call `fc0_cut` against a `back` word nobody consumes (zero, since `fc_start` never ran);
  - so move `draw_idx` away from R0543's toggling.
- **The shipped image's refusal mode would then not behave "as R0543's"** (D3.8, Consequences): core 0 could draw into the buffer on the screen.
- The same placement also lets a cut that falls between the sink's creation and `fc_start` (if any drain runs there) read the zero `back`. D3.2's initial-value exception exists precisely to prevent that.
- *Required fix:*
  - install the hook in `fc_start` after it succeeds, or make `ks_cut` return at once when `!g_fc_active`;
  - add a row to `check_flip_mbox.sh` (hook installation after `g_fc_active`) and a mutant;
  - add a T-CUT case with `g_fc_active` = 0 showing that `draw_idx` toggles exactly as `back_parity`.
- This is mechanical, and Gate 3 can do it once the SPEC says so.

**C2 - *L_late* = P/2 in O2 does not implement what F-1's check is said to be.** (`adr:13`, `adr:181`, `adr:197`; `rd:79`; `it:12`)

- The ADR says the instrument's one schedule check is that "the flip core never misses a vertical blank while a picture is waiting". Its basis for P/2 is that "a flip later than half a period is nearer the next blank than its own, i.e. the blank was missed".
- Under O2 that is not what misses a blank. By D11's own derivation, the product post lands before the latch if its issue is no later than **`fskew` max of the sweep** after the target and its round trip is within the sweep's `frt` max. *phi* = *phi_1,first* - *J* buys exactly that margin and no more (section 9).
- A flip issued between about `fskew` max and 10 ms late misses its latch and shows one period later. **`late` = 0 does not see it, and neither does `fage`** (publication to issue).
- In O2 this costs latency only, never a tear. It is therefore not a safety defect. It is a §7.2 honesty defect in the one check F-1 kept.
- *Required fix:* choose one.
  - (i) **Restate.** "`late` = 0 proves core 2 never fell half a period behind its schedule; a flip that missed its latch is not detected, and costs one period of latency." Correct `adr:13`, `adr:181`, `adr:197`, `rd:79`, `it:12` and A-Q1 (xxiv).
  - (ii) **Also print a recorded, unjudged counter `lmiss`.** It counts flips whose `fskew` exceeded the sweep's `fskew` max or whose `frt` exceeded its `frt` max: the condition under which D11's derivation no longer guarantees the latch. (ii) adds one counter and no rule.

**C3 - SPEC and ADR residues that Gate 3 would otherwise carry.** All are mechanical.

- `fanc`:
  - "the signed difference" (`spec:127`) vs. an unsigned maximum in the grammar (`adr:109`, `spec:152` `fanc=D`, FG4 "non-negative");
  - the prototype publishes the maximum of |`fanc`| (`proto/smp_flip_worker_main.c:255`);
  - pick one.
- `fancbad` is "counted in the stat cell" (`adr:93`), but neither D7.1 nor SPEC 7.1 prints it. Print it, or drop it.
- `spec:105`: "the prototype ... carries all of it". Its B post is timed from the target (`:238`), whereas SPEC 9.2 and D9.4 time it from A's issue. Say "shape only; the B post's timing base differs".
- Once B1 is fixed, re-point the SPEC's eight D12 references and re-verify the rows' numbering cited from the ADR (rows 1, 4, 8 and 9 match `spec:230` today).

**C4 - An unclassified reading must print what lets Francesco see an O1 blur.** (`adr:170`: "the stop is right and its label may be wrong, so the finding quotes *J* and *U*")

- *U* is defined only from the fitted sigma, and an unclassified reading has no accepted fit. So "quotes *U*" is not decidable as written.
- *Required fix:* `flip_cal_reading.py` prints, on every unclassified or S4 result:
  - the best sub-threshold O1 fit (sigma, *phi_w*, explained / read, read / *V*);
  - *U* at that sigma;
  - *J*.
- Its selftest gains a blurred-O1 case.
- This turns D11's honesty claim into printed quantities (§6.4).

**C5 - If the measurement boot is re-run at sitting (b), Francesco must still see its figure before he judges.** (`adr:133`; `spec:190`, `spec:216`; F-3 (a): "the measurement boot shows him the real repeat/drop figure before sitting (b), where he may still stop it")

- Run sheet (b) carries the M figures in a box written before he boots.
- If M is re-run at the start of (b), the box is empty when he looks.
- *Required fix:* in that case run sheet (b) has a pause after boot (M). The session reads the capture and gives him the figure before boot 1. Alternatively, (b) is split. Also bound M's re-run (once; a second failure is a Gate 3 finding reported with the sitting, not a STOP of it).

**C6 - A-Q1 and the Italian page** (section 7): add the items listed there.

### NOTES

- **N1 - The freeze mode in the shipped image is acceptable as disclosed, and the comparison should be stated.**
  - Today's `mbox_call` has no time-out (`am_fb_rpi4.c:195-208`). The same firmware fault (a mailbox that never replies) today **hangs core 0, and with it the machine and the audio**.
  - With the flip core, the picture freezes while the machine, the audio and the Oracle run on.
  - Say so in D3.8's last row and in R-FLIP-FIRMWARE: it is a strictly milder failure of the same fault, not a new one.
  - A bounded wait in `fw_mbox_call` is not recommended: a late reply could be taken as the next transaction's.
- **N2 - `fw_mbox`'s 192 bytes are correct but have no stated basis.**
  - The largest message is the health query's 12 words (48 bytes, `proto/...main.c:71-80`), so one line suffices.
  - Say "three lines, mirroring core 0's 144-byte `g_mbox` rounded up", or use 64 (§7.2).
- **N3 - `ctl.shown` comes from `last_flip_parity`, which `fb_post_virt_offset` records whether or not the echo matched** (`am_fb_rpi4.c:342`).
  - If the re-init's `y = 0` post were refused after an earlier stage left `y = 512`, core 0's first D would be the buffer on the screen.
  - `am_fb_rpi4_fc_shown()` should derive the index from the checked echo (`fb->flip_yoff / height`, when `flip_resp` is success).
- **N4 - The not-started path's geometry at a readback of 0 is unspecified.**
  - D3.8 says "the requested value is never assumed", and also "as today". Today assumes 2 x 512 (`am_fb_rpi4.c:505-506`).
  - State that in the not-started path a readback of 0 behaves as today: 1,024 rows, double-buffered. Then "never assumed" applies only to N.
- **N5 - `hage_ms`**: decidable and sound. Three small additions:
  - mark the 2 s bound [proposal] (two health periods is a convention);
  - define the value before the first successful read (`t_read` = 0 gives the uptime, so undetermined: say so);
  - note that a single failed query trips it only if a status line falls in the few milliseconds the next query is deferred (about 0.4 % per failure), and two consecutive failures trip it with probability about one in five.
- **N6 - *n_1* under O1 divides by *d*.** If every `fanc` reads 0 (*d* = 0), the rule is undefined. Say "*d* = 0: *n_1* = 100".
- **N7 - "The first step of *X* in circular order"** (`adr:171`, `spec:177`) needs the definition P4 uses (`latched_ok`): the start of the smallest circular span holding *X*. It is unique while *L_max* < 10, that is *J* below about 7.9 ms. Above that, O2 is near-vacuous; name it.
- **N8 - Annotate ADR-0052 A1.1 and the `back_parity == last_flip_parity ^ 1` invariant** (`main.c:1901-1906`) as replaced in the started mode (Amends 12 names ADR-0052 D2 only).
- **N9 - The O2 span bound assumes the apply instant lies in [issue, reply]**, the first fact behind AR, [unverified]. A firmware that processes after its reply lengthens the A region and reads unclassified (S4). That is a safe stop; name it in D11.
- **N10 - "A latched display read as O1 ... costs latency only"** (`adr:164`) is incomplete. The meaningless *b* also sets *L_late* = *b*/2 and F3's bound, so F2/F3 would likely fail at (b) and give a PARTIAL. P4 makes this case vanishingly rare (0 of 10,000), so it is a wording fix.
- **N11 - In O1 with a large spread, the one extra sitting sees the same physics** (unclassified 35.7 % at 1.0 ms and 95.7 % at 1.8 ms, P4) and will very likely reproduce the result. This is attempt 3's B2 lesson in a milder form, because here both readings are stops. Say in D10 that the extra sitting helps against capture and reading defects, not against the physics, and that Francesco may waive it.
- **N12 - Release Document:** `rd:32` "revision 4 DONE ... (not committed by the Gate)" is stale (`df7884b9`). `rd:96`'s "about 98 KB (revision 3: 124.8 KB)" should say that 9 KB of it was the deleted D12.

## 7. A-Q1's completeness: what it omits or misframes

Checked against `adr:297` and `it:52-74`:
1. **D12 does not exist.** Items (xxv)-(xxvii) describe a sitting-(b) rule that is not written (B1). "Ratify D1-D17 as written" cannot be answered until it is.
2. **Tier 3** as a hard outcome, **`firmware_same: no`'s disposition** and **`lag_noticed` beside a PASS** (B1's deltas 3).
3. **O2's *phi* rule**: *phi_1,first* - *J*, and the fact that a misplaced *phi* costs latency only. (xxi) gives the classification but not the phase. `it:42` says only "un po' prima di quella zona".
4. **What `late` = 0 proves** (C2): (xxiv) and `it:12` present it as "never misses a vblank".
5. **The cut hook installed only when started** (C1, once fixed), under (ix)/(xviii).
6. **The M boot's re-run at (b) and the pause it needs** (C5), under (xxii).
7. **The unclassified result's printed fit** (C4), under (xxi).
8. Misframed: `it:46` says that at large spreads "la lettura dice 'non classificata' e la release si ferma". **It first spends the one extra sitting** (N11).

## 8. §6.4: every remaining rule against printed quantities or ADR-fixed numbers

**Decidable from printed quantities, with a basis:**
- the O1 search and its 90 % ([proposal], stated);
- *V* >= 16 (computed, reproduced);
- the O2 span *L_max* from `fsp` max and *J* (derived; verified in section 9);
- *J* from the step lines' exact extremes;
- *U*, *b*, *e_fit* (formula in `spec:176`);
- *phi* in both branches;
- *n_1* (except *d* = 0, N6);
- H_guard and S2;
- VA1-VA3;
- S1-S4;
- the anchor window;
- `fstall` 50 (arithmetic shown);
- the teardown wait;
- the stack bound (declared a margin);
- the `hage_ms` bound (needs its [proposal] tag, N5).

**Not decidable, or with a wrong basis:**
- **the whole of sitting (b)'s rule** (B1);
- **"the finding quotes *U*"** on an unclassified reading (C4);
- ***L_late*'s O2 basis** (C2);
- "the first step of *X*" above *L_max* = 10 (N7);
- `fw_mbox`'s 192 (N2: trivial).

## 9. The points asked, answered

1. **The O1-versus-whole-frames rule and the region-based phase.**
   - *The span bound.* A frame shows A only if *a_A* < λ < *a_B*, with *a_A* >= *phi_1* + `fskew` min and *a_B* <= *phi_1* + `fskew` max + *s_max* + `frt` max. So *phi_1* lies in a half-open interval of length *s_max* + *J* ending at λ - `fskew` min, which holds at most ceil(*s_max* + *J*) one-millisecond steps. **Correct.**
   - *The phase.* Any step that genuinely showed A gives λ > *phi_1* + `fskew` min. With *phi* = *phi_1,first* - *J*, the product's apply instant is at most *phi_1,first* + `fskew` min, which is before λ. Because *a_B* > λ, λ is less than about 2*J* + *s_max* after *phi*, so the post precedes its own latch by less than a period. **Correct, conditional on the F boot's `fskew` and `frt` staying within the sweep's extremes** (C2).
   - A spurious *X* step can only move "first" earlier, which costs latency, never a tear. Under O1, *X* covers nearly all steps, so it cannot read O2 (P4: 0 in 1,500).
2. **The misread risk** (applied at once reads O1 4.3 % at 1.8 ms).
   - The other 95.7 % read unclassified, then the one extra sitting, then (very probably) unclassified again, then S4.
   - Physically *J* >= 2.0 ms > *U* of about 0.8 ms, so the truth is S3.
   - **Every path stops and returns the release to Francesco: safe.** No product image runs.
   - **Honest, with two corrections:**
     - the extra sitting is spent for nothing in this case (N11);
     - the promised "*J* and *U*" in the finding needs the sub-threshold fit printed (C4).
   - The dangerous misread, O1 read as O2 (which tears at (b)), does not occur in the model, and the physics excludes it (O1 bands appear at nearly every step). If it did occur, it would cost one sitting (b) with "as before", a STOP.
3. **D3.8 and `g_fc_active`.**
   - The table is complete for the mailbox.
   - The ordering `g_fc_active` before `g_fb_mbox_closed` before `ctl.start` is single-core program order and is checked (M7).
   - Defect: the cut hook (C1).
   - Gaps: the readback-0 geometry (N4) and the unchecked `shown` (N3).
4. **The hung-core-2 freeze mode.** Acceptable in the shipped image **as disclosed**, because today the same fault stops the whole machine (N1). It is in A-Q1 (ix) for his ratification. A hand-back would be new architecture with its own proofs, and it is rightly not built.
5. **`ctl.shown`**: correct in the prototype (`cur` and `busy` from it) and written before `ctl.start`. Residue N3.
6. **`fw_mbox` 192 bytes**: verified (0xc0 at a line boundary in both images; F10 and two mutants). It is larger than needed, which is harmless (N2).
7. **The outcome rows**: absent from the ADR. The SPEC's summary misses tier 3 and gives no disposition for `firmware_same: no` (B1).
8. **The `hage_ms` rule**: sound and decidable (N5).
9. **SPEC against ADR, line by line**:
   - the decisions D1-D11 and D13-D17 agree, apart from C3's residues;
   - **the SPEC's whole section 11 rests on the missing D12** (B1);
   - the cut hook's placement contradicts D3.8 (C1).
10. **A-Q1's completeness**: section 7.

## 10. Smallest Correct Change (§6.5) and the size

- Revision 4 is **97,767 bytes**.
- Of the 27,087 bytes removed since revision 3, **9,032 are D12**, which must come back (B1). Restored lean (about 6-7 KB), the ADR will be about 104-105 KB.
- Ratified ADRs of this milestone run 98-231 KB.
- **The subtraction itself was done well.** Removals R1-R7 were executed:
  - Phase B, the locator, the latency clause, the refinement sitting and its option;
  - the review narrative inside the decisions (no G2a/G2b tags remain in D1-D11);
  - the superseded alternatives.
- What remains is owed: the worker and F1-F10, the mailbox, the cells and proofs, the schedule, the cut, the instrument, the options and default, two sittings, the Q4 amendment, the register and the exhaustive A-Q1 the house requires.
- **The size is acceptable** once D12 is restored without regrowth elsewhere.
- Splitting the release would reverse Q4. I do not recommend it.

## 11. Convergence

- **The mechanism has converged.** It has now been reproduced byte for byte in three consecutive reviews.
- **Sitting (a)'s decision machinery has converged too.** The region rule is derived correctly. P4 shows that neither physical case reads as the other. Every misread ends in a stop or in latency.
- **Attempt 4's only blocking finding is a document-integrity defect, not a design one.** The subtraction removed the product sitting's rule along with the machinery it was meant to remove.
- The conditions are local and mechanical.
- **Recommendation for attempt 5:** a **delta review** limited to:
  - the restored D12 and SPEC section 11;
  - C1-C6;
  - the A-Q1 and Italian-page changes.

  It should not be a full re-review: everything else is reproduced and passes here.

## 12. What goes back, and to which Gate

- **To Gate 1** (ADR-0084, the SPEC, the Italian page, the Release Document): B1, C1-C6, and the notes the revision takes.
- **Nothing returns to Gate 0.** Q1-Q10, F-1 to F-3, the mechanism, the escalation and the scope stand.

## Questions Francesco must answer

**No new question.** B1's deltas take their dispositions from rows the ADR already states:
- `firmware_same: no` returns the release to him (R-FLIP-FIRMWARE, D10's "the session proposes, never chooses");
- `lag_noticed: yes` reopens Q5 (R-FLIP-LATENCY).

A-Q1, A-Q4, A-Q5 and A-Q6 stand, to be shown after a passing Gate 2. **A-Q4 (a) needs its ADR text back** (D12.7), or it should be withdrawn.

---

## Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)

**One BLOCKING finding:**
- **B1.** Revision 4 deleted D12, the product sitting:
  - F1, F3 and F6 are defined nowhere; F2, F4, F5 and F7 exist only in the SPEC;
  - the ten outcome rows exist only as a one-line SPEC summary, which itself defers to the missing "D12.4";
  - the folded R0544 acceptance (ADR-0083 A4 (b)), the diagnostic boot and A-Q4 (a)'s text are gone;
  - the ADR cites the section 29 times and the SPEC 8 times.

  Sitting (b) is therefore undecidable from the document Francesco ratifies, contrary to Q4, Q6, Q8 (a) and Q9. The SPEC's surviving summary maps no row for R0543's tier 3 (a STOP by ADR-0082 D3), so a tier-3 reading would PASS.

**Before attempt 5:**
- restore D12 from revision 3 with the seven deltas of B1;
- meet C1-C6;
- run attempt 5 as a delta review.

**Sound, and to be kept** (verified by re-running or by derivation, not by reading the record):
- the worker under F1-F10 (rebuilt: 656-byte frame, `fw_mbox` 192 bytes in whole lines, 17 mutants each failing alone, both images);
- the Denise scan unchanged beside it;
- the calibration image's empty census;
- the explorer (three runs byte-identical, including the two-stage safe case and the one-period-hold unsafe case);
- the hold reply + 2P + m and the {5, 6} grant at their stated cost;
- the single-owner mailbox and D3.8's table (C1 aside);
- `ctl.shown` and Amends 3b;
- Phase A alone (F-2 b);
- the O1 search and the **O2 region rule with *phi* = *phi_1,first* - *J*** (derived independently);
- P4 (byte-identical);
- D13 per branch;
- `hage_ms`/`hfail`;
- the not-started path's existence;
- R0510-B's dormant code kept with OFF identity by construction;
- ε = 0 by construction;
- no new CPU state.
