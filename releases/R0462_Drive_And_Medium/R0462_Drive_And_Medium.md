# R0462 — The drive and the medium: giving DF0 a diskette

**OPENED 2026-09-12**, by Francesco's instruction, as the release that
ADR-0055 D4 and R0452 have been calling **"release 2"** since
2026-09-10: *"a drive with a diskette and the ADF layer … it is the
configuration that boots Workbench."*

**Gate 0 is where this release actually starts.** What follows is the
survey that justified opening it, not its research record.

## Which milestone owns it — answered 2026-09-13

**Platform Input**, added to the Roadmap (v1.5) on Francesco's
instruction, whose scope names *"i lettori floppy (questi ultimi
virtuali via file adf)"* explicitly. This release is the drive and the
medium; R0463 is how the medium reaches the board.

## The scope question, answered before it was asked

Opening this release does **not** need a Roadmap revision, and the
session initially told Francesco it would — a mistake, corrected here.

- Roadmap **§12** limits scope to *"the historical reconstruction of the
  original Amiga 500 OCS architecture"* and names its exclusions
  exhaustively: ECS, AGA, A1200, A4000, RTG, PPC. **The internal floppy
  drive is part of the original A500 OCS architecture** and is excluded
  by nothing.
- Roadmap **§14** makes it a *completion criterion*: *"original system
  software executes correctly."* Without a medium that cannot happen.
  The disk is not merely permitted, it is **required**.
- What no Roadmap milestone does is *name* it — and milestone order is
  the non-normative half of that document. The work is already docketed
  inside ADR-0055.

## What already exists — more than expected

The Paula-side controller is **complete and validated**, built by two
releases and governed by two ratified ADRs:

- **R0416 / ADR-0031** — all seven registers (DSKPTH/L, DSKLEN, DSKDAT,
  DSKDATR, DSKSYNC, DSKBYTR), the real double-write arming interlock,
  **read and write** DMA on the three fixed slots `$07/$09/$0B`,
  WORDSYNC with the sync-marker and resync rules, DSKBLK and DSKSYN,
  suspend-on-DMACON-clear, and the non-const storage fold that made the
  disk the model's first memory-**writing** DMA channel.
- **R0452 / ADR-0055** — the four CIA-A sense lines derived from CIA-B
  PB3's pin before every PRA read, and the ratified machine
  configuration: **DF0 present and empty, no external drives.**

That configuration is exactly why Kickstart reaches the hand: with
CHNG\* low the trackdisk probe concludes "no diskette" and the strap
draws the insert-disk screen. **The machine is not stuck — it is
correctly waiting.**

## What is missing — stated without optimism

Eight gaps, none of which exists in any form today:

1. **A medium container and loader.** No ADF reader. `ADF` appears in
   the repository only in prose — zero code contexts.
2. **An MFM layer.** No encoder, no decoder, no sync/gap/sector-header/
   data-checksum structure, no 11-sectors-per-track geometry. The
   model's entire disk data path is one `uint16_t dsk_dat`.
3. **A drive mechanism.** Motor (PB7), step (PB0), direction (PB1),
   side (PB2) and head position are all unconsumed: **nothing listens
   to CIA-B PRB except PB3.**
4. **Real sense-line semantics.** `am_chipset_disk_sense` returns
   `$38`/`$3C` and nothing else. CHNG\* is not a latch and never resets
   on step-with-disk; TK0\* never asserts (convention C-DK1); RDY\*
   never asserts (C-DK2); WPRO\* never asserts. **Any trackdisk path
   that seeks would step for ever** — ADR-0055 says so in as many words.
5. **A word-pacing clock.** Nothing in `src/` calls
   `am_chipset_disk_input`; without a caller a read DMA waits
   indefinitely and DSKBLK never fires. The ≈ 32 µs/word rate is
   declared unmodelled (ADR-0031 D8); the three slots per line are an
   allocation ceiling, not a rate.
6. **The index pulse.** CIA-B FLAG has no driver anywhere; the ICR bit
   is unreachable from `src/`. Deferred three times (ADR-0022 D5,
   ADR-0031 D9, ADR-0055 D4).
7. **A write/format path.** `am_chipset_disk_output` has no consumer;
   nothing can persist to an image. ADKCON's PRECOMP/MFMPREC are stored
   and never read.
