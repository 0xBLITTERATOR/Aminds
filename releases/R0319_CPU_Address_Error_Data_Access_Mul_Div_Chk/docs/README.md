# R0319 — Release-Specific Documentation

R0319 introduces **no new ADR** - reuses ADR-0011 unchanged.

## The first slice to test interaction with a DIFFERENT exception

Every prior slice's own test suite only had to confirm the DATA-access
trap itself worked correctly, since none of the earlier mnemonics'
own handlers could raise a different CPU exception after their own
read succeeded. CHK breaks that pattern: it has its own separate
bounds-violation trap (vector 6, from R0298/R0299). This Release's own
test suite therefore includes the first "does the NEW trap correctly
preempt an EXISTING trap" test in the campaign - not because the
wrapper mechanism itself needed anything new, but because CHK is the
first mnemonic converted so far where getting this ordering wrong
would have been observable (a spurious vector-6 trap on an odd
address, when vector 3 is the only fault that occurred). Confirming
this explicitly, rather than assuming the early-return structure
handles it correctly by construction, matches this project's own
"verify what actually changed, don't assume" discipline.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11.

See `specs/data_access_alignment_semantics.md` for the full CHK
two-trap-ordering argument.
