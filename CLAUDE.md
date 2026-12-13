# CLAUDE.md — Aminds

Project memory, auto-loaded at the start of every session in this
repository. This file bootstraps and guards; it does not restate the
Manifest. Where this file and the Manifest, Roadmap, or active
milestone state file disagree, they win (Manifest §11.1) — fix this
file, don't work around it.

## What this project is

Aminds is a virtual Amiga platform designed for the ARM64 bare-metal
platform family, with Raspberry Pi 4 as the reference target platform,
created to preserve the original computer experience through accurate
hardware modeling, disciplined engineering and historical software
compatibility (Manifest §2.8). **From Manifest v2.0 (ratified
2026-09-29) and v2.1 (ratified 2026-10-02)** the machine is executed at the
**scanline** across processes: one **bus process** runs the Frozen
Reference's colour-clock loop whole inside the line (the 68000, the Copper,
the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the
serial port, the CIAs), and Denise (one line behind), Paula's output, the
HAL-side models' host-facing halves and presentation are line-granular
processes resynchronised at a barrier once per line (§17.2, §17.3, §4.4);
the cycle-exact machine the v1.x milestones built is kept whole as the
**Frozen Reference** (§2.3.1), the instrument the new machine is measured
against through the **Perceptual Oracle** (§17.8) — exactly, ε = 0 — on the
acceptance set *State of the Art*, *Capricorn One*, *Workbench
1.3*.

Current Roadmap scope (§12): historical reconstruction of the Amiga 500
OCS architecture on Raspberry Pi 4 only. ECS, AGA, Amiga 1200/4000, RTG,
PPC and other ARM64 platforms are explicitly out of scope until a future
Roadmap revision opens them.

## Start here, every session

Before any release work on this repository:

