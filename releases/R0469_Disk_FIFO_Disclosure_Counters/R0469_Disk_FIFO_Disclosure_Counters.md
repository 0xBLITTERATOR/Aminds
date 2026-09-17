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
- A second question Gate 0 must not skip: **which line**.

  *(Corrected at Gate 0, 2026-09-17. This bullet first said the status line
  "has a spelling check over it … so adding a field is not free, and the
  spelling check's own expectations move with it". **That is false.**
  `tools/check_r0463_line_spelling.sh` pins the `[R0463] storage:` lines and
  the driver's code names; it does not mention this status line, `guest.c`,
  `ratio=` or `max_step_cck=` at all. The constraint was invented, not read —
  §6.4 — and it is corrected here rather than left to drift against the Gate 0
  record beside it. The real constraint is smaller and is recorded there:
  `guest.c` is named by `tools/check_rpi4_driver_syntax.sh`, which must stay
  green.)*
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

**OPEN. Gate 0 COMPLETE 2026-09-17** (`docs/research_gate0.md`). **Gate 1 CLOSED
the same day** (`specs/disk_fifo_disclosure_counters.md`). **Next: Gate 3.**

The specification fixes the placement — after `max_step_cck` and **before** the
`on_status` callback, so the two chipset figures sit with the other chipset
figures rather than among the HAL-side ones — and keeps ADR-0059 D3's *"the
status line is not split"* intact.

**It spells the ceiling, which is the whole point of the release.** A value
below 65535 prints as a plain number; **65535 prints as `65535+`**, on the
precedent of `main.c:790-795`, where the house already renders a distinguished
value specially (`min_fresh_segments=none`) rather than printing it bare. The
difference is that here the value is real and merely pinned, so a word would
lose it. **An implementation that prints `65535` bare fails the specification
even though the number is right** — that is criterion **B3**, and it is the one
a careless change gets wrong.

**Three items carry owners and triggers**, including **R-DC1**, which keeps this
release honest about what it does not do: it makes the counters *legible*, not
*exercised*. Their trigger needs a DMACON suspend covering a disk slot at 76
CCK/word or slower, which no ordinary boot produces — so a capture reading `0/0`
proves only that the path was not stressed. What changes is that, at last, a
capture can say something about them at all.

**Which line: `guest.c`**, beside the chipset fields that line already reads —
`m->chipset.dmacon`, `bplcon0` and `den_color[0]` are printed there today, so
`dsk_overflows` needs no accessor and no new coupling. `main.c`'s `ks_on_status`
callback would also have worked, and was rejected on evidence rather than taste:
**`main.c` reads no `m->chipset` field at all today**, so that site would have
started a practice rather than followed one.

**Ceiling or count: the maximum attainable is exactly 65535.** Both increments
run only while the value is below `0xFFFF` (`am_chipset.c:3251`, `:5867`), so a
printed 65535 means *"65535 or more"* and a reader cannot tell it from an exact
count. **65535 is a distinguished value and must not print as a bare `65535`** —
that turns the bar's *"a saturated value is distinguishable"* from aspiration
into something measurable.

**Nothing else is disturbed:** R0462's D4.6 residual does **not** fire, its
trigger naming `guest.c`'s *compose/shutdown pattern* and not the file.

*(A second invented constraint, withdrawn at Gate 3, 2026-09-17. This paragraph
said the one real constraint was `tools/check_rpi4_driver_syntax.sh`, "which
names `guest.c` and must stay green". **It does not compile `guest.c`** — its
only mention is a comment at `:51`. I had grepped the filename, found a hit and
reported the match as a fact, which is exactly how the spelling-check constraint
above went wrong two hours earlier. **The real constraint is larger and was
missed by inventing a small one:** `guest.c` is compiled in the **cross target
only** (`src/hal/rpi4/CMakeLists.txt:344`), so no host run prints this status
line at all — which invalidates acceptance criteria B1–B3 as Gate 1 wrote them.
See the Gate 3 note below.)*

**And one claim of mine was withdrawn here**: this document said a spelling
check pinned the status line, so adding a field "is not free". It does not —
`check_r0463_line_spelling.sh` pins the `[R0463] storage:` lines and the
driver's code names, and mentions neither this line nor `guest.c`. The
constraint was invented rather than read (§6.4), and is corrected above.

