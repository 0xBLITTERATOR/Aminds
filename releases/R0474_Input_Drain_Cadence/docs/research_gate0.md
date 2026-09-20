# R0474 — Gate 0: the overrun bit is already being read, and thrown away

**2026-09-20.** Sources in `docs/sources/` (BCM2711 ARM Peripherals, chapter 11,
extracted from the PDF whose sha256 matches the one R0440 recorded). Every
statement below is from the file it names.

---

## 1. The finding that opened the release, restated as a measurement

From Francesco's sitting of 2026-09-20 (`R0473/docs/gate4_result.md` §2):
**229 bad frames, 230 sequence gaps, `bad_sync` 10**, arriving in two bursts
and then flat for the last 95 seconds. `seq_gaps / bad_frame = 1.00` exactly —
one byte lost inside a frame, immediate resync — and the bursts track mouse
motion, not time.

---

## 2. THE INSTRUMENT IS ALREADY IN THE REGISTER THE DRIVER READS

This is the whole of Gate 0's useful work, and it makes the release smaller
than its own opening document assumed.

`uart0_getc_nb` (`src/hal/rpi4/uart0.c:128-134`) is:

```c
if ((MMIO32(UART0_FR) & UART0_FR_RXFE) != 0u) {
    return -1;
}
return (int)(MMIO32(UART0_DR) & 0xFFu);
```

It **already reads `DR`**. And `DR`'s upper bits are the per-character error
flags. The datasheet, Table 173 (`bcm2711_ch11_pl011_uart.txt`):

> **11 OE Overrun error.** This bit is set to 1 if data is received and the
> receive FIFO is already full. This is cleared to 0 once there is an empty
> space in the FIFO and a new character can be written to it.

**So the overrun flag is loaded on every single byte and discarded by the
`& 0xFFu` mask.** The release does not need to add a register read, an
interrupt, or a poll: it needs to stop throwing away a value it already holds.

The same chapter gives two further routes, neither needed: `RSRECR` (Table 174)
carries the same OE at bit 3, and `IMSC`/`UARTOEINTR` would raise an interrupt.
The in-band bits are cheaper and are already in hand.

---

## 3. What the datasheet does NOT say, recorded because the opening document assumed it

**The receive FIFO's depth is not stated for the enabled case.** Chapter 11
gives a depth only when the FIFOs are switched off — *"If the FIFOs are
disabled (have a depth of one location)"* — and never for the enabled case this
driver runs in.

The release document's opening question asked for that depth, reasoning that it
*"decides how much headroom a new cadence buys"*. **That question is withdrawn.**
It is not sourceable from the corpus, and, more to the point, it is not needed:
with OE counted, the machine reports the condition directly instead of us
inferring it from a computed margin. **A measured fact replaces an arithmetic
estimate, which is the better trade even when the estimate is right.**

*(The arithmetic that opened the release stands as the hypothesis it was —
~12.5 bytes per field drain at idle against ~37 while moving — and the counter
is what will confirm or refute it.)*

---

## 4. Where a finer drain can go — the sites that exist, read rather than assumed

`kbd_input_poll()` has exactly one call site: `ks_field` (`main.c:1618`), which
`guest.h:48` documents as *"called at every PAL field boundary"*. So the
current cadence is 50.08 Hz, and these are the seams actually available:

| candidate | what it is | first reading |
|---|---|---|
| **more than one poll inside `ks_field`** | the field hook calls the drain N times | useless by itself — the hook still runs once per field, so all N polls happen at the same instant |
| **a new periodic hook in the guest loop** | `guest.h` exposes `on_field` and a run-end hook and nothing finer | the honest option, and a new public seam (§6.3 applies) |
| **the audio drain's own cadence** | `uart0_set_wait_hook`/`am_fb_rpi4_set_wait_hook` (R0453) run the audio drain inside HAL waits | these are **wait** hooks, not periodic ones: they fire when something blocks, which is not a rate |
| **the display's per-line sink** | `on_line` runs per scanline | rejected on sight: the framebuffer sink is not the input path, and putting a UART drain there is the layering defect ADR-0034 D2 exists to prevent |

**Gate 1 chooses, and it owes an argument, not a preference.** The second row
is the only one that gives a real rate, and it costs a public seam.

---

## 5. What this must not break, and it has a precedent with a number

A finer drain costs CPU on the guest's critical path. **R0467 exists because a
per-CCK drive tick cost the audio its margin**, so this is not hypothetical.
**RTF-3 ≥ 1.15× is the gate** (Francesco's §4.5.1 decision), and Gate 4 owes
the measurement on the shipping image, not on a branch.

The current image's own numbers, from the same sitting, are the baseline to
beat: `ratio=100` held throughout, `fifo_empty_drains=0`, audio `underruns=0`,
`dma_fallbacks=0`, `throttled=0x0`.

---

## 6. What Gate 1 owes

1. The counter: its name, that it is incremented from the **bits already
   read**, and that it prints on the Kickstart status line beside
   `kbd_bad_sync` — the line Francesco actually reads at the bench.
2. The drain cadence, chosen from §4 with its argument and its §6.3 cost.
3. The RTF-3 measurement plan for Gate 4.
4. **No firmware change.** The 8 ms floor is ratified (ADR-0034 A1.2(16)) and
   exists so the Pi's recovery has samples when nothing moves; changing it
   needs an amendment, and this release has no reason to ask for one.
