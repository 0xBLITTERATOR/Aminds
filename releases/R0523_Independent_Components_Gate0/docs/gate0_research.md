# R0523 Gate 0 research record — Independent Components

Model in force for this step: **Sonnet** (Gate Model Policy default). Research only: no `src/`, `tools/`, `tests/`, ADR, Manifest or Roadmap edit; nothing committed; `reference/` untouched; no Kickstart ROM or ADF byte read. Date 2026-10-04, tree at `12a5ac49`.

Every `file:line` below was read in this session against the tree named above. Inferences are marked **[inferred]**. Where a ratified text's own citation no longer matches the code, the code is cited and the drift is listed in S7.

**What "completeness" means for this milestone.** `GATE0_RESEARCH_PROTOCOL.md`'s families are written for hardware ground truth (an AHRM node corpus). This milestone's ground truth is the tree, so its two disciplines are transposed (A-i, A-ii): *a search of every reader of machine state across the whole of `src/hal`, `src/hal/rpi4`, `tools/refexport` and `src/machine`'s two detached units — never filtered by presumed relevance — with a disposition per hit*; and *the authority of each source weighed* (a ratified ADR or the Manifest outranks a code comment; the code outranks an ADR's line citation). Searches ran with `LC_ALL=C /bin/grep` (the protocol's A-iv-bis).

## S1 — The sweeps and their dispositions

### S1.1 Direct reads of machine state from the HAL and the exporter

Pattern: `(g_machine|m|machine|s->m)(.|->)(timing|chipset|cpu|drive|denise|paula|bus|memory)` over `src/hal/*.c`, `src/hal/rpi4/*.c`, `tools/refexport/*.c`, comment lines excluded: **120 lines** (`guest.c` 79, `main.c` 36, `refexport.c` 5; `src/hal/am_input_*.c` 0).

| lines | what | disposition |
|---|---|---|
| `guest.c:139-690` (the RAM-guest runners: `cpu.stopped`, `cpu.pc`, `cpu.d[0]`, `timing.cck`, `timing.frame`) | the measurement drivers' own loop control and result printing | **driver, not a component**: the loop that steps the machine reading its own beam between steps (an R-PO instrument, compiled out of the Kickstart image, `main.c:368`) |
| `guest.c:837-923`, `1013-1036`, `1156` (Kickstart loop: `memory`, `cpu.pc`, `timing.cck/frame`, `mark_cck` rewind guard) | loop control, banner, halt messages | **driver** |
| `guest.c:944-958` (`am_line_watch_step`, `on_field`, `on_boundary`) | the boundary dispatch, ADR-0068 D5 | **the barrier's own step boundary** — machine-facing, allowed by §17.3 |
| `guest.c:950` (`timing.vpos` into `g_ks_key_line`) | hash image's boundary key | boundary read, hash image only |
| `guest.c:877`, `1045` (`am_cia_port_a_pin(&m->chipset.cia_a, 1)`) | the LED, after **every** step | **OUTSIDE (a)–(d)** — F7 |
| `guest.c:1060-1147` (`dmacon`, `bplcon0`, **`denise.colour[0]`**, `dsk_*`, `drive.motor/cyl/side/trk_dirty/chng/medium->generation`, `cpu.pc`) | the 5-second status line | **OUTSIDE (a)–(d)** — F7 (a diagnostic; `denise.colour[0]` at `:1082` reads another process's private image) |
| `main.c:1248-1249` (`timing.lace`, `timing.lof`) | `gov_present_gated`, the field's parity for the framebuffer | read at the line-closing boundary = barrier state **(a)**; hands it out-of-band — F11 |
| `main.c:1282`, `1301`, `1313` (`timing.cck`) | governor deadline arithmetic | boundary read (a), host time |
| `main.c:1946`, `1962` (`&g_machine.chipset.cia_a`, `&g_machine.chipset`) | wiring the keyboard and pointing models | wiring, not a read |
| `main.c:2337` (`g_machine.timing.frame % 50`) | write-through retry cadence | boundary read (a) |
| `main.c:2820-2873`, `3078-3092`, `3216-3282` (bring-up and measurement stages) | R-PO stages: `cpu.ssp/pc`, `timing.*`, `am_chipset_custom_write`, `am_bus_elapse` | **instruments/drivers**, outside the Kickstart image |
| `refexport.c:379`, `415-416` | ROM load; model wiring | wiring |
| `refexport.c:442`, `447` (`timing.vpos`, `timing.cck`) | the event predicate and the `E` line | **the barrier's machine-facing step** (§17.3: "the input script's events due under the exporter's own predicate") — allowed |

### S1.2 Calls into the machine from the HAL

`am_(machine|chipset|cia|drive|bus|memory|timing)_*` calls in `src/hal`, bring-up helpers excluded: `am_machine_{init,reset,shutdown,step,attach/detach_*_sink}` (driver); `am_machine_disk_insert` ×5 (`main.c:1832, 1841, 2476, 2498`, `rpo_disk_drain_cb` at `:582-589`), `am_machine_disk_eject` ×1 (`main.c:2455`), `am_machine_disk_writes_quiet` ×1 (`main.c:1553`, in `ks_quiet`); `am_cia_port_a_pin` ×2 (the LED); `am_machine_line_barriers` ×1 (`guest.c`, hash image); `am_machine_medium_id` ×1; `am_chipset_custom_write*`/`strobe` and `am_bus_elapse` (bring-up stages only). Dispositions: disk calls are the machine-facing steps — legal at a boundary; `main.c:582-589` is the one that is not at one (C-0068-RPO, S4); `ks_quiet` has **no caller**: `am_storage_status` (`am_storage_rpi4.c:890`) is called nowhere in `src/` or `tools/` (grep), so the path that would read the drive's live state through it is dead since R0482 [inferred: retired by R0482's write-through; not deleted].

### S1.3 Every reader of Denise's and Paula's structs

`(.|->)denise(.|->)` and `(.|->)paula(.|->)` over `src tools include`: `am_machine.c:259, 329, 1287` (`paula.ring_overflow`), `am_bus.c:296, 910, 1314` (`paula->ring_overflow`), `am_bus.c:1223, 1294` (`paula->cursor.serial`), `guest.c:1082` (`denise.colour[0]`); the rest is the bus's own calls. Dispositions: the first eight are the bus **reading its consumer's state** (back-edges, F5); the last is a diagnostic read of another process's private image (F7).

### S1.4 Mutable state of Denise's and Paula's translation units that is not an argument

`am_denise.c` and `am_paula.c` mention no `am_chipset_t`, `am_bus_t`, `am_machine_t`, `am_memory_t` or `am_timing_t` (grep: only comments, `am_denise.c:9`, `am_paula.c:10`). Non-const file-scope state: `am_denise.c:756-757` (`g_clx_hits_lut[64]`, `g_clx_hits_ready`, built lazily at `:765-799`, reached from `den_collide_rebuild`, `:810`, which reset and init call) — **F4**. `am_paula.c`: only `static const` tables (`:167, :174`). `AM_ENGINE_PROF_*` counters (`am_engine_profile.c`) exist only in the research build (`#ifdef AM_ENGINE_PROFILE`, `am_denise.c:2125`) and are not in the shipped image or any host link.

### S1.5 Writers into a record by anything but the bus's append

`am_denise_replay` and `den_replay_range` take a non-const `am_den_record_t *` (`am_denise.c:2099, 2156`) and **assign `rec->replayed_n` and `rec->replayed_hpos`** (`:2140-2141, 2167, 2192`; reset at `:1974`) — **F3**. `am_paula_process` takes `const` (`am_paula.c:325`).

### S1.6 Who consumes samples by stamp (R-PA1's check, ordered for this Gate 0)

`am_pa_sample_t`/`am_paula_sample_at` in `src tools include`: the only consumer is `am_bus_deliver_samples` (`am_bus.c:1468-1484`), which uses `left`/`right` and discards the stamps; the stamps are read by `tests/machine/test_audio_output.c:591` and `test_audio_sink.c:149, 173`. **No consumer by stamp exists in `src/` or `tools/`**: R-PA1's trigger has not fired; it fires only if A-0067-AUDIT resolves to closed records (ADR-0067 §Residuals). The exporter partitions audio by *delivery point*, not by stamp: `on_sample` accumulates into the open field (`refexport.c:187-192`), `on_frame` sets `field_done` (`:164`), the F line closes it (`:500-519`).

### S1.7 Where the serial line's far end exists

`am_chipset_serial_rx`/`_tx` in `src tools include`: defined at `am_chipset.c:3517, 3696`, referenced only in comments and `am_cia.c:323`; callers only in `tests/` (`test_serial_uart.c`, `test_serial_quiescence.c`, `test_cia_serial.c`, `tests/execution/am_diagrom_run.c`). **No driver, board or exporter, drives the serial pins**: there is no far end to detach (F14; ADR-0068 D7 already says so).

### S1.8 The acceptance set's inputs

`golden/*/manifest.txt` carry **0 `E ` lines** (grep -c, all three); `releases/R0517_Line_Loop/tests/host/acceptance.sh` passes **no `--script`** (grep -c 0). The three titles run with no key, mouse, joystick or disk event; the only input-side activity the Oracle exercises is the keyboard model's field tick and the pointing hook (power-up stream, quiescent hook) — F15.

## S2 — Component by component: what is observed, when, from where

"Host" = the exporter (`tools/refexport`), the host driver. "Board" = the Kickstart loop (`src/hal/rpi4/guest.c`, `main.c`). "Boundary" = the step boundary after the step that closes a line (ADR-0068 D1, D5): on the host schedule it *is* the barrier's step boundary (§17.3).

### S2.1 Keyboard and pointing, host-facing halves

| | host (exporter) | board |
|---|---|---|
| the half | the script, read whole before the run (`refexport.c:345-369`); events held in `events[]` | the RP2040 packet decode: `kbd_input_poll` (`kbd_input.c:169-176`) → `am_input_bridge_byte` → three sinks (`:74, :80, :93`) → `am_input_port_push_*` |
| reads | the file (host); nothing of the machine | the UART RX FIFO (`uart0_getc_nb`), the bridge's `held` set (`am_input_bridge.c:65-75, 106-111`), the port's own `count`, `recovering`, `down`, `refused_make` (`am_input_port.c:37, 55-110`) |
| when | before the first step | `ks_drain` every 32 steps (`main.c:2268-2284`, line `:2272`), `hal_wait_cb` inside the framebuffer-mailbox, UART and SD waits (`:350-354`, installed at `:790-794`), `ks_field` (`:2542`) |
| machine-facing half | `apply_event` at the events block (`refexport.c:440-449`, `:241-272`), tick and hook after a field (`:532-537`) | `am_input_port_boundary` from `ks_boundary` (`main.c:2525-2534`) and `ks_field` (`:2575`) |
| (a)–(d) | **passes**: observes nothing of the machine | **passes**: observes nothing of the machine |
| not separable | — | the port's state is written by **both** halves: `count/head/tail/recovering` by push (`:37-52`) and pop (`:232-236`); `down` set/cleared at push (`:73, :88`) and cleared by the recovery at the boundary (`:256-262`) — F13 |

The queue is already ADR-0063 D1 (5)'s publication; what is missing is not an observation but the **ownership split** (which half owns which field) and a structural check that says so.

### S2.2 Serial line's far end

Absent (S1.7). No release; register as vacuous (question Q1).

### S2.3 Disk-image I/O

| | host (exporter) | board |
|---|---|---|
| host-facing work | `load_file` of the ADF into `medium2.bytes` **inside** `apply_event`, at the barrier (`refexport.c:194-199, 255-269`); the initial `--adf` read at `:413` | `am_storage_load` of the incoming image (`main.c:2480`), `ks_write_through` (`:2314-2395`): compares `g_disk_shadow` with `g_disk_medium.bytes` (`:2307`), reads `g_disk_medium.generation` (`:2327`), `g_machine.timing.frame` (`:2337`), writes changed spans to the card by LBA |
| the machine's side | the drive reads `medium->bytes` mid-line (`am_drive.c:167`) and **writes** them mid-line when a track-write run decodes (`am_drive.c:396-409`, `generation++` at `:458-459`) | same |
| when | at the event's boundary | the field boundary, last in `ks_field` (`main.c:2620`); the swap in `ks_field` (`:2609`), after the port's boundary |
| (a)–(d) | the read of `medium->bytes` at a boundary is barrier state **(a)**; host file I/O inline at the barrier is not an observation but is not independent either | same; the swap holds the bus process still for the whole SD stop (eject `:2455`, write-through `:2471`, load `:2480`, insert `:2498`) |
| defects | **R-0069-M2**: `load_file` writes into `medium2.bytes` (`refexport.c:257`) **before** `am_machine_disk_eject` (`:258`) — a second insert's eject decodes into the new bytes; a short read leaves the inserted medium overwritten | the measurement images' insert from the drain (`rpo_disk_drain_cb`, `main.c:582-589`): between steps but not at a boundary (C-0068-RPO) |

### S2.4 Presentation

| | host (exporter) | board |
|---|---|---|
| the sinks | `on_line`/`on_frame`/`on_sample` (`refexport.c:140-192`): hash the rows, close the field on `on_frame` (`:164`, `:500-519`), count and hash samples | `fb_on_line` (`am_fb_rpi4.c:595-700`): draws into the framebuffer from the borrowed row; `audio_on_sample` (`am_audio_rpi4.c:423-439`): writes the ring's `head` |
| who calls them | the **bus**, from inside `enter_one_cck`'s hpos-0 hook (`am_bus.c:200-208`: samples, then rows, then `on_frame`) and, for samples, at the end of every step (`am_machine.c:258` → `am_bus.c:1461-1466`) — F1 | same calls |
| reads | the row (borrowed pointers, valid only until Denise reuses the slot — F2) | the row; `fb->lace`, `fb->field_parity` (`am_fb_rpi4.c:620, 640`), set from `timing.lace/lof` at the boundary (`main.c:1248-1249` → `am_fb_rpi4.c:717-723`) — F11; the audio ring's `tail` (`am_audio_rpi4.c:498-551`), PWM/DMA registers (`:472-496`) |
| pacing and flip | none | `gov_field_paced` inside `ks_field` (`main.c:2541`, body `:1310-1347`): the governor's busy-wait, `vs_poll` (`:1154`), the flip (`am_fb_rpi4.c:807`), the elastic controller (`am_audio_rpi4.c:768-800`) — all on the bus process's thread, F12 |
| (a)–(d) | the row is Denise's output, handed over at the barrier; the **mechanism** (callbacks inside the bus's clock) is the problem, not the content | as left; the board's `lace/lof` read is barrier state (a) but travels outside the row |
| open rows | R-0069-STAMP: `on_line` stamps with the row's own `vpos` (`refexport.c:143`), not the Reference's stamp for a row after a `RESET` instruction | C-0069-FLD: in case (a) the whole `ks_field` is skipped (`guest.c:944-958`, ADR-0069 D6) |

