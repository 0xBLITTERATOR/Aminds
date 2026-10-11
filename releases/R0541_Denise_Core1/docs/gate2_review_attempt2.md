# R0541 Denise on core 1 (host half) - Gate 2 Architecture Review, attempt 2

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). The configured effort is **high**: `~/.claude/settings.json` sets `modelSettings."claude-opus-5-5".effortLevel = "high"`, and the repository's `.claude/settings.json` has no model key.
- Opus is required by Gate 0's rule-13 escalation (`R0541_Denise_Core1.md:5`) and by Francesco's answer **"Q6 Opus"**. It is also the frontmatter default of `gate-architecture-review`.
- The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.
- No fallback was observed.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, Human and AI Collaboration).

**Reviewed:** at `main` `2e9e0694`:
- `releases/R0541_Denise_Core1/docs/adr_0080.md` (PROPOSED rev 2, cited `adr:n`);
- `specs/denise_core1_host.md` (`spec:n`);
- `docs/a_q1_domande.md` (`it:n`);
- `docs/gate0_research.md` (`g0:n`);
- `docs/prototype/` (rev 2 files);
- the attempt-1 review and evidence.

**Binding inputs:**
- ADR-0079 RATIFIED, D2.6 (b)-(g) and R-Q3-RETURN (`docs/adr/0079-cores-allocation-and-schedule-contract.md:160-172`, `:282`);
- Francesco's answers, "R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus.";
- Manifest v2.1 §4.4, §6.4, §6.5, §17.3, §17.8;
- ADR-0072 D3 (`docs/adr/0072-presentation-detached.md:35`);
- the code at HEAD.

## What I ran

Nothing in the repository was edited, committed, pushed or tagged. Nothing touched the board. No ROM, ADF or firmware bytes were read; the titles were not run. Nothing is left running. `git status` is clean.

- **Scratch:** `/home/francesco/projects/r0541-g2b-scratch/`, outside the repository and **deleted afterwards**.
  - Two `git archive HEAD` extracts: `base` (unmodified) and `o1` (`docs/prototype/fa_o1.patch` applied, `--fuzz=0`, all three hunks clean).
  - Build: gcc 14.2.0, `-O1 -std=c11 -D_GNU_SOURCE`, R0528's `synth_rom.h`.
- **B1 re-run** with the reviewer's `fa_g2.c` (`o1all` = `WRAP_ALL`, `o1w` = `WRAP_ONLY`) and the new `p_fa_single_wrap.c`. F lines exclude the summary line.

| input | serial (unmodified) | `o1all` (rev 2 D7.4) | `o1w` (rev 1, mutant 23) |
|---|---|---|---|
| run B | F 5 = 789 `865059faef2340a2`, F 6 = 147; total `743b9096bde2dc90` | **identical** (789/147, `743b9096bde2dc90`) | 624 `7029051091333c33` / 312; total `1d8b2731da98074a` |
| run S (`BLT=8192 DLY=14000`) | F 1 = 390 `cf24218eaee3e306`, F 2 = 234; total `73755f668ef1945e` | **identical** | 312/312; total `96cd45cd4be612ed` |
| parked | 12 x 312; total `6453e91863bc4aed` | identical | identical (no multi-line wrapping step) |

- **An additional variant of my own, intermediate progress.** The prototype's "cores-like" driver only models core 1 at zero progress until the wrapping step's wait. The other extreme, core 1 fully caught up, is the serial schedule. To cover the middle, I added a seeded random partial replay at the end of non-wrapping steps: each step, with probability 1/4, wait for a random serial between the oldest pending record and `den_serial - 1`. The wrapping step still waits for `den_serial - 1`.
  - Result: **F lines identical to the serial schedule's on run B for seeds 1-8 and on run S for seeds 1-4.**
  - Limit: progress is modelled only at step ends. A real worker also delivers at the hpos-0 hooks inside a step. The argument for those hooks is in B1 below; T-FA and T-SINKS with the real pthread worker are the proof.
- **P-STEP re-run** (`p_step.c`, unmodified tree, 12 fields): run B 585 lines at step 88030; `abcd` **1,170** at step 28022; `abcd_bpl` 1,263 at 28028. C5's figures are reproduced.
- **Golden manifests re-counted:** *State of the Art* 12,800 F lines, **3,916** not 312/313, maximum 484; *Capricorn One* 0; *Workbench 1.3* 0.
- **Quotes:** `verify_quotes.sh` gives **ALL QUOTATIONS PRESENT (117 checks)**. `verify_quotes_gate1.sh` gives **ALL QUOTATIONS PRESENT (239 checks)**.

