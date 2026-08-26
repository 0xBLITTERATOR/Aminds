# R0406 docs

**No new ADR.** R0406 implements ADR-0022 revision 2 (*The 8520 CIA
pair*, Accepted subject to re-ratification) exactly as written, and
amends nothing: the seven decisions, the fourteen revision-2 conditions
and the ten Gate 2 re-attempt conditions all arrive as code at the
sites `../specs/cia_implementation.md` binds them to. The governing
architecture therefore lives where it already lived —
`docs/adr/0022-cia-8520-pair.md` and the frozen design document
`../../R0405_CIA_Architecture/docs/cia_architecture.md` — and this
release's own Gate 2 need is discharged by inheriting R0405's
two-attempt review (the rule-10 extension ADR-0022's header records for
Francesco's approval), so there is no second review to archive here.
Host validation evidence is in `../host/validation_report.md`; the
Bare-Metal Target Validation this release will eventually need is
*named* there and deliberately not performed — that step is Francesco's
alone.
