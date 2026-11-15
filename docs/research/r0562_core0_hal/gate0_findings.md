# R0562 Gate 0 - findings: what core 0 does each line outside the colour-clock loop (core 0's HAL and driver side)

**Model and effort:** Gate 0 on Sonnet 5.5 (`claude-sonnet-5-5`), the Gate Model Policy default; the repository's `.claude/settings.json` carries no model pin. Research only (Roadmap section 6, no Gates passed, nothing ratified). Branch `r0562-gate0`, cut from `main` `47b79262`. No `src/`, `reference/`, `include/` or test change on this branch. No board work (bare-metal validation is Francesco's alone).

**Evidence:** `evidence/` (index in section 12). Tags used throughout: **[read]** from a file at a cited line, **[measured]** a board capture in the repository, **[computed]** arithmetic from read or measured inputs, **[estimated]** an assumption is stated, **[unsourced]** no source exists in the repository (No Fabricated Knowledge, section 6.4).

---

## 0. The short version

1. **The question's answer is not small.** Outside the Frozen Reference's colour-clock loop, core 0 of the shipped image does, every line, roughly **15-24 % of B** (B = 96,450 cycles, 15-23 k cycles) of work. The deficit that makes *Spooky Town* miss rule L is **3,638 cycles (3.8 %) at t = 40** and 964 (1 %) in the credits [computed, section 1]. What is separated by a board measurement already in the repository (R0537's profile of Paula, the display sink and the host-facing drain: **5.0-5.3 k cycles a line on three titles, 9.3 k on *Workbench 1.3***) is by itself larger than the deficit.
2. **Two items are not in any capture and are the largest:**
   - **The picture's cache clean.** Every field, core 0 runs `dc cvac` over the whole 1,376,256-byte buffer it just drew (21,504 lines of 64 bytes) in `am_fb_rpi4_fc_publish_closing`, with no wait hook (`am_fb_rpi4.c:1400-1424`) **[read]**. The only figure for what it costs is **computed** from R0456's board floor of 60-82 us a 64 KiB on a stage that draws nothing: **1.26-1.72 ms a field = 6.0-8.3 k cycles a line (6.3-8.6 % of B)**. "The clean on a drawing stage has never been measured" (R0550 gate0 4.1, ADR-0058 A3.D4) **[read]**.
   - **The record digests: a computation the shipped image makes and nothing reads.** At every line's close `enter_one_cck` calls `am_den_record_close` and `am_pa_record_close` (`am_bus.c:1353-1356`; both are in the shipped ELF and called from the line close, `evidence/objdump_record_digest.txt`): two byte-wise FNV-1a digests, one `eor` and one 64-bit `mul` a byte on a serial chain. **Their only readers are the line-barrier hash and the reset digests, which exist only while a line is attached** (`bus_den_closed_push` under `den_retain`, `am_bus.c:1329`; `am_machine.c:1248-1249, 1450`) **[read]**. The shipped image attaches no line. **About 340-660 bytes a line [computed from R0537's board record sizes], 1.4-3.9 k cycles on the assumption of 4-6 cycles a byte [estimated]**.