8. **No storage path in the HAL at all.** `src/hal/` has framebuffer,
   audio, UART, keyboard, MMU and boot — and **no SD, no FAT, no file
   API**. Even the Kickstart ROM is read at configure time and embedded.

## The finding that sizes the work honestly

R0449's Gate 0 ran the experiment that matters, and it is a **negative
result**: idle sense levels plus a hand-fed read DMA of `$4489` then
zeros. The read *completed* — DSKBLK ×4, DSKSYN ×4, DSKLEN reset — and
**the system still parked in exec's idle STOP with no strap drawing**.

**A syntactically valid word stream is not enough. trackdisk takes its
retry/timeout path on a sectorless track.** Whatever this release
builds must produce *structurally correct MFM sectors*, with headers
and checksums, not merely words at the right times. That single
experiment is worth more than any estimate.

## Gate 0 — complete, 2026-09-13 (`docs/research_gate0.md`)

**Almost everything this release needs is specified by primary sources
the project already admits.** The AHRM (Table 8-5 and the disk chapter)
gives the drive, its mechanics and the `CHNG*` latch; the ROM Kernel
Reference Manual: Devices, Appendix C, gives the sector layout, the
`$4489` sync, the odd/even MFM encoding and — together with
`trackdisk.h` — the geometry. Unlike R0463, **no new source family is
needed for the main body of the work.**

A desk check on the real `Wb13_1.adf`, read in place and never copied,
confirmed the RKRM's boot-block rule on real Commodore data: `DOS\0`, and
an end-around-carry sum of exactly `0xFFFFFFFF`.

**One gap blocks the release: the algorithm of the sector header and data
checksums (G1)** — named by Appendix C, defined nowhere consulted, and
checked by trackdisk (`TDERR_BadHdrSum`, `TDERR_BadSecSum`). Three lesser
gaps are carried as hypotheses: rotation speed and gap length (G2), MFM
clock bits at block boundaries (G3), the ADF container beyond block 0
(G4). **Where G1 may be sourced is Francesco's decision**; the record
recommends extending the WinUAE/vAmiga ruling to disk-format questions,
confirmed by Kickstart 1.3 actually accepting a synthesised track.

**FROZEN 2026-09-16**, with **§7.2's GO owed**. Francesco's decision the
same day: the disk work is complete and independently evidenced, the screen
defect belongs to another area, and holding this release open would not move
it forward. The finding is **R0465**, owner Platform Output.

## Status at freeze

| gate | outcome |
|---|---|
| 0 — research | `docs/research_gate0.md` with two addenda; the AHRM and RKRM as primary, the emulators admitted only for the disk format (ADR-0060 S6) |
| 1 — specification | `specs/drive_and_medium.md`, amended at Gate 3 and Gate 4 |
| 2 — review | six blind Opus passes: FAIL ×5, then PASS WITH CONDITIONS; history in `docs/adr_history.md` |
| ratification | Francesco, 2026-09-16, *"Ratifico ADR-0061 rev 8"* |
| 3 — implementation | the drive, the medium, the MFM encoder and the cyclic decoder; `test_disk_drive` 176 checks with vectors from an independent generator; `test_disk_sense` re-derived to 105; `verify` 29,293 PASS / 0 FAIL |
| 4 — acceptance (host) | **§7.3 PASSES** with independent evidence: the guest wrote a file and `unadf` read it back, both outcomes asserted. **§7.2 is a NO-GO**: 131 valid track reads, `bad_sectors` 0, the medium byte-identical, DOS running off the diskette — but Workbench's screen is not drawn and the guest raster shears. GO budget fixed at 6,000 PAL frames |
| 5 — freeze | this block; the Register rows move to `PLATFORM_INPUT_MILESTONE_STATE.md`; ADR-0061's history moves to `docs/adr_history.md`, which carries the two Gate 5 annotations |
| board | Francesco's alone: D4.6's RTF-3 reading and §7.5's sittings, neither attempted nor simulated |

## History (2026-09-15)

