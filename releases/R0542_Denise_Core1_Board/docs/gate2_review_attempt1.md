# R0542 Denise on core 1 (board half) - Gate 2 Architecture Review, attempt 1 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). Configured effort **high**: `~/.claude/settings.json` sets `modelSettings."claude-opus-5-5".effortLevel = "high"`; the repository's `.claude/settings.json` has no model key.
- Opus is required by Gate 0's rule-13 escalation (`R0542_Denise_Core1_Board.md:5`) and by Francesco's **"Q6 Opus"**. It is also `gate-architecture-review`'s frontmatter default.
- The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.
- No fallback was observed.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, Human and AI Collaboration; Roadmap section 3).

**Reviewed** (at `main` `ffc72de9`; cited `adr:n` and `spec:n`):
- `releases/R0542_Denise_Core1_Board/docs/adr_0081.md` (ADR-0081 PROPOSED rev 1);
- `releases/R0542_Denise_Core1_Board/specs/denise_core1_board.md`;
- `docs/a_q1_domande.md` (`it:n`), `docs/gate0_research.md` (`g0:n`), `docs/q_domande.md`;
- `docs/prototype/` (read only after I had formed my view of each decision).

**Binding inputs:**
- ADR-0079 RATIFIED: D2.3, D3 W1-W9, D4, D5, D11, R-Q3-RETURN, R-CORES-DEFAULT.
- ADR-0080 RATIFIED: D3.1, D3.5, D9, D12, D14, D15, and Amends rows 8 and 16.
- ADR-0070 D4; ADR-0072 D9 and Q2b (R0532).
- Francesco's answers: "R0542: Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus."
- R0541's Q5, the ratified pass rules (`releases/R0541_Denise_Core1/R0541_Denise_Core1.md:50`, `:61`).
- Manifest v2.1 §4.4, §6.3-6.5, §7.3, §7.5, §14.2-14.4, §15.6-15.7, §16.2-16.3, §17.3, §17.8.
- `docs/guides/GATE0_RESEARCH_PROTOCOL.md`.
- The code at HEAD.

## What I ran

Nothing in the repository was edited, committed, pushed or tagged. Nothing touched the board. No ROM, ADF or firmware bytes were read or written. Nothing is left running; `git status` was clean before and after.

- **Citation scripts:**
  - `docs/sources/verify_quotes.sh`: **ALL QUOTATIONS PRESENT (139 checks)**.
  - `docs/sources/verify_quotes_gate1.sh`: **ALL QUOTATIONS PRESENT (158 checks)**.
  - I also spot-checked these by hand, and all hold:
    - `main.c:2828`, `:2850`, `:226`;
    - `guest.c:922-927`, `:943`, `:1140`;
    - `am_bus.c:1530-1537` (with no window declared, `win_pers == 0`, every colour word is copied);
    - `CMakeLists.txt:555-557`, `:676/:687/:694` (the `-fno-lto` precedent);
    - `smp_entry.S` (`EVNTEN` cleared at `:102`/`:106`; `MDCR_EL2.TPM|TPMCR` cleared at step 10, `:110-112`; `x26` set at `:178`);
    - `smp_rpi4.c:216-219` (spin-word store, `dc cvac`, `dsb sy`, `sev`).
- **The prototype (P2, P3), reproduced:**
  - Command: `p_g1_proto.sh board` in `/home/francesco/projects/r0542-g2-scratch/` (outside the repository, **deleted afterwards**).
  - `p_g1_w9.out` is **byte-identical** to the recorded one.
  - `p_g1_link.out` is identical except for the HEAD label (`ffc72de9` vs `9e91961e`; the trees of `src include tools` are equal).
- **Codegen check** with the board's flags (`-O3 -mcpu=cortex-a72 -mgeneral-regs-only -mno-outline-atomics`) on three forms of the K cell's publish:
  - `seq++` on an `_Atomic` emits `ldxr`/`stlxr`.
  - ADR-0081 D9.2's form (release, relaxed, release) emits `stlr; str; str; stlr`, with no barrier after the odd store.
  - Boehm's form emits `str; dmb ish; str; str; stlr`. (C1)
- **LFSR** (mask `0x80200003`, seed `0xACE1`), host gcc:
  - the first eight draws reproduce (`2093 4494 2247 4569 1033 3962 3082 2640`);
  - over 10^8 draws: mean 2,348.0, quartiles equal to within 0.1 %, lag-1 correlation **0.126**.
  - The period claim was not rerun; `lfsr.c`/`lfsr.out` record it.

---

## 1. What is genuinely new

1. **C on a secondary core on real hardware for the first time.**
   - The entry is `smp_idle` -> `smp_den_worker`, a descriptor-addressed `ldar`/`ldaxr`/`wfe` loop, with one `bl` into an LTO-linked C call graph.
   - Its rule set W1-W9 is enforced by an instruction scan of the linked ELF, now a fixed list because `am_cores.c` is built `-fno-lto`.
