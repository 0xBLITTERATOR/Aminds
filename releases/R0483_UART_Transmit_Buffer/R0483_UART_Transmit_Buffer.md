# R0483 — The console no longer stops the machine to speak

**OPENED and IMPLEMENTED 2026-09-22** under Manifest §28.3, on Francesco's
report from the board: *"anche con ratio=100 l'audio prende dei buchi e si sente
a scatti."* Owner: Platform Output (the console is a HAL device).

## The finding, and why every instrument said "fine"

At `ratio=100` the machine was paced exactly, `fifo_empty_drains=0`,
`underruns=0`, `dma_errors=0` — and the music had a gap **every five seconds**.

The model was cleared first: traced on the host through the same demo phase,
Paula produced **5,533 samples per five fields against 5,542 expected** at the
tap rate, four channels live, periods and volumes moving like a tracker's.
**The audio was continuous at the machine boundary.** So the gap was made after
it.

`uart0_putc` spun on the PL011's TXFF flag until the transmit FIFO had room.
The 5-second status line had grown to **378 bytes** with R0482's counters —
**32.8 ms at 115200 8N1 — and for all of it no colour clock advanced.** The
wait hook kept feeding the audio DMA from the ring, but **the ring is filled
only by a running machine**, and the machine was in that loop. The ring holds
**41.3 ms** at target. One status line drained **79 %** of it; the elastic
controller then needed ~1.6 s at +2 % to refill; five seconds later, the next
line. A gap on a five-second clock, and `ratio` said nothing — the machine
had not run slow, it had **stood still**, which the ratio's own arithmetic
charges to the *next* window.

**This is the same stop that has made `lead_min5_us` negative on every
Kickstart run since R0454.** The register had explained those readings as "the
instrument measuring itself" and moved on. Nobody had connected them to the
ear, because until this week the console was short and the audio was a
ten-second scale.

**And this release's own author lengthened the line that morning** — 281 to 378
bytes — which is why the gap became audible now.

## The change

The console gets a **4 KiB transmit ring**. A print is a copy into it; the
bytes leave for the PL011 from `uart0_tx_drain()`, which the Kickstart loop's
existing drain hook already calls ~28,000 times a second. The wire still takes
32.8 ms for a status line; **the machine runs through it.**

Two properties are kept deliberately, and both are tested:

- **Order.** Every byte goes through the ring. Nothing overtakes.
- **No silent loss.** If the ring is full, `putc` drains synchronously — the
  old behaviour, never a dropped byte — and **counts it** (`tx_stalls`), so a
  capture can see the ring was undersized for what was printed.

The halt paths (`am_machine_step` failure, boot-stage failures, `[BOOT] done`)
call `uart0_tx_flush()` first, because after them nobody drains. Boot-time
prints before the loop exists behave as before: they fill the ring and then
stall through it.

`uart0.c` gains **one hardware seam**, `UART0_MMIO_RD/WR`, so a host test can
run the shipped driver against a fake PL011. No other file may define it.

## Evidence

| criterion | result |
|---|---|
| **host test, in this release's own directory** | 11 assertions against a fake 32-byte FIFO: a print into a full FIFO costs **zero spins**; 1,000 bytes arrive **in order across a ring wrap**; the byte past capacity **stalls, is counted, and still arrives**; flush empties the ring and feeds the hook; a print completes with no drain hook installed |
| **mutations** | the old blocking `putc`: **6 FAIL**; drop-when-full: **3 FAIL**; wrong order: **2 FAIL**; restored: 0 |
| host `verify` | rc=0, **29,544 `[PASS]`** (+11), 0 `[FAIL]` |
| cross | build rc=0, `kernel8.img` 894,868 bytes; cross `verify` rc=0 |

## What only the board can say

**Whether the five-second gap is gone at `ratio=100`.** And two numbers on the
status line: `tx_stalls` (must stay 0) and `tx_max_fill` (how deep the ring
went; a status line is 378, ten of them fit).

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-TX1** | The ring is 4 KiB by construction. A burst larger than that (many lines inside one field) stalls exactly as before, counted | Platform Output; trigger: `tx_stalls` > 0 on a capture |
| **R-TX2** | The `lead_min5_us` negatives on every Kickstart run since R0454 were this stop. They should now shrink to the real worst field; if they do not, something else stops the machine | Platform Output; trigger: `lead_min5_us` still below −20,000 on the next D8 block |
| **R-TX3** | The gaps **below** `ratio=100` are a different mechanism — production falls short of the DMA's consumption and the ring empties; at 0.95× a full ring lasts 0.8 s. That is the pacing deficit R0481 reduced and did not eliminate, not the console | performance; trigger: R-PERF1's next sitting |

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: the console no longer stops the machine to speak; commit `20d92db8` (2026-09-22). §32.3 validation: host `verify` `rc=0`, 29,544 `[PASS]` (+11), 0 `[FAIL]`; cross `rc=0`; bare-metal — the `r0484-bench` sitting of 2026-09-22 read this release PASS (`lead_min5` no longer negative; commit `e58e3990`). §32.4: **R-TX1**, **R-TX2**, **R-TX3** carried. Frozen on this evidence by R0502.