**No ADR, no escalation, no board sitting of its own** — the fields land on a
line already printed in every Kickstart capture, so the next capture taken for
any reason carries the evidence.

## Gate 3 — HALTED on a defect in my own Gate 1, 2026-09-17

**The code is written and it is right.** `src/hal/rpi4/guest.c` now prints
`dsk_overflows=` and `dsk_underruns=` after `max_step_cck` and before the
`on_status` callback, reading `m->chipset` by the idiom that line already uses,
inside the same physical line (ADR-0059 D3), rendering the ceiling as `65535+`.

**What Gate 3 cannot do is accept it**, because Gate 1's acceptance criteria
name an instrument that does not exist. B1 and B2 say *"a host Kickstart run's
status line, read"*; B3 says *"a host case that forces the counter to `0xFFFF`
and reads the rendered field"*. But **`guest.c` is compiled in the cross target
only** (`src/hal/rpi4/CMakeLists.txt:344`) and in no host target, so **no host
run prints this line**. None of B1, B2 or B3 is executable as written. The
suites that do cover the counters — `tests/machine/test_disk_fifo.c` and
`test_disk_drive.c` — exercise the **model**, where the counters are maintained;
they cannot see the **rendering**, which is the only thing this release adds.

**So Gate 3 stops rather than widening quietly**, which is what the
specification's own last paragraph told it to do. It does not invent a host
harness for a cross-only file, and it does not quietly restate the criteria it
cannot meet.

**What Gate 1 must be revised to say**, on instruments that exist:

1. the `65535+` rule is exercised **where it can be reached** — either by
   lifting the rule to a host-compilable helper and testing it there, or by the
   cross build's own `verify`, with the choice argued rather than assumed;
2. the counters' behaviour stays `test_disk_fifo.c`'s and must be shown
   unchanged by this release;
3. the fields' appearance is read from **the next board capture taken for any
   reason** — which was always this release's own argument for putting them on a
   line that is already printed.

**This is the third unchecked claim in this release**, after the spelling-check
constraint and the syntax-check one. The first two were mine in prose; this one
was mine in a specification, and it cost a Gate. The pattern is identical each
time: **a claim about a file, written from the file's name rather than from the
file.** It is recorded here rather than repaired silently, because the pattern is
worth more to the record than a tidy outcome would have been.

**Next: Gate 1 revised, then Gate 3 resumed.**

## Gate 3 — RESUMED AND DONE, 2026-09-17

**The halt above stands as written.** It is not edited into a success; what
follows is what happened after it.

**Gate 1 was revised on instruments that exist**, and the two alternatives were
rejected with their reasons rather than passed over. *Lifting the renderer into a
new host-compiled unit* — rejected under §6.5: a new build target and translation
unit for a two-line rendering rule, which is the widening the halt refused. *The
cross `verify`* — rejected on evidence: it runs `check_rpi4_boot_image.sh`, which
is static, disassembling and grepping an ELF and never executing the line.

**What replaced them is what this repository already does for a property no host
test can reach:** a source-level structural guard,
`tests/check_disk_disclosure_spelling.sh`, written in the shape of
`check_display_window_spelling.sh` — comment-blind, so prose can neither satisfy
a clause nor break one, with five checks: each field printed exactly once, each
rendered through `put_dec_width`, **each followed by its own `== 0xFFFFu` ceiling
branch**, both between `max_step_cck` and the `on_status` call, and no other file
printing either name.

**It passes on the tree, and — the part that matters — it bites.** Three
mutations, three failures: the `+` marker removed, a field renamed, and **an
entire ceiling branch deleted**, which is criterion B3's own failure mode. That
third one did not apply on the first attempt (a shell quoting error truncated the
mutation, and the run reported the mutation had changed nothing); it was **not**
recorded as shown-to-bite until it actually bit. A guard proven by the two easy
mutations while the one that matters never ran would have been R-TG1 again, three
hours after R0468 froze on exactly that.

**Host `verify`: rc=0, 29,376 `[PASS]`, 0 `[FAIL]`** — eleven more than the
29,365 before, which is precisely the number of `[PASS]` lines the new guard
emits. The arithmetic confirms it is **running**, not merely wired.

