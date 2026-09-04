# Prompt 2 — Real-time execution has fallen below 1.0×: attribution, and a milestone proposal

**To:** the AI Engineering Partner following the Aminds implementation.
**From:** Francesco.
**Give this prompt only after R0431 is frozen.**
**Vehicle:** a **Research activity** (Roadmap §6 — no Gates, no Freeze, may fail, may be
discarded), producing a dossier and a **proposed Roadmap revision**. It authorises no
implementation.

---

## 1. The measurement

Frozen R0375 method throughout — same guest (R0362: 26,916,013 instructions, 134,782,603 CCK =
38.000 s of Amiga time), same capture, diffed against the committed golden.

| Build | Wall clock | ns/CCK | Speed vs real Amiga |
|---|---|---|---|
| R0375 — CPU + memory | 5.095 s | 37.8 | 7.45× |
| R0426 — + Agnus, CIA | 20.788 s | 154.2 | 1.82× |
| **Without Denise (2026-09-03)** | **~47.5 s** | **~352** | **~0.80×** |
| 1.0× threshold | 38.000 s | 282 | 1.00× |
| 1.5× target | 25.333 s | 188 | 1.50× |

Cumulative attribution of the ~352 ns/CCK:

- CPU + memory: **37.8 ns (11%)**
- Agnus + CIA: **116.4 ns (33%)**
- **Everything that landed after R0426: ~198 ns (56%)**

Two facts frame the whole problem:

1. The post-R0426 increment **alone exceeds the cost of Agnus and the CIAs combined** — and it
   is measured with **Denise absent**. With the display path present the real figure is worse.
2. This guest emits twenty UART lines and nothing else: no display window, no bitplane DMA, no
   sprites, no audio, DMACON essentially off. So **~352 ns/CCK — roughly 530 Cortex-A72 cycles
   at 1.5 GHz — is what an *inactive* chipset costs.** That is overhead, not work.

To reach 1.0× requires cutting **20%**. To reach 1.5×, **47%**.

Verify all of this before building on it. If a figure does not reproduce, the figure is wrong
and the dossier says so.

---

## 2. Why this is a fidelity problem, not a performance problem

Manifest **§4.5.1** and **§17.7** classify frame pacing, DMA slot timing, Copper execution
timing and input responsiveness as requirements of **Historical Fidelity** — explicitly *not*
optional optimisation. **§7.3** places Historical Fidelity first in the decision order and
Performance fifth.

A machine that cannot hold real time is therefore not "slow". It fails the project's first
principle. Frame this dossier accordingly: the work below is fidelity remediation, and the
Performance-is-fifth argument does **not** license leaving it undone.

---

## 3. What this closes, and what it opens

**Closed: the Stage-5 multicore question, in the opposite direction to intuition.** All ~352
ns/CCK live in the authoritative domain on Core 0 — CPU, Agnus, CIA, Copper, sprites, audio,
disk, serial, Blitter. Under the ratified §25 principle — *"Parallelize derived work, never the
authority of the machine"* — **none of it is delegable to a worker.** The only delegable work is
Denise's colour domain, which is not even present in this measurement.

State this explicitly in the dossier, with two corollaries:

- The presentation worker's justification was absorbing load variance. Below 1.0× there is no
  headroom in which to absorb it.
- Waking three cores raises SoC thermal load, and the Pi 4 reduces its clock under sustained
  thermal load — the paradox the execution architecture §4.5 already recognises becomes
  operational rather than academic.

**Recommend removing SMP from consideration until the machine is back above 1.5×**, or argue
against that recommendation with evidence.

**Open: where the 198 ns went.** The pattern found so far by inspection is that some engines
have **no entry gate** and run their full state machines every colour clock regardless of
whether they have work — `aud_tick` (four channel state machines) and `ser_tick` (TX and RX)
being the two identified, both with the absence documented as deliberate. Whether the pattern
repeats in the engines that landed after R0426 is exactly what step 1 below must establish.

---

## 4. What I want you to do

### Step 1 — Attribution (before anything else)

The Roadmap's cadence prescribed measuring **after each component**; several landed together.
The build without Denise is the first slice of that attribution — continue it.

Propose the **cheapest** way to attribute the ~198 ns/CCK to individual engines. Candidates, and
you may propose better: further intermediate builds (without Blitter, without audio, without
sprites/Copper); temporary cycle counters read over UART on a bounded window; A72 PMU counters.

For each candidate state: target sessions consumed, precision obtained, and observer effect.
**Bare-Metal Target Validation is mine alone**, so target sessions are the scarcest resource in
this project — design the matrix so one physical session yields the whole dataset, and state up
front how many sessions your proposal costs.

Until this attribution exists, every optimisation is guesswork. Say so in the dossier if I
appear to be skipping it.

