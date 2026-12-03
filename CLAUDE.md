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

1. Read the active persistent state files. **Currently THREE open milestones, side by side** (release numbers are one sequence across them; integration into `main` is serial, `CONCURRENT_RELEASE_PROTOCOL.md` rule 4):

   | State file | Milestone (Roadmap) | Where it stands |
   |---|---|---|
   | `EXTERNAL_DRIVES_MILESTONE_STATE.md` | External Drives (v2.4) | P1 **R0570**, P2 **R0571** and P3 **R0572** (the F12 tabs F1-F4, the drive lights, the external drives in the shipped image; ADR-0086 A3 and ADR-0091 A1) FROZEN; R0572 FROZEN 2026-11-28 (all four boots PASS, his "a: congela e unisci (Recommended)"), merged to `main`; the milestone's three phases are done. A fourth phase, **R-XD-FRAME** (the F12 menu's margin and border, his request), P4 **R0575** (ADR-0086 A5, spec revision 3; RATIFIED 2026-11-29, "a: ratifico, due avvii (Recommended)"), is **FROZEN 2026-11-30** (his "a: congela e unisci (Recommended)"), merged to `main`: Gate 3 on the host (the verify on a clean clone VERIFY_EXIT=0, 35,487 [PASS]; T-ID PASS on F and H; the images without the menu byte-identical), the sitting PASS on both boots (his nine answers yes; rule L held, worst with the menu open +58 us, worst of the run -1,898 us); **the shipped image changes to `kernel8-r0575-shipped.img`** (the sitting's image byte for byte, `854bb47b…`); R-XD-FRAME and R-FR-RULEL closed, R-FR-NONEXT and R-FR-H stand; `releases/R0575_Menu_Frame/docs/gate5_freeze.txt`. |
   | `NATIVE_USB_INPUT_MILESTONE_STATE.md` | Native USB Input (v2.3) | P1 R0566, P2 R0567 and P3 **R0568** (the enumeration on core 3; ADR-0090 with A1 and A2, spec revision 7, RATIFIED) FROZEN; R0568 FROZEN 2026-11-25 (S2b PASS under revision 7), merged to `main` after R0571; the shipped image unchanged. P4 **R0573** (the USB keyboard: the virtual wire), branch `r0573-gate0`: Gates 0-2 done, **RATIFIED 2026-11-26** (spec rev 5, ADR-0093, ADR-0090 A3, ADR-0086 A4; his D1 a keyboard alone, D2 a and D3 a deferrals to P6, D4 a Shell diskette); **R0573 FROZEN 2026-11-29**, merged to `main` (his "a: congela e unisci (Recommended)"): Gate 3 and Gate 3b done on the host (the verify on a clean clone VERIFY_EXIT=0, 35,480 [PASS]), the repeated sitting S3a PASS (both boots); the shipped image UNCHANGED (the keyboard stays behind `AMINDS_USB_KBD`, off, until P6; the default images byte-identical to `kernel8-r0572-shipped.img`); the Shell's freeze under a long held key is R-MACH-SHELLFLOOD (a full 255-character line, AmigaDOS's maximum; **CLOSED 2026-11-30** as real Amiga behaviour by his test, "il comportamento è in linea con l'A500"); `releases/R0573_USB_Keyboard/docs/gate5_freeze.txt`. P5 **R0574** (mouse and joystick, branch `r0574-gate0`) RATIFIED 2026-11-26; **R0574 FROZEN 2026-12-01**, merged to `main` (his "a: congela e unisci (Recommended)"): Gate 3 done on the host (the verify on a clean clone VERIFY_EXIT=0, 35,790 [PASS]), the sitting S3b PASS under N-5 (both boots; the reader corrected after the first reading, with his "a: correggo il lettore (Recommended)"; images `f51bade9…` and `0069c55c…`); the shipped image UNCHANGED (`kernel8-r0575-shipped.img`; mouse and joystick stay behind `AMINDS_USB_PTR` and `AMINDS_USB_KBD`, off, until P6; the default images byte-identical with the option off; rollback `kernel8-r0572-shipped.img`); named risks R-USB-PTR-UNPLUG-BOARD and R-S3B-READER-TORN; `releases/R0574_USB_Mouse_Joystick/docs/gate5_freeze.txt`. **R0576** (R-USB-OTHERPAD: every standard USB HID joystick/gamepad, branch `r0576-gate0`, worktree `/home/francesco/aminds-build/r0576-gate0-wt`): Gates 0-2 done, four blind rounds (Opus), **RATIFIED 2026-11-30** ("a: ratifico (Recommended)"; spec revision 5, ADR-0090 A5, ADR-0093 A2; his D1 b, D2 a, D3 a, D4 a, D5 a, D6 a, D7 b, D8 a, D9 a, D10 a); the receiver's two interfaces and HP1 read from the S3b log (a "driven" prediction returns it to him); **R0576 FROZEN 2026-12-01**, merged to `main` (his "a: congela e unisci (Recommended)"): Gate 3 done on the host (the verify on a clean clone of `eaab75af` VERIFY_EXIT=0, 36,112 [PASS]; the default images byte-identical with `AMINDS_USB_PAD` off; two blind reviews of the reader `read_s4.py`, both closed), the sitting S4 PASS (one boot, his nine answers yes; q7 was written "NO" to a negative-form question and he corrected it, "ho sbagliato a scrivere, la direzione non è cambiata", after being told the FAIL; the receiver's two interfaces read `notjoy`, never driven; rule L held, 14 windows, 0 violated; TORN 0 of 332); the shipped image UNCHANGED (`kernel8-r0575-shipped.img`; the pads stay behind `AMINDS_USB_PAD`, off, until P6; rollback `kernel8-r0572-shipped.img`); R-USB-OTHERPAD closed as far as his D1 b allows, R-USB-PAD-REAL and R-USB-PAD-IDENT stand open for his decision at the milestone's closure; `releases/R0576_USB_Other_Pads/docs/gate5_freeze.txt`. **P6 R0577** (the default switch, branch `r0577-gate0`) RATIFIED 2026-12-01; **R0577 FROZEN 2026-12-02**, merged to `main` (his "a: congela e unisci (Recommended)"; the milestone's six phases are all done): the verify on a clean clone of the merge commit VERIFY_EXIT=0; the sitting S3 PASS (boot 2 by the reader, the Oracle over 15,962 fields; boot 1 PASS under his rule "b: valgono i due log insieme"); **the shipped image switches to `kernel8-r0577-shipped.img`** (the Pi's own USB for keyboard, mouse and joystick, the drives, the menu; sha256 `9fb6c822…`, the sitting's boot 1 image byte for byte; the keyboard, mouse and joystick options are on by default); the RP2040 image is `kernel8-r0575-shipped.img` (`854bb47b…`, unchanged); R-USB-PAD-REAL and R-USB-PAD-IDENT stay open by his words ("a: basta, resta annotato", "a: resta annotato"); R-USB-TWOPLAYER is its own release; `releases/R0577_USB_Default_Switch/docs/gate5_freeze.txt`. |
   | `SIMD_PATHS_MILESTONE_STATE.md` | SIMD Paths (v2.1 §9B) | **R0561** (the lazy CIA, ADR-0022 A1) held by his decision, not merged, needs a rebase onto `main`. |

   - **The shipped image** is `kernel8-r0577-shipped.img` (the Pi 4's own USB host for keyboard, mouse and joystick, the external drives, the menu's tabs and white border, 78 columns; R0577, from 2026-12-02; sha256 `9fb6c8220b4bba52c073c33cac28517813e341dfcc6ccc5ad626354ab589e8bf`). The RP2040 image (input from the Pico) is `kernel8-r0575-shipped.img` (`854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817`); the rollback order is `kernel8-r0575-shipped`, then `kernel8-r0572-shipped`. The Frozen Reference is corrected eight times; the latest tag is `frozen-reference-r0565`. `check_cck_structure.sh`'s base moved at R0577's freeze (R0577's F Spooky image; before it R0572's).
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
