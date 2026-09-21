# R0475 — Ctrl-Amiga-Amiga resets the machine: the `/KBRST` line gets a consumer

**OPENED 2026-09-20** under Manifest §28.3, on **Francesco's decision**
(*"posticipiamo il joystick. risolviamo il problema del reboot"*), which is the
input **R-KB3** was waiting for: ADR-0034 D3.6 made the `/KBRST` decision his,
and the choice was between wiring a consumer and declaring the combination
inert. He chose to wire it.

Owner: **Platform Input**.

## The finding this closes

**R-KB3, registered at R0470's Gate 4 and open since:** the reset combination
works to its last documented anchor and stops there.

- The RP2040 emits one RESET packet (verified on the board 2026-09-03);
- the bridge routes it through `on_reset` into the keyboard model;
- `am_kbd_post_reset` raises `reset_asserted` (`am_kbd_model.c:423`);
- **and a sweep of `src/` and `include/` finds no consumer.** The field is
  written there, read by its own accessor at `:600`, declared in the header,
  and otherwise touched **only by two host tests**.
- **The other end is open too:** `am_kbd_model_reset` — the *machine finished
  `/KBRST`* entry — has **no caller in `src/`**.

**Observed on hardware:** after the combination the keyboard keeps working —
the model clears its queue and recovers correctly under CC-40 — **and Aminds
does not reset.**

## What this release is NOT

**It does not invent a reset mechanism, and it must not.** ADR-0034 D3.6 is
explicit that the AHRM documents **no** reset path for the A500: node0179's
Hard Reset opens *"Valid for all keyboards except the Amiga 500"*, and D3.6
**refuses** to model `$78` and the A1000/A2000 two-warning sequence as if it
were the A500's — *"which would be fabrication (§6.4) dressed as fidelity"*.

That refusal stands. This release adds **no** new keyboard-side behaviour, no
`$78`, no warning codes, no timers. It consumes a line the ratified design
already asserts.

## What it does

The loop the ADR's own trigger names: **read `am_kbd_reset_asserted`, reset the
machine, then call `am_kbd_model_reset` to close the loop** — the last step
being what makes the keyboard resend its power-up stream, which node0179 *does*
source.

## The one real engineering question, found at Gate 0

`am_machine_reset` is already a faithful **warm** reset, and that is verified
rather than assumed: `am_memory_reset` *"deliberately does not clear storage:
on real hardware RAM contents survive a reset"* and restores `overlay = 1` so
the ROM answers at `$000000` again (node0171).

**But it also resets the timing**, and the Kickstart run loop keys off exactly
that: `m->timing.cck` against the run budget, `m->timing.frame` against
`last_frame`, and the per-Amiga-second status marks. A reset mid-run rewinds
all three.

**That is a host-loop problem, not a fidelity one**, and it is where the
release's care goes — the machine resets correctly; the loop around it must
notice and carry on.

## Status

**OPEN. Gate 0 COMPLETE 2026-09-20** (`docs/research_gate0.md`).
**GATE 1 CLOSED** (`specs/keyboard_reset_consumer.md`). **GATE 3 DONE.**
**FROZEN 2026-09-21 — Gate 5.** **GATE 4, FIRST SITTING 2026-09-20: F10 and
F11 PASS, F FAILS** (`docs/gate4_sitting1.md`). **SECOND SITTING 2026-09-21:
ALL FOUR PASS** (`docs/gate4_sitting2.md`) — `ratio=100` at every one of twenty
status lines from `t=5s` to `t=105s`, where the first sitting sat at 115-126 for
a full minute; the status line resumes immediately where it had gone silent for
75 seconds; and the keyboard survives, in Francesco's own words *"funziona
perfettamente"*. Definition of Done met: the reset works, the loop survives the
rewind, both defects the first sitting found are measured fixed on the board,
and every residual carries an owner and a trigger.

**THE RESET ITSELF IS ACCEPTED, and the capture proves it beyond the eye.**
After the combination the LED trace reads `pin 0->1 at frame 0 cck 20` — a
posture reachable from nothing but `am_machine_reset` — and the two transitions
that follow are **byte-identical to the first boot's, at the same colour
clock**. The ROM re-ran and reproduced its own power-LED pulse to the cycle.
The block appears twice: the second combination worked too, and the keyboard
survived both.

