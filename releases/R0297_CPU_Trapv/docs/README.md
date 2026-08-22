# R0297 — Release-Specific Documentation

R0297 introduces **no new ADR**. One more `k_opcode_table` row,
reusing `am_cpu_raise_exception` and TRAP's own already-established
"push the next instruction" convention verbatim.

## A conditional trap is architecturally simpler than it might look

TRAPV's own only genuine decision point is a single flag test:
everything downstream of "V is set" is byte-for-byte identical to
what TRAP #n already does. The temptation with an instruction this
small is to under-test it - this Release resists that by verifying
BOTH branches with equal rigor: the V-clear path gets its own
dedicated test proving the stack pointer is untouched (not just that
`pc` advances correctly, which alone would not catch a bug that wrote
a spurious frame anyway), and the V-set path gets a test that reads
back the ACTUAL pushed frame bytes rather than only checking the
final `pc`/`sr` - the same "verify the actual memory contents, not
just the visible side effect" discipline this codebase has applied
consistently since its earliest Releases.

## Correcting a doc-comment inaccuracy discovered mid-Gate-0

While selecting this Release's own canary-opcode replacement (per the
now-familiar R0018/R0280/R0294/R0295/R0296 pattern), R0296's own doc
comment for `AM_CPU_OPCODE_RTR_MASK` was found to overstate its case:
it claimed TRAPV was "the last fixed-value opcode" remaining in the
`0x4E70`-`0x4E77` reserved sub-range, when in fact `RESET` (`0x4E70`)
and `STOP` (`0x4E72`) both remain genuinely unimplemented. This
Release corrects that claim directly in `am_cpu.h` rather than
silently working around it or leaving it to confuse a future reader -
the same "don't let a small inaccuracy compound" discipline this
codebase applies to test-file corrections, applied here to a doc
comment instead.

See `specs/trapv_semantics.md` for the full instruction-semantics
treatment, including the TRAP/TRAPV/ILLEGAL comparison table.
