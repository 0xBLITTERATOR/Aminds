# ADR-0061 — The drive and the medium: DF0 with a diskette

- **Status:** **DRAFT, revision 3, 2026-09-15. Not reviewed.**
  - **Gate 2 attempt 1** (blind, Opus) returned **FAIL**. Every finding
    is mapped to its repair in
    `releases/R0462_Drive_And_Medium/docs/gate2_attempt1_disposition.md`.
  - **The FIFO part moved out.** The controller FIFO (G5), with its
    amendment to ADR-0031, is now **R0464's ADR-0031 Amendment A1**
    (proposed), under §28.3. This ADR uses the controller's drive boundary
    as that amendment defines it.
  - **Gate 2 attempt 2** runs after A1's own Gate 2.
- **Release:** R0462, milestone Platform Input.
  - Gate 0: `releases/R0462_Drive_And_Medium/docs/research_gate0.md`
    (addenda 1 and 2).
- **Model:** revisions 1–2 were drafted by a subagent and the main session;
  revision 3 was written in the main session. All ran on Opus 5, with
  effort not configured. Gate 2 states the settings actually in force.
- **Depends on:**
  - **ADR-0031 Amendment A1** (R0464, proposed): the FIFO and
    `am_chipset_disk_input`/`_output`'s semantics. R0464 is integrated
    first.
  - **ADR-0060 S6** (ratified): WinUAE and vAmiga are admitted for G1, G2a,
    G2b, G3 and G4, and **not** for other drive mechanics
    (`0060:355-362`).
  - **ADR-0059** (ratified, revision 7): D9's medium ownership (`0059:550`)
    and D10's six dependencies (`:553-563`).
- **Amends, if ratified:**
  - **ADR-0055 D2**, its DF0 row: it becomes the drive's state. C-DK1 is
    retired; C-DK2 is narrowed (D3.5).
  - **ADR-0031 decision 9**: its step/side/motor deferral (`0031:309`) is
    discharged. Decision 2's boundary (`:117`) is used, not changed.
  - **ADR-0022 D5**: its FLAG-source deferral is discharged for CIA-B.
  - **It does not amend ADR-0023 D6.** Drive state is **not** chipset state
    (D3.1).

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
| **I-DM1** | A step refused at track 0 still resets CHNG\* | Table 8-5 says *"a step pulse"* (`ahrm_disk_nodes.txt:309-310`) | D7.1(b) swap test; hardware evidence |
| **I-DM2** | node0110's reset *"write-protect flip-flops"* is an internal write inhibit, not WPRO\* | `ahrm_disk_nodes.txt:486-488` | evidence of WPRO\* after reset |
| **I-DM3** | node015C's *"Even bits are shifted left one bit position"* is realised as odd half `(L>>1) & $55555555` and even half `L & $55555555` (WinUAE, evidence `:42-44`). The literal wording matches no bit numbering under this reading | `rkrm_…txt:135-140`, read with the emulators | D7.2 only; hardware trigger |
| **I-DM4** | INDEX pulses only with the motor on **and** a medium present (the index needs the disk), although node01AA reads *"once for each revolution of its motor"* | `ahrm_disk_nodes.txt:537-539` | software timing INDEX with no disk; hardware evidence |

## Decisions

### D1 — The medium: caller-owned storage, attached by pointer *(Francesco's: core architecture, §6.3)*

1. **The type.** `include/aminds/am_disk_medium.h` defines
   `am_disk_medium_t`:
   - `uint8_t bytes[901120]`: 80 × 2 × 11 × 512 (RKRM node00DF,
     `rkrm_…txt:304-307`; the desk check, `adf_bootblock_desk_check.txt:9`);
   - `uint32_t generation`, advanced only when a decoded write changes
     bytes (D5.3).
2. **Ownership.** The caller owns it, in static storage. R0463 loads into
   `bytes` and writes back from it (ADR-0059 D9, `0059:550`).
3. **The pointer.** The machine holds a non-const pointer on **`am_bus_t`**,
   beside the display and audio sink pointers (`include/aminds/am_bus.h:543`,
   `:570`). NULL means no diskette. Non-const because the decoder writes.
