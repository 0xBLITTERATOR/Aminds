# R0470 — Gate 0: where the poll goes, and which clock feeds the model

**2026-09-18.** Opus, as configured for this session; no subagent. Every
statement below cites the file and line it was read from, at commit `b1c47d12`.
R-e's brief (`docs/adr/release_plan_input.md` §2) gave this Gate two questions.
Both are answered here on evidence, and **no ADR is needed** — the reasoning for
that is §4.

---

## 1. The gap, restated exactly

Two independent breaks, each verified:

- `am_kbd_bind(m, cia)` — which **is** the delivery, since its whole body sets
  `m->cia` (`src/machine/am_kbd_model.c:343`) — is called from **nowhere** in
  `src/`. `main.c` declares `g_kbd_model` (`:1462`), initialises it (`:2872`),
  posts events and resets into it (`:1495`, `:1503`), and never binds it.
- `kbd_input_init` (`src/hal/rpi4/kbd_input.c:54`) is the only setter of that
  file's `g_model` and is called from **nowhere** in `src/`, so `sink_event`
  early-returns on NULL in every shipped image.

The only live ingest is the R0422 stage, which sits at the end of `kernel_main`
and is followed by `"[BOOT] done. Halting."` — it never coexists with a guest
run, and `main.c:2846-2856` says so deliberately: *"binding the keyboard into a
RUNNING Amiga (the poll site, the event boundary) is R-e."*

**The machine side is ready**, which is what keeps this release wiring rather
than behaviour: CIA-A is a member of the shipped machine
(`include/aminds/am_chipset.h:2334`), initialised (`am_chipset.c:334`), reset
(`:1000`) and **ticked** (`:9711`, `:9722`); and `am_kbd_model_tick` drives it
when bound — `am_cia_serial_input(m->cia, …)`, then `sp_pending`/`current_sdr`.

## 2. Question one — the poll site

The Kickstart run is `guest_run_kickstart` (`src/hal/rpi4/guest.c:749-755`),
and **every seam it offers is already occupied** at `main.c:2307-2310`:

| seam | occupant | why it cannot simply take the keyboard |
|---|---|---|
| `on_field` | `gov_field_paced` | the governor's own per-field work |
| `drain` (`steps % DRAIN_EVERY`, 32) | `audio_drain_cb` | the audio drain's cadence, declared for ADR-0056 D7's polled fallback |
| `on_status` | `ks_on_status` | a 5 s cadence — three orders too coarse for keystrokes |
| `on_start` | `ks_on_start` | one-time; right for the **binding**, wrong for the poll |

**Three candidates were considered and two rejected, with reasons:**

1. **Take `on_field` outright** — rejected: it would displace `gov_field_paced`
   and with it the governor's pacing and the A3.5 field-lead instrument.
2. **Chain inside `gov_field_paced`** — rejected: that function arms the
   instrument, presents the frame and measures the field lead with `cntpct_el0`
   under **ADR-0056 A3.5**. Putting HAL input work inside another release's
   ratified instrument is precisely the kind of quiet widening this project
   keeps catching after the fact.
3. **Add a parameter to `guest_run_kickstart`** — rejected **because it is
   avoidable**, and it would be a HAL-boundary surface change under §6.3,
   requiring Francesco's ratification for something a local composition does
   just as well.

**Chosen: compose the hook in `main.c`, where the hook already lives.**
`gov_field_paced` is a `static` function local to `main.c` (`:1007`) passed by
pointer to five different run calls (`:2173`, `:2251`, `:2309`, `:2547`). A new
local `ks_field(void *ctx)` that calls `gov_field_paced(ctx)` and then the
keyboard poll, passed **only** at `:2309`, gives the Kickstart run a keyboard
without touching `guest.c`, without a new parameter, without a public surface,
and **without disturbing the other four call sites**. `main.c` is full of
exactly this shape already — `audio_drain_cb`, `rpo_disk_drain_cb`,
`gov_field_measure`, `ks_on_start`, `ks_on_status` — so the composition imitates
the file's own idiom rather than inventing one.

