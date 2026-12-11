# ADR-0061 — The drive and the medium: DF0 with a diskette

- **Status:** **RATIFIED by Francesco, 2026-09-16 ("Ratifico ADR-0061 rev 8"), revision 8.** **AMENDED by Amendment A4 (R0584), RATIFIED by Francesco 2026-12-10 ("a: ratifico A4 (Recommended)"): the motor latch takes the motor ON if MTR* was low in the previous pin state OR is low in the new one (C-DM11 amended to C-DM11', Decision 3.4 and its register row annotated in place; CONV-DT1's PB7 sentence annotated). **AMENDED by Amendment A3 (ADR-0091, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"):** in a build with AM_EXT_DRIVES, DF1-DF3 are three more drives of the same code (D3.1, D3.4-D3.6, D4.4, D6 noted in place), A1's closure row P7 is restated and E-DT1 / CONV-DT1 are widened to PB0-PB5 with PB6 and PB7 read live. Gate 2 attempt 6 (blind, Opus) returned PASS WITH CONDITIONS and its conditions are applied; the reviewer judged a seventh attempt unwarranted.
  - **Review history:** `releases/R0462_Drive_And_Medium/docs/adr_history.md`
    (eight revisions, six blind Gate 2 attempts, every disposition, and the
    session's own errors).
  - **Annotated at Gate 5** (2026-09-16), from R0462's Gate 4 measurements;
    neither changes a decision or a criterion:
    - **D4.6's *"inserted before the stage"* cannot be taken literally.**
      `am_machine_disk_insert` refuses an uncomposed machine
      (`am_machine.c:669-671`), and every measured run composes its own
      machine (`guest.c:361`, `:476`), whose power-up posture is no diskette
      — so an insert written there would fail or be undone, and the reading
      would be taken with an empty drive. The one insert call is made at the
      run's first drain callback, still in `main.c`, on the caller-owned
      static medium, between two steps as D6 requires.
    - **H-DM1's second clause is falsified by measurement.** A real
      Kickstart write is **6,815 words** against a 6,334-word PAL track,
      **1.076 revolutions**, so every real write saturates the run and
      exercises the seam D5.1/D5.3 define — eight times at Gate 4 with no
      bad sector. Its first clause (one transfer per track) holds.

    > **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** "No bad sector" could not have shown the loss of a valid sector: `bad_sectors` counts only an invalid sector wholly inside the run, and a refused sector is neither applied nor counted. Eight saturated writes with the counter at 0 were compatible with one valid sector refused in each of them (A2 Amends 5).
  - **The controller FIFO lives in R0464's ADR-0031 Amendment A1**
    (**revision 6, RATIFIED by Francesco 2026-09-16**), under §28.3. This ADR uses the controller's drive boundary as that amendment defines it, now against ratified text. Attempts 3 and 4 ran in parallel with A1's own attempts, which is how A1's serializer defect was found.
- **Release:** R0462, milestone Platform Input.
  - Gate 0: `releases/R0462_Drive_And_Medium/docs/research_gate0.md`
    (addenda 1 and 2).
- **Model:** revisions 1–2 were drafted by a subagent and the main session;
  revisions 3–7 were written in the main session. The main session's model
  is the one its own environment reports (Opus 5, `claude-opus-5`), recorded
  in each commit's trailer; the user settings name `claude-fable-5-1[1m]`,
  which did not govern these sessions (rule 14 (a)). Effort was not
  configured, and every Gate 2 run so far also had effort unconfigured
  (recorded as unknown).
- **Depends on:**
  - **ADR-0031 Amendment A1** (R0464, revision 6, **ratified 2026-09-16**): the FIFO, the controller's
    own write serializer clock, and the semantics of
    `am_chipset_disk_input`, `am_chipset_disk_output` and
    `am_chipset_disk_write_state`. R0464 is integrated first.
  - **ADR-0060 S6** (ratified): WinUAE and vAmiga are admitted for G1, G2a,
    G2b, G3 and G4, and **not** for other drive mechanics
    (`0060:355-362`).
  - **ADR-0059** (ratified, revision 7): D9's medium ownership (`0059:550`)
    and D10's six dependencies (`:553-563`).
- **Amends, if ratified:**
  - **ADR-0055 D2**, its DF0 row: it becomes the drive's state. C-DK1 is
    retired; C-DK2 is **extended** to the with-medium case (D3.5).
  - **ADR-0055 D4**: its handed-over question m-8 (does an empty or
    deselected drive deliver words?) is answered (D4.3).
  - **ADR-0031 decision 9**: its step/side/motor deferral (`0031:314-320`)
    is discharged. Decision 2's boundary (`0031:122`) is used as A1 amends
    it.
  - **ADR-0022 D5**: its FLAG-source deferral is discharged for CIA-B.
  - **It does not amend ADR-0023 D6.** Drive state is not chipset state,
    and the drive reaches chip internals only through named chipset
    entries (D4.4).

## Context

The Paula-side controller exists (R0416). R0464 makes it carry a real
drive's rate. DF0's sense lines answer "present and empty".

**Nothing supplies a medium, and nothing calls the controller's drive
boundary.** The objective is the release's own: *Kickstart 1.3, from cold
reset, loads and runs Workbench 1.3 from a disk image, on the Raspberry
Pi 4.*

Francesco's constraints:
- images come from the SD card;
- guest writes persist;
- R0463 needs six things from this release (ADR-0059 D10, `0059:553-563`):
  1. the medium's storage;
  2. an insert call usable between reset and the first step;
  3. a writes-quiet query;
  4. a change indicator since a given mark;
  5. an eject/insert interface;
  6. the decoder of the guest's written MFM.

### Hypotheses and interpretations (§4.3.1), named once and cited at each use

| id | statement | source (grade) | confirmed by |
|---|---|---|---|
| **G1** | Header checksum = XOR of the odd and even halves of the 5 header longwords; data checksum = the same over the 128 data longwords | WinUAE, vAmiga (one hypothesis; `research_gate0.md:387`, `:394-396`) | D7.2 host run: no `TDERR_BadHdrSum` (24) or `TDERR_BadSecSum` (25). Stays a hypothesis under Platform Input with a hardware trigger (ADR-0060 S6: *"only a convention with a hardware trigger"*, `0060:347`) |
| **G2a** | A 350-word `$AAAA` gap before sector 0; 6,334 words per track on PAL, 6,392 on NTSC | WinUAE `disk.cpp:76-81` (evidence `emulator_disk_format_g1_g2a_g3_g4.txt:155-159`); **vAmiga dissents** (no gap) | as G1 (26 = `TooFewSecs`); hardware trigger |
| **G2b** | 300 RPM; 7 colour clocks per bit cell | WinUAE `disk.cpp:74-77` (evidence `:153-156`); ADR-0060 S6 (`0060:361`) | as G2a |
| **G3** | A clock bit is 1 only between two 0 data bits, across the whole stream | WinUAE, vAmiga (`research_gate0.md:388`) | D7.2 (21, 22); hardware trigger |
| **G4** | ADF offset = `(2·cyl + side)·5632 + sector·512`; header `$FF`, track, sector, `11 − sector`; label zero | WinUAE, vAmiga (`research_gate0.md:389`) | D7.2 (23, 27); hardware trigger |
| **H-DM1** | Kickstart 1.3 writes a track as one write transfer, no longer than one revolution | inference from RKRM node00DF, *"all I/O to the disk is done a track at a time"* (`rkrm_devices_disk_format_and_trackdisk.txt:317-319`) | D7.3 |
| **I-DM1** | A step refused at track 0 still resets CHNG\*. **Unresolved between two readings** (D3.5) | Table 8-5, *"a step pulse"* (`ahrm_disk_nodes.txt:309-310`); node0110, *"Flop is reset when drive is selected and the head stepped"* (`:490-493`), leans the other way | D7.1(b) swap test; hardware evidence |
| **I-DM2** | the *"write-protect flip-flops"* that node0110 says drives **set** at reset are an internal write inhibit, not WPRO\* | `ahrm_disk_nodes.txt:486-488` | evidence of WPRO\* after reset |
| **I-DM3** | node015C's *"Even bits are shifted left one bit position"* is realised as odd half `(L>>1) & $55555555` and even half `L & $55555555` (WinUAE, evidence `:42-44`). The literal wording matches no bit numbering under this reading | `rkrm_…txt:135-140`, read with the emulators | D7.2 only; hardware trigger |
| **I-DM5** | A deselected, stopped or empty drive delivers **no words** to a read, so a read armed on it waits (D4.3) | no source: node01AA gives *"A selected drive will put out read data on this line"* (`ahrm_disk_nodes.txt:550`) and is silent on what Paula assembles from an undriven line. **Both emulators dissent, differently per case** (D4.3's table); for a deselected DF0 both shift zero words and complete a non-sync read | hardware evidence of Paula's serializer on an undriven read line |
| **I-DM4** | INDEX pulses only from a **selected** drive with the motor on **and** a medium present (the index needs the disk), although node01AA reads *"once for each revolution of its motor"* | `ahrm_disk_nodes.txt:537-539`; node01AA, *"A selected drive pulses"* | software timing INDEX with no disk; hardware evidence |

> **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** H-DM1's second clause is already falsified (the annotation at the Context); its consequence for D5.3, that the saturated case is the **usual** case, is what A2 corrects the inside test for (A2 Amends 2). H-DM1's Register trigger has fired in the substance of its words (A2 Amends 3).

## Decisions

### D1 — The medium: caller-owned storage, attached by pointer *(Francesco's: core architecture, §6.3)*

1. **The type.** `include/aminds/am_disk_medium.h` defines
   `am_disk_medium_t`:
   - `uint8_t bytes[901120]`: 80 × 2 × 11 × 512 (RKRM node00DF,
     `rkrm_…txt:304-307`; the desk check, `adf_bootblock_desk_check.txt:9`);
   - `uint32_t generation`, advanced only when a decoded write changes
     bytes (D5.3). The machine never resets it; its marks are R0463's
     (D6).
2. **Ownership.** The caller owns it, in static storage. R0463 loads into
   `bytes` and writes back from it (ADR-0059 D9, `0059:550`).
3. **The pointer** is `am_drive_t.medium`, non-const because the decoder
   writes. NULL means no diskette.
4. **Why a pointer, against ADR-0016 B1.** ADR-0016 rejected *"Pointers to
   external buffers … breaks byte-wise snapshot determinism"*
   (`0016:55-56`) for the machine's **own** memory. B1 has two halves.
   - **Snapshot.** A diskette is not the machine's memory, it survives
     every reset, and it is swapped while the machine runs. Determinism is
     kept by construction: the machine never reads host time, and the
     medium's bytes change only through the decoder (D5) and R0463's load,
     which happens between steps. What changes is **snapshot scope**
     (§15.5): a snapshot is **machine + medium**, compared as two objects
     (D7.1(e)).
   - **Allocation and ownership.** Answered by D1.2 (one owner, static
     storage) and D6's exclusive-writer rule (one writer while inserted).
5. **Why the medium is not inside `am_machine_t`.**
   - 880 KiB against a struct asserted at 1,320,176 bytes
     (`src/hal/rpi4/main.c:171`, `mmu.h:22`).
   - A host stack margin already *"~2.6×"* (`0016:67-68`).
   - Every equality helper would carry 880 KiB: 18 test files hold one.
6. **The pointer is state, not wiring** (Gate 2 attempt 2, C-4).
   - Insert and eject are guest-observable input events, so the pointer is
     not one of ADR-0015 D8's pointers *"set once at init and never
     change"* (`0015:340-344`).
   - **Why it survives `am_machine_reset` and the RESET instruction:** the
     diskette physically stays in the drive through both. A reset does not
     eject.
   - `am_drive_init` sets it to NULL. A medium is therefore inserted
     **after** `am_machine_init`; ADR-0059 D3's insert in `ks_on_start`
     comes after it.
   - D7.1(e) compares `medium != NULL` across machines explicitly, because
     the existing helpers would exclude a pointer.

### D2 — Track synthesis

1. **One track buffer, in `am_drive_t` (D3.1),** sized for NTSC's 6,392
   words.
   - **Its identity:** `trk_cyl` and `trk_side` record which track the
     buffer holds. Encoding and decoding use them, never the head's current
     position.
   - **On PAL**, the words from 6,334 to 6,391 are zero and are never
     delivered, so the buffer's content is deterministic.
2. **When synthesis happens:** only at a word boundary that finds the track
   invalid, or `trk_cyl`/`trk_side` different from the head's cylinder and
   side, **with DF0 selected, the motor on and a medium present**.
   - Insert and eject only **invalidate** the track (D6); they never
     synthesise.
   - A deselected drive's side changes (SIDEB\* reaches every drive) never
     synthesise.
   - A dirty buffer is decoded first (D5.2).
3. **Layout (G2a):**
   - a gap of 350 words of `$AAAA` on PAL, or 408 on NTSC (WinUAE
     `FLOPPY_GAP_LEN`, evidence `:159`);
   - then sectors 0–10, 544 words each, with no inter-sector gaps (RKRM
     node015B: *"Nulls written as a gap, then 11 or 22 sectors of data. No
     gaps written between sectors."*, `rkrm_…txt:59-60`, which states no
     length);
   - track length 6,334 or 6,392 words, from the profile's clock (G2b;
     evidence `:153-156`).
4. **Each sector** follows node015B's structure (`rkrm_…txt:64-81`):
   - `$AAAA $AAAA`, then `$4489 $4489`;
   - the info longword (G4);
   - a zero label;
   - the checksums (G1);
   - 512 data bytes.

   Encoding is odd halves then even halves (node015C, I-DM3). Clock bits
   follow G3, **including the wrap from the last word to the first**
   (C-DM12).
5. **The index is at word 0**, the start of the gap. That is WinUAE's
   choice (evidence `:166`); vAmiga places it at sector 0. Carried with
   G2a.

### D3 — The drive mechanism (AHRM only; ADR-0060 S6 excludes the emulators, `0060:362`)

1. **Where the state lives: `am_drive_t drive`, a member of
   `am_machine_t`, reached through a bus wiring pointer** (alternative I,
   adopted after Gate 2 attempt 2, C-2).
   - **The established pattern.** `am_machine_t` owns the components; the
     bus holds wiring pointers to them, set at init and never changed
     (ADR-0015 D1/D8; `am_bus.c:355-362` for `timing` and `chipset`).
     `am_machine_init` wires it through the bus's own entry,
     `am_bus_drive_attach(&machine->bus, &machine->drive)`, as
     `am_bus_display_attach` wires the sink the bus owns
     (`am_machine.c:132`), after `am_bus_init`; `am_bus_reset` keeps it
     with the other wiring (its *"Bookkeeping only"* contract, `am_bus.c:371`,
     is unchanged).
     A bus without a drive (bench tests) has `drive == NULL`, and
     `enter_one_cck` skips the drive tick.
   - **Why not the chipset.** `am_chipset_reset` resets every chipset
     field (`am_chipset.c:396-406`), and it runs on the RESET instruction
     because *"external reset resets the WHOLE chipset"* (ADR-0023 D6;
     `am_machine.c:421-422`, `:462-463`). A drive's change latch and head do
     **not** reset on DRESB (D3.2).
   - **Why not by value on the bus** (revision 3). The bus is the
     arbitration component; embedding a 12.8 KB device in it widens its
     responsibility (§14.2, §15.6), and `external_ipl`, the cited precedent,
     is a one-byte connector level, not a device.
   - **The sense lines can reach it.** `am_memory.c` holds the bus
     (`include/aminds/am_memory.h:218`), and the sense-line refresh is
     called from there (`am_memory.c:599-600`); it obtains the drive's sense value through a bus entry (D3.6), not by dereferencing `bus->drive`.
   - **The fields:**

     | field | meaning |
     |---|---|
     | `medium` | the diskette, or NULL (D1.6) |
     | `cyl` | head cylinder |
     | `side` | selected side |
     | `motor` | the motor latch |
     | `chng` | the change latch; set means CHNG\* low |
     | `prev_pins` | PB0–PB3 and PB7 at the last sample |
     | `rot_cck` | position within the current word |
     | `word` | current word position on the track |
     | `trk[]`, `trk_cyl`, `trk_side`, `trk_valid`, `trk_dirty` | the track buffer and its identity |
     | `wspan_first`, `wspan_len`, `wspan_last`, `recording` | the current written run and its last stored position (D5.1) |
     | `last_write_cck` | the last recorded write, in colour clocks |
     | `bad_sectors` | the C-DM8 count |

2. **Reset mapping, entry by entry and field by field** (Gate 2 attempt 2,
   C-3). The three entries are distinct.

   | field | `am_machine_init` (power-up) | `am_machine_reset` (power-up posture) | the RESET instruction (DRESB) |
   |---|---|---|---|
   | dirty track | — | decoded first (D5.2) | decoded first (D5.2) |
   | `medium` | NULL | kept (D1.6) | kept |
   | `chng` | set: *"powered on, or whenever there is no diskette"* (`ahrm_disk_nodes.txt:561-562`) | set | kept |
   | `motor` | off | off | **off**: *"External disk drives should respond to DRESB- by shutting off their motor flip-flops and write protecting themselves"* (`:588-589`; *"All drive motors turn off after system reset"*, `:321-322`) |
   | `cyl` | 0 (C-DM6) | 0 | kept |
   | `side` | 0 | 0 | kept |
   | `prev_pins` | the reset pin level: a reset CIA-B has DDRB = 0, so PB0–PB3 and PB7 read 1 | the same | kept (see below) |
   | `rot_cck`, `word` | 0 | 0 | kept (the motor is off, so rotation stops) |
   | `trk_valid`, `trk_dirty` | 0, 0 | 0, 0 | `trk_valid` kept; `trk_dirty` 0 after the decode |
   | written run (`wspan_first`, `wspan_len`, `wspan_last`, `recording`) | empty | empty | empty after the decode |
   | `last_write_cck` | 0 | 0 (`am_timing_reset` rewinds the master clock, so a kept stamp would lie in the future) | kept (the RESET instruction does not rewind the clock) |
   | `bad_sectors` | 0 | 0 | kept |

   - **DRESB's write protection.** node0110 says drives *"set their
     write-protect flip-flops"* at reset (`:486-488`) and node01AA that
     external drives are *"write protecting themselves"* (`:588-589`). The
     model has no such internal inhibit: a write the guest arms after RESET
     is stored (**C-DM14**). `:588-589` speaks of *"External disk drives"*;
     node0110 is itself the *"External Disk Interface Specification"* (`:469`), so **both** write-protect sources describe external drives, which strengthens C-DM14 as a convention for the internal DF0. DF0's motor-off row rests on `:321-322`, *"All drive motors turn off after system reset"*.
   - **Call sites.** `am_machine_init` calls `am_drive_init`;
     `am_machine_reset` calls `am_drive_reset`; the RESET clause at
     `am_machine.c:462` calls `am_drive_dresb` after `am_chipset_reset`.
     `am_machine_shutdown` (`am_machine.c:585`) calls `am_drive_flush`,
     which decodes a dirty track, so a machine shut down with a pending
     track loses nothing.
   - **The RESET instruction's pin effect.** CIA-B's reset makes DDRB 0, so
     SEL0\* reads high at the next tick. If SEL0\* was low, that is D5.2's
     "SEL0\* going high" trigger. The track was already decoded by
     `am_drive_dresb`, so the second decode finds nothing dirty and does
     nothing. `prev_pins` is kept precisely so this edge is seen and
     harmless, rather than suppressed.
   - **DRESB's pulse length** (~17 µs, `:584-585`) is applied at the
     instruction boundary, not timed against the drive tick (Register).
   - **The keyboard hard reset** (DRESB per `:586-587`) is **not modelled**:
     the keyboard model excludes the A500 from Hard Reset
     (`am_kbd_model.c:421`). A Register row.

3. **Pins.**
   - **How they are read.** Through the chipset entry
     `am_chipset_disk_drive_pins` (D4.4), sampled once per colour clock in
     the drive tick (D4.1).
   - **ADR-0055's options, disposed of.** E2 rejected per-CCK *derivation*
     of the sense lines on cost (`0055:347-348`). The drive needs a per-CCK
     tick for rotation (G2b); its always-paid cost is bounded by D4.6's
     pre-declared criterion, with a named fallback. The sense lines stay
     derived at the PRA read (E5). E3, a CIA input-provider callback, is
     not taken: it would move board wiring into the chip's interface.
   - **No step pulse is missed.** A CIA write is an ESYNC cycle of at least
     5 CCK (ADR-0024 D2, `0024:86-92`). A pulse is two such writes, so its
     edges are at least 5 CCK apart. The other PB0–PB3 change paths are
     DDRB writes (also ESYNC cycles) and the CIA reset at RESET (at most one
     per instruction); PBON touches only PB6/PB7. None puts two PB0 edges
     inside one colour clock.
4. **Mechanism:**
   - **Motor.** The latch takes PB7 at SEL0\*'s falling edge (`:314-315`).
     When SEL0\* and PB7 change in the **same** PRB write, the latch takes
     the value after the write (**C-DM11**).
     *[R0584, ADR-0061 A4, RATIFIED 2026-12-10 ("a: ratifico A4 (Recommended)"): when SEL0\* falls the latch takes ON if PB7 was low in the previous pin state OR is low in the new one (C-DM11'); "high before, low after" still latches ON.]*
   - **Step** on PB0's falling edge while SEL0\* is low (C-DM3).
     - Direction: PB1 = 0 steps inward (`:334-336`). node0110 words DIRB
       differently from node01AA; that is a Register row.
     - Refused outward at cylinder 0 (`:305-306`).
     - Clamped at cylinder 79 (C-DM2).
     - Timing bounds are not enforced (C-DM4).
     - **SEL0\* and PB0 falling in the same PRB write** step the drive: the
       step is judged on the pins after the write, as C-DM11 judges the
       motor (**C-DM13**).
   - **Side** = 1 − PB2's pin (`:541-542`, `:330-331`). This assumes PB2
     drives SIDEB\* without inversion (a Register row).
5. **Sense lines** (these replace ADR-0055 D2's DF0 row; with SEL0\* high,
   the row is unchanged):
   - **CHNG\* = `chng`.** Set at power-up and on eject (*"goes low whenever
     a disk is removed"*, `:308-309`). Reset by a step with a medium present
     (*"until a disk is inserted AND a step pulse is received"*,
     `:309-310`).
     - **I-DM1, unresolved.** Table 8-5 says *"a step pulse"*; node0110 says
       *"when drive is selected and the head stepped"* (`:490-493`), which
       leans against a refused step at cylinder 0 clearing the latch. The
       model follows Table 8-5, because it is the section that defines the
       CHNG\* signal itself, while node0110 describes a pin table's note. The
       choice stays an interpretation with a hardware trigger, and the D7.1(b)
       swap test exercises it both at cylinder 0 and above.
   - **TK0\*** is low exactly when `cyl` = 0 (`:300-301`). **C-DK1 is
     retired.**
   - **RDY\*** is low when the motor is on and a medium is present (node0110
     pin 1, `:472-474`). Spin-up takes no time (C-DM5).
     - **C-DK2, extended.** ADR-0055's C-DK2 covered DF0's RDY\* with the
       motor off, for a drive with no medium (`0055:119`, `:157`). The internal
       drive's motor-off identification answer **with** a medium is not in
       the corpus either, so the row now covers both cases. This departs
       from ADR-0055 D4's "retires C-DK2" and is Francesco's.
   - **WPRO\*** stays 1 (ADR-0055 D2; ADR-0059 D5); see I-DM2.
6. **The sense lines cross as a value, not a pointer** (Gate 2 attempt 3,
   A3-C4).
   - `uint8_t am_drive_sense_bits(const am_drive_t *)` returns CHNG\*,
     WPRO\*, TK0\* and RDY\* for a selected DF0.
   - `am_chipset_disk_sense` takes that value instead of its constants
     (`am_chipset.c:3415`), passed from its one call site
     (`am_memory.c:599-600`). Memory obtains it through a bus entry,
     `am_bus_drive_sense_bits(const am_bus_t *)`. With `drive` NULL it
     returns **`$38`**, ADR-0055 D2's DF0-selected row (the value
     `am_chipset.c:3273` passes today), so bench buses behave exactly as
     before; `am_memory.c` gains no `bus->drive` dereference. The chipset
     keeps applying SEL0\* (`sel0 ? 0x3Cu : value`).
   - **ADR-0055 D5's cases are re-derived, not re-run unchanged.** With a
     drive at cylinder 0, TK0\* is low, so a composed machine reads `$28`
     where `tests/machine/test_disk_sense.c:384` expects `$38`. The bulk of
     the changed assertions are the eight `SENSE_DF0` comparisons, whose
     macro is `0x0Eu` with the comment *"CHNG\* low, the rest high"*
     (`test_disk_sense.c:74`): with a drive at cylinder 0 the comment is
     wrong and the value becomes `0x0Au`, and `:420` also asserts the cache
     `== 0xFBu`. Gate 3 lists every changed assertion with its reason.
   - **No two-way coupling.** The chipset reads no `am_drive_t` field and
     the drive reads no `am_chipset_t` field (D4.4); D7.1(f) checks both.

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** D3.1: `am_drive_t` gains `medium_id` (a 64-bit FNV-1a of the inserted medium's bytes, appended at the struct's end). D3.2: `medium_id` is 0 at init, kept by `am_machine_reset` and by the RESET instruction (`am_drive_dresb`), zeroed by eject (ADR-0069 D4).

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** D3.1: under AM_EXT_DRIVES `am_machine_t` also carries `am_drive_t ext[3]` (DF1-DF3) immediately after `drive`; every unit is initialised (`am_drive_init_unit`, its select bit $10/$20/$40, `external` 1, `unit` 1..3, identity fields kept by both resets) and the units the profile attaches are wired by `am_bus_drive_attach_unit`, at the one wiring site. D3.4: every test of SEL0* tests the drive's own select bit; a unit's stored pins are $87 plus its select bit (DF0's $8F unchanged). D3.5: an external drive answers RDY* LOW while its motor latch is off (the Amiga-standard identification, [INF]); with the motor on, as DF0; DF0 keeps C-DK2. D3.6: the sense value is composed by the bus as the AND of the selected attached drives' answers (ADR-0055 A2) (ADR-0091 D4.1-D4.4).

### D4 — The drive tick, the word boundary, the index and the boundary entries

1. **The drive tick.**
   - **Call site.** `enter_one_cck` calls `am_drive_tick(bus->drive,
     bus->chipset)` right after `am_chipset_tick` (`am_bus.c:127-132`), when
     `bus->drive` is not NULL and the chipset tick returned `AM_OK` (the
     `CHIP` bucket ends at `am_bus.c:98`; the failure return follows it).
     Gate 4 attributes the drive's share by a separate measurement.
     `am_chipset_tick`'s signature and its 14 test call sites in 6 files
     are untouched.
   - **Every CCK:** sample the pins (D3.3). With the motor on, advance
     `rot_cck`; every 112 CCK, advance `word` (G2b).
   - **At a word boundary, with SEL0\* low, the motor on and a medium
     present:**
     - synthesise if the track is invalid or its identity differs (D2.2);
     - **ask the controller** `am_chipset_disk_write_state` (ADR-0031 A1)
       whether it is writing. The drive infers DKWEB- from it;
     - **writing:** call `am_chipset_disk_output`. If it returns a word,
       store it at `word`, set `trk_dirty`, extend the written run and stamp
       `last_write_cck`. If it returns none while a run was being recorded,
       **the run ends** (D5.1–D5.2);
     - **not writing:** call `am_chipset_disk_input` with the word under the
       head (node01AA, `:550-551`). **No read call is made while the
       controller writes** (Gate 2 attempt 2, C-5): a writing head delivers
       no read data, WinUAE reads only when not writing
       (`disk.cpp:4646-4650`), and WinUAE master, after the pin, inhibits the
       WORDSYNC **interrupt** while the DSKLEN write bit is set (a commit
       title, `paula_disk_data_path_g5.txt:289`);
     - **index:** at `word` = 0 (I-DM4), call `am_chipset_disk_index`.
   - **Determinism (§4.4).** Integer arithmetic on the master clock only.
     Insert and eject are input events, recorded by colour clock.
2. **A write completes whatever the drive does** (Gate 2 attempt 2, B-1).
   - The controller clocks its own write serializer (ADR-0031 A1, item 6), so DSKBLK is raised inside `am_chipset_tick` whether DF0 is
     selected, spinning, loaded or ejected mid-write. The drive only
     **stores** the word the controller presents, and only when it is
     selected, spinning and loaded.
   - **Why:** flow control is Paula's and the drive has no handshake
     (addendum 2; ADR-0031 A1.1); *"Data is written only to selected
     drives"* (`ahrm_disk_nodes.txt:552-554`) says where data lands, not
     that Paula waits for a drive. The ratified R0416 controller completes a
     write with no drive (`am_chipset.c:5568-5600`).
   - **The emulators.** vAmiga's serializer runs on its own disk event,
     scheduled whether or not a drive is selected
     (`DiskControllerEvents.cpp:18-26`, `:46-47`, *"drive ? drive->config.rpm
     : 300"*), and writes to a drive only `if (drive)`
     (`DiskController.cpp:343-346`).
     **WinUAE agrees:** when no drive is accessing it runs the write
     serializer both with some drive selected (`disk.cpp:4657-4663`) and
     with none selected (`:4665-4671`, `(selected | disabled) == 15`).
     *(Revision 4 cited only `:4656-4662` and recorded a stall with every
     drive deselected; that was false, corrected after Gate 2 attempt 3,
     A3-B1.)*
   - **Equal periods.** The controller presents each word for exactly one
     serializer period of 112 CCK, and the drive's word boundary has the
     same period (G2b), so exactly one drive boundary falls in each
     presentation: every word is stored once, at contiguous positions. The
     R0464 sweep checks this at every phase and same-CCK order
     (`releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev4_result.txt`). Across re-arms the same sweep's re-arm runs check that every word is stored once, in order and before DSKBLK, but **not** contiguity (`fifo_rule_sweep_rev5_result.txt`), which a re-arm usually breaks (D5.2).
     The two figures must stay equal (Register).
3. **ADR-0055 D4's m-8, answered as an interpretation (I-DM5): an empty or
   deselected drive delivers no words to a read.**
   - **What is sourced.** *"A selected drive will put out read data on this
     line"* (`ahrm_disk_nodes.txt:550`); a stopped motor moves no surface;
     an absent diskette has no flux. **What is not:** what Paula's
     serializer assembles from an undriven, transition-free read line
     (ADR-0055 handed m-8 over as *"not in the corpus"*, `0055:94-96`).
   - **The model's reading.** The drive calls `am_chipset_disk_input` only
     in the D4.1 state, so no word arrives, and a read armed with DF0
     deselected, stopped or empty waits.
   - **What the emulators do.** Row 1 is Paula-side behaviour (what the
     serializer assembles with no drive), admitted under ADR-0027 A1.6(2) at
     hypothesis grade. Rows 2 and 3 come from the emulators' own drive
     models (`FloppyDrive::read8`, WinUAE's `drive_empty`), which ADR-0060 S6
     does **not** admit (*"other drive mechanics"*, `0060:362`): they are
     **consulted and recorded here, not admitted as evidence**.

     | DF0 | WinUAE (`disk.cpp`, pin `9fa67318…`) | vAmiga (pin `db1d4e5a`) |
     |---|---|---|
     | deselected (no drive selected) | zero bits, `disk_doupdate_read_reallynothing(cycles, false)` (`:4666-4668`, `:4209-4217`); words queued by `doreaddma` | zero bits: no selected drive, `drive ? drive->read8AndRotate() : 0` (`DiskController.cpp:283-286`) |
     | selected, motor off | random bits, `disk_doupdate_read_nothing` (`:4657-4660`, `:4245-4277`) | the same disk byte repeated: `read8AndRotate` rotates only `if (motor)` (`FloppyDrive.cpp:811-812`) |
     | selected, motor on, empty | zero bits: `if (!isempty)` adds no bit (`:4299`, `:4310`) | `$FF` bytes: `if (!disk) return 0xFF` (`FloppyDrive.cpp:799`) |

     **On the operative question the dissent is unanimous in all three
     cases:** both emulators deliver *some* word to the controller, so a
     non-sync read completes (vAmiga `DiskController.cpp:383-406`; WinUAE via
     `doreaddma`). They disagree only on the **content**, and for a
     deselected DF0 they agree there too (zero words).
     - **How far the difference reaches** (this session's reasoning, not a
       source): a WORDSYNC read on `$4489` cannot sync on zero words, on
       repeated `$FF` bytes or on a repeated disk byte, because the sync
       word's two bytes differ. The observable difference from I-DM5 is
       therefore confined to non-sync reads, plus WinUAE's motor-off random
       bits, which could match by chance.
   - **Why I-DM5 is kept (alternatives K and M).** No source decides the question, and the emulators disagree with each other in two of the
     three cases (rows 2–3, recorded and not admitted, are used here only to
     show that no emulator reading is safe to import, never to decide
     behaviour). Taking either would import a guess. Delivering words
     without a drive would also mean extending A1's controller clock to
     reads, which A1 does not specify, for a behaviour no source describes
     (§6.5). The interpretation stays open with a hardware trigger.

4. **The chipset boundary entries** (Gate 2 attempt 2, C-8). The drive
   selects no chip internals (ADR-0023 D6, *"the machine stops selecting
   chip internals from outside the boundary"*, `0023:283-285`).
   - `uint8_t am_chipset_disk_drive_pins(const am_chipset_t *)`: CIA-B's
     PB0–PB3 and PB7 pin levels (this ADR).
   - **The drive becomes a per-CCK participant** in the bus's terminating
     chain, so `src/machine/am_drive.c` is **added** to
     `tests/check_bus_discipline.sh`'s explicit participant lists, checks
     (2) and (3) (`:92`, `:131`), which enforce ADR-0013 D5 (no CPU reach)
     and ADR-0026's terminating chain. The script requires a new
     participant to be added deliberately (`:89-91`, `:127-129`).
   - `void am_chipset_disk_index(am_chipset_t *)`: a negative edge on CIA-B's
     FLAG (this ADR; it calls `am_cia_flag_input`).
   - `am_chipset_disk_input`, `am_chipset_disk_output` and
     `am_chipset_disk_write_state` (ADR-0031 A1).
5. **FLAG.**
   - `am_cia_flag_input` raises ICR bit 4 (`AM_CIA_ICR_FLAG`,
     `include/aminds/am_cia.h:64`) through `icr_raise`
     (`src/machine/am_cia.c:77-83`).
   - node0132: *"FLAG is a negative edge-sensitive input … Any negative
     transition on FLAG will set the FLAG interrupt bit."* (pinned, HTML
     sha256 `a4f2c176…`, in
     `releases/R0462_Drive_And_Medium/docs/sources/ahrm_node0132.txt`).
   - The chipset's CIA-B edge block (`am_chipset.c:9565-9569`) has already
     run, so EXTER is seen **one CCK later**. That delay is disclosed.
6. **Cost, with a pre-declared criterion and a named fallback** (Gate 2
   attempt 2, C-9).
   - **The always-paid cost.** Five pin bits sampled per CCK, about 3.5
     million times a second, even with the motor off.
   - **Criterion (Gate 4)**, from Francesco's 2026-09-04 ruling that
     real-time speed is fidelity:
     - **Mean:** RTF-3, busy+output ≥ **1.15×** real time, with the drive
       tick live and a medium inserted, against the frozen RTF-3 workload.
     - **Where it is measured** (Gate 2 attempt 6, A6-C1). RTF-3's workload is
       the R-PO +pacing stage, which is compiled out of the Kickstart image
       (`main.c:285` and `:959`), while the only insert site in the project is R0463's,
       inside the Kickstart stage (`0059:211-212`). The reading is therefore
       taken in the **standard (non-Kickstart) image's R-PO +pacing stage**,
       with a zero-filled static `am_disk_medium_t` inserted before the stage
       and the drive tick live — no SD card and no R0463. **R0462 Gate 3 adds
       that static medium and the one insert call**, so the criterion stays
       this release's own and is not blocked by R0463.
     - **Worst case: a residual, not a criterion** (Francesco's decision,
       2026-09-16, after Gate 2 attempt 5). The 1.15× mean is *"an
       AVERAGE-headroom necessary condition"* that does not prove every field
       fits its budget (`0052:184-190`), and ADR-0052 C3 already carries that
       gap as a residual rather than a gate. The same treatment applies here:
       **the mean is the only go/no-go**, and the per-field worst case is a
       Register residual with an owner and a concrete trigger. The existing
       per-field lead instrument (`lead_min5_us`, `main.c:837-841`,
       `am_audio_rs_window.h:66`) is **not** made a criterion: its window is
       the Kickstart stage's [prime, t = 60 s] and it already reads negative
       with no drive at all, from the 5 s status prints (R0454 boot 4,
       `lead_min5_us=-8535`,
       `releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log:45`),
       while ADR-0059 D3 deliberately places write-back stops outside that
       window (`0059:221-225`). Gate 4 still **reports** that reading as
       information, taken in the Kickstart stage of Francesco's board
       session — the same sitting as RTF-3, not the same run.
   - **Fallback, if the criterion fails.** Event-sampled pins: PB0–PB3
     and PB7 change only through CIA-B PRB/DDRB writes and CIA reset, and
     PB7 matters only at a SEL0\* edge. ADR-0055 E1's objection, that the
     event set is not closed, concerned the sense lines' inputs (DDRB writes,
     PBON underflows), not the drive's pins.
     - **Its constraints** (A3-C7, A4-C3): the drive must see **each** event's
       resulting PB0–PB3 and PB7 levels **in order**, not a flag, so a
       select-then-deselect pair between two drive calls still latches the
       motor and steps; it reads them through a named chipset query, never a
       chipset field; the chipset calls no drive function; the index must
       still fall at the same CCK; reads must still arrive every 112 CCK
       while selected, spinning and loaded; and D4.2's equal-period storing
       invariant must hold. What replaces the per-CCK call (for example a
       call from `enter_one_cck` only when the drive's next event CCK is
       reached) is the amendment's to define.
     - **Engaging it amends this ADR,** with its own Gate 2.
   - Synthesis and decode (about 6,334 words) run only at a word boundary
     with the drive selected, the motor on and a medium present.

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** D4.4: under AM_EXT_DRIVES the bus calls each attached drive at its own word boundary from ONE merged earliest-boundary word (`drv_next`, the minimum over the attached drives at every colour clock; a stale word refused loudly, ADR-0091 D4.7), through a new entry `am_drive_word_boundary_ex(drive, chipset, now, deliver, live_sel)` (`deliver` 0 suppresses the read word and the index, the two-selected convention decided in the bus, D5; `live_sel` DF3's live SEL3*, D4.6); `am_drive_word_boundary` keeps its signature and means deliver 1, live_sel -1. The drive still calls no am_bus_* function and reaches the chip only through the named chipset entries.

### D5 — The write path, the decoder, and writes-quiet

1. **Recording.** A **written run** is the contiguous sequence of word
   boundaries at which D4.1 stored a word. **Positions are taken modulo the
   profile's track length** (6,334 or 6,392): a run may cross word 0.
   `wspan_len` saturates at the track length: a run longer than one
   revolution covers the whole track, the later words overwrite the earlier
   ones. The drive records `wspan_last`, the last position it stored, and
   a saturated run's **seam** is the edge between `wspan_last` and the next
   position, whatever ended the run.
2. **Decoding into the medium** happens at **every end of a run**:
   - D4.1's write branch returning none after a stored word while the
     controller still reports writing: a C-F2 gap, a boundary with the
     DMACON gate shut, or the boundaries after a write re-armed while active
     that come before its new start (ADR-0031 A1 item 6: usual, not rare);
   - `am_chipset_disk_write_state` reporting "not writing" at a boundary
     while a run is open: the controller's completion, a disarm, and a
     write re-armed as a read. A write re-armed as a write keeps `writing` at 1, so
     it ends a run only through bullet 1's pre-start gap; when no gap occurs
     the run continues. A **disarm** ends the run in the same way: through
     bullet 1's gap or through "not writing" at a boundary, so a disarm
     followed by a write armed within about one word period (≤ 112 CCK) can
     leave the run open, which is what a continuous write looks like;
   - the RESET instruction, `am_machine_reset` and `am_machine_shutdown`
     (D3.2);
   - SEL0\* going high;
   - the motor latch going off;
   - eject;
   - before any re-synthesis.

   Each decode clears `trk_dirty` and closes the run. A later run on the
   same track opens a new one. This covers aborts and gaps, so writes-quiet
   cannot stay false with nothing armed (alternative E).
3. **The decoder** is the inverse of D2. It runs on `trk_cyl`/`trk_side`,
   never the head's current position.
   - **Scan, cyclically** (A3-C2). It finds `$4489 $4489` scanning the track
     buffer as a ring of the profile's length, so a sector spanning word
     6,333 → 0 is found. It decodes the info longword and requires `$FF`,
     track = `2·trk_cyl + trk_side` and sector < 11. It then checks both G1
     checksums.
   - **Scope.** It applies **only sectors lying wholly inside the closed
     run**, with the inside test also taken modulo the track length. Sectors
     outside it are still the medium's own bytes and are not re-applied. A
     sector straddling the run's edge (the remnant of a write shorter than a
     revolution, or split by a gap) is neither applied nor counted. For a
     saturated run, a sector straddling its **seam** mixes the latest words
     with earlier ones; it is neither applied nor counted either.

   > **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** Wholly inside, for a saturated run, is: every position of the ring is covered, so the span is inside unless the seam edge falls in its interior; the linear offset from `wspan_first` is compared with `wspan_len` only for a run shorter than a revolution (A2.D1). The trailing sector of a 6,815-word Kickstart write is applied.
   - **Applying.** A valid sector's 512 bytes go to the G4 offset.
     `generation` advances only if the bytes change.
   - **Not persisted:** labels and the sectors-until-end byte (**C-DM7**;
     RKRM node00DE: *"does not interpret this data"*, `rkrm_…txt:193-195`).
   - **An invalid sector wholly inside the run** leaves the bytes unchanged
     and increments `bad_sectors` (**C-DM8**).
4. **Writes-quiet:** `am_status_t am_machine_disk_writes_quiet(const
   am_machine_t *, int *quiet, uint64_t *last_write_cck, uint32_t
   *generation)`.
   - **The predicate, in controller terms.** `quiet` = 1 when
     `am_chipset_disk_write_state` reports **nothing pending** (not
     `dsk_active` in the write direction, no write word queued and no
     presented word; ADR-0031 A1, whose `pending` ignores read words in the
     FIFO) **and** `trk_dirty` = 0; or when there is no medium.
   - quiet = 1 therefore means every decodable guest write is in `bytes`.

   > **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** Until A2, the phrase excluded the trailing sector of a saturated run, which the decoder refused; quiet = 1 says that nothing is pending, and no counter could see a refused sector.
   - **With no medium** (A3-C6): `quiet` = 1, `*generation` = 0, and
     `*last_write_cck` is the drive's own field, which eject keeps, so
     R0463 can still see when the last write happened. `*generation` = 0 carries no meaning of its own here: R0463 owns the ejected `am_disk_medium_t` and reads its `generation` directly (no swap exists in R0463 today, `0059:567`).

### D6 — Eject and insert

- **The calls:** `am_status_t am_machine_disk_insert(am_machine_t *,
  am_disk_medium_t *)` and `am_status_t am_machine_disk_eject(am_machine_t
  *)`.
- **When they are legal:** only between machine steps, **including before
  the first step** (ADR-0059 D3). A NULL argument gives
  `AM_ERROR_INVALID_ARGUMENT`.
- **Eject:** decodes a dirty track, sets `medium` to NULL, sets `chng`, and
  invalidates the track. A write in progress continues in the controller
  and completes (D4.2); its words are not stored. Eject with no medium is a
  no-op returning `AM_OK`.

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** Restated unchanged; the board now **relies** on its second sentence (D8) and on its last (a failed load's recovery, D5).

- **Insert:** refused with `AM_ERROR_INVALID_ARGUMENT` when a medium is
  already present (eject first; a swap is always eject → load → insert).
  Otherwise it sets `medium` and invalidates the track; synthesis happens at
  the next qualifying word boundary (D2.2). `chng` stays set until a step
  (D3.5).

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** Unchanged; the model is untouched. **Amiga time may now pass between the load and the insert of a swap**, which D6's text allowed (the insert is a call "only between machine steps", `:595`) and no driver had used.

- **`generation` across a swap.** It belongs to the caller's
  `am_disk_medium_t` and is never reset by the machine. R0463 owns the mark:
  it records `generation` after a load and after each write-back, and
  compares against it (ADR-0059 D5).
- **The medium's exclusive-writer rule.** Between insert and eject only the
  decoder writes `bytes`. R0463 loads before insert and writes back only
  while quiet, reading `bytes` (ADR-0059 D5).

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The rule stands; two statements are added. **A host exception, in writing, for both drivers:** a driver may write a medium buffer only while no drive holds a pointer to it (the board's load between its eject and its insert; the exporter's load into the buffer it does not hold). **The write-back no longer reads `bytes`:** the host half writes the card from the published mirror, and only the machine half reads the medium (A2.D1, D2, D7).

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** Insert computes `medium_id`; eject zeroes it; a driver reads it through `am_machine_medium_id()` (ADR-0069 D4).

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** D6: under AM_EXT_DRIVES the machine's entries take a unit (`am_machine_disk_insert_unit`, `_eject_unit`, `_writes_quiet_unit`, `am_machine_medium_id_unit`; a unit above the profile's `ext_drives` is AM_ERROR_INVALID_ARGUMENT); the unit-less entries mean DF0; insert and eject end with the merged word's recompute (ADR-0091 D6.1, D4.7).

### D7 — Acceptance

1. **Host tests** in `tests/machine/test_disk_drive.c`, registered in
   `verify`, using harness-supplied synthetic media:
   - **(a) Vectors, from an independent source** (Gate 2 attempt 2,
     C-10(a)). Expected MFM words for one sector come from a generator
     written for this release from the RKRM node015B/015C text and G1, G3
     and G4's statements alone, in Python, committed with its output and
     hashes under `releases/R0462_Drive_And_Medium/docs/analysis/`. It
     shares no code with `am_drive.c`. Then: round-trips over all 1,760
     sectors; the wrap clock bit (C-DM12).
   - **(b) Mechanism:**
     - step and CHNG\* with and without a medium;
     - **a swap test** (eject, insert, step), at cylinder 0 and above
       (I-DM1);
     - every D3.2 field across `am_machine_init`, `am_machine_reset` and the
       RESET instruction;
     - TK0\*, the outward refusal, motor latching (C-DM11), SEL0\* and PB0
       in one write (C-DM13), RDY\*, side polarity, and ADR-0055 D5's eleven
       cases **re-derived** (D3.6): `compose()` builds a machine with the
       drive at cylinder 0, so every DF0-selected `$38` assertion becomes
       `$28` (`tests/machine/test_disk_sense.c:124-127`, `:384`), each listed
       with its reason.
   - **(c) Timing:** one index per 6,334/6,392 words; an index only when
     selected with the motor on and a medium present (I-DM4); FLAG → EXTER.
   - **(d) Through the controller** (after R0464):
     - a full track read with no lost word;
     - a write taken contiguously and decoded at DSKBLK;
     - **a write completing with DF0 deselected, with the motor off, with
       no medium, and with an eject mid-write** (DSKBLK fires; nothing is
       stored where D4.1 does not record);
     - a read armed with DF0 deselected, stopped or empty receiving no word
       (I-DM5);
     - no `am_chipset_disk_input` call while the controller writes (D4.1);
     - a write re-armed as a write: its pre-start gap ending the run and the
       new words opening a new one, and the no-gap phases continuing it; a write re-armed
       as a read, a disarm (and a disarm followed by a write armed ≤ 112 CCK
       later, whose run continues), a RESET instruction mid-write, `am_machine_reset`
       mid-write, `am_machine_shutdown` with a dirty track, and a C-F2 gap:
       each decodes its run (D5.2);
     - a write longer than one revolution whose seam falls inside a sector,
       and a run crossing word 0 (D5.1, D5.3);
     - writes-quiet's three outputs after an eject (D5.4);
     - `generation` moving only on change; writes-quiet transitions; insert
       over a present medium refused.
   - **(e) Determinism:** two machines compared with the existing state
     helpers, which exclude wiring pointers (ADR-0015 D8;
     `test_agnus_skeleton.c:342`), extended to `am_drive_t`'s non-pointer
     fields; `medium != NULL` compared explicitly; plus a separate
     comparison of the two media's `bytes` and `generation`.
   - **(f) Structure:** `sizeof` asserted at both sites; a check that
     `am_disk_medium_t` appears in `src/machine/` only through
     `am_drive_t.medium`; a check that `am_drive.c` calls no `am_cia_*`
     function and reads no `am_chipset_t` field, and that no chipset or
     memory translation unit reads an `am_drive_t` field (D3.6, D4.4).
2. **Kickstart 1.3 on the host.**
   - Outside `verify`, with the readiness instrument
     (`research/Historical_Boot_Readiness/tools/ks_dryrun.c`), loading a
     medium into caller storage. Its output: DSKBLK, DSKSYN and INDEX
     counts, head cylinder and side, DSKLEN values.
   - **Pre-declared:** GO = Workbench 1.3's screen drawn from `Wb13_1.adf`
     within a frame count Gate 1 declares; NO-GO = the hand redrawn, or a
     stall.
   - On NO-GO, the codes are mapped (`research_gate0.md:424-431`). How the
     code is read is Gate 1's.
   - ADR-0055 D6's GO is re-run with no medium.
   - **A GO does not discharge G1–G4, I-DM3 or I-DM4.** They stay
     hypotheses under Platform Input with hardware triggers.
3. **The write test (host).**
   - A scratch copy of the image, whose `s/startup-sequence` has been edited
     on the host (the method of ADR-0059 D8), writes a file at boot.
   - **Independent read-back** (Gate 2 attempt 2, C-10(b)). After the run,
     the medium's `bytes` are saved to a host file and checked by an
     independent ADF tool that Gate 1 chooses and pins (ADR-0059 D8's
     rule): the file exists with the expected content, and the filesystem
     is valid. A re-synthesis and reboot through the model is kept as a
     second, non-independent check.
   - This confirms H-DM1, G2a's length against a real write, and C-DM8's
     counter at 0.

   > **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** The counter at 0 confirms C-DM8 only for invalid sectors; it could not see a valid sector refused by `span_inside_run`'s linear clause (A2.D1), so it did not discharge the saturated case.
4. **Board validation** is Francesco's and needs R0463: ADR-0059 D8's boot 2
   method, plus the `generation`, writes-quiet and `bad_sectors` values
   printed at the write-back.

> **[Amendment by ADR-0069 (R0521), RATIFIED by Francesco 2026-10-03.]** D7.1(b)'s check of every field across the three entry points includes `medium_id` (ADR-0069 D4, D10).

### D8 — This ADR's side of ADR-0059 D10

| R0463 needs | R0462 provides |
|---|---|
| the medium's storage | `am_disk_medium_t.bytes`, caller-owned (D1) |
| an insert call usable between reset and the first step | `am_machine_disk_insert`, legal between steps including before the first (D6) |
| a writes-quiet query | `am_machine_disk_writes_quiet` (D5.4) |
| a change indicator since a given mark | `generation` (D1.1), returned by the same query; the mark is R0463's (D6) |
| an eject/insert interface | `am_machine_disk_insert` / `_eject` (D6) |
| the decoder of written MFM | internal (D5.3). R0463 never calls it, and sees decoded bytes whenever quiet = 1 |

## Alternatives rejected

- **(A) The medium inside `am_machine_t`.** Size, stack margin, equality cost
  (D1.5).
- **(B) The drive's state inside `am_chipset_t`** (revision 2). The
  chipset's whole-reset rule (ADR-0023 D6) would reset the change latch and
  head on DRESB, or need an exemption amending it (D3.1).
- **(B2) The drive's state by value on `am_bus_t`** (revision 3). It widens
  the arbitration component's responsibility and contradicts
  `am_bus_reset`'s bookkeeping-only contract (D3.1).
- **(C) On-demand word synthesis without a track buffer.** Read-after-write
  needs a second structure anyway.
- **(D) vAmiga's no-gap layout.** node015B says a gap exists.
- **(E) Decoding only on a track change.** Writes-quiet could stay false
  indefinitely (D5.2).
- **(F) Passing the medium through `am_chipset_tick`.** 14 test call sites
  in 6 files, for one pointer.
- **(G) A CIA input-provider callback** (ADR-0055 E3). It moves board
  wiring into the chip's interface, and every port read pays an indirect
  call.
- **(H) Amending the controller here.** Moved to R0464 under §28.3.
- **(J) Driving the write serializer from the drive's word boundary**
  (revision 3). A write armed with DF0 deselected, stopped, empty or ejected
  would never complete, against the primary floor, the ratified controller
  and vAmiga (D4.2).
- **(K) Importing WinUAE's per-case read behaviour** (zeros deselected or
  empty, random bits with the motor off). Unsourced, and disagrees with
  vAmiga in two of three cases (D4.3).
- **(M) Zero words to a read with no drive, as both emulators do for a
  deselected DF0.** Two routes, both rejected: extending A1's controller
  clock to reads, which A1 does not specify (§6.5); or having the drive
  layer inject words it does not physically produce, which puts Paula's
  behaviour inside the drive (§14.2). Kept open by I-DM5's trigger (D4.3).
- **(L) Event-sampled pins from the start.** Kept as D4.6's fallback: the
  per-CCK tick is simpler and is needed for rotation anyway, and Gate 4
  decides on a pre-declared criterion.

## Consequences

- **Blast radius:**
  - `am_machine_t` gains `am_drive_t` (including the 12,784-byte track
    buffer); `am_bus_t` gains the `drive` wiring pointer, set by
    `am_machine_init`;
  - a new translation unit, `src/machine/am_drive.c`, and a public header,
    `include/aminds/am_drive.h`;
  - `src/hal/rpi4/main.c` gains a zero-filled static `am_disk_medium_t` and
    one insert call before the R-PO +pacing stage, for D4.6's Gate 4 reading
    (no HAL **header** changes);
  - `enter_one_cck` gains one call; the bus gains `am_bus_drive_attach` and
    `am_bus_drive_sense_bits`, and the drive `am_drive_sense_bits`;
  - `src/machine/am_drive.c` joins `tests/check_bus_discipline.sh` checks
    (2) and (3)'s participant lists;
  - `am_machine_init`, `am_machine_reset`, the RESET clause
    (`am_machine.c:462`) and `am_machine_shutdown` gain one drive call each;
  - `am_chipset_disk_sense` gains a parameter, at its one call site;
  - two new chipset entries (`am_chipset_disk_drive_pins`,
    `am_chipset_disk_index`) and one new CIA entry, `am_cia_flag_input`;
  - three machine entries and `am_disk_medium.h`;
  - `sizeof(am_machine_t)` changes at both sites;
  - `tests/check_disk_sense_structure.sh` clause (2) is re-checked for the changed value argument of `am_cia_port_a_input_bits` (clause (3) counts references only and is unaffected), and `tests/check_bus_discipline.sh`'s
    counted call sets gain the bus → drive call; Gate 3 lists each changed
    count with its reason;
  - ADR-0055 D2 and D4, ADR-0031 decision 9 and ADR-0022 D5 are annotated in
    place.
- **With no medium:** reads deliver no words (I-DM5), RDY\* stays high and
  there is no index; **writes complete as the controller alone decides** (D4.2).
  ADR-0055 D6's GO re-run measures the read side.
- **Integration order:** R0464, then R0462.

## Future implications

- **External drives DF1–DF3** need more `am_drive_t` instances and the
  identification shift register (node0111), which reopens C-DK2.

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Realised for Amiga-standard drives by ADR-0091 (R0570), behind AM_EXT_DRIVES: three more `am_drive_t` instances, no shift register (the $FFFF FFFF identification is constant, [INF]); DF0 keeps C-DK2; other units need the shift register (R-XD-525).
- **A swap command** on the board (ADR-0059's directory holds several
  images) uses D6's eject → load → insert.
- **Save-states** must cover machine + medium (D1.4).
- **Event-driven sampling** (D4.6's fallback) if Gate 4's criterion fails,
  or once more drives multiply the per-CCK cost.
- **Copy-protected and non-ADF formats** (raw MFM, IPF) would replace D2's
  synthesis and D5's decoder with a flux or word store; the track buffer's
  identity rule already separates the two.

## Register

| item | class | owner | trigger |
|---|---|---|---|
| G1, G2a, G2b, G3, G4 | hypotheses | Platform Input | a D7.2/D7.3 failure traced to one of them; hardware evidence (a GO does not discharge them) |
| H-DM1 | hypothesis | R0462 | D7.3 applying fewer than 11 sectors per write |
| I-DM1: a refused step resets CHNG\* (two readings, Table 8-5 followed) | interpretation | Platform Input | the D7.1(b) swap test failing on hardware; hardware evidence |
| I-DM2: reset write-protect flip-flops are not WPRO\* | interpretation | Platform Input | evidence of WPRO\* after reset |
| I-DM3: node015C's shift wording | interpretation | Platform Input | hardware evidence; a D7.2 checksum failure |
| I-DM4: no index unless selected, motor on and a medium present | interpretation | Platform Input | software timing INDEX with no disk; hardware evidence |
| C-DK1 | retired | — | — |
| C-DK2, extended to motor-off RDY\* with or without a medium | convention | Platform Input | a program running identification on SEL0\*; evidence of an internal drive's ID answer |
| C-DM2: clamp at cylinder 79 | convention | Platform Input | a program stepping past 79; hardware evidence |
| C-DM3: step on the falling edge | convention | Platform Input | hardware evidence |
| C-DM4: step, reversal and settle timing not enforced | convention | Platform Input | software relying on a too-fast step failing |
| C-DM5: zero spin-up | convention | Platform Input | software timing RDY\* after motor-on |
| C-DM6: cylinder 0 at power-up | convention | Platform Input | software reading TK0\* before any step |
| C-DM7: labels not persisted | convention (ADF limit) | Platform Input | a program using `iotd_SecLabel` |
| C-DM8: invalid sectors wholly inside a written run, counted | convention | Platform Input | `bad_sectors` > 0 on any run |
| C-DM11: SEL0\* and PB7 in one write, latch takes the new PB7 *[R0584, ADR-0061 A4: amended to C-DM11': the latch takes ON if PB7 was low in the previous pin state OR is low in the new one]* | convention | Platform Input | hardware evidence |
| C-DM12: the clock bit at the track wrap follows G3 across the wrap | convention | Platform Input | a D7.2 read error at sector 10 → 0 |
| C-DM13: SEL0\* and PB0 falling in one write step the drive | convention | Platform Input | hardware evidence |
| C-DM14: no internal write inhibit after DRESB; a write armed after RESET is stored | convention | Platform Input | software or hardware evidence that a drive refuses writes after reset until some event |
| I-DM5: no read words from a deselected, stopped or empty drive (both emulators dissent per case; both give zero words for a deselected DF0) | interpretation | Platform Input | hardware evidence of Paula's serializer on an undriven read line; software depending on a read completing with no disk |
| A saturated run's seam (after `wspan_last`), and sectors straddling it, neither applied nor counted | convention | Platform Input | a guest write longer than one revolution losing a sector |
| Disk positions passed over while the write gate is on but nothing is presented (C-F2 gap, DMACON shut, a re-arm's pre-start gap) keep their old content | disclosure | R0462 | a guest write losing a sector across such a gap; hardware evidence of what a drive records with no data |
| PB2 → SIDEB\* without inversion | assumption | Platform Input | a side read as the wrong head in D7.2; hardware evidence |
| node0110's DIRB wording vs node01AA's | recorded source difference | Platform Input | a direction failure in D7.2 |
| Keyboard hard reset not modelled (A500 excluded, `am_kbd_model.c:421`) | residual | Platform Input | a model of a keyboard-initiated system reset |
| DRESB's ~17 µs pulse applied at the instruction boundary, not timed against the drive tick | convention | Platform Input | software or hardware evidence depending on DRESB timing |
| FLAG seen one CCK after the index | disclosed latency | Platform Input | index-timed software failing |
| A write completes with no drive storing it (primary floor, vAmiga and WinUAE agree) | decision | Platform Input | hardware evidence of a write stalling without a selected drive |
| The drive's word period equals the controller's serializer period (both 112 CCK) | invariant | R0462 / R0464 | any change to either figure (G2b, ADKCON FAST handling) |
| Drive tick cost: RTF-3 ≥ 1.15× mean (the only go/no-go) | pre-declared criterion | R0462 Gate 4 | a Gate 4 reading below it, which engages D4.6's fallback by amendment |
| The per-field worst case is not gated (ADR-0052 C3's treatment; Francesco's decision 2026-09-16). The field-lead reading is reported beside RTF-3 | residual | Platform Input | an audio hold, or a dropped or repeated field, during a disk transfer on R0463's board boot 2 |
| **S-1:** `dsk_synced` is set at idle sync matches and kept at arming, so with this ADR's continuous feed a WORDSYNC read can start at once (from R0464's Gate 2 attempt 2) | scope flag | R0462 | a Kickstart read failure through R0462 traced to a WORDSYNC read starting on an idle-set `dsk_synced`; if the fix changes validated behaviour it is its own release (§28.3) |
| Independent ADF tool for D7.3's read-back | owed | R0462 Gate 1 | tool choice |
| Encoder vector generator (D7.1(a)) | owed | R0462 Gate 3 | Gate 3 closing without the generator and its hashes committed |
| Snapshot is machine + medium | consequence | Platform Input | a save-state feature |
| Medium exclusive-writer rule | invariant | R0463 / R0462 | any writer of `bytes` other than the decoder and R0463's pre-insert load |

> **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** **H-DM1** (Register): the trigger "D7.3 applying fewer than 11 sectors per write" **has fired** (the model applied ten of eleven sectors of a track write, observed at the board sitting of 2026-10-07); reworded at Gate 5 to: a guest track write applying fewer than 11 of its sectors (the loss census, `specs/lost_sector.md` §3, non-zero on a build meant to be fixed); owner R0531, then the Independent Components register (A2 Amends 3, A2.D5). **"A saturated run's seam (after `wspan_last`), and sectors straddling it, neither applied nor counted"** (R-0061-SEAM): its trigger "a guest write longer than one revolution losing a sector" **has fired**, not at the seam but at the linear clause; the seam clause **stands**; the row is reworded by A2.D5 (A2 Amends 4).

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The trigger reads: any writer of `bytes` other than the decoder and a driver's load into a buffer no drive holds; its enforcement for the board is the unit's lend protocol (A2.D1) and, for the exporter, the check's row (14).

## Decisions for Francesco

1. **D1: where the medium lives.**
   - **Recommended:** caller-owned `am_disk_medium_t`, with a pointer in
     `am_drive_t`.
   - **Why:** the diskette is not the machine's memory, it survives resets,
     and it is swapped while running.
   - **Alternative:** inside `am_machine_t`, rejected on size, stack and
     equality cost.
   - **Cost:** a snapshot is machine + medium, and ADR-0016 B1's rejection
     of external pointers is answered for removable media only.
2. **D3.1–D3.2: the drive as a machine component, and the reset mapping.**
   - **Recommended:** `am_drive_t` in `am_machine_t`, wired to the bus like
     `timing` and `chipset`. Power-up and machine reset restore the power-up
     posture; the RESET instruction turns only the motor off (the AHRM's
     DRESB).
   - **Why:** it is ADR-0015's composition pattern, keeps ADR-0023 D6 whole
     and keeps the bus a bookkeeping component.
   - **Alternatives:** in the chipset, with an exemption amending ADR-0023
     D6; by value on the bus (revision 3).
   - **Cost:** four machine entry points gain a drive call; the bus gains one
     wiring pointer, `am_bus_drive_attach` and `am_bus_drive_sense_bits`;
     `enter_one_cck` gains the drive call.
3. **D4.2: the write completes without the drive.**
   - **Why:** flow control and the serializer clock are Paula's; the drive
     only stores when selected, spinning and loaded. The primary floor,
     vAmiga and WinUAE all agree.
   - **Alternative:** the drive's word boundary as the take (revision 3), in
     which a write can hang.
   - **Cost:** none beyond A1's clock.
4. **D4.3 / I-DM5: an empty or deselected drive gives a read nothing.**
   - **Why:** only a selected drive drives the read line, no source says what
     Paula assembles from an undriven one, and the two emulators disagree
     with each other in two of the three cases.
   - **Alternatives:** zero words for a deselected DF0, which is what **both**
     emulators do; either emulator's full per-case behaviour (they differ on
     content with the motor off and with an empty drive).
   - **Cost:** a read armed on a deselected, stopped or empty drive waits,
     where **both** emulators deliver words and complete a non-sync read;
     the interpretation stays open with a hardware trigger.

5. **D3.5: C-DK2 is extended, not retired.**
   - **Why:** no source gives the internal drive's motor-off answer, with or
     without a medium.
   - **Cost:** it departs from ADR-0055 D4's promise.
6. **D4.6: the per-CCK drive tick, with RTF-3 ≥ 1.15× on the mean as the
   only go/no-go, the per-field worst case as a registered residual, and
   event-sampled pins as the fallback** (Francesco's decision, 2026-09-16).
   - **Why:** rotation needs a clock; the mean is Francesco's
     real-time-is-fidelity ruling, and ADR-0052 C3 already carries the
     per-field gap as a residual rather than a gate. The existing field-lead
     instrument cannot serve as a criterion here: its window excludes the
     storage stops by ratified design and already reads negative with no
     drive.
   - **Cost:** about 3.5 million pin samples a second, measured at Gate 4;
     engaging the fallback is an amendment with its own Gate 2.
7. **New public surfaces** (§6.3, §14.2):
   - `am_disk_medium.h` and `am_drive.h`, with `am_drive_sense_bits`;
   - `am_machine_disk_insert` / `_eject` / `_writes_quiet`;
   - `am_bus_drive_attach`, `am_bus_drive_sense_bits`;
   - `am_chipset_disk_drive_pins`, `am_chipset_disk_index`;
   - `am_cia_flag_input`.

   **Annotated after Gate 3 (2026-09-16), on Francesco's decision** *(the
   list above is what he ratified; these four came out of the
   implementation and he accepted them as implementation detail, to be
   carried into this list at Gate 5)*:
   - `am_drive_set_video_standard` — the drive is handed the chipset, which
     carries neither the video standard nor a colour-clock count, while the
     track length depends on it (6,334 words PAL, 6,392 NTSC);
   - `am_drive_insert` / `_eject` / `_writes_quiet` — the drive-side entries
     that the three ratified machine entries forward to.

   Neither changes a decision: the behaviour is the one D1, D5 and D6
   already fix.

   They are the machine side of ADR-0059's storage path. No HAL header
   changes.

## Amendment A1 (R0467) — event-sampled pins and a scheduled word boundary: D4.6's fallback is engaged

- **Status:** **RATIFIED by Francesco, 2026-09-17** (*"Ratifico A1 rev 2"*),
  **revision 2**. One blind Gate 2, PASS WITH CONDITIONS; one blocker and five
  conditions, all verified and applied. **Gate 3, which this amendment blocked,
  is now open.**

  **What he ratified:** the per-CCK drive tick is replaced by **event-sampled
  pins plus a scheduled word boundary** — `rot_hold` and `next_boundary_cck`
  replace `rot_cck`, `am_drive_t.cck` is removed, and the boundary is called from
  `enter_one_cck` at a colour clock the drive names in advance. The event set is
  **closed** for PB0–PB3 (PRB write, DDRB write, the CIA reset at a RESET
  instruction) with **two** hook sites, the second in the RESET clause because a
  memory-side hook alone would miss it. **FIVE public entry points change** under
  §6.3 — including **`am_drive_dresb`, which gains a `now` parameter** because it
  must capture the rotation phase and has no clock once `cck` is deleted; three
  avoidance routes were examined and all three fail — **plus D3.1's three field
  changes** in a public header. The cost falls from ≈165 executed instructions
  per colour clock, **always**, to ≈4.

  **Why the fallback was engaged:** D4.6 made **RTF-3 ≥ 1.15×** the single
  go/no-go for this cost and **that reading had never been taken**. It now reads
  **104**, and at identical guest workload the bare machine has gone from
  **138 / 137 / 133 to 110** — about a fifth of its speed. The bar for Gate 4 is
  RTF-3 re-read against 104, with the D8 counters beside it and the fork declared
  **before** the sitting.

  *(The Gate 2 review history — every attempt, finding and disposition —
  moved to `releases/R0467_Drive_Tick_Cost/docs/adr_history.md` at R0467's Gate 5, per Francesco's standing rule that the
  ratified ADR text stays clean.)*

### A1.1 — Why

**D4.6 made one number the whole decision, and that number was never read.**

D4.6 pre-declared RTF-3 **busy+output ≥ 1.15×** as *"the only go/no-go"* for
the per-CCK drive tick's always-paid cost, to be read at R0462's Gate 4, and
named event-sampled pins as the fallback if it failed, adding that *"engaging
it amends this ADR, with its own Gate 2."* **R0462 froze without that reading
being taken.** This amendment exists because it has now been taken.

**The reading, 2026-09-16** (`uart_rtf3_before.txt`, standard image, banner
`r0462-rtf3-before`, a diskette in DF0 for the whole of each measured run —
the configuration D4.6 requires, as R0462's Gate 4 fixed it in
`docs/gate4/cost_reading_configuration.md`):

> **`[R-PO+pacing] busy+output = 104`**, against the pre-declared **≥ 115**.
> **RTF-3 FAILS.**

**And the figure that actually settles the attribution**, because it is taken
at **identical guest workload** — the same frozen R0375 busy program, the same
**134,784,170** colour clocks, the same standard image, the only difference
being that R0462 put a drive in the machine:

| quantity, same guest, same 134,784,170 CCK | R0454 (no drive in the model) | 2026-09-16 (drive, motor off) |
|---|---|---|
| **`none` — no sinks at all** | **138 / 137 / 133** | **110** |
| `busy+output` | **125 / 130 / 130** | **104** |

**The bare machine has lost about a fifth of its speed.** Pacing still holds
real time exactly (`paced(throttle ON) = 100`), so the machine has not lost
the ability to run at Amiga speed — it has lost its **headroom**, from ≈1.38×
down to ≈1.10× bare.

**The reading is valid on its own pre-declared terms** (ADR-0052 D4): the
thermal control `none x4` reads **110 110 110 110** — flat, well inside ±1 —
with **`throttled = 0x0`** throughout and the SoC at 30–39 °C. **This is the
model's cost, not heat.**

**The attribution was got wrong first, and that must be in the record.**

R0467 was opened on a comparison of the ADR-0059 D8 counters, which set
R0454's board run against the 2026-09-16 run. **Those two runs are not at
identical guest workload:** R0454's sat on the ROM's hand screen for the whole
D8 window, while the 2026-09-16 run boots Workbench, and the degradation
appears exactly where Workbench takes the screen (t = 15 s, `bplcon0=$A302`,
`dmacon=$03F0`) rather than at t = 0, where the tick was already running. The
session verified this directly from the committed capture: **at t = 5 s, with
the tick running and a diskette inserted, `max_drain_gap_us` reads 143** —
indistinguishable from R0454's 145–147, taken **with no drive in the model at
all**. That attribution was therefore **withdrawn**: it compared two different
guest workloads, which is precisely what Francesco's measurement discipline
forbids. It was then **re-established on RTF-3**, whose R-PO busy guest is the
same frozen R0375 program in every era, so the comparison is at identical
workload by construction.

**Both mechanisms turn out to be real, and this is why the fork of A1.5 is
declared in advance:** the tick removes the headroom (1.38× → 1.10× bare), and
the Workbench workload consumes what is left — which is why the D8 counters
are fine at t = 5 s and collapse at t = 15 s.

**What the tick costs, and why it is nearly all avoidable.** On every colour
clock, ≈**165** executed instructions under LTO (≈200 non-LTO) with five
out-of-line calls, about 3.5 million times a second, **whether or not anything
changed and even with the motor off**. But **five of the six things the tick
does are functions of pin levels and edges**, and every edge is caused by a
discrete, identifiable event whose set is closed (A1.3). Only rotation
advances with time, and it advances on a **fixed 112-CCK grid from a fixed
anchor**, so the colour clock of every future word boundary is computable the
moment the motor starts. The always-paid cost therefore falls to **≈4**
executed instructions — one load and one compare — plus one boundary call per
112 CCK while the motor turns.

**So the fallback is engaged on that evidence**, exactly as D4.6 pre-declared.

### A1.2 — The decisions

**1. D4.6 — the criterion, read and failed; the fallback engaged.**

- The criterion was **never read at R0462's Gate 4**. It **has now been read:
  104 against ≥ 115, a fail** (A1.1). The fallback is engaged on that evidence
  and on nothing else.
- **RTF-3 stays the go/no-go**, unchanged at **≥ 1.15×**, and is **read again
  at R0467's Gate 4** on the same instrument and the same frozen guest, with
  the ADR-0059 D8 counters read **beside** it, not as a gate.
- **The fork is declared BEFORE the sitting** (A1.5.3), so a partial recovery
  is read correctly the first time rather than argued about afterwards.
- D4.6's own per-field residual and its treatment are untouched.

**2. D3.1's field table — three fields.**

| field | disposition |
|---|---|
| `rot_cck` (`uint8_t`) | **renamed and re-meant** → **`rot_hold`**, `uint8_t`, 0..111: **the colour clocks from the tick at which the motor next turns on to that tick's first word boundary.** 0 means the first boundary falls on the motor-on tick itself |
| `cck` (`uint64_t`) | **REMOVED.** The drive has no clock of its own: it is no longer ticked once per colour clock, so a field counting those ticks would be a second, wrong clock. **Every entry that needs the time is handed it** |
| — | **ADDED: `next_boundary_cck`** (`uint64_t`): the master-clock colour clock at which the next word boundary falls, or **`UINT64_MAX` while the motor is off** |

**`word`'s meaning sharpens** — it is neither renamed nor retyped — from *"the
word position under the head"* to **"the word the next boundary delivers"**.
Its one observable consequence is disclosed and bounded in A1.5.

Every other field of D3.1 — `trk_len`, `medium`, `cyl`, `side`, `motor`,
`chng`, `prev_pins`, `trk[]`, `trk_cyl`, `trk_side`, `trk_valid`, `trk_dirty`,
`wspan_*`, `recording`, `last_write_cck`, `bad_sectors` — is **unchanged** in
type, meaning and reset mapping.

**The invariants the three fields must hold** (stated here because two of them
are what make the arithmetic safe):

- **I-1 (armed ⟺ spinning).** At every entry and exit of every drive entry:
  `next_boundary_cck == UINT64_MAX` **if and only if** `motor == 0`.

  **And it is ENFORCED, not merely stated** *(Gate 2, condition C3)*. The
  disarmed value is `UINT64_MAX`, which **zero-initialisation does not
  produce** — a drive zero-filled and attached without `am_drive_init` has
  `next_boundary_cck == 0` and `motor == 0`, and `am_bus_drive_attach` then
  sets a valid `trk_len`, so the `AM_ERROR_NOT_INITIALIZED` guard that catches
  this today stops firing. The compare would match at master clock 0 and the
  boundary would **arm a stopped drive** — a disk spinning with its motor off,
  silently, for ever, where the per-CCK model failed loudly on every tick.
  **`am_drive_word_boundary` therefore refuses when `motor == 0`**, returning
  `AM_ERROR_NOT_INITIALIZED`, and the bus **does not discard** that status at
  site A: a `NOT_INITIALIZED` drive must keep propagating out of
  `enter_one_cck` exactly as it does today. The exposure is bench-only, but
  the failure mode is new and created by this change, so it is closed here and
  not left to Gate 3's discretion.
- **I-2 (the phase is in range).** At any event or DRESB taken at colour clock
  `now` with the motor on, `next_boundary_cck − (now + 1)` lies in **0..111**,
  so the `uint8_t` capture cannot truncate. It holds because a boundary firing
  at `b` advances the schedule to `b + 112` inside the same `enter_one_cck`.
- **I-3 (`rot_hold` is read only while disarmed).** Arming **leaves `rot_hold`
  unchanged** rather than zeroing it, and it is re-derived at every disarm.
  This is a **determinism** statement, not a tidiness one: two machines driven
  identically must stay byte-identical (D7.1(e)), so the field's value while
  armed must be defined, and *"unchanged"* defines it.
- **I-4 (every colour clock is visited).** The scheduled compare is an
  **equality**, and equality is safe only because `enter_one_cck` is entered
  exactly once per colour clock from its three call sites. **A `>=` would hide
  a missed clock instead of failing on it, and is forbidden.**

**3. D3.2's reset table — the three rows, and the RESET note.**

The row `rot_cck`, `word` is replaced by:

| field | `am_machine_init` (power-up) | `am_machine_reset` (power-up posture) | the RESET instruction (DRESB) |
|---|---|---|---|
| `rot_hold` | 0 | 0 | **captured**: `(uint8_t)(next_boundary_cck − (now + 1))` before disarming |
| `next_boundary_cck` | `UINT64_MAX` | `UINT64_MAX` | `UINT64_MAX` (the motor goes off, so the schedule is disarmed) |
| `word` | 0 | 0 | **kept** |

**D3.2's *"the rotation is kept"* becomes *"the phase is kept"***, which is
the same physical statement about a stopped disk: the surface does not rewind
when the motor stops, so the grid must resume where it left off.

**The RESET-instruction note becomes:** *"the RESET clause raises the pin
event after `am_chipset_reset` and `am_drive_dresb`."* The reason D3.2 already
gives is unchanged — CIA-B's reset makes DDRB 0, so SEL0\* reads high, and the
drive's kept `prev_pins` turns that into the run-ending edge it really is —
but under this rule the edge is delivered by an **event** rather than noticed
at the next tick, so the clause must raise one. **`am_machine_reset` needs no
event and no `now`:** `am_drive_reset` restores the whole power-up posture —
`prev_pins` to `$8F` included — in the same call that rewinds the master
clock, so the armed-at-an-old-CCK hazard I-4 would otherwise raise cannot
arise.

*(Anchor correction, in place: D3.2 and the Consequences give the RESET
clause's `am_drive_dresb` call as `am_machine.c:462`. At `52895636` it is at
**`:522`**, inside the clause at `:498-535`. The ADR's anchor predates R0463's
and R0465's edits to that file; the decision is unaffected.)*

**4. D3.3 "Pins" — sampled at events, and the ESYNC argument retired.**

D3.3's *"sampled once per colour clock in the drive tick"* becomes: **the pins
are sampled at each discrete event that can move them**, through the same
named chipset query `am_chipset_disk_drive_pins` (`am_chipset.c:3450`),
**unchanged**, called at events instead of every colour clock.

**The event set, and the closure that licenses it.** A pin here is
`am_cia_port_b_pin` → `prb_read`: `(prb & ddrb) | (port_b_input & ~ddrb)`,
with PB6/PB7 overridden by the timers when PBON is set — so **a pin level is a
function of exactly five CIA-B fields**: `prb`, `ddrb`, `port_b_input`, `crb`
and the timer-B output state.

| # | path | moves | disposition |
|---|---|---|---|
| **P1** | CIA-B **PRB** write via `timed_byte_write` | PB0–PB3, PB7 | **event — site A** |
| **P2** | CIA-B **DDRB** write, same site | PB0–PB3, PB7 | **event — site A** |
| **P3** | CIA-B reset at the **RESET instruction** | all five, to their pull-ups | **event — site B** |
| P4 | `am_machine_reset` | all five | covered: the drive is reset in the same call |
| P5 | CRB write with PBON/START, or a TBHI one-shot | **PB7 only** | no hook, **and none needed**: PB7 is consumed only at a SEL0\* falling edge, which is always P1, P2 or P3, where it is read **live** |
| P6 | timer-B underflow and the pulse's fall | PB7 only | as P5 — the one sub-CCK difference, **H-DT1** |
| P7 | CRA with PBON, timer-A underflow | **PB6 only** (SEL3\*, never read) | irrelevant |
| P8 | `port_b_input` | none — constant `$FF`, no setter | closed |

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Row P7 is restated: "P7 (P7a-P7d): PB6 moved by timer A (a CIA-B CRA write that sets or clears PBON, changes OUTMODE or sets START; a TAHI write in one-shot; a timer-A underflow; the pulse's fall): not an event, by convention [CONV], R-XD-PBON; DF3's work gate reads SEL3* live" (his D-PBON, "b: convenzione dichiarata (Recommended)", confirmed "b: confermo la convenzione (Recommended)"; ADR-0091 D4.6). With DF3 unattached the row reads as before. PB4 and PB5 (SEL1*, SEL2*) move only through P1-P3.

**Closure, by repository sweep at `b5bcd539` and re-verified at `52895636`,
not by recall:** `prb` and `ddrb` are written only inside `am_cia.c`;
`port_b_input` is written once, to `$FF`, in `am_cia_init`, and **has no setter
anywhere**; `am_cia_write` has exactly one caller in `src/`
(`am_memory.c:679`); `am_cia_reset` is reached only through
`am_chipset_reset`, whose callers are `am_machine_reset` and the RESET clause.
**For PB0–PB3 the set {P1, P2, P3} is therefore closed.**

**ADR-0055 E1's objection is answered on its own terms.** E1 rejected deriving
at the PRB write because *"the event set is not closed (DDRB writes; PBON
underflows)"* (`0055:346-347`). **DDRB writes are in the set** (P2), and
**PBON reaches only PB6/PB7** (node0135: *"PB6 for timer A and PB7 for timer
B. This function overrides the DDRB control bit"*), of which **PB7 is latched
solely at a SEL0\* edge**, where it is read live. E1's objection was also
about the **sense lines'** inputs, not the drive's pins, as D4.6 already
noted.

**P3 is the path that must not be forgotten**, and it is why site B is not
optional. **The CIA reset moves all five pins to their pull-ups with no PRB or
DDRB write** — node0153: *"The port pins are set as inputs and port registers
to zero (although a read of the ports will return all highs because of passive
pull-ups)"*. A memory-side hook alone would therefore **miss it**: a RESET
taken while DF0 is selected would leave `prev_pins` saying *"selected"* until
the guest's next PRB write, and **D5.2's run end on SEL0\* rising would fire
late**. Omitting site B introduces the exact defect this release was opened to
avoid.

**The *"No step pulse is missed"* paragraph is REPLACED, and its ESYNC
argument is RETIRED rather than contradicted.** That paragraph rests on a CIA
write being an ESYNC cycle of at least 5 CCK (ADR-0024 D2), so two edges
cannot fall inside one colour clock. **The argument was true and remains
true; under this rule it is simply no longer load-bearing**, because each
event is seen **on its own, in order, however close together the events
fall**. The closure above replaces it. *It is replaced rather than deleted
silently, because a future reader must be able to see that the guarantee was
re-founded, not dropped.*

**5. D4.1 — the scheduled word boundary replaces the per-CCK sample.**

D4.1's *"Every CCK: sample the pins (D3.3). With the motor on, advance
`rot_cck`; every 112 CCK, advance `word`"* is replaced by:

> **At the colour clock the drive has scheduled** — `enter_one_cck` compares
> the master clock against the drive's next boundary, at exactly the point the
> tick is called today, immediately after `am_chipset_tick`, only on a
> successful tick, inside the `CHIP` bucket's shadow and for the reasons D4.1
> already gives — the drive's **word boundary** runs. **With the motor on**,
> the boundary then advances `word = (word + 1) % trk_len` **after** its work,
> and advances the schedule by **`AM_DRIVE_WORD_CCK` (112)**.

- **The boundary's work is UNCHANGED in every respect** — synthesise if the
  buffer is invalid or its identity differs (D2.2); ask
  `am_chipset_disk_write_state`; store or deliver, **never both**; the index
  at `word == 0` (I-DM4). Its one edit is that `last_write_cck` is stamped
  from the `now` the boundary is called with, instead of the removed
  `drive->cck`.
- **The schedule advances whenever the motor is on — selected or not, loaded
  or not.** The disk keeps turning while the drive is deselected: Table 8-5's
  *"The drive will 'remember' the state of its motor when it is not
  selected"*. **I-DM5 keeps gating only the work**, exactly as it does today.
- **Arming and disarming.** With **`t = now + 1`** throughout — the colour
  clock at which the per-CCK model's drive would first have seen the event,
  because the write lands after `am_bus_cpu_cycle` has elapsed the whole ESYNC
  duration, so `enter_one_cck` has **already completed** for `now`:

  | transition | rule |
  |---|---|
  | the motor latches **ON** at `now` | `next_boundary_cck = t + rot_hold` |
  | the motor latches **OFF** at `now` | `rot_hold = (uint8_t)(next_boundary_cck − t)`; then disarm |
  | SEL0\* falls with the motor already on and PB7 still low | **no schedule change** — the latch re-takes the same value and rotation never stopped |
  | `am_drive_dresb(drive, now)` with the motor on | `end_run`, capture `rot_hold`, disarm, `motor = 0` |
  | `am_drive_init`, `am_drive_reset` | `word = 0`, `rot_hold = 0`, disarmed, motor off |
  | `am_drive_insert`, `am_drive_eject`, `am_drive_flush` | **nothing** — they touch neither the motor nor the rotation, exactly as today |

- **Why this is exact, not an approximation.** Order is preserved: the old
  model applied pins *before* rotation inside one tick; the new model applies
  them at `now`, strictly between `enter_one_cck(now)` and
  `enter_one_cck(now + 1)`, so a boundary at `now + 1` still sees the
  post-event state and a boundary at `now` still saw the pre-event state. And
  **a boundary due at `now + 1` is correctly suppressed** when the event stops
  the motor, because the disarm happens before that `enter_one_cck` runs.
- **Rejected** (Gate 0 §3.2): computing `word` lazily from an origin at each
  read. It removes a negligible 31.7 k calls/s at the price of making `word`
  derived and turning every white-box reader into arithmetic.

**6. D4.4 — the participant clause, and the public surface.**

D4.4's *"The drive becomes a per-CCK participant in the bus's terminating
chain"* becomes **"the drive is a scheduled participant in the bus's
terminating chain"**. **`tests/check_bus_discipline.sh`'s participant lists for
checks (2) and (3) are UNCHANGED**, and this is verified rather than assumed:
`src/machine/am_drive.c` is still called from `enter_one_cck`, just not on
every colour clock, and it still calls no `am_bus_*` and no `am_cia_*`
function and dereferences no `am_chipset_t` field. Only the script's **prose**
(`:37-38`, *"which enter_one_cck ticks once per colour clock after the
chipset"*) is corrected. `tests/check_disk_sense_structure.sh` is
**unaffected**, verified against all four of its clauses.

**D4.4's entry list gains the drive's own boundary entries. FIVE public
surfaces change, and all five are Francesco's (§6.3, §14.2):**

| surface | change | why it cannot be avoided |
|---|---|---|
| `am_drive_pins_event(drive, chipset, now)` | **new** | the event model's whole point: the drive must be told, **in order**, at each event — A4-C3's first clause |
| `am_bus_drive_pins_event(bus)` | **new** | the drive is reached through the component that owns the wire; a direct `am_memory.c` → `am_drive.c` call would put a device dereference in the memory unit and break D3.6's arrow |
| `am_drive_next_boundary_cck(drive)` | **new**, `static inline` in the header | the hot compare must not read an `am_drive_t` field from `am_bus.c`, and must not cost a call. Returns `UINT64_MAX` for a NULL drive, so it can never match a real colour clock |
| `am_drive_word_boundary(drive, chipset, now)` | **replaces `am_drive_tick`**, which is removed | the entry's contract changes from *"one colour clock"* to *"the colour clock you scheduled"*, and it needs the clock, which `am_drive_tick` was never given |
| **`am_drive_dresb(drive, now)`** | **gains a `uint64_t now` parameter** | item 7 |

The two hook sites are **site A**, in `am_memory.c`'s `timed_byte_write` after
a **successful** CIA-B PRB/DDRB write (after the write, never before, so the
drive sees the levels the write produced — which is what keeps C-DM11 and
C-DM13 identical), and **site B**, in `am_machine.c`'s RESET clause after
`am_chipset_reset` and `am_drive_dresb`. **Memory → Bus is an existing
direction**, already used one function away
(`am_bus_drive_sense_bits(memory->bus)`, `am_memory.c:600`). The RESET
clause's **fallible-operation count rises from three to FOUR**, and its
comment — which states three — must be corrected in the same change; the new
operation cannot fail on a composed machine.

**7. `am_drive_dresb` must be given the clock — the fifth surface, and the one
to weigh.**

D3.2 keeps the rotation across the RESET instruction, and item 3 turns that
into *"the phase is kept"*. **Capturing the phase means evaluating
`next_boundary_cck − (now + 1)`, which needs `now`.** `am_drive_dresb` has no
clock and **cannot get one**: the drive no longer has a `cck` field, and the
entry is handed neither the chipset nor the bus. **Three ways to avoid the
signature change were examined, and each is wrong:**

1. **Let site B's pins event do the capture.** It has `now`, and in the RESET
   clause it always follows. **But `am_drive_dresb` is a public entry called
   directly** (`test_disk_drive.c:647`, `:1196`), and it would then leave the
   drive **armed with the motor off** — **I-1 broken**, and a later boundary
   firing on a stopped disk. *A public entry may not depend on a caller
   remembering to make a second call.*
2. **Disarm and set `rot_hold = 0`.** Cheap, and **wrong**: it shifts the word
   grid by up to 111 CCK whenever the motor restarts after a RESET — **which
   is precisely what Kickstart does**. It fails the exactness obligation,
   which names DRESBs explicitly.
3. **Leave the schedule armed and reconcile at the next boundary.** The
   reconciliation **cannot recover the phase**, because by then the only time
   the drive knows is the boundary's own; and if the motor restarts before
   that boundary, the reconciliation never happens at all.

**So the parameter is added, and the change is recorded as Francesco's.** Its
only `src/` call site is `am_machine.c:522`.

**8. CONV-DT1 — where the boundary reads SEL0\* from, and its exact limit.**

The boundary takes SEL0\* from **`prev_pins`**
(`(prev_pins & AM_DRIVE_PIN_SEL0) == 0`), **not** from a fresh
`am_chipset_disk_drive_pins` call. **That is exact, not a shortcut:** by the
closure of item 4, **no path can move PB0–PB3 without raising an event**, so
between two events `prev_pins` **is** the live level of those four pins.

**The licence is PB0–PB3 only, and this is the clause to read twice.** **PB7
can move without an event** — through P5 and P6, the PBON paths — so **PB7 is
never read from `prev_pins`**. It is read **live**, at the SEL0\*-falling
latch and nowhere else. **The boundary reads no PB7 at all.** The convention
rests entirely on E-DT1 and falls with it, which is why E-DT1 is guarded by a
structure check (item 9) rather than by memory.

> *[R0584, ADR-0061 A4 (A4.3 (b)), RATIFIED 2026-12-10: "PB7 is never read from `prev_pins`" is about the CURRENT level of PB7, still read live from `pins` at the latch. A4 adds a second reading, of the level PB7 HAD at the previous event: the stored level, by definition no claim about its live level between events (R-DM-MTR-PREV). The sentence above is annotated, not rewritten.]*

**9. Consequences — blast radius, `sizeof`, and the frozen R0462 specification.**

- **Blast radius:** `src/machine/am_drive.c` (the tick splits into the two
  entries; `am_drive_dresb`, `am_drive_init` and `am_drive_reset` maintain the
  schedule; the D3.3 comment's ESYNC argument replaced by the closure
  argument); `include/aminds/am_drive.h` (the three fields, the header prose,
  the entry comments, the inline accessor); `src/machine/am_bus.c` and
  `am_bus.h` (the scheduled compare, its cost comment — which today declares
  the per-CCK price — and `am_bus_drive_pins_event`);
  `src/machine/am_memory.c` (**site A**); `src/machine/am_machine.c` (**site
  B**, the `am_drive_dresb` call, the fallible-operation count comment, the
  reset prose); `src/machine/am_chipset.c` **unchanged** but for one line of
  prose noting the query is now called at events only;
  `tests/machine/test_disk_drive.c`; `tests/check_bus_discipline.sh` **prose
  only**; **one new file**, `tests/check_drive_event_closure.sh`, and the one
  `CMakeLists.txt` `verify` line it needs.
  `tests/machine/test_disk_sense.c` is expected to need **no change** and is
  re-run as the behavioural floor.
- **`sizeof(am_machine_t)` and `sizeof(am_drive_t)` are RE-MEASURED at Gate 3
  and asserted, NEVER predicted** (ADR-0054 D5's obligation — *"the compiler's
  figure, recorded at Gate 3 and asserted at all three sites"*), at
  `tests/machine/test_disk_drive.c:1332-1340`, `src/hal/rpi4/main.c:160-171`
  and `src/hal/rpi4/mmu.h:22`. **No figure is stated in this amendment**,
  deliberately. No other HAL change; no HAL header change.
- **R0462's frozen specification is superseded BY REFERENCE ONLY.**
  `releases/R0462_Drive_And_Medium/specs/drive_and_medium.md` is **frozen and
  is not edited** (§11.2): it stands as history. Its **§1.3** (the field list),
  **§1.4** (the drive's entry block), **§2 constraint 3** (the call site),
  **§3.1's last bullet** (the ESYNC argument), **§3.3's `rot_cck`/`word` row**,
  **§4's first bullet** (*"Every CCK: sample the pins…"*) and **§7.4** (cost)
  are superseded by the named sections of R0467's own specification, and a
  reader must read those in their place. **Everything else in R0462's
  specification stands unchanged and governs R0467 too.**

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Item 8 (CONV-DT1): the licence becomes PB0-PB5 through P1-P3 (no timer moves PB4 or PB5); PB6 is read live at DF3's own word boundaries (ADR-0091 D4.6: one pins read per DF3 boundary while DF3 spins; with SEL3* high the drive ends its run first) and PB7 live at the latch, as before.

### A1.3 — Why these rules, source by source

**The primary sources, and what each licenses.**

1. **Table 8-5 (node018F) — the motor latch and the deselected disk.** *"Each
   drive will latch the motor signal at the time its select signal turns on"*
   is what makes the motor an **edge-driven latch** rather than a level
   sampled per clock, and therefore what makes P1–P3 sufficient for it. The
   same table's *"The drive will 'remember' the state of its motor when it is
   not selected"* is why the schedule advances **whenever the motor is on**,
   selected or not — the disk keeps turning while deselected, and only the
   **work** is gated (I-DM5). Table 8-5 also requires MTRXD\* *"set up …
   before selecting"*, which bears on H-DT1.
2. **node01AA — the flip-flop, the setup window, and the index.** The motor is
   *"a D flip-flop … clocked by the off-to-on (high-to-low) transition of its
   SELxB- signal"*: **a clocked edge, not a sampled level.** node01AA also
   gives **1.4 µs** of setup and hold around the SELxB\* edge — **longer than
   one colour clock (282 ns)** — which is the argument that the event model
   sits, if anything, **closer to the hardware's stated contract** than a
   per-CCK sample does. Its INDEX *"once for each revolution"* is unchanged by
   this amendment.
3. **node0110 — the pin table.** Corroborates the motor flip-flop (pin 8) and
   the step/direction pins; nothing in it moves.
4. **node0135 — PBON's reach, which is the whole PB7 clause.** *"PB6 for timer
   A and PB7 for timer B. This function overrides the DDRB control bit."*
   This is what **bounds** the hole in the event set: PBON can move PB6 and
   PB7 and **nothing else**. PB6 is SEL3\*, never read. PB7 is therefore the
   only pin the set does not close over — and it is consumed only at a SEL0\*
   falling edge, which is always P1, P2 or P3. **That single sentence is why
   CONV-DT1 is licensed for PB0–PB3 and refused for PB7.**
5. **node0153 — the CIA reset level, which is why site B exists.** *"The port
   pins are set as inputs and port registers to zero (although a read of the
   ports will return all highs because of passive pull-ups)."* A CIA reset
   moves all five pins **with no PRB or DDRB write**, so the memory-side hook
   cannot see it. Without this sentence there would be no reason to suspect
   P3, and the release would have shipped the defect it was opened to avoid.

**The closure itself is not a source claim — it is a repository fact**, and it
is treated as one: established by **sweep** at `b5bcd539`, re-verified at
`52895636`, and **guarded by a structure check** (`check_drive_event_closure.sh`)
rather than by anyone's memory, because a future second writer of `prb` would
be silent, plausible and wrong.

**The emulators were deliberately NOT consulted, and that is a decision, not
an omission.** ADR-0060 S6 admits WinUAE and vAmiga for G1, G2a, G2b, G3 and
G4 — **disk-format and rotation-speed questions** — and **not for other drive
mechanics** (`0060:362`). **Nothing in this amendment is such a question.**
The track layout, the checksums, the encoding, the 300 RPM and the 112-CCK
word period are all **unchanged**; what changes is **when the model asks the
drive**, which is an internal scheduling question about this model's own
structure and has no emulator analogue worth importing. Consulting them here
would have imported a hypothesis into a place where a **repository sweep gives
certainty**. *(ADR-0024 D2's ESYNC length, previously load-bearing for D3.3,
is retired as an argument for the same reason: it is no longer needed, not
newly doubted.)*

### A1.4 — Hypotheses and conventions, with their triggers

- **E-DT1 (established — sweep + node0135 + node0153).** PB0–PB3 move only
  through P1–P3; PB7 additionally through the PBON paths, and is consumed only
  at a SEL0\* edge. **Trigger:** any new writer of
  `prb`/`ddrb`/`port_b_input`/`crb`, or a new caller of
  `am_cia_write`/`am_cia_reset` in `src/`. **Guarded by
  `check_drive_event_closure.sh`.** **Owner:** Platform Input.
- **E-DT2 (established by derivation).** The scheduled boundary reproduces the
  per-CCK boundary and word **exactly**. **Trigger:** D7.1(c)/(d) failing, or
  the frame-by-frame diff differing beyond A1.5's disclosed bound.
- **E-DT3 (established by board measurement, 2026-09-16).** The per-CCK tick
  costs the bare machine **about a fifth of its speed** (`none` 138/137/133 →
  110; `busy+output` 118–130 → 104, at identical guest workload).
  **Discharged as a finding**; the repair's own reading is A1.5.2.
- **H-DT1 (hypothesis) — the one behavioural difference between the two
  models, and it is sub-CCK.** Per-CCK, the motor latch takes PB7 at the tick
  **after** the write; event-driven, it takes PB7 **at** the write. If timer B
  underflows with PBON set on CRB at exactly that next tick's E tick, the two
  latch different values. **No source describes this race**; no Commodore
  software drives DSKMOTOR\* from CIA-B timer B with PBON; and node01AA's
  1.4 µs setup/hold against a 282 ns colour clock **favours the event model**.
  **No behaviour is chosen on it.** **Trigger:** hardware evidence of the
  latch's sampling instant, or software driving DSKMOTOR\* from CIA-B timer B
  with PBON. **Owner:** Platform Input.
- **H-DT2 (hypothesis, order confirmed by E-DT3).** ≈80–120 A72 cycles per CCK
  today, ≈4 after. **Trigger:** A1.5.2's boot 1.
- **H-DT3 (hypothesis, explicitly WEAKER than RTF-3).** Removing the per-CCK
  cost restores the ADR-0059 D8 window to 0 / 0 / ≥ 4. **Trigger:** boot 2; if
  not restored, A1.5.3's new §28.3 finding. **Owner:** Platform Output.
- **CONV-DT1 (convention resting on E-DT1).** The boundary reads SEL0\* from
  `prev_pins`, not from a fresh query; **licensed for PB0–PB3 only**, with PB7
  always read live at the latch. **Trigger:** any new path that can move
  PB0–PB3, or E-DT1's own trigger firing. **Owner:** Platform Input.

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** E-DT1 becomes: PB0-PB5 move only through P1-P3; PB6 additionally through the timer-A PBON paths (P7a-P7d, not events by convention, read live at DF3's boundaries), PB7 additionally through the timer-B PBON paths, consumed only at a select edge. CONV-DT1 becomes: a drive's boundary reads its select from `prev_pins`, licensed for PB0-PB5; DF3's SEL3* is read live; PB7 always live. tests/check_drive_event_closure.sh's header is updated to match (ADR-0091 Amends, review C2-7).

### A1.5 — Acceptance

**1. The exactness obligation, and what discharges it.** *Every boundary must
fall at the same colour clock and deliver the same word as the per-CCK model,
and every pin-derived effect must leave the same state, for every sequence of
motor events, inserts, ejects, resets and DRESBs.* **This release is a cost
change; a behavioural difference is a defect, not a trade-off.**

- **The whole of `tests/machine/test_disk_sense.c` re-run unchanged**, as the
  behavioural floor.
- **Every behavioural assertion of `test_disk_drive.c` unweakened**, including
  C-DM11, C-DM13, the step and its refusal and clamp, CHNG\*, the swap test,
  RDY\*, the two indices exactly **709,408 CCK** apart, the full-track read
  with no lost word, the contiguous write, every run-end case, the seam,
  writes-quiet, and two machines byte-identical.
- **The host Kickstart run re-run:** 131 DSKBLK, 300 rotations, cylinder 71,
  `bad_sectors = 0` at frame 9,000, plus a **frame-by-frame diff** of
  `ks_disk_run`'s `[frame N]` lines against `ks_host_medium_9000.log`.
- **New tests for the mechanism itself**, and no others: I-1 at five moments;
  **phase across a motor stop** and **across a DRESB**, whose expected colour
  clock is **computed in the test** as *(motor-on CCK + 1 + held phase)* and
  never read back from the model; **site B bites** (a RESET while DF0 is
  selected with a run open ends the run **at the instruction**, and *this test
  fails if site B is omitted*); **P2 is in the set** (a DDRB write alone);
  the clock property's new carrier; the bench posture.
- **`check_drive_event_closure.sh` must be shown to BITE**, by deliberate
  mutation, one per clause, with the unmutated copy passing first.
- **The oracle rule:** no test may take its expectation from the new
  implementation; expected colour clocks are **transcribed arithmetic**
  (`anchor + k × 112`).

**The one observable difference, disclosed and bounded.** `word` changes
**111 colour clocks earlier** than it used to: the boundary at `b` delivers W
and `word` becomes W+1 at `b` itself rather than at `b + 111`. **The value
delivered at every boundary is identical**; only the instant at which a
white-box observer *between* boundaries reads the change moves. Its one
instrumented consumer, `ks_disk_run`'s `index_word0` counter, still counts
**exactly one per revolution**, but **may differ by ±1 at one frame boundary
per revolution, never in total.** Gate 4 reads the diff against that bound;
anything else is a defect. *This is registered so a benign shift cannot be
read as a regression, or a regression as a shift.*

**2. The board sitting — TWO boots, and the "before" box is already ticked.**
Both images must **announce their own name on the UART at boot**, so no
capture can be attributed to the wrong image.

- **Boot 1 — the R0467 standard image** (banner `r0467-rtf3-after`), R-PO
  +pacing stage, the medium inserted at the run's first drain callback — the
  configuration R0462's Gate 4 fixed and this release does not touch, so **no
  `main.c` change is needed for the reading**.
  - **THE PRIMARY CRITERION: `[R-PO+pacing] busy+output ≥ 115`**, against the
    recorded **104**.
  - Read beside it, **not gated**: `none` (against 110, and R0454's
    138/137/133), `+pacing(capacity)`, `paced(throttle ON)`, `lead_min5_us`.
  - **Validity (ADR-0052 D4), and the reading is VOID without it:** `none x4`
    flat within ±1 **and** `throttled = 0x0` throughout.
  - **Comparability is satisfied by construction:** the same frozen R0375
    guest, the same 134,784,170 colour clocks, the same standard image. **The
    only difference between 104 and this reading is the mechanism** — which is
    exactly why this instrument, and not the D8 counters, is the criterion.
- **Boot 2 — the R0467 Kickstart image** (banner `r0467-ks`), ADR-0059 D8's
  boot 2 method: the `[R0454 KS] D8` line at t = 60 s against the 2026-09-16
  capture, and the 5-second status lines for the **time structure** — the ones
  that showed the collapse coinciding with Workbench taking the screen, not
  with t = 0.
  - **The behavioural floor: `bad_sectors = 0` and AmigaDOS booting off the
    diskette. A faster machine that reads the disk wrongly fails this
    release.**

**3. The fork, declared BEFORE the sitting.** Reference posture after the
prime is 0 / 0 / ≥ 1 (ADR-0056); R0454's board figures were **0 / 0 / 4**.

- **RTF-3 ≥ 115 and counters restored to 0 / 0 / ≥ 4** → the finding is
  **discharged** and R0467 freezes.
- **RTF-3 ≥ 115 and counters NOT restored** → the residual is **the
  Workbench-era workload's own real-time cost**. That is **a new finding under
  §28.3, and a Platform Output question about the budget under a real desktop
  — NOT an extension of this release.** R0467 still freezes on its own
  criterion.
- **RTF-3 < 115** → **the release has not met its objective**, and the gap is
  **reported as a gap rather than rounded up**. The cost model and the measured
  `none` figure say where the remainder went.

**Bare-metal validation on the physical Raspberry Pi 4 is Francesco's alone.**
This release stops and hands off cleanly at that step.

### A1.6 — Alternatives considered (§7.5)

| # | alternative | why rejected |
|---|---|---|
| **A** | **Keep the per-CCK tick and accept the cost** | It fails D4.6's own pre-declared criterion by 11 points (104 vs ≥ 115) and costs the bare machine a fifth of its speed. Francesco's 2026-09-04 ruling makes real-time speed **Historical Fidelity**, not optional optimisation |
| **B** | **Optimise the tick in place** (early-out on `prev_pins` unchanged) | Still pays the call, the five-bit query and the compare on **every** colour clock, and leaves the cost proportional to the number of drives. It treats a structural defect as a constant factor |
| **C** | **Compute `word` lazily from a rotation origin at each read**, with no scheduled call at all | Removes a negligible 31.7 k calls/s at the price of making `word` **derived**, turning every white-box reader into arithmetic and every test oracle into a re-derivation |
| **D** | **A flag set by the CIA, polled per CCK** | Explicitly forbidden by D4.6's A4-C3: the drive must see **each** event's levels **in order**, so a select-then-deselect pair between two boundaries still latches the motor and steps. A flag collapses two events into one |
| **E** | **Site A only, with no site B** | **Introduces a real defect.** The CIA reset moves all five pins with no PRB/DDRB write (node0153), so a RESET while DF0 is selected would leave `prev_pins` stale and D5.2's run end would fire late. A1.5's site-B test exists to fail on exactly this |
| **F** | **A chipset → drive call at the CIA write** | Forbidden by A4-C3 and by D4.4's one-way arrows; it would put board wiring inside the chip |
| **G** | **Avoid `am_drive_dresb`'s new parameter** by any of three routes | All three fail: the caller-must-remember route breaks I-1 on a public entry; zeroing the phase shifts the grid by up to 111 CCK on exactly the RESET-then-restart path Kickstart takes; deferred reconciliation cannot recover the phase and may never run (A1.2 item 7) |
| **H** | **Read PB7 from `prev_pins` too**, for symmetry with PB0–PB3 | **Unsound:** PBON can move PB7 with no event (node0135), so `prev_pins` is not its live level. CONV-DT1 is deliberately asymmetric for this reason |

**The per-CCK tick itself now moves here from the decision**, with its measured
cost: **`none` 138/137/133 → 110, `busy+output` 118–130 → 104, at identical
guest workload** (E-DT3). *It was the right first choice — it is simpler, and
rotation genuinely needs a clock — and D4.6 pre-declared both the number that
would retire it and the fallback that would replace it. The number was read
and it retired it.*

### A1.7 — Register

| item | class | owner | trigger |
|---|---|---|---|
| **Drive tick cost: RTF-3 ≥ 1.15× mean (the only go/no-go)** | **DISCHARGED by this amendment** — read 2026-09-16 at **104**, a fail; the fallback is engaged | — | (closed) — was: a Gate 4 reading below it, which engages D4.6's fallback by amendment |
| **E-DT1** — PB0–PB3 move only through P1–P3; PB7 additionally through PBON paths, consumed only at a SEL0\* edge | established (repository sweep + node0135/node0153) | Platform Input | any new writer of `prb`/`ddrb`/`port_b_input`/`crb`, or a new caller of `am_cia_write`/`am_cia_reset` in `src/` — **guarded by `check_drive_event_closure.sh`** |
| **E-DT2** — the scheduled boundary reproduces the per-CCK boundary and word exactly | established by derivation | R0467 | D7.1(c)/(d) failing; the `[frame N]` diff differing beyond the disclosed bound |
| **E-DT3** — the per-CCK tick costs the bare machine about a fifth of its speed (`none` 138/137/133 → 110; `busy+output` 118–130 → 104, identical guest workload) | **established by board measurement 2026-09-16** | — | discharged as a finding; the repair's own reading is A1.5.2 |
| **H-DT1** — the PBON/SEL0\* sub-CCK race; node01AA's 1.4 µs setup/hold favours the event model | hypothesis; **no behaviour chosen on it** | Platform Input | hardware evidence of the latch's sampling instant; software driving DSKMOTOR\* from CIA-B timer B with PBON |
| **H-DT2** — ≈80–120 A72 cycles per CCK today, ≈4 after | hypothesis, order confirmed by E-DT3 | R0467 Gate 4 | boot 1 of A1.5.2 |
| **H-DT3** — removing the per-CCK cost restores the D8 window to 0 / 0 / ≥ 4 | **hypothesis, weaker than RTF-3** | Platform Output | boot 2; if not restored, A1.5.3's new §28.3 finding on the Workbench-era budget |
| **CONV-DT1** — the boundary reads SEL0\* from `prev_pins`; licensed for PB0–PB3 only by E-DT1, **PB7 always read live** | convention resting on E-DT1 | Platform Input | any new path that can move PB0–PB3; E-DT1's own trigger firing |
| **Disclosure** — `word` changes 111 CCK earlier than under the per-CCK model; **delivered values identical**. `ks_disk_run`'s `index_word0` may differ by **±1 at one frame boundary per revolution, never in total** | disclosure | R0467 | a `[frame N]` difference outside that bound |
| **The five changed public ENTRY POINTS** (A1.2 items 6–7), **plus D3.1's three field changes** in a public header — all in this amendment |  **owed — §6.3, Francesco's** | R0467 | A1's ratification; **Gate 3 may not open before it** |
| **RTF-3 ≥ 1.15× is re-read at R0467's Gate 4**, against the recorded 104, with the D8 counters beside it and A1.5.3's fork declared before the sitting | criterion + pre-declared fork | R0467 Gate 4 | a reading below 115; counters not restored with RTF-3 cleared → a new §28.3 finding |
| **`AM_DRIVE_WORD_CCK` (112) must still equal `AM_CHIPSET_DSK_WSER_PERIOD`** | invariant, carried from R0462/R0464 **unchanged** | R0462 / R0464 | any change to either figure |

**Where these rows go:** the **active** milestone register,
`PLATFORM_INPUT_MILESTONE_STATE.md`, at R0467's Gate 5.

> **[Amendment A3 to ADR-0061 (ADR-0091 D4, D5, D6, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** The rows E-DT1 and CONV-DT1 above read as the notes of A1.4 restate them (PB0-PB5 through P1-P3; PB6 and PB7 read live); their owner and triggers stand, and R-XD-PBON is the trigger of P7's convention.

### A1.8 — What Francesco is asked to ratify

1. **D4.6's criterion was never read, has now been read, and FAILS — and the
   fallback is engaged on that evidence.** `busy+output = 104` against the
   pre-declared **≥ 115**, with the bare machine at **`none` 110** against
   R0454's **138 / 137 / 133** at identical guest workload, thermal control
   flat and `throttled = 0x0`. **RTF-3 remains the go/no-go, unchanged at
   1.15×**, and is re-read at R0467's Gate 4 with the D8 counters beside it
   and the three-way fork of A1.5.3 declared **before** the sitting.
2. **The mechanism changes; the behaviour does not.** Pins are sampled at a
   **closed set of three events** (CIA-B PRB write, DDRB write, the CIA reset
   at a RESET instruction) instead of every colour clock, and rotation runs on
   a **word boundary the drive schedules itself** every 112 CCK. **The
   boundary's work, the mechanism rules, the sense lines, the write path and
   the 112-CCK period are untouched.**
3. **THE FIVE CHANGED PUBLIC SURFACES — every one of them yours under §6.3.**
   *(Gate 0 declared three; Gate 1 established there are five.)*
   1. **`am_drive_pins_event(drive, chipset, now)`** — new.
   2. **`am_bus_drive_pins_event(bus)`** — new; the drive is reached through
      the component that owns the wire, so D3.6's arrow is not broken.
   3. **`am_drive_next_boundary_cck(drive)`** — new, `static inline`, so the
      hot compare costs no call and reads no field across the boundary.
   4. **`am_drive_word_boundary(drive, chipset, now)`** — **replaces
      `am_drive_tick`, which is removed.**
   5. **`am_drive_dresb(drive, now)` — gains a `uint64_t now` parameter.**
      *This is the one to weigh.* The RESET instruction must capture the
      rotation phase and disarm, which needs `next_boundary_cck − (now + 1)`,
      and the entry **has no clock** once `cck` is deleted. **Three ways to
      avoid it were examined and all three fail:** letting site B do the
      capture leaves a public entry armed with the motor off (I-1 broken);
      zeroing the phase shifts the word grid by up to 111 CCK on exactly the
      RESET-then-restart path Kickstart takes; deferring the reconciliation
      cannot recover the phase and may never run at all.
4. **Alternative (L) becomes the decision**, and the per-CCK tick moves to the
   alternatives **with its measured cost** recorded against it.
5. **The declared cost, stated in advance.**
   - **What it buys:** the always-paid per-CCK cost falls from **≈165 executed
     instructions (LTO) to ≈4** — one load and one compare — plus one boundary
     call per 112 CCK while the motor turns.
   - **The one observable difference:** `word` changes **111 CCK earlier**;
     **every delivered value is identical**, and the only instrumented
     consumer may differ by **±1 at one frame boundary per revolution, never
     in total.**
   - **The one behavioural hypothesis:** **H-DT1**, a sub-CCK PBON/SEL0\* race
     no source describes, no Commodore software provokes, and which node01AA's
     1.4 µs setup/hold suggests the event model gets **closer** to the
     hardware. **No behaviour is chosen on it.**
   - **CONV-DT1's asymmetry:** SEL0\* comes from `prev_pins` (exact for
     PB0–PB3 by the closure), **but PB7 is always read live**, because PBON can
     move it with no event.
   - **One new file** (`check_drive_event_closure.sh`, shown to bite) and one
     `CMakeLists.txt` line; **`sizeof` re-measured at Gate 3, never
     predicted**; R0462's frozen specification superseded **by reference**,
     the frozen file unedited.
   - **What is NOT promised:** that the D8 counters recover. **RTF-3 is the
     criterion; H-DT3 is explicitly weaker**, and if RTF-3 clears while the
     counters do not, that is a **new §28.3 finding on the Workbench-era
     workload, not an extension of this release.**
   - **And in that branch R0467's own opening finding is TRANSFERRED, not
     closed** *(Gate 2, condition C5)*. This release was opened under §28.3
     **as** the D8-margin finding; if it freezes with RTF-3 cleared and the
     counters unrestored, **Gate 5 must open the successor §28.3 row** carrying
     that finding to its new owner, rather than let the ledger imply the margin
     was recovered. H-DT3's Register row carries the hypothesis; this clause
     carries the finding.

**What ratification buys:** the machine gets its headroom back — the
difference between 1.10× and a model that can carry a real desktop workload in
real time — at the cost of five public entries and one sub-CCK hypothesis.
**What it costs if the trade is wrong:** the signature change to
`am_drive_dresb` is permanent public surface, and H-DT1 is a behavioural
difference from the ratified per-CCK model that no source can currently
adjudicate. **If that is not a trade to make on this evidence**, the
alternative is to leave the per-CCK tick in place and carry a machine that has
already failed its own pre-declared fidelity criterion by 11 points.

## Amendment A2 (R0531) — a saturated write run: the sector wholly inside it is applied, including the last one

**Status: RATIFIED by Francesco 2026-10-08** (his words: *"[ra]tifico A2 ad ADR-0061, Q1–Q4 sì"*; revision 2, tree `235eea2e`), with his answers to A2's four questions, all "sì": **Q1** the Frozen Reference is corrected by a second recorded patch and a new tag; **Q2** the fix is adopted on the host evidence, the board repeat on the specified disk at the next batched sitting; **Q3** no counter of refused sectors; **Q4** the walker stays in the release's `docs/`. Drafted by R0531 (`releases/R0531_Lost_Sector/`). Paths written `docs/…`, `specs/…`, `logs/…` in this amendment are relative to `releases/R0531_Lost_Sector/`; ADR-0061's own lines are cited as `docs/adr/0061-drive-and-medium.md:N` at the tree `e8325fe2`. The Gate 2 history (the blind review, its conditions C1–C7 and their dispositions) is `releases/R0531_Lost_Sector/docs/adr_history.md`; the review is `releases/R0531_Lost_Sector/docs/gate2_blind_review_1.md`.

- **Release:** R0531, a defect found at the board sitting of 2026-10-07 (`R0531_Lost_Sector.md`). The ground for a release rather than an in-place edit is Manifest §28.3: "a validated machine behavior changes;" (`Aminds_Development_Manifest_v2.1.md:2736`).
- **Amends:** ADR-0061 **D5.3, Scope bullet** (the inside test of a saturated run, A2.D1); **H-DM1's row** and its Register row (the trigger has fired, A2.D5); the Register row for **a saturated run's seam** (reworded, A2.D5); and three passages that read as proof that nothing was lost but could not have shown it (`docs/adr/0061-drive-and-medium.md:17-21`, `:585`, `:702-703`; *Amends* 5 to 7). **Nothing else in ADR-0061 changes** (A2.D2).
- **Not implicated** (publish, swap and storage carry what the medium holds): ADR-0068 Amendment A2, ADR-0071, ADR-0059. The host half is exonerated by the host reproduction and by the board's counters `gen` = `wt_sectors`, `wt_failures` = 0 — not by the card's file, which mixes sessions (Context 1).
- **Corrects the Frozen Reference** (A2.D3, Francesco's Q1 = yes): Manifest §2.3.1/§2.3.2, ADR-0023 Amendment A1.D5, `reference/README.md`.

### Context

#### 1. The board evidence

At the sitting of 2026-10-07 (kernel `r0530-bench`, `logs/r0528_P1.log`) the sheet's two commands `makedir df0:A` and `makedir df0:B` were given on a fresh copy of `Wb13_1.adf` (sha256 `921ccb7e…`, loaded at `logs/r0528_P1.log:62`). The card's diskette afterwards (`card_wbtest_p1.adf`, sha256 `d433aa93…`) was read structurally (`docs/gate0_research.md`, S1):

- **Disclosure (revision 2, C1): the card's file mixes sessions.** It is not the end state of the captured session. The log's second boot loads a file with another hash (`1d62d09e…`, `logs/r0528_P1.log:138`), that session wrote nothing (`gen=0` on every line after it), and the file read at Gate 0 is neither of the two, so **an uncaptured later reboot wrote the card's file again** [inferred]. Its nine changed blocks are the result of more than one session. The card's file is evidence of the *kind* of damage, not of what the captured session alone did.
- **Nine blocks changed** against the original: 880, 885, 886, 1295, 1298, 1299, 1573, 1585, 1586. Block **880** (the root) has hash slot 6 pointing at block **1584**; block **1584** is **unchanged** and still holds a stale remnant of another file's header. Blocks 1585 and 1586, on the same track as 1584, **did** change (1585 and 1586 are two bitmap blocks; the file system allocates a new bitmap block at each flush). R0529's sitting from the same two makedirs (`card_wbtest_hang.adf`, `cd013e91…`) had 1584, 1585 and 1586 all changed.
- So `A`'s directory header never reached the card's file; the root's reference to it did. The OFS walker (`docs/gate0_scratch/ofs.py`) reports on the card copy four findings, all about that block, and two blocks (885, 886) in use by the bitmap but not reachable from the tree.
- **What clears the host half (revision 2: revision 1's arithmetic is withdrawn; Gate 0's S1 and S6 are corrected in place).** Two things, and neither reads the card's file. **(a) The host reproduction** (Context 2): on the host, with no card and no host half at all, both machines lose the same sector in the medium itself and the walker reports the same four findings. **(b) The board's counters:** at t = 135 s to 145 s the log reads `gen=10`, `wt_commits=9`, `wt_sectors=10`, `wt_failures=0` (`logs/r0528_P1.log:100-102`): `gen` = `wt_sectors` and `wt_failures` = 0, that is, every generation step the medium made was persisted and none failed. **Withdrawn:** revision 1 and Gate 0 added ‘nine distinct blocks changed on the card plus the root decoded twice (once per makedir) = 10’, which is wrong: the host's own logs show the root block changing in runs 1, 3, 5 and 7 of the seven runs of a two-makedir session (`logs/r0531_new_min2.log`), and the board-faithful variant ends at `generation` 8 for two makedirs (`logs/r0531_new_full2.log`); the board's 10 also counts the Workbench's own writes. Whatever is missing from the card's file was never decoded into the medium, by (a); (b) shows the host half persisted what the medium held.

#### 2. The host reproduction

On the host, with a scratch copy of the disk whose `s/startup-sequence` runs the two makedirs (nothing else written; the original ADF read in place), **both machines** (the new machine's library and the Frozen Reference's) produce **byte-identical media** and the same defect (`logs/r0531_new_min2.log`, `logs/r0531_ref_min2.log`):

- Seven track writes (alternating between the root's track, 80, and the track of the new headers and the bitmap, 144), **every one of 6,815 words — 1.076 revolutions of the 6,334-word PAL track.** This is not new knowledge: ADR-0061's own annotation records that "A real Kickstart write is **6,815 words**" (`docs/adr/0061-drive-and-medium.md:17-18`) and that it falsifies H-DM1's second clause.
- **In every run the model refuses exactly one valid sector: the last one in the stream**, whose sync sits at stream offset 6,272. Which sector that is rotates with the rotational phase.
- **A 22-phase sweep** of the drive's starting phase (0, 288, …, 6048 words; a scratch-only phase shift): 22 × 7 = 154 runs, **18 losses (11.7 %); 14 of the 22 sessions lose at least one sector, four of them two** (`logs/r0531_new_min2.log`, `logs/r0531_sweep_new_w*.log`). Phases **2016 and 2880** lose exactly block 1584 (`A`'s header), with 1585 and 1586 applied; the OFS walker then reports the **same four findings, all on block 1584,** as on the card copy (`logs/r0531_sweep_new_w2016.log`, `logs/r0531_sweep_new_w2880.log`). **The walker signature reproduces exactly; the allocation does not** (revision 2, C2): on the card `B` is at block 1573 and 1585 and 1586 are two bitmap blocks; on the host (phase 2016) `B` is at 1585 and the bitmap at 1586. Phase 3456 loses 1584 and 1585 (`A`'s and `B`'s headers); `docs/gate0_research.md` S4 lists 3456 with the first two, which is imprecise on this point and is corrected here.
- **The independent census (revision 2, C3).** The counts above were made with Gate 0's harness, whose `phys` flag treats every sector of a saturated run as written by the run and which replicated the predicate. They are re-measured by `docs/gate2_scratch/census.c`, which never calls or replicates `span_inside_run`: it stamps each ring position with the stream index of the newest word written there, and a **loss** is a valid sector whose 542 words are all stamped by this run, are contiguous in stream order, and whose content the medium does not hold after the decode. **Unfixed code, both trees: 154 runs, 18 losses, 14 of the 22 sessions losing at least one sector, four of them two; thirty makedirs: 71 runs, 11 losses, `generation` 60. Fixed code, both trees: 0 and 0** (`logs/r0531_census_{unf,fix}_{new,ref}_w<phase>.log`, `…_min30.log`; the unfixed figures agree phase by phase with Gate 0's logs, which `docs/check_citations.py` compares).
- **Thirty makedirs** (6,500 fields, both machines): 71 runs, **11 losses**, the root block four times; `generation` 60 against 71 decodable changes; the walker finds hash slots pointing outside the disk, headers with foreign keys, and a bitmap that disagrees with the tree on hundreds of blocks (`logs/r0531_new_min30_6500.log`, `logs/r0531_ref_min30_6500.log`).

#### 3. The mechanism, verified in the code

D5.1 saturates the run's length at the track's: the drive increments it only while `drive->wspan_len < drive->trk_len`, and says "saturates at one revolution (D5.1)" (`src/machine/am_drive.c:544-545`). The decoder asks each candidate sector whether it is wholly inside the run, and says of a refusal "not wholly written by this run: neither applied nor counted" (`src/machine/am_drive.c:451-452`). The test is `span_inside_run` (`src/machine/am_drive.c:303-317`; `reference/src/machine/am_drive.c:303-317` is identical). Its first clause is "if ((offset + count) > (uint32_t)drive->wspan_len) {" (`src/machine/am_drive.c:309`), with `offset` the sector's position **measured linearly from `wspan_first`** (`src/machine/am_drive.c:306`). For a run of 6,815 words the last sector's sync lies at linear offset 6,272, so `6,272 + 542 = 6,814 > 6,334` and the sector is refused. But a saturated run **covers every position of the ring**: the sector's 542 words are all in it, they are the newest word at every position they occupy, they are contiguous in stream order (the ring positions `first+6272 … first+6333` then `first+0 … first+479`, the latter being where the stream's tail overran its own leading gap), and they do **not** straddle the seam, the edge after `wspan_last` (the second clause, `src/machine/am_drive.c:312-315`, passes them). In D5.3's own words the sector is wholly inside the closed run ("sectors lying wholly inside the closed run", `docs/adr/0061-drive-and-medium.md:564-565`): the **saturated-case arithmetic is what is wrong**, not the rule.

Which spans the linear clause refuses and the seam clause does not refuse is exactly: a span, in a saturated run, that crosses ring offset `len − 1 → 0` (measured from `wspan_first`) without containing the seam edge. Such a span is contiguous in stream order (stream index `len − 1` is followed by `len` there), which is why accepting it is correct; this was checked as arithmetic at Gate 1 and by the truth table of `specs/lost_sector.md` §2.

#### 4. Why it is silent

D5.3 makes a span outside the run neither applied nor counted (`docs/adr/0061-drive-and-medium.md:566-568`), and the code does so (`src/machine/am_drive.c:451-452`). `bad_sectors` therefore stays 0 (it counts only invalid sectors wholly inside the run, C-DM8), `generation` simply advances once fewer, and the refusal is invisible unless **that sector's content changed in this write** — which is why it appears as an intermittent loss at about one in eleven track writes. The seam test in the existing suite writes 6,934 words of `$AAAA` (one revolution plus 600; `tests/machine/test_disk_drive.c:1205`) with no sector in them, so it asserts the saturation and the seam's position (`:1216-1222`) but never that a saturated stream's trailing sector is applied. Three passages of ADR-0061 read as proof that nothing was lost, and none could have shown a refusal. The ADR's own annotation says every real write "eight times at Gate 4 with no bad sector" (`docs/adr/0061-drive-and-medium.md:20-21`): `bad_sectors` counts only an invalid sector wholly inside the run, and a refused sector is never counted. The writes-quiet predicate is glossed "quiet = 1 therefore means every decodable guest write is in `bytes`." (`docs/adr/0061-drive-and-medium.md:585`): quiet says nothing is pending, not that nothing was refused. R0462's host write test (D7.3) is described as: "This confirms H-DM1, G2a's length against a real write, and C-DM8's counter at 0." (`docs/adr/0061-drive-and-medium.md:702-703`) — a counter at 0 cannot witness a sector that no counter sees; a refusal that touches no counter, and a loss that depends on the phase and on which sector changed, is not something that test could be relied on to see [inferred; R0462's run was not re-read at Gate 1]. Whether the defect is old: the string of the first clause enters the tree in exactly one commit, `076e999a`, R0462's Gate 3 of 2026-09-16 (`git log -S`, checked by `docs/check_citations.py`) — **it has been in the drive model since the model was written**.

#### 5. The grade of "wrong", and what the sources say

Manifest §2.3.1 allows the Frozen Reference to be touched "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1) — never to follow the new machine" (`Aminds_Development_Manifest_v2.1.md:432`). The honest grade of this finding is in two parts, and neither is overstated.

- **Against the ADR's own rule (internal contradiction, certain).** D5.3 says: "It applies **only sectors lying wholly inside the closed run**, with the inside test also taken modulo the track length." (`docs/adr/0061-drive-and-medium.md:564-565`). The implementation's first clause says otherwise for a saturated run (Context 3).
- **Against the hardware ground truth (what a drive does).** No AHRM or RKRM node describes a drive "accepting" a sector: acceptance is the project's own convention (D5.3, C-DM8), so no node adjudicates this *rule*. What the sources do establish is the behaviour a correct model must reproduce: the drive records the data presented while the write gate is open — "The data is only written when DKWEB- is active (low)." (`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:552-553`) — and trackdisk's layout of a track write is a gap and then eleven sectors with no intervening gap: "The first-ever write of the track from a buffer looks like this:" (`releases/R0462_Drive_And_Medium/docs/sources/rkrm_devices_disk_format_and_trackdisk.txt:103-104`) followed by sector offset values running 11, 10, 9 … 1 (`…rkrm_devices_disk_format_and_trackdisk.txt:105-107`), the value being "this many more sectors with no intervening gaps before I hit a gap" (`…rkrm_devices_disk_format_and_trackdisk.txt:109-110`); the drive's own numbering of it is `src/machine/am_drive.c:154-156`. The last sector of the stream is the one with the value 1. Two further passages carry the positive claim (revision 2, C7). **AHRM, node01AA (External Disk Connector Interface, *Signals When Driving a Disk*):** "This signal causes a selected drive to start writing data (provided by DKWDB-) onto the disk." (`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:556-557`; the same sentence is in the corpus at `/home/francesco/ahrm_adcd21/txt/node01AA.txt:83-84`, which `docs/check_citations.py` reads when it is present) — DKWEB- is the drive's *record* signal, and nothing in it filters a sector: what the controller presents while it is active is what the disk holds. **RKRM, Devices Appendix C, node015B:** the layout's own sample read of a written track, "Here is a sample read of this track:" (`releases/R0462_Drive_And_Medium/docs/sources/rkrm_devices_disk_format_and_trackdisk.txt:110-111`), shows `<junk>|sector9|sector10|<gap>|sector0|...|sector8|<junk>` (`:112`), with sector10 — the last sector of the first-ever write, whose value is 1 — present in what is read back, and the re-aligned result "result of track re-aligning:" (`:115`) shows `<GAP>|sector9|sector10|sector0|...|sector8|` (`:116`), all eleven sectors. A real diskette therefore holds the last sector. The model not recording it is a behaviour wrong against what the diskette would hold.

#### 6. What the defect cannot be

Gate 0 dispositioned the alternatives (`docs/gate0_research.md`, S6): an unflushed AmigaDOS buffer at power-off is excluded for the makedirs (every write lands within seconds, before the motor-off); the host half (`am_disk_io.c`, publish/persist) is excluded by the host reproduction, where the loss is in the medium with no card at all, and by the board's counters `gen` = `wt_sectors`, `wt_failures` = 0 (Context 1; Gate 0's S6 is corrected in place); a sector straddling the index or the seam is not this (runs cross word 0 routinely and decode correctly). A later flurry of Workbench writes on the card (per-directory name-list files, the root rewritten with an icon name dropped) is consistent with one or two further last-sector losses [inferred, not reproduced]; it is not load-bearing here.

### Decisions

#### A2.D1 — The corrected inside test for a saturated run

A span of `count` words starting at ring position `start` is **wholly inside the closed run** when **both** hold, with `len = trk_len`, `offset = (start + len − wspan_first) mod len`:

1. **(C1, the run covers the span)** `wspan_len = len` (the run is **saturated**: it covers every position) **or** `offset + count ≤ wspan_len`;
2. **(C2, the seam, unchanged)** `((wspan_last + len − start) mod len) + 1 ≥ count`.

In the code of `span_inside_run`, in **both** `src/machine/am_drive.c` and `reference/src/machine/am_drive.c`, the single changed condition is

```c
    if ((uint32_t)drive->wspan_len < len && (offset + count) > (uint32_t)drive->wspan_len) {
        return 0;
    }
```

in place of `if ((offset + count) > (uint32_t)drive->wspan_len) {` (`src/machine/am_drive.c:309`), with a three-line comment saying why (the text of the candidate patches is `docs/gate1_evidence/candidate_src.patch` and `candidate_reference.patch`; they apply strictly to the tree at `e8325fe2` and, for the Reference, to the named commit `8aa205e5` plus `R0530_level_latch.patch`, which `docs/check_citations.py` re-proves). `wspan_len` never exceeds `len` (`src/machine/am_drive.c:544-545`), so "`wspan_len < len`" is exactly "not saturated".

For a run shorter than a revolution the change is a no-op (the clause is kept). For a saturated run the surviving seam clause accepts exactly the spans that do not contain the seam edge in their interior, which is the text of D5.3. The function's header comment already says that "a saturated run covers the whole track" (`src/machine/am_drive.c:294-295`) — the code did not follow it.

The ratified wording of D5.3's Scope bullet is not edited; an annotation is added after it (A2 *Amends*, below).

#### A2.D2 — What D5.3 and D5.1 keep

The decoder's scan (cyclic, sync pair, info longword, both G1 checksums), the seam rule, C-DM8's counter (an invalid sector wholly inside the run is counted, now including a saturated run's trailing sector), `generation` advancing only when bytes change, writes-quiet, the run's recording and saturation (D5.1), what ends a run (D5.2), and the 6,334/6,392 track lengths. **No field of `am_drive_t` or of any public header changes**; `sizeof` is unchanged; no new state; the drive state that `src/machine/am_machine.c:1246` feeds to the per-line state hash (`LH`, FNV-1a) is unchanged.

#### A2.D3 — The Frozen Reference is corrected (Francesco's decision Q1, 2026-10-08)

Decided by Francesco on 2026-10-08 (Q1: yes). The amendment says:

- The Reference is corrected **by base plus a second recorded patch**, exactly the procedure ADR-0023 Amendment A1.D5 established and R0530 exercised: a new file `reference/corrections/R0531_last_sector.patch` (a unified diff against the **named commit** `8aa205e5`, paths `a/src/machine/am_drive.c`, one file, one hunk), applied **strictly** (`git apply --check`, then `git apply`, no fuzz) after `R0530_level_latch.patch`; `reference/src/machine/am_drive.c` made equal to the result; `reference/MANIFEST.sha256` regenerated (every file's hash plus one line per patch); one more row in `reference/README.md`'s correction list with the patch's sha256, the release and the tag; **a new tag `frozen-reference-r0531`** at the correcting commit, `frozen-reference` and `frozen-reference-r0530` kept where they are; `golden/` **not edited**.
- `tests/check_reference_frozen.sh` already loops over every patch (`tests/check_reference_frozen.sh:42` and `:62`, "for p in $patches"): this release **fires the trigger of R-0023-REFID** (a second patch added, the script's loop covering it) and must show the guard **passes** with two patches and **fails** on tampered copies of the second (`specs/lost_sector.md` §4, T-REFGUARD).
- The correction is **recorded, not silent**: `reference/README.md` gains the row; anyone measuring "against the Reference" after R0531 means the Reference corrected twice.
- **What a Reference-correcting release must satisfy, stated here as ADR-0023 A1.D5 stated it** (revision 2, C4). Manifest §2.3.2: "never edited except through a Reference-correcting release under v1.3's own cycle-level rules (§28.5, §31.4)" (`Aminds_Development_Manifest_v2.1.md:436`); Roadmap v2.1: "The Reference changes thereafter only through a release correcting a behaviour proved wrong against ground truth." (`Aminds_Strategic_Roadmap_v2.1.md:278`); §28.5 and §31.4 each name, for such a release, "scanline determinism and the barrier contract (§4.4, §17.3) — or, for a release correcting the Frozen Reference, v1.3's cycle-level requirements" (`Aminds_Development_Manifest_v2.1.md:2771`, `:3092`; the line ends with a semicolon at §28.5 and a full stop at §31.4). The cycle-level requirements are met as follows. **(i) The rule is evaluated at the same place and the same colour clock as before:** `span_inside_run` is reached only from `decode_run`, which `end_run` calls when a run ends (`src/machine/am_drive.c:477-485`; the causes are D5.2's, unchanged), and the corrected condition reads the same four run fields as the old one. **(ii) It adds no state** (A2.D2: no field, no `sizeof`), and changes no timing. **(iii) Determinism:** the corrected Reference run twice on a **writing** workload (the two-makedir disk at phase 2016, 3,000 fields, seven track writes) gives byte-identical logs and byte-identical media (`logs/r0531_census_det_ref_run1.log` and `…_run2.log`; sha256 of the medium `310d244e…` both times, of the log `c04b8b53…`); the three titles' goldens are reproduced byte for byte twice (`docs/gate1_evidence/goldens_corrected.log`); Gate 4 repeats both on the committed tree (`specs/lost_sector.md` §3, T-DET and T-GOLD / T-BAR).
- The Reference is corrected for the same reason and by the same arithmetic: `reference/src/machine/am_drive.c` is identical to the named commit's (`cmp` at Gate 1 against `git show 8aa205e5:src/machine/am_drive.c`: equal; R0530's patch touches `am_chipset.c` and `am_chipset.h` only), and its `span_inside_run` is identical to the machine's.

#### A2.D4 — The evidence this amendment requires of the release

Stated in `specs/lost_sector.md` and not repeated: the deterministic reproduction at the losing phases on both machines failing before and passing after; the 22-phase sweep; the saturated and unsaturated cases of the predicate as unit tests; the makedir scenario on a scratch copy; **the loss census, independent of any predicate, reading non-zero on unfixed code (18 and 11) and 0 on fixed code**; mutants; the three goldens byte for byte; barrier streams; the Oracle at ε = 0; the corrected Reference's two-run determinism on a writing workload; the check of every recorded expectation over a writing guest (R-0061-DUAL); a board sitting batched with R0532's on a specified disk (`specs/lost_sector.md` §7).

#### A2.D5 — The Register (below) is changed as stated

### What does not change

- **The three goldens.** The acceptance set's three titles write no disk. Verified at Gate 1 on the committed Reference with the harness of Gate 0 (a watcher on the drive's run state), over the same field counts as the goldens: *State of the Art* 12,800 fields, *Capricorn One* 12,000, *Workbench 1.3* 6,000 — each ends with `runs=0`, `gen=0`, `bad_sectors=0`, `recording=0`, and the diskette's hash after the run equals the one before (`docs/gate1_evidence/nowrite_*.log`). `span_inside_run` is reached only from `decode_run` for a run with `wspan_len ≠ 0` (`src/machine/am_drive.c:438`), so with no run it is never called: the goldens are unaffected **by construction**, and **by measurement**: the corrected Reference, built from the candidate patch in a scratch tree, reproduces the F lines of `golden/state_of_the_art`, `golden/capricorn_one` and `golden/workbench_13` **byte for byte** (12,800 / 12,000 / 6,000 lines), twice identically, with the Oracle's frames comparison at `VERDICT PASS` (exact 12,800 / 12,000 / 6,000, rows differing 0), using R0530's `run_goldens.sh` unchanged (`docs/gate1_evidence/goldens_corrected.log`); `git diff --exit-code -- golden/` is clean.
- **The barrier streams.** The corrected new machine's `--barriers` stream is byte-identical to the unchanged machine's on all three titles (3,993,600 / 3,744,735 / 1,872,000 barriers), same log.
- **What does change, on a writing guest (revision 2, C5, stated plainly).** On any guest that writes a saturated run, the corrected new machine's **per-line stream hash** differs from the unchanged machine's from the first write that has a trailing sector to apply: `line_drive_tap` folds every applied sector into it (`src/machine/am_machine.c:961-970`), so a sector now applied is folded where it was not. And `bad_sectors`, which the per-line state hash reads (`src/machine/am_machine.c:1247`), can differ when the trailing sector is invalid, since it is now counted (C-DM8). That is the correction's effect, not a regression; it is confined to guests that write, and **no recorded expectation of the acceptance set depends on it** (those titles write no disk).
- **Recorded expectations over a writing guest: each candidate the review named was run, not argued** (R-0061-DUAL, widened from "tests running both trees" to any recorded expectation over a writing guest; revision 2). Two scratch builds from HEAD, **unfixed** and **fixed** (the candidate patches, both trees), each linked into the real test targets; ctest and `run_rom_crossing.sh` run on both (`logs/r0531_dual_ctest_unf.log`, `…_fix.log`, `logs/r0531_romcrossing_unf.log`, `…_fix.log`). **R0525 `test_disk_io_diff`** (`releases/R0525_Disk_Image_IO/tests/host/test_disk_io_diff.c`): it plays the decoder's effect between boundaries and never runs the drive's decoder, so it cannot see the change; Passed on both builds; expectation unchanged, nothing for Gate 3 to do. **R0525 `test_refexport_m2`** and `test_refexport_m2_head`: T-M2a, b and e run *State of the Art* (no write) and T-M2c holds one 544-word pending run, shorter than a revolution, for which the change is a no-op; Passed on both builds; unchanged. **R0525 `r0525_rxhead_core_ref`**: the exporter copy of HEAD linked against the Reference, used only by those T-M2 runs over *State of the Art*; unchanged. **R0529 `test_swap_diff`**: derived from the same synthetic schedule, no drive decode; Passed on both builds; unchanged. **R0529 `run_rom_crossing.sh`** is the one real writing guest (Kickstart 1.3 writing four small files): both builds print `T-ROM: 0 failure(s)`, and the logs differ **only** in the informational control lines, not in any asserted figure: the control run with no swap, to field 3200, reports that A differs from its pristine image in 6 sectors unfixed and **15** fixed, and the idle control 5 unfixed and **10** fixed. That is the defect measured on a real guest: the unfixed drive recorded nine fewer of the sectors that guest wrote (a measurement of this workload, not a rate). Gate 3 retargets nothing, since no asserted figure moved; the control lines' expected values, if Gate 4 pins them, are the fixed build's. **R0522's board-hash tests** (`test_board_hash`, `test_board_method`, `t7b_script.txt`): the exporter over *State of the Art* and a medium-id check, no write; Passed on both builds; unchanged. **The drive's own suites** (`tests/machine/test_disk_drive.c`, `test_disk_dma.c`): Passed on both builds (229 checks), the seam test included. A frozen test whose recorded expectation changes only because a ratified rule changed is retargeted or amended where the assertion lives, never silently; **none needs it.** The rest of the suites are `verify`'s at Gate 4.
- **Public headers, state layout, hash coverage, the HAL, the board image's data structures.** Unchanged (A2.D2).
- **ADR-0061's other decisions, the Register's other rows, and every other ADR.**

### Amends

Exact text of what is amended, with the annotation added to ADR-0061 at ratification, in place, at each sentence (the ratified text is not otherwise edited, as the ADR's own practice):

1. **D5.3, Scope bullet.** It reads: "It applies **only sectors lying wholly inside the closed run**, with the inside test also taken modulo the track length." (`docs/adr/0061-drive-and-medium.md:564-565`) and "A sector straddling the run's edge (the remnant of a write shorter than a revolution, or split by a gap) is neither applied nor counted. For a saturated run, a sector straddling its **seam** mixes the latest words with earlier ones; it is neither applied nor counted either." (`docs/adr/0061-drive-and-medium.md:566-570`). **Annotation added:** *[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.] Wholly inside, for a saturated run, is: every position of the ring is covered, so the span is inside unless the seam edge falls in its interior; the linear offset from `wspan_first` is compared with `wspan_len` only for a run shorter than a revolution (A2.D1). The trailing sector of a 6,815-word Kickstart write is applied.*
2. **H-DM1's row** reads: "Kickstart 1.3 writes a track as one write transfer, no longer than one revolution" (`docs/adr/0061-drive-and-medium.md:87`). **Annotation added:** its second clause is already falsified (the ADR's own annotation, `docs/adr/0061-drive-and-medium.md:17-18`); its consequence for D5.3, that the saturated case is the **usual** case, is what A2 corrects the test for.
3. **Register, H-DM1.** Its trigger reads: "D7.3 applying fewer than 11 sectors per write" (`docs/adr/0061-drive-and-medium.md:808`). The **trigger has fired** in the substance of its words (the model applied ten of eleven sectors of a track write), though it was observed at a board sitting and not through D7.3; **annotation** to that effect, and the row's trigger reworded in A2.D5 below.
4. **Register, the saturated run's seam.** The row reads: "A saturated run's seam (after `wspan_last`), and sectors straddling it, neither applied nor counted" (`docs/adr/0061-drive-and-medium.md:827`) and its trigger: "a guest write longer than one revolution losing a sector" (`docs/adr/0061-drive-and-medium.md:827`). It has **fired** (not at the seam: at the linear clause); the seam clause **stands**; row reworded in A2.D5.

5. **ADR-0061 lines 17-21, the annotation to the Context's bullet on H-DM1's second clause.** It reads: "eight times at Gate 4 with no bad sector" (`docs/adr/0061-drive-and-medium.md:20-21`). **Annotation added:** *[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.] "No bad sector" could not have shown the loss of a valid sector: `bad_sectors` counts only an invalid sector wholly inside the run, and a refused sector is neither applied nor counted. Eight saturated writes with the counter at 0 were compatible with one valid sector refused in each of them.*
6. **ADR-0061 line 585, the writes-quiet predicate's gloss.** It reads: "quiet = 1 therefore means every decodable guest write is in `bytes`." (`docs/adr/0061-drive-and-medium.md:585`). **Annotation added:** *[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.] Until A2, the phrase excluded the trailing sector of a saturated run, which the decoder refused; quiet = 1 says that nothing is pending, and no counter could see a refused sector.*
7. **ADR-0061 lines 702-703, the D7.3 host write test's claim.** It reads: "This confirms H-DM1, G2a's length against a real write, and C-DM8's counter at 0." (`docs/adr/0061-drive-and-medium.md:702-703`). **Annotation added:** *[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.] The counter at 0 confirms C-DM8 only for invalid sectors; it could not see a valid sector refused by `span_inside_run`'s linear clause (A2.D1), so it did not discharge the saturated case.*

### Alternatives considered (§7.5)

- **A. Leave D5.3 and the code as they are; disclose.** Rejected: the loss is silent data loss in guest writes at about one track write in eleven; the code contradicts the ADR's own wording; a disclosure cannot protect a user's diskette.
- **B. Correct the new machine only; leave the Reference as it is.** *Rejected by Francesco's Q1 = yes; it was the alternative to Q1's "no".* It was workable for the **acceptance set** (no write; Context and "What does not change"), and costs: the two trees disagree on every guest write that loses a sector, so any Reference-versus-new comparison that includes a guest track write differs from the first affected write on; the Reference stays a known-wrong instrument for writes, and §2.3.1's own condition, a behaviour shown wrong against the Authorized Technical Ground Truth, is met by this finding on the grade Context 5 states, so leaving it is a choice to keep a known defect in the instrument. Which existing recorded expectations over a writing guest could differ between the trees was **checked at revision 2** ("What does not change"): none of the candidates the review named does, so the cost named here is for future comparisons, not for a test that exists today (R-0061-DUAL stays open for `verify` at Gate 4).
- **C. Drop the first clause altogether (seam only).** Rejected: for a run shorter than a revolution the first clause is what refuses a remnant straddling the run's start (case P6 of the truth table, `first = 100`, 3,000 words, a sector at 90: refused by the first clause alone, accepted without it).
- **D. Use `wspan_len ≤ len` or `wspan_len + 1 < len` for the saturation test.** Rejected, shown by mutant: `≤` is the unfixed code; `+ 1 <` accepts a span containing the one unwritten position of a 6,333-word run (case P7).
- **E. Decode from the DMA stream rather than the ring** (so that "the last sector" needs no arithmetic about positions). Rejected for this release: a new mechanism, a different state, and a change to D5.1's account of what a run is; the one-condition change achieves the ratified rule.
- **F. A counter of valid sectors refused, so the loss could never again be silent.** Not in this release: it adds a field to `am_drive_t` (a public header, Manifest §6.3, and a change to the drive state the per-line state hash reads, `src/machine/am_machine.c:1246`). Put to Francesco as Q3, with the recommendation not to.

### Consequences

**For the code.** One condition in one function in two trees; no new state; no timing change; the goldens, the barrier streams and the Oracle are unaffected as measured above. With the candidate fix compiled into a scratch tree: the same 22-phase sweep gives **0 losses on both machines** (the independent census, revision 2; and by Gate 1's walker measure), `generation` 8 at every phase and 7 runs at every phase, the media of the two machines byte-identical at every phase, and the OFS walker finds **25 directories and 0 errors at every phase** (`docs/gate1_evidence/sweep_fixed.txt`); the thirty-makedir disk (Gate 0, S5) ends with 0 losses, 30 directories and a bitmap in agreement with the tree (`logs/r0531_fix_new_min30_6500.log`, `logs/r0531_fix_ref_min30_6500.log`).

**For diskettes already written on the card.** Every guest track write of any version of the drive model since the clause entered the tree (2026-09-16) may have lost the last sector of its stream, **when that sector's content changed in that write**. The rate **measured** is about one track write in eleven (18 of 154 runs; 11 of 71), on sessions of directory creation, where a track write changes one or two of the track's eleven sectors and the chance that the changed one is the last in the stream is about 1/11. **The rate is a property of the workload, not a constant**: a write that changes most of its track's sectors (a file saved over several blocks of one track) has its last sector changed almost every time, so it loses one nearly every time [inferred from the mechanism, not measured at Gate 1]; the Workbench's own housekeeping writes count as track writes. What "lost" means for a user depends on **which block** it was:

- A stale **file data block** leaves a file whose one block holds the previous bytes; the structure is intact and **no tool can tell**. It is the case Aminds can least find, and the most likely to go unnoticed.
- A stale **directory header, root or bitmap block** leaves a structural inconsistency, which the OFS walker reports (the sitting's card copy is of this kind). A later write that rewrites the same block at a non-losing phase heals it (the root is rewritten at every makedir), so the *final* state of a diskette is not a simple function of the count.

What Aminds **cannot** do: nothing can recover a sector that was never persisted — the medium never held it, the card's file is a faithful image of the medium, and no log of the refusal exists (the refusal was silent: the counters do not record it). Which diskettes lost a sector, and which sector, cannot be determined after the fact except through structural inconsistency. What can be done: from the fix on, no loss; a read-only host-side consistency check (the walker used at Gate 0 and Gate 1) shows the structural cases; replacing a damaged card diskette from its original is always possible (the host half writes the card's copy; the original `Wb13_1.adf` still has the hash it had, `921ccb7e…`); and a guest-side validator can be tried **on a copy**: the very `Wb13_1.adf` carries `c/DiskDoctor` (the walker lists it), and whether it can mend a given case is **not established here and not claimed** (it is a guest program whose behaviour this project has not examined; it can only work on the structure that exists, not on a block that was never written). Shipping the walker as a tool is Francesco's decision (Q4).

**Observed at Gate 1** (`docs/gate1_evidence/card_walks.txt`; the card copies read in place, no byte written, no content quoted): of the six card diskette copies on the host, `card_wbtest_p1` shows the signature described (4 walker findings); `card_wbtest`, `card_wbtest_hang`, `card_wbtest_r0529` and `card_swapb_r0529` are clean; `card_MonkIsla` shows 5 findings on two blocks (1195, 1196) that differ from `MonkIsla_orig` by **new** content (they now hold header-typed blocks), which is not the stale-content signature of this defect — attribution is **not examined and not claimed**.

**For the Reference** (A2.D3, decided): the instrument measured against changes for the second time; every comparison made before is unaffected for the acceptance set (no write); the correction is recorded in `reference/README.md`, `reference/corrections/`, the manifest and a tag.

**For the R-WB1 history.** Francesco's Gate 0 point (2): whether R-WB1's September occurrence and any earlier observation of a damaged diskette after writes should be re-read in this light is a hypothesis, not an inference; Gate 1 does not re-open them (R-0061-HIST).

### Register (rows for the active milestone register at Gate 5; every row has an owner and a trigger)

| row | class | owner | trigger |
|---|---|---|---|
| **R-0061-LAST** — the last sector of a saturated run was refused by `span_inside_run`'s linear clause | defect, fixed by this release | R0531 | closes at Gate 5 when the fix, its tests, and the second patch, the manifest, the README row and the tag are frozen in both trees |
| **H-DM1** (`docs/adr/0061-drive-and-medium.md:808`) — second clause falsified at R0462; its consequence for D5.3 corrected here | hypothesis, trigger fired | R0531, then the Independent Components register | reworded at Gate 5 to: a guest track write applying fewer than 11 of its sectors (the loss census, `specs/lost_sector.md` §3, non-zero on a build meant to be fixed) |
| **R-0061-SEAM** — ADR-0061's Register row "A saturated run's seam" (`docs/adr/0061-drive-and-medium.md:827`), reworded: the seam clause stands, the linear clause was the defect | convention | R0531, then the Independent Components register | a guest write longer than one revolution losing a sector at any position (the loss census non-zero on a build meant to be fixed) |
| **R-0061-DUAL** — any recorded expectation over a writing guest, in either tree, that the correction could change | candidates checked at revision 2 ("What does not change"); the rest owed | R0531 Gate 3 | `verify` showing any difference after the fix (a frozen test is retargeted or amended where the assertion lives, only under the ratified rule), or a dual-tree difference in one tree only (Q1 = no, not the case) |
| **R-0023-REFID** (ADR-0023 A1) — fired: a second patch in `reference/corrections/` | OPEN → to be closed | R0531 Gate 4 | the guard passing with two patches and failing on the tampered second (T-REFGUARD); Q1 = yes, decided |
| **R-0061-BOARD** — the board repeat on the specified disk (ten makedirs, `LoadWB` kept, guarded against a reboot; `specs/lost_sector.md` §7): write, power-cycle, the card's file checked by hashes and the walker, then a second boot | **CLOSED 2026-10-08** by the board repeat (`releases/R0531_Lost_Sector/docs/gate4_board_sitting.md`) | R0531 Gate 4, batched with R0532's (Francesco) | the next batched sitting; closes on the walker clean over the card's file, `gen` = `wt_sectors` with `wt_failures` = 0, the desktop reached on the second boot, and the card's file unchanged by it |
| **R-0061-VISIBLE** — a valid sector refused by the decoder is invisible to every counter | accepted disclosure (Q3: no) | Francesco | a report of a damaged diskette after writes that the pipeline does not explain |
| **R-0061-CARDS** — diskettes already written on the card may carry stale blocks (Consequences) | disclosure | Francesco (he holds the card) | his decision to audit, restore or replace any card diskette; Q4 for the tool |
| **R-0061-HIST** — re-reading R-WB1's September occurrence and earlier observations of damage after writes | hypothesis | Francesco | he asks for it; no Aminds action until then |

### Decisions of Francesco (ratification, 2026-10-08)

1. **Q1 — the Frozen Reference is corrected** by base commit `8aa205e5` plus the recorded patches `reference/corrections/R0530_level_latch.patch` and `reference/corrections/R0531_last_sector.patch` (A2.D3); the tag `frozen-reference-r0531` is created at Gate 5 on the freeze commit; `frozen-reference` and `frozen-reference-r0530` are kept.
2. **Q2 — the fix is adopted on the host evidence** (both machines; the independent census 18 and 11 losses before and 0 after); the board repeat on the specified disk (`specs/lost_sector.md` §7) is carried to the next batched sitting, with R0532's (R-0061-BOARD).
3. **Q3 — no counter of refused sectors**: R-0061-VISIBLE stays an accepted disclosure; the census tests make a recurrence visible.
4. **Q4 — the walker stays in the release's `docs/`** (`docs/gate0_scratch/ofs.py`); shipping it in `tools/` is a release of its own, his to open; whether to audit, restore or replace card diskettes is his (R-0061-CARDS).

## Amendment A4 (R0584, RATIFIED by Francesco 2026-12-10) — the motor latch takes MTR* low in the previous pin state OR the new one (C-DM11 amended to C-DM11')

Status: RATIFIED by Francesco 2026-12-10 (his Q1 "a: ratifico A4 (Recommended)", releases/R0584_Games_Campaign_Corrections/docs/gate1/risposte_ratifica.txt); placed 2026-12-10 at R0584's Gate 3; IMPLEMENTED on the host at Gate 3; SITTING PASSED 2026-12-11 (rule L 73 of 73 windows to t=365, worst -94 us at t=325; the board Oracle PASS over 13,109 fields); **FROZEN 2026-12-11 (R0584)**, his "a: congela e unisci (Recommended)" (releases/R0584_Games_Campaign_Corrections/docs/gate5_freeze.txt); the Frozen Reference's tenth correction, tag `frozen-reference-r0584`.
His answer that binds it (Gate 0, docs/gate0/risposte.txt, as received): Q3 "a: sì (Recommended)" to "C-DM11 -> motore acceso se MTR* era basso prima O e' basso dopo".

A4.1 CONTEXT.
  ADR-0061 Decision 3.4, "Motor" (docs/adr/0061-drive-and-medium.md:286-290): "The latch takes PB7 at SEL0*'s falling edge. When SEL0* and PB7 change in the
  same PRB write, the latch takes the value after the write (C-DM11)"; its register row (:840): "C-DM11: SEL0* and PB7 in one write, latch takes the new PB7
  | convention | Platform Input | hardware evidence".
  Crazy Cars II's trackloader (campaign A2, disassembled from a field-945 dump: $2AAEA "motor on and spin up") writes $7F and then $F3 to $BFD100 (CIA-B PRB),
  waits about one second, and loops on CIA-A PRA bit 5 (RDY*, active low). $7F: MTR* low, every select high. $F3: MTR* HIGH, SEL0* low. Under C-DM11 the second
  write latches MTR* = 1 (motor OFF), RDY* stays high, the loop never ends: a plain blue screen, motor 0 from field ~880. Machine and Frozen Reference agree
  on that stuck state (Oracle PASS), which is why the Oracle could not see it.

A4.2 DECISION (the amended rule, C-DM11').
  At SEL0*'s falling edge (the drive's own select edge, the one the latch already waits for) the latch takes the motor ON if PB7 (MTR*) was LOW in the pin
  state of the PREVIOUS event OR is LOW in the new pin state; it takes the motor OFF only if PB7 was HIGH in both. Nothing else about the latch changes: it is
  still clocked by SEL0*'s falling edge alone; a write that does not lower SEL0* never changes the latch.
  In code, one condition at the existing latch (src/machine/am_drive.c:940, reference/src/machine/am_drive.c:792):
      drive->motor = (uint8_t)((((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u)) ? 1u : 0u);
  `prev` is `drive->prev_pins`, the drive's EXISTING stored previous pin level, read at the top of am_drive_pins_event (am_drive.c:908) and stored again at its
  end (:987-989); its bit 7 (AM_DRIVE_PIN_MOTOR) is inside the stored mask ($8F for DF0 is 1000 1111). No new field, no new state, no new function.
  The rule is the same for every unit of an AM_EXT_DRIVES build (ADR-0061 A3 / ADR-0091 D4): the latch statement is shared, `sel0_*` are the unit's own
  select (R0570), MTR* is the one PB7 line all units read.

A4.3 WHAT IT IS, AND WHAT THE TWO TEXTS THAT SAY OTHERWISE BECOME (stated, not absorbed).
  (a) "Previous" is "at the previous EVENT" (the last time am_drive_pins_event ran: a CIA-B PRB or DDRB write, or the CIA reset), which is exactly what the two
      pinned emulators call prev_data / oldMtr (the previous register write's data). Every PRB write is an event, so for a software sequence of PRB writes
      "previous" is "the previous PRB write".
  (b) CONV-DT1 (ADR-0061 A1; widened by A3 to PB0-PB5, with PB6 and PB7 read live) says PB7 "may NOT be taken from prev_pins, because PBON can move it with
      no event at all", and tests/check_drive_event_closure.sh's header repeats it. The statement is about the CURRENT level of PB7: still read live from
      `pins`, as before; that is the only reading the closure argument needed. A4 adds a second reading, of the level PB7 HAD at the previous event: the
      stored level, by definition not a claim about PB7's live level between events. If PBON moved PB7 between the previous event and this one (R-XD-PBON: PBON
      are not events, by convention; no title is known to enable it on PB7 while selecting a drive), the OR uses the older level, as the emulators do (they
      have no PBON path to the pin). Both texts are ANNOTATED (A4.6), not rewritten. Register row R-DM-MTR-PREV (A4.5).
  (a') WHAT COUNTS AS AN EVENT (Gate 2 finding 4). The stored `prev_pins` is refreshed at EVERY am_drive_pins_event: a PRB write, a DDRB write, the CIA reset (and
      the machine-side events of am_machine.c). The emulators' prev_data is the previous PRB write only. The two agree whenever the intervening events leave the
      pin level as it was: a DDRB write that changes no driven pin re-stores the same pins, so "$7F, DDRB write, $F3" reads MTR* low as "previous" in both (test T-A11,
      expected motor 1). They differ only if an intervening DDRB write CHANGES which pins are driven and so changes the level of PB7 (a DDRB write that releases or
      drives PB7): there the machine's "previous" is the level after that DDRB event, the emulators' the level of the last PRB write. This is the one case where a
      DDRB-driven pin change counts as the previous event; no title is known to do it; it is stated under R-DM-MTR-PREV (A4.5), not a rule change.
  (c) The amendment changes C-DM11 only where PB7 was low in the previous state and is high in the new one, in the select write: the setup-violating pair
      (node0110, node01AA: the system sets MTRXD* at least 1.4 us before it selects and holds it 1.4 us after; a write that changes both at once violates
      both). Every sequence that respects the times, and every sequence of the manual's own routines, is unchanged: motor on ($7F then $77: low in both) and
      motor off ($FF then $F7: high in both) latch as before; "high before, low after" (the existing C-DM11 case) still latches ON.

A4.4 SOURCES AND CLASS.
  [established] node0110 (J7 pin 8, MTRXD*: "Motor on data, clocked into drive's motor-on flip-flop by the active transition of SELxB*. Guaranteed setup time
  is 1.4 usec. Guaranteed hold time is 1.4 usec."); node01AA ("The system will always set MTRXD- at least 1.4 microseconds before it selects the drive, and
  will not change MTRXD- for at least 1.4 microseconds after selecting the drive ... a D flip-flop, whose D input is the MTRXD- signal, and whose clock input
  is activated by the off-to-on (high-to-low) transition of its SELxB- signal"); node018F Table 8-5, PB7 ("Each drive will latch the motor signal at the time
  its select signal turns on"). WHAT THE SOURCES DO NOT STATE: what the flip-flop holds when D changes at the instant of its clock edge; the manual states
  the times the SYSTEM keeps, and the game breaks them, so the manual is silent on the case and C-DM11 was a registered CONVENTION, not a reading of it.
  [hypothesis-grade, one lineage] WinUAE 975a167c disk.cpp:3599-3606 (read at Gate 1: "if ((prev_data & 0x80) == 0 || (data & 0x80) == 0) { /* motor off:
  if motor bit = 0 in prevdata or data -> turn motor on */ drive_motor (drv, 0); } else if (prev_data & 0x80) { ... drive_motor (drv, 1); }", on the select
  transition; the cited block 3588-3606 reads "tested with small assembler code on real Amiga 1200"); vAmiga 7ae95310 FloppyDrive.cpp:1426-1437 ("The motor state
  can only change on a falling edge on the select line ... Drive motor logic from SAE / UAE: if (!oldMtr || !newMtr) switchMotorOn(); else if (oldMtr)
  switchMotorOff();"). The two are one rule from one origin (vAmiga's own comment); weight: concordant, not independent.
  Original software: Crazy Cars II (ADR-0036 A1's class, on its terms: the title ran on real Amigas).
  CLASS OF THE AMENDMENT: a CONVENTION amended (C-DM11 -> C-DM11'), evidence class "original software, with two concordant hypothesis-grade sources of one
  lineage". Not a manual fact. A4 does not claim the physical flip-flop does this; it claims that a program that ran on the physical machine needs it.

A4.5 CONVENTION AND REGISTER ROWS.
  C-DM11' | convention | Platform Input (owner unchanged) | trigger: hardware evidence (an A500 trace of the select write with MTR* changing in the same write).
  C-DM11's row (:840) is annotated "[R0584, ADR-0061 A4: amended to C-DM11']"; its trigger stays.
  R-DM-MTR-PREV (new row, trigger: a title that enables PBON on PB7 and selects a drive, or a hardware trace): the previous level is the level at the previous
  event, not the live pin level between events (A4.3 (b)); and "event" includes a DDRB write, so a DDRB write that changes the level of PB7 between two PRB writes
  becomes the "previous" level, where the emulators keep the last PRB write's (A4.3 (a')); no title is known to do it.

A4.6 AMENDS / ANNOTATES (placed at Gate 3, after ratification; frozen text is annotated).
  | text | clause | what changes |
  | docs/adr/0061 :286-290 | Decision 3.4 Mechanism, Motor | annotation: "[R0584, ADR-0061 A4: when SEL0* falls the latch takes ON if PB7 was low in the previous pin state OR is low in the new one (C-DM11')]" |
  | docs/adr/0061 :840 | register row C-DM11 | annotation (A4.5) |
  | docs/adr/0061, CONV-DT1 / E-DT1 text (A1, A3) | "PB7 is never read from prev_pins" | annotation (A4.3 (b)) |
  | tests/check_drive_event_closure.sh header (lines 18-21) | the same sentence | annotation only; none of its seven clauses changes (none counts PB7 reads) |
  | src/machine/am_drive.c:926-941 comment and the line :940 | the latch | the one condition; the comment gains the C-DM11' paragraph |
  | reference/src/machine/am_drive.c:778-792 | the same | the same text, by the patch |
  | tests/machine/test_disk_drive.c:281-303 | the C-DM11 assertion | annotation only: the assertion (high before, low after: ON) is still true; the new cases are this release's own |
  Not amended: D3.1-D3.3, D3.5-D3.6, the step, the side, the spin-up rule (C-DM5), C-DM13 (SEL0* and PB0 in one write step the drive), A1's closure E-DT1.

A4.7 ACCEPTANCE (the specification's section A): Crazy Cars II reaches its race (host, Oracle epsilon = 0; Gate 0 t3: from field 949, PASS/PASS); the host
  test pins the sequences of A4.3 (c) and the two new ones; one mutant (the new-level-only rule) is killed; the acceptance set and R0565's nine titles are
  unchanged field for field (Gate 0 t3: 0 of 34 titles but Crazy Cars II changed by this rule).

A4.8 ALTERNATIVES.
  (a) "the new level only" (C-DM11 as it stands): rejected, Crazy Cars II does not run. (b) "the old level only": rejected, it contradicts the existing
  high-before/low-after case and the standard on-sequence's second write ($77 after $7F is low in both; but $7F after $FF would latch OFF). (c) a one-colour-clock
  delay of the select edge so that MTR* "settles first": rejected, new state and a timing invention with no source. (d) change the title's input (a script
  cannot change its own trackloader). (e) leave C-DM11 and add a per-title exception: rejected (No Magic, Manifest 7.2).

A4.9 QUESTION FOR FRANCESCO: Q1 of docs/gate1/ratification_questions.txt.