4. **Why a pointer, against ADR-0016 B1.** ADR-0016 rejected *"Pointers to
   external buffers … breaks byte-wise snapshot determinism"*
   (`0016:55-56`) for the machine's **own** memory. A diskette differs on
   three grounds:
   - it is not the machine's memory;
   - it survives every reset;
   - it is swapped while the machine runs.

   Determinism is kept by construction: the machine never reads host time,
   and the medium's bytes change only through the decoder (D5) and R0463's
   load, which happens between steps. What changes is **snapshot scope**
   (§15.5): a snapshot is **machine + medium**, compared as two objects
   (D7.1(e)).
5. **Why not inside `am_machine_t`.**
   - 880 KiB against a struct asserted at 1,320,176 bytes
     (`src/hal/rpi4/main.c:150`, `mmu.h:22`).
   - A host stack margin already *"~2.6×"* (`0016:67-68`).
   - Every equality helper would carry 880 KiB: 18 test files hold one.
6. **The pointer's lifetime.**
   - `am_bus_init` zeroes it with the whole struct (`am_bus.c:355`).
   - `am_bus_reset` keeps it: wiring is identity, not state (ADR-0015 D8;
     `am_bus.c:362-402`, the `timing`/`chipset` precedent).
   - A medium is therefore inserted **after** `am_machine_init`, and it
     survives `am_machine_reset` and the RESET instruction.
   - ADR-0059 D3's insert in `ks_on_start` comes after both.

### D2 — Track synthesis

1. **One track buffer, in `am_drive_t` (D3.1),** sized for NTSC's 6,392
   words.
   - **Its identity:** `trk_cyl` and `trk_side` (C-4) record which track the
     buffer holds. Encoding and decoding use them, never the head's
     current position.
   - **On PAL**, the words from 6,334 to 6,391 are zero and are never
     delivered, so the buffer's content is deterministic (C-2).
2. **When synthesis happens** (C-9):
   - at insert;
   - when a word boundary finds `trk_cyl`/`trk_side` different from the
     head's cylinder and side, **with DF0 selected, the motor on and a
     medium present**.

   A deselected drive's side changes (SIDEB\* reaches every drive) never
   synthesise. Synthesis runs at the word boundary, not at the pin edge. A
   dirty buffer is decoded first (D5.2).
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

1. **Where the state lives: `am_drive_t`, a member of `am_bus_t`.** It is
   not in `am_chipset_t`.
   - **Why not the chipset (B-3).** `am_chipset_reset` resets every
     chipset field (`am_chipset.c:396-406`), and it runs on the RESET
     instruction because *"external reset resets the WHOLE chipset"*
     (ADR-0023 D6; `am_machine.c:421-422`, `:462-463`). A drive's change
     latch and head do **not** reset on DRESB (D3.2). Keeping them in the
     chipset would amend ADR-0023 D6 with an exemption.
   - **The bus has the precedent.** `external_ipl` is *"not the chipset's"*.
     The RESET instruction leaves it, and a machine reset clears it
     (`am_bus.c:362-402`).
   - **The sense lines can reach it.** `am_memory.c` holds the bus
     (`include/aminds/am_memory.h:218`), and the sense-line refresh is
     called from there (`am_memory.c:591`).
   - **The fields:**

     | field | meaning |
     |---|---|
     | `cyl` | head cylinder |
     | `side` | selected side |
     | `motor` | the motor latch |
     | `chng` | the change latch; set means CHNG\* low |
     | `prev_pins` | PB0–PB3 and PB7 at the last sample |
     | `rot_cck` | position within the current word |
     | `word` | current word position on the track |
     | `trk[]`, `trk_cyl`, `trk_side`, `trk_valid`, `trk_dirty` | the track buffer and its identity |
     | `wspan_first`, `wspan_len` | the written span |
     | `last_write_cck` | the last write, in colour clocks |
     | `bad_sectors` | the C-DM8 count |

