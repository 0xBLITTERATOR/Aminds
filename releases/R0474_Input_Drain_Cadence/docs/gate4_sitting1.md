# R0474 — Gate 4, first sitting: the cost is nil, the counter is not zero, and it named its own second cause

**2026-09-20.** Image `r0474-drain` (banner confirmed), run by Francesco.

**Outcome: E10 PASSES. E11 DOES NOT.** The release goes back to its
specification, which is what a criterion is for.

---

## 1. E10 — what the 566× finer drain cost: nothing measurable

| reading | this sitting | criterion |
|---|---|---|
| **RTF-3** | **3.33×** | ≥ 1.15× |
| `ratio` | 100 throughout | held |
| `fifo_empty_drains` | 0 | 0 |
| audio `underruns`, `dma_errors`, `dma_stalls`, `dma_fallbacks` | 0 on every stage | 0 |
| `throttled` | `0x00000000` | 0 |

**PASSES, with a margin of 2.9×.**

**And the 3.33× is NOT an improvement from this release**, although it is
higher than the previous sitting's 3.19×. The PMU says why: branch mispredicts
**0.26 %** against **0.71 %**, and the boot started at **32 °C** rather than
48 °C. That is R0460's recorded image-level variance, not a gain — and
attributing it to R0474 would be exactly the kind of claim this project keeps
having to withdraw. **What the numbers support is the narrower and sufficient
statement: the finer drain cost no measurable margin.**

---

## 2. E11 — the counter is not zero, and the way it fails is the finding

`uart_rx_overruns` reached **28 over 340 s**. The criterion asked for zero, so
**E11 does not pass.**

**But first, the diagnosis is confirmed exactly.** At *every single sample* of
the run:

```
uart_rx_overruns == kbd_bad_frame == kbd_seq_gaps
```

1, 1, 1 … 2, 2, 2 … 28, 28, 28. A perfect 1:1:1 correspondence across 68 status
lines. **The byte loss IS overrun** — which before this release was a
hypothesis resting on an arithmetic estimate, and is now a measured fact. That
is what the counter was built for.

**And the residue has a signature, not a spread.** From t=220 s the counter
rises by **exactly +1 every 5 seconds** — 24 status lines, +24 — with nothing
in between. A rate that matches the status line's own period is not a rate; it
is an event.

### The second cause, and its arithmetic

| quantity | value |
|---|---|
| the status line | **305 characters** |
| at 115200 8N1 | 86.8 µs per character |
| so the line blocks the core for | **26.5 ms** |
| the firmware's 8 ms floor delivers | 125 packets/s × 5 B = 625 B/s |
| bytes arriving during one line | **16.5** |
| a PL011 receive FIFO holds | 16 |

**16.5 against 16 predicts exactly one overrun per line, and one per line is
what the capture shows.**

The cause is `uart0_putc`'s spin. It has a wait hook — R0453 installed one so
that a blocked transmit still feeds the PWM FIFO — and that hook ran the audio
drain **and nothing else**. Nothing drained the receive side while the core
spent 26.5 ms transmitting.

### The repair: every core wait drains the input

R0453's rule was *every core wait feeds the PWM FIFO*. Its symmetric half was
missing, and is now present: **every core wait also drains the UART.** All
three hooks the HAL owns — framebuffer, UART and SD — bind one composition that
feeds the audio first and then drains the input.

**The UART's status line is not the worst case.** Any wait longer than
16 bytes ÷ 625 B/s = **25.6 ms** overflows at this traffic rate, and **R0466
exists for a write-back stop of 5.78 seconds.**

**Safe inside a transmit spin, checked rather than assumed:** the drain path
reads `uart0_getc_nb` only, which never spins and never transmits, and neither
the bridge nor either model prints or calls `uart0_`.

---

## 3. What this sitting does NOT show, and it matters for the re-run

**Whether the motion case is fixed is not in this capture.** Case B asked for
30 s of hard mouse movement; the counter shows **no motion-correlated bursts at
all** — only the once-per-line ticks — and `kbd_present` reads false
throughout. The previous sitting's 229 losses came in two bursts *while the
mouse moved*; this one shows the floor traffic alone.

So the honest reading is:

- **the burst pattern is absent** — consistent with the cadence fix working;
- **it is not demonstrated absent under motion**, because motion is not
  evidenced in this capture.

**The re-run needs case B actually exercised**, and with the second fix in
place the expectation is now `uart_rx_overruns=0` **including** across status
lines.

---

## 4. Two defects in the repair itself, both caught by instruments

1. **`hal_wait_cb` was placed inside `#ifdef AMINDS_KICKSTART`** while the three
   hook bindings sit outside it, so the standard image would not compile. The
   freestanding syntax check caught it — *the same class of mistake as R0471's
   cross-link failure, a symbol defined in one configuration and used in
   another, and this time a tool found it rather than Francesco.*
2. **The boot-image check failed**: it pinned the literal name
   `am_sd_rpi4_set_wait_hook(audio_drain_cb` as a proxy for the intent its own
   message states — *"installed with the audio drain"*. The clause now checks
   the **intent**: the hook is installed, and what it installs still feeds the
   audio. **Stronger than before, not relaxed.**

---

## 5. After the repair

Host `verify` **rc=0, 29 487 `[PASS]`, 0 `[FAIL]`** (predicted before the run
and matched); cross build **rc=0**, `kernel8.img` 884 516 bytes; cross `verify`
**rc=0, 40 `[PASS]`, 0 `[FAIL]`**; `check_uart_overrun.sh` now carries six
clauses and **bites on seven mutations**.

**Next: one more sitting, and case B actually moved.**
