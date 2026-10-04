# R0525 Gate 0 research record — disk-image I/O (Independent Components, rank 2)

Model in force for this step: **Sonnet** (Sonnet 5.5; Gate Model Policy default). Research only: no `src/`, `include/`, `tests/`, `tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed; no Kickstart ROM or ADF byte read or printed by the author (the scratch exporters read them in place, as every host test does). Date 2026-10-04. Tree: HEAD `07a1f0c0`; `git diff 833de0eb HEAD` touches only two `.md` files, so `src/`, `include/` and `tools/` are those of `833de0eb` (R0524's frozen tree, from which `build-r0524/` was built).

Every `file:line` below was opened in this session against that tree. Inferences are marked **[inferred]**. As in R0523 and R0524, `GATE0_RESEARCH_PROTOCOL.md`'s two families are transposed to a tree whose ground truth is code: *complete sweeps with a disposition per hit* (comment-stripped, `LC_ALL=C`), and *authority weighed* (a ratified ADR or the Manifest outranks a code comment; the code outranks an ADR's line citation). The Authorized Technical Ground Truth (§4.3.1) is not engaged: nothing here concerns Amiga hardware behaviour.

**One disclosed experiment** (`docs/gate0_scratch/`, cited **X1–X6**): a scratch copy of `tools/refexport/refexport.c` with the R-0069-M2 fix, built in both exporter builds against `build-r0524/`'s libraries, run against the tree's pinned scripts and against two constructed ones. It is evidence, not a test and not tree code (`git status` before and after: only `releases/R0525_Disk_Image_IO/` is new).

---

## S1 — The sweeps and their dispositions

### S1.1 Every reader and writer of a medium's `bytes` and `generation` (src, include, tools; 81 hits, comment-stripped)

| where | what | disposition |
|---|---|---|
| `am_drive.c:167` | `synth_sector` reads `medium->bytes` to build a track | bus process, **mid-line**, inside the drive tick; reads (barrier state of the bus's own process) |
| `am_drive.c:396, 408-409` | `decode_sector` **writes** `medium->bytes`; the write tap (`:411-415`) is called once per changed sector | bus process, mid-line, at a run's end (`end_run`, `:477-486`) |
| `am_drive.c:458-459` | `decode_run` **writes** `medium->generation++` (saturating) | bus process, mid-line |
| `am_drive.c:1033-1049, 1061-1066, 1083-1094` | insert (reads all 901,120 bytes for the FNV `medium_id`), eject (`end_run` decode first), `writes_quiet` (reads `generation`) | machine-facing steps; insert/eject legal "only between machine steps" (ADR-0061 D6) |
| `am_drive.c` `end_run` callers `:513, 562, 571, 657, 709, 738, 869, 872, 1064` | what ends a run: a track change, SEL0 deselect, motor stop, **`am_drive_reset` (`:657`: the board's /KBRST at the boundary decodes into the medium)**, the RESET instruction (`:709`), `am_drive_flush` (`:738`, called only by `am_machine_shutdown`, `am_machine.c:749`, and RAM-guest runners call that; the Kickstart loop never ends), eject | all inside the bus or at a machine-facing step; none from the HAL host half |
| `am_machine.c:922-931` | `line_drive_tap`: hashes (offset, 512 bytes) into the barrier hash's write stream | the machine's own hash; **the tap is process-wide and single-owner** (`am_drive.c:336-342`; `am_machine.c:975, 997`) |
| `am_machine.c:1208`, `:856` | the hash reads `medium != NULL` and `medium_id`; `am_machine_medium_id` | barrier; `generation` is **excluded** from the hash (ADR-0069 §D2 exclusions) |
| `main.c:1473` | `g_disk_medium`, the board's one 901,120-byte buffer | board |
| `main.c:1598, 1621-1629` | `g_disk_shadow` (880 KB `.bss`); `ks_write_through_arm` copies **live** `bytes` and reads **live** `generation` | host work at insert time, reading the machine's object (O5) |
| `main.c:1788-1791` | the storage view bound to the live buffer, **the live `generation` pointer** and `ks_quiet` | the storage unit is handed a path into live machine state (O7) |
| `main.c:2307, 2327, 2337, 2375` | `ks_sector_differs` and `ks_write_through` read live `bytes`, live `generation`, **`g_machine.timing.frame`** | host work at the field boundary, reading live machine state (O1–O3) |
| `main.c:2455, 2476, 2498`; `:1832, 1841` | `am_machine_disk_eject` / `_insert` (the swap's, the boot's) | machine-facing steps, at the field boundary (swap) or between reset and the first step (boot) |
| `main.c:579, 586` | `g_rpo_medium` (zero-filled static) and `rpo_disk_drain_cb`'s `am_machine_disk_insert` | C-0068-RPO (S8.1) |
| `am_storage_rpi4.c:631, 835, 860` | `zero_medium`, `f_read` into `medium->bytes`, SHA-256 over it | host work: the load writes the buffer the machine reads; legal because the drive holds no pointer (ejected) |
| `am_storage_rpi4.c:864, 953` | `g.mark` from `*medium->generation`; `write_sectors` writes `medium->bytes + first*512` to the card | the storage unit reads the view's bytes and generation |
| `am_storage_rpi4.c:1040-1056, 1152, 1165` | the periodic write-back's reads (`generation`, bytes) | **unreached** since R0482 (S1.2) |
| `guest.c:1141-1143` | the status line prints `m->drive.medium->generation` | live read outside the boundary (O9) |
| `refexport.c:257-258, 262, 267, 413` | `load_file` into `medium2`/`medium`; eject; insert | the exporter's host half (S2.2) |
| `tools/research/run_guest_{hash,host,perf}.c` | `fread` into a static `med`, **one** insert each, no script | no second insert: no R-0069-M2; not components |
| `am_disk_medium.h:75`, `am_drive.h:162, 509`, `am_machine.h:673` | declarations | — |

### S1.2 Callers of the machine's disk entry points and of the storage unit (src, tools, include; comment-stripped)

| call | callers | note |
|---|---|---|
| `am_machine_disk_insert` | `main.c:586` (RPO drain), `:1832, :1841` (boot), `:2476` (swap re-insert on a refused swap), `:2498` (swap); `refexport.c:262, 267`; `tools/research/*` | |
| `am_machine_disk_eject` | `main.c:2455`; `refexport.c:254, 258` | |
| `am_machine_disk_writes_quiet` | `main.c:1553` (`ks_quiet`) only | `ks_quiet` is **bound** (`:1790`) and **never called**: `am_storage_status` (`am_storage_rpi4.c:890`) has no caller in `src`, `tools` or `include` (R-IC-QUIET, S8.2) |
| `am_storage_load` | `main.c:1805` (boot), `:2480` (swap) | `tools/check_rpi4_boot_image.sh:386-394` pins exactly these two |
| `am_storage_write_sectors` | `main.c:2368` (inside `ks_write_through`) only | `check_rpi4_boot_image.sh:402-414` pins exactly this |
| `am_storage_writeback`, `_span`, `am_storage_status` | none outside the unit and its tests | retired from the board by R0482 (ADR-0059 A3.2 (5)) |
| `am_disk_select_take`, `_event`, `_set_current` | `main.c:2600, 2504, 1819`; `kbd_input.c:68` (`observe_key`, called by the port at the boundary) | the swap **request** is a pure function of the key events the guest saw (`am_disk_select.h`) |
| `am_drive_set_write_tap` | `am_machine.c:975, 997` (`am_line_attach/detach`) only | owned by the attached line: **the hash image and the exporter**; the other board images install none |

### S1.3 Every script and manifest in the tree with a disk event (the R-0069-M2 domain)

`grep -rln "disk insert\|disk eject\|RX_EV_DISK\|medium2"` over `tests tools releases src include`, minus `reference/`: the exporter and its header; R0508's parse test (`test_refexport.c:30-31`); R0520's T8 (`test_hal_boundary.c:271-276`: **one** insert at 4:10 with no power-on medium, then an eject); R0521's T6 (`test_exporter_record.c:157, 238-247`: **one** insert per script, from two paths and a one-byte-different image; `:157` an insert and an eject); R0522's `t7b_script.txt:33-34` (`12:0 disk eject`, `14:0 disk insert Wb13_1.adf`, after a power-on `--adf`), pinned by `test_board_hash.c:256-266` to AMBAR2 sha256 `3797d441…` and manifest `ef63c0d6…`; `golden/{state_of_the_art,capricorn_one,workbench_13}/manifest.txt`: **0 `E` lines** each. **No script in the tree has two inserts without an intervening eject, and none has a failing insert.** The board comparison's scripts are the `[BI]` lines of captures; the hash image refuses the swap (`main.c:2600-2607`, ADR-0070 D1), so they carry none.

### S1.4 Guards that pin the text of the disk code (they move with it; amended where the assertion lives, R0524's precedent)

`tools/check_rpi4_boot_image.sh:386-394` (`am_storage_load` called from exactly two named places, the boot load and `ks_disk_swap`), `:402-414` (`am_storage_write_sectors` exactly once, inside `ks_write_through`; `am_storage_writeback` 0 times); `tests/check_board_hash.sh:242-246` ((7): the hash image's `ks_field` branch prints and does not swap; `ks_disk_swap` compiled only without the option) and `:286` ((10): one `am_machine_disk_insert(m, &g_disk_medium)` per branch in `ks_storage_load`), `:292` (the exporter's `am_machine_disk_insert\(&s->m, &s->medium\)` position in `rx_run`: the M2 fix keeps that call). `tests/check_storage_confinement.sh` (the storage headers stay out of `src/machine`) is unaffected. No other test or script names `ks_write_through`, `ks_disk_swap`, `g_disk_shadow` or `g_disk_medium` (`grep` over `tests tools releases/*/tests src`: the two scripts above, `test_write_sectors.c` for the storage API, `am_storage_rpi4.c`, `main.c`).

---

## S2 — The component today: who touches the medium, when

### S2.1 The board

| phase | when | who | reads / writes |
|---|---|---|---|
| boot load | `ks_on_start`, before the loop (`main.c:1805`) | host (SD) | writes `g_disk_medium.bytes` through the view; mount, SHA-256, sector map |
| boot insert | between reset and the first step (`:1832/1841`; ADR-0059 D3, ADR-0061 D6) | machine-facing | insert reads all bytes (FNV, 3,605 µs on the Pi: `[BM] insert_us=3605`, `releases/R0522_Board_Hash/docs/gate4_board_sitting.md:51`); then `ks_write_through_arm` copies bytes to the shadow |
| guest writes | **mid-line, inside the bus step**, when a run ends | the bus (decoder) | writes `bytes`, `generation++` (`am_drive.c:396-459`) |
| boundary: /KBRST | field-closing boundary, `am_input_port_boundary` (`main.c:2575`) | machine-facing | `am_machine_reset` → `am_drive_reset` → `end_run` (`am_drive.c:657`): may decode a dirty track into `bytes` **at the boundary** |
| boundary: the swap | `ks_field`, after the port boundary (`:2600-2610`) | request: `am_disk_select_take`; steps: machine-facing eject/insert; host: write-through, load | `ks_disk_swap` `:2441-2515`: eject → `ks_write_through()` → (refuse if `g_wt_retry`, re-insert) → `am_storage_load` into the **same** buffer → insert → `ks_write_through_arm` → `gov_prime` |
| boundary: write-through | **last** in `ks_field` (`:2620`), every field | host, reading live | `ks_write_through` `:2314-2420` (below) |
| the drain | every 32 steps (`ks_drain`, `:2268-2286`) | host | **no disk state at all**: audio producer, `vs_poll`, `kbd_input_poll`, the hash buffer, the UART ring (R0523 F8 confirmed); the one drain that inserts is `rpo_disk_drain_cb`, in non-Kickstart images only (S8.1) |
| status | every 5 s (`guest.c:1128-1143`; `main.c` `ks_on_status`) | host | `guest.c:1141-1143` reads `m->drive.medium->generation` **live**; `ks_on_status` reads host counters `g_wt_*` only |

`ks_write_through` (`main.c:2314`): returns unless armed and a medium view is bound (`:2324`); `gen = g_disk_medium.generation` (`:2327`); returns unless `gen != g_wt_generation` or (`g_wt_retry` and `g_machine.timing.frame % 50 == 0`) (`:2336-2339`); then, per sector, `ks_sector_differs` (shadow vs live, `:2305-2312`) groups changed sectors into contiguous runs and writes each run with `am_storage_write_sectors(&g_ks_bd, &g_ks_view, run_first, run_len)` (`:2368`), which writes **from the live `medium->bytes`** (`am_storage_rpi4.c:953`); on success the shadow is advanced for those sectors only (`:2369-2378`), on failure counted and left stale (`:2380-2384`); `g_wt_retry = failed`, `g_wt_generation = gen` (`:2387-2388`); stops of one field or more re-anchor the governor (`:2413-2415`).

### S2.2 The exporter

`apply_event` (`refexport.c:241-272`), called from the events block of `rx_run` at the line boundary (`:442-449`), before /KBRST (`:451-475`) and before the barriers of the previous advance (`:487-493`):

- **eject**: `am_machine_disk_eject` (`:254`);
- **insert**: `load_file(path, s->medium2.bytes, …)` **first** (`:257`), then `am_machine_disk_eject` (`:258`), then insert `&s->medium2` (`:262/267`). Two defects against ADR-0061 D6's exclusive-writer rule ("only the decoder writes `bytes`", plus R0463's *pre-insert* load, `0061:611, 834`): **(a)** when `medium2` is the buffer already inserted (a second script insert), the load rewrites the inserted bytes, then the eject's `end_run` decodes a pending track **into the new bytes**; **(b)** a short read (`got != 901,120`) has already overwritten the inserted `medium2` with a partial image and returns REFUSED with no eject, insert or decode. `generation` is excluded from the hash and `medium_id` is recomputed at insert, so neither shows in the barrier hash **by itself** (S7);
- the initial `--adf` is loaded into `s->medium` **before** its insert (`:413`): correct, and not touched.

The exporter has no write-through and no swap request: its host half is `load_file` plus the script's two disk kinds; its machine half is the two `am_machine_disk_*` calls. The exporter does not read `generation`.

---

## S3 — Observations outside §17.3 (a)–(d), today (A-0068-AUDIT's disk part)

Rule (§17.3): within the line a component may observe a deterministic function of (a) the state published at the previous barrier, (b) its own writes in this line, (c) closed-form durations, (d) the positioned writes and raises of processes scheduled before it. The first bullet adds that the host-facing halves receive "the state they display **or persist**" from the previous barrier. ADR-0063 D3 (`0063:122`): "disk-image I/O reads the medium for write-back at a barrier, from the published medium write stream".

| # | where | what | verdict |
|---|---|---|---|
| **O1** | `main.c:2327` | the host half reads live `generation` | value is (a) (a boundary, bus idle); **structure** is a host function reading the machine's object |
| **O2** | `main.c:2307` (`ks_sector_differs`), `:2375` | the host half reads live `bytes` | same |
| **O3** | `main.c:2337` | the host half reads **`g_machine.timing.frame`** for the retry cadence | live machine state, by a host function; the cadence needs a count, not the machine's frame (which rewinds at /KBRST, `guest.c` R0475 note) |
| **O4** | `am_storage_rpi4.c:953` | the card is written **from the live `bytes`** | same as O2, one call deeper (R-IC-OBS-X (a)) |
| **O5** | `main.c:1621-1629` | the arm copies live `bytes` and reads live `generation` | at insert (between steps): a barrier-time read |
| **O6** | `main.c:2480` (+ `am_storage_rpi4.c:835`) | the host half **writes** the machine's medium buffer (the swap's load) | legal by ownership transfer (the drive holds no pointer after the eject) but nothing states it or checks it |
| **O7** | `main.c:1788-1791, 1549-1561` | the storage view carries the live `generation` pointer and `ks_quiet`, which would read the drive and controller through `am_machine_disk_writes_quiet` | **dead path** (no caller, S1.2) that would be a live read if it ran |
| **O8** | `main.c:586` | a machine-facing insert from the drain, at a step boundary that is not a line boundary | C-0068-RPO; measurement images only (S8.1) |
| **O9** | `guest.c:1141-1143` | the status line reads live `generation` (and `drive.*`, `chipset.dsk_*`: `:1128-1140`) | live read outside the boundary; a diagnostic, never an input; **R0528's** classification (status line, LED) |
| **O10** | `main.c:2600` | the request mailbox | **passes**: `am_disk_select` is fed by the port's observer **at the boundary** (`kbd_input.c:68`) and read at the boundary; it reads no machine state |
| **O11** | `main.c:2268-2286` | the drain | **passes**: reads no disk state |
| **O12** | `refexport.c:257` | the load into the buffer the machine holds (R-0069-M2) | **fails** ADR-0061 D6's invariant, silently (S7) |

**Disposition of A-0068-AUDIT's disk part:** it does **not** pass today (O1–O4, O6, O7, O12). After the design of S6 the host half names no machine object; what remains outside is O8 (named exception) and O9 (R0528's). The row closes for the disk when R0525 freezes with its check green, within the limits R-IC-OBS-X states.

---

## S4 — What today's persistence guarantee is, exactly (to be preserved)

The requirement is Francesco's (ADR-0059 Context, `0059:33`: "la persistenza è un…" — the guest's writes must survive a power cycle; A2.2: a host flush key was **rejected**, "deve essere come una vera Amiga"). The ratified mechanism: ADR-0059 **A2.3 (1)** write-through ("the sectors it changed reach the card **within one field**"), **(2)** the commit point is the model's (`end_run`) and nothing in `src/machine/` changes, **(3)** "the HAL finds the changed sectors by COMPARISON, not by notification" (a shadow copy compared per sector when `generation` moves), **(6)** the swap is eject → write-back → load → insert; **A3.2 (1)** writes by LBA through the sector map the load recorded (a whitelist); **(5)** the periodic write-back retired and **a failed span retried once a second**; **(6)** the swap writes through the same path and **"if any sector fails to reach the card, the swap is REFUSED and the diskette goes back in"**. The code (S2.1) implements exactly this. Stated as properties:

| | property | where |
|---|---|---|
| **G1** | a write is *committed* when the drive decodes a closed run into `bytes` and `generation` moves; an undecoded track (`trk_dirty`) is **not** on the card and is lost at a power cut; there is no shutdown or flush on the Kickstart path (the loop never ends: `guest.c:806-1156`; `am_drive_flush` only from `am_machine_shutdown`) | `am_drive.c:432-486`; S1.1 |
| **G2** | every committed sector is on the card by the end of the field in which it was committed (write-through runs last in `ks_field`), i.e. within one field plus the write's stop; in ADR-0069's case (a) the field is skipped and the next counted field covers it (C-0069-FLD) | `main.c:2620`; ADR-0059 A2.3 (1) |
| **G3** | a failed run leaves its sectors different from the shadow, is counted (`g_wt_failures`), and is retried at every 50th `timing.frame` without waiting for the guest to write again | `main.c:2336-2339, 2380-2388` |
| **G4** | a swap never loses a committed sector: the eject decodes the pending track first; the write-through writes it; the swap is **refused and the outgoing diskette re-inserted** if anything is outstanding (`g_wt_retry`) | `main.c:2455, 2471-2478` |
| **G5** | only sectors whose bytes differ from the shadow are written; a rewrite of identical content moves no `generation` and costs nothing | `am_drive.c:458`; `main.c:2305` |
| **G6** | writes go only to LBAs the load read the file from (the whitelist) | `am_storage_rpi4.c:932-960`; ADR-0059 A3.2 (1) |
| **G7** | within one commit the runs are written in ascending sector order; commits in field order; the *content* written for a sector is its content at that boundary (states between two boundaries are coalesced) | `main.c:2338-2377` |
| **G8** | **not guaranteed**: a commit after the last `ks_field` before a power cut; a card that does not recover (`wt_failures` > 0 and nothing but the status line says so, ADR-0059 A3-W3); a track still in the buffer (G1) | — |

The design of S6 must produce the same device writes (LBA, count, bytes, order) at the same boundaries, which a host differential test can show rather than argue (S11).

---

## S5 — How long the bus is held by a swap today, and after

During the whole swap no machine step runs; `hal_wait_cb` (audio producer + UART decode, `main.c:350-354`, wired to the SD driver at `:794`) runs inside every SD wait, so audio is fed from the ring (which is not refilled) and the input path keeps decoding into the queue (ADR-0068 D4's capacity arithmetic assumes exactly this stop).

| step | cost | source |
|---|---|---|
| eject (decode ≤ one track) | µs [inferred] | `am_drive.c:1056-1068` |
| write-through of what the eject decoded: one comparison (about 1 ms of memcmp over 880 KB) + one run write | **~2.7 ms** per commit (later commits 2,677–2,727 µs); the **first** commit after idle 181–333 ms (the card's first program cycle) | `main.c:1587`; `PLATFORM_INPUT_MILESTONE_STATE.md:235-236`; `R0482_Write_Through_Cost.md:59` (Gate 5 block) |
| load | **811,242 µs** (R0463's board session; the read path is unchanged by R0466 [inferred]); the unit's own bound is 5 s | `releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md:31`; ADR-0068 D4 |
| insert (FNV over 901,120 B) | **3,605 µs** on the Pi | `gate4_board_sitting.md:51` |
| `ks_write_through_arm` (byte loop over 901,120 B) | ~1–4 ms [inferred, not measured] | `main.c:1621-1629` |
| `gov_prime()` | the stop's wall time is discarded: no catch-up sprint (a stop ≥ one field re-anchors, ADR-0059 A3.2 (4)) | `main.c:2514` |
| **after** | the audio queue refills at ±2 % for about 2 s: the pitch is low by up to 2 % (ADR-0059 A2-W3, C-SW2); the display shows the last frame [inferred] | `0059:1416` |

**Total ≈ 0.82 s of held bus, 0.83–1.2 s when a pending track needs the first-commit program cycle [inferred]**; no machine time passes, so the guest sees the eject and the insert at one instant. **The design of S6 does not change this**: on one core the load cannot overlap the bus, and the storage unit holds one loaded-file record (S6.4), so the order eject → write → load → insert is forced. Shortening the stop means slicing the load across boundaries with the old image still inserted, which needs the storage unit to hold two files: *Components on Cores*' (S6.6, R-IC-DISKSTOP).

---

## S6 — The minimal design

### S6.1 Shapes compared

| shape | what | verdict |
|---|---|---|
| **P1 mirror** | the **machine half** runs at the boundary: if `generation` moved, it compares live `bytes` against a **mirror** (today's shadow, relabelled: "what has been published"), copies each changed sector into the mirror and bumps that sector's `pub_gen`; the **host half** writes sectors whose `pub_gen` differs from its own `card_gen`, **from the mirror**, by the unchanged `am_storage_write_sectors` over a view whose `bytes` is the mirror | **recommended** |
| P2 the write tap | publish the drive's `(offset, 512 bytes)` stream (`am_drive.c:411-415`), the literal reading of ADR-0063 D3 | rejected: the tap is process-wide and single-owner (the attached line owns it in the hash image and the exporter: a chain is a **machine change**); ADR-0059 A2.3 (2)/(3) ratified "nothing in `src/machine/` changes" and "comparison, not notification" (and `main.c:1575-1579` records the rejected commit-record sketch as a §6.3 surface change); a bounded stream overflows when the card fails for a second (500 sectors) and then needs P1's comparison as the fallback |
| P3 dirty bitmap by the tap | as P2, bits instead of a stream | rejected, same reasons; would remove the memcmp (~1 ms per commit): an optimisation for R-DN6, not for independence |
| P4 FIFO of sector snapshots | a bounded queue of (sector, 512 B) | rejected: needs an overflow rule (a full queue cannot wait or drop); P1's mirror **is** the unbounded-by-construction form (one slot per sector, latest wins), with no extra memory |
| P5 leave inline, annotate | keep `ks_write_through` reading live bytes, whitelist the reads in the check | rejected: R0524's T0 reasoning: a whitelist of the very accesses F9 names passes the check without separating anything |

P1 is the **ratified** architecture (A2.3 (3): comparison against a shadow when `generation` moves) with one change of *direction*: the card is written from the published copy, not from the live medium. It adds **no memory** (the shadow exists: 880 KB), changes no machine file, and costs the same comparison and the same copies as today (the shadow update moves from after the write to before it).

### S6.2 Ownership, one writer per word (R0524's rule)

`am_disk_io_t` (a HAL unit in `src/hal/`, portable like `am_input_port.c`; the card side injected as the same two operations the board already has — write sectors by LBA, load a named image — so a host test supplies a fake device, as R0463/R0466/R0480's tests do):

| member | owner | note |
|---|---|---|
| `mirror[901120]` | **machine** (written at publication only) | read by the host half |
| `pub_gen[1760]` | **machine** | bumped when a sector is published |
| `armed`, `pub_mark` (the `generation` last published), `boundaries` (a count the machine half increments per field boundary) | **machine** | `boundaries` replaces O3's `timing.frame` |
| `card_gen[1760]` | **host** | set to `pub_gen[s]` when the sector reached the card |
| `retry`, the counters (`commits`, `sectors`, `failures`, `max/first/last_stop_us`, `long_stops`) | **host** | today's `g_wt_*` |
| the card operations and their context | host (wired once) | |
| the buffer the load fills | **lent** by the machine half at the eject, **returned** at the insert (S6.3) | the one place ownership moves |

*Pending* = `pub_gen[s] != card_gen[s]`: derived, **no word has two writers** (today's `g_wt_generation`, `g_wt_retry` and shadow are written by one function that is both halves). The scan of 1,760 pairs runs only when something is pending [inferred: ~2 µs]. On one core the mirror's bytes cannot tear (publish and persist are called in sequence by the driver); across cores the mirror needs a seqlock or per-sector epoch — **R-IC-DISKCORE**, owner *Components on Cores* (the analogue of R-IC-PORTCORE).

### S6.3 The boundary, in `ks_field`'s existing order

port boundary (tick, hook, events, recovery, /KBRST) → **swap** (if requested) → **publish** (machine half) → **persist** (host half). Same position as today's `ks_disk_swap` and `ks_write_through` (`main.c:2597-2620`), so G2's "within one field" and the case-(a) behaviour (C-0069-FLD) are unchanged. The driver (`ks_field`) sequences the halves; neither half calls the other (the schedule is the barrier's, L2). The exchange between them is two named things at one place: **publish** (machine → host: the mirror and `pub_gen`) and **lend/return** (the medium buffer around a swap).

The swap, as a sequence of alternating calls (each half touching only its own state):

1. (machine) request taken from `am_disk_select_take`; `am_machine_disk_eject` — decodes the pending track; the buffer is **lent** to the host half;
2. (machine) **publish** — the eject's decode reaches the mirror;
3. (host) **persist** — all pending to the card; if any remain (`retry`), the swap is **refused**; (machine) re-insert the outgoing diskette: ADR-0059 A3.2 (6), unchanged;
4. (host) **load** the named image into the lent buffer; on failure, today's outcome: the drive is left **empty** (`main.c:2481-2494`);
5. (machine) insert; on success **return** the buffer, re-seed the mirror from it (today's arm), set `pub_mark`; `gov_prime`.

### S6.4 Why a second buffer is not in this design (a finding that differs from R0523's sizing text)

R0523 §5 sized "the swap's load into a **second buffer**, inserted at a boundary". Weighed:

- **What a second buffer would buy on one core**: a failed load could leave the outgoing diskette inserted instead of the drive empty (a change of a failure outcome R0479 chose deliberately, `main.c:2481-2494`: "left EMPTY rather than holding a zeroed image"), and ownership that is static (host: spare, bus: inserted) instead of lent. It would **not** shorten the stop: with the old image inserted the machine cannot run during the load (one core), and the swap's order cannot change.
- **What forbids loading before the eject**: `am_storage_load` keeps **one** loaded-file record `g` (`am_storage_rpi4.c:66-123`: `sectors[]`, `n_sectors`, `loaded`, `mark`, the FAT mount and file object). A load of the incoming image replaces the whitelist of the outgoing one, so the outgoing image's last sectors (decoded **at the eject**) could no longer be written. The ratified order eject → write → load → insert (ADR-0059 A2.3 (6), A3.2 (6); ADR-0061 D6) is therefore forced by the storage unit, with or without a second buffer. A second buffer plus two records would be a storage-unit change (ADR-0059's surface) whose only payoff is an overlapped load — *Components on Cores*.
- **Cost**: +880 KB `.bss` and a second view; the failure-path change would make R0525 a change of *what the board does*, not only of who touches what.

Recommendation: **one buffer, lent and returned** (S6.3); the second buffer, the two-record storage unit and a load sliced across boundaries (so the machine keeps running at ~1 field per cluster) are registered together as **R-IC-DISKSTOP / R-IC-DISKCORE** for *Components on Cores*, where an overlapped load pays. If Francesco prefers the second buffer now, S6.3 step 4 changes to "load into the spare, then eject" and the failure outcome changes: the amendment's Alternatives and Decisions carry it as the one choice that is his.

### S6.5 Persistence is preserved: G1–G8 against the design

| | in the design | why equal |
|---|---|---|
| G1 | unchanged (nothing in `src/machine/` or the commit point changes) | |
| G2 | publish and persist run last in `ks_field`, as `ks_write_through` does; on one core persist follows publish in the same call | same boundary, same field |
| G3 | the host half's `retry` and a cadence keyed on `boundaries` (50) | same period; O3 removed; `timing.frame` rewinds at /KBRST, a boundary count does not (the cadence is "about once a second", not an Amiga-time quantity) |
| G4 | steps 1–3 | same order, same refusal and re-insert |
| G5 | the publish step's comparison is today's `ks_sector_differs` over (mirror, live) | same predicate |
| G6 | `am_storage_write_sectors` unchanged; its view's `bytes` is the mirror | same whitelist, same LBAs |
| G7 | the host half scans sector indices ascending and groups contiguous runs as today | same runs, same order; **byte-identical device writes** because the mirror holds the boundary's content and nothing runs between publish and persist (one core) |
| G8 | stated in the amendment as the normative guarantee (it is not stated in any ADR as one text today) | |

A card failure never loses a sector: its `pub_gen` stays ahead of `card_gen`, it is retried, and a sector the guest rewrites while pending is simply republished (latest wins), so no state exists that the live medium cannot regenerate. **No queue exists, so there is no overflow, no wait and no drop** (the failure mode P2/P4 would need a rule for).

### S6.6 What the one-core design leaves for *Components on Cores* (registered, not built)

The mirror's words need a seqlock/epoch across cores; the swap's load needs a second buffer and a two-file storage unit to overlap the bus; presentation of a swap's progress is a host matter. Owner *Components on Cores*; trigger: its Gate 0 (R-IC-DISKCORE, R-IC-DISKSTOP).

---

## S7 — R-0069-M2 in both exporter builds

**The fix** (scratch patch `docs/gate0_scratch/rx_m2.patch`, 8 lines added and 6 replaced in `refexport.c`): `rx_state_t` gains `am_disk_medium_t *inserted` (NULL, `&medium` or `&medium2`), set by the successful power-on insert (`:413`) and by a successful script insert, cleared by eject; a script insert loads into the **spare** (`inserted == &medium2 ? &medium : &medium2`; with nothing inserted or `medium` inserted it is `medium2`, exactly as today), then ejects, then inserts the spare. A failed read now touches nothing the machine holds. The eject-before-load alternative (the literal reading of R0508's `export_format.md:66`, "ejects first") is **rejected**: it makes a REFUSED insert change machine state (an empty drive), and today's REFUSED means "nothing changed".

**What I found out, not guessed (X1–X6, `m2_results.txt`):**

| run | result |
|---|---|
| **X1** T7(b): `new_orig` and `new_fix`, `--adf State of the Art … --fields 60 --script t7b_script.txt --barriers --barrier-groups` | AMBAR2 `3797d441e27a5c7f…` and manifest `ef63c0d64f8599bb…` **equal to the pins in `test_board_hash.c:262-266`** for both (the script's insert goes to `medium2` with `medium` inserted: the fix routes it identically) |
| **X2** R0520's T8 script (synthetic image, no ROM; insert at 4:10, eject at 6), both builds | manifests identical (Reference and new) and AMBAR2 identical |
| **X3** `two`: Wb13_1, then a second **full** insert (synthetic) at 20:0, 600 fields, ROM, both builds | manifests, barriers (187,200) identical: defect (a) is **latent** when no track is pending at the second insert, which is every script in the tree |
| **X4** `short`: Wb13_1, then a **4,096-byte** file at 20:0 | E lines and the exporter's log **identical** (REFUSED, "cannot read") — but the unfixed run **diverges from barrier 59,701 (frame 191, vpos 109)** and in the manifest from field 235: the stray overwrite corrupts the inserted Workbench's boot block and Kickstart reads it; **the fixed run's F lines (frames, audio, samples, lines) are identical to a script with the first insert alone**, in both builds. Defect (b) is a **silent** corruption, visible only to a guest that reads |
| **X5** an oversize file (901,121 B) as a script insert | **accepted** (`E … applied`): `load_file`'s `fread(…, cap)` reads 901,120 and `got == cap`; the board refuses any size ≠ 901,120 (`am_storage_rpi4.c:817-820`). A separate defect (**R-IC-ADFSIZE**, S7.2) |
| **X6** golden `state_of_the_art`, 12,800 fields, the acceptance run's command line, fixed exporter | Reference build and new build: **12,800 F lines identical to the golden**; the whole Reference manifest minus its `machine` and `title` lines identical |

**Consequences, from the tree's inventory (S1.3) and X1–X6:** (1) **no golden and no frozen test changes**: the three golden manifests have 0 `E` lines and the acceptance run passes no script; the initial `--adf` insert (`:413`) is not touched; X6 shows SotA reproduced byte for byte (the other two titles do not reach the changed code); (2) **T7(b)'s pins stand** (X1); (3) R0520 T8, R0521 T6, R0508's parse tests are unchanged in output (X2 for T8; the others insert once); (4) **only scripts with a second insert after a guest write (a) or a failing insert whose target is inserted (b) change, and they change to the correct behaviour**: no such script exists in the tree and no board capture contains one (the hash image refuses the swap); (5) `check_board_hash.sh:292` still finds `am_machine_disk_insert(&s->m, &s->medium)` in `rx_run`.

### S7.1 What the fix does not do

It does not make defect (a) *observable* in a test: that needs a guest that writes the disk before a second insert. Gate 3's test constructs it at the machine layer: write a track through the drive's own entry points (as `tests/machine/test_disk_drive.c` does), then run the exporter's insert sequence through a small testable function (`rx_disk_insert`, factored out of `apply_event` as a refactor-free move), and assert the pending track decodes into the **outgoing** buffer and the incoming buffer's bytes equal the file.

### S7.2 R-IC-ADFSIZE (new, X5)

The exporter accepts a file larger than 901,120 bytes (silently truncated) in both `--adf` and a script insert, and the research drivers likewise (`fread` of exactly `sizeof`); the board refuses it. It matters to R-0070-SWAP (the domains of "a medium" must agree before a board swap is replayed). A one-line change in `load_file` (read one byte more, refuse). **Not bundled**: under §28.3 and Francesco's standing instruction (every change that meets a criterion gets its own release) it is registered with owner = R-0070-SWAP's release; trigger: a script or `--adf` with a file of another size, or that release.

---

## S8 — C-0068-RPO classified; R-IC-QUIET resolved

### S8.1 C-0068-RPO

`rpo_disk_drain_cb` (`main.c:582-589`) exists only in non-Kickstart, non-profile images (`#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)`, opened `:368`, closed `:591`): the R-PO measurement stage (`main.c:3762-3797`), **not** the Kickstart bench or hash images. It is called from the runners' drain every 32 steps (`guest.c:408-409, 530-531, 642-643`), inserting the zero-filled static `g_rpo_medium` once per measured run because each run re-composes the machine (`am_machine_init` empties the drive; `main.c:548-575`). Those runners have **no line watch and no barrier** (ADR-0068 D5: "the RAM-guest runners keep `last_frame`") and no host half (no SD, no storage unit, no load). The insert is a machine-facing call made by the **driver** at a step boundary that is not a line boundary, on a machine that runs a RAM guest which never touches the drive (the RTF-3 reading is the drive **tick's** cost, ADR-0061 D4.6).

