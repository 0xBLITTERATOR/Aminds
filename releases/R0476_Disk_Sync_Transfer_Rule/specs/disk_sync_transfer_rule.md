# R0476 — specification: the WORDSYNC gate opens once

**Gate 1, 2026-09-21.** Written against the corpus (ADR-0031 Amendment A2) and
against the code at `ce87debd`.

## 1. The normative rule

Under `ADKCON.WORDSYNC`, `am_chipset_disk_input` admits a word to the disk FIFO
when, and only when, **the gate is already open**:

| state | word | admitted? | source |
|---|---|---|---|
| gate closed (`dsk_synced == 0`) | not a match | **no** | node0195: *"no data is transferred until a word is found… that matches… DSKSYNC"* |
| gate closed | **a match** | **no**, and the gate OPENS | node0195: *"DMA will start with the **following** word from the disk"* |
| gate open (`dsk_synced == 1`) | not a match | yes | — |
| gate open | **a match** | **YES** | node0195 says only that the controller *"will **resync**"*; it never says the word is withheld. node0192 requires it: a track buffer must be **searchable** for sector headers, which are found BY their $4489 marks |
| WORDSYNC clear | anything | yes | unchanged |

**DSKSYN in INTREQ fires on every match regardless**, node0195's own last
sentence. Unchanged, and it was already right.

**The gate's lifetime is NOT "per arming"** — `dsk_synced` survives arming and
is set at every match, including idle ones while disarmed (ADR-0061 **S-1**,
now rowed here as **A2-R4**). Promoting it to the gate enlarges that
consequence, and the specification says so rather than leaving it to be found.

**Ordering is what makes row 2 true without a special case:** `dsk_synced` is
set *after* the acceptance test, so the opening word is tested while the gate is
still closed. **Moving that assignment above the test would silently transfer
the opening word** and break clause two. It is criterion **D4**.

## 2. What "resync" is, and why it is a no-op here

Word-framing alignment. This model delivers whole 16-bit words from a synthesised
track and has no bit-level shifter, so there is no framing to realign and nothing
to implement. **Recorded rather than omitted** (A2-R1): a future bit-level
serializer owes the behaviour at that layer.

## 3. Scope — the smallest correct change (§6.5)

One term of one expression in `am_chipset_disk_input`. `matched` is still
computed and still drives DSKSYN and `dsk_synced`. Nothing else in `src/` changes,
and no public surface moves (§6.3).

## 4. Acceptance criteria

| id | criterion | instrument |
|---|---|---|
| **D1** | with WORDSYNC on and no match yet, words are discarded and the length does not count | host test |
| **D2** | the word that OPENS the gate is not transferred, and fires DSKSYN | host test |
| **D3** | the word after it is the first transferred | host test |
| **D4** | **a mid-stream match IS transferred**, still fires DSKSYN, and the word after it transfers too — the criterion this release exists to invert | host test, both `test_disk_dma` and `test_disk_fifo` |
| **D5** | the admitted mid-stream mark **reaches RAM**, in order, so a track buffer is searchable | host test, `test_disk_fifo` |
| **D6** | with WORDSYNC clear nothing is discarded | host test, unchanged |
| **D7** | host `verify` green with the count **reconciled** — this release amends assertions rather than adding them, so the count must be **unchanged**, and a rise would mean something was added unnoticed | run, not assumed |
| **D8** | the cross image builds and cross `verify` is green | both run |
| **D9** | **the demo that found the defect boots past it on the host**: `Capricorn One (Cydonia)` must leave the `$67A` scan loop, seek beyond cylinder 1, and stop its motor | `tools/research/run_guest_host.c` |
| **D10** | **the control still boots**: `Wb13_1.adf` reaches `pc=$00FC0F94`, `dmacon=$03F0`, `color00=$005A` | same harness |
| **D12** | **a WHOLE-TRACK READ WITH WORDSYNC ON, through the R0462 drive** — the first transferred word is itself a `$4489` (the second of the pair), every later mark reaches RAM, and the buffer is the track from the word after the first match, unbroken | host test, `group_d_read_wordsync` |
| **D13** | **D12 shown to bite**: its assertions must FAIL under the repealed rule | mutation run |
| **D11** | on the board, a demo actually renders | **Francesco** |

**D10 IS VACUOUS, and its first statement here was wrong.** It claimed to be
*"the regression that would matter most, since trackdisk.device is the other
user of this path"*. It is not a user of this path at all: R0462's Gate 4
measured *"ADKCON reads `$1100` all run — WORDSYNC (bit 10) is never set"*, so
Kickstart takes the WORDSYNC-clear branch where `accepted` is 1 both before and
after the change. **A bit-identical result there is the expected output of a
no-op, not evidence of non-regression.** It is kept as a cheap smoke test and
nothing more.

**D12 is what D10 was pretending to be**, and its absence was the real gap:
before this release *no test anywhere* exercised a WORDSYNC-ON read through the
drive, because `test_disk_drive.c` writes ADKCON with bit 15 clear — a CLEAR.
Found by the blind Gate 2 review, not by me.

## 5. Register

Carried in ADR-0031 A2.6: **A2-R1** (resync is a no-op), **A2-R2** (host-only
evidence; rendering is Francesco's to judge), **A2-R3** (`AM_KS_DISK_IMAGE` is
hardcoded and there is no disk change), **A2-R4** (the gate's lifetime, inherited
from ADR-0061 S-1 and now larger), and the four changed-or-unchanged observables
**A2-O1**…**A2-O4**.

**One environment finding, reported by the Gate 2 review and NOT independently
reproduced here:** `verify` is said not to build at
`-DCMAKE_BUILD_TYPE=Release` on this host (`-Werror=format-truncation` in two
R0463/R0466 host tests), Debug being clean. If so, every green `verify` in this
project is configuration-dependent. Recorded as reported, owed its own release,
and deliberately not claimed as verified.
