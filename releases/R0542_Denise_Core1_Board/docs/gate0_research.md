# R0542 Components on Cores - Denise's replay on core 1, the board half - Gate 0 research record (2026-10-12)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11 and 13). **Escalation decision, stated once (rule 10) and with its reason (rule 14): Gates 2 and 3 escalate to Opus (`gate-architecture-review`, `gate-new-mechanism-implementation`); Gates 0, 1, 4 and 5 stay on Sonnet; Fable (`gate-deep-investigation`) only for a named Gate 3/4 finding** (section 6; Q6 asks for confirmation only). Research only: no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt` change; no ADR text; `reference/`, the Manifest and the Roadmap untouched; nothing committed, pushed or tagged; nothing run on the board and the board never touched; no ROM, ADF or firmware byte anywhere (the images the prototypes build are the ROM-less default image and are never booted). What was run, in a scratch tree outside the repository (`/home/francesco/projects/r0542-g0-scratch/`, deleted at the end; every run is reproducible from `docs/sources/p_proto.sh`): a host compile for `offsetof`/`sizeof` under `AM_CORES`; four cross builds of the board image with the project's own flags (the base, a cores image with the prototype worker under `-flto`, the same with a `--wrap`, the same with `am_cores.c` compiled `-fno-lto`); an instruction scan of the linked ELFs (`p_w9scan.py`); `-fstack-usage` of the two units the worker runs; a 40-line host test of the worker's wake predicate (`p_pne.c`); an `awk` over the three golden manifests.