- **ADR-0061, draft revision 8 (2026-09-16):** Gate 2 attempts 1–5 (blind,
  Opus) returned FAIL, attempt 6 **PASS WITH CONDITIONS** with its conditions
  applied (`docs/gate2_review_attempt{1,2,3,4,5,6}.md` and the matching dispositions). **RATIFIED by Francesco 2026-09-16** ("Ratifico ADR-0061 rev 8"). **Gate 1 CLOSED 2026-09-16** (`specs/drive_and_medium.md`: the two new headers and the drive translation unit, the entries and their signatures, the pins and sense lines, the field-by-entry reset mapping, rotation and the index, synthesis and the cyclic decoder, writes-quiet, and the validation plan including the Gate 4 measurement configuration). **Next: Gate 3** (Opus, rule 13), integrated after R0464. ADR-0031 Amendment A1
  (R0464), which this release depends on, was ratified 2026-09-16.
- **The controller FIFO was split out** into its own release, **R0464**,
  under §28.3. It owns ADR-0031 Amendment A1 (proposed), and R0462 depends
  on it.
- **ADR-0061 revision 3** (draft) answers every finding
  (`docs/gate2_attempt1_disposition.md`):
  - drive state moves to `am_drive_t` on `am_bus_t`, with a reset mapping
    from the AHRM's DRESB;
  - a medium is decoded at every end of a write;
  - the written span has a track identity;
  - the write tests use ADR-0059's startup-sequence method.
- **Next:** ADR-0061's Gate 2 attempt 2, after A1's own Gate 2.

## Gate 3 — implementation and acceptance tests (2026-09-16)

**Acceptance tests were defined before the implementation** (Manifest
§5.1/§5.5), and the encoder's oracle was built first: the independent
Python generator, its output and their hashes are committed under
`docs/analysis/` and the model was written against the specification, not
against the vectors.

### What was built

| file | what |
|---|---|
| `include/aminds/am_disk_medium.h` | new — `am_disk_medium_t`, 901,120 bytes + `generation`, caller-owned |
| `include/aminds/am_drive.h` | new — `am_drive_t`, the geometry and rate constants, the entries |
| `src/machine/am_drive.c` | new — the mechanism, the MFM encoder, the cyclic decoder (≈ 1,000 lines) |
| `src/machine/am_chipset.c` / `.h` | `am_chipset_disk_sense` takes the sense value; `am_chipset_disk_drive_pins` and `am_chipset_disk_index` added |
| `src/machine/am_cia.c` / `.h` | `am_cia_flag_input` — FLAG's negative edge, the fifth source to get a driver |
| `src/machine/am_bus.c` / `.h` | the `drive` wiring pointer, `am_bus_drive_attach`, `am_bus_drive_sense_bits`, the drive tick in `enter_one_cck` |
| `src/machine/am_machine.c` / `.h` | the `am_drive_t` member, four lifecycle calls, the three disk entries |
| `src/machine/am_memory.c` | the sense value now comes from the bus |
| `tests/machine/test_disk_drive.c` | new — the acceptance suite, 176 checks in groups (a)–(f) |
| `tests/machine/test_disk_sense.c` | ADR-0055 D5's eleven cases re-derived (below) |
| `tests/machine/single_tu_link_stubs.c` | a third trapping stub, `am_cia_flag_input` |
| `tests/check_bus_discipline.sh` | `am_drive.c` added to checks (2) and (3)'s participant lists |
| `CMakeLists.txt` | the library source, the test target, `add_test`, the `verify` line |
| `docs/analysis/mfm_vectors.py`, `mfm_sector_vectors.h`, `mfm_vectors_output.txt` | the independent generator, its output and its hashes |

### Three specification amendments, each recorded with its reason

1. **`am_drive_t` gains `trk_len` and `cck`** (§1.3). `am_drive_tick` is
   handed the chipset, and the chipset carries neither the video standard
   nor a colour-clock count — yet §4 needs a per-profile track length and
   §6.4 needs `last_write_cck` in colour clocks. `trk_len` is identity
   (set once at the wiring site, never by a reset); `cck` equals the
   master clock because the drive is ticked once per colour clock.
2. **`am_drive_set_video_standard`** (§1.4), called only by
   `am_bus_drive_attach`, so the two track-length figures live in
   `am_drive.c` alone.
3. **`am_drive_insert` / `_eject` / `_writes_quiet`**, which the three
   machine entries forward to — the `am_machine_attach_display_sink` →
   `am_bus_display_attach` shape. The alternative was `am_machine.c`
   writing `am_drive_t` fields, which breaks §15.6.

**Amendments 2 and 3 are public surfaces beyond ADR-0061's
"Decisions for Francesco" item 7, and are reported as such** — they add
no behaviour and no decision, but the enumeration Francesco approved did
not contain them.