### S2.5 Denise (replay one line behind)

Inputs: the closed record (`am_den_record_t`), `am_denise_t`'s private image (`am_denise.h:73-114`); no `am_chipset_t` reachable (S1.4). Schedule on the host: the replay runs at the line's close inside the bus's clock (`am_bus.c:101-117`, `bus_den_close` → `bus_den_hand_over:1243-1256` → `bus_den_process:1206-1210` → `am_denise_replay`); rows to the ring (`am_denise.c:2170-2176`); collision accumulators folded (`:2144-2155`) and taken by the barrier's merge (`am_machine.c:294-307`, `am_denise_take_merge:2203`). **The component's code passes (a)–(d)**; what does not pass a *copy-discipline* reading is around it:

- F3 — the replay writes `replayed_n`, `replayed_hpos` into the record.
- F2 — `am_denise_ring_pop` clears `row->valid` and advances `ring_r` (`:2226-2227`) **before** the bus calls `on_line` with the borrowed pointers (`am_bus.c:1373-1377`); the ring has 2 slots (`am_denise.h:20`, "the replay and the hook share one clock").
- F5 (Denise side) — the replay reads `row->valid` (`:2171`), a flag the bus's pop writes.
- F4 — the lazily built shared LUT.
- The barrier hash excludes Denise's whole struct (`am_machine.c:1088`: "its output is hashed as the record digests") — her **inputs** are hashed, her **output rows are not**; they are checked only by the Oracle's rows (host) and on the board **not at all** (R0522 compares the barrier hash, not the framebuffer).
- Capacities (R-DN1: `AM_DEN_REG_CAP` 256, `am_denise.h:16`; `AM_DEN_ENTRY_CAP`), the record pool of 2 (`am_machine.h:137`), the closed-record FIFO of 4,096 (`am_machine.h:138`, R-0068-FIFO) are the record's lifecycle numbers.

