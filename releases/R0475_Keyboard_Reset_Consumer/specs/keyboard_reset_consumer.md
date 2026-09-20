# R0475 — Gate 1 specification: consume the line, and let the loop survive the rewind

**2026-09-20.** Written against `src/hal/rpi4/main.c`, `src/hal/rpi4/guest.c`,
`src/machine/am_kbd_model.c` and `src/machine/am_machine.c` at commit
`9206e485` — read, not recalled. Gate 0's record: `docs/research_gate0.md`.

**No ADR.** ADR-0034 D3.6 already decided the shape and assigned the owner;
Francesco fired the trigger. Nothing here adds keyboard behaviour: no `$78`, no
warning codes, no timers.

**Nothing in `src/machine/` changes.** Gate 0 verified on six counts that
`am_machine_reset` is already a faithful *warm* reset.

---

## 1. The consumer, and why its order is normative

In `ks_field` (`main.c`), which already runs once per PAL field and already
carries `am_kbd_model_tick`:

```c
if (am_kbd_reset_asserted(&g_kbd_model)) {
    (void)am_machine_reset(&g_machine);   /* the /KBRST pulse */
    am_kbd_model_reset(&g_kbd_model);     /* the machine has finished it */
}
```

**The order is normative, and not merely tidy.** `am_kbd_model_reset` queues
the power-up stream and enters SYNC — it re-arms the keyboard. Doing that
*before* the machine reset would start clocking power-up bits into a CIA that
`am_chipset_reset` is about to clear, losing whatever was in flight and leaving
the model believing it had transmitted. The machine takes the reset first; the
keyboard then does what node0179 sources — *"The keyboard must resend the
powerup key stream!"*

**`am_kbd_model_reset` is also what clears the line.** It is the only thing
that does: `reset_asserted` is set in `am_kbd_post_reset` and cleared by the
`memset` inside `am_kbd_model_reset`, which preserves `m->cia` and `m->now_us`
deliberately. So the two calls together are the complete handshake, and
omitting the second would reset the machine **every field, for ever**.

**Where it sits inside `ks_field` matters too:** after the governor, after the
poll, after the keyboard tick — a reset acts on the field that has just been
accounted for, not in the middle of accounting for it.

---

## 2. THE REWIND, and the defect Gate 1 found while specifying it

`am_machine_reset` calls `am_timing_reset`, so the colour-clock and frame
counters return to zero **under a loop that is holding baselines into them**.
`guest_run_kickstart` keeps two (`guest.c:760-761`, set at `:823-824`):

```c
uint64_t mark_cck;   /* machine time at the last status mark */
uint64_t mark_t;     /* host time at the same instant */
```

and at `:876` computes

```c
uint64_t d_cck = m->timing.cck - mark_cck;
```

**That subtraction is unsigned.** After a reset `m->timing.cck` is small and
`mark_cck` is large, so `d_cck` does not merely go wrong — it **underflows to
roughly 2^64**, and it is the numerator of the `ratio=` figure the status line
prints. **The line would not fall silent; it would lie.**

*(Found by reading the loop while writing this specification, not at the bench.
The release would otherwise have produced a capture whose own health figure was
nonsense from the moment the combination was pressed — and `ratio=100` is one
of the first things a sitting is read for.)*

### The fix, in the loop that owns the baselines

Immediately after the `on_field` callback — which is the only place a reset can
be taken — `guest_run_kickstart` re-baselines when machine time has moved
backwards:

```c
/* R0475: MACHINE TIME CAN REWIND. A /KBRST reset returns the timing to
 * zero beneath this loop, and mark_cck / last_frame are baselines INTO
 * machine time. Unfixed, `m->timing.cck - mark_cck` underflows and the
 * ratio the status line prints becomes nonsense. The loop follows the
 * clock down rather than assuming it only ever climbs. */
if (m->timing.cck < mark_cck) {
    mark_cck   = m->timing.cck;
    mark_t     = timer_now();
    last_frame = m->timing.frame;
}
```