### Two readings the sources leave open, stated rather than resolved

- **G3 at the sync mark.** G3 says "a clock bit is 1 only between two 0
  data bits, across the whole stream", and both the encoder and the
  independent generator apply it literally, so the two `$4489` words
  decide the clock bit of the word after them. **vAmiga does the same;
  WinUAE restarts its pass with a zero previous word** and differs in
  that one bit. The decoded data is identical either way. Recorded on
  G3's existing Register row.
- **What "the sector" spans for the inside-the-run test** (D5.3 says
  "sector" without fixing its edges): the **542 words the decode reads**,
  from the first sync word through the last data word.

### ADR-0055 D5's eleven cases, re-derived — every changed assertion

A composed machine now answers from a real drive: empty (CHNG\* low, as
before) **and with a head at cylinder 0, so TK0\* is low** where C-DK1
held it high. PA5..PA2 = **1010**, not 1110.

| site | was | is | reason |
|---|---|---|---|
| `SENSE_DF0` macro + its comment | `0x0E` | `0x0A` | TK0\* low at cylinder 0 (Table 8-5); C-DK1 retired |
| case 2, whole PRA byte | `$FB` | `$EB` | PA4 joins PA2 |
| case 2, word read at `$BFE000` | `$00FB` | `$00EB` | same value on the word path |
| case 3, the cache after a read | `$FB` | `$EB` | same |
| case 5, two messages | 1110 | 1010 | value unchanged (macro); the prose named C-DK1/C-DK2 |
| case 6, PRA with DDRA = $03 | `$FA` | `$EA` | same |
| case 6, PRA with PA6/PA7 wired low | `$3A` | `$2A` | same |
| case 8, `sense()` with PA2 an output | `0x0F` | `0x0B` | the latch still wins on PA2; TK0\* is low underneath on PA4 |
| case 8, the derived input | `$38` | `$28` | the drive's answer |
| case 9, after the RESET instruction | `$FB` | `$EB` | same |
| case 11, five `am_chipset_disk_sense` calls | one argument | two | the sense value is a parameter now |

**Nothing was weakened**: no assertion deleted, none turned into an
inequality, cases 1 and 4 (nothing selected) untouched. Four checks were
**added** to case 11 — the drive's `$28` carried through, and a value
with bits outside `$3C` proved unable to reach PA0/PA1/PA6/PA7.
`test_disk_sense.c` now runs **105 checks in 11 cases**, all passing.

### Six test-authoring defects found at Gate 3, all mine, all recorded

The model was right in every one of them; the first run of the new suite
reported 16 failures and all 16 came from the harness.

1. **`df0_power` wrote DDRB before PRB.** A reset CIA-B's PRB latch is
   `$00`, so making the port an output first drives SEL0\*, DSKSTEP\* and
   MTRXD\* low in one write — a select, a step **and** a motor-on. The
   head sat at cylinder 1 in every group that powered the drive without
   seeking. (The same ordering rule `test_disk_sense.c` case 2 already
   states.)
2. **The same ordering bug**, separately, in the motor-latch case.
3. **`am_drive_reset` asserted `cck == 0`.** Reset ends at CCK 20 and the
   CPU's reset fetches tick the drive like any other participant; the
   invariant that matters is `drive.cck == timing.cck`, which is what the
   assertion now reads.
4. **A stale FLAG bit was not taken** before I-DM4's three negative
   cases, so a pulse the seek had produced was counted as one the
   deselected drive produced.
5. **The FLAG → EXTER case elapsed 112 CCK in one call**, inside which
   the edge block ran again — it now steps one colour clock at a time.
   Its second half had a subtler version of the same fault: a FLAG left
   pending from the seek asserted /IRQ at the mask write, so the index
   under test produced no new edge and EXTER never returned. INTREQ is a
   latch and a line that never released cannot rise again (F-II1).
6. **The DSKBLK budget was 200 word periods for a 544-word write**
   (60,928 CCK), and one seam assertion assumed a run starts at word 0 —
   it cannot, because the serializer starts at a DMA fetch and the
   drive's rotation has its own phase. Also: group (e) wrote the vector
   onto the wrong track (the decoder correctly refused it) and expected
   `generation` to move where identical content was rewritten (D5.3
   correctly leaves it alone).

### What the suite proves, and what it does not

