# ADR-0044 — Gate 2/Gate 3 history (moved from the ADR at Gate 5)

Per the project's ratified-ADR-text discipline, the ratified ADR-0044
carries clean decisions/alternatives/consequences; the Gate 2 attempt
trail, its conditions, and the Gate 3 design notes live here.

## Model and effort

- Gate 0/1 ran on Opus (user `~/.claude/settings.json` `"model": "opus"`;
  the project `.claude/settings.json` carries `permissions` only, no model
  pin). Gates 0/1 on Opus is a rule-13 deviation recorded under rule 14;
  Gate 0's own dependency analysis then escalated Gates 2 and 3 to Opus
  because R0436 introduces a genuinely new HAL boundary (§6.3).
- Effort level could not be confirmed from either settings file (neither
  contains an `effortLevel` key, despite CLAUDE.md asserting a global Max
  pin); recorded as a gap rather than asserted — in both Gate 2 reviews
  and the Gate 3 implementation.

## Gate 2 attempt 1 (blind Opus) — FAIL, bounded remediation

`gate2_review_attempt1.md`. Two blockers, both re-derived from the code:

- **B1 — the load-bearing call-site/layer error.** The draft placed the
  sink call in the machine layer "at `den_tick`'s `hpos == 0`", claiming
  "no `src/machine` engine change." Unimplementable: the line-publication
  swap is at the top of `den_tick`, reached only inside the bus per-CCK
  loop (`enter_one_cck`); `am_machine_step` is instruction-grained and
  never sees an individual `hpos == 0`. Remediation: the sink is a
  NULL-guarded per-CCK hook on `am_bus_t` (the R0396 trace-hook shape),
  called from `enter_one_cck`, wired at `am_machine_init`; "no engine
  change" corrected to "one optional hook in `am_bus.c`". Chipset
  placement rejected (§14.2/§14.3); machine-level polling rejected
  (misses the instant, hides a "no step crosses two scanlines" invariant).
- **B2 — fabricated provenance (§6.4).** The "VideoCore mailbox proven
  in-repo (`guest.c`'s clock query)" claim was false: `guest.c` on main
  reads the clock via the ARM generic timer `cntpct_el0`/`cntfrq_el0`;
  no mailbox client exists in `src/`. The mailbox client lives only in
  the research-branch RTF instruments. Corrected: the mailbox is a
  bring-up VERIFY, documented, not proven in the shipped tree.

Conditions: **C1** relocate+restate the call site; **C2** add a static
discipline guard for the new outward edge; **C3** name the single-buffer
present policy the free-running draw embeds; **C4** strike the false
provenance; **C5** settle `on_frame`'s payload for interlace. All applied.

## Gate 2 attempt 2 (blind Opus) — PASS WITH CONDITIONS

`gate2_review_attempt2.md`. Both blockers re-verified closed against the
code: B1 — the per-CCK bus hook reaches the completed line exactly once
(the sole CCK-advance chokepoint; the completed buffer stable the full
C-DN8 window), the "not an engine" wording honest, the layering clean;
B2 — no mailbox client in the shipped tree. Two conditions:

- **attempt-2 C1** — the release document still excluded "any
  `src/machine/` engine change" and called the machine model "untouched",
  contradicting the corrected D2/D6 (a blast-radius-sweep miss). Swept.
- **attempt-2 C2** — the C2 discipline guard was unenforceable as
  phrased (a function-pointer call is not greppable). Made greppable via
  its one data source: `am_chipset_display_line(` appears in
  `src/machine/*.c` only in `am_bus.c` (zero `src/` callers before this
  release). Applied.

## Gate 3 design notes (from attempt 2, non-blocking) — implemented

- Fire the sink only on an `AM_OK` tick.
- `on_line` before `on_frame` at the field wrap.
- Guard the zero-`units` startup line on the accessor's own validity,
  not on `hpos == 0` alone.

## Gate 3 rule-14 deviations (from `gate3_implementation_notes.md`)

- **D-1** — the E3 wiring is a machine-layer helper
  (`am_machine_attach/detach_display_sink`) the platform calls, not a
  literal call inside `am_machine_init` (which cannot name a HAL sink
  without §14.3 leakage). The boundary is exactly as ratified.
- **D-2** — `am_bus.h` forward-declares `struct am_display_sink` rather
  than `#include`-ing the header, preserving the header's no-type-content
  discipline (§16.2/§16.3); the include is in `am_bus.c`.
- **D-3** — the discipline check also excludes `am_chipset.c` (the
  accessor's defining TU), following check (4)'s M-25 defining-TU
  exclusion; the guard's intent (no *caller* outside `am_bus.c`) is met.
- **D-4** — the `am_machine_t` struct-size figure moved 1,319,000 →
  1,319,008 (one pointer), caught by the R0398/F-3 assertion inside
  `verify`, working as intended.
