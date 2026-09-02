# Prompt Campaign Ledger — post-R0399

**Purpose.** One place where the whole post-R0399 prompt campaign can
be read. Each of the six prompts appends exactly one block here when
it finishes, whether it finished by completing everything or not.

**Rule, inherited from R0387 S-5.** Every item a prompt enumerated must
appear in that prompt's block. A prompt that enumerated 6 items and
lists 5 has dropped one, and every count above it is wrong. If an item
turned out to be a non-issue, it is still listed — as REJECTED, with
the reason.

**Status vocabulary.** DONE · PARTIAL · DEFERRED · REJECTED ·
SUPERSEDED. Anything not DONE carries a reason; DEFERRED additionally
carries a reopening trigger and an owner.

**This file is append-only.** A later prompt never edits an earlier
prompt's block. If a later prompt closes something an earlier one
deferred, it says so in its own block and adds a line to the
Cross-References section at the bottom.

---

## Campaign scope, fixed at open

| Prompt | Produces | Ledger rows |
|---|---|---|
| 01 | R0400 Documentary Consistency | D1 D2 D3 D4 D5 D6 (6) |
| 02 | R0401 Constants That Cannot Go Stale | C1 C2 C3 C4 C5 (5) |
| 03 | R0402 Illegal Instruction Fallback | B1, B1-a … B1-f (7) |
| 04 | Roadmap v1.4 | P1-a … P1-f, A3 (7) |
| 05 | Pending Decisions | A2, A2-d, L1, L1-d, L2, L2-d (6) |
| 06 | R0403 Blind Review, Multi-Core Architecture | R1 … R6 (6) |

**Campaign total: 37 ledger rows across 6 prompts.**

## Identifier shift, recorded — 2026-08-26

The campaign was drafted against R0398 as the last frozen release and
assigned R0399–R0402. **R0399 was consumed the same day** (profile
`name` removed, ADR-0020 ratified), so every identifier moves up one on
Francesco's instruction:

| prompt | drafted as | **assigned** |
|---|---|---|
| 01 Documentary Consistency | R0399 | **R0400** |
| 02 Constants That Cannot Go Stale | R0400 | **R0401** |
| 03 Illegal Instruction Fallback | R0401 | **R0402** |
| 06 Blind Review, Multi-Core | R0402 | **R0403** |

Manifest §10.1: identifiers are sequential and permanent, never reused.
R0399 is spent; this is a substitution recorded, not a renumbering of
anything already frozen.

**A prompt file that still names its drafted identifier is stale on
that point only.** The assignment above is authoritative, and each
prompt's own instruction to "take the next free identifier and record
the substitution" is what this table does once for all four.

*(Prompt 06 added 2026-08-26, after the campaign's original five: a
blind independent review of `Aminds_Bare-Metal_Multi-Core_Exec_v1.3.md`
under the R0398 rule that new-architecture review precedes freeze. It
is independent of the other five and requires the reviewed artifact to
be committed first.)*

**Note on an earlier draft.** A sixth prompt — a Gate 0 investigation
into whether to model the MC68000 prefetch, with a bus-access
measurement — was dissolved before execution. Francesco's position is
that prefetch **will** be implemented and the question is already
extensively documented, so a Gate 0 whose purpose is deciding whether
to proceed had nothing to decide. Its items were redistributed: the two
source questions became item **P1-f** of prompt 04, the design question
went to the implementing release's Gate 2, and the measurement was
dropped. **The prefetch reopening trigger is placed before the Blitter
release**; prompt 04 records that placement.

---

## Prompt 01 — R0400 Documentary Consistency

