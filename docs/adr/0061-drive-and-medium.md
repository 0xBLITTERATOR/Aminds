# ADR-0061 — The drive and the medium: DF0 with a diskette

- **Status:** **DRAFT, revision 2, 2026-09-15. Not reviewed.** Gate 2 has
  not run. It goes to Francesco only after that review.
  - **G5 is answered** (D4.2), by R0462's Gate 0 addendum 2
    (`research_gate0.md:448-510`, `sources/paula_disk_data_path_g5.txt`).
- **Release:** R0462, milestone Platform Input.
  - Gate 0 record: `releases/R0462_Drive_And_Medium/docs/research_gate0.md`,
    including its 2026-09-13 addendum.
- **Model and effort:** revision 1 was drafted by a subagent on Opus 5.
  Revision 2 was written in the main session on Opus 5. G5's research ran on
  Fable (a rule-14 deviation, recorded in addendum 2). Gate 2 must state the
  settings actually in force.
- **Amends, if ratified:**
  - **ADR-0055 D2**, the DF0 row. This ADR replaces it with the drive's state.
    **C-DK1 is retired. C-DK2 is narrowed, not retired** (D3.4).
  - **ADR-0031** (D4.2):
    - decision 1, state (`0031-disk-dma.md:76`): the one-word buffer becomes
      a three-word FIFO;
    - decision 3, the read engine (`:141`);
    - decision 4, the write engine (`:232`);
    - decision 8, "the rate, bounded not modeled" (`:304-308`), retired;
    - CC-26 (`:223`), rewritten.
    - Dissents are recorded, with no change, against CC-27 (`:273`) and
      decision 5's bug 2 (`:243`).
    - The drive calls decision 2's boundary (`:117`). Decision 9's
      step/side/motor deferral (`:309`) is discharged.
  - **ADR-0022 D5**, the FLAG-source deferral (`docs/adr/0022-cia-8520-pair.md:246-249`).
    It is discharged for CIA-B.
- **Depends on:**
  - ADR-0060 S6: WinUAE and vAmiga admitted for G1, G2a, G2b, G3 and G4
    (`docs/adr/0060-platform-input-sources-and-third-party-code.md:355-362`).
  - ADR-0059 revision 7 (HEAD): D9's medium ownership (`0059:550`) and
    D10's six dependencies (`:553-563`).

## Context

The Paula-side controller is complete, and so are DF0's sense lines as
"present and empty". **Nothing supplies a medium, and nothing calls the
controller's drive boundary.** The objective is the release's own:
*Kickstart 1.3, from cold reset, loads and runs Workbench 1.3 from a disk
image, on the Raspberry Pi 4.*

Three fixed constraints, all from Francesco:

- **Images come from the SD card.** Nothing is embedded at build time.
- **Guest writes must persist.**
- **R0463 needs six things from this release** (ADR-0059 D10,
  `0059:553-563`): the medium's storage; an insert call usable between reset
  and the first step; a writes-quiet query; a change indicator since a given
  mark; an eject/insert interface; the decoder of the guest's written MFM.

### Hypotheses (§4.3.1), named once and cited at each use

