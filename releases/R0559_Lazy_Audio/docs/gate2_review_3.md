# R0559 Gate 2: Architecture Review, attempt 3 (delta check)

**Reviewed:** branch `r0559-gate0`, head `6442300f`, worktree `/home/francesco/aminds-build/r0559-wt`, read only. The base for every code citation is `main` `8259b2d8` (`git diff --stat 8259b2d8 HEAD -- src include reference tests tools` is empty). The documents reviewed are draft revision 3 of ADR-0041 A1 (`releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md`), the Release Document `R0559_Lazy_Audio.md`, `docs/research/r0559_lazy_audio/gate0_findings.md` with its `evidence/` (new in revision 3: `inv1_revision3.txt`, `cia_audio_repeat.txt`, `tools/audio_diff.c` revision 3, `tools/rep.sh`), and `domande_ratifica.md`. I checked attempt 2 (`gate2_review_2.md`) and the response (`gate2_response_2.md`) against the text, the harness source and the evidence files, not against the response's own summary.

**Model.** `gate-architecture-review` subagent, served as Claude Opus 5.5 (`claude-opus-5-5`). The user-level `~/.claude/settings.json` sets `effortLevel: high` for that model (`modelSettings`). The project's `.claude/settings.json` carries no model pin. The Machine Timing override does not apply, because that phase closed on 2026-08-24. I observed no fallback.

**Authority.** This is a recommendation to Francesco. It does not pass the release past Gate 2.

**Method.** I read the source at the base, the two prototype diffs, the revision-3 harness and its diff against revision 2 (`git diff c41600d0 6442300f`), and every new evidence file. I re-ran the AHRM Family A sweep (`LC_ALL=C grep -a -l -i`, 745 nodes) and re-opened every node the draft and the findings cite. I built nothing: every finding below can be seen by reading.

---

## 1. Verdict

**PASS** (recommendation). Neither blocking finding of attempt 2 remains, and this attempt finds no new blocking defect.

- **R2-B1 is resolved.** Invariant 1, restated, is true of the correct design at every path, reset included. The revision-3 harness checks it in the form stated, with one small gap (R3-C8), and the evidence sentences now say what each run measured.
- **R2-B2 is resolved.** No citation in the findings, the draft, the Release Document or the questions claims that node0016 sets a limit. Every AHRM citation carries its claim. Two attributions should be sharpened (R3-C9), but neither is a claim the corpus fails to carry.

C1-C17 have all been applied. Five of the applications carry a residue. Each residue makes ratifiable text disagree with what a correct Gate 3 would write (R3-C1 to R3-C5). **Three of those five come from attempt 2's own wording**: C2's set of dispositions, C2's exporter citation, and C9's sentence. The author applied them as written, and I record that here.

These are the same class attempt 2 called "fix before ratification, non-blocking". Each is one sentence and none changes the design. **They must be applied before the draft is put to Francesco for ratification.** None needs another Gate 2 attempt: the coordinator can check them by diff. The questions need two edits before he answers (R3-C6, R3-C7).

---

## 2. R2-B1: invariant 1, reset included

### 2.1 Is the restated invariant true for the correct design?

**Yes.** The restated text is at draft `:44`. Every change to `aud_lazy_debt` and `aud_lazy_left` in prototype E/E2 is one of the following:

- **A skipped clock** is `left--; debt++` (`prototype_E.diff`, in `aud_tick`, the `aud_lazy_left != 0u` branch).
- **An evaluated clock (O1)** calls the flush, which sets `debt = 0` and leaves `left` alone. It runs the loop and then recomputes `left`.
- **The AUDx block (O2)** pays and sets `left = 0` before the quiet-bit clear at `am_chipset.c:1844`, so the state is (0, 0).
  - It is reached by all 24 AUDx registers through the single `case` list at `:1793-1804`. The enum is contiguous (`am_chipset.h:389-412`).
  - The audio DMA's and the attach deliveries reach it inside O1's own loop (`aud_service` `:5411`, `aud_attach` `:5261/:5266`). Their payment is a no-op, because the debt was paid at the loop's start, and `left` is recomputed after the loop. The net change is still O1's.
