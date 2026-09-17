# R0469 — Two disclosure counters no capture can ever show

**OPENED 2026-09-17** under Manifest §28.3, by the session's own decision,
immediately after R0468's freeze. Owner: the **Platform Input** track.

It is opened as a release of its own rather than folded into R0468, which was
open at the moment this was decided: R0468 repaired an acceptance instrument's
blindness to its own tools, this prints two machine counters on a status line.
Different objective, different file, different failure mode — §28.3 forbids the
bundling, and the boundary was recorded in R0468's own row before this was
opened, not after.

## The finding

`dsk_overflows` and `dsk_underruns` are the disk FIFO's two disclosure
counters — C-F1 and C-F2, carried since R0464. The model maintains them
faithfully:

- incremented at `src/machine/am_chipset.c:3258` (a word arriving on a full
  FIFO) and `:5874` (the write serializer finding it empty);
- reset with the rest of the chipset at `:741-742`.

**And nothing prints them.** In `src/hal/rpi4/main.c` the two names appear only
inside `offsetof` static assertions (`:219-220`) and in comments — verified by
searching `src/` and the host test harnesses, not inferred. There is no print
site anywhere on the HAL side.

## Why that matters, and why it is a release rather than a nice-to-have

Their register row declares the trigger *"either counter above 0 on a run
without a DMACON suspend covering a disk slot, at 76 CCK per word or slower"*.
**No board run can satisfy or refute that**, because a board run's evidence is a
UART capture and the counters never reach one. The only instrument that can read
them is the host matrix that inspects the struct directly.

So the disclosure exists, is maintained, is registered with an owner and a
trigger — and is **unobservable on the platform it is about**. A residual whose
trigger cannot fire where it matters will never be discharged by anyone, which
is the state it has been in since R0464.

The 2026-09-17 sitting sharpened the point rather than softening it. Three boots
of D8 evidence closed R0467's fork and R0454's second clause **on counters that
are printed**; these two, which say whether the disk FIFO ever overran or
underran, could not contribute a word to any of it.

## What this release owes

- **Gate 0** is expected to be short, and has one real question to answer: the
  counters are `uint16_t` and saturate at `0xFFFF` (`am_chipset.c:3251`,
  `:5867`), so the line must say whether a printed figure is a count or a
  ceiling, and the wording must make a saturated counter unmistakable.
- A second question Gate 0 must not skip: **which line**. The disk status line
  already exists and has a spelling check over it
  (`tools/check_r0463_line_spelling.sh`), whose clauses are shown to bite by
  `check_r0463_clauses_bite.sh` — so adding a field is not free, and the
  spelling check's own expectations move with it.
- **The bar, stated before the work:** on a board capture both counters are
  printed and legible, a saturated value is distinguishable from a real one, the
  spelling check's clauses still bite after the change, and host `verify` stays
  green. **No new board sitting is required for this release** — the next
  capture taken for any reason carries the evidence, which is the whole point of
  putting them on a line that is already printed.
- **No ADR is expected.** The counters, their meaning and their triggers are
  already ratified; this release changes only whether a human can read them. If
  Gate 0 finds otherwise it goes to Francesco before any code is written.

## Status

**OPEN. Gate 0 not started.**