**WHAT FAILED WAS MINE, AND IT IS THE SAME DEFECT ONE LEVEL UP.** Gate 1 found
*one* unsigned subtraction by reading the line closely. What it never did was
**sweep for the pattern**. The loop holds **three** baselines in machine time;
R0475 created the rewind that invalidates all three; the Gate 1 guard rewound
one. `next_status` left stale silenced the status line for the whole 75 seconds
the machine had been running, then resumed printing `t=80s` for a machine 80
seconds past its *reset*. The governor's `cck0`/`t0` left stale unmoored the
pacing entirely — every deadline landed behind `now`, the throttle stopped
waiting, and the board free-ran at **1.24×** for the rest of the capture
against a `ratio=100` before.

**And a residual I wrote at Gate 1 was false.** R-RS3 stated the status cadence
was *"driven by host time and unaffected by the rewind"*; it is
`m->timing.cck >= next_status`, machine time, and it was the second defect.
Withdrawn and recorded as withdrawn. It is also the reason the sweep never
happened: having written down that the status window was safe, I did not read it.

**The machine model had already foreseen the rewind.** `am_drive` zeroes
`last_write_cck` at reset because *"a kept stamp would lie in the future."* The
gap was never in the model — only in the loop that presents it.

**Gate 4 evidence.** Host `verify` **rc=0, 29 508 `[PASS]`, 0 `[FAIL]`** —
29 505 plus exactly the 3 new clauses, stated before the run. Cross build
**rc=0**, `kernel8.img` 884 404 bytes, the new UART string confirmed present in
the shipped image rather than optimised away. Cross `verify` **rc=0, 40
`[PASS]`**. All four new mutations bite.

**Two edits, and nothing in `src/machine/`.** `ks_field` consumes the line —
machine first, model second, after the tick — and `guest.c`'s Kickstart loop
re-baselines when machine time rewinds.

**THE DEFECT GATE 1 FOUND WHILE SPECIFYING, not at the bench.** `guest.c:876`
computes `uint64_t d_cck = m->timing.cck - mark_cck;` — an **unsigned**
subtraction. After a reset `cck` is small and `mark_cck` is large, so it
**underflows to about 2^64**, and that value is the numerator of the `ratio=`
the status line prints. **The line would not fall silent; it would lie** — and
`ratio` is one of the first things a sitting is read for.

**Evidence.** Host `verify` **rc=0, 29 505 `[PASS]`, 0 `[FAIL]`** — up from
29 492 by **exactly the 13** the new guard (5) and the new host test (8) print,
predicted before the run and matched. Cross build **rc=0**, `kernel8.img`
884 148 bytes; cross `verify` **rc=0, 40 `[PASS]`**. `check_kbd_reset.sh`
passes and **bites on four mutations**, each verified to have changed the file
first, with the tree restored byte-identical.

**The new host test is the one that matters**, and it asks the question a cold
boot would fail: after assert → machine reset → close the loop, **RAM written
before the reset is still there**, the model is **still bound to the same
CIA**, and the power-up stream **still reaches the guest**. Eight assertions.

**No ADR is expected.** D3.6 already decided the shape and assigned the owner;
this implements the trigger he has now fired. If Gate 1 finds a public surface
must move, it says so and stops.

## The honest limits, stated before the work

- **The corpus is absent from this machine.** No `ahrm/` directory and no
  `node0*` files exist here, so this Gate 0 could not run the protocol's own
  corpus sweep. Every Amiga-side claim above is cited to **ratified ADR text**,
  which §11.1 ranks as authority, and no new sourced claim about `/KBRST` is
  made. Registered as **R-RS1**.
- **`main.c` and `guest.c` are cross-only**, so no host test can execute the
  wiring. The model side, however, is host-testable, and the reset protocol
  (`assert → machine reset → model_reset → power-up stream`) can be exercised
  there in full.

## What is Francesco's

**Acceptance on the board:** press Ctrl-Amiga-Amiga on a running Kickstart and
watch it come back to the insert-disk hand — with the keyboard still working
afterwards, which is the part that already works today and must not regress.