- **The DMACON clause (O3)** is unconditional (`:2470-2472`; its comment says why every DMACON write qualifies). It pays and sets `left = 0`.
- **Reset (O6)** zeroes both (`prototype_E.diff`, hunk at `:701`). Init gets the same zeroes from the whole-struct `memset` (`am_chipset.c:251`).
- **The all-quiet early return** (`:5768`) changes neither field. All-quiet implies (0, 0): a quiet bit is set only inside an evaluated clock, after the payment, and the horizon is 0 when no non-quiet channel remains (D3, draft `:58`).
- **ADKCON, INTREQ and INTENA** reach the shared tail and touch neither field.

So "between two consecutive events among O1, O2, O3 and O6, `debt + left` is constant" holds, and so does "every other register write changes neither field".

### 2.2 Is it checked as stated?

**Yes, with one gap (R3-C8, non-blocking).**

- **The binding text.** T2 (draft `:131`) binds an observation after every tick, every write and every reset, and the invariant "as stated (the sum tracked from the last of O1, O2, O3, O6, and the exact form of every change)". A1.5 (`:176`) carries "after every tick, every write and every reset" into the reusable discipline. D2 (`:43`) says the same.
- **The harness** (`evidence/tools/audio_diff.c:36-48`) does what the text says:
  - After an AUDx or DMACON write, and after a reset, it requires (0, 0) and resets the tracked sum.
  - After any other write, it requires both fields unchanged.
  - After a tick, it requires one of two things:
    - `debt == 0`, which it treats as O1, re-basing the sum;
    - or the exact skip form `(debt + 1, left - 1)` together with the tracked sum.
  - It observes immediately after the reset (`:130`).
- **The control has teeth.** M9 (reset leaves both fields) produces a trace byte-identical to E2's (both have grand `d74fec2613ac9ef9`), yet the check reports 1,385,111 violations (`inv1_revision3.txt:6-8`). So the check sees the representation, not only the behaviour.
- **The gap.** At `:42` the harness accepts every post-tick state with `debt == 0` as "O1 or an all-quiet clock". It never checks that an all-quiet clock left `left` unchanged. In the correct design an all-quiet clock is always (0, 0) → (0, 0), so the statement holds. But the harness cannot see a defect that changes `left` on an all-quiet clock, so "the exact form of every change" is short by that one case.

### 2.3 Do the evidence sentences say what was measured?

**Yes.** Findings `:221` states what revision 2's check measured (the weaker "a skipped clock conserves the sum", with no observation after a reset) and what revision 3 measured. `:249` labels the mutant table's violation counts as revision 2's. `:14`, `:256` and domande `:13` agree with `inv1_revision3.txt`. The response corrects its own two misstatements (`gate2_response_2.md:5`). Two gaps in the record remain (R3-C10):

- `inv1_revision3.txt` asserts "E2 trace == the Reference's", but unlike `audio_diff_result.txt` it does not record the Reference run's grand or the `cmp` line.
- "About 2,000 resets" (findings `:221`) is the expectation, 80 M / 40,000. It is DERIVED, not counted, and the file does not count how many resets found `debt + left > 0`. M9's count shows that some did.

---

## 3. R2-B2, and every AHRM citation re-checked (§6.4)

### 3.1 node0016

Findings `:36` now reads "node0016 *advises* that the smallest period placed in `AUDxPER` should be 124 colour clocks; it is advice, not a hardware clamp, and the model stores and runs any period (`am_chipset.c:1866-1872` ...)". Draft `:16` and `:169` say the same.