| id | hypothesis | source (grade) | confirmed by |
|---|---|---|---|
| **G1** | Header checksum = XOR of the odd and even halves of 5 longwords; data checksum = the same over 128 longwords (`research_gate0.md:387`) | WinUAE, vAmiga (hypothesis; one hypothesis, not two votes, `:394-396`) | D7.2: no `TDERR_BadHdrSum` (24) or `TDERR_BadSecSum` (25) |
| **G2a** | 350-word gap of `$AAAA` before sector 0; track of 6,334 words on PAL and 6,392 on NTSC | WinUAE `disk.cpp:76-81`, derived from G2b (evidence `emulator_disk_format_g1_g2a_g3_g4.txt:155-159`); **vAmiga dissents with no gap** (`research_gate0.md:390`) | D7.2: no `TDERR_TooFewSecs` (26); D7.3 write/read-back |
| **G2b** | 300 RPM, and **7 colour clocks per bit cell** | WinUAE `disk.cpp:74-77` (evidence `:153-156`); admitted by ADR-0060 S6 (`0060:361`; `research_gate0.md:440-444`) | D7.2, D7.3 |
| **G3** | A clock bit is 1 only between two 0 data bits, computed across the whole stream | WinUAE, vAmiga (`research_gate0.md:388`) | D7.2: no error 21 or 22 |
| **G4** | ADF offset = `(2·cyl + side)·5632 + sector·512`; header `$FF`, track, sector, `11 − sector`; label zero (`research_gate0.md:389`) | WinUAE, vAmiga | D7.2: no error 23 or 27 |
| **H-DM1** | Kickstart 1.3 writes a track as one write transfer, no longer than the modelled revolution | inference from RKRM node00DF, *"all I/O to the disk is done a track at a time"* (`rkrm_devices_disk_format_and_trackdisk.txt:317-319`) | D7.3: the decoder applies 11 valid sectors per write transfer |
| **G5 floor** | Paula holds **at least two** words between the serializer and the DMA slots, and flow control is Paula's | **derived from primary statements** (addendum 2, `research_gate0.md:466-477`): 2 µs cells, *"3 cycles for disk DMA"* per line (evidence `:63`), no drive handshake (node0110, node01AA), DMAL a request *input* to Agnus (evidence `:70`) | not a hypothesis; D7.1(d) exercises it |
| **H-G5.1** | The FIFO is **three words** deep | WinUAE `fifo[3]` (evidence `:199`); vAmiga six bytes (`:297`). One hypothesis, not two votes | D7.1(d): no lost word; D7.2: no error 26 or 21 |
| **H-G5.2** | Flow control is sampled **live at each slot**: a read slot moves a word only if one is queued; a write slot fetches a RAM word only if there is room | vAmiga (`:309-310`); **dissent:** WinUAE samples once per line (`:222-233`) | D7.1(d); hardware evidence of DMAL timing |
| **H-G5.4** | DSKBLK on **read** fires when the last word reaches RAM (both emulators). On **write** it fires at the serializer's take of the last word (WinUAE `:243-248`); **dissent:** vAmiga fires at the last RAM fetch (`:310`) | as cited | D7.1(d), D7.3 |
| **H-G5.5** | DSKBYTR is fed from the serializer, independently of the FIFO | both emulators (`:251-255`, `:304`) | D7.1(d) |

## Decisions

### D1 — The medium: caller-owned storage, attached by pointer *(Francesco's: core architecture, §6.3)*

1. **The type.** `include/aminds/am_disk_medium.h` defines
   `am_disk_medium_t`:
   - `uint8_t bytes[901120]`: 80 × 2 × 11 × 512, from RKRM node00DF
     (`rkrm_devices_disk_format_and_trackdisk.txt:304-307`). The desk check
     matched the real image's size (`adf_bootblock_desk_check.txt:9`).
   - `uint32_t generation`: advanced **only** when a decoded write changes
     bytes (D5.3).
   - The byte order is G4. Nothing else is stored, because the ADF container
     has no room for labels, gap or raw MFM.
2. **Who owns the storage.** The caller does, with static storage: `.bss` in
   the Pi 4 stage, and statics in host tests. R0463's D9 loads into
   `bytes` and writes back from it (ADR-0059 D9, `0059:550`).
3. **The machine holds only a pointer.** It is
   `const`-less and lives on **`am_bus_t`**, beside the display and audio
   sink pointers (`include/aminds/am_bus.h:543`, `:570`). **NULL means no
   diskette.**
4. **Why not inside `am_machine_t`:**
   - **Size and stack.** It would add 880 KiB to a structure asserted at
     1,320,176 bytes (`src/hal/rpi4/main.c:150-152`, stated again in
     `src/hal/rpi4/mmu.h:22`). On the host, ADR-0016's own margin for
     stack-local machines is already *"~2.6×"*
     (`docs/adr/0016-historical-address-map.md:67-68`).
   - **No pointer and no reset may touch it.** `am_chipset_t` may hold no
     pointer (`docs/adr/0022-cia-8520-pair.md:83-86`). And the chipset's
     reset runs on every RESET instruction (`src/machine/am_machine.c:462-463`,
     reset "resets the WHOLE chipset", `:421-422`). **A diskette survives a
     reset**, so its bytes cannot be reset state.
   - **Equality cost.** Eighteen test files hold `machine_state_equal`
     helpers (counted by grep). With the medium inside, every comparison
     would carry 880 KiB.
5. **Consequences:**
   - **§15.5 serialisation now covers two objects**, machine and medium. A
     determinism test compares `bytes` and `generation` explicitly.
   - **`sizeof(am_machine_t)` still grows**, by D2's track buffer and D3's
     scalars. The new figure is the compiler's, recorded at Gate 3 and
     asserted at both sites (the ADR-0054 D5 practice).