---

## 1. Closure table (verified against the evidence, not the author's log)

| item | verdict | evidence and remarks |
|---|---|---|
| **B1** wrap-wait target | **CLOSED** | D7.4 (adr:98) waits, in a wrapping step, for `replayed_serial >= den_serial - 1`, then delivers. D7.6 and Amends row 1 name `0066:114` **and** `:115` (adr:100, :271). A-T is rewritten (adr:225). T-FA and T-SINKS compare emulated F lines on run B and run S (spec:141, :161). Mutant 23 is added (adr:217). Run reproduced (above), and my intermediate-progress variant also agrees. **No other consumer partitions by core 1's progress** (section 1a). |
| **C1** host deadlines | **CLOSED, with condition C-A** | The worker's CPU-time clock with Δ_h 1 s and Δ_lock_h 100 ms (adr:162) is the right instrument: a descheduled worker cannot trip it, and `p_hostclock.out` shows the clock standing still while the thread is off-CPU. **A core-0-deadline `FATAL` is a finding, never a timing artefact** (true; section 1b). The **60 s watchdog's FAIL/INVALID classification is incomplete**: a live worker can be classified FAIL, a middle case is undefined, and a blocked worker is attributed to "the kernel" (C-A). |
| **(7) board deferral** | **ACCEPTED**, conditional on C-E (1) | Reasons in section 3. **R-Q3-RETURN does not fire.** |
| **C2 (a)** `drain-window` | **CLOSED in substance; condition C-B** | The design is correct: rows are appended under the old window, and the empty-log test then holds by construction. But it adds a fifth caller of `am_bus_present` (a ratified enumeration in ADR-0072 D3, and frozen check R16 (b)). Neither is listed (C-B). A smaller alternative exists. |
| **C2 (b)** `quiesce` / shutdown refusal | **CLOSED; notes N-6, N-7** | P1 holds with equality, there is no new worker-side wait, and the refusal is keyed on a core-0 flag. The `started` flag is an unlisted `_Atomic` (C-E (2)). Behaviour after the stop, and a stalled machine that can never shut down, are unstated (N-6). |
| **C3** the lend | **CLOSED; note N-1** | D3.6 (adr:65): the conclusion is correct. One sentence, "no sink callback between peek and release", is false under E-PRES-FULL (N-1). |
| **C4** ON-suite stack | **PARTLY CLOSED; condition C-C** | `ulimit -s 65536` with a negative control is adequate for the stack. An insufficient limit can only fail visibly (a crash is a FAIL), never pass falsely. The negative control also detects a library/test layout mismatch (N-10). **But "no frozen test is edited" is false:** `tests/machine/test_disk_drive.c:1405` and `:1417` pin `sizeof(am_machine_t) == 1486032u` and fail under ON, and spec 8.2 does not list them (C-C). Note N-11 covers the `calloc` alignment. |
| **C5** T-LIVE-3 recipe | **CLOSED** | Measured and reproduced: 1,170 lines (four channels), 585 (run B). The pointers in spec:169 match `p_step.c`. The test asserts the step length before counting. |
| **C6** four additions; library split | **CLOSED (i)-(iv); condition C-D; note N-12** | (xxxv)-(xxxviii) are listed. The ε = 0 scoping is now right in principle: the Oracle runs, T-FA and T-SINKS run on the library without `AM_CORES_SWITCH` or `AM_CORES_CHECK`, and the Consequences add "not its object code". Remaining issues: CS10 says "three host libraries" while D2.3 names two (C-F); **the per-replay delay and `rcm` have no named mechanism** that keeps them out of `src/machine` (C-D); "sitting (b) checks the object code" means the hash image's object code (N-12). |
| **C7** `[BF]` | **CLOSED** | D15.3 (adr:233): one line per step in which `on_frame` fired, numbered by ordinal and compared with the exporter's fields 3 and 6. The constraint on R0542's loop is recorded. `guest.c:946-949` steps one `am_machine_step` per iteration, so the constraint is satisfiable. |
| **C8** Gate 0 annotation | **CLOSED; note N-13** | The Family-B row, F-A (4)/(5) and section 5 items 2-3 are annotated, with the golden manifests named as a Family-A miss. The annotation at g0:63 sits in a fourth cell of a three-column table, and GFM drops excess cells (N-13). |
| N1 wake | closed; note N-4 | T-WAKE-LAT added (spec:185). Its 50 µs median threshold coincides with the mutant's expected median (N-4). |
| N2 Peterson | closed | A3 restated (adr:244). |
| N3 marker equivalence | closed | adr:97, including the failed-tick difference. No frozen C test exercises a failed-step marker (`C-PRES-ERR` appears only in a mutation script). |
| N4 units | closed | adr:160: ticks, 1 tick = 27.9 cycles, named for R0542's checker. |
| N5 constants | closed; note N-2 | 64 spins argued (adr:156). 400 is replaced by 511, but 511 ignores the cores lag (N-2). |
| N6 `pub` isolation | closed | Cell P padded to 128 (spec:59). T-LAYOUT (6). The stall record is in `am_bus_t` (adr:70). |
| N7 mutant 1 | closed | adr:195. |
| N8 T-MERGE `RESET_INSTR` | closed | spec:157. |
| N9 CS7 base | closed | adr:35, spec:207. I checked that `src/machine` uses no `assert`, `__LINE__` or `__FILE__`, so line shifts from `#ifdef` blocks cannot change the OFF objects or the preprocessed text. |
| N10 refused open | closed | adr:89. |