2. **Reset mapping (B-3).** Each entry does something different.

   | entry | what it is | what the drive does |
   |---|---|---|
   | `am_machine_init` | power-up | `am_bus_init` zeroes the struct; then `chng` = set, since the latch is on *"powered on, or whenever there is no diskette"* (`ahrm_disk_nodes.txt:561-562`); motor off; `cyl` = 0 (C-DM6); track invalid |
   | `am_machine_reset` | **power-up posture** (`am_bus.c`: *"am_machine_reset returns the model to POWER-ON POSTURE"*) | first decode a dirty track into the medium (D5.2); then as power-up |
   | the RESET instruction | **DRESB**: *"System CPU executes a RESET instruction"* (`ahrm_disk_nodes.txt:584-585`) | **motor latch off only**: *"External disk drives should respond to DRESB- by shutting off their motor flip-flops and write protecting themselves"* (`:588-589`; *"All drive motors turn off after system reset"*, `:321-322`). `chng`, `cyl` and the track stay. The controller's reset aborts any write (ADR-0023 D6 and ADR-0031's ratified reset lines; ADR-0031 A1 clears the FIFO with them), so a dirty track is decoded (D5.2) |
   | keyboard hard reset | DRESB, per `:586-587` | **not modelled**: the keyboard model excludes the A500 from Hard Reset (`am_kbd_model.c:421`). A Register row |

3. **Pins.**
   - **How they are read.** Through `am_cia_port_b_pin` (ADR-0055 D3),
     sampled once per colour clock in the drive tick (D4.1).
   - **ADR-0055's options, disposed of** (C-8). E2 rejected per-CCK
     *derivation* of the sense lines on cost (`0055:347-348`). The drive
     needs a per-CCK tick for rotation anyway (G2b), and the sense lines
     stay derived at the PRA read (E5). E3, a CIA input-provider callback,
     is not taken: it would move board wiring into the chip's interface.
   - **No step pulse is missed.** A CIA write is an ESYNC cycle of at least
     5 CCK (ADR-0024 D2, `0024:86-92`). A pulse is two such writes, so its
     edges are at least 5 CCK apart.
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
   - **Side** = 1 − PB2's pin (`:541-542`, `:330-331`). This assumes PB2
     drives SIDEB\* without inversion (a Register row).
5. **Sense lines** (these replace ADR-0055 D2's DF0 row; with SEL0\* high,
   the row is unchanged):
   - **CHNG\* = `chng`.** Set at power-up and on eject (*"goes low whenever
     a disk is removed"*, `:308-309`). Reset by a step with a medium present
     (*"until a disk is inserted AND a step pulse is received"*,
     `:309-310`; I-DM1).
   - **TK0\*** is low exactly when `cyl` = 0 (`:300-301`). **C-DK1 is
     retired.**
   - **RDY\*** is low when the motor is on and a medium is present (node0110
     pin 1, `:472-474`). Spin-up takes no time (C-DM5).
     - **C-DK2, narrowed.** With the motor off, *with or without* a medium,
       the internal drive's identification answer is still not in the
       corpus. The narrowed row covers both. This departs from ADR-0055
       D4's "retires C-DK2" and is Francesco's.
   - **WPRO\*** stays 1 (ADR-0055 D2; ADR-0059 D5); see I-DM2.
6. **`am_chipset_disk_sense`** reads `am_drive_t`, passed from its one call
   site (`am_memory.c:591`) as `&memory->bus->drive`, instead of its
   constants (`am_chipset.c:3272-3273`).

### D4 — The drive tick, the word boundary and the index

1. **The drive tick.**
   - **Call site.** `enter_one_cck` calls `am_drive_tick(&bus->drive,
     bus->chipset, bus->timing, bus->medium)` right after `am_chipset_tick`
     (`am_bus.c:96-98`), inside the same `CHIP` profiler bucket. Gate 4
     attributes the drive's share by a separate measurement (m-8).
     `am_chipset_tick`'s signature and its 14 test call sites in 6 files
     are untouched.
   - **Every CCK:** sample the pins (D3.3). With the motor on, advance
     `rot_cck`; every 112 CCK, advance `word` (G2b).
   - **At a word boundary, with SEL0\* low and a medium present:**
     - synthesise if the track identity differs (D2.2);
     - **read:** call `am_chipset_disk_input` with the word under the head
       (node01AA, `:550-551`);
     - **write:** call `am_chipset_disk_output`. If it returns a word, store
       it at `word`, set `trk_dirty`, extend the written span and stamp
       `last_write_cck`. If it returns none (before the serializer starts,
       or C-F2), record nothing (ADR-0031 A1);
     - **index:** at `word` = 0 with the motor on and a medium present
       (I-DM4), call `am_cia_flag_input(&chipset->cia_b)`.
   - **Determinism (§4.4).** Integer arithmetic on the master clock only.
     Insert and eject are input events, recorded by colour clock.
2. **FLAG.**
   - `am_cia_flag_input` raises ICR bit 4 (`AM_CIA_ICR_FLAG`,
     `include/aminds/am_cia.h:64`) through `icr_raise`
     (`src/machine/am_cia.c:77-83`).
   - node0132: *"FLAG is a negative edge-sensitive input … Any negative
     transition on FLAG will set the FLAG interrupt bit."* (hash `a4f2c176…`,
     pinned in `docs/sources/ahrm_node0132.txt`, C-10).
   - The chipset's CIA-B edge block (`am_chipset.c:9565-9569`) has already
     run, so EXTER is seen **one CCK later**. That delay is disclosed.
