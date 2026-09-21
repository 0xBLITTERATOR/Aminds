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

## Completeness: the disk chapter's neighbourhood, every node dispositioned

| node | title | disposition |
|---|---|---|
| node0011 | A Register Summary Alphabetical Order | USED — the numbering check |
| node018F | CIAAPRA/PRB, disk selection, control and sensing | READ — no bearing on the transfer rule; confirms DSKRDY* on PA5, which the demo polls at $612 |
| node0190 | Disk DMA Channel Control | READ — the four controlling items; states no transfer rule |
| node0191 | DSKPTH, pointer to data | READ — no bearing |
| node0192 | DSKLEN, length, direction, DMA enable | **DECISIVE** — the recommended method |
| node0193 | DSKBYTR, data byte and status read | USED — WORDEQUAL is transient, "true only while the input stream matches" |
| node0194 | ADKCON disk bits | READ — WORDSYNC is bit 10; unchanged here |
| node0195 | DSKSYNC, disk input synchronizer | **THE SUBJECT** |
| node0196 | disk interrupts | READ — DSKSYN bit 12 level 5, DSKBLK bit 1 level 1; unchanged |
| node015B | sector organisation | USED — two $4489 at words 2-3 of every sector, which is what a buffer search finds |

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

## What Gate 0 concludes

1. **Our existing citation is accurate.** The three clauses quoted in
   `am_chipset.c` are verbatim, in order, with no omission that changes the
   sense. A citation that did not carry its claim would be blocking; this one
   holds, and recording that is part of the finding.

2. **But the RULE built on it is an extension beyond the text.** Clauses one and
   two describe the START of the transfer. Clause three — the only one about
   later matches — says the controller "will **resync**", which is word-framing
   alignment. The node nowhere says a matching word is not transferred.

3. **node0192 refutes the extension outright**, and it is the stronger finding
   because it needs no interpretation: reading a whole track and then
   **searching** it for sectors is the manual's own **recommended** method, and a
   search locates headers by the $4489 marks node015B puts at words 2-3 of every
   sector. A controller stripping every match would make the recommended method
   impossible.

4. **node0193 is consistent**: WORDEQUAL is a transient status bit, "true only
   while the input stream matches the sync register (as little as two
   microseconds)" — a thing to poll, not a gate that re-closes.

5. **No new architecture and no new CPU state.** One term of one acceptance test
   in one function; the Gate Model Policy's escalation trigger is not met. What
   IS required is Francesco's ratification, because it amends a ratified
   interpretation (§6.3).

## Second family: cross-checks, weighted below the source

Not consulted for the decision and not needed for it, the primary source being
explicit. Recorded so the absence is deliberate: WinUAE and vAmiga remain
hypothesis-grade under the standing policy and would not be admissible against
node0192 in any case.

**The empirical observation is NOT treated as a source.** Capricorn One hanging
is what sent this release looking, and it is reported as evidence that the model
diverges from real hardware — but the decision rests on node0192 and node0195,
which is the order §4.3.1 requires.
