# R0450 Gate 2 — Architecture Review, attempt 2 (blind): ADR-0036 Amendment A1, revision 2

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0450
session, 2026-09-10. **Blind:** no expected verdict was given.

**Model and effort (rule 14, §7.2).** This Gate ran on the subagent's
frontmatter default, **Opus** (`claude-opus-5`). The Machine Timing
design-phase override does not apply: that phase closed on 2026-08-24,
and this milestone has no pin (`HISTORICAL_BOOT_MILESTONE_STATE.md`,
"Model policy"). No Fable→Opus substitution was needed. Effort: neither
settings file has an `effortLevel` key (the repository file holds only
`permissions`; the user file holds a session `model`, among other
keys), so the effort is not asserted. The escalation basis is Gate 0's
dependency analysis. It is not re-litigated here.

**Scope and state reviewed.** The amendment was reviewed at commit
`387bf571`: `docs/adr/0036-blitter.md:1051-1349` (A1.1–A1.6), read
against the rest of ADR-0036 as ratified context, together with
`R0450_Blitter_Line_Fidelity.md` and `docs/research_gate0.md`. The
worktree advanced to `0cce6dd1` during the review. None of those three
files changed; only the state file and R0449 artefacts did. Everything
below was checked by me directly:

- **AHRM nodes**, read with `LC_ALL=C` text extraction: 001A, 001D,
  001E, 001F, 0020, 011B, 011F, 0119, 0122, 0128, 0129, 012A, 012C,
  012D, 02DE, 02DF, 02E0, plus spot checks of the other dispositions.
  Quotations were verified by flattened search (A-iv-ter).
- **The sweep**, re-run with the record's own pattern and then widened.
- **The committed evidence logs.** Every number the amendment states was
  recomputed from `baseline_blit_programs_and_pixel_diffs.log` by an
  independent script, not from the model's code.
- **Scratch builds outside the repository** (`scratchpad/r0450g2/`,
  untracked):
  - `test_blitter` against the original and the patched library;
  - a harness that runs all 28 line programs in the ROM's order against
    the j_k oracle;
  - the readiness instrument (`ks_gated.c`) on four library variants.

  The Kickstart image was read from its own path. Nothing was copied,
  and no ROM bytes are quoted here: offsets and mnemonics only
  (milestone rule 1).

---

## 1. Verdict

**FAIL, bounded remediation.** This is a recommendation for Francesco's
decision; final approval is his (Manifest, *Human and AI
Collaboration*).

**The engineering is right, and I checked it by execution.** Both
defects are real, both corrections are the smallest correct ones, and
AREA mode is untouched.

- D11's listing oracles give identical output under the patch.
- The patched model draws all 28 ROM programs exactly as the oracle
  predicts: 0 mismatches over 340 distinct pixels, with plane 2
  pre-set, in the ROM's order, continuation included. The ratified
  model gives 287/276 mismatches.
- On the host, only the two corrections *together* let the ROM enable
  the display (DMACON `$03D0`, palette written). Each correction alone
  leaves the white screen at frame 520.

Every number the amendment states reproduces: 28 programs, 351 pixels,
the seven odd-dx lines, and one tie-placed pixel each in #27 and #33.

**What blocks is the record, not the design.** The Gate 0 record's
F-BLK1/F-BLK2 paragraphs carry three citation defects:

- One is attempt 1's B-1 residue: node011F's example described as a
  "texture" example.
- Two are seams where revision 2 inserted new quotations: a node001A
  sentence now reads as node001E's, and a quotation that no node carries
  verbatim now reads as node001F's.

Under Francesco's standing ruling (2026-09-06), these are blocking
whatever their weight. The fix is three phrase edits.

Six conditions bear on substance:

- A1.5's fallback and its reliability bound need to be stated precisely
  (C-1, C-2). This is the text Francesco is asked to rule on.
- C-BL13's narrowed row needs its trigger drafted (C-3).
- The Family-B record for LINE mode is incomplete: the D-pointer
  departure is not reconciled, and two corpus sentences that support the
  amendment are unreached (C-4).
- The Gate 3 stale-comment list was not produced by a sweep (C-5).
- The Gate 3 write stream must not carry ROM instruction words (C-6).