3. **Cost (C-9).** The motor-off path is a pin sample. Synthesis and decode
   (about 6,334 words) run only at a word boundary with the drive selected,
   motor on and a medium present. Gate 4 measures the **per-step worst
   case**, not only the mean.

### D5 — The write path, the decoder, and writes-quiet

1. **Recording** is D4.1's write branch. The written span is the run of
   contiguous boundaries at which a word was recorded.
2. **Decoding into the medium** happens at **every end of a write**:
   - `dsk_active` falling in write direction (DSKBLK, or a bit-15-clear
     DSKLEN write);
   - the RESET instruction and `am_machine_reset`;
   - SEL0\* going high;
   - the motor latch going off;
   - eject;
   - before any re-synthesis.

   This covers aborts, so writes-quiet cannot stay false with nothing armed
   (C-3, alternative E).
3. **The decoder** is the inverse of D2. It runs on `trk_cyl`/`trk_side`,
   never the head's current position.
   - **Scan.** It finds `$4489 $4489`. It decodes the info longword and
     requires `$FF`, track = `2·trk_cyl + trk_side` and sector < 11. It then
     checks both G1 checksums.
   - **Scope.** It applies **only sectors lying wholly inside the written
     span**. Sectors outside it are still the medium's own bytes and are
     not re-applied. A sector straddling the span's edge (the remnant of a
     write shorter than a revolution) is neither applied nor counted
     (C-4).
   - **Applying.** A valid sector's 512 bytes go to the G4 offset.
     `generation` advances only if the bytes change.
   - **Not persisted:** labels and the sectors-until-end byte (**C-DM7**;
     RKRM node00DE: *"does not interpret this data"*, `rkrm_…txt:193-195`).
   - **An invalid sector wholly inside the span** leaves the bytes unchanged
     and increments `bad_sectors` (**C-DM8**).
   - Then `trk_dirty` and the span are cleared.
4. **Writes-quiet:** `am_status_t am_machine_disk_writes_quiet(const
   am_machine_t *, int *quiet, uint64_t *last_write_cck, uint32_t
   *generation)` (m-6).
   - `quiet` = 1 when no write is armed on DF0, the controller FIFO is empty
     and the track buffer is not dirty, or when there is no medium.
   - quiet = 1 therefore means every decodable guest write is in `bytes`.

### D6 — Eject and insert

- **The calls:** `am_status_t am_machine_disk_insert(am_machine_t *,
  am_disk_medium_t *)` and `am_status_t am_machine_disk_eject(am_machine_t
  *)`.
- **When they are legal:** only between machine steps, **including before
  the first step** (ADR-0059 D3). NULL gives `AM_ERROR_INVALID_ARGUMENT`.
- **Eject:** decodes a dirty track, sets the pointer to NULL, sets `chng`,
  and invalidates the track.
- **Insert:** sets the pointer and invalidates the track. `chng` stays set
  until a step (D3.5).
