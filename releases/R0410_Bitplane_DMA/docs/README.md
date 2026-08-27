# R0410 docs — what is in this folder

This release's architecture is **ADR-0026, bitplane DMA: the fetch
engine and the threaded storage path**
(`/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md`), which
reached Gate 2 in **four attempts** and is recorded here in all four.
`gate2_review_attempt1.md` returned **FAIL** on six blockers, the
sharpest being the milestone's sixth completeness erratum — the register
sweep's counts published and its nodes unread, which had hidden
node0092's *hardware* DDF mask and node0085's *hardware* clamp (the
latter also bounding a denial loop revision 1 had left unbounded) —
together with a DDF rule that failed its own hires anchor, two
unthreaded public bus entry points, and an unmasked 18-bit pointer.
`gate2_review_attempt2.md` returned **FAIL** on three more, each inside
a revision-1 repair: the substituted 8-CCK block rule under-fetched
every hires window whose span was ≡ 4 mod 8 (including the AHRM's own
hires-scroll case), the caller enumeration missed the stopped-CPU
`am_bus_elapse` site, and the fetch/sprite cross-check's "2-to-1" was a
false majority over a structural constraint.
`gate2_review_attempt3.md` returned **FAIL** on three
artifact-consistency blockers while declaring the physics closed in the
reviewer's own words — the DDF rule "algebraically identical to F-BP2's
own printed relations", and "the architecture (D1-D7) has not moved
across three attempts". `gate2_review_attempt4.md` returned **PASS WITH
CONDITIONS** ("the physics did not move, the architecture did not
move"), ten conditions, all applied as revision 4.
`bitplane_dma_design.md` is the design at revision 4 and
`research_bitplane_dma_ground_truth.md` the record F-BP1…F-BP13, with
its own erratum on it and with **SRC-1** — the SouRce Conflict
namespace, coined at this release for a discrepancy *between* primary
statements — recorded in place of the retracted majority. **Gate 3 ran
on Opus per the Gate Model Policy's rule 13**, the escalation ADR-0026's
own header records ("the bus API changes shape and the hottest loop
gains real work"); its results, its attributed casualty sweep, its
sixteen mutation checks and its ten rule-14 items are in
`../host/validation_report.md`, with the suite-to-spec map in
`../tests/README.md`. ADR-0026's status is *Accepted subject to
ratification*; ratification is Francesco's, and nothing in Gate 3
presumes it.
