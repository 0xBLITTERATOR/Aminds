# R0471 — the Gate 2 history of ADR-0034 A1 and ADR-0055 A1

**Moved here at Gate 5, 2026-09-20**, out of the two ADRs. The ratified text
carries decisions, alternatives and consequences; how it got there lives here.
The seven review records themselves are `gate2_review_a1_attempt1.md` through
`gate2_review_a1_attempt7.md`, beside this file.

**Seven blind Gate 2 attempts: 7, 6, 6, 4, 4 and 3 blocking findings, then
PASS WITH CONDITIONS.** Every finding of all seven was verified by the session
against the artefacts rather than accepted from the reviews' accounts, and
every one stood.

## What each round cost

| attempt | verdict | what it found |
|---|---|---|
| **1** | FAIL, 7 blocking | The CIA-A seam this release's own Gate 0 had called *"free"* is fenced by `check_disk_sense_structure.sh` to one caller with a literal mask — so the amendment must also amend ADR-0055, a second §6.3 item for the same ratification. And the drain margin was measured at a call site the input path does not use. |
| **2** | FAIL, 6 blocking | A detach repair that was **not backward-safe**; and an eighth finding the session had claimed for itself was **disproved by the reviewer running the guard**. |
| **3** | FAIL, 6 blocking | **Three of the revision's own repairs had created new defects**, all from one root: a cadence stated in *samples the model receives* when the model receives them in **bursts at the field hook**. Also **B-2**: "two named functions with their two literal masks" without **pairing** them would admit the disk derivation writing the fire buttons. Also **B-5**: `resync()` never reaches `process()`, so a rejected frame leaves `last_seq` stale. |
| **4** | FAIL, 4 blocking | The failure mode **inverted**: revisions 2–3 broke things by adding wrong text, revision 4 by **deleting right text** — including the amendment's only edit to the frozen header. Also the false claim that *"the version nibble makes the mismatch detectable"*, which contradicted three of the session's own artefacts. |
| **5** | FAIL, 4 blocking | The anti-windup cap **wrong by a factor of 200** — it would have pinned the mouse at 1.59 in/s against a design point of 32 — and the two documents spelling one function two incompatible ways. |
| **6** | FAIL, 3 blocking | The phase walk invented two revisions earlier **could never fire**: its trigger, `am_chipset_reset`, appears nowhere in `src/hal/`. |
| **7** | **PASS WITH CONDITIONS** | The first able to report that **no repair had introduced a defect**: 21 of 22 numbers recompute, the routing table is correct in all seven rows, and the amended `am_packet.h` leaves **both frozen host oracles green**. All conditions applied before ratification. |

## The withdrawal that mattered most

**Revision 7 withdrew the phase walk rather than repairing it**, and replaced it
with the mechanism this ADR had already ratified for the identical failure —
**D9.4's *ask the owner***. The pointing model holds no phase: it reads the live
phase from `joy_cnt`'s low two bits, which *are* the phase, and drives the pins
from there. That dissolved the trigger, the direction, the invented
intermediate states and an acceptance criterion no correct implementation could
satisfy.

**And the session's stated reason for the withdrawal was itself wrong, and is
recorded as such.** Revision 7 said the trigger *"is unobservable"* because
`am_chipset_reset` appears nowhere in `src/hal/`. That swept the wrong symbol:
`am_machine_reset` appears there ten times and calls `am_chipset_reset`. The
real objection is simpler — **a model that reads the live phase before
presenting needs no trigger at all**.

## Attributions removed from the ratified text

These read as review bookkeeping inside a decision record, and belong here:

- **ADR-0034 A1.2(3)** — the three edits to the frozen header were *B-3 of
  attempt 5, condition C-10*; the count of new enumerators was corrected from
  "four" to five at *C-2*, revision 6 having inherited the review's own wrong
  phrasing.
- **ADR-0034 A1.2(5)** — the seam's argument order (`yq` last) was *C-1*;
  revision 6 mis-spelled it `xq`, and it is the argument the LEFT direction
  rests on.
- **ADR-0034 A1.2(10)** — revision 6 corrected the walk's direction, its single
  useful case and its criterion, and deleted the rule itself, leaving the
  obligation only in an acceptance item, which §11.1 ranks below the ADR. Both
  became moot at attempt 6.
- **ADR-0034 A1.4(I)** — the phase walk was withdrawn in revision 7.
- **ADR-0055 A1** — the guard-shape match was *C-5 of attempt 5, re-stated at
  attempt 6*; the deliberate absence of a call-site clause was *C-1 of attempt
  5*; and the two-spellings drift was caught against *ADR-0034 A1 revision 5*.

## What the seven rounds are worth remembering for

The direction was endorsed at **every** attempt. What failed, seven times, was
the *text*: each revision repaired the last round's findings and introduced its
own, until attempt 7 was the first where the repairs held. The pattern across
attempts 2–5 is one thing — **claims made from a document, a grep or a review
rather than from the artefact** — and it is the same pattern the release
document records twelve times over.