3. **The candidates, in the order I recommend** (section 7):
   - **A. Compute the record digests only while a line is attached** (`src/machine/am_bus.c`, three lines; no core moves; the machine's state, rows, samples and every barrier hash with a line attached are byte-identical). Saves 1.4-3.9 k [estimated].
   - **B. The clean on core 2, beside the flip** (HAL only: `am_fb_rpi4.c`, `smp_flip_worker_main.c`, `smp_flip_cells.h`; an amendment of ADR-0084 D4.7 (*"core 2 does not clean"*) and F6 (the worker's only cache maintenance is `dc civac` in `fw_mbox_call`); ADR-0052 A1's "clean before the post" ordering is kept). Saves 6.0-8.3 k [computed, a floor on a different stage].
   - **C. (not now) The presentation worker on core 3** (draw, cut, clean and publish off core 0, behind a zero-copy descriptor queue filled by the sink callback): saves A.R + B = 10-13 k, but it reopens his R0546 Q1 (a), replaces E-PRES-FULL's text (ADR-0084 D14.2), adds a worker and a queue; held back as the next step if A, B and R0559-R0561 stacked do not pass rule L.
   - **Not worth a core:** Paula's output (0.42-0.48 k, and ADR-0080 D8 keeps it whole on core 0 for a recorded reason), the governor, the input and disk halves (each under 0.3 k a line).
4. **An instrument is owed before B is sized as a number, not before it is designed:** one research option, off by default, bracketing the clean, the sink, the drain and the digests with `CNTPCT` (section 9). Same kind as R0558's S1.
5. **Escalation (section 10):** A is a proven-pattern removal behind an existing flag: **Gate 2 on Sonnet**. B and C change a cross-core memory-ordering contract that his ADR-0084 ratified: **B: Gate 2 blind on Opus; C: Gate 2 blind on Opus and Gate 3 on Opus.**
6. **Not established** (section 11): the clean's in-situ cost; the digests' cycles a byte; *Spooky Town*'s record sizes and steps a line; the per-step glue (1.7-4.3 k, estimated); the hook-free clean against R0456's hooked floor.

---

## 1. The deficit, and what the shipped image does on the board at t = 40

**S1's map** (R0558, `releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/s1_map_reading.txt`, K all-P image, `PW_P` = 0 in the windows below) **[measured]**:

| window | `O_P` cycles a line | % of B | over B by |
|---|---|---|---|
| t = 35 | 98,841 | 102.5 | 2,391 |
| **t = 40** | **100,088** | **103.8** | **3,638** |
| t = 300-345 (credits) | 96,969-97,446 | 100.5-101.0 | 519-996 |
| t = 120 | 93,333 mean, `tmax` 109,363 (73 intervals over B) | 96.8 | burst |

`O_P` = `T_P` - `W_P` - `PW_P`: **everything core 0 does between two field-end reads, minus its waits and its pace-spin** (ADR-0085 A3.1 (a)). It is therefore the colour-clock loop **plus every item in this document** (the HAL drain, the sink, the governor, the flip's publication, Paula, the digests, the step glue). The S1 image has no flip core (refusal 16), so it flips on core 0 with a mailbox round trip; **the shipped image does the same work, less the mailbox round trip**: at t = 40 the shipped image (`r0557_f_spooky.log`, `pmu: inst=12,107,042,428 cyc=7,766,870,663` over 78,125 lines) reads **154,970 instructions and 99,416 cycles a line**, against S1's 155,545 and 100,091 (`evidence/numbers_out.txt`) **[computed from measured]**. So S1's figures are the shipped image's, within 0.7 %.

**The deficit is 3.6 k cycles a line at the worst stretch.** Candidates must be read against that. R0559 (lazy audio, estimated 5-8 % of B), R0560 (`bpl_tick`, 3.5-4.5 %) and R0561 (lazy CIA, 4.2 %) are other releases' and are not counted here (R0561's own file lists the presentation and the governor among its exclusions).

---

## 2. The map: what core 0 does outside the colour-clock loop (from the code)

Core numbering, read from `smp_entry.S:241-262`: core 0 runs `kernel_main` and the Kickstart stage; core 1 branches to `smp_den_worker` (Denise's replay); core 2 to `smp_flip_worker` (the picture's flip, ADR-0084 D1.1); **core 3 falls through to `smp_idle` (ADR-0084 D1.1: "core 3 stays idle")** **[read]**.

Core 0's loop is `guest_run_kickstart` (`guest.c:828-1348`, the `for (;;)` from line 958). Each iteration is one `am_machine_step` (one 68000 instruction, about 18 a line on *State of the Art*, 25 on *Capricorn One*, 207 on *Workbench 1.3* [computed: R0537's measured drain spans a line, 0.556 / 0.778 / 6.472, x `DRAIN_EVERY` = 32; the 46.0 a line of ADR-0076 D3.3 is a host reading of the Kickstart boot, not these titles]; *Spooky Town*'s is not measured). Outside `am_machine_step`'s colour-clock loop, in order:

| # | what | where | runs | core | frequency |
|---|---|---|---|---|---|
| 1 | **Step glue**: the entry (`am_bus_pres_entry`: the hold epoch), the close counters, `machine_paula_idle`, `am_bus_cores_step_end`, then **`am_bus_present`** (the drain behind Denise: marks, `am_bus_deliver_rows`'s peek and the row copy into the log, the sample and row loops, calling the sinks) | `am_machine.c:313-370`, `am_bus.c:1594-1760` | every step | 0 | ~18-25 a line on SOTA/Capricorn [computed from R0537], 207 on WB |
| 2 | **The row hand-off**: `bus_pres_push_row` copies 670 periods (1,340 bytes) from Denise's ring into the log (`am_bus.c:1528-1580`) | `am_bus.c` | once a line | 0 | 1 a line |
| 3 | **The display sink, the draw**: `fb_on_line` loads a colour word, indexes a 4,096-entry table and stores the word twice (LACE clear): 7 instructions a pixel, 666 pixels (`am_fb_rpi4.c:887-1030`, `evidence/objdump_fb_on_line_loop.txt`) | HAL | once a line, called by 1 | 0 | 1 a line |
| 4 | **The record digests**: `bus_rec_close` -> `am_den_record_close`, `am_pa_record_close` | `am_bus.c:1353`, `am_denise.c:2073`, `am_paula.c:470` | at each line's close | 0 | 1 a line |
| 5 | **Paula's output**: `bus_pa_through` -> `am_paula_process` (clamp, side mix, the 5-pole filter) at the close and at each step's end when work is pending; `am_bus_deliver_samples` -> `bus_pres_push_sample` | `am_bus.c:2061`, `am_paula.c:325` | per tap, 3.55 a line | 0 | |
| 6 | **The audio sink and the producer**: `audio_on_sample` (a ring write); `ks_drain` every `DRAIN_EVERY` = 32 steps: `audio_drain_cb` (`dma_produce`: two `dsb sy`, a timer read, a `PWM_STA` MMIO read, `am_pwm_dma_service`), `kbd_input_poll` (UART RX FIFO read, decode), `uart0_tx_drain` (UART status read, characters out) | `main.c:2685-2706`, `am_audio_rpi4.c:472-552`, `kbd_input.c`, `uart0.c`; the drain is called from `guest.c:1162` | | 0 | 0.55-0.78 a line on SOTA/Capricorn; 6.5 on *Workbench 1.3* |
| 7 | **The line boundary** (`am_line_watch_step` every step; at a line: `am_pmu_rpi4_poll`, then `ks_boundary`: `am_input_port_boundary` with an empty queue, and the flip's publication of a closing buffer) | `guest.c:1014-1090`, `main.c:2919` | | 0 | 1 a line |
| 8 | **The per-step side checks**: the LED pin read (`am_cia_port_a_pin`) and the `steps % 32` test | `guest.c:1163-1170` | every step | 0 | |
| 9 | **The field's work** (`ks_field`): the governor `gov_field_at` (a 64-bit multiply and divide for the deadline, `am_audio_rpi4_elastic_field`, the lead sample, then the pace-spin), the keyboard `kbd_input_poll`, `am_input_port_boundary` (the keyboard tick, the pointing field hook, /KBRST), `ks_swap_boundary`, `am_disk_select_take`, `am_disk_io_publish` (an early return unless the diskette's generation moved), `ks_persist` | `main.c:2940-3050`, `main.c:1512-1560` | once a field | 0 | 1 in 312.5 lines |
| 10 | **The picture's field work**: `ks_cut` at the marker (non-blocking: one acquire load), then in the governor **`am_fb_rpi4_fc_publish_closing`: the clean (`dc cvac` over 21,504 lines) and the publication** (a store and a release store), then `fc_field` (the watch over core 2's seqlock) | `main.c:2078-2093`, `main.c:1414-1425`, `am_fb_rpi4.c:1400-1424` | once a field | 0 | 1 in 312.5 lines |
| 11 | **The hand-off to Denise** (core 1): `bus_den_hand_over` release-stores `pub`; `bus_den_open`'s guard reads `replayed_serial` (acquire) | `am_bus.c:1319-1350` | once a line | 0 (the worker is core 1) | 1 a line |
| 12 | **The status line, every 5 s**: `board_cores_status_print`, the PMU deltas, the UART text; `am_bus_cores_quiesce` first (a drain of Denise) | `guest.c:1170-1330` | once in 15,625 x 5 lines | 0 | rare |
| 13 | **Not on core 0 and not in this map**: Denise's replay (core 1); the flip worker's posts and schedule (core 2); the picture's scan-out (the VideoCore). **Hashing and the board hash**: not compiled in the shipped image (`AMINDS_BOARD_HASH` OFF, `bh_*` absent); **the instruments**: the shipped image has the PMU poll (item 7) and the flip's counters (items 9-10), no K probe. | | | | |

**Two items that look like candidates and are not costs:** the **pace-wait** (`gov_field_at`'s `for (;;)`, `main.c:1535-1549`) is core 0's idle time, not work (R0558's `PW_P`), and calls `am_audio_rpi4_drain` and nothing else; and the **barrier** of R0536 (`smp_bar_boundary`) is compiled only with `AMINDS_SMP_BARRIER`, OFF in the shipped image (`CMakeCache.txt` of the F build) **[read]**.

---

## 3. What each costs on the board (cycles a line at 1.5 GHz, B = 96,450)

Sources: R0537's line profile on the board (`releases/R0537_Line_Profile/docs/gate4_board_sitting.md:117-147`, four captures, valid windows with t >= 30 s, OFF classes pooled, in-bracket costs removed) is the one place the repository separates the sink, Paula and the drain. Its images were the serial-schedule K-LP images of 2026-10-10; the code of the three spans has not changed in kind since (the sink's rectangle widened 5 %, section 3.2).

| item | cost a line | tag and source |
|---|---|---|
| **3 the draw** (`R`) | **3,943-4,348 at R0537; x 1.05 for the 672-column rectangle (R0550) = 4,142-4,567** | [measured, R0537 `R̄`, 1.003 spans a line] x [computed: 666/634 pixels; `evidence/numbers_out.txt`]. 4,722 instructions a line by `objdump` (7 a pixel): IPC about 1.0-1.1, the stores |
| **10 the clean** | **6,048-8,266 (6.3-8.6 % of B)** | [computed] 21 chunks of 64 KiB x 60-82 us, R0456's `max_drain_gap` 82 against 22-23 without the clean on a stage that draws nothing (`R0456 research_gate0.md:34-38`; cited by R0548 gate0 3.2 and R0550 gate0 4.1), at 1.5 GHz and 312.5 lines a field. **A floor on a stage with nothing to write back, measured with the audio hook called every 1,024 lines** (the hook's two `dsb sy` may slow or speed it; the shipped clean has no hook). **The in-situ cost is unmeasured.** 275 instructions a line by `objdump`: the cost is stall |
| **6 the drain** (`H`, `ks_drain`) | **488-650 on SOTA and Capricorn; 4,449 on *Workbench 1.3*** | [measured, R0537 `H̄`]: 0.55-0.78 calls a line, about 890 cycles a call. It scales with the 68000's steps a line (an idle machine takes many short steps). ***Spooky Town*'s is unknown** |
| **5 Paula** (`P`) | **423-479** | [measured, R0537 `P̄`], 3.3-4.5 spans a line. The Roadmap's "about 400 cycles for ~15 multiply-accumulates" is per invocation of the filter in the Reference's board reading; R0537's figure is the whole process a line, tap, copy and push included |
| **4 the record digests** | **1.4-3.9 k (SOTA 1.8-2.7 k; Capricorn 1.4-2.0 k; WB 2.6-3.9 k)** | [computed] bytes: Denise 10 + 6 a entry + 12 a word-bearing entry (read from `am_denise.c:2068-2081`), from R0537's measured mean used sizes (23.9 entries / 20.8 words on SOTA, 15.4 / 15.3, 33.2 / 32.8) = 286-603 bytes; Paula 4 + 14 a tap x 3.55 = 54 bytes. [estimated] **4-6 cycles a byte** (an `eor` and a 64-bit `mul` on a serial chain; the A72's multiply latency is not in the repository). Up to 4.1-6.4 k on the largest record R0537 saw (82 entries, 40 words). 1,019-1,969 instructions a line (3 a byte) |
| **1-2 the step glue and the row copy** | **1.7-4.3 k** | [estimated, wide] **not separated in any capture.** Static count of the common path: about 190-260 instructions a step (`am_bus_present` and `am_bus_deliver_rows` 110-160, the machine step wrapper 40-60, the stage loop 40) x 18-25 steps a line (SOTA, Capricorn) = 3.4-6.5 k instructions = 2.2-4.2 % of 155 k, at IPC 1.5-2 = 1.7-4.3 k cycles (on *Workbench 1.3*'s 207 steps a line the same glue is 40 k instructions: it is why that title's drain and glue are heavy); the host profile of R0558 reads the `am_machine.c` bucket alone at 4-11 % of core 0 (`docs/research/r0558_core0/gate0_findings.md:44-52`, [measured on the host, not the board]). The 1,340-byte row copy reads lines core 1 wrote (cross-core): not separable. **Unestablished** |
| **11 the hand-off to Denise** | **under 0.3 k** | [estimated] two shared words a line, no wait (`W_P` = 0 in every S1 window); R0536 measured a barrier round trip of about 0.3 us (`SMP_SUBSTRATE_MILESTONE_STATE.md`), which is an upper bound for a one-way store and a load |
| **7, 8, 9 the boundary, the side checks, the field's work, the governor** | **under 0.3 k together** | [estimated] by reading: one `mrs` and a branch a line; `am_input_port_boundary` with an empty queue (a `memset` of a cursor and a failed `port_take`) about 60-100 instructions a line; `ks_field` and `gov_field_at` a few hundred instructions a field, i.e. one or two a line. `am_disk_io_publish` returns at the generation compare unless the guest wrote (`am_disk_io.c:62-70`) |
| **12 the status line** | **negligible a line** | [read] 5 s window; the UART transmits from the ring inside `ks_drain` (`tx_stalls=0` in the F captures) |

