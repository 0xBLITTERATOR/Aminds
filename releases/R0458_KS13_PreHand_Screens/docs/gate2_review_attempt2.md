# R0458 — Gate 2: ADR-0027 Amendment A1, attempt 2 (focused verification of revision 2)

**Configured model and effort (read, not assumed):** the project's
`.claude/settings.json` has only a `permissions` block, with no model or
effort key. The user-level `~/.claude/settings.json` sets
`"model": "claude-fable-5-1[1m]"` and has no `effortLevel` key. This pass
ran as the `gate-architecture-review` subagent on its frontmatter model,
Opus (Opus 5), at the default effort. **Max effort is not claimed.** No
fallback was observed. The Machine Timing design-phase override does not
apply, because that phase closed on 2026-08-24.

**Scope.** Revision 2 as committed at `07207e38` on `main`:
- `docs/adr/0027-copper.md`, lines 20–21 and 406–698;
- the release document;
- the Corrections section of `docs/research_gate0.md` (lines 481–506).

Every citation that revision 2 adds or changes was checked against its
target:
- **The emulator sources.** They were re-fetched from
  raw.githubusercontent.com at the pinned revisions. Their md5 hashes are
  identical to the scratch copies:
  - WinUAE 5.0.0: `5b899438…`;
  - WinUAE master `d9a702b5`: `30a5bec8…`;
  - vAmiga `db1d4e5a`: `534ea2cd…` (CopperEvents.cpp), `bd831bfc…`
    (CopperRegs.cpp) and `94a00433…` (Copper.cpp).

  Both pinned commits are the current heads of their default branches.
- **The decoded AHRM nodes.**
- **R0411's F-3, R0377, ADR-0052 A1.6 and ADR-0056.**
- **The register rows** in `HISTORICAL_BOOT_MILESTONE_STATE.md`.
- **Attempt 1's test binaries,** re-run in both modes (`MODE=0` and
  `MODE=1`).

The machine sources are unchanged from `4cf368c3` to `07207e38`: the diff
of `src/`, `include/` and `tests/` is empty.

---

## Verdict: FAIL — one BLOCKING citation defect, and six conditions (all text)

All three blockers from attempt 1, and almost all of its conditions, are
applied faithfully. The emulator citations now carry their claims line for
line. The engineering endorsed at attempt 1 is untouched. **But one
parenthetical that revision 2 rewrote cites ADR-0056 A2 for something A2
does not say (NB-1).** Under Francesco's 2026-09-06 ruling, that is
BLOCKING regardless of its weight.

Revision 2 also introduced one factual slip: it puts the bands on the
`$4C0` walk (NC-2). And it leaves one tension with ADR-0027's own D5
(NC-1). Every repair is one line. Another focused check of the lines listed
here is enough.

## 1. Attempt 1's findings, item by item

