# R0476 — Gate 0: node0195 read in full, and the neighbourhood with it

**2026-09-21.** The Amiga Hardware Reference Manual was admitted by Francesco as
Authorized Technical Ground Truth (§4.3.1) on this date, in its **ADCD 2.1
AmigaGuide rendering**. This is the first Gate 0 in this project able to quote
the corpus directly rather than disposition it as absent — R-RS1's fallback had
been used three times in the preceding week.

## The copy, and how it was checked to be ours

`amigadev.elowar.com` and `amiga.nvg.org` both served **expired TLS
certificates** on this date, which fails as a certificate error and not as a
404 — not to be read as "the document is gone". The reachable mirror was
`theflatnet.de/pub/cbm/amiga/amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/`.

**Node numbering verified, not assumed.** Different renderings number their
nodes differently, so a matching id proves nothing by itself. `node0011` in this
copy is *"A Register Summary Alphabetical Order"* and states *"for ADKCON
(address = $09E), the address would be $DFF09E"* — immediately before the
`node0012` this project cites for the SET/CLR bit-15 wording, exactly as our
citations require.

## Completeness — REPAIRED AT GATE 2, and the first attempt was defective

**The first version of this record dispositioned "the disk chapter's
neighbourhood".** That is a *chapter-scope* boundary, which
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-i explicitly forbids as a substitute
for a name-level sweep, and which A3 names as the mechanism that swallowed
R0409's six nodes. The blind Gate 2 review found it, and it was not academic:
**the sweep had missed node018C, which carries the strongest AHRM sentence for
this amendment.** Repaired below by sweeping on the names DSKSYNC, WORDSYNC and
*sync* across the corpus rather than by walking one chapter.

| node | manual | title | disposition |
|---|---|---|---|
| node0011 | AHRM | A Register Summary Alphabetical Order | USED — the numbering check |
| node0012 | AHRM | ADKCON (Appendix A) | **USED, added at Gate 2** — *"Enables disk read **synchronizing** on a word equal to DISK SYNC CODE"*: a start/alignment gloss, not a filter |
| node0030 | AHRM | DSKPTH/DSKPTL | READ — pointer only, no transfer rule |
| node0031 | AHRM | DSKLEN (Appendix A summary) | READ — corroborates node0192, adds nothing |
| node0032 | AHRM | DSKDAT/DSKDATR | READ — the data register path, untouched here |
| node0034 | AHRM | DSKSYNC (Appendix A summary) | **USED, added at Gate 2** — *"holds the match code for disk read **synchronization**"* |
| node016D | AHRM | INTREQ/INTENA bit assignments | READ — DSKSYN bit 12, DSKBLK bit 1; unchanged |
| node018C | AHRM | Floppy Disk Controller (ch. 8 opening) | **DECISIVE, added at Gate 2** — see below |
| node018D | AHRM | Registers Used by the Disk Subsystem | READ — the register list; no transfer rule |
| node018F | AHRM | CIAAPRA/PRB, disk selection and sensing | READ — confirms DSKRDY* on PA5, which the demo polls at `$612` |
| node0190 | AHRM | Disk DMA Channel Control | READ — the four controlling items; states no transfer rule |
| node0191 | AHRM | DSKPTH, pointer to data | READ — no bearing |
| node0192 | AHRM | DSKLEN, length, direction, DMA enable | **USED** — the recommended method |
| node0193 | AHRM | DSKBYTR, data byte and status read | USED — WORDEQUAL is transient, *"true only while the input stream matches"* |
| node0194 | AHRM | ADKCON disk bits, Table 8-8 | **USED** (promoted at Gate 2 from "READ") — *"enables synchronizing and **starting** of DMA on disk read of a word"* |
| node0195 | AHRM | DSKSYNC, disk input synchronizer | **THE SUBJECT** |
| node0196 | AHRM | disk interrupts | READ — DSKSYN bit 12 level 5, DSKBLK bit 1 level 1; unchanged |
| **node015B** | **RKM DEVICES, Appendix C** | Commodore-Amiga Disk Format | **DECISIVE, and MIS-CITED in the first attempt — see below** |