**Classification:** an *instrument's setup by a driver that has no barrier*: outside §17.3's schedule by construction (there is no barrier to be at), not an observation by any component, no hash and no host half. It closes as a **named, self-expiring exception in `check_component_observation.sh` (E-RPO)**, as R0524's exceptions are (the check fails if the function disappears or changes), with the departure from ADR-0063 D1 (5) recorded in the amendment. **No image changes** (no useless images): the Kickstart images do not contain it. Reopening trigger (restated): a release that gives the R-PO runners a line watch (then the insert moves to a boundary), or changes those images' disk use.

### S8.2 R-IC-QUIET

`ks_quiet` (`main.c:1549-1561`) is the view's `quiet` callback (`:1790`), consumed only by `am_storage_status` (`am_storage_rpi4.c:890-905`) and the unit's periodic write-back, neither of which the board calls (S1.2; retired by R0482, ADR-0059 A3.2 (5)); `grep` over `src tools include` finds no other caller. **Resolution:** the board stops binding it — `ks_quiet`, `quiet`, `quiet_ctx` and the view's **live `generation` pointer** (`:1789`) are removed from the board's wiring, because a bound callback that reads the drive and controller is itself a live read (O7) that would run if any future caller appeared. The storage unit keeps `am_storage_status`/`writeback` (host-tested, "unreached from here", ADR-0059 A3.2 (5)) and its tests bind their own `quiet`; the unit is **NULL-safe** for both fields (`am_storage_rpi4.c:864, 894, 1040`). `am_machine_disk_writes_quiet` stays a tested machine API.

