# R0551: Gate 2 Architecture Review, attempt 1 (blind), of ADR-0037 Amendment A1 (revision 1), `specs/scroll_delayed_load.md` and the Gate 1 evidence

**Recommended verdict: FAIL, with bounded remediation (B1-B4).** The architecture is endorsed: a delayed load of the serializer in place of the history tap, the amendment route (ADR-0037 A1, no new ADR), the base-plus-patch procedure, the scope and the release's split from R0550. What fails is the ground the model stands on and the bounds Gate 3 would work in:
- 24 more photographed vAmigaTS tests bear directly on the mechanism and were not read. One of them is the dash's own regime (B1).
- The constant-scroll identity that every document claims is false in two classes. One of them depends on D1, and the D1 question did not show it (B2).
- R2 as written and the instrument that produced the numbers disagree on one rule. Two implementers would write different code (B3).
- The state cannot be added inside the declared Gate 3 bounds (B4).

All four fixes are bounded. Two of them go to Francesco (B1's scope of Q2, B2's D1). If B1's reading or his D1 answer changes the model, Gate 1 revises and Gate 2 re-runs on the revision. Otherwise attempt 2 checks only that B1-B4 have been discharged. The approval is Francesco's to give; this is a recommendation.

**Model and effort.** This review ran on **Opus 5.5** (`claude-opus-5-5`), the `gate-architecture-review` subagent, by Francesco's decision "R0551: ... Q5 a ..." (Gates 2 and 3 on Opus; `R0551_Scroll_Delayed_Load.md:8`). That decision was made once at Gate 0 (`docs/gate0_research.md` section 7); this is not a deviation. The effort was **high, not Max**: `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`, and the project's `.claude/settings.json` holds only `permissions`. The Machine Timing override does not apply. No fallback was observed.

**Tree and posture.** The worktree is `/home/francesco/projects/r0551-wt`, branch `r0551-gate0`, HEAD `22b64db5`; nothing in `src/`, `include/`, `reference/` or `tests/` differs from `da528858`. I edited nothing except this file and committed nothing. My builds, probes and runs are in `/home/francesco/aminds-build/r0551-gate2/` (TMPDIR there), using Gate 0's and Gate 1's scratch binaries read-only. **Disclosed side effects:**
- Gate 0's vAmigaTS clone is a partial clone (`blob:none`). My `git show` of four READMEs and of `Denise/Registers/BPLCON0/hilo/*` fetched those blobs from GitHub into that clone's object store. Its checkout is unchanged.
- `hilo.adf`, `hilo.s` and the OCS photograph were copied to my scratch (`vats_extra/`): AGPL, read only, outside the tree.

**Sequence.** This review runs **before** Francesco's answers to `docs/domande_ratifica.md`. The Release Document (`:13`) and the sheet (`domande_ratifica.md:3`) placed it after them. That is the better order here, because B1 and B2 bear on Q2's scope and on D1, so the findings can go to him together with the sheet.

## 1. What is genuinely new

1. **A queue of pending loads inside Denise.** Each landing becomes an entry with an age and a per-parity pending flag. A load happens when the age reaches `6 + 2d` modulo a word. This replaces D3's history tap (`docs/adr/0037-denise-playfield.md:269-270`). It is exactly the shape ADR-0037 rejected (`:368-375`, `:956-959`).
2. **BPLCON1 changes load timing, not an output tap.** A mid-line write no longer moves pixels already shown (the dash goes), and a decrease can now lose a whole word.
3. **The two parities load independently.** Each has its own load instant and its own bits-left count. Today one load fills all six serializers (`src/machine/am_denise.c:24-51`).
4. **No delay line after the load.** With offset 6, the pixel appears at its load period. **This moves where every other BPLCON0-dependent serializer effect becomes visible**, and that consequence is not examined anywhere (B2).
5. **The first Reference correction resting on third-party photographs.** These are admitted as hypothesis-grade, not as validated observations: a weaker basis than R0549's, which A1.7 says plainly (`docs/adr_0037_a1.md:108`).
6. **The first Denise correction carried in three struct layouts**, each with its own pins: the Reference's `am_chipset_t` prefix pins, the machine's OFF `am_denise_t` (pinned through `sizeof(am_machine_t)` in a HAL file) and the cores ON `am_denise_t` (128-byte cells).