| item | status | revision-2 text (ADR-0027 unless stated) |
|---|---|---|
| B-1 | **APPLIED** (pin label: NC-3) | :537–547, "WinUAE 5.0.0 … **it does not resume on a CPU strobe.** `COPJMP` computes `wasstopped = … COP_stop && !vblank` … The only exit is the vertical-blank `COPJMP`"; master and vAmiga pinned; :591–598, "**WinUAE 5.0.0 dissents** (VB only) … a VB-only variant produces identical output over 600 frames"; :614, "the strobe exit" left open; :625–632, (b) re-argued on node0050/0051/0056/002A. Verified: 5.0.0 `custom.cpp:8306`, `:8358–8361`, `:13546–13549`. |
| B-2 | **APPLIED** (wording: n-9) | :554–560: matches node0052 and node00AC's ECS CDANG-set clause; "node00AC's own OCS lower bound ($03E) differs"; "ECS CDANG-clear clause also differs". Verified against node00AC and the three `test_copper_dangerous`/`isIllegalAddress` rules. |
| B-3 | **APPLIED** | :566–567, "Francesco's recollection of a real A500 boot: not yet on the record (A1.6(3))". |
| C-1 | **APPLIED** | :459–487. F-3's title is quoted verbatim (R0411 attempt 1 :74). Argument (a) "states no stop mechanism exists beyond an impossible WAIT and COPEN" is verbatim (:76), and "the sources speak, and they speak the other way" is verbatim (:82). "node0057 does not say 'only'" is confirmed against node0057. Argument (b)'s cost is stated at :645–649. |
| C-2 | **PARTIAL** | node0050 is dispositioned at :516–520, "hardware-calibrated" is dropped, and :561–565 cover the independence and FS-UAE-as-WinUAE-core points. **Residual:** A1.4(a) :623–624 still says "no source supports continuing" (NC-4). |
| C-3 | **APPLIED** | :532–536 ("the first use of emulator source … the Emu68 approval is CPU-scoped") and A1.6(2) :692–694. The "first use" claim is confirmed: ADR-0037:72, ADR-0038:64, ADR-0039:81, ADR-0040:63, ADR-0041:43, ADR-0042:54, ADR-0043:48, ADR-0045:27 and ADR-0046:33 all record "Emu68/WinUAE not consulted". |
| C-4 | **APPLIED** | :600–603, "All three secondary implementations halt … pinned by a test". Verified: 5.0.0 `:10687` runs before `:10693`; master's `validmove` ignores `skiplatch` (`:9134`); vAmiga `:145` runs before its `skip` test. |
| C-5 | **PARTIAL** | :419–449 add D2, the §24.3 bullet, ADR-0052 A1.6, ADR-0056's Context, D3, (A) and (J), and the rows by title. All are verified to exist with the quoted titles. **Residual:** NC-5, and the release document's register pass (n-4). Attempt 1's A2.4(c) is correctly not carried: revision 2 of ADR-0056 A2 rewrote that item, and A2 is not ratified. |
| C-6 | **APPLIED** (wording: n-2) | :670–683. Re-run: `MODE=1 test_copper` reports "4 TEST(S) FAILED" in `test_group3_cdang`. `test_denise_collisions` group 6 has one FAIL ("the Copper list DID execute"). Both suites pass with `MODE=0`. |
| C-7 | **APPLIED** (base wording: n-6) | Release document :62–73: the tuple, pixel-identical, the base `4cf368c3`, and the re-derivation rule. |
| C-8 | **APPLIED, differently from attempt 1's suggestion, with a reason** | :650–664 and release document :96–103. The images carry A1 if it is ratified (ADR-0056 A2.3), and the G3-F1 tolerance rests on boot 3's first window. The substance of C-8 is met: the images are declared, no vacuous reading is claimed, and "no longer exercises long core waits" is recorded. The quoted instruction's scope is NC-6. |
| C-9 | **APPLIED** (locators: n-7) | Release document :77–80. |
| m-1 | **APPLIED in the ADR** | :589, "cannot strobe itself". The research record still carries the error (n-5). |
| m-2 | **APPLIED in the ADR** | :495–497. The release document :25 still says "twice" (n-3). Revision 2's narrowing introduced NC-2. |
| m-3 | **APPLIED** | :584–585 and :611; release document :49. |
| m-4 | **APPLIED** | Research record :481–506. The row numbers 162, 165, 254, 253 and 266 are verified at `07207e38`, and master's stop is described correctly (`immediate_copper` :2874). |
| m-5 | **APPLIED** | :20–21, two bullets. |

## 2. Citations added or changed: verified

- **WinUAE master `d9a702b5`:**
  - :9122 re-arms IR1 only `if (cop_state.validmove …)`;
  - :9134 computes `validmove … !test_copper_dangerous(…)`;
  - `COPJMP` at :2936 sets `startstrobe` (:2943, :2945).
- **vAmiga `db1d4e5a`:**
  - `CopperEvents.cpp:144–145`: the comment and the `cancel` are verbatim;
  - `CopperRegs.cpp` `pokeCOPJMP1/2` (CPU accessor) → `switchToCopperList`
    (`Copper.cpp:47–53`) → `COP_REQ_DMA`;
  - the vertical blank goes through `eofHandler` (:419) → `COP_VBLANK`
    (`CopperEvents.cpp:282–290`).
- **The boundaries:** all three use `< 0x80` without CDANG, `< 0x40` with
  it on OCS, and nothing on ECS with CDANG set.
- **node0050:** the quoted sentence and "no matter what the Copper is
  doing" are verbatim. See NC-1 for how they are used.
- **node0051:** "Restart Copper from address contained in COP1LC"; carries
  the claim.
- **node0057:** verbatim, and "only" is absent.
- **node0052:** "$00 to $3E … cannot affect at all" and CDANG over
  $40–$7E; carries the claim.
- **node002A:** "This insures a determined startup address and state"; the
  quotation is carried. node0056 says it in other words (n-1).
- **The R0377 quotation** is verbatim (R0377 :35–37). Its scope is NC-6.
- **ADR-0052 A1.6** :523–531 ("A G3-F1 step … about 300 rows") and
  **ADR-0056** Context :76, D3 :222–228, (A) :599–605 and (J) :628–631:
  each carries the passage the Amends list names.
- **The register rows** CC-17 :161, CC-18 :162, SRC-2 :164, the unbounded
  denial rows :165 and :254, polled audio :252, G3-F1 :253 and the field
  boundary :266 all exist under the quoted titles.

## 3. Findings

### BLOCKING

