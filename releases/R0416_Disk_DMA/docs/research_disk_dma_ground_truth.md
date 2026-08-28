# R0416 — Disk DMA — Gate 0 Research Record

**Under `GATE0_RESEARCH_PROTOCOL.md`**, with R0413's lessons in
force: figures READ (the ch. 8 figures 8-1/8-3/8-5/8-6/8-10 were
fetched at R0414 with the full Hard_Pics set; 8-7/8-8/8-9 are
ASCII inside node018E), arcs/tables transcribed literally,
derivations to be executed before they bind.

## The sweep (A-i)

`grep -laiE "disk|DSK|ADKCON|MFM|GCR|WORDSYNC"` across all 745
nodes: **90 nodes**, every one dispositioned below (21 USED — read
in full this session; the CONSULTED classes name their reasons and
owning releases).

## Disposition of all 90 nodes (A-ii)

| node | disposition |
|---|---|
| node0000 | CONSULTED - front matter/untitled node |
| node0001 | CONSULTED - front matter/untitled node |
| node0003 | CONSULTED - front matter/untitled node |
| node0004 | CONSULTED - front matter/untitled node |
| node0005 | CONSULTED - front matter/untitled node |
| node0006 | CONSULTED - front matter/untitled node |
| node0007 | CONSULTED - front matter/untitled node |
| node0008 | CONSULTED - front matter/untitled node |
| node000A | CONSULTED - front matter/untitled node |
| node000B | CONSULTED - front matter/untitled node |
| node000D | CONSULTED - front matter/untitled node |
| node0011 | CONSULTED - front matter/untitled node |
| node0012 | USED - ADKCON full table (R0413 dowry) |
| node002A | CONSULTED - front matter/untitled node |
| node002F | CONSULTED - front matter/untitled node |
| node0030 | USED - App A DSKBYTR — **its DMAON is TWO-WAY ("Mirror of bit 15… ANDed with Bit09"), CONFLICTING with node0193's three-way: SRC-7 (M-16); the chapter's dedicated table wins** |
| node0031 | USED - App A DSKDAT $026 W / DSKDATR $008 ER - the EARLY-READ dummy address class |
| node0032 | USED - App A DSKLEN $024 |
| node0033 | USED - App A DSKPTH/PTL $020/$022, 18-bit, A column |
| node0034 | USED - App A DSKSYNC $07E |
| node0036 | CONSULTED - front matter/untitled node |
| node0048 | CONSULTED - front matter/untitled node |
| node0060 | USED - App B address order — **AND the ER legend (B-8, missed at rev 1 by the silent grep failure, guide A-iv-bis): "ER — Early read… a DMA data transfer to RAM… initiated by Agnus timing", `&` = "Register used by DMA channel only", second member BLTDDAT $000 (the blitter release inherits it)** |
| node0067 | CONSULTED - front matter/untitled node |
| node0091 | CONSULTED - front matter/untitled node |
| node00AB | CONSULTED - front matter/untitled node |
| node00AD | CONSULTED - front matter/untitled node |
| node00E7 | CONSULTED - front matter/untitled node |
| node00F3 | CONSULTED - front matter/untitled node |
| node00F4 | CONSULTED - front matter/untitled node |
| node00FB | CONSULTED - front matter/untitled node |
| node00FC | CONSULTED - front matter/untitled node |
| node0100 | CONSULTED - front matter/untitled node |
| node010F | CONSULTED - front matter/untitled node |
| node0110 | CONSULTED - front matter/untitled node |
| node0111 | CONSULTED - front matter/untitled node |
| node0112 | CONSULTED - front matter/untitled node |
| node0113 | CONSULTED - front matter/untitled node |
| node0114 | CONSULTED - front matter/untitled node |
| node0115 | CONSULTED - front matter/untitled node |
| node0116 | CONSULTED - front matter/untitled node |
| node0117 | CONSULTED - front matter/untitled node |
| node012B | USED - 3 cycles disk DMA on the fixed grid (re-read; slots $07/$09/$0B since R0414) |
| node014A | CONSULTED - front matter/untitled node |
| node0165 | CONSULTED - front matter/untitled node |
| node016D | USED - ch.7 confirmation of the two INTREQ bits and levels |
| node016F | CONSULTED - front matter/untitled node |
| node0170 | USED - DMACON DSKEN bit 4 (re-read) |
| node0178 | CONSULTED - front matter/untitled node |
| node017C | CONSULTED - front matter/untitled node |
| node018C | USED - controller overview: raw MFM track DMA in one revolution, GCR provisions |
| node018D | USED - the register roster + the two CIA ports (CIAAPRA sensing, CIABPRB control) |
| node018E | USED - drive timing diagrams (Chinon; the manual itself says do not depend on them) |
| node018F | USED - CIAAPRA/PRB bit assignments for select/step/sense (CIA-port side) |
| node0190 | USED - the four DMA controls |
| node0191 | USED - DSKPTH: 32-bit write, word-aligned, chip RAM |
| node0192 | USED - DSKLEN: DMAEN/WRITE/LENGTH(14 bits); THE DOUBLE-WRITE ARMING SEQUENCE (off-$4000, value, value again; back to $4000 after); decrement per word; the TWO DOCUMENTED HARDWARE BUGS (last 3 write bits lost; last read word may not arrive) |
| node0193 | USED - DSKBYTR: DSKBYT cleared-on-read, DMAON = DSKLEN.DMAEN & DMACON bits, DISKWRITE, WORDEQUAL (true only while matching), DATA |
| node0194 | USED - ADKCON disk bits (re-read; stored since R0413): PRECOMP/MFMPREC/WORDSYNC/MSBSYNC/FAST |
| node0195 | USED - DSKSYNC: WORDSYNC gates transfer until match, resync every match, INTREQ bit 12 INDEPENDENT of WORDSYNC, $4489 |
| node0196 | USED - the three interrupts: DSKSYN lvl5 bit12, DSKBLK lvl1 bit1, INDEX via 8520 FLAG |
| node01A3 | CONSULTED - front matter/untitled node |
| node01A8 | CONSULTED - front matter/untitled node |
| node01A9 | CONSULTED - front matter/untitled node |
| node01AA | CONSULTED - front matter/untitled node |
| node01AB | CONSULTED - front matter/untitled node |
| node01AC | CONSULTED - example listing, no disk-register content beyond ch.8 |
| node01B4 | CONSULTED, irrelevant - glossary entry |
| node0212 | CONSULTED, irrelevant - glossary entry |
| node0226 | CONSULTED, irrelevant - glossary entry |
| node023D | CONSULTED - front matter/untitled node |
| node023E | CONSULTED - front matter/untitled node |
| node023F | CONSULTED - front matter/untitled node |
| node0245 | CONSULTED, irrelevant - index page |
| node0248 | CONSULTED, irrelevant - index page |
| node0253 | CONSULTED, irrelevant - index page |
| node0254 | CONSULTED, irrelevant - index page |
| node025F | CONSULTED, irrelevant - index page |
| node0261 | CONSULTED, irrelevant - index page |
| node0263 | CONSULTED, irrelevant - index page |
| node0266 | CONSULTED, irrelevant - index page |
| node026D | CONSULTED, irrelevant - index page |
| node0272 | CONSULTED, irrelevant - index page |
| node027C | CONSULTED, irrelevant - index page |
| node027F | CONSULTED, irrelevant - index page |
| node0280 | CONSULTED, irrelevant - index page |
| node0285 | CONSULTED, irrelevant - index page |
| node0288 | CONSULTED, irrelevant - index page |
| node029D | CONSULTED - front matter/untitled node |
| node02AB | CONSULTED - front matter/untitled node |
## Findings

