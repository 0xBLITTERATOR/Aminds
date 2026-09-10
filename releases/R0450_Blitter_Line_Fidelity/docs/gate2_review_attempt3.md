# R0450 Gate 2 — Architecture Review, attempt 3 (blind, closure-scoped): ADR-0036 Amendment A1, revision 3

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0450
session, 2026-09-10. **Blind:** no expected verdict was given.

**Model and effort (rule 14, §7.2).** This Gate ran on the subagent's
frontmatter default, **Opus** (`claude-opus-5`). The Machine Timing
design-phase override does not apply: that phase closed on 2026-08-24,
and this milestone has no pin (`HISTORICAL_BOOT_MILESTONE_STATE.md`,
"Model policy"). No Fable→Opus substitution happened. Effort: neither
settings file has an `effortLevel` key. The repository file holds only
`permissions`, and the user file holds a session `model` among other
keys. The effort is therefore not asserted. The escalation basis is Gate
0's dependency analysis. It is not re-litigated here.

**Scope.** This attempt checks closure only, as attempt 2 §5 allowed.
The design and its numbers were confirmed by execution at attempt 2 and
are not reviewed again. It was reviewed at worktree `8223232b` (main),
which contains revision 3 (`f417ad62`) and the follow-up evidence-log
commit (`8223232b`). Files read:

- `docs/adr/0036-blitter.md:1051-1422` (Amendment A1, revision 3);
- `releases/R0450_Blitter_Line_Fidelity/docs/research_gate0.md`;
- `R0450_Blitter_Line_Fidelity.md`;
- `docs/gate3_stale_comment_sweep.md`;
- attempt 2's review;
- the R0449 investigation's new notes;
- the milestone state file.

Every quotation was checked against the AHRM cache using the node HTML
(`LC_ALL=C /bin/grep -a`) and a flattened text per node. Register-summary
nodes interleave a `LINE DRAW` column label with their text, so they
were read with that label stripped. No Kickstart bytes or instruction
words are quoted here (milestone rule 1).

---

## 1. Verdict

**PASS WITH CONDITIONS.** This is a recommendation for Francesco's
decision; final approval and the evidence-class ruling are his (Manifest,
*Human and AI Collaboration*).

- **No blocking finding.** I checked every citation revision 3 touched
  against the cache, and each one is carried by the node it is
  attributed to. The three attempt-2 seams (B-1 a/b/c) are closed. The
  new text in A1.2, A1.4, A1.5 and F-BLK1/F-BLK2 introduces no seam.
- **Both sweeps reproduce exactly.**
  - The alias sweep returns the 13 nodes of the record's table.
  - The stale-comment sweep returns 50 hits. They are the record's 50
    locations, and each has a disposition.
- **No `op=` instruction word remains** in the tracked R0449 evidence.
- **Two conditions**, both text-only, must be applied before the
  amendment goes to Francesco:
  - **R-1:** A1.5's refusal paragraph misdescribes the ratified
    renderings' rationale. C-1's "real ground" was not given.
  - **R-2:** the single-correction runs are promised in A1.5 but missing
    from A1.6's obligations and the release's acceptance.
- Five minor consistency residues are listed under §4. None of them
  needs another Gate 2 attempt.

---

## 2. Attempt-2 findings, one by one

