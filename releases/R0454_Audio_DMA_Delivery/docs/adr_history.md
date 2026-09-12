# R0454 — ADR-0056's history: proposed, reviewed fourteen times, ratified in four pieces, validated in four sittings

**What it decides.** 2026-09-11. The PWM FIFO is fed by a **DREQ-paced
DMA-Lite channel** walking a chain of eight 256-pair segments, each with
its own self-linked hold, instead of the core polling the FIFO inside
every wait. D1–D5 are the chain and its protocol; D6 the elastic
controller that observes the whole output queue; D7 the polled path kept
as a self-testing, disclosed fallback; D8 the instruments and the
pre-declared target reading; D9 the conventions and residuals.

Its base and three amendments took **fourteen Gate 2 passes** — the most
of any decision in the project — and **four of Francesco's target
sittings**. Both numbers are the record, not a complaint: the amendments
exist because the first two sittings read the instrument rather than the
mechanism, and each correction was found by a review or by the board
rather than asserted.

## The base ADR — four revisions, three passes

- **Attempt 1: FAIL** on revision 1's protocol.
- **Attempt 2: FAIL** on two citation locators, with nine conditions —
  **but the D4/D5 protocol was endorsed, and endorsed by an executable
  model**: 1,200 randomised interleavings with random cache evictions,
  no segment skipped, repeated or reordered, R1 always held, nothing
  rewritten while reachable. Revision 3 applied B-1, C-1…C-9, m-1…m-15.