### Step 2 — Measurement hygiene

List what must be excluded before any conclusion is drawn: R0396 bus trace off (measured at
R0396: 19.52 ns/cycle traced-off against 20.85 traced-on — ~7%, not the factor observed, but it
must be excluded), `-O2` confirmed, no residual instrumentation from the Blitter or Denise work,
same frozen binary, thermal state comparable across runs. Add anything else that could have
contaminated the figure.

### Step 3 — Diagnose the cost class

Is the hot loop **memory-bound, branch-bound or instruction-bound**? A useful prior: the
development host (M1 Pro, -O3) ran the same workload at 49.38× against the target's 7.45×, a
6.63× ratio larger than instruction-width alone would explain — the signature of a memory- or
branch-bound loop rather than a dispatch-bound one. Confirm or refute with A72 PMU evidence;
justify each selected event against the Arm ARM (DDI 0487), which Manifest §4.3.1 admits **for
host-platform questions only**.

An honest *undetermined, and here is why* is an acceptable outcome.

### Step 4 — Evaluate the candidates

For each, produce a uniform record: **what layer it changes** (machine semantics / execution
architecture / platform / build only); **expected return** with its basis, saying plainly
whether the basis is measurement or inference; **fidelity and determinism risk** with the
governing Manifest section named; **which frozen instrument proves it** — the R0375 golden-output
method, the R0396 per-cycle bus trace over a bounded window (one full PAL frame, 70,824 CCK, at
a minimum of two offsets), or both; **target sessions consumed**; **expiry**, if it stops being
valid at a known future release; **owning Gate**.

**Group A — entry gates on unconditionally-ticked engines.** Quiescence gates for `aud_tick`,
`ser_tick`, and whatever step 1 identifies. Note that the absence of these gates is
*documented as deliberate* in the source comments, so each gate must argue observable
equivalence rather than merely assert it — the arcs taken while idle must be shown to be
no-ops, and any scalar that gates them must be invalidated at every register write that could
change the answer.

**Group B — build reserve.** `-O3`, `-mcpu=cortex-a72`, both registered at R0374 §8 as *"what
the project has in hand if the chipset consumes more than expected"* — the chipset has consumed
more than expected by a factor of nine. Plus **LTO (`-flto`)**, not currently registered, which
on a component-isolated architecture is the lever that lets the compiler inline participant
ticks across translation units. Note the constraint: `tests/check_bus_discipline.sh` sweeps
**per translation unit**, so a unity build would void that guarantee while LTO preserves it.
`-mcpu` must be declared as a reproducibility constraint (§30.11). Measure whether `-O3` helps
or hurts I-cache behaviour on the hot loop — both outcomes are plausible.

