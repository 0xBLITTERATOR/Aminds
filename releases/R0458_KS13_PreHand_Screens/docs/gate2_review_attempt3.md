# R0458 — Gate 2: ADR-0027 Amendment A1, attempt 3 (focused verification of attempt 2's repairs)

**Configured model and effort (read, not assumed):** the project's
`.claude/settings.json` has only a `permissions` block, with no model or
effort key. The user-level `~/.claude/settings.json` sets
`"model": "claude-fable-5-1[1m]"` and has no `effortLevel` key. This pass
ran as the `gate-architecture-review` subagent on its frontmatter model,
Opus (Opus 5), at the default effort. **Max effort is not claimed.** No
fallback was observed. The Machine Timing design-phase override does not
apply, because that phase closed on 2026-08-24.

**Scope.** The repair commit `1bde9d6e` on `main`, which touches:
- `docs/adr/0027-copper.md` (Amendment A1);
- the release document;
- `docs/research_gate0.md` (the Corrections section);
- `docs/evidence_fsuae_2026-09-11.md`.

Every citation the commit adds or changes was checked against its target:
- the decoded AHRM nodes (`scratchpad/g2r0458/node*.txt`);
- the emulator sources at the pinned revisions (`scratchpad/g2a2r0458/`);
- `git ls-remote` for WinUAE's tag;
- ADR-0027 D4/D5, ADR-0056's Context and A2 (revision 2);
- the register rows, R0377, and the three R0375 logs.

The machine sources are unchanged: `src/`, `include/` and `tests/` show an
empty diff from `4cf368c3` to `1bde9d6e`, and `src/` and `include/` show an
empty diff from `96cd5df3` to `4cf368c3`.

---

## Verdict: PASS WITH CONDITIONS — one condition (text), seven minors

- **Attempt 2's findings:** NB-1 and NC-1 to NC-6 are all applied, and
  every added or changed citation carries its claim. There is no BLOCKING
  defect.
- **One new tension, with ADR-0056 A2 revision 2:** A1.5 still says the
  Kickstart stage "no longer exercises long core waits". The repaired
  sentence that follows now widens the rationale class to HAL-owned waits,
  and A2 keeps an in-run status print of about 18.5 ms on that stage
  (C3-1).
- **The engineering is untouched.**

## 1. Attempt 2's findings, item by item

