# R0453 — The polled UART's TX wait feeds the audio FIFO

> **Status, recorded 2026-09-11 by R0455 (Documentary Consistency):**
> **MERGED 2026-09-10** to `main` (`bb54b99b`), with host Gate 4 green
> (`docs/gate4_result.md`). The target listening (the scale with its
> per-second lines: clean, `fifo_empty_drains` 0) is batched into R0449's
> session, with its revert pre-declared. The "OPENED" line below is kept
> as written.

**Status:** OPENED 2026-09-10 by splitting R0449 under Manifest §28.3 (a
validated Platform Output behaviour changes and new acceptance criteria are
required). **Gate 0:** the R0447 record (boots 6 and 10: the polled UART
blocks the core ~3 ms per line, the PWM FIFO empties in 144 µs, each
progress line was a crackle; the mailbox wait was the last such wait and
the drain hook closed it) and the polled-delivery residual in the register.
**Gate 1:** this document — no ADR: the behaviour is C-AO-R1's ratified
companion rule ("every core wait feeds the FIFO"), applied to one more
wait the HAL owns, with `am_fb_rpi4_set_wait_hook`'s ratified shape.
**Milestone:** Historical Boot (Platform Output behaviour — Francesco's
ADR-0046 classification rule). **Model policy:** main session, every Gate
(no new architecture: a reuse of R0447's hook).

## Objective

Printing on the Pi UART no longer starves the audio FIFO: the TX-FIFO-full
spin in `uart0.c` runs the audio drain as its wait hook, so a stage may
print while audio is live without an audible gap — replacing R0447's
practice "no UART inside a paced audio run" with the other half of the
ratified rule.

## Scope

IN: `uart0_set_wait_hook(void (*)(void *), void *)` in
`src/hal/rpi4/uart0.c/.h` (the hook called inside the TX-FIFO-full spin);
`main.c` installs `audio_drain_cb` on it where it installs the mailbox
hook; **the invariant "the drain callback never prints"** (a print inside
it would recurse) pinned by a clause in `tools/check_rpi4_boot_image.sh`
(no `uart0_` call inside `am_audio_rpi4.c`); the R0447 LISTEN stage gains
a status line once per Amiga second DURING the paced scale (the lines
boot 6 removed because they crackled) — the release's own audible test.
OUT: DMA delivery (the residual's durable form, its own ADR); any model
change; the Kickstart stage (R0449, which uses this).

## Note (2026-09-10)

The hook is installed once, where the mailbox hook is, so EVERY stage
after it drains audio while it prints — not only the LISTEN stage; Gate 4
names this as the one behavioural difference from main for the other
stages (their prints take the same time; the drain only fills otherwise
idle spin time).

## Acceptance (pre-declared)

1. Both cross builds clean, warning sets identical to main's apart from
   the new code; the never-prints clause passes and is mutation-verified
   (a `uart0_puts` inserted in `am_audio_rpi4_drain` makes it fail).
2. Host `verify` green (no model file touched).
3. **Target (Francesco's):** the R0447 scale plays WITH a status line per
   Amiga second printed during it: **clean by ear** and
   `fifo_empty_drains = 0` with `max_drain_gap_us` below 144 over the run
   (boot 6 is the control: the same prints without the hook crackled).
   Batched into the one target session of R0449 (the scale is the image's
   first stage) — no extra session.
4. Register: the polled-delivery residual's trigger ("the first stage …
   that adds a core wait") recorded as FIRED and dispositioned — the UART
   TX wait is fed; the row stays open (owner unchanged: DMA delivery) for
   waits the HAL does not own and for the cost of polling.

## Gate plan

Gate 0/1: this document (2026-09-10). Gate 2: main session (reuse of a
ratified shape; no convention changes). Gate 3: on a branch
`release/r0453-uart-wait-audio-drain`. Gate 4: host now, target inside
R0449's session. Gate 5: `--no-ff` merge; the register row updated.