**Three notes on why it is shaped this way.**

1. **It is general, not reset-specific.** The loop no longer assumes machine
   time is monotonic, whatever rewinds it. A guard that names `/KBRST` would
   have to be revisited by the next thing that resets the machine.
2. **It lives in `guest.c` because the baselines do.** They are locals of that
   loop; the HAL cannot reach them. This is **not** a surface change — no
   signature moves, no parameter is added — which is the distinction R0470's
   Gate 0 drew when it rejected a new `guest_run_kickstart` parameter under
   §6.3.
3. **`last_frame` is re-baselined in the same place** although a stale value
   costs only one spurious `on_field` call. Leaving one of the two baselines
   stale while fixing the other is the kind of asymmetry that reads as an
   oversight later.

---

## 3. What this release deliberately does not do

- **No change to `am_machine_reset`.** It is ratified and Gate 0 verified it on
  six counts.
- **No `$78`, no warning codes, no reset-warning timer** — D3.6 refuses them
  for the A500 as fabrication dressed as fidelity, and that refusal stands.
- **No new seam.** The consumer is a composition in `main.c`; the rewind guard
  is local to `guest.c`.
- **No attempt to re-attach anything after the reset.** Gate 0 verified the
  sinks, the diskette and the model's CIA pointer all survive by design.

---

## 4. Acceptance criteria

**The model-side protocol is host-testable in full** — more than R0470 or
R0471 could say of their own wiring — because `am_kbd_model` and `am_machine`
both compile on the host.

| # | criterion | instrument |
|---|---|---|
| **F1** | `am_kbd_post_reset` raises the line; `am_kbd_reset_asserted` reports it | **ALREADY DISCHARGED** by `test_reset_is_out_of_band`, which has asserted it since R0420 |
| **F2** | `am_kbd_model_reset` **clears** the line, and is the only thing that does | **ALREADY DISCHARGED** by the same test |
| **F3** | after `am_kbd_model_reset` the power-up stream is re-queued — node0179's *"resend the powerup key stream"* | **ALREADY DISCHARGED** by the same test |
| **F4** | the model's CIA binding **survives** the reset: it is still bound and still clocks bytes afterwards | host test, against a real `am_cia_t` |
| **F5** | **a full machine reset leaves the machine usable**: RAM contents survive, the overlay is restored, the diskette is still inserted with `chng` latched, and the audio sink is still attached | host test against `am_machine_t` |
| **F6** | **the rewind guard**: after a reset mid-run the status baselines follow machine time down | **structural guard only** — see the correction below |
| **F7** | the consumer is in `ks_field`, **after** the tick, in the order reset-machine-then-reset-model | structural guard, comment-blind |
| **F8** | every clause of that guard **shown to bite** on a mutation, each verified to have changed the file first | mutation run |
| **F9** | host `verify` green, count reconciled; cross image builds; cross `verify` green | both builds, **run and not assumed** |
| **F12** | **the rewind re-bases `next_status` too**, and announces itself on the wire | structural guard (added at Gate 4) |
| **F13** | **`ks_field` re-anchors the governor** (`gov_prime()`) after the machine takes the reset | structural guard (added at Gate 4) |
| **F10** | **on the board: Ctrl-Amiga-Amiga returns Kickstart to the insert-disk hand** | Francesco |
| **F11** | **and the keyboard still works afterwards** — typing produces characters, and a second combination resets again | Francesco |

**Two corrections to this table, made while writing the tests rather than
after:**

1. **F1–F3 were already discharged.** `test_reset_is_out_of_band` has asserted
   all three since R0420 — the line is raised by the event, dropped by
   `am_kbd_model_reset`, and the power-up stream is re-queued. Claiming them as
   new criteria would have counted someone else's work as this release's.
   **The real position is stronger:** the protocol was already proven; only the
   consumer was missing.
