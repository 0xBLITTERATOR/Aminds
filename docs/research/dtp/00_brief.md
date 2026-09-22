# The brief, verbatim — received from Francesco 2026-09-22

*(Preserved as received, including its own wording and typography. It is the
authority for the Deterministic Temporal Parallelism research track, below
the Manifest. Francesco's covering sentence: "ok avvia questo prompt ed al
termine definiremo insieme la nuova Roadmap per Aminds V0.2".)*

---

# Aminds — Research Milestone: Deterministic Temporal Parallelism

## Status

RESEARCH ONLY.

No implementation is authorized by this activity.

This work establishes a new architectural research milestone of the Aminds Strategic Roadmap. It must not introduce production code, a multicore framework, SMP infrastructure, worker-core mechanisms, synchronization primitives, or other implementation commitments unless a later Release is explicitly authorized after the research has produced and frozen the necessary architectural decision.

The purpose of this milestone is to discover what deterministic parallelism, if any, the Amiga 500 temporal model permits, and whether that parallelism can be expressed efficiently by Aminds on the Raspberry Pi 4.

A negative result is a valid and valuable result.

---

# 1. Authority

Work strictly within the Aminds engineering governance.

The authoritative hierarchy is:

1. Aminds Development Manifest
2. Active Release / Research artifacts
3. Approved Technical Specifications
4. Acceptance Tests
5. Existing implementation

For strategic context, also respect the Aminds Strategic Roadmap.

The Aminds Development Manifest is normative.

The Aminds Strategic Roadmap is non-normative and defines strategic direction.

Do not modify or reinterpret the Manifest.

Do not invent requirements that are not supported by the Manifest, Roadmap, approved ADRs, Release Documents, specifications, validation evidence, or measured implementation behavior.

Francesco retains final architectural authority and Release approval.

Architecture precedes implementation.

Code is not evidence of architectural intent by itself.

Do not silently replace documented engineering intent with assumptions derived from the current implementation.

---

# 2. Roadmap Milestone

Establish the following new Strategic Roadmap milestone:

## Deterministic Temporal Parallelism

Strategic objective:

> Determine whether, and to what extent, the temporal structure of the Amiga 500 OCS permits deterministic parallel execution of Aminds machine components without changing observable behavior or allowing synchronization, communication, waiting, serialization, or execution-platform overhead to dominate the useful performance gain.

This is a research milestone, not a commitment to multicore implementation.

The milestone must be decomposed into small, iterative Releases.

Each Release must have:

- one clearly bounded research objective;
- one concrete engineering result;
- explicit exclusions;
- explicit evidence requirements;
- deterministic validation where applicable;
- a frozen historical research artifact.

Do not create a large monolithic research task if the question can be reduced into smaller independently useful Releases.

The Roadmap already establishes the strategic lifecycle:

Research → Milestone → Release → Technical Specification → Implementation → Validation → Freeze.

Respect that structure.

---

# 3. Why this research exists

Aminds has now demonstrated a concrete temporal-decoupling optimization in Denise.

ADR-0054 is SHIPPED and A72-CONFIRMED.

The shipped result established that Denise work can be deferred until its first architectural observation without becoming observably late, while preserving bit-identical observable behavior.

The second D5 A72 reading reported:

wall_ms median:

28,141.0 vs 29,681.5 baseline

= 94.81% of baseline
= 5.19% faster

against the ≤96.5% acceptance bar.

The current Aminds performance state is approximately 1.25× Amiga-equivalent performance.

ADR-0054 therefore provides a real, validated example of temporal ownership / temporal deferral.

The research question is now larger:

> Is the temporal-decoupling principle demonstrated by S2′ a Denise-specific optimization, or is it evidence of a broader architectural property of the Amiga machine that can be exploited elsewhere in Aminds?

Do not assume either answer.

Prove or falsify the hypothesis.

---

# 4. Central research principle

Use this as the central hypothesis to investigate:

> If a portion of the machine can be described as a deterministic transformation of a temporally ordered history whose causal inputs are already sufficiently defined, and if its result is not required before a later architectural observation point, then that work may possess temporal ownership that permits deferral and potentially parallel execution without changing observable machine behavior.

This is a hypothesis, not an architectural fact.

The research must determine:

- where it applies;
- where it does not apply;
- what conditions are required;
- what temporal boundaries exist;
- what synchronization is unavoidable;
- what granularity is useful;
- whether the available temporal slack is sufficient;
- whether the resulting architecture is actually faster on the Raspberry Pi 4.

Do not equate:

temporal deferral

with:

multicore execution.

A workload may be deferrable but not profitably parallelizable.

A workload may be parallelizable in theory but not have sufficient temporal slack.

A workload may have slack but require too much synchronization.

A workload may be parallelizable while still being architecturally unsuitable.

These cases must be distinguished explicitly.

---

# 5. S2′ is the reference experiment

Use ADR-0054 as the primary concrete reference case.

First reconstruct precisely what made the Denise optimization possible.

Identify:

- what Denise consumed;
- what Denise produced;
- which inputs could change;
- which observations required completed work;
- how pending temporal history was represented;
- where the temporal frontier existed;
- what caused a flush;
- why the deferred result remained observably correct;
- what work was collapsed into a run;
- what work remained immediately causal;
- what synchronization was avoided;
- what performance was actually measured;
- which earlier hypotheses were falsified.

Do not generalize from the headline performance number alone.

Separate:

1. properties demonstrated by S2′;
2. properties specific to Denise;
3. properties arising from the particular implementation;
4. properties potentially intrinsic to the Amiga temporal model.

Explicitly identify the difference between:

> "Denise can do this"

and:

> "Any Aminds subsystem with these temporal properties can do this."

---

# 6. The 68000 MUST be a first-class research subject

Do not exclude the MC68000 from this investigation.

Do not assume that the 68000 is either parallelizable or non-parallelizable.

Analyze it as seriously as every other machine component.

Investigate at least:

## A. Instruction-stream decomposition

Can any portion of instruction processing be separated from architectural commitment?

Consider:

- instruction fetch;
- instruction preparation;
- decode;
- effective-address preparation;
- operand preparation;
- execution;
- architectural commit.

Do not assume these stages are independently parallelizable.

## B. Execute / commit separation

Determine whether execution can be speculatively or provisionally performed before the exact architectural observation point at which its effects become visible.

Analyze:

- register dependencies;
- condition-code dependencies;
- memory dependencies;
- address dependencies;
- exceptions;
- interrupts;
- bus-visible operations;
- read-modify-write behavior;
- ordering requirements.

## C. Temporal windows

Determine whether the 68000 has useful periods in which work can be prepared without affecting the historically correct machine state.

## D. CPU / chipset separation

Analyze whether CPU work and chipset work can have independent temporal ownership while preserving:

- bus arbitration;
- memory visibility;
- CPU-visible chipset registers;
- chipset-visible memory effects;
- interrupts;
- exact ordering.

## E. CPU internal parallelism

Investigate whether any useful deterministic parallelism exists inside the CPU model itself.

Do not limit the analysis to:

> "run the CPU on one core and the chipset on another."

## F. Negative-result analysis

If the 68000 cannot be usefully parallelized, explain exactly why.

A rigorous proof that a candidate boundary is not viable is a successful research result.

---

# 7. Whole-machine analysis

Analyze the temporal structure of all relevant Aminds components, including at minimum:

- MC68000;
- memory system;
- bus / arbitration;
- Agnus;
- Copper;
- Blitter;
- Denise;
- Paula;
- CIA;
- interrupts;
- DMA;
- audio;
- floppy-related timing;
- input;
- video/output paths;
- inter-component register paths.

Do not assume every component deserves equal research effort.

Prioritize based on:

- execution cost;
- temporal independence;
- temporal slack;
- observable boundaries;
- dependency density;
- synchronization cost;
- likely performance value.

---

# 8. HAL / Execution-Boundary Analysis

The HAL must be included in the research, but it must not be treated as an Amiga historical subsystem.

The HAL represents the boundary between:

1. the historical Amiga machine model;
2. the Aminds architectural model;
3. the physical ARM64 execution platform.

Its purpose in this research is to determine whether the execution boundary:

- preserves;
- enables;
- limits;
- or artificially obscures

temporal ownership opportunities discovered at the machine-model level.

Do not begin by asking:

> "What can we parallelize in the HAL?"

Instead ask:

> "Does the HAL and execution architecture preserve or obstruct temporal ownership that already exists in the Aminds machine model?"

Analyze at least:

### A. Shared state

Identify:

- machine-global state;
- CPU-local state;
- subsystem-local state;
- core-local state;
- shared memory structures;
- shared buffers;
- shared queues;
- shared timing state.

### B. Synchronization points

Identify all HAL or execution-level operations that could introduce:

- locks;
- atomic operations;
- memory barriers;
- cache-coherency traffic;
- polling;
- waiting;
- serialization;
- cross-core communication.

Do not assume that an operation is cheap merely because it is architecturally simple.

### C. Memory behavior

Determine whether candidate temporal boundaries interact with:

- cache locality;
- cache coherency;
- shared memory;
- alignment;
- memory ordering;
- false sharing;
- bandwidth;
- synchronization-induced memory traffic.

The analysis must distinguish architectural necessity from implementation overhead.

### D. CPU/core-local resources

Determine which execution resources can be owned independently by a core and which remain shared.

### E. HAL abstraction cost

Determine whether the current HAL introduces artificial serialization that is not required by the historical machine.

If such a boundary exists, document it separately.

Do not redesign the HAL during this research.

### F. Platform-specific constraints

Analyze Raspberry Pi 4 / ARM64 execution characteristics only to the extent necessary to determine whether a theoretically valid temporal boundary is practically useful.

Do not allow platform-specific implementation details to redefine historical Amiga semantics.

### G. Three-way distinction

For every important constraint, explicitly classify it as one of:

#### Historical constraint

The Amiga architecture itself requires the dependency.

#### Aminds architectural constraint

The dependency is introduced by the current software model or representation.

#### Execution/HAL constraint

The historical and Aminds models permit separation, but the physical ARM64 execution environment makes it expensive, unsafe, or otherwise impractical.

This distinction is mandatory.

A "not parallelizable" result is incomplete unless the source of the restriction is identified.

---

# 9. Temporal ownership model

For every candidate subsystem, answer:

1. What temporal event creates its input?
2. What state/history does it consume?
3. What state/history does it produce?
4. When can another component first observe that result?
5. What is the earliest observation deadline?
6. What work can safely occur before that deadline?
7. What events can invalidate or modify the pending work?
8. What events force observation?
9. What events force synchronization?
10. Can the work be represented as an immutable temporal history?
11. Can the result be computed as a deterministic function of that history?
12. Can the result be published atomically at an architectural boundary?
13. What is the worst-case available temporal slack?
14. Does the HAL/execution layer preserve or destroy that slack?

Do not use frame, scanline, instruction, or CCK as the temporal unit merely because it is convenient.

Derive the work unit from the actual dependency structure.

---

# 10. Temporal dependency graph

Construct a conceptual dependency graph of the machine.

Represent:

- producers;
- consumers;
- state;
- temporal ordering;
- observation points;
- invalidation points;
- synchronization points;
- publication points.

Identify:

### Immediate causal edges

Work whose result must exist before the next relevant machine event.

### Deferrable edges

Work whose result may be delayed until a later observation without changing behavior.

### Parallelizable deferrable edges

Work that is both deferrable and sufficiently independent to execute concurrently.

### Conditionally parallelizable edges

Work that could become parallelizable only after introducing a new architectural boundary or representation.

### Non-parallelizable edges

Work for which ordering or causal dependency fundamentally prevents useful separation.

For each edge, identify whether the limiting factor is:

- historical;
- architectural;
- HAL/execution;
- or unresolved.

---

# 11. Temporal slack

For every serious parallelism candidate, derive or estimate:

- earliest possible start;
- latest valid completion;
- available slack;
- expected execution cost;
- communication cost;
- synchronization cost;
- waiting cost;
- serialization cost;
- cache / memory-system cost;
- HAL/execution overhead.

Use worst-case reasoning.

Average-case slack is not sufficient to justify an architectural boundary.

Clearly distinguish:

- MEASURED;
- DERIVED;
- ESTIMATED;
- INFERRED;
- HYPOTHETICAL.

Never present an estimate as a measurement.

---

# 12. Determinism proof obligation

Every proposed parallel boundary must explain why it produces exactly the same machine behavior as the serial temporal model.

Analyze:

- event ordering;
- register visibility;
- memory visibility;
- bus ordering;
- interrupts;
- exceptions;
- DMA;
- same-cycle interactions;
- read-after-write dependencies;
- write-after-write ordering;
- read-modify-write behavior;
- self-modifying code;
- CPU/chipset races;
- observable intermediate state.

The target is not merely "functionally equivalent most of the time".

The required property is deterministic historical behavior.

Where appropriate, define the serial model as the reference semantics and show how the proposed temporal decomposition preserves it.

---

# 13. Adversarial falsification

Do not search only for examples that make parallelism look promising.

For every candidate, actively construct cases that could invalidate it.

Examples include:

- maximum dependency density;
- immediate register feedback;
- back-to-back observable accesses;
- interrupts arriving at the boundary;
- DMA contention;
- memory ownership changes;
- same-cycle CPU/chipset interactions;
- worst-case branch paths;
- self-modifying code;
- repeated observation of supposedly deferred state;
- pathological short temporal windows;
- insufficient temporal slack;
- HAL-induced synchronization;
- cache/coherency effects;
- false sharing;
- cross-core communication overhead.

For every candidate answer:

> What is the strongest counterexample to this proposed boundary?

Then determine whether the boundary survives.

---

# 14. Performance model

Do not use "four cores available" as a justification.

For every candidate estimate the useful speedup as a function of:

useful work
/
(useful work + synchronization + communication + waiting + serialization + cache/memory effects + execution-boundary overhead)

The research must explicitly ask:

> Does the temporal model provide enough independent useful work for parallel execution to beat the cost of maintaining the architectural boundary on the Raspberry Pi 4?

A theoretical parallelism opportunity with negligible practical speedup is not sufficient.

A candidate should only become an implementation recommendation if there is a credible path to measurable performance improvement on the Raspberry Pi 4.

---

# 15. Architectural candidate classes

Classify research results into at least these categories:

### Class A — Immediate causal

Cannot be usefully deferred.

### Class B — Deferrable, same-core

Temporal ownership exists, but parallel execution is not justified.

### Class C — Deferrable and parallelizable

Temporal ownership and sufficient independence exist.

### Class D — Conditionally parallelizable

Requires a new architectural boundary, representation, or publication mechanism.

### Class E — Rejected

Appears attractive initially but fails determinism, temporal-slack, complexity, synchronization, execution-platform, or performance analysis.

The final classification must be evidence-based.

---

# 16. Candidate architecture exploration

Only after the dependency analysis, examine possible architectural forms.

At least consider conceptually:

1. conservative temporal deferral;
2. one auxiliary worker;
3. temporal pipeline;
4. CPU/chipset domain separation;
5. limited multi-domain execution;
6. CPU internal decomposition;
7. broader deterministic multicore execution.

These are research models, not implementation commitments.

Do not design a generic SMP framework merely because the Raspberry Pi 4 has multiple cores.

Do not optimize for using all four cores.

The objective is:

> Find the maximum useful deterministic parallelism permitted by the Amiga temporal model, using the minimum synchronization architecture necessary to express it.

---

# 17. Research sequence

Break the milestone into iterative Releases.

The exact RXXXX identifiers must be chosen according to the current Aminds release sequence and must never be invented.

The Release sequence should progressively answer:

### Research Release A — Temporal Model Inventory

Map machine-wide causal dependencies, observations and temporal frontiers.

### Research Release B — S2′ Generalization

Determine which properties demonstrated by ADR-0054 are general temporal properties and which are Denise-specific.

### Research Release C — MC68000 Temporal Analysis

Perform the complete CPU analysis described above.

### Research Release D — Chipset Temporal Analysis

Analyze Agnus, Copper, Blitter, Paula, CIA and their interactions.

### Research Release E — HAL / Execution-Boundary Analysis

Determine whether the HAL and ARM64 execution architecture preserve, enable, constrain, or obscure the temporal ownership opportunities identified at the machine-model level.

Explicitly distinguish historical constraints from Aminds architectural constraints and execution/HAL constraints.

### Research Release F — Unified Temporal Dependency Graph

Integrate:

- CPU;
- memory;
- chipset;
- HAL;
- execution platform.

### Research Release G — Parallelism Candidate Analysis

Identify and classify viable Class C and Class D opportunities.

### Research Release H — Determinism and Synchronization Proof

Challenge the strongest candidates with adversarial cases and quantify synchronization requirements.

### Research Release I — Architecture Decision

Produce the final architectural conclusion.

The sequence is illustrative at the milestone level.

Claude must not blindly create all nine Releases if research demonstrates that fewer are sufficient.

Conversely, split a Release further if the objective becomes too broad to satisfy the Aminds Human-Scale Increments principle.

---

# 18. Release discipline

Every research Release must remain consistent with the Aminds development model.

Each Release must have:

- objective;
- bounded scope;
- exclusions;
- research questions;
- evidence sources;
- technical analysis;
- acceptance criteria;
- validation method;
- result;
- unresolved questions;
- architectural consequences;
- frozen research artifact.

Every Release must produce an observable engineering result.

Possible results include:

- a dependency map;
- a timing model;
- a proof;
- a falsification;
- a measured benchmark;
- a candidate classification;
- an architectural constraint;
- an ADR;
- or a justified decision that no useful parallelism exists.

Do not manufacture implementation work merely to make a Release appear tangible.

---

# 19. Evidence discipline

For every important statement identify its evidence class:

MEASURED
Observed directly in a controlled experiment.

DERIVED
Logically derived from documented machine behavior or validated architecture.

INFERRED
Reasonable engineering inference supported by evidence but not directly demonstrated.

ESTIMATED
Numerical engineering estimate.

HYPOTHETICAL
Unvalidated architectural possibility.

Do not mix these categories.

Particularly:

- do not convert the ADR-0054 result into a generic multicore performance prediction;
- do not convert host measurements into Raspberry Pi 4 measurements;
- do not convert theoretical parallelism into expected speedup;
- do not convert architectural possibility into architectural approval;
- do not convert an HAL limitation into a historical Amiga limitation.

---

# 20. Current performance baseline

Use the current validated Aminds performance state as the baseline available to the project.

The current project state is approximately 1.25× Amiga-equivalent performance after the shipped S2′ work.

Treat the exact current benchmark figures as evidence from the relevant Release / validation artifacts.

Do not invent a new baseline if the repository contains a more recent frozen measurement.

All future performance claims must state their measurement environment and whether they are host-side or Raspberry Pi 4 target measurements.

---

# 21. Explicit exclusions

This milestone does NOT authorize:

- multicore implementation;
- SMP infrastructure;
- scheduler design;
- lock-free queues;
- worker-core code;
- cache-coherency abstractions;
- generic task systems;
- migration of Denise to Core 1;
- migration of the 68000 to another core;
- speculative execution implementation;
- changes to the machine timing model;
- changes to historical behavior;
- redesign of the HAL;
- changes to existing ADRs without the appropriate decision process.

Those become possible only after this research produces sufficient architectural evidence and a later Release explicitly authorizes them.

---

# 22. Final deliverable

The milestone must ultimately produce a comprehensive architectural research report containing:

## Executive conclusion

What did the research establish?

## S2′ interpretation

Which properties of ADR-0054 are general temporal principles?

## Machine temporal model

What are the actual temporal ownership boundaries of the Amiga?

## Subsystem matrix

For every major subsystem:

- temporal owner;
- inputs;
- outputs;
- observation point;
- temporal slack;
- dependency density;
- deferrability;
- parallelizability;
- synchronization requirement;
- worst-case risk;
- classification A–E.

## MC68000 analysis

A dedicated, detailed conclusion on whether useful deterministic temporal parallelism exists inside or around the CPU.

## HAL / execution analysis

A dedicated conclusion identifying:

- constraints imposed by the historical machine;
- constraints introduced by the Aminds architecture;
- constraints introduced by the HAL;
- constraints introduced by ARM64/Raspberry Pi 4 execution;
- opportunities preserved or enabled by the HAL;
- opportunities lost because of execution-boundary costs.

## Dependency graph

The machine-wide temporal dependency structure.

## Slack map

Where useful temporal slack exists and where it does not.

## Synchronization budget

How much synchronization each serious candidate requires.

## Candidate architectures

Only architectures supported by the evidence.

## Adversarial findings

Strongest failed hypotheses and counterexamples.

## Final decision

Choose one of:

### Gate A — Local optimization only

S2′ is substantially Denise-specific.

### Gate B — Reusable same-core temporal paradigm

Temporal ownership is broadly useful, but multicore execution is not justified.

### Gate C — Limited deterministic multicore opportunity

One or a small number of well-defined parallel domains appear architecturally and economically justified.

### Gate D — Broad deterministic temporal architecture

The Amiga model exposes multiple sufficiently independent temporal domains that justify a broader multicore architecture.

The report must explain why the selected gate is correct and why the stronger gates were rejected if they were not reached.

---

# 23. The fundamental questions

The research is successful only if it can answer these questions rigorously:

1. Is Denise an isolated optimization, or evidence of a broader temporal ownership mechanism?

2. Which properties of S2′ are intrinsic to the Amiga temporal model?

3. Where does the Amiga 500 OCS architecture permit temporal ownership boundaries?

4. Where does it fundamentally prevent them?

5. Does the MC68000 contain any useful deterministic temporal parallelism?

6. Can CPU and chipset work be separated without changing historical visibility?

7. Which chipset components have genuine temporal slack?

8. Does the HAL preserve or obstruct the temporal boundaries permitted by the machine model?

9. Which constraints are historical, which are Aminds architectural, and which are merely execution/HAL constraints?

10. What is the minimum synchronization architecture required?

11. What is the worst-case synchronization cost?

12. What is the maximum useful deterministic parallelism available on the Raspberry Pi 4?

13. Is that parallelism large enough to justify architectural complexity?

14. Most importantly:

> Are we discovering an Aminds multicore architecture, or merely discovering a collection of isolated optimizations?

Do not decide the answer in advance.

Find the answer.

---

# 24. Final architectural principle

The research must preserve this distinction:

> Parallelism is not the architecture.

The architecture is:

> Temporal ownership.

The purpose of multicore execution, if it proves useful, is only to exploit temporal ownership that the historical machine already permits.

The HAL is not the source of historical semantics. It is the execution boundary through which those semantics must be realized efficiently and deterministically.

The final objective is not:

> "Use all four Raspberry Pi 4 cores."

The final objective is:

> "Find the maximum useful deterministic parallelism that the Amiga temporal model actually permits, using the minimum synchronization architecture necessary to express it, while preserving exact historical behavior and ensuring that the Raspberry Pi 4 execution boundary does not erase the resulting benefit."

If the answer is zero, document why.

If the answer is one useful boundary, document it.

If the answer is several independent temporal domains, prove them.

If the apparent limitation comes from the HAL rather than the historical machine, document that distinction explicitly.

Do not popolate the Roadmap or implement any proposed parallel boundary until the corresponding architecture has been demonstrated, specified, reviewed, and explicitly approved.