**Executed:** 2026-08-26 · **Release:** R0400 *(substituted: R0399 was
consumed the same day — profile `name` removed, ADR-0020 ratified)*
**Outcome:** 6 DONE, 0 PARTIAL, 0 DEFERRED, 0 REJECTED, 0 SUPERSEDED — total 6

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| D1 | DONE | `README.md` now points at the active state file, not a release number | — |
| D2 | DONE | five corrections in `CLAUDE.md`; four now say "the active state file named in item 1" | — |
| D3 | DONE | `§5.4` reconstituted: 6 H-, 8 H-M-, 4 DS-, 3 exception classes, each with a trigger | — |
| D4 | DONE | `DS-1…DS-4` global, `Rxxxx-Sn` release-local; recorded in `§5.4` | — |
| D5 | DONE | claim refuted by executing 4 opcodes — all decode; entry corrected | — |
| D6 | DONE | rule carried into `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` | — |

**Found while working, not in scope:**
1. `CLAUDE.md`'s pinned-memory block names the Memory System milestone
   as the last ratified configuration — accurate but oddly placed above
   a bootstrap that now points elsewhere. *Owner: whichever release
   opens the Custom Chipset milestone.*
2. Confirmation for prompt 02: stale figures in source comments are
   real — R0398 found two in `src/hal/rpi4/` and static-asserted them.
   That assertion is the pattern that works.
3. `H-M2` is absent from the Memory System state file's own enumeration
   of open hypotheses, though covered by its "H-M1…H-M7" range. **A
   range is not an enumeration** — the same failure D3 exists to fix,
   one file over. *Owner: prompt 04 or the Chipset milestone's Gate 0.*

**Notable disagreement with the prompt:** its D3 table omitted six live
Memory System hypotheses and did not record H-4 and H-5 as discharged.
Per the prompt's own instruction the derivation wins.

**verify at freeze:** 25,524 PASS across 124 suites, 0 FAIL.

<!--
Append when finished, in this shape:

**Executed:** YYYY-MM-DD · **Release:** R0400 (or substituted identifier)
**Outcome:** N DONE, N PARTIAL, N DEFERRED, N REJECTED, N SUPERSEDED — total must be 6

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| D1 | | | |
| D2 | | | |
| D3 | | | |
| D4 | | | |
| D5 | | | |
| D6 | | | |

**Found while working, not in scope:** (list, or "none")
**verify at freeze:** N PASS, N FAIL
-->

---

## Prompt 02 — R0401 Constants That Cannot Go Stale