## 2. The Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4), and v1.3's cycle-level rules for the Reference (§28.5, §31.4): held.**
  - The rule is evaluated per hires period at a fixed point of `den_tick`, which is placed after the fetch and the Copper (D6).
  - It reads only Denise's own state and the registers as the record carries them. The record (ADR-0066) is unchanged.
  - Denise's struct is excluded whole from the barrier hash (`src/machine/am_machine.c:1213`).
  - My re-run of *Capricorn One* (12,000 fields) reproduced Gate 1's F and END lines byte for byte.
- **Historical Fidelity: favours A1 on the evidence read, but the evidence read is incomplete** (B1), and one visible fidelity consequence is undeclared (B2).
  - The timing1-5 readings hold where I checked them (§5).
  - The model reproduces the increase gap, the decrease gap and the hires bit-3 behaviour.
- **Architectural Correctness: one mechanism instead of tap plus prototype queue,** which is cleaner than Gate 0's prototype. Three parts of it are modelling inventions without any source or photograph:
  - the queue depth (3);
  - the overflow rule (discard the oldest);
  - the stale cut (128).

  They must be stated as such, and 128 traced (N2, N3).
- **Performance: not estimated by Gate 1** (N5). My estimate (N5) puts the change comfortably inside core 1's measured margin. It is an estimate, not a measurement.
- **Maintainability:** `den_hist` would remain as dead state in both trees (B4, N4).
- **Reproducibility:** the procedure is followed in plan (§5). Provenance of two outside sources needs pinning (N8).

## 3. Boundaries

| boundary | touched? | how |
|---|---|---|
| Layer Responsibility §14.2 | no | Everything stays inside Denise's pixel engine. The fetch, the Copper and the window are untouched (spec R4). |
| No Leakage §14.3 | no | The inputs are the existing landings and BPLCON1 writes, through the record. |
| HAL §14.4 | **yes, unplanned** | Growing the OFF `am_denise_t` breaks `src/hal/rpi4/main.c:242`'s `sizeof(am_machine_t)` assert and the figures in `mmu.h:23-25`. A1.6 forbids "any HAL file" (`adr_0037_a1.md:99`) and so does the Release Document's Out of scope (`:49`) (B4). |
| State Ownership §15.6 | yes, new state | The queue and the per-parity counts are Denise-owned. Writers: `den_load_words` (the append) and the Denise step; resets in `am_denise_reset`. In the cores layout the fields must sit in core 1's region, before cell D. The spec does not say where (B4). |
| Component Isolation §16.2 | no | |
| No Hidden Coupling §16.3 | yes, named once and missed once | **Named:** the quiet run (ADR-0054 D2) is correct only if `den_pf_quiet` gains "no word pending" (D7-A1, `adr_0037_a1.md:46`). **Not named:** BPLCON0's HIRES bit now acts at the output instead of 6 + 2d periods upstream, so the picture of a mid-line resolution change becomes coupled to the load offset (B2). |
| Barrier contract §17.3 | no | Denise's state is internal and its replay is line-granular. Pending entries cross the line boundary as state in `am_denise_t`, which is legal but untested (N7). |
| ADR-0053 / ADR-0042 / ADR-0054 / ADR-0080 / ADR-0066 | text | Listed in A1.6's Amends (`adr_0037_a1.md:90-92`). They are adequate once B4's layout decision is added to ADR-0080's line. |

## 4. A new ADR, or an amendment?

**No new ADR. Amendment A1 to ADR-0037 is the right instrument:**
- The change re-decides ADR-0037's own D3 step 3.
- It rewrites conventions in ADR-0037's own D10 register (C-DN1, C-DN7, C-DN10) and adds two (C-DN11, C-DN12).
- It adopts an alternative ADR-0037 had itself considered and rejected.
- No new component, interface or process appears.
- The Reference correction follows ADR-0023 A1's procedure and needs no ADR of its own (R0531 and R0549 precedent).

The amendment's structure is right: Why, decisions, conventions, alternatives, evidence classes, an exact Amends table, and the §2.3.1 reading put to Francesco. What it lacks is listed under B2-B4 and N1-N10.