### B-2: a misattributed citation, and it was mine

The first version of this record cited **AHRM node015B** for *"two `$4489` at
words 2-3 of every sector"*. **In the AHRM, node015B is
`7 / Collision Detection / How Collisions are Determined`** — verified by
opening the very file this record had already downloaded and never read, and
by the mirror's own index.

The claim is real, but it lives in a **different manual with its own node
numbering**: `Devices_Manual_guide/node015B.html`, RKM Devices Appendix C,
*"two bytes of A1* ("standard sync byte" … ) (MFM = $4489 each)"*. The project
already distinguishes these correctly elsewhere — R0462's own Gate 0 record
writes "RKRM node015B" — and a bare node id copied into an AHRM-scoped table is
exactly the trap that creates.

**Under Francesco's ruling of 2026-09-06 this is blocking class**, and it is
recorded here rather than silently corrected, in a release whose entire subject
is reading a source correctly.

## The two nodes that decide it, VERBATIM

### node0195 — the subject

```
8 / / Disk Subsystem Timing / DSKSYNC - Disk Input Synchronizer
The DSKSYNC register is used to synchronize the input stream.  This is
highly useful when reading disks. If the WORDSYNC bit is enabled in
 ADKCON , no data is transferred until a word is found in the input stream
that matches the word in the DSKSYNC register.  On read, DMA will start
with the following word from the disk.  During disk read DMA, the
controller will resync every time the word match is found.  Typically the
DSKSYNC will be set to the magic MFM sync mark value, $4489.
In addition, the DSKSYNC bit in  INTREQ  is set when the input stream
matches the DSKSYNC register. The DSKSYNC bit in  INTREQ  is independent
of the WORDSYNC enable.
```

### node0192 — the refutation

```
8 / / Disk Subsystem Timing / DSKLEN - Length, Direction, DMA Enable
All of the control bits relating to this topic are contained in a
write-only register, called DSKLEN:
           Table 8-6: DSKLEN Register ($DFF024)
       Bit
       Number  Name    Usage
       ------  ----    -----
       15      DMAEN   Secondary disk DMA enable
       14      WRITE   Disk write (RAM -> disk if 1)
       13-0    LENGTH  Number of words to transfer
The hardware requires a special sequence in order to start DMA to the
disk.  This sequence prevents accidental writes to the disk.
In short, the DMAEN bit in the DSKLEN register must be turned on twice
in order to actually enable the disk DMA hardware.
Here is the sequence you should follow:
   1. Enable disk DMA in the  DMACON  register (See Chapter 7 for more
      information)
   2. Set DSKLEN to $4000, thereby forcing the DMA for the disk to be
      turned off.
   3. Put the value you want into the DSKLEN register.
   4. Write this value again into the DSKLEN register. This actually
      starts the DMA.
   5. After the DMA is complete, set the DSKLEN register back to
      $4000, to prevent accidental writes to the disk.
As each data word is transferred, the length value is decremented. After
each transfer occurs, the value of the pointer is incremented. The pointer
points to the the next word of data to written or read. When the length
value counts down to 0, the transfer stops.
The recommended method of reading from the disk is to read an entire track
into a buffer and then search for the sector(s) that you want. Using the
 DSKSYNC  register (described below) will guarantee word alignment of the
data.  With this process you need to read from the disk only once for the
entire track.  In a high speed loader, the step to the next head can occur
while the previous track is processed and checksummed. With this method
there are no time-critical sections in reading data, other high-priority
subsystems (such as graphics or audio) are be allowed to run.
If you have too little memory for track buffering (or for some other
reason decide not to read a whole track at once), the disk hardware
supports a limited set of sector-searching facilities. There is a register
that may be polled to examine the disk input stream.
There is a hardware bug that causes the last three bits of data sent to
the disk to be lost. Also, the last word in a disk-read DMA operation may
not come in (that is, one less word may be read than you asked for).
```