---

## S9 — R-0070-SWAP: what a swap needs to be comparable, and where it belongs

What ADR-0070's comparison needs, from `tools/board_compare.sh`, `am_input_record.{h,c}` and `board_hash.c` (read):

1. **The swap must run in the hash image.** Today the gesture is refused there (`main.c:2600-2607`; `check_board_hash.sh (7)`), and the swap stop adds a 0.8 s wait to ADR-0070 D4's TX/buffer analysis.
2. **The swap's medium provenance, per swap.** `board_compare.sh:84-86` checks one `[BM] medium_id=` against `oracle fnv ADF`. A swap needs a `[BM]`-like line **per insert** (`am_inrec_bm_format` exists) and a host rule for resolving it: the host holds pristine copies; the card's files are **modified by write-through during the sitting**, so a diskette the guest wrote and swapped back in has an identity the host cannot reproduce — the tool must find the host file whose FNV equals the id (a directory option) and **stop** (like `[BK]`) when none matches.
3. **The disk events in the record.** `am_input_record.h:30-32, 51-52` already name `AM_INREC_DISK_INSERT` (a/b = `medium_id`) and `AM_INREC_DISK_EJECT`, folded by `am_inrec_fold` (`am_input_record.c:56-57`), but `am_inrec_in_domain` returns 0 for them ("no board producer", `:137`) and nothing on the board emits them. The `[BI]` lines are the replay script (ADR-0070 D4): a swap's two events at one boundary key (`F:L disk eject`, `F:L disk insert <name>`), the name resolved by item 2.
4. **The order against /KBRST.** The exporter applies disk events in the events block, **before** /KBRST (`refexport.c:442-475`); the board's disk change follows /KBRST (`main.c:2575-2610`; ratified in ADR-0063 D1 (5), `0063:92`: "followed by the reset and the disk change in that order"). They agree except when a swap and a /KBRST fall on **one boundary** (rare; each needs its own gesture in one field). Either amend ADR-0063 D1 (5) and ADR-0068 D6 (an ordering change), or — recommended — a **coincidence rule in the tool** (`[BK]`-style stop, R-0070-KV's pattern).
5. **Domains**: R-IC-ADFSIZE (S7.2).
6. **A sitting that does it** (a second disk, no write to the first, a gesture).