### D2 — Track synthesis

1. **One track buffer.** `am_chipset_t` holds a buffer of MFM words for
   the track under the head, sized for the NTSC length of 6,392 words
   (12,784 bytes). It is **synthesised when**:
   - the head changes cylinder;
   - the side changes;
   - a medium is inserted;
   - the buffer was invalidated.
2. **The layout (G2a).**
   - The buffer starts with the gap: 350 words of `$AAAA` on PAL, 408 on
     NTSC (WinUAE `FLOPPY_GAP_LEN`, evidence `:159`).
   - Then sectors 0 to 10, 544 words each, with no gaps between sectors.
   - **The track length follows the profile's clock**, by WinUAE's own
     derivation, *"DMA clock / (7 clocks per bit * 5 revs per second * 8
     bits per byte)"* (evidence `:153-156`): 6,334 or 6,392 words.
   - **Where the primary source stops.** RKRM node015B says a gap exists —
     *"Nulls written as a gap, then 11 or 22 sectors of data. No gaps
     written between sectors."* (`rkrm_…txt:59-60`) — and gives no length.
     **That weighs against vAmiga's zero-gap layout. It does not confirm
     WinUAE's figure.**
3. **Each sector** follows node015B's structure (`rkrm_…txt:64-81`):
   - `$AAAA $AAAA`, then `$4489 $4489`;
   - the info longword `$FF`, track, sector, `11 − sector` (G4);
   - a 16-byte label of zeros;
   - the header and data checksums (G1);
   - 512 data bytes from `bytes`.
4. **Encoding.**
   - Each block is split into odd halves and even halves, per node015C
     (`rkrm_…txt:135-140`).
   - **node015C's *"Even bits are shifted left one bit position"*** is read as
     WinUAE's `(L>>1) & $55555555` for the odd half and `L & $55555555` for
     the even half (evidence `:42-44`). **That reading is pinned by a host
     vector, D7.1(a).**
   - Clock bits follow G3 across the whole buffer, **including the wrap from
     the last word back to the first**.
5. **The index is at word 0**, the start of the gap. This is WinUAE's
   choice (evidence `:166`). It fits node0110's *"between the end and
   beginning of cylinders"* (`ahrm_disk_nodes.txt:510-511`), which does not
   decide it. **vAmiga places the index at sector 0.** Carried with G2a.

### D3 — The drive mechanism (AHRM only; ADR-0060 S6 excludes the emulators, `:362`)

**State, in `am_chipset_t`:**

| field | meaning |
|---|---|
| `drv_cyl` | head cylinder |
| `drv_side` | selected side |
| `drv_motor` | motor latch |
| `drv_chng` | change latch |
| `drv_prev_pins` | previous PB0–PB3/PB7 pins |
| `drv_rot_cck` | rotation phase |
| `drv_word` | position in the track |
| `drv_trk_valid`, `drv_trk_dirty` | track buffer status |
| `drv_last_write_cck` | machine time of the last written word |

**The pins.** They are read with `am_cia_port_b_pin`, the ADR-0055 D3 entry
that already handles DDRB and PBON. They are sampled **every colour clock**
in D4's drive tick and compared with `drv_prev_pins`. Sampling covers every
event that can change a pin: PRB writes, DDRB writes and PBON underflows.
ADR-0055 E1 rejected the alternative, deriving at the write, for exactly
that reason.

1. **Motor.** The latch takes PB7 on the **falling edge of SEL0\***:
   *"Each drive will latch the motor signal at the time its select signal
   turns on"* (`ahrm_disk_nodes.txt:314-315`). It turns off on system reset:
   *"All drive motors turn off after system reset"* (`:321-322`). **The
   RESET instruction counts as system reset:** DRESB goes low when the
   *"System CPU executes a  RESET  instruction"* (`:584-585`).
2. **Step.** A falling edge of PB0 while SEL0\* is low steps the head.
   - **Direction.** PB1 = 0 steps inward: *"Zero implies seek towards the
     center spindle. Track zero is at the outside of the disk"*
     (`:334-336`).
   - **Refused at track 0:** *"All new drives must refuse to step outward in
     this condition"* (`:305-306`).
   - **Beyond cylinder 79, and the edge, are conventions.** No source
     consulted gives a drive's inward mechanical limit. The head is clamped
     at 79 (**C-DM2**). Acting on the falling edge rather than the rising
     one is **C-DM3**.
   - **The timing bounds are not enforced.** The step, reversal and settle
     figures (`:342-349`) bind software. The model moves the head at once
     (**C-DM4**).