### 3.1 The total

[estimated, ranges added, not a statistic]: **items 3 + 10 + 6 + 5 + 4 + 1-2 and under 0.6 k of the small ones = 15-23 k a line, 15-24 % of B**, against a 3.6 k deficit. Without the two unmeasured big ones (10 and 1-2) the **measured** items 3 + 5 + 6 are **5.0-5.3 k (SOTA, Capricorn) and 9.3 k (WB)**.

### 3.2 What changed since R0537 that moves a number

- The presented rectangle went from 640 to 672 columns (ADR-0058 A3, R0550): the draw and the clean grow 5 % (A3.D4's own table, [read]).
- R0555's drain behind Denise (ADR-0085): sinks are called later, from `am_bus_present`'s marks loop; the sink bodies are the same.
- `ks_drain` is called from `guest.c:1162` as before; its cadence is a step count (32), not a time (`DRAIN_EVERY`, `guest.c:364`).

---

## 4. Is the total small?

**No.** "Small" in the brief meant well under the ~3.6 k cycles of the deficit. Two of the three measured items alone (the draw 4.1-4.6 k, Paula 0.4 k, the drain 0.5 k) are above it, and the two unmeasured ones are bigger. The honest caveat is the tag: the largest candidate (B) rests on a computed floor from a different stage, and the digests (A) on an assumed latency; both are corrected by one board reading (section 9). What the board has already measured, R0537's `R̄`, says the draw alone is 4.1-4.6 k.

---

## 5. What the Manifest and the ADRs allow (what is a process, what is bus)

- **Manifest v2.2 section 17.3** puts **"Paula's output, presentation and the HAL-side models' host-facing halves"** among the processes that "run beside [the bus process] from published state", and says of the sinks: *"A sink that paces the machine (the board's audio controller, presentation) sees a delay, never a different sequence."* So presentation and Paula's output may run on another core **as processes**; the schedule's only in-line dependencies are those of (a)-(e) (bus -> Denise; the `CLXDAT` read), and **no cross-core wait inside a line** except that one. Neither the clean nor the draw reads anything the machine computes or writes anything it reads.
- **ADR-0084** (RATIFIED 2026-10-15) records his answer **Q1 (a)** (his words were only *"R0546: Q1 a; Q2 a; ..."*) as *"the flip worker on core 2, the drain, draw and clean staying on core 0"* (the ADR's gloss, `0084:86`); D4.3: *"Core 0 never writes S, I or P; core 2 never writes a pixel"*; **D4.7: *"The clean stays on core 0, before the publication... core 2 does not clean"*** (the A1 contract of ADR-0052); F6: *"cache maintenance in the range is `dc civac` only, only in `fw_mbox_call`... no other `dc`"*; D15.1: *"Core 0 never waits for core 2"*; Alternative 1 (Option C, whole presentation on core 2): *"Fires E-PRES-FULL, moves the audio sink and 5 % of core 0's line for no tearing benefit... Rejected by Q1 (a)"*; Alternative 5 (core 2 does the clean): *"a later optimisation with its own measurement"*; D14.2: E-PRES-FULL *"is replaced when any consumer of the log (the drain that reads the log's rows, and `fb_on_line`'s use of them) moves to another core... the release that moves a consumer decides it"*. **Reasons given then were tearing and risk, not §17.3; the change in the world is that core 0 is now the limit.** Moving the clean is a change to a protocol he ratified; moving the draw reopens Q1 (a) and D14.2. **Both are §6.3 questions: I propose, he decides.**
- **ADR-0080 D8** keeps **Paula whole on core 0** at the close and at each step's end *"the self-deadlock of ADR-0079 D2.6 (c)"* (`0080:146`, `:259`): Paula's cursor guards the record pool's slot reuse (`bus_den_open`'s guard) and the bus delivers her samples at fixed points; moving her output is a `src/machine` change and a protocol change for 0.42-0.48 k a line. **Not proposed.**
- **ADR-0066 D6 / ADR-0067 D4** define the digests as the record's identity for the line hash; **ADR-0068 D1** already says a closed record is *"retained for hashing only while a line is attached"* (`0066:69`). The digests' computation when nothing retains the record is the one thing no ADR says is needed.

## 6. Determinism (section 4.4) and cross-core traffic, candidate by candidate

| | A. digests only with a line | B. clean on core 2 | C. presentation on core 3 |
|---|---|---|---|
| **What the machine computes** | unchanged: the digests are write-only outside a line (`grep` of every reader: `bus_den_closed_push` under `den_retain`, `line_barrier`, `am_machine.c:1450`) | unchanged: nothing in `src/machine`, `include/`, `reference/` | unchanged, same |
| **§4.4 argument** | the barrier hash with a line attached is computed from the same bytes as today (the flag is read at the close: a line attached at the close gets its digests; detach clears `den_retain`, `am_machine.c:1084`); the shipped path equals the path `verify` already runs with no line (tests that attach none) | output-only (ADR-0084 D15.3: core 2 *"reads nothing the machine computes and writes nothing the machine reads"* kept); the hold and the schedule are core 2's already | same, the queue is a consumer of published sink calls, not a producer of machine state |
| **Where the Oracle bites** | host Oracle at epsilon = 0 (a line is attached there: digests on); **a differential with the line detached against attached on the four titles (end hash, rows, audio) is the new test** | board Oracle is the H image with the flip core OFF (refusal 16): **it does not cover the flip path**, as at R0546; the host Oracle with cores does not exercise the board's clean. The picture is read by his eyes and by `mix`, `fstall`, `late`, as at R0546 | same as B, plus a new queue the host harness must exercise on threads (R0546's explorer is the precedent) |
| **Barrier or hand-off traffic** | none | none new: `pub` and `back` already exist; core 2 gains a `dc cvac` loop and a private "cleaned" state; **the publication's age at the post must exceed the clean** (~1.3-1.8 ms) or the newest buffer is not yet clean (section 8.2) | one descriptor store a line and one release store of a head (batchable: once in 8 lines, ~40 a field), plus **core 3 reading lines core 0 wrote** (its cost, not core 0's); and the log slot is reused after 1,024 rows (3.3 fields): core 3 validates the slot's serial after use and counts a drop |
| **What a failure looks like** | none visible; the hash image catches a missing digest | a dirty line shown: tearing or streaks (R0456's own symptom); `fstall` | a frozen or short picture; counted, never a stopped machine (ADR-0084 D15.1's shape) |

