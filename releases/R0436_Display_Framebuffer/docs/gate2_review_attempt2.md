# R0436 — Gate 2 Architecture Review (attempt 2, blind & independent)

- **Reviewer:** `gate-architecture-review` subagent, invoked by name for
  R0436's Gate 2 (a genuinely new HAL boundary — Gate 0's F-PO2 finding,
  not re-litigated). This is **attempt 2**; attempt 1
  (`gate2_review_attempt1.md`) returned FAIL with bounded remediation on
  B1 (call-site placement) and B2 (fabricated in-repo provenance).
- **Model in force (read from both settings files, per No Magic §7.2):**
  project `/home/francesco/projects/Aminds/.claude/settings.json` carries
  a `permissions` block **only — no `model` pin**; user
  `/home/francesco/.claude/settings.json` carries `"model": "opus"`. The
  session therefore runs on **Opus**, which is what Gate 0's rule-13
  escalation for a new HAL boundary calls for — consistent, no deviation
  to record. This is **not** the Machine Timing design phase (closed
  2026-08-24, CLAUDE.md); no `fable` override applies.
- **Effort observation (honest, per §7.2):** CLAUDE.md states the
  user-level settings force `effortLevel: max` globally. **Neither
  settings file, as read for this review, contains an `effortLevel`
  key** — the user file holds `permissions`, `model` and
  `agentPushNotifEnabled` and nothing else; the project file holds
  `permissions` only. I therefore **cannot confirm the effort level from
  the settings files** and record that gap rather than assert Max
  silently. The review was performed at full depth regardless.
- **Artifacts under review:** `docs/adr/0044-hal-display-sink.md`
  (Proposed, revised after attempt 1);
  `releases/R0436_Display_Framebuffer/R0436_Display_Framebuffer.md`;
  `releases/R0436_Display_Framebuffer/docs/research_gate0.md`.
