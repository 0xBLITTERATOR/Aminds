# R0462 Gate 4, specification §7.4 — the cost reading's configuration

**The reading itself is not here, and cannot be**: RTF-3 is measured on the
Raspberry Pi 4, and **the board sitting is Francesco's alone**. What Gate 4
owes, and what this file records, is the configuration the reading will be
taken in — built, compiled, linked and verified on the host, with nothing
simulated.

## What ADR-0061 D4.6 asks for

> the reading is taken in the **standard (non-Kickstart) image's R-PO
> +pacing stage**, with a zero-filled static `am_disk_medium_t` inserted
> before the stage and the drive tick live — no SD card and no R0463.
> **R0462 Gate 3 adds that static medium and the one insert call** in
> `src/hal/rpi4/main.c`.

The criterion is unchanged and is not re-decided here: **busy+output ≥
1.15×**, the mean, the only go/no-go; the per-field lead is reported beside
it and gates nothing (Francesco's decision of 2026-09-16).

## What was added

`src/hal/rpi4/main.c`, inside the block that already carries the R-PO
stage's own sinks (`#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)`):

- `static am_disk_medium_t g_rpo_medium;` — 901,124 bytes, zero-filled by
  `.bss`, owned by this caller exactly as ADR-0061 D1.2 requires. `.bss` is
  `NOLOAD`, so it costs the image file nothing and is zeroed by `boot.S`;
- `static int g_rpo_disk_pending;` and `rpo_disk_drain_cb` — **the one
  insert call**, plus the arming flag that decides which run it belongs to;
- `g_rpo_disk_pending = 1;` before each of the +pacing stage's three runs,
  which now drain through `rpo_disk_drain_cb` instead of `audio_drain_cb`.

## The finding: "before the stage" cannot work, and why

D4.6 says the insert happens *before the stage*. **It cannot, and this was
verified in the code rather than assumed:**

1. `am_machine_disk_insert` refuses a machine that is not composed —
   `AM_ERROR_NOT_INITIALIZED` (`src/machine/am_machine.c:669-671`). Between
   stages `g_machine` is **not** composed: every measurement helper shuts
   the machine down at its end, on purpose, so that the next one's
   `am_machine_init` can succeed (`src/hal/rpi4/guest.c:420` and its
   comment, which records the boot where it was missing and the stage read
   zero).
2. Even if it were accepted, each measured run **composes the machine
   itself** (`guest_measure_busy`, `guest.c:361`; `guest_measure_pacing`,
   `guest.c:476`), and `am_machine_init` calls `am_drive_init`, whose
   power-up posture is **no diskette** (`am_machine.c:118-128`;
   specification §3.3). The medium would be ejected before the first step
   of the very run being measured.

So an insert written literally where D4.6 says would either fail or be
undone, and the reading would silently be taken **without** a diskette —
the one thing D4.6 was written to prevent.

**What was done instead**, and why it is the smallest correct change: the
insert is made from inside the run, at its **first drain callback** — the
only main.c-owned hook that runs between two machine steps with the machine
composed, which is exactly the legality contract insert carries (ADR-0061
D6: legal between steps). It is still **one insert call**, in **main.c**, on
a caller-owned static medium, with no SD card and no R0463, and the diskette
is in DF0 for the whole of each measured run. The cost added to the timed
loop is one load and one predictable branch per 32 steps, beside the PWM
register reads the drain already performs.

**Disposition:** D4.6's phrase *"inserted before the stage"* is an erratum
for ADR-0061's Gate 5 — an annotation, not a change of criterion or of
measurement configuration. The specification (§7.4) carries the corrected
site. Registered.

## What the change does to the image

| | baseline (main at `28dcccb7`) | with §7.4's change |
|---|---|---|
| `kernel8.img` sha256 | `68ed08f952e8d5f5…7b979a62` | `0a442e9baca88221…e16cd10e` |
| `kernel8.img` size | 614,764 bytes | **615,100 bytes (+336)** |
| Pi 4 `verify` | — | **40 PASS, 0 FAIL, rc=0** |

**The +336 bytes are code, not the medium.** The medium is `.bss`, which
`link.ld` marks `NOLOAD` precisely so it never enters the flat image; what
grew is `rpo_disk_drain_cb`, the three arming stores and the call-site
changes. The 901,124 bytes the medium adds are runtime `.bss` only, inside
the three 1 GiB Normal blocks `mmu.c` maps over `0x0-0xBFFFFFFF`, nowhere
near a bound.

The baseline figures were reproduced in this session from a clean
configure of the same tree before the change (`68ed08f9…`, 614,764 bytes),
so the delta is this change's and nothing else's.

## What is owed to the board sitting

- **RTF-3:** busy+output ≥ 1.15× read from the `[R-PO+pacing] busy+output=`
  line of the standard image. Below it, D4.6's event-sampled fallback is
  engaged by amendment, with its own Gate 2.
- **Reported, not gated:** the Kickstart stage's smallest paced field lead,
  in the same sitting, not the same run.

Neither was attempted, simulated or approached here.