**No text claims that node0016 is a limit.** The "not a clamp" reading is carried by the corpus, through the cited code comment: `am_chipset.c:1866-1872` quotes node00F2 on what happens below the minimum ("the two samples in the buffer register will be repeated", `node00F2.txt:57-59`). R0481's own sentence "at least 124 colour clocks" (`am_chipset.c:5800-5801`) is now marked for correction at Gate 3 (draft `:169`).

The findings' disposition row (`:64`) glosses the node as "(advice, not a hardware clamp)" without that source, and quotes only its "should". The node also says "The minimum period is 124 color clocks" (`node0016.txt:25`). This is not a claim the corpus fails to carry, but the row should cite node00F2 for it and quote both sentences (R3-C9).

### 3.2 The full table

| Citation (where) | Checked against | Result |
|---|---|---|
| node00F2: "clocked at the clock constant rate (3.58 MHz NTSC)"; "Transitions such as 010->011->010 occur whenever the period counter counts down to one. The period counter is reloaded at these transitions" (draft `:28`, findings `:63`) | `node00F2.txt:18-19, 28-30` | Carried |
| node00F2: "about 14 clock cycles later"; `percount`, `perfin` ("value = 1"), `percntrld`, `lenfin` (findings `:63`, `:86`) | `:47-49`, the symbol list `:94-108` | Carried |
| node0013-0017: every audio register `W` (draft `:28`, findings `:64`) | `node0013.txt` to `node0017.txt`, the R/W column | Carried (0013 AUDxDAT, 0014 LCH/LCL, 0015 LEN, 0016 PER, 0017 VOL) |
| node0016: 124 as advice (draft `:16`, `:169`; findings `:36`, `:64`) | `node0016.txt:25-27`; `node00F2.txt:57-59` via `am_chipset.c:1866-1872` | Carried; the row at `:64` should cite node00F2 (R3-C9) |
| node0170 (DMACON): `AUDxEN` bits 3-0, DMACONR read-only (draft `:28`, findings `:65`) | `node0170.txt`, Table 7-6 | Carried |
| node0012 (ADKCON/ADKCONR), node002F (DMACON/DMACONR), node0036 (INTENA: "Audio channel x block finished", bits 7-10), node016B (audio interrupts), node016F (priorities) (findings `:65`, `:71`) | each node | Carried |
| "INTREQR ... do not carry it" (draft `:28`, findings `:80`) | node0037 (INTREQ, INTREQR) | **True but uncited**: node0037 is in neither the basis nor the dispositions (R3-C9) |
| node00E1, 00E4, 00E5, 00E7, 01BA, 01B6, 01F0 (findings `:66`, `:72`) | each node | Carried as dispositioned (interrupt timing, back-up registers, attach mode; nothing on the counter) |
| Family A sweep (findings `:46-57`) | re-run | Reproduced, pattern by pattern. One cosmetic slip: the `audio channel` row writes "00D7-00E1", which includes 00DF, and that pattern does not return 00DF. 00DF comes from `AUDxPER` and is dispositioned (`:67`) |
| Figure 5-8 not re-opened (findings `:70`) | - | Accepted as at attempts 1 and 2: no arc changes |

---

## 4. C1-C17: applied against the source?

