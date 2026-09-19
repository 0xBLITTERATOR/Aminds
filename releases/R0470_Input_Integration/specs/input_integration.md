# R0470 — Gate 1 specification: the keystroke's last wire

**2026-09-18.** Written against `src/hal/rpi4/main.c`, `guest.c`, `kbd_input.c`
and `include/aminds/am_timing.h` at commit `a2c37571` — not against this
release's own prose. Gate 0's reasoning: `docs/research_gate0.md`.

---

## 1. What changes, and what must not

**One file: `src/hal/rpi4/main.c`.** Two additions, both small, both local.
`guest.c` is not touched: Gate 0 rejected a new `guest_run_kickstart` parameter
because it would be a §6.3 surface change for something a local composition does
just as well.

**Nothing else changes.** Not the keyboard model, not the CIA, not the bridge,
not the R0422 bring-up stage, not the other four `gov_field_paced` call sites.

## 2. The one-time wiring, in `ks_on_start`

`ks_on_start` (`main.c:1344`) is the Kickstart run's own one-time hook — it
already does the storage load, the governor prime and the counter resets. The
binding joins it, in **ADR-0034 D9's normative order**:

```c
am_kbd_model_init(&g_kbd_model);                            /* zeroes the binding */
am_kbd_bind(&g_kbd_model, &g_machine.chipset.cia_a);        /* THEN bind */
kbd_input_init(&g_kbd_model);                               /* the driver's sink */
```

**Nothing may go between the init and the bind.** The order is normative because
init zeroes `m->cia` by design, and
`tests/machine/test_kbd_cia_integration.c:73-84` records what happens when it is
violated: earlier revisions slipped `am_kbd_model_reset` in there — the
machine-reset entry point used as a power-on workaround — and thereby verified
two Gate 2 repairs *on a path no caller has*.

`&g_machine.chipset.cia_a` is reached by the idiom `main.c` already uses for
`g_machine.memory`, `.cpu` and `.timing`. CIA-A is a member of the shipped
machine (`am_chipset.h:2334`), initialised, reset and ticked
(`am_chipset.c:334`, `:1000`, `:9711`, `:9722`).

## 3. The per-frame poll, composed in `main.c`

A new static function, beside the hooks it joins:

```c
static void ks_field(void *ctx)
{
    gov_field_paced(ctx);                      /* unchanged, first, in full */
    kbd_input_poll();                          /* drain UART0 RX into the bridge */
    am_kbd_model_tick(&g_kbd_model, AM_KS_FIELD_US);
}
```

and **one** call site changes — `main.c:2309`, the Kickstart run alone — from
`gov_field_paced` to `ks_field`. The four other `gov_field_paced` call sites
(`:2173`, `:2251`, `:2527` measure, `:2547`) are untouched, so the R-PO and
pacing stages behave exactly as they do today.

**Order inside `ks_field` is normative**: the governor runs **first and
complete**, because it arms the instrument, presents the frame and measures the
field lead against a deadline (ADR-0056 A3.5). Input work must not sit between
`gov_arm_instrument` and that measurement.

## 4. The tick's value — derived, not rounded

`am_kbd_model_tick(m, us)` takes microseconds. The hook fires when
`m->timing.frame` changes (`guest.c:521`, `:638`), so the interval is **one PAL
frame**, and the value is computed from the two ratified constants rather than
assumed:

```
AM_TIMING_CCK_PER_FRAME_PAL / AM_TIMING_CCK_HZ_PAL
        = 70824 / 3546895 s = 19 967 µs
```

so **`#define AM_KS_FIELD_US 19967u`**, with those two constants named in the
comment beside it. *(Gate 0's prose said "20 ms" and "7× finer"; the derived
figures are 19.967 ms and **7.16×**, and the specification uses the derived
ones.)*

**It is Amiga time, not host time**, and that is the fidelity decision. Feeding a
`timer_now()` delta would let a machine running at 3.3× real speed hand the guest
keystrokes 3.3× faster than a real keyboard can send them. Registered as
**I-KB1**.

## 5. Why a coarse tick is safe — the part that must not be re-litigated later

