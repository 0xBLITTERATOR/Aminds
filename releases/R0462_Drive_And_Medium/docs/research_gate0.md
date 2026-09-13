# R0462 — Gate 0 Research Record: the drive and the medium

**Under `docs/guides/GATE0_RESEARCH_PROTOCOL.md`.** Model and effort in
force: Opus 5, the session's own model, read from the settings actually
in force (`.claude/settings.json`: a `permissions` block and no model
pin; `~/.claude/settings.json`: no `effortLevel` key). No subagent was
invoked for this research.

**The question.** What must exist between today's complete Paula-side
disk controller (R0416, ADR-0031; R0452, ADR-0055) and *Kickstart 1.3
loading Workbench 1.3 from a disk image* — and which of it the Authorized
Technical Ground Truth actually specifies.

**The headline, stated first.** Almost all of it is specified by
**primary** sources the project already admits — the AHRM and the ROM
Kernel Reference Manuals — so, unlike R0463, this release needs **no new
source family for its main body of work**. Two things are not specified
anywhere consulted, and one of them is decisive: **the algorithm of the
sector header and data checksums** (G1), which trackdisk checks and
rejects on. That produces a decision for Francesco, below.

Evidence files, each pinned by sha256: `sources/ahrm_disk_nodes.txt`,
`sources/rkrm_devices_disk_format_and_trackdisk.txt`,
`sources/adf_bootblock_desk_check.txt`.

---

## A-i — the sweeps

### The AHRM (primary)

The project's local corpus (`Hardware_Manual_guide`, from
`http://amigadev.elowar.com/read/ADCD_2.1/`, the corpus earlier records
cite by node). **Title sweep** for *disk*, *floppy*, *drive*: 27 nodes,
listed in full in `sources/ahrm_disk_nodes.txt`. **Term sweeps** over all
node HTML:

| term | nodes | term | nodes |
|---|---|---|---|
| `MFM` | 9 | `4489` | 1 (node0195) |
| `sector` | 3 | `11 sectors` / `eleven sectors` | 2 (node0004, node0006) |
| `index pulse` | 2 (node018F, node0117) | `step rate` / `step pulse` | 1 (node018F) |
| `settle` | 1 (node018F) | `trackdisk` | 4 |
| `checksum` | 2 (node0192 usage, node0177 keyboard) | `precomp` | 3 |
| `clock bit` | **0** | `sync word` | **0** |
| `gap` | **0** | `rpm` | **0** |
| `revolution` | 4 | `bit cell` | 1 (node0194) |

### The ROM Kernel Reference Manuals (primary)

