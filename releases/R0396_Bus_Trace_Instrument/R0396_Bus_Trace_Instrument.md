# R0396 — The Bus Trace Instrument

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Delivers:** §5 of the campaign brief.

The brief asks for *"a per-cycle trace plus a divergence comparison
mode, off by default, zero-cost when off."* All four properties are
here, and each one shaped the design rather than being bolted on.

## 1. Why it matters more than it looks

Four hypotheses in this project read *"event-accurate **until bus-trace
evidence exists**"* — **H-2** (where inside an instruction its bus
cycles fall), **H-3** (how long a mis-phased access waits), **H-6** and
**H-7**. Every one of them is a convention adopted because there was no
way to observe the answer.

This is that way. It is also the substrate for the Visual68000-derived
cycle-exact validation Francesco has named as a later goal: comparing a
run against a reference trace is exactly what `am_bus_trace_compare`
does.

## 2. The hook attached where the code said it would

`am_bus_cpu_cycle` has carried this comment since R0352:

> *"Carried, not consulted … Marked used explicitly so that the day a
> trace hook or a region decode arrives, it attaches to parameters that
> are already here rather than to a signature change rippling through
> every accessor."*

That day arrived, and the prediction held: `address` and `is_write`
were already in the signature. **No signature changed anywhere.**

## 3. The four properties

**Off by default.** `am_machine_init` leaves the hook NULL. Every suite
written before this release runs in exactly its old configuration —
`verify` passes unchanged, which is itself the evidence.

**Zero cost when off.** One NULL test on the grant path, perfectly
predicted after the first execution — the shape ADR-0018's index check
already uses. **Measured**, not asserted: `bench_trace_hook_cost`
reports 19.52 ns per bus cycle with tracing off against 20.85 ns with
it on, a delta of +1.34 ns that includes the record write and the drop
path. The off-path branch itself cannot be resolved above the 19.52 ns
of surrounding work, and the benchmark says so rather than claiming a
zero it cannot measure.

**No allocation.** Storage is the caller's, passed at attach.
`check_no_dynamic_allocation.sh`: PASS.

**Divergence comparison.** `am_bus_trace_compare` reports the first
differing record **and names the field**. "Record 4013 differs" is not
something a person can act on; "record 4013, waits" is.

## 4. Three design choices worth the argument

**Waits are recorded per grant, not one record per denied CCK.** The
denial count *is* what H-3 is a hypothesis about — *"how long is the
wait when mis-phased?"* Recording it against the grant that suffered it
answers the question directly and keeps the trace one record per bus
cycle, which is the unit a reference trace speaks in.

**Instruction boundaries are in the stream.** Without them a divergence
report can name a cycle but not the instruction containing it, and
locating a divergence is the entire purpose of a comparison mode.

**A dropped trace is not compared as if complete.** If either trace
dropped records, `compare` reports divergence at the drop point instead
of "identical up to record N". Saying *identical* about a trace that
silently stopped is precisely the failure R0387 found in the vector
runner — so the rule that release wrote (S-5) is applied to this
instrument on the day it is built, rather than years later after it has
misled someone.

The record is **exactly 24 bytes with no implicit padding and an always
zero reserved word**, so two traces compare byte-for-byte meaningfully.
A test asserts the size.

## 5. One thing put right

`cpu_slot_is_eligible` in the bus still spelled the parity rule
locally — after R0395 had introduced
`am_chipset_slot_is_cpu_eligible` *"so the chipset and the bus agree on
one definition instead of each spelling `(cck & 1) == 0`"*. That claim
was false while the local copy stood.

`AM_SLOT_CPU_ELIGIBLE` is now the one definition both use. It is a
**macro** rather than a cross-module call because the bus evaluates it
inside its denial loop — the hottest path in the machine — where a call
per iteration is a real cost on the bare-metal target.

This is completing R0395's stated purpose, not incidental refactoring.

## 6. Result

`verify`: **zero FAIL**, new suite included. MCL68: `ALL_DONE`.
No allocation. No signature changed. Tracing off by default.