2. **New CPU state: core 1's PMU.** It has never been programmed (F-K). It is programmed and read from core 1 itself, inside a bracket that runs once per replay.
3. **A new cross-core HAL object** (the K cell, under a sequence word) **and new shared HAL words:**
   - `ee`, written by core 1 and read by core 0;
   - `SMP_L_WAKES`, read by core 0 at every field end;
   - core 1's stack, read by core 0 for `stkhw`;
   - `g_den_ctx`, written by core 0 and read by core 1.
4. **The first board execution** of three things: the C11 protocol's exclusive-pair lock, the S-field wake predicate (`b.hi`) and the forced-wait schedule.
5. **An instrument that carries a milestone stop:**
   - the K image's class switch at the field boundary;
   - the field-end read and the counted interval;
   - the validity rules and the `[CK]` grammar.
6. **A new correctness comparison:** `[BF]` against the exporter's F lines, and the comparison rule that picks which `[BF]` lines are determined by the host replay.
7. **One function added to frozen `src/machine`:** `am_cores_worker_step`.

None of these is a variation already resolved in `CPU_MILESTONE_STATE.md` or the later milestones. The closest precedents are R0536 (the barrier worker, `BAR_TAINT`, `smp_bar_boundary`) and R0532's refused HAL bench (Q2b). The design follows R0536 in most places and departs from it where it matters (C2, B1).

## 2. Against the Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism / Historical Fidelity.**
  - `am_cores_worker_step` is a pure refactor of one loop iteration: same loads, same order, same release.
  - The worker's ε = 0 rests on R0541's host proofs (P1 reran them; only mutant 12 of the 28 was rerun, N12) and on sitting (b).
  - Nothing in ADR-0081 changes what the machine publishes.
  - The `quiesce` added at the status print (spec:248) changes *when*, not *what* (§15.7 "observation must not modify execution behavior" holds for output).
  - **No determinism finding.**
- **Architectural Correctness: this is where the release fails, at B1.** The observation wiring of the H, W and K images reaches into the machine from the HAL:
  - `board_cores_*(m)` accessors;
  - `am_bus_cores_quiesce(&m->bus)`;
  - a `disp` other than `&g_fb_sink`;
  - machine reads printed from `ks_on_status`.
  
  That breaks ratified structural pins (ADR-0072 D9 / R18; R16 (g) (ii)), contrary to the ADR's explicit claim that they stand.
- **Performance.**
  - `am_cores.c` `-fno-lto` puts three calls a replay on core 1, and one out-of-line `am_lock_try` per merge on core 0, in every cores image. That includes image C, the future default.
  - The trade is Performance against the enforceability of ADR-0079 D3 W9. W9 is an Architectural Correctness rule (it polices the HAL boundary of C on a secondary), which ranks above Performance, so the choice is consistent with §7.3.
  - The cost is [inferred] negligible and has a trigger (R-CORES-NOLTO). Accepted.
- **Maintainability / Reproducibility.**
  - The rule set is a fixed list.
  - The run sheets and rule scripts are committed with `--selftest`, mutants and second readers.
  - Images are built from a committed tree.
  - Good.

## 3. Boundaries touched

| boundary | touched how | verdict |
|---|---|---|
| **§14.2 Layer Responsibility** | the HAL calls a bus-level function, `am_bus_cores_quiesce(&m->bus)` (spec:248), not a machine API; `board_cores_status_field(m)` and `board_cores_k_field_end(m, …)` read `am_bus_t` fields and Denise's `replayed_serial` directly (spec:245, :287) | **B1** |
| **§14.3 No Leakage** | no platform detail enters `src/machine`: the board's clock, deadline values and PMU stay in the HAL (`am_cores_clock_t` hook); `am_cores_worker_step` is portable C11 | holds |
| **§14.4 HAL boundaries** | first C on a secondary (W1-W9, amended for this worker by ADR-0079); a new HAL instrument unit and a PMU pair under the K option only | holds, subject to C6 (allow-list) and N7 |
| **§15.6 State Ownership** | the K cell has one writer (core 1) and one reader (core 0); `ee` sits "in core 1's own line" beside core-1-private accumulators, contrary to ADR-0079 D2.3 / ADR-0075 D5's spacing (a cell's two lines belong to one (writer, reader) pair) | **C1** |
| **§15.7 State Visibility** | the status-print `quiesce` is observation that waits; it changes no output (ε = 0) and sits in a tainted interval of the K image | holds; record it (C7) |
| **§16.2 Component Isolation** | `src/machine` gains one function with a defined interface; the worker's entry is a defined descriptor | holds |
| **§16.3 No Hidden Coupling** | the stated aim of routing the new machine reads through a new HAL unit is that "R18's table stays as it is" (adr:103, spec:245). That moves observation sites out of the inventory built to make them traceable. R18 (b) and (c) catch it anyway | **B1** |

