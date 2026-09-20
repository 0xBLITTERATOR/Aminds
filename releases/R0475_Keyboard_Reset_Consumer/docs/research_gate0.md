# R0475 — Gate 0: the machine already resets correctly; only the loop around it is missing

**2026-09-20.** Every statement below was produced by reading the file it names.
**The Amiga-side corpus is not on this machine** (§5), so no new sourced claim
about `/KBRST` is made here; the Amiga-side authority cited is ratified ADR
text, which §11.1 ranks above this record.

---

## 1. The gap, exactly as R-KB3 left it

| link | state | read from |
|---|---|---|
| RP2040 emits one RESET packet on the combination | **works**, verified on the board 2026-09-03 | R0422's report |
| the bridge routes it through `on_reset` | **works** | `am_input_bridge.c`, `AM_PKT_RESET` |
| `am_kbd_post_reset` raises `reset_asserted` | **works** | `am_kbd_model.c:423` |
| **something reads it and resets the machine** | **MISSING** | swept: written at `:423`, read by its own accessor at `:600`, otherwise touched **only by two host tests** |
| `am_kbd_model_reset` closes the loop | **MISSING** — **no caller in `src/`** | swept |

**On hardware:** the keyboard keeps working after the combination (the model
recovers under CC-40) and **Aminds does not reset**.

---

## 2. THE FINDING THAT SHAPES THE RELEASE: `am_machine_reset` is already a faithful warm reset

This was the release's main risk — that a reset would be a *cold boot*, wiping
RAM and ejecting the diskette, when a real `/KBRST` is warm. **Six checks, each
read rather than assumed, and all six already correct:**

| concern | what the code does | where |
|---|---|---|
| **RAM contents** | *"Deliberately does not clear storage: on real hardware RAM contents survive a reset"* | `am_memory.c:895-900` |
| **the ROM overlay** | `overlay = 1` — the ROM answers at `$000000` again (node0171) | `am_memory.c:901` |
| **the diskette** | *"THE POWER-UP POSTURE, except that the diskette stays in the drive (D1.6 — a reset does not eject)"*, with `chng = 1` so the guest re-identifies it | `am_drive.c:613-632` |
| **a write in flight** | *"A DIRTY TRACK IS DECODED FIRST, so a reset in the middle of a write loses nothing the guest had already put on the disk"* — which is Francesco's non-negotiable persistence | `am_drive.c:621-623` |
| **the audio and display sinks** | they attach to the **bus**, and `am_bus_reset` is *"bookkeeping only… wiring is identity, not state (ADR-0015 Decision 8), and a machine that lost its wiring on reset would have to be re-wired by someone"* | `am_bus.c:403-418` |
| **the keyboard model's CIA pointer** | `am_kbd_model_reset` preserves `m->cia` and `m->now_us` explicitly; the CIA is reset **in place**, not reallocated | `am_kbd_model.c:333-337` |

**So the machine side of this release is empty.** Nothing in `src/machine/`
changes. That is the useful half of Gate 0: it bounds the work to the HAL.

---

## 3. The one real problem: the reset rewinds machine time, and the loop keys off it

`am_machine_reset` calls `am_timing_reset` (ADR-0015 D9's order), which returns
the colour-clock counter and the frame counter to zero. **The Kickstart run
loop uses all three of those**, at `guest.c:629-660`:

```c
while (!m->cpu.stopped && m->timing.cck < budget_cck) {
    ...
    if (m->timing.frame != last_frame) { last_frame = …; on_field(…); }
    ...
    if (m->timing.cck >= next_mark) { … one status line per Amiga second … }
```

A reset mid-run therefore rewinds the run budget, sends `frame` back to 0
against a stale `last_frame`, and rewinds the per-Amiga-second marks.

**This is a host-loop problem and not a fidelity one**, and the machine's own
code already reasons about exactly this rewind: `am_drive_reset` zeroes
`last_write_cck` deliberately because *"am_timing_reset rewinds machine time,
so a kept stamp would lie in the future."* The loop must do the same kind of
thing for its own bookkeeping.

**Gate 1 decides how**, and the candidates are named so it argues rather than
picks: recompute the loop's three derived values after a reset; or give the
reset its own re-entry into the run; or leave the budget alone and accept a
longer run. **None of them touches `am_machine_reset`**, which is ratified and
correct.

---

## 4. Where the consumer goes

`ks_field` (`main.c`) already runs **once per PAL field** and already holds the
keyboard's tick. A reset is a once-per-session event; a field is 19.967 ms;
there is no argument for anything finer, and the alternative sites are all
occupied or wrong for it:

| site | verdict |
|---|---|
| `ks_field` | **the candidate** — per field, already holds `am_kbd_model_tick`, and `main.c` owns it |
| the `drain` callback (28,300/s) | absurd for a once-per-session event, and R0474 has just made that path latency-critical |
| inside `guest.c`'s loop | a §6.3 surface change for something a local composition does, which R0470's Gate 0 already rejected once |

---

## 5. The corpus is absent from this machine, and this record says so

The Gate 0 protocol requires a complete-corpus sweep with per-node
dispositions. **It could not be run:** there is no `ahrm/` directory and no
`node0*` file anywhere under `/home/francesco`, verified by filesystem search.

**Dispositioned on R0458's precedent**, as this milestone has already done
twice this week for the absent RKRMs and for USB HID: name the absent corpus,
cite what is reachable, and make no new sourced claim.

**What is reachable, and it is enough:** ADR-0034 **D3.6**, ratified, which
already settled the Amiga-side question and did it by *refusing* to answer part
of it —

> node0179 (Hard Reset) opens: *"Hard Reset happens after Reset Warning.
> **Valid for all keyboards except the Amiga 500.**"* So for the A500 the AHRM
> **documents no reset path at all** … Decided: RESET stays an out-of-band
> Ordered Input Event with no SDR encoding. Refused: modelling `$78` plus the
> two-warning-code / 250 ms / 10-second sequence as if it were the A500's,
> **which would be fabrication (§6.4) dressed as fidelity.**

**This release adds nothing to that.** It does not model `$78`, warning codes
or timers. It consumes a line the ratified design already asserts, and calls a
machine reset that is already faithful. **Registered as R-RS1.**

---

## 6. What Gate 1 owes

1. The consumer in `ks_field`: read, reset, `am_kbd_model_reset`, in that
   order — and **why that order**, since the model must not be re-armed before
   the machine has taken the reset.
2. The loop's three derived values after a rewind (§3), argued.
3. Acceptance criteria: the model-side protocol is **host-testable in full**
   (assert → machine reset → `model_reset` → the power-up stream is re-queued),
   which is more than R0470 or R0471 could say of their own wiring; the HAL
   composition needs a structural guard; the board needs one press.
4. **A regression that must be stated as a criterion, not assumed:** the
   keyboard keeps working after the combination. It does today — that is what
   R0470's sitting showed — and a release that resets the machine but leaves
   the keyboard dead would be a worse outcome than the gap it closes.