**What remains true and unchanged:** the counters' behaviour is untouched
(`am_chipset.c` not edited; `test_disk_fifo.c` unchanged), and **R-DC1 still
stands** — this release makes the counters legible, not exercised. A board
capture reading `0/0` proves only that the path was not stressed.

## Gate 4 — DONE, 2026-09-17, and one criterion struck rather than ticked

No sitting of its own was needed or consumed: the fields ride on a line every
Kickstart capture already prints.

| # | disposition |
|---|---|
| **B1–B3** | **discharged by `tests/check_disk_disclosure_spelling.sh`**, which passes its five clauses on the tree **and is shown to bite on three mutations**, including an entire ceiling branch deleted — B3's own failure mode |
| **B4** | **discharged**: this release edits neither `src/machine/am_chipset.c` nor `tests/machine/test_disk_fifo.c`, and both their suites run inside the green `verify` below. The counters' behaviour is untouched because the counters were untouched |
| **B5** | **STRUCK AS VACUOUS — it could not fail.** It read *"`tools/check_rpi4_driver_syntax.sh` stays green — it names `guest.c`"*. That script does **not** compile `guest.c`; its only mention is a comment. Running it green says nothing about this release. What actually covers `guest.c` compiling is the cross build, which is where the file lives |
| **B6** | **discharged**: host `verify` rc=0, **29,376 `[PASS]`, 0 `[FAIL]`** — eleven more than before, exactly the new guard's own `[PASS]` count, so it is running and not merely wired |
| **B7** | **discharged by construction**: no board sitting consumed |

**Why B5 was struck rather than quietly ticked.** It is the third claim in this
release written from a file's *name* instead of from the file. The other two were
withdrawn in prose; this one sat in the **criteria table**, which is the worse
place — prose is read, tables are ticked. A criterion that cannot fail is not a
weak criterion, it is a false one, and ticking it would have made this Gate report
a check it never performed. That is the same defect R0468 was opened to remove
from another script, and letting it through here would have been a poor way to
repay three hours' work on it.

## FROZEN — Gate 5, 2026-09-17

**Definition of Done (§32), item by item.** *Functional:* both counters are
printed on the Kickstart status line, with the ceiling rendered `65535+` rather
than as a bare number — which was the whole point, since a saturated counter and
an exact one had been indistinguishable. *Technical:* host `verify` **rc=0,
29,376 `[PASS]`, 0 `[FAIL]`**; `am_chipset.c` and `test_disk_fifo.c` untouched,
so the counters' behaviour is unchanged by construction rather than by
assertion. *Validation:* a source-level structural guard **by design, not by
omission** — `guest.c` is compiled in the cross target only, so no host run
prints this line, and the guard is what this repository already uses for a
property no host test can reach; it passes and is **shown to bite on three
mutations**. The fields' appearance on real hardware rides on the next capture
taken for any reason (B7). *Documentation:* this document, `docs/research_gate0.md`,
`specs/disk_fifo_disclosure_counters.md` as revised at Gate 3, and I-DC1, I-DC2
and R-DC1 each carrying an owner and a trigger. **No ADR was needed**, so there
is no Gate 2 history to move out.

**What it cost:** eleven lines in `guest.c`, one new guard, one `verify` entry.

**What it bought:** C-F1 and C-F2 stop being disclosures that no evidence could
ever reach. Their registered trigger — *either counter above 0* — is, for the
first time since R0464, a thing a capture can answer.

**And what it cost me, which the record keeps.** Three claims in this release
were written from a file's *name* rather than from the file: a spelling check
that does not pin this line, a syntax check that does not compile `guest.c`, and
a Gate 1 criterion naming a host run that cannot exist. The first two were
withdrawn in prose; the third halted Gate 3 after an implementation had been
built against it; a fourth, B5, was struck at Gate 4 rather than ticked. The
release is frozen with all four withdrawals in it, because the pattern is worth
more to whoever reads this next than a clean narrative would have been.

**R-DC1 stands and is the honest limit:** this makes the counters legible, not
exercised. A capture reading `0/0` proves only that the path was not stressed.