3. **Side.** `drv_side` = 1 − PB2's pin. Two sources give the polarity:
   node01AA, SIDEB- *"low for side 1, high for side 0"* (`:541-542`), and
   node018F, *"Zero indicates the upper head"* (`:330-331`). **The model
   assumes PB2 drives SIDEB\* without inversion on the A500.** The two
   emulators agree (evidence `:136`, `:147`); the head naming stays G4.
4. **Sense lines**, replacing ADR-0055 D2's DF0 row. With SEL0\* high the
   row is unchanged at `$3C`.
   - **CHNG\*** is `drv_chng`. It is **set** at power-up and on eject. It is
     **reset** by a step edge with a medium present: *"It remains low until
     a disk is inserted AND a step pulse is received"* (`:309-310`).
     Interpretation **I-DM1**: a step refused at track 0 still resets it,
     because Table 8-5 names *"a step pulse"*. node0110 (*"head stepped"*,
     `:491-493`) and node01AA (*"step the head"*, `:561-562`) are compatible
     with either reading. The latch survives reset: sources set it only
     *"at power up or when no disk"* is installed.
   - **TK0\*** is low exactly when `drv_cyl` is 0 (`:300-301`).
     **C-DK1 is retired.**
   - **RDY\*** is low when the motor is on and a medium is present (node0110
     pin 1, `:472-474`). Spin-up takes no time (**C-DM5**): the corpus
     bounds only software's wait, *"one half second (500ms), or for the
     DSKRDY* line to go low"* (`:323-325`). **With the motor off, C-DK2 stands
     narrowed.** The internal drive's ID answer is still not in the corpus,
     and a drive layer does not supply it. **This departs from ADR-0055 D4's
     "retires C-DK1/C-DK2"** and is listed for Francesco.
   - **WPRO\*** stays 1. That is ADR-0055 D2's row as it stands, and ADR-0059
     D5's persistent medium.
   - **Interpretation I-DM2.** node0110 pin 10 says that on reset drives
     should *"set their write-protect flip-flops"* (`:486-488`). It is read
     as an internal write inhibit on the external interface, not as the
     WPRO\* output. The model writes nothing during reset in any case,
     because DSKLEN resets.
5. **Power-up head position:** cylinder 0 (**C-DM6**). Nothing sources it;
   Kickstart calibrates on TK0\* regardless.
6. **`am_chipset_disk_sense`** reads these fields instead of its constants
   (`src/machine/am_chipset.c:3272-3273`). The call site and its structural
   check are unchanged.

### D4 — The word clock and the index pulse

1. **The drive tick.**
   - **Where it is called.** `enter_one_cck` calls
     `am_chipset_drive_tick(chipset, timing, medium)` immediately after
     `am_chipset_tick` (`src/machine/am_bus.c:97`), passing the bus's medium
     pointer. `am_chipset_tick`'s signature and its seven test callers are
     untouched.
   - **Bench posture:** with no bus, there is no drive tick.
   - **With the motor on**, `drv_rot_cck` advances one step per colour clock,
     and every 7 × 16 = 112 colour clocks `drv_word` advances one word (G2b).
     **With the motor off**, rotation holds.
   - **Words.** At each word boundary, with SEL0\* low and a medium present,
     the drive calls `am_chipset_disk_input` with the word under the head. A
     selected drive puts out read data (node01AA, `:550-551`).
   - **Index.** At `drv_word` 0, with SEL0\* low, it pulses INDEX. node01AA:
     a selected drive pulses *"once for each revolution of its motor"*
     (`:537-539`).
   - **Determinism (§4.4).** All of this is integer arithmetic on the master
     clock and `am_chipset_t` fields; the machine takes no host time.
     Insert and eject are input events, and a replay records the colour
     clock at which each happened.
   - **Cost.** The motor-off fast path is a pin sample and a compare. Its
     per-CCK cost is measured at Gate 4, under ADR-0022's Consequences and
     Francesco's real-time ruling.
