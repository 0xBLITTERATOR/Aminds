# R0395 — The Fixed DMA Slot Grid, and F-13 Resolved

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Discharges:** debt 2 of the campaign brief's §4.
**Closes:** finding **F-13**. **Answers:** hypothesis **H-5**.
**Registers:** convention **H-M8**.

## 1. What the debt was

Two things, recorded at R0325 and left for "the Copper Release":

- **F-13** — the AHRM labels the two parity classes **oppositely** in
  two places. Chapter 6 says *"The 68000 uses only the even-numbered
  memory access cycles"*; Chapter 2's Copper section names the other
  parity class for the fixed channels. The *structural* fact is
  consistent everywhere — fixed channels on one parity class, CPU,
  Copper and blitter competing for the other — and only the labels
  disagree. F-13 asked that this be resolved **against the primary
  source**, not by inheriting whichever label a record happened to use.
- **H-5** — the exact slot indices of the four refresh slots in
  `$00–$07`, which the figure's resolution does not show.

## 2. F-13 resolved, and made checkable rather than merely stated

**Resolved in favour of Figure 6-9 and Chapter 6, which agree with each
other**: fixed channels sit on **odd** positions, the 68000 takes the
**even** ones. Two primary statements agree; one disagrees. That is a
majority of the sources rather than a preference.

But the decisive argument is not a headcount. The AHRM explains that
the CPU *"appears to have the memory all of the time"* because it is
given alternate cycles — **and that explanation only works under one of
the two labellings.** Under Figure 6-9's, no fixed channel ever lands
on a cycle the CPU could have used. Under Chapter 2's, every fixed
channel would sit exactly where the CPU wants to be.

So the test suite asserts that property directly: **all 27 fixed slots
per line, and not one of them CPU-eligible.** The chosen reading passes
it; the other fails it. Chapter 2's labelling is recorded as the
outlier, and if the Copper release ever finds hardware evidence for the
opposite convention, the table and that one test flip together and
nothing else moves.

## 3. H-5 answered by arithmetic, not by re-reading the figure

Figure 6-9 gives each region's slot **count**; its resolution does not
show every index. Combined with the parity rule the counts settle three
regions outright:

| region | count | odd positions available | outcome |
|---|---|---|---|
| refresh `$00–$07` | 4 | 4 | **determined** — H-5 answered |
| audio `$10–$17` | 4 | 4 | **determined** |
| sprite `$18–$37` | 16 | 16 | **determined** |
| **disk `$08–$0F`** | **3** | **4** | **one degree of freedom left** |

**H-5 falls out of arithmetic**: four slots, four odd positions, no
freedom remaining. It did not need the figure read again.

**Disk does not.** Three slots among four odd positions, and parity does
not say which is unused. That is registered as **convention H-M8** —
the three lowest, `$09`/`$0B`/`$0D`, leaving `$0F` free — *adopted so
behaviour is deterministic and testable, not claimed as read from the
figure*. Trigger: a legible reading of that region, or the Custom
Chipset release that implements disk DMA.

The honest shape is the point. Three regions fell out of the sources
and one did not, and the one that did not is labelled a convention
rather than quietly rounded into the pattern that fitted.

## 4. Data, deliberately not arbitration

`am_chipset_slot_class` answers *"which channel owns this CCK by fixed
allocation"* and nothing else. Who actually gets the bus — and what
happens when a device does not request its slot, leaving it open for
others — is Agnus's, and belongs to the Custom Chipset milestone.

**Bitplane DMA is not in the table.** Its slots are conditional on the
display window, on `DDFSTRT`/`DDFSTOP`, and on resolution — Figure 6-9
gives lores planes in slot order 4, 6, 2 then 3, 5, 1, and hires every
slot. A conditional claim is not a fixed allocation. `$38` and beyond
therefore carry no fixed claim, and the table does not pretend to know
what will live there.

Encoding the grid first means the chipset release starts from a table
checked against the figure, instead of building the table while also
building the arbiter.

## 5. One definition of CPU eligibility

`am_chipset_slot_is_cpu_eligible` exists so the chipset and the bus
share one definition instead of each spelling `(cck & 1) == 0` locally
— the same predicate ADR-0013's H-3 convention already assumed without
having anywhere to say so.

## 6. Result

27 fixed slots per line, zero CPU collisions, every even position free,
and the grid answers for every CCK of the longest line **either machine
profile** produces — a question that could only be asked at all once
R0394 made an NTSC machine composable.

`verify`: **zero FAIL**, with the new suite included.