**Base:** `main` at `341e985e` (R0541 FROZEN, Gate 5; `git status` was clean when this Gate began). The only files written are under `releases/R0542_Denise_Core1_Board/` and one row of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`. **Line numbers are of `341e985e`.** They differ from ADR-0080's, which were taken before R0541's E-LPROF deletion (F-N): this record cites sites by content as well.

**Grades.** **[read]** the cited source, repository line or committed capture carries the claim. **[observed]** a run of this Gate (named) shows it. **[computed]** arithmetic on [read] values, reproducible (`docs/sources/arithmetic.py`). **[inferred]** derived by a stated step. **[hypothesis]** rests on something not observed. **[proposal]** a design choice offered, not a finding.

---

## 0. Answers in one line each

| # | what R0542 must establish | answer in one line | where |
|---|---|---|---|
| 1 | what ADR-0080 did not decide, and whether it needs ADR-0081 | **It decided the contract and the mechanism; it left the board's instruments, their grammars and four amendments of ratified text (ADR-0070 D4, ADR-0057 D2's confinement, ADR-0080 D4.4/D12.1/D15.1, ADR-0079 D5.5) to R0542. Recommended: a short ADR-0081, drafted at Gate 1, that decides nothing ADR-0079/0080 decided and exists to give the amendments and the grammars one ratified home (Q1).** | 4.1 |
| 2 | the C worker and its entry | **Assembly loop of four instructions and one `bl`, addressing the machine through a descriptor core 0 registers BEFORE the release (so the same file assembles on the host); the compare is `b.hi`, not D12.1's `b.ne`, which would make core 1 spin through every S field of a K image [observed]; the worker paints and reads its own stack.** | 4.2, F-C, F-O |
| 3 | W1-W9 on the linked LTO ELF | **A scan prototype runs on the real linked image: no `br`/`blr` in the range, no `mrs`/`msr`, the only `wfe` outside it, and the exclusive pair inlined into four functions under LTO; with `am_cores.c` compiled `-fno-lto` it sits in `am_lock_take` alone [observed].** | 4.4, F-B |
| 4 | the PMU pair for K images | **ADR-0080 D15.1's "bracket each replay with the pair" cannot be built as written: `am_cores_worker_run` replays every queued record in one call (up to 229 in a step), so a wrapper can bracket only the run, 7 ms, not a replay [computed]. Three ways to bracket a replay; recommended: an additive `am_cores_worker_step` in `src/machine/am_cores.c` (Q4).** | 4.3, 4.5, F-A |
| 5 | build options and refusals | **ADR-0080 D2.4 names two options and seven refusals (the Gate 0 text of R0541 said six); the matrix needs a third option (the forced-wait image) and three more refusals, all to be listed for ratification (Q5).** | 4.6 |
| 6 | the image matrix | **Five images: shipped OFF (the eight default images, `cmp`), cores-plain (built and scanned, not sat), hash-cores (H), forced-wait (W), tripwire (K).** | 4.7 |
| 7 | the hash image's `[BF]` and `board_compare.sh` | **Four constraints the ADR did not state: the hash image must declare NO presentation window (else the row colours are truncated and `[BF]` can never equal the exporter's), its sink must be standalone (a forwarding sink breaks frozen check R16 (a)), the line needs a `<check>` (ADR-0070's "damage is never a divergence"), and `board_compare.sh` must pick which `[BF]` lines to compare.** | 4.8, F-D, F-E, F-G |
| 8 | the tripwire image's S/P switch and counters | **Class table and rules as ratified; three instrument gaps: the busy `x_d` and core 0's row-consumption cycles (both ratified as recorded readings) have no instrument without a machine hook (Q3), and *State of the Art* has 3,916 mixed-class fields (3,916 of 12,800) that *Capricorn One* does not.** | 4.9, F-F, F-L |
| 9 | the K-image worst-replay reading and Delta | **Per-window worst replay in ticks against 54,000 ticks (1 ms); a defect raises Delta (not a re-sitting); the instrument needs per-replay, not per-run, granularity.** | 4.10 |
| 10 | the run sheets | **(b): four boots, two H and two W; (c): three K boots; pass rules exactly as ratified (D14), the verdicts by committed scripts with `--selftest`; the session builds and stops.** | 4.11 |
| 11 | what is merged when | **Branch `r0542-gate3`, pushed; nothing merges before sitting (b) reads equal; the default flip never by the session.** | 4.12 |
| 12 | the tripwire's stop | **Any window above 96,450 or invalid, or a `FATAL` on a legal program, ends the session's work and returns the milestone (or Q3) to Francesco with the capture.** | 4.13 |
| 13 | scope | **R0542 as ADR-0080 D15 lists it, in two parts of one Gate 3 (A: worker, checks, options, hash and forced-wait images, `[BF]`, run sheet (b); B: the K image, run sheet (c)); not split further; nothing outside D15 except what sections 4 and 5 name.** | 5, Q2 |

---

## 1. Method, and the two families of the protocol (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

The sources are the project's ratified records (ADR-0057, 0063, 0066, 0070, 0072, 0074-0080), R0541's frozen Release Document, Gate 4 report and research record, R0540's board baseline, the committed DDI 0487 M.d and Cortex-A72 TRM r0p3 excerpts of R0460, R0533, R0535, R0536 and R0540 (cited by path, never copied), the code at `341e985e`, and this Gate's own derivations in `docs/sources/` (`p_proto.sh` and its outputs, `arithmetic.py`, `golden_framelines.sh`). **No new Arm excerpt was cut**: every architecture claim stands in an earlier excerpt (`docs/sources/README.md` lists each with its sentence). The A72 TRM PDF is not on this host and the DDI 0487 PDF at `/home/francesco/aminds-sources/ddi0487/` was consulted only through those excerpts: nothing new is claimed from either beyond what they carry. WinUAE and vAmiga were not used.

**Family A (completeness): every name was searched across the repository, not by directory presumption.**

| searched name | where | disposition |
|---|---|---|
| `smp_idle`, `smp_bar_worker`, `smp_den_worker`, `x21` | `src/hal/rpi4`, `tests` | **read**: `smp_idle` is `wfe` and a wake counter, or `b smp_bar_worker` under `AMINDS_SMP_BARRIER` (`smp_entry.S:241`); `x21` is the core number (`and x21, x21, #0xff`, entry); no `smp_den_*` exists. |
| `am_cores_worker_run`, `am_cores_t`, `AM_CORES_SWITCH`, `am_machine_cores_start/_stop/_set_class` | `src include tests tools` | **read**: defined in `src/machine`, called by R0541's tests and the exporter's cores mode only; **no board file names any of them** (the board half is this release). `am_cores_worker_run` replays every record from `replayed_serial + 1` to `pub` in one call and returns the count (`am_cores.c:31`). |
| `__wrap`, `--wrap`, `__real_` | `src include tests tools CMakeLists.txt` | **read**: R0541's harness and exporter targets only (host, no LTO); the board link has none. **observed**: what `--wrap` does under the board's `-flto` (F-A). |
| `ldaxr`, `stxr`, `__aarch64_`, `outline` | `src/hal/rpi4`, the prototype images | **observed** (`p_wfe.out`, `p_size.out`): with `-mno-outline-atomics` image-wide the cores image links and holds no `__aarch64_*` symbol; the exclusive pair is in four functions under LTO (F-B). |
| `wfe`, `wfi`, `sev` | `src/hal/rpi4`, `src/hal`, `src/machine`, `third_party`, the prototype images | **read** (`git grep`: `smp_rpi4.c:73` and `boot.S` only, besides the secondaries' own files) and **observed** in the linked image (`p_wfe.out`): core 0's `wfe` sites are `park_loop`, `hang`, `smp_halt`, `smp_core0_fatal` (two); none in any field loop. The structural check of ADR-0079 D5.2 is satisfiable. |
| `present_window`, `win_pers`, `guest_set_present_window`, `g_ks_win` | `src include tools` | **read**: `guest.c:922-923`, `main.c:3609` (the shipped Kickstart stage declares the PAL window), `am_bus.c:1530-1537` (the copy range), **`tools/refexport` declares none** (F-D). |
| `on_line`, `on_frame`, `->on_line(` | `src include tools tests/check_component_observation.sh` | **read**: frozen check R16 (a) is closed-world over every `.c`/`.h` of `src/`, `include/` and `tools/`: exactly six sink invocations, all in `am_bus.c`; R16 (e) pins the attach sites (F-E). |
| `fqw`, `ww`, `mw`, `wait_n`, `stall`, `wait_max` | `include/aminds/am_bus.h`, `src` | **read**: core-0 counters and the stall record are members of `am_bus_t` (`am_bus.h:691-705`); the board has no accessor and frozen check R18 pins the driver's reads of `m->` in `guest_run_kickstart` by path and site (F-E). |
| `t_pub`, a publish timestamp | `src include` | **read: none exists**; the record queue carries no payload but the serial (F-F). |
| `pmu`, `pmcr`, `mdcr_el2`, `HPMN` | `src/hal/rpi4`, `releases/R0460`, `R0533`, `R0535` | **read**: the PMU API programs core 0's six counters only (`am_pmu_rpi4.c`); `MDCR_EL2` as found on the secondaries is `0x6`, HPMN = 6 (R0535 Gate 4 board sitting, `docs/gate4_board_sitting.md`); **no code has ever programmed or read core 1's PMU** (F-K). |
| `AMINDS_BOARD_HASH` with `AMINDS_SMP` | `src/hal/rpi4/CMakeLists.txt:555-557` | **read**: refused today ("no board hash capture with the substrate exists (ADR-0078 D2)"); the lift is there (ADR-0080 cites `:575-577`, drifted, F-N). |
| `g_machine`, `sizeof(am_machine_t)` | `main.c`, `mmu.h` | **read**: `static am_machine_t g_machine;` (`main.c:280`); `_Static_assert(sizeof(am_machine_t) == 1486032u` (`main.c:226`), the figure also stated in `mmu.h`; **observed**: the cores image does not build until the assert carries the ON figure (F-I). |
| `smp_rpi4_release_all`, `am_machine_init` | `main.c` | **read**: the release (`main.c:2828`) precedes `am_machine_init(&g_machine)` (`:2850`): core 1 is in its loop before the machine exists (4.2). |
| `check_*.sh` that pin the code R0542 changes | `tests/` | **read**: `check_smp_release.sh` R4, R13-R15 (the secondaries' assembly), `check_smp_barrier.sh` (B7: no `__aarch64_*`), `check_smp_flip.sh` F1 (the refusal wording), `check_pmu_confinement.sh` (allowed files), `check_component_observation.sh` R16, R18, `check_board_hash.sh` (the hash image's wiring), `check_hash_coverage.sh`. List: 4.14. |

**Not read in full, with the reason (A-ii).** The Cortex-A72 TRM beyond the committed excerpts (PDF not on the host); DDI 0487 beyond them; the BCM2711 and GIC documents (no interrupt is unmasked on any core); `main.c` (4,191 lines) beyond the sites above and the status line; `am_chipset.c`; `reference/`; the older Release Documents beyond the records named; R0541's `tests/host` beyond the scripts (`offbuild_identity.sh`, `baseline_hashes.txt`) this release reuses.

**Family B (source weighting): where two statements could be set against each other.**

| claim | candidates | which governs, and why |
|---|---|---|
| what the worker's idle compare is | (a) ADR-0080 D12.1: "`cmp x1, <replayed>; b.ne run`"; (b) D4.4's own loop, `while ((r = load_acquire(replayed_serial)) < (p = load_acquire(pub)))`; (c) D3.2 (a) and D8.4 site 2: in an S field `pub` is not stored while `replayed_serial` advances | **(b) and (c) are the contract the code implements and the proofs rest on; (a) is a transcription of the loop for the common case where `replayed_serial <= pub` always.** In a K image (c) makes `pub < replayed_serial` for the length of every S field, and then (a) as written never sleeps (F-C). The code governs; D12.1's condition code is the amendment (A-Q1 list at Gate 1). |
| how a record is bracketed in the K image | (a) ADR-0080 D15.1: the wrapper "brackets each replay with the PMU pair"; (b) D4.4: "`am_cores_worker_run` ... replays serials `replayed_serial + 1 .. pub` in order ... returns the number replayed"; (c) ADR-0080 Alternatives 15: no hook in the worker | **(b), the code.** (a) and (c) cannot both hold with (b): a wrapper outside the loop sees only runs (F-A). Francesco's Q4. |
| whether `--wrap` reaches the worker | (a) ADR-0080 D2.3/Alternatives 15: "a link-time `-Wl,--wrap=...` ... leaves the library's object files untouched"; (b) the board's link: `-flto` | **(b), observed**: on the host (no LTO) (a) holds; under `-flto` the worker's call is resolved inside the LTO partition and bypasses the wrap, while another caller is wrapped (F-A, `p_wrap.out`). |
| what "the hash image proves" about pixels | (a) ADR-0080 D15.3: `[BF]` "the exporter's F line byte for byte"; (b) `bus_pres_push_row`: the log copies only the declared window's colour words; (c) the exporter declares no window | **(b) and (c), read**: byte-for-byte equality needs the hash image to declare no window (F-D). |
| how many refusals ADR-0080 names | (a) "six refusals" (R0541's Gate 0 summary, Q-text, the task brief); (b) ADR-0080 D2.4's list | **(b)**: seven items are listed (F-M). |

---

## 2. The inputs (with provenance)

- **The ratified contract.** ADR-0079 D2-D5, D11 (cores allocation, the worker's rule set W1-W9, the hash image's lift, the tripwire, the benchmark protocol) and ADR-0080 D1-D15 (the mechanism, the options, the deadlines, the `FATAL` line, the pass rules D14, what R0542 inherits D15), both RATIFIED 2026-10-11; A-Q1 (i)-(xliv) with Amends row 16 included.
- **R0541's frozen mechanism** (`main` at `341e985e`): `src/machine/am_cores.c`, `include/aminds/am_cores.h`, the bus and Denise under `AM_CORES`; host evidence: the Oracle at epsilon = 0 on the three titles, two cores runs identical, `fqw` 0 and `ww` equal to the F-line count on all six Oracle runs, `mutate_cores.sh` 28/28, `verify` 31,816/0. R0541 had no board image.
- **The board's baseline** (R0540 Gate 4): the shipped machine at 0.80 of the Reference; *Capricorn One*'s heavy phase `t` = 185-200 s reads `ratio` 76.50 and `T` about 126,908 cycles a line for the shipped machine, 95.75 and about 101,526 for the Reference; the tripwire's bar `T <= 96,450` is `ratio` 100.
- **Denise's cost.** R0537: Denise per line p50/p99 56,320/64,512 (*State of the Art*), 48,128/56,320 (*Capricorn One*), 48,128/101,376 (*Workbench 1.3*) cycles; ADR-0079 D5.8's prediction `T_P` 76-81 k plus 1-3 k, margin 15,142 cycles.
- **The time base.** `CNTFRQ` 54 MHz; **1 tick = 27.91 cycles** (ADR-0080 D10.3: 5,400,000 ticks = 150,714,000 cycles; `arithmetic.out`); a status window is 250 fields and a print voids 32.
- **The substrate** (R0535, R0536, R0539): cores 1-3 released into `smp_idle` with EL1h, MMU and caches on, FP/SIMD on, `DAIF` masked, `MDCR_EL2` HPMN = 6, `HCR_EL2` = RW only (so `WFE` is not trapped); the monitor-and-`WFE` wake measured on the board (R0536, `chk` = 0 over 2,097,152 rounds).

---

## 3. Findings beyond ADR-0080's list

Each has the evidence that carries it. **F-A to F-F bear on the design and each leads to a question or a Gate 1 decision; F-G to F-R are smaller.**

**F-A. ADR-0080 D15.1 and D2.3 cannot be built as written: the K image's per-replay bracket, and the forced-wait delay, have no place to stand.** [read, observed, computed]
- D15.1: the K wrapper "brackets each replay with the PMU pair". `am_cores_worker_run` is one call that replays **every** record from `replayed_serial + 1` to `pub` and returns the count (`am_cores.c:31`; D4.4: "It never waits"). A wrapper unit around it sees runs, not replays.
- A run is not small: a step closes up to **229 lines** (ADR-0079 D2.4; 585 in R0522's frozen step), the worker replays them in one run, and at R0537's *Capricorn One* p50/p99 (48,128/56,320 cycles) 229 records are **7.31/8.56 ms against the 1 ms reading rule** [computed, `arithmetic.out`]. A bracket round the run would report a "defect" on every wrapping step.
- The host's answer, `--wrap` (D2.3, Alternatives 15), **does not survive `-flto`** [observed, `p_wrap.out`]. With `-Wl,--wrap=am_denise_replay` on the board's flags the linked image holds `__wrap_am_denise_replay`, but `smp_den_worker_main` (into which LTO inlined `am_cores_worker_run`) and `bus_den_hand_over` still call the real `am_denise_replay`; only `am_machine_step` calls the wrapper. The instrumentation would silently cover a third of the call sites. With `am_cores.c` and the wrapper compiled `-fno-lto` all three call the wrapper, **including core 0's inline replay in an S field** (`bus_den_hand_over`): the wrapper then runs on both cores and, written to one core-1 cell, would break the single-writer rule (D3.1).
- The forced-wait pair of sitting (b) (D14: "a delay drawn from a fixed LFSR before each replay") needs the same per-replay place.
- **Options** (Q4): (i) bracket the run (cheap, wrong: the 7 ms above); (ii) `--wrap` with `am_cores.c` `-fno-lto`, a core check in the wrapper (an `mrs mpidr_el1`, outside W9 (1)'s allow-list) and per-core cells; (iii) a hook macro in `am_cores.c` under a new instrument definition (the E-LPROF pattern ADR-0079 D6 retired); (iv) **an additive `am_cores_worker_step(c)` in `src/machine/am_cores.c` that replays one record and returns 1, or 0 when none is pending; `am_cores_worker_run` is its loop (the host tests are unchanged); the K and forced-wait wrappers call `am_cores_worker_step` in their own loop, bracketing or delaying each call.** (iv) leaves `src/machine/am_bus.c` and `am_denise.c` untouched, needs no `--wrap`, no core check and no hook, and keeps W2 (one `bl` to one C function, which calls machine functions only). It edits a frozen R0541 file by one function, so it is Francesco's (it amends ADR-0080 D4.4's "the worker's one function"). **Recommendation: (iv).**

**F-B. Under `-flto` the lock's exclusive pair lands in four functions, so ADR-0080 D5.4's seventh W9 rule ("an exclusive-pair instruction in the worker's range only inside the functions that hold the lock") has no fixed list.** [observed, `p_w9_lto.out`, `p_w9_nolto.out`]
- LTO image: `ldaxr`/`stxr` appear in `smp_den_worker_main` (the reset-only path), `am_denise_replay.isra.0`, `am_denise_reset` and `den_apply_entry` (the lock's body inlined at each take). The reachable range is 2,701 instructions in six functions; **no `br`, no `blr`** (so W9 (3) holds on today's `am_denise.c`: no jump table), **no `msr`/`mrs`**, no `wfe`, no `__aarch64_*` symbol (`p_size.out`).
- With `am_cores.c` compiled `-fno-lto` (the precedent of `smp_rpi4.c`, `smp_bar.c`, `substrate_probe.c`, `CMakeLists.txt:668-694`: units whose object a check reads) the pair is in `am_lock_take` alone and the range holds `am_lock_take`, `am_lock_drop` and `am_cores_worker_run` as named functions. Cost: a call per lock acquisition (about three a replay), negligible against a 48,128-cycle replay [inferred]. **Recommendation: compile `am_cores.c` `-fno-lto` in every cores image**, so the rule is "the pair only in `am_lock_take` and `am_lock_try`". It is a build-flag choice, listed for ratification at Gate 1.

**F-C. D12.1's `b.ne run` makes core 1 spin through every S field of a K image.** [read; observed control flow, `p_pne.out`]
- In a K image `pub` is not stored in an S field while core 0's inline replays advance `replayed_serial` (D3.2 (a), D8.4 site 2): `pub < replayed_serial` for the whole S run. `b.ne` is then taken at every loop; the worker never reaches `wfe`, calls the C function (which returns at once, `r >= p`) and reads `replayed_serial`, **a line core 0 writes at every inline replay**, perturbing the very control (`T_S`) the tripwire's instrument is built on. Host test: in 200 ms with `pub < replayed_serial` the `b.ne` worker called the C function 43.7-45.5 million times and left no `wfe`; the `b.hi` worker called it 0 times. (`wfe` on this VM returns at once, R-HOST-WAKE-MASKED, so the sleep itself is not shown; the control flow is.)
- In P-only images `replayed_serial <= pub` always, so `!=` and `>` coincide and R0541's host proofs are unaffected. **Recommendation: `ldar x2, [replayed]; ldaxr x1, [pub]; cmp x1, x2; b.hi run; wfe; b loop`.** The lost-wake argument of D12.1 is unchanged (the load that arms the monitor is the one compared; a stale `replayed` is lower, so a stale compare can only run the C function once more, never skip work). A structural check pins the form, and a mutant (`b.ne`) is killed by the S-field wake counter of the K image.

**F-D. The hash image must declare no presentation window, or `[BF]` can never equal the exporter's.** [read]
- `bus_pres_push_row` copies colour words only inside the declared window, and a line outside it is "header-only, no colour" (`am_bus.c:1530-1537`). The shipped Kickstart stage declares the PAL window (`main.c:3609`, `guest.c:922-923`). The exporter hashes `colour[units]` of every row (`refexport.c` `on_line`) and calls no `present_window`. A `[BF]` over the window-truncated rows differs from the exporter's on every field, correct core 1 or not.
- **The hash image must therefore skip `guest_set_present_window`** (and the window call at `guest.c:922`), which also removes the ordering question ("the window call before `cores_start`") for that image; the other cores images keep the window and call it before `am_machine_cores_start` (D15.6). The cost is untimed row copying in the hash image.

**F-E. Frozen checks R16 and R18 are closed-world over exactly the places R0542 must touch.** [read, `check_component_observation.sh`]
- R16 (a): the sink invocations `->on_line(`, `->on_frame(`, `->on_sample(` over every `.c` and `.h` of `src/`, `include/`, `tools/` equal six listed sites in `am_bus.c`. **A hash-image sink that wraps the framebuffer sink and forwards `inner->on_line(...)` adds a seventh site.** R16 (e) pins the attach sites (11 calls). R18: the driver's reads of `m->` inside `guest_run_kickstart` are a table of 20 paths and 40 sites. Every new `m->bus.fqw`, `m->bus.stall`, `m->denise` read there changes the table.
- **Recommendation (Gate 1):** the hash image attaches a **standalone hashing sink** (it hashes, sets the `on_frame` flag, draws nothing: the hash image is the proof that the machine computes what the host computes, not a display), passed through the existing `disp` argument (no new attach site, no forwarding call, no R16 change); the new reads go through the HAL's own accessor functions, and each amended table row is amended where it lives with the R0542 annotation. Alternative, not recommended: a forwarding sink and an amended R16 (a).
- **[annotated 2026-10-12, R0542 Gate 1 revision 2, after Gate 2 attempt 1's B1 - the recommendation above is withdrawn, not rewritten.]** This section read R16 (a), (e) and R18 (a) only. R16 (g) (ii) (`main.c` must call `guest_run_kickstart` once passing `&g_fb_sink`), R18 (b) (`m` bare only to a listed set of calls; `&m->` only twice) and R18 (c) (`ks_on_status` names no machine object) forbid a standalone sink passed as `disp` and HAL accessors taking `m`; and rows (1)-(17) of the check read the OFF configuration view, so the cores code was invisible to them. See section 10.

**F-F. Two readings ratified as "recorded" have no instrument: the busy `x_d` and core 0's row-consumption cycles a line.** [read]
- ADR-0079 D5.5 and R-GNG-TRIPWIRE ask for "the busy `x_d` (p50, p99, max) against R0536's sleeping 12-15 / 50-60 / 101-156 ticks" and "core 0's row-consumption cycles a line". R0536's `x_d` is `t_seen - t_pub`, and `t_pub` rode in the payload core 0 wrote before the publish. The Denise queue carries **no payload but the serial** (`pub`): nothing records when core 0 published, and the machine has no hook there (the four E-LPROF macros were deleted by R0541 under ADR-0079 D6). R0540's Gate 0 wrote "the worker stamps `CNTPCT_EL0` on entry", which gives `t_seen` and no `t_pub`. Core 0's cycles inside `am_bus_deliver_rows` are inside LTO'd `am_machine_step`; no bracket exists there either.
- **What can be read without touching `src/machine`:** core 0's six event counters per class per line (the project's `l1d`, event `0x03`, is one: this is what closes R-FLIP-L1D, D5.5), the lag `pub - replayed_serial` at each field boundary, the wait counters in ticks (`fqw`, `ww`, `mw`, which are the cost the beside core's state imposes on core 0), core 1's busy cycles and the write-side events per replay, and `T_P - T_S`. **Q3** asks Francesco to accept these in place of the two literal readings (recommended), or to authorise a K-only publish-timestamp hook in `bus_den_hand_over` (a new named exception of the E-LPROF kind), or to drop the two readings.

**F-G. `[BF]` as D15.3 words it has no check word.** [read]
- ADR-0070 D4: every `[BH]` line carries `<check>`, "so a garbled `[BH]` line is detected too" and "a damaged capture is reported as damaged, never as a divergence"; `board_compare.sh` ends a run at an invalid line as DAMAGE. `[BF] <n> <frame_hash 16 hex> <lines>` has no such word: a lost or garbled byte reads as a hash divergence, a false FAIL that would stop the milestone. **Add `<check>` (FNV-1a over the line's preceding text, as `[BH]`).** An addition to D15.3's grammar, listed for ratification.

**F-H. The forced-wait image has no option, mechanism or unit in ADR-0080.** [read]
- ADR-0080 D14 gives its parameters (a fixed-LFSR delay before each replay, uniform in `[0, 2^17)` cycles, so that core 1 is the slower side) and ADR-0079 D11 (b) says "its design is ADR-0080's"; D2.4 names exactly two board options. Needed: an option (proposed `AMINDS_CORES_FORCE_WAIT`, needs `AMINDS_BOARD_HASH` and `AMINDS_SMP_CORES`, refused with `AMINDS_CORES_K`), a wrapper unit, a unit of delay. **A delay of `2^17` cycles is 4,696.2 ticks** (`arithmetic.out`): spinning on `CNTPCT_EL0` for `lfsr % 4,697` ticks gives `[0, 131,065]` cycles, mean 43.5 us, 1.36 x a measured replay (the mean delay is above the replay, so core 1 is the slower side and `fqw` and `ww` must run); it needs no PMU on core 1 in the hash image. A literal cycle count would need `PMCCNTR` enabled on core 1, a different instrument in an image that has none. Q5.

**F-I. The cores image needs the machine's size in two places and grows the BSS by 3.5 MB.** [observed, `p_size.out`, `p_offsets.out`]
- `sizeof(am_machine_t)` is **5,060,736** under `AM_CORES` (offsets: `cores` and `P.pub` at 3,217,920, `replayed_serial` at 1,333,120). The board's `_Static_assert(sizeof(am_machine_t) == 1486032u` (`main.c:226`) fails the build; `mmu.h` states the figure in a comment. `.bss` grows from 2,682,560 to **6,257,344** bytes (+3,574,784), `g_machine` stays 128-aligned (`0x20bb00`), the image ends at `0x717ac0` (about 7.3 MB of 1 GB), `kernel8.img` 631,348 -> 635,444 bytes (+4,096). This is ADR-0080 D15.6's "image-size table in `main.c`".
- `link.ld:93` still says "16 KiB stack, core 0 only - no other core reaches C code": false for a cores image (No Magic: annotate, do not leave).

**F-J. The 14 `am_machine_shutdown` calls of `guest.c`: two are in `guest_run_kickstart`, both before the place cores start.** [read]
- ADR-0080 D15.6 asks that `am_machine_cores_stop` precede every error-path shutdown. `guest.c` has 14 calls (`git show 341e985e:src/hal/rpi4/guest.c | grep -c`); in the Kickstart stage the two are at `:918` (present_start failed) and `:925` (window failed), both before `am_machine_cores_start` (which D15.6 places after the window call); the loop's failure paths `return 2` after `uart0_tx_flush` and never shut down. **The obligation is met by placement and is vacuous otherwise**; a check pins "no `am_machine_shutdown` between `am_machine_cores_start` and the stage's returns" so a later edit cannot break it silently.

**F-K. Core 1's PMU has never been programmed.** [read; hypothesis for its behaviour]
- The A72 gives each core its own PMU (R0533 excerpt `a72_trm_r0p3_per_core_pmu_map.txt`, "0x130000 - 0x13FFFF Core 1 PMU"); the HAL programs core 0's alone (`am_pmu_rpi4_begin`). `MDCR_EL2` as found on a secondary is `0x6`: HPMN = 6, TPM and TPMCR clear (R0535 Gate 4), so the six event counters are accessible at EL1 and `smp_entry.S` step 10 is a no-op on this card. **No instruction in the repository has run a PMU register on core 1 on the board.** The K image's first act on core 1 is therefore the `am_pmu_rpi4_begin` probe's analogue (the counters that must advance did); a failed probe voids the K reading and the window (the instrument's own rule, `am_pmu_rpi4.h`: "A 0 VOIDS the reading").

**F-L. *State of the Art* has mixed-class fields; *Capricorn One* has none.** [observed, `golden_framelines.out`]
- 3,916 of *State of the Art*'s 12,800 golden F lines have `frame_lines` other than 312 or 313 (post-wrap lines closed in the wrapping step); *Capricorn One* (12,000) and *Workbench 1.3* (6,000) have none. In a K image the class changes at a field boundary after the step that closed the field, so such a *State of the Art* field has its first lines closed under the previous class: ADR-0079 D5.3's "a field's counted lines belong to one class" cannot hold for it. The tripwire's windows (*Capricorn One*) are unaffected; the *State of the Art* boot (recorded, not judged) needs a stated rule (**proposal: a field whose closing step closed lines of the next field is not a counted field**).

**F-M. ADR-0080 D2.4 lists seven refusals; the summaries say six.** [read] "`CORES` without `AMINDS_SMP`; with `AMINDS_SMP_BARRIER`; with `AMINDS_SMP_FAULT_TEST`; with `AMINDS_SUBSTRATE_PROBE`; with `AMINDS_ENGINE_PROFILE`; `CORES_K` without `CORES`; `CORES_K` without `AMINDS_KICKSTART_ROM`." Seven. Section 4.6 proposes the complete list.

**F-N. Line numbers in ADR-0080 drifted by R0541's E-LPROF deletion.** [read] The lift is at `CMakeLists.txt:555-557` (ADR: `:575-577`), the `m->denise.colour[0]` read at `guest.c:1140` (ADR: `:1152`), the window call at `guest.c:922-923` and the shutdown after it at `:925` (ADR: `:927-929`, `:931`). Sites are cited by content in this release.

**F-O. The worker's stack chain under `AM_CORES` is 480 bytes.** [observed, `p_stack.out`] `am_cores_worker_run` 80 + `am_denise_replay` 96 + `den_replay_range` 176 + `den_apply_entry` 64 + `am_denise_reset` 64 (per-unit `-fstack-usage`, the board's flags); R0540's 304 was the OFF figure. Still 34 times below `SMP_STACK_SIZE` 16,384. W5's rule ("re-derive for any later worker") is applied; the Gate 3 figure comes from the K and neutral wrappers' final build.

**F-P. `am_pmu_rpi4.h` ships in every image.** [read] "the MEASUREMENT API ... is compiled into EVERY image" (ADR-0057 D6.1). The worker pair is added under the K option alone, so the other images are unchanged. `check_pmu_confinement.sh` allows `am_pmu_rpi4.c`; **if the K wrapper names no PMU register (it calls the pair), that check needs no change**, which is the smaller edit; D15.2's "allow-list" then means W9's.

**F-Q. The descriptor lets the real assembly assemble on the host.** [inferred] D15.7 asks R0542 to rerun R0541's host tests "with the real assembly worker" (R0536's precedent). A worker that addresses `g_machine` by symbol assembles only into the board image; one that reads a descriptor (`pub`, `replayed_serial`, `am_cores_t *`) assembles anywhere a harness supplies `smp_den_worker_main` and a descriptor. 4.2.

**F-R. The hash image's lines are not harmed by the substrate.** [read] ADR-0078 D2 refused the substrate with the hash image because "no board hash capture with the substrate exists", an evidence gap, not an incompatibility; the `[SMP]` boot lines are direct prints ("a direct print ... can never split a buffered line", `board_hash.h`) and `board_compare.sh` reads only `[BI]`, `[BK]`, `[BH]`, the banner, `[BM]` and the Kickstart banner. The lift is what sitting (b) exists to test.

---

## 4. What R0542 must decide that ADR-0080 did not, item by item

### 4.1 ADR-0081, or a specification under ADR-0080

**ADR-0080 decided:** the contract, the mechanism, the cells, the waits, the deadlines, the `FATAL` grammar, the mutants, the pass rules (D14) and what R0542 inherits (D15). **It left to R0542** (each a decision with a named home): the K cell (D3.1: "adds one cell and one reader set at that release"); the `cores:` status block and its checker ("grammar to be written at Gate 1", R0541 G0 4.13); the `[BF]` line (D15.3: "an amendment of ADR-0070's grammar"); the PMU pair's contract and the ADR-0057 D2 annotation (D15.2); the options and refusals beyond D2.4 (F-H, F-M) and the console output of the instrument images (ADR-0057 D6.0's class); the forced-wait mechanism (ADR-0079 D11 (b): "its design is ADR-0080's"; D14 gives only the parameters); the class-table index and boundary (R-CLASS-TABLE, "closes at R0542's Gate 1"); the readings that cannot be instrumented as ratified (F-F); and the four places where the ratified text, read against the code, cannot be built as worded (F-A, F-C, F-G, F-D).

**Recommendation: ADR-0081, short, drafted at Gate 1, ratified by Francesco's A-Q1 as ADR-0080's was.** Reason: (1) it amends or extends six ratified texts (ADR-0070 D4's grammar; ADR-0057 D2's confinement and D6.0's console-output convention; ADR-0079 D5.5's two readings; ADR-0080 D4.4/D12.1/D15.1/D2.4); the project's practice puts such changes in an ADR amendment or annotation, ratified (ADR-0068 A1 amends ADR-0070 D9; ADR-0072 A1/A2); a specification under ADR-0080 would change ratified sentences without one; (2) the instrument field lists have always lived in an ADR, the exact grammar in the release's specification, and the checker cites both (ADR-0075 D10's `bar:`, ADR-0076's `lp:`: "The exact grammar ... is SPEC §3"); **and new console output of an instrument image is ADR-0057 D6.0's class, which has each time been ratified as an annotation of D6.0** (ADR-0072 A2, ADR-0074, ADR-0075) - the `cores:` block, the `[BF]` line and the K image's fields need the same; (3) it decides **nothing ADR-0079/0080 decided**: no cell, wait, deadline or pass rule changes, and the Gate 2 reviewer's checklist is "does it exceed D15". **If Francesco prefers a specification only** (Q1): it can carry everything but the five amendments, which then wait for his ratification in the Release Document as a list (and the ADR-0057 D6.0 annotation, which needs a ratified text to annotate it); that is workable but leaves each amended sentence ratified by an answer that is not attached to the sentence.

### 4.2 The C worker and its entry from `smp_entry.S`

**Entry** [proposal, mirrors ADR-0075 D8 / `smp_bar_worker.S`]. `smp_idle` gains, under `AMINDS_SMP_CORES` only, `cmp x21, #1` and `b.eq smp_den_worker` (core 1; cores 2-3 keep `wfe` and the wake counter); with the option OFF the file is unchanged (R0541's Gate 0 finding F-I: both workers claim `smp_idle`, so `AMINDS_SMP_BARRIER` is refused with it). The R0535 rules R4, R13-R15 and the idle-loop shape R14 are amended where they live, under the option.

**The worker** (`smp_den_worker.S`, new, assembly only, `wfe` only here; D12, amended by F-C):

```
smp_den_worker:                       x21 = 1, x26 = this core's late area (smp_entry.S)
    adrp  x9, g_den_ctx ; add x9, x9, :lo12:g_den_ctx
    ldr   x19, [x9, #CTX_PUB]         &machine.cores.P.pub        (the monitored word, alone in cell P, D12.1)
    ldr   x28, [x9, #CTX_REPL]        &machine.denise.replayed_serial
    ldr   x20, [x9, #CTX_CORES]       &machine.cores
    (paint this core's own stack with SMP_STK_PATTERN: 4.2 stack)
dw_loop:
    ldar  x2, [x28]
    ldaxr x1, [x19]                   arms the global monitor (D12.1)
    cmp   x1, x2
    b.hi  dw_run                      F-C: pub > replayed, not "!="
    wfe
    b     dw_loop
dw_run:
    mov   x0, x20
    bl    smp_den_worker_main         the one bl (W2)
    b     dw_loop
```
`x19`-`x28` are callee-saved across the C call; the monitor words are `ldar`/`ldaxr`, never `volatile`.

**The descriptor** [proposal; read: the release precedes `am_machine_init`, `main.c:2828` and `:2850`]. `g_den_ctx` is a HAL object (three 8-byte words, 128-aligned, in a small core-0 unit) that core 0 fills **immediately before `smp_rpi4_release_all()`** with address-of expressions only (`&g_machine.cores.P.pub`, `&g_machine.denise.replayed_serial`, `&g_machine.cores`): no machine state is read, `g_machine` stays `static`, and no offset macro needs pinning. Core 1 reads it after the join (MMU and caches on, coherent), after core 0's `dsb sy` and `sev` in the release; the R0535 clean to the point of coherency is for reads with the MMU off and is not needed. The alternative, a link-time `adrp g_machine` plus offset macros tied by `_Static_assert`s (the prototype's form), makes `g_machine` external and the offsets (3,217,920, 1,333,120) a second copy of the layout [observed]; and it cannot assemble on the host (F-Q).

**The wake counter and stack.** The idle loop's `SMP_L_WAKES` (late area, the core's own record) is kept: one load/add/store per spurious wake, invisible to the hot path; it is the S-field wake detector for the F-C mutant. **Stack:** core 1 paints its own stack (the 16 KiB at `g_smp_stack`, above the canary) with `SMP_STK_PATTERN` in the worker's prologue (a core-1 store to core 1's stack: I6 intact; core 0 painting it would need R16 of `check_smp_release.sh` amended); core 0 reads the high-water mark at the status print (a read of a line core 1 may be writing, a diagnostic). Printed in the `cores:` block as `stkhw=<bytes>`; figure to match F-O's 480 B.

**The deadline hook and `FATAL` printer** (D15.6): `am_cores_clock_t{ now = CNTPCT_EL0 read, ctx NULL, delta 5,400,000, delta_lock 54,000 }` (ticks; D10.3); on `AM_ERROR_WORKER_STALLED` from `am_machine_step` the stage prints the D10.4 line on core 0 and halts through the existing halt path (`return 2`, `bh_flush` first in the hash image). The grammar and its checker are R0542's (4.6 of the spec).

### 4.3 The wrapper units and the bracket

Three wrapper units, one entry symbol (`smp_den_worker_main`), chosen by image kind: **neutral** (shipped-cores and hash: `<stdint.h>`, `<stddef.h>`, machine headers; calls `am_cores_worker_run(c)`); **K** (includes `am_pmu_rpi4.h`; loops `am_cores_worker_step(c)` and brackets each call with the pair, F-A (iv)); **forced-wait** (neutral plus the LFSR delay on `CNTPCT_EL0` before each `am_cores_worker_step`). All three are compiled with the flags of the machine (W8), `am_cores.c` `-fno-lto` (F-B). The K and forced-wait units run the **same** replay code as the neutral image; the only difference is the bracket or delay between calls: the instrument's cost is two synchronised reads of `PMCCNTR` and `CNTPCT` and twelve counter reads a replay, about 280 cycles, **0.58 % of a 48,128-cycle replay** [computed from an assumed 40 cycles a synchronised read, an order of magnitude, `arithmetic.out`; the tripwire's margin is 18.6 %].

