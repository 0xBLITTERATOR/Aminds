# R0476 — The WORDSYNC gate opens once: a later sync mark is data

**OPENED 2026-09-21** under Manifest §28.3, on **Francesco's decision** — he
admitted the AHRM as Authorized Technical Ground Truth and approved amending the
interpretation, in one word, after being shown node0195's full text. Owner: the
disk controller. Registered as **R-DEMO1** and **R-DEMO2**.

## What this fixes, and how it was found

**Amiga demos stopped at their first screen.** Francesco reported it and named
one: *Capricorn One (Cydonia)*. It was reproduced and diagnosed **entirely on
the host**, with no board time, by a research harness that boots the real
Kickstart on the host machine model (`tools/research/run_guest_host.c`).

The harness **validated itself first**: on `Wb13_1.adf` the guest settles at
`pc=$00FC0F94`, which is the same PC the board's own status line prints in
Francesco's R0475 capture. Host and board agree.

The demo's own code, disassembled out of its RAM, sets `ADKCON = $9500`
(WORDSYNC on), reads a **whole raw track** of 6,400 words, gets DSKBLK, then
scans the buffer for the `$4489` MFM sync mark — skipping a run of them to reach
the header. **It never found one**, and spun for 30 million steps in a
two-instruction loop at `$67A`.

Measured, not inferred: the model's own track buffer held **22 `$4489` words**
(11 sectors × 2) and the guest's DMA buffer held **zero, at every BIT offset**.
`ADKCON=$1500` was the demo's own doing, so the SET/CLR path was sound. The
marks existed and were lost between the track and RAM.

## The defect: an interpretation, not a bug

`am_chipset_disk_input` implemented a ratified rule from R0416:

> with WORDSYNC set, a word equal to DSKSYNC is a SYNC MARKER and is **never
> transferred**.

**Our citation of node0195 was verified accurate** — verbatim, in order, no
omission that changes the sense. A citation that did not carry its claim would
have been blocking; this one holds. **The rule built on it was the problem.**

Node0195's clauses one and two describe the **start** of the transfer; clause
three, the only one about later matches, says the controller *"will **resync**"*
— word-framing alignment. **The node nowhere says a matching word is not
transferred.**

**And node0192 refutes the extension outright**, which is the stronger finding
because it needs no interpretation:

> The **recommended method** of reading from the disk is to **read an entire
> track into a buffer and then search for the sector(s) that you want**. Using
> the DSKSYNC register will guarantee **word alignment** of the data.

A search finds headers **by** their `$4489` marks. A controller that stripped
them all would make the manual's own recommended method impossible.

**Why Workbench booted anyway:** trackdisk.device reads a sector at a time and
never searches a buffer, so the rule was invisible to it. Every *custom*
trackloader searches — which is essentially every demo and game of the era.

## The change

One term, in one expression:

```c
-        accepted = (!matched && chipset->dsk_synced != 0u);
+        accepted = (chipset->dsk_synced != 0u);
```

The opening match is still not transferred, with no special case: `dsk_synced`
is set *after* the test, so the opening word is judged while the gate is still
closed. Nothing else in `src/` changes; no public surface moves.

## Two acceptance criteria were defending the old rule

`test_disk_dma.c`'s `test_group4_wordsync` and `test_disk_fifo.c`'s admission
block both asserted that a mid-stream `$4489` is withheld. **Both are inverted,
and each assertion now says so in its own text**, so the change can never be
read later as a test relaxed to fit code. Found by **sweeping for the rule**
rather than by remembering where it lived — the second one was a surprise.

## Evidence

| criterion | result |
|---|---|
| **D1–D6** the rule, clause by clause | host tests, all passing |
| **D7** host `verify`, count **reconciled** | **rc=0, 29,508 `[PASS]`, 0 `[FAIL]`** — **unchanged**, which is the point: this release amends assertions rather than adding them, so a *rise* would have meant something crept in |
| **D8** cross | build rc=0, `kernel8.img` **884,372 bytes**; cross `verify` rc=0, 40 `[PASS]` |
| **D9** the demo boots past the defect | **`$67A` loop gone.** Head reaches **cylinder 42**, **motor off** (loading finished), `bplcon0=$4000` — **four bitplanes** — `intena=$6060` (VERTB + BLIT + EXTER), PC spread across `$65C`, `$944`, `$22A28`, `$58EF0` |
| **D10** the control does not regress | **IDENTICAL, not merely passing**: `frame=1178 cck=83495874 pc=$00FC0F94 dmacon=$03F0 bplcon0=$A302`, same dominant-PC count of 28,712,135 — bit-for-bit the pre-change state |
| **D11** it renders, on the board | **Francesco's** |

## What remains Francesco's

**Ratification of ADR-0031 Amendment A2** (§6.3 — it corrects a ratified
interpretation), and **a board sitting with a demo diskette**. The host proves
the machine no longer hangs; **whether the demo looks right is his to judge**,
and the harness has no display sink.

**One gap he will hit immediately:** `AM_KS_DISK_IMAGE` is hardcoded to
`Wb13_1.adf` (`main.c:1156`), so a demo diskette must be renamed to that, and
there is **no disk change** — a multi-disk demo cannot be handed disk 2.
Registered **A2-R3**; not this release's to fix, and worth its own.