- **F-DK1 — the register roster** (node018D + App A): DSKPTH/PTL
  $020/$022 (composing 18-bit pointer, A column — the BPLxPT
  shape); DSKLEN $024 (W: DMAEN bit 15, WRITE bit 14, LENGTH bits
  13-0); DSKDAT $026 W / **DSKDATR $008 "ER" — an EARLY-READ dummy
  address, a register CLASS the decode table has not met before — **SOURCED at rev 3: node0060's ER legend (B-8), quoted in the ADR; CC-27 is a modelled divergence from that statement, not an unsourced convention**;
  DSKBYTR $01A R (DSKBYT 15 cleared-on-read, DMAON 14 = DSKLEN.
  DMAEN & DMACON.DSKEN & DMACON.DMAEN — node0193's three-way AND;
  **node0030 prints a TWO-WAY mirror omitting DSKEN — SRC-7, the
  chapter table wins (m-18: the conflict noted here too)**,
  DISKWRITE 13, WORDEQUAL 12 "true only while the input stream
  matches", DATA 7-0); DSKSYNC $07E (typically $4489); ADKCON's
  disk bits (stored since R0413): PRECOMP 14-13, MFMPREC 12,
  WORDSYNC 10, MSBSYNC 9, FAST 8. Plus the two CIA ports
  (CIAAPRA sensing, CIABPRB select/step/motor — modeled CIAs,
  drive-side wiring is this release's scope decision).
- **F-DK2 — THE DOUBLE-WRITE ARMING** (node0192, the manual's own
  five-step sequence): DMACON.DSKEN on; DSKLEN := $4000 (force
  off); DSKLEN := value; DSKLEN := value AGAIN (starts); after
  completion DSKLEN := $4000. "The DMAEN bit in the DSKLEN
  register must be turned on twice in order to actually enable the
  disk DMA hardware" — an anti-accident interlock, a genuinely new
  register-arming pattern (one write is not enough; the model
  needs the armed-once state).
- **F-DK3 — the transfer**: per word, LENGTH decrements, pointer
  increments; at 0 the transfer stops and **DSKBLK (INTREQ bit 1,
  LEVEL 1)** fires (node0031: "when the DMA data is finished
  (length=0) it causes a disk block interrupt"). Slots: the fixed
  grid's THREE disk slots $07/$09/$0B (R0414's corrected anchors —
  their first consumer).
- **F-DK4 — DSKSYNC/WORDSYNC** (node0195): with ADKCON.WORDSYNC,
  no data transfers until the input stream matches DSKSYNC; DMA
  starts with the FOLLOWING word; the controller RESYNCS on every
  match during a read. **INTREQ bit 12 (DSKSYN, level 5) is set on
  match INDEPENDENT of WORDSYNC.**
- **F-DK5 — the two DOCUMENTED hardware bugs** (node0192, the
  manual's own words): the last three bits written to disk are
  lost; the last word of a read DMA may not come in. Historical
  Fidelity says these are FEATURES to model (or disclose), not
  defects to fix — a Gate 1 decision each.
- **F-DK6 — the interrupt set** (node0196/016D): DSKBLK lvl 1
  bit 1; DSKSYN lvl 5 bit 12 (both in the R0407 backbone,
  unconsumed until now); INDEX via the 8520 FLAG pin — **FLAG is
  on the CIA deferred list (R0405) and stays there**: the INDEX
  interrupt is named on this release's deferral list with the CIA
  FLAG work as its trigger.
- **F-DK7 — the MEDIUM question (the scope decision handed to
  Gate 1).** The controller reads an input STREAM from a drive
  selected/stepped via CIA ports. No drive or medium model exists,
  and the deferred "virtual ADF/SD storage layer" row (2026-08-27,
  trigger "first genuine need") is only PARTIALLY fired here: the
  DMA mechanics need a test-injectable bit stream (the bench
  posture — the storage-view precedent), NOT an ADF file layer.
  The honest slice: model the CONTROLLER (registers, arming, DMA
  engine, sync, interrupts) against an injectable stream +
  absent-drive posture (no stream → DMA waits, DSKBYTR empty);
  the ADF/medium layer keeps its trigger for the DiagROM/vAmigaTS/
  Historical-Boot era (R0415's findings), where real disk images
  first exist.
- **F-DK8 — write DMA** (DSKLEN.WRITE): RAM → disk via DSKDAT;
  with no medium, the written stream is observable as state (the
  I-6/LACE stored-not-consumed shape) or via the bench stream —
  Gate 1 decides the write-side observable.

- **F-DK9 (rev 2, the attempt-1 record repairs):** (m-3) the ch. 8
  image-only figures, named and dispositioned individually:
  node02E4 = 8-1 (controller plug/connector), node02E5 = 8-3
  (joystick counter), node02E6 = 8-5 (paddle charge), node02E7 =
  8-6 (potentiometer circuit), node02E8 = 8-10 (A1000 keyboard
  matrix) — NONE is a disk figure; the disk figures 8-7/8-8/8-9
  are ASCII inside node018E, deferred on the manual's own warning.
  (m-4) the RKM's disk content is the Disk Resource and Trackdisk
  Device — software layers, out of a controller model's scope.
  (m-5) the alias sweeps run at attempt 1 (DMAON, WORDEQUAL,
  PRECOMP, MSBSYNC, 4489, floppy, diskette, DSKBLK, DSKSYN,
  "index sensor", 8520, nybble) add nothing on-topic — recorded so
  the next reviewer need not re-run them. (m-6) node0196 spells
  "DSKSYNC (level 5, INTREQ bit 12)"; node016D spells "DSKSYN" —
  the register is DSKSYNC, the INTREQ bit's mnemonic DSKSYN.
  (M-5→CC-26) the overrun policy: the single-word buffer
  OVERWRITES on a new arrival — data loss, matching the hardware's
  own overrun reality in shape, disclosed as convention.

## Scope handed to Gate 1

The disk controller as Paula-side machinery on the three fixed
slots: the register set (F-DK1, including the EARLY-READ class
question for DSKDATR), the double-write arming state (F-DK2), the
word-transfer engine with LENGTH/pointer (F-DK3), WORDSYNC/resync
and the independent DSKSYN interrupt (F-DK4), DSKBLK, the
absent-drive/bench-stream posture (F-DK7), the two documented
hardware bugs as Gate 1 decisions (F-DK5). NOT this release: the
INDEX interrupt (FLAG-gated, deferred), the drive-mechanics timing
diagrams (the manual itself warns against depending on them), the
ADF layer (trigger intact), GCR specifics beyond the stored ADKCON
bits. NEW ADR (ADR-0031); Gate 2 independent review before freeze;
Gate 3 escalation per rule 13 (a new engine on the fixed slots +
a new register-arming pattern + a new decode class).
