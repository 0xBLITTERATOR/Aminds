# R0462 — Specification: the drive and the medium, DF0 with a diskette (Gate 1)

**Gate 1 (Manifest §31.3): specifications exist, requirements are clear,
validation criteria are defined.**

- **Design source.** **ADR-0061, revision 8, RATIFIED 2026-09-16**
  (`docs/adr/0061-drive-and-medium.md`). This file specifies what that ADR
  decides and settles what it assigns to Gate 1.
- **Authority.** Where this file and ADR-0061 disagree, the ADR wins
  (§11.1), and the disagreement is a defect here.
- **Depends on** ADR-0031 **Amendment A1, revision 6, RATIFIED 2026-09-16**
  (the controller FIFO, the write serializer clock and the three boundary
  entries) and its release **R0464, integrated first**.
- **Line anchors** in this file are at commit `a2b0d6a1`.

---

## 1. Units and interfaces

### 1.1 New files

| file | contents |
|---|---|
| `include/aminds/am_disk_medium.h` | `am_disk_medium_t` |
| `include/aminds/am_drive.h` | `am_drive_t`, the drive's entries |
| `src/machine/am_drive.c` | the drive, the MFM encoder and the decoder |

`src/machine/am_drive.c` is added to `tests/check_bus_discipline.sh`'s
participant lists, checks (2) and (3) (`:92`, `:131`), because the drive
becomes a per-CCK participant in the bus's terminating chain.

### 1.2 `am_disk_medium_t` (ADR-0061 D1)

```c
typedef struct am_disk_medium {
    uint8_t  bytes[901120];   /* 80 x 2 x 11 x 512, ADF order (G4) */
    uint32_t generation;      /* advanced only when a decoded write changes bytes */
} am_disk_medium_t;
```

- **The caller owns it**, in static storage. The machine never allocates it
  and never resets `generation`.
- R0463 loads into `bytes` before insert and writes back from it while quiet.

### 1.3 `am_drive_t` (D3.1)

Fields, in this order: `medium` (pointer, NULL = no diskette), `cyl`,
`side`, `motor`, `chng`, `prev_pins`, `rot_cck`, `word`, `trk[6392]`,
`trk_cyl`, `trk_side`, `trk_valid`, `trk_dirty`, `wspan_first`, `wspan_len`,
`wspan_last`, `recording`, `last_write_cck`, `bad_sectors`, **`trk_len`**,
**`cck`**.

- `trk[]` is `uint16_t`, sized for NTSC (12,784 bytes).
- **No pointer other than `medium`**, which is state, not wiring (D1.6).
- `am_drive_t` is a member of `am_machine_t`; `am_bus_t` holds a wiring
  pointer to it.

