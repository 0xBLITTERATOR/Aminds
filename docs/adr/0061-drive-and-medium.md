# ADR-0061 — The drive and the medium: DF0 with a diskette

- **Status:** **RATIFIED by Francesco, 2026-09-16 ("Ratifico ADR-0061 rev 8"), revision 8.** Gate 2 attempt 6 (blind, Opus) returned PASS WITH CONDITIONS and its conditions are applied; the reviewer judged a seventh attempt unwarranted.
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
     (`src/hal/rpi4/main.c:150`, `mmu.h:22`).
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
     (`am_machine.c:524-540`), after `am_bus_init`; `am_bus_reset` keeps it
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
     called from there (`am_memory.c:591`); it obtains the drive's sense value through a bus entry (D3.6), not by dereferencing `bus->drive`.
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
     `am_machine_shutdown` (`am_machine.c:509-519`) calls `am_drive_flush`,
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
     (`am_chipset.c:3272-3273`), passed from its one call site
     (`am_memory.c:591`). Memory obtains it through a bus entry,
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

### D4 — The drive tick, the word boundary, the index and the boundary entries

1. **The drive tick.**
   - **Call site.** `enter_one_cck` calls `am_drive_tick(bus->drive,
     bus->chipset)` right after `am_chipset_tick` (`am_bus.c:96-98`), when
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
       (`main.c:848`), while the only insert site in the project is R0463's,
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
       per-field lead instrument (`lead_min5_us`, `main.c:895-907`,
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
- **Insert:** refused with `AM_ERROR_INVALID_ARGUMENT` when a medium is
  already present (eject first; a swap is always eject → load → insert).
  Otherwise it sets `medium` and invalidates the track; synthesis happens at
  the next qualifying word boundary (D2.2). `chng` stays set until a step
  (D3.5).
- **`generation` across a swap.** It belongs to the caller's
  `am_disk_medium_t` and is never reset by the machine. R0463 owns the mark:
  it records `generation` after a load and after each write-back, and
  compares against it (ADR-0059 D5).
- **The medium's exclusive-writer rule.** Between insert and eject only the
  decoder writes `bytes`. R0463 loads before insert and writes back only
  while quiet, reading `bytes` (ADR-0059 D5).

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
4. **Board validation** is Francesco's and needs R0463: ADR-0059 D8's boot 2
   method, plus the `generation`, writes-quiet and `bad_sectors` values
   printed at the write-back.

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
| C-DM11: SEL0\* and PB7 in one write, latch takes the new PB7 | convention | Platform Input | hardware evidence |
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