| # | status | evidence (revision 3, file:line) |
|---|---|---|
| **B-1 (a)** | **CLOSED** | `research_gate0.md:82-84`: "with a worked B result (BDATA/BSHIFT, "1<<4"), not a texture example". node011F carries "the resulting BDATA that is used is "1<<4", not "1<<2"". The record no longer contradicts itself: table row `:30` and F-BLK4 `:139-141` agree. The old phrase "B-texture" survives only in the ADR's erratum note (`0036:1250`), where it is quoted as the error. |
| **B-1 (b)** | **CLOSED** | `:70-72`: both node001A strings are now attributed to node001A ("and node001A again: "The A bit is automatically moved across the word by the hardware.""). The flattened search finds that sentence in node001A only. node001E's sentence (`:75-76`) stands alone. |
| **B-1 (c)** | **CLOSED** | `:92-99` quotes node0129's own wording: "BLTCMOD = width of the bitplane in bytes", "BLTDMOD = …", "BLTCPT = word containing the first pixel of the line", "BLTDPT = word containing the first pixel of the line". All four are verbatim in node0129. node001F's and node0020's quotations are verbatim once the column label is removed. The unsourced string "address of word containing first pixel" now appears nowhere in the repository's `.md` files outside the review records. |
| **C-1** | **PARTIALLY CLOSED → R-1** | `0036:1328-1341`. Three parts are closed: the renderings are symmetrical in being unsourced conventions (D4 step 1's words quoted verbatim, `0036:341`); the §4.3.1 last-sentence ground is gone; the consequence of refusal is stated. **The "actual asymmetry of rationale" was not given.** Something else was put in its place, and it is inaccurate. See R-1. |
| **C-2** | **CLOSED in the ADR text; one carry-through gap → R-2** | `0036:1297-1309`. The bound is now "a closed outline and contained fills". The rejected renderings are named. "No pixel position at all" is stated. The superlative is removed. Only original-hardware observation counts, and emulator captures are called circular. The commitment to commit the single-correction runs is at `:1304-1306`, but it is absent from A1.6 and from the release's acceptance (R-2). |
| **C-3** | **CLOSED** | `0036:1131-1158`. The row is drafted in full: sourced parts, conventional parts and trigger, split by channel (B live in both modes; A moot in AREA and decided by C-BL20 in LINE; the running-blit load decided jointly with C-BL6). It also answers the investigation's "trigger has fired" (`:1157-1158`). The row's citations are correct: node011F carries "About disabling", Figure 6-4 and "1<<4". |
| **C-4** | **CLOSED** | D pointer: `research_gate0.md:101-121` weighs node011B, node001F, node0129 and node0020 in four steps. It says why the winning evidence is more authoritative (B-ii, `:116-119`). Both general quotations are verbatim (node011B, node001F). Alias sweep: ERRATUM 2, `:45-66`, re-run in §3.1. node012C and node0128's sentence are cited in A1.4, `0036:1254-1261`, and both are verbatim. The gap is recorded as a completeness-family occurrence (A-i). |
| **C-5** | **CLOSED** | `gate3_stale_comment_sweep.md` records the command and 50 dispositioned hits (re-run in §3.2). The state ledger row is fixed (`HISTORICAL_BOOT_MILESTONE_STATE.md:283`, "narrowed by channel and consequence"). The R0449 investigation's notes are now visible blockquotes. They supersede "stand contradicted" and the 159/16 figures (`gate0_hand_investigation.md:1-20`). A1.6 points to the record as the complete list (`0036:1348-1351`). |
| **C-6** | **CLOSED** | `0036:1385-1387`: the stream holds only `pc`, registers and values, with no `op` field. |
| **M-1** | CLOSED in the ADR; a twin remains in the record (m-3) | `0036:1246-1249`. node012D links three listings: 02DE, 02DF and 02E0, which I checked against the node's anchors. Clearmem writes no DAT register (checked in node02DE). |
| **M-2** | CLOSED | `0036:1205-1208`. |
| **M-3** | CLOSED as asked; one precision residue (m-4) | `0036:1114-1124`. The four same-bit lines #5, #17, #21 and #33 match attempt 2's Δ = 0 set, and the rightward-rotation condition is on the manual-order sentence. |
| **M-4** | CLOSED | `0036:1397-1399`. |
| **M-5** | CLOSED | `0036:1406-1410`. |
| **M-6** | CLOSED | `0036:1186-1190`. |
| **M-7** | CLOSED | `0036:1363`: the pointers are written in the ratification commit. |
| **M-8** | CLOSED; one wording residue (m-1) | The release doc's ground-truth list (`:22-25`) now includes 001D, 001E, 001F, 011B, 0128 and 012C. The Gate 3 model cites rule 13 (`:19-21`). The "if Gate 2 attempt 2 says so" phrase is gone. |
| **M-9** | CLOSED | `0036:1321-1326`. The protocol's "outlives every milestone" is verbatim at `GATE0_RESEARCH_PROTOCOL.md:216` (the sentence continues "that does hardware research … including Historical Boot and Historical Validation"). The choice is left to Francesco. |
| **M-10** | CLOSED | `research_gate0.md:78`: "None of these nodes says WHEN". |
| **O-1** | **CLOSED** | See §3.3. The state row `:256` is corrected: 87 + 32 = 119 withheld words, and pushed history is flagged. |

---

## 3. Re-runs

### 3.1 The alias sweep (C-4)

I ran the record's command over `node*.html` and subtracted the 35 nodes
of the original sweep (which re-runs to 35):

```
LC_ALL=C /bin/grep -a -i -l -E 'line.draw|linemode|octant|BLTAPT|accumulator|BLTCMOD|BLTCPT|BLTDPT' node*.html
```

- The command returns 27 nodes. 13 are new: **0019, 0048, 0118, 012B,
  012C, 01AD, 01C5, 023F, 024B, 024F, 0250, 0272, 0274**. That is
  exactly the record's table (`research_gate0.md:52-62`), with no
  omission and no addition.
- I read each hit in context. Every disposition is right. The two quoted
  ones are verbatim: node0019, "should be set to all 1s for fill mode or
  for line-drawing mode"; node0118, "blitter line draw mode".
- As a check only, I ran a still wider case-insensitive probe (`draw(s|ing)?
  (a |the )?lines?|line mode|BLTAMOD|BLTBMOD|SIGNFLAG|ONEDOT|BLTAPTL`).
  Outside the union it adds only node0001 (the Preface) and node0069
  (interlace prose). Neither is on topic.

### 3.2 The stale-comment sweep (C-5)

I re-ran the command recorded in `gate3_stale_comment_sweep.md:5-9` from
the repository root.

- It produces **50 hits**.
- The sorted `file:line` list is **identical** to the record's 50 table
  rows (`diff` empty). Every hit has a disposition.
- I spot-read the dispositions (`am_chipset.c:2271`, `:5965/5973/5975`,
  `:6314`, `:6429`, `test_blitter.c:491-492`, `:2007`, and the
  BLTDMOD-decode hits). They are correct.

### 3.3 `op=` in the tracked R0449 evidence (O-1)

- `grep -rE "(^|[ (\[])op=[0-9A-Fa-f]{4}" releases/R0449_Kickstart_Cold_Start`
  returns **0 lines**.
- `baseline_register_timeline_filtered.log` carries 87 `op=[withheld]`
  and `draw_register_write_order_first_line_pair.log` carries 32, which
  is 119 in total.
- Over every tracked file in the repository, the same pattern hits only
  `releases/R0381_…/R0381_SR_Commit_Ordering_On_MOVE.md`, a CPU-milestone
  document that does not come from the ROM.
- A looser `op=` hex search over the R0449, R0450 and readiness trees
  finds only `diwstop=`/`ddfstop=` false positives.

### 3.4 Quote check: every citation revision 3 touched

| node | quotation | result |
|---|---|---|
| 001A | "The A bit is automatically moved across the word by the hardware." | verbatim (label stripped); node001A only |
| 001A | "START, Starting point of line (0 thru 15 hex)" | carried. The source row reads "START3-0 Starting point of line (0 thru 15 hex)", so the comma is the record's own. This text predates revision 3, and it does not misattribute. |
| 001D | "should be done last, after all pointers and control registers have been initialized" | verbatim |
| 001E | "BLTADAT is used as an index register and must be preloaded with 8000" | verbatim (label stripped) |
| 001F | "BLTCMOD and BLTDMOD must both be preloaded with the width (in bytes) of the image into which the line is being drawn"; "Each source or destination has its own modulo"; "(4Y-4X) and (4Y)" | verbatim |
| 0020 | "BLTAPTL is used as an accumulator register … BLTCPT and BLTDPT (both H and L) must be preloaded with the starting address of the line"; "(2Y-X)" | verbatim (label stripped) |
| 011B | "Each of these channels has separate address pointer, modulo and data registers" | verbatim |
| 011F | the warning; "1<<4"; the BSHIFT example; "The act of loading … shifts it." | verbatim; "About disabling" and Figure 6-4 are also in 011F |
| 0128 | "Many of the blitter registers serve other purposes in line-drawing mode"; "the A shift value" | verbatim. The second is capitalised in the source ("The A shift value should be set to …"). |
| 0129 | "BLTADAT = $8000"; "BLTCON0 bits 15-12 = x1 modulo 15"; the four C/D lines | verbatim |
| 012C | "shows the basic building blocks … It does not cover the line-drawing hardware." | verbatim. The node's own bullet places the shifter in Figure 6-13, which supports A1.4's description. |
| 012D | "Shifts are done on immediate data as soon as it is loaded."; three linked listings | verbatim; the node's anchors are 02DE, 02DF and 02E0 |
| 0019, 0118 | see §3.1 | verbatim |
| ADR-0036 D4 step 1 | "the warning's 'unpredictable results', rendered deterministically" | verbatim at `0036:341` |
| negative claim | "no node states that D steps by BLTDMOD in LINE mode" (`0036:1331-1332`) | holds. The BLTDMOD nodes are 001F, 0060, 0129, 01AC, 02DE, 02DF and 02E0, and node0128's "C and D modulo registers should be set …" is also a preload prescription. None states D's stepping. |

### 3.5 Seam check (text spliced into A1.2, A1.4, A1.5, F-BLK1, F-BLK2)

I read each spliced paragraph for quotations that would read as a
neighbouring node's. None does:

- The C-BL13 row: (node012D, node011F) → (node011F, Figure 6-4) →
  node011F's "1<<4".
- A1.4: node0128 → node012C.
- A1.5: D4's own words, and the protocol.
- F-BLK1: 001A ×2 → 0128 → 001E → 0129 → 012D → 011F → 012C.
- F-BLK2: 0129 → 001F → 0020, then 011B/001F/012C/0128 in the weighing.

---

## 4. Findings

### BLOCKING

None.

### CONDITIONS (text-only; apply before the amendment goes to Francesco)

**R-1. A1.5's refusal paragraph gives an inaccurate ground in place of
the one C-1 asked for (`0036:1333-1336`).** The paragraph says refusal
"keeps two conventions whose only rationale is that they were chosen
first, over two whose rationale is that the reference ROM completes its
boot display under them." There are two problems.

- **It misdescribes ratified ADR-0036, and the amendment contradicts
  it.**
  - D4 step 1 grounds the stale rotation on D3 step 0's sourced
    load-time shift (node012D, node011F). A1.4 in this same revision
    says so itself (`:1268-1269`, "the load-time shift still happens at
    the load (node012D, node011F's mechanism)").
  - D-by-DMOD applies the per-channel modulo. The Gate 0 record's own
    weighing treats node011B's and node001F's general sentences as its
    competing support (`research_gate0.md:102-114`).
  - Neither rendering's rationale is "chosen first". The honest
    description is attempt 2's: they apply AREA-mode or general corpus
    statements literally, over an undefined case.
- **It omits the reason refusal stops R0450.** Without the class, the
  amended renderings' only rationale is the one the paragraph states:
  the ROM completes its display on the model. That is §4.3's rejected
  question, "How do we make this application work?" (Manifest `:671`).
  With the class, the amendment answers §4.3's correct question instead.
  Stated as it is now, the amended rationale reads as a standing reason,
  so the text leans toward one answer while saying it recommends none.

**Remedy:** replace the "chosen first" sentence with the asymmetry as it
actually stands:

- the ratified renderings apply AREA/general corpus statements
  literally, and A1.4 and F-BLK2 argue the corpus itself declines that
  transfer (node012C, node0128);
- the amended renderings' reason, absent the class, is §4.3's rejected
  question;
- so refusal leaves the ratified conventions in force, and granting
  lets the amended ones answer §4.3's correct question.

The consequence sentence (`:1336-1340`) is right and stays. This is one
sentence of governance text, and the session can verify it without
another attempt.

**R-2. Carry C-2's single-correction runs into the obligations that
Gate 3/4 actually executes.**

- A1.5 (`0036:1304-1306`) says the START-only and D-only runs, each
  ending on the white screen, "are committed at Gate 3/4 as model + ROM
  evidence".
- Neither A1.6's Gate 3/4 list (`:1417-1422` names only the amended
  library's run) nor the release document's pre-declared acceptance
  (`R0450_Blitter_Line_Fidelity.md:49-60`) carries them.
- **Remedy:** add one bullet to A1.6's Gate 4 end-to-end item and one
  clause to acceptance 2. Name the two libraries, the frame count, and
  the observable: `dmacon` without BPLEN and the white palette. Say the
  logs are committed without `op` fields.

### MINOR (consistency residues; apply at convenience)

- **m-1.** `research_gate0.md:170-171` still reads "Gates 3–4 main
  session (…Gate 2 and Gate 3 on Opus…)". The release document
  (`:19-21`) has Gate 3 run by `gate-new-mechanism-implementation` and
  Gate 4 by the main session. Align the record with it.
- **m-2.** `R0450_Blitter_Line_Fidelity.md:7` still says "PROPOSED,
  revision 2", while the same paragraph reports revision 3.
- **m-3.** M-1's twin in the Gate 0 record: `research_gate0.md:143`
  gives "its linked listings (simpleline, rotatebits)" for node012D,
  which links three. This is not a misattribution, because both links
  are real. Mirror A1.4's wording.
- **m-4.** M-3 residue.
  - The class definition "Which programs CAN change" (`0036:1114-1116`)
    is keyed only on "after its final BLTCON0 write". The manual-order
    sentence (`:1120-1122`) now also requires the load to rotate
    rightward.
  - So a program that writes BLTCON0, then BLTADAT while LINE = 0 and
    DESC = 1 are left over, then BLTCON1 with LINE falls outside the
    stated class yet changes.
  - Add "or whose BLTCON1 LINE/DESC state changes after its load" to
    the class. It bears on no decision.
- **m-5.** The state file lags the amendment.
  - `:88`: the ADR-0036 A1 part still ends "Both ADRs' Gate 2 attempt 2
    running". The sweep record's disposition "updated in this revision"
    is true only of the ADR-0055 part.
  - `:255`: the evidence-class row still summarises the ruling as
    "gross outcome only". A1.5's exact bound replaced that wording
    ("a closed outline and contained fills; no pixel position").
  - This is the register row Francesco is pointed to, so align it with
    A1.5.

---

## 5. Gate 2 recommendation

**PASS WITH CONDITIONS**, for Francesco's decision.

- **Closed and verified:**
  - B-1 (a), (b) and (c);
  - C-3 to C-6;
  - C-2 in the ADR text;
  - M-1 to M-10 (M-1/M-3/M-8 with minor residues);
  - O-1.

  Every touched citation is carried by its node. Both sweeps reproduce
  their records exactly. No instruction word remains in tracked
  evidence.
- **Conditions, before the text is put to Francesco:**
  - R-1: A1.5's refusal ground, one sentence;
  - R-2: the single-correction runs added to A1.6 and to acceptance 2.

  Both are text-only. The session can check them against this review;
  no fourth attempt is needed unless the edit introduces new citations.
- **Minor:** m-1 to m-5.
- **Unchanged from attempt 2:** the in-place amendment shape (no new
  ADR); §14.2–14.4, §15.6, §16.2 and §16.3 untouched; §7.3 favourable;
  Gate 3 on Opus under rule 13, decided once.
- **Francesco's own decisions, separate from this verdict:**
  - the evidence class (A1.5), which with R-1 applied reaches him with
    an accurate account of both answers;
  - its durable home (M-9);
  - the ROM words already in pushed history (state row `:256`).
