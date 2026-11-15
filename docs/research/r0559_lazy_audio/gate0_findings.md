# R0559 Gate 0 - findings (the lazy audio countdown; R-BUS-LAZY, audio first)

**Gate 0 (research, Roadmap section 6). No `src/`, `reference/` or test change; nothing here is ratified.** Model: Sonnet 5.5 (the Gate Model Policy default for Gate 0; the escalation verdict is section 10). Date 2026-11-15. Branch `r0559-gate0`, cut from `main` at `8259b2d8`. **Revision 4, 2026-11-16: Gate 2 PASS (attempt 3), awaiting his ratification.** (Revision 2 followed the blind Gate 2 attempt 1, which BLOCKED revision 1 (`releases/R0559_Lazy_Audio/docs/gate2_review_1.md`; what changed: `gate2_response_1.md`).** Revision 1's claim that two mutants were equivalent in effect (M3) is **withdrawn** (section 7); the prototype used from section 6 on is **E2** (E with a non-mutating barrier and the accessor); the harness observes after every write; section 8's "floor" is withdrawn.
Opened by his words, verbatim: *"R0558 congela, R0559 apri"*, after *"R0558: Q1 b, Q2 audio"*. His goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L as restated in R0558 (*"R0558: L1 c0, L2 5, A3 a"*): in every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear.

Evidence classes (R0545's): **MEASURED** (observed, instrument named), **DERIVED** (arithmetic on measured figures), **INFERRED**, **ESTIMATED** (a projection with its basis), **HYPOTHESIS**. Host figures are this host's (a QEMU VM on Apple Silicon, aarch64, 4 CPUs, no PMU), never board units. The evidence directory is `evidence/` (index in section 12).

## 0. The short version

1. **What the audio countdown costs today (MEASURED, static and counted).** One call to `aud_tick` per colour clock; with the four channels in output states (*Spooky Town*: 3.92 non-quiet channels on average, 97.8 % of colour clocks) 99 % of the channel visits are R0481's fast path, `percnt--`, inside a loop of about **112 instructions a colour clock** as the board's compiler lays it out (27 per active channel). That is 24 k of the 151-156 k instructions core 0 executes a line on the unpaced board windows: **16 % of core 0's instructions**, which agrees with the host sampler's 15 % of its time (R0558 section 2).
2. **What is deferred, and what observes it (sections 2, 4).** One field, `aud_percnt`. Every arc, request, interrupt, sample and slot claim stays at its exact colour clock. The places that read or write the counter, or change which channels it applies to, are **seven and closed**: the evaluated tick, the AUDx write case, the DMACON clause, the barrier hash, `am_chipset_state_equal`, reset/init, and the tests and tools that read it. No 68000 or Copper read, no interrupt, no DMA request, no tap and no other core reads it. The draft amendment (`releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md`) makes the set a table, renames the field so that a new reader cannot name the old one unseen, and adds a structural check.
3. **The design (section 5.1).** A debt of skipped colour clocks and a horizon in colour clocks, both counted in calls of `aud_tick`, no clock read: a skipped clock is `left--; debt++`; a payment subtracts the debt from the non-quiet channels; an evaluated clock pays, runs the **unchanged** loop and recomputes the horizon. The audio slot window ($0D-$13) is always evaluated.
4. **The gain on the host (MEASURED, section 5.2).** Core 0 alone, host ns a line: ***Spooky Town* -8.8 %** (forest, t = 30-40, -8.3 %; credits, t = 300-345, -6.4 %), ***Capricorn One* -9.1 %**, ***State of the Art* -6.4 %**, *Workbench 1.3* nil (its channels are quiet on 100 % of the colour clocks). Whole serial run: -5.5 %, -6.2 %, -3.8 %, -0.3 %. Stable at three function alignments. **92 % of *Spooky Town*'s colour clocks are skipped**; its player writes the audio registers **707 times a field**, each write a payment and a re-evaluation. R0558's -11.2 % for R0545's prototype is not reproduced by the form proposed here (-8.8 %): L1 is within a point of it (section 5.2).
5. **Exactness on the prototype (MEASURED, section 6).** End-state and rows+audio digests, the per-cycle bus trace, manifest/rows/audio and the **whole-machine hash at every line (5,772,000 barriers on *Spooky Town*)** identical to the unchanged machine's on all four titles (measured on E; E2's barrier stream re-checked, section 6); `oracle frames` and `oracle audio` against the Reference VERDICT PASS on all four (18,500 *Spooky Town* fields exact); a differential harness against the Reference **equal over 80 million colour clocks** of random programs, observing **after every write, every reset and every tick**, with the draft's three invariants asserted **as stated** (revision 3: invariant 1 including reset, tracked from the last event; 0 violations on the correct prototype; revision 2's check was a weaker property and said nothing about reset, section 6). Mutants (section 7): 11 deliberate defects of revision 1 plus the reviewer's M13 and three more; the per-line hash and the harness catch **different** ones. **Revision 1's claim that M3 is equivalent in effect was wrong** (a Copper DMACON write on a step's last colour clock reaches the line barrier before any audio tick); only **M9 is equivalent** (section 7).
6. **The board gain is an ESTIMATE (section 8): about 6.5-12.5 k cycles a line on *Spooky Town* if the removed instructions retire at between the A72's width and the core's mean IPC, against a worst-window deficit of 3.6 k (t = 40) and about 1 k in the credits.** 6.5 k is **not a floor**: IPC 3 bounds the issue time of the removed instructions, not the saving; layout effects (R0460: 6.9 % from one flag) exceed the 3.8 % deficit; the counts are non-LTO. On the host the whole-run gain survives `-flto` (*Spooky Town* -6.6 %, *Capricorn One* -7.5 %, *State of the Art* -4.0 %; section 5.3). Not measured; R0545 and R0558's warning against carrying the host figure stands. It does not cover the t = 120 burst.
7. **Escalation verdict (section 10): genuinely new mechanism. Gate 2 blind on Opus, Gate 3 on Opus.**
8. **Not established (section 11):** the board gain; Figure 5-8 was not re-opened (no arc changes); the real chip's counter visibility (nothing depends on it); the cores schedule on two titles and one seed only (section 6).

## 1. Method, sources, and what this record is not

- **Base.** R0558's Gate 0 (`docs/research/r0558_core0/gate0_findings.md`: section 5.1, the corrigenda 13-15, `evidence/lazy_spooky_core0.txt`), R0545's research (`docs/research/r0545_bus_cia/01_findings.md` sections 5.2, 6.2, 7; `releases/R0545_Bus_CIA_Research/`, its `prototype.diff` and tools), ADR-0041 (no amendment exists yet: `docs/adr/0041-audio-quiescence-gate.md` is the clean ratified text), ADR-0029 (the arc table), ADR-0061 Amendment A1 (the drive scheduled: the form of a deferred-evaluation amendment that exists in the repository), R0481's release document, Manifest v2.2 sections 4.4 and 17.3, and R0558's board map (`releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/reading_row1.md`, `s1_map_reading.txt`).
- **A correction to the brief, recorded.** The brief names ADR-0022 as a deferred-evaluation precedent. ADR-0022 (the CIA pair) has **no amendment**: R0545 *proposed* one for the lazy CIA and Francesco parked it. The deferred-evaluation precedent that **exists** is ADR-0061 Amendment A1 (R0467, the drive's event-sampled pins and scheduled boundary, ratified 2026-09-17), whose shape this record's draft follows (status block, Why, decisions, closed event set with a structural check, hash-coverage consequences). ADR-0022's own shape is the model for the CIA's amendment when that release opens.
- **What was measured here.** A throwaway prototype (two forms, section 5) on scratch trees under `/home/francesco/aminds-build/r0559-scratch/` (`git archive` of `main` `8259b2d8` plus a patch); nothing under `src/` or `reference/` of the worktree was touched. The patches are `evidence/prototype_E.diff` (the form the draft amendment proposes) and `evidence/prototype_L1.diff` (R0545's P2 shape, ported to this `main`).
- **The two-family source discipline** (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`): Family A (completeness) is section 3's sweep over the whole AHRM node corpus with `LC_ALL=C /bin/grep -a` and a disposition per node; Family B (weighing) is section 3.3 (what each source is cited for, and what it is not). The hardware-behaviour claims are cited to the AHRM; WinUAE and vAmiga were **not** consulted (hypothesis-grade only, and nothing here needs a hypothesis: the claim is about the model's own arithmetic, not about an undocumented chip behaviour). Emu68 was not consulted.

## 2. The audio countdown today: where it runs, per colour clock

(`src/machine/am_chipset.c` at `main` `8259b2d8`; line numbers are that file's.)

**The call chain.** `am_bus.c:130` (`enter_one_cck`) -> `am_chipset_tick` (`:7727`) -> `aud_tick` (`:7994`, once per colour clock, after the CIA streams and the VERTB latch, before the disk and the derive block; the order is ADR-0029 D7 and is load-bearing for the derived IPL of the same tick). `am_chipset_tick` has one caller; `aud_tick` has one call site.

**What `aud_tick` does** (`:5763-5818`):
1. `if (aud_quiet == 0x0F) return;` (R0432, ADR-0041 D3): all four channels in state 000, DMA off, counters loaded.
2. For each channel 0..3, ascending (load-bearing, ADR-0041 D2): skip it if its quiet bit is set; if `hpos == $0D + 2x`, `aud_service` (a pending request is served at the channel's slot: reads one word, sets `dma_slot_taken`, delivers it through the write path); then **R0481's fast path** (`:5805-5815`): *in states 010 and 011 with `aud_percnt != 1`, `aud_percnt--` and continue*; otherwise `aud_arc` (the transcribed arc table, `:5431`) and `aud_requiet` (`:5691`).

**What a channel does with a colour clock** (derived from the arc table, ADR-0029 D2, `aud_arc` `:5431-5675`): in 010 and 011, if the counter is not 1, the arc is `percnt--` and nothing else (`:5528`, `:5587`); at 1 it is the transition (reload from `aud_per`, state change, the request, the interrupt, the output byte). A channel in 010/011 therefore changes state once per period, and in between **only the counter moves**. (node0016 *advises* that the smallest period placed in `AUDxPER` should be 124 colour clocks; it is advice, not a hardware clamp, and the model stores and runs **any** period, `am_chipset.c:1866-1872`, ADR-0029 D2/F-17, so this record and the design are correct for every value, 0 and 1 included, and the harness drives periods 0-5.)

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
| `audio channel` (a broad net, not a name of a register or signal) | 36 nodes: 0004, 0005, 0012-0017, 002F, 0036, 0060, 00AB-00AD, 00D5, 00D7-00E1, 00E6, 00E7, 00EF, 016B, 016F, 01AC, 01B6, 01BA, 01F0, 023F, 0245 |

### 3.2 The dispositions (A-ii)

| node | disposition |
|---|---|
| **00F2** (*The Audio State Machine*) | **used**, read whole: the machine is *"clocked at the clock constant rate (3.58 MHz NTSC)"*; *"transitions such as 010->011->010 occur whenever the period counter counts down to one. The period counter is reloaded at these transitions"*; *"DMA requests and restart requests are transferred to Agnus once each horizontal line, and the data comes back about 14 clock cycles later"*; the symbol list (`percount`: *"count period counter down one latch"*; `perfin`: *"period counter finished (value = 1)"*; `percntrld`: *"reload period counter from back-up latch"*; `lenfin` likewise). |
| **0013** (AUDxDAT), **0014-0017** (AUDxLC/LEN/PER/VOL) | **used**: every audio register is `W` (write-only); `AUDxPER`: node0016 says *"The minimum period is 124 color clocks"* and that *"the smallest number that **should** be placed in this register is 124"* (advice; node00F2:57-59 itself says what happens when the rate is set higher than the maximum - the two samples in the buffer register are repeated - so the node treats shorter periods as legal). No register returns a counter. |
| **0037** (INTREQ/INTREQR) | **used**: INTREQR returns the written audio interrupt bits, not a counter. |
| **0170** (DMACON), **0012** (ADKCON/ADKCONR) | **used**: DMACON's `AUDxEN` bits and ADKCON's attach bits are the inputs the arcs read (`aud_on`, `aud_napnav`); their read registers return the written bits, not the counters. |
| **00E1** (stopping the audio DMA), **00E5** (the DMA example), **00E4** (joining tones) | **consulted**: they describe the interrupt timing and the back-up registers; nothing about the period counter's intermediate values. |
| 00DB, 00DC, 00DD, 00DE, 00DF, 00E0, 00E2, 00E6, 00EF, 00F0 | **consulted and irrelevant**: how to program location/length/volume/period, the equal-tempered table, the example waveforms: programming guidance, no statement about the counter's internal visibility. |
| 0011 (alphabetical register summary), 0245 (index), 01AD (list of figures), 00D5, 00D7-00D9, 00DA | **consulted and irrelevant**: tables of contents, indices, chapter introductions. |
| 00AB, 00AC, 00AD | **consulted and irrelevant**: ECS (`AUDxPER` and programmable scan rates, 00AC); out of Roadmap scope (section 12 of the Roadmap). |
| Figure 5-8 (the state diagram's image) | **not re-opened in this Gate, and marked so.** The node text carries the figure's caption only; the arc table is ADR-0029 D2's transcription, verified by three Gate 2 attempts and annotated for SRC-5/SRC-6 (`aud_arc`'s comments). This Gate **changes no arc** and relies on the transcription as ratified. |
| 002F (DMACON), 0036 (INTENA/INTENAR), 0060 (register summary, address order), 016B and 016F (the audio interrupts and their priorities) | **used**: the inputs and outputs of the arcs (`AUDxEN` in DMACON; the audio *block finished* interrupt bits 7-10 in INTENA/INTREQ; the interrupt priority list). None names or returns the period counter. |
| 00E7 (modulating sound), 01BA (attach mode), 01B6, 01F0 (glossary) | **consulted**: the attach mode's target is the next channel's period or volume latch (ADR-0029 D5, `aud_attach`), which the model delivers through the write path; no statement about the counter. |
| 0004, 0005, 01AC (the include file of register names), 023F (list of tables) | **consulted and irrelevant**: system overview, memory overview, an include file, a table list. |

No node returned by any pattern above is "not read".

### 3.3 The weighing (Family B)

- The **one** sentence the amendment leans on is node00F2's: the counter is clocked at the clock constant rate and the machine changes state *when it counts down to one*. That is the **specific** source for the claim "the countdown is a function of elapsed colour clocks", and it is weighed on its own terms; no tally of other sources is used.
- The claim "no software can read the intermediate counter" is **not** read out of the AHRM as a statement: it follows from the registers' being write-only (nodes 0013-0017, `W`) and from DMACONR, INTREQR (node0037) and ADKCONR returning their own bits. It is a statement about the **register map**, which the sources do give; it is not a statement the sources make about the counter. The record says so (section 3.4).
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

## 5. The deferred design, and its gain on the host (MEASURED, four titles)

### 5.1 What was built (a throwaway prototype, on scratch trees, never in `src/`)

Three forms, on `main` `8259b2d8`, each in the same three files (`am_chipset.h`, `am_chipset.c`, `am_machine.c`), about 60 lines each:

- **L1** (`evidence/prototype_L1.diff`): R0545's P2 shape, ported. A base clock `aud_base_cck` and an absolute `aud_skip_until`; a skipped colour clock is a compare of `timing->cck` against `skip_until`; a payment subtracts `cck_now - base`.
- **E** (`evidence/prototype_E.diff`): **the form the draft amendment proposes.** A debt and a horizon, `aud_lazy_debt` and `aud_lazy_left`, both counted in *calls of `aud_tick`*; a skipped colour clock is `left--; debt++`; a payment subtracts `debt` from every non-quiet channel's counter and clears the debt; an evaluated colour clock pays, runs the **unchanged** loop and recomputes `left = min(counter) - 1` (0 unless every non-quiet channel is in 010/011 with a counter other than 0). It reads **no clock**.
- **F** (`evidence/prototype_F_vs_E.diff`; a `(debt, span)` variant): the horizon as a span that the payment shrinks. Measured for the single-store skip; equal to E within noise (5.2); not proposed (a payment that forgot to shrink the span would extend the horizon past an arc; E's payment cannot).

The two forms (L1, E) were chosen to answer one question: **does leaving the clock out cost anything?** It does not (5.2). L1 has the defect of every clock-based form: a machine reset rewinds the timing (`am_machine.c:212`) and the base clock must be rewound with it, and any test or tool that ticks a chipset with a hand-built timing must make the clock advance by exactly one. E has neither.

**A defect of my own first form, found by reading before any run.** My first E stored a span (how many clocks past the last evaluation may be skipped) and a debt, and its payment cleared the debt without shrinking the span. Called from the barrier hash, in the middle of a horizon, that payment would have *restored* the skip budget and the next arc would have been skipped. It was never built or run: the form was changed to `(debt, left)`, whose payment does not touch `left`, before the first compile. It is recorded because it is exactly the class of fault R0545's per-line hash exists to catch, and because F (the span form with the shrink, built later) shows the correct span form costs the same: the choice of E is for reviewability, not speed.

**E2 (revision 2, `evidence/prototype_E2.diff`):** E with the barrier made non-mutating - `line_barrier` hashes four `am_chipset_aud_percnt` calls (the accessor: stored minus debt for a non-quiet channel) in the stored array's place, the same 8 bytes - and no flush in `am_machine.c`. The timing runs of 5.2-5.4 are of E (their code path has no barrier hash, so E and E2 time identically); everything that reads the barrier (sections 6 and 7) is E2.

### 5.2 The host gain (MEASURED)

**Whole serial run, interleaved A/B** (`evidence/ab_runs.txt`, `ab_summary.txt`; `tools/ab.sh`, `tools/summ.py`): `am_machine_step` loop, trivial sinks, presentation log on, no hashing; the Release build (`-O3`, the CMake default), one CPU pinned (CPU 2), three repetitions each, builds alternated. Host ms per field, mean (sd), change against the unchanged machine, **the end-state digest identical in every run**:

| title (fields) | L1: run 1, run 2 | **E: run 2, run 3** | F: run 3 |
|---|---:|---:|---:|
| *Spooky Town* (6,000) | -6.3 %, -6.1 % | **-5.5 %, -5.7 %** | -4.5 % (sd 1.7 %) |
| *Capricorn One* (3,000) | -7.3 %, -6.2 % | **-6.2 %, -6.5 %** | -7.1 % |
| *State of the Art* (3,000) | -4.2 %, -4.1 % | **-3.8 %, -3.1 %** | -4.4 % |
| *Workbench 1.3* (2,000) | -0.9 %, +0.6 % | **-0.3 %, +1.0 %** | +0.7 % |

(Three A/B runs, each with the unchanged machine as its base: run 1 base and L1; run 2 base, L1 and E; run 3 base, E and F. The unchanged machine's means were 4.22-4.26 ms a field on *Spooky Town*, 2.66-2.69 on *Capricorn One*, 3.49-3.50 on *State of the Art*, 3.02-3.13 on *Workbench 1.3*; the absolute figures are in `evidence/ab_summary.txt`. The sd between repetitions, 0.04-1.9 %, is the noise. *Workbench 1.3*'s four channels are quiet - `aud_quiet == 0x0F` on 100 % of the colour clocks, section 5.4 - so no gain is expected and none is found.) **A change below the layout and repetition noise is reported as nil, not as a small gain** (R0460, R0545 section 6.5).

**Core 0 alone** - the bus process, the quantity that is late on the board: R0555's `lineprof.patch` on the same trees (the patch stamps each line's close and times each Denise replay; core 0's cost is a field's wall time minus Denise's replay time; `tools/lp_run.sh`, `tools/lp_summ.py`, `evidence/lp_*_summary.txt`), E against the unchanged machine, one run each, serial, host ns **per line**, the end-state digests equal (`b47e47fc6b53fac7` for *Spooky Town*, as R0558's):

| title and stretch (t = field / 50) | unchanged | E | change |
|---|---:|---:|---:|
| ***Spooky Town*, all, t = 5-370** | 8,547 | 7,795 | **-8.8 %** |
| forest, t = 30-40 (where the board is over B) | 9,456 | 8,668 | **-8.3 %** |
| calm, t = 60-95 | 8,675 | 7,745 | -10.7 % |
| cathedral, t = 115-125 | 8,761 | 7,938 | -9.4 % |
| Denise-heavy, t = 145-165 | 8,848 | 8,036 | -9.2 % |
| **credits, t = 300-345 (where the board is over B)** | 8,283 | 7,750 | **-6.4 %** |
| quiet end, t = 265-280 | 7,427 | 6,897 | -7.1 % |
| *Capricorn One*, t = 5-60 | 6,906 | 6,276 | **-9.1 %** |
| *State of the Art*, t = 5-60 | 7,837 | 7,337 | **-6.4 %** |
| *Workbench 1.3*, t = 5-60 | 7,459 | 7,407 | -0.7 % (nil) |

Denise's replay cost is the same in both runs (`d` 5,860 against 5,892 ns a line, the noise): the change is core 0's alone. **R0558's figure for R0545's prototype on the earlier `main`, -11.2 % of core 0 on *Spooky Town*, is not reproduced by the form this record proposes (-8.8 %)**: L1 is about 0.6 points of the whole run better than E in the A/B above (about 1 point of core 0), inside the repetition noise of that A/B but in the same direction in all three demos; and R0558's baseline `main` (`548d4dbb`) differs from this one by R0556's and R0557's code. I report E's figure, the one that would ship.

### 5.3 Layout robustness

The A/B was repeated at two more function alignments (`-falign-functions=16` and `=64`; R0460 measured one build flag at 6.9 % and traced it to the relative placement of hot code), unchanged machine against E, two repetitions each, CPU 2 pinned, the end-state digests equal in every pair (`evidence/alignment_ab.txt`). Other jobs (the Oracle's audio comparison, mutant builds) shared the host during part of this run, so the spread is larger than in 5.2 (sd up to 1.4 %).

| title | alignment 16 | alignment 64 | default (5.2) |
|---|---:|---:|---:|
| *Spooky Town* (4,000) | -5.5 % | -5.0 % | -5.5 % |
| *Capricorn One* (2,500) | -7.9 % | -5.2 % | -6.2 % |
| *State of the Art* (2,500) | -4.6 % | -4.2 % | -3.8 % |

The gain is stable across the three layouts to about two points on the demos, as R0545 found for its own prototype. (*Workbench 1.3* at 500 fields is a boot and its sd reaches 5 %: not a measurement; at the default layout and 2,000 fields it is nil, 5.2.) **Under `-flto`, the board's build, on the host** (revision 2, Gate 2 C12; `evidence/ab_lto.txt`): both sides built with `-O3 -flto` (host gcc 14, not the board's `aarch64-none-elf-gcc` 15.2.1), E against the unchanged machine, two repetitions, the end-state digests equal: ***Spooky Town* -6.6 %** (3.997 to 3.731 ms a field), ***Capricorn One* -7.5 %**, ***State of the Art* -4.0 %**, *Workbench 1.3* -1.4 % (sd 1.6-2.2 %: nil). The whole-run gain survives `-flto` at the size it has without it (-5.5 %, -6.2 %, -3.8 %); that is a host fact about this compiler, and says nothing about the A72's instruction counts under the board's LTO, which remain non-LTO in section 8.

### 5.4 Where the gain comes from (MEASURED, counters in the bus process, `evidence/counters.txt`)

Counters in `aud_tick` (a scratch build, `-DR0559_STATS`), the whole of each title, the same machine states as the unchanged run (the end-state digests equal):

| title | colour clocks | all four quiet (`aud_quiet == 0x0F`) | non-quiet clocks: active channels a clock | channel visits on R0481's fast path | arcs |
|---|---:|---:|---:|---:|---:|
| *Spooky Town* (18,500 fields) | 1.31 G | **2.2 %** | **3.92** | 99.04 % | 0.96 % of visits |
| *Capricorn One* (3,000) | 212.6 M | 32.6 % | 3.86 | 99.72 % | 0.28 % |
| *State of the Art* (3,000) | 212.5 M | 47.6 % | 3.75 | 99.55 % | 0.45 % |
| *Workbench 1.3* (2,000) | 141.6 M | **100 %** | - | - | - |

With the lazy countdown (L1's counters, the same states; E skips the same colour clocks):

| title | skipped (pure countdown) | evaluated: slot window | evaluated: at an event or unarmed | payments by writes (a flush per AUDx or DMACON write) |
|---|---:|---:|---:|---:|
| *Spooky Town* | **92.4 %** | 38.5 M of 1.31 G (2.9 %) | 31.4 M (2.4 %) | 13.1 M: **707 a field** |
| *Capricorn One* | 64.6 % | 2.1 % | 0.7 % | 776 k: 259 a field |
| *State of the Art* | 49.9 % | 1.6 % | 0.9 % | 910 k: 303 a field |

**Readings.** (1) *Spooky Town* keeps four channels in output states on 98 % of colour clocks, and 99 % of its channel visits are R0481's fast path: the unchanged machine spends almost all of its audio time on `percnt--` and the loop around it. (2) The lazy form skips 92 % of the colour clocks outright; the 8 % that run are the slot window (3.1 % of every line is the window by construction), the arcs, and the colour clock after a write. (3) **The player writes audio registers 707 times a field** (about 2.3 a line): each write pays (a four-channel loop) and clears the horizon, so the next colour clock runs the full loop and recomputes the horizon (about 160 instructions); that is under 2 % of the instructions saved (about 360 a line against 19 k) and is inside the measured figures above. (4) *Workbench 1.3* never plays: nothing to defer.

### 5.4b The CIA re-measured on this `main` (revision 2, Gate 2 C13; host, throwaway tree)

His *"Q2 audio"* rested on R0558's host figures on the earlier `main`: audio -11.2 %, CIA -8.4 % of core 0 on *Spooky Town*. On this `main` (`8259b2d8`), the same instrument (R0555's `lineprof.patch`, 18,500 fields, serial, host ns a line), R0545's lazy-CIA prototype ported with offsets and the audio prototype E: **CIA -7.7 %, audio -8.8 %** of core 0 (`evidence/cia_remeasure.txt`). By stretch: forest (t = 30-40) audio -8.3 % against CIA -5.4 %; credits (t = 300-345) audio -6.4 % against **CIA -8.2 %**; calm audio -10.7 % against -6.4 %. Whole serial run, three repetitions: audio -5.5 %, CIA -4.6 %. **The margin for audio first has narrowed from 2.8 points to 1.1, and in the credits, one of the two stretches that are over B on the board, the CIA prototype is ahead. These core-0 figures are one run each, against unchanged-machine baselines that differ by 1.0 % overall (8,547 against 8,464 ns a line) and 2.3 % in the forest (9,456 against 9,240): the 1.1-point margin is within this instrument's run-to-run spread, and the forest's 2.9 points sit on a 2.3 % difference between baselines.** **The interleaved A/B is the better instrument** (revision 3, `evidence/cia_audio_repeat.txt`, with the caveat that one other job, the invariant-1 harness run, shared the host on CPU 3 for part of it: base, audio E2 and the CIA prototype, five repetitions each, *Spooky Town* 6,000 fields, whole serial run): **audio -5.3 %** (per repetition -3.8 to -6.8), **CIA -4.2 %** (-1.8 to -6.0); the audio-minus-CIA difference of 1.1 points is smaller than the repetition-to-repetition range of either, and in one repetition in five the CIA is ahead. In the earlier three-repetition A/B (`evidence/cia_remeasure.txt`) the CIA was also ahead on *State of the Art* (-4.9 % against -3.9 %) and on *Workbench 1.3* (-9.3 % against -1.1 %). Both prototypes keep the end-state digest. The CIA's host gain is the one R0545 could not attribute to the CIA's own work (section 6.4 there: about 2 % of the bus process on the board), so its host figure is the less trustworthy of the two as a predictor. Audio first is still defensible (his choice; the simpler invariant; the board-attributable cost); the numbers that chose it have moved and he is told (domande).

### 5.5 What remains ESTIMATED for the board

The **board figure is not measured and cannot be by me**. Section 8 gives the estimate and its basis.

## 6. Exactness of the prototype (MEASURED; necessary, not sufficient)

Everything in this section is prototype **E** (revision 1's runs) or **E2** (the harness, the mutants and the revision-2 Oracle run: the rows say which), on `main` `8259b2d8`, against the unchanged machine built from the same tree, and (where the Reference exists) against the Frozen Reference. ROM and diskettes read in place. **These are the three proofs R0545 Q6 made mandatory, run on the prototype**, plus the stronger digests of R0545 and R0558 and a differential harness R0545 said was missing.

| check | result |
|---|---|
| **End-state digest** (CPU registers, `cck`, INTREQ/INTENA/DMACON, both CIAs' timers and ICR, the audio counters after the payment and the audio state) and **rows+audio stream digest** (every display line and every audio sample, `-d`), full length of the Oracle runs | **identical** for the unchanged machine, L1 and E on all four titles: *Spooky Town* 18,500 fields, 20,472,562 samples (state `b47e47fc6b53fac7`, as R0558's; stream `1e73f036186c0f3d`); *Capricorn One* 12,000 fields, 13,282,107 samples (`a5ec5cd47a0c28b4`, `efb14cfcaff6d552`); *State of the Art* 12,800, 14,164,800 (`b7d76eed478f92db`, `8c50a305781d370f`); *Workbench 1.3* 6,000, 6,639,750 (`199a7e95f577bf31`, `b63c420b5ba52f73`) (`evidence/digests.txt`) |
| **The per-cycle bus trace** (`-t`; the digest of every granted CPU bus cycle: cck, address, waits, kind, class, `e_wait`, `steal_wait`) | **identical**, 0 dropped: *Spooky Town* 2,500 fields, 61,449,686 records (`d62530d75b8f80c9`); *Capricorn One* 2,500, 83,984,316 (`fe0986615f6a7055`); *State of the Art* 2,500, 68,179,228 (`5943f7bfeb7e4e4a`); *Workbench 1.3* 1,500, 19,738,998 (`fad911cf859186ce`) |
| **The Oracle at epsilon = 0 and the whole-machine hash at every line** (`tools/oracle_run.sh`, the form of R0541/R0545: `refexport_new --rows --audio --barriers --barrier-groups` of the unchanged build and of E, `oracle barriers`, `oracle frames`, `oracle audio` against the Reference's run, the F lines against `golden/<title>/manifest.txt`) | **manifest, rows, raw audio and the barrier stream with groups byte-identical to the unchanged machine's on all four titles; `oracle barriers` PASS identical at 1,872,000 (*Workbench 1.3*), 3,744,735 (*Capricorn One*), 3,993,600 (*State of the Art*) and 5,772,000 (*Spooky Town*) barriers**; the F lines equal `golden/<title>/manifest.txt` (6,000 / 12,000 / 12,800); `oracle frames` VERDICT PASS, 0 differing, on 6,000 / 12,000 / 12,800 / 18,500 fields; `oracle audio` VERDICT PASS, 0 differing, on 6,639,750 / 13,282,107 / 14,164,800 samples (*Workbench 1.3*, *Capricorn One*, *State of the Art*) and, for *Spooky Town* (which has no golden manifest), 20,472,562 samples against a Reference run of the same title made without a stages file, as `oracle_r0555.sh` does for it (`evidence/oracle_E.txt`). The barrier counts equal R0545's (`evidence/oracle_lazy_aud.txt` there): 1,872,000, 3,744,735, 3,993,600 |
| **Revision 2: the same Oracle run on E2**, the prototype with the non-mutating barrier (`evidence/oracle_E2.txt`) | manifest, rows, raw audio and the barrier stream with groups **byte-identical to the unchanged machine's** on all four titles (the same digests as E's: *Spooky Town* barrier file `026483e688770f29`, 507,936,032 bytes); `oracle barriers` PASS identical at 1,872,000 / 3,744,735 / 3,993,600 / 5,772,000 barriers; the F lines equal the golden manifests; `oracle frames` and `oracle audio` against the Reference VERDICT PASS on *Workbench 1.3*, *Capricorn One* and *State of the Art* (*Spooky Town*'s rows and audio are byte-identical to the unchanged machine's, which passed against the Reference in revision 1). **The barrier hashes the same 8 bytes through the accessor, as designed** |
| **The cores schedule** (`tools/cores_check.sh`: `refexport_cores` of the build with E, `--cores-delay-seed 1`, pinned to two CPUs, against the unchanged serial machine; R0541/R0555's prefix rule) | on *Capricorn One* (12,000 fields) and *Spooky Town* (18,500): the serial run's barrier file (with groups), rows file and raw audio are **byte-equal prefixes of the cores run's** (329,536,712 of 329,550,968 bytes, 30,029,888 of 30,029,888 and 53,128,428 of 53,130,724 for *Capricorn One*; 507,936,032 of 507,941,312, 46,287,008 of 46,287,008 and 81,890,248 of 81,891,100 for *Spooky Town*); the F lines (12,000 and 18,500) and the S lines equal; `ww 0`, `mw 0`, `stall none`, `stop 0` (`evidence/cores_E.txt`). One seed and two titles only: the second seed and the other two titles are Gate 4 items |
| **The audio differential harness** (`tools/audio_diff.c`, scratch, revision 4; one source built against `aminds_machine` with E2 and against `aminds_reference`; seeded random programs: audio-register writes (LC, LEN, PER with periods 0-5, 124-523 and the full range, VOL, DAT), DMACON set and clear, ADKCON set and clear (all attach combinations), INTREQ, INTENA, the RESET instruction's chipset reset, a `NULL` storage view now and then; density from one write per clock to one per 2,048; two thirds of the seeds start from four playing channels; **the exact counters (through the accessor) and every non-deferred audio field observed immediately after every register write and after every colour clock**, `intreq`, `intena`, `dmacon`, `adkcon` and `dma_slot_taken` hashed at every colour clock; **the draft's invariants 1-3 asserted at every observation**; revision 3 below) | **E2's trace equals the Reference's, byte for byte, over 400 seeds x 200,000 colour clocks = 80 million colour clocks** (`evidence/audio_diff_result.txt`). **What the "0 violations" of revision 2 measured, corrected (Gate 2 attempt 2, R2-B1):** the check for invariant 1 was `if a clock was skipped, the sum is unchanged` - a weaker statement than the draft's, which also says what the *other* changes to the two fields are - and the harness did not observe immediately after a reset. **Revision 3's harness checks invariant 1 exactly as the draft now states it** (the sum tracked from the last of O1, O2, O3 and O6; the exact form of every change; an observation immediately after every reset): **0 violations on E2 over the same 400 seeds x 200,000 clocks, including 2,078 resets, of which 1,683 occurred with `debt + left > 0` (counted by the harness; the expectation of one per 40,000 clocks was DERIVED)**, and the same check applied to M9 (reset leaves the debt and the horizon) reports **1,385,111 violations while M9's trace is identical to the Reference's**: the invariant sees M9's representation, the behaviour cannot (`evidence/inv1_revision3.txt`); coverage as in revision 2: 76.2 M clocks with a non-quiet channel, 76.0 M with a channel in 010/011, 1.67 M in 001/101, audio INTREQ bits set on 46.1 M, 92,224 audio slots claimed (thin: the release's harness must raise it). **Revision 1's harness observed only after ticks and could not see the write-then-barrier window** |

**What this is and is not.** Necessary: four titles, every line, three digests, the trace, the Oracle, 80 M clocks of random programs. **Not sufficient, and not claimed to be**: the harness is a Gate 0 scratch tool (its DMA coverage is thin: 92 k slot claims in 80 M clocks, because a random program rarely sustains four playing channels; the release's version must raise it); the titles do not drive direct-mode `AUDxDAT`, periods 0 and 1 or the attach combinations; the cores schedule was run on E and not on E2, and the board hash images were not run. The draft amendment (D8) binds the release to do all of it, tests first.


## 7. The mutants (MEASURED, prototype E2; revision 2 replaces revision 1's table and its claims)

Fifteen deliberate defects of E2 and a control, each a source change, built, and read by (1) **the audio differential harness**, revision 2: 400 seeds x 200,000 colour clocks against the Reference's trace, **observing the exact counters and the non-deferred fields immediately after every register write and after every colour clock**, with the draft's three invariants asserted (the number is the count of violations); (2) **the titles**: the end-state and stream digests (`-d`, 2,500 fields) and the per-line barrier stream with groups (`oracle barriers`, 1,200 fields) on *Capricorn One*, *State of the Art* and now *Spooky Town*. `tools/mutants2.py`; `evidence/mutants_e2.txt`.

| | mutant | audio harness (observing after every write and tick) | *Capricorn One* / *State of the Art* | *Spooky Town* |
|---|---|---|---|---|
| M0 | control: a comment-only change | trace identical (0 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M1 | the slot window removed (a service missed) | **caught** (line 12; 0 invariant viol.) | digests DIFF; hash FAIL at 305,459 / digests DIFF; hash FAIL at 131,370 | digests DIFF; hash FAIL at 124,387 |
| M2 | left = min (the arc one colour clock late) | **caught** (line 12; 78718169 invariant viol.) | digests DIFF; hash FAIL at 305,460 / digests DIFF; hash FAIL at 131,370 | digests DIFF; hash FAIL at 97,667 |
| M3 | DMACON clause: no payment | **caught** (line 67; 945610 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M4 | AUDx case: no payment | **caught** (line 66; 4395297 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M5 | writes do not clear the horizon (R0545 first-version bug) | **caught** (line 66; 14167393 invariant viol.) | digests DIFF; hash FAIL at 305,464 / digests DIFF; hash FAIL at 131,996 | digests DIFF; hash FAIL at 125,923 |
| M6 | the payment leaves the debt (a double payment) | **caught** (line 12; 141236887 invariant viol.) | digests DIFF; hash FAIL at 305,459 / digests DIFF; hash FAIL at 131,370 | digests DIFF; hash FAIL at 124,386 |
| M7 | the payment also decrements quiet channels | **caught** (line 65; 19334899 invariant viol.) | digests same; hash FAIL at 305,459 / digests same; hash FAIL at 131,370 | digests same; hash FAIL at 124,386 |
| M8 | the barrier hashes the stored counter, not the exact one | trace identical (0 invariant viol.) | digests same; hash FAIL at 305,458 / digests same; hash FAIL at 131,369 | digests same; hash FAIL at 124,386 |
| M9 | reset leaves the debt and the horizon | trace identical (0 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M10 | counter 0 admitted to the horizon | **caught** (line 3327; 338993 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M11 | horizon from the largest counter, not the smallest | **caught** (line 12; 222237841 invariant viol.) | digests DIFF; hash FAIL at 328,858 / digests DIFF; hash FAIL at 131,370 | digests DIFF; hash FAIL at 124,386 |
| M13 | AUDx case: the payment after the quiet-bit clear (the reviewer's ordering) | **caught** (line 66; 0 invariant viol.) | digests same; hash PASS / digests same; hash PASS | digests same; hash PASS |
| M14 | the accessor ignores the debt | **caught** (line 10; 0 invariant viol.) | digests same; hash FAIL at 305,458 / digests same; hash FAIL at 131,369 | digests same; hash FAIL at 124,386 |
| M16 | the window narrowed by one at the top ($13, channel 3's slot) | **caught** (line 12; 0 invariant viol.) | digests DIFF; hash FAIL at 330,107 / digests DIFF; hash FAIL at 148,261 | digests DIFF; hash FAIL at 124,387 |
| M17 | the accessor charges quiet channels too | **caught** (line 64; 0 invariant viol.) | digests same; hash FAIL at 305,458 / digests same; hash FAIL at 131,369 | digests same; hash FAIL at 124,386 |

**The "invariant viol." counts in this table were measured with revision 2's harness, whose invariant-1 check was the weaker one (above); the correct prototype and M9 were re-run with revision 3's exact check, and the mutants' catch/miss columns do not depend on that count.**

**What the table says.**
1. **Revision 1's claim that M3 was equivalent in effect was wrong, and the new harness shows it.** M3 (no payment at the DMACON write) is **caught by the harness at the first observation after a DMACON write** (trace line 67). Gate 2's reviewer showed why it is visible to the per-line hash: a Copper MOVE to DMACON lands after the clock's audio evaluation (`aud_tick` runs before `cop_tick`), the step ends, and the barrier follows with no audio tick between (`am_machine.c:1381`, `:1472`, `:1454`); the barrier then reads the counters of the channels the write has just made non-quiet, charged with a debt they did not owe. Revision 1's argument (*the next evaluated clock pays, and the 000 arc reloads*) assumed no observation between the write and that tick. **Withdrawn, in the draft, here, the Release Document and the questions.** The same holds for **M4** (no payment at an AUDx write) and for **M13** (the reviewer's ordering: the payment after the quiet-bit clear): caught by the harness, not by the titles.
2. **The titles still miss them.** M3, M4, M13 and M10 pass every title's digests and 1,200 fields of per-line hash on three titles including *Spooky Town*: the window needs a write on the last colour clock of a step, which the titles do not make in that span. The harness, which observes after every write, is what sees them: **the argument for making it mandatory (domande Q1) is now stronger than in revision 1**. I did not run the titles' per-line hash at full length for the mutants (the Oracle full-length runs are for the correct prototype, section 6).
3. **The per-line hash does what R0545 said.** M5 (a write that leaves the horizon valid) first differs at barrier 305,464, frame 979, vpos 16 on *Capricorn One*, the same barrier R0545 reported for its own first version. M7, M8, M14 and M17 (a payment or an accessor that touches a quiet channel; a hash that reads the stored field) pass the digests and are found by the per-line hash; the harness also finds M7, M14 and M17. M8 is a defect of the hash itself, which only the per-line hash can see.
4. **M9 (reset leaves the debt and the horizon) is the one equivalent mutant**, with the reviewer's reason: after a reset every channel is quiet (`aud_quiet = 0x0F`), the next un-quieting event is a write (O2 or O3), which pays to nobody (every channel is still quiet when it pays) and clears `left`, and the accessor ignores the debt for a quiet channel; the two fields are outside the hash and the comparison. The draft clears them anyway (O6) for the representation's sake, and the structural check holds it.
5. **The invariants are not just documentation**: mutants M2-M6, M10 and M11 each violate at least one of them thousands of times, and the correct prototype violates none in 80 M clocks.
6. **Not run:** M15 (O5 drops the counter comparison) - the prototype did not change `am_chipset_state_equal`; the release's T3 specifies a positive and a negative case for it (findings section 11).

## 8. The board estimate (ESTIMATED)

**What the board needs.** R0558's S1 map (`reading_row1.md`): core 0's own work `O_P` is **100,088 cycles a line at t = 40 (103.8 % of B = 96,450)**, 98,841 at t = 35, 91,151 at t = 45, **96,969-97,446 in the credits (100.5-101.0 %)**; 78-93 k elsewhere with the governor waiting; `W_P` = 0 everywhere. The deficit to close: **3,638 cycles at t = 40 (3.8 %)**, about 500-1,000 in the credits, nothing elsewhere. *Not covered by any steady-state saving:* t = 120's burst (73 intervals over B, `tmax` 109,363: a spike inside a window, R0558 section 6).

**The method (DERIVED from measured quantities, then an ESTIMATE where a number is unknown).** The audio countdown's cost is a number of instructions executed per colour clock; the saving is the difference between the unchanged and the lazy path, weighted by how often each path runs.
1. **Instructions per path, from the board's compiler** (MEASURED, static; `evidence/asm_aud_tick_base.txt`): `aarch64-none-elf-gcc` 15.2.1, `-O3 -mcpu=cortex-a72 -ffreestanding -mgeneral-regs-only`, `am_chipset.c` alone. Unchanged: **112 instructions per colour clock** with four channels active, 3 with all quiet; 27 more per extra active channel (section 2). Lazy, a skipped colour clock: **15**; an evaluated one: the unchanged path plus about 12 (the payment) plus about 45 (the horizon); a write's payment about 30.
2. **How often each path runs** (MEASURED, section 5.4; these are properties of the guest, identical on the board).
3. **Instructions saved a line** (DERIVED; 227 colour clocks a line): *Spooky Town* about **85 instructions a colour clock, 19 k a line** (unchanged 108.6, lazy 23.2); *Capricorn One* about 60 a clock, 13.5 k a line; *State of the Art* about 45, 10 k a line; *Workbench 1.3* none.
4. **Cycles** (ESTIMATED; the one unknown): the cycles those instructions cost on the Cortex-A72. Two reference points, **neither a bound on the saving**: the core's own mean, 1.53-1.58 IPC in the unpaced windows (R0558 S1 map: 151-156 k instructions a line), i.e. 1 / 1.55 cycle per instruction; and the Cortex-A72 front end's fetch width, **up to three instructions a cycle to decode** (Cortex-A72 TRM r0p3, `releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_fetch_unit.txt:10-11`), i.e. 1/3. The second bounds the *issue time of the removed instructions*, **not the saving** (Gate 2 C12): removed independent instructions can overlap stalls that remain, and the new skip branch has its own cost; so a saving below the IPC-3 figure is possible. This loop is short, predictable and cache-resident, which is why the two points are a reasonable range, but that is a judgement, not a measurement.

| | instructions saved a line | cycles if the removed instructions cost 1/3 cycle each (IPC 3; **not a floor**) | at 1/1.55 cycle each | of B = 96,450 |
|---|---:|---:|---:|---:|
| ***Spooky Town*** | ~19.4 k | **~6.5 k** | **~12.5 k** | **6.7-13 %** |
| *Capricorn One* | ~13.5 k | ~4.5 k | ~8.7 k | 4.7-9 % |
| *State of the Art* | ~10 k | ~3.4 k | ~6.5 k | 3.5-6.7 % |

**Cross-checks.** (a) The audio code is 24.4 k of *Spooky Town*'s 151-156 k instructions a line (unchanged: 108.6 x 227), 16 %: the host sampler put audio at 15 % of core 0's *time* (R0558 section 2, R0545 section 3.1): the two agree. (b) The host gain, 8.8 % of core 0, is the same order. (c) R0545 estimated 5-8 k cycles a line from *10-12 instructions a channel*; the compiled loop is 27 a channel, which is why this estimate's lower figure (6.5 k) is at R0545's upper one. **I therefore estimate a board saving of roughly 6.5-12.5 k cycles a line on *Spooky Town*, against a deficit of 3.6 k at its worst window, with no lower bound that I can defend**: at the IPC-3 figure that is 1.8 times the deficit at t = 40 and about 6 times the credits'. **The margin is not a guarantee**: R0460 measured a 6.9 % layout effect from one build flag, which exceeds the 3.8 % deficit, and the instruction counts above are from `am_chipset.c` compiled alone, without `-flto`, which the board's image uses (host measurement of `-flto`: section 5.3). **This is an ESTIMATE**: the unknown is the cycle cost of the removed instructions; the board's K/S1 image reads it directly (domande Q2), and R0545's and R0558's warning stands that a host figure must not be carried to the board (the host's -8.8 % is shown only as a cross-check of order).

**What it does not say.** That rule L will pass: that depends on the lead accumulated before t = 30-50 and t = 120 and on the burst there, which no steady-state saving reaches (section 11).

## 9. The proofs a release must run (his Q6 of 2026-11-07, made binding by R-BUS-LAZY's row)

All three are **mandatory** and none replaces another; R0545 showed why (the per-line hash caught the wrong first version of the audio prototype about 800 fields before the audio output showed it, and the rows never showed it in 2,500 fields: `docs/research/r0545_bus_cia/evidence/audio_first_version_bug.txt`).

| proof | form | what it catches that the others do not |
|---|---|---|
| **The Oracle at epsilon = 0** | `releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh` (the standing form: the Reference exporter, the serial exporter, the cores exporter, `--rows --audio --barriers --barrier-groups --commit scratch`), on *State of the Art* 12,800 fields, *Capricorn One* 12,000, *Workbench 1.3* 6,000 and *Spooky Town* 18,500; `oracle frames` and `oracle audio` against the Reference VERDICT PASS, 0 differing; the F lines equal `golden/<title>/manifest.txt` | a difference in what the guest sees and hears |
| **The whole-machine hash at every line** | `refexport_new --barriers FILE --barrier-groups`, the unchanged build against the candidate, `oracle barriers --a --b` identical; the hash reads the exact counters through the accessor (draft D5 O4, non-mutating), so a deferred field that is wrong when read is a difference here | an error in any chipset field, **including a field no title reads** (a counter that has not yet mattered): it found the R0545 prototype's bug |
| **The per-cycle bus trace** | `-t` of the bench harness (ADR-0064 D5; `am_bus_trace_attach`), the digest of every granted CPU bus cycle (cck, address, waits, kind, class, e_wait, steal_wait), unchanged vs candidate | a change in the CPU's or the Blitter's grants (a slot claimed or released at the wrong clock). Note the trace is **blind to audio DMA** (ADR-0041 D4's re-labelling) - which is why it is a non-interference check here and the per-line hash and the differential harness carry the audio |
| **proposed, not yet his (domande Q1): a differential harness against the Reference** | one source built twice (`aminds_machine` and `aminds_reference`, the `_ref` mechanism of R0549/R0551/R0556), random programs of audio-register, DMACON, ADKCON, INTREQ, INTENA writes, every field per colour clock compared by `cmp`; 15 mutants | the combinations the four titles never drive (period 0 and 1, attach in all four combinations, DMA off mid-output, `AUDxDAT` in direct mode, writes at every colour clock of the slot window) |

Also, as at every release: the audio-state goldens (R0432, 15 scenarios, byte for byte), `test_audio_dma` and `test_audio_quiescence` green, `tests/verify_repository.sh`, the cores schedule (`refexport_cores`, `--cores-delay-seed 1` and 2) byte-equal on the serial run's length.

## 10. Dependencies, risks, and the escalation verdict

**Dependencies** (each is a sentence the amendment states and a structural check or a test holds):
1. *The debt counts calls to `aud_tick`*, one per colour clock, in order; `am_chipset_tick` has one caller and `aud_tick` one call site (held by the structural check, draft D6 (b)1). No clock value is read, so a machine reset that rewinds the timing (`am_machine.c:212`) cannot leave a stale base: this is why the draft's form is not R0545's (section 5: a base clock needs the reset to rewind it).
2. *Every register write reaches `am_chipset_custom_write`* (ADR-0029 D5, ADR-0041 D2; re-verified, section 4).
3. *The ascending order and the quiescence mask* (ADR-0041 D1-D3) are untouched.
4. *The cores schedule*: the chipset is the bus process's, core 0 only; Denise and Paula read the line record and the tap's values; the hash at the barrier runs in the bus process's context. Nothing is added across cores (R0545 section 5.1; re-checked, section 4).
5. *`am_chipset_state_equal`* compares whole chipsets by `memcmp`: 23 files use it (22 under `tests/machine` and R0530's header); the draft makes it compare the exact counters through a non-mutating accessor and skip the bytes of the three deferred-representation fields.
6. ***The engine order inside a colour clock, and the barrier that follows it* (named after Gate 2 B1).** `aud_tick` runs before `cop_tick` in a clock, so a Copper write to DMACON or an AUDx register lands after that clock's audio evaluation; the line barrier can follow the step with no `aud_tick` in between (`am_machine.c:1381`, `:1472`, `:1454`). Every observer therefore reads the exact value through the accessor, which charges the debt to the *current* non-quiet set, and the write sites pay *before* they change that set (draft D4, D7.5). I had not named this coupling, and had called M3 equivalent because of it.

**Risks**, with their detection:
| risk | detection |
|---|---|
| a reader of the stored counter that does not pay (a future savestate, a debugger, a new test) | the structural check (draft D6), the rename of the field |
| a write path that does not clear the horizon, or does not pay, or pays after it changes the non-quiet set (the R0545 first-version bug; Gate 2's B1) | mutants M3, M4, M5, M13, the harness observing after every write, the per-line hash, and the structure check's ordering clause |
| a payment that leaves the horizon too long (my own first form of the prototype: a `(span, debt)` pair whose hash-time payment did not shrink the span) | the draft's `(left, debt)` form makes the payment independent of the horizon; mutant M6; recorded in section 5.1 |
| the slot window (`aud_service`, `dma_slot_taken`, read by the Blitter) | mutant M1; the bus trace |
| a counter of 0 or 1 (periods 0 and 1) | the horizon excludes 0 and gives 0 for 1; mutant M10; the differential harness |
| the hash images and `check_hash_coverage.sh` | `aud_lazy_debt`, `aud_lazy_left` and `aud_percnt_stored` excluded by name with a reason, the counters hashed through the accessor (draft D6 clause 6) |
| **the board gain is smaller than the host's** (R0545 and R0558 both warned) | not a correctness risk: the release's board sitting reads it (domande Q2); the estimate is section 8's |
| layout sensitivity: R0460 measured one build flag at 6.9 % | the A/B was repeated at the default alignment and at 16 and 64 (section 5.3) |

**Escalation verdict (Gate Model Policy).** This introduces **genuinely new mechanism**: state evaluated at observation points rather than at every clock, in the bus process, with a closed set of sync points that a structural check holds. R0545 (section 5.1) and R0558 (section 10) reached the same verdict. Per the policy, decided once: **Gate 2 blind on `gate-architecture-review` (Opus)**, to be run by the coordinator; **Gate 3 on `gate-new-mechanism-implementation` (Opus)**. Gate 0 stayed on Sonnet and found nothing that required stopping to ask for a model (CLAUDE.md, "Model changes are never a reason to stop"). The differential harness and the mutants are written **before** the code, in Gate 3's own order.

## 11. What I could not establish

- **The board gain.** Not measured and not measurable by me (Bare-Metal Target Validation is Francesco's alone). Section 8 gives an instruction-count estimate with a stated uncertainty.
- **Figure 5-8** (the audio state diagram's image) was **not re-opened**: this Gate changes no arc and relies on ADR-0029 D2's transcription (section 3.2).
- Whether the real chip's counter has any other observable effect (section 3.4): unknown, and not needed.
- The cores schedule was run on prototype **E** (not E2) for two titles and one delay seed (section 6); the second seed, *State of the Art* and *Workbench 1.3* on it, and the board hash images (H, W; the board's) were **not** run: Gate 4 items.
- **`am_chipset_state_equal` (O5) and the 22 + 1 files that use it were not changed or run on the prototype** (Gate 2 C9): the prototype has the accessor and the barrier, not the rewritten comparison, nor `tests/verify_repository.sh`. The release's tests for it are the draft's M15 (a positive case: equal exact state with different payment histories compares equal; a negative case: differing exact counters compare unequal).
- The structural check (draft D6) is a design, not a script: no `tests/check_audio_lazy_structure.sh` exists, and the four-level list was written from a reading of `src/`, not from a run of its greps.
- Layout robustness was measured at the default alignment and at 16 and 64 on *Spooky Town* and the two demos (the timing only); the Oracle and the trace were run on the default layout only; `-flto`, the board's build, was measured on the host only (section 5.3), with the host's gcc, not the board's compiler.


## 12. Evidence index (`evidence/`)

| file | what |
|---|---|
| `README.md` | this index with the method notes |
| `prototype_E.diff`, `prototype_L1.diff`, `prototype_F_vs_E.diff`, `counters_patch.diff` | the throwaway prototypes and the counters (scratch; never applied to `src/`) |
| `ab_runs.txt`, `ab_summary.txt`, `alignment_ab.txt` | the interleaved A/B timing at the default alignment and at 16 and 64 |
| `lp_spooky_summary.txt`, `lp_others_summary.txt` | core 0's host cost per line, per stretch |
| `counters.txt` | the per-tick counters of the unchanged machine and of L1 on the four titles |
| `asm_aud_tick_base.txt` | the audio tick as the board's compiler lays it out, and the instruction counts |
| `digests.txt` | end-state, stream and bus-trace digests, full length |
| `oracle_E.txt`, `cores_E.txt` | the Oracle, the per-line hash and the cores schedule on prototype E |
| `audio_diff_result.txt` | the differential harness, E and the unchanged machine against the Reference |
| `mutants_titles.txt`, `mutants_harness.txt` | revision 1's eleven mutants of E, read by the titles and by the harness |
| `prototype_E2.diff`, `mutants_e2.txt`, `oracle_E2.txt`, `ab_lto.txt`, `ab_lto_runs.txt`, `cia_remeasure.txt`, `inv1_revision3.txt`, `cia_audio_repeat.txt` | revision 2 and 3: E2 (the non-mutating barrier), its fifteen mutants, its Oracle run, the `-flto` A/B, the CIA re-measure, invariant 1 as stated, and the repeat A/B of base, audio and CIA |
| `tools/` | the scripts and the harness source (scratch, naming scratch paths: a record of the method) |

**Scratch builds and trees** (not committed; deleted at the end of this Gate): `/home/francesco/aminds-build/r0559-scratch/` (`git archive` of `main` `8259b2d8`, plus the patches above), logs in `/home/francesco/aminds-build/r0559-logs/`. Nothing under `src/` or `reference/` of the worktree was changed (`git diff --stat 8259b2d8 -- src reference tests` is empty).
- **Citations checked in this Gate:** Manifest v2.2 section 4.4 (the determinism paragraph, line 730-740: *"a release that reorders the bus process's internal work must pass the Oracle exactly and should also compare the per-cycle bus trace"*; here the trace is mandatory by his Q6) and section 17.3 (line 1971-1990: the bus process executes the line colour clock by colour clock *"exactly as the Frozen Reference's bus loop does"* and, within the bus process, *"so no estimate exists among them"*; every interrupt source, the audio channels' among them, *"is a member of the bus process and raises at its exact colour clock"*), read as R0545's Q1 (confirmed by him, 2026-11-07) settled them: a release may change how the bus process computes provided every observation is exact; AHRM node00F2, node0013-0017, node0170 (section 3); the source lines of `am_chipset.c`, `am_machine.c`, `am_bus.c` at `8259b2d8` (sections 2 and 4).
