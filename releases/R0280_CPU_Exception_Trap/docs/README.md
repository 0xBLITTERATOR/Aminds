# R0280 — Release-Specific Documentation

R0280 introduces **no new ADR**. TRAP is a named, anticipated
extension of ADR-0009's own `am_cpu_raise_exception` primitive
(R0279), not a new architectural boundary — the same reasoning every
Release from R0124 through R0278 applied to prior addressing-mode/
mnemonic extensions, resumed here after R0279's own single exception
(the first new ADR since R0123).

## Why TRAP specifically, and why first among ADR-0009's four candidates

ADR-0009's own Future Implications section named four candidates:
TRAP, Privilege Violation, Address Error, Interrupts/autovectoring.
TRAP was chosen first because it is structurally the smallest -
reusing `am_cpu_raise_exception` completely unchanged, requiring no
new privilege-checking machinery (Privilege Violation), no new
alignment-checking machinery (Address Error), and no machine-wide
timing model (Interrupts). The other three each remain genuinely
larger, independently-scoped pieces of work, correctly deferred to
their own future Gate 0s.

## Why TRAP's pc-advance direction differs from ILLEGAL's, and why that risk needed a dedicated test

`ILLEGAL` never advances `pc` before calling `am_cpu_raise_exception`,
since it conceptually never completes. `TRAP` always completes
normally, so the correct pushed address is the NEXT instruction's
own, not TRAP's own. This required `handle_trap` to temporarily
mutate `cpu->pc` before the call - the first time any handler built
on top of `am_cpu_raise_exception` needed to pre-mutate `cpu` before
calling it. Getting the failure-path rollback wrong here would not
crash or fail loudly: it would leave a stale, silently-advanced `pc`
behind after a failed TRAP, corrupting the NEXT fetch instead of this
one. `test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_
failure` exists specifically to catch this - the same "a subtle
correctness risk deserves its own named test, not just a note in a
doc comment" discipline this codebase has applied since ADD's own
overflow-boundary tests.

## The canary-opcode correction, and why it was planned rather than reactive

Making `TRAP #0` real necessarily invalidates its own prior role as
the "legally-defined-but-undecoded" canary in two pre-existing test
files. A proactive grep for `0x4E4` across the ENTIRE header/source/
test tree, run BEFORE any handler code was written, surfaced both
sites in advance - `test_cpu_instruction_cycle.c` (R0004, itself
already once corrected from RTS to TRAP #0 at R0022) and
`test_cpu_exception.c` (R0279). `NBCD Dn` (`0x4800`) was chosen as
the replacement after a second grep confirmed it is still entirely
unimplemented. Both corrections shipped in this same Release, both
re-verified passing - this is the third instance of this specific
kind of correction in this codebase's history (after R0018's own
EOR.B cross-mnemonic correction and R0022's own RTS-to-TRAP-#0 move),
and worth flagging explicitly: any future Release that finally
implements NBCD will need to move this canary role again, a fact
noted in this Release's own Section 15 ("Next Release") so it is not
rediscovered by surprise.

See `specs/trap_semantics.md` for the full instruction-semantics
treatment.