| Item | Applied? | Where, and the residue if any |
|---|---|---|
| **C1** O5 against D6 (a) | Yes, with residue | `am_chipset_state_equal` is admitted as the one `src/` function that may name the representation fields through `offsetof`/`sizeof` (draft `:82`, `:99`). Its tail ranges are correctly placed at `am_machine.c:1583-1584`. **Residue R3-C3:** "three operands" does not say what is counted |
| **C2** (d) unfiltered; the prefix compares | Yes, with two residues | The operand filter is gone. Every `memcmp`/`memcpy`/`fwrite`/`memset`/whole-object `sizeof` is listed (`:110`), including `am_machine.c:1583-1584`, and `tests/` is dispositioned. **Residue R3-C1:** the two dispositions allowed for a prefix compare do not fit the instance the draft cites. **Residue R3-C11:** `refexport.c:528` is not a whole-representation operation. Both come from attempt 2's own C2 |
| **C3** counts | Yes | (c)3 "six assignments in four functions" is right: `:322`, `:700`, `:1844` and `:2471` (both in `am_chipset_custom_write`, `:1338`), `:5698` and `:5700`. (b)2's "three sites in two functions" is right too |
| **C4** header; `tests/`; the split | Yes, with residue | The header declaration is admitted (one), `tests/` has an empty list, the split is forbidden, and T4 (a) and (m) cover them (`:99`, `:115`). **Residue R3-C2:** the empty `tests/` list conflicts with T2 asserting invariant 3 "as stated", and `releases/*/tests/` is outside the scope |
| **C5** order in `aud_tick` | Yes | `:99` and T4 (l). The blind-spot list names the same hazard for the other allowed functions (`:113`) |
| **C6** the loop form | Yes | `:81`, `:111`. This matches `prototype_E2.diff`'s `r0559_pc[4]` loop |
| **C7** stale text | Draft and findings: yes. Release Document: partly | Draft: `:119` (D6 (b)1), `:93` ((d)), A1.4 is no longer duplicated, `:135`. Findings: `:295`, `:212`, `:288`, `:324` and `:341` are all fixed. **Residue R3-C12:** the Release Document `:3`, `:62`, `:64` and `:76`, the findings header `:3`, and the harness comments `audio_diff.c:2`, `:56-57`, `:146` are still stale |
| **C8** response misstatements | Yes | `gate2_response_2.md:5` |
| **C9** what catches M3, M4, M13 | Yes, but overclaimed | **Residue R3-C4:** "only M10, **and any defect in the horizon's arithmetic**, rests on the harness alone" (draft `:132`; domande `:16`; Release Document `:70`). The phrase was attempt 2's own. M2 and M11 are horizon-arithmetic defects that every title catches (findings `:234`, `:243`) |
| **C10** CIA comparison | Yes | Findings `:204` and domande `:7` name the instrument's spread, report the new five-repetition interleaved run, and state the CIA's lead on *State of the Art* and *Workbench 1.3*. The numbers check against `cia_audio_repeat.txt` (§5). Q3's R0558 figures are labelled (domande `:36`) |
| **C11** board Oracle named | Yes, but framed against his rule's recorded meaning | R3-C6 |
| **C12** fetch width | Yes | Draft `:150`, findings `:267` |
| **C13** bounds, density | Bounds: yes. Density: introduces an inconsistency | `:39`: `left` ≤ 65,534, and the debt is at most 226 on a real clock (a true upper bound; the tight figure is 220 on PAL). **Residue R3-C5:** the sparse family cannot make horizons "run to their maximum" |
| **C14** review history | Yes | The draft is clean. The only history-like line is the status banner `:3`, which is replaced at ratification. `Gate 2` at `:9` is the policy statement |
| **C15** two meanings of "debt" | Yes | `:39` |
| **C16** `aud_per` writers | Yes | `:108`. Matches `am_chipset.c:617-620` (reset) and `:1873` (the AUDxPER case) |
| **C17** bounds carried | Yes | `:137` |

---

## 5. What revision 3 added, and whether it is consistent with the evidence

- **The invariant-1 run** (400 × 200,000, resets mid-run). It is consistent with `inv1_revision3.txt` and with the harness diff. The random program is unchanged: the reset draw `rnd() % 40000` already existed in revision 2, and revision 3 adds only observations. So the coverage figures carried over from `audio_diff_result.txt` remain valid. Findings `:221` calls them "revision 1"'s; they are revision 2's. The record gaps are in R3-C10.
- **The interleaved repeat run** (`cia_audio_repeat.txt`). Every number quoted in findings `:204` and domande `:7` checks against the file:
  - audio -5.3 % (per repetition -3.8 to -6.8);
  - CIA -4.2 % (-1.8 to -6.0);
  - the CIA ahead in repetition 4 only (-0.7);
  - the base's own spread 1.65 %.

  The file's own caveat, "one job (the invariant-1 harness run) shared the host on CPU 3 for part of it" (`:1`), appears in neither the findings nor the questions. §5.3 of the findings does carry the equivalent caveat for the alignment runs (R3-C13).
