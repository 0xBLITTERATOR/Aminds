# R0326 — Release-Specific Documentation (design phase)

R0326 is the Machine Timing milestone's second Release and its CPU
timing-exposure mechanism singleton. Its design phase (Gates 0–1) was
executed on Fable 5 at effort Max under the design-phase model override
in `CLAUDE.md`, invoked as a subagent with the explicit `model: fable`
parameter because the orchestrating session was running as Opus (for
R0325's Gate 3) and Gate Model Policy rule 14 forbids pre-emptive
substitution. No Opus fallback occurred. Disclosed as in every prior
design-phase record: the harness identifies the model
(`claude-fable-5`); effort Max rests on `~/.claude/settings.json`'s
documented `effortLevel: max`, since an agent cannot introspect its own
effort setting (Manifest Sec 7.2).

This Release cites rather than re-derives the milestone's knowledge
(the project's "cite the originating Release" convention):

- **Source data:** every timing figure traces to F-10 — the complete
  Section 8 transcription in
  `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`.
- **Milestone design:** `machine_timing_architecture.md` Sec 7 (same
  folder) sketched this Release; the Gate 2 amendments it inherited
  (count word bus cycles, not calls; the actual-vs-documented
  cross-check; the per-form exception list) are implemented by this
  Release's specification.
- **Normative decisions:** ADR-0013 Decisions 3(a)/3(c) (inherited,
  binding) and **ADR-0014**
  (`docs/adr/0014-cpu-instruction-timing-exposure.md`, Proposed) — this
  Release's own. ADR-0014's numbering preamble is load-bearing: the
  timed-bus-path ADR that pre-R0326 documents call "ADR-0014" becomes
  **ADR-0015**.

New knowledge produced by this Release's Gate 0, handed to the
orchestrating session for the milestone state file:

- **Hypothesis H-8** — the pre-fault time of an execution aborted by a
  Group 0 exception is undocumented; convention: publish (and later
  charge) the Table 8-14 entry cost alone; trigger: bus-trace evidence.
- **A fourth transcription-flagged cell** — Table 8-12's RTR 20(2/0) is
  semantically impossible (RTR must read at least four words); proposed
  convention 20(5/0); to join F-10's three flagged cells on the "Open
  transcription checks" list, re-checked at its rollout batch.

The Gate 2 Architecture Review report will be recorded verbatim in this
folder when it runs (`gate-architecture-review`, explicit
`model: fable`).