- **The medium's exclusive-writer rule** (C-10). Between insert and eject
  only the decoder writes `bytes`. R0463 loads before insert and writes back
  only while quiet, reading `bytes` (ADR-0059 D5). A swap is always
  eject → load → insert.

### D7 — Acceptance

1. **Host tests** in `tests/machine/test_disk_drive.c`, registered in
   `verify`, using harness-supplied synthetic media:
   - **(a) Vectors:** one sector's MFM words (G1, G3, I-DM3); round-trips
     over all 1,760 sectors; the wrap clock bit (C-DM12).
   - **(b) Mechanism:**
     - step and CHNG\* with and without a medium;
     - **a swap test** (eject, insert, step) for I-DM1 (m-7);
     - the latch across the RESET instruction (**kept**) and across
       `am_machine_reset` (**reset to power-up**), per D3.2;
     - TK0\*, the outward refusal, motor latching (including C-DM11),
       RDY\*, side polarity, and ADR-0055 D5's eleven cases.
   - **(c) Timing:** one index per 6,334/6,392 words; an index only when
     selected with the motor on and a medium present (I-DM4); FLAG → EXTER.
   - **(d) Through the controller** (after R0464): a full track read with
     no lost word; a write taken contiguously and decoded at DSKBLK and at
     each abort in D5.2; `generation` moving only on change; writes-quiet
     transitions; eject on a dirty track losing nothing.
   - **(e) Determinism:** two machines compared with the existing state
     helpers, which exclude wiring pointers (ADR-0015 D8;
     `test_agnus_skeleton.c:342`), extended to `am_drive_t`'s non-pointer
     fields; plus a separate comparison of the two media's `bytes` and
     `generation` (C-2).
   - **(f) Structure:** `sizeof` asserted at both sites; a check that
     `am_disk_medium_t` appears in `src/machine/` only through the bus
     pointer.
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
   - **A GO does not discharge G1–G4, I-DM3 or I-DM4** (C-5). They stay
     hypotheses under Platform Input with hardware triggers.
3. **The write test (host).**
   - A scratch copy of the image, whose `s/startup-sequence` has been edited
     on the host (the method of ADR-0059 D8, C-6), writes a file at boot.
   - A re-synthesis and reboot then read it back.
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
| a change indicator since a given mark | `generation` (D1.1), returned by the same query |
| an eject/insert interface | `am_machine_disk_insert` / `_eject` (D6) |
| the decoder of written MFM | internal (D5.3). R0463 never calls it, and sees decoded bytes whenever quiet = 1 |

## Alternatives rejected

- **(A) The medium inside `am_machine_t`.** Size, stack margin, equality cost
  (D1.5).
- **(B) The drive's state inside `am_chipset_t`** (revision 2). The
  chipset's whole-reset rule (ADR-0023 D6) would reset the change latch and
  head on DRESB, or need an exemption amending it (D3.1). Revision 2's
  reason for rejecting a separate drive object, that memory cannot reach
  it, was false: `am_memory.c` holds the bus (`am_memory.h:218`).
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
- **(H) Amending the controller here.** Moved to R0464 under §28.3 (Gate 2
  attempt 1, B-4).

## Consequences

- **Blast radius:**
  - `am_bus_t` gains `am_drive_t` (including the 12,784-byte track buffer)
    and the medium pointer;
  - a new translation unit, `src/machine/am_drive.c`, and a public header,
    `include/aminds/am_drive.h`;
  - `enter_one_cck` gains one call;
  - `am_chipset_disk_sense` gains a parameter, at its one call site;
  - one new CIA entry, `am_cia_flag_input`;
  - three machine entries and `am_disk_medium.h`;
  - `sizeof(am_machine_t)` changes at both sites;
  - ADR-0055, ADR-0031 decision 9 and ADR-0022 D5 are annotated in place.
- **With no medium, behaviour is unchanged by construction**: no words, no
  RDY\*, no index. ADR-0055 D6's GO re-run measures this.
- **Integration order:** R0464, then R0462.

## Register