**176 checks in six groups**, 0.28 s. Highlights: all 544 MFM words of
the vector sector equal the independent generator's; the whole PAL and
NTSC tracks hash to its figures; **all 1,760 sectors survive
encode → erase → decode byte for byte** with `bad_sectors` at 0; a
**6,334-word track read** reaches chip RAM with no word lost and both
FIFO counters at 0; a write of the generator's own sector is decoded back
into the ADF at the G4 offset; a write completes with DF0 deselected,
stopped, empty and ejected mid-write; a read armed on any of those three
waits (I-DM5); the index falls one per revolution at word 0 on both
profiles and EXTER follows one colour clock later.

**A green run discharges no hypothesis.** G1–G4 and I-DM1…I-DM5 stay
exactly as ADR-0061's Register carries them; §7.2's Kickstart run and
§7.3's `unadf` read-back are the next evidence, and neither was performed
here.

### Verification, in a fresh build directory

`cmake -S . -B <dir> && cmake --build <dir> -j4 && cmake --build <dir>
--target verify`. The library and every suite compile with **no warnings**.

- **`verify`: 28,980 `[PASS]`, 0 `[FAIL]`, 126 suites reporting "ALL
  CHECKS PASSED"** — and then **rc=2**, on a step this release is
  forbidden to repair:

  ```
  src/hal/rpi4/main.c:160:1: error: static assertion failed:
    "am_machine_t changed size: update the figure in this comment and in mmu.h"
  ```

  That is `tools/check_rpi4_driver_syntax.sh`, the freestanding HAL
  compile (`CMakeLists.txt:3320-3321`), asserting the **old** figure
  1,320,200. The new one is **1,333,048**. `src/hal/rpi4/**` belongs to
  another agent this round, so the assertion at `main.c:160`, its
  arithmetic comment at `main.c:152` and the prose figure at
  `mmu.h:22` are **left for the integration step**. Until they are
  updated, `verify` cannot go green on this branch, and that is a
  disclosed hand-off rather than a defect.
- **Everything after `CMakeLists.txt:3321` therefore never ran** (make
  stops at the first failing command). All **22** of those steps were
  run directly instead, and every one returned **rc=0**:
  `test_rp2040_firmware`, `test_am_keymap`, `test_am_hid_report`,
  `test_am_hid_mount`, `test_cpu_dispatch_index`,
  `test_cpu_dispatch_restore`, `test_mcl68_suite`, `test_bus_trace`,
  `test_display_sink`, `test_audio_sink`, `test_collision_lut`,
  `test_denise_hoists`, `test_colour_lut`, `test_pwm_dma_chain`,
  `test_audio_rs_window`, `test_pmu_arithmetic`, `test_display_window`,
  `test_chipset_slot_grid`, `test_sd_rpi4`, `test_sha256`,
  `test_storage_rpi4`, plus `check_vecmem_wraps.sh`,
  `check_no_dynamic_allocation.sh`, `check_pmu_confinement.sh`,
  `check_display_window_spelling.sh`,
  `check_immediate_timing_derivation.py` and
  `check_move_matrix_derivation.py`. **`test_collision_lut` and
  `test_denise_hoists` matter most among them**: they are the two
  single-TU harnesses whose link stubs this release extended.
- **The two suites this release touches, inside that run:**
  `test_disk_drive` — *176 checks in 6 groups (a-f), 0.28 s*;
  `test_disk_sense` — *105 checks in 11 cases*, re-derived. Both all-pass.
  Sub-timings printed by the new suite: one PAL revolution of index
  counting **0.06 s**, the 6,334-word track read **0.05 s**.
- **The repository checks, all rc=0:** `check_bus_discipline.sh` (with
  `am_drive.c` in its participant lists), `check_disk_sense_structure.sh`
  (all four clauses, including the literal `0x3Cu` mask through the
  changed call), `check_blitter_structure.sh` (`dma_slot_taken` still
  four writers), `check_denise_structure.sh`, and the three FatFs checks
  (`check_fatfs_vendoring.sh`, `check_storage_confinement.sh`,
  `check_fatfs_call_sites.sh`).
- **Not built, by instruction:** the Pi 4 image. **Not run, by
  instruction:** §7.2's host Kickstart run and §7.3's `unadf` read-back.

### Owed, and to whom