2. **F6 cannot have a host test, and one was not written.** The guard lives in
   `guest.c`, which no host target compiles. A test of the underflow itself
   would assert the semantics of unsigned C arithmetic rather than anything
   this release wrote — **a criterion that cannot fail**, which is exactly what
   R0468 was opened to remove and what R0469 struck from its own table. F6 is
   therefore structural-only, and says so.

**What F1–F6 leave genuinely new is one host test**, and it is the one that
matters: the whole handshake at **machine** level — assert, reset the machine,
close the loop — followed by the question a cold boot would fail. It asserts
that **RAM written before the reset is still there**, that the model is **still
bound to the same CIA**, and that the power-up stream **still reaches the guest
through the reset CIA**. Eight assertions, all passing.

**F11 is not a formality.** The keyboard surviving the combination is what
already works today; a release that reset the machine and left the keyboard
dead would be a worse outcome than the gap it closes.

**F5 and F6 are the two that would otherwise ship broken and look right** — F5
because a cold-boot reset still *looks* like a reset until you notice the
diskette is gone, and F6 because a lying `ratio=` reads as a performance
problem rather than an arithmetic one.

---

## 5. Residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **R-RS1** | the AHRM corpus is absent from this machine, so every Amiga-side claim rests on ratified ADR text rather than a fresh corpus sweep | §6.4 disposition, on R0458's precedent | Platform Input; trigger: the corpus returning, or an A500 schematic |
| **R-RS2** | the reset is taken at a **field boundary**, so up to 19.967 ms of Amiga time may elapse between the combination and the reset | interpretation | Platform Input; trigger: a guest that measures its own reset latency, which no Amiga software does |
| **R-RS3** | ~~`ks_on_status`'s 5-second cadence is driven by host time and is unaffected by the rewind~~ — **WITHDRAWN AT GATE 4: THIS WAS FALSE, AND IT WAS MINE.** The cadence is `m->timing.cck >= next_status`, a **machine-time** threshold. Stating the opposite in a residual is precisely the unchecked claim §6.4 forbids, and it is why Gate 1 stopped at one baseline: having written down that the status window was safe, I did not go and read it. Superseded by R-RS5 | withdrawn, recorded | — |
| **R-RS4** | the **printed** `frame=` and `cck=` restart after a reset — a capture shows them going backwards once, which is correct and not a fault | disclosed reading | Platform Input; trigger: none — recorded so a sitting does not read it as corruption |
| **R-RS5** | **THE LOOP HELD THREE BASELINES IN MACHINE TIME AND R0475 FIRST REWOUND ONE.** `mark_cck`/`mark_t` (guarded at Gate 3), `next_status` and the governor's `g_gov.cck0`/`t0` (both guarded at Gate 4, from the board). The machine model had already foreseen the rewind — `am_drive` zeroes `last_write_cck` at reset because *"a kept stamp would lie in the future"* — so the gap was never in the model, only in the loop presenting it | defect, **fixed** | Platform Input; trigger: any new state in the Kickstart loop or its HAL callbacks that is derived from `timing.cck` or `timing.frame` across fields — it must be dispositioned against the rewind |
| **R-RS6** | **UART0 is not drained during the ~821 ms SD-card load**, so a device already attached at power-on overflows the receive FIFO before the guest loop exists. Francesco's sitting read `uart_rx_overruns=2`, flat for the whole run. Effect here is **nil** — the loss precedes the bridge's first sync lock, so it produces no gap, and 11,581 packets decoded with `bad_sync=bad_frame=seq_gaps=0`. It is **not** an R0474 regression: R0474's accepted sitting had nothing attached until t=80 s, so nothing was transmitting during its boot | disclosed limit | Historical Boot (the storage path, not this release); trigger: a Ctrl-Amiga-Amiga or any other command pressed **during** the load would be lost, or `uart_rx_overruns` climbing after t=5 s |

---

## 6. What Gate 3 will need

The two edits, the host tests for F1–F6, the structural guard with its mutation
run, both builds green — **and then it stops.** F10 and F11 are Francesco's.
