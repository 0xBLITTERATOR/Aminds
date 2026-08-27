# R0408 docs — what is in this folder

This release's architecture is **ADR-0024, E-synchronized CIA access**
(`/home/francesco/projects/Aminds/docs/adr/0024-e-synchronized-access.md`),
which reached Gate 2 in **two attempts** and is recorded here in both:
`gate2_review_attempt1.md` returned **FAIL** on five blockers — the
missing Gate 1 artifacts, the wrong ADR named as amended, Appendix B
left unconsulted while sitting in the cached PDF as five *scanned*
pages invisible to the text layer, a transfer point silently moved 5..9
CCK from its historical instant, and a convention justified by a false
equivalence claim — and `gate2_review_attempt2.md` returned **PASS WITH
CONDITIONS** on revision 2, after this session wrote the pure-Python
CCITT G4 decoder kept here as `g4dec.py` and read all five Appendix B
pages, adding findings F-ES2…F-ES6 to `research_e_synchronized_access.md`
(the printed 19-clock worst case, the latch instant, and the IACK
cycle's own E-synchronization). All twenty-one conditions across the
two attempts are applied; `e_synchronized_access_design.md` is the
design at revision 2. **Gate 3 ran on Opus per the Gate Model Policy's
rule 13** — the bus-timing-path escalation ADR-0024's own header
records — and its results are in `../host/validation_report.md`, with
the suite-to-spec map in `../tests/README.md`. ADR-0024's status is
*Accepted subject to ratification*; ratification is Francesco's, and
nothing in Gate 3 presumes it.
