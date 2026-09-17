# R0467 — The per-CCK drive tick costs the audio its margin

**OPENED 2026-09-16** under Manifest §28.3, on Francesco's decision the same
day, out of **R0463's Gate 4 board half**. Owner: the **Platform Output**
track, with **R0462** as the source of the change.

## The finding

Inside the D8 window **[prime, t = 60 s]** — the window ADR-0059 `:225`
declares *"never contains a stop"* — the audio path's own pre-declared
instrument reads, on the board:

| counter | R0454's board logs (same Kickstart path, no SD path) | 2026-09-16 |
|---|---|---|
| `dma_hold_episodes` | **0** | **14** (and 17 on a second boot) |
| `dma_late_links` | **0** | **35** (38) |
| `min_fresh_segments` | **4** | **0** |
| `max_producer_gap_us` | **145–147** | **404–420** |

R0454's figures are from its own committed target logs
(`releases/R0454_Audio_DMA_Delivery/tests/target/06-R0454a2_bootB_rpo_target.log:144`,
`08-R0454a3_boot2_rpo_target.log:191`). The 2026-09-16 figures are in
`releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`.

**Nothing was audible** — `fifo_empty_drains=0`, `underruns=0`, `dma_errors=0`,
`window_drops=0` throughout. What is gone is the **margin**: the queue's
freshest-segment floor fell from 4 to 0, meaning the chain reached the point of
having nothing queued ahead of it.

## RESOLVED, 2026-09-16 — the attribution holds, on evidence that actually discriminates

**RTF-3 was taken.** Francesco ran the standard image on the board the same day
(`docs/evidence/uart_rtf3_before.txt`, banner `r0462-rtf3-before`). It is the
criterion ADR-0061 D4.6 made the **single go/no-go** for this very cost, and it
had never been read.

**It fails: `busy+output = 104`, against `≥ 115`.**

And the figure that settles the attribution, because it is taken at **identical
guest workload** — the same frozen R0375 busy program, the same 134,784,170
colour clocks, the same standard image, the only difference being that R0462 put
a drive in the machine:

| quantity | R0454's board logs (no drive in the model) | 2026-09-16 |
|---|---|---|
| **`none` — the machine with no sinks at all** | **138 / 137 / 133** | **110** |
| `busy+output` | **125 / 130 / 130** | **104** |

**The bare machine has lost about a fifth of its speed.** The thermal control
holds (`none x4` = 110 110 110 110, flat, `throttled=0x0`, SoC 30–39 °C), so
D4's validity condition is met and the figures are the model's cost, not heat.
`paced(throttle ON) = 100` — the machine still holds Amiga speed exactly; what
it has lost is **headroom**, from ~1.38× down to ~1.10× bare.

**This is the comparison that should have been made first.** The one this
release was opened with — the D8 counters — compared a hand screen against
Workbench and was not at identical workload; it is withdrawn below and kept for
the record.

**And it explains the D8 counters too, which the tick alone did not.** At t = 5 s
the audio gap reads 143 µs, indistinguishable from R0454's 145–147: with a light
workload the reduced margin still suffices. When Workbench turns on HIRES
bitplanes, sprites and the blitter, a margin that is now 10 % instead of 38 %
runs out, and the counters collapse. **Both mechanisms are real: the tick
removes the headroom, the Workbench workload consumes what is left.**

**Consequence for this release's bar.** The D8 counters returning to 0/0/≥4 is
no longer the primary criterion — **RTF-3 ≥ 1.15× is**, exactly as D4.6 says,
and the pre-change value is now recorded so the improvement is measurable rather
than asserted. If RTF-3 clears 115 but the D8 counters do not fully recover on
the Kickstart boot, the residual is the Workbench-era workload's own cost — a
separate finding under §28.3, not an extension of this release.

---

## Withdrawn, and kept for the record — the attribution as first argued

*(The section below was written when this release was opened, then corrected
when its Gate 0 showed the comparison was not at identical workload. The
conclusion it reached is right; the evidence it used does not establish it. Both
are kept, because this project records how it got somewhere, not only where it
arrived.)*

### The evidence that does NOT establish the attribution