2. **G5 — the controller's word FIFO, amending ADR-0031.**
   - **Why the shipped controller cannot stay as it is.**
     - `am_chipset_disk_input` overwrites a one-word buffer
       (`am_chipset.c:3155-3161`, CC-26).
     - Words move only at hpos `$07`/`$09`/`$0B` (`am_chipset.h:1240`;
       `am_chipset.c:5506-5510`) on a 227/228-CCK line (`am_timing.h:111-112`).
     - The write engine loads a RAM word at every slot (`am_chipset.c:5518-5526`).
     - At one word per 112 CCK that loses 48.9 % of read words and 65.5 % of
       write words (addendum 2, `research_gate0.md:451-458`).
   - **The decision:**
     - `am_chipset_t` gains a **three-word FIFO and its count** (H-G5.1),
       replacing `dsk_dat`'s role as the only holding register. `dsk_dat`
       stays as DSKDATR's read-back.
     - **Read.** The drive's words are pushed into the FIFO. Each disk slot
       moves the oldest queued word to chip RAM if one is queued, and
       otherwise does nothing (H-G5.2).
     - **Write.** Each disk slot fetches a RAM word into the FIFO only if
       there is room. The drive takes the oldest word at each word boundary
       (H-G5.2).
     - **Arming, interrupts and suspend.** WORDSYNC acceptance, DSKLEN
       arming, DSKSYN and the suspend-on-DMACON-clear rule stand.
       Suspension keeps the queue and stops only the slot transfers.
     - **DSKBLK** follows H-G5.4.
     - **DSKBYTR** stays fed from the serializer (H-G5.5).
   - **Overflow on read** (a word completing with the FIFO full) drops the
     **newest** word and counts it. This is **C-DM9**, a disclosure
     convention: unsourced, and unreachable at the admitted rate with depth 3
     and live sampling (addendum 2). vAmiga drops the oldest (evidence
     `:302`); WinUAE stalls rotation (`:219`), an emulator device not
     imported.
   - **Underrun on write** (a word boundary with the FIFO empty) records no
     new word and counts it. This is **C-DM10**, also unreachable at the
     admitted rate.
   - **What this rules out.** The primary floor excludes pacing the drive to
     the controller, and drive-side flow control: the interface has no signal
     for either.
   - **ADR-0031 amended**, as listed under Amends. `sizeof(am_machine_t)`
     grows by the FIFO, asserted at Gate 3.
3. **The index on CIA-B FLAG.** A new entry, `am_cia_flag_input(am_cia_t *)`,
   raises ICR bit 4 (`AM_CIA_ICR_FLAG`, `include/aminds/am_cia.h:64`)
   through `icr_raise` (`src/machine/am_cia.c:77-83`).
   - **Why an edge is enough.** node0132, fetched for this draft
     (sha256 `a4f2c176…`): *"FLAG is a negative edge-sensitive input … Any
     negative transition on FLAG will set the FLAG interrupt bit."*
   - **How it reaches the CPU.** The chipset's existing CIA-B edge block
     turns the `irq_line` into EXTER (`am_chipset.c:9565-9569`). The drive
     tick runs after that block, so the interrupt is seen **one colour clock
     later**. That latency is named, not hidden.
   - **Width.** The pulse width is not modelled.

### D5 — The write path, the decoder, and writes-quiet

1. **Recording.** In a write transfer, at each word boundary, the drive
   takes `am_chipset_disk_output` (`am_chipset.c:3214-3219`). It stores the
   word at `drv_word` in the track buffer, sets `drv_trk_dirty`, and
   stamps `drv_last_write_cck`. It does so only with SEL0\* low, the motor
   on and a medium present. The word is the FIFO's oldest (D4.2).
2. **When decoding happens.** The dirty buffer is decoded into the medium in
   three places:
   - when the controller's write transfer ends **and the FIFO has drained**
     (H-G5.4). Decoding at the last RAM fetch would lose the words still
     queued;
   - before any re-synthesis, so a head or side change never discards
     writes;
   - on eject.
   - **Why at the end of a transfer.** Trackdisk flushes whole tracks, *"when
     … you request that a different track be used … or until the user
     requests that an update be performed"* (`rkrm_…txt:345-348`). But a
     parked head may never move, so decoding on track change alone would
     leave writes-quiet false indefinitely.
3. **The decoder** is the inverse of D2, and deterministic.
   - **Scan.** It scans the circular buffer for `$4489 $4489`.
   - **Checks.** It decodes the info longword and requires `$FF`, track =
     `2·drv_cyl + drv_side`, and sector < 11. It then checks both G1
     checksums.
   - **Applying a sector.** It applies each valid sector's 512 bytes at the
     G4 offset, and advances `generation` **only if those bytes differ**.
   - **What is lost.** Labels and the "sectors until end of write" byte are
     not persisted, because the ADF has no room. RKRM node00DE says trackdisk
     *"does not interpret this data"* (`rkrm_…txt:193-195`). This is
     **C-DM7**.
   - **Invalid sectors.** A sector that fails a check leaves the medium's
     bytes unchanged. It is counted in `drv_bad_sectors`, which is readable
     for tests and for R0463's print. This is **C-DM8**, and it covers a
     non-AmigaDOS write.
