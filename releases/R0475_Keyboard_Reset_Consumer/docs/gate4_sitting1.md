# R0475 — Gate 4, first sitting: the reset works, and it unmoored the loop

**2026-09-20.** Image `r0475-reset` (banner confirmed), run by Francesco.

**Outcome: F10 and F11 PASS. F-F (`ratio` sane across the reset) FAILS, and
the failure is mine.** Two of the three baselines the loop holds in machine
time were left stale by the Gate 1 guard. Both are fixed; the release needs
one short second sitting.

---

## 1. The reset itself: accepted, and the capture proves it twice over

Francesco recorded A–E OK by eye. The capture confirms every one of them
independently, and the strongest evidence is one he did not have to look for.

Before the combination, the live LED trace reads:

```
LED: CIA-A PA1 pin=1 at reset
LED: CIA-A PA1 pin 1->0 at frame 16 cck 1179727
LED: CIA-A PA1 pin 0->1 at frame 16 cck 1179742
LED: CIA-A PA1 pin 1->0 at frame 107 cck 7642872
```

After it:

```
LED: CIA-A PA1 pin 0->1 at frame 0 cck 20
LED: CIA-A PA1 pin 1->0 at frame 16 cck 1179727
LED: CIA-A PA1 pin 0->1 at frame 16 cck 1179742
```

**`frame 0 cck 20` is reachable from nothing but `am_machine_reset`** — R0374's
own header, at the top of this same capture, prints exactly that posture after
a reset. And the two transitions that follow are **byte-identical to the first
boot's**, at the same colour clock: the ROM re-ran and reproduced its own power
LED pulse to the cycle. That is not a glitch that resembles a reset; it is the
same machine executing the same code from the same state.

The block appears **twice**, which is case E — the second combination.

**F11, the one that mattered.** `kbd_present` goes true again after each
reset and packets keep arriving, so the keyboard survives the rewind. A release
that reset the machine and left the keyboard dead would have been worse than the
gap it closed; it does not.

---

## 2. F-F FAILS: `ratio` is not a lie, but it is not 100 either

`ratio=100` for the whole run before the reset. Immediately after: **126**, then
**115–124 for the entire minute that followed**. The Gate 1 guard did its job —
the number is not the ~2^64 nonsense an unguarded unsigned subtraction would
have printed — but a machine that should be paced to real time ran **24 % fast**
and stayed there.

**And the status line went silent for 75 seconds** across the reset: the last
pre-reset line is `t=75s`, the next is `t=80s`, and between them lies a whole
re-boot. `t=80s` is then printed for a machine **80 seconds past its reset**,
not 80 seconds into the run.

### The diagnosis: three baselines, one guard

The Kickstart loop holds **three** quantities anchored in machine time. R0475
created the rewind that invalidates all three, and the Gate 1 guard rewound one.

| baseline | where | what the rewind did to it |
|---|---|---|
| `mark_cck` / `mark_t` / `last_frame` | `guest.c`, the status window's own mark | **guarded at Gate 1.** Correct |
| `next_status` | `guest.c:759`, the threshold `m->timing.cck >= next_status` | **stale.** Machine time returned to 0 beneath a threshold standing at 283,751,600 cck, so no line could print until the machine re-earned 80 Amiga-seconds — the 75 s of silence, exactly |
| `g_gov.cck0` / `g_gov.t0` | `main.c:963`, the real-time governor | **stale, and this is the 124 %.** `gov_deadline` computes `t0 + (cck_now - cck0) * freq / CCK_HZ`: after the rewind `cck_now - cck0` restarts near zero while `t0` stays 75 seconds in the past, so **every deadline lands behind `now`**, the throttle's wait breaks on its first iteration, and the governor stops pacing altogether — until machine time climbs back to where it was, about five minutes |

**1.24× is therefore a second, unplanned datum worth keeping: it is this
board's true unpaced speed on the full Kickstart workload with both sinks
attached** — against RTF-3's ≥ 1.15× criterion, and far below the 3.19× the
R0375 micro-workload reaches.

### The part that is a process failure, not just a code one

Residual **R-RS3**, which I wrote at Gate 1, said:

> *`ks_on_status`'s 5-second cadence is driven by host time and is unaffected by
> the rewind.*

**That is false.** The cadence is a machine-time threshold, and it is the second
defect above. The residual is withdrawn and recorded as withdrawn rather than
edited away. It also explains why Gate 1 stopped where it did: having written
down that the status window was safe, I did not go and read it. The Gate 1 find
came from reading one line closely; what was missing was a **sweep for the
pattern** — every baseline in the loop that lives in machine time.

**The machine model had already got this right**, which sharpens it further.
`am_drive`'s reset zeroes `last_write_cck` with the reason stated in its own
comment: *"am_timing_reset rewinds machine time, so a kept stamp would lie in
the future."* The model anticipated the rewind years of releases ago. The gap
was never in the model — only in the loop that presents it.

---

## 3. The fix

- **`guest.c`**, in the existing rewind guard: re-base `next_status` to
  `m->timing.cck + KS_STATUS_CCK`, and **announce the rewind on the UART**, once,
  so no capture has to infer a discontinuity from a `t=` that restarts.
- **`main.c`**, in `ks_field`'s consumer: `gov_prime()` after `am_machine_reset`.
  This is the re-anchor the house already uses for a mid-run discontinuity —
  ADR-0059 D3's D8 resume calls it and nothing else. Its `back_parity`
  assignment is idempotent at this call site **by derivation, not by luck**:
  `gov_present_and_track` has just flipped to `p` and left `back_parity = p ^ 1`,
  and `gov_prime` recomputes `last_flip_parity ^ 1`, which is the same value — so
  re-anchoring the clock cannot disturb the field being drawn.

Three new guard clauses (F12, F13), all four mutations shown to bite.

**Evidence, predicted then measured.** Host `verify` **rc=0, 29,508 `[PASS]`,
0 `[FAIL]`** — 29,505 plus exactly the 3 new clauses, stated before the run.
Cross build rc=0, `kernel8.img` 884,404 bytes, the new string confirmed present
in the shipped image rather than optimised away. Cross `verify` rc=0, 40 `[PASS]`.

---

## 4. One finding that is not this release's: `uart_rx_overruns=2`

Flat at 2 from `t=5s` to the end, with `kbd_bad_sync=0`, `kbd_bad_frame=0`,
`kbd_seq_gaps=0` across **11,581 packets**.

Both overruns happen **before the first status line** — during the ~821 ms
SD-card load, which does not drain UART0. A mouse was attached at power-on in
this sitting, so bytes were arriving throughout it.

**This is not an R0474 regression.** R0474's accepted sitting had nothing
connected until t=80 s (its own table records 0 packets/s for t=5–75 s), so
nothing was transmitting during its boot and its zero was never tested against
this condition. Effect here is nil — the loss precedes the bridge's first sync
lock, so it produces no sequence gap — but a command pressed *during* the load
would be lost. Registered as **R-RS6**, owned by Historical Boot's storage path,
not by this release.
