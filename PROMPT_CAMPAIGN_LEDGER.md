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

*(not yet executed)*

---

## Prompt 04 — Roadmap v1.4

*(not yet executed)*

---

## Prompt 05 — Pending Decisions

*(not yet executed)*

---

## Prompt 06 — R0403 Blind Review, Multi-Core Architecture

*(not yet executed — requires Aminds_Bare-Metal_Multi-Core_Exec_v1.3.md
committed to the repository first; artifact SHA-256 recorded by the
reviewer)*

---

## Cross-references

*Lines added when a later prompt closes, changes or contradicts an
earlier prompt's item. Empty until that happens.*

---

## Campaign close-out

*Written only after all six blocks exist. Must state: total ledger
rows enumerated (37), total DONE, and the full list of everything not
DONE with its trigger — so that the list can be carried into whatever state file
is active at that point (Custom Chipset milestone state, most likely).*
