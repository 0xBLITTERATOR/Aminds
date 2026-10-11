# R0541 Denise on core 1 (host half) - Gate 2 Architecture Review (blind), attempt 1

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), configured effort **high** (`~/.claude/settings.json`, `modelSettings."claude-opus-5-5".effortLevel = "high"`; the repository's `.claude/settings.json` carries no model key). Opus is required by Gate 0's recorded rule-13 escalation (`R0541_Denise_Core1.md:5`) and by Francesco's answer **"Q6 Opus"** (`R0541_Denise_Core1.md:56`, `:62`). It is also the `gate-architecture-review` agent's frontmatter default. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply. No fallback was observed.

**Reviewed:** `releases/R0541_Denise_Core1/docs/adr_0080.md` (ADR-0080, PROPOSED rev 1; cited `adr:n`) and `releases/R0541_Denise_Core1/specs/denise_core1_host.md` (cited `spec:n`), at `main` `0f928a06`. **Binding inputs:** ADR-0079 RATIFIED (`docs/adr/0079-cores-allocation-and-schedule-contract.md`, cited `0079:n`); the Release Document with Gate 0's F-A..F-J and the answers "R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus."; Manifest v2.1 §4.4, §17.3, §17.8 (read); ADR-0066 D3/D4/A1 (read at the cited lines); the Gate 0 record and `docs/sources/`; and the code at HEAD.

**What "blind" meant.** I formed a view of every decision from the Manifest, the ratified ADRs, the code and my own runs before I opened `docs/prototype/README.md`, `p_fa.out`, `fa_unit.c` or `fa_o1.patch`. The decisive finding, B1 below, was formed from reading `am_bus.c`, `am_machine.c` and `refexport.c`. I then read the prototype to see what it had measured, and extended it to measure what it had not.

**What I ran.** Nothing in the repository was touched or committed. Nothing ran on the board. No ROM, ADF or firmware bytes appear here; the titles were not run.
- `docs/sources/verify_quotes.sh`: **114 checks, ALL QUOTATIONS PRESENT**. `verify_quotes_gate1.sh`: **153 checks, ALL QUOTATIONS PRESENT**.
- **P-FA, rebuilt and extended**, in `/home/francesco/projects/r0541-g2-scratch/` (a `git archive HEAD` extract outside the repository, deleted afterwards; `git status` clean). I used gcc 14.2.0, `-O1 -std=c11`, the prototype's `fa_o1.patch` applied with `patch -p1 --fuzz=0`, and R0528's `synth_rom.h`.
  - My probe `fa_g2.c` is P-FA's driver plus an emulation of the exporter's F line (`refexport.c:142-169`, `:519-528`): `frame_hash` and `frame_lines` accumulate in `on_line`, `on_frame` only sets `field_done`, and the F line is emitted **after the step**.
  - It reproduces P-FA's counts: `on_frame` 3 of 12 (run B) and 2 of 12 (parked) on today's code; 12 of 12 with the O1 patch.
  - Saved in the session scratchpad: `scratchpad/r0541-g2/evidence/fa_g2.c` and the twelve `out_*.txt` files.
- **Golden manifests read** for the per-field line count: `golden/<title>/manifest.txt`, F-line field 6.
- **Layout:** `sizeof(am_machine_t)` = 1,486,032 B at HEAD; `am_denise_t` sits at offset 16 mod 64 (F-E confirmed).
- **Host facts:** `/proc/cpuinfo` lists `evtstrm` and `atomics`; the CPU implementer is 0x61. This confirms P-WAKE's explanation of the masked lost wake. `ulimit -s` is 8192.

---

## 1. What is genuinely new

1. **The first shared writable machine memory across two cores**, under a C11 acquire/release protocol inside `src/machine`. Four cells (P, D, R, A), the record pool and the row ring (adr:38-46). This is the first `stdatomic` in the machine tree; Gate 0 found none anywhere.
2. **The first core-0 waits on another core inside the machine:** `fq` inside `enter_one_cck`, before the chipset tick, plus `merge`, `wrap`, three drains and `lock` (adr:126). All carry per-progress deadlines through a HAL hook.
3. **The first two-core mutual-exclusion cell**, ADR-0066 D4's collision lock kept as ratified (adr:68-74). It forces the first read-modify-write in the machine, and with it F-D.
4. **The log's end-of-field marker moves from the timing to the record** (`eof` in the record's pad byte, copied into the row's tail). On every schedule under the option, the serial one included, the marker is the row's (adr:86-88). **This is the one place where a schedule changes what the Oracle's input tool sees, and B1 is there.**
5. **A third schedule** (`den_cores`) beside the serial one and the test-only deferred one, with a normative six-gate table (adr:96-107).
6. **A host pthread proof on real weak memory** as the liveness evidence ADR-0079 D2.6 (f) demands, with 22 mutants (adr:153, :175-202).

Nothing here is a variation already resolved. The nearest precedent is R0536's barrier worker (ADR-0075), and ADR-0080 reuses its wake protocol and spacing rule, correctly.

## 2. Priority order (Manifest §7.3, v2.1; scanline determinism above it, §4.4)

- **Scanline determinism / ε = 0 (above the order).** The mechanism changes *when*, not *what*, for barrier hashes, samples, collision bits and field boundaries; I checked each, section 5. **It fails for the exporter's F line**: as specified, the content of the F line for a field whose wrap falls inside a multi-line step depends on how far core 1 has got (B1). Manifest §17.8: "running twice tests the determinism itself". Two cores runs of *State of the Art* would differ.
- **Historical Fidelity.** No emulated behaviour changes; the Reference's output is the target, unchanged.
- **Architectural Correctness.** The ownership table, ordering, ring bound and wait-for graph are sound (sections 5-7). Gaps: B1, missing drain or refusal sites (C2), and the lend (C3).
- **Performance.** O1's cost and the lock's cost are inside ADR-0079 D5.8's margin. The B1 fix does not change the order of magnitude (section 4, B1 "cost of the fix").
- **Maintainability.** The third schedule and its gate table are explicit and testable. `den_defer` is kept, not refactored (§6.5).
- **Reproducibility.** The host proof runs the same C and the same LL/SC lock form as the A72 (adr:72). The host's limits are stated (adr:244).

## 3. Boundaries touched

- **Layer Responsibility (§14.2) / State Ownership (§15.6).** The bus keeps sole ownership of chip state. Denise's image is single-writer except cell A, the named exception (ADR-0079 D2.3). Every core-0 reader of Denise is behind a drain or refused (adr:56). **Touched and respected**, except the unlisted readers and sites of C2.
- **No Leakage (§14.3).** The timer and print stay in the HAL through `am_cores_clock_t` (adr:144). There is no `pthread`, `sched_`, system register, `WFE` or `__asm__` in `src/machine` (spec CS4-CS5). The host wake wrapper is in the test (adr:172). **Respected.**
- **HAL boundaries (§14.4).** R0541 touches no HAL file but the E-LPROF deletion (adr:21). The board's flags and worker are R0542's. **Not touched in R0541.**
- **Component Isolation (§16.2).** `am_cores.c` includes `am_denise.h` and not `am_bus.h`, and the worker reads no `am_bus_t` field (CS3). **Respected.**
- **No Hidden Coupling (§16.3).** The cell table is exhaustive and policed (CS1-CS2, T-LAYOUT). **One hidden coupling was missed: the exporter couples field attribution to step ends** (`refexport.c:519`). The design treated that as invisible (A-T (ii)); it is B1.

---

## 4. Findings

### BLOCKING

**B1 - O1 as specified makes the exporter's F line schedule-dependent on the acceptance set. A-T (ii) is false, and the prototype did not measure what the ADR says it supports.**

*Where:* adr:89 (D7.4), adr:91 (D7.6), adr:208 (A-T), spec:118, spec:138; `docs/prototype/README.md` claim (3); Gate 0 record `docs/gate0_research.md:63`, `:84` (F-A (4)), `:308-309`.

*The code:*
- The exporter does not close a field at `on_frame`. `on_frame` only sets `field_done` (`refexport.c:169`).
- The F line, with `frame_hash`, `frame_lines` and the AMROWS1 row hashes, is written after `am_machine_line_advance` returns (`refexport.c:519-528`). That is after the drain of the step that wrapped.
- On the serial schedule every row closed in that step reaches `on_line` in the same drain, the post-wrap rows included, after `on_frame`. So they are counted in the field that just ended.
- D7.4 waits only for `wrap_serial`. The rows of records closed after the wrap in the same step then reach the log only if core 1 has already replayed them.

*Evidence, run* (`scratchpad/r0541-g2/evidence/`). Run B, the O1 prototype, and the exporter's F-line emulation:

| schedule | F line at step 88030 (the two-wrap step) | next F line | total |
|---|---|---|---|
| serial logged | 789 lines, `865059faef2340a2` | 147 lines | `743b9096bde2dc90` |
| O1, wait for every closed record each step (P-FA (2)) | 789 | 147 | `743b9096bde2dc90` |
| **O1, wait for the last wrap only (P-FA (3), "the exact rule" D7.4 cites)** | **624**, `7029051091333c33` | **312** | **`1d8b2731da98074a`** |
| O1, wait for every record closed in the wrapping step only (my fix) | 789 | 147 | `743b9096bde2dc90` |

The parked ROM has no multi-line wrapping step, so all variants agree there. P-FA compared only the `on_frame` count, its step indices, and the ordered row chain. None of these sees the partition, so "gives the same result" (README claim 3) and "PROTO P-FA (3) ran this exact rule" (adr:89) do not carry D7.6's "no consumer changes, the exporter's `F` line ... see[s] `on_frame` where [it does] today".

*On the acceptance set* (read): `golden/state_of_the_art/manifest.txt` has **3,916 of 12,800 F lines with `frame_lines` not 312 or 313**. They come in pairs such as 315/309, 392/232 and up to +172, which is exactly post-wrap rows attributed to the closing field. *Capricorn One* (312/313 only) and *Workbench 1.3* (312 only) have none. With a real worker, each of those ~1,958 boundaries would read between the two extremes depending on core 1's progress. D14 (2) would fail at Gate 4, and two cores runs would differ (§4.4).

*Why the plan would not catch it before Gate 4:*
- T-FA's inverted form checks `on_frame` counts and step indices (spec:118).
- T-SINKS compares rows "in order and by field, not by step" (spec:138), which is exactly A-T (ii).
- T-LIVE's "output equal" names no partition.
- On any program outside the three titles (R0522's run B is in the frozen suite), nothing would catch it.
- A-T (ii) ("no sink observes ... the step in which an ordinary row ... arrives") is refuted by its own ground: adr:208 cites `refexport.c:519` as the exporter reading "its field counters after the line advance", and that is the mechanism by which it observes the step.

*Root cause in Gate 0 (protocol Family B, weighting).* The record weighed the exporter as "the `F` line closes at `on_frame`" (`gate0_research.md:63`) and "a row arriving after `on_frame` lands in the next field" (`:84`), citing `:169` and `:519`. `:519` says the opposite. The Oracle's own reference data (the golden `frame_lines`) was not consulted; it would have shown the quirk. ADR-0066 D3 already contained the warning (`0066:115`: "the frame hash and the rows file of a consumer that may receive rows after the wrap (cores) close when a row of a later field arrives in serial order"), and nobody weighed it against the exporter's code.

*What must change (all within O1; nothing returns to Gate 0):*
- (a) **D7.4: at the end of a successful step that closed a field-end record, wait for `replayed_serial >= ` the serial of the last record closed in that step** (the step's last close; equal to `wrap_serial` in the common case), then deliver. Name it in the deadline list. P1 holds: target ≤ `pub`. A failed step carries the target forward as `wrap_pending` does today.
- (b) **D7.6 and Amends row 1** restated. The sentence of `0066:115` (frame hash and rows file closure on cores) is also superseded and must be named.
- (c) **A-T rewritten.** For every step in which `on_frame` fires, the set and order of rows delivered by that step's end is compared exactly. The "by field, not by step" relaxation holds only for rows of steps that fire no `on_frame`.
- (d) **T-FA inverted and T-SINKS** must compare the exporter-emulated F lines (`frame_hash`, `frame_lines`, per-row hashes, `audio_samples`) between the serial and cores runs. They must run on R0522's run B (its two-wrap step) **and** on a step that wraps once with lines after the wrap.
- (e) **A new mutant**: the wrap wait's target `wrap_serial` instead of the step's last close, killed by (d).
- (f) **A-Q1** lists the change of target explicitly. Francesco answered Q2 on "the replay of the wrap's record, then delivers the rows as the serial schedule does" (RD:44). The fix is that sentence's intent, but it is a different wait target and his to see.
- (g) **Gate 0's record annotated** in place (F-A (4), the Family-B row, section 5 items 2-3), as R0540's attempt-1 C13 was.

*Cost of the fix:* when the wrap is the step's last close (all of *Capricorn One*, the tripwire title) it is identical. In a multi-line wrapping step, core 1 has had the whole step to catch up, so the extra wait is about the last few records' replay. That is inside D5.8's margin [inferred], and the tripwire is unaffected.

### CONDITIONS

**C1 - Δ and Δ_lock are derived for the board only. On the host they can fire on a slow (preempted) thread, which is ADR-0079 D2.6 (f) (7)'s failure mode.**
- *Where:* adr:144-145, spec:91 (`refexport_cores`: "a clock hook on `CLOCK_MONOTONIC`, `delta` = 100 ms").
- The derivation covers a 600 MHz throttle and cold caches on bare metal, where nothing preempts a core (adr:145). On the host, the worker is a Linux thread.
- **Δ_lock = 1 ms is inside one scheduling quantum.** A worker preempted while holding cell A's lock (the fold) makes core 0's merge spin for more than 1 ms. That produces `FATAL cores-stall wait=lock` on a legal program in the Oracle runs (D14 (1)-(2)) on a loaded 4-CPU host.
- The 100 ms Δ is likewise exceedable under load.
- That is a host-proof `FATAL` on a legal program, which **fires R-Q3-RETURN (b)** (`0079:282`) for a reason that is not a defect.
- T-LIVE disables the deadline (spec:146), which is right. The Oracle runs and T-SINKS do not say what they use.
- *Required:*
  - State the host's deadline policy with its reason. Either the deadline is disabled outside T-STALL and a test watchdog bounds the run, or host values are derived from scheduling with a stated margin (for example, seconds).
  - State that a host `FATAL` under that policy is a finding, never a timing artefact.
  - Separately, (7) asks for "the K image's worst field, not only R0537's mean" (`0079:168`). D10.3 uses R0537's p99 and defers the worst field to R0542 ("a worst replay above Delta / 100 is a finding"). Under S1 the deferral is acceptable, but it must be named as R0542's obligation under (7), with its consequence (a revised Δ), and listed in A-Q1 (see C6).

**C2 - Drain or refusal sites that the "full list" misses.**
- *Where:* adr:109-121, adr:126 ("No other wait on a worker exists").
- (a) **`am_bus_present_window`** (`am_bus.c:1503-1517`; the check is `:1509`) accepts a new copy window when `log->row_w == log->row_r`. Under cores, rows still in Denise's ring (or records not yet replayed) are appended later under the **new** window (`bus_pres_push_row` applies `win_*` at the append, `am_bus.c:1432-1445`). The serial schedule appended them under the old one, so periods outside the new window carry the log slot's stale words. Required: a `drain-window` (wait plus deliver) before the check, or a refusal while `replayed_serial < den_serial - 1` or the ring is non-empty. The board calls it once at setup, so this is practically harmless, but the list claims completeness.
- (b) **Teardown.** Nothing in `src/machine` stops or quiesces the worker. `am_machine_shutdown` (`am_machine.c:759-779`) flushes the drive and clears `initialized`. A caller that shuts down, re-initialises or copies `am_machine_t` while records are in flight races the worker's reads of the pool and its writes to Denise. `rx_cores_stop` (spec:91) is the tool's, and T-harness teardown is unspecified. Required: a named quiesce (drain plus worker stop) as a machine-level precondition of shutdown, re-init and any whole-struct copy, with its own entry in the wait list. No snapshot API exists today, so this is the precondition only.
- (c) The analysis otherwise holds:
  - Display sink attach/detach (F-C), the reset and the switch are covered.
  - Audio attach/detach needs no Denise drain: no wrap row can be pending between steps once B1's wait runs, and rows go to an unchanged display sink.
  - Disk insert/eject and `am_line_attach`/`detach` touch no Denise state.
  - `am_machine_line_barriers` reads only `den_closed` copies.
  - There is no debugger.
  - `guest.c:1152` is R0542's (named).

**C3 - R-DN4 item (3), the lend's lifetime across cores, is not stated, yet Amends row 5 says "R-DN4's five items decided".**
- *Where:* adr:257; ADR-0079 D2.12 item (3) (`0079:176`: "the sink stays on core 0 in R0541, so the lend stays on core 0; ADR-0080 states it"). "lend" does not occur in ADR-0080 or the spec.
- Required: one sentence. A cores machine is logged (D3.4), so the slot is lent only for `bus_pres_push_row`'s copy on core 0, before `ring_r`'s release store; no sink ever holds a ring slot.

**C4 - Gate 4 (c), "the whole frozen suite against the ON machine, all PASS", cannot run as written.**
- *Where:* spec:166, adr:30, D3.2 b.
- At HEAD `am_machine_t` is 1,486,032 B. D3.2 b adds about 3,573,520 B, so the ON machine is about 5.06 MB.
- 97 test frames declare `am_machine_t` on the stack. Several declare two or three in one frame:
  - `tests/machine/test_timing_master_clock.c:718-719`: two, about 10.1 MB;
  - `tests/machine/test_machine_timed_bus.c:286-288`: three, about 15.2 MB.
- Against the default 8 MiB stack (`ulimit -s` 8192), these crash before any assertion. The spec says such tests are "amended in 8.2, not skipped", but 8.2 lists none of them, and amending dozens of frozen tests is not a smallest change.
- Required: state the run's stack requirement (for example, the Gate 4 (c) sitting runs under a recorded `ulimit -s`, with the value and reason in the record) or another stated mechanism. Record the cost of the embedded pool in D3.2 b (Alternatives 5 rejected the caller-owned pool without it).

**C5 - T-LIVE-3's recipe cannot produce the step ADR-0079 (f) (6) requires.**
- *Where:* spec:146 ("`rom_nasty_blit` with a larger BLTSIZE").
- Run B already uses `BLTSIZE` 0x0000 = 1024 x 64 words, the maximum (`synth_rom.h:55`), with `BLTCON0` A→D (`:35`). That is 2 slots a word, about 585 lines, and there is no larger BLTSIZE.
- At least 1,155 lines needs another recipe:
  - four channels (ABCD, 4 slots a word, about 1,155: ADR-0066 D2's own arithmetic) plus bitplane DMA to exceed it; or
  - a Copper list that restarts nasty blits (CDANG).
- The spec must name a feasible recipe and the measured step length it produces before Gate 3. Otherwise (6) is a plan that cannot be executed.

**C6 - A-Q1 misses four additions.** Earlier Gate 2s found unlisted additions every time; so does this one.
- (i) D10.3: "**The K image prints the worst replay's cycles per window (R0542); a worst replay above Delta / 100 (1 ms) is a finding.**" This adds a K-image status field and a reading rule for sitting (c) that is in neither Q5 nor D14.
- (ii) D5.4: W9's **seventh rule** (exclusive-pair instructions only inside the lock's functions). It extends ADR-0079 D3 W9 as ratified. The sixth rule is Gate 0's (4.10) and may be cited as such.
- (iii) Spec 2.3: the counter **`mw`** (merge waits), absent from the ADR.
- (iv) D2.3: the host cores library defines **`AM_CORES_SWITCH`**. So the Oracle runs, T-LIVE and T-SINKS exercise a configuration that the hash and shipped images do not compile (D2.2). The ε = 0 proof of the shipped configuration then rests on the switch code being inert when unused. Either build the Oracle and liveness tests on a library without the switch (T-SWITCH on its own), or list the choice with its argument.

**C7 - R0542's `[BF]` grammar, fixed now by D15.3, would fail against the exporter even with a correct core 1.**
- *Where:* adr:216 ("printed once a field ... compared ... against the host exporter's `F` lines by field index").
- The exporter writes one F line per step in which `on_frame` fired. That covers every row delivered through the step's end: run B has 11 F lines for 12 fields (one step closes two), and *State of the Art* has 3,916 F lines with moved rows.
- A per-field `[BF]` keyed by field index misaligns after any two-wrap step and differs on every wrap-straddling step.
- D15 claims to fix R0542's inheritance "so that nothing is invented there". Required: define `[BF]` as the exporter's own attribution (one line per drain that called `on_frame`, over every row delivered through that step's end, in order), or record that the grammar is R0542's to derive, with this constraint.

**C8 - Gate 0 record annotation.** Annotate `docs/gate0_research.md` in place, as R0540 did for C13:
- the Family-B row at `:63`, F-A (4) at `:84` and section 5 items 2-3: the exporter attributes by step end;
- **the golden manifests' `frame_lines`** as a source the record should have consulted (Family A, a reading-selection miss for the Oracle's own data).

### NOTES

- **N1 - The wake protocol and R-HOST-WAKE-MASKED.**
  - The A72 argument (adr:170) is correct. A store by core 0 to `pub`'s granule after the worker's `ldaxr` clears the global monitor and generates the event. A store before it is seen by the load. `pub` is alone in its granule (but see N6). A lost wake is impossible by construction.
  - The host cannot show the mutant by a hang because Linux enables the 10 kHz event stream (`evtstrm` in `/proc/cpuinfo`).
  - Killing mutant 7 structurally (the monitored address asserted equal to `&cores->P.pub`), together with R0542's four-instruction check, is **adequate for that mutant**. It does not cover an ordering mutant on the host (arm after compare; an `ldar` that arms nothing).
  - Recommended: a behavioural host kill by latency. The P-WAKE mutant ran about 8 x slower (`wake.out`), so a test that counts wakes slower than half the event-stream period would kill those mutants without a hang.
  - `wake.c` arms with `ldaxr` and reads `pub` with a separate `ldar`; D12.1 compares the `ldaxr`'s own value. Both are correct, but R0542's check should pin D12.1's form.
- **N2 - Peterson vs CAS (F-D).**
  - The image-wide flag changes only the ON image's RMW codegen (R0541 touches no board file; the OFF images cannot change), and the A72 has no LSE, so nothing is lost. Choosing it is defensible.
  - A3's first reason is wrong. Peterson needs only **static** identities per call site: "merge" (always core 0) and "replay" (core 1 in P, core 0 in S or at init). Core 0 runs the replay only behind a drain, so the two identities never contend in S. CAS also needs the identity, if the holder is to be named in the `FATAL` (D5.2).
  - Peterson's real advantages are no toolchain dependence (R-CORES-RMW disappears) and no image-wide flag. Its costs are four `seq_cst` accesses (CS4 would admit them) and a longer proof.
  - Recommended: restate A3's reasons. The choice may stand.
- **N3 - D7.3's equivalence (the marker from the row on the serial schedule).** It holds structurally, not only empirically, for successful clocks:
  - `VPOSW`/`VHPOSW` are unclaimed (`am_memory.h:422`);
  - `am_timing_set_interlace` runs only at a clock's start (`am_bus.c:93-99`);
  - so `vpos`, `hpos`, `lace` and `lof` cannot change between the close (`:119`) and the hook (`:211`);
  - every row is delivered in its close's clock, since a reset-only record produces none (`am_denise.c:2150`).
  - It **differs after a failed chipset tick**: the row is delivered later and keeps its mark where the old rule dropped it. This is arguably more correct; state it. T-MARK covers conforming runs only.
- **N4 - The `FATAL` line's units.** ADR-0079 D2.6 (e) asks for "the elapsed cycles"; D10.4 prints ticks. Reconcile, or name the conversion.
- **N5 - Unexplained constants (§7.2).**
  - "Call order exact for steps up to 400 lines" (adr:208; spec:138): where does 400 come from? The row log is 512 and the sample log 4,096 (about 1,154 lines).
  - "now every 64 spins" (adr:144).
- **N6 - Spec 2.1's `am_cores_t` does not isolate `pub`.** `_Alignas(128) struct { _Atomic uint64_t pub; } P;` has size 8, so `den`, `pool` and `pool_n` follow in the same 64-byte line, contradicting "alone in 128 B" (spec:48, adr:40). Functionally harmless: core 0 never writes them after start, and loads do not clear the monitor. T-LAYOUT would fail it. Also, D4.2 puts the stall record in `am_cores_t` while D10.4 and spec 2.3 put it in `am_bus_t`; pick one.
- **N7 - Mutant 1's kill** is described as "the injected-clock stall" (adr:181). T-LIVE runs with the deadline disabled, so the kill is the Paula guard failing the step (`am_bus.c:1243-1251`) or the watchdog. Reword.
- **N8 - T-MERGE.** D8.3's determinism also holds when record S+k-1 holds a `RESET_INSTR`. I checked it analytically: in case B, `due`/`last` bits taken early have keys below `den_last_reset_key`, which core 0 set at the append, so the filter drops them, and the residual state matches. Add that case to T-MERGE explicitly.
- **N9 - CS7's base.** The preprocessed-identity base should be the post-deletion commit (commit 1), not the release base. Removing `am_line_profile.h`'s include may change the preprocessed text by more than blank lines.
- **N10 - Refused open on a stall.** After a refused `bus_den_open`, `am_chipset_tick` still runs with `den_rec` on the just-published record. Both appends refuse a closed record (`am_denise.c` `am_den_record_append`; `am_paula.c:434`), so the only accesses are reads of an immutable `closed`. There is no race. State it in D6.3, so Gate 3 does not "fix" it into one.

---

## 5. ε = 0 and scanline determinism: item by item

| observable | verdict | why |
|---|---|---|
| barrier hashes | **equal** | group 0 hashes `rec->digest` from the `den_closed` copies made at the hand-off on core 0 (`am_machine.c:1197-1201`); `eof` is outside the digest (`am_denise.c:1986-1998` hashes serial, first_hpos, reset_only, entries); the pad byte is offset 17 (record layout: `reset_only` at 16, `n` at 18); the row's tail byte is unhashed. `clxdat`/`clx_merged` change only at merges (below) |
| collision bits | **equal** | traced in `den_fold` (`am_denise.c:2129-2139`) and `am_denise_take_merge` (`:2208-2221`). With core 1 at S+k-2 or S+k-1 at the merge, the admitted mask and the residual are identical (adr:108), including the `RESET_INSTR` case (N8); the lock orders fold against take |
| samples and their delivery points | **equal** | gates 1-2 keep Paula's serial points exactly (`am_bus.c:1274`, `am_machine.c:348`, which under `den_cores` with `den_defer = 0` runs unchanged); reset and attach/detach are unchanged; the exporter's `audio_samples` per F line is a function of the step |
| field boundaries (`fields_closed`, `on_field`, `on_frame`'s step) | **equal** | `fields_closed` is counted on core 0 at the close; `on_frame` follows the row's mark and the wrap wait |
| **rows in the exporter's F line / AMROWS1 / PPM** | **NOT equal as specified (B1)**; equal with B1's fix (run) | `refexport.c:519` attributes by step end |
| board presentation | equal (B1 does not bite) | `on_field` keys on `fields_closed` (`guest.c` boundary block); the framebuffer sees the same `on_line`/`on_frame` order; `[BF]` is C7 |
| `ring_overflow` / which step fails | not an output of a conforming run | D4.6's bound makes the latch unreachable; the read moves to the step end (D4.7) |
| serial schedule under ON (marker from the row) | equal for successful clocks | N3 |

## 6. Liveness: ADR-0079 D2.6 (f) (1)-(8), recorded for R-Q3-RETURN

| item | verdict | basis |
|---|---|---|
| (1) wait-for table acyclic edge by edge | **MET** (complete it per C2) | D9; I re-derived it. Core 0 waits only for `replayed_serial` and the lock; core 1 only for `pub` and the lock. P1 makes the `pub`/`replayed_serial` edges mutually exclusive (core 1 idles only at `replayed == pub >= awaited`). No critical section waits (P2). `fq` runs before the hook (`am_bus.c:120` before `:123`, `:211`) and waits for nothing core 0 holds |
| (2) progress sources; wake as premise | **MET** | the replay is a bounded pure function of record plus Denise state (227 clocks; a full ring latches; it never waits on core 0); the wake is correct on the A72 (N1) |
| (3) ring bound, general form | **MET** | re-derived: at the open of s+1, `replayed >= s+1-N`, so at most N-1 unreplayed at that clock's hook, plus the one close before the next hook, gives at most N rows between deliveries; occupancy before a produce ≤ N-1 < 512. Every close clock has a hook unless the tick fails (a failed step) |
| (4) Paula whole on every record-opening path | **MET** | gate table D8.2; I checked the reset_end path and the Paula guard (cursor = `den_serial` after the close, so it never trips) |
| (5) depth vs measured peak | **MET** | 230 ≤ 255 (`arithmetic.out`) |
| (6) pthread proof, ≥ 585 and ≥ 1,155-line steps, predicate, mutants | **MET WITH CONDITIONS C5 and B1 (d)** | the design and mutants 1-8 match `0079:168`; the 1,155-line recipe is infeasible as written (C5); "output equal" must include the F-line partition (B1) |
| (7) Δ, Δ_lock derived | **UNMET for the host as written** (met for the board's derivation) | C1: Δ_lock = 1 ms can fire on a preempted host thread in the Oracle runs, a false R-Q3-RETURN (b); the K-image worst-field confirmation is deferred without being named under (7) |
| (8) injected-clock slow/stopped/stopped-in-section | **MET** | T-STALL (a)-(f) |

**R-Q3-RETURN is armed, not fired.** Item (7) is unmet and (6) is conditional. This is the first revision. If (7) is still unmet after revision 2, Q3 returns to Francesco before Gate 3 (`0079:282`). Logical liveness itself, Part 1, is sound; what is missing is a parameter policy and a recipe, not the argument.

## 7. Memory ordering

Every publish/consume pair is release/acquire with the right program order:
- `pub` (after `bus_rec_close`, `eof` and Paula; the worker acquires it, then reads the record);
- `replayed_serial` (released last, after the row, `ring_w` and the fold, so its acquire licenses slot reuse: the worker's reads of slot `r` happen-before core 0's rewrite);
- `ring_w` (released after the row, acquired by peek);
- `ring_r` (released after the copy, acquired by the overflow guard);
- `ring_overflow` (acquired at the step end);
- the lock (CAS acquire, store release).

S↔P transitions are ordered by `pub`'s release (S→P) and the drain's acquire (P→S). The pointers in `am_cores_t` are published by the first `pub` store. No pair needs `seq_cst`. The ring bound's general form is correct (section 6 (3)). The ldaxr+wfe wake is lost-wake-free on the A72 (N1).

## 8. F-D, S1 and §6.5

- **F-D.** P-FD shows what the ADR says. The unit flag, the link flag and the attribute fail under `-flto`; image-wide links; caller-only links by object order. An image-wide flag only under `AMINDS_SMP_CORES` changes no default image, and R0541 builds no board image at all. N2 covers Peterson.
- **S1.**
  - R0541's OFF claim is well constructed: a delete-only commit 1 with `cmp` of `kernel8.img` and the ELF; then preprocessed identity, host-object identity and board-image identity (spec 7). The board's source list is explicit (`src/hal/rpi4/CMakeLists.txt:667-685`), so a new `am_cores.c` does not enter the board build in R0541. N9 covers CS7's base.
  - The 3.6 MB growth is confined to `AM_CORES`; the OFF layout and `R-ROW-ALIGN`'s 16 are untouched. Its cost to Gate 4 (c) is C4.

## 9. The Gate 0 record against the protocol

- **Family A** (completeness): the search table is thorough for code names, and the not-read list gives reasons. **Miss:** the golden manifests, which hold the Oracle's per-field `frame_lines`, were not consulted (C8).
- **Family B** (weighting): the row "what the cores schedule delivers to the sinks" weighed the exporter wrongly (B1, C8). Its other rows (the wrap wait's position under ADR-0063 D1, sitting (b)'s meaning, Δ's inputs) are weighed correctly.

## 10. Does this need an ADR? Does anything go backward?

- **ADR.** ADR-0080 is itself the ADR Manifest §7.5 requires: new shared state, new waits and a ratified sentence amended. No further ADR is needed. B1's fix stays inside ADR-0080 and inside O1.
- **Gate 0 scope.** Nothing returns to Gate 0. Q1 S1, Q3 (a), Q4 (a), Q5 and Q6 stand. **Q2 O1 stands.** Its wait target changes from "the wrap's record" to "every record closed in the wrapping step"; that must be shown to Francesco in A-Q1 (B1 (f)).
- **Gate 1.** The specification changes per B1 (c)-(e) and C1-C7.

---

## Verdict (a recommendation for Francesco's approval, not a gate-pass)

**FAIL**, on one BLOCKING finding.

**B1.** O1's wrap wait, as specified, waits only for the wrap record. The exporter attributes every row delivered by the end of the wrapping step to the closing field (`refexport.c:519`). On *State of the Art* 3,916 golden F lines carry such rows, so under a real worker those F lines would depend on core 1's progress. That breaks §4.4 and §17.8 at the Oracle's input. I demonstrated it by a run on R0522's run B (789/147 serial, 624/312 under the cited rule). The fix (wait for every record closed in the wrapping step) restores equality in the same run and keeps O1's cost.

**The architecture is sound in kind.** The cell table, the ordering, the ring bound, the wait-for graph and the wake protocol are correct as I re-derived them. The lock kept as ratified is acceptable. Nothing returns to Gate 0.

**To re-attempt Gate 2 (attempt 2: B1, C1-C8 and a check for new defects), revision 2 must:**
1. B1 (a)-(g): the wrap-wait target, D7.6 and the Amends (`0066:114` and `:115`), A-T, T-FA and T-SINKS on the F-line partition, a new mutant, A-Q1, and the Gate 0 annotation.
2. C1: the host's deadline policy, and (7)'s K-image confirmation named. **This clears item (7). Unmet after this revision, it returns Q3 (R-Q3-RETURN).**
3. C2: `present_window` drained or refused; a quiesce precondition for teardown.
4. C3: the lend stated.
5. C4: the ON-suite stack requirement and D3.2 b's cost.
6. C5: a feasible ≥ 1,155-line recipe.
7. C6: the four unlisted additions listed or withdrawn.
8. C7: `[BF]` defined on the exporter's attribution, or the constraint recorded for R0542.
9. C8: the Gate 0 annotation.

The notes are recommendations.