| item | class | owner | trigger |
|---|---|---|---|
| G1, G2a, G2b, G3, G4 | hypotheses | Platform Input | a D7.2/D7.3 failure traced to one of them; hardware evidence (a GO does not discharge them) |
| H-DM1 | hypothesis | R0462 | D7.3 applying fewer than 11 sectors per write |
| I-DM1: a refused step resets CHNG\* | interpretation | Platform Input | the D7.1(b) swap test failing on hardware; hardware evidence |
| I-DM2: reset write-protect flip-flops are not WPRO\* | interpretation | Platform Input | evidence of WPRO\* after reset |
| I-DM3: node015C's shift wording | interpretation | Platform Input | hardware evidence; a D7.2 checksum failure |
| I-DM4: no index without a medium | interpretation | Platform Input | software timing INDEX with no disk; hardware evidence |
| C-DK1 | retired | — | — |
| C-DK2, narrowed to motor-off RDY\* with or without a medium | convention | Platform Input | a program running identification on SEL0\*; evidence of an internal drive's ID answer |
| C-DM2: clamp at cylinder 79 | convention | Platform Input | a program stepping past 79; hardware evidence |
| C-DM3: step on the falling edge | convention | Platform Input | hardware evidence |
| C-DM4: step, reversal and settle timing not enforced | convention | Platform Input | software relying on a too-fast step failing |
| C-DM5: zero spin-up | convention | Platform Input | software timing RDY\* after motor-on |
| C-DM6: cylinder 0 at power-up | convention | Platform Input | software reading TK0\* before any step |
| C-DM7: labels not persisted | convention (ADF limit) | Platform Input | a program using `iotd_SecLabel` |
| C-DM8: invalid sectors wholly inside a written span, counted | convention | Platform Input | `bad_sectors` > 0 on any run |
| C-DM11: SEL0\* and PB7 in one write, latch takes the new PB7 | convention | Platform Input | hardware evidence |
| C-DM12: the clock bit at the track wrap follows G3 across the wrap | convention | Platform Input | a D7.2 read error at sector 10 → 0 |
| PB2 → SIDEB\* without inversion | assumption | Platform Input | a side read as the wrong head in D7.2; hardware evidence |
| node0110's DIRB wording vs node01AA's | recorded source difference | Platform Input | a direction failure in D7.2 |
| Keyboard hard reset not modelled (A500 excluded, `am_kbd_model.c:421`) | residual | Platform Input | a model of a keyboard-initiated system reset |
| FLAG seen one CCK after the index | disclosed latency | Platform Input | index-timed software failing |
| Drive tick per-step worst case | measurement | R0462 Gate 4 | Gate 4 |
| Snapshot is machine + medium | consequence | Platform Input | a save-state feature |
| Medium exclusive-writer rule | invariant | R0463 / R0462 | any writer of `bytes` other than the decoder and R0463's pre-insert load |
| AHRM node0132 pinned | evidence | R0462 Gate 3 | Gate 3 |

## Decisions for Francesco

1. **D1: where the medium lives.**
   - **Recommended:** caller-owned `am_disk_medium_t`, with a pointer on
     `am_bus_t`.
   - **Alternatives:** inside `am_machine_t`, rejected on size, stack and
     equality cost.
   - **Cost:** a snapshot is machine + medium, and ADR-0016 B1's rejection
     of external pointers is answered for removable media only.
2. **D3.1–D3.2: the drive's state on the bus, and the reset mapping.**
   - **Recommended:** `am_drive_t` on `am_bus_t`. Power-up and machine reset
     restore the power-up posture; the RESET instruction turns only the
     motor off (the AHRM's DRESB).
   - **Alternative:** in the chipset, with an exemption that amends ADR-0023
     D6.
   - **Cost:** a new component outside the chipset, reached through the bus
     by the sense lines and the tick.
3. **D3.5: C-DK2 is narrowed, not retired.**
   - **Why:** no source gives the internal drive's motor-off answer.
   - **Cost:** it departs from ADR-0055 D4's promise.
4. **New public surfaces** (§6.3, §14.2):
   - `am_disk_medium.h` and `am_drive.h`;
   - `am_machine_disk_insert` / `_eject` / `_writes_quiet`;
   - `am_cia_flag_input`.

   They are the machine side of ADR-0059's storage path. No HAL header
   changes.