**This release was opened saying the degradation *is* R0462's per-CCK drive
tick. The evidence does not support that, and the error is the session's.** It
was found by this release's own Gate 0 and then verified directly against the
committed capture.

**The two captures compared are not at the same guest workload** — the rule
Francesco set for all measurement work in this project. R0454's board run sat on
the ROM's hand screen for the whole window; the 2026-09-16 run boots Workbench.
Read the running maximum along the run
(`releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`):

| t | screen | `max_drain_gap_us` |
|---|---|---|
| **5 s** — **the drive tick has been running since t = 0, diskette inserted** | loading, `bplcon0=$1302`, `dmacon=$02D0`, bitplanes nearly off | **143** |
| R0454, **no drive at all**, hand screen | `bplcon0=$2302/$0302` | **145–147** |
| 10 s | still loading | 208 |
| **15 s onward** | **Workbench takes the screen**: `bplcon0=$A302`, `dmacon=$03F0`, HIRES bitplanes, sprites, blitter, disk DMA all live | **420** |

**If the tick were the cause, the gap would be elevated from t = 0. It is not —
it is indistinguishable from R0454's figure taken without a drive at all.** The
collapse coincides exactly with Workbench taking the screen.

The "control" this document cites below — the no-diskette scale and music stages
reading 0/0/6 — **does not discriminate either**: those stages are lighter still,
so they differ from the Kickstart stage in workload as well as in drive.

**So there are two live explanations and the evidence separates neither:**

- **(i)** the always-paid tick ate the headroom that the heavier Workbench
  workload then needed;
- **(ii)** the Workbench-era workload alone exceeds the real-time budget, and the
  tick is absorbed at every workload measured so far.

**The fork is pre-declared here, before the sitting, per Francesco's
condition-trigger discipline.** The discriminating measurement is one boot of
this release's own image on the same diskette, against the 2026-09-16 capture:

- counters back to **0 / 0 / ≥ 4** → explanation (i), attribution confirmed,
  R0467 discharges;
- counters **not** restored → explanation (ii): the residual is the Workbench-era
  workload's own real-time cost, which is **a new finding under §28.3 and a
  Platform Output question about the budget under a real desktop — not an
  extension of this release**.

A second, cheaper discriminator exists and is **perishable**: the **RTF-3**
reading on the standard image, taken **before** this release changes anything.
It has never been taken (see below), and after the change the pre-change value
can never be obtained. It measures the always-paid tick cost and nothing else.

Everything below is retained as written, because it was the reasoning that
opened the release; read it against this correction.

## Why it is not R0463's

