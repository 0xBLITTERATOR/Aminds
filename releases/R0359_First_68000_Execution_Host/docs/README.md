# R0359 — Release-Specific Documentation

The first time this project's CPU executed code it did not write.

## The channel decision, and why it was not close

The request offered TRAP-hostcall or intercepted-MMIO and asked for an
explicit decision. Once the codebase is in front of you the choice
makes itself: the TRAP route needs **zero changes inside
src/machine**. The guest executes a genuine `TRAP #15` — frame pushed
through the timed bus, vector fetched at $BC, handler entered, `RTE`
returning — and the host runner, which is validation machinery living
outside the machine model (Manifest Sec 15.7), notices the handler
stub and performs the I/O. The MMIO route would have required either a
reserved address in the map ratified four Releases ago, or an
accessor-level intercept that bypasses the model for exactly the
accesses under test. One of those is a compatibility hack under
Sec 7.2; the other weakens the validation it claims to perform.

The bonus was not planned but is worth recording: because every
printed character is a real exception round-trip, the suite performed
roughly fifteen thousand TRAP entries and RTE returns. The exception
mechanism got a heavier workout from printing than from any test
written to exercise it.

## What the first binary found in ten minutes

The static decode audit — run before the first execution, comparing
every opcode word objdump produced against the 1,165-row dispatch
table — reported 46 undecoded instructions across 23 distinct opcodes.
Not exotic ones: `MOVE.L An,Dn`, `MOVE.L #imm,-(SP)`, `CMP.L An,Dn`.
The everyday vocabulary of compiled code, in a milestone declared
complete after 300+ Releases of disciplined hand-written testing.

That gap is not a failure of the discipline; it is a demonstration of
what the discipline structurally cannot reach. Hand-written tests
explore the matrix a human enumerates — one addressing mode at a time,
against a data register. Compilers use the other quadrant. R0360 was
opened, implemented and frozen against exactly the forms observed, and
this Release resumed on the same unmodified binaries, which then
audited to zero.

**The lesson for the roadmap**: real binaries are not a milestone
victory lap, they are a coverage instrument no amount of internal
testing substitutes for. The earlier they run, the cheaper the gaps
they find.

## Boot, exactly as the hardware does it

The runner does not poke pc and ssp. It builds an 8-byte ROM image
holding the SSP/PC pair, calls `am_machine_reset`, and lets the CPU
fetch its own vectors at $0/$4 through the reset overlay (R0357) on
the timed bus — the historical sequence, ending at cck 20 — then
clears the overlay the way software does. The guest's first
instruction is fetched from chip RAM by a CPU that booted itself.