1. Read the active persistent state file. **Currently ONE open milestone: `SIMD_PATHS_MILESTONE_STATE.md`** (release numbers are one sequence; integration into `main` is serial, `CONCURRENT_RELEASE_PROTOCOL.md` rule 4):

   | State file | Milestone (Roadmap) | Where it stands |
   |---|---|---|
   | `SIMD_PATHS_MILESTONE_STATE.md` | SIMD Paths (v2.1 §9B) | **R0581** (Full Height, the 283 PAL lines, 784 x 572) and **R0582** (the picture clean on core 2, rule L1) are **FROZEN 2026-12-07 in ONE step** (his "a: sì, vale per R0581 (Recommended)", "b: tutte e due in un passo" — a departure from rule 4 by his choice, not a precedent — and "a: lascia così (Recommended)"; merge `ea8e9511`, records `059ff565`, `releases/R0582_Clean_Core2/docs/gate5_freeze.txt`): R0581's rule L read on R0582's combined image (S1 repeat PASS, t=10 +78 µs, worst -1920 at t=110, fcmax 132 µs); clean-clone verify exit 0; no Frozen Reference correction. **R0561** (Lazy CIA, ADR-0022 A1; exact: T2 identical, Oracle ε = 0) is **FROZEN 2026-12-08** (S1 PASS on Spooky rule L, 73/73 windows, worst t=110 -1752 µs, `docs/gate4/reading_s1_final.txt`; his "a: congela e unisci (Recommended)", `docs/gate5/risposta_freeze.md`; merge `e53c8077`, records `fab5e802`, `releases/R0561_Lazy_CIA/docs/gate5_freeze.txt`; clean-clone verify exit 0; no Frozen Reference correction). R0583 rebases onto it (it lands second). **R0583** (Gate 0, the Roadmap's NEON paths; branch `r0583-gate0`) opened 2026-12-07 on his "Ok se riesci avvia in parallelo anche la milestone SIMD Paths": Gate 0 done, his answers "d: apro una release NEON" and, for the path, "c: tutte e due" (Denise's sprite phase and Paula's mix and filter in one release; `releases/R0583_NEON_Paths_Gate0/docs/gate0/risposte.md`); Gate 1 four revisions, Gate 2 three rounds on Opus (PASS WITH CHANGES, applied), **RATIFIED 2026-12-08** ("a: assembly, forma B (Recommended)", "a: elenco chiuso (Recommended)", "a: un avvio, guadagno non misurato (Recommended)", "a: sì, NEON di default (Recommended)", "a: ratifico (Recommended)"; ADR-0094; `docs/gate1/risposte_ratifica.md`); **S1 PASS** (rule L 73/73, worst t=325 -28 µs, on the base's bench DF1 ARKANOID.ADF; `docs/gate4/reading_s1.txt`) and his **"a: congela e unisci (Recommended)"** (`docs/gate5/risposta_freeze.md`): **FROZEN 2026-12-09** (merge `2d65220e`, records `fe7ea1eb`, `releases/R0583_NEON_Paths/docs/gate5_freeze.txt`; clean-clone verify exit 0; no Frozen Reference correction). **R0584** (the games campaign's corrections, under this register like R0565; branch `r0584-gate0`) **opened 2026-12-10 at Gate 0**. The research `research-games-campaign` (`docs/research/games_campaign/` on that branch: 142 titles, 105 reach gameplay with the Oracle PASS) has his answers: "a: come R0565 (Recommended)", "a: piccole, poi prefetch (Recommended)", "b: regola da WinUAE/vAmiga", "a: fuori campo (Recommended)", then "a: prima la fonte (Recommended)" and "a: nella release delle piccole (Recommended)" (`risposta.txt`). In R0584: the drive motor latch (ADR-0061 C-DM11), the CIA mirrors (ADR-0016), PAD2 in the Reference, Rainbow Islands' Copper rule as a declared convention; **RATIFIED 2026-12-10** (his Q1-Q7 "a", `releases/R0584_Games_Campaign_Corrections/docs/gate1/risposte_ratifica.txt`: ADR-0061 A4, ADR-0016 A2, ADR-0034 A4); Impossible Mission II stays open (R-AUD-DATPEND), Rainbow Islands moved to R0585; Gate 3 done on Sonnet (verify exit 0, goldens unchanged; the host bench, first over +3 %, recovered to +0.3/+0.2/-0.2 % with the CIA fold out of line, SC1 SAME, SC2 read16/write16 +4; record 11b); the two-row sitting **PASS** (2026-12-11: `kernel8-r0584-f-spooky` rule L 73/73, worst t=325 -94 µs; `kernel8-r0584-h-wb13` board Oracle PASS over 13,109 fields; `docs/gate4/reading.txt`) and his **"a: congela e unisci (Recommended)"**: **FROZEN 2026-12-11** (merge `79cbfd52`, records `7dd40599`, tag `frozen-reference-r0584`, the tenth correction; `releases/R0584_Games_Campaign_Corrections/docs/gate5_freeze.txt`; clean-clone verify exit 0; register rows R-AUD-DATPEND, R-CIA-CORNER-00/-11, R-CIA-NODE014B-PATTERN, R-DM-MTR-PREV). **R0585** (Rainbow Islands: a taken SKIP over a refused MOVE halts the Copper, ADR-0027, a declared convention from WinUAE/vAmiga under his §6.4 waiver; his "a: piccola release dopo R0584 (Recommended)"; branch `r0585-gate0`) opened 2026-12-10 at Gate 0 (his Q1-Q5 "a": the two slots spent, R-COP-SKIP-MOVEONLY a register row, Sonnet, sitting Spooky rule L + a board Oracle on Rainbow Islands, the eleventh Reference patch); **RATIFIED 2026-12-10** (his Q1-Q4 "a", `docs/gate1/risposte_ratifica.txt`: ADR-0027 A2, CC-50; the §2.3.1 reading accepted); Gate 3 on Sonnet (verify rc=0 on the fourth run, after his "a: tolgo gli apostrofi, quarta corsa (Recommended)"; Oracle ε = 0 serial and cores, 35/35 titles, the rule firing on Rainbow Islands only); the two-row sitting **PASS** (2026-12-12: `kernel8-r0585-f-spooky` rule L 181/181, no negative window, worst +7 µs at t=325; `kernel8-r0585-h-rainbow` board Oracle PASS over 10,011 fields, click at field 1678; `docs/gate4/reading.txt`) and his **"a: congela e unisci (Recommended)"**: **FROZEN 2026-12-12** (merge `9ebca7a5`, records `0e37c7ca`, tag `frozen-reference-r0585`, the eleventh correction; `releases/R0585_Copper_Skip_Halt/docs/gate5_freeze.txt`; clean-clone verify exit 0; register row R-COP-SKIP-MOVEONLY). **R0586** (the 68000 prefetch queue, his "a: piccole, poi prefetch (Recommended)", whose option read "parte solo se la trova"; branch `r0586-gate0`) **opened 2026-12-12 at Gate 0** on his "si"; Gate 0 found no authorized source (the MC68000 manuals are silent, the AHRM gives existence only); his "b: parte con la deroga §6.4", "b: tutte le forme come negli emulatori", "a: niente più errore (Recommended)", "a: Spooky + King's Quest I (Recommended)"; Gate 2 on Opus PASS WITH CHANGES (applied, confirmed); **RATIFIED 2026-12-12** (his eight "a", `docs/gate1/risposte_ratifica.txt`: ADR-0035 amendment CC-51, JSR as vAmiga and the SR family as WinUAE, the twelfth Reference patch, the SingleStepTests vectors); Gate 3 on Opus done; the two-row sitting (2026-12-13) **FAILED rule L** on Spooky (t=10 -6354, t=120 -12739 µs; lower than R0585 in all 78 windows) while KQ1's board Oracle PASSed over 7,645 fields (`docs/gate4/reading.txt`); his "a: torno al Gate 3, abbasso il costo (Recommended)": Gate 3 reopened on Opus to cut the queue's cost (board-flags bench +9.4 % → +2.23/+2.53/+2.86 %); the second sitting on the boosted machine (2026-12-13) **PASS** (`kernel8-r0586-f-spooky` rule L 76/76 with --expect-boost, worst +2,984 µs at t=325; `kernel8-r0586-h-kq1` board Oracle PASS over 14,279 fields; `docs/gate4/reading_2.txt`) and his **"a: congela e unisci (Recommended)"**: **FROZEN 2026-12-13** (merge `16660507`, records `ba7314c0`, tag `frozen-reference-r0586`, the twelfth correction; `releases/R0586_CPU_Prefetch_Queue/docs/gate5_freeze.txt`; clean-clone verify rc 0, 39,548 PASS; register rows CC-51, R-PQ-DISAGREE, R-PQ-DMA, R-AE-PREFETCH open). After it, his "3" (2026-12-13, `docs/closures/2026-12-13_dopo_r0586/`): the SIMD Paths closure and State of the Art's opening proposed in parallel with the research `research-games-next` (Opus; the campaign's remaining titles); the closure and the opening wait for his approval. The research `research-lead-20ms` (Fable; `docs/research/lead_20ms/` on that branch) answered his "+20 ms": unreachable without latency; his "a: No, niente ritardo", "a: Resta com'è (Recommended)" (Manifest §4.4 unchanged), "a: Sì, la provo (Recommended)"; the arm_boost=1 sitting (1.8 GHz) held rule L 77/77, worst window +7 → +3105 µs; his "a: Sì, release prima di R0586 (Recommended)". **R0587** (arm_boost=1 in the shipped config.txt, ADR-0049 A1; branch `r0587-gate0`; all Gates on Sonnet) opened 2026-12-13 at Gate 0; **RATIFIED 2026-12-13** (his Q1-Q4 "a", `releases/R0587_ARM_Boost/docs/gate1/risposte_ratifica.txt`); Gate 4 the made boost sitting (his Q3 "a: vale la prova già fatta (Recommended)"); his **"a: congela e unisci (Recommended)"**: **FROZEN 2026-12-13** (merge `65bf8d65`, records `4e1dc70b`, `releases/R0587_ARM_Boost/docs/gate5_freeze.txt`; clean-clone verify rc=0, 38,781 PASS; kernel bytes R0585's; no Frozen Reference correction, no tag; register rows R-ARM-BOOST-REV, R-ARM-BOOST-THERM, R-BOOST-CYC). The research `research-simd-more` (where more SIMD pays) is **CLOSED 2026-12-09 with no release** (his "e: niente, chiudo la ricerca"; `docs/research/simd_more/risposta.txt` on that branch). No Pico images from now on (his "c: non mi serve piu' il Pico"). **R0580** (the window past the line's wrap, the ninth Frozen Reference correction) is **FROZEN 2026-12-05** (his "a: congela e unisci (Recommended)"; `releases/R0580_Right_Edge/docs/gate5_freeze.txt`). |

   - **The shipped image** is `kernel8-r0586-shipped.img` (from 2026-12-13: R0587's configuration plus R0586's 68000 prefetch queue; sha256 `b1b5ad56c2486c7092110c2a7429af6746d31d42d7cea99709e734097b2ac1c1`; `config.txt` with `arm_boost=1`, sha256 `67d3d3ba…0de4`). Before it, `kernel8-r0587-shipped.img` (from 2026-12-13: R0585's kernel byte for byte, sha256 `685a583b4cf20f88f2666074e8e9144038b4c0b9f9edbb2f0cda68ded26bc1a2`, with `arm_boost=1` in its `config.txt`, sha256 `f1e30de2…4316`, the CPU at 1.8 GHz on later Pi 4B; back out by removing the line or `arm_boost=0`). Then `kernel8-r0585-shipped.img` (from 2026-12-12: R0584's machine plus R0585's Copper rule, a taken SKIP over a refused MOVE halts the Copper; the same kernel at 1.5 GHz). Before that, `kernel8-r0584-shipped.img` (from 2026-12-11: R0583's machine plus R0584's corrections, the drive motor latch, the CIA mirrors and PAD2 in the Reference; sha256 `3062a9943f4587813f65d3e68938b63ca48796ac34cfacb46bd75f352bea1833`). Then `kernel8-r0583-shipped.img` (R0581+R0582+R0561+R0583, from 2026-12-09: the tall picture 784 x 572, the clean on core 2, the lazy CIA, the NEON kernels on by default; the Pi 4's own USB with two players, the keyboard, the mouse, the external drives and the menu; the bytes of the sat `kernel8-r0583-f`; sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`; its `config.txt` carries `max_framebuffer_height=1500`). The last RP2040 image is `kernel8-r0580-p-shipped` (sha256 `29bd591a6154d89107d85a671ced2dfc608ce500591cd9c75483ed634e15692c`; his "c: non mi serve piu' il Pico"). The rollback order is `kernel8-r0587-shipped`, then `kernel8-r0585-shipped`, then `kernel8-r0584-shipped`, then `kernel8-r0583-shipped`, then `kernel8-r0561-shipped` (sha256 `342f2397…b309`), then `kernel8-r0582-shipped` (sha256 `9eedb7df…3262`), then `kernel8-r0580-shipped`, then `kernel8-r0579-shipped`, then `kernel8-r0578-shipped`, then `kernel8-r0577-shipped`, then `kernel8-r0575-shipped` (the Pico), then `kernel8-r0572-shipped` (the Pico). The Frozen Reference is corrected twelve times; the latest tag is `frozen-reference-r0586`. `check_cck_structure.sh`'s base moved at R0586's freeze (R0586's sat F Spooky image `r0586-f`, kernel `7b46b9dd…`, ELF `52b9b2a4…`; before it R0585's, then R0584's, then R0583's, then R0561's, then R0582's, then R0580's); there is no P base.
   - **Governing texts:** Manifest v2.2, Roadmap v2.4 (see "Where things live").
   - **Every other `*_STATE.md` file is closed history**, kept for precedent, not a resumption point.
   - **How this item is kept** (Francesco, 2026-11-25): it holds only the current state and is updated in place when the state changes; dated notes ("Fixed, not worked around") are never written here, only in the state files. Its full text until 2026-11-25 is in `docs/history/claude_md_item1_until_2026-11-25.md`.
2. That file's own opening section names everything else to read
   (Manifest, Roadmap, ADRs, `CONCURRENT_RELEASE_PROTOCOL.md`) and how
   to resume. Follow it.
3. This repository operates under Francesco's standing COMPREHENSIVE
   AUTONOMY grant: once oriented, resume work without stopping to ask
   for confirmation between releases.

**The one named exception, with no exceptions of its own: actual
Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone. Never attempt it, never simulate having
done it, and stop and hand off cleanly when a release reaches that
step.**

This bootstrap covers release work in general, whatever the active
state file names. *(R0400: it used to say "CPU Architecture milestone
release work"; that milestone closed at R0324.)* A
one-off question, exploratory Research (Roadmap §6 — no Gates, no
Freeze, may be discarded), or anything clearly outside the release flow
can be answered directly, without invoking the full chain above.

## Non-negotiables

These hold even under a compacted or partial context — they are the
backstop for when the full Manifest isn't in front of you mid-session.

- **Architecture before implementation** (§4.1): specification and
  design precede code, always.
- **No Magic** (§7.2): every behavior traces to a documented reason. No
  hidden compatibility hacks, no unexplained constants.
- **No Fabricated Knowledge** (§6.4): uncertain hardware behavior is
  investigated against the Authorized Technical Ground Truth (§4.3.1 —
  Amiga Hardware Reference Manual, ROM Kernel Reference Manuals,
  MC68000 Programmer's Reference Manual), never guessed.
- **Smallest Correct Change** (§6.5): no incidental refactoring inside
  a feature release.
- **Priority order when solutions conflict** (§7.3, v2.0): Historical
  Fidelity → Architectural Correctness → **Performance** →
  Maintainability → Reproducibility → Development Convenience — and
  above the whole order, never traded, **scanline determinism** (§4.4).
  *(v1.x had Performance fifth; Francesco ratified the change
  2026-09-29.)*
- **Authority order while a release is open** (§11.1): Manifest →
  Active Release Document → Approved Specifications → Acceptance Tests
  → Existing Implementation. Code never overrides an approved spec.
- **Architectural Authority** (§6.3): core architecture, repository
  structure, development philosophy, and HAL boundaries are never
  modified unilaterally. Propose, explain impact and alternatives, wait
  for approval.
- **Final authority** over architecture, Manifest content, and release
  approval rests with Francesco, always (Preface, *Human and AI
  Collaboration*).

## Where things live

- `Aminds_Development_Manifest_v2.2.md` — normative. **RATIFIED 2026-11-09**
  ("R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"; `docs/manifest_v2_2_covering_note.md` is its decision record):
  v2.1's machine with Denise allowed up to the record queue's depth behind
  the bus process (no step-boundary or field-end wait), collision bits
  entering `CLXDAT` at a read (the one cross-core wait inside a line), the
  sinks fed later in the same order. The shipped machine runs it from R0555's
  freeze (2026-11-14).
- `Aminds_Development_Manifest_v2.1.md` — history from 2026-11-09. **RATIFIED 2026-10-02**
  (`docs/manifest_v2_1_covering_note.md` is its decision record): one **bus
  process** — the 68000, the Copper, the Blitter, Agnus's arbitration, the
  audio and disk DMA, the drive, the serial port, the CIAs — runs the
  Frozen Reference's loop whole inside the line; Denise (one line behind),
  Paula's output, the HAL-side models' host-facing halves and presentation
  are the line-granular processes; ε = 0.
- `Aminds_Development_Manifest_v2.0.md` — history: the constitution
  **ratified 2026-09-29** (`docs/manifest_v2_0_covering_note.md` is its
  decision record). v1.3 governed until that day and is the Manifest the
  Frozen Reference was built under.
- `Aminds_Strategic_Roadmap_v2.4.md` — non-normative. **Current since
  2026-11-24** (approved by Francesco, "a: approvo (Recommended)";
  `docs/roadmap_v2_4_covering_note.md`): v2.3 plus one milestone,
  **External Drives** (DF1–DF3 as PAL machine profiles, DF0 alone by
  default, the others connected by a configuration on the SD card; the F12
  menu's four tabs on F1–F4 with a drive light each, menu-only), opened
  2026-11-24 beside SIMD Paths and Native USB Input with its own state file,
  in parallel now (his R3 a); no Manifest change (R0570's G1 a).
- `Aminds_Strategic_Roadmap_v2.3.md` — history from 2026-11-24. **Current from
  2026-11-22 to 2026-11-24** (approved by Francesco, "a: approvo (Recommended)"; to the
  points N1-N7, "a: tutte raccomandate (Recommended)";
  `docs/roadmap_v2_3_covering_note.md`): v2.2 plus one milestone, **Native
  USB Input** (keyboard, mouse and joystick on the Pi 4's own USB, decoded
  on core 3; the RP2040 the rollback), opened 2026-11-22 beside SIMD Paths
  with its own state file; and one correction, §9B's "Manifest v2.2
  governs" (his N7 b).
- `Aminds_Strategic_Roadmap_v2.2.md` — history from 2026-11-22. **Current from
  2026-11-16 to 2026-11-22** (approved by Francesco, "Roadmap v2.2: «approvo» ; Q5, il
  font: a, disegnato da noi"; `docs/roadmap_v2_2_covering_note.md`): v2.1
  plus one milestone, **Disk Menu** (an F12 menu choosing DF0's diskette
  from the card; DF0 only, the machine running, a project-drawn font). It
  opened 2026-11-16 beside SIMD Paths with its own state file (his "1:a"). *(2026-11-17: this said its opening awaited his answer on running beside SIMD Paths, true only until 2026-11-16. Fixed, not worked around.)*
- `Aminds_Strategic_Roadmap_v2.1.md` — history from 2026-11-16. **Current
  from 2026-10-02** (approved with Manifest v2.1).
- `Aminds_Strategic_Roadmap_v2.0.md` — history. **Current from
  2026-09-29 to 2026-10-02**: nine milestones to *State of the Art* (§9B), the v1.x
  milestones kept as history (§9A). *(v1.5 was current from 2026-09-13,
  when Francesco instructed the addition of the **Platform
  Input** milestone (keyboard, mouse, joystick, and floppy drives
  virtual via ADF files), placed after Historical Boot and before
  Historical Validation. v1.5 also repaired a v1.4 defect: Section 7's
  sequence diagram had never listed Platform Output. Milestone order
  *(2026-09-04: this bullet said v1.3; v1.4 has been the current
  Roadmap since 2026-08-26 — it carries the Platform Output milestone,
  the performance measurement cadence and the held build reserve, and
  the state file has cited it since R0404. Fixed, not worked around.)*
  and current scope.
- **The active state file named in item 1 above** — the resumption
  point. *Named there and nowhere else, deliberately (R0400): this
  bullet used to name `CPU_MILESTONE_STATE.md` as "the active
  milestone", which item 1 had already declared closed history. A
  document that names the active state file in two places will
  eventually disagree with itself, and this one did.*
- `CPU_MILESTONE_STATE.md`, `MACHINE_TIMING_MILESTONE_STATE.md`,
  `MEMORY_SYSTEM_MILESTONE_STATE.md` — closed history, kept for
  precedent. Not resumption points.
- `docs/guides/GATE0_RESEARCH_PROTOCOL.md` — the Gate 0 research
  protocol: the two-family source discipline (completeness; source
  weighting) every Gate 0 research record is checked against at
  Gate 2. Installed 2026-08-28 by Francesco's instruction after six
  defects in two families across R0404–R0411.
- `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` — concurrent release batching
  (dependency gating, serialized integration, rollback) and the Gate
  Model Policy (which model runs which Gate — see below).
- `docs/adr/NNNN-*.md` — architectural decision records, one per
  significant architectural choice.
- `releases/RXXXX_ShortName/` — one folder per release: Release
  Document, `specs/`, `tests/` (`host/`, `target/`), `docs/`
  (validation evidence summaries), `src/` (Manifest §30.2).
  **A release's NEW tests go in that release's own `tests/`** — never
  appended to an older release's test file because its harness is handy
  (Francesco, 2026-09-22, after R0480 and R0482 wrote their cases into
  R0463's file). Reuse a harness by including it from the new file;
  amending an older release's assertions because a ratified rule changed
  is the one thing that still belongs where the assertion lives. *(R0455:
  these two bullets gave the paths as `ADR-*` and `RXXXX_ShortName/`.)* Release identifiers are sequential and permanent
  (§10.1) — never reused, even for an abandoned release.
- `.claude/settings.json` — project-scope configuration, versioned.
  **It carries no model pin.** *(R0400: this bullet described the
  Machine Timing design-phase pin as current. That phase closed
  2026-08-24 — this file's own override section says so — and the pin
  was never actually committed; it lived on disk only. Verified: the
  file contains a `permissions` block and nothing else.)* If a future
  phase pins a model, it changes by commit at a phase boundary, never
  mid-session.
- `.claude/agents/` — three subagents for Gate *escalation only*, never
  for the common case:
  - `gate-architecture-review` (Opus) — Gate 2, when Gate 0 already
    flagged genuinely new architecture or CPU state.
  - `gate-new-mechanism-implementation` (Opus) — Gate 3, same trigger,
    after Gate 2 passes.
  - `gate-deep-investigation` (Fable) — one specific Gate 3/4 finding
    that needs primary-source investigation, not a whole Gate.

  Invoke these explicitly by name. They are not auto-triggered by
  description-matching (Gate Model Policy, rule 14).

## Model policy in one line

Default Sonnet for every Gate of every release. Escalate only when
Gate 0's own dependency analysis finds genuinely new architecture or
CPU state — decided once, not re-decided per Gate. Full policy and
reasoning: `CONCURRENT_RELEASE_PROTOCOL.md`, section "Gate Model
Policy."

## Model changes are never a reason to stop

A standing rule, subordinate only to the Gate Model Policy itself:
**no session ever pauses work to ask Francesco to switch models.**
`/model` is a human-only CLI command; the session cannot execute it,
and must not request it. Model selection in this repository happens
through exactly three autonomous channels: session start (the
project's `.claude/settings.json`, or a `--model` flag Francesco
chooses himself), automatic per-request fallback (`fallbackModel`),
and subagent boundaries (frontmatter `model:`, or an explicit
per-invocation `model` override on the Agent tool). If the model a
policy calls for cannot be arranged through those channels, state the
gap explicitly in the step's artifact and continue on the model
actually in force — a recorded deviation, per rule 14, not a stalled
release.

## Machine Timing milestone — design-phase model override (CLOSED 2026-08-24)

> **This section is retained for the record; the phase it governed is
> closed.** The design phase ended with ADR-0015's Gate 2 (two Fable
> passes, union applied) and the pin's removal — which revealed the pin
> had never been committed: it lived on disk only, the perpetual
> uncommitted `.claude/settings.json` modification observed since
> R0328. Outside Machine Timing, model selection follows the Gate Model
> Policy's ordinary rules; the Memory System milestone starts with NO
> milestone-specific pin unless Francesco sets one.


Francesco has determined that the Machine Timing milestone (Roadmap
§9 — reconstructing deterministic historical timing and interleaving
it with the CPU model, DMA, and bus arbitration) is the most
architecturally complex and highest-risk phase of the project to
date. This overrides the Gate Model Policy's Sonnet/Opus default
(`CONCURRENT_RELEASE_PROTOCOL.md`, rules 11-13) for that milestone's
own **design phase only** — research, architecture design, technical
specification drafting, and this phase's own approval review (i.e.
everything up to and including Gate 2's Architecture Review verdict):

- **Primary model: Fable, effort Max**, for every step of research,
  design, technical specification, and approval review during the
  Machine Timing milestone's design phase. This user's own
  `~/.claude/settings.json` *(2026-09-09: this used to say "already forces `effortLevel: max` globally"; the file carries no `effortLevel` key today — read it, do not assume it)* was configured to force `effortLevel: max`
  globally — confirm Max effort is actually in effect for the work at
  hand rather than assuming it silently, per the No Magic Principle
  (Manifest §7.2). Confirming means reading the settings actually in
  force (this repository's `.claude/settings.json` and the user-level
  `~/.claude/settings.json`) and stating model and effort at the top
  of the step's artifact — never pausing the work to ask.
- **Fallback: Opus, effort Max**, engaged only once Fable is actually
  unavailable for the request at hand (rate-limited or otherwise
  inaccessible) — never substituted pre-emptively. Under the
  mechanism below this fallback is applied automatically, per
  request, by Claude Code itself (`fallbackModel`), which retries
  Fable on the next request rather than staying on Opus. One honest
  limitation, recorded here so it is not magic: the session cannot
  always observe that a given response was served by the fallback
  (Francesco can — the CLI shows it). The no-silent-escalation
  discipline (`CONCURRENT_RELEASE_PROTOCOL.md`, rule 14) is therefore
  kept in two parts: (a) every design-phase artifact opens by stating
  the model and effort the step was *configured* to run on, read from
  the settings files, not assumed; (b) every fallback the session can
  observe — a `model: fable` subagent invocation that fails and is
  retried on `model: opus`, or any fallback notice visible in
  context — is recorded explicitly in that step's artifact, with its
  reason. Session-level fallbacks only Francesco can see remain his
  to flag; the configured-model statement in (a) is what makes that
  audit possible.
- **Mechanism — autonomous by construction:** the design-phase pin
  lives in this repository's own `.claude/settings.json`, versioned
  in git:

  ```json
  {
    "model": "fable",
    "fallbackModel": ["opus"]
  }
  ```

  Every session opened in this repository therefore *starts* on
  Fable; there is no mid-session switch to perform, and none may be
  requested (see "Model changes are never a reason to stop" above —
  this section's previous wording, "run `/model fable` before
  starting", is retired for exactly that reason; see git history).
  For design-phase work the orchestrating session simply proceeds
  (Gates 0-1, per rule 15's protocol-level mechanism). For Gate 2's
  Architecture Review, invoke the `gate-architecture-review` subagent
  with an explicit `model: fable` override (falling back to
  `model: opus` only once Fable is confirmed unavailable for that
  specific invocation) — see that file's own "Machine Timing
  milestone override" section for the exact wording. The
  `gate-deep-investigation` subagent carries the same override for
  its own use during this milestone's design phase; see that file.
  Two boundary notes. First, the pin is repository-wide while it
  stands: a session Francesco opens for work *outside* the design
  phase during that window (ordinarily none — e.g. an escalated
  release's own Gate 3+ under the Concurrent Release Protocol) is his
  to start as `claude --model sonnet`, since CLI arguments take
  precedence over project settings — a session-start choice, never a
  mid-session switch; subagents are unaffected either way, because
  their frontmatter `model:` takes precedence over the session's
  model. Second, when the design phase closes (Gate 2 verdict carried
  to Francesco's approval), the pin is removed by deleting the two
  keys from `.claude/settings.json` (or the file, if nothing else
  lives in it) in an ordinary commit — a closure step the session
  performs itself and records in the milestone state file.
- **Scope boundary:** this override applies only to the phase named
  above, and only to Gates 0-2. `gate-new-mechanism-implementation`
  (Gate 3) is deliberately NOT included: unlike research, design, and
  specification, implementing an already-approved design is the same
  mechanical shape whether or not the design phase that preceded it
  ran on Fable, and the Gate Model Policy already trusts Opus with
  Gate 3 for every other escalated release. Whether a Machine Timing
  release's own Gate 3 also needs Fable/Opus is a decision for that
  release's own Gate 2 Architecture Review to make explicitly and
  record — the same per-release, evidence-based discipline rule 10
  and rule 14 already require — not a blanket decision made here in
  advance for the whole milestone. Gate 4 acceptance testing and Gate
  5 freeze for Machine Timing releases follow the Gate Model Policy's
  ordinary rules (Sonnet by default, Opus escalation per rule 13)
  unless Francesco extends this override explicitly. None of this
  changes anything about the CPU Architecture milestone's own model
  policy above.

## Build & validation

Do not assume a build/test invocation. CMake is in use
(`CMakeLists.txt` at the repo root), and exact targets/commands have
evolved across releases. Check `CMakeLists.txt` and the most recent
frozen release's own test-running notes **in the active state file
named in item 1** before running anything *(R0400: this said
`CPU_MILESTONE_STATE.md`, which is closed history)* — prefer whatever a recent release already
used successfully over guessing a new invocation.