1. **The load stop precedes the prime** (ADR-0059 `:219-220`: *"Because the
   load precedes the prime, the governor and the ADR-0056 D8 counters start
   after it"*), so it is outside the window by construction.
2. **The write-back is fenced out of the window in the code itself** —
   `_Static_assert(AM_KS_WRITEBACK_FIRST_SECONDS > AM_KS_D8_RUN_END_SECONDS)`
   at `src/hal/rpi4/main.c:1085`, 65 > 60.
3. **The control is in the same captures.** The R0447 scale and R0459 music
   stages, which run with no diskette in the drive, read
   `dma_hold_episodes=0 dma_late_links=0 min_fresh_segments=6` on the very same
   boots. Only the Kickstart stage — the one with a medium in DF0 — degrades.

## What it is, and the repair is already written down

`am_bus.c:127-128` calls `am_drive_tick` **on every colour clock**, and the
comment beside it says so in advance:

> *"…about 3.5 million times a second, **even with the motor off**. That cost
> is ADR-0061 D4.6's, measured at Gate 4 against RTF-3 ≥ 1.15×, with
> event-sampled pins as the named fallback if it fails."*

`am_drive_tick` itself has no gate on medium or motor: past the
never-initialised guard it increments its own clock, samples the pins and
evaluates every edge, always (`src/machine/am_drive.c:675-760`).

**ADR-0061 D4.6 names the repair**: *"event-sampled pins as the fallback"*, and
states its cost — *"engaging the fallback is an **amendment with its own Gate
2**"*. This release executes that, rather than inventing anything.

## The honest part: the criterion that should have caught this was never read

D4.6 made **RTF-3 ≥ 1.15×** the single go/no-go for exactly this cost, to be
read at R0462's Gate 4 on the standard image. **That reading has never been
taken** — it is still among the board items owed to Francesco. The cost
surfaced anyway, through a different instrument, inside a protected window.

RTF-3 should be taken at the same sitting as this release's own measurement,
as confirmation. **It is not a precondition for opening this release**: the
board evidence above is direct and already sufficient to act on.

## What this release owes

- **Gate 0:** what the event-sampled design must observe to stay faithful —
  the motor latch at SEL0*'s falling edge, the step pulse, the index, rotation
  — given that rotation genuinely needs a clock (D4.6's own "Why").
- **ADR-0061 Amendment A1**, blind-reviewed at Gate 2, then Francesco's to
  ratify.
- **The bar:** on the board, inside [prime, t = 60 s], `dma_hold_episodes` and
  `dma_late_links` back to **0** and `min_fresh_segments` back to **≥ 4**, with
  RTF-3 ≥ 1.15× read beside them — and R0462's disk behaviour unchanged, proven
  by its own suites and by the Kickstart run still booting AmigaDOS off the
  diskette with `bad_sectors=0`.

## FROZEN — Gate 5, 2026-09-17

**The bar was written down before the sitting and it was met on both
instruments.**

- **RTF-3: `busy+output` = 126 against the pre-declared ≥ 115**, from the
  **104** that opened this release (`docs/evidence/uart_rtf3_after.txt` against
  `uart_rtf3_before.txt`). The bare machine is back to **135** from 110, where
  it read 138 / 137 / 133 before R0462 put a drive in it — the headroom the
  per-colour-clock tick had taken is recovered very nearly whole. The reading is
  valid on ADR-0052 D4's own terms: `none x4` flat at 135, `throttled=0x0`
  throughout.
- **The D8 counters, inside `[prime, t = 60 s]` on the Kickstart run: `0 / 0 /
  4`** against the fork's *restored to 0 / 0 / ≥ 4*, where the same window read
  **14 / 35 / 0** before the change (`R0466/docs/evidence/uart_board_boot2.txt`).
  `max_producer_gap_us` 368 against 420. **The fork's other branch — that the
  residual was the Workbench-era workload's own cost, a new finding under §28.3
  — does not fire.**
- **R0462's disk behaviour unchanged**, and from two independent directions:
  its suites are unweakened (`test_disk_drive` 235 checks, host `verify` **rc=0,
  29,365 `[PASS]`, 0 `[FAIL]`**), and on the board AmigaDOS booted off the
  diskette and ran its startup-sequence, while the session's own host
  reproduction of that same run reports **`bad_sectors=0`**.

**What it cost, stated plainly:** five public entry points changed under §6.3,
including `am_drive_dresb` gaining a `now` parameter after three ways round it
were examined and all three failed; three `am_drive_t` fields changed, re-measured
rather than predicted and size-neutral. In exchange the tick fell from **≈165
executed instructions per colour clock, always, to ≈4**, and a new structural
guard — `tests/check_drive_event_closure.sh` — asserts the event-set closure
that nothing running can assert, every clause shown to bite.

**Definition of Done (§32).** Functional: the bar above. Technical: `verify`
green, the closure guard passing, no undocumented behaviour — CONV-DT1 and
H-DT1/2/3 carry their own triggers. Validation: host suites and two board boots.
Documentation: `specs/drive_tick_cost.md`, `docs/research_gate0.md`, ADR-0061
Amendment A1 with its Gate 2 history moved to `docs/adr_history.md`, and every
residual owning a trigger in `PLATFORM_INPUT_MILESTONE_STATE.md`.

**The honest part, kept rather than tidied away:** this release exists because
D4.6 made RTF-3 the single go/no-go for exactly this cost **and nobody had ever
read it**. It has now been read twice, before and after, at identical guest
workload by construction — and the reading before the change was perishable, so
had that sitting been skipped the comparison would have been lost for good.

---

## Status

**FROZEN 2026-09-17.** Gate 0 complete 2026-09-16; ADR-0061 Amendment A1
ratified 2026-09-17; Gate 3 the same day; Gate 4 on two board boots; Gate 5
above.
