# R0544 Cores Acceptance - Gate 2 Architecture Review, attempt 1 (blind)

**Model:** Sonnet 5.5 (`claude-sonnet-5-5`), by Francesco's Q9 ("... Q9 sì, ADR-0083, Sonnet"). A recorded deviation from the `gate-architecture-review` agent's Opus default, as at R0539 and R0543. Effort: not confirmed. `~/.claude/settings.json` sets `effortLevel: high` only under `modelSettings.claude-opus-5-5`; there is no entry for Sonnet. The repository's `.claude/settings.json` has no model pin. Nothing was committed or edited; the board was not touched; nothing is left running. The reviewed files are untouched.

**Reviewed:** `docs/adr_0083.md` (rev 1, PROPOSED), `specs/cores_acceptance.md`, `docs/a_q1_domande.md`, all under `releases/R0544_Cores_Acceptance/`.

**Judged against:** ADR-0079 (D7, D7.5, D8, D10, D11), ADR-0072 (D5, Q4), ADR-0080/0081/0082, Roadmap v2.1 §9B, the committed captures of R0540 and R0543, R0540's `reference_sitting_rule.py`, `tools/board_compare*.sh`, R0542's (b) outputs. The author's claims were not taken as evidence.

## What I ran

- `docs/sources/verify_quotes.sh`: ALL QUOTATIONS PRESENT (98 checks).
- `docs/sources/verify_quotes_gate1.sh`: ALL QUOTATIONS PRESENT (53 checks).
- The prototype (`docs/prototype/speedup_reading_proto.py`) re-run on the twelve committed captures, from outside the repository: output **byte-identical** to `p1_speedup_reading.out`. This confirms the arithmetic of D1 on the committed captures: 1.044 = 400/383, per-window floors 1.053 / 1.053 / 1.053 / 1.020, *Workbench 1.3* no figure.
- An independent pass over the captures (scratchpad `ctl.py`, importing R0540's frozen parser read-only):
  - the day-to-day control's distribution of d = ratio_S - ratio_P;
  - C's `ratio` and `late/fields` in all windows;
  - `pres_inline` and `pres_peak` on every capture;
  - `max_step_cck` on the C captures;
  - the recorded sha256 of the sat images (R0540 `bench_images.txt`, R0543 `bench_images_r0543.txt`); I did not rebuild any image.
- `git diff f4a805f8 HEAD -- src include tools third_party reference`: empty. `CMakeLists.txt` differs by 2 lines.

## What is genuinely new

No new architecture and no new CPU state. Gate 0's "no escalation" (G0 8) stands, and I do not re-litigate it. What is new is a set of **acceptance rules** and three amendments to ratified readings:

- how the Roadmap's "speedup in board units" is printed for a shipped image that is paced;
- what counts as "ambiguous", Francesco's Q3 trigger;
- a board hash on two more titles;
- the corrected expiry of E-PRES-FULL.

**ADR-0083 is required.** The reasons are Manifest §7.5, and that D3 and Amends rows 5-6 change ratified text (ADR-0072 Q4 and the R-PRES-FULL row; ADR-0079 D10). The R0540/R0543 precedent is the same. Boundaries touched: §17.8 (the Oracle, ε = 0) only as an instrument. Layer Responsibility, No Leakage, the HAL boundary, State Ownership, Component Isolation and No Hidden Coupling are untouched; `src/` and `include/` are not changed. §7.3's order is respected: Fidelity (the Oracle) and Correctness (the exact rule) come before Performance (the figure is only a floor). §6.5 holds, with the NOTE N6 below.

## Findings

### BLOCKING

None. No finding sends the release back to Gate 0 or Gate 1. Q3 (a), Q4 and Q5 (b) stand. Conditions C1-C7 are text and recipe edits to be met **before the Italian page is shown to Francesco**.

### CONDITIONS

**C1. D1.4 and A1: what "UNAMBIGUOUS" certifies, and the post-data thresholds** (`adr_0083.md:20-24`; `a_q1_domande.md:16-23, 59-63`; `specs/cores_acceptance.md:33-34`).

*Facts I verified.*
- The control's distribution is S-P = 0 in 27, -1 in 2, +1 in 2 of 31 windows (*State of the Art*); 0 in 13 and -1 in 1 of 14 (*Capricorn One*); 0 in 18, -1 in 16, +1 in 1 of 35 (*Workbench 1.3*).
- In the heavy phase it is 76/76, 76/76, 76/76, 78/78: identical.
- Every |d| <= 1 and every median is 0.

*Judgement on the post-data thresholds.*
- They do not undermine the control, because the verdict is invariant to the threshold. Any median bound >= 1 and any per-window bound >= 1 give the same READING on this data. The disclosure in D1.4 is honest and sufficient as disclosure.
- They are not derived from first principles in the text, though, and they can be. Two derivations give the same numbers:
  - (i) **Quantisation.** Two integer-rounded readings of one capacity differ by at most 1, so a median bound of 1 is the "same value" bound.
  - (ii) **The claim's margin.** The headline's margin over 1.000 is 4.4 points (4.4 % of 95.75). Half of it is about 2, which is the per-window bound.
- Recommended: **keep the values 1 / 2 / 5, but state these two derivations in D1.4 and say that the verdict is the same for any bounds >= 1.** Do not replace them with different numbers.

*What the control does and does not cover, which Francesco is not told today.*
- The control compares two **serial** images at `ratio` 76-78 on the heavy phase (2026-10-11 against 2026-10-14). It tests day-to-day stationarity of that machine on that board.
- It says nothing about:
  - R's own repeatability (one R boot per title, D1.5);
  - the **layout lottery of 6.3 %** (R0460; ADR-0079 D7.5), which a same-bytes comparison cannot see.
- The headline margin, 4.4 %, is **smaller than the lottery**. D1.5 lists the lottery as a limit, but nowhere is it set against the 4.4 % margin, and the READING line says only UNAMBIGUOUS.
- A reader will take "UNAMBIGUOUS" to certify 1.044. What it certifies is "no day-to-day drift detected".
- Required edits:
  - (a) rename or scope the READING line (for example "NO DRIFT DETECTED by the day-to-day control; layout lottery and R's repeatability not covered");
  - (b) add one sentence to D1.4 and to A1 on the Italian page: the floor 1.044 is smaller than the 6.3 % lottery, so it shows C is at or above the Reference to within that lottery, not a measured margin;
  - (c) say on the page that only *Capricorn One*'s heavy phase (four identical windows) bears on a printed figure. The *State of the Art* and *Workbench 1.3* "holds" verdicts bear on none that the headline prints beyond the three near-1.00 floors.
- Minor: *Workbench 1.3* has S-P = -1 in 16 of 35 windows against +1 in 1 (mean -0.43). The median test has no power against a sub-point bias. This is irrelevant to any printed figure (that title prints none) but should not be described as "holds" in any stronger sense than the rule.

**C2. D1.2 wording and Gate 0's "at most"** (`adr_0083.md:18`; `docs/gate0_research.md:102`).

- D1.2 says a floor below 1.000 means "no speedup shown, **never a slowdown**". That is too strong. A paced C says only `ratio_C >= 100`. At *Capricorn One* t=205 (R exact at 114, floor 0.877), C may be anywhere from 100 upward, so neither a speedup nor a slowdown is established. The reading is legitimate and hides nothing: C is paced in 102 of 102 windows, and every printed row is in the table. A slowdown of C would appear as C exact, and A2 catches that. Reword to "no speedup shown; neither speedup nor slowdown is established". (That floor is outside the heavy phase and is printed in the table.)
- `gate0_research.md:102`: "the milestone's speedup ... is **at most 1.04** on one phase of one title". A floor is an **at least**. This is a direction error in the Gate 0 record the closure audit will quote (`docs/a_q1_domande.md:9` says "almeno", correctly, and D1.3 says "floor"). Correct or annotate it. The labelling is otherwise consistent everywhere I looked (ADR, SPEC 2.8, Italian page, Release Document Q4).
- The figure is a pure function of R: C's `ratio` is 100 everywhere, so 1.044 = 100/95.75. D1.3 should say so in one clause. The Italian page nearly does ("almeno").

**C3. D1.9 / R-ACC-REPEAT / A4: the consequence is presented, but not completely** (`adr_0083.md:29, 78, 99`; `a_q1_domande.md:40-47`).

D1.9 and A4 say the reading is repeated "if R0546 changes the shipped machine". R0546 is, by his own words, a placement release (presentation on core 2 or 3), so the change is **the expected case**, not a hypothetical. The text then understates three things:

1. **The repeat needs Francesco's board time.** Fresh C boots on the new image (three at least), not a script rerun. The page says "la lettura di chiusura si ripete".
2. **The day-to-day control cannot be re-run from the committed captures.** P and S are 2026-10-11 and 2026-10-14. A new C on a later day is not bracketed. D1.9 says "D1-D3 unchanged" without saying how A1 is evaluated. A fresh S boot on the repeat day is the minimum (the control compares the S arm on the later day with the 2026-10-11 P arm, then the same-day stationarity premise is re-checked), or the control must be declared not to cover the new gap.
3. **The board Oracle (D2) is not mentioned in D1.9.** R-ORACLE-MINUTE's trigger ("any change of what the machine computes") does not say whether R0546 qualifies. Presentation is downstream of the hash stream, so probably not, but R0546's Gate 0 must declare it. Say so in the row.

Missing option for A4: **(c) defer the acceptance sittings** (R0544's two H boots and the speedup reading) **to R0546's final image**. R0544 would then freeze with the ADR, the E-PRES-FULL correction and the audit outline, and the milestone would have one acceptance sitting, not two. Francesco answered Q5 (b) before the R0546 message, and R0544's sitting then accepts only *Denise on core 1*, an image the milestone will probably not close on. He should be offered (c) and told the cost of (a). Not offering (c) is the one place where the page is not fully honest about his time.

**C4. D3 and Amends rows 5-6: define "presentation off core 0", and do not leave an ownerless exception** (`adr_0083.md:37, 65-66`).

- ADR-0072 Q4's ratified text says that on cores the inline drain "would be a wait, which §17.3 forbids, so *Components on Cores* **must replace it**". D3 turns this into "stands while presentation runs on the bus core; a placement of presentation off core 0 replaces it first". Row 6 is an amendment of ADR-0079 D10's reading and is labelled as such. Row 5 amends ADR-0072's own text. Labelling both as "corrected" soft-pedals a weakening: "must replace it within the milestone" becomes "replace it when something moves". The amend form is right and honest in the table; the prose should say weakening.
- "Presentation off core 0" is undefined. The R0510-B design may move only the **flip** to a core, leaving the log's drain and `fb_on_line` inline on core 0. In that case E-PRES-FULL stands, forever, with no owner. D3 must say which placement fires it (any consumer of the presentation log on another core; not a flip-only core) and that the closure audit records E-PRES-FULL's disposition explicitly if R0546 does not fire it, with the trigger "any placement of the log's consumer".
- D3's "peak 199-200 of 512 rows" is *State of the Art* alone (R0543 `pres_peak=200`, R0540 199); *Capricorn One* and *Workbench 1.3* read 1-2. Say so; it is the headroom R0546 will design against.
- Apply as an annotation at ratification and as an amendment at R0546's Gate 0 if Francesco prefers, since R0546 is the release that decides the replacement. This is a choice to offer on A3, not a defect.

**C5. The control-identity proof (D1.4; SPEC 2.5) does not cover the headline's title and proves rebuilds, not the sat images** (`adr_0083.md:22`; `specs/cores_acceptance.md:46-47`).

- `p1_control_identity.out` and SPEC 2.5 build *State of the Art* and *Workbench 1.3* only. The title carrying the 1.044, *Capricorn One*, is inferred. It is the same sources with a different disk **name**, so the inference is sound, but cheap to prove.
- More important: the sat images differ in bytes. R0540's F (`7251...`) and R0543's S (`48e9...`) have different sha256 because the image name is embedded (`r0540-bench-f` against `r0543-bench-s`). The identity shown is of rebuilds under **one** name. The loop is closed only if each rebuild under its **original** name reproduces its recorded sha256 (`R0540 bench_images.txt`; `R0543 bench_images_r0543.txt`). R0540 records a reproducible build in fresh directories, so this is feasible. Add *Capricorn One* and these sha256 comparisons to `control_identity.sh`. If a sha does not reproduce, the premise is "not proved" and the READING line already says so; that is the correct fallback.

**C6. Inconsistent "cores code unchanged" checks** (`adr_0083.md:27, 93`; `specs/cores_acceptance.md:42, 60`).

D1.7 and SPEC V6 diff `src include tools third_party reference`. SPEC 3 and A-Q1 (vi) for the H build diff `src include third_party reference`, without `tools`. `tools/rpi4-baremetal.toolchain.cmake` is a build input of the image. Harmonise to include `tools`, or state why H excludes it (its comparison tools are not part of the image).

**C7. SPEC 2.4's "INVALID (repeat)" has no meaning for committed captures, and A-Q1 is not exhaustive** (`specs/cores_acceptance.md:36-44`; `adr_0083.md:87-101`).

- The twelve captures are committed history. An INVALID verdict on one of them (V1 damage) cannot be repaired by a repeat except by a **new sitting**, which is Q3 (b). D1.4 reserves Q3 (b) for ambiguity. Define: any invalid committed capture is a report to Francesco, as ambiguity is.
- A-Q1 says "exhaustively", but these additions are not listed:
  - the validity rules V1-V7 with their stop/repeat split, and the exit codes (0/1/3/4/2);
  - the stop rule of "at least 3,100 `[BH]` lines or 205 s" and the boot order (D2.1);
  - "AMBIGUOUS: the session reports and does not run Q3 (b)" (SPEC 7);
  - the cycles line as a printed context line (covered by Q4, but the audit's wording is new).
  
  Add them to (viii) and (v), or one new item. I found (i)-(xiv) otherwise correctly classed as additions and nothing misclassified as an application.

### NOTES

**N1. The Reference was already near real time, so the figure measures the Reference, not the cores' effect.**
- R0540 read the shipped serial machine at 0.80 of the Reference (*Capricorn One* heavy phase 76 against 95; `sitting_rule.out`). C is held at 100 by the governor. So the cores took the shipped machine from 76 to at least 100 (a floor of about 1.31 against its own predecessor, R0543's tier-1 reading), while against the Reference the floor is 1.044.
- D1.3's "no milestone speedup beyond these lines" is right for the Roadmap sentence. But the closure audit (SPEC 6 (2)) should also carry R0543's S-to-C reading, labelled as a different thing, or the milestone's record will show only 1.044 beside the Roadmap's stated 1.4-1.5 Amdahl estimate (a go/no-go estimate against the single-core line, not against the Reference). Francesco should be told this once, in plain words. It is already implied by "Non è un ×1,5" (`a_q1_domande.md:9`).

**N2. D2, the pass rule: exact in everything it fixes; one soft point.**
- It uses the existing `board_compare*.sh` (PASS over n, EXIT line, exit 0, `BF` equal), a banner check, the grammar checker, and no `FATAL`/`WARNING`.
- Soft point: `BF: <k> equal, <u> not compared` prints `u` without a bound. In `board_compare.sh` `u` counts valid `[BF]` lines after the last `[BH]`, which is 0 or 1 in R0542. Bound it (for example u <= 2) so that "all lines equal" cannot hide many uncompared lines.
- The host side is robust: `board_compare.sh` replays the board's own `[BI]` script on the host, so *Workbench 1.3*'s disk events are compared, not assumed. The "3,200-field host check" in SPEC 3 is a smoke test, not part of the verdict; say so.

**N3. D2's limit (first minute, not the heavy phase) is stated honestly and I judge it adequate for "the Oracle passes on host and board".**
- Host: ε = 0 on whole runs of all three titles (R0543 Gate 4). Board: ~3,100 fields (about 62 Amiga seconds) per title, the same depth as R0542 (b) on *State of the Art* (3,141-3,168).
- The Roadmap sentence sets no depth, but the closure audit must say "board: first minute" in the sentence that claims it. R-ORACLE-MINUTE does this.
- Not stated, and worth one line each:
  - What the first minute of *Capricorn One* contains. It may be mostly boot and loading. The host exporter's own run (SPEC 3) can show when the display content starts, so the limit is quantified, not adjectival.
  - *Workbench 1.3* on the board has **never** run the hash image. The unstated risks are (a) its H image's speed (if the hash image is not paced at 100, 3,000 fields at 205 s could fail on time, which the rule calls FAIL, not repaired, not a correctness failure), and (b) a first-ever disagreement being a STOP rather than a repeat. The page's "Cosa non so" (`a_q1_domande.md:61-63`) gives both. They are adequate; (a) is the more likely, and the C captures (ratio 100 at ~50 fields/s) suggest a 205 s limit is generous.
- `max_step_cck` on the C captures is 178 and 182 against a 227-cck line, so "steps about one line" (D2.3) is true. *State of the Art*'s 45,210 is the long-step title, already covered by R0542 (b).

**N4. D4 and D5 are correct.**
- Q7 (a) is recorded as superseded, not edited (`adr_0083.md:12, 40`). R0545 is already a research record (CLAUDE.md), so R0546 is the right identifier.
- G-GIC is trigger-only. R-SMP-PREFETCH is offered at the closure, now after R0546. The closure audit comes after R0546, and R0544 writes only an outline and draft.
- R-DN6 ("the board does not hold 100 % in play") is answered by C at 100 in 102 of 102 windows; "proposed if the reading holds, closing is his" is right.

**N5. §6.4.**
- Both scripts pass (98 + 53).
- I spot-checked the Italian quotations (his R0546 message, "riga tagliata: a.", "D1 a", the two firmware statements) against their sources; each carries its claim. A caution: the full ruling quoted is "D1 a, D2 ripeti, D3 b", where D2/D3 concern the invalid W pair and are not extended here; the ADR cites only D1 a, correctly.
- The one defect found is C2's "at most" in the Gate 0 record.
- The ADR's date and base statements are consistent with `git`: the base `d5be7717`, with `src include tools third_party reference` unchanged since `f4a805f8`.

**N6. §6.5.** Two Python readers plus a Perl second reader, a mutant runner and a verdict script with its own second reader, for a reading of twelve committed files and two captures, is more than minimal. It follows the project's R0540/R0542 convention and is declared in A-Q1 (viii). I do not require reducing it, but A5's "in blocco" should name it as an item he can strike.

**N7. State of the Art and Workbench 1.3 controls.** The "holds" verdicts on *State of the Art* and *Workbench 1.3* gate no printed headline beyond the three near-1.00 floors; see C1.

## Questions for Francesco, as they should read after the conditions

- A1: thresholds, with the two derivations and the invariance stated, and the lottery set against the 4.4 % margin.
- A4: with (c) offered, and the board time stated.
- A3: add the choice "annotation now, amendment at R0546's Gate 0".

None of these changes his Q1-Q9 answers.

## Verdict

**PASS WITH CONDITIONS.**

Conditions C1-C7 are to be met before A-Q1 is shown to Francesco.

This is a recommendation for his approval. Final authority rests with Francesco. Gate 2 does not approve the release forward on its own authority, and nothing in `docs/adr/` is changed by it.
