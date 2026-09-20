# R0474 — Gate 4, third sitting: 21,839 packets, not one lost

**2026-09-20.** Image `r0474-packets` (banner confirmed), run by Francesco.

**Outcome: E10 and E11 both PASS. The release is accepted.**

---

## 1. E11 — and the capture tells the whole sitting by itself

`kbd_packets` was added because the previous two captures could not tell a
perfect link from a dead one. It did more than that: **the packet rate names
what the operator was doing**, without him having to write it down.

| window | packets/s | what it is |
|---|---|---|
| t=5–75 s | **0** | nothing connected |
| t=80 s | first packet | the mouse is plugged in |
| **t=85–115 s** | **359–373** | **~3× the floor** — `PTR_BTN` + `PTR_DX` + `PTR_DY` per report — **the mouse moving, for 30 s.** This is case B |
| t=120–135 s | **126** | **the 8 ms floor exactly** (125/s) — the mouse still. This is case B2 |
| t=140–155 s | 327–377 | moving again |

**Across all of it — 21,839 accepted packets:**

```
kbd_bad_sync=0   kbd_bad_frame=0   kbd_seq_gaps=0   uart_rx_overruns=0
```

**Not one byte lost, in the exact condition that lost 229 of them three
sittings ago.**

| | first sitting (`r0474-drain`) | this sitting (`r0474-packets`) |
|---|---|---|
| losses during motion | **229 bytes**, in bursts | **0** |
| losses per status line | +1 per line, 24 lines | **0**, across 31 lines |
| packets accepted | not measurable | **21,839** |

### Why the rate reading is sound and not a coincidence

The firmware's unconditional floor is one packet every 8 ms = **125/s**, and a
moving mouse adds `PTR_DX` and `PTR_DY` to the `PTR_BTN` of each report — three
packets per report at the same report rate, i.e. **~375/s**. The two plateaus
measured are **126** and **359–373**. They are the two rates the firmware can
produce, and nothing else in the system emits on this link while the keyboard
is absent (`kbd_present=false` throughout, no keyboard was attached).

---

## 2. E10 — the cost, across both performance populations

**RTF-3 = 3.19×**, against a criterion of ≥ 1.15×. `ratio=100`,
`fifo_empty_drains=0`, audio `underruns=0`, `dma_errors=0`, `dma_stalls=0`,
`dma_fallbacks=0`, `throttled=0x00000000`.

**And the three sittings together settle something the first one could only
guess at.** They split cleanly into R0460's two known populations:

| sitting | RTF-3 | `br_mis_pct` | boot temp |
|---|---|---|---|
| first (`r0474-drain`) | 3.33× | 0.26 % | 32 °C |
| second (`r0474-waitdrain`) | 3.33× | 0.27 % | 33 °C |
| **third (`r0474-packets`)** | **3.19×** | **0.71 %** | 41 °C |

The 3.19× here matches the **pre-R0474** sitting exactly, which also ran at
0.71 %. So the spread is the image-layout variance R0460 recorded, and
**R0474's drain is invisible in both populations** — which is the claim E10
asked for, now supported across three runs rather than one.

---

## 3. What this sitting closes

- **E11 PASSES** — 21,839 packets, zero errors, under sustained motion.
- **E10 PASSES** — 2.8× margin, and the cost is invisible across both
  performance populations.
- **The diagnosis chain is complete and was right at every step:** the loss was
  overrun (proved 1:1:1 by the counter), it had two causes — a drain cadence
  below the traffic, and a 26.5 ms status-line transmit spin that drained
  nothing — and removing both leaves zero.

**Nothing is outstanding. The release freezes.**