---

## 7. The candidates, in detail

### A. The record digests computed only while a line is attached (recommended, first)

- **What:** `bus_rec_close` (`am_bus.c:1353`) calls `am_den_record_close` and `am_pa_record_close`. Make it take the bus and compute the two digests only if `bus->den_retain`; otherwise it calls a one-line sealing helper, `am_den_record_seal`, beside `am_den_record_close` in `am_denise.c`, which sets `rec->closed` (what `am_den_record_close` also does) and nothing else. Two call sites (`am_bus.c:1362`, `:1472`), both with the bus in hand.
- **Allowed by:** ADR-0068 D1 (retention only while a line is attached) and the determinism anchor, Manifest §4.4; no ADR makes the digests a state of the machine. Needs a one-paragraph amendment (draft: `releases/R0562_Core0_HAL/docs/adr_0066_a2_digest_draft.md`).
- **Cost:** 1.4-3.9 k a line on the three titles [estimated]; *Spooky Town*'s records are probably larger than SOTA's (HAM, sprites, copper lists): unmeasured.
- **Risk:** no test reads a record digest after a no-line run (grep of `tests/` and `releases/*/tests/` for `(->|.)(digest|pa_digest|paula_digest)`: R0521 `test_complete_hash.c:107,112` reads the popped copy with a line attached; R0542's `digest` is a local FNV). What the change does break or restate: `mutate_cores.sh:92-94` (mutant 14's patch text `bus_rec_close(rec);`), `tests/check_component_observation.sh` R12's writer list (`:1022`) and R15 (e)/(f) (`:1440-1465`) with the pin `R0541_CCO_PIN` (`tests/check_smp_barrier.sh:1013`); the full list is in the draft's Proofs owed. R0459-era direct calls of `am_den_record_close` are untouched.
- **Cores:** none. **Conflict:** none with R0559/R0560/R0561 on source files (`am_bus.c` is in none of their diffs); the frozen-view layer list (`tests/r0542_frozen_view.py`) is shared with R0559.

