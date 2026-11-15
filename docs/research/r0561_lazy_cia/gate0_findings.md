# R0561 Gate 0 - findings (the lazy CIA; R-BUS-LAZY, the second half)

**Gate 0 (research, Roadmap section 6). No `src/`, `reference/` or test change; nothing here is ratified.** Model: Sonnet 5.5 (the Gate Model Policy default for Gate 0; the escalation verdict is section 10). Date 2026-11-16 (the session clock says 2026-11-15; the ledger dates this release 2026-11-16). Branch `r0561-gate0`, cut from `main` at `ea11ce18` (its `src/`, `include/`, `reference/`, `tests/` and `tools/` equal `8259b2d8`'s: `git diff --stat 8259b2d8 HEAD` shows `CLAUDE.md` and the milestone file only).
Opened by his *"Parallelo Si"* (after the session proposed R0560, R0561 and an idle-skip research in parallel, integration serialized after R0559, one board visit with stacked images). R0561 is the **second half of R-BUS-LAZY**: R0559 (the audio countdown, ADR-0041 Amendment A1, RATIFIED 2026-11-16) is the first, and its A1.5 states the discipline this amendment cites. His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated in R0558 (*"R0558: L1 c0, L2 5, A3 a"*): in every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear.

Evidence classes (R0545's and R0559's): **MEASURED** (observed, instrument named), **DERIVED** (arithmetic on measured figures), **INFERRED**, **ESTIMATED** (a projection with its basis), **HYPOTHESIS**. Host figures are this host's (a QEMU VM on Apple Silicon, aarch64, 4 CPUs, no PMU), never board units. The evidence directory is `evidence/` (index in section 12).

@@SECTION0@@

## 1. Method, sources, and what this record is not

- **Sources read** (all in this repository): `SIMD_PATHS_MILESTONE_STATE.md` (opening; rows R0545, R0558, R0559, R0561), `docs/guides/GATE0_RESEARCH_PROTOCOL.md`; R0559's draft `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md` (the model, read only; branch `r0559-gate0`, worktree `/home/francesco/aminds-build/r0559-wt`, head `66f718b9`), its three Gate 2 reviews and responses, its findings and evidence; R0545's research (`docs/research/r0545_bus_cia/01_findings.md`, `evidence/prototype.diff` (P1), `evidence/cia_event_statistics.txt`); R0558's findings section 5.1; ADR-0022 and its text on the E clock (D4), the ownership (D2) and the ICR (D5, D7); ADR-0061 Amendment A1 (the drive's event-sampled pins: the closure table P1-P8, the precedent for a deferred evaluation); ADR-0024; Manifest v2.2 sections 4.4 and 17.3; the code at `ea11ce18`.
- **The AHRM** (`/home/francesco/ahrm_adcd21/txt/`, 745 nodes): section 3.
- **WinUAE and vAmiga** were not consulted: nothing here needs a hypothesis-grade cross-check, and the deferred state has no counterpart in them that would be evidence (they step the CIA per tick or by their own event scheme; that is a design, not a hardware fact).
- **What this record is not:** a ratified design (the amendment is a draft; Gate 2 runs after R0559's Gate 3 code is in, so that it reviews against real code, by instruction); a board measurement (none was made: the board is Francesco's alone; section 8 is an estimate); a proof (necessary evidence, section 6; the release's three mandatory proofs are in section 9).
- **The ROM and the diskettes** were read in place. No ROM or ADF bytes are in the evidence.
- **Shared host.** Other agents ran benchmarks on the same four CPUs during every timing run here (the load average read 4-8). Every timing is therefore an **interleaved A/B**, five repetitions, CPU 2 pinned, **process CPU time** (`CLOCK_PROCESS_CPUTIME_ID`) rather than wall time, and carries its spread. A first run on wall time was aborted when the base's own figure doubled (9.7 against 4.2 ms a field, `evidence/ab_runs_aborted_loaded_host.txt`): it is kept, labelled, not used.

## 2. The CIAs today: where each piece runs, per colour clock, per E clock, per line

All line numbers are at `ea11ce18`. **Nothing in this table is changed by this record.**

| activity | where | grain |
|---|---|---|
| **The E clock.** E = CCK/5, phase 0 at reset, derived *statelessly* from the master clock: ADR-0022 D4 (*"The E phase is derived statelessly from the master clock (`cck` arithmetic), not from a counter inside the CIA: it makes CC-3 free, adds no resettable state"*), convention CC-3; the first E is at `cck` 5 (`am_chipset.c:7795-7796`) | `am_chipset_tick`, the CIA block `:7798-7805`: `if (timing->cck % AM_TIMING_E_PERIOD_CCK == 0u)` then `am_cia_e_tick(&cia_a)`, `am_cia_e_tick(&cia_b)` (`:7803-7804`), two non-inlined calls, the statuses discarded by design (`:7782-7790`) | every fifth colour clock (the test every clock) |
| **The timers.** Timer A counts E when START and INMODE = 0; Timer B counts E (INMODE 00), or Timer A's underflow (10, and 11 because CNT idles high, ADR-0022 D7); underflow: ICR bit, `counter := latch`, `pb_toggle ^= 1`, `pb_pulse := 1`, one-shot clears START; the pulses are cleared at the start of the *next* tick | `am_cia.c`: `timer_step` `:99-123`, `am_cia_e_tick` `:125-196`, `icr_raise` `:77-85` | per E tick, per timer that runs |
| **The interrupt line.** `irq_line` rises in `icr_raise` when `icr_data & icr_mask & $1F`; falls only on an ICR *read* (`am_cia_read` `:537-545`) | `am_cia.c` | at an underflow (enabled), an alarm, an SP transfer, a FLAG, an ICR mask write; at an ICR read |
| **`/IRQ` into INTREQ.** Level-sensitive: every colour clock `INTREQ.PORTS` (CIA-A) and `INTREQ.EXTER` (CIA-B) are set while the line is high (`am_chipset.c:8114-8124`, after the CIA block, before the bitplane engine); a write to INTREQ re-latches the same way (`:2495-2506`, R0530) | `am_chipset_tick`, `am_chipset_custom_write` | every colour clock |
| **TOD.** CIA-B's on the line wrap (`timing->hpos == 0`, `:7807-7811`: HSYNC, F-CC3); CIA-A's on the frame wrap (`vpos == 0`, `:7812-7815`: convention CC-2, "VSync or line tick", node012E); the alarm compares after the increment (`am_cia.c:199-228`) | `am_chipset_tick` | once a line (B), once a field (A) |
| **The 68000's accesses.** `am_memory_read8/16/32`, `write8..` reach `timed_byte_read` (`am_memory.c:556-625`) and `timed_byte_write` (`:659-735`) through `cia_for_cycle` (`:250-271`): `am_cia_read` (`:623`), `am_cia_write` (`:700`). A CIA access is an E-synchronised cycle (ADR-0024: 5-9 colour clocks); it lands **after** `am_bus_cpu_cycle` has elapsed the whole cycle, so `enter_one_cck` has completed for the clock `timing->cck` (ADR-0061 A1.2 5: *"the write lands after `am_bus_cpu_cycle` has elapsed the whole ESYNC duration"*). **No other path reads or writes a CIA register**: the Copper and the Blitter cannot address `$BFxxxx`; `am_cia_write` has one caller (`am_memory.c:700`), `am_cia_read` one (`:623`) | `am_memory.c` | 24.5 / 2.2 / 16.5 accesses a field (*Capricorn One* / *State of the Art* / *Workbench 1.3*, R0545 `cia_event_statistics.txt`) |
| **The drive's pins.** `am_chipset_disk_drive_pins` (`:3440-3462`) reads CIA-B PB0, PB1, PB2, PB3, PB7 through `am_cia_port_b_pin` (PB7 is Timer B's output when CRB.PBON). One caller, `am_drive_pins_event` (`am_drive.c:792`), reached from `am_bus_drive_pins_event` (`am_bus.c:1061-1067`) at **three events only** (ADR-0061 A1 D3.3: P1 a PRB write and P2 a DDRB write, `am_memory.c:731-734`, both *after* `am_cia_write`; P3 the RESET instruction, `am_machine.c:736`). *"PB7 is latched solely at a SEL0* edge, where it is read live"* (A1, P5/P6) | `am_chipset.c`, `am_drive.c`, `am_bus.c` | at those events |
| **The disk-sense lines.** `am_chipset_disk_sense` (`:3400-3419`) reads PB3 and writes CIA-A `port_a_input` bits 2-5 (mask `$3C`, `:3419`) before every guest read of CIA-A PRA (`am_memory.c:611-614`); the HAL pushes the sense (`:3718`, mask `$C0`) | `am_chipset.c`, `am_memory.c` | at a PRA read |
| **FLAG.** The drive's word boundary at `word == 0` calls `am_chipset_disk_index` (`:3479-3487`), i.e. `am_cia_flag_input(&cia_b)`: an ICR bit and, if enabled, the line (`am_drive.c:592`; the boundary runs *after* the tick of its clock, so EXTER is seen one colour clock later, disclosed there) | `am_drive.c` | once a revolution while the motor turns |
| **The keyboard serial.** `am_cia_serial_input` (`am_cia.c:311-341`) shifts SP on CNT's rising edge (SPMODE = 0: the *input* direction only) and on the eighth pulse writes SDR and calls `icr_raise(SP)`; `am_cia_sp_pin`, `am_cia_serial_phase`, `am_cia_sp_pulse_take` read `sp_*`, `sdr_bits`. Callers: `am_kbd_model.c:133-191, 483-487, 554` from `am_kbd_model_tick` and the input port's boundary (`am_input_port.c:363-370`; `main.c:2931, 2984`), *between* machine steps in the loop that steps the machine. **Timer A is not the shift clock** (ADR-0022 D5, R0419: the output direction and the SDR-to-CNT loop are deferred; edges are not routed into a timer) | `am_kbd_model.c`, `am_input_port.c` | per keyboard event |
| **Paula's serial port** (`ser_tick`, `am_chipset.c:6524`, called at `:8069`) | a different engine (the RS-232 UART, node013E: *"the RS-232 compatible serial port is controlled by the Paula chip"*): reads no CIA state; **not touched** | per colour clock |
| **Reset.** `am_chipset_init` (`:244`, `memset` then `am_cia_init` `:360-364`); `am_chipset_reset` (`:372`; `am_cia_reset` x2 `:977-981`, which re-initialises: every register to node0153's state); reached from `am_machine_reset` (`am_machine.c:219`; it rewinds the timing first) and the RESET instruction (`:682`; **no** timing rewind); and from `/KBRST` (`am_input_port.c:363-370` -> `am_machine_reset`) | | at reset |
| **The barrier hash.** `line_barrier` (`am_machine.c:1232`), group 4 (`:1297-1300`): `hash_cia` `:1217-1230` hashes every field of both `am_cia_t` (`hash_cia_timer` `:1208-1215`: `counter`, `latch`, `pb_toggle`, `pb_pulse`), once per line; also in the H and W board images (`board_hash.c`) | `am_machine.c` | once per line |
| **State comparison.** `am_chipset_state_equal` (`:1578-1585`): `memcmp` of the whole chipset except `den_rec`, both CIAs included; 25 test files compare through it or an equivalent | `am_machine.c` | tests |
| **The cores schedule** (ADR-0080/0081). The chipset, the CIAs, the memory path and the input boundary are the bus process's: core 0. Denise's replay (core 1), Paula's output, the flip (core 2) read the line record and the audio tap's inputs; **no source file of Denise, Paula or the presentation names a CIA** (grep: `am_denise.c` hits "cia" only inside the word "special"; `src/hal/rpi4` names `cia_a` only at `guest.c:906, 1166` (PA1, the LED: `pra`/`ddra`/`port_a_input`, never a timer) and `main.c:2334` (`am_kbd_bind`)) | | |

**The shape.** The E clock is the one grain at which anything of the CIAs' own advances. Per **colour clock** the CIA work is the `cck % 5` test and the two `irq_line` comparisons. Per **E tick** it is two calls that, on a stopped timer, do ~18 instructions each (R0545 section 3.3, board flags). A timer's counter is **readable** (node0133: *"data read from the timer is the present contents of the timer counter"*), and `pb_pulse`/`pb_toggle` are readable through PB6/PB7 when PBON: **unlike the audio counter, the CIAs' deferred state has observation points that return it to software.** The design must be exact at each.

## 3. The AHRM basis (Family A: the sweep, the dispositions; Family B: the weighing)

### 3.1 The sweep

`/home/francesco/ahrm_adcd21/txt/`, `LC_ALL=C /bin/grep -a -l -i`, the whole corpus, no chapter filter.

| pattern | nodes |
|---|---|
| `Timer A` | 012E 012F 0130 0133 0134 0135 0136 0137 0138 0139 0140 0142 0145 0146 0148 0149 02E1 |
| `Timer B` | 012E 012F 0130 0134 0135 0136 0137 0138 0139 0142 0145 0148 0149 |
| `underflow` | 0133 0136 0139 0140 0142 0146 0148 |
| `one-shot` | 0133 0137 0146 0148 0244 02E1 |
| `TOD` | 0001 000A 000C 012E 012F 013C 0142 0148 0149 02B6 |
| `time of day` | 012E 013C 013D |
| `SDR` | 012E 012F 013E 013F 0140 0141 |
| `CNT` | 00F2 0117 0133 0139 013F 0140 0141 0146 0147 0148 0149 014A 0197 0198 0253 |
| `IRQ` | 0142 014C 0152 |
| `interrupt control register` | 000D 012E 012F 0142 0143 0144 0160 0164 0165 026B 026E |
| `ICR` | 40 nodes (a broad net: the register's name appears in every chapter's tables): 0004 000D 001C 001E 0023 002A 002F 0030 003C 003D 003E 0060 00C7 00D5 00DE 00DF 0103 0104 012A 012B 012E 012F 0134 0142 0143 0144 014F 0172 0173 018B 018F 0193 0194 0198 01AA 01AE 0202 028D 02E1 02E3 |
| `60 Hz` / `50 Hz` / `power line` / `line frequency` | 012E / (none) / (none) / (none) |
| `VSYNC` | 0022 0035 0046 0060 00A6 00AD 00F8 012E |
| `HSYNC` | 0022 0035 0060 00A6 00AD 00F8 |

### 3.2 The dispositions (A-ii)

| node | disposition |
|---|---|
| **0133** (*Interval Timers*) | **used**: *"Each interval timer consists of a 16-bit read-only timer counter and a 16-bit write-only timer latch ... data read from the timer is the present contents of the timer counter"*; the latch *"represents the countdown value which must be counted before the timer reaches an underflow"*. So **the counter is a readable quantity**: the design is exact at every read. |
| **0139** (*Input Modes*) | **used**: Timer A *"can count 02 clock pulses"*; Timer B *"02 pulses, ... timer A underflow pulses, or ... while the CNT pin is held high"*; the latch is loaded *"on any timer underflow, on a force load, or following a write to the high byte ... while the timer is stopped"*. The decrement is **per 02 pulse**. |
| **014D** (*Clock input*) | **used**: *"On the Amiga, [02] is connected to the 680x0 'E' clock. The 'E' clock runs at 1/10 of the CPU clock. ... .709379 Mhz for PAL."* (E = CCK/5, ADR-0022 D4.) |
| **0137**, **0146**, **0148** (*One-shot*, *CRA*, *CRB*) | **used**: one-shot *"will count down from the latched value to zero, generate an interrupt, reload the latched value, then stop"*; START *"is automatically reset (= 0) when underflow occurs during one-shot mode"* (a **register-visible** effect of an underflow: the design must apply it before CRA/CRB is read); the CRB INMODE table (00, 01, 10, 11). |
| **0135**, **0136** (*PB on/off*, *Toggle/pulse*) | **used**: the timer output on PB6/PB7 *"overrides the DDRB control bit"*; *"on every timer underflow, the output can either toggle or generate a single positive pulse of one cycle duration. The toggle output is set high whenever the timer is started, and set low by RES"*. So `pb_toggle` and `pb_pulse` are readable through PRB and are deferred state. |
| **0142** (*ICR*), **0143**, **0144** | **used**: *"Any interrupt will set the corresponding bit in the DATA register. Any interrupt that is enabled by a 1-bit in that position in the MASK will set the IR bit ... and bring the IRQ pin low"*; *"When you read the DATA register, its contents are cleared ... and the IRQ line returns to a high state"*. **The line is what the machine sees; the data bits are what software reads.** |
| **0152** (*IRQ*), **0153** (*RES*) | **used**: /IRQ is *"open drain ... normally off"*; RES: *"The timer control registers are set to zero and the timer latches to all ones. All other registers are reset to zero"* (the reset the design must reproduce, ADR-0022 D5). |
| **013C**, **013D** (*Time of Day*) | **used for the disposition "not deferred"**: *"Positive edge transitions on this pin cause the binary counter to increment"*; the alarm *"for generating an interrupt at a desired time"*; the latch on an MSB read. The TOD pin's source on the A500 is **not stated** (node012E: *"50/60 Hz event counter ... (VSync or line tick)"* for CIA-A; *"Horizontal sync event counter"* for CIA-B): the model's frame wrap for CIA-A is convention CC-2 (ADR-0022 D4, H-9 limb 2). **There is no 50 Hz input in the model**; this amendment does not touch the TOD (one call a line, one a field). |
| **013E-0141** (*the SDR: input, output, bidirectional*) | **used for the disposition "not timer-driven here"**: input mode shifts on CNT's rising edge (013F); **output mode uses Timer A as the baud generator (0140)** and is deferred by ADR-0022 D5 (the SDR-to-CNT loop; no consumer); this model routes no CNT edge into a timer and no timer output into CNT. The keyboard (input direction) is driven from outside, between machine steps. Paula's serial port is node013E's own pointer (*"controlled by the Paula chip; see chapter 8"*): out of scope. |
| **012E** (*the appendix's map*), **012F**, **0130** | **consulted**: the register maps; the timers' units (.709379 MHz PAL); `todlo` "VSync or line tick". |
| **0134**, **0138** (*Start/Stop*, *Force load*) | **used**: START and the LOAD strobe are writes; their effects are applied at the write. |
| **0145**, **0149** (*Control registers; CRB's bitmap*) | **consulted**: the bit maps. |
| **014F**, **0150**, **0151**, **014A**, **0117**, **0197**, **0198** | **consulted and irrelevant to the deferral**: R/W, RS3-RS0, DB7-DB0, the port assignments (014A, 0117: CIA-B PRB = the drive's lines), the keyboard (0197, 0198). Their facts are the model's already-ratified wiring (ADR-0022 D3/D6, ADR-0034, ADR-0055, ADR-0061). |
| **02E1** (*the listing `8520_timing.asm`*), **0244**, **02B6** | **consulted and irrelevant**: an example program (it uses the one-shot idiom ADR-0022 D5 cites), an index entry. |
| 0001, 000A, 000C, 000D, 001C... (the `ICR` and `TOD` nets outside the appendix) | **consulted and irrelevant**: tables of contents, indices, the include-file and register summaries, other chips' interrupt-control registers (`ICR` also names Denise-side and system registers). |
| 0004, 0022, 0035, 0046, 0060, 00A6, 00AD, 00F8 (`VSYNC`/`HSYNC`) | **consulted and irrelevant**: the video chapters; nothing says which pin feeds the CIAs' TOD inputs. |

No node returned by any pattern above is "not read". *(The 40-node `ICR` net's remaining members were each opened for the string and none states anything about the 8520's timers; they are chapter text on interrupts and include files.)*

### 3.3 The weighing (Family B)

- The claims the amendment leans on are **specific** and each has its own source: (a) the timers count 02 = E pulses (0139, 0146, 0148, 014D); (b) an underflow's effects (0133, 0137, 0139, 0142, 0146, 0148); (c) the counter is readable (0133); (d) the toggle/pulse outputs (0135, 0136); (e) ICR (0142). They are weighed one by one; no tally.
- **The deferral does not rest on any statement about unobservability.** Unlike the audio counter, the CIA's deferred state **is** observable, and the design is therefore *exact at every observation*: a CPU read of any register, the pin reads, the interrupt line at its own colour clock, the barrier hash. The amendment claims equivalence of the machine's model, not a hardware property.
- **What the sources do not state (A-v):** (1) **Unknown:** the 8520's own timing of a counter read against the E clock edge (whether a read at the same instant as a decrement sees the value before or after it): the model's convention is the ratified one (the access lands after the clock's tick: ADR-0024, ADR-0022 D4, CC-3) and this amendment preserves it exactly, adding no claim. (2) **Unknown:** the real part's TOD pin source (above). (3) The MOS 8520 datasheet is not an admitted source (ADR-0022 CC-5); nothing here needs it.

## 4. The observation points: a survey of every reader and writer of CIA state

Method: `grep` of `cia_a`, `cia_b`, `am_cia_`, and every `am_cia_t` member name over `src/`, `include/`, `tools/`, `tests/` and `releases/*/tests/`; comments stripped by eye where they name a symbol. The **deferred quantities** are exactly those a pure run of E ticks moves, or an underflow moves, inside `am_cia_t`: **`ta.counter`, `tb.counter`, `ta.pb_pulse`, `tb.pb_pulse`** (a pure tick clears them), and, **if a timer underflows without the line being enabled**, `ta/tb.pb_toggle`, the **TA/TB bits of `icr_data`**, the **START bit of `cra`/`crb`** (one-shot) and the reload of the counter. Everything else in the struct (ports, DDRs, latches, `crx` other than START, TOD, alarm, SDR, shift state, `icr_mask`, `irq_line`, `port_*_input`) is moved only by writes, by the keyboard/drive/TOD seams, or by an *enabled* underflow, which the design never defers.

**Observers of the deferred quantities (the set to be closed):**

| id | site (base `ea11ce18`) | what reads or changes them |
|---|---|---|
| **C1** | `am_chipset_tick`, the CIA block (`am_chipset.c:7798-7805`) | the E tick itself: the evaluated tick |
| **C2** | `am_memory.c` `timed_byte_read` (`:623`) -> `am_cia_read` | every register read: TALO..TBHI (counters), CRA/CRB (START), ICR (data), PRB (the toggle/pulse through PBON); a read of ICR also **clears** `icr_data` and `irq_line` |
| **C3** | `am_memory.c` `timed_byte_write` (`:700`) -> `am_cia_write` | every register write: a write to CRA/CRB/TxLO/TxHI/ICR (mask) changes what runs, what is enabled, the counters |
| **C4** | `am_cia_port_b_pin` (`am_cia.c:424-430`, `prb_read` `:243-259`) via `am_chipset_disk_drive_pins` (`:3440-3462`, PB7) | the pin level of PB6/PB7 under PBON; **read at events P1-P3 only** (section 2), each *after* the write or the reset that raised it |
| **C5** | `line_barrier` (`am_machine.c:1232`), `hash_cia` (`:1217-1230`) | the barrier hash: every field of both CIAs, once a line |
| **C6** | `am_chipset_state_equal` (`am_machine.c:1578-1585`) | `memcmp` of the chipset: the CIAs' bytes |
| **C7** | `am_chipset_init` (`:244`, `:360-364`), `am_chipset_reset` (`:977-981`) | the reset of the CIAs and of any new state |
| **C8** | tests and tools that read `m.chipset.cia_a.ta.counter`, `.tb.counter`, `.ta.pb_pulse`, `.icr_data` (the TA/TB bits), `.cra`/`.crb` (START) directly | the representation, not the model: `tests/machine/test_machine_cia.c:497-527` (the counter after stepping), `test_disk_sense.c:559` (`ta.pb_pulse`), `test_machine_interrupts.c:680`, `test_disk_drive.c:729, 892` (`icr_data`: FLAG and an enabled line, not deferred), `test_cia_core.c` (a bare `am_cia_t` stepped by `am_cia_e_tick`: **unaffected**, the lazy state lives in the chipset); the exact list is Gate 3's grep |

**Not observation points of the deferred quantities, with the reason** (each searched; none reads a deferred field):

- **`irq_line` and the INTREQ latch** (`:8114-8124`, `:2505-2506`): `irq_line` is moved only where the design evaluates live (an enabled underflow's tick, an alarm, SP, FLAG, an ICR write, an ICR read). **A deferred underflow of a source whose mask bit is clear cannot move it**: `icr_raise` sets the line only if `icr_data & icr_mask & $1F` becomes non-zero, and a mask bit can only change through an ICR write, which is an observation point (C3) that applies the deferred ticks *first*. The case is proved in section 5.3.
- **TOD** (`:7807-7815`) and its alarm: moves `tod`, `icr_data.ALARM`, `irq_line`; reads no timer state.
- **The keyboard seam** (`am_cia_serial_input`, `sp_pin`, `serial_phase`, `sp_pulse_take`): reads `cra` **bit 6 (SPMODE) only** (`am_cia.c:347`), which no underflow changes (an underflow clears START only, `timer_step` `:99-123`), and calls `icr_raise(SP)` (commutes with a deferred TA/TB bit: section 5.3).
- **FLAG** (`am_chipset_disk_index`): `icr_raise(FLAG)`: the same.
- **The overlay and the LED** (`am_cia_port_a_pin` on CIA-A, `am_machine.c:740`, `am_memory.c:706`, `guest.c:906, 1166`): `pra`, `ddra`, `port_a_input`, never a timer.
- **The disk-sense lines** (`am_chipset_disk_sense`): PB3 (`prb`/`ddrb`, not under PBON) and `port_a_input` bits 2-5.
- **Denise, Paula, the presentation, the governor, the cores' queues:** consume the line record; no CIA field enters the record (section 2, grep).
- **A savestate, a debugger, a dump of the chipset or machine as bytes:** none in `src/machine` (R0559 findings section 4 searched this; re-read here: the same); the **whole-representation operations** (`memcmp`, `memcpy`, `memset`, `sizeof` of a chipset or machine) are the amendment's structural check level (d), as in A1.5.
- **`am_cia_e_tick` and `am_cia_tod_tick` called directly by tests** on a bare `am_cia_t`: the unit tests of the chip (`test_cia_core.c` and the like) step an instance by hand; **the deferred state lives in `am_chipset_t`, not in `am_cia_t`**, so they are untouched (a design consequence, section 5.1).
