# R0529 Gate 0 research record — the disk swap as an event in Amiga time (R-IC-SWAPTIME, R-IC-DISKPC)

Model in force for this step: **Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). Date 2026-10-04. Research only: no `src/`, `include/`, `tools/`, `tests/`, `docs/adr/`, Manifest or Roadmap edit; `reference/` untouched; nothing committed. Tree: HEAD `039fb8b3`; `git diff 1a040dfa HEAD -- src include tools` is empty, so `src/`, `include/` and `tools/` are R0525's frozen `1a040dfa`, from which `build-r0525/libaminds_machine.a` (sha256 `2bff996e87c51b35…`) was built and against which every experiment below ran.

Every `file:line` was opened in this session. Inferences are marked **[inferred]**. Quotations were checked mechanically against the fetched node text (`docs/gate0_scratch/check_quotes.py`, S11). Three scratch experiments are disclosed (`docs/gate0_scratch/`, logs in `logs/r0529_*`): **X1** (the drive model, hashes of two synthetic diskettes), **X2** (Kickstart 1.3's own trackdisk, in Amiga time), **X3** (Kickstart 1.3 as the guest of a swap, hashes and sector positions only). No Kickstart or ADF byte was printed or copied; the ROM and `Bubble Bobble.adf` were read **in place**, `Wb13_1.adf` was **copied to the scratchpad** (the scratch image X3 writes through R0462's `adf_startup_edit.py`, the method of R0462 Gate 4), and nothing under `/home/francesco/Amiga_*` was written.

