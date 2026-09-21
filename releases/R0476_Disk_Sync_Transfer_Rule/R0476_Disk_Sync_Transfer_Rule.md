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

**Why our Workbench booted anyway — measured, not reasoned.** This document
first said *"trackdisk.device reads a sector at a time and never searches a
buffer"*. **That was invented (§6.4), and RKM Devices Appendix C says the
opposite of real trackdisk** — it does full-track reads and searches the buffer
for the sync byte. The true reason is already in this repository: R0462's Gate 4
host run records *"ADKCON reads `$1100` all run — **WORDSYNC is never set**"*, so
Kickstart 1.3 never enters the amended branch at all.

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
| **D7** host `verify`, count **reconciled** | **rc=0, 29,518 `[PASS]`, 0 `[FAIL]`**. It was 29,508 — unchanged — while this release only *amended* assertions; the **+10** is exactly `group_d_read_wordsync`'s own CHECKs, added after Gate 2 |
| **D8** cross | build rc=0, `kernel8.img` **884,372 bytes**; cross `verify` rc=0, 40 `[PASS]` |
| **D9** the demo boots past the defect | **`$67A` loop gone.** Head reaches **cylinder 42**, **motor off** (loading finished), `bplcon0=$4000` — **four bitplanes** — `intena=$6060` (VERTB + BLIT + EXTER), PC spread across `$65C`, `$944`, `$22A28`, `$58EF0` |
| **D10** the Workbench control | identical: `frame=1178 cck=83495874 pc=$00FC0F94 dmacon=$03F0 bplcon0=$A302`. **But this is VACUOUS and was first reported here as strong evidence — it is not.** Kickstart never sets WORDSYNC, so it never enters the changed branch, and identity is the expected output of a no-op |
| **D12** a whole-track read with WORDSYNC **ON**, through the drive | **the real non-regression evidence, and it did not exist before**: the first transferred word is itself a `$4489`, every later mark reaches RAM, the buffer is the track from the word after the first match, unbroken |
| **D13** D12 shown to bite | **three of its assertions FAIL** under the repealed rule, verified by mutation and the tree restored |
| **D11** it renders, on the board | **Francesco's** |

## Gate 2: an independent blind review, and it broke the paperwork in six places

The review's verdict is **PASS WITH CONDITIONS**. It tried to break the rule —
corpus, code, mutation, full suite — and could not. **It broke the record**, and
every finding was confirmed here by reading the sources rather than taking the
report at face value:

- **The public contract still stated the repealed rule.** `am_chipset.h`'s block
  documenting this very function. **Which also falsified two of this release's
  own claims** — "no public surface moves", and that the rule had been *swept*
  for. Repaired, and recorded rather than quietly fixed.
- **A misattributed citation — blocking class.** This release cited **AHRM
  node015B** for the sector layout. AHRM node015B is *"Collision Detection"*. The
  claim lives in **RKM Devices Appendix C**, a different manual with its own node
  numbering. I had downloaded the file and never opened it.
- **The Gate 0 sweep was chapter-scoped**, which the research protocol forbids —
  and it cost the strongest AHRM sentence available, node018C's *"an entire track
  of **raw MFM data** … in a single disk revolution"*.
- **The evidence was ranked wrongly.** node0192 was called a refutation needing
  "no interpretation"; it supports the amendment by *inference*. **RKM Appendix C
  is what closes it**: trackdisk itself *"search[es] past the gap for the next
  sync byte"* — in the DMA buffer.
- **The Workbench-immunity reason was invented**, and the corpus contradicts it.
- **D10 was vacuous**, and the real gap — no WORDSYNC-ON drive-level test
  anywhere — was invisible behind it.

**The rule itself survived every attack and is better evidenced than this release
first claimed.** The record is what needed the work.

## FROZEN 2026-09-21 — a demo ran on the board

**D11 DISCHARGED** (`docs/gate4_board.md`). Francesco's words: *"il disco è
cambiato e la demo è partita."* **Capricorn One (Cydonia) on the Raspberry Pi 4
— the first Amiga demo to run on Aminds.**

It was reached by chaining three releases in one session: **R0478** named the
diskette at build time so the sitting is attributable, **R0479** changed the
diskette on a running machine, and **R0475** reset so the demo's own bootblock
could run — which it cannot do from an already-booted Workbench.

**Workbench's `key 880 checksum error` on the swap was the PROOF, not a fault**,
and it was checked on the image rather than assumed: block 880 of the demo reads
`type=202115593`, `sec_type=218958603`, checksum sum `0xc8c6c7bd`, against the
control's `type=2`, `sec_type=1`, sum `0`. Its first bytes are demo data, not a
filesystem. Workbench saw the new medium, read its root block and judged it
correctly — exactly what a real Amiga does with a custom-format diskette.

**ADR-0031 Amendment A2 was ratified 2026-09-21**, before the sitting.

## What remains

**B3 — `ratio=` while a demo runs**, which would be **the first real-software
performance number this project has** (R-PERF1). Workbench at idle is the light
case; a demo driving four bitplanes, the blitter and the copper is not.

**And whether it renders correctly**, which is Francesco's judgement and which
no harness here has: `tools/research/run_guest_host.c` has no display sink.

*(The gap this release first reported — `AM_KS_DISK_IMAGE` hardcoded, no disk
change — was closed by **R0478** and **R0479**, which is how the sitting above
was possible at all.)*