- **RKRM: Devices** — **the complete Trackdisk Device chapter, all 32
  nodes node00DC–node00FB**, fetched and pinned (a first pass went only
  one link deep and was widened before this record was committed) — and
  **Appendix C, "Floppy Boot Process and Physical Layout"** (node015A, with node015B "Commodore-Amiga
  Disk Format" and node015C "MFM Track Encoding").
- **RKRM: Includes and Autodocs** (2.04, V37.4) — `devices/trackdisk.h`,
  `devices/bootblock.h`, `trackdisk.doc`, and the `dos` directory's
  headers (`filehandler.h`, `dosextens.h`).
- **RKRM: Libraries** — the top-level index and the first-level node of
  every appendix (Linker Libraries, BOOPSI Reference, Example Library,
  Troubleshooting, Release 2 Compatibility, Sample Startup Code): **no**
  disk-format, sector, MFM or checksum content. Appendix sub-nodes below
  the first level were not fetched; none of those appendices is about
  storage, which is why the search stopped there — stated so the depth
  is not overclaimed.

### Outside §4.3.1, consulted for completeness

- **AmigaMail Vol. 2**, the AmigaDOS section — 13 articles, searched for
  checksum, sector, MFM, trackdisk, root block, boot block, gap, rpm: one
  article ("Packet Level I/O under Release 2") mentions trackdisk three
  times; **none** describes the disk format or any checksum.

## A-ii — dispositions

**AHRM, USED** (read in full, quoted in the evidence file): node0004,
node0006 (geometry); node018C (controller overview); node018E (timing
diagrams); node018F (Table 8-5, the drive lines and mechanics); node0192
(DSKLEN, the full-track reading method and the two hardware bugs);
node0194 (ADKCON, MFM rule, bit cell); node0195 (DSKSYNC, `$4489`);
node0110 and node01AA (connector-level semantics of every drive line).
**CONSULTED, already dispositioned by R0416 for the controller and not
re-opened:** node018D, node0190, node0191, node0193, node0196, node016D.
**CONSULTED, out of scope:** node00FB, node00FC, node010F, node0111,
node0112, node0114–0116, node01A8, node01A9, node01AB (external drives,
SCSI, power, identification — ADR-0055 D1 keeps DF0 only); node0261
(index); node0298 (the title matched *drive* — bus drive and
termination, unrelated to disks).

**RKRM Devices, USED:** node015A, node015B, node015C (Appendix C);
node00DE (the sector label: *"Each sector has 16 bytes of descriptive
data space … the trackdisk device does not interpret this data"*);
node00DF (geometry and byte-offset addressing); node00E8 (track-buffer
flushing); node00E9 (`TRACK_SIZE`); node00F7 (raw read, and the caveat
on the encoding); node00F9 (index-to-data delay and bit timing); node00FA
(the error table). **CONSULTED — command interface, no format content:**
node00DC, 00DD, 00E0, 00E1, 00E2, 00E3, 00E4, 00E5, 00E6, 00E7, 00EA,
00EB, 00EC, 00ED, 00EE, 00EF, 00F0, 00F1, 00F2, 00F3, 00F4, 00F5, 00F6,
00F8, 00FB. **Outside the chapter, reached by navigation:** node00DB (the
Input Device chapter), node019C (the Track_Copy.c example). **Includes, USED:** `trackdisk.h`,
`bootblock.h`. **CONSULTED:** `filehandler.h` (DosEnvec geometry fields),
`dosextens.h` (`ST_ROOT`, `ST_USERDIR`, `ST_FILE`) — no checksum or
on-disk block layout.

---

## Findings

### F-DM1 — The drive, from primary sources

AHRM Table 8-5 (node018F), with node0110 and node01AA agreeing at the
connector:

- **`DSKCHANGE*` is a latch**: *"The signal goes low whenever a disk is
  removed. It remains low until a disk is inserted AND a step pulse is
  received."* node0110: *"Flop is reset when drive is selected and the
  head stepped, but only if a disk is installed."* — this is what retires
  ADR-0055's constant.
- **`DSKTRACK0*`** low over track 0; *"Software must not attempt to step
  outwards when this signal is active."*
- **`DSKRDY*`** *"only valid when the motor is ON"*.
- **`DSKMOTOR*`** latched per drive *"at the time its select signal turns
  on"*; after motor-on, wait *"one half second (500ms), or for the
  DSKRDY* line to go low"*.
- **`DSKSIDE`** stable 100 µs before writing; 1.3 ms after writing before
  switching.
- **`DSKSTEP*`** next track *"within 3 milliseconds"*; *"When reversing
  directions, a minimum of 18 milliseconds delay is required … Settle
  time for Amiga drives is specified at 15 milliseconds."*
- **`DSKINDEX*`** on CIA-B FLAG, *"Can be used to create a level 6
  interrupt"*; node01AA: pulsed *"once for each revolution of its motor"*.

node018E warns that its timing figures are a Chinon drive's and that
applications should not rely on them. The model therefore takes Table
8-5's stated bounds, not the figure.

### F-DM2 — The MFM rule, from two primary sources that agree

AHRM node0194 and RKRM node015C give the identical table: `1 → 01`,
`0 → 10` after a 0, `0 → 00` after a 1; raw MFM *"twice as large as the
unencoded data"*. ADKCON `FAST` = *"two microseconds per bit cell (usually
MFM)"*.

### F-DM3 — The sync mark, from two primary sources that agree

AHRM node0195: *"Typically the DSKSYNC will be set to the magic MFM sync
mark value, $4489."* RKRM node015B: two bytes of `A1*`, *"MFM encoded A1
without a clock pulse (MFM = $4489 each)"*.

### F-DM4 — The sector layout (RKRM node015B, primary)

Per track: *"Nulls written as a gap, then 11 or 22 sectors of data. No
gaps written between sectors."* Per sector, pre-encoding: two bytes of
`00` (MFM `$AAAA` each); two bytes of `A1*` (MFM `$4489` each); a format
byte (*"Amiga 1.0 format = $FF"*), track number, sector number, *"sectors
until end of write"* — the four *"treated as one longword"*; 16 bytes of
OS recovery information (the label, *"treated as a block"*); four bytes
of header checksum and four of data-area checksum (*"treated as a
longword"* each); 512 bytes of data (*"treated as a block"*). The node
gives the *sectors until end of write* semantics with a worked example
(a first write numbers them 11, 10 … 1 from the gap).

### F-DM5 — Odd and even bits (RKRM node015C, primary)

*"When the data is encoded, the odd bits are encoded first, then the even
bits of the block … Make a block of bytes formed from all odd bits of the
block, encode as MFM. Make a block of bytes formed from all even bits of
the block, encode as MFM. Even bits are shifted left one bit position
before being encoded."* The per-block granularity is given explicitly
(the 4-byte header longword, the 16-byte label, each checksum longword,
the 512-byte data). **The last sentence's exact bit-numbering is a reading
the ADR must state and the host test must pin**, not a fact to paraphrase.

### F-DM6 — Geometry, from two primary sources that agree

AHRM node0006: *"80 track, double sided, and formatted as 11 sectors per
track, 512 bytes per sector."* `trackdisk.h`: `NUMSECS 11`,
`TD_SECTOR 512`, `TD_LABELSIZE 16` (`NUMCYLS 80` present but commented
out). A third, RKRM Devices node00DF: *"tracks that are NUMSECS (11)
sectors of TD_SECTOR (512) usable data bytes plus TD_LABELSIZE (16) bytes
of label area. There are usually 2 tracks per cylinder (2 heads) and 80
cylinders per disk."* Hence the DD image size 80 × 2 × 11 × 512 =
**901,120** bytes.

### F-DM7 — What trackdisk checks, and therefore what a synthesized track must satisfy

RKRM node00FA: `TDERR_NoSecHdr` (21, *"Could not find sector header"*),
`TDERR_BadSecPreamble` (22), `TDERR_BadSecID` (23), **`TDERR_BadHdrSum`
(24, *"Header field has bad checksum"*)**, **`TDERR_BadSecSum` (25,
*"Sector data field has bad checksum"*)**, `TDERR_TooFewSecs` (26,
*"Incorrect number of sectors on track"*), `TDERR_BadSecHdr` (27). Every
field of F-DM4 has a named failure. **R0449's Gate 0 experiment (d) —
syntactically valid words that completed their DMA and still left
Kickstart parked — is explained by exactly this table.**

### F-DM8 — How the real software reads (primary), and what it tolerates

AHRM node0192: *"The recommended method of reading from the disk is to
read an entire track into a buffer and then search for the sector(s) that
you want."*
RKRM node015B: *"The Amiga does a full track read starting at a random
position on the track and going for slightly more than a full track read
to assure that all data gets into the buffer"*, then realigns on the
*sectors until end of write* values. node0192 also records the hardware
bugs (last three written bits lost; a read may deliver one word fewer),
already carried by R0416 as recorded-not-modelled.

**Writes arrive a track at a time.** RKRM node00DF: *"all I/O to the disk
is done a track at a time"*; node00E8: trackdisk *"does not write data
sectors unless it is necessary (you request that a different track be
used) or until the user requests that an update be performed."* So the
guest's writes the drive layer must decode are whole tracks, flushed on a
track change or an update.

**Bit timing, from two primary sources that agree.** RKRM node00F9:
*"At 4 microsecs/bit"*, with a delay of *"135-200 microseconds"* between
the index pulse and the first bits, of which *"66 microsecs for one
horizontal line delay (remember that disk I/O is synchronized with
Agnus' display fetches)"*. Four microseconds per data bit is two per MFM
cell, AHRM ADKCON's `FAST` figure.

### F-DM9 — The boot block, and a desk verification on the real image

RKRM node015A: the first two sectors are the boot block; *"The type must
be BBID_DOS; the checksum must be correct (an additive carry wraparound
sum of 0xffffffff)."* `bootblock.h`: `BOOTSECTS 2`, `BBNAME_DOS
0x444F5300`.

**Checked at the desk on `~/Amiga_Floppy/Wb13_1.adf`, read in place and
never copied into the tree** (`sources/adf_bootblock_desk_check.txt`):
the file is 901,120 bytes; its first four bytes are `BBNAME_DOS`; the
end-around-carry sum of its first 256 big-endian longwords is **exactly
`0xFFFFFFFF`**. So the file's first 1024 bytes are the disk's first two
sectors, in order — the RKRM's rule holds on real Commodore data, and an
ADF that reordered or offset its sectors could not have passed.

### F-DM10 — The edition gap, weighed (B-i)

The RKRMs available are the Release 2 edition. The Devices Preface: *"It
has been updated for Release 2 (Kickstart V36 and up) … however, most of
the material and example programs are also compatible with version
1.3."* The target is Kickstart 1.3. **For this release's content the gap
is bounded by the sources themselves:** Appendix C dates the per-sector
format byte to *"Amiga 1.0 format"*; the geometry is confirmed
independently by the AHRM; and the boot-block rule is confirmed on a 1.3
disk by F-DM9. It is recorded here, not assumed away, and any Release-2
behaviour of trackdisk *commands* (not the format) is outside what this
release models. RKRM node00F7 adds its own caution: *"the MFM encoding
scheme used by the higher level trackdisk routines may change without
notice."* That is a warning against relying on the format across
versions; for a machine pinned to Kickstart 1.3 it makes F-DM9's check
on a 1.3 disk, and Kickstart's own acceptance of a track (below), more
important rather than less.

---

## The gaps (A-v — stated as searches, not as silences)

### G1 — The sector checksum algorithm. **Decisive.**

node015B names *"four bytes of header checksum"* and *"four bytes of
data-area checksum"* and does not define either. The word `checksum` was
searched across: the whole AHRM corpus (node0192 uses it of a loader,
node0177 of the keyboard); **all 32 nodes of the RKRM Devices trackdisk
chapter**, where it occurs only in node00FA's error table, and Appendix C
(defined only for the boot block, node015A); the Includes'
`devices` and `dos` headers; the RKRM Libraries appendices; AmigaMail's
AmigaDOS articles. **No source consulted defines how either sector
checksum is computed**, and F-DM7 shows trackdisk rejects a sector whose
checksum is wrong. A track cannot be synthesised from the primary sources
alone.

### G2 — Rotation speed, track length in bit cells, and gap length

`rpm`: 0 AHRM hits, and 0 in all 32 RKRM trackdisk nodes. `gap`: 0 AHRM
hits, 0 in the chapter; Appendix C *"Nulls written as a gap"* with no
length. The only stated timing is ADKCON's two microseconds per
bit cell. The track's length in cells follows from the rotation speed,
which **no source consulted states**. F-DM8's *"slightly more than a
full track"* read suggests tolerance, but that is an inference for the
ADR to examine, not a finding.

### G3 — The MFM clock bit at block boundaries

F-DM2's rule makes each clock bit depend on the preceding data bit.
Whether that preceding bit carries across the boundary between an odd
block and its even block, and between successive fields, is **not stated**
in node0194 or node015C.

### G4 — The ADF container beyond block 0

ADF is an emulator convention, not a Commodore format, and no §4.3.1
source describes the *file*. **But the primary sources describe the byte
stream it matches.** RKRM node00DF: *"you give the device an offset into
the disk in the number of bytes from the start of the disk"*; node00E9
and node00F7 address a track as `io_Offset = TRACK_SIZE * track` with
`#define TRACK_SIZE ((LONG) (NUMSECS * TD_SECTOR))`. So trackdisk's own
logical view of a disk is a contiguous byte stream of 11 × 512 bytes per
track, which is exactly the ADF's shape, and F-DM9 confirms its first two
sectors on the real image. **What remains a hypothesis is narrower**: that
the ADF is that logical stream in order, and that "track" numbers the two
heads of each cylinder in turn (node00DF: *"2 tracks per cylinder (2
heads)"*; *"Think Tracks not Cylinders"*) — the side order within a
cylinder is a reading, not a statement.

---

## The decision this produces, and whose it is

G1 blocks the release; G2–G4 are hypotheses a design can carry. **Where
the checksum algorithm may come from is Francesco's decision**, of the
same kind as the source questions in ADR-0059:

- **(a) Extend the WinUAE/vAmiga ruling to disk-format questions.** It
  currently admits their source as hypothesis-grade evidence *for chipset
  behaviour* only (ADR-0027 A1.6(2)). A disk-format checksum is a
  software-format question, so using them today would repeat R0463's B-4
  — a class used outside its ruling. Extended explicitly, they would
  supply G1–G4 as **hypotheses**, pinned by commit, never code donors.
- **(b) Admit an AmigaDOS reference** that documents the on-disk format.
  None has been obtained, and none is named here as containing G1 until
  it has been read.
- **(c) Derive the algorithm from Kickstart 1.3's own trackdisk code.**
  The evidence class Francesco admitted for original Commodore software
  is its **observed behaviour, gross outcome only** — not reading its
  code. This option would be a new class, and is named so it is not
  taken silently.

**Whichever source supplies the hypothesis, the confirmation is the
same and is already admitted:** Kickstart 1.3's trackdisk either accepts
a synthesised track or reports F-DM7's errors, and *booting Workbench*
is the gross outcome. On the host model first — the R0449 dry-run
instrument already runs Kickstart to the insert-disk hand — and then on
the board.

**Recommendation: (a), confirmed by that outcome.** It extends a ruling
Francesco already made on the terms he already fixed, it is the smallest
new admission, and G1 would not become an architectural dependency until
Kickstart has accepted a track built on it (§4.3.1).

---

## Scope handed to the ADR

- **The drive mechanism** (F-DM1): motor latch per select, step with
  direction and the Table 8-5 bounds, side, head position, track 0.
- **Faithful sense lines**: the `CHNG*` latch, `TK0*`, `RDY*` with the
  motor — retiring conventions C-DK1 and C-DK2. `WPRO*` stays 1: the
  medium is persistent (ADR-0059 D5).
- **The index pulse** on CIA-B FLAG, once per revolution.
- **Track synthesis** from the image (F-DM4/5, G1–G3 as named
  hypotheses), and **decoding** of the guest's written MFM back into
  sectors, which persistence requires.
- **Word pacing** at the controller's rate (two microseconds per bit
  cell — one 16-bit word per 32 µs), the controller's seam
  `am_chipset_disk_input` / `_output` occupied at last.
- **Swapping** through ADR-0059's stop point (C-SW1).
- **The HAL storage interface** (ADR-0059 D9) as this release's source of
  image bytes, and its host implementation for this release's tests.

## Handling constraint

`Wb13_1.adf` is Commodore software, treated exactly as the Kickstart ROM:
**never committed, never copied into the tree, never pushed inside an
image.** The evidence file records its size, its sha256, the four-byte
format identifier and the result of the checksum — no content bytes.

---

## Addendum, 2026-09-13: G1, G2a, G3 and G4 from WinUAE and vAmiga

**Admission.** ADR-0060 S6, ratified 2026-09-13, extends the WinUAE and
vAmiga source-code admission to the Amiga disk's on-disk format. When asked,
Francesco also placed the gap and the track length in bit cells inside it
(*"Gap e traccia dentro"*): that is **G2a**. **G2b**, rotation speed, is not
admitted.

**Evidence.** Everything below is hypothesis grade, quoted only, at pinned
commits: `sources/emulator_disk_format_g1_g2a_g3_g4.txt`. The pins are
WinUAE 5.0.0 `975a167c…`, WinUAE master `d9a702b5…` (the quoted functions
are unchanged) and vAmiga `db1d4e5a…`. The research was done by a subagent
(Opus). The session re-read the G1, G3, G2a and G4 quotations at their
lines before committing.

| gap | finding | the two emulators |
|---|---|---|
| **G1** | Take each decoded big-endian longword L. Split it into an odd half `(L>>1) & $55555555` and an even half `L & $55555555`. **Header checksum** = XOR of both halves of 5 longwords: the format/track/sector/sectors-to-gap longword and the 4 label longwords. **Data checksum** = XOR of both halves of the 128 data longwords. Sync and `$AAAA` bytes are excluded. | **Agree.** WinUAE also *checks* both checksums (`disk.cpp:2586-2639`). vAmiga has no checker. |
| **G3** | Clock bits are computed over the continuous stream: a clock bit is 1 only between two 0 data bits. The rule carries across odd/even halves, fields, the sync→header boundary and sector→sector boundaries. | **Agree in effect**, though implemented differently: WinUAE per word, vAmiga per byte with boundary rectification. |
| **G4** | ADF offset = `(2·cyl + head)·11·512 + sector·512`. The header fields are `$FF`, track = `2·cyl + head`, sector, and `11 − sector`. The label is zero. | **Agree.** Side polarity agrees too, but which physical head is side 0 remains a drive question. |
| **G2a** | **WinUAE:** a PAL track of 6,334 words (101,344 cells), with a gap of 350 words (5,600 cells) of `$AAAA` *before* sector 0. The index is at buffer position 0. **vAmiga:** an ADF track of exactly 11 × 1,088 bytes (95,744 cells) with **no gap**; the index fires at sector 0. | **Disagree.** WinUAE's length is also derived from 300 RPM and 7 colour clocks per bit (`disk.cpp:74-77`), which is G2b. |

**Weighing (family B).**

- **The emulators are not independent sources.** Their G1, G3 and G4 rules
  are identical in effect, and neither cites a document. That is one
  hypothesis, not two votes (B-iii).
- **WinUAE's G1 checker is the stronger support.** It rejects sectors on
  checksum, and its ADF write-back has to decode tracks written by
  Kickstart itself. That is still only a reason to trust it, not an
  observation of hardware.
- **On G2a the primary source decides existence, not length.** RKRM
  node015B (*"Nulls written as a gap"*) says a gap exists, which weighs
  against vAmiga's zero-gap layout. The length stays open. WinUAE's figure
  cannot be taken without a G2b value, and G2b is outside the admission.
- **Known limits of this search.** vAmiga's history before 2026-08-23
  (`AmigaEncoder.cpp` was merged from another codebase that day) was not
  searched for dissent. WinUAE's comment gives `12688` where its `#define`
  says `12668`.

**Consistency check, not a confirmation.** A script written from the prose
algorithm, not from emulator code, read `Wb13_1.adf` in place and printed no
content bytes. On track 0, sector 0:

- the file is 901,120 bytes and the algorithm is well defined on it;
- the header checksum is `$00000004`, derived from the track and sector
  numbers only;
- the data checksum is non-zero with no bits outside `$55555555`;
- the checker form of the data checksum XORs to zero.

**What discharges each hypothesis.** The same acceptance test serves all of
them: Kickstart 1.3, on the host model, reads a synthesised track. The
failure it would report points to the gap:

| trackdisk error | code | points to |
|---|---|---|
| `TDERR_BadHdrSum` | 24 | G1 (header) |
| `TDERR_BadSecSum` | 25 | G1 (data) |
| sync or preamble errors | 21, 22 | G3 |
| `TDERR_BadSecID` | 23 | G4 |
| `TDERR_BadSecHdr` | 27 | G4 |
| `TDERR_TooFewSecs` | 26 | G2a |

After the host test, Workbench must boot on the board.

**What this leaves for R0462's ADR.**

- G1, G3 and G4 are specified as hypotheses.
- G2a needs a chosen gap length and position: WinUAE's layout, or a length
  derived otherwise. WinUAE's number rests on a rotation speed.
- **G2b was put to Francesco and admitted the same day** (*"Ammetti WinUAE/vAmiga"*): the
  ADR may take WinUAE's 300 RPM and the track and gap it derives from it,
  as hypotheses discharged by the acceptance test above. The G2b lines in
  the evidence file, marked NOT ADMITTED when written, are admitted from
  that decision on.

---

## Addendum 2, 2026-09-13: G5 — how Paula holds disk words between the serializer and the DMA slots

**Why this addendum exists.** The ADR-0061 draft found that the shipped
controller cannot sustain the drive rate G2b admits. The code overwrites a
one-word buffer (`am_chipset.c:3155-3161`, CC-26) and moves words only at
the slots `$07`/`$09`/`$0B` (`am_chipset.c:5506-5510`). One word per 112 CCK
arrives against three slots within 5 CCK per 227-CCK line. A script of
those rules loses 48.9 % of read words and 65.5 % of write words; the
session re-ran it.

**Evidence.** `sources/paula_disk_data_path_g5.txt`, sha256 `9b8f6172…`.
- The research was done by `gate-deep-investigation`, **on Fable**, because
  the Opus quota is exhausted until 2026-09-15. This is a rule-14 deviation.
- The session re-read the key quotations at their sources before
  committing: WinUAE `disk.cpp:129` `fifo[3]`; vAmiga `DiskController.cpp:386`
  `if (!fifoHasWord()) return;` at each slot; AHRM node023E pin 18 *"DMAL
  Request audio/disk DMA I"*.

**What the primary sources establish, by arithmetic on primary statements
and not by hypothesis:**
- **The rate.** At 2 µs per cell a word completes every 32 µs. node012B
  gives *"3 cycles for disk DMA"* per line, and node018C says a whole track
  is DMA'd in one revolution.
- **The drive cannot be paced.** It has no handshake line (node0110,
  node01AA), and DMAL is an input to Agnus: Paula requests (node023E).
- **Therefore**, Paula holds **at least two words** between the serializer
  and the slots, and **flow control is Paula's**. This rules out the draft's
  D4.2 options (b) and (c).
- **Not stated anywhere:** the exact depth, the request sampling, or the
  write-side DSKBLK instant.

**What both emulators model** (hypothesis grade, ADR-0027 A1.6(2), at the
project's pins):
- **A 3-word FIFO**, slot-bound to the three disk slots.
- **Read side:** a slot moves a word only if one is queued.
- **Write side:** a slot fetches a RAM word only if the FIFO has room, and
  the serializer takes words at the drive's cadence.
- **DSKBYTR** is fed from the serializer, independently of the FIFO.
- **These are not two independent sources.** Neither cites a document, so
  they count as one hypothesis, not two votes (B-iii).

**Dissents, recorded:**

| topic | WinUAE | vAmiga |
|---|---|---|
| request sampling | once per line | live per slot |
| FIFO overflow | stalls rotation (an emulator device) | drops the oldest word |
| write-side DSKBLK | at the serializer's take of the last word | at the last RAM fetch |

WinUAE master also differs from 5.0.0 in two places: it models the "last
word may not come in" FIFO race, and it inhibits WORDSYNC while writing.

**Hypotheses handed to ADR-0061**, each discharged by Kickstart 1.3 reading
and writing synthesised tracks on the host model with no lost word, and by
trackdisk errors otherwise:

| id | hypothesis |
|---|---|
| **H-G5.1** | FIFO depth 3. The primary floor is 2. |
| **H-G5.2** | Flow control in the controller, sampled live at each slot. WinUAE's snapshot sampling is recorded as the dissent. |
| **H-G5.3** | Overflow policy is a disclosure convention: the case is unreachable at depth 3 at the admitted rate. |
| **H-G5.4** | DSKBLK on read fires when the last word is written to RAM. On write it is open; recommended: at the serializer's take of the last word. The track decode waits for the FIFO to drain. |
| **H-G5.5** | DSKBYTR stays fed from the serializer. |

**What this amends, through ADR-0061** (ADR-0031 is ratified):
- ADR-0031 **D1, D3, D4, D8** and **CC-26**.
- **CC-27** gains a recorded dissent.
- **D5 bug 2** gains WinUAE master's race as a dissent.
- No new component or seam.