### S2.6 Paula's output

Component code: reads `am_paula_t`, the `const` record, `upto`, `free_slots` and nothing else (`am_paula.c:325-395`); the arithmetic constants are `static const` (`:167, :174`). Passes. The schedule around it:

- F6 — the host schedule drives it on the **open** record: at every step end (`am_machine.c:258`, `:326-327`) and at every close (`am_bus.c:1254`), through `bus_pa_through` (`am_bus.c:1440-1459`), so `am_paula_process` reads `rec->pa_n` (`:340-341`), `rec->pa[]` (`:344`) and `rec->closed` (`:389`) of a record the bus is still appending to. ADR-0067 D3 clause (b) defends this by equivalence; §17.3 puts Paula's output "beside" the bus process, on "published state", and §17.6 says samples are "synthesised one line behind". That is A-0067-AUDIT.
- F5 (Paula side) — the bus reads back `paula.ring_overflow` (a sticky error that fails the step: `am_machine.c:259, 329, 1287`; `am_bus.c:296, 910, 1314`), `paula->cursor.serial` (slot reuse guard `am_bus.c:1223`; deferred-schedule guard `:1294`) and `samples_produced` through `am_paula_ring_free` (`am_bus.c:1455`). ADR-0067 D3(b) and the Manifest say "Paula's output publishes nothing back" (§17.3, barrier bullet); these are capacity guards that never fire in a healthy run, but they are edges from consumer to producer, and across cores each is either a wait (forbidden inside a line) or a latched error read at the barrier.
- The sink delivery (`am_bus.c:1468-1484`) is presentation (S2.4).
- Hash: Paula's entries are hashed (`pa_digest`, ADR-0067 D4), her samples are not (`am_machine.c:1091`).

