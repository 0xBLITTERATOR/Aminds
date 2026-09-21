# R0480 — Gate 0: the card is written when the guest writes, not on a timer

**2026-09-21**, on Francesco's instruction: *"vorrei qualcosa di più trasparente
all'utente, deve essere come una vera Amiga"*, rejecting the flush-hotkey and
dirty-indicator I had proposed the same day.

## 1. What is wrong today, measured from the code

| when | what reaches the card |
|---|---|
| **t < 65 s** | **nothing, ever.** `AM_KS_WRITEBACK_FIRST_SECONDS = 65`, and a `_Static_assert` forces it above the D8 run end |
| **t ≥ 65 s** | only at the **second consecutive quiet 5-second status** — `due()` needs `prev.quiet && cur.quiet`, `prev.generation == cur.generation`, and `generation != mark` |
| **during a long write burst** | **nothing**, for the whole burst: the generation keeps moving, so the equality test never passes |

**There is no shutdown, no sync and no indicator.** Powering off loses whatever
has not reached the card, and nothing tells the user what that is.

**This is less safe than the real machine.** On an A500 the head commits the
data to the diskette within a rotation; the medium *is* the persistent thing.
Here the medium is RAM and the card is the only persistence — we introduced a
write cache and never gave it a flush.

**And the 65-second hole exists to protect a MEASUREMENT** (ADR-0056 D8's audio
window). Manifest §7.3 ranks Historical Fidelity and Architectural Correctness
above Reproducibility; losing a user's data to keep a benchmark clean inverts
that.

## 2. Why a hotkey was the wrong answer

Rejected by Francesco, and he was right: **a sync key is an emulator concept.**
A 1987 Amiga owner pressed nothing to save. A hotkey does not fix the defect, it
moves it onto the user and asks them to remember a ritual the real machine never
had; a "safe to power off" light asks them to manage an implementation detail
(that our medium is a cache) the real machine does not have.

## 3. The faithful design: write-through at track granularity

> When the guest finishes writing a track, that track reaches the card. No
> threshold, no window, no gesture, no indicator. **Power off whenever you
> like**, exactly as on a real Amiga.

**The commit point already exists and is exactly right.** `end_run()`
(`am_drive.c:454`) calls `decode_run()`, which is the moment the MFM write span
is decoded into the medium's bytes. ADR-0061 D5.2 lists what ends a run — a
boundary presenting nothing while the controller still reports writing, "not
writing" at a boundary, SEL0* going high, the motor stopping, eject, the three
resets, and any re-synthesis. **That is precisely when a real drive has finished
committing**, and its breadth is deliberate.

**`generation` is the signal, and the HAL already sees it.** `decode_sector`
increments it **only when a byte really changes** (D1.1/D5.3), so a guest
rewriting identical content raises nothing.

## 4. IT IS FEASIBLE ONLY BECAUSE R0466 EXISTS — the numbers decide it

| | before R0466 | after R0466 (frozen 2026-09-17) |
|---|---|---|
| whole-image write-back, on the board | **5.78 s** | **0.53 s** (`stop=531659us`), `runs=15` not 1,761 |
| cost per sector | **3,285 µs** | **~300 µs** |
| one track = 11 contiguous sectors | **36 ms** | **a few ms** |
| audio queue available (`TARGET_FILL` 2304 pairs at ~55,722 pairs/s) | **41 ms** | **41 ms** |
| verdict | **would drain the queue on every track** and pin the resample step at −2 % | **fits well inside it** |

**Proposed a week earlier this would have been an audible disaster.** R0466 was
opened to meet a 5-second bound, not for this — it is what makes write-through
possible, and the release must say so rather than take the margin for granted.

## 5. The mechanism, and it needs NO change to `src/machine/`

The first sketch added a commit record to `am_drive_t`. **Rejected**: it is a
§6.3 surface change to the machine model for something the HAL can determine by
itself.

**A shadow copy instead.** The HAL keeps `g_disk_shadow[901120]` beside the
medium. At each field boundary, if `g_disk_medium.generation` has moved:

1. compare shadow against medium in **512-byte sector units** — 880 KB of
   `memcmp` at roughly 1 GB/s is about **1 ms**, and it runs only when a track
   actually committed (at most once per disk revolution, ~200 ms);
2. write the changed sectors through `f_lseek` + a short `f_write`. **R0466's
   coalescing sits BELOW FatFs, at the `disk_write` seam**, so contiguous
   sectors merge into runs with no new coalescing code;
3. update the shadow for those sectors.

**Cost:** 880 KB of `.bss` — the image is 3.3 MB today on a board with at least
1 GB — and ~1 ms per commit.

**Gains beyond the obvious:** it is exact at sector granularity, it needs no
model change, and it cannot drift if the model's commit points ever change,
because it compares bytes rather than trusting a notification.

## 6. What Francesco must ratify (§6.3)

**ADR-0059's write-back model changes** from *"the whole image, periodically,
from t = 65 s, when the guest is quiet"* to *"the changed sectors, within one
field of the guest committing them"*.

Retired by it: `AM_KS_WRITEBACK_FIRST_SECONDS`, the two-quiet-sample rule,
CONV-SD5's timer, and the flush-hotkey proposal of the same morning.

**One honest consequence:** disk writes become a few milliseconds slower per
track. That is **more** faithful, not less — a real drive is busy for a whole
rotation, and the guest already budgets for it.
