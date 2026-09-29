# R0502 — The disposition sweep: every v1.x release read and dispositioned for the Frozen Reference

**OPENED 2026-09-29** as the first release of the **Frozen Reference** milestone
(Roadmap v2.0 §9B, step (1)), the day Manifest v2.0 / Roadmap v2.0 were
ratified. Under Manifest §28.3 by the precedent of R0400 and R0455: a
documentary release, no `src/` change, every defect in the documents a
reader opens first. **Owner:** the Frozen Reference milestone. **Model in
force:** Fable (rule 14; main session throughout — a proven-pattern
documentary release, no escalation).

## Gate 0 — what the sweep found

**Method.** Every `releases/RNNNN_*/` folder (501, R0001–R0502) was read by
`tests/host/sweep_release_status.sh`: the Release Document at the folder root
is searched for the project's own disposition words (`FROZEN`, `SHIPPED`,
`ABANDONED`, `RETIRED`, `RELEASE CLOSED`, `MERGED <year>`, `Gate 5 (merge)
done`, `RESEARCH RECORD`). The table is `docs/sweep_table.md`. Where the
marker sits after line 15 the line was read by eye: 28 such documents, every
one a freeze heading or status line (`## FROZEN — Gate 5`, `## Status —
FROZEN`, `**FROZEN 2026-09-…**`), except R0498's, which matched a table cell
(*"the demo on the SHIPPED code"*) and is treated below as unfrozen. The
ledgers' status cells were **not** used as evidence — the reason this step
exists is that a list written from them named four frozen releases as open.

**Result before repair: 483 dispositioned, 18 not.** The 18, each read in
its own document and, where that was stale, in the milestone ledger that
recorded its freeze and in `git`:

| release | what its document said | what the record shows | disposition |
|---|---|---|---|
| R0354 | *DESIGN — Gate 2 in progress* | ADR-0016 ratified 2026-08-24, implemented R0355–R0358 | FROZEN (design release) — dated note |
| R0405 | *OPEN, at Gate 2 (re-attempt)* | its own §2: PASS WITH CONDITIONS applied, *frozen per ADR-0021's precedent*; ADR-0022 rev 2 re-ratified | FROZEN — dated note |
| R0415 | no Release Document | research record in `docs/`; R0421 superseded its V1 | RESEARCH RECORD — one-page document written |
| R0421 | *research/evaluation record* | Roadmap §6 shape | RESEARCH RECORD — dated note |
| R0447 | *RELEASE CLOSED*, Gate 5 (merge) done | matches the sweep once `RELEASE CLOSED` is a marker | FROZEN 2026-09-09 (as recorded) |
| R0453 | *MERGED 2026-09-10* | HISTORICAL_BOOT :396; R0449 frozen 2026-09-11 | FROZEN (as recorded) |
| R0457 | *Gate 5 on merge* | merged `bfb4a180`; HISTORICAL_BOOT :401 FROZEN 2026-09-11 | FROZEN — dated note |
| R0460 | no status line | HISTORICAL_BOOT :404 FROZEN 2026-09-12 (`19d2367b`) | FROZEN — dated note |
| R0472 | OPEN, Gate 3 done | Gate 4 is a board sitting with a USB gamepad — Francesco's | **CARRIED OPEN** (`tests/host/carried.txt`) |
| R0477 | *OPENED and IMPLEMENTED* | Release build rc=0; commit `60afb158` | FROZEN — block written |
| R0478 | *OPENED and IMPLEMENTED* | every bench image since 2026-09-21 | FROZEN — block written |
| R0480 | **no Release Document** | Gate 0 record, spec, test, ADR-0059 A2 ratified, A2-W2 discharged on the board 2026-09-21 | FROZEN — document reconstructed |
| R0481 | *OPENED and IMPLEMENTED* | host bit-identical; board 2026-09-22; **benchmark 1 not met — recorded as missed** | FROZEN — block written |
| R0482 | *OPENED and IMPLEMENTED* | board 2026-09-22: benchmark 2 met from the second commit | FROZEN — block written |
| R0483 | *OPENED and IMPLEMENTED* | `r0484-bench` PASS 2026-09-22 | FROZEN — block written |
| R0484 | *OPENED and IMPLEMENTED* | `r0484-bench` captures 2–3, heavy phase 98; benchmark 1 not met — recorded | FROZEN — block written |
| R0495 | *OPENED* (investigation) | ADR-0036 A2 ratified 2026-09-23, implemented by R0496 | FROZEN — block written |
| R0496–R0498 | Gate 5 sections say *after the board: freeze* | frozen in the register and commit `d077e3a4`, 2026-09-24 — **the blocks were never written into the documents** | FROZEN 2026-09-24 — blocks written |

