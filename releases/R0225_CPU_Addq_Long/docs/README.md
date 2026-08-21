# R0225 — Release-Specific Documentation

R0225 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: one more row, mechanically the same "N+1th row" every
Release since R0005 has added. What's new in R0225 is the quick-data
field extraction inside the handler body (`(((opcode >> 9) - 1) & 7) +
1`) — instruction semantics (documented in `specs/addq_semantics.md`),
not a dispatch-mechanism or module-boundary change: no existing
architectural boundary moves. ADR-0005 (CPU↔Memory direct call) is
unaffected — ADDQ.L #<data>,Dn touches no memory. ADR-0006 (execution
stays a CPU-local primitive) is unaffected. State ownership (Manifest
Sec 15.6) is unaffected — both the quick-data operand and the result
stay inside `am_cpu_t`.

## Why the CCR logic reuses R0010's own formula directly, not a shared helper

`handle_add_l_dn_dn`'s own V/C/X computation has exactly one caller so
far even after this Release (it is inlined into `handle_addq_l_dn`,
not called as a function) — factoring it into a shared helper now
would be speculative surface ahead of need (Manifest Sec 4.6), the
same reasoning R0010's own docs applied to its own V/C logic. This
becomes a live question once a third caller (e.g. SUBQ.L, or a future
ADD.L `<ea>` write-direction handler needing the identical formula)
makes the duplication's cost concrete rather than hypothetical.

## Why ADDQ-to-An is excluded rather than implemented alongside

This project has a consistent, established posture toward
address-register-destination arithmetic/move forms: MOVEA (R0008/
R0009) and ADDA (R0010) were both excluded via their own MASK's mode-
field fix, and left as a tracked, not-yet-implemented Known
Architectural Gap rather than folded into the same handler as their
Dn-destination sibling. ADDQ's own "ADDQ to An" form (mode 001,
word/long only, no CCR effect) is a third instance of the exact same
shape - genuinely new in the sense that no prior Release had
implemented ANY address-register-destination arithmetic form yet, so
whichever future Release takes this up will be the first to actually
write a flag-untouched code path, not merely exclude one.

See `specs/addq_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the CCR bit-tricks, and
the genuinely new "V and C can never both be set" structural finding,
proven by a dedicated boundary-sweep regression test rather than left
as an unstated assumption.
