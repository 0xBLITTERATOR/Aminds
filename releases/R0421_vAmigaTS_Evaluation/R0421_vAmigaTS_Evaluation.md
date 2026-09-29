# R0421 — vAmigaTS Licence Re-evaluation and Adoption Decision

> *(R0502, 2026-09-29 — the Frozen Reference disposition sweep, Roadmap v2.0 §9B step (1): **RESEARCH RECORD** (Roadmap §6 shape — no Gates, no Freeze), closed as written; it supersedes R0415's V1 finding under §11.2. **Disposition: closed research record.** No other line is edited.)*

**Status:** research/evaluation record (Roadmap §6 shape — no Gates,
no Freeze in the acceptance-test sense; it changes a recorded decision
and hands Francesco a recommendation). **Date:** 2026-09-02. Opened by
Francesco's instruction after Dirk Hoffmann added a licence to
vAmigaTS and replied to Francesco personally.

## Why this release exists

R0415 evaluated vAmigaTS as an external oracle and found **one
blocker: V1 — licence ABSENT** ("no LICENSE/COPYING file anywhere...
Blocking for anything beyond private, non-redistributed evaluation").
Everything else in R0415's assessment — extractability, the Kickstart
dependence, the screen-image verdict mechanism, the earliest-useful
staging — was substantive and stands unchanged. R0415 is frozen; its
V1 finding is **superseded here, not edited** (§11.2).

## The finding: the blocker is cleared, and the licence is AGPL-3.0

Hoffmann added a licence, verified live against the repository on
2026-09-02 (the clone in evidence at R0415 predates it):

```
$ curl -s .../repos/dirkwhoffmann/vAmigaTS | jq '.license.spdx_id'
"AGPL-3.0"
$ curl -s .../vAmigaTS/master/LICENSE | head -1
                    GNU AFFERO GENERAL PUBLIC LICENSE
```

**A correction worth stating plainly: the repository is AGPL-3.0, not
GPL-3.0.** Hoffmann's email to Francesco said GPL-3.0; the file he
committed is the GNU **Affero** GPL v3, and GitHub's own SPDX
detection agrees. The two carry the §13 *Remote Network Interaction*
clause difference. This is very likely an honest slip on his part, and
worth mentioning to him if Francesco replies — the distinction may
matter more to Hoffmann's own project than to ours.

## What AGPL-3.0 changes, and what it does not, for Aminds

- **RUNNING vAmigaTS unmodified against Aminds: no obligation.** AGPL
  §2 grants unlimited permission to run the unmodified program, exactly
  as GPL does. In the **fetch-not-committed** shape (the DiagROM /
  SingleStepTests precedent — a `tools/` script fetches it, it is
  gitignored, never committed, never modified), it does not touch
  Aminds' own licence, which the Manifest §1.9.1 leaves deliberately
  undecided and reserved to Francesco.
- **The EXTRACTION path is the only AGPL-sensitive part.** R0415
  identified early usefulness in extracting a test body — replacing
  StingRay's `ministartup.s` with an Aminds stub and assembling the
  hardware-poke body. That produces a **derivative work of an
  AGPL-3.0 work**. Doing it privately is free; distributing those
  extracted tests would trigger AGPL obligations on them. It does not
  reach Aminds' own emulator source (a separate work), but it touches
  §1.9.1.
  - **AGPL §13** extends obligations to modified versions users
    interact with **over a network**. Aminds is a local bare-metal
    emulator, so §13 almost certainly never triggers — but "almost
    certainly" is a thing to record, not to assume.
  - **Mitigation that sidesteps the whole question:** keep extracted
    tests **out of the repository**, fetched-and-patched at run time by
    a `tools/` script, exactly the fetch-not-committed shape. Nothing
    modified is ever distributed, and §1.9.1 stays free.
- **Hoffmann's "third party" caveat.** He recommends ignoring tests
  labelled "third party" (contributed code he has no written
  permission to sublicense). Verified: they are **two directories,
  both under `Denise/Misc/ThirdParty`, containing ZERO `.s`
  sources** — a one-line path exclusion, at no cost today, and in
  Denise territory Aminds cannot use yet anyway.

## Recommendation (Francesco's decision)

**ADOPT, in the fetch-not-committed shape, staged.** Not a bulk
adoption:

1. **A small pilot as its own future release** — a handful of CIA/TOD
   tests whose verdict is a **COLOR00 write sequence**, which Aminds
   can assert by register-trace **without video** (R0415's V3
   finding). This measures the real **per-test porting cost** on
   genuine cases before any pipeline commitment. If the pilot is
   cheap, scale; if not, one release spent and the answer known.
2. **The full screen-image harness stays gated on Denise + display
   output + disk** (R0415's V4, unchanged) — not near-term.

**Caveat on the numbers, restated from R0415 so it is not lost:** the
COLOR00-writing test COUNT is an *upper bound*, not a usable-test
count — "writes COLOR00" is not "uses COLOR00 as its verdict channel",
and R0415 verified the mechanism on `todbug1.s` only. The pilot exists
precisely to turn that upper bound into a measured cost.

## No new ADR

The adoption shape (fetch-not-committed, gitignored, never modified)
is the SingleStepTests/DiagROM precedent already in force; nothing
here is a new architectural decision. The licence clearance is a
governance fact, and the extraction-stays-out-of-repo rule is the same
no-modified-distribution discipline DiagROM already carries.

## Boundaries reserved to Francesco

- The **licence-path L1-d / §1.9.1** decision remains his; this
  release only shows AGPL-3.0 does not force it in the recommended
  shape.
- **Contact with Hoffmann** (including flagging the GPL-vs-AGPL slip)
  is his personal action, never AI-drafted.
- Opening the **pilot release** is his go/no-go.