- **`sizeof(am_machine_t)` is 1,333,048** (was 1,320,200; `am_drive_t` is
  12,840 bytes, of which 12,784 are the NTSC track buffer). The
  assertions in `src/hal/rpi4/main.c` and `mmu.h` are **owed to the
  integration step** — those files belong to another agent this round.
- **§7.4's static medium and its one insert call** in
  `src/hal/rpi4/main.c`, for Gate 4's RTF-3 reading: same owner, same
  reason.
- **§7.2's GO frame count** is still owed — the host Kickstart run has
  not been made.
- **§7.3's `unadf` 0.7.11a-7+b2** is still not installed (Francesco's),
  so the independent write read-back has not been run.
- **Bare-Metal Target Validation is Francesco's alone** and was not
  attempted, simulated or approached.

## Gate 4 — acceptance, the host half (2026-09-16)

**Everything below is host work. No Bare-Metal Target Validation was
performed, attempted or simulated: §7.5's board sittings and D4.6's RTF-3
reading remain Francesco's alone.** Evidence: `docs/gate4/`.

### §7.2 — the Kickstart host run: the numbers are in, the GO is not

Instrument: `tests/host/ks_disk_run.c` (the readiness instrument plus the
medium and the five figures §7.2 asks for). ROM and diskette **read in
place, never copied**.

- **The control holds.** `ks_dryrun.c` **unmodified**, no diskette, 500
  frames: `stopped=0 dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC`,
  `pc=FC072C` — every clause of ADR-0055 D6's GO, with the drive now
  mechanically real.
- **With a diskette, 9,000 frames:** DSKBLK **131**, DSKSYN **0**, INDEX **1**
  (CIA-B FLAG edges) / **300** (rotation past word 0), head at cylinder 8
  side 0 with cylinder **71** reached and 2,000 steps, DSKLEN values
  `0000`×1 `4000`×132 `9CBE`×131, **`bad_sectors` 0**. DSKSYN = 0 is
  explained, not shrugged at: WORDSYNC is never set, so trackdisk 1.3 asks
  for no sync interrupt on this path.
- **The GO frame count, owed since Gate 1, is fixed at 6,000 PAL frames**
  — the boot's last disk activity falls between frames **3,100 and 3,200**
  (measured; the counters at 5,000 and 9,000 are identical), and 6,000 is
  1.88× that.
- **The GO itself is a NO-GO and is reported as one.** AmigaDOS boots off
  the diskette and runs commands for 3,200 frames, but no Workbench screen
  appears and **the guest-drawn raster is sheared**. The disk side is
  demonstrably healthy (131 valid reads, 0 bad sectors, medium
  byte-identical) and **the ROM's own hand screen renders correctly through
  the same instrument in the same session**, so the finding sits on the
  display path — the first non-ROM screen this project has ever drawn.
  Registered, owner Platform Output; **not R0462's to repair** (§6.5).
  §7.2 stays owed until it is resolved and the run repeated.

### §7.3 — the write test: PASS, both outcomes

A scratch copy outside the repository, its `s/startup-sequence` rewritten by
`tests/host/adf_startup_edit.py` (content only, in the file's existing data
blocks — nothing allocated, freed or moved).

- **The guest wrote:** `generation` **8**, `bad_sectors` **0**, writes-quiet
  1, **eight write transfers** (`DSKLEN` `$DA9F` — DMAEN and bit 14 set).
- **`unadf` 0.7.11a-7+b2** (hash re-read and matching before each check)
  mounts the saved medium, lists **`amindsdir/` and `aminds.txt`, neither on
  the source image**, and extracts `aminds.txt` = `AMINDS-R0462-WRITE-TEST-OK`,
  27 bytes.
- **The defined negative case holds:** a zero-filled 901,120-byte image is
  refused, *"adfReadRootBlock : id not found"*, **exit status 1**.
- Free third check: after the 9,000-frame **read-only** run the medium is
  **byte-identical** to the source image.

**Two things found here, both recorded rather than smoothed over.** The
first attempt wrote nothing, because its script ended the line with the
redirection and AmigaDOS 1.3 takes it immediately after the command name;
the proof is `Invalid argument to ECHO` in a dump of the guest's **slow
RAM**, where exec puts DOS on this machine — chip RAM held none of it. And
**H-DM1's second clause is falsified by measurement**: the write transfer is
6,815 words against a PAL track of 6,334 — **1.076 revolutions** — so every
real write saturates the run and exercises the seam, eight times here with
no bad sector.