4. **Writes-quiet.**
   `am_machine_disk_writes_quiet(const am_machine_t *, int *quiet, uint64_t *last_write_cck)`.
   - **`quiet` is 1** when no write transfer is armed on DF0, the FIFO is
     empty and the track buffer is not dirty, or when there is no medium.
   - **By construction, quiet = 1 means every decodable guest write is
     already in `bytes`.**
   - **R0463's rule.** R0463 applies its own interval to `last_write_cck`,
     and writes back when `generation` differs from the one it last wrote.

### D6 — Eject and insert

- **The calls.** `am_machine_disk_insert(machine, medium)` and
  `am_machine_disk_eject(machine)`. They return `AM_ERROR_INVALID_ARGUMENT`
  on NULL and are **legal only between machine steps**, which is ADR-0059's
  stop point, C-SW1.
- **Eject:**
  1. decodes a dirty buffer;
  2. sets the pointer to NULL;
  3. sets `drv_chng` (*"The signal goes low whenever a disk is removed"*,
     `:308-309`);
  4. invalidates the track.
- **Insert:**
  - sets the pointer and invalidates the track;
  - leaves CHNG\* low until a step (D3.4).
- **Not implemented:** the user command path for a swap. Per ADR-0059 D10 it
  belongs to a later input release.

### D7 — Acceptance

1. **Host tests** in `tests/machine/test_disk_drive.c`, registered in
   `verify`. They use harness-supplied synthetic media only, never a
   Commodore image.
   - **(a) Vectors.**
     - one sector's full MFM words for a known pattern: G1, G3 and D2.4's
       bit reading;
     - encode → decode round-trips over all 1,760 sectors;
     - one clock-bit case at the buffer wrap.
   - **(b) Sense lines.**
     - a step moves the head and clears CHNG\* only with a medium;
     - the latch holds across `am_machine_reset` and the RESET instruction;
     - TK0\*, and the refusal to step outward at 0;
     - the motor latches on the SEL0\* edge and turns off on RESET;
     - RDY\*;
     - the side polarity;
     - ADR-0055 D5's eleven cases, re-read against the new DF0 row.
   - **(c) Timing.**
     - one index per 6,334 words (PAL) and per 6,392 (NTSC);
     - an index only with the drive selected;
     - FLAG → EXTER.
   - **(d) Controller path (D4.2):**
     - a read DMA with WORDSYNC delivers a full track with no lost word,
       across line boundaries, at 112 CCK per word;
     - the FIFO never exceeds three words, and C-DM9 and C-DM10's counters
       stay at 0 at the admitted rate;
     - DSKBLK fires per H-G5.4 on read and on write;
     - DSKBYTR's byte-ready flag is unaffected by the FIFO (H-G5.5);
     - a write DMA's words land contiguously;
     - decode happens at the transfer's end;
     - `generation` moves only on a change;
     - writes-quiet transitions;
     - eject during a dirty track loses nothing.
   - **(e) Determinism.** Two machines with identical media and input
     compare equal: memcmp of the machines, plus `bytes` and `generation`.
   - **(f) Structure.**
     - `sizeof` asserted at the compiler's figure;
     - a check that `am_disk_medium_t` appears in `src/machine/` only via
       the bus pointer.
2. **Kickstart 1.3 on the host.** The run happens outside `verify`, because
   the ROM and the image never enter the tree. It uses the readiness
   instrument (`research/Historical_Boot_Readiness/tools/ks_dryrun.c`),
   extended only by loading a medium into caller storage.
   - **Instrumentation:** trackdisk's `io_Error` is not visible to the
     instrument. The run prints DSKBLK, DSKSYN and INDEX counts, the head
     cylinder and side per step, and the DSKLEN values armed.
   - **Pre-declared:**
     - **GO:** Workbench 1.3's screen is drawn from `Wb13_1.adf` within a
       frame count Gate 1 declares;
     - **NO-GO:** the insert-disk hand redrawn, or a stall.
   - **Diagnosis on NO-GO.** The run is re-read at trackdisk's error codes,
     mapped to the addendum's table (`research_gate0.md:424-431`):
     - 24/25 → G1;
     - 21/22 → G3;
     - 23/27 → G4;
     - 26 → G2a.
     - How the code is obtained is Gate 1's: a breakpoint on the I/O
       request's `io_Error`, or a guest-side reader. **It is not assumed
       here.**
   - **Also:** ADR-0055 D6's GO line is re-run with **no medium**, as a
     regression check on the empty posture.
