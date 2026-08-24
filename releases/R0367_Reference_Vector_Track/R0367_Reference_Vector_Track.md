# R0367 — The Reference-Vector Track

**Status:** FROZEN
**Milestone:** Memory System (Roadmap) — infrastructure release
**Opened:** 2026-08-24
**Model / effort:** Fable, effort Max (repository `.claude/settings.json`
carries no milestone pin after the Machine Timing design phase closed;
the user-level `~/.claude/settings.json` forces `effortLevel: max`).
Read from the settings actually in force, per the No Magic Principle
(Manifest §7.2), not assumed.

## 1. Purpose

Every test this project has ever run was written by the same author as
the implementation it tests. That is a real limitation and it has been
known from the start: a shared misreading of the MC68000 Programmer's
Reference Manual produces a passing test suite and a wrong CPU, and
nothing in the existing arrangement can detect it.

This release establishes a **second opinion**: a validation track that
compares this CPU, instruction by instruction, against vectors produced
by an independent implementation. It is the first time Aminds is
measured against something it did not write.

Francesco's instruction: *"Imposta la traccia dei vettori di
riferimento."* This release sets the track up — the harness, the
method, the first measurements and, above all, the discipline for
reading what it reports. It does not chase the divergences it found;
it records them precisely enough that the next release can.

## 2. Scope

**In scope**
- Gate 0 research into which reference corpora exist and what they
  actually contain (`docs/research_reference_vectors.md`).
- A test-local harness that runs a case and compares five dimensions.
- The flat-memory lever that makes the comparison possible at all.
- A guarded CMake target, deliberately outside `verify`.
- The first measured agreement figures, with their exclusions stated.

**Out of scope, explicitly**
- Any change to `src/machine/` or to the CPU model. This release
  changes no behavior; it only observes. `git diff` on `src/` is empty
  but for nothing at all — see §9.
- Committing the corpus. ~138 MB of third-party data with its own home
  and its own version; vendoring it would make this repository the
  authority on somebody else's artefact.
- Acting on any divergence. A disagreement is a question, not a
  verdict (Manifest §6.4). See §7.
- `src/hal/rpi4/` and anything on physical hardware.

## 3. The corpus (Gate 0, F-V1)

**SingleStepTests/m68000** — 127 files, one per mnemonic-and-size,
~2,500 cases each, on the order of 300,000 cases in total, *"generated
using the microcoded core in MAME."*

Its own README discloses that TAS omits the 5-cycle read-modify-write
timing, that TRAPV behaves oddly with the S bit, and — the sentence
that governs how this whole track must be read — *"Any bugs that exist
in MAME's microcoded M68000 emulator will exist here too."*

This is a cross-check against a second implementation. It is not an
oracle, and it does not outrank the MC68000 Programmer's Reference
Manual in this project's authority order (Manifest §11.1). Where the
two disagree, the manual wins and the vector is the thing to be
explained.

## 4. Two findings that had to be resolved before any number meant
anything

**F-V3 — the vectors' `pc` is not our `pc`.** The corpus models a
prefetch pipeline and records MAME's `m_au`, which runs **four bytes
ahead** of this model's architectural pc. Measured, not assumed, over
all 2,500 NOP cases: `final.pc − initial.pc == 2` universally, while
the absolute value sits at our pc + 4. The runner therefore loads
`g_cpu.pc = initial.pc − 4` and compares `final.pc + 4`. The vectors'
`prefetch[2]` state has no counterpart in this model at all and is not
compared (S-1).

**F-V4 — the historical address map hides the vectors.** The corpus
places code and operands anywhere in the 24-bit space; this machine
models an Amiga 500, where most of that space is unmapped or device
territory. Run against the historical map, NOP agreed on registers
100% but on sr 12%, pc 6% and cycles 6%. Filtered to the 74 cases of
2,500 (3.0%) that land entirely inside chip RAM, the same run agreed
**100% on all four**. The map was not finding CPU bugs; it was
answering a different question than the one the vectors ask.

**F-V5 — the resolution.** The harness links the six `am_memory_*`
accessors through GNU ld `--wrap` onto a flat 16 MiB array, exactly the
lever R0355's memfault harness already established. It is test-local:
nothing in `src/machine/` knows the harness exists, and the machine's
own map is untouched and still validated by its own suites. What is
given up is the bus-timing path — which costs nothing here, because
`length` is compared against the **published** timing cell, not against
bus activity.

## 5. What the harness compares

Five dimensions per case, each tallied separately so a failure names
its own kind:

| Dimension | Compared |
|---|---|
| registers | d0–d7, a0–a6, usp, ssp |
| sr | the full 16-bit status register, both bytes |
| pc | ours + 4 against the vector's, per F-V3 |
| memory | every byte the case's `final` block names |
| cycles | `last_instruction_timing.n` against the case's `length` |

That the cycle column is comparable at all is ADR-0014's doing: the
`{kind, n, r, w}` record exists precisely so an outside observer can
read this model's own timing claim without inferring it.

## 6. Result

Seven families, 17,500 cases:

| | cases | exception | non-exception | agreed | |
|---|---|---|---|---|---|
| NOP | 2500 | 0 | 2500 | 2500 | 100% |
| ADD.b | 2500 | 0 | 2500 | 2500 | 100% |
| ADD.l | 2500 | 936 | 1564 | 1564 | 100% |
| MOVE.w | 2500 | 1487 | 1013 | 1013 | 100% |
| CMP.l | 2500 | 953 | 1547 | 1547 | 100% |
| ASL.w | 2500 | 279 | 2221 | 2221 | 100% |
| LSR.b | 2500 | 0 | 2500 | 2500 | 100% |
| **total** | **17500** | **3655** | **13845** | **13845** | **100%** |

**On every case where no exception is taken, this CPU agrees with
MAME's microcoded core on all five dimensions — all registers, every
flag of the status register, the program counter, memory, and the
cycle count. 13,845 of 13,845.**

That figure is stated with its exclusion attached, and the exclusion is
not small: 3,655 cases (20.9%) are excluded, every one of them a case
where this model raised an Address Error. They are §7's subject and
they are not counted as agreement.

The honest reading of the 100%: for the instruction forms exercised
here, on well-formed operands, the arithmetic, the flag computation,
the program-counter arithmetic and **the cycle counts** are
independently corroborated. The cycle column carrying 100% is the part
that could not have been obtained any other way — no reading of the
manual by the same author who wrote the timing tables would have tested
it.

## 7. The excluded 3,655 — an open question, recorded precisely

In all 3,655 excluded cases this model published
`AM_CPU_TIMING_KIND_CONVENTION`, its Address-Error entry cell. In
**none** of them did the resulting machine state match the vector's.
That is a clean, total split, and a total split is a structural cause,
not 3,655 independent bugs.

Three candidate explanations, none yet tested, listed so the next
release starts from evidence rather than from a guess:

1. **The vectors do not fault where we do.** MAME's alignment rules for
   the forms involved may differ from what this model applies, in which
   case the divergence is in the fault decision, not in the handling.
2. **The frame differs.** If both fault, the 68000's Address Error
   stacks a seven-word group-0 frame; a difference in its layout, in
   the pushed pc, or in SSP handling would produce exactly this
   all-or-nothing disagreement.
3. **The harness does not seed the handler.** After faulting, both
   models vector through the exception table. Flat memory serves
   whatever the case's `initial` block put there — which for most cases
   is nothing — so the two implementations may be diverging *after* the
   fault, on the harness's account rather than the model's.

Explanation 3 would make this a harness artefact and explanations 1 and
2 would make it a real finding. **This release does not decide between
them.** Deciding requires reading the MC68000 Programmer's Reference
Manual's group-0 exception section against the vectors' own frames,
which is a Gate-0-sized investigation of its own and is registered as
such in the milestone state file.

What must not happen — recorded here because the temptation is real and
this project's rules exist for exactly this moment — is changing the
CPU to make these cases pass. MAME is not the authority (§3); the
manual is. **A disagreement is a question, not a verdict**
(Manifest §6.4).

## 8. Hypothesis H-V1 — tested, and narrowed

Gate 0 recorded H-V1: that the −4 pc offset is constant across
mnemonics. It was verified on NOP and flagged as needing per-mnemonic
measurement rather than assumption, because an instruction that writes
the pc may not preserve the relationship.

Measured across all seven families: the offset held in every one of the
13,845 non-exception cases. H-V1 is **corroborated for the forms
tested** and remains explicitly untested for the forms that were not —
all of the branches, jumps, and returns, which are precisely the
instructions that write the pc and precisely where the hypothesis is at
risk. It must be re-measured, not assumed, when this track reaches
them.

## 9. Files

New, in the repository proper:
- `tests/vectors/vecmem.h`, `tests/vectors/vecmem.c` — the flat-memory
  `--wrap` backing, with its rationale and its cost stated in the file.
- `tests/vectors/am68k_vectors.c` — the runner and the five tallies.
- `tools/vecflat.py` — flattens decoded JSON into a line-per-case
  stream, so the runner parses no JSON.
- `tools/fetch_vectors.sh` — fetches and decodes the corpus, and states
  in its own header why it is fetched rather than committed.
- `CMakeLists.txt` — one guarded target, `am68k_vectors`, outside
  `verify` and documented as permanently outside it.

`src/machine/` and `include/aminds/` are untouched by this release.

## 10. Verification

- `cmake --build build --target verify` — full suite PASS, unchanged.
- `cmake --build build --target am68k_vectors` — builds clean, zero
  warnings, Debug and Release.
- The seven-family run reproduced in §6 from a clean build.
- `git diff` on `src/` and `include/`: empty.

## 11. Accuracy classification

**Observational.** This release adds no modeled behavior and therefore
has no fidelity classification of its own. What it adds is the ability
to classify everything else against an independent implementation.

## 12. Bare-Metal Target Validation

**Not applicable and never applicable.** This is host-side development
infrastructure that requires a 16 MiB flat array and an external
138 MB corpus. It has no target-side form. See `target/`.

## 13. Debts registered

- The 3,655 exception cases (§7) — the next release's subject.
- H-V1 untested on pc-writing instructions (§8).
- 120 of 127 corpus files never run: this release fetched seven.