- **Re-derived independently from the code**, not from the ADR's claims:
  `src/machine/am_bus.c`, `include/aminds/am_bus.h`,
  `src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
  `src/machine/am_machine.c`, `src/hal/rpi4/guest.c`,
  `tests/check_bus_discipline.sh`, and the Manifest v1.3
  (§14.2/§14.3/§14.4, §21.3, §6.3/§6.5, §16.2/§16.3, §34.5/§34.7),
  ADR-0008, ADR-0015 E3, ADR-0034, ADR-0037 (C-DN8).

---

## Verdict

**PASS WITH CONDITIONS.**

Both attempt-1 blockers are **closed**: B1 (the call site) is relocated
to the correct and minimal shape and I have verified against the code
that it actually reaches the completed line through a single chokepoint;
B2 (the fabricated in-repo mailbox provenance) is struck and the corrected
provenance is true against the shipped tree. The corrected bus-hook
placement is layer-clean (§14.2/§14.3/§21.3), off-by-default and
state-neutral (bit-identical runs hold by construction), and honours
C-DN8. The interface shape (D1), the mapping (D5), the host-mock proof
(D5), the §34.5 hand-off (D4) and the pacing deferral (D3 governor half)
all survive.

The conditions are documentation-consistency and guard-precision, not
architecture: the **release document was not swept** to match the
corrected placement (it still excludes "any `src/machine/` engine
change" and calls the machine model "untouched", contradicting the ADR's
own corrected D2/D6) — C1; and the C2 discipline guard the ADR commits
to must be specified in a **greppable** form, because a bare
function-pointer call is not greppable — C2. None of this sends the
release back to Gate 0 or Gate 1's scope. Ratification remains
Francesco's (§6.3) and this review passes nothing forward.

---

## Blocker confirmation

### B1 — the call-site / layer placement — **CLOSED**

Attempt 1 found D2/D6 placed the sink "in the machine layer at
`den_tick`'s `hpos==0`", unreachable from the instruction-grained
`am_machine_step`. The ADR now (D2, §102-128; D6, §178-194) places it as
a NULL-guarded per-CCK hook on `am_bus_t`, called from `enter_one_cck`
after `am_chipset_tick` when `timing->hpos == 0`, wired at
`am_machine_init`. I re-derived every load-bearing fact of that claim
from the code:

1. **The publication instant is inside the chipset, in the bus's CCK
   loop.** The line swap is at `src/machine/am_chipset.c:7489-7495`
   (`if (timing->hpos == 0u) { ... chipset->den_cur ^= 1u; ... }`),
   inside `den_tick` (`am_chipset.c:7477`). `den_tick` is called once,
   near the end of `am_chipset_tick` (`am_chipset.c:8366`; only the
   blitter runs after it, and the blitter does not touch `hpos`).
2. **`enter_one_cck` is the sole chokepoint for CCK advance.**
   `am_timing_tick` is called from exactly one place
   (`src/machine/am_bus.c:82`) and `am_chipset_tick` from exactly one
   place (`am_bus.c:86`) — both inside `enter_one_cck` (`am_bus.c:70-87`).
   No `src/` file outside `am_bus.c` calls either. `enter_one_cck` itself
   is called from all three CCK-driving loops: `settle_debt`
   (`am_bus.c:100`), the arbitration/ESYNC settle (`am_bus.c:432`), and
   `am_bus_elapse` (`am_bus.c:548`). A hook in `enter_one_cck` therefore
   sees **every** line publication **exactly once**, from every path.
3. **The ordering is correct.** `am_timing_tick` (`am_bus.c:82`) advances
   `hpos` before `am_chipset_tick` (`am_bus.c:86`) reads it; `den_tick`
   publishes when the *post-tick* `hpos == 0` (the chipset's own comment,
   `am_chipset.c:7951`, confirms "Post-tick hpos 0 IS the line wrap").
   So testing `timing->hpos == 0` *after* `am_chipset_tick` returns
   identifies exactly the CCK on which `den_tick` published.
4. **The reached line is the completed one, and it is stable for the
   C-DN8 window.** `am_chipset_display_line`
   (`am_chipset.c:7858-7876`) is a pure read-only accessor returning
   `den_line[den_cur ^ 1]` — after the `den_cur ^= 1` swap, that is the
   just-completed buffer, which is not rewritten until the next
   `hpos == 0` a full line later. So `on_line` fires immediately after
   the swap and has one line time to consume/copy — exactly the C-DN8
   contract (`am_chipset.h:2618-2625`, "64 microseconds of machine
   time").
5. **The machine layer genuinely cannot host the call.**
   `am_machine_step` reaches the bus only through `am_bus_elapse`
   (`am_machine.c:351`), `am_bus_settle` (`:304,373,453,475`) and
   `am_bus_instruction_boundary` (`:323,488`) — instruction-grained; it
   never observes an individual `hpos == 0`. Attempt 1's placement
   analysis holds.

The "engine" wording that attempt 1 called contradictory is now honest:
D2 (§122-126) states "a machine-layer change to the bus, not to any
engine (chipset/cpu/timing) and not a semantic change" and D6 (§191)
"No `src/machine/` engine change beyond the one optional call site." The
bus is a coordinator, not a participant engine — its own header says it
"owns no memory, no CPU state and no chipset state" (`am_bus.h:18`) — so
distinguishing the bus (one call site) from the engines is precise, not
evasive. **B1 closed.**

### B2 — fabricated in-repo mailbox provenance — **CLOSED**

Attempt 1 found the "VideoCore mailbox proven in-repo (`guest.c`)" claim
false. I re-derived it independently:

- `src/hal/rpi4/guest.c` reads the clock via the ARM generic timer
  system registers `cntpct_el0` (`guest.c:82`) and `cntfrq_el0`
  (`guest.c:89`) — **not** the mailbox.
- `grep -rniE 'mailbox|mbox|videocore|property interface|channel 8'
  src/` returns **nothing** (exit 1). No mailbox client exists anywhere
  in the shipped tree; `src/hal/rpi4/` contains no framebuffer module
  yet.

The ADR's Ground-truth line now (§35-42) states the mailbox is
"documented … and used by the RTF research instruments on the
`research/rt-fidelity` branch, but **NOT present in the shipped tree**
(`guest.c` on main reads the clock through the ARM generic timer
`cntpct_el0`, not the mailbox …): the framebuffer mailbox sequence is
wholly a bring-up VERIFY (D4)." `research_gate0.md:57-73` carries the
same correction. This matches the tree exactly. **B2 closed** — the §6.4
violation is repaired.

---

## New findings (re-derived from the code, with evidence)

### N1 — the release document was not swept to match the corrected placement (blast-radius miss)

The ADR's B1 remediation added a real (minimal, NULL-guarded,
state-neutral) call site in `src/machine/am_bus.c`. The **release
document was not updated to match**, and now contradicts the ratifiable
architecture:

- `R0436_Display_Framebuffer.md:33-34` (Exclusions) still lists "any
  `src/machine/` engine change" as OUT of scope. This survives *only*
  under the bus-is-not-an-engine reading the ADR adopts — defensible, but
  the release doc never states that reading, so it reads as "no
  `src/machine/` file changes", which is now false.
- `R0436_Display_Framebuffer.md:40` (Constraints) says "§6.5 (the
  machine model untouched — the sink is a hand-off)." `am_bus.c` is in
  `src/machine/` and *is* edited; "untouched" is no longer accurate. The
  honest constraint is the ADR's own: one optional NULL-guarded call
  site in the bus coordinator, **state-neutral** (not "untouched"), no
  engine change, `verify` results unchanged.

This is precisely the class of correction the project's own
blast-radius-sweep discipline requires be swept across every affected
artifact, not just the ADR. It is a Gate 1 artifact inconsistency, not an
architectural flaw — hence a condition, not a blocker. (C1.)

### N2 — the C2 guard the ADR commits to is not greppable as phrased

The ADR (D6, §184-187) correctly retains attempt-1's C2: it commits to a
new `tests/check_bus_discipline.sh` check because check (3) matches only
`am_bus_*`/`am_memory_*` call shapes (`check_bus_discipline.sh:125-126`)
and "would not catch a sink call leaking into a participant TU." But the
sink is invoked through a **function pointer** (`sink->on_line(...)`),
which a comment-stripped grep cannot match by name. The ADR names the
obligation and the file but leaves the guard's *predicate* unspecified,
and the obvious predicate is unenforceable.

What **is** greppable and load-bearing: `am_chipset_display_line` — the
accessor the sink pulls — must appear in `src/` only at the licensed call
site in `am_bus.c`. I verified this is realizable: `am_chipset_display_line`
currently has **no `src/` caller at all** (its only callers are the
`tests/` suites); once the bus call site is added it will have exactly
one, in `am_bus.c`. A guard of the shape check (3)/(4) already use —
comment-stripped, grep for `am_chipset_display_line[[:space:]]*\(` in
`src/machine/*.c` excluding `am_bus.c` — is the enforceable form, and it
catches exactly the §14.3 inversion (a participant reaching the Display
Representation to forward it outward). The ADR should specify this so
Gate 3 does not write a vacuous check. (C2.)

### N3 — two Gate-3 implementation notes, non-blocking

- **Fire the sink only on a successful tick.** `enter_one_cck` currently
  `return`s `am_chipset_tick(...)` directly (`am_bus.c:86`). The hook
  must capture that status, and call `on_line`/`on_frame` only when it is
  `AM_OK` and `timing->hpos == 0` — a failed tick has no valid published
  line. (Implementation detail; noted so it is not discovered mid-Gate-3.)
- **`on_line` precedes `on_frame` within the wrap CCK.** At the CCK where
  `hpos == 0 && vpos == 0`, the just-completed line is the field's last;
  `on_line` must deliver it *before* `on_frame` marks the boundary, so a
  single-buffered implementation draws the final line before presenting.
  D2 (§114) lists them in that order; making the ordering explicit in the
  ADR would remove the last ambiguity. (Observation.)

---

## Conditions (bounded remediation, each with the exact site)

- **C1 —** Sweep `R0436_Display_Framebuffer.md` to match the corrected
  ADR. At line 33-34, either drop "any `src/machine/` engine change" or
  qualify it to "any `src/machine/` **engine** change (chipset/cpu/timing);
  the bus coordinator gains one optional NULL-guarded call site." At line
  40, replace "the machine model untouched" with the ADR's honest claim:
  "the machine model state-neutral — one optional NULL-guarded call site
  in the bus, `verify` results unchanged." No architectural change; a
  documentation sweep so the Gate 1 artifact does not contradict the
  boundary being ratified.

- **C2 —** In ADR-0044 D6 (§184-187), specify the discipline guard's
  greppable predicate: `check_bus_discipline.sh` gains a check that
  `am_chipset_display_line(` appears in `src/machine/*.c` only in
  `am_bus.c` (comment-stripped, call-shape matched, failing loudly if the
  stripper is unavailable — the shape checks (3) and (4) already use). A
  guard phrased against the function-pointer call is not enforceable; the
  accessor call site is.

- **C3 (fold into Gate 3, no ADR change required) —** Record N3's two
  notes: `on_line`/`on_frame` fire only on an `AM_OK` tick at the
  boundary, and `on_line` precedes `on_frame` at the field wrap.

---

## Observations (no action required)

- **O1 — off-by-default / bit-identical holds by construction.**
  `am_bus_init` does `memset(bus, 0, sizeof(*bus))` (`am_bus.c:240`), so a
  new sink pointer field is NULL by default automatically — the same
  mechanism that NULLs `bus->trace` (`am_bus.h:492`). With no sink
  attached the hook is one predictable NULL branch per CCK and touches no
  machine state, so `verify` results are bit-identical. The claim is true.
- **O2 — the per-CCK guard is hotter than the trace hook's, and
  correctly so.** The R0396 trace branch sits in `am_bus_cycle`
  (`am_bus.c:515`), *per bus cycle*; the display guard sits in
  `enter_one_cck`, *per colour clock*. That is inherent — line completion
  is a per-CCK event — and the cost off-path is a single NULL compare.
  Not a defect; the "R0396 trace-hook shape" precedent is a shape
  precedent, not an identical call frequency.
- **O3 — the struct-shape precedent (ADR-0034) is faithful.**
  `am_display_sink` (on_line/on_frame/ctx) mirrors `am_input_bridge`
  (on_event/on_reset/ctx, `am_input_bridge.h:33-53`). As attempt 1
  noted, the input bridge is a HAL-side decoder, so it is a *shape*
  precedent only; the *call-site* precedent is the bus trace hook, which
  the ADR now correctly cites.
- **O4 — layering is clean (§14.2/§14.3/§21.3).** The chipset only
  publishes (`am_chipset_display_line` is read-only); the bus coordinator
  reads it and hands it to an opaque platform callback; the model never
  calls outward. The direction is model → Platform Output Layer, the
  §21.3 arrow. Chipset placement (the §14.3 inversion) is correctly
  rejected in D2. §14.4 "same interface across boards" is met: the sink
  is a board-agnostic function-pointer boundary. No new module
  dependency except `am_bus.h` → `am_display_sink.h` (a pure type
  header), and `am_display_line_t` already lives in `am_chipset.h`, on
  which the bus already depends.
- **O5 — C3/C5 from attempt 1 are discharged.** The single-buffer
  present policy is now a stated decision (D3, §140-147) rather than an
  implicit "no pacing"; `on_frame`'s field-parity/length is named as
  accepted ADR-0008-style rework (D1, §78-85). Both adequate at the ADR
  level.
- **O6 — startup line.** At the first `hpos == 0`, `den_cur ^ 1` points
  at an unfilled buffer and `am_chipset_display_line` honestly returns
  `units == 0` (`am_chipset.c:7853-7856`). The mock and framebuffer must
  treat a zero-`units` line as empty; not a defect, worth knowing at
  Gate 3.

---

## What remains Francesco's to ratify (§6.3 — the one hard stop)

I may propose and analyze; I may **not** pass this forward. What he
ratifies, after C1/C2 are applied:

1. **The HAL display-sink interface shape** (§6.3/§14.4), **including the
   corrected call-site layer** — the bus-cycle NULL-guarded hook, which
   is part of the boundary, not an implementation detail.
2. **The pacing deferral** (Exec §4.4) **and the minimal single-buffer
   present policy** the free-running instrument embeds (D3) — separable,
   both his to confirm.

Per the standing rule, ADR ratification is the sole consent pause; this
review is delivered for that ratification, not as a completed gate-pass.
The verdict is **PASS WITH CONDITIONS** — the two conditions are
documentation sweep (C1) and guard specification (C2), neither
architectural; the boundary itself is sound and implementable as
corrected.