None of these changes either datapath decision. A third attempt can be a
narrow check of the listed edits.

---

## 2. Attempt-1 findings, one by one

| # | status | evidence |
|---|---|---|
| **B-1** | **PARTIALLY CLOSED.** The ADR is corrected, and so is F-BLK4. **F-BLK1 still carries the residue** (see B-1 below). | `0036-blitter.md:1213-1219` now says node012D carries "no worked example". I checked node012D myself: the key point stands alone, and the three links at its foot are Clearmem, Simpleline and Rotatebits. F-BLK4 (`research_gate0.md:87-100`) is corrected. **But `research_gate0.md:58` still reads "node011F (warning) … — with a B-texture example"**, which is the misdescription attempt 1 named ("It is also not a texture"). The same record's F-BLK4 now says the opposite. |
| **B-2** | **CLOSED.** | I re-ran the record's pattern with `LC_ALL=C /bin/grep -a -l` and got **35 nodes, the same set the table lists** (`research_gate0.md:14-43`), each with a disposition. 001D, 001E and 001F are read, and their quotations are verbatim (checked against the nodes). The erratum is recorded as the completeness family's next A3 occurrence. A *separate* alias gap exists and is C-4, not B-2. |
| **C-1** | **CLOSED** (annotations deferred to Gate 3, as attempt 1 allowed) | A1.4 states what node011F carries (warning, B result, mechanism sentence) and node0128's "The A shift value". It states the D3-step-0 extension and "no sentence is contradicted". The D4 step 1 quotation ("the warning's 'unpredictable results', rendered deterministically") is verbatim from `:339-341`. |
| **C-2** | **CLOSED in substance**; the row text is incomplete (C-3) | A1.2 `:1124-1133`. Coherence is assessed in §3.4. |
| **C-3** | **CLOSED as to form**; adequacy is assessed in C-1 and C-2 | The class is named, the reliability is evaluated, the ruling is requested, and "the same standing every C-BL row has" is withdrawn (`:1239-1281`). |
| **C-4** | **CLOSED** (M-2 is a residue) | A1.3, six alternatives. Each has a reason, and all but one name a distinguishing program. |
| **C-5** | **CLOSED** (the precision point is M-3) | A1.1 point 1 covers the ADAT load once per pair and the continuation. The equivalence claim is restated at `:1111-1120`. C-BL20's trigger names the continuation. |
| **C-6** | **CLOSED** | The C-BL4 text cites node0020 "(2Y-X)" and node001F "(4Y-4X) and (4Y)", both verbatim. The 1× triple, the odd accumulator and the #27/#33 ties are **all reproduced** (§3.1). |
| **C-7** | **CLOSED** (C-6, M-4 and M-5 are refinements) | 28 programs, the write stream, the oracle, the discriminating plane-2 setup and the probes. **Verified feasible by execution** (§3.2). |
| **C-8** | **PARTIALLY CLOSED** | The list at `:1288-1305` reproduces attempt 1's list, plus C-BL5's row. It was not produced by a sweep, and a sweep finds more sites (C-5). |
| **C-9** | **CLOSED** | `blt_rot16` is named as the one spelling. The white-box assertion is specified. |
| M-1 | CLOSED | 351, recomputed independently. |
| M-2 | CLOSED | The release document now says LF `$EA`/`$2A`, SING = 0, texture `$FFFF`. Verified: LF ∈ {$EA, $2A}, BDAT = $FFFF and SING = 0 in all 28. |
| M-3, M-4, M-5, M-6 | CLOSED | `:1066-1067`, `:1161`/`:1166`, `:1165`, `:1166-1168`. |
| M-7 | Not applied, **moot** | The investigation still cites `:6432-6435`. That range still lands inside the vertical step's pointer updates (`:6428-6437`). |
| M-8 | Applied to the docs; the evidence logs were not swept | See Observation O-1 and C-6. |

---

## 3. What revision 2 added, reviewed

### 3.1 The numbers, recomputed independently

I parsed the 42 programs in `baseline_blit_programs_and_pixel_diffs.log`
and kept the 28 with BLTCON1 bit 0 set. For each one I derived:

