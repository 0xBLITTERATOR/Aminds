# R0409 docs — what is in this folder

This release's architecture is **ADR-0025, the Agnus skeleton**
(`/home/francesco/projects/Aminds/docs/adr/0025-agnus-skeleton.md`),
which reached Gate 2 in **three attempts** and is recorded here in all
three: `gate2_review_attempt1.md` returned **FAIL** — "the decisions are
right and the reasons are invented", six on-topic cached nodes unread
(the completeness family's fourth occurrence, and its first by *reading
selection* rather than fetching), with interpretation I-6's LOF value
reversed to 0 on the sources; `gate2_review_attempt2.md` returned
**FAIL** on the sharpest finding of the milestone, that the
register-sweep corrective revision 2 itself authored **had been written
and not executed** — running it found node00A2, which documents VPOSR's
chip-ID field per profile (PAL $00, NTSC $10) and resolved I-8 outright,
plus node0123/0126 sourcing I-7 and node02CD corroborating LOF's
polarity, recorded as F-AG16…F-AG20 and as a second Gate 0 erratum; and
`gate2_review_attempt3.md` returned **PASS WITH CONDITIONS** on revision
3, the reviewer independently reproducing the sweep's counts (VPOSR 12,
VHPOSR 9, DMACON 25), verifying every addition verbatim, triaging the
remainder itself and finding that nothing left in the cache falsifies a
decided value. All conditions across the three attempts are applied, the
third attempt's verified **by diff** per its own condition 10;
`agnus_skeleton_design.md` is the design at revision 3 and
`research_agnus_ground_truth.md` the record F-AG1…F-AG20 with both
errata on it. The milestone's meta-corrective comes from here: *a
corrective is not applied until it is executed and its execution is
shown.* **Gate 3 ran on Opus per the Gate Model Policy's rule 13** — the
escalation ADR-0025's own header records ("new chipset state and a new
memory attach") — and its results are in `../host/validation_report.md`,
with the suite-to-spec map in `../tests/README.md`. ADR-0025's status is
*Accepted subject to ratification*; ratification is Francesco's, and
nothing in Gate 3 presumes it.