**NB-1 — A1.5 cites ADR-0056 A2 for "the waits the HAL does not own".**
- **Location:** `docs/adr/0027-copper.md:653–654`, "R0454's DMA delivery
  keeps its general rationale (the waits the HAL does not own, ADR-0056
  A2)".
- **What A2 describes:** the Kickstart stage's in-run prints. Each is a
  synchronous UART print plus "one mailbox round-trip for the health
  query" (`0056:979–982`).
- **What ADR-0056 says about those waits:** its Context names exactly
  these two as waits the HAL **owns**: "every wait the HAL owns: the flip's
  mailbox wait (R0447) and the UART TX spin (R0453)" (`0056:74–75`). A2
  does not use the phrase anywhere. The cited text therefore does not
  carry the claim, and its own ADR states the opposite.
- **Origin:** the wording goes back to revision 1 ("such as the stage's own
  status prints"), which attempt 1 missed. Revision 2 rewrote the
  parenthetical, so it is in this pass's scope.
- **Repair:** "(any core-blocking wait longer than the FIFO's 144 µs,
  whether the HAL owns it or not: the polled-audio row and ADR-0056
  Context; after A1, a legal MOVE run is still one, per the narrowed
  unbounded-denial row)". Drop "ADR-0056 A2".

### CONDITIONS

- **NC-1 — the VB exit leans on the node0050 sentence that D5 records as
  the outlier.**
  - **Location:** A1.2 :512–513 and A1.3 :583–584.
  - **The conflict:** in node0050, "no matter what the Copper is doing"
    belongs to the "when the end of vertical blanking occurs" sentence.
    ADR-0027 D5 (:243–246), which A1 lists as unchanged, records that
    sentence as the outlier, and reconciles it through node005B as a
    software act.
  - **Repair:** source the reload to node002A and D5 ("unconditional"),
    with the three emulators as cross-checks. Say that node0050's "no
    matter what" sits in the sentence D5 records as the timing outlier.