- dx = (BMOD − AMOD)/2 and dy = BMOD/2;
- the octant from SUD/SUL/AUL;
- (x1, y1) from BLTCPT relative to `$5AC2`/`$7A02`, at 40 bytes per row,
  plus START;
- the pixels under the amended D4, and under j_k = ⌊(2k·dy + dx)/(2dx)⌋.

The results:

- **28 LINE programs**: pairs #5/6, #9/10 and #13/14 … #35/36, with the
  plane-2 geometry identical to plane 1's in every pair.
- **Σ(dx + 1) = 351** over the 14 LF `$EA` programs.
- **Odd dx: #13, 17, 21, 25, 29, 31, 35 (7).** In each of them the
  logged APTL = 2dy − dx − 1. For example #17 logs −10 against 2dy − dx
  = −9, and #13 logs 10 against 11. This is exactly bit 0 cleared by
  D1's mask.
- **The simulation equals the oracle on all 14.** Zero-accumulator
  decisions:
  - **#27** at k = 0, which places pixel 1 at **(122, 95)**; the other
    tie rule gives (123, 95). A second zero at k = 2 falls after the
    last pixel and places nothing.
  - **#33** at k = 4, which places pixel 5 at **(110, 109)**; the other
    rule gives (110, 108).
  - The other twelve lines are tie-free.
- **Cross-check against the patched run's diffs**
  (`patched_replay_blits_head.log`): every "+" pixel lies inside the
  oracle set. The only oracle pixel a line does not change is its shared
  start point, which the previous line or area blit had already set.

Every number and pixel the amendment states is confirmed.

### 3.2 A1.6's test, checked by execution (scratch only)

- **D11 oracles.** I built `test_blitter` against the original and the
  patched library. The patch sets `blt_a_hold := blt_rot16(chipset,
  blt_adat, START)` in `blt_start` under `BLT_LINE`, and sets `dm = cm`
  in the vertical step. Both builds print "ALL BLITTER CHECKS PASSED",
  and `diff` shows **identical** output. This confirms attempt 1.
- **The 28 programs as A1.6 specifies them.** The harness writes each
  pair in the ROM's order:
  - BMOD, AMOD, AFWM, ALWM, ADAT = `$8000`, CMOD;
  - then per plane: CON0, CON1, APTL **as written** (odd for odd dx),
    CPT, DPT, BDAT and BLTSIZE = (dx+1)<<6 | 2;
  - **no ADAT write before the plane-2 blit.**

  It then compares the whole planes against the oracle.

  | library | plane 1 mismatches | plane 2, pre-set on line pixels | plane 2, pre-set all ones |
  |---|---|---|---|
  | ratified | 287 | 276 | 306 |
  | START fix only | 278 | — | 278 |
  | D fix only | 363 | — | 402 |
  | **amended (both)** | **0** | **0** | **0** |

  The oracle, the plane-2 discrimination and the continuation all work
  as specified. The odd-APTL path is exercised and is decision-neutral.