### §7.4 — the cost reading's configuration (the reading is Francesco's)

`src/hal/rpi4/main.c` gains the zero-filled static `am_disk_medium_t` and the
one insert call. **D4.6's "inserted before the stage" cannot work**, verified
in code: insert refuses an uncomposed machine (`am_machine.c:669-671`), and
every measured run composes the machine itself and so empties the drive
(`guest.c:361`, `:476`, `:420`) — the reading would silently have been taken
with an **empty** drive, the one thing D4.6 exists to prevent. The call is
therefore made at the run's **first drain callback**, the only main.c-owned
hook that runs between two steps with the machine composed (D6's legality
contract). An erratum for ADR-0061's Gate 5; the criterion is untouched.

- `kernel8.img` **614,764 → 615,100 bytes** (+336, **all code** — the medium
  is `NOLOAD` `.bss`), sha256 `68ed08f9…` → **`0a442e9b…`**; the baseline was
  rebuilt in this session to confirm the delta is this change's alone.
- Pi 4 `--target verify`: **40 PASS, 0 FAIL, rc=0**.

### Verification

- Host `cmake --build <dir> --target verify`: **rc=0, 29,293 `[PASS]`, 0
  `[FAIL]`, 138 suites reporting "ALL CHECKS PASSED"**. This release's own
  suites inside that run: **`test_disk_drive` — 176 checks in 6 groups (a–f),
  0.29 s**; **`test_disk_sense` — 105 checks in 11 cases**.
- Pi 4 image builds and verifies as above.

### One mistake of mine, recorded

An early `unadf -r` invocation run from the worktree root **extracted the
whole Workbench disk into the repository worktree** (`c/`, `s/`, `libs/`,
`System/`, `Shell`, the `.info` files). `-r` lists *and extracts*. They were
untracked, were never staged and never committed, and were deleted; the
working tree was re-checked clean afterwards. Every later `unadf` call passes
an explicit `-d` into the scratchpad. Recorded because this project records
its own errors rather than silently correcting them.

### Still owed

- §7.2's GO, behind the display-path finding above.
- **D4.6's RTF-3 reading and §7.5's board sittings — Francesco's alone.**
- ADR-0061's Gate 5 annotations: D4.6's insert site, and the four entries
  beyond its ratified list.

## The architectural decision — MADE, 2026-09-12

**How does the ADF reach the machine? Francesco's answer: "una
directory nella SD della rpi4."**

He chose a **real storage path in the HAL** over embedding the image at
configure time as the Kickstart ROM is. Configure-time embedding is
therefore **off the table for good**, and not as a first step either:
it is exactly the intermediate configuration his standing instruction
forbids, and he has now rejected it explicitly for this subsystem.

**Consequences, stated plainly:**

- It creates a **new HAL subsystem** — the SD card and enough of a
  filesystem to list a directory and read a file. The HAL has none
  today. That is **R0463**, opened the same day as a release of its own
  under §28.3.
- It makes **disk swapping a real behaviour**, not a hypothetical. That
  is a gain, not a cost: it puts the faithful `CHNG*` **latch**
  semantics within reach — *"remains low until a disk is inserted AND a
  step pulse is received"* — instead of the constant ADR-0055 ships
  today, and it retires conventions C-DK1 and C-DK2 rather than
  extending them.
- It made **writing** a question, and Francesco closed it the same day:
  *"la persistenza è un requisito non negoziabile."* R0463 writes the
  image back in place at a stop point (ADR-0059 revision 4). **This
  release therefore owes R0463 six things** (ADR-0059 D10,
  `0059:553-563`): the medium's storage for the image's 901,120 bytes, an
  insert call usable between reset and the first step, a writes-quiet query,
  a change indicator since a given mark, an eject/insert interface, and the
  decoder of the guest's written MFM.
  *(Corrected 2026-09-13: this bullet said R0463 "opens read-only", which
  stopped being true on 2026-09-12 — Gate 2 attempt 2 on R0463, C-12.)*

**This release is not blocked by R0463.** Seven of its eight gaps are
host-testable and indifferent to where the bytes come from; only target
validation needs the card. The two run as a concurrent pair with a
serialized integration.

## Objective

Kickstart 1.3, from cold reset, loads and runs Workbench 1.3 from a
disk image, on the Raspberry Pi 4, validated by Francesco.

Everything else this release does is in service of that sentence.
