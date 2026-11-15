# R0559 Gate 0 - findings (the lazy audio countdown; R-BUS-LAZY, audio first)

**Gate 0 (research, Roadmap section 6). No `src/`, `reference/` or test change; nothing here is ratified.** Model: Sonnet 5.5 (the Gate Model Policy default for Gate 0; the escalation verdict is section 10). Date 2026-11-15. Branch `r0559-gate0`, cut from `main` at `8259b2d8`.
Opened by his words, verbatim: *"R0558 congela, R0559 apri"*, after *"R0558: Q1 b, Q2 audio"*. His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated in R0558 (*"R0558: L1 c0, L2 5, A3 a"*): in every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear.

Evidence classes (R0545's): **MEASURED** (observed, instrument named), **DERIVED** (arithmetic on measured figures), **INFERRED**, **ESTIMATED** (a projection with its basis), **HYPOTHESIS**. Host figures are this host's (a QEMU VM on Apple Silicon, aarch64, 4 CPUs, no PMU), never board units. The evidence directory is `evidence/` (index in section 12).

@@SHORT@@

## 1. Method, sources, and what this record is not

- **Base.** R0558's Gate 0 (`docs/research/r0558_core0/gate0_findings.md`: section 5.1, the corrigenda 13-15, `evidence/lazy_spooky_core0.txt`), R0545's research (`docs/research/r0545_bus_cia/01_findings.md` sections 5.2, 6.2, 7; `releases/R0545_Bus_CIA_Research/`, its `prototype.diff` and tools), ADR-0041 (no amendment exists yet: `docs/adr/0041-audio-quiescence-gate.md` is the clean ratified text), ADR-0029 (the arc table), ADR-0061 Amendment A1 (the drive scheduled: the form of a deferred-evaluation amendment that exists in the repository), R0481's release document, Manifest v2.2 sections 4.4 and 17.3, and R0558's board map (`releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/reading_row1.md`, `s1_map_reading.txt`).
- **A correction to the brief, recorded.** The brief names ADR-0022 as a deferred-evaluation precedent. ADR-0022 (the CIA pair) has **no amendment**: R0545 *proposed* one for the lazy CIA and Francesco parked it. The deferred-evaluation precedent that **exists** is ADR-0061 Amendment A1 (R0467, the drive's event-sampled pins and scheduled boundary, ratified 2026-09-17), whose shape this record's draft follows (status block, Why, decisions, closed event set with a structural check, hash-coverage consequences). ADR-0022's own shape is the model for the CIA's amendment when that release opens.
- **What was measured here.** A throwaway prototype (two forms, section 5) on scratch trees under `/home/francesco/aminds-build/r0559-scratch/` (`git archive` of `main` `8259b2d8` plus a patch); nothing under `src/` or `reference/` of the worktree was touched. The patches are `evidence/prototype_E.diff` (the form the draft amendment proposes) and `evidence/prototype_L1.diff` (R0545's P2 shape, ported to this `main`).
- **The two-family source discipline** (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`): Family A (completeness) is section 3's sweep over the whole AHRM node corpus with `LC_ALL=C /bin/grep -a` and a disposition per node; Family B (weighing) is section 3.3 (what each source is cited for, and the one place where two readings of one sentence exist). The hardware-behaviour claims are cited to the AHRM; WinUAE and vAmiga were **not** consulted (hypothesis-grade only, and nothing here needs a hypothesis: the claim is about the model's own arithmetic, not about an undocumented chip behaviour). Emu68 was not consulted.

## 2. The audio countdown today: where it runs, per colour clock

(`src/machine/am_chipset.c` at `main` `8259b2d8`; line numbers are that file's.)

**The call chain.** `am_bus.c:130` (`enter_one_cck`) -> `am_chipset_tick` (`:7727`) -> `aud_tick` (`:7994`, once per colour clock, after the CIA streams and the VERTB latch, before the disk and the derive block; the order is ADR-0029 D7 and is load-bearing for the derived IPL of the same tick). `am_chipset_tick` has one caller; `aud_tick` has one call site.

**What `aud_tick` does** (`:5763-5818`):
1. `if (aud_quiet == 0x0F) return;` (R0432, ADR-0041 D3): all four channels in state 000, DMA off, counters loaded.
2. For each channel 0..3, ascending (load-bearing, ADR-0041 D2): skip it if its quiet bit is set; if `hpos == $0D + 2x`, `aud_service` (a pending request is served at the channel's slot: reads one word, sets `dma_slot_taken`, delivers it through the write path); then **R0481's fast path** (`:5805-5815`): *in states 010 and 011 with `aud_percnt != 1`, `aud_percnt--` and continue*; otherwise `aud_arc` (the transcribed arc table, `:5431`) and `aud_requiet` (`:5691`).

**What a channel does with a colour clock** (derived from the arc table, ADR-0029 D2, `aud_arc` `:5431-5675`): in 010 and 011, if the counter is not 1, the arc is `percnt--` and nothing else (`:5528`, `:5587`); at 1 it is the transition (reload from `aud_per`, state change, the request, the interrupt, the output byte). A channel in 010/011 therefore changes state once per period, at least 124 colour clocks (node0016), and in between **only the counter moves**.

**The cost** (MEASURED, static): compiled with the board's flags (`aarch64-none-elf-gcc` 15.2.1, `-O3 -mcpu=cortex-a72 -ffreestanding -mgeneral-regs-only`, `evidence/asm_aud_tick_base.txt`; the loop is unrolled inside `am_chipset_tick`), the per-colour-clock audio code executes about **27 instructions per active channel** (the quiet-bit test, the slot compare, the state test, the counter load, decrement and store, the loop control) plus about 13 for the gate and the setup: about **112 instructions a colour clock with four channels active**, 3 with all four quiet. (DERIVED from the listing, counted by hand; section 8 gives the method and its uncertainty.)

## 3. The AHRM basis (Family A: the sweep, the dispositions; Family B: the weighing)

### 3.1 The sweep

`/home/francesco/ahrm_adcd21/txt/` (745 nodes), `LC_ALL=C /bin/grep -a -l -i`, whole corpus, no chapter filter. Patterns and the nodes each returned:

| pattern | nodes |
|---|---|
| `AUDxPER` | 0011, 0016, 00AC, 00AD, 00DF, 00E2, 00F2, 0245 |
| `period counter` | 00F2 |
| `length counter` | 00E4, 00F2 |
| `audio state machine` | 00D5, 00F2 |
| `AUDxLEN` | 0011, 0015, 00DB, 00E2, 00F0, 0245 |
| `AUDxVOL` | 0011, 0017, 00DC, 00E2, 0245 |
| `AUDxLC` | 0011, 0014, 00AB, 00AD, 00DA, 00DB, 00E2, 0245 |
| `percount`, `perfin`, `percntrld`, `lenfin`, `AUDxON`, `AUDxIR`, `AUDxDR` | 00F2 only |
| `Figure 5-8` | 00F2, 01AD |
| `audio channel` (broad) | 41 nodes, the audio chapter (00D5-00F2), the register summary, the ECS nodes and the index |

### 3.2 The dispositions (A-ii)

| node | disposition |
|---|---|
| **00F2** (*The Audio State Machine*) | **used**, read whole: the machine is *"clocked at the clock constant rate (3.58 MHz NTSC)"*; *"transitions such as 010->011->010 occur whenever the period counter counts down to one. The period counter is reloaded at these transitions"*; *"DMA requests and restart requests are transferred to Agnus once each horizontal line, and the data comes back about 14 clock cycles later"*; the symbol list (`percount`: *"count period counter down one latch"*; `perfin`: *"period counter finished (value = 1)"*; `percntrld`: *"reload period counter from back-up latch"*; `lenfin` likewise). |
| **0013** (AUDxDAT), **0014-0017** (AUDxLC/LEN/PER/VOL) | **used**: every audio register is `W` (write-only); `AUDxPER` minimum 124 colour clocks. No register returns a counter. |
| **0170** (DMACON), **0012** (ADKCON/ADKCONR) | **used**: DMACON's `AUDxEN` bits and ADKCON's attach bits are the inputs the arcs read (`aud_on`, `aud_napnav`); their read registers return the written bits, not the counters. |
| **00E1** (stopping the audio DMA), **00E5** (the DMA example), **00E4** (joining tones) | **consulted**: they describe the interrupt timing and the back-up registers; nothing about the period counter's intermediate values. |
| 00DB, 00DC, 00DD, 00DE, 00DF, 00E0, 00E2, 00E6, 00EF, 00F0 | **consulted and irrelevant**: how to program location/length/volume/period, the equal-tempered table, the example waveforms: programming guidance, no statement about the counter's internal visibility. |
| 0011 (alphabetical register summary), 0245 (index), 01AD (list of figures), 00D5, 00D7-00D9, 00DA | **consulted and irrelevant**: tables of contents, indices, chapter introductions. |
| 00AB, 00AC, 00AD | **consulted and irrelevant**: ECS (`AUDxPER` and programmable scan rates, 00AC); out of Roadmap scope (section 12 of the Roadmap). |
| Figure 5-8 (the state diagram's image) | **not re-opened in this Gate, and marked so.** The node text carries the figure's caption only; the arc table is ADR-0029 D2's transcription, verified by three Gate 2 attempts and annotated for SRC-5/SRC-6 (`aud_arc`'s comments). This Gate **changes no arc** and relies on the transcription as ratified. |

No node returned by the sweep is "not read".

### 3.3 The weighing (Family B)

- The **one** sentence the amendment leans on is node00F2's: the counter is clocked at the clock constant rate and the machine changes state *when it counts down to one*. That is the **specific** source for the claim "the countdown is a function of elapsed colour clocks", and it is weighed on its own terms; no tally of other sources is used.
- The claim "no software can read the intermediate counter" is **not** read out of the AHRM as a statement: it follows from the registers' being write-only (nodes 0013-0017, `W`) and from DMACONR/INTREQR/ADKCONR returning their own bits. It is a statement about the **register map**, which the sources do give; it is not a statement the sources make about the counter. The record says so (section 3.4).
- The model's own unobservability facts (`dma_slot_taken`, `AUDxIR` timing) are not hardware claims: they are the model's arcs, ADR-0029, and the amendment preserves them exactly rather than arguing about the hardware.

### 3.4 What the sources do not state (A-v: with what they do state adjacent)

- **Unknown, not guessed:** whether the real Paula's period counter is observable by any means other than its effects (a probe on the chip, a cycle-exact `AUDxDAT`-write race around a transition). The AHRM states the counter's *function* (down-count at the clock constant rate; transition at 1; reload) and the *write-only* register map; it does not state that the intermediate value has no other visible effect, and **nothing in this amendment depends on that**: the deferred quantity is the model's own counter, whose every effect the model exposes (an arc, a request, an interrupt, a sample, a slot claim) is evaluated at its exact colour clock.
- **Unknown:** the exact colour clock within the 14-clock *"comes back about 14 clock cycles later"* at which a requested word arrives. The model's CC-22 (serve at the slot) is ADR-0029's disclosed posture; this amendment preserves it and does not touch it.

## 4. The observation points: a survey of every reader and writer of audio state

**Method.** For the deferred quantity (`aud_percnt`) and for every field the countdown's evaluation feeds, a whole-repository sweep (`grep -rn`, `src/`, `include/`, `tools/`, `tests/`, `releases/`, excluding `reference/`), every hit dispositioned. The deferred quantity is **one field**: `aud_percnt[4]` (`uint16_t`). It is read by:

| reader | where | note |
|---|---|---|
| the engine | `aud_arc` `:5436` (`perfin`), `aud_tick` `:5812`, `aud_requiet` `:5697`, `aud_dat_write_event` `:5329` (writes it, in state 000) | evaluated on **evaluated** colour clocks and in the write path |
| the whole-machine hash | `am_machine.c:1276` (`line_barrier`, a group of the per-line hash, R0520/R0521) | `LH(cs->aud_percnt)`: a reader of the exact value at **every barrier** on the hash images and in the Oracle's `--barrier-groups` |
| `am_chipset_state_equal` | `am_machine.c:1578` | a `memcmp` of the whole chipset (minus `den_rec`): **22 suites** compare machines through it (`tests/machine/test_*`, `releases/R0530`); two machines in the same logical state but with different payment histories would differ |
| research tool | `tools/research/run_guest_hash.c:61` | folds `aud_percnt` into a digest |
| tests | `tests/machine/test_audio_quiescence.c` (15 hits: the invariant `aud_percnt == aud_per` at every colour clock, the golden dump), `tests/machine/test_audio_dma.c` (9 hits) | the R0432 goldens record `percnt` at every colour clock |
| the R0545 harness | `releases/R0545_Bus_CIA_Research/tools/bench_bus.c` | scratch, names old paths |

**Everything else that observes the audio engine**, with the disposition (each searched; none reads the deferred counter):

| observer | site | what it reads | reads `aud_percnt`? |
|---|---|---|---|
| 68000 reads of custom registers | the register class table `am_chipset.c:2696-2720`; `am_chipset_custom_read` `:1047` | audio registers are class WRITE; DMACONR/INTREQR/ADKCONR return `dmacon`/`intreq`/`adkcon` | **no** |
| Copper | `cop_tick` `:4443` | writes only (`am_chipset_custom_write_offset`) | **no** (a writer: see below) |
| INTREQ raise, the derived IPL | `aud_ir` `:5164`, `derive_ipl`; the tick's `changed` flag | raised **inside an arc**, at the arc's colour clock | **no** |
| DMA request and slot claim | `aud_raise_dr` `:5187`, `aud_service` `:5371` (`dma_slot_taken`, `:5402`), read by the Blitter (`blt_tick`, `:7523`) | `aud_dr`, `aud_dmasen` set in arcs; the claim at `hpos == $0D + 2x` | **no** |
| the barrier | the line record (`am_bus.c` `bus_den_close`; `line_barrier`) | the audio output stage's inputs by the tap; the hash (above) | the **hash** only |
| the audio output tap | `am_chipset_audio_inputs` `:7653`, one call at `am_bus.c:294`, every 64th colour clock (`cck % 64`) | `aud_outsample[x]`, `aud_vol[x]` | **no** (they change in arcs and writes) |
| Denise, Paula, presentation | `am_denise.c`, `am_paula.c`, HAL | the line record and the tap's eight values | **no** (`grep` over `src/hal` and `src/machine` outside `am_chipset.c`/`am_machine.c`: no `aud_percnt`) |
| save/restore of state | none in `src/machine` (grep for save/snapshot: only PMU snapshots in the HAL) | - | none exists |
| reset | `am_chipset_reset` `:372` (counters := 0 at `:637-640`, `aud_quiet := 0x0F` at `:700`), reached from `am_machine_reset` (`am_machine.c:219`; the timing is **rewound** first, `:212`) and the RESET instruction (`:682`) | overwrites the counters | **writes** it: the deferred state must be cleared with it |
| init | `am_chipset_init` `:322` | `aud_quiet := 0x0F` | writes |

**Writers that change the premises of a deferral** (every path that can make a quiet channel non-quiet, or change what a skipped colour clock would have done):

- **All register writes reach `am_chipset_custom_write` (`:1338`) and only it**: the 68000 (`am_memory.c:843` -> `am_chipset_custom_write_offset` `:2946`), the Copper (`:4443`), the sprite delivery (`:4797`, not audio) and the audio DMA's own and attach deliveries (`aud_deliver` `:5217`, ADR-0029 D5's *"one spelling, three writers"*). In it: the six AUDx registers of each channel (`:1793-1935`; `aud_per` has exactly one non-reset writer, `:1873`), DMACON (`dmacon` is assigned only through the SET/CLR tail's `*target`; the audio clause is at `:2471`), ADKCON and INTREQ (the same tail). That the six-register rule and the DMACON clause are the whole set of mask-clearing sites is ADR-0041 D2's own claim, **re-verified by grep here**.
- **INTREQ, INTENA and ADKCON writes** change inputs the arcs read (`aud_ip`, `aud_napnav`) **only at an arc** and never the decrement: no payment is needed.

**The conclusion of the survey: the set of places that read or write the deferred counter, or change which channels it applies to, is small and closed:** the evaluated tick, the AUDx write case, the DMACON clause, the barrier hash, `am_chipset_state_equal`, reset/init, and the tests and tools that read the counter. The draft amendment's table D5 is this set. Not a single other consumer of audio state reads it.

@@REST@@
