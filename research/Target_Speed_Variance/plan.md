# Target speed variance — is the day's R0375 slowdown the image's layout, the model, or the board? (Research, Roadmap §6)

**Opened 2026-09-11**, by the register row "An unattributed ~3 % slowdown
of the final image". Its trigger fired in substance when the R0459 image
read R0375 at 3.21×. This is Research: no Gates, and the conclusion may be
discarded. Owner: Platform Output.

## What was measured on 2026-09-11 (R0375, the same frozen guest in every image)

| image | sha256 | R0375 | board °C around it |
|---|---|---|---|
| `kernel8-r0456-ks.img` | `4f1b77b7…` | 3.42× | 31 |
| `kernel8-r0456-rpo.img` | `84957e5a…` | 3.43× | 34 |
| `kernel8-r0454a1-ks.img` | `655a7d0e…` | 3.43× | 37 |
| `kernel8-r0454a1-rpo.img` | `6996d5c4…` | 3.44× | 39 |
| `kernel8-r0454a2-ks.img` | `23b4a301…` | 3.40× | 32 |
| `kernel8-r0454a2-rpo.img` | `226da9e5…` | 3.40× | 33 |
| `kernel8-r0459-ks.img` | `3598faa0…` | **3.21×** | 43 |

- **No model change reaches R0375's guest.** R0458's HALTED test sits
  behind the Copper DMA gate, and R0459 and R0454 are HAL code.
- **In the three Kickstart images, the hot model functions are the same
  size.** `am_machine_step` 1,516 B, `am_chipset_tick` 7,388 B,
  `am_bus_cpu_cycle` 1,180 B, `am_memory_read16` 564 B: the inlining
  decisions did not change. **Only their addresses moved.**
- **No static pattern explains the spread.** The functions' 64-byte
  alignment differs in every image.
- **Three candidates:**
  1. **Layout:** I-cache and branch-predictor aliasing on the A72;
  2. **The board's state:** temperature or clock policy below the throttle
     flag. 43 °C is the day's highest, and `throttled` is 0x0;
  3. **Something in the model.**

## The sitting (Francesco; about 5 minutes; each boot only to the R0375 line)

Every boot: power on, wait for `*** R0375 PASS ***` (about 15 s), and copy
the line `host wall clock … -> this machine runs at N.NNx`. Power off
between boots. The order interleaves the controls, so a drift in the
board's state shows.

| # | image | what it tells |
|---|---|---|
| 1 | `kernel8-r0456-rpo.img` | **control**: read 3.43× this morning. If it now reads ~3.21×, the board changed, not the image |
| 2 | `kernel8-lay-v0.img` | today's `main` as is (= `kernel8-r0459-rpo.img`, `1f1c231b…`) |
| 3 | `kernel8-lay-v1-shift1k.img` | `main`, all code moved by 1 KiB (a padding after `.text.boot`, scratch link script) |
| 4 | `kernel8-lay-v2-shift2k.img` | the same, moved by 2 KiB |
| 5 | `kernel8-lay-v3-align64.img` | `main` with `-falign-functions=64` |
| 6 | `kernel8-r0459-ks.img` | **control**: read 3.21× |
| 7 | `kernel8-r0456-rpo.img` | the control again, at the end |

## How it will be read (pre-declared)

- **Controls 1 and 7 within ±0.02× of 3.43×, and 6 within ±0.02× of
  3.21×: the images differ, and the board does not.**
  - If V0–V2 also spread by more than 0.05× on identical source, **layout
    is the cause.** The next step is to make the layout a decision: an
    alignment policy chosen by measurement, as its own release.
  - If they do not spread, the cause is in what differs between the
    images, beyond layout, and the next step is PMU attribution.
- **Controls moved together (1 and 7 near 3.21×): the board's state is
  the cause.** Then every earlier comparison across sessions needs a
  thermal and clock record beside it.
- **Any other pattern** is reported as it is.

## The images

The images are built from `main` `eb28cae8` in a scratch worktree. They
are local and never pushed.

| file | size | sha256 (16) |
|---|---|---|
| `kernel8-lay-v0.img` | 538,364 | `1f1c231ba953a788` |
| `kernel8-lay-v1-shift1k.img` | 539,388 | `31656de82966795d` |
| `kernel8-lay-v2-shift2k.img` | 540,412 | `de0a28bcbc701deb` |
| `kernel8-lay-v3-align64.img` | 567,372 | `d3f81f0968cbfcae` |

The link-script and flag changes are scratch only. Nothing in the tree
changes.