## S3 — The two readings of "observes nothing outside (a)–(d)"

The Roadmap's acceptance is "a structural check, not a test". Two layers, which the register's rows have so far run together:

- **L1 — the component's code**: a unit whose functions read only their arguments, its own struct and `const` tables. Checkable by a script (comment-stripped grep, as `check_denise_process_structure.sh` does, `tests/check_denise_process_structure.sh:68`). Today: Denise passes except F4; Paula passes; the input halves pass; the board's LED/status reads (F7) and the sinks' mechanism (F1) do not.
- **L2 — the driver's schedule**: *what* the driver hands the component and *when*. Today: Denise's schedule is closed records (ADR-0066 D2) and passes; Paula's is the open prefix (F6) and passes only by ADR-0067's equivalence argument.

Existing checks cover L1 only on the **assign** side: `check_denise_process_structure.sh` (18) forbids assignments to `am_denise_t` fields outside `am_denise.c`; `check_bus_discipline.sh:106` and `:145` forbid `am_cpu`, timed accessors and `am_bus_*` in the participant TUs (Denise and Paula included). **Nothing forbids a read of another process's fields** (it is why `guest.c:1082` and the eight bus-side reads of Paula's fields pass every check today) — F16.

## S4 — Each audit row, re-verified against the code

| row | claim in the register | verified | note |
|---|---|---|---|
| A-0068-AUDIT | board reads live state outside the boundary: LED after every step, status line, drain; disk I/O inline | **LED yes** (`guest.c:1045`, per step), **status yes** (`:1060-1147`), **drain no machine read** (S1.1, F8), disk inline yes | the drain reads only the UART, the PWM/DMA, the timer and the vsync; it is a scheduling dependency, not an observation |
| A-0067-AUDIT | Paula's open-record reads | confirmed (F6) | L1 passes, L2 is the question |
| C-0068-RPO | one-time insert from the drain | confirmed (`main.c:582-589`, armed at `:3767, :3775, :3795`) | measurement images only |
| C-0069-FLD | case (a) skips the field's presentation, pacing, port field steps, disk change, write-through | confirmed by construction: all hang on `on_field` (`guest.c:955`), keyed on `fields_closed` (ADR-0069 D6) | no title exercises case (a) (ADR-0069 §Consequences) |
| R-PA1 | stamps inside the process; consumer by stamp | **no consumer by stamp** (S1.6) | trigger not fired; conditional on A-0067-AUDIT |
| R-PA5 | a machine reset from a sink callback while a step settles debt makes the step run 255 clocks longer | confirmed in code: `settle_debt` decrements `cycle_cck_debt` after `enter_one_cck` (`am_bus.c:312-319`); `am_bus_reset` zeroes it (`:514`); a reset from `on_frame` is admitted by ADR-0067 D3 (iv) and `am_machine_reset` refuses only a call during sample delivery (`am_machine.c:180-184`); `on_frame` is called from `am_bus_deliver_rows` (`am_bus.c:1377-1379`), itself reached inside `enter_one_cck` (`:207`) | no driver does it (the board and the exporter reset at a boundary, `ks_field`/`refexport.c:458-474`) |
| O-AUDIO-DMA | trigger: the trace exposes channel streams | the record already carries the four channels' output samples and raw volumes at every 64th clock (`am_paula.h:40-45`, `am_pa_entry_t`) | exposure is available at Paula's release; not an independence matter |
| R-DN1 | 227+29 | `AM_DEN_REG_CAP 256` (`am_denise.h:16`) | |
| R-PA3 | 128 digests | persistent list in `am_machine_t` (`n_reset_digests`, hashed by content, `am_machine.c:1092-1093`) | |
| R-0068-FIFO | 4,095 | `den_closed[4096]` (`am_machine.h:138`), one slot kept free | |
| R-0068-TA, C-0068-Q | queue 4,096; type-ahead 10 | `AM_INPUT_PORT_CAP 4096u` (`am_input_port.h:84`) | |
| R-0069-STAMP | exporter's `on_line` uses the row's `vpos` | confirmed (`refexport.c:143`, `:154-162`) | |
| R-0069-M2 | load before eject | confirmed, at **`refexport.c:257-258`** (the register's `:215-216` is stale) | |
| R-0070-* | | not code in this tree's components: the comparison tool and the hash image (`src/hal/rpi4/board_hash.c`, `tools/board_compare.sh`) | R-0070-TX is also the input queue's refusal path |

## S5 — What the Oracle can and cannot see (the verification each release owes)

1. The three titles' golden manifests have **no input events** and the acceptance run passes **no script** (S1.8). The Oracle therefore cannot be moved by, and cannot detect a defect in, the input halves or the disk-swap path. The guards that exist and exercise them: R0520's host tests (`releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c`, T8 the new exporter against the Reference exporter on one script), R0521's `test_exporter_record.c`, R0522's `t7b_script.txt` (eleven event kinds) and the board's own comparison at a sitting (`tools/board_compare.sh`).
2. The Oracle's frames are rows (`--rows`, `oracle frames`) and its audio is the F line's audio hash and sample count per field: **maximally sensitive to Denise's rows and to the audio partition**, which is where Denise, Paula and presentation sit.
3. The barrier hash covers the machine's state and **the records' digests**, not Denise's rows or Paula's samples (`am_machine.c:1088, 1091`). On the board the comparison is over that hash (ADR-0070), so a board-side error in a row or a sample is visible to **no** automated comparison. Whether to fold an output digest into the hash is an ADR-0069 amendment with a baseline move (§36.2): an option for the Denise and Paula releases' Gate 0, not decided here.

## S6 — The tool the audit needs [inferred]

A generic `tests/check_component_observation.sh` taking a table of rows `(component, translation units, permitted external symbols)` and failing on (i) a file-scope non-const object, (ii) a reference to a type or object outside the row, (iii) a **read** of another process's struct fields found by the S1.3 pattern, with comments stripped and a failed strip reported as failed (R0387's rule). `check_denise_process_structure.sh` and `check_input_boundary.sh` are its prior art. Each component release adds its row; the first release builds the tool. Mutation-tested, as ADR-0068 D8's check is.

## S7 — Citation drift found in ratified texts (corrected in the register only, never by editing the ADRs)

| text | cites | now |
|---|---|---|
| ADR-0069 §Register, R-0069-M2 | `refexport.c:215-216` | `refexport.c:257-258` (`load_file`, then eject) |
| ADR-0069 §Consequences, C-0069-FLD | `main.c:2467-2530` (`ks_field`) | `main.c:2537-2621` |
| ADR-0068 fact 2/5 (history, fixed at R0520) | `main.c:2155, 2395, 2424-2459` | not current; superseded by D5's own rewrite |
