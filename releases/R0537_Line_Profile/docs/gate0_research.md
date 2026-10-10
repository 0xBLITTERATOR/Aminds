# R0537 Line Profile — Gate 0 research record

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 11 and 13: Gate 0 stays on Sonnet; R0533 §4.3 recommended Sonnet for R0537; this Gate 0 **confirms** it for Gates 1–5, with the one condition in §8). Settings read, not assumed: the invoking brief names the model; no `/model` change was requested or made. No fallback was observed.
**Date:** 2026-10-10. **Tree:** `main` at `75ef00ab` (R0536 frozen). **Scope:** research only. No `src/`, `include/`, `tests/`, `tools/` change; no ADR text; nothing committed; nothing run on the board. The only things executed were two throw-away compiles in the session scratchpad (outside the repository) to settle one toolchain question (§4.3).

Grades: **[read]** a source quoted or located (file:line); **[inferred]** derived from [read] facts by arithmetic or argument; **[tested: toy]** observed in a scratch program, not in the real image; **[hypothesis]** no source and no test.

---

## 0. Answers in one line each

| # | question | answer | grade |
|---|---|---|---|
| 1 | what must the profile measure | per line, on core 0: Denise's replay `D_N` and Paula's process `P_N` stamped at their call sites; the rest of the bus core's line (`B_N`) as the interval between consecutive replays minus what is stamped inside it; presentation `R` (HAL sink callbacks) and the HAL drain/callback work attributed from the HAL; recorded as **fine histograms of `E_N = Y_{N−1} − B_N` for nested groupings `Y`** plus marginals and sums (the critical path is memoryless per line, so `E_N` is the sufficient statistic) | §3 [inferred from G0 §2.5 and the code] |
| 2 | where does the instrument live | the replay is called by the **bus**, inside `am_machine_step`, from `src/machine/am_bus.c` (`bus_den_process`, `:1218`); nothing HAL-side sees a line's replay. A HAL-only way exists (`--wrap` of `am_denise_replay`/`am_paula_process`) but works only if the callee units are compiled out of LTO, which changes the code under measurement (§4.3). **Two stamp sites in `src/machine/am_bus.c` are the unavoidable-if-LTO answer: that is architecture, needs an ADR and Francesco's word (Q1, Q2)** | §4 [read + tested: toy] |
| 3 | the image | R0536's K-BAR + `AMINDS_LINE_PROFILE` (OFF default; OFF byte-identical to R0536's K-BAR `509263cd…`); one title per kernel (disk name is build-time); State of the Art decisive (two cold boots), Capricorn One and Workbench 1.3 recorded; validity-only rule L1–L7; R0538's `G` formula in §6.4 | §5, §6 [inferred] |
| 4 | ADR; model | **yes, a short new ADR-0076** if Q1 (a); Sonnet for Gates 1–5 with a blind Gate 2 on Sonnet (R0534's precedent), escalating to Opus **only if** Francesco picks the HAL-only wrap (Q1 (b)) | §7 |
| 5 | questions | Q1–Q5 below | §9 |

**Two corrections to the brief's premises, found on the way** (stated plainly, as the protocol requires):
1. **"Denise's host share 16.6–19.9 % (`golden/<title>/profile_host.txt`)" is not a Denise share.** Those files are `refexport --profile`'s output: *host microseconds per field as a percentage of the 20,000 µs of Amiga time*, for the **whole machine**: `tools/refexport/refexport.c:573,577` (`ratio_percent = 100 × host_s / amiga_s`); R0512 reads them as "19.9 % of real time" (`releases/R0512_Phase_Profile/R0512_Phase_Profile.md:28,30`) [read]. The only Denise shares in the record are the **gprof** figures of the **Frozen Reference's** `den_*`: 27.3 % (R0485), 26.37 % on the demo and 32.50 % on the Workbench boot (R0500 `demo_reprofile.md:22`, `workbench_profile.md:38`) [read]. The Roadmap's "26–33 %" (`Aminds_Strategic_Roadmap_v2.1.md:306`) cites exactly these; R0533 repeats them. They are **host** shares of the **cycle-exact Reference** from September 2026, not of the scanline machine and not board shares. No source gives the scanline machine's Denise share on the board; that is what R0537 exists to measure.
2. **"Find out who calls `am_denise_replay` on the board": the bus does, inside the step** (§2). A HAL-side timing of the call is not possible without a link-time interposition.

---

## 1. Method, and the two families of the protocol (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

The protocol is written for hardware ground truth; this Gate 0 has no hardware document to read. Its sources are the project's own code and records, plus one toolchain observation. The two families are applied to those, and the record says so rather than skipping them.

**Family A (completeness): a name was searched across the whole corpus, every hit dispositioned.** The searches (run over `src/ include/ tests/ tools/ docs/adr/ releases/*/docs *.md`, excluding `.claude/worktrees/` and `build-*/` copies, which are mirrors of the same files):

| searched name | hits that matter | disposition |
|---|---|---|
| `am_denise_replay` | `src/machine/am_denise.c:2145` (definition), `include/aminds/am_denise.h:159`, `src/machine/am_bus.c:1221` (the one call, in `bus_den_process`), `am_denise.c:2153,2189` (`den_replay_range`, `am_denise_continue`) | **used** (§2). No HAL file names it [read] |
| `bus_den_process` / `am_bus_den_defer` / `am_bus_den_wait` | `am_bus.c:1218`, `:1302`, `:1319`; callers of `den_defer`: host tests only; refused when a presentation log is attached (`am_bus.c:1304`, R0528 D3) | **used**: the deferred schedule, where a HAL could call the replay, is unavailable on the board (the board attaches the log, `guest.c:916`) |
| `AM_ENGINE_PROF` / `am_engine_prof` | `include/aminds/am_engine_profile.h`; sites in `am_bus.c` (TIM, CHIP, CCK), `am_chipset.c`, `am_machine.c:565` (CPU), `am_denise.c:1628,1900,2108-2121` (DENCOL, DEN), `src/hal/rpi4/CMakeLists.txt:90-95,398-437`, `main.c:3919-4149` | **used** (§4.2): existing sites inside `den_replay_range` are per **tick**, cumulative, one engine per run; **the profile image is refused with the Kickstart stage** (`CMakeLists.txt:436-439`, finding 4), so E-PROF cannot be reused as it stands |
| `E-PROF` (named exception) | `docs/adr/0066-denise-process.md:325,397,416,432` (A1.D8, Q4 "sì"), `SMP_SUBSTRATE_MILESTONE_STATE.md:185`, `tests/check_component_observation.sh:1404-1490` (rules E-PROF (a)–(d), sites pinned by enclosing function) | **used**: the pattern R0537's exception follows; its owner after R0526 is *Components on Cores* |
| `profile_host` / `ratio_percent` / "26" "33" "27.3" | §0 correction 1 | **used**, source weighting in the Family B table below |
| `R-BAR-JOINT`, `-WRITESIDE`, `-SERIAL`, `-SCHED`, `-HEAVIEST`, `-RECSIZE`, `-PAULA`, `R-SMP-FLIP`, `R-DN6`, `R-LAYOUT-LOTTERY` | state file rows (`:181,198,275,289-302`) and `docs/adr/0075-…md` Register | **used**, dispositions in §8 |
| `bus_pa_through`, `am_paula_process`, `am_bus_present`, `bus_pres_push_row`, `ks_drain`, `ks_field`, `ks_boundary` | `am_bus.c:1598`, `:1516`, `:1410`; `am_machine.c:368`; `main.c:2300,2532,2544`; `guest.c:427` | **used** (§2) |
| `--wrap` / `-flto` in the HAL build | `src/hal/rpi4/CMakeLists.txt:76-77` (`-O3 -mcpu=cortex-a72 -flto`), `:667-692` (units already built `-fno-lto` for object-level checks) | **used** (§4.3) |

**Not read in full, with the reason (A-ii):** `releases/R0518_Denise_Detached/docs/gate2_blind_review_1..7.md` (history of ADR-0066, not about cost; the cost files `cost_*_solo.txt` were opened for their totals: candidate 24.2 % of real time on the host against the Reference's solo reading, R-DN6's source); `releases/R0535_Secondary_Release/docs/*` (the worker and the release; R0536's own record supersedes it for the barrier); the Arm documents (R0533/R0536's excerpts) — **no Arm claim is made or needed here**: R0537 adds no CPU state and no core-to-core mechanism. The one hardware-adjacent datum used, `PMCCNTR_EL0` being 64 bits, is ADR-0057 D2.1's [read].

**Family B (source weighting): where two numbers could be set against each other, why one wins.**

| claim | candidates | which governs, and why |
|---|---|---|
| Denise's share of the line | Reference host gprof 26.37–32.50 % (R0485/R0500); `profile_host` 16.6–19.9 % (whole machine / real time); R0518's scanline-machine host files (24.2 % whole machine, Capricorn) | **none is a board share of the scanline machine's Denise.** The three answer different questions (Reference function share; host speed; whole-machine host speed). Roadmap `:306` itself says "host figures, not board". The gprof shares are the only Denise-specific ones and are used **only to size what to look for**, never as an input to `G` (B-i: the single-source claim "27 %" is not cross-checked by any board datum, so it is a hypothesis for R0537 to test, graded as such) |
| the real-time line | 96,450 cycles (64.0 µs × 1.507 GHz) | R0533 §2.7's inference from R0375's PMU/wall pair, restated by R0536; the sitting reads `ratio` directly, which governs over the constant (B-ii) |
| the heavy phase's cost | 115,700 cycles/line at 312 lines/field (R0536 Context 11, from R0532 `ratio` 83.17) against K-BAR's measured OFF `cpl` 116,012.0 / 115,982.1 (R0536 Gate 4 §5.1) | the **measured OFF `cpl` in the image under test** governs: same image, same counters. The 115,700 figure was an arithmetic reading of another image (R-LAYOUT-LOTTERY) |
| `x_d` (the hand-off latency) | R0499's 40–200 ns round trip [E]; R0536's measured 464–517 cycles round trip, one-way 8–9 ticks idle, 12–15 ticks (p50) in the running machine | R0536's measurement governs: primary board observation; R0499's estimate was falsified (Y1). Which of the idle (Part A) or the running-machine figure to use for a *busy* Denise core is open (R0536 Consequences (d)) and is handed to R0538 as a range |

---

## 2. Which line-granular processes exist on the bus core today [read]

On the board there is one core and one schedule, the **host schedule**: everything the scanline machine would distribute runs **inside `am_machine_step`** or in the driver's loop around it.

| work | where it runs today | moves to another core in Manifest §17.3? | stampable from the HAL alone? |
|---|---|---|---|
| the bus process proper (68000, Copper, Blitter, arbitration, audio/disk DMA, drive, serial, CIAs), the record appends, `machine_merge` | `am_machine_step` → `enter_one_cck` …; the record is opened/closed in `bus_den_open/close` (`am_bus.c:1230-1285`) | **stays** (the bus process) | no (inside the step) |
| **Denise's replay of the closed record** | `bus_den_close` → `bus_den_hand_over` → `bus_den_process` → `am_denise_replay`, at the line's close, **inside the step, in `am_bus.c`** (`:1218-1224,1258-1285`; `den_defer` = 0 on the board) | **moves** (Denise, one line behind) | **no**: a call between two model units |
| **Paula's output process** | `bus_pa_through` (`:1598`) → `am_paula_process`, at the close (`:1269`), then `am_bus_deliver_samples` → `bus_pres_push_sample` | **moves** | no (same reason) |
| the row delivery into the presentation log (`bus_pres_push_row`, a 3.7 KB row copy) | `am_bus_deliver_rows` at the step's end (`am_machine.c:361-363`) | the **producer's copy stays with the bus** (R0528 D2); the log is consumed elsewhere | no |
| **presentation's drain** (the framebuffer `on_line`/`on_frame`, the audio `on_sample`) | `am_bus_present`, **the last statement of every successful step** (`am_machine.c:368`), calling the HAL sinks (`fb_on_line` `am_fb_rpi4.c:595`, `audio_on_sample` `am_audio_rpi4.c:423`) | **moves** (presentation) | **yes, at the sinks** (the sink structs are HAL objects, `main.c:781,813`; a timing shim around the callbacks) |
| the HAL models' **machine-facing** steps (`ks_boundary`, the model parts of `ks_field`, `main.c:2532,2544`) | the driver's `on_boundary`/`on_field`, after the step (`guest.c:1000-1010`) | **stay** — "executed at the barrier … in the bus process's context" (§17.3) | yes |
| the HAL's **host-facing** work: `ks_drain` (audio producer refill, `vs_poll`, `kbd_input_poll`, the UART transmit drain; `main.c:2300-2318`), every `DRAIN_EVERY` = 32 steps (`guest.c:364,427`); disk persist stops; the status print | the driver's loop | **moves** (host-facing halves) | yes |
| the governor's pacing (`gov_field_at`, in `ks_field`) | a **wait**, not work; zero when `late = fields` (R0536 P5) | n/a | yes (excluded by the validity rule) |

A step closes ≥ 1 line and can close ≈ 199 (R0536 Gate 0 §2.2) [read]; the replay runs **once per closed line, in sequence, inside the step**, so even a multi-line step contains one replay per line. That is what makes a per-line cut possible at the replay sites and not at the driver's boundary.

---

## 3. What the line profile must measure (deliverable 1)

### 3.1 What the decision needs, restated from the ledger [read + inferred]
- R0533 §2.7 / R0536 Gate 0 §2.5: `T_N = B_N + X_N + max(0, D_{N−1} + x_d − B_N)`, from the one back-edge (the bus cannot pass barrier N until Denise has finished line N−1); the mean of `T_N` is **not** `max(mean B, mean D) + X`; the profile must record `(B_N, D_{N−1})` pairs, R-BAR-JOINT [read].
- **The recursion has no memory** [inferred]: Denise restarts from the record at every barrier, so a late Denise delays barrier N by `max(0, D_{N−1} + x_d − B_N)` and nothing carries to barrier N+1 (the next record is published at the barrier, whenever it comes). Each line's stall depends on **one** number, `e_N = D_{N−1} − B_N`, and on `x_d`. So the sufficient statistic for the critical path is **the distribution of `e_N`, resolved finely near and above `−x_d`**, not the joint distribution of `(B, D)` at coarse resolution. A coarse 2-D joint (log buckets) cannot give `Σ max(0, e + x_d)` to better than the bucket width, which at 30,000 cycles is far coarser than `x_d` (≈ 400 cycles p50, ≈ 1,500 p99, ≤ 4,350 max, R0536 Gate 4 §9).
- The beside processes (Paula's output `P`, presentation `R`, the host-facing halves `H`) have no back-edge: they enter through their own throughput, `mean(P+R+H) < T`, and through `C` [read: G0 §2.5].
- The **grouping** of the movable processes on cores is not decided (Manifest §13.5: "allocation is an implementation decision per release", decided from profiles and barrier cost). `Y` below is therefore recorded for **nested groupings** (§3.3) so R0538 can compute the best one without a second sitting.

### 3.2 Quantities, per line `N` (a line is a closed record, `reset_only` records excluded)

| symbol | definition | how it is taken | grade |
|---|---|---|---|
| `D_N` | cycles inside `am_denise_replay(rec N)` (the row, the fold, the ring write included) | stamps at the two edges of the call in `bus_den_process` | [inferred design] |
| `P_N` | cycles inside the `am_paula_process` calls made for record N and the sample pushes `am_bus_deliver_samples` makes after them | stamps inside `bus_pa_through` | [inferred design] |
| `R_N` | cycles in the presentation sinks' callbacks (`on_line`, `on_frame`, `on_sample`), summed per step and **attributed to the lines the step closed** (equal share) | HAL-side timing shim around the sink callbacks; **no model-file site** | [inferred] |
| `H_N^drain` | `drain(drain_ctx)` (`ks_drain`) and the status/persist work in the interval | HAL-side stamps in `guest.c`'s loop | [inferred] |
| `H_N^model` | `on_field`/`on_boundary` (the machine-facing steps): **stays on the bus core**, counted into `B` | HAL-side stamps, reported separately for the record | [inferred] |
| `I_N` | the interval from the end of replay `N−1` to the start of replay `N`, with all of `P`, `R`, `H` that fall inside it | the difference of two stamps | [inferred] |
| `B_N` | `I_N − P − R − H^drain` (the bus process's line `N`: its colour-clock loop, the appends, the close, the merge, the model steps) minus the calibrated cost of the stamps inside it | derived | [inferred] |
| `n_N`, `nw_N`, `pa_N` | the record's used entries, words and Paula entries | passed by the stamp macro at the bus (`am_bus.c` already names `rec->n` and `rec->pa_n`, `:1614`; `rec->n_words` is not named there today, so whether `check_component_observation.sh` accepts the new name is a Gate 1 check) | [read: `:1614`; the rule check is [hypothesis]] |

**B is a residual by design**, and that is the honest definition of the bus process's share: everything on core 0 that stays on core 0. Its error is the sum of the errors of what is subtracted; the closure check L3 (§6.5) compares the sum with R0536's independent field-level counter.

### 3.3 What is recorded (the on-board statistics; the UART cannot carry per-line records)
R-0070-MOUSE's lesson stands, and the arithmetic is simple: a 5 s window is ≈ 78,000 lines; even 2 bytes a line is ≈ 156 kB against ≈ 69 kB the wire carries in the same 6 s (115,200 baud ≈ 11.5 kB/s) [inferred]. So everything is accumulated on the board per **window** (reset at each status print, as R0536 does) and **per R0536 class** (A, B, 1, 3), over **counted lines** (R0536's rule, `BAR_TAINT`), and printed as sums and sparse histograms.

Per window and class: lines `n`; sums `ΣB, ΣD, ΣP, ΣR, ΣH^drain, ΣH^model, ΣI`; sums of `n_N, nw_N, pa_N` and their maxima (closes R-BAR-RECSIZE with exact used sizes); marginal histograms of `B` and `D` (log-linear); and **the `e` histograms** for the nested groupings

| grouping `g` | `Y^g_N` (what the beside core(s) would run for line N) | meaning |
|---|---|---|
| g1 | `D_N` | Denise alone on a core (Manifest §17.3's pipelined dependency) |
| g2 | `D_N + P_N` | Denise and Paula's output together |
| g3 | `D_N + P_N + R_N` | plus presentation |
| g4 | `D_N + P_N + R_N + H^drain_N` | everything movable on one beside core |

each as `h^g(e)` with `e = Y^g_{N−1} − B_N`: **128-cycle bins over [−8,192, +32,768) (320 bins), one underflow bin and one overflow bin, each with a count and a sum**, printed sparsely (non-zero bins only). 128 cycles (≈ 85 ns) is finer than the 18.5 ns × 8–15 ticks of `x_d` it is integrated against, so `Σ h(e)·max(0, e + x_d)` is exact to a bin's half-width per transition line [inferred]. The underflow bin's sum lets R0538 check the mean. Bins are my proposal for Gate 1 to size against a printing budget (§5.4).

Not recorded: per-line values (above), anything per colour clock (E-PROF's job, not this one).

### 3.4 What else the formula needs, and where it comes from
- `X_N`, `C`, `x_d`, `cal`: R0536's ` bar:` fields in the same lines (same image, same windows) [read: ADR-0075 D10]; R0537 adds no barrier measurement.
- `S` (the serial line): the OFF classes' `cpl` of the same image, less the profile's own calibrated cost (§4.4).
- `r` (R-BAR-HEAVIEST): from the OFF classes' `cpl`, never from the window `ratio` (it includes the ON fields) [read: ADR-0075 R-BAR-HEAVIEST, m6].

### 3.5 The write side (R-BAR-WRITESIDE) — relevant, not recorded by R0537, decided by a trigger (Q4)
A real Denise core writes a 3,680-byte row and a 130-byte collision delta per line (R0536 Gate 0 §2.3) [read]. R0536's shadow only reads. The pressure of those writes on the shared L2 (1 MiB, 16-way; R-SMP-L2 closed) and on DRAM is unmeasured [read]. A bound, to be checked rather than trusted [inferred]: 3.8 kB × 15,600 lines/s ≈ 59 MB/s at real time, against a working set of two ring rows (7.4 kB) in a 1 MiB L2, against a measured read-side `C` of ≈ 500 cycles (0.43 % of the heavy line) — an order below the ≈ 20,000 cycles/line the go bar asks to leave core 0 (R0536 Gate 4 §9). Measuring it needs a **change to the barrier instrument's worker** (new stores to a scratch buffer: ADR-0075 D8, rule B3 "a worker cannot write the machine" would be amended), which is a second architecture item and not a profile. **Recommendation: not in R0537; carried as a conditional in R0538's decision** — measured only if the profile's `G` lands within the uncertainty band of the bar (Q4).

---

## 4. Where the instrument lives (deliverable 2)

### 4.1 The finding
`am_denise_replay` is called by the bus (`am_bus.c:1221`) inside `am_machine_step`; there is no HAL call site. The driver sees the machine only at step boundaries (`guest.c:942-1010`), where a step may have closed one line or ≈ 199. **No HAL statement runs between lines inside a step.** So the driver's hook (the existing `smp_bar_boundary`, ADR-0075 D7.1) can stamp `T_hook` per boundary and nothing finer. The R0536 field-level counters (one bracketed read per FIELD boundary) give `cpl` per class; they cannot separate `D` from `B`. [read + inferred]

### 4.2 The ways in, in order of how little they touch
| way | what it needs | what it costs | verdict |
|---|---|---|---|
| **(0) nothing in `src/machine`: existing E-PROF** | `AM_ENGINE_PROFILE` image | refused with the Kickstart stage (`CMakeLists.txt:436-439`); its `DEN` brackets are per **tick** (227 per line × 2 reads ≈ 4 % overhead and no per-line identity); one engine per run | **not viable** |
| **(1) HAL-only: link-time interposition** (`-Wl,--wrap=am_denise_replay`, `--wrap=am_paula_process`), a HAL wrapper that stamps, calls `__real_…`, stamps | the **callee units** (`am_denise.c`, `am_paula.c`) compiled `-fno-lto` in the profile image | §4.3 | viable, with costs; **no `src/machine` byte changes** |
| **(2) E-PROF-style macros at two call sites in `src/machine/am_bus.c`** (`bus_den_process`, `bus_pa_through`) expanding to nothing unless `AM_LINE_PROFILE`, to HAL-provided functions (`am_lprof_*`) — the E-PROF shape ADR-0008 sanctioned: "model declares, platform provides" (`am_engine_profile.h` header comment) | an ADR (a named, expiring exception), structural-check additions | OFF: the macros expand to nothing, so the model's objects are unchanged in every build without the option | **recommended** (Q1 (a)) |
| (3) shim at the presentation sinks, `guest.c` stamps for drain/callbacks | HAL only | none in `src/machine` | **used in both (1) and (2)** for `R`, `H` |

### 4.3 The interposition test (the one thing executed; scratch directory outside the repository) [tested: toy]
A 3-file program (`model.c` defines `den_replay`; `bus.c` calls it from a `static` function; `wrap.c` defines `__wrap_den_replay` calling `__real_den_replay`), built with the project's flags (`-O3 -flto`) and `-Wl,--wrap=den_replay`:

| callee unit | caller unit | wrap | host gcc 14.2 | Arm GNU 15.2.1 (`aarch64-none-elf`) |
|---|---|---|---|---|
| LTO | LTO | **silently not applied** (`bl` goes to the real symbol; the wrapper never runs) | observed (rc 7) | observed (`objdump`: `bl <den_replay>`) |
| non-LTO | LTO | applied | observed | observed (`bl <__wrap_den_replay>`) |
| LTO | non-LTO | applied | observed | — |
| non-LTO | non-LTO | applied | observed | — |

**Consequences for route (1)** [inferred from a toy; the real image was not built]:
1. The failure mode is **silent**: under the project's `-flto` the wrapper is simply absent and the profile would print zeros — it needs an object-level check (the way R0534/R0536 check `-fno-lto` objects), e.g. `nm` on the linked ELF for the call target.
2. It needs `am_denise.c` and `am_paula.c` out of LTO in the profile image. That **changes the code being measured**: cross-unit inlining into and out of Denise's unit is lost, `am_denise_replay` is forced out-of-line. The measured `D` is then the cost of a differently compiled Denise (size unknown: [hypothesis]; a few percent is plausible, nothing supports it), and `B` the cost of a differently compiled bus. R0538's `G` would be computed from a layout the shipped image does not have.
3. HAL code would sit in the machine's call path and *call a model entry* (`__real_am_denise_replay`); the hook rules of ADR-0075 (B9, B17: "calls no machine entry") do not cover it; a new structural rule is needed either way.

**Route (2)** measures the code as it is linked (LTO; the macro brackets the inlined body if the optimiser inlines it), at the price of two edited lines' worth of macros in `am_bus.c` — a model file, hence architecture (§6.3), hence Q1. The edit follows a precedent Francesco kept (E-PROF, "Q4 sì", ADR-0066 A1.D8) and one that Q5 of R0536 anticipated in its words: "its own ADR exception … inside `src/machine`, expiring" (`specs/barrier_instrument.md` §7.1; ADR-0075 Francesco's-answers table, Q5) [read].

### 4.4 Accounting for the instrument's own cost (the R0536 lesson: an ON-only cost biases the estimate — measure it)
- **Sizes** [inferred, to be measured]: per line, route (2) takes ≈ 4–6 counter reads (D edges, P edges per call) and ≈ 100 cycles of accumulation (sums, 4 `e`-histogram increments, 2 marginal increments, the pairing state). Non-ISB reads were costed at 9 cycles a pair by E-PROF's CAL slot (`am_engine_profile.h`, "9.000 cycles on the A72, deterministic") [read]; R0536's ISB-bracketed pair costs `cal` = 80 cycles (76–85) [read]. Total ≈ 100–150 cycles a line without ISB, ≈ 250–400 with it, i.e. **0.1–0.35 % of the 116,000-cycle line** [inferred]. The shadow barrier's own ON-only cost was 55 cycles a line as a *lower bound* of C's bias (R-BAR-SERIAL); the profile's cost is between that bound and about the size of C itself (≈ 500), which is why it is calibrated and not left to cancel (it cancels in C, not in `cpl`).
- **Where it lands**: a stamp pair's cost is partly inside the bracketed interval and partly outside; the empty-bracket calibration (R0536 `bar_a_cal` pattern) subtracts the inside part; the outside part lands in `B` of the line.
- **Everything is the same in every class** (the stamps run in all four classes), so it **cancels in `C`**, and is **not** cancelled in the absolute `cpl`, hence in `S` and `r` (R0536 spec §7.1 (d)) [read]. R0537 therefore: (a) calibrates the per-line profile cost at boot on the board (a loop of N empty profile lines through the real stamp and accumulate code, as R0536 calibrates its bracket) and prints it (`[LP] cal …`); (b) R0538 subtracts it from `cpl_OFF` to form `S`; (c) the correction is ≤ 0.35 %, i.e. it moves the bar `100/r` by ≤ 0.004 (from 1.203) [inferred]. An in-image **profile-off class** would measure it end to end, but R0536's own noise floor says it could not resolve it: the A/A difference had a per-window sd of ≈ 1,700–1,800 cycles and a pooled +107/+129 (Gate 4 §5.3), against a cost of ≈ 100–400. **Calibration, not a control class** (Q5).
- **Determinism (§4.4 of the Manifest)**: the stamps read a counter and write HAL-owned memory; they take no value from the machine except the record's three sizes and serial, passed by value. The proof is stronger than R0536's structural one (which rested on "no model file changes"): **(i)** OFF identity — the macros expand to nothing, the model objects and the K-BAR image are byte-identical (hash) to R0536's; **(ii)** a **host test**: the same macros built with a host provider (a counter that increments) over a stretch of a golden title, comparing the complete hash/barrier stream ON against OFF — the machine computes the same values with the instrument present [inferred design]. Board hash is not available (`AMINDS_BOARD_HASH` is refused with `AMINDS_SMP`, ADR-0074 D1.3).

### 4.5 The console is the only output channel
The profile prints through core 0's UART like R0536 (`[LP]` boot lines, a ` lp:` status field after ` bar:`, and extra `[LP]` histogram lines after the status line), under ADR-0057 D6.0's class; the grammar is checked on every capture before it is committed (R0534's A9 rule), and R0537 amends B16 and the grammar checker as R0536 spec §7.1 (b) allows [read]. Printing budget: the transmit ring is 4,096 bytes (`tx_max_fill` peaked at 3,771 of 4,096 in R0535's capture, ADR-0075 Context 10); a histogram dump must therefore be **chunked across successive boundaries** (one `[LP]` line per window class, each short enough that it never exceeds the ring's free space) — a Gate 1 constraint, not a Gate 0 decision. At 6 s of wall per 5 s window the wire carries ≈ 69 kB, so 3–6 kB a window is 4–9 % of it [inferred].

---

## 5. The image and the sitting (deliverable 3)

### 5.1 The image, "K-LP"
- Source: R0536's K-BAR (`AMINDS_SMP=ON`, `AMINDS_SMP_BARRIER=ON`, Kickstart bench) **plus `AMINDS_LINE_PROFILE`** (name proposed), `OFF` by default. Refusals as R0536 D1.2: without `AMINDS_SMP_BARRIER` (Francesco's Q5: one image, the shadow's `X`, `x_d`, `C` and the profile in the same lines), without `AMINDS_KICKSTART_ROM`, with `AMINDS_ENGINE_PROFILE` (the profile image compiles out the Kickstart stage), with `AMINDS_SMP_FAULT_TEST`; the board hash by inheritance. The banner gains ` line-profile=on`. [inferred design]
- **OFF identity, checkable now**: with the option OFF, K-BAR must equal R0536's frozen K-BAR kernel (941,220 B, sha256 `509263cd…20a00`, `releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md` §1) — and the three other OFF configurations R0536 listed (plain, Kickstart bench, K-SMP, K-SMP-FAULT) — by hash, plus a text-level rule (the B11 pattern) over the files R0537 edits (`am_bus.c`, the new header, `guest.c`, `main.c`, `smp_bar.*`, CMake) [inferred].
- **One title per kernel**: the diskette is a configure-time name (`AMINDS_DISK_IMAGE`, `CMakeLists.txt:350-371`), so State of the Art, Capricorn One and Workbench 1.3 are three kernels from one source; their `.text` should be identical, to be shown by hash of the text segment (the strings differ) [inferred; Gate 3 shows it].
- `r` for each title is re-read from that kernel's own OFF classes (R-BAR-HEAVIEST).

### 5.2 The sitting (Francesco alone; CLAUDE.md's named exception)
- **State of the Art: two cold boots** as R0536, captures ≤ 180 s from power-on (R-UART-RX-DAMAGE; R0536's deviation 1 — the run sheet keys the stop to the clock the onset was measured on and says which). Windows: **all valid windows, not only t = 65–120 s**, because R0538's "heaviest phase as measured" must be chosen from board data: the profile prints every 5 s window and R0538 picks (the host phase profile suggests *pastel scenes*, fields 3500–7760, at 21.2 % of real time, then *part_04C000* 20.9 % and *first dancer scene* 20.3 %: the t = 65–120 s steady state is mostly the first of these; `golden/state_of_the_art/profile_host.txt`; R0536's windows cover fields ≈ 3,250–6,000) [inferred].
- **Capricorn One** (the `bplcon0 = $2000` phase, "benchmark 1", `ratio` 95 on `r0496-bench`, R0499-OQ1) and **Workbench 1.3 boot**: one boot each, the same capture rule; recorded, no pass threshold (Q3). Capricorn's heavy phase lies at fields 8,750–10,000 on the shipped code (R0500 `demo_reprofile.md` §0), i.e. t ≈ 175–200 s, **beyond the 180 s capture limit**: the capture as ruled would end before it. That is a finding for Q3, not something Gate 0 can settle (the options are a longer capture, which Francesco owns under R-UART-RX-DAMAGE, or a title start point) [read + inferred].

### 5.3 The pass rule, validity only, pre-declared before any capture exists (R0536's style; no thresholds on `D`, `B`, `G`)
- **L1** release: `smp=3/3` on every status line; no `WARNING smp:`, no `[SMP] FATAL` (R0536 P1).
- **L2** the barrier instrument is sound: R0536's P2–P4 hold unchanged in this image (`chk=0`, `to=0`, `dead=0x0`, `ms ≤ rd/100`).
- **L3** closure: in every valid window the line profile's total `ΣI` over counted lines matches R0536's field-level `cpl × lines` to within a pre-declared tolerance (proposed 0.5 %); the two use independent stamp sets, so this is a real check of the profile's bookkeeping, not a tautology (`B` is a residual, so a closure of `B + D + P + R + H = I` alone would be vacuous).
- **L4** coverage: the number of replay stamps equals the number of lines the watch counted in the same counted fields; no serial seen twice or out of order; no negative `B` or `D` after calibration (a count, printed; zero required).
- **L5** window validity: `late = fields` and `throttled=0x00000000`; at least 8 valid windows per boot of the decisive title (R0536 P5, widened to all windows from t ≥ 30 s, Gate 1 to fix).
- **L6** the calibration lines are present and their `cal` spread is within a pre-declared band (proposed `max ≤ 2 × min`).
- **L7** grammar on each original before anything is committed.
- **Recorded, not judged:** every sum, marginal and `e` histogram; `D`'s and `B`'s share of `cpl`; the ON-class `B` against the OFF-class `B` (their difference should reproduce R0536's `X/line + C` ≈ 731–733 cycles at k = 1: a consistency check between the two instruments, recorded not judged); the used record sizes; the two boots' spread.
- **Predictions written beforehand** (R0536's Y-rule), all [hypothesis]: (a) `ΣD/Σ cpl` between 20 % and 40 % (the Reference's host gprof share 26–33 % is the only guide; nothing says the board's share matches); (b) fewer than 5 % of lines have `e^{g1} + 400 > 0` (no source; it is the quantity the decision turns on); (c) the ON-minus-OFF `B` difference within ±300 of 732. A falsified prediction is a finding for Francesco, not a failed release.

### 5.4 Printing and window mechanics inherited from R0536 [read]
R0537 inherits the period-32 class table, the `BAR_TAINT` void, the window reset at each print, and R-BAR-SCHED unchanged; its three titles enter the register trigger of R-BAR-SCHED ("a title with a known 16- or 32-field period enters the acceptance set") — none is *known* to have one; the profile prints per-window `cpl` and so makes a period visible.

---

## 6. How R0538 will compute `G` — stated now so R0537 records exactly what it needs (deliverable 3, last part)

### 6.1 The model, from R0536 Gate 0 §2.5 (unchanged) with `C` added as R0536 Gate 4 §9 uses it
For each counted line `N` in a grouping `g`: `T^g_N = B_N + X_N + C_N + max(0, Y^g_{N−1} + x_d − (B_N + C_N))`; `C_N` is not a per-line quantity in the record, so R0538 takes it as the class-pooled constant `C` (R0536's `C_k`, with its ±215 standard error) and `X_N` as the class mean.

### 6.2 What R0538 computes, per title, window and grouping (all from printed numbers)
1. `n`, `S = Σcpl_OFF/n − cal_profile` (the serial line of the unprofiled machine, same image).
2. `B̄ = ΣB/n`.
3. For each `x ∈ {x_d p50, p99, max}` (R0536: ≈ 390, ≈ 1,500, ≤ 4,350 cycles in the running machine; and the idle 223–251): `Stall^g(x) = Σ_e h^g(e)·max(0, e + x − C) / n` (bin midpoints; the underflow bin contributes 0, the overflow bin its sum).
4. `T̄^g(x) = B̄ + X̄ + C + Stall^g(x)`; `G^g(x) = S / T̄^g(x)`.
5. The beside core's load `ρ^g = mean(Y^g)/T̄^g` (must be < 1 for the pipeline to hold; if > 1 the beside core is the bottleneck and `T̄ = mean(Y^g) + …`, reported).
6. `r = 100·(96,450 cycles at the measured clock)/ S` from the same OFF counters; the bar `100/r`.

### 6.3 The decision rule is Francesco's Q4 (R0533): **go** iff `G ≥ 100/r` **and** `G > 1 + δ` on the heaviest phase of the acceptance set as measured. Note the algebra [inferred]: `G ≥ 100/r` is `S/T̄ ≥ S/96,450`, i.e. **`T̄^g ≤ the real-time line`**: the question is only whether the parallel line fits 64.0 µs. `δ` collects the calibrations: the stamp cost, `cal`, `C`'s standard error and its biases (R-BAR-SERIAL: ≥ 55 high; the carry-over of R-BAR-SCHED), the two boots' spread, and `x_d`'s range. **R0537 makes none of this decision.**

### 6.4 Caveats R0538 must carry (they are not R0537's to remove)
The write side (§3.5, Q4); a *busy* beside core (cache state, wake-up) against R0536's sleeping worker; the `e` histogram is taken on the serial machine, where Denise's replay costs what it costs on core 0's caches (a cold Denise core may cost more: its own data starts cold every line) [hypothesis]; the group `g4` assumes the host-facing work can be placed beside; the per-step attribution of `R` and `H` to lines is an equal-share convention.

---

## 7. Does R0537 need an ADR? The model for Gates 1–3 (deliverable 4)

**What "keeps its own release and ADR exception" means** [read]: Francesco's Q5 at R0536 (2026-10-10, "Q5 sì") accepted Gate 0's wording: *"R0537 keeps its own release and ADR exception, but its image carries R0536's option, and R0538 decides from one image"* (`releases/R0536_Barrier_Instrument/docs/gate0_research.md:677-681`; ADR-0075's answers table row Q5; spec §7.1: "its own Gate 0 and its own ADR exception (E-PROF-style, inside `src/machine`, expiring)"); and R0533 §4.1: "E-PROF-style named exception (an ADR-0057 amendment)". The *exception* is therefore the stamps inside `src/machine` (route (2)), named and expiring like E-PROF; the *release* is separate from R0536 because R0536's determinism argument rests on touching no model file (R0536 Gate 0 §7.3: merging is possible but not recommended).

**What R0537 needs, if Q1 (a):**
1. **A new short ADR (proposed ADR-0076)**, not an amendment: it (a) defines `AMINDS_LINE_PROFILE`, its refusals and OFF identity; (b) names the **exception E-LPROF** — the two macro sites in `src/machine/am_bus.c` and the new header `include/aminds/am_line_profile.h` — with a **structural expiry** in the E-PROF form (sites pinned by enclosing function; the macros empty unless the option; the option defined only inside its CMake block; no host link, no shipped image) and the **owner/trigger** rows (R0538's decision: on a no-go the exception is deleted; on a go, *Components on Cores*' Gate 0 keeps or retires it as it does E-PROF); (c) fixes the stamp discipline (D-decisions of §3–§4); (d) defines the console class (`[LP]`, ` lp:`), annotating ADR-0057 D6.0 and ADR-0075 D10 (R0536 spec §7.1 (b) allows the addition); (e) annotates ADR-0066 A1.D8 (E-PROF's row) and `check_component_observation.sh` row (7)'s neighbours. §6.3 (Architectural Authority) puts a model-file edit in Francesco's hands, so the ADR is **ratified by him** before any code, as R0534 Q2 and R0536 did.
2. A blind Gate 2 (R0536/R0534 practice), **on Sonnet** per R0534's precedent (`releases/R0534_Substrate_Probe/docs/gate2_blind_review_1.md`: "the `gate-architecture-review` subagent on Sonnet 5.5"), because no CPU state and no cross-core mechanism is introduced.
3. If Francesco instead chooses route (1) (Q1 (b)): still an ADR (a HAL interposition on model entries and a non-LTO Denise/Paula in the profile image are HAL-boundary and layout decisions, §6.3), **but no `src/machine` change and no named exception**; I would then recommend Opus for Gates 2–3 (a build-system and linker-order mechanism with a silent failure mode, the kind R0535/R0536 escalated for) — a recorded Gate 0 decision, rule 13.

**Model for Gates 1–5: Sonnet** under Q1 (a) [rule 13: escalation only when Gate 0's own analysis finds genuinely new architecture or CPU state; here the pattern is E-PROF's and R0536's instrument, no new CPU state, no new memory-ordering claim]. Gate 4 (the reading) is Sonnet's by default; Fable only for a subtle finding (rule 13, second bullet). Recorded as decided once (rule 10).

---

## 8. Register dispositions proposed (to be applied at the freeze, not now)

| row | R0537's disposition |
|---|---|
| **R-BAR-JOINT** | **closes by design**: `e` histograms for nested groupings are the pair statistic the memoryless recursion needs (§3.1); closes when the sitting prints them and L3/L4 hold |
| **R-BAR-RECSIZE** | closes with exact used sizes `n, nw, pa` per line (§3.2), recorded by the stamp macro at the bus (`nw` is a new name there: Gate 1 checks the structural rules) |
| **R-BAR-PAULA** | closes: the profile gets the used length at the bus (`am_bus.c:1614` already reads it); R15 (f) and A-Q2 (a) are untouched |
| **R-BAR-WRITESIDE** | stays OPEN, owner R0538, with the trigger of Q4 (if recommended) |
| **R-BAR-SCHED** | inherited unchanged; the per-window `cpl` for three titles may show a period; no new owner |
| **R-BAR-HEAVIEST** | R0537 prints the OFF `cpl` per window per title and the calibrated profile cost; R0538 computes `r` |
| **R-BAR-SERIAL** | extended: the profile's own cost is a second ON-everywhere bias, calibrated (§4.4); owner R0538 |
| **R-DN6** | gains its first **board attribution** of the bus core's line: `D` is the replay's cost on the core; the row's text stays (owner *Components on Cores*) |
| **E-PROF** | a sibling row **E-LPROF** (proposed) created by ADR-0076 |
| **R-LAYOUT-LOTTERY** | R0537 compares nothing across images; K-LP's absolute `cpl` is not K-BAR's unless the OFF hash equality is also shown for the ON build's text, which it is not; recorded only if a cross-image figure is ever used |
| **R-SMP-FLIP** | unchanged (the flip needs a go) |

---

## 9. Questions for Francesco

(Reproduced in the Release Document. Each has a recommendation and a reason.)

**Q1 — Where do the two per-line stamp sites live?** The replay and Paula's process are called by the bus inside the step, so a per-line `D` and `B` cannot be taken from the HAL without interposition. (a) **E-PROF-style macros at two call sites in `src/machine/am_bus.c`, under a named, expiring exception E-LPROF** (OFF: the model's objects are unchanged); (b) HAL-only link-time interposition (`--wrap`), with `am_denise.c` and `am_paula.c` built outside LTO in the profile image (no model-file edit; changes the code measured; silent no-op under the project's `-flto` without a check). **Recommendation: (a).** It measures the code as shipped, follows a precedent you kept (E-PROF, "Q4 sì") and the wording of your R0536 Q5, and has a smaller failure surface; (b) is available if you want zero model-file change at the price in §4.3.

**Q2 — Does R0537 get its own ADR (proposed ADR-0076), and is Sonnet the model for Gates 1–5?** **Recommendation: yes to both** — a model-file exception is architecture (§6.3), so the ADR is yours to ratify before code; Sonnet (with a blind Gate 2 on Sonnet, R0534's precedent) because the release adds no CPU state and no cross-core mechanism. If you answer (b) to Q1, I would recommend Opus for Gates 2–3 instead.

**Q3 — How much of the acceptance set does the sitting cover, and the 180 s capture?** **Recommendation: State of the Art (two cold boots, decisive) + Capricorn One (one boot) + Workbench 1.3 (one boot)**, three kernels from one source, no pass threshold on the second and third. Because Q4 of R0533 asks for "the heaviest phase of the acceptance set **as measured**", measuring only one title would make that sentence a claim about one title. **Open point you own:** Capricorn One's `$2000` phase is at fields 8,750–10,000 on the shipped code (t ≈ 175–200 s) and the capture limit (R-UART-RX-DAMAGE, ≤ 180 s from power-on, the onset observed at 215–235 s on the `t=` clock) ends before it; the options are a capture to ≈ 205 s on the `t=` clock (inside the observed onset by 10 s, and R0536's two captures to `t=180s` showed no damage) or measuring Capricorn's earlier phases only. **Recommendation: a capture to `t=205s` for that one boot, with the run sheet keyed to the `t=` clock and the stop told to Francesco.**

**Q4 — The write side (R-BAR-WRITESIDE): in R0537, or only if it matters?** Measuring it would extend R0536's worker (assembly stores to a scratch buffer, amending ADR-0075 D8 and rule B3) — a second architecture item. **Recommendation: not in R0537; R0538 measures it only if the profile's `G` lies within the uncertainty band of the bar** (`δ`, §6.3), where the answer could flip the decision; away from the bar it cannot (the read side's `C` is ≈ 0.43 % of the line; the bar asks ≈ 17.5 % of the line to leave core 0, which Denise at 26–33 % would exceed by 9–15 points if its share held on the board).

**Q5 — How is the profile's own cost kept out of `r`?** (a) calibrate it at boot on the board (empty profile lines through the real stamp code, R0536's `cal` pattern) and let R0538 subtract it (≤ 0.35 % of `cpl`, ≤ 0.004 on the bar); (b) add a profile-off class to the shadow's schedule (a design change: new table, new grammar, and it would remove the A/A control that R0536 recorded the noise floor with; the A/A noise, ±1,700 cycles per window, could not resolve a 100–400 cycle effect anyway). **Recommendation: (a).**

---

## 10. What could not be verified

1. **The toy wrap test is not the real image.** The real `am_denise_replay` may be inlined or partially inlined under LTO, and a full build of route (1) was not attempted (not Gate 0's job; no code).
2. **The size of the instrument's own cost** (100–400 cycles a line) is an estimate from E-PROF's 9-cycle pair and R0536's 80-cycle bracket; the real figure is the calibration's.
3. **The board's Denise share** is unknown; every host figure is a Reference-machine gprof or a whole-machine host ratio (§0).
4. **Whether `reset_only` records, multi-line steps and the field-wrap line behave in the pairing as designed** — read in `am_bus.c`, not exercised.
5. **Capricorn One's phase times on the board (t ≈ 175–200 s)** are derived from frame numbers at 50 fields a second, not read from a board capture of the shipped code.
6. **That the 128-cycle `e` bins and the printing budget fit** (§3.3, §4.5) is a Gate 1 sizing; the byte counts here are arithmetic.
7. **The on-board attribution of `R` through a sink shim** was not tried; the sink structs are plain HAL objects (`main.c:781,813`), but their use in `guest.c` (`guest_run_kickstart(&g_machine, &g_fb_sink, &g_audio_sink, …)`, `main.c:3611`) was not traced to the attach site beyond the signature.
8. **Nothing was run on the board.**