## 4. Does it need an ADR (§7.5)? Does ADR-0081 exceed ADR-0080 D15?

**A new ADR is needed, and ADR-0081 is the right vehicle (Q1 a).**
- It amends ratified sentences that cannot be built as worded:
  - ADR-0080 D4.4, D12.1, D15.1 and D15.3;
  - ADR-0079 D5.5;
  - and, unlisted, ADR-0070 D4 and ADR-0080 D2.4 and D12.3 (C7).
- It puts new instrument output on a console (ADR-0057 D6.0's class).
- It programs a new CPU state.

**Does it exceed D15?**
- It adds the forced-wait option (Q5 a), `am_cores_worker_step` (Q4 iv) and the substituted readings (Q3 a); each is authorised by an answer.
- It does **not** change ADR-0080's cells, waits, deadlines or `FATAL` semantics.
- **It also does what D15 did not authorise and the ADR does not list.** It amends ADR-0072 D9's and R16 (g)'s pins through its wiring (B1) and re-reads one word of a ratified pass rule ("counted fields", C7).

**R-Q3-RETURN is untouched:** no text of ADR-0081 changes its trigger, owner or alternatives. **The tripwire's meaning and stop are untouched**, except that C2 and C3 bear on the stop's validity and must be fixed to keep it so.

---

## 5. Findings

### BLOCKING

**B1 - The observation wiring of the H, W and K images breaks ratified structural pins (ADR-0072 D9 / R18 (a)-(c); R16 (g) (ii)), contrary to the ADR's explicit claims. The amendments it implies are unlisted, and the project has once taken an equivalent amendment to Francesco, who refused it (R0532 Q2b).**

*The claims:*
- adr:103: "the board reads the new counters through HAL accessor functions in a new unit, not through new `m->` reads inside `guest_run_kickstart`, so R18's table (20 paths, 40 sites) stays as it is"; R16 (a) and (e) "stay as they are".
- adr:176, Alternatives 6: the forwarding sink is "Not taken: it changes a closed-world frozen check".
- A-Q1 (xxxvi): "R16 and R18 left unchanged by design".
- spec:149: "predicted to pass unchanged".

*The evidence:*

1. **R18 (b)** (`tests/check_component_observation.sh:2722-2725`): `m` may be passed bare only to a fixed list:
   - `am_machine_init`, `_reset`, `_step`, `_shutdown`;
   - the two attach calls;
   - `am_machine_present_start` and `_window`;
   - `am_line_attach`, `am_line_watch_*` and `am_machine_line_barriers`.
   
   The spec passes `m` from `guest_run_kickstart` to `am_machine_cores_start` (spec:246), `board_cores_fatal(m)` (spec:247), `board_cores_color00(m, &v)` (spec:248), `board_cores_status_field(m)` (spec:249) and `board_cores_k_field_end(m, …)` (spec:287). Every one is refused by R18 (b).
   
   `&m->bus` into `am_bus_cores_quiesce` is refused by R18 (b)'s `&m->` rule (`:2719-2721`: only `am_cia_port_a_pin` and `am_memory_load_rom`).
2. **R18 (a)**: the `denise.colour[0]` row (`:2661`) changes when the read moves into the accessor. The spec does foresee this (spec:248).
3. **R18 (c)** (`:2728-2731`): "ks_on_status names a machine object" is refused.
   - D7.2 places the `cores:` block "after ` smp=a/3 wk=…` and the WARNINGs … before ` fifo_empty_drains=`" (adr:91).
   - Those fields are printed by `ks_on_status` (`main.c:2004-2019`), which receives no `m`.
   - So the block's machine reads must come either from `ks_on_status`, which R18 (c) forbids, or from a HAL file-scope pointer to the machine. The latter is a hidden reference of exactly the kind R18 (c) and §16.3 exist to exclude.
4. **R16 (g) (ii)** (`:2594`, `:2604`): `main.c` must call `guest_run_kickstart` exactly once **passing `&g_fb_sink`**, and may assign `g_fb_sink` only by `g_fb_sink = am_fb_rpi4_sink(&g_fb);`.
   - spec:145 has `main.c` pass `bh_frame_sink()` as the `disp` argument in H and W. That is refused.
   - So the standalone sink also changes a closed-world frozen check, and Alternatives 6's reason for preferring it is false.
5. **The precedent.** R0532 built a HAL function that took `m` bare (`ks_copy_bench`).
   - The same checks refused it: R15 (b), R17, **R18 (b)** and R19 (3).
   - The record calls admitting it "an amendment of four ratified structural pins … each of which exists to keep the HAL out of the model's buffers" (`docs/adr/0072-presentation-detached.md:299`).
   - Francesco answered **no** (`:373`, Q2b).
   - ADR-0081 proposes the same pattern (a HAL unit reading `am_bus_t` words and Denise's private `replayed_serial`/`colour[0]` through `m`) without naming the precedent, the pins or the amendment.
6. **The Gate 0 record** had the fact half-read. F-E (`g0:102-104`) read R18 (a) only, and said the new reads would make "each amended table row … amended where it lives". Gate 1 turned that into "unchanged". Neither read R18 (b), R18 (c) or R16 (g) (a Family-A gap, section 7).

*Why it is BLOCKING and not a Gate 3 condition:*
- Where the instrument reads the machine is the architecture of the observation path (§14.2, §16.3).
- Every way out changes a ratified text or a ratified rule ADR-0081 claims to keep. Each needs to be in the Amends table and in A-Q1, or the design must avoid it:
  - amending ADR-0072 D9's R18 (b)/(c);
  - adding class (I) rows to R18 (a);
  - amending R16 (g) (ii);
  - a second `src/machine` entry for the `quiesce`, which changes D1.3's "one function".
- Gate 3 "amending a row only where the run shows it" (adr:103, spec:149) would amend these ratified pins without a ratification, which is the defect.

*What Gate 1 must decide and list (options, not a prescription):*
- **(a) Keep R18's design.**
  - Read the counters in `guest_run_kickstart` as class (I) instrument reads (new R18 (a) rows, amended where they live, as an annotation of ADR-0072 D9).
  - Print the `cores:` block there, which moves it **before** ` pmu=`/`on_status` and changes D7.2's position and the grammar.
  - Add `am_machine_cores_start` and the quiesce entry to R18 (b)'s machine-facing list.
- **(b) Admit a HAL instrument reader.** Put `board_cores.c`, with a fixed list of paths, to Francesco as an amendment of ADR-0072 D9 (R18 (b), (c)), citing R0532 Q2b explicitly.
- **For `[BF]`, either:**
  - amend R16 (g) (ii) to admit the H/W image's hashing sink (listed); or
  - fold the frame hash into the existing `am_fb_rpi4` sink under the H option. Then there is no new sink object, R16 (a)/(e)/(g) are untouched, and H also draws; with no window declared, the full row still carries the window's colour words at the same offsets.
- **For the status-print drain:** decide between a machine-level entry (a second `src/machine` function, amending D1.3 and A-Q1 (i)) and the bus call from the HAL (listed against §14.2).
- Whatever is chosen, run `check_component_observation.sh` (R16, R17, R18) against a scratch copy of the wiring at Gate 1. Gate 0's and Gate 1's own prototypes show how cheap that is.

### CONDITIONS (to be met in the revision, before A-Q1 goes to Francesco)

**C1 - The K cell's sequence word is mis-ordered on the writer side, and its literal form breaks W9 rule 7. `ee` and the private accumulators have no stated placement.**
- *The ordering.* adr:111 and spec:283 say the odd `seq` store is a release store followed by relaxed field stores.
  - A release store orders only *earlier* accesses, so the later field stores may become visible before it.
  - A reader can then see new fields with the old even `seq` on both reads, and accept a torn snapshot silently.
  - Observed codegen: `stlr; str; str; stlr`, with no barrier after the odd store.
  - The correct writer is the odd store, then `atomic_thread_fence(memory_order_release)` (`dmb ish`), then the fields, then the even store with release. The reader side in spec:283 (acquire, copy, acquire fence, reload) is right.
- *W9 rule 7.* spec:283's "`seq++`" on an `_Atomic` compiles to `ldxr`/`stlxr` (observed). That is an exclusive pair in the K range and in the whole image, which W9 rule 7 forbids (adr:63). Specify single-writer load-plus-store, no read-modify-write, for `seq` and for `ee`.
- *Placement.* D9.3 puts `ee` "in core 1's own line" (adr:112), beside data only core 1 touches. ADR-0079 D2.3 and ADR-0075 D5 require every cross-core cell to be two 64-byte lines, 128-aligned, both belonging to one (writer, reader) pair. Give `ee` its own cell, or put it inside the K cell's published set, and state that core 1's private accumulators are 128-aligned and shared with nothing core 0 writes.
- *After a torn read* (spec:283), say what `prev` becomes for the next window. If it is left unchanged, the next window's histogram difference spans two windows; if it is overwritten, it is garbage. Specify one rule and print it.
- *Retry exhaustion* (8 retries -> `snap=torn`) is reported, not silent. Once the ordering is fixed, the retry rule is sound.

**C2 - The taint rule as specified counts the print's own interval. That contradicts the ADR, ADR-0079 D5.2 and R0536's code.**
- spec:287: "the interval is counted only if it was 0 at its start".
- The status print is not in the FIELD branch. It happens at any step boundary (`guest.c:1116-1237`), so it falls *inside* an interval, and that interval had `taint == 0` at its start.
- R0536 tests the taint at the field end, before the decrement (`smp_bar.c:527`, `:537-538`; the print sets it at `:585`). That voids "the print's own and the 31 after it" (`smp_bar.c:57`), which is what adr:123 says.
- The print interval carries the status line's UART time on core 0. Counting it inflates that class's `T`: a false stop in P, a skewed `T_S` in S.
- **Fix:**
  - test at the read that ends the interval, before the decrement;
  - state that **every** accumulator (n, lines, cyc, ticks, histogram, events, waits, lag, wk, ee) sums counted intervals only;
  - add a host unit test of `board_cores_k_field_end`/`_k_status` on synthetic reads, with mutants: the print interval counted; lines summed over all intervals; the first interval counted; the class attributed after the switch rather than before.
- **Also:** ADR-0079 D5.2 voids a field with "**no print** inside it", and only the status print sets the taint here. Either set the taint on any UART output (a TX byte counter compared at each read) or state the narrowing as a reading.

**C3 - The forced-wait pair's ratified validity clause "`ww` > 0" holds in every cores capture, given R0541's counter.**
- `cores_spin` increments `ww` at **entry**, before the test that returns without spinning (`am_bus.c:1712`).
- `fqw` and `mw` count only real waits (`:1726`), and `ww_t` accrues only when the wait spun (`:1758`).
- R0541's Gate 4 recorded "`ww` equal to the F-line count on all six Oracle runs" (`g0:71`).
- So "a pair that never waited is INVALID" (adr:140, spec:168) is carried by `fqw > 0` alone. The wrap wait's actual waiting is not shown, though the ratified intent was that "`fq` and `ww` run thousands of times".
- This bears on a ratified pass rule, so it must go to Francesco explicitly, not be settled silently either way:
  - read the clause as `wwt > 0` (or `wait_spun[WRAP] > 0`); or
  - keep it literal with the disclosure, and record `wwt` as a reading.
- Recommended: ask it as A-Q2, with that recommendation.

**C4 - The ratified pooled-p95 flag cannot be computed from the specified capture.**
- ADR-0079 D5.6 (ratified): "p95 is taken **pooled over the P fields of the windows 185-200 of one boot**".
- spec:301 has the rule script print it. But the `[CK]` P line carries only `tmed tp95 tmax` per window (spec:225), and a pooled p95 cannot be derived from four per-window p95s.
- Add the data, for example a per-boot pooled P-class histogram over the windows labelled 185-200, printed once at `t = 200` with its own check, or compact per-window P histograms. Declare it before any capture.

**C5 - `pend` and `lag` underflow in S fields.**
- spec:287 and adr:91 define `pend = pub - replayed_serial`.
- In a K image's S field `pub` is stale while `replayed_serial` advances (adr:39), so the unsigned difference wraps to about 2^64.
- Every S-class `lag` sum/max and every S-field `cores:` status block would print garbage, and this is one of Q3 (a)'s ratified substitute readings.
- Define it as `pub > replayed ? pub - replayed : 0`, or P-only, and add the case to the grammar checker's mutants.

**C6 - W9 rule 4's fixed allow-list omits the wrappers' own helpers.**
- D3.1 says W3's allow-list "names the wrapper's own functions" (adr:46).
- But rule 4's fixed set (adr:60, spec:93) names none: `k_accumulate`, `k_publish`, `k_ee_inc` (spec:263-267), `lfsr_next`, `cntpct` (spec:116).
- If LTO keeps any of them out of line, the check fails closed.
- Either declare them `static inline __attribute__((always_inline))` and say so, or add them to the list, under rule 1's PMU clause (none may name a PMU register).

**C7 - Amend and annotate classification, and unlisted re-readings of ratified text.**
- **ADR-0070 D4 is amended, not annotated.**
  - Amends row 10 (adr:207) says "annotates", while D8's title says "amends ADR-0070 D4" (adr:98) and ADR-0080's own Amends row 8 says "R0542 amends".
  - D4's buffer rule ("The reserve is kept for `[BH]` and `[BK]` lines … about 16 KB, well under 64 KiB", `docs/adr/0070-board-hash-against-host-run.md:123`) changes once `[BF]` uses the reserve (adr:101).
  - Recompute that bound and D4's bandwidth line (`:113`, "about 4.5 KB/s") with `[BF]`: about 50 B per line, at most one a step, so a few KB/s at R0522's 50 fields/s.
- **ADR-0080 D2.4** names the board options "so nothing is invented later". A third option and four refusals amend that closed list (row 6 says "annotates (extends)"). The substance is Q5 (a); the label should be "amends".
- **"Counted fields" -> "counted intervals."**
  - D14 restates "at least 80 counted fields of each class" (adr:146), while declaration 1 says "80 counted intervals" (adr:150).
  - On *Capricorn One* the two coincide one to one: one FIELD-branch read per field, and no step closes two fields (peak 229 lines). So this is not a change to the ratified rule in substance. Amends row 17 (adr:214) files it as an annotation.
  - State it in D14 as an explicit reading of the ratified rule, with the one-to-one argument, and correct the Italian page, which says the pass rules are reported "parola per parola" (it:40) and "minimo 80 intervalli" (it:34) without saying the word changed.
- **ADR-0080 D12.3** says the assembly "must be the same four-instruction loop (a structural check)". The ADR-0081 loop adds the `ldar` of `replayed_serial` and the `SMP_L_WAKES` increment (adr:37). Add D12.3 to Amends row 2.
- **ADR-0080 D3.5 (2)** ("read behind a drain") is implemented as the `quiesce` wait with no delivery, called from the HAL (spec:248). That is a second call site of ADR-0080 D9's `quiesce`, so `FATAL … wait=quiesce` now has two meanings. List it (annotation of D3.5 and D9) and let the `FATAL` checker or the stage say which site fired.

**C8 - Bring a host end-to-end test of `[BF]`'s grain and ordinals before sitting (b).**
- The only test that the board's `[BF] n` lines up with the exporter's F line `n` is the sitting itself:
  - spec:150 compares hashing routines on synthetic rows;
  - spec:162's golden capture is the exporter's output passed through the board's emitter.
- By reading, the alignment holds: both attach their sinks after `am_machine_reset` and before the first step (`guest.c:878-916`, `refexport.c:431-439`), and the board tests the flag after every `am_machine_step` (`guest.c:943`).
- But a false FAIL in (b) restores the lift, blocks the merge and costs Francesco a sitting.
- **Require a host test** that:
  - drives the machine as the board's stage does (attach order, the step loop, the flag test after each step, the board's `[BF]` routine);
  - runs on the serial and the cores host schedules, over at least the first few hundred fields of *State of the Art*, including lines whose `frame_lines` is not 312 or 313;
  - compares with the exporter's F lines by step 6's logic.

### NOTES

- **N1 "Every `[BF]`".** The ratified rule says "every `[BF]` equals the host's frame hash". Step 6 compares those preceding the last valid `[BH]` (adr:104). The trailing ones are not determined by the host script. State this as the reading, and print the count of uncompared trailing lines.
- **N2 Refusal gaps.** Two combinations nobody sits are not refused, against R0535's rule "a combination nobody sits is not offered":
  - `AMINDS_LAYOUT` other than `default` with `CORES` (the `pin` layout's link script does not know the new units);
  - `AMINDS_VSYNC_ALIGN` with `CORES_K` (a deferred flip on core 0 in the instrument image).
  
  Refuse them, or state why not.
- **N3 The shutdown check's wording.** The spec's own failure path after a refused `am_machine_cores_start` calls `am_machine_shutdown` (spec:246). The literal check "no `am_machine_shutdown` between `am_machine_cores_start` and the stage's returns" (spec:247, :305) would flag it. Word the check as "after a successful start".
- **N4 Routing.**
  - `FATAL cores-class` is an instrument stop, not R-Q3-RETURN; say so.
  - A fault on core 1's first PMU access would appear as `FATAL cores-stall` at the first record. Name that reading (R-PMU-CORE1) for the hand-off, which still goes to Francesco.
- **N5 The LFSR.**
  - It is marginally uniform, which meets the ratified "uniform in [0, 2^17)". Consecutive draws are correlated (lag-1 0.126, measured); record it.
  - The 27.91 cycles a tick assumes 1.507 GHz. At 1.5 GHz the span is about 130,450 cycles, still inside [0, 2^17).
  - The W pace is about 25 ms a field (replay plus mean delay of about 80 µs a line), so 3,100 `[BH]` lines take about 80 s, inside 205 s.
  - Name the verdict for fewer than 3,000 fields at 205 s: by the ratified rule it is a FAIL, not merely "a finding about the pace" (adr:155).
- **N6** If H keeps a hashing-only sink, the run sheet must tell Francesco the screen stays blank in sitting (b). (This depends on B1.)
- **N7** spec:89 places "the PMU's MMIO block" inside `0xFC000000-0xFFFFFFFF` without a source (§6.4). ADR-0079 W9 (5) names "the HAL headers' own constants". Cite the constant, or say that no HAL header defines a PMU MMIO base.
- **N8** `board_hash.c` is compiled into the default `hash` image, one of the eight compared with `cmp`. State that `bh_frame_sink` and `bh_frame_emit` are under the cores guard; the `cmp` is the judge, but the text should say it.
- **N9** `test_den_worker_asm` (spec:64) runs only a neutral wrapper body. Also run the K body (with the PMU pair stubbed) and the FW body, so that their loops meet T-FA/T-LIVE-quick before the board.
- **N10** "Cumulative since boot" (adr:91) should read "since `am_machine_cores_start`" (`am_bus.c:1789-1790` zeroes them).
- **N11** The Delta rule reads "at or above 54,000 ticks" (spec:295) where the ratified text says "above Delta / 100". This is one tick stricter and conservative.
- **N12 What Gate 3 must run in full that the prototype did not:**
  - `cores_mutants` in full (28; only mutant 12 was rerun);
  - rule 7 over byte, half and pair forms;
  - rule 7 on a ROM-bearing image and on all of C, H, W and K (P3 was a ROM-less image, and its awk matched `ldaxr|ldxr|stxr|stlxr` only).
- **N13** `pthread_cancel` of a thread asleep in the assembly's `wfe` is not cancellation-safe by design. Prefer spec:64's own fallback (fixed rounds, then a process exit, as R0536's litmus did) as the primary form.
- **N14** The `ee` corroboration of `b.hi` is sound: with `EVNTEN` cleared (`smp_entry.S:102`, `:106`), core 1 wakes in an S field only on a monitor clear or `sev`.

## 6. The eight points the task asked me to attack

1. **ADR-0081 decides nothing ADR-0079/0080 decided** - except the unlisted items:
   - B1: ADR-0072 D9 and R16 (g) through the wiring;
   - C7: ADR-0070 D4's reserve, the closed list of ADR-0080 D2.4, ADR-0080 D12.3, D3.5 (2) and D9's `quiesce`, and the re-reading of "counted fields".
   
   The 62 A-Q1 items cover every D. The amendment/addition split is wrong for ADR-0070 D4 and ADR-0080 D2.4 (C7). The pattern every earlier Gate 2 found holds here too.
2. **The two departures.**
   - (a) **The probe narrowing is sound.** The stop reads core 0's `PMCCNTR` and the four ratified validity rules; none uses core 1's PMU. The worst-replay reading (the board half of ADR-0079 (7)) is in `CNTPCT` ticks and independent of the probe. A fifth validity condition would be an addition to a ratified rule. The narrowing departs only from a Gate 0 *proposal*, which was never ratified.
   - (b) **The interval meets "at least 80 counted fields"** on *Capricorn One*, one to one, so it does not change the ratified rule in substance. It must be stated as a reading and labelled so (C7). It needs nothing from Francesco beyond A-Q1, once disclosed.
3. **The `[BF]` pairing rule is sound.**
   - A `[BF]` appended before `[BH] n-1` follows a step that ran entirely before the boundary at which `[BH] n-1` was appended. Every event that could affect that step's rows was applied, and its `[BI]` appended, before the step, so it is in the script.
   - A wrapping step's post-wrap rows are covered by the same argument, and by ADR-0080 D7.4 they are in the closing F line on both sides.
   - `[BK]`-free by construction (`[BH] n-1` vouches no `[BK]`).
   - The check word is right (ADR-0070 D4's damage rule).
   - The no-window rule is right (`am_bus.c:1530`).
   - The standalone sink and the R16/R18 claims are wrong (B1).
4. **The tripwire's validity.**
   - The index `watch.fields mod 16` is `bus.fields_closed mod 16` (`am_machine.c:1489-1505`), literally ADR-0079 D5.3's "machine's field number".
   - The boundary order (switch, `on_field`, read) charges the P -> S drain to P, as ratified.
   - The pacing wait inside `on_field` is zero in a valid window (`late == fields`).
   - The seqlock can accept torn data silently as written (C1).
   - The no-`wfe` structural check plus the 1e-3 cross-check is the ratified double policing. The cross-check is sound (rho is cycles per tick; any un-counted core-0 cycles in P lower rho_P).
   - **The stop can be falsely tripped** by the taint off-by-one (C2), but not passed vacuously by anything I found:
     - prints, the drain and the instrument all add to core 0, never subtract;
     - a non-switching K image reads `T_S` in P and fails;
     - a mis-scaled `PMCCNTR` (`PMCR.D`) would pass both classes and is caught only by the recorded `T_S` check, which is ratified as a finding. It is not a stop; that is ADR-0079's choice, and I note it, not change it.
5. **The worker on core 1.**
   - **The entry and `b.hi` are right:**
     - in P-only images `!=` and `>` coincide;
     - before `am_machine_cores_start`, `pub == 0 < replayed_serial`, so `b.hi` also keeps core 1 asleep during the serial part of the boot;
     - the lost-wake argument holds.
   - **The descriptor's ordering is right:**
     - it is filled by core 0 before `smp_release_core`'s `dsb sy; sev` (`smp_rpi4.c:216-219`);
     - core 1 reads it only after `smp_joined` (MMU and caches on, coherent);
     - `c->den`, `pool` and `pool_n` are first dereferenced only after `pub > replayed`, which is published by `am_bus_cores_start`'s release store (`am_bus.c:1793-1795`).
   - **W2 and W9** cannot be defeated by LTO or `-fno-lto`:
     - the scan sees instructions, not edges;
     - `am_cores.c` out of LTO cannot be inlined into the wrapper;
     - `am_denise.c` keeps an external `am_denise_replay` for the non-LTO caller;
     - veneers or ICF aliases would fail closed;
     - the K additions need C1 and C6.
   - **The exclusive-pair whole-image rule** reproduces on the neutral images; the K image's publish must not use a read-modify-write (C1).
   - **`am_cores_worker_step` preserves R0541's proofs by construction**, as P1 shows. The full mutant set must be rerun (N12).
6. **Default images.**
   - The byte-identity claim is credible: there is no `__LINE__` in `src/hal/rpi4`, and the edits are under the options.
   - It needs N8 stated, and the `cmp` judges it.
   - **The eleven refusals** cover ADR-0080's seven plus four; there are two gaps (N2).
   - **The size assertion:** 5,060,736 holds for every cores image, since `AM_CORES_SWITCH` adds no member (`am_bus.h:826`, prototypes only). P2 linked with it.
   - **The hash-lift merge rule** matches ADR-0079 D4 and Q2 S-1.
7. **Pass rules.**
   - spec:166 and spec:299 quote ADR-0080 D14 verbatim.
   - The declarations (3,100 `[BH]` lines or 205 s, the bins, 1e-3, 8 retries) are made before any capture.
   - Three defects bear on the rules themselves: `ww > 0` (C3), the pooled p95 (C4) and the "fields"/"intervals" wording (C7).
8. **§6.4.**
   - Both scripts pass, and the spot checks hold.
   - One uncited claim (N7).
   - The ADR's prose claims about R16 and R18 are refuted by reading (B1).

## 7. The Gate 0 record against the two families

- **Family A (completeness).** The search table is shown and has dispositions, and the not-read list gives reasons. But it is incomplete on the place that matters:
  - `check_component_observation.sh` is listed as read for R16 and R18, yet only R16 (a)/(e) and R18 (a) are dispositioned (`g0:45-46`, `g0:102-104`).
  - R16 (g) (ii), R18 (b) and R18 (c) apply directly to the wiring and are absent.
  - So is the on-topic precedent of R0532 Q2b (ADR-0072 `:299`, `:373`).
  
  This is an A-ii finding: an on-topic node consulted without disposition.
- **Family B (weighting).**
  - The table weighs five conflicts correctly.
  - It misses one pair of statements that should have been set against each other: the ratified "`fqw` > 0 and `ww` > 0 … a pair that never waited is INVALID" against R0541's counter, whose `ww` counts every wrap. The record quotes that counter fact itself (`g0:71`). This is a B-ii miss (C3).
  - Not weighing R0532 Q2b's resolution also falls under B-iv (a recorded resolution must be reopened explicitly, not silently inherited).

## 8. What goes back, and to which Gate

- **To Gate 1 (ADR-0081 revision 2 and the specification):**
  - B1: decide the observation wiring, list every pin it amends, and name R0532 Q2b;
  - C1-C8, and the notes the revision chooses to take.
- **Nothing returns to Gate 0.** The scope (Q2 S-1), the answers Q1-Q6 and the escalation stand.
- **A new question for Francesco** belongs with A-Q1: C3, and B1's choice if it amends ADR-0072 D9.

---

## Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)

**One BLOCKING finding (B1):** the H/W/K observation wiring contradicts ratified structural pins, while ADR-0081 asserts they are unchanged:
- R18 (a), (b) and (c) of ADR-0072 D9;
- R16 (g) (ii).

The amendments it implies are unlisted, and an equivalent amendment was refused by Francesco at R0532 Q2b.

**Before attempt 2:** ADR-0081 revision 2 and the specification must:
- decide where and how the instruments read the machine and how H's sink is wired, either keeping those pins (and saying how) or listing each amendment in the Amends table and A-Q1 with the precedent named;
- meet C1-C8.

Everything else is sound in kind:
- the step function;
- the entry and `b.hi`;
- the descriptor's ordering;
- W9 as a fixed list (with C1 and C6);
- the `[BF]` pairing rule;
- the probe narrowing;
- the interval as the counted unit (with its wording, C7);
- the forced-wait design;
- the merge plan;
- R-Q3-RETURN and the tripwire's meaning, untouched.

**Gate 3 may remain on Opus as recorded.** Attempt 2 can be limited to B1, C1-C8 and a check for new defects.