- **The new T2 density clause** (draft `:131`). R3-C5.
- **The new board-Oracle option** (draft `:148`, domande `:28-32`, Release Document `:71`). R3-C6.
- **The prefix-compare consequence** (draft `:32`, `:110`). R3-C1.

---

## 6. The questions

**Q1 is a real decision.** Its cost line now credits the structural check with M3, M4 and M13 by form. It overclaims in one place, "every defect of the horizon's arithmetic" (R3-C4). With that fixed, the cost is exact: among the mutants run, only M10 rests on the harness alone, and so would any horizon defect in a case the titles do not drive (counter 0, period 1, attach, direct-mode `AUDxDAT`).

**Q2 is a real decision, but its Oracle option is framed against what his rule means (R3-C6).**

- **The rule as he gave it.** It is recorded as *"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"*, and the record glosses "a" as **"the pictures and sound, not the kernels"** (`releases/R0558_Spooky_Core0/docs/gate5_freeze.md:9`; `SIMD_PATHS_MILESTONE_STATE.md:279`).
- **How he applied it.** At R0558's sitting, *Capricorn One*'s rows were skipped under a changed kernel (R0557's), because its PC output was identical to R0555's, which had already passed on the board (`run_sheet_r0558_it.md:7`; `gate5_freeze.md:23`). So he has already ruled that a changed kernel built by the board compiler with `-flto` is **not** by itself a reason for a board row.
- **How the question is framed.** Domande `:22` mentions "(poi «a»)" without saying what "a" meant. `:28` then argues for the Oracle row from exactly the ground "a" set aside: "il codice del bus di questo kernel cambia, e la board lo compila con `aarch64-none-elf-gcc` e `-flto`". That argument applied equally to R0557's kernel. His own recorded words on unnecessary rows are *"Non farmi fare prove inultili"* (`reading_row1.md:7`) and *"ma a cosa servono le righe 2-5..."*.
- **Is there a reason specific to R0559?** There may be one, but the question does not give it. R0559 is the first deferred-evaluation mechanism in the bus process's per-clock engines. Its correctness argument (the harness, the mutants) was run only with the host compiler. The struct also grows, which moves `sizeof(am_machine_t)` in board-only code (`src/hal/rpi4/main.c:242-245`, `mmu.h`; T6).
- **What the question should do.** It should either:
  - (i) say what "a" meant, say that R0558 skipped a changed kernel under it, and give the R0559-specific reason if the author holds the recommendation; or
  - (ii) offer the row neutrally, without a recommendation.

  Offering it is legitimate: attempt 2 asked for its absence to be his decision. Recommending it on grounds he has already set aside is not honest framing.

**Q3 is a real decision, and its CIA-against-audio statement is now honest.** The R0558 figures are labelled as the earlier `main`'s, and the combined figure is said to be unmeasured here. One number does not match the record (R3-C7):

- Q3 says the t = 120 burst is "+16 % sulla singola riga".
- The S1 map the findings use reads `tmax` 109,363 (`reading_row1.md:15`; findings `:261`), which is +13.4 % of B.
- +16 % is R0558 Gate 0's earlier figure (`docs/research/r0558_core0/gate0_findings.md:59`).

The paragraph before the questions (domande `:7`) leads with the single-run core-0 figures and then calls the interleaved run the better instrument. That is honest, though attempt 2 asked for the interleaved run to come first.

---

## 7. Blocking findings

**None.**

---

## 8. Non-blocking changes

### 8.1 Fix before the draft is put to Francesco for ratification

Each of these makes ratifiable text disagree with a correct Gate 3.

- **R3-C1: the prefix-compare dispositions do not fit the cited instance** (draft `:32`, `:110`; my predecessor's C2 wording).
  - **What the draft allows.** It admits two dispositions for a prefix compare: "identical call histories, hence identical debts", or "move to `am_chipset_state_equal`".
  - **Why neither fits.** The instance it cites, `test_timing_master_clock.c:921`, compares **one machine before and after 100 NOP steps** (`:895-924`):
    - its call histories differ by 100 steps, so the first disposition is false;
    - moving it to the whole-struct comparison would change what a frozen test asserts, because fields after `clxdat` advance.
  - **What a correct Gate 3 would write.** A third disposition, which the ratified text does not admit: "audio quiet throughout (no audio register written after reset), so `debt = left = 0` at both ends and the stored counter is the exact one".
  - **Required.** Add that disposition, or replace the list with "each justified by a stated reason the script records". (`test_denise_collisions.c:1297`'s prefix compare links `aminds_reference` and is unaffected.)
- **R3-C2: `tests/`'s empty list against T2's invariant 3, and the scope.**
  - **The conflict.** D6 (a) (`:99`) allows no `tests/` file to name `aud_percnt_stored`. Invariant 3 (`:46`) is a statement about the **stored** counter, and T2 must assert it "as stated" (`:131`). The Gate 0 harness does so by reading the field directly (`audio_diff.c:62`).
  - **The scope.** By CLAUDE.md, this release's new tests go in `releases/R0559_Lazy_Audio/tests/`, which is outside D6's scope (`src/`, `include/`, `tools/`, `tests/`). That location already holds a built test that compares through `am_chipset_state_equal` (`releases/R0530_Workbench_Hang/tests/host/r0530_common.h`).
  - **Required.** State one of the following:
    - (a) T2's location, admitted as the one test reader of the stored field; or
    - (b) invariant 3 restated through the accessor, so that a quiet channel's exact counter, which is its stored counter, equals its period.

    Then either include `releases/*/tests/` in the check or name it as a blind spot.
- **R3-C3: "three operands" does not say what is counted** (`:99`, `:82`). A natural correct O5 has these ranges:
  - `[0, offsetof(aud_percnt_stored))`;
  - `[… + sizeof(a->aud_percnt_stored), offsetof(den_rec))`;
  - `[… + sizeof(a->den_rec), offsetof(aud_lazy_debt))`.

  That names `aud_percnt_stored` twice and `aud_lazy_debt` once, and never names `aud_lazy_left`. The parenthetical reads as one operand per field. Either state the form, or say "pinned by count, the number stated in the script", which is D6's own idiom.
- **R3-C4: the M10 sentence overclaims** (draft `:132`; domande `:16`; Release Document `:70`; my predecessor's C9 wording). M2 (`left = min`) and M11 (the largest counter) are horizon-arithmetic defects that every title catches (findings `:234`, `:243`). Write: "among the mutants run, only M10 rests on the harness alone; so would any horizon defect in a case the titles do not drive (counter 0, period 1, attach, direct-mode `AUDxDAT`)". Correct domande's parenthesis "nessun titolo ... li vede" to match.
- **R3-C5: the sparse family cannot reach the maximum horizon** (draft `:131`).
  - **Why.** Any AUDx or DMACON write clears `left` (O2, O3). A channel with period 65,535 reaches its arc at the end of a full horizon only if no such write occurs for 65,535 colour clocks. With one write per 10,000 clocks on average, a gap that long has a probability of about e^-6.5, roughly 0.15 % per gap. The stated purpose, "so that horizons run to their maximum, 65,534 clocks", is therefore not met, and this is a No Magic defect introduced by the C13 fix.
  - **Required.** Use a family with no AUDx or DMACON write for more than 65,536 colour clocks after setup (writes to INTREQ, INTENA and ADKCON may continue), or drop the purpose clause.

### 8.2 Fix before he answers the questions

- **R3-C6: Q2's Oracle option** (domande `:22`, `:28-32`; draft `:148`; Release Document `:71`). The required change is in §6.
- **R3-C7: Q3's "+16 %"** (domande `:36`). Write "+13 % (S1, `tmax` 109,363)", or cite the source of 16 %.

### 8.3 Record and precision (no ratification depends on them)

- **R3-C8: the harness's all-quiet branch** (`audio_diff.c:42`). T2 at Gate 3 should distinguish an all-quiet clock (`aud_quiet == 0x0F` before the tick) and require it to leave both fields unchanged.
- **R3-C9: two attributions.**
  - Findings `:64` should quote node0016's own "The minimum period is 124 color clocks" next to its "should", and cite `node00F2.txt:57-59` for "not a hardware clamp".
  - Draft `:28` and findings `:80` should cite node0037 (INTREQ/INTREQR) for INTREQR, and the findings should disposition it.
- **R3-C10: `inv1_revision3.txt`.** Record the Reference run's grand and the `cmp` result, as `audio_diff_result.txt` does. Count the resets, and the resets with `debt + left > 0`. Label "about 2,000" as DERIVED in findings `:221`, and change "coverage as in revision 1" to "revision 2".
- **R3-C11: the exporter citation** (draft `:110`; my predecessor's C2). `refexport.c:528` is a call to `am_machine_line_barriers`, not a whole-representation operation. The one in that file is `:369`, `memset(s, 0, sizeof *s)` over the exporter state that contains the machine: a zeroing before init, harmless.
- **R3-C12: stale status.**
  - The Release Document `:3` still says "revised after Gate 2 attempt 1" and that Gate 2 is "not started".
  - Its `:62` lists only attempt 1's review and response.
  - Its `:64` is headed "revision 2" and its `:76` names Gate 2 as next.
  - The findings header `:3` says "Revision 2".
  - The harness comments are stale: `audio_diff.c:2` (it calls no flush), `:56-57` (revision 2's invariant 1), `:146` ("after the payment").
  - The Release Document stands above the questions (§11.1), so its status should be current.
- **R3-C13: the repeat run's caveat.** Carry `cia_audio_repeat.txt:1`'s shared-host note into findings `:204` and domande `:7`.
- **R3-C14: the accessor's precondition.** `am_chipset_aud_percnt(const am_chipset_t *, unsigned)` indexes `[channel]` and shifts `1u << channel`. State `channel < 4` as its precondition in D4 or O7, so that it is not a Gate 3 invention.

---

## 9. ADR determination

The determination is unchanged from attempts 1 and 2. **An amendment, ADR-0041 A1, is required, and the draft is the right vehicle**, following ADR-0061 A1's precedent:

- it changes the meaning of ratified state (ADR-0029 D1; ADR-0041 D4's "identical state");
- it withdraws R0481's "nothing is deferred" for this release;
- it adds a standing invariant with a structural guard;
- A1.5 gives R-BUS-LAZY's CIA amendment a discipline to cite, now including "after every reset".

A new ADR is not needed: no new component, boundary or cross-process relationship is introduced (§14.2-§16.3 as assessed in attempt 2, §4, unchanged by revision 3). The draft is ready to ratify once §8.1 is applied.

## 10. Gate 2 verdict (recommendation for Francesco's approval)

**PASS.**

- R2-B1 and R2-B2 are resolved in the text, in the test plan and in the evidence.
- No AHRM citation fails to carry its claim.
- The mechanism remains exact by construction on every path traced, at attempt 2 and again here for reset and the all-quiet return: prototype E2, with the debt and horizon counted in calls, payments at O1-O3, the reset clear at O6, and a non-mutating accessor for every observer.

**Before the draft goes to him for ratification**, apply R3-C1 to R3-C5, one sentence each. **Before he answers the questions**, apply R3-C6 and R3-C7. The rest (R3-C8 to R3-C14) are record and precision items for Gate 1 or Gate 3. No further Gate 2 attempt is needed for any of them: the coordinator can check each by diff.