## The two sources that settle it WITHOUT interpretation (added at Gate 2)

The first attempt led with node0192 and called it a refutation that *"needs no
interpretation"*. **That was an overstatement, and the review was right to take
it apart**: "search for the sector(s) that you want" can be read as searching
the buffer for the header *info longword*, with DSKSYNC contributing only the
word alignment the passage names. Under the old rule the buffer is still
aligned and still searchable by header content. node0192 supports the amendment
strongly — **by inference**, which is precisely the Family-B failure the Gate 0
protocol warns against, applied here in the amendment's own favour.

Two sources do close it outright.

### RKM Devices, Appendix C — trackdisk's OWN method, and it names the sync byte

> The Amiga does a **full track read** starting at a random position on the
> track and going for slightly more than a full track read to assure that all
> data gets into the buffer. **The data buffer is examined** to determine where
> the first sector of data begins as compared to the start of the buffer. …
> It can then **search past the gap for the next sync byte** and, having found
> it, can block move the rest of the disk data.

Software searches **the DMA buffer** for the **sync byte**. Under the old rule
there is no sync byte in that buffer to find, at any offset. This is the
sentence the amendment should have led with.

### AHRM node018C — the controller's own headline claim

> It can DMA an **entire track of raw MFM data** into memory in a single disk
> revolution.

Stripped marks are not *raw* MFM. And with 22 marks per revolution withheld
while the length counter never counts them, a fixed-LENGTH whole-track read
cannot complete within one revolution. **The old rule contradicts this sentence
twice.**

## What Gate 0 concludes

1. **Our existing citation of node0195 is accurate.** The three clauses quoted
   in `am_chipset.c` are verbatim, in order, with no omission that changes the
   sense. A citation that did not carry its claim would be blocking; this one
   holds.

2. **The RULE built on it is an extension beyond the text.** Clauses one and two
   describe the START of the transfer. Clause three — the only one about later
   matches — says the controller "will **resync**", which is word-framing
   alignment. The node nowhere says a matching word is not transferred.

3. **Three independent statements converge against the old rule**, in the order
   they should be weighed: RKM Devices Appendix C (searches the buffer for the
   sync byte), AHRM node018C (*raw* MFM, one revolution), and node0192's
   recommended method as corroboration. node0012, node0034 and node0194 each
   gloss WORDSYNC as a **start/alignment** mechanism; **not one source in the
   corpus describes it as a filter.**

4. **node0193 is consistent**: WORDEQUAL is transient, *"true only while the
   input stream matches the sync register (as little as two microseconds)"* — a
   thing to poll, not a gate that re-closes.

5. **WHY OUR KICKSTART WAS IMMUNE — MEASURED, NOT REASONED.** The first attempt
   asserted that *"trackdisk.device reads a sector at a time and never searches
   a buffer"*. **That was invented (§6.4), and RKM Devices Appendix C above says
   the opposite about real trackdisk.** The true reason is already measured in
   this repository: R0462's Gate 4 host run records *"ADKCON reads `$1100` all
   run — **WORDSYNC (bit 10) is never set**"*, so Kickstart 1.3's trackdisk on
   this path never enters the amended branch at all.

6. **No new architecture and no new CPU state.** One term of one acceptance test
   in one function. The Gate Model Policy's escalation trigger is not met; what
   IS required is Francesco's ratification, because it amends a ratified
   interpretation (§6.3). The blind Gate 2 review was run anyway, under his
   standing rule, and it is the reason this record has a second version.

## Second family: cross-checks, weighted below the source

Not consulted for the decision and not needed for it. WinUAE and vAmiga remain
hypothesis-grade under the standing policy and would not be admissible against
node018C or RKM Appendix C in any case.

**The empirical observation is NOT treated as a source.** Capricorn One hanging
is what sent this release looking, and it is evidence that the model diverges
from real hardware — but the decision rests on the corpus, which is the order
§4.3.1 requires.