3. **The write test (host).** A guest-side write on a scratch copy of a
   synthetic or Workbench image, read back through Kickstart after a
   re-synthesis.
   - **What it confirms:** H-DM1, G2a's track length against a real write,
     and C-DM8's counter at 0.
4. **Board validation** is Francesco's, and needs R0463. The image announces
   its name. The run shows:
   - Workbench 1.3 booting from `/aminds/disks/`;
   - a guest write (for example, a file saved from the Shell), then
     writes-quiet, then R0463's write-back line;
   - after a power cycle, the file is present;
   - the `generation`, writes-quiet and `drv_bad_sectors` values printed at
     the write-back.

### D8 — This ADR's side of ADR-0059 D10

| R0463 needs | R0462 provides |
|---|---|
| the medium's storage | `am_disk_medium_t.bytes`, owned by the stage (D1); R0463 loads and writes back through it |
| writes-quiet | `am_machine_disk_writes_quiet` plus `generation` (D5.4) |
| eject/insert | `am_machine_disk_insert` / `_eject`, between steps only (D6) |
| the decoder of written MFM | internal (D5.3); **R0463 never calls it**, and it sees decoded bytes whenever `quiet` = 1 |
| an insert call usable between reset and the first step | `am_machine_disk_insert`, legal between steps (D6), including before the first step |
| a change indicator since a given mark | `am_disk_medium_t.generation` (D1.1): R0463 records it at each write-back and compares |

**R0463's constraint.** The load precedes the first
`am_machine_disk_insert`. The machine never reads the card.

## Alternatives rejected

- **(A) The medium inside `am_machine_t` or `am_chipset_t`** (D1.4): size,
  stack margin, reset semantics, and the no-pointer rule.
- **(B) A peer `am_drive_t` component**, ADR-0022 alternative (E), whose
  revisit trigger names *"drive"*. It needs a memory→drive path for the sense
  lines (`am_memory.c` holds only the chipset), plus its own reset and
  equality plumbing. **D1/D4 keep the drive in the chipset** that already
  owns both CIAs and the controller.
- **(C) On-demand word synthesis, with no track buffer.** Read-after-write
  would need a second structure anyway.
- **(D) Synthesis from vAmiga's no-gap layout.** RKRM node015B says a gap
  exists.
- **(E) Decoding only on a track change.** Writes-quiet could stay false
  indefinitely (D5.2).
- **(F) Changing `am_chipset_tick`'s signature to pass the medium:** seven
  test callers, for one pointer.

## Consequences

- **Blast radius:**
  - `am_chipset_t` (the track buffer and drive scalars);
  - `am_bus_t` (one pointer);
  - `enter_one_cck` (one call);
  - `am_chipset_disk_sense`'s body;
  - one new CIA entry, one new public header, three machine entries;
  - `sizeof(am_machine_t)` at two assertion sites;
  - ADR-0055, ADR-0031 and ADR-0022 annotated in place.