**Group C — memory layout and platform.** Hot/cold split of `am_machine_t` (measured at
1,310,928 bytes, of which ~1 MB is guest RAM competing with hot state for the same shared L2);
block-descriptor mapping for the guest RAM region (**verify the current granularity in `mmu.c`,
do not assume it**); region-descriptor memoisation on the bus path (note ADR-0018 Decision 5's
restore-hole hazard, and Decision 8's *identity, not state* principle as the admissibility test).

**Group D — decode and dispatch.** O(1) memory decode: `resolve_cycle` scans 11 rows linearly
**per byte**, and a word access does it twice (ADR-0016 U1, by design); `timed_byte_read` tries
`custom_reg_for_cycle` then `cia_for_cycle` before storage, so a chip-RAM or ROM byte pays two
failed decodes. A 256-entry page table on A23–A16 preserving U1 and the overlay test is the
candidate. Also: a composite `claims_any` scalar for `cpu_slot_is_eligible`, which currently
consults three cross-module predicates per denial-loop iteration — the file already documents
why `AM_SLOT_CPU_ELIGIBLE` is a macro ("a call per iteration is a real cost on the bare-metal
target"), and the same argument applies.

**Group E — structural, highest ceiling and highest risk.** Next-event scheduling: skipping CCKs
when no engine has scheduled work. ADR-0015 Decision 5 already describes a catch-up loop where
idle CCKs tick Timing and participants **with no arbiter test**, which is a window where nothing
competes by construction. Two objections must be answered, not waved: the **R0396 bus trace is
per-cycle**, so either skipped CCKs are materialised in the trace or the §23 equivalence becomes
unverifiable with the frozen instrument; and it touches the ADR-0013/0014/0015 engine, so it
requires **its own ADR**, not a refactor.

**Group F — confirm these exclusions, or challenge them with citation.** Instantaneous blit with
cycle charging (§19.6 requires modelling access patterns, DMA interaction, bus contention,
operation timing); Copper-list compilation or caching (§19.5 forbids treating the Copper as a
high-level script processor); CCK dropping under overload (the governor forbids it: no CCK
dropped, no event reordered); lazy CCR flags (§20.2 fidelity of status-register effects, plus
materialisation on serialisation, §15.5).

### Step 5 — Milestone proposal

Group the survivors into **no more than three** milestones. Each must state: entry condition;
**exit criterion as a measured figure, never "faster"**; scope and explicit exclusions; target
sessions consumed; which Gates own which design questions; what it deliberately does not close.

Four rules constrain the grouping:

- **Measurement before spending.** No milestone spends a lever before the evidence justifying it
  exists. If that makes the first milestone pure characterisation, propose it as such — Research
  has no Gates and may fail, which is the cheapest available vehicle.
- **Batch the human bottleneck.** Semantics-preserving changes can share one validation campaign,
  because if the golden diverges the cause is isolable by recompiling subsets **without further
  target sessions**. This is the one argument that justifies grouping against the *Incremental
  Progress* policy — make it explicitly, and address the tension head-on.
- **Never mix layers in one milestone.** A build-flag change and an engine-gating change do not
  belong together; when the golden moves you must know which one moved it.
- **Fidelity work is not performance work.** Anything that is really a chipset design question
  wearing a performance costume goes to its owning Gate as an input, not into a performance
  milestone.

### Step 6 — Order, stopping criterion, and the decision that may be mine

Which sequence maximises return per unit of risk, and **at what Amiga-speed threshold to stop
optimising** and return to rebuilding the machine.

Then, explicitly: **should the opening of further chipset releases be suspended** until the
margin is back above 1.0×? Denise and Paula have yet to land in full, and they would land in an
already-negative budget.

And state which candidates need an ADR of their own. One case in particular: if it emerges that
1.0× is unreachable on the Pi 4 with this model, the options are three — recover margin, give up
real-time execution, or change reference platform — and **all three are Historical Fidelity
decisions under §4.5.1**, therefore mine, requiring their own ADR with documented alternatives
per §7.5. They are not something a release absorbs.

---

## 5. Hard constraints

- **No fabricated knowledge** (§6.4, §35.5). A72 and BCM2711 claims cite DDI 0487 or the
  peripherals datasheet; Amiga and MC68000 claims cite the AHRM, RKM or Motorola PRM. The two
  groups are **not interchangeable and the boundary is normative**. Anything uncitable is marked
  **VERIFY** and blocks nothing until verified.
- **Correctness before optimisation** (§4.5). No candidate may invert §7.3's order. Where one
  does, reject it in the dossier and name the inversion.
- **Bit-exactness is the floor.** Any variant whose golden output diverges from the committed
  R0375 golden is reported as a defect and investigated, never normalised away.
- **You authorise nothing.** No implementation, no ADR, no Roadmap edit. You produce a proposal;
  I approve or reject it.
- **Do not touch the open Correctness Campaign debts or H-9.** Note where a candidate interacts
  with them; leave them alone.

---

## 6. Deliverables

```
research/RealTime_Fidelity_Recovery/
  attribution.md          <- step 1 results, or the proposed method if not yet run
  dossier.md              <- candidate-by-candidate evaluation
  ranking.md              <- ordered table, plus what cannot yet be ordered and why
  milestone_proposal.md   <- proposed Roadmap revision text, in the Roadmap's own voice
  data/                   <- raw captures, one per build variant
```

`dossier.md` ends with the two sections this project's annexes always carry: **Open questions
and VERIFY obligations**, and **Known weaknesses of this dossier** — including which conclusions
rest on inference rather than measurement, and which would change if step 3 contradicts the
memory-bound hypothesis.

Governance note to record: the R0426 (1.82×) and 2026-09-03 (~0.80×) measurements are the first
entries of the per-component cadence and **supersede** the interim 7.45× figure cited as a dated
reference in `Aminds_Bare-Metal_Multi-Core_Exec_v1.4` §4.3.

---

## 7. Acceptance

The dossier succeeds if I can answer, from it alone:

- Where did the ~198 ns/CCK go, engine by engine?
- Is the hot loop memory-, branch- or instruction-bound, and on what evidence?
- Which single lever, spent first, returns the most — and what does it cost in target sessions?
- Is 1.0× recoverable on the Pi 4 with this model, or is that a decision I have to take?
- What am I deliberately leaving unspent, and under what condition it gets spent?

It fails if it ranks candidates it has no basis to rank. **An honest *cannot be ordered without
measurement X* is a better outcome than a confident order built on inference.**

---

## 8. Before you begin

State back, in no more than twenty lines: your understanding of the objective; artifacts loaded
and any you could not find; divergences found while reproducing §1's figures; the attribution
method you propose and the number of target sessions it costs; your intended milestone count and
why; and anything in this prompt you believe is wrong.

Then stop and wait for my go-ahead.
