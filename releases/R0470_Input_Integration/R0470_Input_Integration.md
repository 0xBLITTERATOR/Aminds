# R0470 — Input integration: the keystroke reaches the guest

**OPENED 2026-09-18** under Manifest §28.3, by the session's own decision after
R0469's freeze. Owner: the **Platform Input** track.

**This is R-e**, the last brief of `docs/adr/release_plan_input.md`, and it is
opened because the record names it, not because the session chose it.
`src/hal/rpi4/main.c:2846-2856` says so in as many words: the R0422 stage on the
board is *"a VALIDATION HARNESS, not the machine wiring: binding the keyboard
into a RUNNING Amiga (the poll site, the event boundary) is **R-e** and is
deliberately NOT done here."*

## The finding, verified rather than inherited

**No shipped image contains a path by which a keystroke can reach the guest.**
Two independent gaps, each read from the source tonight:

1. **The model is never bound.** `am_kbd_bind(m, cia)` — which is the whole of
   the delivery, since it sets `m->cia` — appears nowhere in `src/` outside its
   own definition (`src/machine/am_kbd_model.c:343`). `main.c` declares
   `g_kbd_model` (`:1462`), initialises it (`:2872`), posts events and resets
   into it (`:1495`, `:1503`) — and **never binds it**. A keystroke is decoded,
   framed, validated, posted into the model, and stops there.
2. **The other ingest path is dead code.** `kbd_input_init(model)`
   (`src/hal/rpi4/kbd_input.c:54`) is the only thing that sets that file's
   `g_model`, and it is **called from nowhere in `src/`**. So `sink_event`'s
   `g_model` stays NULL and its `am_kbd_post_event` never runs in a shipped
   image.

And the only live ingest — the R0422 stage — sits at the end of `kernel_main`
and is followed by `"[BOOT] done. Halting."`, so it never coexists with a guest
run at all.

**The machine side is ready and waiting**, which is what makes this wiring and
not new behaviour: CIA-A is a real member of the shipped machine
(`include/aminds/am_chipset.h:2334`), and it is initialised (`am_chipset.c:334`),
reset (`:1000`) and **ticked** (`:9711`, `:9722`). The keyboard model's own
`am_kbd_model_tick` drives it directly when bound —
`am_cia_serial_input(m->cia, …)`, then `sp_pending`/`current_sdr` — so *bind +
tick* is a delivery, not a gesture.

## What this release owes

Straight from R-e's brief, which binds this release's scope:

- **Scope IN:** integration glue + the end-to-end validation plan.
  **OUT:** new behaviour — everything is specified and unit-verified upstream
  (ADR-0034, R0419–R0424).
- **Gate 0** answers one real question and must not skip it: **where the poll
  site and the event boundary go.** The guest loop (`src/hal/rpi4/guest.c`)
  offers at least three candidates — the per-field `on_field` hook, the
  `steps % DRAIN_EVERY` cadence, and a site of its own — and they are not
  equivalent. `DRAIN_EVERY` is **32 steps and is declared for the audio drain
  under ADR-0056 D7's polled fallback**, so borrowing it would attach the
  keyboard to a cadence chosen for another purpose; that must be argued, not
  inherited.
- **A second question Gate 0 owes:** `am_kbd_model_tick(m, us)` takes
  microseconds, and the guest loop's natural quantities are colour clocks and
  `timer_now()`. Which clock feeds the model, and what happens when the machine
  runs faster or slower than real time, is a fidelity question and not a
  plumbing one.
- **The bar:** a guest that reads keystrokes on real hardware — *USB keyboard →
  RP2040 → UART → RPi4 → Aminds → guest*. **Acceptance is Francesco's alone**,
  and the brief is explicit about what the agent does: *"the agent produces the
  validation plan and captures template, and **stops**."*
- **No ADR is expected.** CIA-A is reachable from the HAL by the idiom `main.c`
  already uses for `g_machine.memory`, `.cpu` and `.timing`, so no public
  surface is added. If Gate 0 finds otherwise it goes to Francesco before any
  code is written.

## Status

**OPEN. Gate 0 not started.**