- **Behaviour change with no medium:** none, by construction. No medium
  means no words and no RDY\*. The index needs the motor, and the ROM leaves
  the motor off with DF0 empty (ADR-0055's PRB log). **D7.2 re-measures this;
  it is not assumed.**
- **ADR-0031's validated controller behaviour is amended** (D4.2). Under
  §28.3 that is inside this release's scope only because its objective
  cannot be met otherwise. R0416's controller tests that assume the one-word
  buffer must be re-derived at Gate 3 against the FIFO. Their list is Gate
  3's: a repository sweep for `dsk_datpend` and `dsk_dat`.

## Register

| item | class | owner | trigger |
|---|---|---|---|
| G1, G2a, G3, G4 | hypotheses | R0462 | D7.2 error codes, or GO |
| G2b (300 RPM, 7 CCK per cell) | hypothesis | R0462 | a track-length or index-period mismatch in D7.2/D7.3, or on the board |
| H-DM1 | hypothesis | R0462 | D7.3 applying fewer than 11 sectors per write transfer |
| H-G5.1 FIFO depth 3 | hypothesis | R0462 | a lost word in D7.1(d) or D7.2; hardware evidence of Paula's depth |
| H-G5.2 live per-slot sampling (WinUAE's once-per-line recorded as dissent) | hypothesis | R0462 | hardware evidence of DMAL request timing; a D7.2 failure traced to it |
| H-G5.4 DSKBLK instants (write-side vAmiga dissent) | hypothesis | R0462 | a trackdisk write failure traced to the DSKBLK instant; hardware evidence |
| H-G5.5 DSKBYTR fed from the serializer | hypothesis | R0462 | software reading DSKBYTR during a DMA transfer failing |
| C-DM9: read overflow drops the newest word, counted | convention | Platform Input | the counter > 0 on any run |
| C-DM10: write underrun records no word, counted | convention | Platform Input | the counter > 0 on any run |
| CC-27 dissent: both emulators return no buffered data on a CPU read of $008 | recorded dissent, no change | Platform Input | hardware evidence |
| ADR-0031 decision 5 bug 2 dissent: WinUAE master models "last word may not come in" as a FIFO race | recorded dissent, no change | Platform Input | hardware evidence; software depending on the bug |
| R0416 tests re-derived against the FIFO | owed | R0462 Gate 3 | Gate 3 |
| C-DK1 | retired | — | — |
| C-DK2, narrowed to motor-off RDY\* with a medium | convention | Platform Input | a program running identification on SEL0\*, or evidence of an internal drive's ID answer |
| C-DM2: head clamped at cylinder 79 | convention | Platform Input | a program stepping past 79, or hardware evidence |
| C-DM3: step on the falling edge | convention | Platform Input | hardware evidence; a program whose select changes mid-pulse |
| C-DM4: step, reversal and settle not enforced | convention | Platform Input | software relying on a too-fast step failing |
| C-DM5: zero spin-up | convention | Platform Input | software timing RDY\* after motor-on |
| C-DM6: cylinder 0 at power-up | convention | Platform Input | software reading TK0\* before any step |
| C-DM7: labels and sector offset not persisted | convention (ADF limit) | Platform Input | a program using `iotd_SecLabel` |
| C-DM8: invalid written sectors not applied, counted | convention (ADF limit) | Platform Input | `drv_bad_sectors` > 0 on any run |
| I-DM1: a refused step resets CHNG\* | interpretation | Platform Input | disk-change detection failing in D7.2, or hardware evidence |
| I-DM2: node0110's reset "write-protect flip-flops" are not WPRO\* | interpretation | Platform Input | evidence of WPRO\* after reset |
| FLAG seen one colour clock after the index | disclosed latency | Platform Input | any index-timed software failing |
| The drive tick's per-CCK cost | measurement | R0462 Gate 4 | Gate 4 |
| Medium outside the machine struct: serialisation covers two objects | consequence | Platform Input | a save-state feature |

## Decisions for Francesco

1. **D1 — where the medium lives** (§6.3, core architecture).
   - **Recommended:** caller-owned `am_disk_medium_t` in static storage, with
     a pointer on `am_bus_t`.
   - **Alternatives:** inside `am_machine_t` (rejected: +880 KiB, reset
     semantics, the no-pointer rule); a peer `am_drive_t` component (ADR-0022
     (E): more plumbing, and the sense lines would need a memory→drive path).
   - **What it means:** the machine's state is no longer one struct. A saved
     machine needs its medium too.
2. **D4.2 — amending ADR-0031, which you ratified.**
   - **What:** the disk controller gains a three-word FIFO between the
     serializer and the DMA slots, with flow control on Paula's side sampled
     at each slot.
   - **Why:** the shipped one-word buffer loses about half the drive's words
     at the real rate. The primary sources require at least two words and
     Paula-side flow control. Both emulators use three.
   - **Cost:** R0416's validated controller tests must be re-derived against
     the FIFO. The depth and sampling are hypotheses until Kickstart reads
     and writes synthesised tracks without loss.
3. **D3.4 — C-DK2 is narrowed, not retired.** ADR-0055 D4 said release 2
   would retire it. The drive layer gives no knowledge of what an internal
   drive answers with the motor off. **Please confirm you accept the
   narrowing instead.**
4. **New public surfaces** (§6.3 and §14.2 boundaries):
   - the header `include/aminds/am_disk_medium.h`;
   - `am_machine_disk_insert` / `_eject` / `_writes_quiet`;
   - `am_cia_flag_input`.
   - **What they mean:** these are the machine side of the storage boundary
     ADR-0059 D9 asks you to ratify. **No HAL header is touched by this
     ADR.**