| item | status | new text (ADR-0027 unless stated) |
|---|---|---|
| NB-1 | **APPLIED** | :669–674, "R0454's DMA delivery keeps its general rationale: any core-blocking wait longer than the polled FIFO's budget, whether the HAL owns it or not (the polled-audio row; ADR-0056 Context). After A1, a legal MOVE run is still one, per the narrowed unbounded-denial row." "ADR-0056 A2" is dropped. |
| NC-1 | **APPLIED** | :520–525, "node002A ('COP1LC is automatically used at the beginning of each vertical blank time'), ratified as unconditional in D5. node0050's 'no matter what the Copper is doing' sits in the 'end of vertical blanking' sentence, which D5 records as the timing outlier, so it is not relied on". :598–599, "unconditional (D5, node002A; the three emulators agree)". |
| NC-2 | **APPLIED** | :503–510, "the green HAM frame, reached past 503 illegal MOVEs from `$4C0`" and "What CC-18 does with the `$276` pointer. It produces the `$780`/`$380` bands, past 99 illegal MOVEs from `$276` (research record §2.2 items 5–6)". :540–541 likewise. |
| NC-3 | **APPLIED** | :550, "tag `5.0.0`, commit `975a167c`". Research record :484 adds "`2b2973e1` is the annotated tag object". |
| NC-4 | **APPLIED** | :640–642, "no source, read in context, supports continuing (node0050's sequencing sentence, A1.2)". |
| NC-5 | **APPLIED** | :432–435, the Consequences bullet "State-file rows, verbatim at ratification" is added to the Amends list. Its quotation matches :366–368. |
| NC-6 | **APPLIED** (label: m3-6) | :678–682, "This applies by analogy his instruction … which [R0377] records as standing for the Pi 4 performance campaign". The release document :101–102 says the same. |
| n-1 | **APPLIED** | :608–609, "insures a determined startup address and state" (node002A) and "ensures a known start address and known state" (node0056). |
| n-2 | **APPLIED** | :691–692, "Four `test_copper.c` group-3 assertions flip, including the MOVE to $040 without CDANG". The release document :40–41 says the same. |
| n-3 | **APPLIED** | Release document :25–26, "three times … The `$4C0` case alone carries the argument." |
| n-4 | **PARTIAL** (m3-4) | Release document :50–52, "every row and ratified ADR passage that ADR-0027 A1's Amends list names". This drops R0449's Gate 0 record, which the Amends list names (:451–452) and the old text carried. |
| n-5 | **APPLIED** (locator: m3-5) | Research record :508–511, the Corrections entry "§4.2 and its exits". |
| n-6 | **APPLIED** | Release document :69–73, "Gate 0 measured both figures at `96cd5df3`, and Gate 2 measured them again at `4cf368c3`. The `src/` and `include/` diff between the two is empty." Verified empty. |
| n-7 | **APPLIED** (band basis: m3-7) | Release document :78–82. Every locator carries its figure: R0456 `gate4_target_boot1.md:42` gives 3.42×, R0454 `03-…boot3_ks_target.log:54` gives 3.43×, and R0454 `04-…boot4_rpo_target.log:54` gives 3.44×. |
| n-8 | **APPLIED** | :720–721, "on the record for this question". |
| n-9 | **APPLIED** | :568–570, "Their ECS CDANG-set rule (every register writable) matches node00AC's ECS CDANG-set clause." |
| n-10 | **APPLIED** | :578–581, "runs a WinUAE-derived core. No version is recorded …". In the evidence file, :27 now reads "A1.6(3)", and an n-10 note is appended. |
| n-11 | **APPLIED** | :715–717, "If declined, A1.3 rests on the admitted class and on the primary strobe reading (node0050, node0051), and the emulators are recorded as consulted, not relied on." |
| n-12 | **APPLIED** | :485–486, "ADR-0027 recorded CC-18 as a convention with the trigger 'hardware evidence', even though D4 argued it from node0057's 'only'" (D4 :193, row :162). |
| n-13 | **APPLIED** | :459–460, "D5, D6 and D7: the vertical-blank reload, the COPER chain (INTREQ is ≥ $80), and the scope" (D6 :250–251). |

## 2. Citations added or changed: verified

- **node002A.** "COP1LC is automatically used at the beginning of each
  vertical blank time" and "This insures a determined startup address and
  state" are both verbatim.
- **node0056.** "This ensures a known start address and known state" is
  verbatim.
- **node0050.** "That is, no matter what the Copper is doing, when the end
  of vertical blanking occurs, the Copper is automatically forced to
  restart …": the clause sits in that sentence, as A1.2 says.
- **D5 (:238–246).** "sourced to the instant, unconditional", and
  "node0050's own 'end of vertical blanking' sentence is the recorded
  outlier". Both carry the claim. "Timing" outlier is a fair gloss, since
  D5 sources the instant.
- **"The three emulators agree"** on the VB exit from a stopped Copper:
  - WinUAE 5.0.0: `check_vblank_copjmp` → `COPJMP(1, 1)` (:13546–13549),
    where `wasstopped` is false for `vblank`;
  - master `d9a702b5`: `COPJMP(1, true)` at vpos 0 (:10934) → `startstrobe`;
  - vAmiga `db1d4e5a`: `eofHandler` (:419) → `COP_VBLANK` →
    `switchToCopperList(1)`, whatever `copdma` is.

  All three are true. Only master's VB path lacks a locator (m3-2).
- **Research record §2.2 items 5–6** carry the `$276` pointer (item 5) and
  the rest of the claim (item 6: "`$276→$3FE` is 99 illegal pairs", then
  the `$780/$380` bands). The 503 figure is carried by §3.2 row (b) (:285)
  and by item 4's `$C9C`: $C9C − $4C0 = 2,012 bytes, which is 503 pairs.
  The ADR does not attribute 503 to items 5–6 (m3-3).
- **WinUAE tag.** `git ls-remote https://github.com/tonioni/WinUAE`
  returns `2b2973e1207f… refs/tags/5.0.0` and
  `975a167c7636d563db1c8b3292f690b6f30e71d2 refs/tags/5.0.0^{}`. The file
  at `975a167c` has the same md5 (`5b899438…`) as tag `5.0.0`.
- **ADR-0056 Context** (:73–77) names "every wait the HAL owns: the flip's
  mailbox wait (R0447) and the UART TX spin (R0453)", and "The measured
  wait the HAL cannot own (G3-F1)".