Input identities (sha256, first 16 hex): Kickstart 1.3 rev 34.005 `ee05862d8102a084`; `Wb13_1.adf` `921ccb7e662e0c28`; `Bubble Bobble.adf` `782971fe0598be3e` (the hash R0522's note records for it).

---

## S1 — Sources, sweeps and their dispositions (GATE0_RESEARCH_PROTOCOL, Family A and B)

### S1.1 What the corpus is

| corpus | where | nodes | pin |
|---|---|---|---|
| **AHRM** (Hardware Reference Manual, ADCD 2.1 rendering — admitted by Francesco 2026-09-21) | `/home/francesco/ahrm_adcd21/` (outside the repository; the R0462 record calls it `Hardware_Manual_guide`) | 745 | per-node sha256 of the local HTML in S1.4 |
| **RKRM Devices** (`Devices_Manual_guide`), **RKRM Libraries**, **Includes and Autodocs 2.x and 3.x**, **Amiga Mail Vol 2** | fetched 2026-10-04 from `http://amigadev.elowar.com/read/ADCD_2.1/` (the mirror R0462 used) | 776 + 1,559 + 1,467 + 1,643 + 538 = **5,983** (the site's file list; three nodes were retried and fetched) | the trackdisk chapter's pins equal R0462's (`rkrm_devices_disk_format_and_trackdisk.txt`: node00F0 `858863d1…`, node00F3 `d0b89ea7…`, node00EA `b2e88f0f…`, node00EC `3bbced02…`, node00FB `ff312fdd…` re-fetched and matching) |
| MC68000 PRM | not engaged: nothing here concerns an instruction | — | — |

**Edition (protocol B-i, as R0462 recorded it).** The RKRM Devices text is the Release 2 edition ("updated for Release 2 (Kickstart V36 and up) … most of the material and example programs are also compatible with version 1.3", R0462 `sources/rkrm_devices_disk_format_and_trackdisk.txt`). The machine's target is Kickstart 1.3. Every RKRM statement below that concerns the **change counter, `TD_CHANGESTATE`, notification** is cited as a statement of the V36+ API; the 1.3 ROM's own behaviour is what X2/X3 measure.

### S1.2 The sweeps (A-i; the whole corpus, never filtered by chapter)

`LC_ALL=C /bin/grep -a -l -i -E` over the HTML with tags stripped (`docs/gate0_scratch/corpus_sweep.sh`; counts in `corpus_sweep_counts.txt`; node lists in `corpus_sweep_S-*_nodes.txt`). The node **list** comes from the bare pattern; context was printed by a separate command (A-iv-quinquies).

| sweep | pattern | nodes | result |
|---|---|---|---|
| **S-A** | `disk.?change\|diskchange\|CHNG\|DSKCHANGE\|DISKINSERTED\|DISKREMOVED\|TD_CHANGE\|ADDCHANGEINT\|REMCHANGEINT` | **106** | dispositions in S1.3 |
| **S-B** | `(once\|every\|each\|per) (a )?second` — **a documented polling period for a disk change** | 50 | none is about a drive: a second pass over the nodes that also name trackdisk, floppy, diskette or disk change finds four (AHRM node0004: frames per second; `dos.library/Delay` ×3: 50 ticks per second): **consulted and irrelevant**. **No node states how often trackdisk, DOS or Intuition looks for a disk change.** |
| **S-C** | `polled\|polling\|poll ` | 16 | one is about disks: Devices node007E (Bootpoint Booting): *"The system floppy drives are polled for new disks."* — **no period**; the others (Copper, signals, Zorro III, lowlevel, card.resource, packets) are irrelevant |
| **S-D** | `safe to remove\|remove a disk\|removing a disk` | 10 | the one that matters: Devices node00E7 (S2.3); the rest are generic uses of the phrase |
| **S-E** | `DSKRDY\|RDY\*` | 16 | the AHRM disk and CIA nodes (S1.3) |

**The finding the record must state in A-v's form** (never "the sources do not say X" without what they say adjacent to X): the sources **do not state a detection period** for a disk change. What they state adjacent to it is: the **hardware latch** and when it clears (AHRM node018F, node0110, node01AA); the **software counter** that increments "each time the disk is inserted or removed" (RKRM node00F0); the **notification** by software interrupt "when a disk insert or remove occurs" (node00F4); that `ETD_UPDATE` "checks for diskchange" (Autodocs `CMD_UPDATE`, node0521); that the system floppy drives "are polled" at boot (node007E); and the **user's instruction** that a diskette may be removed only with the motor off (node00E7). **None carries a number of seconds or fields.** The interval therefore cannot be "derived from the documented detection period": there is none. S4 measures what Kickstart 1.3's own code does; S6 and the release document's Q2 say what that supports and what is Francesco's.

### S1.3 Dispositions (A-ii) — every node S-A returned (106) and every AHRM node of S-E

**Used (cited below):** AHRM node018F, node0110, node01AA, node0192, node0193; RKRM Devices node00DE, node00E2, node00E6, node00E7, node00EC, node00F0, node00F3, node00F4, node00FA; Autodocs 2.x node0521 (`CMD_UPDATE`), node0523, node0524, node0525, node005B (`devices/trackdisk.h`); Libraries node01E1 (IDCMP_DISKINSERTED/REMOVED); Devices node007E (S-C).

**Consulted and irrelevant** (one-line why, by group; the full list with titles is `corpus_sweep_S-A_nodes.txt`):

- AHRM CIA/connector nodes **00FB, 0114, 0117, 012E, 014A, 01A9, 025F** (and the S-E set 00F6, 00FE, 0102, 0103, 0104, 0111, 01AB, 02A2, 02C9): pin lists, the CIA port table, the index — they restate that `PA2` is `CHNG*` and `PA5` `RDY*` (node0117, node014A: "PA2.. CHNG* disk change*") and carry no timing or behaviour beyond node018F/0110/01AA. node0111: the identification mode (motor off, `RDY*` as an ID line), unused (C-DK2 stands).
- Devices **node0074** (SCSI), **node007D** (Bootblock Booting), **node00CE** (input event types), **node0134, node0155, node0157** (indexes), **node00DC, node00DD** (chapter headers), **node00E1, node00E8, node00E9, node00EB, node00F5, node00F7, node00F8** (read, update, format, status index, remove-handler, raw read/write: each repeats the `iotd_Count` rule or the API without a time), **node01FF, node0201** (the RAM device's `CMD_CHANGENUM` stubs).
- Includes 2.x **node0051, 0055, 00D4, 00D8, 00E4, 00E8, 0135, 0138** (input-event, intuition, workbench headers: the `DISKINSERTED`/`DISKREMOVED` constants), **node0061, 0078** (dos headers, `REPORT_INSERT`), **node00C7, 00CA** (cia headers), **node005F** (`trackdisk.i`), **node0202, 0212, 025B, 0239, 029A, 0598, 059A** (requester and `ErrorReport` autodocs: "Please insert volume %s in any drive" is DOS's requester, not a detection period), **node0527, node052F, node051E** (`TD_FORMAT`, `TD_REMCHANGEINT`, the doc index), **node054F, 0553, 0555, 0556, 055B, 055F, 0566** (cross-reference indexes), **node05B3** (the single-file text of the same autodocs).
- Includes 3.x **node00A0–00BB** (`cd.device`, a different device), **node0159, 0399, 03AB, 03C5, 03FB, 05D9, 05E0, 05E4, 05E5, 05FF, 061A** (the V39+ copies of the headers and requesters), **node057D–058E, node0604** (the V39+ trackdisk autodocs and header: the same text as 2.x for the commands used here), **node0002** (command index).
- Libraries **node0067** (index), **node0407** (Commodities), **node058A** (an example's event loop), **node0569** (Release 2 changes to trackdisk: structure and buffer notes, no change-detection statement).
- Amiga Mail **node0026** (Trackdisk compatibility notes), **node005E, node0064** (the packet interface: `ACTION_DISK_CHANGE` is *"Obsolete"*; "The DiskChange command uses the ACTION_INHIBIT packet"), **node0133** (Commodities filters).

**Not read:** none on topic. (Nodes outside S-A–S-E were not read; the pattern set is the sweep's claim, not a claim about the manuals' other chapters.)

### S1.4 AHRM node pins (sha256 of the local HTML, first 16 hex)

node018F `8fdb1e6ee081fd12`, node0192 `cb8a8e59e72d9345`, node0193 `57e09f030e6dc8d9`, node0110 `965c8819bea4f3b4`, node01AA `da14b8b1a2f3eb04`, node0111 `7ed1dec80e176514`, node00FB `b181023cb5970a9c`, node0117 `54765e940dd4b92f`, node01A9 `13ff0932fe01c560`. *(R0462's `ahrm_disk_nodes.txt` pins these nodes by the hash of its own extraction, `node018F a355085b…`, which is a different byte string; the two are not comparable and no equality is claimed.)*

### S1.5 Weighing (Family B)

The AHRM and RKRM statements below are **consistent with each other** and none is an outlier: Table 8-5 (node018F) and the connector text (node0110, node01AA) agree on the latch (removed ⇒ low; reset by a step with a diskette present); the RKRM's `TD_CHANGESTATE` ("zero if a disk is currently in the drive") and `TDERR_DiskChanged` ("changed or is not currently present") are the software image of the same latch. The one place the sources lean differently is the latch's reset condition (node018F: "a step pulse"; node0110: "selected and the head stepped"), which ADR-0061 I-DM1 already carries. **The corpus carries no figure for the one thing the interval wants, and the record does not manufacture one:** S4's ROM measurement is **not** original-hardware evidence (the admitted secondary class admits only original-hardware observation; an emulator capture is circular) and is used only as a sizing aid labelled [inferred].

---

## S2 — What a real Amiga does (each claim with its source, or marked unknown)

### S2.1 The drive's lines with no diskette

| claim | source (verbatim, S11) | status |
|---|---|---|
| **DSKCHANGE\* (PA2) is low when a diskette is removed and stays low until a diskette is inserted AND a step pulse is received.** | AHRM node018F: *"Disk has been removed from the drive. The signal goes low whenever a disk is removed. It remains low until a disk is inserted AND a step pulse is received."* | sourced |
| **The drive's change latch is set at power-up and "whenever there is no diskette in the drive"; to reset it the system must select the drive and step the head; "the latch will not reset if there is no diskette installed".** | AHRM node01AA (`CHNG-`); node0110 pin 11: *"Flop is reset when drive is selected and the head stepped, but only if a disk is installed."* | sourced |
| **RDY\* (PA5), motor on, means a diskette is installed and up to speed.** | AHRM node0110 pin 1: *"If motor on, indicates disk installed and up to speed."*; node01AA: *"When a disk drive's motor is on, this line indicates the selected disk is installed and rotating at speed."* | sourced. With the motor off it is the identification line (node0111): not modelled (ADR-0061 C-DK2). |
| After turning the motor on, software waits 500 ms or for `DSKRDY*`. | AHRM node018F: *"After turning on the motor, software must further wait for one half second (500ms), or for the DSKRDY* line to go low."* | sourced; **not a swap interval** (it is spin-up) |
| **The model implements exactly this**: eject sets `chng`, insert leaves it set until a step *with a medium present*, `RDY*` needs motor and medium. | `am_drive.c:1056-1070` (eject), `:1023-1053` (insert, "`chng` STAYS SET until a step"), `:854-856` (the step clears it only `if (drive->medium != NULL)`), `:974-1004` (sense bits: CHNG\* low while `chng`; RDY\* low only with motor and medium) | code. X1/S5 prints the nibble the guest reads: in `7` (RDY low, CHNG high), ejected `E` (RDY high, CHNG low), inserted before a step `6` (RDY low, **CHNG still low**), after one step `7`. |

### S2.2 A write with no diskette

- **What is sourced.** The DMA's own rule: *"As each data word is transferred, the length value is decremented. After each transfer occurs, the value of the pointer is incremented … When the length value counts down to 0, the transfer stops."* (AHRM node0192) — a statement about the controller that does not mention the drive. The write gate: *"DKWEB- … This signal causes a selected drive to start writing data (provided by DKWDB-) onto the disk."* and *"The data is only written when DKWEB- is active (low). Data is written only to selected drives."* (node01AA). Trackdisk's writes go through its **track buffer**: *"If the data in the current track buffer has been modified, it is written out to the disk before a new track is read in for modification."* (RKRM node00E2), and `ETD_UPDATE` "checks for diskchange" (Autodocs node0521).
- **What is not sourced: whether Paula's write DMA completes, and raises `DSKBLK`, with no diskette.** The corpus does not say either way. The project's model completes it (ADR-0061 D4.2, "flow control is Paula's and the drive has no handshake"; `am_chipset.c:3250-3330`, the controller's own write clock; `am_drive.c:949` runs the drive's word boundary only `&& drive->medium != NULL`, so an empty drive stores nothing), and both emulators agree (ADR-0061 D4.2's WinUAE `disk.cpp:4657-4671` and vAmiga `DiskController.cpp:343-346` citations, hypothesis grade, not re-read here). **The decision is therefore an interpretation with a hardware trigger, not a fact** — and the design below does not depend on it being the only possible reading: under the other reading (a write with no diskette hangs) the guest would see no `DSKBLK` and trackdisk would time out into an error, which is no less "the guest sees the removal".
- **What a real Amiga does to the diskette whose write was interrupted by a removal: unknown from the corpus [inferred]:** the sectors already written are on the diskette; a sector being written is torn (its checksum fails); the filesystem is left inconsistent and AmigaDOS's validator runs on the next insertion. The model's equivalent is **lost, never torn**: a sector is decoded into the ADF only if wholly inside the closed run (`am_drive.c:303-317`, `:432-475`), so the card is never given half a sector.

### S2.3 How trackdisk and AmigaDOS detect a removal, and in what time

| claim | source | status |
|---|---|---|
| The device keeps a **change counter**, "incremented each time the disk is inserted or removed". | RKRM node00F0 | sourced |
| **Enhanced commands** carry the count they were issued under; a request with a smaller count than the current one "will be returned with a characteristic error (TDERR_DiskChange)". | RKRM node00DE | sourced |
| `TD_CHANGESTATE`: "zero if a disk is currently in the drive and nonzero if the drive has no disk"; `TDERR_DiskChanged` (29): "Disk has been changed or is not currently present" (header: "no disk in the drive"). | RKRM node00EC, node00FA; Autodocs `devices/trackdisk.h` node005B | sourced |
| A **software interrupt** is Cause()'ed "when a disk insert or remove occurs"; Intuition sends `IDCMP_DISKINSERTED`/`REMOVED` "when the user inserts or removes a floppy disk from any drive". | RKRM node00F4; Libraries node01E1 | sourced |
| `ETD_UPDATE` **checks for diskchange**; the buffered track is "flushed out to the disk". | Autodocs node0521 | sourced |
| **How often trackdisk polls the drive's change line, or how soon after a removal AmigaDOS reacts: no figure anywhere in the 6,728 nodes** (S1.2). | — | **UNKNOWN. Not derived, not invented.** |
| **The user's instruction:** *"the standard instructions to the user are that it is safe to remove a disk if, and only if, the motor is off (that is, if the disk light is off)"*; and *"turning the motor off is the programmer's responsibility"*; `ETD_UPDATE` "would be used to force data out to the disk before turning the motor off". | RKRM node00E7, node00E6 | sourced (a **procedure for the user**, not a hardware mechanism) |

So the hardware gives the guest *two* ways to see a removal — the **latch** (CHNG\* low) and the **absence** (RDY\* high with the motor on, `TD_CHANGESTATE` nonzero) — and the latch is cleared by **any** step pulse once a diskette is back. A removal-and-insertion that takes no Amiga time can therefore be **erased before the guest ever samples the line** if the guest happens to step first. X2 and X3 below show both outcomes.

---

## S3 — What happens today, in code, when the swap fires

The gesture is `am_disk_select_event` (`am_disk_select.c:141`: the key-down that completes it, once; a repeat of a held key is ignored), taken at the field-closing boundary (`main.c:2445`, after the port boundary and /KBRST, before publish and persist), and executed by `ks_disk_swap` (`main.c:2288-2360`, R0479, reordered by R0482, restructured by R0525 A2.D5): **`am_disk_io_eject` → `ks_persist` → (refuse and `am_disk_io_reinsert` if sectors are outstanding) → `am_disk_io_load` → `am_disk_io_insert` → `gov_prime`**, all in one call, inside one field boundary. The load alone stops the bus for **708–713 ms** of host time on the board (`logs/r0525_B.log:121-164`: `stop=708038us`, `710001`, `709704`, …); **no machine time passes** (the governor re-anchors). The machine-facing steps are `am_machine_disk_eject` (`am_machine.c:839`) and `_insert` (`:827`) onto `am_drive_eject` (`am_drive.c:1056-1070`: `end_run` decodes, `medium = NULL`, `chng = 1`, `trk_valid = 0`) and `am_drive_insert` (`:1023-1053`: refused over a present medium; sets `medium`, `trk_valid = 0`, computes `medium_id`; **`chng` stays set**).

**(a) A DMA write in flight.** The eject's `end_run` decodes the sectors **wholly inside the run so far** into the outgoing diskette (`:477-486`, `:432-475`, the "wholly inside" test `:303-317`) and clears `recording`. The controller's write continues and completes (the controller owns the clock, `am_chipset.c:3250-3330`). The insert, in the same boundary, puts the incoming diskette in the drive and invalidates the track; at the **next word boundary** the drive resynthesises the incoming diskette's own track and — the controller still presenting words — **stores them at the head's current position in the new diskette's buffer and opens a new run** (`:511-545`, the write branch); the run closes at the transfer's end and every sector **wholly inside the new run** is decoded **into the incoming diskette** (`:432-475`), provided its header names the buffer's own track (the track number is checked against the buffer's identity, not against the diskette: `:369-373`) and both checksums hold (`:382`, `:391`) — which they do, because they are the guest's own words. **Nothing in the model distinguishes the two diskettes**: the guest's words for the outgoing diskette's sectors become the incoming diskette's sectors. The sector straddling the insert is wholly inside neither run and is **lost**.

**(b) trackdisk's buffered but unwritten track.** The eject finds nothing in the drive (`trk_dirty = 0`, no run open), so it decodes nothing; the guest's dirty track lives in **trackdisk's RAM buffer**, which the swap cannot see. Trackdisk writes it when it next updates (RKRM node00E2: written "before a new track is read in", and on `UPDATE`), **and the next write goes to whichever diskette is in the drive then** — the incoming one. This is the same defect without any DMA in flight at the instant of the swap.

**(c) Idle.** Eject, persist, load, insert; nothing is in flight and nothing is buffered; **no sector changes on either diskette** (X1/S3: both hash rows unchanged). The guest sees `CHNG*` asserted at its next sample and steps to clear it (X2, T = 0: it noticed at +6 fields, in this phase).

**What the sitting shows, and which of (a)/(b) it was [inferred].** `logs/r0525_B.log:119` (t = 175 s, the last status before the first swap): `dsk=m1c54s0d0a0l$4000` — **motor on, cylinder 54, side 0, DMA not armed**. Blocks 1195 and 1196 are cylinder 54, side 0, sectors 7 and 8 (1195 = 108 × 11 + 7). Both whole sectors of a two-sector write landed on `MonkIsla.adf`, and the other nine sectors of the track are Monkey Island's own. An **in-flight** crossing leaves both whole sectors on the incoming diskette only if the eject falls within the **first two words** of the write (a sector is decoded only if its sync pair and 542 words lie inside the new run: X1/S1a vs S1b, S1c) — about 224 colour clocks in a transfer of 1,088 words × 112 colour clocks, a chance of roughly 0.2 % per swap. A **buffered** write arriving after the swap (X1/S2) produces exactly the sitting's signature with certainty. **(b) is the likelier cause of Part B [inferred]**; (a) is real (X1/S1, X3/Z(k=3,5,8)) and the fix must cover both.

**A third path the sitting did not isolate, and X3 found: the guest's own later writes.** After a zero-time swap AmigaDOS does not necessarily know the volume changed (X3/Z(k=14), Z(k=40): the guest, five to ten seconds later, wrote its **root and bitmap blocks of the outgoing volume onto the incoming diskette**; B changed in 2–3 sectors, none of them equal to what the control run wrote to A at the swap moment because they are *later* writes). Whether the guest notices is decided by whether it samples `CHNG*` before it steps the head (S2.3 last paragraph): in zero Amiga time **the diskette change can be invisible to the guest**.

**Not the same defect, recorded because it was in the log:** `logs/r0525_B.log:121-164` shows **nine** swaps in about 55 s (eight within about 12 s: t = 175–190), while Francesco reports three gestures. `am_disk_select_event` fires once per completed gesture (`am_disk_select.c:141`) and a detached keyboard releases all three (`am_disk_select.c:110-116`); neither explains eight in 12 s, and the console lines carry **no field number** to tell a repeat from a re-press. **Not investigated here** (a different mechanism; §28.3); recorded as R-SW-BURST for Gate 1's instrumentation (the new swap lines carry the field count).

---

## S4 — The three experiments

All three link the frozen `build-r0525/libaminds_machine.a`; all are deterministic; sources and a runner are in `docs/gate0_scratch/`.

### S4.1 X1 — the drive model, two synthetic diskettes, hashes only (`x1_crossing.c`, `run_x1.sh`; log `logs/r0529_x1_crossing.log`)

Diskette **A** (outgoing) and **B** (incoming) are R0462's seed pattern with a different salt; the **guest** writes sectors 7 and 8 of cylinder 54, side 0 (1,088 words, MFM synthesised by the drive's own encoder from a third image whose two sectors hold the guest's data). Per-sector FNV-1a 32 rows: `a` outgoing's own, `b` incoming's own, `G` the guest's write.

| case | A (out) sectors 0–10 | B (in) sectors 0–10 | reading |
|---|---|---|---|
| **S0** control: no swap | `aaaaaaaGGaa` | `bbbbbbbbbbb` | the write lands on A |
| **S1a** swap (eject + insert B, zero time), eject **1 word** into the write | `aaaaaaaaaaa` | **`bbbbbbbGGbb`** | **both sectors cross to B; A loses the write — the sitting's signature** |
| **S1b** eject 700 words in (sector 7 complete) | `aaaaaaaGaaa` | `bbbbbbbbbbb` | split: 7 on A; 8 straddles the insert and is lost |
| **S1c** eject 100 words in | `aaaaaaaaaaa` | **`bbbbbbbbGbb`** | sector 8 crosses to B; sector 7 lost |
| **S2** swap at idle, **then** the guest's buffered track is written | `aaaaaaaaaaa` | **`bbbbbbbGGbb`** | **the sitting's signature again, with certainty** |
| **S3** swap at idle, no write | unchanged | unchanged | idle is harmless (hashes equal the originals') |
| **S4a/b/c** drive left **empty** (no model change) while the same write completes, B inserted ~20 fields later | `a…a` / `aaaaaaaGaaa` / `a…a` | **`b…b` in all three** | the write completes (`DSKBLK` raised with the drive empty), **nothing crosses**, A keeps only what the eject decoded |

S5 (the guest's `PA5..PA2` nibble): in `7`; ejected `E`; inserted, no step `6` (CHNG still asserted); after one step `7`.

### S4.2 X2 — Kickstart 1.3's own trackdisk, in Amiga time (`x2_rom_poll.c`; log `logs/r0529_x2_rom_poll.log`)

**Class: the ROM's code running on the project's model — NOT original-hardware evidence, NOT admitted as such; [inferred] for a real A500.** Boot `Wb13_1.adf`, 6,000 fields (the board's own status shows the motor off from t = 90 s, frame 4,507, `dsk=m0`, `logs/r0525_B.log:102`; the model is at `pc=$00FC0F94`, motor 0 at field 6,000). Then:

- **Idle, diskette in, motor off, 1,500 fields (30 s): DF0 is selected 60 times, at an interval of exactly 25 fields (0.50 s), min = max = 25.** *The ROM polls the drive twice a second.* [inferred; the corpus gives no figure.]
- Eject at a field boundary, drive empty for T fields, then insert; what the guest does:

| T (fields = s) | selects while empty | after the insert: first select, step, CHNG cleared |
|---|---|---|
| 0 (0 s) | — | +6 / +6 / +6 (the first poll after the eject; the latch was still set) |
| 3 (0.06) | 0 | +3 (absolute +6) |
| 12 (0.24) | 9 selects, 6 steps in the empty interval | +2 |
| 24–26 (0.5) | 15 selects, 8 steps | +107…+109 |
| 40, 50, 100 (0.8, 1, 2 s) | 15 selects, 8 steps | +93, +83, +33 |
| 250 (5 s) | 18 selects, 9 steps | +8 |

With T ≥ 12 the guest sampled the **empty** drive (and reacted: a burst of selects and steps, a recalibration); with T ≤ 3 it first looked after the diskette was back, found `CHNG*` still set (the guest had not stepped yet) and stepped to clear it. The **idle poll period is the bound that guarantees the guest looks inside the interval**: an interval longer than **25 fields** contains at least one poll of an idle drive (the phase is not controllable).

### S4.3 X3 — Kickstart 1.3 as the guest of a swap (`x3_rom_crossing.c`; logs `logs/r0529_x3_rom_crossing.log`, `logs/r0529_x3_rom_interval_sweep.log`)

**Class as X2.** **A** = the scratch copy of `Wb13_1.adf` whose `s/Startup-Sequence` (569 bytes, two data blocks, so no block is allocated) makes the guest write four small files six seconds apart; **B** = `Bubble Bobble.adf` read in place into a RAM buffer. The guest arms **12 write bursts by field 3,200**, the first at field 712; the control run leaves A with 6 sectors changed. One snapshot at field 711; each case swaps at a field boundary `k` fields later (`Z` = eject + insert B in zero time; `E(T)` = eject, empty for T fields, insert B), runs to field 3,200 and compares. **B changed / of which byte-identical to what the control wrote to A:**

| swap at k fields after the snapshot | zero time (Z) | empty 3 fields | 12 | 25 | 50 | 75 (1.5 s) | 250 (5 s) |
|---|---|---|---|---|---|---|---|
| **k = 3** (a write burst in flight) | **9 / 8** | 5 / 5 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | — |
| **k = 5** | **6 / 6** | — | — | — | — | — | — |
| **k = 8** | **3 / 3** | — | — | — | — | 0 / 0 | 0 / 0 |
| **k = 14** (between bursts) | **2 / 0** (the guest's later writes: root + bitmap) | 2 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | — |
| **k = 40** | **3 / 0** (later writes) | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | — |

(Blank cells were not run. Every case is in the two logs; A, in every swap case, kept 0 or 1 of the control's 6 changed sectors — the guest's writes after the removal went nowhere, **as on a real machine**.) **Reading: a zero-time swap crosses up to 8 sectors (the real guest's) onto the incoming diskette, in flight or later; an interval of 12 fields or more crossed nothing in any case; 3 fields still crossed.** The positions of B's changed sectors are filesystem positions on cylinders 40 and 72 (root, bitmap), listed in the logs.

### S4.4 Limits of the experiments (disclosed)

(1) One guest (Kickstart 1.3 + a script), one phase, one B. (2) X2/X3 measure a ROM's code on **our model's** drive and CIA/timer behaviour; the 25-field period is the ROM's own timer (`timer.device` ticks at the vertical blank, 50 Hz [inferred]) and is robust to the drive model, but it is not hardware evidence. (3) B was a game image (non-DOS); a DOS volume as B would make the guest's later writes land by DOS's own logic, not only by the swap's. (4) The interval sweep's phase is one point per k (the snapshot is fixed); a poll phase sweep would show the worst case (25 fields) directly — Gate 3's test should sweep the phase. (5) No Workbench-level observation (requesters, icons): the script runs under the CLI only.

---

## S5 — The design space, and which option is the faithful one

Terms: *A* the swap leaves the drive **empty** for N fields of Amiga time; *B* the gesture **waits for the drive to be idle** (motor off) before ejecting; *C* both.

**What the real machine does, in the terms of S2:** a user removes the diskette, the drive is empty for **seconds**, the user inserts another; the guest can look at `CHNG*`/`RDY*` at any time in between; and the procedure the Amiga documentation gives the user is **"remove only with the motor off"** (node00E7). **A is the mechanism** — it is the hardware's actual sequence of states, in Amiga time, expressed with machinery the model already has (X1/S4 and X3/E use *no model change*). **B is the user's procedure**, not a mechanism: no real Amiga refuses a removal; a real user who ignores the instruction corrupts a diskette. As host code B is an **interlock** that no Amiga has — a convenience with a faithful origin, and one that carries unsolved questions (below).

| | A: empty interval | B: wait for motor off | C: both |
|---|---|---|---|
| in-flight write (a) | **continues into the empty drive and is lost from the outgoing diskette** (decoded sectors before the eject kept; the sector in progress lost, never torn); **never reaches B** (X1/S4, X3/E) | cannot occur (motor off ⇒ no write armed [inferred]; the model ends a run at motor-off, `am_drive.c:871-873`) | as B |
| buffered track (b) | trackdisk's buffer is flushed to **no diskette** (drive empty) or noticed as a change by `ETD_UPDATE` ("checks for diskchange"): **never reaches B** (X1/S2 vs S4; X3/E) | trackdisk flushes before turning the motor off (node00E6/E7, "force data out … before turning the motor off") [inferred], so by motor-off the track is on A and **A keeps it** | A is kept (flushed) **and** B's removal is observed |
| the guest's later writes (S3 third path) | the guest **sees** the removal (latch **and** absence) and refuses/reacts; X3/E: 0 changed on B from 12 fields up | **not covered**: with the motor off and zero time, a first guest step can still erase the latch unseen (S2.3) | covered |
| what the guest observes | `CHNG*`, `RDY*`, `TD_CHANGESTATE`, `DSKBLK` as the hardware's states over N fields | nothing new at the swap; the swap is **later** | A's, after a wait |
| cost / risk | one counter in the driver; interval value is a convention (S6); a write in flight when the user presses the gesture is lost (hardware-faithful, disclosed) | a **published motor state** (a new member of A2's published set, or a read by the machine half), a **bound** (a guest that never stops its motor would postpone the swap for ever, and no source bounds it: a constant would be magic, §7.2), UI (the user must know why nothing happens) | both |
| insufficient alone? | **sufficient** to remove the crossing (X3), at the cost of the in-flight loss | **insufficient** for the third path | — |

**Recommendation of this record: A, alone.** It is the faithful mechanism, it is sufficient for the defect, it needs no new interface, and it keeps the persistence guarantee (G1–G8) intact: what the card is given is only whole committed sectors of the diskette that was in the drive when they were decoded, and nothing is written to any file while the drive is empty. **B stays the user's procedure** — the bench sheet states it (wait for the light) the way the RKRM does — and is **not coded** unless Francesco wants the interlock (release-document Q1). Both are his to decide (§6.3); this record does not choose.

**How the in-flight write is resolved under each** (the task's question): under A, **lost from the outgoing diskette as on hardware** (the eject still decodes what was wholly written: `am_drive.c:1064`), a deliberate and disclosed statement added to G8; under B, **decoded before the eject** because the guest has finished; under C, B's.

**The interval under A** — what the evidence supports. The documentation gives no period (S1.2). X2 gives the ROM's idle poll period: **25 fields**. So the **floor** is **26 fields (0.52 s)**: shorter than that, an idle guest may not sample the empty drive and the zero-time failure (the latch erased by a step) is possible in principle; X3 saw 3 fields fail and 12 fields succeed (an active guest). Above the floor the value is **a convention, not a derivation**: what a hand takes to exchange a diskette is not in any source; **Francesco's own recollection of a real swap is an instance of the admitted secondary class** (GATE0_RESEARCH_PROTOCOL), and is the input that decides it (release-document Q2). Recommendation, labelled as a recommendation: **100 fields (2.0 s)** — four idle polls, inside the range of a real swap [inferred] — recorded as convention **C-SW1** with a trigger (any title observed to need more or less). The tests assert behaviour for *every* N ≥ 26 (a sweep), so no test depends on the chosen value.

---

## S6 — Interactions

**ADR-0068 Amendment A2 (R0525).** The lend (D1): the buffer is lent at the eject and returned at the insert; with a deferred insert it stays lent **across fields** while the machine runs. The invariants hold because the machine half never reads a lent buffer (`am_disk_io.c:58-67`: `io_publish_step` publishes the frame and returns when `lent != NULL`) and the drive holds no pointer after the eject (`am_drive.c:1064-1068`); `am_disk_io_insert` re-seeds the mirror and `pub_gen` and re-arms (`:93-118`), unchanged. **Persist-before-load** (A2.D5 (2)) and **the refusal when sectors are outstanding** (ADR-0059 A3.2 (6): reinsert, the swap ends) happen at the gesture boundary exactly as today; **nothing is written to any file while the drive is empty**, because publish is idle and persist has nothing new. **The load stays at the gesture** (the stop, 0.71 s, unchanged — R-IC-DISKSTOP's, deferred to *Components on Cores*, Francesco's Decision 2) and the insert moves to boundary + N: no hidden stop appears mid-guest. A failed load leaves the drive empty (R0479, A2.D5 (3)): with a deferred insert there is simply nothing left to do at +N. **A new corner for the amendment's G-list: a /KBRST during the interval** rewinds `timing.frame` (A2.D4's retry cadence is keyed on the published frame for that reason); the interval must therefore be counted in **field-closing boundaries the driver itself counts**, not in `timing.frame` (position P6). **G8 gains one line**: *a write in flight at a swap's eject is lost from the outgoing diskette, as on hardware.*

**ADR-0070's hash image (D1).** It **refuses** the swap and prints that it did (`main.c:2446-2454`, `AMINDS_BOARD_HASH`); R-0070-SWAP stays a residual (owner the milestone; a successor release before the first sitting that wants a swap compared). R0529 does not touch it (§28.3: a different creation criterion). **The design is compatible with the future comparison**: the swap becomes **two scripted events at two fields**, which is what the exporter's grammar already expresses.

**The exporter (`refexport.c:256-266`).** `disk eject` and `disk insert <file>` are separate events keyed by field and line (`F:L disk eject`, `F:L disk insert name`): a swap **with an interval is already expressible by two events** and the exporter needs **no change** — the host and the board agree because the board will print the two events with the fields it applied them at (position P9). **A single `disk insert` over a present diskette** is, by the exporter's own construction (`:265`, eject then insert in one event), a **zero-Amiga-time swap by the script author's choice** — the same defect class, in an instrument; no script in the tree does it (R0525 S1.3); registered R-SW-EXP, **not changed** here (Smallest Correct Change), documented in the new ADR's text.

**The Oracle.** It is blind to disk events (R-IC-ORACLE: the acceptance set has none), and `src/machine/` does not change: ε = 0 cannot move and cannot see this release; the stand-ins are the host tests of S7.

**Guest-visible, so an ADR.** What the guest observes **changes**: today a swap is invisible or erased; after it, the drive is empty for N fields and `CHNG*`, `RDY*`, `TD_CHANGESTATE` and the in-flight write behave as S2 states. That is **new observable machine-environment behaviour at a HAL boundary**: Manifest §6.3 reserves it to an approved decision, and it amends ADR-0061 D6's *usage* (the model is unchanged), ADR-0059 A3.2 (6)'s swap order (insert moves) and ADR-0068 A2.D5's four calls. **A numbered ADR (the next free number is 0071; ADR-0068 A2 names 0071 only hypothetically for a different change that was not made), not an amendment.**

**Gate Model Policy (rules 10, 13, 14).** The decision, once: **Sonnet for every Gate; no escalation of Gate 2 or Gate 3.** Reasons: the guest-visible machinery (eject → empty → insert) **already exists and is already tested** (ADR-0061 D4.2/D6; X1/S4 and X3/E use it with no code change); the new thing is a **counter in a HAL driver** and, at most, a published bit — the pattern of R0524/R0525 (host/machine partition, owner tags, check rows), with no new CPU or machine state and `src/machine/` untouched. The **independent blind Gate 2** that Francesco requires of every new-architecture ADR stands (`aminds-independent-adr-review-before-gate2`), and the persistence requirement is verified by a differential harness (S7), not argued. **Re-decision trigger (rule 13's second bullet, recorded now):** if Gate 2 or Gate 3 finds that the design needs a **machine** change (for example a motor query for option B that cannot be a machine-facing step) or a change in the **meaning of the guest-visible states**, that finding returns to Francesco and may escalate that finding only.

---

## S7 — The evidence plan

1. **Host, this release's own `tests/host/` (never another release's file).** (T-X) the drive-level cases of X1 as **absolute-expectation tests** against the model (S0–S5), including the characterisation of today's zero-time sequence as the instrument (eject + insert at one boundary: the signature `bbbbbbbGGbb`) **and** its absence under an empty interval for **every N from 26 to 120 and a sweep of the write's phase**, in flight at three offsets and buffered. (T-SEQ) the new sequencer — a **portable HAL unit** with the card side injected, as `am_disk_io`'s tests do — against the real machine and a fake card: eject at field F and insert at exactly F + N; refused eject; refused load (drive left empty, pending cancelled); a swap refused with sectors outstanding (today's outcome); a second gesture during the interval; /KBRST during the interval (the count survives the rewind); nothing written to the card while empty; **T-DIFF against HEAD's swap sequence** for every scenario with **no write in flight and no buffered track** (the card receives the same writes, loads and counters), and, for the in-flight scenarios, the **intended** difference only (the outgoing diskette loses the write; the incoming is untouched). (T-ROM, as a **Gate 4 host instrument**, not a ctest — it takes about two minutes) X3 re-run through the real sequencer, and X2's idle-poll pin (25 fields) re-measured on the committed tree.
2. **Oracle (blind).** R0517's `acceptance.sh`: ε = 0 and two runs identical on the three titles (no disk events); recorded as **not evidence for this release** (R-IC-ORACLE).
3. **Structure.** `tests/check_component_observation.sh` rows for the new unit (owner tags, reach, no machine object named by the host half), `check_rpi4_boot_image.sh`/`check_board_hash.sh` assertions that pin `ks_disk_swap` amended where they live (R0524/R0525's precedent), mutation runner for the new rows; `verify` 0 `[FAIL]`; both board images at 40/0.
4. **The board sitting** (one, minimal; the release document §Sitting). It carries **R-IC-DISKPC** (the write-through across a power cycle). Its disks are **two sacrificial copies** on the card — never Francesco's originals, which R0525's sitting left on the card (`logs/r0525_B.log` shows `ORIGINAL_Wb13_1.adf` in the catalogue) — and it asks for **no swap right after a write** until the steps that do not need one have passed; the immediate-swap step is **last, optional, and only on the copies** (Q4).
5. **What cannot be shown.** Real-A500 timing of a removal; whether a write with no diskette completes (S2.2). Both stay interpretations with hardware triggers.

---

## S8 — The sitting's disk part (R-IC-DISKPC), without risk to the originals

R-IC-DISKPC: *R0525's write-through has not been seen across a power cycle on the board (Part B's step 7 not reached); R0482's sittings saw the same semantics persist.* The R0525 step list (`NEXT_BENCH_SITTING.md` §000000 Part B) put the power cycle at step 7, after the swap burst that corrupted `MonkIsla.adf`. **Reorder: the power cycle first** (steps 1–2 below need no swap), the swap steps after, the stress step last. Wiring, power and grounds are repeated verbatim in the release document (from `NEXT_BENCH_SITTING.md` §000000: *Pico GP0 (pin 1) → Pi GPIO15 (pin 10); common grounds Pico pin 3, Pi pin 6 and the adapter's ground; the adapter's RX wire on Pi GPIO14 (pin 8); Pico with `build-rp2040/aminds_kbd.uf2`, `b7de1f53…`; the Pi from its own supply, the Pico from the Pi*), with the **gesture that makes each precondition true** (R0525's first Part A capture never delivered the Amiga keys; the swap gesture needs Left-Amiga to arrive, so a precondition check is part of the sheet).

---

## S9 — Register effects (owner, trigger)

| row | action |
|---|---|
| **R-IC-SWAPTIME** | this release (owner); closes at the freeze if T-X, T-SEQ, T-ROM and the sitting hold |
| **R-IC-DISKPC** | this release's sitting (owner); closes if the card shows the folder across the power cycle |
| **R-0070-SWAP** | restated: the comparison of swaps is the two-event form; owner the milestone; trigger a title that needs a second disk or the first sitting that wants a swap compared |
| **C-SW1** (new) | the interval's value above the 26-field floor; **owner Francesco**; trigger: a title or a hardware observation that needs another value |
| **R-SW-POLL** (new) | the idle poll period (25 fields) is the ROM's on the model, not hardware evidence; owner the milestone; trigger: any observation of a real A500's DF0 cadence, or a Kickstart other than 1.3 |
| **R-SW-WRITE-EMPTY** (new) | a write with no diskette completes and raises `DSKBLK` (ADR-0061 D4.2) is an interpretation; trigger: hardware evidence |
| **R-SW-EXP** (new) | the exporter's single-event insert over a present diskette is a zero-time swap by the script's choice; owner R-0070-SWAP's release; trigger: a script that uses it |
| **R-SW-BURST** (new) | nine swaps in R0525's log against three gestures reported; unexplained; owner this release's Gate 1 (the lines carry the field count); trigger: a log showing two swaps within the interval |
| **R-SW-LOSS** (new) | an in-flight write at the eject is lost (hardware-faithful); disclosed in G8; owner Francesco if he wants B's interlock (Q1) |
| R-IC-DISKSTOP, R-IC-DISKCORE, R-IC-ADFSIZE, R-IC-DISKBOARD | unchanged (the stop is unchanged; the load stays at the gesture) |

---

## S10 — What is genuinely Francesco's

Stated, with each question's explanation, in the release document (Questions Q1–Q4): **Q1** the faithful option (A alone, recommended; or A with B's interlock); **Q2** the interval above the 26-field floor — his recollection of a real swap decides it; **Q3** a gesture during the interval; **Q4** whether the sitting may end with the immediate-swap stress step on the sacrificial copies.

---

## S11 — Citation check (mechanical)

`docs/gate0_scratch/check_quotes.py` reads every quotation below from the **fetched node text** (HTML tags stripped, entities decoded, line breaks collapsed) and fails if a quotation is not found in the node it is cited to. Result: `logs/r0529_check_quotes.log`. Code citations (`file:line`) were opened in this session against `1a040dfa`'s `src/` (HEAD `039fb8b3` is identical for `src/`, `include/` and `tools/`).