- **Attempt 3, mechanical verification (R0440's precedent): PASS WITH
  CONDITIONS** — N-1…N-6 and n-1…n-7, all applied in revision 4.

**RATIFIED 2026-09-11, "ratifico R0454"**, revision 4, carrying D9's
five decisions: the ADR-0052 D3 amendment (§28.3, inseparable from the
objective), the ≤ 0.58 ms recovery bound, the prefill to `TARGET_FILL`
with Kickstart's band reported only, C-AD1, and R-AD3 — the FIFO at 64
words, pending its VERIFY.

## Amendment A1 — the watchdog's rule 1 (Gate 3 finding F2)

R0454's own Gate 3 found that **D7's watchdog rule 1 false-trips on
D4's legitimate late-entry path**, and the fallback is sticky, so one
false trip turns a whole boot polled. The code kept the ratified rule
(§11.1) while the amendment was proposed with its evidence.

- **Attempt 1** (blind, Opus): FAIL on one citation defect, B-1 — the
  technical decision endorsed. Revision 2 applied B-1, C-1…C-6, m-1…m-7.
- **Attempt 2** (mechanical): every attempt-1 finding confirmed applied
  and the numbers reproduced from `2ff51412`; FAIL on one new locator
  (V-1: the review listed as branch-only evidence). V-1 and v-1…v-5
  applied.
- **Attempt 3** (mechanical verification of V-1): **PASS WITH
  CONDITIONS** — c-1 (alternative (b)'s worst case) and w-1…w-3, applied,
  and c-1 confirmed by reading the repaired lines as the review
  prescribed.

**RATIFIED 2026-09-11**, "Ratifico e aspetto le nuove versioni per Pi".
**Validated 2026-09-12**: across all four boots, not one
`fallback=stall-rule-1-hold` line — the false trip did not occur.

## Amendment A2 — D8 read as ratified on the Kickstart stage

From the 2026-09-11 sitting's boots 3 and 4. Four passes, and the first
of them is the one worth remembering:

- **Attempt 1** (blind, Opus): **FAIL on a real technical finding**,
  B-1, with the diagnosis endorsed. Revision 1's re-arm after each
  status print opened every window *inside the print's own starvation
  hold*, and **the review reproduced it on the shipped chain code**:
  holds 1, late links 2, `min_fresh` 0. Revision 2 adopted the review's
  own repair, R-a, plus C-1…C-10 and m-1…m-8.
- **Attempt 2** (full blind): FAIL on one citation (B-1, A2.4(d)'s
  exception rule). The design was endorsed and host-reproduced; the
  declared run end at t = 60 s sound, the budget's algebra exact at its
  boundary. Revision 3 applied B-1, C-1…C-3, m-1…m-8.
- **Attempt 3** (mechanical): FAIL on five one-line figures and
  citations, NB-1…NB-5 — **three of them came from attempt 2's own
  suggested wording**, which is the sharpest argument in the project's
  record for running a mechanical pass after a blind one.
- **Attempt 4** (mechanical): **PASS WITH CONDITIONS**, every figure
  re-read against the captures and the code; one condition applied.

**RATIFIED 2026-09-11, "ratifico"**, revision 4, with R-a.
**Validated 2026-09-12**: the declared run end it introduced is what
made the Kickstart D8 block readable at all — once that block was
finally implemented (see below) — and every counter in it passed.

## Amendment A3 — D8.5's band, replaced by the end-of-run step

From the 2026-09-11 final sitting, boots A and B, **at which R0454 did
not pass Gate 4**. The session recommended a one-time exception;
**Francesco chose option 1, "Regola alla lettera" — against that
recommendation** — and option 1 was itself *"serve un A3 e un'altra
sessione sul Pi"*. The condition-trigger discipline held because he held
it.

A3's finding: R0447's band contains four end-of-run samples, while D8.5
read it against a *window* whose extremes measure two things the
criterion never meant — the host's per-field lead jitter (**35.5
`rs_step` units per millisecond**) and the tail of D6's settle. What
binds instead is `rs_step_end`, the last field's step, inside
65,508–65,561.

Four passes, and **four revisions driven by defects this session found
in its own drafts**, each disclosed rather than quietly fixed:

- **revision 1** misattributed a by-ear criterion to ANNEX §A.3 and
  omitted the N-5 record — a misattribution, blocking under §6.4;
- **revision 2** claimed the ratified model predicted a pass for R-PO,
  when R-PO's binding was an unmodelled pre-declared extension;
- **revision 3** used the **long** PAL field, 71,051 CCK, where the
  model's field is 70,824 — the sawtooth jumps and the trigger were
  re-derived;
- **revision 4** corrected the session's own claim that `PMCR_EL0.LC`
  was not load-bearing: the TRM shows it selects the overflow bit, so
  the bit-31 flag became a diagnostic that **voids** rather than
  corrects.

Gate 2 attempt 3 **PASS WITH CONDITIONS** (C-1…C-6, m-1…m-7) and attempt
4, a mechanical verification, **PASS WITH CONDITIONS** (c-1…c-3,
m-1…m-5).

**RATIFIED 2026-09-12, "ratifico"**, with two accompanying decisions:
the window **reported, not binding**, and the sitting deferred to
R0460's layout result.

## The target record — four sittings

| sitting | outcome |
|---|---|
| 2026-09-11, boots 3 and 4 | instrument findings G4T-A1–A3 → Amendment A2 |
| 2026-09-11, boots A and B | **Gate 4 FAILED** on D8.5's band clause → Amendment A3 |
| 2026-09-12, boots 1 and 2 | every instrumented item passed; capacity **126** ≥ 115; the re-fetch premise and R-AD3's 64-word FIFO discharged on silicon |
| 2026-09-12, boot 4 | the Kickstart D8 block, at last — and A3.1's lead mechanism confirmed quantitatively |

## The defect this release owes its own record

**The Kickstart D8 block was specified by D8, given a declared run end
by A2.2(1), written into two run sheets — and never implemented.**
`git log -S '[R0454 KS]'` over `main.c` returns nothing in any commit.
Francesco ran the image to t = 55 s and then to t = 270 s waiting for
it, and the defect surfaced from his question rather than from our
checking. Repaired 2026-09-12 (`gate3_gap_ks_d8.md`), and the practice
it cost is now a standing register row: *a run sheet is written against
the code, and every line it promises is grepped in the source before the
sheet is handed over.*

## What was deliberately left in the ADR text

The status blocks and the Gate 2 narratives are here, not there. What
stayed in ADR-0056 are the **provenance citations for technical
claims** — "the attempt-2 review's model showed *f* = 3 in the first
2 s", "the attempt-3 model confirmed the bound as exactly two laps". A
number that a review's model established keeps the attribution that
makes it checkable; scrubbing those would remove evidence, not history.

The reviews themselves are in this folder: `gate2_review_attempt1–3`,
`gate2_review_a1_attempt1–3`, `gate2_review_a2_attempt1–4`,
`gate2_review_a3_attempt1–4`.