- **Pulses cannot be lost.** ADR-0034 **D9.7** retired pin sampling precisely
  because two samples a tick apart lost pulses narrower than a tick and
  deadlocked the keyboard in SYNC. The handshake is taken from a latch owned by
  the CIA — `am_cia_t.sp_pulse`, set at the SPMODE write (`am_cia.c:755`),
  taken-and-cleared through `am_cia_sp_pulse_take` (`:363`, used at
  `am_kbd_model.c:554`) — and the transmit precondition reads the live pin at
  the moment of use. **Verified in the shipped code, not inherited from the ADR.**
- **Bytes cannot be lost.** Transport is event-driven: `try_present` runs on
  posting and on the latch, not on a timer.
- **What granularity does bound** is the model's only time constant,
  `AM_KBD_HANDSHAKE_TIMEOUT_US = 143000` (`am_kbd_model.h:55`), the resync
  cadence. 19 967 µs is **7.16× finer**.
- **Latency:** one frame, 19.967 ms worst case, against ~100 ms between
  keystrokes for a fast typist at ten keys a second.

## 6. Acceptance criteria — on instruments that exist

**`main.c`, `guest.c` and `kbd_input.c` are compiled in the cross target only**
(`src/hal/rpi4/CMakeLists.txt:372`, `:397`); no host target builds them. R0469
learned this the expensive way — its Gate 1 named a host run that cannot exist
and its Gate 3 halted. These criteria are written accordingly.

| # | criterion | instrument |
|---|---|---|
| **C1** | `ks_on_start` calls init, then bind with `&g_machine.chipset.cia_a`, then `kbd_input_init`, **in that order and with nothing between init and bind** | a structural guard, comment-blind, in the shape of `tests/check_disk_disclosure_spelling.sh` |
| **C2** | `ks_field` calls `gov_field_paced` **first**, then `kbd_input_poll`, then `am_kbd_model_tick` | the same guard |
| **C3** | `main.c:2309`'s Kickstart call passes `ks_field`, and **the other four `gov_field_paced` call sites are unchanged** | the same guard — it counts them |
| **C4** | `AM_KS_FIELD_US` is **derived in a comment from the two timing constants**, and equals 19967 | the same guard |
| **C5** | every clause of that guard is **shown to bite** on a mutation | a mutation run recorded in the Gate 3 evidence, in the shape R0469 used |
| **C6** | host `verify` stays green | `cmake --build build --target verify` |
| **C7** | the cross image still builds | the Pi 4 configure + build |
| **C8** | **the end-to-end validation plan and captures template exist** | R-e's brief: *"the agent produces the validation plan and captures template, and stops"* |

**C5 is the criterion that keeps this honest.** A guard that cannot fail is a
false criterion, not a weak one — R0468 was opened to remove exactly that from
another script, and R0469 struck one of its own rather than tick it.

**Acceptance of the release itself is Francesco's alone**: *USB keyboard →
RP2040 → UART → RPi4 → Aminds → a guest that reads keystrokes*, on hardware.
The agent stops at C8.

## 7. Interpretations and residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **I-KB1** | the model is ticked with **Amiga** time (a fixed PAL frame period), not host time, so keystroke pacing does not scale with the host's speed | interpretation | Platform Input; trigger: a machine configuration whose frame period is not PAL's, or a measured complaint that keys repeat too fast or too slow |
| **I-KB2** | the poll runs **once per frame**, so a keystroke is seen at most 19.967 ms after its byte lands in UART0's FIFO | interpretation | Platform Input; trigger: a guest that needs sub-frame input timing |
| **R-KB1** — **DISCHARGED 2026-09-18** | **this release wires the path; it does not prove the wire.** Nothing host-side can execute it, so until Francesco's sitting the evidence is structural only | residual | Francesco; trigger: the R-e sitting |  **Discharged at the fourth sitting:** Francesco typed a full sentence at the Kickstart `1>` prompt and AmigaDOS answered it (photograph). The wire is proven; the structural evidence this row disclaimed is no longer the only evidence there is.
| **R-KB2** | the R0422 bring-up stage still runs at the end of `kernel_main` with its **own** unbound model and its own sinks. This release does not touch it, and it remains what `main.c:2846` says it is: a validation harness, not the machine wiring | scope note | Platform Input; trigger: a reader mistaking its counters for the guest's |

## 8. Gate 3 will need

- the two edits in `main.c` and the `AM_KS_FIELD_US` definition;
- the structural guard and its mutation run;
- `verify` and a cross build;
- the validation plan and captures template — **and then it stops.**
