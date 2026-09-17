# R0466 — The write-back stop overruns its declared bound

**OPENED 2026-09-16** under Manifest §28.3, on Francesco's decision the same
day, out of **R0463's Gate 4 board half**. Owner: the **Platform Input**
track.

## The finding

On the physical Raspberry Pi 4, the guest's diskette was written back to a
real SD card and the result is correct in every respect — the bytes match the
host's reproduction exactly and `unadf` reads the guest's file out of them.
But the stop took **5,781,233 µs = 5.78 s**, against the bound the
specification declares before boot 2:

> *"a write-back stop is **≤ 5 s**"* — `releases/R0463_SD_Storage_Path/specs/sd_storage_path.md:1195`

**Exceeded by 15.6 %.** Evidence:
`releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`.

The specification names the consequence itself: *"A bound that is exceeded
fires **CONV-SD5**'s trigger and **C-SW1**'s trigger (a)"* (`:1199`). Both are
now fired, and CONV-SD5 is the convention this release exists to reconsider.

## Gate 0 corrected five statements below — read them together

**Gate 0 is COMPLETE** (`docs/research_gate0.md`), and it found that this
document, written before the research, was wrong in five ways. The finding and
the bound are unchanged; the diagnosis and the candidate are not.

1. **"The cost is per command" is wrong.** It is the card's **per-block program
   cycle**: every CMD24 leaves the card busy on DAT0 and the next DAT-line
   command cannot start until it clears. The command tokens themselves are
   **≤ 0.4 %** of the stop.
2. **Multi-block writes alone would gain NOTHING on this card.** It has
   **512-byte clusters** (`clusters=1760` beside `sectors=1760` in all three
   captures), and FatFs clips every direct transfer at the cluster boundary
   (`ff.c:4164-4167`). So `f_write` issues **1,760 one-sector `disk_write`
   calls**, and CMD25 with a count of 1 *is* CMD24. **The rule must also coalesce
   contiguous sectors into runs before they reach the card.**
3. **`generation = 8` is eight CHANGED SECTORS, not eight write transfers**
   (`am_drive.c:418-433`), and it carries no location — which is what makes
   alternative B expensive.
4. **CONV-SD5 is not ratified ADR text.** `grep -c CONV-SD5` returns **0** in
   ADR-0059 and **4** in R0463's Gate 1 specification: it is an approved
   specification of a frozen release, authority level 3. The amendment this
   release owes is therefore **narrowed**, not dropped — see the Gate 0 record
   §10.
5. **The wait hook keeps `N = 1`.** Under PIO the driver returns to its own loop
   for every block; only DMA would skip it.

## It is structural, not marginal — the measurement says where the time goes

| quantity | value |
|---|---|
| bytes moved | 901,120 (1,760 sectors) |
| **pure transfer at 25 MHz, 1-bit** | **0.288 s — 5 % of the stop** |
| everything else | **95 %** |
| write cost per sector | **3,285 µs** |
| read cost per sector (the same bytes, boot 1) | **461 µs** |
| ratio | **7.1× — writes cost seven times a read** |
| needed to come inside the bound | ≤ 2,841 µs/sector |

Bandwidth is not the problem: widening the bus to 4 bits or moving to High
Speed multiplies the 5 %. The cost is **per single-block program cycle** —
1,760 single-block writes, each leaving the card busy on DAT0 while it programs
flash on its own, with no chance to pipeline. *(This paragraph first said "per
command"; the command tokens are ≤ 0.4 %. Corrected by Gate 0 — see the five
corrections above.)*

## The candidate, and it was pre-declared

**Multi-block writes (CMD25).** The specification excludes them in exactly one
sentence, and attaches to that exclusion the trigger that has now fired:

> *"**Multi-block commands** (CMD18, CMD25, CMD12) are not used. This is
> **CONV-SD5**, with the same trigger."* — `specs/sd_storage_path.md:622-623`

So the convention anticipated this outcome and named the way out. **Gate 0 did
verify it** against the SD Association documents (cited by section and page,
never committed): CMD25 and CMD12 are **Mandatory** class-4 and class-0 commands
and **no text in either specification conditions a block-write command on bus
width or speed mode**, so the 1-bit Default Speed posture is untouched. **But
CMD25 alone gains nothing on this card** — see correction 2 above: the rule must
also coalesce contiguous sectors into runs, which is what
`specs/sd_write_speed.md` specifies.

### Alternatives Gate 0 must weigh, with the reasons they are not the default

| # | alternative | first reading |
|---|---|---|
| A | **CMD25 multi-block write** | the candidate: the cost is per command, and this is the one change that removes commands |
| B | **Write only the changed clusters** | far more powerful — the guest touched a handful of blocks (`generation=8`), so the stop could fall ~99 % — but it changes ADR-0059 D5's in-place whole-image write-back and interacts with every guard. Weigh it; do not assume it |
| C | **4-bit bus (ACMD6)** | rejected on the measurement: it multiplies 5 % of the stop |
| D | **High Speed mode (CMD6, 50 MHz)** | same reason as C |
| E | **Raise the bound to 6 s** | rejected: Francesco's rule on numeric triggers allows a recorded one-off exception for an *occasional* deficit. This one is structural, so the exception does not apply — it would be moving the target |

## What this release owes

- **Gate 0: COMPLETE 2026-09-16** (`docs/research_gate0.md`) — the
  primary-source reading for CMD25/CMD12, and alternative B dispositioned on
  evidence (registered, not chosen: it needs a change detector the system does
  not have, and it would break CONV-SD2's identical-layout swap).
- **Gate 1: CLOSED 2026-09-17** (`specs/sd_write_speed.md`).
- **A NARROWED ADR-0059 Amendment A1** — Gate 0 established that CONV-SD5 lives
  in R0463's **Gate 1 specification**, not in ADR-0059, so the amendment is five
  items rather than a rewrite of D5. Blind Gate 2, then Francesco's to ratify.
- **The bar:** a write-back stop **≤ 5 s** measured on the board, with the
  medium still byte-identical to the host's reproduction and still readable by
  `unadf`. The correctness proof R0463 obtained must survive the speed change
  unchanged — that is the point of keeping it.

## Status

**OPEN. Gate 0 COMPLETE 2026-09-16** (`docs/research_gate0.md`), **Gate 1 CLOSED 2026-09-17** (`specs/sd_write_speed.md`). Next: the narrowed ADR-0059 Amendment A1, its blind Gate 2, and then Francesco's ratification.