**Placement.** R-0070-SWAP's trigger was "a title that needs a second disk, or R-0069-M2's release" — **R0525 is R-0069-M2's release, so the trigger fires here**, and this Gate 0 dispositions it. Items 1–6 are a change of the **comparison method** (an ADR-0070 amendment: D1, D4, D6, D9), the shared record unit, `tools/board_compare.sh`, the exporter's name resolution and the hash image: a **different creation criterion** from R0525's (§28.3: "new acceptance tests", "an architectural decision modifies existing boundaries"). Bundling it would also make R0525's sitting wait on a tool the disk path itself does not need: the machine-facing calls of the swap (eject, insert) are **identical** before and after R0525, so what a comparison would test there is already guaranteed by construction; what R0525 changes (who reads the medium, where the card is written from) is **not in the hash** and a comparison cannot see it (S11). **Recommendation: R-0070-SWAP stays a residual, owner and trigger restated: a successor release of the milestone (own number when opened) before the first sitting that wants a swap compared; R0525's sitting does not wait for it.** The design of S6 leaves the board ready for it (the machine half is the one place that calls eject/insert, so it is also the one place that would emit the record).

---

## S10 — Is a new ADR owed? Its form, its positions, its outline

**Owed: yes.** The release changes a **HAL boundary** (a new unit; the card is written from a published copy; the medium buffer's ownership rule; the swap as alternating calls), which Manifest §6.3 reserves to an approved decision, and it amends ratified clauses (below). **Form:** R0523 expected a new ADR; the test R0524 applied — *no new observation, no new timing* — is met by P1 (same events, same boundaries, same device writes, same swap order and outcomes: S6.5), so the proportionate vehicle is **ADR-0068 Amendment A2** (ADR-0068 D7's first bullet, *"Disk-image I/O stays inline … Detaching it is Independent Components' work"*, `0068:478`, names this release; A1 is the precedent). A **numbered ADR-0071** instead is warranted if Gate 2 judges the persistence statement (G1–G8) a new normative commitment, or if Francesco chooses the second buffer (a changed failure outcome) or a sliced load (changed timing); the outline below carries over unchanged. **Escalation: none** — the pattern is R0524's (host/machine partition, one hand-off, owner tags, check rows), no new CPU or machine state, `src/machine/` untouched; Sonnet for Gates 2–3 with the **independent blind Gate 2** Francesco's standing rule requires (`aminds-independent-adr-review-before-gate2`). The persistence requirement is non-negotiable, so Gate 3's differential harness (S11) is the instrument, not Gate 2's argument.