- **The polled-audio row** (state file :252) reads: "any core-blocking
  wait longer than the PWM FIFO's 144 µs … is an audible gap". It lists
  HAL-owned waits that crackled, and keeps the row open "for waits the HAL
  does not own and for the cost of polling". NB-1's new parenthetical is
  carried.
- **R0377 (:34–38).** "Francesco's standing instruction for this campaign
  was 'niente configurazioni intermedie …'". "By analogy" and the scope
  are carried. The label "performance campaign" is narrower than the
  record (m3-6).
- **The R0375 locators** are as in the table above.

## 3. Findings

### BLOCKING

None.

### CONDITION

**C3-1 — the "no long core waits" sentence contradicts ADR-0056 A2
revision 2 under NB-1's repaired class.**
- **Location:** `docs/adr/0027-copper.md:669–670`, "**After R0458 the
  Kickstart stage no longer exercises long core waits.**"
- **The conflict:**
  - The next sentence (NB-1's repair) defines the class as "any
    core-blocking wait … whether the HAL owns it or not".
  - ADR-0056 A2.2(1) keeps R0449's status line printed in-run on the
    Kickstart stage, with P ≈ 18.5 ms (`0056:1052–1055`).
  - A2.5 names those prints as the cause of D9's fired residual.
  - A2.3 itself says only "The Kickstart boot then has no G3-F1 waits"
    (`0056:1104`).
- **Repair:** "After R0458 the Kickstart stage no longer has G3-F1's long
  model steps (ADR-0056 A2.3); its in-run status print remains, bounded by
  A2.2(1)."

### MINOR

- **m3-1** (ADR :408–415; release document :3–11): the Status blocks still
  end at "Revision 2 … A focused verification pass follows". Record
  attempt 2 (FAIL on NB-1), the repair at `1bde9d6e`, and this attempt.
- **m3-2** (:556–560): add master's VB locator ("the vertical blank's
  `COPJMP(1, true)`, around line 10934") so that "the three emulators
  agree" (:599) is located for all three.
- **m3-3** (:506–507): add "(research record §3.2 (b))" to the 503 figure.
- **m3-4** (release document :50–52): "every item ADR-0027 A1's Amends list
  names: the rows, the ratified ADR passages, and R0449's Gate 0 record".
- **m3-5** (research record :510–511): "the self-strobe case in the
  demonstration's discussion" is §4.4's proposed test at :399, not §4.3.
  Write "§4.4's proposed test (:399)".
- **m3-6** (ADR :682; release document :102): R0377 says only "this
  campaign". Its brief §1 lists R0374–R0377 (configuration, guest on
  hardware, diagnostics, measurement). Write "records as standing for its
  campaign (R0374–R0377, the target bring-up)". The narrower label
  originated in attempt 2's own repair text.
- **m3-7** (release document :78–82):
  - state the basis of the 3.40–3.46× band (§7.2), e.g. "the observed
    3.42–3.44× widened by ±0.02×";
  - move "The Copper is not exercised there …" out of the third bullet;
  - re-wrap :25–26 and ADR :721.

## 4. Consistency

- **With the rest of ADR-0027:**
  - D5 is used as ratified;
  - the Amends and Unchanged lists are now complete for D2, D4, (D), the
    Consequences and D5–D7;
  - A1.2's node0050 disposition (:529–533) and A1.4(a) agree.
  - No contradiction was found.
- **With ADR-0056 A2 revision 2:**
  - A2.3's composition, the G3-F1 tolerance on boot 3's first window and
    "248 CCK" all match A1.5 and the release document;
  - A2.6(2) matches A1.5's image rule;
  - the only tension is C3-1.

## Gate 2 verdict (recommendation for Francesco's approval)

**PASS WITH CONDITIONS.**
- **Condition:** C3-1 (one sentence). The minors m3-1 to m3-7 should be
  applied in the same pass.
- **What comes after the conditions:**
  - no further review attempt is needed, because C3-1's repair wording is
    given above and adds no new citation beyond A2.3/A2.2(1);
  - the amendment then goes to Francesco for ratification, with A1.6's
    three decisions.
- **Engineering:** A1.3's decision, mechanism, exits, SKIP divergence and
  the open items stand as endorsed at attempts 1 and 2.
- **Gate 3:** no Opus escalation is needed (unchanged).