### 1a. B1: is any other consumer partitioned by core 1's progress?

I read every consumer of rows, the field marker or the log at HEAD.

- **The exporter (the Oracle's input).** In `RX_NEW_MACHINE` it calls `am_machine_line_advance`, not `am_machine_step` (`refexport.c:509`), and checks `field_done` after it (`:519`).
  - `am_machine_line_advance` returns at the **first step that changes `den_serial`** (`am_machine.c:1318-1324`). Every wrap closes a record and opens the next. So a wrapping step is always the last step of its advance, and "F line after the advance" equals "F line after the wrapping step", the grain the spec emulates. The ADR does not state this equivalence (N-3).
  - `frame_hash`, `frame_lines`, AMROWS1's `row_hash[]` (capped at 320), the PPM's `rows[vpos]` and `audio_samples` are all accumulated in callbacks and closed at that point. They are therefore all functions of "rows delivered through the end of the wrapping step". D7.4 makes that set the serial schedule's.
  - Rows of non-wrapping steps can arrive later on cores, but always before the next wrapping step's end, so they land in the same F line. Samples are on Paula's unchanged points.
  - Machine resets from the events block (`/KBRST`) run between advances; `drain-reset` delivers in-flight rows to the same F line.
  - **Equal.**
- **The hpos-0 hooks inside a step.** A real worker delivers some post-wrap rows at the hooks before the step-end wait. They enter the log in serial order before the waited ones, and the drain is still the step's last statement. The set at the step's end is the same. An E-PRES-FULL inline drain can fire `on_frame` mid-step on either schedule, but the F line is closed after the step. **Equal.**
- **Board presentation** (R0542's, read here).
  - `ks_field`, the per-field controller, is keyed on `fields_closed` at the step's end (`guest.c:975-990`) and reads `g_pres_log.field_lace/lof`, which the drain publishes before `on_frame` in the wrapping step.
  - The framebuffer is written by the sink in the drain. Scan-out timing is not a compared output.
  - **Equal.**
- **The window:** `drain-window`, equal (but see C-B).
- **Display sink attach/detach:** `drain-sink`, equal.
- **Audio attach/detach:** no Denise state is involved, equal.
- **Barrier hashes:** they read `den_closed` copies and no Denise or log word. I checked `line_barrier`'s hash list: no `denise.` and no `pres`. **Equal.**
- **Instrument words (not outputs):** `log->row_peak`, `log->inline_drains` and `bus->den_rows_delivered` (`am_bus.c:1403`, `:1448`, `:1476`) differ between schedules under cores. The board's status line prints the first two as `pres_inline` and `pres_peak` (`main.c:2149-2154`), and `pres_inline > 0` is R-PRES-FULL's trigger. No sitting compares them, so this is not an ε = 0 failure. But D7.6's "no consumer changes" should name them (N-8).

### 1b. C1: the three questions

- **Can a stopped worker evade the deadline?**
  - A worker that is stopped *while running* trips it: a lost wake leaves the worker looping in `ldaxr`/`wfe`, woken by the 10 kHz `evtstrm`, and a thread executing `WFE` at EL0 is on-CPU and accrues CPU time. So does an infinite loop. The `FATAL` comes at Δ_h if core 0 is in a wait; otherwise the watchdog FAILs it.
  - A worker *blocked in the kernel* does not trip it. `src/machine` contains no blocking primitive (CS5), so only harness code can block it: the delay generator's sleeps, or a thread that exited. That worker evades the deadline by design and reaches the watchdog's INVALID branch.
  - It cannot produce a PASS (INVALID is not a pass). But it is attributed to "the kernel" (adr:162 (d)), repeated without bound, and the case "CPU advanced, but by less than Δ_h" is unclassified. → C-A.
- **Can a live worker trip it?**
  - The core-0 deadlines: no. P1 guarantees the worker has work during every core-0 wait. P2 guarantees core 0 holds no lock while waiting. Progress resets on every replay. Δ_h is about 33,000 x the largest host replay measured, and per-replay CPU time is bounded by the caps.
  - **The watchdog: yes, in principle.** It FAILs when the worker's CPU advanced by Δ_h or more with no change of `(replayed_serial, pub, fields_closed)` for 60 s. An **idle** worker (`replayed == pub`) in its `wfe` loop accrues CPU time at wall rate. So if **core 0** is starved or stopped for 60 s, for example preempted inside `am_denise_take_merge` or blocked on output, the run is classified "a worker that burns CPU and does not progress". That is a timing artefact classified as a finding. → C-A (the FAIL branch must require that the worker had work, `replayed < pub`).
- **"A `FATAL` is a finding, never a timing artefact."**
  - **True for the core-0 deadlines.** CPU-time measurement removes preemption, throttling and waiting for a CPU. Minor faults are ms-scale; `am_denise_init` memsets the whole `am_denise_t`, ring included, on core 0, so the worker does no first-touch zeroing. The 10 ms delay bound is asserted.
  - **Not true for the watchdog as written** (above).
  - One gap: what the hook does if `clock_gettime` on the worker's clock fails (thread gone) is unstated. → C-A.

---

## 2. New findings (revision 2's own, and what the fresh read found)

### BLOCKING

None.

### CONDITIONS

**C-A. The host watchdog's classification must be complete and correct (adr:162 (d); spec:169, :173 (g3); A-Q1 (xxxi) adr:337; it:42).** Required:
- (1) **FAIL requires that the worker had work:** `replayed_serial < pub` at expiry, together with worker CPU advance ≥ Δ_h. If `replayed_serial == pub`, the stalled party is core 0. Classify that case by core 0's own thread CPU clock and state, never as a worker finding.
- (2) **Define the middle case:** 0 < worker CPU advance < Δ_h.
- (3) **Replace "the kernel's doing"** (adr:162) with what is true. A worker that neither runs nor progresses was blocked by harness code (the delay generator's sleep, a dead thread) or starved by host configuration. A practical discriminator is the worker thread's scheduler state (`/proc/self/task/<tid>/stat`): runnable means INVALID (starved); blocked means a **harness FAIL**, never INVALID, because `src/machine` cannot block (CS5). T-STALL (g3) then tests the blocked worker as a harness FAIL, and the INVALID branch through an injected state reading.
- (4) **Bound the repeats:** a second INVALID on a quiet host is a FAIL of the harness.
- (5) **A failed clock read** (worker clock id invalid) is a FAIL named as such, never a silent `now = 0`.

This does not touch item (7): the core-0 deadline rule (a)-(c) stands. It is what (xxxi) asks Francesco to ratify, so it must be right before he sees it.

**C-B. `drain-window` adds a fifth drain call site that ADR-0072 D3 enumerates and frozen check R16 (b) closes; neither is listed (adr:130 site 8, adr:115 gate 7; spec:81; spec 8.2 spec:230; Amends adr:265-286; A-Q1 (xxxii) adr:338).**
- ADR-0072 D3 (ratified) names the drain's callers: "(a) ... (b) ... (c) in the attach and detach of either sink ... and (d) by the producer when the log is full" (`docs/adr/0072-presentation-detached.md:35`).
- `tests/check_component_observation.sh:2461-2464` (R16 (b)) requires `am_bus_present(` to be called **once each** from exactly `am_bus_display_attach`, `am_bus_display_detach`, `bus_audio_change`, `bus_pres_make_room`, `am_machine_step` and `am_machine_reset`. The specified `am_bus_present(bus)` inside `am_bus_present_window` (spec:81) fails it.
- Spec 8.2 lists R12-R14 and R16 (a) only. Amends row 9 annotates ADR-0072 **D2**, not D3.
- Required, one of:
  - **(i)** list it: an Amends row annotating ADR-0072 D3 with a fifth site (e), the R16 (b) amendment in spec 8.2, and the A-Q1 wording;
  - **(ii)** the smaller change (Manifest §6.5): **refuse `am_bus_present_window` on a bus whose cores are started**. The refusal is keyed on `started`, a core-0 flag, so it does not depend on core 1's progress; the ADR's reason for rejecting a refusal (adr:130) covers only a progress-keyed refusal. The only caller (`guest.c:927-929`) declares the window "before the first step", so R0542 calls it before `am_machine_cores_start`. This removes the wait, mutant 24, T-RESET (e)'s drain and the ADR-0072 D3 extension. Record whichever is not chosen in Alternatives.
- Under (i), state also what happens after a failed step. With `wrap_pending` still set, the drain would fire `on_frame` inside `am_bus_present_window` and accept a call the serial schedule refuses (`row_w != row_r`). This is outside a conforming run; say so, or refuse when `wrap_pending`.

**C-C. Gate 4 (c) cannot pass as written, and "no frozen test is edited" is false (adr:37 [C4 block]; spec:39 rule 12, spec:197 6 (c), spec:230 8.2; A-Q1 (xxxiv) adr:340; it:45).**
- `tests/machine/test_disk_drive.c:1405` and `:1417` assert `sizeof(am_machine_t) == 1486032u`. With `AMINDS_MACHINE_CORES=ON` (about 5.06 MB) both fail.
- Spec 6 (c) says such assertions are "amended in 8.2, not skipped", but 8.2 does not list them. D2.3, rule 12, (xxxiv) and the Italian page all say no frozen test is edited. Spec 8.2 itself already amends R0526's tests "under the ON build".
- Required: list `test_disk_drive.c:1405`, `:1417` in 8.2 (an `#ifdef AM_CORES` branch carrying the ON figure, computed at Gate 3, the OFF figure unchanged), and correct the four sentences to "no frozen test is skipped; the layout-specific assertions of 8.2 are amended under ON only".
- The `ulimit -s 65536` mechanism itself is accepted (section 1, C4).

**C-D. Name the mechanism that injects the per-replay delay and measures `rcm` without code in `src/machine` (spec:79, :105, :169, :193; adr:162).**
- `am_cores_worker_run` "replays `replayed_serial+1 .. pub`, returns when empty" (spec:63). The harness therefore cannot act *between* replays, yet the delay is drawn "before each replay" (spec:105, :169) and `rcm` is a "per-replay CPU time".
- If Gate 3 puts a per-replay hook in `am_cores_worker_run`, either the shipped code gains it (under `AM_CORES`), or the delayed Oracle runs need the instrumented library, contradicting CS10 and C6's scoping.
- Required: state the mechanism. P-REPLAYTIME already used one that works: link-time `-Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only` in the harness and exporter targets. The calls cross translation units (`am_cores.c` to `am_denise.c`), and the host library is not LTO. Add a CS10 line that the Oracle and `refexport_cores` link the un-instrumented library with only those wraps.

**C-E. A-Q1 is not yet exhaustive (adr:294-346; it:29-55).** Each of the following must be listed (or its text struck) before Francesco sees the page:
- (1) **Amends row 16** (adr:286), the annotation of ADR-0079 D2.6 (e) and (f) (7) that carries the host rule and **R0542's K-image worst-field obligation**. (xxvii) still says "Amends rows 1-15" (adr:331); the Italian page says 1-16 but never names row 16's content. My acceptance of the (7) deferral (section 3) rests on Francesco ratifying exactly this reading. It must be a named item, with the consequence of striking it: (7) becomes unmet and Q3 returns.
- (2) **`_Atomic uint8_t started`** in `am_cores_t` (spec:61). It is not in D3.1's table, which says "and no others" (adr:43). CS1 requires every `_Atomic` to be in the table. It is core 0 only, so either make it a plain `uint8_t` (then no listing is needed) or add it to D3.1 and list it.
- (3) The rev-2 register rows **R-HOST-STACK** and **R-TEARDOWN** (adr:290). (xxvi) lists rev 1's five.
- (4) Whatever C-B, C-C and C-D add.
- Rewrite the Italian page to match (section 4).

**C-F. Stale counts and one inconsistency (to fix in the same pass).**
- spec:34: "the six gates" (now seven).
- spec:197 (f) and spec:238 step 8: "`mutate_cores.sh` 22/22" (now 25/25). A Gate 4 reader could accept 22.
- spec:225, CS10: "the `-D` sets of the three host libraries" against D2.3's two (adr:37) and spec 2.7's two (spec:109). Name the third: the `AM_CORES_CHECK` variant T-LIVE and T-STALL link, since P1 and P2 are asserted inside `src/machine`'s wait functions (spec:88). Or move the checks into the harness.

### NOTES

- **N-1 (D3.6, adr:65).** "No sink callback between peek and release" is false when the log is full. `bus_pres_push_row` calls `bus_pres_make_room`, which runs the E-PRES-FULL drain (`am_bus.c:1397-1405`, called from `:1479`) between the peek and `am_denise_ring_release`.
  - The conclusion holds: that drain hands the sinks the **log's** slots; every machine call from inside it is refused (`draining`); and `ring_r` is not released until after it, so core 1 cannot reuse the slot.
  - Reword.
- **N-2 (A-T limit, adr:225; spec:161).** "A step of at most 511 lines never fills the log, on either schedule" ignores the cores lag.
  - On cores, a step appends its own L rows **plus** up to N-1 = 255 rows of records closed earlier and replayed during it. So an inline drain can run on cores from L ≥ 257 and the in-step call order can differ.
  - The exact-order bound under cores is **L ≤ 256**, from L + 255 ≤ 511.
  - The titles' conclusion holds (peak 229). No T-SINKS input currently lies in 257-511, but the stated bound would make a future one fail spuriously.
- **N-3 (D7.4, A-T).** State the line-advance equivalence of section 1a (`am_machine.c:1318-1324`). The exporter's F line is read after `am_machine_line_advance`, the spec's emulation after each step, and they agree only because a wrapping step is always an advance's last.
- **N-4 (T-WAKE-LAT, spec:185; adr:187).** A lost wake waits for the next 10 kHz event-stream tick, so a mutant's latency is roughly uniform over 0-100 µs, with a **median near 50 µs**: exactly the proposed threshold. Use a statistic with separation, for example p90 below about 20 µs, where the mutant's p90 is about 90 µs; Gate 3 measures it.
- **N-5 (duration).** D10.6 (c) and spec 2.6 bound each Oracle-run delay at 10 ms "before each replay". About 4 x 10^6 replays on *State of the Art* at a few ms each is hours per run. State the distribution (for example, a delay with probability p), for T-LIVE's `{short, long, whole step}` as well, so the seeded runs finish and stay under the 60 s watchdog.
- **N-6 (`am_machine_cores_stop`, adr:131; spec:96).**
  - State whether a step after the stop is refused or runs the serial schedule. `den_cores` is cleared and rows may still be in the ring; serially they would be delivered at the next hook, in order.
  - State that a stalled machine stays started, so `am_machine_shutdown` is refused forever and its drive flush (ADR-0061 D3.2) never runs. On the host this is acceptable: the run already FAILs.
  - R0542 must order the stop before every board error-path shutdown: `guest.c` has 14 `am_machine_shutdown` calls, one at `:931` right after the window.
- **N-7 (`quiesce` cost).** It is not a drain, by design. Fine. T-TEARDOWN's sentinel check is good.
- **N-8 (D7.6).** Name the schedule-dependent instrument words (`row_peak`, `inline_drains`, `den_rows_delivered`; section 1a). R0542 must read `pres_inline` / R-PRES-FULL on a cores image with that in mind.
- **N-9 (spec:193 (6)).** "`ww` equal to the number of F lines" holds only if every end-of-field row has `units != 0` and the display has `on_frame`. The wait runs on `wrap_pending` regardless. Define `ww` against end-of-field closes, or state the equality's premise.
- **N-10 (CMake, spec:109).** `AM_CORES` (and `AM_CORES_SWITCH`, and `AM_CORES_CHECK` if it changes any layout) change public struct layouts. They must be **PUBLIC/INTERFACE** compile definitions of the library targets, or a consumer compiled without them would disagree with the library about `am_machine_t`. CS10 should check propagation. T-LAYOUT and C4's negative control would expose a mismatch, but say it.
- **N-11 (ON suite).** `tests/machine/test_audio_sink.c:465`, `:511`, `:585` `calloc` the machine. glibc returns 16-byte-aligned memory, not the 128 that `_Alignas(128)` declares. This is harmless (no cores are started; every atomic remains naturally aligned) but formally UB; record it.
- **N-12 (Consequences, adr:261).** "Sitting (b) is the board-level check of the object code" means the **hash image's** object code: same `src/machine` sources and defines as a future shipped cores image, a different link. No sitting checks the shipped cores image's object code. Say so.
- **N-13 (g0:63).** The annotation is a fourth cell in a three-column table, which GFM ignores. Move it below the table, as at F-A.
- **N-14 (A-Q2 fairness, adr:350-358; it:15-25).** Fair overall: it states what he answered, what changed and why, the cost, and the real alternative O2. Three corrections:
  - cite **run S** (390/234), the single-wrap case that resembles the 3,916 *State of the Art* lines, not only run B and the parked loop (adr:354; it:19);
  - label "core 1 reaches it within a replay or two" as [inferred], to be measured by `ww` in R0542's forced-wait and tripwire sittings (adr:356 states it as fact; D7.5 at adr:99 correctly says [inferred]);
  - the Italian "anche nel caso del campo fermo" mistranslates the parked loop: say "programma fermo in un ciclo".
- **N-15 (spec:79).** `rcm` appears inside the sentence "all listed in HASH-EXCLUSIONS", but it is a harness value, not an `am_bus_t` member. Separate it.

---

## 3. ADR-0079 D2.6 (f) (1)-(8): the record for R-Q3-RETURN

| item | verdict | basis |
|---|---|---|
| (1) wait-for table acyclic, edge by edge | **MET** | Re-derived with nine waits (adr:138-149). `drain-window` waits for `den_serial - 1 = pub`, and `quiesce` for `pub` (P1 with equality). Neither adds a core-1 wait. Core 0 waits only on `replayed_serial` and the lock; core 1 only on `pub` and the lock. The `pub`/`replayed_serial` edges are mutually exclusive by P1, and the lock edges are acyclic by P2. |
| (2) progress sources; wake as premise | **MET** | Unchanged. The A72 wake argument is correct (attempt 1 N1). T-WAKE-LAT adds an ordering-mutant kill (N-4 on its threshold). |
| (3) ring bound, general form | **MET** | Unchanged (adr:74). The new drains only deliver, which lowers occupancy. |
| (4) Paula whole on every record-opening path | **MET** | Gate 7 and the two new sites open no record and touch no Paula point. T-SINKS compares every sample's step. |
| (5) depth against the peak | **MET** | 230 ≤ 255; `fqw` = 0 asserted on the titles. |
| (6) pthread proof: 585 and ≥ 1,155-line steps, predicate, mutants | **MET** | Recipes measured and reproduced (585; 1,170). Output equality includes the exporter's F-line partition (adr:167; spec:141, :161, :169), and mutant 23 fails only on F lines. P1-P3 are operational (adr:151). 25 mutants with named kills. C-A and C-D are harness conditions; they do not make (6) unmet. |
| (7) Δ and Δ_lock derived, with stated margin | **MET.** Host: D10.6. Board: D10.3, with the K-image worst-field confirmation **accepted as R0542's named obligation** | **Host:** the clock measures only the worker's own CPU time, so the `FATAL` fires on a worker stopped while running (a lost wake, a loop) and never on a slow or descheduled one. That is (7)'s stated purpose. Δ_h and Δ_lock_h sit about 33,000 x and 3,300 x above the largest host replay measured, with an `rcm` reading rule on the titles. **Board, the deferral, accepted for five reasons:** (a) the derivation (7) asks for exists now, from the caps and from the board's measured per-record replay times (R0537's p99 bin edge, 101,376 cycles), with a stated margin of 1,487 x, or **148 x after a 600 MHz throttle and a cold restart together**; (b) the K image (the only source of "the K image's worst field") does not exist before R0542 under Francesco's own **Q1 S1**, so no revision of R0541 could satisfy that clause literally; the clause is a confirmation of an input, not a missing argument; (c) the consequence of a bad confirmation is bounded and named: Δ revised upward to restore a margin of 100, recorded, annotated, register row R-K-WORST-REPLAY (adr:157); (d) the real stop stays armed through R0542: "A `FATAL` on a legal program ... in any sitting returns Q3 to Francesco too" (`0079:169`), and D2.6 (g) keeps the terminal failure for a dead worker; (e) firing R-Q3-RETURN now would return Q3 with no new evidence against the liveness argument, which is sound. **Condition:** the reading must be ratified by Francesco as a named A-Q1 item (Amends row 16; C-E (1)). If he strikes it, (7) is unmet and Q3 returns before Gate 3. |
| (8) injected clock: slow, stopped, stopped in section | **MET** | T-STALL (a)-(f), now covering all nine waits including `drain-window` and `quiesce`; (g) adds the host clock (C-A amends (g3)). |

**R-Q3-RETURN does not fire.** All eight items are met. (7) is met for the board on the condition that Francesco ratifies the named deferral (C-E (1)). The session that opened ADR-0080 has nothing to route to Francesco under R-Q3-RETURN at this point.

---

## 4. The Italian page (`docs/a_q1_domande.md`)

**Fidelity.**
- A-Q2 and (xxx)-(xl) match the ADR, with three exceptions:
  - "Nessun test viene modificato o saltato" (it:45) inherits C-C's false claim;
  - "Amends 1-16" (it:38) disagrees with the ADR's (xxvii), "1-15", and row 16's content (the (7) deferral) is never stated as something he ratifies (C-E (1));
  - "campo fermo" (it:19) misnames the parked loop (N-14).
- Line it:11 describes the R-Q3-RETURN state correctly for "before attempt 2". After this review it should say that attempt 2 recorded (7) as met, the board half resting on a confirmation in R0542 **that he is asked to ratify**.
- (xxxi)'s plain-language description of the watchdog will need C-A's corrected classification.

**Understandability for a non-developer.**
- A-Q2 is clear: what he answered, what changed, why, what it costs, and a recommendation. It is good.
- The rev-1 summary (it:34-38) and (xxxvi)/(xxxvii) are opaque: `pub`, `den_cores`, "image-wide `-mno-outline-atomics`", "W9", "contatore `mw`".
- Each needs one plain clause. Two examples:
  - (xxxvi): "un controllo automatico in più sull'immagine della scheda: le istruzioni speciali del blocco compaiono solo dentro le due funzioni del blocco";
  - (xxxvii): "un contatore che dice quante volte il core 0 ha dovuto aspettare a fine riga".
- The page should also say plainly which answers would send Q3 back to him: striking row 16, (xxxi) or (xxxviii).

---

## 5. Does anything go backward?

- **Gate 0:** nothing returns. Q1 S1, Q3 a, Q4 a, Q5 and Q6 stand. **Q2 O1 stands**; its corrected target is A-Q2's, recommended (a).
- **Gate 1:** text revisions per C-A to C-F. None changes a decision of ADR-0080 except C-B's option (ii), which is a smaller replacement for one site.
- **ADR:** ADR-0080 remains the one ADR this release needs (Manifest §7.5). No further ADR is required. C-B (i), if chosen, is an annotation of ADR-0072 D3 inside ADR-0080's Amends table, not a new ADR.

---

## Verdict (a recommendation for Francesco's approval)

**PASS WITH CONDITIONS.**

- **B1 is closed.** I re-ran the corrected wait myself, and it gives the serial schedule's F lines on run B (789/147), run S (390/234) and the parked loop. My own intermediate-progress variant also agrees on 12 seeds. No other consumer partitions by core 1's progress.
- **Conditions C1-C8 are closed** or reduced to the conditions below.
- **ADR-0079 D2.6 (f) (1)-(8) are all MET.** The board half of (7) is accepted as R0542's named obligation. **R-Q3-RETURN does not fire.**

**Conditions to meet before Francesco sees A-Q1 and A-Q2.** All are text edits to the ADR, the specification and the Italian page. None requires a new prototype.
1. **C-A:** the host watchdog's classification made complete and correct (worker had work for FAIL; middle case; harness-blocked is a FAIL; repeat bound; failed clock read).
2. **C-B:** `drain-window`'s new `am_bus_present` site either listed (ADR-0072 D3 annotation, R16 (b) in spec 8.2, A-Q1) or replaced by the refusal on a started machine, with the other option in Alternatives.
3. **C-C:** `test_disk_drive.c:1405`/`:1417` in spec 8.2, and the "no frozen test is edited" sentences corrected (D2.3, rule 12, (xxxiv), Italian page).
4. **C-D:** the per-replay delay and `rcm` mechanism named outside `src/machine` (for example `--wrap`), with a CS10 line.
5. **C-E:** A-Q1 completed. Amends row 16 is named, with the consequence of striking it for R-Q3-RETURN. `started` is made plain or listed. R-HOST-STACK and R-TEARDOWN are listed. C-B, C-C and C-D's additions are listed. The Italian page is updated to match, including N-14's corrections.
6. **C-F:** stale counts (seven gates, 25/25) and the CS10 three-versus-two libraries.

**How to check them.** The edits do not change a decision of ADR-0080 (C-B (ii) narrows one site). The session may verify them against this list, item by item, with `verify_quotes_gate1.sh` extended to pin each edit. A Gate 2 attempt 3 is **not** required unless an edit goes beyond this list. The notes N-1 to N-15 are recommendations; N-1, N-2, N-3 and N-14 are worth taking in the same pass.

Final approval of the release past Gate 2, and the answers to A-Q1 and A-Q2, are Francesco's.