**Clauses it amends (inline, annotated, at ratification):** ADR-0068 **D7** bullets 1 (disk I/O inline) and 4 (the drain insert) and **D5**'s "then the disk change and the write-through, unchanged"; ADR-0063 **D3** (`0063:122`: the "published medium write stream" is realised as `(generation, bytes)` at the barrier, per ADR-0059 A2.3 (3)); ADR-0061 **D6**'s invariant row (`0061:834`: the exclusive-writer rule's host exception named: the pre-insert load into a buffer the machine does not hold, for both drivers); ADR-0059 **A2.3 (3)** (the shadow's role: published-mirror) and **A3.2 (1)** (the write source) — A2.3 (1), (2), (6) and A3.2 (5), (6) restated unchanged; ADR-0069 **D4**'s "R-0069-M2 … not corrected here" and its Register row; ADR-0070 **D1** unchanged (the swap refusal in the hash image stands).

**Positions the amendment starts from (P1–P10):**

1. **P1 partition by phase.** The inserted medium is bus-owned (the decoder writes mid-line; the machine half reads at the boundary); the host half **never names it**. Between eject and insert the buffer is lent to the host half (load); the exclusive-writer rule gains its host exception in writing (ADR-0061 D6).
2. **P2 publication** = the mirror and `pub_gen`/`card_gen` (S6.2); one writer per word.
3. **P3 the boundary order** = today's: port boundary → swap → publish → persist, last in `ks_field`; the driver sequences, neither half calls the other.
4. **P4 the swap** = S6.3's five steps, G4's refusal and today's failure outcomes kept; the second buffer is an alternative (S6.4).
5. **P5 persistence** stated once as normative text, G1–G8 (S4); the amendment restates ADR-0059 A2.3/A3.2 as unchanged.
6. **P6 the exporter** (R-0069-M2): the rule of P1 applied to the exporter's host half — a script insert loads into the buffer the machine does not hold; a refused insert changes nothing (S7); both builds.
7. **P7 R-IC-QUIET**: unbind `ks_quiet` and the live `generation` pointer (S8.2).
8. **P8 C-0068-RPO**: classified (S8.1); E-RPO in the check.
9. **P9 checks**: `check_component_observation.sh` gains rows — the disk host half (R1 reach: no `am_machine_*`, `g_machine`, `g_disk_medium`, `->medium`), the machine half (no host member, no host function), the board's access to the unit (R8-style), the exporter's disk host half (`load_file` and the insert case: loads only into the spare), E-RPO (R5) and E-STATUS-GEN (`guest.c:1141-1143`, owner R0528); the five guard assertions of S1.4 amended where they live; R-IC-OBS-X re-read for disk (S13).
10. **P10 registered, not built**: R-IC-DISKCORE, R-IC-DISKSTOP, R-IC-ADFSIZE, R-0070-SWAP restated.

