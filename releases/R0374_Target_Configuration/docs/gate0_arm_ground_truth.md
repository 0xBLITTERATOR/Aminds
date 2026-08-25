# R0374 — Gate 0: the ARM architectural claim, verified

The campaign brief §3.2 makes one claim that R0374's entire shape rests
on, and explicitly flags it as *"recalled architecture offered as a
lead, not a verified finding"*, with the instruction: establish it from
the ARM Architecture Reference Manual and quote it — and **if the ARM
ARM contradicts it, stop and hand off.**

## The claim under test

> On AArch64, when the MMU is disabled at EL1, data accesses are treated
> as Device-nGnRnE. `SCTLR_EL1.C` has no effect, because no translation
> declares any region Normal cacheable. **Enabling the data cache
> therefore *is* the page-table work.**

## Verdict: **CONFIRMED.** It does not contradict; it states it.

Source: **Arm, *"Learn the architecture — AArch64 memory attributes and
properties"*, version 2.0 (2022-12-22)** — an Arm-published document,
verbatim:

> *"When the MMU is disabled, all memory accesses are treated as
> Device-nGnRnE memory type."*

> *"The data cache has no effect when the MMU is disabled."*

> *"Device-nGnRnE: No Gathering, No Reordering, No Early Write
> Acknowledgement. Suitable for memory-mapped I/O."*

The second sentence is the load-bearing one and it is more direct than
the brief's own phrasing. There is no cheaper way to cache the machine
model's 1,310,912-byte working set: **the page tables are not an
optimisation on top of enabling the cache, they are the mechanism by
which the cache becomes reachable at all.** R0374 targets the final
configuration for that reason and not for tidiness.

## One nuance, recorded rather than smoothed over

Sources differ on **instruction** fetches with the MMU off:

- The Arm guide above says *all* memory accesses become Device-nGnRnE.
- Secondary material citing **ARM DDI 0487G.a** states that with
  `SCTLR_EL1.M == 0` and `SCTLR_EL1.I == 1`, instruction fetches are to
  Normal Cacheable, Inner and Outer Read-Allocate memory.

**This does not affect the claim under test**, which is about *data*
accesses and the *data* cache — the 1.31 MB structure R0374 exists to
make cacheable. It is recorded because the campaign says to record what
is uncertain rather than to present a clean story.

It also has no consequence for the design: R0374 enables the MMU, so
both attributes come from the translation tables regardless of what the
MMU-off behaviour would have been.

## §6.3 PROPOSAL FOR FRANCESCO — an ARM source in Manifest §4.3.1

The brief §3.2 identifies this and instructs: *"Propose the addition; do
not quietly rely on a source the Manifest does not recognise."*

**The situation.** Manifest §4.3.1, Authorized Technical Ground Truth,
names the *Amiga Hardware Reference Manual*, the *ROM Kernel Reference
Manuals*, and the *MC68000 Programmer's Reference Manual*. All three
describe the machine being reconstructed. **None describes the machine
it is reconstructed on.**

For 373 releases that gap was invisible, because `src/machine` is
platform-independent by construction and every question was an Amiga
question. R0374 is the first release whose correctness depends on a
statement about AArch64.

**The proposal.** Add to §4.3.1, as Authorized Technical Ground Truth
for **host-platform questions only**:

- ***Arm Architecture Reference Manual for A-profile architecture***
  (ARM DDI 0487), and
- the ***BCM2711 ARM Peripherals*** datasheet for the Raspberry Pi 4's
  own peripheral behaviour.

**Scope boundary, stated so the addition cannot drift.** An ARM source
answers questions about the *host*: exception levels, translation
tables, memory attributes, caches, the generic timer, peripheral
registers. It has **no authority whatsoever** over Amiga or MC68000
behaviour, where §4.3.1's existing three sources remain sole authority
and this campaign's §7 zero-diff makes the point moot anyway.

**What ratification commits you to.** Recognising that a reconstruction
platform needs its own ground truth, and that host-platform claims must
be cited rather than recalled — the same discipline §6.4 already imposes
on Amiga claims. It does not widen what may be changed; `src/machine`
stays governed exactly as before.

**Interim handling, declared rather than assumed.** Until you rule, this
release cites the Arm document above **explicitly and by name**, and
records that it is not yet a §4.3.1 source. That is the same "Accepted
subject to ratification" pattern ADR-0015, ADR-0016 and ADR-0017 used.
It is not a quiet reliance: it is written here, in the release document,
and in the validation report.
