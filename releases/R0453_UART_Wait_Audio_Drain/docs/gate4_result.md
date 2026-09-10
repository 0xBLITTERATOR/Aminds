# R0453 — Gate 3/4 record (2026-09-10, main session)

## Gate 3 — what changed (the release document's scope, exactly)

- `src/hal/rpi4/uart0.h/.c`: `uart0_set_wait_hook(void (*)(void *), void *)`;
  the hook runs inside `uart0_putc`'s TX-FIFO-full spin (the
  `am_fb_rpi4_set_wait_hook` shape of R0447). The header states the
  invariant: the hook must never print.
- `src/hal/rpi4/main.c`: `uart0_set_wait_hook(audio_drain_cb, &g_audio)`
  installed beside the mailbox hook, right after the audio device's init —
  so EVERY later stage's prints fill otherwise-idle spin time with the
  drain (the one behavioural difference from main for the other stages;
  their prints take the same time).
- `src/hal/rpi4/guest.c` `guest_play_scale`: one status line per Amiga
  second DURING the paced scale (`[scale] second N cck=…`) — the lines
  R0447 boot 6 removed because they crackled; now the release's own
  audible test.
- `tools/check_rpi4_boot_image.sh`: "the audio drain never prints" —
  `am_audio_rpi4.c`, comments stripped, contains no `uart0_`.

## Gate 4 — host

| check | reading | verdict |
|---|---|---|
| default cross build | `kernel8.img` 530,384 B; warnings: only the four pre-existing `freestanding.c:113` | PASS |
| profile cross build (`-DAMINDS_ENGINE_PROFILE=ON`) | 532,300 B; same four warnings | PASS |
| cross `verify` (`check_rpi4_boot_image.sh`) | every check PASS, the new clause included | PASS |
| mutation: a `uart0_puts("x")` inserted at the top of `am_audio_rpi4_drain` | the new clause FAILS ("makes 1 uart0_ reference(s)"); file restored, no diff | PASS (the clause bites) |
| host `verify` (default configuration) | exit 0, 0 FAIL lines (no model file touched) | PASS |

## Gate 4 — target (Francesco's; batched into R0449's single session)

Pre-declared: the R0447 scale, now with a status line each Amiga second,
**clean by ear**, and `fifo_empty_drains = 0`, `max_drain_gap_us` below 144
on the LISTEN counters line. The control is R0447 boot 6 (the same kind of
line without the hook: crackles). **If the scale crackles or
`fifo_empty_drains` > 0, R0453 is reverted (one revert of its merge),
pre-declared.** Merged before the session so that R0449's image carries it.

## Register

The polled-delivery residual's trigger ("the first stage … that adds a
core wait") FIRED with this release; disposition: the UART TX wait is
fed; the row stays open (owner unchanged — DMA delivery, its own ADR) for
waits the HAL does not own and for the cost of polling.
