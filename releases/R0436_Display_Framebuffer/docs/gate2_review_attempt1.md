# R0436 — Gate 2 Architecture Review (attempt 1, blind & independent)

- **Reviewer:** `gate-architecture-review` subagent, invoked by name for
  R0436's Gate 2 (a genuinely new HAL boundary — Gate 0's F-PO2 finding,
  not re-litigated here).
- **Model in force (read from both settings files, per No Magic §7.2):**
  project `/home/francesco/projects/Aminds/.claude/settings.json` carries
  a `permissions` block **only — no `model` pin**; user
  `/home/francesco/.claude/settings.json` carries `"model": "opus"`. The
  session therefore runs on **Opus**, which is what Gate 0's rule-13
  escalation for a new HAL boundary calls for — consistent, no deviation
  to record. This is **not** the Machine Timing design phase (closed
  2026-08-24, CLAUDE.md), so no `fable` override applies and the
  subagent's frontmatter Opus default governs.
- **Effort observation (honest, per §7.2):** CLAUDE.md states the
  user-level settings force `effortLevel: max` globally. The user
  settings file **as read for this review does not contain an
  `effortLevel` key** (it contains `permissions`, `model`,
  `agentPushNotifEnabled` and nothing else); neither does the project
  file. I therefore cannot confirm the effort level from the settings
  files and record that gap rather than assert Max silently. The review
  was performed at full depth regardless.
- **HEAD:** `7bf323d` (`docs(platform-output): ADR-0044 draft (Gate 1)`).
- **Artifacts under review:** `docs/adr/0044-hal-display-sink.md`
  (Proposed); `releases/R0436_Display_Framebuffer/docs/research_gate0.md`;
  `releases/R0436_Display_Framebuffer/R0436_Display_Framebuffer.md`.
- **Re-derived independently from:** the Manifest v1.3 (§14.2/§14.3/§14.4,
  §21.3, §6.3/§6.5, §34.5/§34.7, §16.3), Exec v1.4 §4.4, ADR-0008,
  ADR-0015 E3, ADR-0034, ADR-0037 (C-DN8), and the code at HEAD.

---

## The load-bearing question first: where does the sink actually get called?

The ADR's whole boundary rests on D2's sentence: *"The sink is invoked
at the one instant the Display Representation completes a line — the same
`hpos == 0` publication `den_tick` already performs … The machine layer
owns the call site,"* reinforced by D6: *"`src/machine/am_machine.c` —
the optional sink field and its call at the line-publication instant …
No `src/machine/` engine change beyond the one optional call site."*

I traced the actual call chain at HEAD:

- The line-publication swap is at the **top of `den_tick`**, inside the
  chipset: `src/machine/am_chipset.c:7489-7495` — `if (timing->hpos == 0u)
  { den_done_units = den_units; den_done_vpos = den_line_vpos; den_cur ^=
  1u; … }`. This is the only instant a completed line becomes visible
  through `am_chipset_display_line` (`am_chipset.c:7869-7874`, a pure
  read-only accessor of `den_line[den_cur^1]`).
- `den_tick` is reached only via `am_chipset_tick`
  (`am_chipset.c:7878`), called only from `enter_one_cck`
  (`src/machine/am_bus.c:82-86`), called only from the **bus's own
  colour-clock loops**: `am_bus_elapse` (`am_bus.c:547-548`),
  `settle_debt` (`am_bus.c:99-100`), and the arbitration path
  (`am_bus.c:432`).
- The machine layer's unit of work, `am_machine_step`
  (`src/machine/am_machine.c:173`), is **instruction-grained**: it polls
  interrupts, then calls `am_cpu_execute_instruction` /
  `am_bus_elapse` / `am_bus_instruction_boundary`
  (`am_machine.c:323,351,357,488`). It elapses a whole instruction's
  worth of colour clocks in one call and **never runs at, or observes,
  an individual `hpos == 0`**.

**Conclusion:** the machine layer (`am_machine.c`) cannot be *"the call
site at the line-publication instant."* That instant is buried several
frames down, inside the bus's CCK loop, at the top of a chipset
function. D2's and D6's placement is not merely imprecise — it is
**unimplementable as written**. There are exactly three real placements,
and the ADR names the worst one:

1. **Inside the chipset (`den_tick`).** Hits the instant, but the
   *model* (Denise) would then call outward to a HAL sink — a §14.3 No
   Leakage inversion (§14.3: *"The recreated machine defines behavior.
   The platform adapts to that behavior,"* Manifest:1627) and a §14.2
   layer bypass. Worse, it would be a **silent** §16.3 coupling:
   `tests/check_bus_discipline.sh` check (3) matches only
   `am_bus_*`/`am_memory_(read|write)*` call shapes
   (`check_bus_discipline.sh:126-128`), so a sink *function-pointer*
   call in `am_chipset.c` would **not trip it**. Rejected.
2. **Poll from `am_machine_step`.** The only way to keep the call in
   `am_machine.c`, but it (a) cannot hit the publication instant (it
   fires at instruction boundaries, not line boundaries), and (b)
   silently depends on a new, undocumented invariant — *"no single step
   crosses two scanlines,"* since the accessor only ever holds the *most
   recent* completed line. That invariant happens to hold today (the
   longest 68000 op is well under a 227-CCK line), but it is exactly the
   kind of hidden, breakable coupling §16.3 and §7.2 forbid, and a
   future long DMA stall or multi-line elapse would drop lines with
   nothing to say so. Rejected.
3. **A NULL-guarded per-line hook in the bus cycle path** (`am_bus_t` +
   `enter_one_cck`, checking `timing->hpos == 0` after the tick and
   pulling `am_chipset_display_line`), attached by `am_machine_init` per
   ADR-0015 E3. This is **exactly the shape the ADR's own cited
   precedent already uses**: the R0396 bus trace hook lives on
   `am_bus_t` (`bus->trace`), is NULL by default, and is called from
   inside the bus loop (`am_bus.c:515,726`). It hits the instant, keeps
   the model clean (the chipset only *publishes*; the *bus coordinator*
   delivers to the Platform Output Layer — the §21.3 arrow direction,
   Manifest:2318-2324), and honours C-DN8 (on_line fires just after the
   swap; the completed buffer `den_cur^1` is then stable for a full
   line). **This is the correct placement.**

Placement (3) is a change to `am_bus.c` — a `src/machine/` **engine**
file. It is small, NULL-guarded and state-neutral, but it is real, so
D6's *"No `src/machine/` engine change"* is false. What is true is the
weaker, honest claim: *one optional NULL-guarded call site in the bus
engine, state-neutral, `verify` **results** unchanged* — precisely the
R0396 trace-hook precedent. The ADR must be rewritten to that claim.

This is Blocker **B1**.

---

## Item-by-item verification of D1–D6

### D1 — callback boundary, per completed line, modelled on the input bridge

- **Shape:** faithful. `am_display_sink` (on_line/on_frame/ctx) mirrors
  `am_input_bridge` (`include/aminds/am_input_bridge.h:33-53`:
  on_event/on_reset/ctx). Fair precedent **for the struct shape**
  (O2) — but note the input bridge is a HAL-side *decoder* invoked from
  `src/hal/rpi4/main.c:306,481`, **not** a per-CCK machine hook, so it is
  *not* a precedent for the call site. The call-site precedent is R0396's
  bus trace hook (see B1).
- **Per-line over per-frame:** correct, and correctly argued against
  C-DN8 (`am_chipset.h:2618-2625`, borrowed pointers valid one line
  time) and §4.1 / §A.2. Verified (O3).
- **on_frame at vpos→0:** detectable and correct at the bus hook
  (`timing->hpos==0 && timing->vpos==0`, after the last line of the
  field publishes). But `on_frame(ctx)` carries **no field
  parity/length** — see C5.
- **Verdict D1:** the interface *shape* passes; the *delivery mechanism*
  it describes fails via B1.

### D2 — the machine calls the sink; one-directional boundary

- The direction is right (model → Platform Output Layer, §21.3). The
  read-only guarantee is real: the sink reads only
  `am_chipset_display_line`, a pure accessor (`am_chipset.c:7869-7874`),
  so *"must not bypass the recreated video hardware model"* (§21.3,
  Manifest:2314) is honoured structurally.
- **But the layer/call-site claim is wrong (B1).** "The machine layer
  owns the call site" + "the same hpos==0 publication `den_tick` already
  performs" cannot both hold: see the load-bearing section. The wiring
  (attach at `am_machine_init`) is fine and E3-backed
  (ADR-0015 E3:135 *"All wiring is performed by `am_machine_init`"*);
  the ADR conflates the **wiring site** (legitimately am_machine_init)
  with the **call site** (must be the bus loop).

### D3 — Pi 4 VideoCore mailbox framebuffer, free-running

- **Deferral of pacing: correct and well-justified.** Exec §4.4 and
  §A.2 make the governor's reference clock a measured decision; the
  measurement needs this framebuffer. Deciding now would be fabricated
  (§6.4). Alternative (C) is rightly rejected. This half is sound.
- **"free-running, one field per draw" is not policy-free.** A
  free-running draw embeds a *minimal but real* policy: single-buffered
  direct draw, present/tear on scan-out, swap on `on_frame`. That policy
  **shapes the very measurement** F-PO3 exists to produce (a
  double-buffered swap-on-vsync would hide the tearing being measured).
  Per §7.2 it must be **named**, not left implicit as "no pacing." See
  C3.
- **"mailbox proven in-repo" is fabricated provenance (B2).** The ADR's
  Ground-truth line (`0044:23-24`) and Gate 0 (`research_gate0.md:57-68`)
  claim the VideoCore mailbox is *"proven in-repo … `guest.c`'s clock
  query."* Verified false: `grep -rni mailbox|mbox|videocore|property
  interface|channel 8` over `src/hal/rpi4/` and all of `src/` returns
  **nothing**; `guest.c` reads the clock via the ARM generic timer
  system registers `cntpct_el0`/`cntfrq_el0`
  (`src/hal/rpi4/guest.c:76-92`), **not** via the mailbox. No mailbox
  client exists in the repository. The mechanism is fine as a *bring-up
  VERIFY* (D4), but the "proven in-repo" citation violates §6.4.

### D4 — bring-up VERIFY items are Francesco's Bare-Metal Validation (§34.5)

- Correct. The tag sequence, returned base/pitch, and linear-framebuffer
  question are properly assigned to the board and Francesco (§34.5), with
  the host mock (D5) proving the model-side path. This aligns with the
  one inviolable rule (CLAUDE.md). Passes — subject to B2's correction
  that the mailbox is **entirely** a VERIFY item, with no in-repo proof
  behind it.

### D5 — mapping and the host mock as the Gate 4 instrument

- Colour expansion (`c | c<<4`, 12-bit→component-replicated) is stated
  explicitly (§7.2-clean). Geometry (units→columns, lines→rows,
  progressive for now) is coherent for a first field. The host mock
  (records every on_line, reconstructs a frame, byte-checks against
  `am_chipset_display_line`) is the right board-free observability proof
  (§34.7). Passes. One dependency: the mock's correctness rests on the
  corrected call site (B1) delivering *every* line exactly once.

### D6 — Gate 3 bounds and Gate 4 obligations

- File list is reasonable, **except** it names `am_machine.c` as the sole
  call site and asserts *"No `src/machine/` engine change."* Both are
  wrong per B1: the correct call site is in `am_bus.c` (an engine file).
  Obligations (1)-(5) are sound and survive the correction — the sink
  stays a read-only, NULL-default observer, so `verify` **results** stay
  bit-identical (O4). D6 must be rewritten per C1.

---

## Blockers (must change before Gate 2 can pass)

- **B1 — The call-site / layer architecture (D2, D6) is unimplementable
  as written.** `am_machine.c` (`am_machine.c:173`) is
  instruction-grained; the line-publication instant is at
  `am_chipset.c:7489-7495`, reached only inside the bus CCK loop
  (`am_bus.c:82-86,432,547-548`). "The machine layer owns the call site
  at the same hpos==0 instant `den_tick` performs" + "no src/machine
  engine change" are mutually contradictory. **Correct placement:** a
  NULL-guarded per-line hook on `am_bus_t`, invoked from `enter_one_cck`
  after the tick when `timing->hpos == 0`, pulling
  `am_chipset_display_line`, wired at `am_machine_init` (ADR-0015 E3) —
  the exact shape of the R0396 bus trace hook (`am_bus.c:515,726`).
  Chipset placement is rejected (§14.2/§14.3 inversion, and silently
  uncaught by `check_bus_discipline.sh`); machine-level polling is
  rejected (misses the instant; hidden "no step crosses two scanlines"
  invariant, §16.3/§7.2).
- **B2 — Fabricated in-repo provenance (§6.4).** The "VideoCore mailbox
  proven in-repo (`guest.c`'s clock query)" claim
  (`0044:23-24`; `research_gate0.md:57-68`) is false: `guest.c` uses the
  ARM generic timer (`guest.c:76-92`), and no mailbox client exists
  anywhere in `src/`. Strike the "proven in-repo" provenance; the
  mailbox is entirely a bring-up VERIFY (F-PO0/D4).

## Conditions (required, bounded remediation)

- **C1** — Rewrite D2/D6 to place the sink as a NULL-guarded bus-cycle
  hook on `am_bus_t` (attached at `am_machine_init`, E3), and restate the
  cost claim honestly: *"one optional NULL-guarded call site in
  `am_bus.c`, state-neutral, `verify` results unchanged,"* not *"no
  src/machine engine change."* If chipset placement is nonetheless
  proposed, it must be argued explicitly against §14.2/§14.3 (this review
  recommends against it).
- **C2** — Add a static discipline guard for the new outward edge.
  `check_bus_discipline.sh` (3) matches only `am_bus_*`/`am_memory_*`
  shapes (`check_bus_discipline.sh:126-128`) and will **not** catch a
  sink fn-ptr call leaking into a participant TU. Per the project's own
  practice of guarding a property "on the day it becomes breakable"
  (`check_bus_discipline.sh:14-24`), add a check that the display sink is
  reached only from its licensed layer.
- **C3** — Name the minimal present/buffer policy the free-running draw
  embeds (single-buffered direct draw, tear-on-scan-out, swap on
  `on_frame`) as a stated decision, since it shapes F-PO3's measurement
  (§7.2). "No pacing decision" is true of the *governor*, not of the
  *buffer policy*.
- **C4** — Strike/repair the "mailbox proven in-repo" claim in both
  `0044` and `research_gate0.md`; state the property interface is
  documented but **unused in-repo** and wholly a bring-up VERIFY.
- **C5** — Decide and record whether `on_frame(ctx)` needs field parity
  (even/odd interlace) and/or field length. If the pacing release will
  need them at the boundary, note the signature is accepted-rework
  (ADR-0008-style) now, so it is not discovered mid-implementation.

## Observations (no action required)

- **O1** — ADR-0008 discharge is **genuine**: display output is *"a real
  emulation-core component with an actual reason to call a platform
  service"* (ADR-0008 Future Implications). Note that video fires this
  trigger **ahead of** the audio-output anchor ADR-0029 D8 named
  (2026-08-28); that is consistent — the annotation re-pointed which
  release was *expected* to fire first, and ADR-0008's own trigger is
  *"the first Release."* Discharging only the video half, with audio and
  input getting their own per-consumer sinks later, is the right scope.
- **O2** — D1's struct shape mirrors `am_input_bridge` faithfully, but
  the input bridge is a HAL-side decoder (`main.c:306,481`), a shape
  precedent only; the call-site precedent is the R0396 bus trace hook.
- **O3** — Per-line delivery honours C-DN8: at the bus hook, on_line
  fires just after the `hpos==0` swap and the completed buffer
  (`den_cur^1`) is stable a full line, giving the sink the copy window
  C-DN8 requires (`am_chipset.h:2618-2625`).
- **O4** — Off-by-default / bit-identical holds after B1's correction:
  the sink is a read-only observer (`am_chipset.c:7869-7874`); the
  NULL-guarded fast path is one branch per line, negligible and
  state-neutral.
- **O5** — §6.3 hard stop correctly identified; the corrected call-site
  layer (B1) becomes part of the boundary Francesco ratifies.

---

## Verdict

**FAIL** — bounded remediation.

Two blockers, both structural to a *milestone-opening HAL boundary*: B1
specifies the interface's own call site and layer wrongly and
unimplementably (the one architectural surface Gate 0 escalated this Gate
to protect), and B2 is a §6.4 non-negotiable (fabricated in-repo
provenance). The interface's essential shape (D1 struct), the mapping
(D5), the host-mock proof (D5), the §34.5 hand-off (D4) and the pacing
deferral (D3, governor half) are all sound and survive; the remediation
is confined to relocating the call site (C1), guarding it (C2), naming
the buffer policy (C3), striking the false provenance (C4), and settling
on_frame's payload (C5). No part of Gate 0's finding or the release scope
needs re-opening — this does **not** send the release back to Gate 0 or
Gate 1's scope, only back to the ADR's D2/D3/D6 text and one file-placement
decision.

**Second blind attempt: warranted.** B1 moves the boundary's placement
(the core claim) and B2 touches provenance; a fresh blind read should
confirm the corrected bus-level call site is layer-clean, that C2's guard
is real, and that C3-C5 are discharged. This matches the project's own
multi-attempt Gate 2 cadence.

## What remains Francesco's to ratify (§6.3 — the one hard stop)

I may propose and analyze; I may **not** pass this forward. Even were the
verdict PASS, ratification is Francesco's. After remediation, what he
ratifies:

1. **The HAL display-sink interface shape** (§6.3/§14.4) — now including
   the **corrected call-site layer**: the bus-cycle NULL-guarded hook
   (B1/C1), which is part of the boundary, not an implementation detail.
2. **The pacing deferral** (Exec §4.4) **and, newly, the minimal
   single-buffer present policy** the free-running instrument embeds
   (C3) — the two are separable and both his to confirm.

Per the standing rule, ADR ratification is the sole consent pause; this
review is delivered for that ratification, not as a completed gate-pass.