### 4.4 W1-W9 as checks on the linked LTO ELF (ADR-0079 D3 W9, ADR-0080 D5.4)

A new `tests/check_den_worker.sh` (with a Python scanner, `--selftest`, mutants) walks the **linked ELF of each cores image** from `smp_den_worker_main` over the direct-branch-reachable range (the prototype's `p_w9scan.py` is its first form and ran on the real image):
1. no `msr`/`mrs` except `cntpct_el0`; K images only: the named pair's PMU registers. **Observed: none in the neutral range.**
2. no `svc`, `hvc`, `smc`, `sev`, `sevl`, `wfi`; `wfe` only in `dw_loop` (assembly, outside the C range). **Observed.**
3. no `br`, no `blr`. **Observed: none** (no jump table in `am_denise.c` at `-O3`).
4. every `bl`/`b` target is an allow-list symbol, clone suffixes (`.lto_priv.*`, `.constprop.*`, `.isra.*`, `.part.*`) resolved to the base name. **Observed set (neutral, `-fno-lto` `am_cores.c`):** `am_cores_worker_run`, `am_denise_replay`, `am_denise_process_reset_only`, `am_denise_reset`, `den_apply_entry`, `den_collide_rebuild`, `am_lock_take`, `am_lock_drop`, `memcpy` (and `memset` if the compiler emits it).
5. no literal load of a UART, mailbox, PMU or interrupt-controller base (movz/movk and literal-pool words).
6. no `__aarch64_*` symbol anywhere in the image (G0 4.10 of R0541). **Observed: none in any build.**
7. the exclusive pair only in `am_lock_take` and `am_lock_try` (F-B: a fixed list because `am_cores.c` is `-fno-lto`); the lock functions are the only code that stores `lock` (CS2 of `check_cores_structure.sh`).
8. D12.4's form pinned in the assembly: the compared register is the one `ldaxr` loaded, `cmp; b.hi`, the monitored address is `CTX_PUB`'s, one `bl`.
9. the source-level rules (W4's include set, no HAL header with a UART, PMU, MMU, framebuffer, audio or storage symbol; the K wrapper names no PMU register).

Mutants (each killed by a named rule): a forbidden callee inlined into the worker; a `wfi`; a PMU `mrs` in a neutral image; a `blr`; a callee outside the allow-list; an `__aarch64_swp4_acq` reference; an exclusive pair outside the lock functions; `b.ne` in place of `b.hi`; the monitored address changed. The amended frozen assertions (ADR-0074 D8.1-D8.2's R4, R13, R15) are edited where they live, for this worker, under the option. **Not done: a walk over `bl` edges** (LTO inlining leaves none), the reason ADR-0079 W9 chose the instruction scan.

### 4.5 The PMU function pair (ADR-0079 W6, ADR-0080 D15.2)

`am_pmu_rpi4_worker_begin()` and `am_pmu_rpi4_worker_read(...)`, in `am_pmu_rpi4.c` under the K option (the other images unchanged). **Contract proposal:** `begin` programs **this core's** PMU on its first call by the sequence of `am_pmu_rpi4_begin` (stop, six event types, clear stale overflow flags, enable the six counters and the cycle counter, `PMCR_EL0` E|P|C|LC; a probe that `PMCCNTR` and `INST_RETIRED`-class counters advance, `valid` flag), then, on every call, starts a bracket (`isb; mrs` of `CNTPCT_EL0`, `PMCCNTR_EL0` and the six counters, `isb`); `read` ends it and returns the deltas (ticks, cycles, six events; 32-bit counters, wrap-safe by modular subtraction, a replay being far below 2^32 events). **The six events** (R0540's D5.5 reading): `0x03 L1D_CACHE_REFILL`, `0x15 L1D_CACHE_WB`, `0x16 L2D_CACHE`, `0x17 L2D_CACHE_REFILL`, `0x18 L2D_CACHE_WB`, `0x19 BUS_ACCESS`; the pairing of names to numbers is by order in the TRM's Table 11-24 extraction and is [inferred], as R0540 recorded; the board's `pmceid0 = 0x7FFF0F3F` has bits 16-30 set. **The worker accumulates into the K cell** (single writer, core 1): sums, a count, a histogram of replay ticks (fine bins to 4,096 ticks, coarse to 54,000, an overflow bin) and `max` since boot, under a sequence word so that core 0 reads a consistent snapshot at the status print (the cell is written while core 0 reads; a retry loop on an odd or changed sequence). Per-window worst replay is the highest non-empty bin of the window's histogram difference (core 0 keeps the previous snapshot; core 1 is never written by core 0). **Core 1's PMU has never run on the board** (F-K): the probe's result is a field.

### 4.6 Build options and refusals

**Options** (`src/hal/rpi4/CMakeLists.txt`): `AMINDS_SMP_CORES` (default OFF; defines `AM_CORES`; `-mno-outline-atomics` on every compile and the link line; `am_cores.c`, the neutral wrapper, `smp_den_worker.S` and the descriptor unit added), `AMINDS_CORES_K` (defines `AM_CORES_SWITCH`; the K wrapper and instrument), and, **new (F-H, Q5), `AMINDS_CORES_FORCE_WAIT`** (the delay wrapper). The banner's configuration string gains `smp-cores=on`, `cores-k=on`, `cores-fw=on` (the image says which it is, R0460's rule).

**Refusals at configure, each saying what to type** (R0535/R0539's form; F1 of `check_smp_flip.sh` amended):

| # | refusal | source |
|---|---|---|
| 1 | `CORES` without `AMINDS_SMP` | ADR-0080 D2.4 |
| 2 | `CORES` with `AMINDS_SMP_BARRIER` (both claim `smp_idle`) | D2.4 |
| 3 | `CORES` with `AMINDS_SMP_FAULT_TEST` | D2.4 |
| 4 | `CORES` with `AMINDS_SUBSTRATE_PROBE` | D2.4 |
| 5 | `CORES` with `AMINDS_ENGINE_PROFILE` | D2.4 |
| 6 | `CORES_K` without `CORES` | D2.4 |
| 7 | `CORES_K` without `AMINDS_KICKSTART_ROM` | D2.4 |
| 8 [proposed] | **`CORES` without `AMINDS_KICKSTART_ROM`** (the machine is driven only in the Kickstart stage; "a stale option must not silently do nothing", R0536's rule) | generalises 7 |
| 9 [proposed] | `CORES_K` with `AMINDS_BOARD_HASH` (the hash image has no class control, ADR-0079 D5.1) | D5.1 |
| 10 [proposed] | `FORCE_WAIT` without `CORES` or without `AMINDS_BOARD_HASH`; with `CORES_K` | F-H |
| 11 | `AMINDS_SMP=ON` with `AMINDS_BOARD_HASH=ON` **without** `CORES` (the lift keeps the refusal for the substrate alone, ADR-0079 D4) | D4 |

The lift is the one site `CMakeLists.txt:555-557`, restored if sitting (b) does not read equal (D4).

### 4.7 The image matrix

| image | options | what it is for | sat? | scanned |
|---|---|---|---|---|
| the eight default and option-configured images | none of the new ones | the default stays what it is: `cmp` of `kernel8.img` and the ELF against R0541's `baseline_hashes.txt` (the base's own) | no | W9 not applicable |
| **C** cores-plain | `SMP_CORES` (+ROM) | the code a future default would run: neutral wrapper, `-mno-outline-atomics`, the descriptor, the status counters; the W1-W9 reference | **no** (built, scanned; its own sitting is the milestone's closing speedup sitting, ADR-0079 D11, "named, not decided") | yes |
| **H** hash-cores | `BOARD_HASH` `SMP` `SMP_CORES` (+ROM), the title `State of the Art` | sitting (b), boots 1-2 | yes | yes |
| **W** forced-wait | H plus `FORCE_WAIT` | sitting (b), boots 3-4 (the INVALID rule) | yes | yes |
| **K** tripwire | `SMP_CORES` `CORES_K` (+ROM), `Capricorn One` (and `State of the Art`) | sitting (c) | yes | yes (K pair allowed) |

Image names of equal length (R0539's rule): proposal `r0542-bench-c`, `-h`, `-w`, `-k`; the title is the build directory's (`build-r0542-h-sota`, `build-r0542-w-sota`, `build-r0542-k-capricorn`, `build-r0542-k-sota`; the diskette is a configure-time name). Each is built from a **committed, clean tree** by `git archive` (the exporter refuses a dirty build id, `board_compare.sh`), by a committed `build_bench_images.sh` printing size and sha256 for the run sheet.

### 4.8 The hash image's `[BF]` and the amendment of `board_compare.sh` (ADR-0080 D15.3, Q3 a)

**Grammar** [proposal, F-G]: `[BF] <n> <frame_hash 16 hex> <lines> <check>`; `<n>` the ordinal of the line (the exporter's own F counter), `<frame_hash>` FNV-1a 64 over `(vpos, units, colour[units])` of every row delivered since the previous `[BF]`, in delivery order, `vpos` replaced by 0 for a row whose `flags` bit 0 is set (`refexport.c` `on_line`), `<lines>` the exporter's `frame_lines`, `<check>` FNV-1a over the preceding text. Appended to the existing RAM buffer through `bh_append` (never a direct print), after each `am_machine_step` return at which the hashing sink's `on_frame` has set its flag. **The one confirmation D15.3 owes is met by reading the code:** `guest_run_kickstart` steps one `am_machine_step` per iteration (`guest.c:943`) and tests nothing coarser, so the flag is tested right after each return. The grain equals the exporter's: it closes its field after `am_machine_line_advance`, which returns at the first step that changes `den_serial`, and a wrapping step is always that step (ADR-0080 D7.4 N-3).

**What the grammar needs and ADR-0080 did not state** (F-D, F-E): the hash image declares **no window**; its sink is **standalone** (hash, flag, no drawing, no forwarding); it carries the **self-test** and a **planted wrong colour word** (D15.3): a host test feeds the board's routine and the real exporter the same synthetic rows (T-FA's recipes) and compares; a mutant with one wrong colour word must fail; a mutant that drops the `vpos` rule must fail. `check_board_hash.sh` gains a clause for the new sink (it prints nothing, calls only the hash and `bh_append`).

**`board_compare.sh`** gains step 6: for the `[BF]` lines that precede the last valid `[BH]` line in capture order, in order, each with a passing `<check>` and continuous `<n>`, compare `<frame_hash>` and `<lines>` with fields 3 and 6 of the host manifest's F line `n`; a damaged `[BF]` is DAMAGE (as a damaged `[BH]`); a mismatch is `FAIL at [BF] n`. The rule for which lines to compare is a proposal derived at Gate 1 (the capture order interleaves a step's `[BF]` and a field's `[BH]` with a lag); the host replay already runs `n + 2` fields. Its tests: a golden capture, a damaged line, a planted wrong word. ADR-0070's grammar is amended by ADR-0081 (D15.3: "R0542 amends ADR-0070's when it builds the line").

### 4.9 The tripwire image: the S/P switch and the counters (ADR-0079 D5; ADR-0080 D2.2, D15.4)

**Switch.** The table `SSPSSPSSPSSPPPPP` indexed by the machine's field number modulo 16 (ratified). `am_machine_cores_set_class(m, p)` is called in the stage's FIELD branch after `on_field` (a step that has just closed a field; refused otherwise). **R-CLASS-TABLE closes at Gate 1** by stating the index (proposal: the class of the field that begins is `table[watch.fields mod 16]`, read after the field closes), the boundary (after `on_field`, before the rebase), and the mixed-field rule of F-L. P -> S drains in `set_class`; **the drain is charged to the P field** (N8: "never to S"), so the field-end reads are taken after `set_class` returns when the transition is P -> S.

**Counters, per class per window** (core 0, the instrument of R0536's `smp_bar_boundary` ported: `isb; mrs; isb` of `PMCCNTR_EL0` at each field end, `cpl` = sum of field cycles over sum of lines, a 32-field taint after each status print): fields, lines, `T`, a histogram of per-field `T` at 1,024-cycle bins (median, p95, exact worst), `CNTPCT_EL0` sums for the cross-check, core 0's six event counters per line (F-F), the wait counters (`fqw`, `ww`, `mw` with ticks), the lag at the boundary; **core 1's block** from the K cell: replays, busy cycles and ticks, the six write-side events, the worst replay, the replay histogram, the S-field wake counter, the probe result, `stkhw`. `late`, `fields` and `throttled` are the existing tokens (R0538's predicate). **No `WFE`/`WFI` on core 0 inside a counted field**: observed satisfiable (`p_wfe.out`), policed by a structural check (no `wfe`/`wfi` reachable from the field loop outside `park_loop`, `hang`, `smp_halt`, `smp_core0_fatal`) with a mutant, and by the run-time cross-check (tolerance 1e-3, declared in R0541's Gate 0). **Declared before any capture** (D5.4, N-2, N-9): minimum counted fields 80 of each class (a window has 218, 109 of each; one extra print leaves 93, two leave 77 [computed]), cross-check tolerance 1e-3.

**The status block** `cores:` (grammar and checker in ADR-0081, `check_cores_log_grammar.sh` after R0536's `check_log_grammar.sh`); the counters part (fq/wr/mg/lag, stall) is printed by the instrument images **H, W and K** (sitting (b)'s rule "`fqw > 0` and `ww > 0`" is read from H and W; ADR-0057 D6.0's convention is that no shipped image prints instrument output), while **every** cores image, image C included, prints the `FATAL cores-stall` line on a stall. **The rule script** `cores_sitting_rule.py` with `--selftest`, planted-defect mutants and a second reader (D11's common rules; R0536's `bar_sitting_rule.py` and R0539's `flip_sitting_rule.py` are the precedents).

### 4.10 The K-image worst-replay reading and Delta (Amends row 16; R-K-WORST-REPLAY)

The K image prints, per window, the worst replay in **ticks** (a replay is 1,700-5,600 ticks at R0537's cost; `CNTPCT_EL0` resolves 18.5 ns) and in cycles. **Rule, as ratified (ADR-0080 D10.3):** a worst replay above `Delta / 100` = **54,000 ticks = 1 ms = 1,507,140 cycles** [computed] is a defect; Delta is raised until the margin over the worst replay is again at least 100; the revision is recorded in R0542's Release Document and annotated in ADR-0080 (R-K-WORST-REPLAY); a `FATAL` on a legal program in any sitting returns Q3. **Not a sitting pass criterion and not a milestone stop:** it is a reading with its own consequence. Delta is a constant of the HAL's clock hook, so a revision does not alter `T` and needs no re-sitting. The reading needs per-replay granularity (F-A). On the board's own p99 bin edge (101,376 cycles = 67.3 us) the rule is 14.9 x above and Delta 1,487 x above [computed]; the sitting replaces that bin edge with the worst replay read on the A72.

### 4.11 The run sheets and the pass rules, exactly as ratified (ADR-0080 D14; Francesco's Q5 "sì")

Every sitting is **Francesco's alone** (CLAUDE.md); the session builds the images and writes the run sheet (in Italian, at Gate 3) and **stops at the sitting**. **Common rules** (ADR-0079 D11): fresh named build directories; image names of equal length; cold boots, hands off; the verdict by a committed script with `--selftest` and mutants, re-run by a second reader; captures complete to their stop times and passing the grammar checker; `throttled=0x00000000` in every counted window; `start4.elf` and no `armstub*.bin`, in his words; a capture with a lost byte is repeated, never repaired; **a hang, `FATAL` or `WARNING` is a stop with a finding, not a repeat; a `FATAL` on a legal program also returns Q3** (R-Q3-RETURN); no stop time above 205 s (R-UART-RX-DAMAGE); the minimum counted fields and the cross-check tolerance declared before any capture.

**Sitting (b), the correctness sitting** (image H, then image W; *State of the Art*):
- *Boots 1-2*: image H, two cold boots, each to at least 3,000 fields. **PASS iff, for both:** `board_compare.sh` prints `PASS over n fields` with n >= 3,000; the two boots' `[BH]` lines are identical over the common prefix; no `FATAL` or `WARNING`; **every `[BF]` equals the host's frame hash** (F lines, by ordinal).
- *Boots 3-4, the forced-wait pair*: image W, two cold boots. **PASS iff** the stream equals boots 1-2's **and `fqw` > 0 and `ww` > 0**; **a pair that never waited is INVALID, not a pass.**
- Read and reported, not judged: `fqw` above 0 on image H re-opens R-QUEUE-WAIT-READING (a finding); `pres_inline` is read knowing it is schedule-dependent (ADR-0080 D7.6 N-8).

**Sitting (c), the tripwire sitting** (image K):
- *Capricorn One* to `t` = 205 s on two cold boots; *State of the Art* to 180 s on one.
- *Valid* (each of the eight windows `t` = 185, 190, 195, 200 on the two *Capricorn One* boots): `late == fields`; `throttled` = 0x00000000 on every status line of the window; **at least 80 counted fields of each class**; **the PMCCNTR/CNTPCT ratio of class P within 1e-3 of class S's**.
- **PASS iff all eight windows are valid and each window's mean of class P's busy `T` is at or below 96,450 cycles.** Any window above, or invalid, returns the milestone to Francesco with the capture (ADR-0077 D4, ADR-0079 D5.4). A boot is repeated at most once and only by his call.
- *Recorded, not judged* (D5.5-D5.6): median, p95 and worst field of `T` per class; `T_S` against R0537's `S` (within 7,934 cycles); the layout-normalised `T_P'`; the write-side events; the busy-beside readings of 4.9 (F-F); the p95 flag; the prediction written down beforehand (`T_P` 76-81 k plus 1-3 k; above about 90 k is the first sign of a cost the model did not hold).
- **Not in these sittings:** *Workbench 1.3* for the tripwire; any audio or video judgement; R-SMP-PREFETCH; the milestone's closing speedup sitting.

**Wall time** is not known now: the hash image is not paced and its pace is R0522's measured one [unverified here]; Gate 3 derives the stop from R0522's capture and the run sheet gives it as a count of `[BH]` lines read from the capture, not a clock.

### 4.12 What is merged when (ADR-0080 D1.4, ADR-0079 D4, R-CORES-DEFAULT; the precedent R0539 C8)

- **Branch `r0542-gate3`**, pushed, based on `main`; the project directory stays on `main` (Francesco's rule). **Nothing merges before sitting (b) reads equal.** The hash lift is the one change a sitting can refute (D4: "the refusal is restored if it does not"). Everything else is under `AMINDS_SMP_CORES` (default OFF), so the default images stay byte-identical (`cmp` against `baseline_hashes.txt`) and nothing in the build prevents an earlier merge; **whether to merge, and when, is Francesco's.**
- **After (b) reads equal:** the lift, the worker, the options, `[BF]` and the checks are mergeable. **After (c):** the K image's code is mergeable whether the tripwire passes or stops (a stop returns the milestone; the code is the evidence).
- **The default flip is never the session's** (R-CORES-DEFAULT): `AMINDS_SMP_CORES` defaults to OFF in R0542; flipping it is a separate act of Francesco's after both sittings pass, with its own decision.

### 4.13 The tripwire's stop (R-GNG-TRIPWIRE; ADR-0077 D4; R-Q3-RETURN)

*Stops that end the session's work:* (1) any of the eight windows invalid or above 96,450 cycles: **the milestone returns to Francesco** with the capture and the numbers; the session reports and does not propose a rescue; a repeat is his call, once; (2) a hang, `FATAL` or `WARNING` in any sitting: a stop with a finding, not a repeat; a `FATAL` on a legal program also returns **Q3**; (3) a sitting (b) FAIL: the hash lift is restored and nothing merges; (4) a damaged or incomplete capture is repeated, never repaired. *Not stops:* a worst replay above 1 ms (a Delta revision), a p95 above the bar with the mean below (a flag), a `fqw` above 0 (a finding), the `T_S` check outside 7,934 cycles (a finding about the image). **The hand-off at each stop is the capture, the rule script's verdict, and the Release Document's section with the numbers.**

### 4.14 Frozen checks and tests R0542 amends or adds (a list for Gate 1's specification)

Amended where they live, each annotated R0542 / ADR-0081: `check_smp_release.sh` R4, R13-R15 (and R14's idle-loop shape) for the worker; `check_smp_barrier.sh` (B7 and the files-unchanged rules naming `smp_entry.S`); `check_smp_flip.sh` F1 (the refusal texts and the lift), F-checks naming the option list; `check_pmu_confinement.sh` only if the wrapper names a register (F-P); `check_component_observation.sh` R16 (e) and R18 (the new `m->` reads in `guest_run_kickstart`; F-E); `check_board_hash.sh` (the new sink and the `[BF]` append); `check_hash_coverage.sh` if a member of `am_bus_t` is added (none is proposed); the `main.c:226` assertion and `mmu.h`'s comment; `link.ld:93`'s comment. **New:** `tests/check_den_worker.sh` (4.4), `tests/check_cores_log_grammar.sh`, `check_cores_board_structure.sh` (the wiring: `smp_rpi4_release_all` after the descriptor, `am_machine_present_window` before `am_machine_cores_start`, no shutdown after the start, no `wfe` on core 0, the K wrapper's allowed calls), `tests/host/` for the `[BF]` routine, the rule scripts, `mutate_*.sh`, `offbuild_identity.sh`. **R0541's host tests are rerun with the real assembly worker** (D15.7, F-Q).

### 4.15 Register rows (ADR-0080 D1.3; the state file)

R-GNG-TRIPWIRE (trigger: this release's Gate 4), R-QUEUE-WAIT-READING (read at both sittings), R-LPROF-COLD and R-LPROF-BESIDE (answered by the tripwire, with F-F's substitution if Q3 is (a)), R-BAR-WRITESIDE (the core-1 events), R-CORES-DEFAULT (owner, then Francesco), R-CLASS-TABLE (closes at Gate 1), R-BOARD-PIXELS (closes when (b) compares `[BF]`), R-CORES-RMW (the image-wide flag), R-HOST-WAKE-MASKED (the assembly check, 4.4 item 8), R-K-WORST-REPLAY (4.10), R-FIELD-WRAP-WAIT (`ww` read). **New rows proposed:** R-CORES-INSTR (the bracket's mechanism and cost, F-A, 4.3), R-PMU-CORE1 (core 1's PMU unobserved, F-K), R-MIXED-FIELD (F-L), R-BF-WINDOW (the hash image's no-window rule, F-D).

---

## 5. Scope: the smallest correct R0542 (Manifest 6.5)

**In (all of ADR-0080 D15):** the worker (assembly, three wrapper units, the descriptor), W1-W9 as ELF checks with mutants and the stack high-water print; the PMU pair; the options and the refusals; the hash and forced-wait images with `[BF]` and `board_compare.sh`'s amendment; the K image, the `cores:` block, the class switch, the instrument, the rule scripts; the deadline hook and `FATAL` printer; the `guest.c` drain behind the status read; `-mno-outline-atomics` image-wide; the image-size table; `am_machine_present_window` before `am_machine_cores_start`; the run sheets; the rerun of R0541's host tests with the real worker.
**In, beyond D15, each needing ratification (ADR-0081's A-Q1 list at Gate 1):** the forced-wait option and wrapper (F-H, Q5); the additive `am_cores_worker_step` (F-A, Q4); `am_cores.c` `-fno-lto` (F-B); `b.hi` (F-C); the descriptor form (4.2); `[BF]`'s `<check>`, no-window and standalone sink (F-D, F-E, F-G); the proposed refusals 8-10; the two substituted readings (F-F, Q3); the mixed-field rule (F-L).
**Out:** the default's flip; any other component on a core; the GIC; `src/machine` beyond one function (`am_cores_worker_step`) if (iv) is chosen; `reference/`; the Manifest; the Roadmap; a sitting of image C; the closing speedup sitting; Workbench 1.3 for the tripwire.
**One release, two parts of Gate 3** (Q2): **A** = worker, checks, options and refusals, descriptor, H and W images, `[BF]`, `board_compare.sh`, run sheet (b); **B** = the K image, the instrument, the rule script, run sheet (c). Part A can be sat before part B is finished if Francesco chooses; this changes no ledger and no numbering. A split into R0543 for (c) is the alternative (Q2).

---

## 6. Model, dependency analysis (rule 10 and rule 13)

**Dependency analysis.** R0542 touches `src/hal/rpi4` (`smp_entry.S` and `CMakeLists.txt` under the option, new assembly and four C units, `main.c`, `guest.c`, `board_hash.c`/`.h`, `am_pmu_rpi4.c`/`.h`), `src/machine/am_cores.c` (one function, if Q4 (iv)), `tools/board_compare.sh`, `tests/` (about eight frozen checks amended, five new), ADR-0081 (new), annotations of ADR-0057, 0070, 0079, 0080, the state file and register. It changes no default image (OFF, byte-identical) and no shipped machine code outside `AM_CORES`.

**Is it "genuinely new architecture or new CPU state" (rule 13)?** **Yes, in four ways R0541 was not.** (1) **C runs on a secondary core on real hardware for the first time**, under a rule set (W1-W9) enforced by a scan of an LTO-linked ELF; the prototype showed that the obvious enforcement (a `bl` walk; `--wrap`; a fixed lock list) fails or silently half-covers under `-flto` (F-A, F-B), so the checks are a design, not a transcription. (2) **A new CPU state**: core 1's PMU is programmed for the first time (F-K), and the instrument's own cost sits in the measurement that carries the stop. (3) **The memory-ordering protocol executes on the A72 for the first time**: the host proved the C11 protocol on aarch64 cores and the board has only R0536's barrier litmus; the exclusive-pair lock and the `ldar/ldaxr/wfe` wake with the S-field predicate (F-C) are first run in sitting (b). (4) **A stop hangs on an instrument that has no precedent**: sitting (c)'s verdict is the tripwire, and a defect in the S/P switch, the field-end reads or the validity rules yields a vacuous pass or a false stop that returns the milestone to Francesco; F-A, F-C, F-F and F-L are exactly the kind of defect a ratified text carried unseen.

**Decision, recorded once: Gates 2 and 3 on Opus; Gates 0, 1, 4 and 5 on Sonnet; Fable (`gate-deep-investigation`) only for a named Gate 3/4 finding.** Gate 2 is the blind architecture review of ADR-0081 and the specification (`gate-architecture-review`, Opus), asked to attack: F-A's options, F-B, F-C, the descriptor, `[BF]`, the instrument's validity rules, the W9 scan and the list of additions. Gate 3 is `gate-new-mechanism-implementation` (Opus), whose Part A and Part B commits are ordered in 5. Gate 4 is Francesco's two sittings and the session's reading of the captures (Sonnet). The same pairing as R0540 and R0541.

**The case against, on the record.** R0538 and R0539 ran on Sonnet; most of R0542 transcribes a ratified design (ADR-0080 D15 is explicit); R0541's Opus Gates already carried the liveness proof; Gate 4 (the sittings) is Francesco's and needs no model. **Answer:** R0538/R0539 measured or reused; the four items above are new CPU state, a first board execution of a protocol, and an instrument with a stop on it, and F-A to F-F were found by running the linker and the scanner, which a transcription would not have done. **What would send a finding to Fable:** a reading of the A72 TRM or DDI 0487 excerpts that the blind reviewer contests (core 1's PMU access at EL1, the exclusive monitor and `WFE` with the `b.hi` predicate, `PMCCNTR` under `WFE`); a board capture that contradicts an assumption (a PMU probe that fails on core 1; an unexplained `ww`).

---

## 7. Register dispositions proposed

| row | proposed disposition |
|---|---|
| R-GNG-TRIPWIRE | trigger: R0542's Gate 4 (sitting (c)); meaning unchanged; the stop is 4.13 |
| R-QUEUE-WAIT-READING | read at (b) and (c): `fqw` expected 0 on H; the forced-wait pair must show `fqw > 0` and `ww > 0` by design (a finding of the instrument, not a firing) |
| R-LPROF-COLD | answered by (c) (a cold core 1 starts most P fields: the table's handicap) |
| R-LPROF-BESIDE | answered by (c) with F-F's substitution if Q3 (a); otherwise as Francesco rules |
| R-BAR-WRITESIDE | answered by core 1's six write-side events per replay and core 0's `l1d` per line |
| R-CORES-DEFAULT | owner R0542 then Francesco; the flip is his, after both sittings |
| R-CLASS-TABLE | closes at Gate 1 (the index, the boundary, the mixed-field rule) |
| R-BOARD-PIXELS | closes when sitting (b) compares `[BF]` |
| R-CORES-RMW | stands; `-mno-outline-atomics` image-wide, observed to link and to leave no `__aarch64_*` symbol; W9 rule 6 |
| R-HOST-WAKE-MASKED | the assembly check pins D12.1's form (with `b.hi`); the S-field wake counter kills the `b.ne` mutant on the board |
| R-K-WORST-REPLAY | closes when (c) has read it; a worst above 1 ms revises Delta |
| R-FIELD-WRAP-WAIT | `ww` read at (b) and (c) |
| **New:** R-CORES-INSTR, R-PMU-CORE1, R-MIXED-FIELD, R-BF-WINDOW | 4.15 |

---

## 8. Questions for Francesco

Q1-Q6 are in the Release Document and, in plain Italian, in `docs/q_domande.md`. Titles: **Q1** ADR-0081 or only a specification; **Q2** how to cut R0542 (one release, two parts, and what is merged when); **Q3** the two readings that cannot be instrumented as ratified; **Q4** how to bracket each replay (D15.1 cannot be built as written); **Q5** the forced-wait image: a third option; **Q6** the model.

---

## 9. What could not be verified

- **No board run, no image booted.** Every claim about cost is [inferred] or [computed]; the bracket's 0.58 % is an assumed 40 cycles per synchronised read; the tripwire exists to replace it.
- **Core 1's PMU on the board** (F-K) is unobserved; the TRM excerpts say the access is allowed (`MDCR_EL2.TPM`/`TPMCR` clear, HPMN = 6 as found); whether `PMCR_EL0` writes on a secondary behave as on core 0 is a hypothesis the K image's probe tests.
- **The event pairing** (names to numbers 0x15-0x19) is by order in the TRM's Table 11-24 extraction [inferred], as in R0540; the board's `pmceid0` shows only that the events exist.
- **`--wrap` under LTO** was observed with `aarch64-none-elf-gcc` 15.2.1 and its LTO plugin only; another toolchain may behave differently. The `-fno-lto` finding is loud (the call sites are visible in `p_wrap.out`).
- **The scan prototype** (`p_w9scan.py`) is a scratch scanner over `objdump` text, not the Gate 3 check; its coverage of W9 (5), literal loads, is not prototyped. The reachable set was taken from a prototype worker, not the Gate 3 one; the wrapper and the worker were never executed.
- **F-C's sleep** is not shown: `wfe` on this VM returns at once (R-HOST-WAKE-MASKED); only the control flow (the C function called 43.7-45.5 million times in 200 ms by `b.ne`, 0 by `b.hi`) is observed. That a spinning core 1 would perturb `T_S` through `replayed_serial`'s line is [inferred].
- **The hash image's pace** (and so the stop of sitting (b) in time) is not known; R0522's captures give it, to be read at Gate 3.
- **`board_compare.sh`'s behaviour on a `[BF]` line** was not tested; its awk tokeniser ignores lines it has no rule for, so an unamended script prints PASS without reading `[BF]` (the amendment is what adds the check, and a planted wrong word must make it FAIL).
- **The K cell's snapshot protocol** (a sequence word, retry) and the histogram difference were not prototyped; Gate 1 specifies them and Gate 2 attacks them.
- **Frozen checks R16 and R18** were read, not run against a modified tree; the list in 4.14 is by reading, to be completed by running them at Gate 3.
- **State of the Art's mixed fields on the board** are inferred from the host's golden manifests (the same machine, the same output); the board's partition by `watch.fields` was not compared.

---

## 10. Annotations after Gate 2 attempt 1 (added 2026-10-12 by Gate 1 revision 2; sections 1-9 above are not rewritten)

Gate 2 attempt 1 (`gate2_review_attempt1.md`, section 7) found one gap in each of the protocol's two families. They are recorded here, with their dispositions, as annotations.

**Family A (completeness), A-ii: an on-topic node consulted without disposition.** The search table lists `check_component_observation.sh` as read "for R16 and R18", and F-E dispositions R16 (a), R16 (e) and R18 (a) only. Not dispositioned at the time, and now:

| node | where | disposition (revision 2) |
|---|---|---|
| R16 (g) (ii) | `tests/check_component_observation.sh:2594-2604` | **read, governs the sink's wiring**: `main.c` assigns `g_fb_sink` only by `g_fb_sink = am_fb_rpi4_sink(&g_fb);` and calls `guest_run_kickstart` once passing `&g_fb_sink`. A hash image's own sink as `disp` is refused. Answer: the frame hash is taken inside `fb_on_line` (A81 D8.4); PROTO P4's control shows the ON view catching rev 1's form. |
| R18 (b) | `:2713-2725` | **read, governs the stage's machine-facing calls**: `m` bare only to a closed list; `&m->` only for `am_cia_port_a_pin` and `am_memory_load_rom`. `am_machine_cores_start`, `am_machine_cores_set_class` and `&m->bus` into the quiesce are not on it: declared differences, A-Q2. |
| R18 (c) | `:2728-2731` | **read, governs where the `cores:` block is printed**: `ks_on_status` names no machine object. Answer: the block is the status line's last field, printed by the stage (A81 D7.2). |
| the configuration view (`cores_view`, `:516-546`) | same file | **read, governs what "the pins pass" means**: rows (1)-(17) read the OFF view (every `AM_CORES*` conditional resolved to OFF); only (7c) reads the ON view, and only for R12-R15 and R17. R16 and R18 do not see code under `AM_CORES` as committed (A81 D17.2). |
| R0532's Q2b (ADR-0072 `:299`, `:373`) | `docs/adr/0072-presentation-detached.md` | **read, governs the question to Francesco**: a HAL function taking `m` bare and reading the model's buffers was refused as "an amendment of four ratified structural pins"; Francesco answered no. A resolution of his is reopened explicitly, not inherited silently (A81 D17.1, A-Q2). |

**Family B (source weighting), B-ii: two statements that should have been set against each other.** The research quotes, in section 2 (the inputs; R0541's Gate 4, "`ww` equal to the F-line count on all six Oracle runs"), the fact that `ww` counts every wrap-wait entry, and quotes the ratified pass rule "`fqw` > 0 and `ww` > 0 ... a pair that never waited is INVALID" (4.11), but does not set the one against the other.

| claim | candidates | which governs, and why |
|---|---|---|
| what `ww > 0` can show | (a) ADR-0080 D14 / ADR-0079 D11 (b): "`fqw` > 0 and `ww` > 0 ... a pair that never waited is INVALID, not a pass"; (b) `am_bus.c:1712`: `cores_spin` increments `ww` at entry, before the test that returns without spinning; `wait_spun[]` and `ww_t` count only real waits | **(b), the code, for what the counter measures; (a) for what is ratified.** They cannot both be met by `ww > 0`: it holds in every cores capture, so the clause rests on `fqw` alone. A ratified pass rule is Francesco's to read: A-Q3. |

**B-iv: a recorded resolution not weighed.** R0532's Q2b (a refusal to amend four structural pins for a HAL function taking `m` bare) is the recorded resolution closest to F-E and was not weighed there. It is weighed in section 10's Family A table and in A81 D17.