### B. The clean on core 2 (recommended, second; needs the instrument or a stacked reading to size)

- **What:** core 0 publishes the closing buffer **without** cleaning it; core 2, which already takes the publication (`fc2_take`, `smp_flip_worker_main.c:380`), runs the `dc cvac` loop over the buffer when it sees the publication, then waits for its target and posts. The architectural basis, already read by R0546 Gate 0 4.3: RAM is mapped Normal Inner Shareable (`mmu.c:86-87`) and a `DC CVAC` by VA reaches *"All PEs in the same Inner Shareable shareability domain"* (DDI 0487 D7.5.9.5, Table D7-3, quoted at `releases/R0546_Flip_Core/docs/gate0_research.md:151`) **[read]**. Core 0's last pixel store and its release store of `pub.head` order the data before core 2's acquire (the same pair as today, which today orders the clean before the post).
- **What it replaces:** `fb_clean_lines_nohook` in `am_fb_rpi4_fc_publish_closing`; its test `check_publish_clean.sh` and R0548's level-2 question (the hook in the clean) lose their object on the shipped image.
- **Allowed by:** §17.3 (presentation beside the bus, output only). **Not allowed without his word:** ADR-0084 **D4.7** (*"The clean stays on core 0, before the publication... core 2 does not clean"*) and **F6** (a `dc cvac` in the worker is a new instruction in its checked range: F6 allows `dc civac` only, only in `fw_mbox_call`), and F9 (the worker's closed call graph: `mrs` text reads the two counters only; the stride `g_clean_stride` is read from `CTR_EL0` by core 0 today, so core 2 would take it from `ctl` like the other configuration words). D4.4 (core 2 takes the newest slot, stores `back`, then posts) is kept with the clean inserted before the post.
- **Cost on core 0:** removes 21,504 `dc` and two `dsb sy` a field: 6.0-8.3 k a line [computed floor]. **On core 2:** a busy loop of 1.3-1.8 ms a field out of 20 (it spins today).
- **The one new design question (section 8.2):** the time between a publication and core 2's post (`fage`, mean 10.2 ms, max 19.8 ms in the F capture at t = 40) must exceed the clean; a publication closer to its target than that must be handled by a rule (the newest *cleaned* buffer, else a repeat).
- **Conflict:** `main.c` (a few hunks in the governor; R0559 touches only the `sizeof(am_machine_t)` comment and assert at 231-247), `am_fb_rpi4.c`, `smp_flip_*`, `tools/check_smp_flip.sh`; the frozen-view layer list and `check_cores_default.sh` are shared with R0559.

### C. The presentation worker on core 3 (not now; the larger step if A + B + R0559-R0561 do not pass rule L)

- **What:** the sink callback `fb_on_line` stops drawing; it pushes a descriptor (the log slot's address, its serial, `vpos`, the marker flag and parity) onto a single-producer queue (zero copy: the log slot is already core 0's memory and is not reused for 1,024 rows). Core 3 draws into D, runs the cut at the marker, cleans and publishes to core 2 through the existing cells (the "core 0" role of `fc0_*` becomes core 3's). Core 0 keeps `gov_field_at`'s work but not the draw, the cut, the clean or the publication.
- **Cost on core 0:** removes the draw (4.1-4.6 k) and B (6.0-8.3 k), adds a descriptor store (tens of cycles) = **net 10-13 k** [measured + computed].
- **Allowed by §17.3; reopens:** his R0546 Q1 (a) and Q2 (the cut at the marker, `ks_cut`), ADR-0084 D4.3, D4.7, D6, D14.2 (E-PRES-FULL's replacement: the sink on core 0 never waits for core 3, so a full queue is a counted drop, the form of ADR-0084 D15.1), ADR-0083 D3's definition of "presentation off core 0".
- **New:** a second worker with its own rule set (ADR-0079 D3 is the model), a queue and its explorer, host thread tests, the picture's equality with the hash image's frames on the PC (a host harness; the board Oracle cannot see it).
- **Conflict:** the largest: `main.c`, `am_fb_rpi4.c`, `smp_*`, CMake; none with R0559-R0561's machine files.

### D. Candidates considered and not proposed

- **Paula's output on core 3** (0.42-0.48 k): `src/machine`, ADR-0080 D8's recorded deadlock, a sample ring across cores and the sink's order. Not worth a core.
- **The audio producer, the keyboard poll and the UART drain on core 3** (`H`, 0.5-0.65 k on SOTA/Capricorn, 4.4 k on WB): they are host-facing halves (§17.3) and would let the producer run at its own cadence (a robustness gain for R-SPOOKY-CATH-AUDIO), but the UART's transmit ring is written by core 0's prints (a second SPSC), the input bridge and the wait hooks (`hal_wait_cb`) call the producer from a dozen places, and **a cadence change alone is smaller**: `DRAIN_EVERY` is a step count (every 32 steps = about 35 us on SOTA) where the DMA path needs a call every ~1 ms (the chain holds at least 23 ms of audio, `R0548 gate0 1.1`, the longest producer gap on the F image 14.0 ms) and the UART's 16-byte receive FIFO a call every few ms (8.6 ms with the mouse moving, R0548 gate0). A time-based cadence of 100-200 us would cut `H` by 3-6x (0.3-0.5 k on SOTA, 3.5-4 k on WB). It touches `guest.c` (the drain site) and ADR-0056 D7's polled-fallback rule (the 577 us FIFO): **a Q for a later release; not now** (R-SPOOKY-CATH-AUDIO's crackle at t = 130 argues against changing the audio cadence blind).
- **A lighter record row copy, a skip in `am_bus_present` when nothing is deliverable** (the step glue, 1.7-4.3 k estimated): the largest unmeasured item in `src/machine/am_bus.c`/`am_machine.c`, where R0559 and R0561 edit (`am_machine.c`: R0559 +43 lines, R0561 `am_machine.c` named). **Not touched here; the instrument of section 9 sizes it, and it is a follow-on after R0559's and R0561's code is in.**
- **A non-cacheable or write-combining framebuffer mapping** (no clean at all; `R0456 research_gate0.md` records it as "the pacing release's decision"): trades the clean for slower stores; unsourced for the GPU's read side on this firmware; an MMU change. Not proposed.

---

## 8. Design notes the amendments must answer

### 8.1 A: where the flag is read
`bus->den_retain` is set by `am_line_attach` (`am_machine.c:1064`) and cleared by detach (`:1084`). A record open at attach time closes with `den_retain` = 1 and gets its digests; a record closed before the attach is never pushed (`bus_den_hand_over` reads the flag at the hand-over). No path pushes a closed record to `den_closed` with `den_retain` = 0, so no digest is read unset. The `AM_CORES_CHECK` assertions read `rec->closed`, kept.

### 8.2 B: the age of a publication against the clean
The F capture at t = 40 prints `fage=10189/19842` (mean / max publication-to-issue age in us; `r0557_f_spooky.log`) [measured]. A clean of 1.3-1.8 ms inside that is free; a publication closer than that to its target is a repeat (`frep`) or a later flip (one period, 20 ms). The rule (clean on arrival, post the newest *cleaned* buffer) is a Gate 1 decision; its cost is `frep`/`fskip` counters already printed.

### 8.3 C: the log slot's lifetime
`AM_PRES_ROWS` = 1,024; ADR-0085 D4.7's bound is 857 rows under Denise behind by the queue, so a slot is reused after at most 1,024 more rows: a consumer more than about 167 rows (half a field) behind the head of the log risks a reused slot. Core 3's draw is ~4.3 k cycles a line against a 96 k line: a margin of 20x. The check is the slot's serial read again after the draw; a mismatch is a counted drop.

---

## 9. The instrument (proposed; his sitting)

A **research option, off by default** (the shape of R0558's `AMINDS_CORES_K_PROBE`): `CNTPCT` brackets, accumulated per 5 s window and printed on the status line, around **(i) the clean in `am_fb_rpi4_fc_publish_closing`** (once a field), **(ii) `fb_on_line`** (once a line), **(iii) `ks_drain`** (calls and ticks), **(iv) the digests** (`bus_rec_close`, under a probe macro in `am_bus.c`), **(v) `am_bus_present`** (per step; two reads a step, about 18-25 a line on SOTA-like titles: the instrument's own cost, calibrated as R0537 calibrated its own, `d_in`/`s_in`). It must run **on the flip-core image** (a K image refuses the flip core, refusal (16)): so a separate option, not a K token. One measurement boot of about 6.5 minutes on *Spooky Town* (his), which can ride the stacked visit of R0559-R0561 (his *"Parallelo Si"*); it turns B's 6.0-8.3 k from computed to measured and A's 1.4-3.9 k from assumed to measured, and gives *Spooky Town*'s `np`, `nh`, steps and record sizes. **Its code is HAL plus one macro in `am_bus.c`; it needs Gate 2 (Sonnet) as R0558's A3 did.**

---

## 10. Escalation verdict (Gate Model Policy)

| candidate | verdict |
|---|---|
| **A** (digests with a line) | proven pattern (a flag the machine already has, a removal; ADR-0068 D1): **Gates 1-5 on Sonnet, Gate 2 on Sonnet** |
| **the instrument** (section 9) | proven pattern (R0558's A3): Gate 2 on Sonnet |
| **B** (the clean on core 2) | **new mechanism**: a cross-core memory-ordering contract (a cache-maintenance op issued by a core other than the writer, ordered by an existing release/acquire pair), an amendment of a protocol he ratified (D4.7) and of F6/F9's rule set, and a new rule for a late publication. **Gate 2 blind on Opus (`gate-architecture-review`) and Gate 3 on Opus (`gate-new-mechanism-implementation`)** |
| **C** (presentation worker on core 3) | **new architecture**: a worker, a queue, reopened ratified questions. **Gate 2 blind on Opus, Gate 3 on Opus**; Fable only for a named finding (as R0546's B1-HANG) |

The decision is made once, here (rule 14). Gate 0 itself needed no escalation: it is reading, counting and arithmetic.

## 11. What is not established

1. **The clean's in-situ cost.** 6.0-8.3 k is computed from R0456's floor on a non-drawing stage with the audio hook inside the loop; the shipped clean has no hook and writes back dirty lines. It could be lower (no `dsb sy` every 1,024 lines) or higher (dirty lines). *The deficit is covered for any value above 3.6 k; the instrument decides whether B is worth its design.*
2. **The digests' cycles a byte.** 4-6 assumed; the A72's multiply latency is not in the repository. The byte counts are exact for the records R0537 measured; *Spooky Town*'s are not measured.
3. ***Spooky Town*'s steps a line**, `H̄`, `P̄` and `R̄`: R0537 measured three other titles (and the drain's cost is title-dependent by 9x).
4. **The step glue** (1.7-4.3 k at SOTA-like steps a line): a static count and the host's `am_machine.c` bucket; no board separation. The largest unmeasured item left after B.
5. **Hook-free versus hooked clean**: no capture compares them (R0548's level-2 sitting was never held).
6. **Whether core 0's clean and draw share cache and bus with the bus loop's own misses** (S1's 113-135 `L2D_CACHE_REFILL` a line): a smaller core 0 working set could also speed the loop; not measurable here.
7. **How the stacked releases add.** R0559 (estimated 5-8 % of B on the audio), R0560, R0561 are other releases' estimates; if they already cover 3.6 k, A and B are margin and robustness (the t = 120 burst, `tmax` 109 k, and the credits' 29-101 ms drift that R0557 measured), not the only way to pass rule L.

## 12. Evidence index (`evidence/`)

| file | what |
|---|---|
| `numbers.py`, `numbers_out.txt` | every figure of sections 1, 3 (the F capture's t = 40 line, the deficit, R0537's `P̄ R̄ H̄`, the clean, the digests) |
| `objdump_fb_on_line_loop.txt` | the draw's store loop (7 instructions a pixel) in the shipped ELF |
| `objdump_clean_loop.txt` | the `dc cvac` loop (4 instructions a line) |
| `objdump_record_digest.txt` | `am_den_record_close` in the shipped ELF (an `eor` and a `mul` a byte) |
| `r0537_pbh_table.txt` | the board table of `P̄ R̄ H̄` with its source line |
| `conflict_surface.txt` | the files R0559, R0560 and R0561 touch, against this release's |
| `f_t40_line.txt` | the shipped image's `t=40s` status line (Spooky Town, R0557) |
| `commands.txt` | how the ELF was built and read (the toolchain, no host timing) |