- **End to end.** I ran the readiness instrument (`ks_gated.c`, with
  ADR-0055 rev 2's gated lines emulated) for 520 frames on each library.
  - Amended: `dmacon=03D0`, `color1=000`, so BPLEN is on and the palette
    is written.
  - Ratified, START-only and D-only: all stay at `dmacon=02D0` with the
    white palette.

  **Each ratified rendering alone keeps the ROM from finishing its
  drawing.** A1.5 argues this ("each would leave the outline open"); it
  is now measured on model + ROM. This is evidence about the model and
  the ROM, not about hardware.

### 3.3 A1.5 — the evidence class and the ruling requested

- **Is the reliability evaluation adequate?** Mostly. The input is
  exact and verifiable, and the two decodes are independent (attempt 1
  decoded offsets `$56E8`–`$577A` itself). The failure modes are named,
  and the class is bounded to secondary use with triggers, in the Emu68
  precedent's shape. Three things are imprecise (C-2):
  1. **The bound overclaims.** A1.5 says the observation shows "the
     lines are drawn to their programmed length **from their programmed
     start**" (`:1261-1263`). The observation is a closed outline with
     contained fills, and a closed outline tolerates some start
     displacements: under the ratified rule, #23's Δ is −1 and #29's is
     +1. What the observation rejects is a rendering that *opens* the
     outline. Both ratified renderings do: the stale START translates ten
     of the fourteen visible lines (Δ = stale ASH − START; #5, #17, #21
     and #33 have Δ = 0), among them #9 by −7, #15 by −11, #19 by +9,
     #27 by −7, #31 by +7 and #35 by −6 pixels, and D-by-DMOD collapses every vertical step. The
     observation establishes **no** pixel position. Pixel placement
     rests on the corpus's Bresenham setup plus the chosen timing
     convention, not only for the two tie pixels as `:1265-1267`
     implies.
  2. **"The most photographed screen of the machine"** is an unsourced
     superlative (§6.4). It also blurs the class: most published images
     of that screen are emulator captures, which embody non-admitted
     emulator conventions on exactly this question, so they are
     circular. The class as named ("on the original machine it shipped
     with") is right. The supporting sentence must say that only
     original-hardware observation counts.
  3. The "each would leave the outline open" argument should rest on
     committed evidence (the single-correction runs), not on prose.
- **Is "gross outcome only" honest?** In intent, yes. In wording, not
  quite (point 1).
- **Is the fallback if refused correct?** It is defensible, but its
  stated ground proves too much, and its consequence is not explained
  (C-1). A1.5 says that if refused, C-BL20/21 "fall back to HYPOTHESIS
  and cannot become architectural dependencies (§4.3.1's last
  sentence) — the amendment is then not ratifiable".
  - Every C-BL row is an explicitly marked convention with a hardware
    trigger. That is how this project marks hypotheses, and all of them
    are ratified model behaviour.
  - Ratified D4 renders these same two programs by conventions that are
    *equally* unsourced. D4 step 1 calls its own choice "the warning's
    'unpredictable results', rendered deterministically". D-by-DMOD in
    LINE mode is nowhere stated either: the corpus prescribes preloading
    BLTDMOD and is silent on its use.
  - So §4.3.1's last sentence alone would bar the ratified renderings
    as much as the amended ones.
  - **The real ground** for "R0450 stops" is an asymmetry of rationale.
    Without the class, the amended renderings' only reason is that the
    reference ROM works on the model, which is §4.3's rejected question
    ("How do we make this application work?"). The ratified renderings
    at least apply AREA-mode corpus statements literally (node012D's
    load-time shift; node011B/node001F's per-channel modulo).
  - The consequence of refusal should be written down: the model keeps
    renderings under which the reference ROM cannot finish its boot
    display (measured, §3.2), and the milestone's first objective waits
    for hardware evidence.

  This is the explanation Francesco needs in order to rule (the
  standing "explain ratifications" rule).

### 3.4 C-BL13 narrowed "by channel and consequence": is it coherent with D3 step 0, C-BL5 and C-BL6 as ratified?

**Yes. It is more coherent than revision 1.** After the amendment, LINE
mode follows exactly the per-channel split D3 step 0 established for
AREA mode on the manual's two worked examples:

- **A** is re-derived at use: per word in AREA mode (Figure 6-4's
  alternative), and at BLTSIZE in LINE mode (C-BL20).
- **B** is presented as loaded (node011F's "1<<4").

C-BL5's "load-rotated B value" stays anchored. I checked the claim that
A's load-time hold is afterwards "observable in neither mode except
through C-BL6's running-blit load" (`:1298-1300`) against the code:
`blt_a_hold`'s readers are `blt_line_pixel` and the AREA word after its
own step 2. It is correct.

Two gaps remain (C-3):

1. **The narrowed row's trigger is not drafted.** Ratified C-BL13's
   trigger includes "an immediate A or B whose count changes between the
   load and BLTSIZE" and "a load between words of a running blit"
   (`:783`).
   - For LINE-mode A, the first clause is now C-BL20's decided case.
     R0449's investigation even says C-BL13's trigger "has fired".
   - For AREA-mode A, the clause was already moot, because A is
     re-derived per word.
   - For B, in both modes, it stays live.

   The row's text (convention *and* trigger) is normative. Francesco
   ratifies it, so it belongs in A1.2, not in a Gate 3 annotation.
2. **The running-blit load is joint, not C-BL6's alone.** C-BL6
   decides *when* the write takes effect (it lands immediately). C-BL13
   still decides *what* lands (rotation at the load, by the count then in
   force). `:1131-1133` hands the case to C-BL6 alone.

### 3.5 The Gate 3 obligations listed instead of annotated now

- **Acceptable.** Attempt 1 wrote "or be listed as Gate 3 obligations
  with the exact passages named".
- **Named exactly enough?** Yes. Each passage is identified by section
  and row or quoted phrase (D1 `blt_a_hold` row, D1 `blt_pt[0]` C7 note,
  D2 $058, D2 $070–$074, D3 step 0's "observable only in LINE mode", D4
  preamble "twice the scale", D4 steps 1 and 6, D10 C-BL4/5/13,
  Alternatives "one uniform rule", Consequences' Kickstart sentence).
  All of them are findable at `:120, :123, :152, :154, :219-221, :309,
  :321-341, :378-380, :774-783, :936-949, :1026-1029`.
- **Two caveats:**
  - The D10 row texts are decisions, not annotations (C-3).
  - The one-line dated pointers are better written in the ratification
    commit, as ADR-0054 A1's six passages were written before its
    ratification (commit `fe7b12d0`). Otherwise a Gate 3 implementer
    reading D4 step 1 first meets the superseded rule. D11's own *C5*
    reasoning applies (M-7).

### 3.6 Boundaries, §7.3, and whether a new ADR is needed (restated briefly; unchanged from attempt 1)

**Genuinely new.** Three things:

- the evidence class;
- a third writing site of `blt_a_hold` with BLTSIZE timing;
- BLTDMOD unconsumed in LINE mode.

There is no new state, no `sizeof` change and no new coupling.

**Boundaries.** §14.2–14.4 and §16.2 are untouched. §15.6 holds:
`blt_a_hold` stays the blitter's own, inside `am_chipset.c`. §16.3: the
`blt_adat`/C-BL17 interplay is pre-existing but should be recorded
(M-6).

**§7.3.** Historical Fidelity is decisively improved, and Architectural
Correctness is improved by the per-channel uniformity. The cost is small
on maintainability (one writer site, which is why C-5 matters) and
negligible on performance. There is no conflict.

**New ADR?** **No.** An in-place amendment of ADR-0036 is the right
shape, because it re-decides two steps of D4 and D10 rows that ADR-0036
owns. The evidence-class ruling is a governance record, not an ADR (see
M-9 for its durable home).

**Gate 3 model.** Rule 13 already put Gates 2–3 on Opus through Gate 0's
finding. It is decided once, not re-decided here, so
`research_gate0.md:120`'s "Gate 3 on Opus if Gate 2 attempt 2 says so"
should simply cite rule 13 (M-8). Nothing in this review is a question
of machine behaviour that needs Fable: the open matter is governance
(A1.5), and it is Francesco's.

---

## 4. Findings

### BLOCKING

**B-1. Three citation defects in the Gate 0 record, F-BLK1 and F-BLK2
(`research_gate0.md:47-67`). The first is attempt 1's B-1 residue. The
other two are seams created where revision 2 inserted new quotations
into existing sentences.**

- **(a) `:58`**: "node011F (warning): … — with a B-texture example."
  node011F's example is a BDATA/BSHIFT result ("the resulting BDATA that
  is used is "1<<4""). It says nothing about the LINE texture. Attempt 1
  named exactly this ("It is also not a texture"). F-BLK4 in the same
  record now says "it is a BDATA result, not a texture", so the record
  contradicts itself.
- **(b) `:49-51`**: "node001E: "BLTADAT is used as an index register and
  must be preloaded with 8000"; "The A bit is automatically moved across
  the word by the hardware."" Placed there, the second quotation reads as
  node001E's. A flattened search puts that sentence in **node001A
  only**, as the record's own table row at `:16` correctly says.
- **(c) `:65-67`**: "node001F: "BLTCMOD and BLTDMOD must both be
  preloaded …"; "BLTCPT = BLTDPT = address of word containing first
  pixel"." The second string is in quotation marks, yet **no node carries
  it verbatim**. A flattened search for "address of word" and for "word
  containing first pixel" returns 0 nodes. Placed there, it reads as
  node001F's, and node001F says nothing about BLTCPT or BLTDPT. In
  revision 1 it read as node0129's. node0129 carries the substance in
  other words ("BLTCPT = word containing the first pixel of the line";
  "BLTDPT = word containing the first pixel of the line"), and node0020
  says "BLTCPT and BLTDPT (both H and L) must be preloaded with the
  starting address of the line".

**Why blocking:** Francesco's ruling of 2026-09-06 makes any citation
that makes a document carry what it does not blocking, regardless of
consequence and not downgradable by precedent. None of the three bears
on a decision. The ADR's own citations are clean.

**Remedy:**

- (a) Replace "B-texture example" with "a worked B result (BDATA/BSHIFT,
  "1<<4")".
- (b) Move node001A's sentence back beside node001A's START quotation.
- (c) Quote node0129's actual wording, or drop the quotation marks and
  attribute the paraphrase to node0129/node0020.
- Also re-read every other paragraph revision 2 spliced for the same
  kind of seam. `:53`'s "Neither node says WHEN" now follows four named
  nodes; see M-10.

### CONDITIONS (apply in the same revision)

**C-1. A1.5's fallback: give the real ground and the consequence
(`:1279-1281`).**

- Say that the ratified renderings of these two programs are themselves
  unsourced conventions over the same undefined case (D4 step 1's own
  words; D-by-DMOD in LINE mode stated nowhere). Refusing the class
  therefore does not return the model to sourced ground.
- Replace "§4.3.1's last sentence" as the ground (it would bar every
  C-BL convention) with the actual asymmetry of rationale (§3.3).
- State the consequence of refusal: renderings under which the reference
  ROM cannot complete its boot display stay in force (measured, §3.2),
  and the milestone's first objective waits for hardware evidence.
- The choice stays Francesco's. This condition is about the explanation
  he receives, not about which way he rules.

**C-2. A1.5's reliability bound: make it exact (`:1258-1271`).**

- Replace "the lines are drawn to their programmed length from their
  programmed start and the fills are contained" with what is observed:
  a **closed outline and contained fills**.
- State what that rejects: renderings that open the outline, which
  both ratified ones do (the six translations and the vertical collapse
  of §3.3).
- Say that it establishes **no** pixel position at all, not just the
  two tie pixels.
- Remove or source "the most photographed screen of the machine", and
  state that only original-hardware observation counts (emulator
  captures are non-admitted and circular).
- Commit the single-correction runs (START-only and D-only, each ending
  on the white screen) at Gate 3/4 as model + ROM evidence, so "each
  would leave the outline open" is shown rather than argued (§7.2). I
  measured them here in scratch; the release must reproduce and commit
  them.

**C-3. Draft C-BL13's narrowed register row in full in A1.2, trigger
included (`:1124-1133`).**

- The trigger clause "an immediate A or B whose count changes between
  the load and BLTSIZE" becomes: LINE-mode A → decided by C-BL20; AREA
  A → moot (re-derived per word); B → live in both modes.
- The clause "a load between words of a running blit" is joint. C-BL13
  decides the value that lands (rotation at the load, count then in
  force); C-BL6 decides when it takes effect.
- Say whether the investigation's "C-BL13's trigger has fired" is
  answered by C-BL20, and on what standing (A1.5).

**C-4. Complete the Family-B record for LINE mode (A1.4 and the Gate 0
record).**

- **The D pointer's departure is not reconciled.** A1.4 reconciles only
  immediate data. The corpus's general statements are node011B ("Each of
  these channels has separate address pointer, modulo and data
  registers") and node001F ("Each source or destination has its own
  modulo"), and node0129/node001F prescribe preloading BLTDMOD. C-BL21
  makes BLTDMOD unconsumed in LINE mode.
  - A prescription to preload a register is not a statement that the
    hardware consumes it.
  - Under the prescribed setup, D-by-CMOD and D-by-DMOD coincide.
  - E rejects D-by-DMOD.

  Say so, node by node, as A1.4 does for A (B-ii: name why the winning
  evidence is more authoritative on this point).
- **Two supporting corpus sentences are unreached.** The record's sweep
  is case-sensitive (`LINE|line mode|…`), so it misses the aliases
  "line-drawing" and "Line Drawing" (A-i: "its name (and its documented
  aliases)"). A case-insensitive sweep that adds `line.draw`,
  `linemode`, `octant`, `BLTAPT`, `accumulator`, `BLTCMOD`, `BLTCPT` and
  `BLTDPT` adds on-topic nodes, including:
  - **node012C**: Figure 6-13 "does not cover the line-drawing
    hardware". The block diagram in which the immediate-data shifting
    lives is, by the corpus's own statement, not the line hardware.
  - **node0128's "Many of the blitter registers serve other purposes in
    line-drawing mode"** (node0128 is USED, but not for this sentence).
  - node0019 ("should be set to all 1s … for line-drawing mode"; bears
    on no decision).

  Both of the first two support the amendment's refusal to carry
  AREA-datapath statements into LINE mode, for the start bit and the D
  modulo alike. Disposition the new hits, and cite 012C and 0128's
  sentence in A1.4. Record the alias gap as the completeness family's
  next occurrence. It is a condition, not blocking, because the missed
  sentences support a decision already made and no citation is wrong.

**C-5. Produce the Gate 3 stale-comment list by a sweep, and add what
it finds (`:1288-1305`).** The list is attempt 1's list plus C-BL5's
row; the blast-radius rule requires a sweep with every hit
dispositioned. My sweep (`stale|load-time|what D4 needs|pixel's own
bit|BLTDMOD|blt_mod\[3\]|twice the scale|C-BL13|C-BL4` over `src`,
`include`, `tests` and the state files) adds:

- `src/machine/am_chipset.c` ~`:2264-2272`: the BLTxPT write-path
  comment. It is the code twin of D1's C7 note ("the mask does not
  corrupt it for the documented setup … A program loading an odd BLTAPTL
  loses bit 0"). Kickstart is now that program, and the decision-neutral
  statement belongs there too.
- `am_chipset.c` ~`:5964-5977`: `blt_rot16`'s header, "THE LOAD-TIME
  ROTATION (ADR-0036 D3 step 0, convention C-BL13) … which is exactly
  what D4 needs - ror16($8000, START)". The function gains a second
  caller at BLTSIZE (C-BL20), so its title and the "what D4 needs"
  sentence become stale. This is the register's own lesson: function
  headers are the sites release-number sweeps miss.
- `tests/machine/test_blitter.c` ~`:489-492`: the message "which is
  exactly what D4 needs: ror16($8000, START) is the pixel's own bit". The
  check stays true, but its rationale now points D4 at the load.
- `HISTORICAL_BOOT_MILESTONE_STATE.md` (R0450 ledger row, `:283` at
  HEAD): "C-BL13 narrowed to AREA", which is revision 1's wording. Fix it
  now; it is the state file, not a Gate 3 item.
- `R0449…/docs/gate0_hand_investigation.md:31`: "node011F … and node012D
  … stand contradicted for LINE-mode ADAT". A1.4 supersedes this ("no
  sentence is contradicted"), and nothing annotates it. The corrections
  at `:1-2` are **HTML comments, invisible when rendered**, while the
  body still reads "159 of ≈430" and "the 16 exact programs". Make the
  pointers visible.

Record the sweep command and its dispositions in the release folder.

**C-6. The Gate 3 write stream must carry no ROM instruction words
(`:1311-1316`).** A1.6 has Gate 3 produce the stream with "the
investigation's instrument extended to log writes". That instrument's
write log records an `op=` field holding the ROM's instruction word
(`draw_register_write_order_first_line_pair.log`, 32 such fields).
Specify that the committed stream holds offsets (`pc`), registers and
the values written, and no `op` field. That is milestone rule 1 under
the conservative reading that commit `387bf571` itself adopted.

### MINOR

- **M-1.** `:1215-1217`: node012D links **three** listings. Clearmem
  loads no immediate data. Say so, so the parenthesis is not read as the
  full list.
- **M-2.** A1.3's first alternative (`:1174-1177`) names no
  distinguishing program, although the section's preamble promises one.
  There is one: a mid-blit BLTCON0 or BLTADAT write, which is C-BL6's
  territory.
- **M-3.** `:1111-1117`, "Which programs change". The class given is the
  programs that *can* change. They change iff the value differs:
  - Four of Kickstart's visible lines are in the class and get the same
    bit under both rules, because their stale ASH equals START: #5, #17,
    #21 and #33.
  - The manual-order claim also needs rightward rotation at the load
    (BLTCON1's LINE or DESC = 0 set before BLTADAT), which both listings
    have.
- **M-4.** Pre-set plane 2 **entirely** (or assert the whole plane)
  rather than on the line's pixels only. That way an extra clear on a
  zero pixel is also visible: 306 against 276 mismatches under the
  ratified rule (§3.2).
- **M-5.** Say when the white-box assertion reads `blt_a_hold`: after
  the BLTSIZE write and before the first step. An AREA blit's first word
  overwrites it (D3 step 2).
- **M-6.** C-BL20's row should record the C-BL17 interplay. `blt_adat`
  is also the register an A fetch overwrites, so a LINE blit issued after
  a USEA AREA blit with no fresh ADAT load starts from the fetched word.
  Attempt 1 §3 noted this; it is still not recorded.
- **M-7.** Write the ADR-0036 dated pointers in the ratification commit,
  not at Gate 3 (§3.5).
- **M-8.** The release document:
  - The "Ground truth" list (`:16-18`) lacks node001F, node0128, node001E
    and node001D. C-BL4's rewrite rests on node001F.
  - "Gates 3–4 main session" should cite rule 13 (Opus through Gate 0's
    finding).
  - `research_gate0.md:120`'s "if Gate 2 attempt 2 says so" re-decides a
    rule-10 decision.
- **M-9.** The durable home of the evidence-class ruling. The milestone
  state file becomes closed history. `GATE0_RESEARCH_PROTOCOL.md` says
  of itself that it "outlives every milestone … including Historical
  Boot and Historical Validation", and Historical Validation will meet
  the same question. Suggest the protocol (Family B) as the home, with
  the state file pointing to it. The choice is Francesco's.
- **M-10.** `research_gate0.md:53`: "Neither node says WHEN" now follows
  four named nodes. Write "None of these nodes".

### Observation (outside the amendment, for the session and Francesco)

**O-1.** The new state-file row "ROM bytes in git history" (`:256` at
HEAD) says "the working tree now carries mnemonics/offsets only". Two
tracked R0449 evidence logs still carry ROM instruction words as `op=`
fields:

- `tests/host/gate0_hand/baseline_register_timeline_filtered.log` (87);
- `draw_register_write_order_first_line_pair.log` (32).

Other `op=` hits are false positives (`ddfstop=`, `diwstop=`). Milestone
rule 1 allows logs produced by running the ROM but not its bytes. M-8's
remediation swept documents, not evidence. Correct the row. Whether
logged instruction words count as "bytes" belongs to the ruling that row
already asks Francesco for.

---

## 5. Gate 2 recommendation

**FAIL, bounded remediation**, for Francesco's decision.

- **Endorsed and verified by execution:**
  - both defects and both corrections;
  - AREA mode untouched;
  - D11's oracles identical;
  - the 28-program oracle exact on the amended model;
  - the amendment's shape (in place, no new ADR);
  - C-BL20/C-BL21 in substance;
  - C-BL13's per-channel narrowing, which is coherent with D3 step 0,
    C-BL5 and C-BL6.
- **Required before attempt 3:** B-1 (three phrase edits in
  `research_gate0.md`).
- **In the same revision:** C-1 to C-6.
- **Suggested:** M-1 to M-10, and O-1's state-file correction.
- **Francesco's own decision, separate from this review:** the evidence
  class (A1.5). With C-1 and C-2 applied, he will have the exact bound
  and the exact consequence of either answer in front of him.

Attempt 3 can be a narrow verification of the edits named here. The
design and its numbers do not need to be reviewed again.