**Executed:** 2026-08-26 · **Release:** R0401 *(substituted: R0400 was
consumed the same day by prompt 01)*
**Outcome:** 5 DONE, 0 PARTIAL, 0 DEFERRED, 0 REJECTED, 0 SUPERSEDED — total 5

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| C1 | DONE | 6 sites (matches prompt): benchmark → computed, 3 in `am_cpu.c` → reference, 2 test comments → the formula | — |
| C2 | DONE | **4 sites, not 3**; 1 preserved as a historical citation (R0361's own transition) and marked | — |
| C3 | DONE | option (b): `amcheck` reports computed figures, names no release; guide matches verbatim (`diff` clean) | — |
| C4 | DONE | unconditional oracle block, printed last; no pipeline restructuring needed | — |
| C5 | DONE | 1,119-char enumeration → range + authority | — |

**Transcribed → computed or asserted: 6** (5 computed at run time, 1
compile-time assertion). A further **3** figures were deleted rather
than converted — total transcribed figures eliminated: **9**.

**Found while working, not in scope:**
1. **`20,592` is a third stale figure the prompt does not list** — the
   derived uncovered count, now 11,512. Fixed, because it sat inside
   the same sentence as a C1 site. *A derived figure goes stale with
   the figure it derives from, silently.*
2. `am_cpu.c` keeps "28.7 us" — a measurement from R0365 whose
   conditions are now named in place. A measurement with its conditions
   stated is a historical fact, not a stale figure.
3. The ROOT CMake project cannot cross-compile (`amcheck` needs libc).
   Pre-existing, by ADR-0008's design. Noted because this release
   touched `amcheck`; verified it did not cause it.

**Disagreements with the prompt, all three recorded:** C2 has four sites
not three; one of those is historical and must NOT be updated (the
prompt flagged a different passage and missed this one); and `20,592` is
stale and absent from the prompt entirely.

**verify at freeze:** 25,524 PASS across 124 suites, 0 FAIL. MCL68
`ALL_DONE`, 16 quarantined.

---

## Prompt 03 — R0402 Illegal Instruction Fallback

**Executed:** 2026-08-26 · **Release:** R0402 *(substituted: R0401 was
consumed the same day by prompt 02)*
**Outcome:** 7 DONE, 0 PARTIAL, 0 DEFERRED, 0 REJECTED, 0 SUPERSEDED — total 7
**Gate 2 verdict:** PASS WITH CONDITIONS (13 conditions, 1 BLOCKING, all applied)

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| B1 | DONE | dispatcher and reference scan both raise vector 4; `am_cpu_execute_instruction` now total, 0/65,536 non-`AM_OK` | — |
| B1-a | DONE | enum kept as a public contract, no longer produced; the distinction **relocates to four instruments**. The draft's counter was rejected by Gate 2 (collides with ADR-0018 D8/D10, duplicates an R0365 assertion) | — |
| B1-b | DONE | coverage counted from `k_opcode_table`'s masks; **S-4 amended** — the rule does not expire, its source changes | — |
| B1-c | DONE | EXACT 34(4/3); 17 CCK/step vs 2; X-C6 unreachable here, measured at Gate 2 | — |
| B1-d | DONE | spec S-6: **no independent oracle corroborates it.** Corpus gives a regression guarantee only | — |
| B1-e | DONE | **75 occurrences in 18 files, not 74** — a finding. 36 live assertions migrated | — |
| B1-f | DONE | ADR-0021 + Gate 2 review before freeze | **ratification: Francesco** |

**Found while working, not in scope:**
1. **75 assertion sites, not 74.**
2. The migration made several tests **sharper**: "it returns an error"
   was negative; "it took vector 4 and no register moved" is positive,
   and is what those tests were always for.
3. **G-1…G-4 registered** in the live register. **G-1 is the notable
   one and runs the OPPOSITE way from this release**: 16 opcodes are
   *over*-decoded — `MOVE An,CCR` and `MOVE An,SR` at `44C8`–`44CF` and
   `46C8`–`46CF` — because each handler was copy-adapted from its
   `MOVEA.W` counterpart, which legitimately takes `An`. Confirmed
   independently by the corpus families skipping exactly those blocks.

**The blocking finding, recorded because it was mine and one day old:**
ADR-0021's draft claimed `amcheck` reads the dispatch index. It does
not — R0401 had written it to ask the *dispatcher* — so it would have
printed `65536 of 65536 decoded, 0 not decoded`: a computed, silently
wrong number in the release right after the one about numbers that go
silently stale.

**verify at freeze:** 25,522 PASS across 124 suites, 0 FAIL (delta −2
from 25,524, accounted for). MCL68 `ALL_DONE`, 1,611,724 instructions,
16 quarantined — identical. Corpus: 317,500 cases, **0 decode gaps, 0
new divergences**.

---

## Prompt 04 — Roadmap v1.4

**Executed:** 2026-08-26 · **Produces:** `Aminds_Strategic_Roadmap_v1.4.md`
(a proposal; v1.3 stays in force until Francesco approves)
**Outcome:** 6 DONE, 0 PARTIAL, 1 DEFERRED, 0 REJECTED, 0 SUPERSEDED — total 7

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| P1-a | DONE | v1.4 §8 + §9 *Platform Output*, placed as a milestone between Custom Chipset and Historical Boot; the in-milestone alternative recorded but not chosen | — |
| P1-b | DONE | v1.4 §9 *Component order*: CIA A, CIA B, Agnus, **Copper**, Paula, **Blitter**, Denise | — |
| P1-c | DONE | v1.4 §9 *The prefetch trigger*. **14 citations checked, 1 failed** — the failure is excluded from the Roadmap. Design question left to the implementing release's Gate 2 | — |
| P1-d | DONE | v1.4 §9 *Performance measurement cadence* — after each component, R0375's frozen method, execution Francesco's alone | — |
| P1-e | DONE | v1.4 §9 *The performance reserve, held and unspent* | — |
| P1-f | **DEFERRED** | both arrangements presented plus the do-nothing alternative; a recommendation given, the decision not taken (§33.3) | **Francesco**; before the Custom Chipset milestone opens |
| A3 | DONE | v1.4 §9 *The HAL interface obligation, at Paula*, quoting ADR-0008's trigger whole | — |

**The citation that failed, because it matters beyond bookkeeping:**
the prompt states that **X-P13 covers RTS/RTE/RTR at −1 read**. X-P13
is `ANDI/EORI/ORI to CCR/SR` (Table 8-12, 20(3/0)), and **no class-P
entry names RTS, RTE or RTR at all**. A Roadmap carrying that sentence
would have made a false claim about the model's fidelity in the
document people plan from. v1.4 cites X-P1/X-P8/X-P9/X-P10/X-P11
instead — the branch and jump family, each verified.

**Found while working, not in scope:**
1. The prompt's ADR-0008 quotation is truncated (omits *"or a hardware
   tick source in the Machine Timing milestone"*). v1.4 quotes it whole.
2. **MOVEM has a class-P entry (X-P12)** that DS-3 describes and the
   prompt's list omits. **Corrected 2026-09-02 (R0425 Gate 2 C1): it
   does NOT discharge with DS-1.** R0347 §5 establishes MOVEM's extra
   word as a transfer-loop behaviour, not instruction prefetch; DS-3 =
   X-P12 is therefore non-prefetch and is NOT owned by the prefetch
   release (R0425). It discharges only when the MOVEM transfer loop is
   modelled. *(The prior "discharges with DS-1 like the rest / owner:
   the prefetch implementation release" was wrong.)*

**No Gates** — the Roadmap is non-normative and this is not a release.
`git diff` on `src/`, `include/`, `tests/`: **empty**.

---

## Prompt 05 — Pending Decisions

**Executed:** 2026-08-26 · **Produces:** `docs/decisions/pending_decisions_2026-08-26.md`
**Outcome:** 3 DONE, 0 PARTIAL, 2 DEFERRED, 0 REJECTED, 1 SUPERSEDED — total 6

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| A2 | **SUPERSEDED** | overtaken before this prompt ran — the blind review was executed at R0398 and all nine conditions applied | — |
| A2-d | **DONE** | **ADR-0020 ratified in writing 2026-08-26**, recorded in its Status field and in the R0399 ledger row. Francesco chose the stricter repair for condition 1 | — |
| L1 | DONE | decision doc §L1 — five families framed by their effect on §36.9 and Roadmap §12, four one-sentence questions, the Amiga IP boundary separated explicitly | — |
| L1-d | **DEFERRED** | not decided in session, and not this session's to decide (§6.3, §1.9.1) | **Francesco**; a date or event he names |
| L2 | DONE | decision doc §L2 — both routes with cited sources, the Italian-jurisdiction gap reported as a gap, provenance specified against `tests/mcl68/PROVENANCE.md`, gating specified against R0401's oracle disclosure | — |
| L2-d | **DEFERRED** | not decided in session | **Francesco**; before Historical Boot opens |

**Found while working, not in scope:**
1. **A2 was already closed** before this prompt ran; its state
   description and its question about a missing second review are both
   overtaken.
2. **The prompt's "compile-time rather than runtime" framing of
   ADR-0020 is inaccurate** — profile *selection* is at run time.
3. **Historical Boot needs less of the real ROM than assumed.** Reset
   vector fetch, overlay behaviour and the first bus cycles are already
   validated with a synthetic image; only Kickstart's own *code*
   requires the real one. *Owner: Historical Boot's Gate 0.*

`git diff` on `src/`, `include/`, `tests/`: **empty**.

---

## Prompt 06 — R0403 Blind Review, Multi-Core Architecture

**Executed:** 2026-08-26 · **Release:** R0403 *(substituted: R0402 was
consumed by prompt 03)*
**Verdict: PASS WITH CONDITIONS** — 40 findings (0 BLOCKING, 20
CONDITION, 20 NOTE), 22 enumerated conditions.
**Outcome:** 6 DONE, 0 PARTIAL, 0 DEFERRED, 0 REJECTED, 0 SUPERSEDED — total 6

| Item | Status | Evidence / Reason | Trigger + owner (if not DONE) |
|---|---|---|---|
| R1 | DONE | D1: 6 findings — §13.5 never cited, §17.6 unapplied, the governor's layer unassigned | — |
| R2 | DONE | D2: 10 findings — four contradictions, three between v1.2/v1.3 additions (the pattern the mandate predicted) | — |
| R3 | DONE | D3: 7 findings — SMP substrate absent and unowned, verified against `boot.S`/`link.ld`/`config.txt` as they exist | — |
| R4 | DONE | D4: 13 findings — `verify` 25,522/0/124 exit 0; 18/18 citations resolve; 6/6 figures dated; one 1,540 MiB measurement | — |
| R5 | DONE | D5: 4 findings — seven would-be ADR commitments assessed one by one | — |
| R6 | DONE | **PASS WITH CONDITIONS**, 22 actionable conditions; closing question answered (F24 the likely trouble) | — |

**Independence:** run in a fresh-context reviewer with no access to the
drafting conversation or the withheld defect list; contamination
declared **none**; the same-model-family limit declared in the
preamble. Artifact hashed `94331719…` against the stated original
`fb727c7d…` — the difference disclosed in commit `c38380b` (diagram
characters corrupted in transmission, re-rendered as ASCII).

**Found while working, not in scope:**
1. The commissioning prompt cites `R0396_Bus_Trace_Hook`; the directory
   is `R0396_Bus_Trace_Instrument`.
2. `Aminds_Strategic_Roadmap_v1.4.md`'s metadata block still reads
   "Document Version: 1.3" under a v1.4 title. *Owner: whoever lands
   v1.4 on Francesco's approval.*

**The finding the verdict turned on (F24):** the artifact's central
recommendation rests on the claim that Roadmap v1.4 "places Platform
Output before Denise". v1.4 places it **after Custom Chipset** and
records the before-Denise alternative as *Francesco's call, not
chosen*. Ratified into an ADR, a scheduling decision he explicitly
reserved would be made for him by a chain of citations.

---

## Cross-references

*Lines added when a later prompt closes, changes or contradicts an
earlier prompt's item.*

- **2026-08-26 — the 22 conditions of prompt 06's review are APPLIED**:
  `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` consolidates all 22 on
  Francesco's instruction, with v1.3 kept immutable as the reviewed
  artifact. Condition 22's register entry is hypothesis **H-9** in
  `CORRECTNESS_CAMPAIGN_STATE.md` §5.4. The two Platform Output
  annexes, quarantined until the review executed, are committed and
  cited from v1.4 where they answer conditions (F20's latency budget;
  the §18.3 publication-boundary input; the §23 interference-workload
  question).
- **2026-08-26 — the reviewer's incidental finding on Roadmap v1.4's
  metadata** ("Document Version: 1.3" under a v1.4 title) is fixed in
  the proposal document.
- **2026-08-26 — P1-f is RESOLVED.** Its trigger ("before the Custom
  Chipset milestone opens") fired when Francesco opened the milestone;
  the milestone's own Gate 0 research (**R0404**) absorbed its three
  questions, per the R0325/R0354 milestone-opening precedent. H-6 is
  three-quarters discharged from UM §3.7/§5; **Q1 and Q2 are answered
  as documented silences** — the UM's prefetch text is all MC68010,
  and the AHRM's slot material treats CPU accesses generically — so
  H-2 and DS-1 do not close together from these sources.

---

## Campaign close-out

### The five, 2026-08-26

**Prompts 01–05 complete; prompt 06 completed later the same day**,
once Francesco supplied the artifact (committed at `c38380b`) —
see its own block above and the final tally below.

**31 ledger rows enumerated across prompts 01–05. 27 DONE, 1
SUPERSEDED, 3 DEFERRED, 0 PARTIAL, 0 REJECTED.**

| prompt | produced | rows | outcome |
|---|---|---|---|
| 01 | **R0400** Documentary Consistency | 6 | 6 DONE |
| 02 | **R0401** Constants That Cannot Go Stale | 5 | 5 DONE |
| 03 | **R0402** Illegal Instruction Fallback | 7 | 7 DONE |
| 04 | Roadmap **v1.4** (proposal) | 7 | 6 DONE, 1 DEFERRED |
| 05 | Pending decisions record | 6 | 3 DONE, 1 SUPERSEDED, 2 DEFERRED |

### Everything not DONE, with its trigger

To be carried into whichever state file is active when the Custom
Chipset milestone opens.

| item | what | owner | trigger |
|---|---|---|---|
| **P1-f** | the source-consultation release (H-6, Q1, Q2), presented with both arrangements and the do-nothing alternative | **Francesco** | before the Custom Chipset milestone opens |
| **L1-d** | the license decision | **Francesco** | a date or event he names |
| **L2-d** | the Kickstart 1.3 acquisition path | **Francesco** | before Historical Boot opens |
| **prompt 06** | blind review of the multi-core execution architecture, R1…R6 | — | the reviewed artifact committed to the repository |

*(A2 reads SUPERSEDED rather than owed: ADR-0020 was ratified
2026-08-26.)*

**Three genuinely open items, all Francesco's, none blocking work.**

### The campaign complete — final tally, 2026-08-26

**All six prompts executed. 37 ledger rows: 33 DONE, 1 SUPERSEDED, 3
DEFERRED, 0 PARTIAL, 0 REJECTED.** The three DEFERRED are Francesco's —
P1-f, L1-d, L2-d — and none blocks work.

Prompt 06's product is itself a set of open items of a different kind:
**22 conditions on `Aminds_Bare-Metal_Multi-Core_Exec_v1.3.md`** before
an ADR is authored from it. They belong to the document's next
revision, whose custodianship is condition 21's own subject.

### What the campaign found that its own prompts did not predict

Recorded because it is the pattern, not the exceptions — and because
every prompt asked to be checked rather than believed.

- **Four prompt citations failed verification**, and each failure was
  material rather than cosmetic:
  - prompt 02 said `1,394` had three sites; it has **four** — and
    **one of the three it named is a historical citation that must NOT
    be updated**;
  - prompt 02 missed **`20,592`** entirely: a derived figure, stale
    because the figure it derived from was;
  - prompt 03's `74` assertion sites were **75**;
  - prompt 04 claimed **X-P13 covers RTS/RTE/RTR**. It covers
    `ANDI/EORI/ORI to CCR/SR`, and **no class-P entry names RTS, RTE or
    RTR at all.** A Roadmap carrying that sentence would have made a
    false claim about the model's fidelity in the document people plan
    from.
- **Two prompts described a state that had already moved**: prompt 05's
  A2 was closed before it ran, and prompt 01's D5 asserted a coverage
  fact that four executed opcodes refuted.
- **R0402's Gate 2 ran before the freeze** — R0398's corrective rule,
  applied for the first time — and caught a **blocking error of fact in
  an ADR written one day after the release that should have prevented
  it**. That is the clearest argument the campaign produced for the rule
  it had just finished writing down.
