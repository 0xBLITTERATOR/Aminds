# R0020 — Release-Specific Documentation

R0020 introduces **no new ADR** — the 15th consecutive Release
reaching this determination (after R0006 through R0019), reasoned
fresh against Manifest §7.5's actual bar. This Release deserves the
most careful re-derivation of that determination since EOR.L's own
role-reversal (R0017), because it introduces two facts that, read
quickly, could look like architectural boundary changes but on closer
examination are not.

## Fact 1: `handle_bra` calls `am_memory_read16` itself

Every prior instruction handler either ignored the `memory` parameter
entirely (register-only Dn,Dn operations) or was never given a reason
to use it. `handle_bra` is the first to call `am_memory_read16`
itself, for its own conditional extension-word read.

Does this violate ADR-0005 ("CPU-to-Memory Interaction — Direct Call,
Not a Machine Bus")? Re-read precisely: ADR-0005's actual concern is
**which subsystem** talks to Memory - it exists to answer "does the
CPU reach Memory directly, or through a mediating Machine Bus,"
resolved as "directly, for as long as CPU is Memory's only real
caller." A handler function is CPU-subsystem code; it calling
Memory's own public accessor (`am_memory_read16`, the exact same
function `am_cpu_execute_instruction` already calls for the opcode
fetch) is the identical boundary ADR-0005 already drew, now exercised
from a second call site within that same subsystem. ADR-0005 never
promised "Memory's accessor is called from exactly one place in the
codebase" - it promised "Memory is only ever called by CPU, not
mediated by a bus." That promise holds unchanged.

`am_cpu_execute_instruction`'s own doc comment previously said "still
exactly one caller," which - read literally, now that a second call
site exists - would be imprecise. This Release corrects that phrasing
to state the actual invariant precisely: one caller *subsystem* (CPU),
not one caller *call site*. This is the same kind of precise
self-correction R0017 applied to R0016's own imprecise "CMPM's
territory" framing - catching an inherited claim before it hardens
into something no longer quite true, not leaving it to accumulate
drift.

## Fact 2: `cpu->pc` is set to a computed value, not incremented by a
fixed constant

Every handler R0004-R0019 ends with `cpu->pc += 2u` (or, for the rare
case with real extension words like EXT... actually none of those had
extension words either - every prior instruction really was exactly
one word). `handle_bra` instead computes `cpu->pc = base +
displacement`.

Does this change `am_cpu_execute_instruction`'s own contract? Re-read
its own doc comment (corrected further in this Release, see
`am_cpu.h`): it "fetches, decodes, performs the documented effect, and
advances `cpu->pc` past the opcode word (and any extension words that
specific instruction consumes)." The word "advances" was never
architecturally defined as "adds a compile-time-known constant" - that
was simply true of every instruction implemented so far, an
*empirical* fact about R0004-R0019's own content, not a *promised*
constraint on `am_cpu_execute_instruction` itself. BRA's own
documented effect, per the MC68000 Programmer's Reference Manual, IS
"set pc to a computed branch target" - `am_cpu_execute_instruction`
performing "the documented effect" for BRA correctly means computing
that target, exactly as it correctly means "add the two operands" for
ADD.L. No contract changed; a new *instruction* with a different
*documented effect* was added, which is precisely what every prior
Release has also done.

## Neither fact touches ADR-0006 or state ownership

`am_cpu_execute_instruction` remains individually, host-test-invoked
only - not wired into `am_machine_step` (ADR-0006 unchanged, 18th
consecutive Release re-verifying `am_machine.c`/`am_machine.h`'s empty
git diff). `cpu->pc` remains a field CPU's own code reads and writes
(Manifest Sec 15.6) - `handle_bra` writing to it is the same ownership
every prior handler already exercised, just computing a more
interesting new value.

See `specs/bra_semantics.md` for the full instruction-semantics
treatment, including the encoding, the base-address rule (verified via
direct fetch, not assumed), and the displacement boundary analysis.