**Three findings about the record itself**, recorded because they are the
kind of thing the Reference must not inherit silently: (1) a release
(R0480) shipped, was board-validated and had its amendment ratified without
a Release Document ever being written; (2) three releases were declared
frozen in a commit message and the register but not in their own documents;
(3) two releases (R0481, R0484) were opened against a benchmark they did
not meet, and neither document said so in a freeze block — both now record
the criterion as missed, which is what Manifest §28 asks.

**The register.** `PLATFORM_INPUT_MILESTONE_STATE.md`'s register — which
carries every earlier milestone's open rows — was read row by row for the
rows that are *actions* rather than conventions, disclosures or invariants.
The disposition of each is in `FROZEN_REFERENCE_MILESTONE_STATE.md`; the
rest of that register becomes, unchanged and in place, **the Reference's
residual register**: its owners and triggers stand, and a trigger that fires
opens a step-(2) release against ground truth.

**The ADRs.** Step (1) also asks that the ADRs specifying per-slot behaviour
be disposed of as Reference-only or superseded. Every ADR was classified by
its decision text: `docs/adr/REFERENCE_SCOPE.md` — **none superseded, ten
Reference-only, the rest carried whole or in their semantics** — proposed to
Francesco as one ratification item. No ADR's text or status is touched.

## Gate 1 — the specification of the edits

- A frozen document with a stale or missing status line receives **one dated
  note under its title** and nothing else (§36.2; R0455's precedent).
- A release implemented and validated but never frozen receives **a `Gate 5 —
  FROZEN` block appended**, §32 item by item, every claim with its source
  (its own tables, a register row, a commit), the freeze dated to its
  evidence where the freeze had already been declared (R0496–R0498) and to
  today where it had not; a criterion missed is written as missed.
- A folder without a Release Document receives one: a one-page record for a
  research pass (R0415); a reconstruction with a named source per statement
  for a shipped release (R0480).
- `tests/host/sweep_release_status.sh` is the acceptance test: it must find a
  disposition for every folder, `carried.txt` naming the releases carried
  open with the reason in this document.

## Gate 2

Proven pattern (R0400, R0455): reviewed on the main session against Gate 1.
Two checks made deliberately: no dated note alters a frozen decision; no
freeze block claims a board result that the register does not record with a
date and an image name.

## Gate 3

Applied as specified: five dated notes; ten freeze blocks; two documents;
the scope index; the script and `carried.txt`.

## Gate 4

`tests/host/sweep_release_status.sh` → `docs/sweep_table.md`. The result is
appended below by the run itself.

**Result (2026-09-29):** `releases=501 with-marker=500 carried=1 undispositioned=0 rc=0`
— every folder has a Release Document and a disposition; R0472 alone is
carried open, on record. (This document's own row matches on the word
inside its tables; it becomes true at the block below.)

## Gate 5 — FROZEN 2026-09-29

§32.1: every v1.x release dispositioned (the milestone's step (1), first
half — the ADR-refusal scope was closed by Francesco's ruling the same day,
and the per-slot ADRs are classified in `docs/adr/REFERENCE_SCOPE.md`,
proposed). §32.2: no code; no frozen decision altered; every edit dated and
attributed to this release. §32.3: the sweep script green; bare-metal not
applicable. §32.4: this document, `docs/sweep_table.md`, the scope index.
**Known limitations:** R0472 stays open until Francesco sits its Gate 4 (a
USB gamepad on the board) or decides otherwise; the scope index is proposed,
not ratified; `carried.txt` must be emptied before the Reference is named
(Roadmap §9B acceptance: *no open v1.x release*).