## 5. What I checked, and how

| check | result |
|---|---|
| `docs/sources/verify_quotes_gate1.sh` | **85 checks, ALL PASS** (exit 0). |
| The mutant table (`gate1_scratch/mutrun.py` on a copy of Gate 1's `scen`) | Reproduced exactly: M0 survives, and M1-M9 are killed by the cases the spec names. Note that the spec's M9 row (`specs/scroll_delayed_load.md:93`) omits T-OVERFLOW, which the evidence lists (`gate1_evidence/mutants_scratch.txt:10`). |
| The three titles: Gate 1's outputs against `golden/`, by my own script | *State of the Art*: 0 of 12,800 differ. *Workbench 1.3*: 0 of 6,000. *Capricorn One*: 804 of 12,000, fields 3,673-4,689, **column 0 (frame hash) only**. Machine == Reference on every field of all three. END lines as stated. All 20 stage anchors lie outside 3,673-4,689. |
| *Capricorn One* re-run (Gate 1's binary, `DL_PHI=6`, 12,000 fields, 1:07 wall) | **F and END lines byte-identical** to Gate 1's file; END `26f31b66fe4dd40a`. |
| Field 3,720 rendered, base against model | One row differs (251), columns 776-789, all black after: the dash, as the findings place it. |
| timing1 photograph, decoded with Gate 1's `jpgy.py` and its calibration (151/829) | N = 15 lores: left gap at 209.3, width 15.5 (claimed 208-210 and 15); right gap at 335.8, width 1.9 (claimed (335,2)). N about 6-7: right gap at 327.1, width 10.6 (claimed 327 and 10). The hires restart at N = 9 and the two hires right-gap pairs are visible. **The readings hold.** |
| timing2 photograph (calibration 146/815) | Grouping 3, 4, 4, 4 blocks confirmed. I read the starts at 208 / 224.5 / 241 / 257 where the document reads 206 / 222 / 238 / 254: 2-3 pixels apart, in the model's favour (N12). |
| vAmigaTS, other photographed tests (README and `git ls-tree` at `bdbc3798`) | 24 tests bearing on the mechanism were not read (B1). I ran base and model on **overscan1, overscan1b, overscan4: 67, 67 and 66 frame rows differ** (every trigger line plus the hires block). I ran them on **hilo (OCS photograph): 11 rows differ at offset 6 and 0 rows at offset 0** (B2). |
| A mid-line HIRES switch, constant scroll (Gate 1's harness with a `BPLCON0` event, both libraries) | Base and model differ at d = 0, 5 and 15 (B2). |
| `dlmodel.py` probes | The prose and R2 disagree on whether a missed word is lost; R2's text and the instruments disagree on which entries are removed. Both are demonstrated with pictures (B3). |
| Layout, by the compiler | OFF `am_denise_t` = 15,744 bytes, last field ends at 15,740: **4 bytes of slack**. ON: cell D at 8,192, last own field ends at 8,076: **116 bytes of slack** (B4). |
| The scratch instrument's hooks (diff of Gate 1's `tree/src/machine/am_denise.c`) | Static state outside the struct; `den_hist` still written; the old `den_hist == 0` term still in the quiescence predicate (N9). |
| Datasheet handling | The PDF stays in Gate 0's scratch and is not committed. Three short sentences are quoted. It is not admitted (D3 (a) recommended) and the confidentiality notice is disclosed. No sha256 or URL is recorded (N8). |
| The base-plus-patch plan (spec §3) | File-name order, the strict application, the sequential-line-number cut (R0549's N8 reading), the README row, the MANIFEST and the fourth-patch guard: all as R0549 did. The R0531/R0549 guards exist where named and are to be re-counted where they live. |

## 6. Findings

### B1 - BLOCKING (evidence; goes to Francesco). The photographed evidence relevant to the mechanism is four to five times what was read, and Q2 was decided on the five.

- **What the record says.**
  - Gate 0: vAmigaTS "has five tests that change BPLCON1 in the middle of a raster line" (`docs/gate0_research.md:16`).
  - The question to Francesco: "ci sono cinque test, `timing1`-`timing5`, che cambiano BPLCON1 a metà riga" (`docs/q_domande.md:28`).
  - His admission names exactly those (`R0551_Scroll_Delayed_Load.md:5`).
  - Gate 1 reads "the five photographs" (`gate1_photographs.md:13`).
- **What the same suite holds** (README of `Denise/Registers/BPLCON1/` in the very directory Gate 0 cloned, and `git ls-tree` at the pinned commit):
  - **`BPLCON1/overscan1-6` and `overscan1b-6b`** (12 tests, ECS photographs): "Increases [Decreases] BPLCON1 one by one at high DMA cycles". The write lands at `$D7`-`$E1` while the line's last words are still being shown, with DDFSTOP `$D8`. **This is the dash's own regime**: a late-line BPLCON1 change after or around the last landing (*Capricorn One* writes at colour clock 194). The six trigger positions step through a lores word, so they also constrain the load offset (N1). **The machines discriminate**: base and final model differ on 67, 67 and 66 rows of overscan1, overscan1b and overscan4.
  - **`BPLCON1/simple0-14`** (8 tests, ECS): constant scroll through `$00..$FF`, lores and hires. This tests the constant-scroll identity on real hardware and D2 at constant scroll. By eye, the hires slope of `simple0` restarts halfway, which supports D2 (a).
  - **`Denise/Registers/BPL0DAT/bpl0dat1-4`** (ECS): "the Copper [writes] into BPL0DAT with varying shift values in BPLCON1". These are Copper landings under a scroll: R1, C-DN7 and the queue.
  - **`Agnus/Copper/copbpl1-3`, `1h`, `2h`** (**OCS** photographs): Copper writes to BPL1DAT-BPL6DAT.
  - **`Denise/Registers/BPLCON0/hilo`** (**OCS** photograph): "Switches between hires and lores mode inside the last fetch unit". This is the arbiter of B2.
- **Why it blocks.**
  - Historical Fidelity is the first priority, and the change rests on these photographs alone.
  - §4.3.1 admits additional sources "only when their reliability is evaluated". Consistency across the suite is part of that evaluation.
  - The overscan tests could show either the model's behaviour or a repeat like the tap's, and nobody has looked.
  - The OCS photographs also bear on the ECS caveat (`gate1_photographs.md:68`), which is presented as unanswerable.
- **Required.**
  1. Put the list to Francesco: extend Q2's admission to these tests, same class, never copied (or he declines).
  2. Gate 1 reads them with the same instrument (`run2.sh`, `jpgy.py`, `runs.py`, `score.py`) for base and final model, and reports agreements and mismatches as `gate1_photographs.md` does.
  3. D1-D2 and C-DN11/C-DN12's triggers are revised if they move.
- **This is the Gate 0 protocol's Family A (completeness) defect:** the directory's own README lists the tests.

### B2 - BLOCKING (text, tests, and D1 re-put to Francesco). "A constant delay gives exactly today's picture" is false in two classes. One of them depends on D1, and the D1 question did not show it.

- **The claim:**
  - D1-A1: "For a delay that does not change ... exactly what the tap shows today" (`adr_0037_a1.md:29`).
  - `gate1_photographs.md:46`: "A constant delay gives exactly today's picture".
  - The sheet: "Con scroll fisso il quadro è identico a oggi" (`domande_ratifica.md:8`).
  - It is also behind spec R4's list of what does not change (`specs/scroll_delayed_load.md:66`).
- **Class 1: a mid-line HIRES change, at any scroll, including 0.**
  - **Why.** Today the HIRES bit changes the serializer's shift rate at the write's clock, and the tap shows that 6 + 2d periods later (ADR-0037 `:456-460`). Under A1 with offset 6 there is no delay after the load, so the rate change is visible 6 + 2d periods earlier.
  - **Measured on Gate 1's harness** (lores, `BPLCON0 $9000` written at clock 44, word `$AAAA` at 40). d = 0: base `[170,172),[174,176),[178,180),[182,184),[186,187)...`; model `...[178,180),[181,182),[183,184)...`. It differs at d = 5 and d = 15 as well.
  - **On hilo's own disk, 11 frame rows differ at offset 6, and 0 rows at offset 0** (D1 (b)).
  - None of the three titles exercises it (measured: 0 fields move in *State of the Art* and *Workbench 1.3*).
- **Class 2: landings closer than four colour clocks (interleaved writers).**
  - Gate 1's own evidence shows T-OVERFLOW, at a constant d = 15, as "DIFFERS from the model" (`gate1_evidence/old_code_vs_model.txt:23`).
  - My count: one writer cannot land BPL1DAT more often than every 4 colour clocks:
    - a 68000 `MOVE.W Dn,(An)` takes 8 clocks (MC68000 PRM timing table);
    - a Copper MOVE takes two fetches, 4 colour clocks;
    - hires DMA lands every 4.
  - So three entries suffice for any single writer. The overflow rule acts only for interleaved writers (DMA plus Copper, Copper plus CPU), and the harness's four writes in four clocks are such a case.
- **What the D1 question showed.**
  - D1 (a)'s cost was given as state goldens only: "i quadri non cambiano" (`domande_ratifica.md:16`).
  - It did not show that **(a) changes the picture of every mid-line resolution switch**, nor that (b) keeps it (hilo: 0 rows).
  - It did not show that an OCS photograph of exactly this case exists (B1).
- **Required.**
  1. Narrow the identity claim everywhere it appears: constant BPLCON1 **and** constant BPLCON0 HIRES, **and** BPL1DAT landings at least 4 colour clocks apart.
  2. Declare both classes in A1 (D2-A1 or a new D, and the Consequences) and in C-DN11's text and trigger.
  3. Add a spec row (T-HIRES-SWITCH, numbers from the model) and a mutant.
  4. Read hilo (B1).
  5. Re-put D1 to Francesco with this consequence beside the photographs' threshold argument.

### B3 - BLOCKING (text; no decision changes). Two implementers would not write the same code: R2's text, its prose and its instruments disagree.

- **Removal.**
  - **What R2's text says:** "remove entries with pending = (0, 0) and entries with age >= 128" (`specs/scroll_delayed_load.md:33`). That means any dead entry, wherever it is in the queue.
  - **What both instruments do:** remove from the **head** only, while the head is dead or stale (`gate1_scratch/dlmodel.py:35`, `gate1_scratch/dl.inc:74-77`).
  - **They differ:** d = 5; W `$FFFF` @40; C = 0 @43 (the word is missed); W `$0000` @44, @45, @46. The instrument draws nothing; R2's text draws `[202,234)`. A dead younger entry behind a pending head decides whether the fourth landing discards the head.
  - **T-SWEEP's 400/400 agreement** is between two head-only instruments, so it cannot catch this.
- **"Lost".**
  - **What the prose says:** a missed word "is lost if the next word loads first" (C-DN11, `adr_0037_a1.md:53`; D2-A1 `:34`; `gate1_photographs.md:46`).
  - **What R2 does:** it never discards an older pending entry when a younger one loads. The older word is overwritten only if both load **in the same period** (younger wins because the loop runs oldest first).
  - **They differ:** d = 5; W `$FFFF` @40; C = 0 @43; W `$F0F0` @44. The model shows the younger word at `[186,194)` and then **the older word at `[202,234)`**. A word therefore appears after a word that landed later, and the one lost is the younger.
  - **Scope:** for DMA cadence (W apart) and for any single writer, prose and R2 coincide. They part only for interleaved writers (B2 class 2), which is exactly the region nobody has photographed.
- **Required.**
  1. Choose one rule and write it in R2, the prose and C-DN11 alike. My recommendation: **when an entry loads for parity P, every older entry still pending for P is dropped**. This is the prose's "lost", the one-holding-register reading both emulators share, and it makes "remove dead entries" and "remove from the head" coincide. It changes no DMA-cadence picture and none of the three titles.
  2. Say that the oldest-first loop must not stop at the first match.
  3. Add a case and a mutant for the rule.
  4. T-SWEEP's generator must include interleaved writers.

### B4 - BLOCKING (bounds; a layout decision to record). The new state cannot be added inside A1.6's bounds, and `den_hist`'s retention is justified for one tree of three.

- **The arithmetic.**
  - The OFF `am_denise_t` ends 4 bytes before its size (15,740 of 15,744).
  - The queue (3 x (12 + 1 + 1)) plus a count and two per-parity counts is about 45 bytes. Kept beside `den_hist` (D7-A1, `adr_0037_a1.md:46`), it grows the struct by about 48 bytes.
- **What that breaks:**
  - `src/hal/rpi4/main.c:242` (`_Static_assert(sizeof(am_machine_t) == 1486032u`), whose comment requires `mmu.h:23-25` to move with it;
  - `tests/machine/test_disk_drive.c:1416` and `:1434`;
  - `tests/check_cores_default.sh:301-302` (CD4 greps the literal asserts);
  - the image recipe's check "the machine diff against R0549's freeze: only R0551's declared files" (`specs/scroll_delayed_load.md:168`).
- **What forbids the edit:** A1.6's bounds ("Nothing else in `src/`, `include/`, `tools/`, `third_party/` or any HAL file", `adr_0037_a1.md:99`) and the Release Document's Out of scope ("every HAL file", `:49`). Gate 1's scratch kept its state in statics, so this never showed.
- **The ON layout has room:** 116 bytes before cell D. But the spec does not say the fields go in core 1's private region, and they must not go into cells R or A or the ring (ADR-0080 D3.3).
- **`den_hist`.**
  - D7-A1's reason, "the layout pins (the Reference's `offsetof(am_chipset_t, den_hist)` prefix tests)", is true for the **Reference** (`tests/machine/test_denise_collisions.c:1297`, linked against `aminds_reference`).
  - The machine's `am_denise_t` has no such pin.
- **Required.** Record one of these in A1 and the spec, with the compiler's figures:
  - **(a), recommended.** In the machine, **replace `den_hist[6]` (48 bytes) by the new state in place**: no size change, no HAL edit, no dead state. In the Reference, keep `den_hist` unwritten with the new fields after it, as the header's rule requires (`specs/scroll_delayed_load.md:121`). Open a register row for it (N4).
  - **(b).** Keep `den_hist` in both trees and add to the bounds `src/hal/rpi4/main.c`, `mmu.h`, `test_disk_drive.c`, `check_cores_default.sh` and the recipe's declared-file list, with the new figures. R0526, R0528 and R0532 moved the same figure at their Gate 3. It is a HAL file, so it should be stated to Francesco, not slipped in.
- In either case, name the ON placement (before cell D, core 1's region) and re-cut the R0541 field-count check where it lives.

### Non-blocking findings (N1-N12)

- **N1. The offset's bound is misstated.**
  - *"bound the offset to about 4-8 periods"* (`gate1_photographs.md:64`). An offset above 6 is unreachable while C-DN10's first-pixel latency and the constant-scroll picture are kept: the pixel would have to appear before its load, which is why the instrument has no phi > 6 (`dl.inc`: `hist >> (6 - phi)`). No phi = 8 was run.
  - Offsets 4 and 6 score identically on timing1-3 (`gate1_evidence/feature_scores.txt`, q4 and q6).
  - Restate: 6 is the **largest offset compatible with C-DN10**. It is chosen because it removes the post-load delay line (one mechanism, §7.2) and gives the best reachable decrease threshold (N = 7 against the photograph's partial 6 and full 7). The overscan tests (B1) may constrain it further. Correct D5-A1 (`adr_0037_a1.md:42`) and the sheet's D1.
- **N2. 128 is an unexplained constant** (§7.2). It appears in `adr_0037_a1.md:35` and `specs/scroll_delayed_load.md:33`, and the two disagree by one: "older than 128" against "age >= 128". It changes pictures in pathological sequences: an entry missed twice could otherwise load at T + 2W < 128.
  - Derive it, for example "an entry that cannot load by T_max + W = 68 is dropped", or remove it and let the queue bound state.
  - Add a mutant.
- **N3. The "three words" reason is D2 (b)'s.** "a hires word at delay 15 loads 36 periods after landing" (`adr_0037_a1.md:35`) holds only without the hires mask.
  - Under D2 (a), three are needed for a lores delay of 13-15 (T up to 36 > W = 32) together with a missed word's extra W, and for Copper bursts every 4 colour clocks.
  - State that a single writer never needs more (B2), and that the overflow rule (discard the oldest) is an invented rule for interleaved writers, with C-DN11's trigger.
- **N4. `den_hist`'s residue needs a register row with owner and trigger** (the R-0023-PREV precedent, ADR-0023 A1.D4). "removed by a later release" (`adr_0037_a1.md:46`) names neither. Under B4 (a) this applies to the Reference only.
- **N5. Performance: an estimate is owed, and the tripwire is misnamed.**
  - R-GNG-TRIPWIRE is **MET, CLOSED** (`COMPONENTS_ON_CORES_MILESTONE_STATE.md:34`). It is a board reading in a K image, so "the tripwire ... read on the host" (`specs/scroll_delayed_load.md:162`, `:262`; `adr_0037_a1.md:104`) cannot be done.
  - My estimate:
    - Core 1's replay on *Capricorn One*'s heaviest phase is 46,724-47,194 busy cycles per line (`releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md:114`), against core 0's `T_P` of 77,609-80,625. That leaves about 30,000 cycles before core 1 becomes the critical path.
    - The serializer step is a minority of the replay: R0484's rewrite of it alone moved the whole host run by 5-6 % (`src/machine/am_denise.c:1092-1094`).
    - Landings fall at clock granularity, so ages differ by multiples of 4, and **at most one load period per parity per colour clock** is possible. A per-clock form costs a few compares per entry, and the 64-bit history work disappears.
    - So even a doubling of the step stays well inside the margin, and the earlier quiescence (no 36-period history to drain) works the other way.
  - Required: write the estimate into A1.6. Gate 4 measures core 1's per-line replay cost before and after on the host (R0537's line profile or equivalent) on the heaviest phase. The sitting keeps its `ratio >= 100` stop (`specs/scroll_delayed_load.md:186`). The closure audit records that the acceptance reading predates R0549 and R0551 (Release Document `:56` already says so).
- **N6. The board Oracle as planned never reaches a corrected field.**
  - R4's stop is "3,100 `[BH]` lines or `t=205`" (`specs/scroll_delayed_load.md:179`). The H image prints one line per field: R0549's sitting read 12,165 lines at t = 240 (`releases/R0549_Blitter_Idle_Correction/docs/gate4_board_sitting.md:14`).
  - So 3,100 lines end near field 3,100, below the first corrected field, 3,673.
  - Required: make R4 at least 4,700 `[BH]` lines (or t=205 alone), and make row 3 require the compared range to include 3,673-4,689. Otherwise his eye is the only board check of the correction.
- **N7. Missing cases and mutants:**
  - M-QUIET: the predicate without "no word pending". T-QUIET covers it, but the mutant is not listed.
  - M-STALE (N2).
  - B2's T-HIRES-SWITCH and B3's rule.
  - A **pending entry across hpos 0 and across a replay boundary**. This is the dash's own geometry: the write for the next line lands while the current line is displayed.
  - `am_denise_reset` in mid-line (RESET instruction) clearing the queue.
- **N8. Provenance.**
  - Record the datasheet's sha256 (`ff30d6d389737a9774ac521e2e985f47ac49dc6fe153339d585b36bc15c9f978`) and its URL.
  - The emulator files are a working copy without `.git` (`verify_quotes_gate1.sh:11`): record the fetch URLs at the pinned commits, or the files' hashes.
- **N9. The instrument is not the spec in two places.**
  - It kept `den_hist` written and its term in the quiescence predicate.
  - Its state is static.
  - "every number ... can be regenerated from it" (`specs/scroll_delayed_load.md:5`) is therefore true for pixels and kills, not for D7-A1's predicate or the layout. Say so. Gate 4 re-measures on the real code (planned).
- **N10. D2 and C-DN12.**
  - C-DN12's trigger should say **OCS** (the evidence is ECS).
  - Tell Francesco that node0088's own pair, "up to 15 pixels of delay. In high resolution mode, scrolling is in increments of 2 pixels", reads at least as naturally as a 0-14 hires-pixel range (three bits) as today's 0-30. The unit of "pixels" is ambiguous, so this is a reading, not a source.
  - `simple*` (B1) tests the mask at constant scroll.
- **N11. Two small factual items.**
  - The ADR calls the rejected single-latch alternative "WinUAE-like" (`adr_0037_a1.md:63`). Gate 0 read WinUAE as a free-running modular comparator (`gate0_research.md:63`), which is not the alternative measured. Name it plainly.
  - Record this review's place before the ratification answers (header).
- **N12. Reading precision.** State the dark threshold used by `runs.py`. My timing2 starts sit 2-3 pixels right of the document's, outside its stated 1.5-pixel precision. The difference is in the model's favour.

## 7. Conditions, in one place

| # | condition | blocking | goes to Francesco |
|---|---|---|---|
| C1 | B1: read overscan1-6/1b-6b, simple0-14, bpl0dat1-4, copbpl1-3/1h/2h, hilo with Gate 1's instrument; report; revise D1/D2/C-DN11 if they move | **yes** | **yes**: extend Q2's admission |
| C2 | B2: narrow the identity claim; declare the HIRES-switch and interleaved-writer classes; T-HIRES-SWITCH and a mutant; re-put D1 with hilo's consequence | **yes** | **yes**: D1 |
| C3 | B3: one rule for "lost" and removal, in R2, the prose and C-DN11; the loop does not stop at the first match; a case, a mutant, interleaved writers in T-SWEEP | **yes** | no |
| C4 | B4: the layout decision, (a) or (b), with the compiler's figures; the ON placement named; the bounds amended to match | **yes** | only if (b) (a HAL file) |
| C5 | N1, N3, N11: the offset's bound, the three-word reason, the WinUAE wording | no | with the sheet |
| C6 | N2: 128 derived or removed; ADR and spec made equal; mutant | no | no |
| C7 | N4: `den_hist`'s register row | no | no |
| C8 | N5: the cost estimate in A1.6; the tripwire wording; Gate 4's core-1 measurement | no | no |
| C9 | N6: R4's stop and row 3 cover fields 3,673-4,689 (must be in Gate 3's run sheet) | no (must be in the run sheet) | with the sheet |
| C10 | N7: the missing cases and mutants | no | no |
| C11 | N8, N9, N10, N12: provenance, the instrument caveat, C-DN12's trigger and the node0088 reading, the threshold | no | N10's reading, with D2 |

## 8. Effect on Francesco's decisions

| decision | effect of this review |
|---|---|
| **Q2 (a)** | **Scope to be extended** (B1): he admitted five tests on an account that said five existed. |
| **Q3 (a)** | No change. The decrease gap is in the photographs and the model draws it. B1 may refine the threshold. |
| **Q4 (a)** | No change. The re-derivations are as planned, plus B4's layout. |
| **D1** | **Re-put** (B2, N1): (a) also moves every mid-line resolution switch, (b) keeps it at scroll 0, hilo (OCS) can tell, and the "4-8" bound is really "at most 6". |
| **D2 (a)** | No change in substance. More support is likely from `simple*` (unread), plus node0088's reading (N10). |
| **D3 (a)** | No change. Pin the copy's hash (N8). |
| **Ratification line ("R0551 A1: sì")** | Should wait for C1-C4. |
| **Q6, Q7, Q8** | No change. R4's stop is extended (N6). The merge with R0550's Parte P is mechanical as written (`specs/scroll_delayed_load.md:202`). |

## 9. Verdict

**FAIL, with bounded remediation (B1-B4), recommended for Francesco's approval.**
- **The architecture stands.**
  - A delayed load replacing the tap is the right shape for what the photographs show, and it removes the dash without touching anything else in the three titles. Verified: 804 *Capricorn One* lines, column 0 only, Reference equal to machine, my re-run identical.
  - The amendment route and the base-plus-patch plan are right.
  - The tests-first plan with M10 measured on the current code is right.
- **The ground does not yet stand.**
  - Most of the relevant real-hardware photographs are unread, including the dash's own regime and two OCS photographs (B1).
  - A visible consequence was hidden behind an identity claim, and D1 was asked without it (B2).
  - The rule is not yet one rule (B3).
  - The state does not fit the bounds (B4).
- **What happens next.**
  - Gate 1 discharges C1-C4: the readings, the text, the layout. Francesco answers the extended Q2 and the re-put D1 together with the ratification sheet.
  - If the readings confirm the model and D1 stays (a), attempt 2 is a check of the discharge.
  - If a reading contradicts the model, or D1 becomes (b), Gate 1 re-drafts and attempt 2 reviews the revision.
  - Gate 3 does not start before attempt 2.
