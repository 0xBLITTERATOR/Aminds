# R0474 — the bench: does the counter stay at zero, and what did it cost?

**2026-09-20, revised after the first sitting.** Two questions, both answerable
in the **same sitting** that runs the mouse and joystick plans.

**What the first sitting settled:** **E10 passed** with a 2.9× margin — the
finer drain costs no measurable speed — and the counter proved the diagnosis
exactly (`uart_rx_overruns` equalled `kbd_bad_frame` at every one of 68
samples). **E11 did not pass**, and the way it failed found a second cause: the
5 s status line blocks the polled UART for 26.5 ms, during which 16.5 bytes
arrive against a 16-deep FIFO — **one overrun per line, measured.** Every core
wait now drains the input, not only the audio.

**What it did NOT settle, and why case B is called out below:** the capture
shows **no motion-correlated losses at all**, only the per-line ticks — so the
burst pattern is absent, but **motion was not evidenced in the capture**. B is
the case that matters now.

---

## 0. The image

**Same build as the other two plans**, and the name changed for a reason:

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0474-packets
cmake --build build-rpi4-kickstart -j4
```

**The banner must read `r0474-packets`.** If it reads `r0471-pointing` you are
running the image R0471 was *accepted* on — a different image, which has no
overrun counter and drains once per field. Two images answering to one name is
what the naming rule exists to prevent, so this one gets its own.

Bench, grounds and preconditions: **exactly as R0473's plan §1–§2**. Nothing
electrical changed.

---

## 1. E11 — the counter, and the case it was built for

The status line now carries one new field, beside the keyboard's:

```
kbd_bad_sync=… kbd_bad_frame=… kbd_seq_gaps=… uart_rx_overruns=…
```

| # | do this | expected |
|---|---|---|
| **A** | boot, leave the mouse still for a minute | `uart_rx_overruns=0`, `kbd_bad_frame` not growing |
| **B** | **move the mouse hard and continuously for ~30 s** — the case that lost 229 bytes, and the one neither sitting has yet exercised | **`kbd_packets` CLIMBING**, with `uart_rx_overruns=0` and `kbd_bad_frame` flat |
| **B2** | **let two or three 5 s status lines go by while doing nothing** — this is what the first sitting actually measured, and it ticked +1 per line | `uart_rx_overruns` **flat**: the second fix drains the UART inside the transmit spin |
| **C** | click and drag while moving fast | nothing sticks; no lost clicks |

**READ `kbd_packets` FIRST.** It is new, and it exists because the first two
sittings could not answer case B: every other counter is an ERROR counter, so
*"all zero"* read identically whether the link carried 19,000 perfect packets
or nothing was ever connected — the R0470 trap, rebuilt inside this release's
own criterion. **If `kbd_packets` is 0, the run says nothing about B** and the
wire or the firmware is where to look, not the drain.

**Then read both of the others, not one.** They answer different questions and the pair is
the whole point of this release:

- **`uart_rx_overruns=0` and `kbd_bad_frame` flat** → fixed: the drain now
  keeps up.
- **`uart_rx_overruns` > 0** → the FIFO still overflows; the cadence needs the
  divisor the specification reserves, and **the number tells us how much**.
- **`uart_rx_overruns=0` but `kbd_bad_frame` still climbing** → the loss was
  **never an overrun** and my diagnosis was wrong. That is a real possible
  outcome and it is written here deliberately: the counter exists to be able
  to say so.

*(One honest limit: OE means "a byte arrived while the FIFO was full", so the
counter counts overrun **events**, not bytes lost. A reading of 3 does not mean
three bytes. It is a floor — R-DR2.)*

---

## 2. E10 — what it cost, which could refuse the release

The drain now runs **~566× more often**. R0467 exists because a per-CCK drive
tick cost the audio its margin, so this is not a formality.

**From the same capture, no extra boot:**

| read | where | criterion |
|---|---|---|
| **RTF-3** | the R0375 line: *"this machine runs at N× real Amiga speed"* | **≥ 1.15×** |
| `ratio=100` | every `[R0449 KS]` status line | held throughout |
| `fifo_empty_drains`, audio `underruns`, `dma_fallbacks` | the same lines and the R0454 D8 block | all **0** |
| `throttled` | the status line | `0x00000000` |

**The baseline to beat is the last sitting's own:** 3.19× at R0375,
`ratio=100`, `fifo_empty_drains=0`, `underruns=0`, `dma_fallbacks=0`,
`throttled=0x0`.

**If RTF-3 falls below 1.15×**, the release does not ship as it stands: the
drain gets a divisor — poll every Nth call instead of every call — **chosen
from your measured number, not guessed.** Send the capture and it is one
constant.

---

## 3. Outcome record

| case | outcome | notes |
|---|---|---|
| A (still) | | `uart_rx_overruns=` |
| B (hard movement) | | `uart_rx_overruns=` , `kbd_bad_frame=` |
| C (drag) | | |
| E10 RTF-3 | | `N×` from the R0375 line |

**No row here has an expected value that is also the signature of a working
system** — and case B's third outcome, *counter zero but frames still bad*, is
listed precisely because it would mean I was wrong.
