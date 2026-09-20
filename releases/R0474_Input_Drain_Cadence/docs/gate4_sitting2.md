# R0474 — Gate 4, second sitting: the status-line loss is gone, and my own criterion was ambiguous

**2026-09-20.** Image `r0474-waitdrain` (banner confirmed), run by Francesco.

---

## 1. B2 PASSES, and decisively

| | first sitting (`r0474-drain`) | this sitting (`r0474-waitdrain`) |
|---|---|---|
| `uart_rx_overruns` across the run | **+1 per status line**, 24 lines, +24 | **flat at 2** from t=5 s to t=155 s |
| status lines observed | 68 | **31, with zero increments** |
| `kbd_bad_frame` | 1 → 28 | **0 for the entire run** |
| `kbd_seq_gaps` | 1 → 28 | **0 for the entire run** |

**Every core wait now drains the input, and the per-line loss is gone.** The
two residual overruns both occurred **before t=5 s**, i.e. during the boot
stages, and never recurred.

The machine is otherwise unchanged and healthy: RTF-3 **3.33×**, `ratio=100`,
`fifo_empty_drains=0`, audio `underruns=0`, `dma_fallbacks=0`, `throttled=0x0`.

---

## 2. B IS STILL NOT DEMONSTRATED — AND THE REASON IS A DEFECT IN MY OWN CRITERION

Case B asks for 30 s of hard mouse movement and expects `uart_rx_overruns=0`.
This capture shows zero. **That proves nothing about B**, and the reason is
worth stating exactly:

> **Every counter the bridge keeps is an ERROR counter** — `bad_sync`,
> `bad_frame`, `bad_version`, `seq_gaps` — and `uart_rx_overruns` is another.
> **Nothing counts traffic that arrived correctly.**

So *"all counters zero"* reads **identically** whether the link carried 19,000
perfect packets or whether nothing was ever connected.

**That is the R0470 trap, rebuilt by me, in this release's own acceptance
criterion.** R0470's plan had one outcome row whose expected value was also the
signature of a working system, and three board sittings were spent on it. E11
said *"the counter stays at zero"* — and a dead wire says the same thing.

### The repair: one counter that is not an error

`am_input_bridge_t` gains **`packets`**, incremented where a frame passes
validation, and the status line prints **`kbd_packets=`**.

Now the two readings separate:

| reading | meaning |
|---|---|
| `kbd_packets` large, `uart_rx_overruns=0`, `kbd_bad_frame=0` | **the link works under load** — B passes |
| `kbd_packets=0` | **nothing arrived**; the run says nothing about B, and the wire or the firmware is the place to look |
| `kbd_packets` large, `uart_rx_overruns` > 0 | still overflowing, and the number says by how much |

**It is host-tested, not merely guarded** — the bridge compiles on the host, so
`test_input_bridge` asserts that fifty valid frames give `packets == 50`, that a
fresh bridge has accepted nothing, and that a corrupt frame is counted as a bad
frame and **not** as an accepted one.

---

## 3. After the repair

Host `verify` **rc=0, 29 492 `[PASS]`, 0 `[FAIL]`** — predicted before the run
(29 487 + 1 guard clause + 4 host assertions) and matched. Cross build
**rc=0**, `kernel8.img` 884 596 bytes; cross `verify` **rc=0, 40 `[PASS]`**;
RP2040 image **rc=0**. The guard now carries seven clauses.

**Next sitting: image `r0474-packets`, and case B with the mouse actually
moved.** The question it asks is, for the first time, one the capture can
answer.
