# R0403 — Blind Independent Review of the Multi-Core Execution Architecture

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none (a
review specifies nothing; the ADR belongs to the first implementing
release, per the artifact's own Status section).

**Identifier substitution.** Specified as R0402, which prompt 03
consumed; this takes **R0403**, per the substitution table recorded in
`PROMPT_CAMPAIGN_LEDGER.md` on 2026-08-26.

## 1. What this release is

The blind independent review prompt 06 commissioned, of
`Aminds_Bare-Metal_Multi-Core_Exec_v1.3.md` — a document drafted by
Francesco and revised three times by the same AI session that also
reviewed it each time. This is the pass that does not share that
conversation.

**How blindness was obtained.** The orchestrating session had read the
artifact (it arrived through the conversation) and carries the whole
campaign's history, so it did **not** perform the review. The review
ran in a **fresh-context reviewer** with no access to this session's
conversation, no drafting history, and no sight of the withheld defect
list — the same mechanism as the ADR-0020 and ADR-0021 reviews. Its
report is saved **verbatim** in `docs/blind_review.md`; nothing in it
was edited.

**The artifact's hashes, and why they differ.**

| | |
|---|---|
| stated original (prompt 06) | `fb727c7d5f12ccd5340b9c6832bedefacc3d93821402580bf8a3cb9e1eaa1dad` |
| as committed and reviewed | `943317191fad2142525a63cd9427a1335605b1e2c1632b983f68a7c6e1a9acc3` |

The copy reached the session through a channel that corrupted the
diagrams' box-drawing characters; they were rendered as plain ASCII on
write, disclosed in commit `c38380b`'s own message. The reviewer
verified no mojibake survives and hashed what it found, per the
prompt's procedure.

## 2. The verdict

**PASS WITH CONDITIONS.** Zero BLOCKING findings — the reviewer's
stated test being that a finding blocks only if the *architecture*
must change, and none requires that. The central decision (Sec. 25:
one authoritative deterministic machine domain, derived work
parallelised, no secondary authority) **survives every attack made on
it** and is judged the correct reading of Manifest §13.5 and §17.2.

**40 findings — 20 CONDITION, 20 NOTE — and 22 enumerated conditions
for approval.**

| dimension | BLOCKING | CONDITION | NOTE |
|---|---|---|---|
| D1 Manifest conformance | 0 | 3 | 3 |
| D2 internal consistency | 0 | 6 | 4 |
| D3 completeness | 0 | 3 | 4 |
| D4 factual verification | 0 | 6 | 7 |
| D5 ADR-readiness | 0 | 2 | 2 |

## 3. The findings that matter most, in the reviewer's own judgement

- **F24 — the long-tail one.** The document's central recommendation
  rests on a misreading of Roadmap v1.4: it states v1.4 "places
  Platform Output before Denise", while v1.4 places it **after Custom
  Chipset** and records the before-Denise alternative as *"Francesco's
  call and the Roadmap does not foreclose it."* Ratified into an ADR,
  a scheduling decision Francesco explicitly reserved would be made
  for him by a chain of citations. The closing question names this as
  the most likely future trouble — quiet, where the others are loud —
  and the same failure shape R0400's H-8 rule was written against.
- **F8 / F9 — two v1.2 additions contradict two others.** "Core 0
  services no physical device interrupts" cannot hold in the permanent
  single-core reference configuration; "Core 0 never waits for a
  worker" is contradicted by savestate's "drained".
- **F27 — measured, not argued.** The mandated full-run bus-trace
  equivalence proof needs **1,540 MiB** of statically-allocated trace
  storage on a 1 GB board that forbids allocation. Provable over a
  bounded window; not executable as prescribed.
- **F17 — the completeness gap.** The reference target has cores 1–3
  parked in an unwakeable `wfe` loop, one stack ("core 0 only"), no
  `VBAR_EL1`, DAIF permanently masked, no interrupt controller
  configured — so Sec. 5.1's routing rule presupposes a subsystem
  that does not exist and whose owner the document never names.
- **F26 — there is no R0396 trace *ring*.** The buffer is linear and
  drops when full; the "lowest-risk first worker" argument assumes a
  structure that must first be built, on the grant path, with a
  measurable cost.
- **F30 — twelve diagrams collapse into run-on prose when rendered**,
  including the load-bearing "Never: Physical Time → HAL → Machine
  Time" prohibition. The file contains no fenced code block at all.

**What held up, recorded with equal weight:** every one of the 18
`RXXXX` citations resolves; all six load-bearing figures trace to
frozen artifacts with dates; the R0383 and R0398 quotations are
verbatim; the instruments named exist. The reviewer calls the figure
provenance *"a genuine strength."*

## 4. Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| R1 | D1 Manifest conformance evaluated | **DONE** | 6 findings (3 CONDITION, 3 NOTE), `docs/blind_review.md` §D1 — §13.5 never cited, §17.6 unapplied, the governor's layer unassigned | — |
| R2 | D2 internal consistency evaluated | **DONE** | 10 findings (6 CONDITION, 4 NOTE), §D2 — four contradictions, three of them between v1.2/v1.3 additions, the pattern the mandate predicted | — |
| R3 | D3 completeness evaluated | **DONE** | 7 findings (3 CONDITION, 4 NOTE), §D3 — checked against `boot.S`, `link.ld`, `config.txt`, `mmu.c` as they exist, not as assumed | — |
| R4 | D4 factual claims verified by execution | **DONE** | 13 findings (6 CONDITION, 7 NOTE), §D4 — `verify` 25,522/0/124 exit 0; 18/18 citations resolve; 6/6 figures dated; one 1,540 MiB measurement | — |
| R5 | D5 ADR-readiness evaluated | **DONE** | 4 findings (2 CONDITION, 2 NOTE), §D5 — seven would-be commitments assessed one by one; two Ground-Truth verifications named as prerequisites (TOD wiring; BCM2711 coherency/interrupt preconditions) | — |
| R6 | Verdict delivered with actionable conditions | **DONE** | **PASS WITH CONDITIONS**, 22 conditions, each naming its finding; closing question answered with F24 named as the likely trouble | — |

**Six of six DONE.**

### Found while working, not in scope

1. **The commissioning prompt cites `R0396_Bus_Trace_Hook`; the actual
   directory is `R0396_Bus_Trace_Instrument`.** The artifact itself
   does not repeat the error.
2. **`Aminds_Strategic_Roadmap_v1.4.md`'s metadata block still reads
   "Document Version: 1.3"** beneath a v1.4 title — found by the
   reviewer while verifying a citation. Not fixed here (out of this
   release's scope by its own acceptance criterion 5). *Owner: whoever
   lands v1.4 on Francesco's approval.*
3. **The hash mismatch and its cause**, recorded in §1.

## 5. Acceptance

| # | criterion | result |
|---|---|---|
| 1 | review exists, opens with independence declarations, records SHA-256 | yes — contamination status, same-model-family limit, read-in-full list, both hashes with the reason |
| 2 | five dimensions, findings in format | yes — 40 findings, each with ID, dimension, severity, falsifiable claim, citation, resolution |
| 3 | `verify` run; every RXXXX checked | yes — 25,522 PASS / 0 FAIL / 124 suites; 18/18 |
| 4 | single verdict with actionable conditions | **PASS WITH CONDITIONS**, 22 |
| 5 | `git diff` empty outside the release directory | yes (plus the sanctioned ledger append) |
| 6 | Completion Ledger | yes, §4 |

## 6. What happens next is Francesco's

The 22 conditions are repairs to the *document*, before an ADR is
authored from it. Nothing obliges them on any schedule: the artifact is
a proposal, its ADR belongs to the first implementing release, and the
first implementing release is itself downstream of decisions —
opening the Custom Chipset milestone, the Platform Output placement —
that are his.