**Draft outline:** Status (proposed; ratification Francesco's, §6.3) · Context (facts: S1–S5, the single storage record, the ratified A2.3/A3.2 mechanism) · Decision D1–D8 (ownership by phase; publication; boundary order; the swap; the persistence guarantee; the exporter; R-IC-QUIET and C-0068-RPO; checks and tests) · What does not change (stated, with S6.5's table and the differential harness as the evidence) · Amends (inline annotations) · Alternatives (P2–P5, the second buffer, a sliced load, sub-structs/TU split as in A1) · Consequences (guards amended; one new check; board image changes by a unit's worth; cost ≈ 0; the swap's stop unchanged, disclosed) · Register (R-IC-DISKCORE, R-IC-DISKSTOP, R-IC-ADFSIZE, R-0070-SWAP, A-0068-AUDIT's disk part, C-0068-RPO and R-IC-QUIET closed) · Decisions for Francesco (the second buffer; the stop kept inline).

---

## S11 — The evidence that stands in for the blind Oracle

The Oracle (§17.8) cannot see this release: the three titles' manifests have no disk event, the acceptance run passes no script, the initial insert (`refexport.c:413`) is untouched, `src/machine/` is untouched, and the barrier hash excludes `generation` and covers the medium by identity and the decoded-write stream (S1.1). It runs anyway as the standing check and **cannot move**. What substitutes:

1. **A differential persistence harness** (Gate 3, `releases/R0525_Disk_Image_IO/tests/host/`): HEAD's `ks_write_through`/swap logic (extracted verbatim, as R0524 extracted its port) against the new unit, on **one fake card with fault injection**, over random schedules of guest commits (edits to the medium and `generation` moving as the decoder moves it, including rewrites of identical content), boundaries, card failures of random runs, swaps with refused and failed loads, and a **power cut at every boundary**. Asserted: the sequence of device writes `(LBA, count, bytes)` identical; the card image identical at every boundary; the swap's refusal and outcomes identical; after any cut, the card equals the medium as of a boundary that is not later than the cut (G7's prefix property); at quiescence the card equals the medium. Mutation-tested: seeded wrong variants (write from live bytes after a rewrite, drop a retry, publish before the eject's decode, advance `card_gen` on failure) must fail.
2. The storage unit's host tests **unedited** and passing: `test_storage_rpi4` (R0463), `test_storage_runs` (R0466), `test_writeback_span` (R0480), `test_write_sectors` (R0482).
3. The five guard assertions of S1.4, amended where they live (R0524's precedent), and `check_component_observation.sh`'s new rows with their mutation runner.
4. **Exporter:** X1–X6 re-run as tests against the committed fix (T7(b)'s pins; a ROM-based test of defect (b) gated on the files' presence as R0522's tests are; a machine-layer test of defect (a), S7.1); R0520 T8, R0521 T6 unedited.
5. `verify`; both board images 40/0; the Oracle at ε = 0 on the three titles and two runs identical at every barrier (null by construction, run as the standing constraint).
6. **The board sitting** (S12): the only evidence for the SD card, the real write path, the real swap and a real power cycle — which no host test can give.

Disclosed limit: a **card failure has never been exercised on the board** (`wt_failures=0` in every recorded sitting); the retry path is host-tested with injected failures only.

---

## S12 — The sitting R0525 owes, and its cost

**Why it is owed.** R0524's board comparison (R-0524-BOARD) was deferred to R0525's sitting; R0525 changes the board's disk path, which the Oracle and the hash cannot see (S11 6). One sitting serves both, as R0522's did (two kernels from one clean commit, one capture each).

**Part A — the comparison (R-0524-BOARD; R0525's hash image).** Kernel `r0525-hash` (banner `board-hash=on id=<commit>`, no `-dirty`), Bubble Bobble as `/aminds/disks/joy.adf`, keyboard and joystick as in R0522's step 4, **shorter**: R-0068-BOARD's criterion is at least 3,000 fields (one minute) before any `[BK]`, with keyboard and joystick events and one /KBRST. Gesture list, as in `NEXT_BENCH_SITTING.md` §00000 step 4: at the title press **1**; unplug the keyboard, plug the joystick, play about one minute; unplug the joystick, plug the keyboard, **Ctrl + Left-Windows + Right-Windows** (Ctrl-Amiga-Amiga; or Menu if there is no right Windows key); press **1** again; plug the joystick, play about one more minute; stop the capture, power off. **Do not change disk** (the hash image refuses). The disk is already on the host (`~/Amiga_Floppy/Bubble Bobble.adf`, sha256 `782971fe…`, `medium_id` `19ccdbd06cf7339f`, `gate4_board_sitting.md:6-8`); the comparison exporter and oracle are those of the same commit, kept in `build-r0525-cmp/`. The result is `tools/board_compare.sh CAPTURE ROM ADF` printing `PASS over n fields` (n ≥ 3,000) with `bi`, `in_refused`, `bh_waits`, `bh_drops` as R0522 read them (all 0). **This part is R0524's row; R0525's own change does not alter what the hash image computes** (Bubble Bobble writes nothing: `gen=0`), so a PASS here is not evidence for the disk path and the document says so.

**Part B — the disk path on the bench image (R0525's acceptance on the board).** Kernel `r0525-bench` (the same commit), the same wiring (keyboard only). Power, grounds, preconditions, as R0522 §00000 (**Pico GP0, pin 1 → Pi GPIO15, pin 10; common grounds Pico pin 3, Pi pin 6 and the adapter's ground; the adapter's RX wire on Pi GPIO14, pin 8; Pico with the normal firmware `build-rp2040/aminds_kbd.uf2` (`b7de1f53…`); the Pi from its own supply, the Pico from the Pi**; capture `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0525_bench.txt`). **Precondition without which nothing here exists: at least two ADFs in `/aminds/disks/` on the card, the first an AmigaDOS diskette the guest can write.** The gesture for the swap is **Ctrl + Left-Amiga + Left-Alt** (`am_disk_select.h`; on the PC keyboard Ctrl + Left-Windows + Left-Alt [inferred]) — the *next* diskette in the catalogue.

Sequence (the guest-write source is the keyboard-only Shell `makedir` of R0482's and R0484's sittings, `PLATFORM_INPUT_MILESTONE_STATE.md:241-242`): (1) boot disk 1; write an entry A (`makedir`); wait until the status line's `wt_commits` has risen and **5 s** pass; (2) swap to the next diskette; read the swap's lines and the `storage: loaded … stop=…us` line; (3) press the gesture until **disk 1 is back** (it is reloaded **from the card**); `dir` shows entry A — *the write-through before a swap, and the swap's eject-decode, reached the card*; (4) write an entry B on disk 1; wait 5 s after the last `wt_commits` change; (5) **power off**, power on with disk 1, `dir` shows A and B — *it survives a power cycle*. The other diskette's file is not written by this sequence (a demo disk takes no writes), so a swap that wrote into the wrong file would show as a damaged disk 1 or a demo that no longer boots, which the same sequence also looks at (swap once more to it). Captured: `wt_commits`, `wt_sectors`, `wt_failures` (**0**), `wt_max_stop_us`, `wt_first_stop_us`, `wt_long_stops`, the swap lines.

**Cost on the board.** On the host [inferred, to be measured at Gate 4 as R0524 did]: a boundary with nothing to publish adds one read of `generation` and a counter (R0524: +0.15 ns); a commit adds nothing (the shadow update moves before the write). On the board the cost is **read from Part B's own counters**, not from separate cost runs (no useless runs): `wt_max_stop_us` and the later commits' stops against R0482's 2,677–2,727 µs (the first commit's 181–333 ms is the card's), the swap's `stop=` against R0463's 811 ms, and `ratio` (R-DN6 is open: the board does not hold 100 % in play; a change in `ratio` between commits would be noise against R0460's 6.3 % image-level variance and is stated with it).

**If Part A diverges:** R0524 is reopened by a corrective release (A1's Register, R-0524-BOARD); R0525's freeze waits only if the divergence names the disk path. **If Part B shows a persistence failure:** R0525 does not freeze. **If the sitting is not held:** R-0524-BOARD stays OPEN and is carried in every summary until Francesco holds one or releases the row; it is never closed by lapse. **Sitting length** [inferred]: about 8 minutes of play in Part A plus about 10 in Part B, two kernel copies and four power cycles.

---

## S13 — Register effects (owner, trigger)

| row | action |
|---|---|
| **A-0068-AUDIT** (disk part) | does not pass today (S3); passes at R0525's freeze if the check holds; trigger consumed; the status line's `gen=` (O9) goes to R0528 as **E-STATUS-GEN** |
| **C-0068-RPO** | classified (S8.1); closes at R0525's freeze with E-RPO; reopening trigger restated |
| **R-IC-QUIET** | resolved at Gate 3 (S8.2) |
| **R-0069-M2** | fixed in both builds at Gate 3 (S7); closes at the freeze |
| **R-0070-SWAP** | trigger fired here and dispositioned: **stays residual**, owner the milestone (successor release when opened), trigger restated (S9) |
| **R-0524-BOARD** | carried into R0525's sitting, Part A (S12) |
| **R-IC-ORACLE** | trigger reached (R0525's Gate 4): the Oracle's blindness to disk recorded, the stand-ins in S11; the row stays with the milestone |
| **R-IC-OBS-X** | re-read for disk, per its trigger: (a) the host half's call into `am_storage_*` passes the **mirror** as the view, so state reached through that call is no longer live (restated, not a new rule); (g) the exporter's `rx_run`-inline script loader is not the disk path (restated); (h) the board's reads at the status line: `guest.c:1141-1143` named, E-STATUS-GEN, owner R0528 |
| **R-IC-DISKCORE** (new) | the mirror's words need a seqlock/epoch across cores; owner *Components on Cores*; trigger its Gate 0 |
| **R-IC-DISKSTOP** (new) | the swap's ~0.82 s stop stays (second buffer, two-file storage unit, load sliced across boundaries); owner *Components on Cores*; trigger its Gate 0, or a sitting that judges the stop unacceptable (ADR-0059 A2-W3's trigger) |
| **R-IC-ADFSIZE** (new) | the exporters accept an oversize image, the board refuses (S7.2); owner R-0070-SWAP's release; trigger: a script or `--adf` of another size, or that release |
| **E-IC-CITE** | `refexport.c:215-216` → `257-258` confirmed again (S2.2); the ADR text stays as ratified |

## S14 — Limits and inferences

- **Not measured:** the arm's byte loop (~1–4 ms), the boundary cost of the new step, the swap's write-through remainder on the board (no figure recorded; ADR-0068 D4 says so), the first-commit cost applying to a swap's write. The 811 ms load is R0463's, not re-measured; ADR-0068 D4 uses it too.
- **The status line's `drive.*` and `chipset.dsk_*` reads** (`guest.c:1128-1140`) were dispositioned with the status line (R0528), not swept as disk-state reads of this component.
- **`tools/research/*`** were swept for medium use only (S1.1); they are not components.
- **No board run, host build of the new unit, test or acceptance run** was made (research only); the experiment is the scratch exporter's, against R0524's libraries. The four R0517 acceptance runs were not repeated.
- The statement that a second buffer buys nothing on one core rests on `am_storage_rpi4.c:66-123` (one record `g`) and `:803-825` (a load replaces it); it was read, not run.
- Hardware facts (RP2040/Pi wiring, gestures) are quoted from `NEXT_BENCH_SITTING.md` §00000 and `am_disk_select.h`; the **PC-key names** of the swap gesture are inferred from the Ctrl-Amiga-Amiga mapping there.
