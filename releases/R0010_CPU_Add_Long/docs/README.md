# R0010 — Release-Specific Documentation

R0010 introduces **no new ADR** — the 5th consecutive Release reaching
this determination (after R0006, R0007, R0008, R0009), each reasoned
fresh against Manifest §7.5's actual bar rather than assumed from
precedent.

The dispatch mechanism (ADR-0007) is untouched: one more row,
mechanically the same "N+1th row" every Release since R0005 has added.
What's new in R0010 is the CCR computation logic inside the handler
body — real signed-overflow and unsigned-carry bit-tricks, instead of
every prior handler's unconditional clear. This is instruction
semantics (documented in `specs/add_semantics.md`), not a
dispatch-mechanism or module-boundary change: no existing architectural
boundary moves. ADR-0005 (CPU↔Memory direct call) is unaffected — ADD.L
Dn,Dn touches no memory. ADR-0006 (execution stays a CPU-local
primitive) is unaffected. State ownership (Manifest Sec 15.6) is
unaffected — both operands and the result stay inside `am_cpu_t`.

## Why the overflow/carry logic is not factored into a shared helper

`set_nz_flags` was factored out once MOVEQ (R0005) needed it — a
second caller justified the extraction. ADD.L Dn,Dn's V/C computation
has exactly one caller so far (`handle_add_l_dn_dn` itself); factoring
it into a shared helper now would be speculative surface ahead of need
(Manifest Sec 4.6). This becomes a live question when R0011's SUB.L is
planned: SUB's overflow/carry logic is the mirror image of ADD's, not
identical (subtraction overflow occurs when operands have *different*
signs and the result's sign differs from the minuend's; carry/borrow
inverts too) — whether it turns out to share enough structure to
justify a common helper, or is different enough to stay separate, is a
decision for that Release, not a default assumed here.

## AM_CPU_SR_X

Defined for the first time this Release (bit 4, `0x0010`) — see the
now-updated standing comment in `am_cpu.h`'s CCR bit-mask block, which
had explicitly deferred this since R0003. R0010 is the Release that
decodes an instruction reading or writing it, exactly as that comment
anticipated.

See `specs/add_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the CCR bit-tricks with
hand-verified boundary values, and the "no MOVEA-style adjacency here"
structural argument (a real fact about ADD's opmode field, stated as a
positive claim and backed by a dedicated regression test, not left as
an unstated assumption).