> **AMENDED AT GATE 3 (2026-09-16) — the last two fields, and why the
> list was incomplete.** `am_drive_tick(drive, chipset)` hands the drive
> neither the video standard nor the master clock, and no entry ADR-0061
> D4.4 names carries either: `am_chipset_t` stores no standard (it reads
> `timing->standard` from its own tick argument) and no colour-clock
> count. Yet §4 requires a **per-profile track length** (6,334 PAL /
> 6,392 NTSC) at every word boundary, and §6.4 requires
> `last_write_cck` **in colour clocks**. The two fields close exactly
> that gap and add nothing else:
>
> - **`trk_len`** (`uint16_t`) — the profile's track length. It is
>   **identity, not state** (ADR-0015 D8's category): written once by
>   `am_bus_drive_attach`, through the drive's own entry (§1.4), and
>   never again — not by `am_drive_reset`, which would otherwise make a
>   reset NTSC machine a PAL one. `am_drive_init` leaves the PAL figure,
>   the reference machine's (`am_machine_init`), so a bench drive ticked
>   without an attach is still deterministic.
> - **`cck`** (`uint64_t`) — the drive's own count of colour clocks. The
>   drive is ticked exactly once per colour clock from `enter_one_cck`,
>   so this equals the master clock: both start at 0 and both are
>   rewound by `am_machine_reset` (D3.2's own reason for zeroing
>   `last_write_cck` there), and neither is rewound by the RESET
>   instruction, which is why D3.2 keeps the stamp.
>
> This amends this file only. ADR-0061 D3.1's field table states each
> field's *meaning* and is not contradicted; **`am_drive_set_video_standard`
> is a public surface beyond D-for-Francesco item 7's enumeration and is
> reported as such** (Gate 3 report), not decided here.
>
> **The same amendment records three more drive-side entries** —
> `am_drive_insert`, `am_drive_eject`, `am_drive_writes_quiet` — which
> the three machine entries D6 and D5.4 name **forward to**, in the
> shape `am_machine_attach_display_sink` → `am_bus_display_attach`
> already established. The alternative was `am_machine.c` writing
> `am_drive_t` fields directly, which breaks §15.6's one-owner rule for
> a saving of three declarations. Same disposition: recorded here,
> reported at Gate 3, decided by Francesco.

### 1.4 Entries

```c
/* the drive */
am_status_t am_drive_init(am_drive_t *drive);                 /* power-up */
am_status_t am_drive_reset(am_drive_t *drive);                /* machine reset */
am_status_t am_drive_dresb(am_drive_t *drive);                /* RESET instruction */
am_status_t am_drive_flush(am_drive_t *drive);                /* shutdown */
am_status_t am_drive_tick(am_drive_t *drive, am_chipset_t *chipset);
uint8_t     am_drive_sense_bits(const am_drive_t *drive);
/* Gate 3 addition, §1.3's amendment: the profile's track length, set
 * once by am_bus_drive_attach and never again. */
am_status_t am_drive_set_video_standard(am_drive_t *drive,
                                        am_timing_standard_t standard);

/* the bus */
am_status_t am_bus_drive_attach(am_bus_t *bus, am_drive_t *drive);
uint8_t     am_bus_drive_sense_bits(const am_bus_t *bus);

/* the machine */
am_status_t am_machine_disk_insert(am_machine_t *machine,
                                   am_disk_medium_t *medium);
am_status_t am_machine_disk_eject(am_machine_t *machine);
am_status_t am_machine_disk_writes_quiet(const am_machine_t *machine,
                                         int *out_quiet,
                                         uint64_t *out_last_write_cck,
                                         uint32_t *out_generation);

/* the chipset's side (this release adds the first two) */
uint8_t     am_chipset_disk_drive_pins(const am_chipset_t *chipset);
am_status_t am_chipset_disk_index(am_chipset_t *chipset);
am_status_t am_chipset_disk_sense(am_chipset_t *chipset, uint8_t sense_bits);
am_status_t am_cia_flag_input(am_cia_t *cia);
```

- `am_bus_drive_attach` follows `am_bus_display_attach`
  (`include/aminds/am_bus.h:770`), and `am_machine_init` calls it after
  `am_bus_init`, as `am_machine_attach_display_sink` wires the sink
  (`am_machine.c:524-540`).
- `am_chipset_disk_sense` gains the sense value as a parameter; its one call
  site (`am_memory.c:591`) passes `am_bus_drive_sense_bits(memory->bus)`.
  With no drive attached that returns **`$38`**, the value the ratified code
  passes today (`am_chipset.c:3273`), so a bus without a drive behaves
  exactly as before.
- `am_cia_flag_input` raises ICR bit 4 (`AM_CIA_ICR_FLAG`, `am_cia.h:64`)
  through `icr_raise` (`am_cia.c:77-83`); `am_chipset_disk_index` is the
  chipset's wrapper, so the drive never touches a CIA.
- `am_drive_tick` reads the pins only through
  `am_chipset_disk_drive_pins`, which returns CIA-B PB0–PB3 and PB7 pin
  levels (`am_cia_port_b_pin`, `am_cia.h:252`).

---

## 2. Constraints

1. **Determinism (§4.4).** Integer arithmetic on the master clock only.
2. **No two-way coupling.** `am_drive.c` calls no `am_cia_*` function and
   reads no `am_chipset_t` field; no chipset or memory translation unit
   reads an `am_drive_t` field. Both directions are checked (§7.1(f)).
3. **Call site.** `enter_one_cck` calls `am_drive_tick(bus->drive,
   bus->chipset)` right after `am_chipset_tick`, only when `bus->drive` is
   not NULL **and** the chipset tick returned `AM_OK` (the `CHIP` bucket
   ends at `am_bus.c:98`).
4. **`am_chipset_tick`'s signature is untouched**, and so are its 14 test
   call sites in 6 files.
5. **Legality.** Insert and eject are legal only between machine steps,
   including before the first.

---

## 3. The drive mechanism (AHRM only)

### 3.1 Pins, sampled once per colour clock

- **Motor:** the latch takes PB7 at SEL0\*'s falling edge. When SEL0\* and
  PB7 change in one PRB write, the latch takes the value after the write
  (**C-DM11**).
- **Step:** on PB0's falling edge while SEL0\* is low (**C-DM3**). PB1 = 0
  steps inward; refused outward at cylinder 0; clamped at 79 (**C-DM2**);
  no timing bounds (**C-DM4**). SEL0\* and PB0 falling in one write step the
  drive (**C-DM13**).
- **Side** = 1 − PB2's pin.
- No pulse is missed: a CIA write is an ESYNC cycle of at least 5 CCK
  (`0024:86-92`), and the other PB paths (DDRB writes, CIA reset) are at
  least as far apart.

### 3.2 Sense lines (`am_drive_sense_bits`, bits as ADR-0055 D2 orders them)

- **CHNG\*** = `chng`: set at power-up and on eject, reset by a step with a
  medium present (**I-DM1**, Table 8-5's reading).
- **TK0\*** low exactly when `cyl` = 0. **C-DK1 retired.**
- **RDY\*** low when the motor is on and a medium is present; spin-up takes
  no time (**C-DM5**). Motor-off identification stays **C-DK2**, extended.
- **WPRO\*** stays 1 (**I-DM2**); no internal write inhibit after DRESB
  (**C-DM14**).

### 3.3 Reset mapping (D3.2), field by field

| field | `am_drive_init` | `am_drive_reset` | `am_drive_dresb` |
|---|---|---|---|
| dirty track | — | decoded first | decoded first |
| `medium` | NULL | kept | kept |
| `chng` | set | set | kept |
| `motor` | off | off | **off** |
| `cyl`, `side` | 0, 0 | 0, 0 | kept |
| `prev_pins` | the reset pin level (DDRB = 0, so PB0–PB3 and PB7 read 1) | the same | kept |
| `rot_cck`, `word` | 0 | 0 | kept |
| `trk_valid`, `trk_dirty` | 0, 0 | 0, 0 | kept, 0 after the decode |
| written run | empty | empty | empty after the decode |
| `last_write_cck` | 0 | 0 | kept |
| `bad_sectors` | 0 | 0 | kept |

Call sites: `am_machine_init` → `am_drive_init`; `am_machine_reset` →
`am_drive_reset`; the RESET clause (`am_machine.c:462`) → `am_drive_dresb`
after `am_chipset_reset`; `am_machine_shutdown` → `am_drive_flush`.

---

## 4. Rotation, the word boundary and the index (D4)

- **Every CCK:** sample the pins. With the motor on, advance `rot_cck`;
  every **112 CCK** advance `word`, modulo the track length (6,334 PAL,
  6,392 NTSC).
- **At a word boundary with SEL0\* low, the motor on and a medium present:**
  1. synthesise if the track is invalid or its identity differs (§5);
  2. ask `am_chipset_disk_write_state`;
  3. **writing:** call `am_chipset_disk_output`. A word: store it at `word`,
     set `trk_dirty`, extend the run, set `wspan_last`, stamp
     `last_write_cck`. No word, with a run open: **the run ends** (§6.2);
  4. **not writing:** call `am_chipset_disk_input` with the word under the
     head. **No read call is ever made while the controller writes**;
  5. **index:** at `word` = 0 call `am_chipset_disk_index` (**I-DM4**: only
     selected, motor on, medium present). EXTER is seen one CCK later, as
     disclosed.
- **A write completes whatever the drive does**: the controller owns the
  clock and DSKBLK (A1). The drive only stores.
- **A deselected, stopped or empty drive delivers no words** (**I-DM5**),
  so a read armed on it waits.
- **The drive's word period must equal the controller's serializer period**
  (both 112 CCK).

---

## 5. Track synthesis (D2)

- **Layout (G2a):** a gap of 350 words of `$AAAA` on PAL, 408 on NTSC, then
  sectors 0–10 of 544 words, no inter-sector gaps; track length 6,334 or
  6,392 words.
- **Each sector:** `$AAAA $AAAA`, `$4489 $4489`, the info longword (G4:
  `$FF`, track = `2·cyl + side`, sector, `11 − sector`), a zero label, the
  two checksums (G1), then 512 data bytes.
- **Encoding:** odd halves then even halves (**I-DM3**); clock bits follow
  G3 **including across the track wrap** (**C-DM12**).

> **GATE 3 NOTE (2026-09-16) — G3 at the sync mark, where the two
> emulators differ and the hypothesis decides.** G3 is stated as *"a
> clock bit is 1 only between two 0 data bits, across the whole
> stream"*, and that literal reading is what both the encoder and the
> §7.1(a) generator implement: the two `$4489` words keep their exact
> value (they are the mark, *"MFM encoded A1 without a clock pulse"*),
> and **their own bits still decide the clock bit of the word that
> follows them**. vAmiga does the same; **WinUAE restarts its clock-bit
> pass at each sector's info field with a zero previous word**, so its
> top clock bit of the word after the sync pair differs. No source
> decides it, the decoded **data** is identical either way (a decoder
> masks clock bits off), and the difference is recorded here rather than
> silently resolved. It rides on G3's existing Register row.
- **When:** only at a word boundary that finds the track invalid or of a
  different identity, with DF0 selected, the motor on and a medium present.
  Insert and eject only invalidate.
- **The index is at word 0**, the start of the gap.

---

## 6. The write path and the decoder (D5)

1. **A run** is the contiguous sequence of boundaries at which a word was
   stored, taken **modulo the track length**. `wspan_len` saturates at one
   track; the **seam** of a saturated run is the edge after `wspan_last`.
2. **A run ends** at: a boundary that presents nothing while the controller
   still reports writing (a C-F2 gap, a shut DMACON gate, or the boundaries
   after a re-arm before its new start — usual, not rare); "not writing" at
   a boundary (completion, a disarm, a write re-armed as a read); the RESET
   instruction, `am_machine_reset`, `am_machine_shutdown`; SEL0\* going
   high; the motor going off; eject; before any re-synthesis.
3. **The decoder** runs on `trk_cyl`/`trk_side`, never the head's position:
   - scan **cyclically** for `$4489 $4489`; decode the info longword and
     require `$FF`, the matching track and sector < 11; check both G1
     checksums;
   - apply **only sectors wholly inside the closed run**, the inside test
     also cyclic; a sector straddling the run's edge or a saturated run's
     seam is neither applied nor counted;
     > **GATE 3 NOTE — what "the sector" spans for that test.** The
     > extent tested is the **542 words the decode actually reads**: the
     > two `$4489` words through the last data word. The sector's two
     > leading `$AAAA` preamble words carry no decoded bit and are
     > deliberately outside the test, so a run that begins exactly at a
     > sector's sync still applies that sector. Stated because D5.3 says
     > "sector" without fixing its edges.
   - a valid sector's 512 bytes go to the G4 offset; `generation` advances
     only if the bytes change;
   - labels and the sectors-until-end byte are not persisted (**C-DM7**);
   - an invalid sector wholly inside the run increments `bad_sectors`
     (**C-DM8**).
4. **Writes-quiet** returns `quiet` = 1 when
   `am_chipset_disk_write_state` reports nothing pending **and**
   `trk_dirty` = 0, or when there is no medium; with no medium
   `*out_generation` = 0 and `*out_last_write_cck` is the drive's kept
   field.

---

## 7. Validation

### 7.1 Host tests, `tests/machine/test_disk_drive.c`, registered in `verify`

Declared as the other machine suites are (`add_executable`,
`target_link_libraries … aminds_machine`, `add_test`, and a `verify`
COMMAND line; `CMakeLists.txt:1888-1890`, `:2872`, `:3201`).

- **(a) Vectors from an independent generator.** Expected MFM words for one
  sector come from a Python generator written from the RKRM text and G1/G3/G4
  alone, committed with its output and hashes under `docs/analysis/`. It
  shares no code with `am_drive.c`. Then: round-trips over all 1,760
  sectors; the wrap clock bit (C-DM12).
- **(b) Mechanism:** step and CHNG\* with and without a medium; a swap test
  (eject, insert, step) at cylinder 0 and above; every D3.3 field across the
  three reset entries; TK0\*, the outward refusal, motor latching (C-DM11),
  SEL0\* and PB0 in one write (C-DM13), RDY\*, side polarity; **ADR-0055
  D5's eleven cases re-derived** — `compose()` gives a drive at cylinder 0,
  so `SENSE_DF0` becomes `0x0A` (`tests/machine/test_disk_sense.c:74`, whose
  comment is corrected) and `:420`'s cache assertion changes, each listed
  with its reason.
- **(c) Timing:** one index per 6,334/6,392 words; an index only when
  selected, motor on, medium present; FLAG → EXTER one CCK later.
- **(d) Through the controller (after R0464):** a full track read with no
  lost word; a write decoded at DSKBLK; a write completing with DF0
  deselected, motor off, no medium, and with an eject mid-write; a read
  armed on a deselected, stopped or empty drive receiving no word; no read
  call while writing; a write re-armed as a write (its pre-start gap ending
  the run, and the no-gap phases continuing it); a write re-armed as a read,
  a disarm, and a disarm followed by a write armed ≤ 112 CCK later whose run
  continues; a RESET instruction, `am_machine_reset` and
  `am_machine_shutdown` mid-write; a C-F2 gap; a run crossing word 0; a run
  longer than one revolution whose seam falls inside a sector; `generation`
  moving only on change; writes-quiet's three outputs after an eject; insert
  over a present medium refused.
- **(e) Determinism:** two machines compared with the existing helpers
  extended to `am_drive_t`'s non-pointer fields, `medium != NULL` compared
  explicitly, plus a comparison of the two media's `bytes` and `generation`.
- **(f) Structure:** `sizeof` asserted at both sites; `am_disk_medium_t`
  reachable in `src/machine/` only through `am_drive_t.medium`;
  `am_drive.c` calling no `am_cia_*` and reading no chipset field; no
  chipset or memory TU reading an `am_drive_t` field.

### 7.2 Kickstart 1.3 on the host (outside `verify`)

With the readiness instrument, a medium in caller storage. Output: DSKBLK,
DSKSYN and INDEX counts, head cylinder and side, DSKLEN values.
**Pre-declared:** GO = Workbench 1.3's screen drawn from `Wb13_1.adf` within
a frame count this file fixes at Gate 3 once the first run gives a figure;
NO-GO = the hand redrawn, or a stall. A GO does **not** discharge G1–G4,
I-DM3, I-DM4 or I-DM5. ADR-0055 D6's GO is re-run with no medium.

> **FIXED AT GATE 4 (2026-09-16) — the frame count is 6,000 PAL frames**
> (120 s of Amiga time), from the first real runs rather than from an
> estimate (`docs/gate4/kickstart_host_run.md`,
> `docs/gate4/ks_host_medium_9000.log`):
>
> - the boot's **last disk activity falls between frames 3,100 and 3,200**,
>   measured in a 9,000-frame run; the counters at frame 5,000 and frame
>   9,000 are identical, so nothing happens after it;
> - **6,000 is 1.88× that figure** — enough for a slower path (a retry, a
>   re-read, another image) without being so wide that a real stall could
>   hide inside it. Below ~3,500 the budget would fail merely slow runs;
>   above ~9,000 it would stop being a bound.
>
> **The GO itself is NOT discharged, and is a NO-GO as the criterion is
> written.** Inside the budget the machine boots AmigaDOS from the
> diskette — 131 structurally valid track reads, `bad_sectors` 0, the
> medium byte-identical afterwards, DOS running commands off the disk for
> 3,200 frames — but **the guest-drawn screen's raster is sheared** and no
> Workbench screen appears. The ROM's own hand screen renders correctly
> through the same instrument in the same session, so the finding is on
> the display path, not the disk path: it is registered below with owner
> Platform Output, and §7.2 stays owed until it is resolved and the run
> repeated. **The tool is `tests/host/ks_disk_run.c`**, the readiness
> instrument plus the medium and these five figures; the control is
> `ks_dryrun.c` unmodified, as ADR-0055 D6 requires, and its GO holds
> (`docs/gate4/ks_host_nomedium_500.log`).

### 7.3 The write test (host)

A scratch copy whose `s/startup-sequence` was edited on the host writes a
file at boot; the medium's `bytes` are saved and checked by an **independent
pinned ADF tool**. **Gate 1's choice: Debian's `unadf`, version
`0.7.11a-7+b2`** (trixie/main, arm64), **installed by Francesco 2026-09-16**
and pinned: `/usr/bin/unadf`, sha256
`e5e67cc984bad42c806d13d8b87336624850fb47bbdd4d149aa0f5c641b3ff5d`. Gate 3
re-reads that hash before the check runs and refuses a mismatch. It reads the
Amiga filesystem from the saved image and extracts files, which is what this
check needs: `unadf -l` lists the root directory, `-r` lists the tree, and an
extraction into a scratch directory (`-d`) gives the written file, whose
bytes are compared against what the guest wrote. It shares no code with Aminds and does not use FatFs, and carries its own ADFlib (0.7.11a). *(`amitools`'s `xdftool` was the other candidate; it needs `pip`, which this host does not have.)* **The check is:** the volume lists, the file exists with the expected content, and no listing error is reported. **Its negative case is defined**, checked on this host at Gate 1: on an image that is not a mountable Amiga filesystem — a zero-filled 901,120-byte file — it exits **non-zero** with *"Warning <adfReadRootBlock : id not found>"* and *"Can't mount the dump device"*. So a silent pass cannot be mistaken for a valid filesystem: Gate 3 asserts both the positive and this negative outcome. A
re-synthesis and reboot through the model is the second, non-independent
check.

> **AMENDED AT GATE 4 (2026-09-16) — who edits the scratch copy, since the
> pinned tool cannot.** ADR-0059 D8's method says the working copy's
> `s/startup-sequence` is edited *"with the pinned, independent ADF tool"*.
> Gate 1 pinned `unadf`, and **`unadf` cannot write**: it lists and extracts
> and nothing else (its own usage text; `amitools`'s `xdftool`, the writing
> candidate, needs `pip`, which this host does not have). The edit is
> therefore made by a release-owned script,
> `tests/host/adf_startup_edit.py`, which rewrites the CONTENT of the
> existing file in its existing data blocks — it allocates nothing, frees
> nothing and moves nothing, so the bitmap, the directory hash chains and
> every other block are untouched — and which verifies the layout it depends
> on against the image first: it recomputes the stored checksums and
> compares `byte_size` with the length `unadf` reports, and stops on a
> mismatch.
>
> **The independence the check exists for is unaffected**, which is why this
> is a recorded deviation and not a defect: the edited image reaches the
> model only after **`unadf` has read the edited file back**, and the
> read-back after the guest's write is **`unadf`'s alone**. The script never
> touches the medium the model wrote.
>
> **RESULT (2026-09-16): PASS, both outcomes**
> (`docs/gate4/write_test.md`, `docs/gate4/write_test_3000.log`,
> `docs/gate4/unadf_readback.log`). The guest wrote at boot —
> `generation` **8**, `bad_sectors` **0**, writes-quiet 1, **eight write
> transfers** (`DSKLEN` = `$DA9F`: DMAEN and bit 14 set, length `$1A9F`) —
> and `unadf` mounts the saved medium, lists **two entries that were not on
> the source image** (`amindsdir/` and `aminds.txt`, 27 bytes), and extracts
> `aminds.txt` with exactly the content the guest was told to write,
> `AMINDS-R0462-WRITE-TEST-OK`. The medium of the read-only run is
> byte-identical to the source image.
>
> **The first attempt wrote nothing, and the reason is recorded rather than
> patched over:** its script ended the line with the redirection, and
> AmigaDOS 1.3 takes the redirection immediately after the command name (the
> disk's own script does so twice). The CLI passed `>DF0:aminds.txt` to Echo
> as an argument — found as `Invalid argument to ECHO` in a dump of the
> guest's SLOW RAM, where exec puts DOS on this machine — so no file was
> opened and no write was armed.
>
> **H-DM1 is contradicted in its second clause, by measurement:** the write
> transfer is 6,815 words against a PAL track of 6,334 — **1.076
> revolutions** — so every real write saturates the run and exercises the
> seam (D5.1/D5.3), eight times here with no bad sector. Its first clause (a
> track per transfer) holds.
>
> **The hash was re-read before the check ran**, as this section requires:
> `/usr/bin/unadf` sha256
> `e5e67cc984bad42c806d13d8b87336624850fb47bbdd4d149aa0f5c641b3ff5d`,
> matching the pin (`unadf` 0.7.11a-7+b2, arm64). **The negative case is
> confirmed on this host**: a zero-filled 901,120-byte file gives
> *"Warning <adfReadRootBlock : id not found>"*, *"Can't mount the dump
> device"* and **exit status 1** (`docs/gate4/unadf_readback.log`).

### 7.4 Cost (Gate 4)

- **The only go/no-go:** RTF-3, busy+output ≥ **1.15×**, measured in the
  **standard (non-Kickstart) image's R-PO +pacing stage**, with a zero-filled
  static `am_disk_medium_t` inserted before the stage and the drive tick
  live — no SD card, no R0463. **Gate 3 adds that static medium and the one
  insert call** in `src/hal/rpi4/main.c`.

> **AMENDED AT GATE 4 (2026-09-16) — where the one insert call actually
> goes, and why not "before the stage".** Verified in the code, not
> assumed (`docs/gate4/cost_reading_configuration.md`):
> `am_machine_disk_insert` refuses a machine that is not composed
> (`am_machine.c:669-671`), and between stages `g_machine` is not composed,
> because every measurement helper shuts the machine down at its end so the
> next one's `am_machine_init` succeeds (`guest.c:420`). Each measured run
> then composes the machine itself (`guest.c:361`, `:476`), and
> `am_machine_init` → `am_drive_init` leaves **no diskette** (§3.3). An
> insert written literally before the stage would therefore either fail or
> be undone, and the reading would be taken with an EMPTY drive — the one
> thing D4.6 exists to prevent.
>
> **The one insert call is therefore made from inside the run, at its first
> drain callback** — the only main.c-owned hook that runs between two
> machine steps with the machine composed, which is exactly insert's
> legality contract (D6). Still one call, still in `main.c`, still a
> caller-owned static medium, no SD card and no R0463, and the diskette is
> in DF0 for the whole of each measured run; each of the stage's three runs
> arms it again, because each re-composes the machine. ADR-0061 D4.6's
> phrase *"inserted before the stage"* is an **erratum for its Gate 5**, not
> a change of criterion. Image effect: `kernel8.img` 614,764 → **615,100**
> bytes (+336, all code — the medium is `NOLOAD` `.bss`), Pi 4 `verify`
> **40 PASS**.
- **Reported, not gated:** the Kickstart stage's smallest paced field lead,
  read in the same board sitting.
- If the mean fails, D4.6's event-sampled fallback is engaged by amendment,
  with its own Gate 2.

### 7.5 Board (Francesco's, serialised after R0463)

ADR-0059 D8's boot 2 method, plus the `generation`, writes-quiet and
`bad_sectors` values printed at the write-back.

---

## 8. Register (moves to the milestone state file at Gate 5)

| item | class | owner | trigger |
|---|---|---|---|
| G1, G2a, G2b, G3, G4 | hypotheses | Platform Input | a §7.2/§7.3 failure traced to one; hardware evidence |
| H-DM1 (a track per write transfer) | hypothesis, **second clause FALSIFIED at Gate 4**: the transfer is 6,815 words = 1.076 PAL revolutions, so every real write saturates the run and has a seam; the first clause holds | R0462 | its old trigger did not fire (11 sectors applied, 0 bad); now: a guest write transfer of a different length, or a lost sector at a seam |
| I-DM1, I-DM2, I-DM3, I-DM4, I-DM5 | interpretations | Platform Input | as ADR-0061's Register states, each with hardware evidence |
| C-DM2–C-DM8, C-DM11–C-DM14, C-DK2 extended | conventions | Platform Input | as ADR-0061's Register states |
| A re-arm's pre-start gap leaves positions unwritten | disclosure | R0462 | a guest re-arm mid-track losing a sector |
| The drive's word period equals the controller's | invariant | R0462 / R0464 | any change to either figure |
| RTF-3 ≥ 1.15× (the only gate); the worst field reported | criterion + residual | R0462 Gate 4 | a reading below the mean; an audio hold or dropped field during a disk transfer on boot 2 |
| S-1: `dsk_synced` kept at arming | scope flag | R0462 | a Kickstart read failure traced to it (§28.3 if the fix changes validated behaviour) |
| Independent ADF tool for §7.3: Debian `unadf` 0.7.11a-7+b2, `/usr/bin/unadf` sha256 `e5e67cc9…41b3ff5d` | **discharged 2026-09-16** (installed by Francesco, pinned) | R0462 Gate 3 | the hash differing when §7.3 runs, or the tool failing to read an image the model wrote |
| Encoder vector generator (§7.1(a)) | owed | R0462 Gate 3 | Gate 3 closing without it committed |
| §7.2's GO frame count | **FIXED at Gate 4: 6,000 PAL frames** (the boot's last disk activity falls between frames 3,100 and 3,200; 6,000 is 1.88×) | R0462 | a boot whose disk activity runs past 6,000 frames |
| **§7.2's GO itself: NOT discharged — NO-GO.** Inside the budget the machine boots AmigaDOS off the diskette (131 valid track reads, `bad_sectors` 0, medium byte-identical, DOS running commands for 3,200 frames), but no Workbench screen appears and the guest-drawn raster is **sheared**; the ROM's own hand screen renders correctly through the same instrument in the same session | finding, display path, **not R0462's to repair (§6.5)** | Platform Output | the shear resolved, after which §7.2's run is repeated; evidence `docs/gate4/screen_dos_text_f9000.png` vs `docs/gate4/screen_hand_nomedium_f500.png` |
| Snapshot is machine + medium | consequence | Platform Input | a save-state feature |
| Medium exclusive-writer rule | invariant | R0463 / R0462 | any writer of `bytes` other than the decoder and R0463's pre-insert load |
| **ADR-0061 D4.6 says the §7.4 medium is "inserted before the stage"; it cannot be.** `am_machine_disk_insert` refuses an uncomposed machine (`am_machine.c:669-671`) and every measured run composes the machine itself and so empties the drive (`guest.c:361`, `:476`, `:420`). The one insert call is made at the run's first drain callback instead — still one call, in `main.c`, between two steps | **erratum in ratified text**, to annotate at ADR-0061's Gate 5 | R0462 → Platform Input | the annotation made at Gate 5; any change to `guest.c`'s compose/shutdown pattern |
| **§7.3's host edit is made by `tests/host/adf_startup_edit.py`, not by the pinned tool** — ADR-0059 D8's method presumes a writing tool and `unadf` cannot write. Content-only rewrite in the file's existing data blocks; the read-back stays `unadf`'s alone | recorded deviation | R0462 | a writing ADF tool being admitted, which would retire the script |
| **§7.3: PASSED both outcomes 2026-09-16** — 8 write transfers, `generation` 8, `bad_sectors` 0; `unadf` lists two new entries and extracts the expected content; the zero-filled image is refused with exit status 1 | discharged | R0462 | a later write test failing either outcome |