- **NC-2 — the bands are attributed to the `$4C0` walk.**
  - **Location:** A1.1 :498–502 ("What CC-18 does with the `$4C0` pointer
    … the green HAM frame and the `$780`/`$380` bands") and A1.2 :526–527
    ("Both require the Copper to run past 503 illegal MOVEs from `$4C0`").
  - **The record says otherwise:** research record :285–286 and :149, and
    R0449 `gate0_hand_investigation.md:36` and `:50`. Only the green frame
    needs 503 illegal MOVEs from `$4C0`. The bands need 99 from `$276`,
    the pointer A1.1 calls "not needed".
  - **Repair:** "The green HAM frame requires running past 503 illegal
    MOVEs from `$4C0`. The bands, past 99 from `$276`, come from the
    `$276` pointer." Move the bands sentence out of the `$4C0` bullet.
- **NC-3 — the WinUAE 5.0.0 pin is a tag object, not a commit.**
  - **Location:** `:537` and research record `:484`, "tag commit
    `2b2973e1`".
  - **What the hash is:** `2b2973e1207f…` is the annotated tag object. The
    GitHub API reports `object.type: commit`, `sha 975a167c7636d563db1c8b3292f690b6f30e71d2`.
    Its raw URL returns 404, and the commits API returns 422. The file at
    `975a167c` has the same md5 as tag `5.0.0` and as the scratch copy.
  - **Why it is not BLOCKING:** the object exists and resolves
    unambiguously (`2b2973e1^{commit}`) to the tree that carries every
    quoted line.
  - **The consequence:** it fails A1.6(2)'s own term, "cited at pinned
    commits".
  - **Repair:** "tag `5.0.0` (commit `975a167c`)" at both places.
- **NC-4 (C-2 residual).**
  - **Location:** A1.4(a) :623–624, "no source supports continuing".
  - **The conflict:** it contradicts A1.2 :519–520, which names node0050 as
    "the one text that, read alone, leans towards continuing".
  - **Repair:** "no source, read in context, supports continuing
    (node0050's sequencing sentence, A1.2)".
- **NC-5 (C-5 residual).**
  - **The gap:** the Amends list leaves out ADR-0027's Consequences bullet
    "State-file rows, verbatim at ratification" (:362–375). It restates
    CC-18 as "write suppressed, Copper continues … node0057 enumerates the
    only stop mechanisms" (:366–369), and SRC-2 there too. Annotating
    only the state file would leave ADR-0027 contradicting itself.
  - **Repair:** add that bullet to the Amends list under "ADR-0027
    itself".
- **NC-6 — the R0377 quotation's scope.**
  - **Location:** A1.5 :658–662 and release document :97–99.
  - **The problem:** R0377 :34–38 records the instruction as "Francesco's
    standing instruction **for this campaign**", the Pi 4 performance
    campaign. A1 presents it without that scope.
  - **Repair:** add "(recorded there for the Pi 4 performance campaign;
    applied here by analogy)", or rest the composition on ADR-0056 A2.3
    alone ("the configuration that ships").

### MINOR

- **n-1** (:593–594): "determined startup address and state" is node002A's
  wording. node0056 says "a known start address and known state"; quote
  each node's own words.
- **n-2** (:671–672; release document :40–41): all four failing assertions
  are in group 3 (`test_copper.c:736`, `:772`, `:790` and `:826`, inside
  `test_group3_cdang` :723–855). Write "four group-3 assertions flip,
  including the MOVE to $040 without CDANG".
- **n-3** (release document :25): "twice" should be "three times; the
  `$4C0` case alone carries the argument".
- **n-4** (release document :50–53): the register pass lists a subset of
  A1's Amends list, and the scope omits the ADR-0052 and ADR-0056
  annotations. Write "the rows and ADR passages A1's Amends list names".
- **n-5** (research record :355–356 and :399): "or a Copper self-strobe" is
  still listed as an exit, and ":399"'s self-strobe case is moot while the
  Copper is halted. Add both to the Corrections section.
- **n-6** (release document :70–71): Gate 0 measured at `96cd5df3`
  (research record :19 and :331), not at `4cf368c3`. The machine sources
  are identical: the `src/` and `include/` diff is empty. Say so.
- **n-7** (release document :78–79): locate the figures (R0456
  `gate4_target_boot1.md:42`, 3.42×; R0454 `03-…boot3_ks_target.log:54`,
  3.43×; R0454 `04-…boot4_rpo_target.log:54`, 3.44×). Replace "within
  noise" with a numeric band.
- **n-8** (:697–698): "the first concrete instance of the admitted class on
  the record" is not accurate. `GATE0_RESEARCH_PROTOCOL.md` records
  Francesco's 2026-09-10 recollection (the upside-down disk label) as the
  first use. Write "for this question".
- **n-9** (:554–556): "That matches … node00AC's ECS CDANG-set clause"
  follows a sentence that states only the OCS rule. Write "and their ECS
  CDANG-set rule (every register writable) matches node00AC's ECS CDANG-set
  clause".
- **n-10** (:563–565): `evidence_fsuae_2026-09-11.md` records no FS-UAE
  version, so the run corroborates the gross outcome of a WinUAE-derived
  core, not the pinned revisions. Say so. Its :27, "A1.6(2)", is now
  A1.6(3).
- **n-11** (A1.6(2) :692–694): state what stands if the admission is
  declined. A1.3 would rest on the admitted class and the primary strobe
  reading, with the emulators recorded as consulted, not relied on.
- **n-12** (:480–481): ADR-0027 D4 argued CC-18 from node0057's "only". It
  recorded CC-18 as a convention with a hardware-evidence discharge, not as
  one over an admitted silence. Write "which ADR-0027 recorded as a
  convention with the trigger 'hardware evidence'".
- **n-13** (:451–455): the Unchanged list omits D6 (the COPER chain, INTREQ
  ≥ $80) and D7 (scope). Neither is affected; add both.

## 4. Consistency with ADR-0056 Amendment A2 (revision 2, PROPOSED)

- **Consistent:**
  - A1.5 :656–664 and release document :96–103 match A2.3 :1096–1113:
    the images carry A1 if it is ratified, and D8.3 and D8.4 are read as
    they print;
  - the G3-F1 tolerance rests on boot 3's [prime, 5 s] window, and "no
    longer a requirement of the configuration that ships";
  - "now under its own Gate 2 re-review" matches A2's status (:942–943).
- **One vocabulary conflict:** NB-1.
- **A dependency, disclosed and not a defect:** A1's answer to C-8 relies
  on A2.3, which is still PROPOSED. A1.5's own sentence "not read
  vacuously" holds whatever A2's outcome.

## Gate 2 verdict (recommendation for Francesco's approval)

**FAIL.**
- **Must change before re-attempt:**
  - NB-1 (one parenthetical);
  - NC-1 to NC-6 (text).
- **Minors:** n-1 to n-13 should be applied in the same pass.
- **Can stand unchanged:** A1.3's decision, its mechanism, the strobe and
  VB exits, the SKIP divergence, and the admission question put to
  Francesco. None of the findings touches the engineering.
- **Re-attempt:** a focused check of the lines named above is enough.
- **Gate 3:** no Opus escalation is needed (unchanged from attempt 1).

*Scratch evidence, never committed:*
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2a2r0458/`
*holds the re-fetched sources at the pinned revisions. Attempt 1's
binaries, re-run here, are in `scratchpad/g2r0458/`.*