**The one-time wiring goes in `ks_on_start`** (`main.c:1344`), the hook that
already does the run's one-time work, in the order ADR-0034 D9 makes normative
and `tests/machine/test_kbd_cia_integration.c:73-84` demonstrates:
`am_kbd_model_init` → `am_kbd_bind(&g_kbd_model, &g_machine.chipset.cia_a)` →
`kbd_input_init(&g_kbd_model)`. **Init first, bind second, nothing else between**
— the test helper's comment records that earlier revisions slipped
`am_kbd_model_reset` in there and thereby verified two Gate 2 repairs on a path
no caller has.

**A hazard I raised and then disproved rather than leaving it hanging.** I
expected `uart0_getc_nb()` to be unsafe inside a live guest run, because the
audio drain runs as the UART's wait hook. It is not: the hook is installed on
the **transmit** wait only (`uart0.c:100-110`), and `uart0_getc_nb` is a pure
receive read (`:128`). Draining RX per field cannot re-enter the audio drain.

## 3. Question two — which clock feeds the model

`am_kbd_model_tick(m, us)` advances a virtual microsecond clock and runs the
serial/handshake state machine. A per-field poll ticks it once per PAL field,
**20 ms**. That is coarse next to the host oracle's 10 µs
(`test_kbd_cia_integration.c`), so the question is what coarseness can cost.

**It cannot lose a byte or a pulse, and that is ratified design, not luck.**
ADR-0034 **D9.7** retired the model's pin sampling precisely because two samples
a tick apart lost pulses narrower than a tick and deadlocked the keyboard in
SYNC. Under D9.7 the handshake is taken from a **latch owned by the CIA** —
`am_cia_t.sp_pulse`, set at the SPMODE write (`am_cia.c:755`) and
taken-and-cleared through `am_cia_sp_pulse_take` (`:363`, used at
`am_kbd_model.c:554`) — and the transmit precondition reads the **live pin at
the moment of use**. A 1 µs KDAT pulse survives a 20 ms tick because it is
latched, not sampled. Verified in the shipped code, not inherited from the ADR.

**What the tick's granularity actually bounds** is the model's only time
constant: `AM_KBD_HANDSHAKE_TIMEOUT_US = 143000` (`am_kbd_model.h:55`), the
resync cadence, used at `am_kbd_model.c:471` and in the present-timeout branch.
**A 20 ms tick is 7× finer than the 143 ms interval it must observe.** Byte
transport itself is event-driven — `try_present` runs on posting and on the
latch, not on a timer.

**Latency, stated in numbers rather than asserted:** one field, 20 ms worst
case, against ~100 ms between keystrokes for a fast typist at 10 keys/s. The
poll is five times faster than the fastest hand.

**Wall clock or machine clock?** The tick is fed from the **guest's own field
boundary**, so it advances with Amiga time, not host time. That is the
fidelity-preserving choice: a machine running at 3.3× real speed would otherwise
present keystrokes to the guest 3.3× faster than a real keyboard could send
them. `us` per call is therefore the nominal PAL field period, not a
`timer_now()` delta. **Registered as I-KB1** in Gate 1, because it is an
interpretation, not a measurement.

## 4. Why no ADR

Nothing here adds a public surface, changes ratified text, or introduces machine
behaviour. CIA-A is reached by the idiom `main.c` already uses for
`g_machine.memory`, `.cpu` and `.timing`; the composition is local to `main.c`;
the model, the binding order, the latch and the resync cadence are all ADR-0034's
already-ratified decisions, which this release **follows** rather than revisits.
If Gate 1 finds otherwise it stops and goes to Francesco before any code.

## 5. What Gate 1 owes

- the exact composition and its placement, written against `main.c` as it
  stands;
- **I-KB1** with an owner and a trigger;
- acceptance criteria that can actually be run — noting that `main.c` and
  `guest.c` are **cross-only**, so host tests cannot execute this path, exactly
  as R0469 discovered the hard way. A structural guard is the instrument this
  repository uses for that case;
- the validation plan and captures template R-e's brief requires, after which
  **the agent stops**: acceptance is Francesco's alone.
