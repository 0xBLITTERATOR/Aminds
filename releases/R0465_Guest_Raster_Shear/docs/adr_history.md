# ADR-0026 Amendment A1 — review and ratification history

This file holds what the clean ratified text of the amendment leaves out
(Francesco's standing rule: the ratified ADR carries decisions, alternatives
and consequences; the Gate 2 history lives here). Moved out of
`docs/adr/0026-bitplane-dma.md` at R0465's Gate 5, 2026-09-17, verbatim and unedited.

**Ratified:** Francesco, 2026-09-17, *"Ratifico A1 rev 5"*, revision 5.

---

  **Gate 2 attempt 1 (blind, Opus) returned FAIL on revision 1**, with three
  blockers and eight conditions. The session verified every one against the
  sources and the code and **accepted all of them**. The reviewer independently
  re-derived the diagnosis and the arithmetic over the full raw register range
  and **confirmed both**; what failed was this document, not the rule. Revision
  2 applies:

  | finding | what revision 1 got wrong | where it is repaired |
  |---|---|---|
  | **B-1** | A1.3.5 answered NF-1's node0092 argument about **DDFSTRT's** H3 when NF-1 raised **DDFSTOP's**. node0092 prints the clause twice (`:100`, `:110`), and under this rule DDFSTOP's H3 stops changing the count at DDFSTRT `$3C`. Denied instead of argued | A1.3.5, rewritten: the tension is stated, shown to be **not removable** (keeping H3 operative at `$3C` forces `$3C/$D0` ≠ 40, i.e. the shear), the narrowing named, and folded into **I-8** (A1.7) |
  | **B-2** (§6.4) | all three WinUAE anchors pointed into `d9a702b5`, not the pinned `975a167c`, whose `:10437` is **empty**; and the "summary formula" there computes a stored-bitplane length, not the stop rule | A1.3.6, re-anchored inside `975a167c`: `:1761` `fetchunits[]`, **`:1983` the stop rounded UP to the fetch-unit grid — this amendment's own rule, reached by another route**, `:1976`, `:1864` `HARD_DDF_STOP` |
  | **B-3** | the blast radius named one test line; the test's DDF oracle is **independent by construction** and also feeds groups 1 and 3, so that change alone makes group 5 fail | A1.5, with all five places listed |
  | **C-1** | the rounding sentence, read literally, would round an **inverted** window into validity, against CC-15 | A1.2, scoped to "a window still valid after the clamp"; demonstrated in the new full-range check |
  | **C-2** | "4 more colour clocks claimed per line" — wrong except at BPU ≥ 4 | A1.5 and A1.8(3): **`min(BPU, 4)`**, and **+2 at Kickstart's own BPU 2** |
  | **C-3** | two of the "six printed figures" are **derived**, not printed (node0089 prints no count; node008C prints neither register nor number) | A1.3.3's table, relabelled |
  | **C-4/C-5** | the corpus sweep used `$3C`/`$D0` where the AHRM writes `$003C`/`$00D0`; and *"every printed hires pair has span ≡ 0 mod 8"* is **false** (`$D4 − $38 = 156 ≡ 4`) | the Gate 0 record, corrected — and the conclusion now rests on a better reason |
  | **C-6** | the equivalence of the two spellings was asserted; the committed checker implemented only one of them, over the masked grid | `docs/analysis/rule_equivalence_full_range.py`: four spellings, **full raw range**, **0 divergences** |
  | **C-7** | I-8's rows named no destination file | A1.7: the **active** register, `PLATFORM_INPUT_MILESTONE_STATE.md` |
  | **C-8** | §24.2 not invoked for a redefinition of validated behaviour | the "Amends" line above |
  | **m-1…m-4** | the secondary evidence unhashed; a false appeal to this ADR's own history; no Future-implications element; comparability undeclared | A1.3.7, A1.3.2, **A1.6b**, A1.5 |

  **Gate 2 attempt 2 (blind, Opus) returned FAIL on revision 2**, with two
  blockers and six conditions. The session verified every one and **accepted all
  of them**. The reviewer re-derived the diagnosis and the arithmetic a second
  time, over the full raw register range, and **confirmed both again**; it also
  recorded that revision 2 **introduced no new defect in the rule and none in the
  ADR's arithmetic**.

  **Both blockers had one cause, and it is worth naming because it is the
  project's recurring one:** revision 2 applied each repair where attempt 1
  pointed — the ADR — and not where the same claim also lived, the Gate 0 record.
  Attempt 1 had said so explicitly (*"two repairs must reach the Gate 0 record and
  not only the ADR"*). **Revision 3 therefore repaired by REPOSITORY SWEEP of each
  corrected phrase**, per this project's own blast-radius rule, and the sweep is
  clean: zero residues of "all six printed", "per-plane loop", "sweep of
  `src/hal/`" and "arrived at independently" anywhere in the main tree.

  | finding | what revision 2 left wrong | where revision 3 repairs it |
  |---|---|---|
  | **B2-1** (§6.4) | the **Gate 0 record** still carried the three WinUAE anchors into `975a167c`, whose `:10437` is empty — repaired in the ADR only | `research_gate0.md`, re-anchored with the same §6.4 correction note, and the note now says *why* it blocked twice |
  | **B2-2** (B-iv) | the **Gate 0 record** still carried the B-1 misstatement verbatim — and it contradicted itself, saying four arguments survive and listing three | `research_gate0.md`'s Family B section carries A1.3.5's argument in full |
  | **C2-1** | A1.2's formula wrote bare `DDFSTRT` where the prose said "masked-clamped" — two readings, divergent on 47 masked windows (`$04/$1C` gives 4 against 3) | the formula now says **masked-clamped DDFSTRT** in both places |
  | **C2-2** | the emulator dissent was confined to `$18/$D8`; read literally they also give **42** at the hires scroll `$38/$D4` where the amendment keeps 41 — the very case A1.3.5 leans on | A1.3.6 and I-8's dissent row now state the **class**: every window whose rounded stop lands on `$D8` |
  | **C2-3** | "all six printed figures" survived in A1.4, the Gate 0 record, the release document and the live register, after A1.3.3's table had relabelled two as derived | all four, by sweep: "four printed, two derived" |
  | **C2-4** | C-1's second half was never applied: the CC-15 acceptance case is **lores** (`default_setup` sets `hires = 0`), so the one hazard this amendment creates would ship with no guard | A1.5's blast radius names the **new hires inverted-window case** owed to Gate 1 and Gate 3 |
  | **C2-5** | the `min(BPU,4)` figure was right, its reason false — there is **no per-plane loop**: `bpl_tick` computes one cell and one plane per colour clock | A1.5, the Gate 0 record and the live register: the reason is the **cell table** `[4,2,3,1]` |
  | **C2-6** | m-4's evidence swept `src/hal/`, where the measured guests are not | the guests are named: `tests/execution/busy.c:191-192`, `busy_real.c:182-183`, both `$38/$D0` with no HIRES bit |
  | **m2-1…m2-5** | a blank line detaching I-8's narrowing row from its table; "(A1.4)" for A1.7; "Four places" then five; `:1976`'s branch undescribed; "arrived at independently" overstated | all applied; `:1983` is now placed inside `estimate_last_fetch_cycle` and described as "reached by another route", not as independent |

  **Gate 2 attempt 3 (blind, Opus) returned FAIL on revision 3**, with two
  blockers and six conditions. The session verified every one and **accepted all
  of them**. The reviewer re-derived the rule a **third** time from scratch and
  confirmed it again — 552 masked windows, 11,040 raw, 0 lores, 0 by other than
  +1, 0 with clamped span ≢ 4 mod 8, the three CC-15 cases 0 under both rules,
  every AHRM node read directly — and recorded that revision 3 **introduced no
  new defect in the rule and none in the arithmetic**.

  **The method failed, not only the pass.** Revision 3 repaired by sweeping for
  four literal phrases; **a phrase sweep cannot find a finding restated in
  different words**, and every condition below is a place where the *finding*
  survived because the *phrase* differed. Revision 4 therefore repairs from the
  **finding list across five fixed artifacts** — this ADR, the Gate 0 record, the
  release document, the live register, and the committed checker output — ticking
  each adjudicated finding off in each. The first thing that method caught was a
  sentence **revision 3's own sweep-and-replace had broken** (A1.3.6's
  *"The round-up itself: which is this amendment's own rule…"*), which is exactly
  the defect attempt 3 asked to be hunted.

  | finding | what revision 3 left wrong | where revision 4 repairs it |
  |---|---|---|
  | **B3-1** | the dissent was stated as **one** class with the **wrong mechanism and the wrong size**, and **A1.8(4) — the text Francesco ratifies — still carried the single-pair version C2-2 had already rejected** | A1.3.6, I-8's rows **and A1.8(4)**: **two** classes, enumerated — **49** windows where the rounded stop *lands on* `$D8` (F-BP9's untouched clause, **1 word**) and **24** where the rounding is *suppressed* by this amendment's own guard (**2 words**, including `$3C/$D8`, Kickstart's own start against the limit stop) |
  | **B3-2** | the **live register** still asserted three findings both prior Gates had adjudicated false — B-1's denial, C-2's flat "4 more claimed CCK", B-3's one-line radius — **in a row revision 3 had itself edited** | all three corrected in `PLATFORM_INPUT_MILESTONE_STATE.md` |
  | **C3-1** | C2-2 never reached the Gate 0 record: still "both emulators give 50 at `$18/$D8`" | the record now carries both classes as a table |
  | **C3-2** | the Gate 0 record's own table still labelled **all six** figures "(printed)", and so did the committed checker output | both relabelled; `ddf_rule_check.c`'s strings fixed and its output regenerated |
  | **C3-3** | the Gate 0 record still said "CC-15 (inverted window) is unrelated and untouched", contradicting A1.5's new row — two live artifacts giving Gate 3 opposite instructions | the record now names the owed hires inverted case and says CC-15's own row is untouched |
  | **C3-4** | C-4's corrected sweep lived only in the Gate 0 record; **the ADR still presented the discredited `$3C`/`$D0` spelling as its evidence** | the corrected sweep, with its three matching nodes and their dispositions, is now in A1.3 as well |
  | **C3-5** | the change log claimed m2-4 and m2-5 applied; both had landed only in the Gate 0 record — the mirror image of attempt 2's root cause | `:1976`'s `start > stop` branch and `:1983`'s placement inside `estimate_last_fetch_cycle` are now in the ADR |
  | **C3-6** | the record's Family A enumeration said "16 nodes" and listed 17, said "32" and listed 34 | the headline counts are the matcher's and re-verified; the prose now states that the two sets **overlap rather than nest** |
  | **m3-1…m3-3** | bare `DDFSTOP` inside the formula; an unclosed em-dash in the release document; `ddf_end` given as `:288-296` | all applied |

  **Gate 2 attempt 4 (blind, Opus) returned PASS WITH CONDITIONS on revision 4 —
  NO BLOCKERS.** Five conditions and two minors, every one verified by the session
  and applied as **revision 5**. The reviewer states it broke the three-attempt
  FAIL streak *"deliberately and on stated grounds, not from fatigue"*, and
  **recommends against a fifth blind attempt**: the rule has now been
  independently confirmed **four times by four blind reviewers**, and A1.8 — the
  text Francesco actually ratifies — *"is correct and complete for the first
  time"*.

  It re-derived the rule a fourth time from scratch (552 masked / 11,040 raw
  differing windows, 0 lores, 0 by other than +1, 0 with span ≢ 4 mod 8, all
  seven AHRM cases, the three CC-15 cases 0 under both rules); **enumerated both
  dissent classes itself and confirmed the counts, mechanisms and sizes, and that
  no third class exists among valid windows**; **rebuilt the committed checker and
  diffed its output byte for byte**, confirming it was regenerated and not
  hand-edited and that **no figure changed**; and re-ran the equivalence script to
  a byte-identical result.

  | finding | what revision 4 left wrong | revision 5 |
  |---|---|---|
  | **C4-1** | A1.3.6's gloss called class 1 *"every `$xx/$D4` and `$xx/$D8` pair"* — **false**: of the 97 valid pairs, 49 are class 1, **24 are class 2** and **24 do not diverge at all** (`$1C/$D4`: model 48, emulator 48). It also contradicted the row beneath it, which names `$3C/$D8` — a class-2 window | the gloss is the operative clause — **masked start ≡ 0 mod 8** with stop `$D4` or `$D8` — with the 97/49/24/24 breakdown and the counterexample stated; the stale singular lead-in fixed |
  | **C4-2** | A1.8(5) was a **change-log entry inside the ratification list**, restating the single-pair claim one item after item 4 corrects it | removed from A1.8; the history lives in this table. A1.8 is now 1–5 with both cross-references still resolving |
  | **C4-3** | a blockquote's lazy continuation **swallowed the amendment's own corpus-count sentence** into a §6.4 retraction note | the sentence is returned to the main text |
  | **C4-4** | **two adjudicated findings still live in the live register** — C-4's discredited `$3C`/`$D0` sweep offered as the evidence, and C2-2's single-pair dissent — which made the revision-4 "clean matrix" claim **untrue as it stood** | both corrected, and the dissent stated in its two classes, **before** I-8 dissent A/B are transcribed into that file |
  | **C4-5 / m4-1** | `ddf_end` given as `:288-296` in the Gate 0 record (ADR correct) and `ddf_units` as `:270-286` in the register | `:288-297` and `:270-285`, matching ground truth |
  | **m4-2** | the two-class table said "every legal hires window", true of **valid** windows only; a third divergence exists on the **inverted** window, where WinUAE's `start > stop` branch substitutes `hard_ddf_stop` while CC-15 claims nothing | named in the table, unquantified and with its reason: CC-15 is untouched and the emulator reading is hypothesis-grade |

  **Gate 2 is passed. This amendment now goes to Francesco.**
- **Amends (§24.2 controlled redefinition, declared):** **ADR-0026 Decision 3**,
  one sentence — the determination of the last fetch unit. This **redefines
  validated behaviour**: group 5's frozen figure of 39, and the claimed slots of
  every hires window with span ≡ 4 mod 8. Nothing else in D3 moves: not the
  masks, not the clamps, not the 8-CCK lores / **4-CCK hires** unit, not the
  DDFSTRT anchor, not the even anchor, not the cell tables, not the theft model,
  not CC-14/CC-15/CC-16, not SRC-1.

