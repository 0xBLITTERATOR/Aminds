# R0537 — Line Profile: specification (Gate 1), revision 2

## Revision 2 — what changed, per condition

Revision 2 applies the eight conditions and the minor notes of the blind Gate 2, attempt 1 (**PASS WITH CONDITIONS**, no BLOCKING defect; `docs/gate2_blind_review_1.md`), together with `docs/adr_0076.md` revision 2, whose table says the same from the ADR's side. Revision 1 is in git history (`40e68e50`). Nothing here is ratified.

| condition | what changed in this specification | where |
|---|---|---|
| **C1** | the K-LP grammar checker **re-implements R0536's rules** (as R0536's re-implemented R0535's) with ` lp:` allowed after ` bar:`; "includes" and "must satisfy all three" are gone; the status tail rule is `W1* W2* (BARF LPF \| BARV LPV)`; **LT9's goldens are the proof** | §3.1, LT9 |
| **C2** | LP13's caller set re-derived from the real K-LP ELF: outside `smp_lprof.c`'s own functions, `bus_den_process*` (den), `bus_pa_through*` and `kernel_main` (span); `lp_on_line`, `lp_on_frame`, `smp_lprof_calibrate` are **not** callers (the compiler inlines the span functions inside that unit); a tail `b` is a call; the `mov w0` kind check scans back past instructions that do not write `w0`; §4.2 item 3 corrected; `docs/prototype/lp13_probe.py` runs the rule on a scratch build, with two negative controls | LP13, §4.2 items 3 and 10 |
| **C3** | the cadence is the measured one (46.0 steps a line; **4.52 Paula spans a line**; the drain **≈ 1.44 a line**; ≈ 15–16 serialising reads; **κ ≈ 0.85–1.0 % of the line, ≈ 0.011 on the bar [inferred]**); the sitting prints the true counts; the host harness scripts the measured cadence (and `-DSHAPE=1` produces §3.2's example) | §0.6, §0.8, §3.2, LT1, §4.2 items 5 and 10 |
| **C4** | §8 names the same set as the ADR's Amends list: ADR-0075 **D1.3** and **D9** (annotated, 5a and 5b), D10, D11.2; "ADR-0075 D1/D7.1" is gone | §8 |
| **C5** | the header listing cites what carries the rule that the model never reads a hardware counter itself (E-PROF's header; ADR-0066 A1.D8; Manifest §14.4, §15.7), not ADR-0008; the patch is regenerated (one comment line; the file keeps its 51 lines, the patch its 554 added lines) | §0.10, §2.2 |
| **C6** | the "interval they fall in" attribution convention is in the departures table (row 0.16) | §0.16 |
| **C7** | LT11: **`n` equals the barriers and `ro` = 1**; the profile's per-class equality with R0536's `lines` holds only when `ro` = 0 | §4.2 item 6, LT11, L4 |
| **C8** | L4's `pr` edge is defined at the window's two edges by counting the unpaired lines explicitly: `u = Σn − pr`, `ro − 1 ≤ u ≤ ro + 1`; LT3 gains the edge case | §4.1, LT3, L4 |
| minor | Y3 compares inside K-LP's own `bar:` data (`xsv/lines + C`), not with R0536's two figures; the unit/live counts stay 13 rules, 48 + 13 = 61 mutants | §6.6, §6.5 |

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), Francesco's Q2 answer of 2026-10-10 ("Q2 sì": ADR-0076, Gates 1–5 on Sonnet, a blind Gate 2 on Sonnet) and Gate Model Policy rules 11 and 13 (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`). Settings read, not assumed: the invoking brief names the model; `/home/francesco/projects/Aminds/.claude/settings.json` holds a `permissions` block and no model pin; `~/.claude/settings.json` holds `modelSettings` for Opus only and no `model`, `fallbackModel` or `effortLevel` key. No `/model` change was requested or made. No fallback was observed.

**Status.** The implementable specification of release R0537, written at Gate 1 of *SMP Substrate*'s fifth release on `main` at `d30f9237` (revision 2, after the blind Gate 2 attempt 1, on `17868778`), **to be read with `docs/adr_0076.md`** (PROPOSED, release-local; not ratified: Gate 3 starts only after the blind Gate 2 and Francesco's ratification, Manifest §6.3; where this text and the ratified ADR disagree, the ADR wins, Manifest §11.1). The Release Document outranks this text (§11.1) and carries Francesco's answers of 2026-10-10 to Gate 0's Q1–Q5, which are decisions on Gate 0's questions and **not** a ratification of this text or of the ADR. **No `src/`, `include/`, `tests/`, `tools/`, CMake or `docs/adr/` file in the repository was edited by Gate 1.** The listings in §2 are normative. What Gate 1 built to check them, in a scratch tree outside the repository, is `docs/prototype/gate1_scratch.patch` (7 files, 554 added lines, no removed line, `git apply --check` clean on `main` at `d30f9237` and again at `17868778`, regenerated in revision 2 for one comment line, C5), with the host harnesses `docs/prototype/host_lprof.c` and `docs/prototype/det_proto.c` (non-normative evidence, §4.2).

Citations: **ADR §n / Dn** = `docs/adr_0076.md`; **G0 §n** = `docs/gate0_research.md`; **R0536 SPEC** = `releases/R0536_Barrier_Instrument/specs/barrier_instrument.md`; **ADR-0075** = `docs/adr/0075-cross-core-barrier-instrument.md` (ratified). Grades as in the ADR: **[read]**, **[inferred]**, **[hypothesis]**, **[prototype]** (observed in Gate 1's scratch build or on the aarch64 host, not on the board).

## Contents

0. Where this specification differs from Gate 0's design, and why
1. What is being built, and the invariants it must keep
2. The code change (files; the model header and the sites; the HAL unit; the hunks in existing files; CMake; other edits)
3. The output (grammar; a shape example; the boot)
4. When something goes wrong; what Gate 1 built and measured
5. Host-side validation (OFF identity; the structural check LP1–LP13; the unit and live tests; mutants; the existing checks; no machine-visible change)
6. The board sitting (images, card, preconditions, steps, the pass rule L1–L7, predictions, what each outcome means)
7. What R0538 takes from the captures; acceptance
8. The defect classes of R0535's and R0536's blind reviews, and where this draft closes each
9. Out of scope

---

## 0. Where this specification differs from Gate 0's design, and why

Gate 0 (`docs/gate0_research.md` §3–§6) is a research record and its design a proposal; Gate 1 built the proposal in a scratch tree and measured it. **Every row is a departure Gate 2 should read.**

| # | Gate 0 said | This specification | Why |
|---|---|---|---|
| 0.1 | `H_N^model` (`on_field`/`on_boundary`) stamped in `guest.c` and "HAL-side stamps, reported separately for the record" (G0 §3.2, `docs/gate0_research.md:91`) | **not stamped**; it stays in `B` | the callbacks run once per line, so a stamp pair costs ≈ 80 cycles a line of ISB-bracketed reads (R0536 `cal`, `docs/gate4_board_sitting.md` §4) for a figure that is no input to `G` (`B` is the bus process's whole line, model steps included, because they stay on core 0: Manifest §17.3 as G0 §2 quotes it). Two more sites in `guest.c` would also be two more things for `check_kbd_reset.sh`-style text checks to read. Register row R-LPROF-HMODEL |
| 0.2 | the `e` histograms "for the four groupings", per class (G0 §3.3) | **for the OFF classes A and B pooled**; the ON classes keep their sums | R0538's formula takes `B` from the OFF classes (the ON classes' `B` contains the shadow's `X`, so using it would count `X` twice: G0 §6.2); the ON-minus-OFF difference needs only sums (prediction Y3). A histogram per class would be four times the print volume on a wire that carries ≈ 69 kB per 6 s window (G0 §3.3) |
| 0.3 | 320 bins of 128 cycles over `[−8,192, +32,768)` | **192 bins over `[−8,192, +16,384)`**, an underflow bin and an overflow bin each with a count and an exact sum | the stall `max(0, e + x − C)` is exactly 0 for `e < −x`, so for `x ≤ 8,192` the underflow bin contributes exactly 0 (measured `x_d` max 4,350 cycles, ADR-0075 Gate 4 §9); for `e ≥ 16,384` and `x − C > −16,384` it is exactly `e + x − C`, so the overflow bin's count and sum give its contribution exactly. Only the 192 bins inside carry the ± 64-cycle bin-width error; 320 bins would print 128 more mostly-empty entries |
| 0.4 | marginals of `B` and `D` "log-linear" | **linear, 2,048-cycle bins over `[0, 131,072)`**, 64 bins and an overflow bin | `B` and `D` are 10⁴–10⁵ cycles (the line is 116,012 cycles on average, ADR-0075 Gate 4 §5.3); a linear grid of 64 resolves them to under 2 % and needs no log code. Recorded, not judged |
| 0.5 | `B_N` "derived" | **`B` is formed at the next replay, from the interval and the calibration** (D4 of the ADR), and the pairing `(D_{N−1}, B_N)` is formed there too | `B_N` is the interval ending at replay `N`, and `D_{N−1}` is the previous replay's bracket, so the pair exists only when replay `N` ends; the end stamp is read first and the arithmetic runs after it (§2.5) so that the arithmetic is outside every bracket |
| 0.6 | `P_N` = the `am_paula_process` calls made for record `N` | **`P` is the sum of the spans around `am_paula_process` and the sample push, in every call of `bus_pa_through`**, attributed to the interval it falls in | `bus_pa_through` is called from two places (the line's close, `am_bus.c:1269`, and `am_bus_paula_sync`, `am_bus.c:1623`, which runs at each step end); stamping the loop body counts both, and the total per line is the same as the unit's work. **Measured on the host: 4.52 Paula spans a line** (46.0 steps a line; the profile counted 211,365 spans over 46,800 lines, `docs/prototype/det_proto.c`, *Kickstart 1.3*, 150 fields) — revision 1 said "about two"; the sitting prints the true `np` [measured on the host; the board's is printed] |
| 0.7 | `R_N` = the presentation sinks' callbacks (`on_line`, `on_frame`, `on_sample`) | **the display sink's `on_line` and `on_frame` only**; the audio `on_sample` is not stamped and lands in `B` | `on_sample` is called ≈ 3.5 times a line (ADR-0072 D5: 3.547 samples per delivered row) and costs less than the stamp pair that would time it (R0536 `cal` 80 cycles); stamping it would measure the stamp. Register row R-LPROF-AUDIO |
| 0.8 | the profile's own cost "≤ 0.35 % of `cpl`, ≤ 0.004 on the bar" (G0 §4.4 and §9 Q5, `docs/gate0_research.md:155,256`) | **estimated 0.85–1.0 % of the line and ≈ 0.011 on the bar** (revision 1: 0.4–0.6 % and ≤ 0.007), from the stamps counted with the **measured cadence**: one D pair, 4.52 Paula spans, about one presentation span and **≈ 1.44 drain spans a line** (46.0 steps a line ÷ `DRAIN_EVERY` = 32 steps; revision 1 took "1/32 of a drain span"), i.e. ≈ 8 bracket pairs and ≈ 15–16 serialising reads a line, at R0536's measured 80 cycles per ISB-bracketed pair (≈ 640 cycles) plus the accumulation and the merge | G0's figure counted 4–6 reads a line; the span count is higher by a factor of about 3. The calibration (D6) measures the unit costs and the sitting prints the counts; this is an estimate [inferred], and Q5 (a) — calibrate and subtract — does not depend on it |
| 0.9 | "their `.text` should be identical, to be shown by hash of the text segment" (G0 §5.1, `docs/gate0_research.md:170`) | **falsified by the prototype**: the `.text` sizes are equal (633,592 bytes) but the bytes are not (6 bytes differ between the *Capricorn One* and *State of the Art* kernels, 214 between *Workbench 1.3* and *State of the Art*); with address operands masked the disassembly is identical [prototype, §4.2 item 7]. The criterion is the masked disassembly, and nothing is compared across kernels | the diskette name is a string in `.rodata` (`src/hal/rpi4/CMakeLists.txt:362-371`); a different length moves later strings, and the code's `adrp`/`add` operands move with them. R-LAYOUT-LOTTERY is not engaged: no figure of one kernel is used for another |
| 0.10 | G0 §4.2 and §7 attribute the "model declares, platform provides" shape to ADR-0008 | **corrected**: the sentence is in `include/aminds/am_engine_profile.h` (its comment cites ADR-0008 under "THE CYCLE SOURCE IS THE PLATFORM'S", `include/aminds/am_engine_profile.h:52-54`), and the decision that kept E-PROF as a named exception is ADR-0066 A1.D8 and Decision Q4 (`docs/adr/0066-denise-process.md:325,432`) | ADR-0008 (`docs/adr/0008-bare-metal-bootstrap-hal-boundary.md`) is the HAL directory boundary; it does not mention an instrument. The ADR cites the right sources, and **the header comment of §2.2 now cites what carries the rule that the model never reads a hardware counter itself** — `include/aminds/am_engine_profile.h:52-54`, ADR-0066 A1.D8, Manifest §14.4 (`:1667,1676`) and §15.7 (`:1855-1859`) — instead of ADR-0008 (blind Gate 2, C5) |
| 0.11 | R-BAR-PAULA "closes: the profile gets the used length at the bus (`am_bus.c:1614` already reads it)" (G0 §8, `docs/gate0_research.md:232`) | **Paula's used length is not recorded**; R-BAR-PAULA stays decided (ADR-0075 A-Q2 (a)); question A-Q2 of the ADR puts the alternative | to pass `rec->pa_n` to a stamp is a second naming of a Paula word in `am_bus.c`; `tests/check_component_observation.sh` R15 (f) pins `pa_n@am_bus.c:bus_pa_through` at exactly 1 (`:1349-1361`), and amending a ratified check is Francesco's. The record's Paula tail is ≤ 232 bytes at capacity (ADR-0075 D12.4), at most 3.6 % of the 6,448 bytes before it; R-BAR-RECSIZE closes with Denise's exact used sizes `n` and `n_words` and says so |
| 0.12 | "`rec->n_words` is not named there today, so whether `check_component_observation.sh` accepts the new name is a Gate 1 check" (G0 §3.2, `docs/gate0_research.md:94`) | **checked: accepted** — the call sites name `rec` only; the members are read in the macro's expansion in `am_line_profile.h`; `check_component_observation.sh` passes on am_bus.c unedited [prototype]. LP1 pins the macro text, so the names are not hidden | the answer to G0's open point |
| 0.13 | the closure check L3 within a "proposed 0.5 %" (G0 §5.3) | **0.2 %** | the expected edge error is a few cycles a field in 36,000,000 (§6.5 L3's derivation), so 0.2 % is still far above it and corresponds to about one line in 500, which a bookkeeping defect would exceed |
| 0.14 | at least 8 valid windows a boot, "widened to all windows from t ≥ 30 s, Gate 1 to fix" (G0 §5.3 L5, `docs/gate0_research.md:182`) | **at least 20 of the windows with `t ≥ 30 s`** (31 windows for a capture to `t=180s`, 36 to `t=205s`) | 65 % of the windows, as R0536's 8 of 12 was 67 %; below it the sitting is repeated, not argued |
| 0.15 | the `[LP]` histograms "chunked across successive boundaries" (G0 §4.5, `docs/gate0_research.md:161`) | **printed in one burst after the status line**, inside the voided fields | the print blocks the machine until the tail fits the 4,096-byte ring; the 32 voided fields are 0.64 s of machine time (≥ 0.77 s of wall), longer than 4 kB takes to leave at 115,200 baud (0.36 s). No chunking across boundaries, which would put a UART write inside counted fields |
| 0.16 | R "attributed to the lines the step closed (equal share)" (G0 §3.2, `docs/gate0_research.md:89`) | **a span is attributed to the interval it falls in** (the time between replay `N−1`'s end read and replay `N`'s begin read): `P`, `R`, `H` of that interval are paired with `D_{N−1}` (ADR D4). A drain span is one `drain(drain_ctx);` call, a presentation span one sink callback | the HAL wrapper and the drain site do not know which lines a step closed, and need not: the sums are exact, and the pairing is where the real schedule would put the work beside line `N`. The cost is lumpiness: a presentation or drain span lands whole in one interval, so `e³` and `e⁴` carry it line by line, not as an average. Disclosed limit (e), register row R-LPROF-ATTRIB (blind Gate 2, C6) |

## 1. What is being built, and the invariants it must keep

When `AMINDS_LINE_PROFILE` is ON (default OFF; needs `AMINDS_SMP_BARRIER`), the Kickstart bench image K-BAR gains (A) four stamp sites inside two functions of `src/machine/am_bus.c`, the **named, expiring exception E-LPROF** (ADR D2), (B) a HAL unit `smp_lprof.c` that takes the stamps, pairs them, accumulates per field and per window, calibrates its own cost at boot and prints, (C) two HAL span sites (the display sink's wrapper and `drain()`), and (D) the output of §3. **Nothing the machine computes changes.**

**Invariants** (each is checked, §5):

- **J1 — nothing shipped changes.** OFF: `kernel8.img` and `.elf` of plain, Kickstart bench, K-SMP, K-SMP-FAULT **and K-BAR** are byte-identical to the base's, K-BAR to R0536's frozen sitting image `509263cd…20a00`; `am_bus.c` compiled with the project's flags without `-flto` is byte-identical to the base's; its preprocessed token stream is equal (§4.2 item 1, §5.1).
- **J2 — the model's footprint is two files and seven added lines.** `include/aminds/am_line_profile.h` (new) and `src/machine/am_bus.c` (+7 lines, no removed line): one include with its two comment lines, and four macro invocations (LP6).
- **J3 — a stamp reads four members of a closed record by value and writes nothing the model reads.** The four prototypes take scalars only; there is no pointer parameter, so no model object can be written through them (LP1). What a stamp reads never reaches the machine, a hash or a control decision.
- **J4 — the end read comes first and the begin read last.** What lies between two reads is the bracketed code and the calibrated edges; all arithmetic runs after the end read (LP9).
- **J5 — core 0 only.** The workers, the barrier cells and R0536's worker are untouched; no new shared line; no new core-to-core mechanism.
- **J6 — the profile's own cost is measured, printed and subtracted by R0538** (Q5 (a)): `[LP] cal` carries it; nothing is subtracted on the board from `cpl`.
- **J7 — the profile is voided exactly where R0536 voids.** A field's lines enter the window iff R0536's own counted rule holds for that field; one condition, not two copies (§2.6).
- **J8 — the output is complete or says why not.** `[LP] void reason=bar` and ` lp=void` when Part B is off; every count (`ro`, `pr`, `neg`, `bad`) is printed.
- **J9 — the new HAL unit names no machine type.** Its two `aminds/` includes are the stamp header (no machine type) and the display sink's header (function-pointer types); neither is R0536's J8 broken for `smp_bar.*`, which stays as it was.
- **J10 — the exception expires structurally.** The macros are empty without `AM_LINE_PROFILE`; both defines exist only in the option's block; the HAL unit is named only there; no CMake target, tool or shipped image has the macros on (LP4).

---

## 2. The code change

### 2.1 Files

| file | change | note |
|---|---|---|
| `include/aminds/am_line_profile.h` | **new**, 51 lines | the model's stamp header: four macros, empty unless `AM_LINE_PROFILE`; the four functions the platform provides (§2.2) |
| `src/machine/am_bus.c` | **+7 lines, none removed** | one include with two comment lines and four macro invocations: **the exception E-LPROF** (§2.3) |
| `src/hal/rpi4/smp_lprof.h` | **new**, 41 lines | the HAL side's constants and five entries (§2.4) |
| `src/hal/rpi4/smp_lprof.c` | **new**, 385 lines | stamps, pairing, merge, calibration, console (§2.5); compiled `-fno-lto` |
| `src/hal/rpi4/smp_bar.c` | **+28 lines, none removed**, all in `#ifdef AMINDS_LINE_PROFILE` | R0536's file, which exists only in K-BAR images (§2.6) |
| `src/hal/rpi4/guest.c` | **+15 lines, none removed**, all in `#ifdef AMINDS_LINE_PROFILE` | the display wrapper, the drain span, the after-status call (§2.6) |
| `src/hal/rpi4/CMakeLists.txt` | **+27 lines**, the option, its refusal, the banner token, the source (§2.7) | additions only |
| `CMakeLists.txt` (root), `tools/check_rpi4_driver_syntax.sh` | additions (§2.8) | the new tests in `verify`; the syntax pass of the new unit |
| `tests/check_line_profile.sh` | **new** | the structural check LP1–LP13 (§5.2) |
| `tests/check_smp_barrier.sh`, `tests/check_component_observation.sh` | **amended** (§2.8, ADR Amends 6–7) | five existing assertions that the profile makes false by design |
| `releases/R0537_Line_Profile/tests/host/`, `.../tests/target/` | **new** | the unit and live tests, the grammar checker, the sitting rule, the captures |

`boot.S`, `mmu.*`, `link.ld`, `uart0.*`, `config.txt`, `smp_layout.h`, `smp_bar.h`, `smp_bar_worker.S`, `smp_entry.S`, `smp_rpi4.*`, `am_pmu_rpi4.*`, `main.c`, every other file under `src/machine/` and `include/aminds/`, and `reference/` are **not edited**. (`main.c` is not edited: the status field is printed from `smp_bar_status_field()`, which `main.c` already calls; the window's `t=` reaches the after-status call from `guest.c`'s own status block.)

### 2.2 `include/aminds/am_line_profile.h` (normative listing)

```c
/*
 * am_line_profile.h - Research instrument (Roadmap Sec 6), R0537 (ADR-0076): the per-line profile's two stamp sites.
 *
 * WHY IT EXISTS. R0538's go/no-go needs, per line, what the bus process's line costs beside what Denise's replay and Paula's
 * output process cost (the critical path T_N = B_N + X_N + C + max(0, Y_{N-1} + x_d - (B_N + C)); R-BAR-JOINT). Both processes
 * are called by the bus INSIDE am_machine_step (bus_den_process, bus_pa_through in am_bus.c), so no statement outside the model
 * runs between two lines of a step. These macros are the two places where a stamp can be taken: around Denise's replay of a closed
 * record and around Paula's process of a record. The named, expiring exception is E-LPROF (ADR-0076 D2); its shape is E-PROF's.
 *
 * OFF BY DEFAULT, BYTE-IDENTICAL WHEN OFF. Unless AM_LINE_PROFILE is defined every macro below expands to nothing and no symbol
 * declared here is referenced: am_bus.c compiles to exactly the object it compiled to before this header existed (the proof is
 * ADR-0076 D2.4 and tests/check_line_profile.sh). Only the research image (-DAMINDS_LINE_PROFILE=ON, which needs R0536's
 * AMINDS_SMP_BARRIER) defines it. It is NOT a release mechanism and introduces no machine behaviour.
 *
 * WHAT A STAMP MAY DO. The functions below are provided by the platform (src/hal/rpi4/smp_lprof.c), which reads the core's cycle
 * counter and writes memory the HAL owns. They READ four members of the CLOSED record by value (reset_only, n, n_words, serial) and
 * write nothing the model reads; their results never reach the machine, a hash or a control decision. The model never reads a
 * hardware counter itself (am_engine_profile.h; ADR-0066 A1.D8; Manifest Sec 14.4, 15.7): "model declares, platform provides".
 *
 * No trailing semicolon at the use site (E-PROF's convention): the macros expand to whitespace when the instrument is off.
 */
#ifndef AMINDS_AM_LINE_PROFILE_H
#define AMINDS_AM_LINE_PROFILE_H

#include <stdint.h>

#ifdef AM_LINE_PROFILE

/* the span kind of Paula's output process; the HAL's own kinds (presentation, drain) follow it in smp_lprof.h and are tied to this one there */
#define AM_LPROF_SPAN_PAULA 0u

void am_lprof_den_begin(void);
void am_lprof_den_end(unsigned reset_only, unsigned n, unsigned n_words, uint64_t serial);
void am_lprof_span_begin(unsigned kind);
void am_lprof_span_end(unsigned kind);

#define AM_LPROF_DEN_BEGIN()       am_lprof_den_begin();
#define AM_LPROF_DEN_END(rec)      am_lprof_den_end((unsigned)(rec)->reset_only, (unsigned)(rec)->n, (unsigned)(rec)->n_words, (uint64_t)(rec)->serial);
#define AM_LPROF_PAULA_BEGIN()     am_lprof_span_begin(AM_LPROF_SPAN_PAULA);
#define AM_LPROF_PAULA_END()       am_lprof_span_end(AM_LPROF_SPAN_PAULA);

#else

#define AM_LPROF_DEN_BEGIN()
#define AM_LPROF_DEN_END(rec)
#define AM_LPROF_PAULA_BEGIN()
#define AM_LPROF_PAULA_END()

#endif /* AM_LINE_PROFILE */

#endif /* AMINDS_AM_LINE_PROFILE_H */
```

The four functions are the **only** interface between the model and the profile. `am_lprof_den_end` reads, in its macro's expansion, `reset_only`, `n`, `n_words` and `serial` of the closed record it was handed (`include/aminds/am_denise.h:40-49`); none of the four prototypes has a pointer parameter (rule LP1), so nothing the model owns can be written through them.

### 2.3 `src/machine/am_bus.c` (normative hunks; unified diff against `d30f9237`)

```diff
index 7470d4b7..3279106e 100644
--- a/src/machine/am_bus.c
+++ b/src/machine/am_bus.c
@@ -19,6 +19,9 @@ static void bus_pa_through(am_bus_t *bus, uint64_t last, int deliver);
  * defined (the build-rpi4-pmu research build only), leaving this
  * translation unit byte-identical. See that header. */
 #include "aminds/am_engine_profile.h"
+/* R0537 (ADR-0076), the named exception E-LPROF: the line profile's two stamp sites (bus_den_process, bus_pa_through) expand to
+ * nothing unless AM_LINE_PROFILE is defined (the research image only), leaving this translation unit byte-identical. See that header. */
+#include "aminds/am_line_profile.h"
 
 /*
  * One granted word bus cycle is four 68000 clock periods (research
@@ -1217,8 +1220,10 @@ static int bus_rec_reset_at_last_clock(const am_den_record_t *rec)
 
 static void bus_den_process(am_bus_t *bus, const am_den_record_t *rec)
 {
+    AM_LPROF_DEN_BEGIN()
     if (rec->reset_only) am_denise_process_reset_only(bus->denise, rec);
     else (void)am_denise_replay(bus->denise, rec);
+    AM_LPROF_DEN_END(rec)
     /* ADR-0066 A1.D4 (3): the one read of Denise's latched flag, at the hand-off; a full ring at the
      * replay is raised through the existing capacity channel (the R-DN1 pattern) */
     if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;
@@ -1611,8 +1616,10 @@ static void bus_pa_through(am_bus_t *bus, uint64_t last, int deliver)
             bus->chipset->den_record_overflow = 1u;
             return;
         }
+        AM_LPROF_PAULA_BEGIN()
         st = am_paula_process(p, rec, rec->pa_n, am_paula_ring_free(p, bus->paula_ring_r));
         if (deliver) am_bus_deliver_samples(bus);
+        AM_LPROF_PAULA_END()
         if (st != AM_OK || p->cursor.serial == s) return;   /* the ring is full, or the open prefix is done */
     }
 }
```

Why exactly here. `bus_den_process` (`src/machine/am_bus.c:1218-1224` on `main`) is the **one** caller of `am_denise_replay` and of `am_denise_process_reset_only` (G0 §2); the bracket is around its `if`/`else` and before the one read of Denise's latched flag, so the flag read is outside it. `bus_pa_through` (`:1598-1618`) is the one caller of `am_paula_process` (`:1614`); the bracket holds the process and the sample delivery that follows it and precedes the statement `if (st != AM_OK || p->cursor.serial == s) return;`, so **no return lies inside a bracket** (a return inside would leave a begin without an end). Under `-flto` the compiler inlines `am_denise_replay` into `bus_den_process` and `am_paula_process` into `bus_pa_through`, and the brackets enclose the inlined bodies [prototype: `objdump` of the K-LP ELF shows `bus_den_process.lto_priv.0` calling `am_lprof_den_begin`/`am_lprof_den_end` once each, and `bus_pa_through.lto_priv.0` one `am_lprof_span_begin` and its `am_lprof_span_end` on each path out, two as `bl` and one as a tail `b`]. This is the property the HAL-only route (G0 §4.3) could not keep.

### 2.4 `src/hal/rpi4/smp_lprof.h` (normative listing)

```c
/*
 * smp_lprof.h -- R0537 (ADR-0076). The line profile's HAL side: the stamp functions the model's E-LPROF sites call, the field
 * merge, the calibration and the console output. Only with AMINDS_LINE_PROFILE (which needs AMINDS_SMP_BARRIER).
 * Includes <stdint.h>, aminds/am_line_profile.h (the model's stamp declarations: no machine type) and the display sink's header.
 */
#ifndef AMINDS_HAL_RPI4_SMP_LPROF_H
#define AMINDS_HAL_RPI4_SMP_LPROF_H

#include <stdint.h>
#include "aminds/am_line_profile.h"
#include "aminds/am_display_sink.h"

/* the span kinds: Paula's is the model header's (the bus stamps it); the other two are the HAL's own */
#define LP_SPAN_PAULA   0u
#define LP_SPAN_PRES    1u       /* the display sink's callbacks (on_line, on_frame), timed by the wrapper */
#define LP_SPAN_DRAIN   2u       /* guest.c's drain(drain_ctx) */
#define LP_NSPAN        3u
_Static_assert(LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA, "the model header's span kind and the HAL's are one number");

/* the schedule classes of smp_bar.c (BAR_CLS_A, B, K1, K3): A and B are the OFF classes the e-histograms pool */
#define LP_NCLS         4u
#define LP_OFF_CLASSES  2u

/* e = Y(N-1) - B(N), 128-cycle bins over [-8192, +16384): 192 bins, an underflow and an overflow bin with count and sum */
#define LP_E_LO         8192     /* the lower edge is -LP_E_LO */
#define LP_E_SH         7
#define LP_E_NB         192u
#define LP_M_SH         11       /* the marginals of B and D: 2048-cycle bins over [0, 131072): 64 bins and an overflow bin */
#define LP_M_NB         64u
#define LP_NG           4u       /* the nested groupings g1 = D, g2 = D+P, g3 = D+P+R, g4 = D+P+R+H */
#define LP_CAL_N        4096u
_Static_assert(((LP_E_NB << LP_E_SH) - LP_E_LO) == 16384u, "e range: [-8192, +16384)");
_Static_assert((LP_M_NB << LP_M_SH) == 131072u, "marginal range: [0, 131072)");

void smp_lprof_calibrate(int bar_on);                      /* smp_bar.c, at the end of smp_bar_part_a: the [LP] boot lines */
void smp_lprof_field(unsigned cls, unsigned counted);      /* smp_bar.c, at every FIELD boundary: merge or void the field's lines */
void smp_lprof_status_field(void);                         /* smp_bar.c, in smp_bar_status_field: " lp: ..." */
void smp_lprof_after_status(uint64_t secs);                /* guest.c, after the status line's newline: the [LP] lines, then the window's reset */
const am_display_sink_t *smp_lprof_wrap_display(const am_display_sink_t *d);   /* guest.c, before the sink is attached */

#endif
```

### 2.5 `src/hal/rpi4/smp_lprof.c` (normative listing)

How to read it. **One interval** is the time between the end read of replay `N−1` and the begin read of replay `N`. Inside it the HAL and the bus take *spans* (`am_lprof_span_begin/end`: Paula's, the display sink's, the drain's); at replay `N`'s end the profile forms, for the previous line `N−1` and this interval: `D_{N−1}` (kept from the previous call), `P`, `R`, `H` (the span sums), the interval `I`, and `B_N = I − P − R − H − d_out − n·s_out` (every term raw except the two calibrated costs of the profile's own code that lie inside the interval, ADR D6). Then `e¹ = D_{N−1} − B_N`, `e² = e¹ + P_c`, `e³ = e² + R_c`, `e⁴ = e³ + H_c`, with `P_c = P − np·s_in` and so on (the in-bracket cost of each span removed). The five `e` and `B`/`D` marginals go into the field's *pending* set; at the field boundary `smp_lprof_field` merges or drops the pending set by R0536's counted rule. The listing is the prototype's file byte for byte (checked, §4.2 item 2).

```c
/*
 * smp_lprof.c -- R0537 (ADR-0076; specs/line_profile.md 2.3). The line profile, core 0 only. Compiled -fno-lto (as smp_bar.c is) so
 * that tests/check_line_profile.sh reads real machine code. Only with AMINDS_LINE_PROFILE.
 *
 * The model's two stamp sites (src/machine/am_bus.c, the exception E-LPROF) call am_lprof_den_begin/_end around Denise's replay and
 * am_lprof_span_begin/_end around Paula's process; the HAL calls the span functions around the display sink's callbacks and
 * around drain(). Between the replays of two consecutive lines is one INTERVAL; the quantities of ADR-0076 D4 are taken from it.
 */
#include <stdint.h>
#include <stddef.h>
#include "uart0.h"
#include "am_pmu_rpi4.h"
#include "smp_lprof.h"

#ifndef LP_HOST_SEAM
static inline uint64_t lp_cyc(void) { return am_pmu_rpi4_cycles_sync(); }
#endif

typedef struct { uint64_t n, i, d, p, r, h, np, nr, nh; } lp_cs_t;                 /* per class: lines, interval, D', P', R', H', span pairs */
typedef struct { uint64_t sn, snw, mxn, mxnw, ro, pr, neg; } lp_xs_t;              /* pooled: record sizes, reset-only, paired, negative B */
typedef struct {
    uint32_t e[LP_NG][LP_E_NB];
    uint32_t eu_n[LP_NG], eo_n[LP_NG];
    uint64_t eu_s[LP_NG], eo_s[LP_NG];                                              /* the underflow bin's sum of |e|, the overflow bin's sum of e */
    uint32_t mb[LP_M_NB + 1u], md[LP_M_NB + 1u];
} lp_hist_t;
typedef struct { lp_cs_t cs; lp_xs_t xs; lp_hist_t h; } lp_pend_t;                  /* one field's lines, class not yet known */
typedef struct { lp_cs_t cs[LP_NCLS]; lp_xs_t xs; lp_hist_t h; } lp_win_t;          /* the window: histograms of the OFF classes pooled */

static struct {
    int      on;
    int64_t  d_in, d_out, s_in, s_out;                  /* the calibration (zero while calibrating) */
    uint64_t tb, te_prev, serial_prev;                  /* the stamps: the begin read, the previous replay's end read and serial */
    int64_t  d_prev;                                    /* the previous line's calibrated D */
    unsigned have_te, have_d, open_d, bad;
    uint64_t t_span[LP_NSPAN], sp_acc[LP_NSPAN], sp_n[LP_NSPAN];
    unsigned open_s[LP_NSPAN];
    uint64_t last_d;                                    /* the raw D' of the last line (the calibration reads it) */
    uint64_t cal_merge, cal_dtot, cal_stot, cal_dmin, cal_dmax, cal_smin, cal_smax;
    int64_t  cal_din_mean, cal_sin_mean;
    const am_display_sink_t *orig;
} g_lp;
static lp_pend_t g_pend;
static lp_win_t  g_win;
static am_display_sink_t g_lp_disp;

/* ---- the stamps ---------------------------------------------------------------------------------------------------- */
/* The begin stamp is the LAST thing its function does and the end stamp the FIRST: what lies between the two reads is the call, the
 * bracketed code, and the two calls' edges, which the calibration measures empty (d_in, s_in). Everything else - the pairing, the
 * sums, the histograms - runs after the end read and so lands in the next interval, where the calibration (d_out, s_out) takes it. */
void am_lprof_den_begin(void)
{
    if (!g_lp.on) { return; }
    if (g_lp.open_d) { g_lp.bad++; }
    g_lp.open_d = 1u;
    g_lp.tb = lp_cyc();
}

static unsigned lp_ebin(int64_t e)                      /* 0 .. LP_E_NB-1 inside the range; LP_E_NB = overflow, LP_E_NB+1 = underflow */
{
    if (e < -(int64_t)LP_E_LO) { return LP_E_NB + 1u; }
    if (e >= (int64_t)((LP_E_NB << LP_E_SH)) - (int64_t)LP_E_LO) { return LP_E_NB; }
    return (unsigned)((e + (int64_t)LP_E_LO) >> LP_E_SH);
}

static unsigned lp_mbin(int64_t v)
{
    if (v < 0) { return 0u; }
    return (v >> LP_M_SH) < (int64_t)LP_M_NB ? (unsigned)(v >> LP_M_SH) : LP_M_NB;
}

static void lp_e_add(lp_hist_t *h, unsigned g, int64_t e)
{
    const unsigned b = lp_ebin(e);

    if (b == LP_E_NB + 1u)      { h->eu_n[g]++; h->eu_s[g] += (uint64_t)(-e); }
    else if (b == LP_E_NB)      { h->eo_n[g]++; h->eo_s[g] += (uint64_t)e; }
    else                        { h->e[g][b]++; }
}

static void lp_line(uint64_t te, unsigned reset_only, unsigned n, unsigned nw, uint64_t serial)
{
    lp_pend_t *const q = &g_pend;
    const uint64_t d_raw = te - g_lp.tb;
    unsigned k;

    g_lp.last_d = d_raw;
    if (!g_lp.open_d) { g_lp.bad++; }
    g_lp.open_d = 0u;
    for (k = 0u; k < LP_NSPAN; k++) {
        if (g_lp.open_s[k]) { g_lp.bad++; }
    }
    if (reset_only) {                                   /* not a line: the replay did not run; the next pairing is void */
        q->xs.ro++;
        g_lp.have_d = 0u;
    } else {
        const int64_t dc = (int64_t)d_raw - g_lp.d_in;

        q->cs.n++;
        q->cs.d += d_raw;
        q->xs.sn += n;
        q->xs.snw += nw;
        if (n > q->xs.mxn) { q->xs.mxn = n; }
        if (nw > q->xs.mxnw) { q->xs.mxnw = nw; }
        q->h.md[lp_mbin(dc)]++;
        if (g_lp.have_te) {
            const uint64_t iv = g_lp.tb - g_lp.te_prev;
            const uint64_t np = g_lp.sp_n[LP_SPAN_PAULA], nr = g_lp.sp_n[LP_SPAN_PRES], nh = g_lp.sp_n[LP_SPAN_DRAIN];
            const uint64_t pr = g_lp.sp_acc[LP_SPAN_PAULA], rr = g_lp.sp_acc[LP_SPAN_PRES], hr = g_lp.sp_acc[LP_SPAN_DRAIN];
            const int64_t bc = (int64_t)iv - (int64_t)(pr + rr + hr) - g_lp.d_out - (int64_t)(np + nr + nh) * g_lp.s_out;

            q->cs.i += iv; q->cs.p += pr; q->cs.r += rr; q->cs.h += hr; q->cs.np += np; q->cs.nr += nr; q->cs.nh += nh;
            q->h.mb[lp_mbin(bc)]++;
            if (bc < 0) { q->xs.neg++; }
            if (g_lp.have_d && serial == g_lp.serial_prev + 1u) {
                const int64_t e1 = g_lp.d_prev - bc;
                const int64_t e2 = e1 + (int64_t)pr - (int64_t)np * g_lp.s_in;
                const int64_t e3 = e2 + (int64_t)rr - (int64_t)nr * g_lp.s_in;
                const int64_t e4 = e3 + (int64_t)hr - (int64_t)nh * g_lp.s_in;

                lp_e_add(&q->h, 0u, e1); lp_e_add(&q->h, 1u, e2); lp_e_add(&q->h, 2u, e3); lp_e_add(&q->h, 3u, e4);
                q->xs.pr++;
            }
        }
        g_lp.d_prev = dc;
        g_lp.have_d = 1u;
        g_lp.serial_prev = serial;
    }
    for (k = 0u; k < LP_NSPAN; k++) { g_lp.sp_acc[k] = 0u; g_lp.sp_n[k] = 0u; }
    g_lp.te_prev = te;
    g_lp.have_te = 1u;
}

void am_lprof_den_end(unsigned reset_only, unsigned n, unsigned n_words, uint64_t serial)
{
    const uint64_t te = lp_cyc();

    if (!g_lp.on) { return; }
    lp_line(te, reset_only, n, n_words, serial);
}

void am_lprof_span_begin(unsigned kind)
{
    if (!g_lp.on) { return; }
    if (kind >= LP_NSPAN) { g_lp.bad++; return; }
    if (g_lp.open_s[kind]) { g_lp.bad++; }
    g_lp.open_s[kind] = 1u;
    g_lp.t_span[kind] = lp_cyc();
}

void am_lprof_span_end(unsigned kind)
{
    const uint64_t t = lp_cyc();

    if (!g_lp.on) { return; }
    if (kind >= LP_NSPAN || !g_lp.open_s[kind]) { g_lp.bad++; return; }
    g_lp.open_s[kind] = 0u;
    g_lp.sp_acc[kind] += t - g_lp.t_span[kind];
    g_lp.sp_n[kind]++;
}

/* ---- the field merge ----------------------------------------------------------------------------------------------- */
static void lp_cs_add(lp_cs_t *a, const lp_cs_t *b)
{
    a->n += b->n; a->i += b->i; a->d += b->d; a->p += b->p; a->r += b->r; a->h += b->h;
    a->np += b->np; a->nr += b->nr; a->nh += b->nh;
}

static void lp_zero_pend(void) { __builtin_memset(&g_pend, 0, sizeof g_pend); }
static void lp_zero_win(void) { __builtin_memset(&g_win, 0, sizeof g_win); }

/* A field's lines go into the window of their class if the field is counted (smp_bar.c's own rule: `counted`), and are dropped if not;
 * the pending set is always emptied. The e and marginal histograms are the OFF classes' (A, B); the ON classes' sums are kept. */
void smp_lprof_field(unsigned cls, unsigned counted)
{
    if (counted && cls < LP_NCLS) {
        lp_xs_t *const x = &g_win.xs;
        unsigned g, i;

        lp_cs_add(&g_win.cs[cls], &g_pend.cs);
        x->sn += g_pend.xs.sn; x->snw += g_pend.xs.snw; x->ro += g_pend.xs.ro; x->pr += g_pend.xs.pr; x->neg += g_pend.xs.neg;
        if (g_pend.xs.mxn > x->mxn) { x->mxn = g_pend.xs.mxn; }
        if (g_pend.xs.mxnw > x->mxnw) { x->mxnw = g_pend.xs.mxnw; }
        if (cls < LP_OFF_CLASSES) {
            for (g = 0u; g < LP_NG; g++) {
                for (i = 0u; i < LP_E_NB; i++) { g_win.h.e[g][i] += g_pend.h.e[g][i]; }
                g_win.h.eu_n[g] += g_pend.h.eu_n[g]; g_win.h.eo_n[g] += g_pend.h.eo_n[g];
                g_win.h.eu_s[g] += g_pend.h.eu_s[g]; g_win.h.eo_s[g] += g_pend.h.eo_s[g];
            }
            for (i = 0u; i <= LP_M_NB; i++) { g_win.h.mb[i] += g_pend.h.mb[i]; g_win.h.md[i] += g_pend.h.md[i]; }
        }
    }
    lp_zero_pend();
}

/* ---- formatting ---------------------------------------------------------------------------------------------------- */
static void lp_put_dec(uint64_t v)
{
    char b[21];
    unsigned i = sizeof b - 1u;

    b[i] = '\0';
    do { b[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);
    uart0_puts(&b[i]);
}

static void lp_put_kv(const char *k, uint64_t v) { uart0_puts(k); lp_put_dec(v); }

static void lp_put_cs(const char *tag, const lp_cs_t *c)
{
    uart0_puts(tag);
    lp_put_dec(c->n);  uart0_puts("/"); lp_put_dec(c->i);  uart0_puts("/"); lp_put_dec(c->d);  uart0_puts("/");
    lp_put_dec(c->p);  uart0_puts("/"); lp_put_dec(c->r);  uart0_puts("/"); lp_put_dec(c->h);  uart0_puts("/");
    lp_put_dec(c->np); uart0_puts("/"); lp_put_dec(c->nr); uart0_puts("/"); lp_put_dec(c->nh);
}

void smp_lprof_status_field(void)
{
    if (!g_lp.on) {
        uart0_puts(" lp=void");
        return;
    }
    lp_put_cs(" lp: A=", &g_win.cs[0]);
    lp_put_cs(" B=", &g_win.cs[1]);
    lp_put_cs(" 1=", &g_win.cs[2]);
    lp_put_cs(" 3=", &g_win.cs[3]);
    uart0_puts(" rec="); lp_put_dec(g_win.xs.sn); uart0_puts("/"); lp_put_dec(g_win.xs.snw);
    uart0_puts("/"); lp_put_dec(g_win.xs.mxn); uart0_puts("/"); lp_put_dec(g_win.xs.mxnw);
    lp_put_kv(" ro=", g_win.xs.ro);
    lp_put_kv(" pr=", g_win.xs.pr);
    lp_put_kv(" neg=", g_win.xs.neg);
    lp_put_kv(" bad=", g_lp.bad);
}

static void lp_put_bins(const uint32_t *b, unsigned nb)    /* the non-zero bins, ascending: index:count, comma-separated */
{
    unsigned i, first = 1u;

    uart0_puts(" b=");
    for (i = 0u; i < nb; i++) {
        if (b[i] != 0u) {
            if (!first) { uart0_puts(","); }
            lp_put_dec(i); uart0_puts(":"); lp_put_dec(b[i]);
            first = 0u;
        }
    }
    if (first) { uart0_puts("-"); }
}

void smp_lprof_after_status(uint64_t secs)
{
    unsigned g;
    uint64_t total;
    unsigned i;
    static const char k_e[LP_NG][4] = { "e1", "e2", "e3", "e4" };

    if (!g_lp.on) {
        return;
    }
    for (g = 0u; g < LP_NG; g++) {
        total = (uint64_t)g_win.h.eu_n[g] + g_win.h.eo_n[g];
        for (i = 0u; i < LP_E_NB; i++) { total += g_win.h.e[g][i]; }
        uart0_puts("[LP] t="); lp_put_dec(secs); uart0_puts("s "); uart0_puts(k_e[g]);
        lp_put_kv(" n=", total);
        uart0_puts(" u="); lp_put_dec(g_win.h.eu_n[g]); uart0_puts("/"); lp_put_dec(g_win.h.eu_s[g]);
        uart0_puts(" o="); lp_put_dec(g_win.h.eo_n[g]); uart0_puts("/"); lp_put_dec(g_win.h.eo_s[g]);
        lp_put_bins(g_win.h.e[g], LP_E_NB);
        uart0_puts("\n");
    }
    for (g = 0u; g < 2u; g++) {
        const uint32_t *const m = g == 0u ? g_win.h.mb : g_win.h.md;

        total = 0u;
        for (i = 0u; i <= LP_M_NB; i++) { total += m[i]; }
        uart0_puts("[LP] t="); lp_put_dec(secs); uart0_puts(g == 0u ? "s mb" : "s md");
        lp_put_kv(" n=", total);
        lp_put_kv(" o=", m[LP_M_NB]);
        lp_put_bins(m, LP_M_NB);
        uart0_puts("\n");
    }
    lp_zero_win();
}

/* ---- the display sink's wrapper: the presentation span (R) ---------------------------------------------------------- */
static void lp_on_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx;
    am_lprof_span_begin(LP_SPAN_PRES);
    g_lp.orig->on_line(g_lp.orig->ctx, line);
    am_lprof_span_end(LP_SPAN_PRES);
}

static void lp_on_frame(void *ctx)
{
    (void)ctx;
    am_lprof_span_begin(LP_SPAN_PRES);
    g_lp.orig->on_frame(g_lp.orig->ctx);
    am_lprof_span_end(LP_SPAN_PRES);
}

const am_display_sink_t *smp_lprof_wrap_display(const am_display_sink_t *d)
{
    if (d == NULL || !g_lp.on) {
        return d;
    }
    g_lp.orig = d;
    g_lp_disp.on_line = (d->on_line != NULL) ? lp_on_line : NULL;
    g_lp_disp.on_frame = (d->on_frame != NULL) ? lp_on_frame : NULL;
    g_lp_disp.ctx = NULL;
    return &g_lp_disp;
}

/* ---- the calibration (Francesco's Q5 (a)): the profile's own cost, measured on the board before the machine exists ---------- */
static void lp_reset_state(void)
{
    unsigned k;

    g_lp.have_te = g_lp.have_d = g_lp.open_d = 0u;
    for (k = 0u; k < LP_NSPAN; k++) { g_lp.open_s[k] = 0u; g_lp.sp_acc[k] = 0u; g_lp.sp_n[k] = 0u; }
    lp_zero_pend();
    lp_zero_win();
}

void smp_lprof_calibrate(int bar_on)
{
    uint64_t t0, t1, a0, v, dsum = 0u, ssum = 0u;
    uint64_t dmin = ~0ull, dmax = 0u, smin = ~0ull, smax = 0u;
    unsigned i;

    if (!bar_on) {
        uart0_puts("[LP] void reason=bar\n");
        return;
    }
    g_lp.d_in = g_lp.d_out = g_lp.s_in = g_lp.s_out = 0;
    g_lp.bad = 0u;
    lp_reset_state();
    g_lp.on = 1;                                                      /* the stamps run from here, calibrated at the end */
    t0 = lp_cyc();                                                    /* the pair, back to back: its whole cost */
    for (i = 0u; i < LP_CAL_N; i++) { am_lprof_den_begin(); am_lprof_den_end(0u, 0u, 0u, (uint64_t)i + 1u); }
    t1 = lp_cyc();
    g_lp.cal_dtot = (t1 - t0) / LP_CAL_N;
    for (i = 0u; i < LP_CAL_N; i++) {                                  /* the same pair, its inside part: what lies between the two reads */
        am_lprof_den_begin(); am_lprof_den_end(0u, 0u, 0u, (uint64_t)i + 1u + LP_CAL_N);
        v = g_lp.last_d; dsum += v;
        if (v < dmin) { dmin = v; }
        if (v > dmax) { dmax = v; }
    }
    t0 = lp_cyc();
    for (i = 0u; i < LP_CAL_N; i++) { am_lprof_span_begin(LP_SPAN_PAULA); am_lprof_span_end(LP_SPAN_PAULA); }
    t1 = lp_cyc();
    g_lp.cal_stot = (t1 - t0) / LP_CAL_N;
    for (i = 0u; i < LP_CAL_N; i++) {
        a0 = g_lp.sp_acc[LP_SPAN_PAULA];
        am_lprof_span_begin(LP_SPAN_PAULA); am_lprof_span_end(LP_SPAN_PAULA);
        v = g_lp.sp_acc[LP_SPAN_PAULA] - a0; ssum += v;
        if (v < smin) { smin = v; }
        if (v > smax) { smax = v; }
    }
    t0 = lp_cyc();
    for (i = 0u; i < 64u; i++) { smp_lprof_field(0u, 1u); }
    t1 = lp_cyc();
    g_lp.cal_merge = (t1 - t0) / 64u;
    g_lp.cal_dmin = dmin; g_lp.cal_dmax = dmax; g_lp.cal_smin = smin; g_lp.cal_smax = smax;
    g_lp.cal_din_mean = (int64_t)(dsum / LP_CAL_N);
    g_lp.cal_sin_mean = (int64_t)(ssum / LP_CAL_N);
    g_lp.d_in = g_lp.cal_din_mean;
    g_lp.d_out = (int64_t)g_lp.cal_dtot > g_lp.d_in ? (int64_t)g_lp.cal_dtot - g_lp.d_in : 0;
    g_lp.s_in = g_lp.cal_sin_mean;
    g_lp.s_out = (int64_t)g_lp.cal_stot > g_lp.s_in ? (int64_t)g_lp.cal_stot - g_lp.s_in : 0;
    lp_reset_state();
    g_lp.bad = 0u;
    uart0_puts("[LP] cal");
    lp_put_kv(" n=", LP_CAL_N);
    lp_put_kv(" d_in=", g_lp.cal_dmin); lp_put_kv("/", (uint64_t)g_lp.cal_din_mean); lp_put_kv("/", g_lp.cal_dmax);
    lp_put_kv(" d_tot=", g_lp.cal_dtot);
    lp_put_kv(" s_in=", g_lp.cal_smin); lp_put_kv("/", (uint64_t)g_lp.cal_sin_mean); lp_put_kv("/", g_lp.cal_smax);
    lp_put_kv(" s_tot=", g_lp.cal_stot);
    lp_put_kv(" merge=", g_lp.cal_merge);
    uart0_puts("\n[LP] begin elo=-"); lp_put_dec(LP_E_LO);
    lp_put_kv(" esh=", LP_E_SH); lp_put_kv(" enb=", LP_E_NB);
    lp_put_kv(" msh=", LP_M_SH); lp_put_kv(" mnb=", LP_M_NB);
    lp_put_kv(" groups=", LP_NG);
    uart0_puts("\n");
    uart0_tx_flush();
}
```

### 2.6 The hunks in `smp_bar.c` and `guest.c` (normative; unified diffs against `d30f9237`)

**`src/hal/rpi4/smp_bar.c`** (R0536's file) — the profile rides the shadow's hook so that it shares its counted rule (J7). Eight hunks: the include; the `_Static_assert` tying the class numbering; the two `smp_lprof_calibrate` calls (the void path and the end of Part A); the declaration of `lp_counted` and the one place it is set (inside R0536's own counted condition); the `smp_lprof_field` call after that block; and the two `smp_lprof_status_field` calls (the `bar=void` branch and the `bar:` branch, after ` dead=`).

```diff
index cf17fdc4..a52dab71 100644
--- a/src/hal/rpi4/smp_bar.c
+++ b/src/hal/rpi4/smp_bar.c
@@ -22,6 +22,9 @@
 #include "smp_rpi4.h"
 #include "am_pmu_rpi4.h"
 #include "smp_bar.h"
+#ifdef AMINDS_LINE_PROFILE
+#include "smp_lprof.h"      /* R0537 (ADR-0076): the line profile rides this unit's hooks */
+#endif
 
 /* ---- storage: .bss, 128-aligned, written and read only after the join (D5) -------------------------------------------- */
 smp_bar_cell_t g_bar_ctl[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
@@ -72,6 +75,10 @@ static const uint8_t k_sched[BAR_PERIOD] = { A_, A_, A_, B_, A_, B_, A_, K1, B_,
 #undef K3
 static const char    k_sched_txt[BAR_PERIOD + 1] = "AAABABA1BBB11A1A3113B33B133A31B3";   /* k_sched, as the [BAR] B begin line prints it */
 _Static_assert(sizeof k_sched_txt == BAR_PERIOD + 1u && BAR_TB <= BAR_HB, "schedule text and histogram sizes");
+#ifdef AMINDS_LINE_PROFILE
+/* R0537 (ADR-0076 D5): the profile's class numbering is this table's - A and B (0, 1) are the OFF classes whose lines its e-histograms pool */
+_Static_assert(BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u, "the line profile's classes are the schedule's");
+#endif
 
 /* ---- histograms ---------------------------------------------------------------------------------------------------- */
 typedef struct { uint32_t h[BAR_HB + 1u]; uint32_t nb, sh; uint64_t n, min, max, sum; } bar_hist_t;
@@ -400,6 +407,9 @@ void smp_bar_part_a(int pmu_ok)
         uart0_puts("[BAR] A void reason=");
         uart0_puts(!pmu_ok ? "pmu" : (usable == 0u ? "no-worker" : "ring"));
         uart0_puts("\n");
+#ifdef AMINDS_LINE_PROFILE
+        smp_lprof_calibrate(0);
+#endif
         return;
     }
     g_bar.mask = usable;
@@ -434,6 +444,9 @@ void smp_bar_part_a(int pmu_ok)
     bar_put_kv(" cal=", g_bar.cal);
     uart0_puts("\n");
     uart0_tx_flush();
+#ifdef AMINDS_LINE_PROFILE
+    smp_lprof_calibrate(g_bar.b_on);
+#endif
 }
 
 /* ---- the ring and Part B (D7) -------------------------------------------------------------------------------------- */
@@ -523,8 +536,14 @@ void smp_bar_boundary(uint64_t serial, unsigned is_field)
     g_bar.prev_serial = serial;
     if (is_field) {
         const uint64_t s = bar_cyc();
+#ifdef AMINDS_LINE_PROFILE
+        unsigned lp_counted = 0u;
+#endif
 
         if (g_bar.have_field && g_bar.taint == 0u && serial > g_bar.serial_prev_field && s > g_bar.s_prev) {
+#ifdef AMINDS_LINE_PROFILE
+            lp_counted = 1u;
+#endif
             g_bar.nf[cls]++;
             g_bar.sumf[cls] += s - g_bar.s_prev;
             g_bar.suml[cls] += serial - g_bar.serial_prev_field;
@@ -533,6 +552,9 @@ void smp_bar_boundary(uint64_t serial, unsigned is_field)
             g_bar.ms[cls] += g_bar.f_ms;
             g_bar.rd[cls] += g_bar.f_rd;
         }
+#ifdef AMINDS_LINE_PROFILE
+        smp_lprof_field(cls, lp_counted);       /* R0537 (ADR-0076 D5): the field's lines join the class's window, or are dropped, by this rule */
+#endif
         g_bar.have_field = 1;
         if (g_bar.taint != 0u) {
             g_bar.taint--;
@@ -580,6 +602,9 @@ void smp_bar_status_field(void)
 {
     if (!g_bar.b_on) {
         uart0_puts(" bar=void");
+#ifdef AMINDS_LINE_PROFILE
+        smp_lprof_status_field();                                /* prints " lp=void": the profile rides the shadow's hook */
+#endif
         return;
     }
     g_bar.taint = BAR_TAINT;                                     /* the print and the UART drain behind it are not machine work */
@@ -591,5 +616,8 @@ void smp_bar_status_field(void)
     bar_put_tri(" wt=", &g_bar_wt);
     uart0_puts(" rl="); bar_put_dec(g_bar.nls); uart0_puts("/"); bar_put_dec(g_bar.nlr);
     uart0_puts(" dead="); bar_put_hex(g_bar.dead, 1);
+#ifdef AMINDS_LINE_PROFILE
+    smp_lprof_status_field();                                    /* R0537 (ADR-0076 D6): " lp: ..." after " dead=" */
+#endif
     bar_window_reset();
 }
```

**`src/hal/rpi4/guest.c`** — the display wrapper after Part A and before the sink is attached (`guest.c:909` on `main`), the drain span around the Kickstart loop's one `drain(drain_ctx);` (`:1098`), and the after-status call directly after the status line's newline (`:1239`).

```diff
index eb2d9b32..3dddfe33 100644
--- a/src/hal/rpi4/guest.c
+++ b/src/hal/rpi4/guest.c
@@ -26,6 +26,9 @@
 #ifdef AMINDS_SMP_BARRIER
 #include "smp_bar.h"        /* R0536 (ADR-0075): the barrier instrument - Kickstart bench images with AMINDS_SMP_BARRIER only */
 #endif
+#ifdef AMINDS_LINE_PROFILE
+#include "smp_lprof.h"      /* R0537 (ADR-0076): the line profile - AMINDS_LINE_PROFILE images only (which carry AMINDS_SMP_BARRIER) */
+#endif
 
 #include "aminds/am_machine.h"
 #include "aminds/am_memory.h"
@@ -848,6 +851,9 @@ int guest_run_kickstart(am_machine_t *m,
     pmu_ok = am_pmu_rpi4_begin();
 #ifdef AMINDS_SMP_BARRIER
     smp_bar_part_a(pmu_ok);   /* R0536 (ADR-0075 D6): the boot micro-benchmark, before the machine exists; the governor is primed after it (on_start) */
+#endif
+#ifdef AMINDS_LINE_PROFILE
+    disp = smp_lprof_wrap_display(disp);   /* R0537 (ADR-0076 D3): the presentation span; the sink below is the wrapper, a plain copy of the HAL's pair of pointers */
 #endif
     if (am_machine_init(m) != AM_OK) {
         uart0_puts("[R0449 KS] [FAIL] am_machine_init\n");
@@ -1095,7 +1101,13 @@ int guest_run_kickstart(am_machine_t *m,
                        " re-anchors on its next field\n");
         }
         if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
+#ifdef AMINDS_LINE_PROFILE
+            am_lprof_span_begin(LP_SPAN_DRAIN);      /* R0537 (ADR-0076 D3): the host-facing drain, a span of the interval it falls in */
+#endif
             drain(drain_ctx);
+#ifdef AMINDS_LINE_PROFILE
+            am_lprof_span_end(LP_SPAN_DRAIN);
+#endif
         }
         {
             int p = am_cia_port_a_pin(&m->chipset.cia_a, 1u);
@@ -1237,6 +1249,9 @@ int guest_run_kickstart(am_machine_t *m,
                 on_status(ctx, next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);
             }
             uart0_puts("\n");
+#ifdef AMINDS_LINE_PROFILE
+            smp_lprof_after_status(next_status / (uint64_t)AM_TIMING_CCK_HZ_PAL);   /* R0537 (ADR-0076 D6): the [LP] lines of this window, then its reset */
+#endif
             next_status += KS_STATUS_CCK;
             max_step_cck = 0;
             /* The next window starts where this one was measured, so the
```

`disp = smp_lprof_wrap_display(disp);` reassigns a `const am_display_sink_t *` parameter, not the object it points to. The wrapper returns `disp` unchanged when the profile is off (Part A void) and a pointer to a static copy of the pair of function pointers otherwise; a `NULL` `on_frame` stays `NULL` (ADR-0072 D8: "a logged machine marks the field only if this pointer is non-NULL … the HAL relies on it and must not leave it NULL" — the wrapper does not change which is NULL).

### 2.7 `src/hal/rpi4/CMakeLists.txt` (normative hunks)

```diff
index 4e0102b7..1a7ac542 100644
--- a/src/hal/rpi4/CMakeLists.txt
+++ b/src/hal/rpi4/CMakeLists.txt
@@ -261,6 +261,23 @@ if(AMINDS_SMP_BARRIER)
 endif()
 message(STATUS "R0536 barrier instrument: ${AMINDS_SMP_BARRIER}")
 
+# ------------------------------------------------------------------
+# R0537 (SMP Substrate; ADR-0076 D1) - THE LINE PROFILE: per-line stamps around Denise's replay and Paula's process (the two sites of
+# the named, expiring exception E-LPROF in src/machine/am_bus.c), the presentation callbacks and the drain, with the e-histograms R0538
+# decides from. A research image on R0536's option, in the same image. OFF by default; with it OFF every image - K-BAR included - is
+# byte-identical to the base, and the macros in am_bus.c expand to nothing. Refused without AMINDS_SMP_BARRIER (one image: the shadow's
+# X, x_d and C and the profile in the same lines) and, through that option's own refusals, without the Kickstart stage, with the fault
+# test, with the board hash, and with AMINDS_ENGINE_PROFILE (the Kickstart refusal (a) above).
+# ------------------------------------------------------------------
+option(AMINDS_LINE_PROFILE "R0537 (ADR-0076): the per-line profile (needs AMINDS_SMP_BARRIER; OFF = byte-identical images)" OFF)
+if(AMINDS_LINE_PROFILE AND NOT AMINDS_SMP_BARRIER)
+    message(FATAL_ERROR "R0537: AMINDS_LINE_PROFILE=ON needs AMINDS_SMP_BARRIER=ON - the profile is read beside the barrier instrument's X, x_d and C in one image (a stale option must not silently do nothing).")
+endif()
+if(AMINDS_LINE_PROFILE)
+    add_compile_definitions(AMINDS_LINE_PROFILE=1 AM_LINE_PROFILE=1)
+endif()
+message(STATUS "R0537 line profile: ${AMINDS_LINE_PROFILE}")
+
 # R0510-B: the vblank-aligned deferred flip. WITHDRAWN AS DEFAULT after the
 # 2026-10-02 sitting (release document: every resync waited a whole period,
 # flips late by up to a field across long machine steps, ratio 98, audio lead
@@ -334,6 +351,9 @@ if(AMINDS_SMP)
     if(AMINDS_SMP_BARRIER)
         string(APPEND _img_cfg " smp-bar=on")      # R0536: the image says which one it is
     endif()
+    if(AMINDS_LINE_PROFILE)
+        string(APPEND _img_cfg " line-profile=on") # R0537: the image says which one it is
+    endif()
 endif()
 if(NOT AMINDS_IMAGE_NAME)
     set(AMINDS_IMAGE_NAME "unnamed-build")
@@ -692,6 +712,13 @@ if(AMINDS_SMP_BARRIER)
     set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
 endif()
 
+if(AMINDS_LINE_PROFILE)
+    # R0537 (ADR-0076 D1): the profile's HAL unit, compiled WITHOUT LTO as smp_bar.c is and for the same reason (tests/check_line_profile.sh
+    # reads its object). In no OFF image.
+    target_sources(aminds_rpi4_boot PRIVATE smp_lprof.c)
+    set_source_files_properties(smp_lprof.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
+endif()
+
 if(AMINDS_BOARD_HASH)
     # R0522 (ADR-0070 D2-D4): the buffer, and the shared record unit the host
     # tools link too; the build identity, regenerated on every build
```

With the option OFF **nothing in this file changes a compile definition, a source list or a flag**: the option is declared and one status message is printed (`R0537 line profile: OFF`); the binaries, not the CMake log, are what §5.1 compares. The refusals: without `AMINDS_SMP_BARRIER` (the clause above); without `AMINDS_KICKSTART_ROM`, with `AMINDS_SMP_FAULT_TEST`, without `AMINDS_SMP`, with `AMINDS_BOARD_HASH` — all **through `AMINDS_SMP_BARRIER`'s own refusals and `AMINDS_SMP`'s**, with no clause of their own (ADR-0075 D1.2); with `AMINDS_ENGINE_PROFILE` — through the Kickstart refusal (a) (`src/hal/rpi4/CMakeLists.txt:437-439` on `main`: the message begins "AMINDS_ENGINE_PROFILE is ON: the Kickstart stage runs " and goes on to say the profile image compiles the governor out). Each of the five is fired by a scratch configure in LP4.

### 2.8 Other edits

- **Root `CMakeLists.txt`**: `add_test(NAME line_profile_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_line_profile.sh)`, `add_test(NAME line_profile_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0537_Line_Profile/tests/host/run_unit_tests.sh)`, and the two echo + run pairs in the `verify` tail after R0536's, **with no parentheses or apostrophes in the echo text** (R0534's lesson, repeated at R0535 and R0536).
- **`tools/check_rpi4_driver_syntax.sh`**: one more pass, `smp_lprof.c` with `-DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 -DAMINDS_LINE_PROFILE=1 -DAM_LINE_PROFILE=1`, and `smp_bar.c` with the two profile defines added; `guest.c` has no pass where `verify` runs (R-BAR-GUESTSYNTAX: it includes the generated ROM header), and the K-LP build compiles it under `-Wall -Wextra -Werror` [prototype].
- **`tests/check_smp_barrier.sh`** (R0536's, amended where the assertion lives, CLAUDE.md's rule for a ratified rule that changes): **B1** (`smp_bar.c`'s include list, `tests/check_smp_barrier.sh:530`) gains `smp_lprof.h` inside `#ifdef AMINDS_LINE_PROFILE`; **B7** (`:723`: the undefined symbols of `smp_bar.c.obj`) gains `smp_lprof_calibrate`, `smp_lprof_field`, `smp_lprof_status_field` — only when the object was compiled with `-DAMINDS_LINE_PROFILE=1`; **B11** (`:926`: OFF equivalence by text) also deletes `#ifdef AMINDS_LINE_PROFILE` blocks from `guest.c` and accepts the CMake additions inside `if(AMINDS_LINE_PROFILE)`; **B12** (`:958`) names `include/aminds/am_line_profile.h` and `src/machine/am_bus.c` as the two exceptions to B12's message "src/machine, include/aminds, reference equal the base" — and LP6 pins them. [prototype: on the scratch tree these four fail and the other fifteen pass; the failures are the asserted-false facts, not defects.]
- **`tests/check_component_observation.sh`** (**R16 (a)**, `:2454`): the closed list of sink invocations gains `src/hal/rpi4/smp_lprof.c:lp_on_line:on_line` and `src/hal/rpi4/smp_lprof.c:lp_on_frame:on_frame`, one each. The wrapper is a HAL function that calls the HAL's own display sink from the drain's call tree, never from inside the clock; it is the first invocation outside `src/machine`. [prototype: R16 (a) is the one failure on the scratch tree; every other row passes.] **A textual evasion was considered and rejected** (storing the pair of pointers in a struct and calling through `.on_line(`, which R16's `->`-pattern does not match): the check exists to make a new invoker a visible change.

---

## 3. The output

### 3.1 Grammar (K-LP images only)

A boot is a **K-LP boot** when its banner line (`=== Aminds IMAGE: <name> [<config>] ===`) has the token `line-profile=on` in its configuration (` smp=on` and ` smp-bar=on` are also there). The regular expressions below are the specification's; `releases/R0537_Line_Profile/tests/host/check_log_grammar.sh` carries them **verbatim and re-implements R0536's rules** (`releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh`, which re-implemented R0535's: its header, lines 3-6) **with ` lp:` allowed after ` bar:`**, exactly as R0536 allowed ` bar:` after R0535's warnings; neither earlier script is edited. It does not "include" them and a K-LP boot is **not** required to pass them: R0536's script fullmatches the whole status tail as `W1* W2* (BARF|BARV)` (`releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh:241`), which a K-LP tail, carrying ` lp: …` after `dead=`, cannot satisfy. In R0537's checker the tail rule is `W1* W2* (BARF LPF | BARV LPV)` (` bar=void` pairs with ` lp=void`: `smp_bar_status_field` prints both together, SPEC §2.6). **LT9's goldens are the proof** that the re-implementation accepts what the C prints (blind Gate 2, C1). Prototype: the regexes were run against the host harness's output (`docs/prototype/host_lprof.c`: one `L1`, one `L2`, a window field and six window lines) and matched.

```python
N    = r"[0-9]+"
CS   = r"N/N/N/N/N/N/N/N/N"              # n / I / D' / P' / R' / H' / np / nr / nh  (raw sums, §2.5)
L1 = r"^\[LP\] cal n=N d_in=N/N/N d_tot=N s_in=N/N/N s_tot=N merge=N$"
L2 = r"^\[LP\] begin elo=-8192 esh=7 enb=192 msh=11 mnb=64 groups=4$"
L3 = r"^\[LP\] void reason=bar$"
LPF = r" lp: A=CS B=CS 1=CS 3=CS rec=N/N/N/N ro=N pr=N neg=N bad=N"
LPV = r" lp=void"
BINS = r"(?:-|N:N(?:,N:N)*)"              # the non-zero bins, ascending: index:count
LE = r"^\[LP\] t=Ns e[1-4] n=N u=N/N o=N/N b=BINS$"
LM = r"^\[LP\] t=Ns m[bd] n=N o=N b=BINS$"
```
(`N`, `CS`, `BINS` stand for their expansions; the script spells them out.)

Per boot the checker requires, **beyond R0535's and R0536's rules as it re-implements them**:

- **A K-LP boot**: the `[LP]` lines come **directly after R0536's `B5` line** (`[BAR] B begin …`) and before the first `[R0449 KS] t=` status line: either exactly one `L3` (iff the `[BAR]` run was a `B4` line, or `B5` has `workers=0x0`), or one `L1` then one `L2`. Every status line then contains exactly one `LPF` (or, iff `L3`, `LPV`), placed **after its `bar:` field's `dead=0x…` and before ` fifo_empty_drains=`** (`LPV` after ` bar=void`).
- **After every status line, exactly six `[LP]` lines** — `e1`, `e2`, `e3`, `e4`, `mb`, `md`, in that order — **each with the same `t=` as the status line before it** (and none after a status line of an `L3` boot). Bin indices ascend strictly, are below 192 (`e`) or 64 (`m`), and every count is positive.
- **Internal arithmetic**, checked on every window (so a corrupted or mis-tied line is a grammar failure, not a number to be read): for `e`, `n` equals the sum of the bin counts plus the `u` count plus the `o` count; `u` sum ≥ 8,193 × `u` count and `o` sum ≥ 16,384 × `o` count (an `e` below −8,192 has `|e|` of at least 8,193; one at or above 16,384 is at least that); a zero count has a zero sum; for `m`, `n` equals the bins plus `o`. **The four `e` lines of a window have the same `n`; `md`'s `n` equals `A`'s `n` plus `B`'s `n` of the `LPF`** (the OFF classes' lines); `e`'s `n` ≤ `mb`'s `n` ≤ `md`'s `n`.
- **An OFF boot, a K-SMP boot or a K-BAR boot** (no `line-profile=on`): **no** `[LP]` line and **no** ` lp:` / ` lp=` field. (R0536's check of those boots stays.)
- A capture that ends before the first status line passes if every line it has is in the grammar and in order; a capture that ends inside a window's six `[LP]` lines passes for the lines it has (the verdict says so).

### 3.2 A shape example — NOT a prediction of values

The shape, produced by the host harness (`docs/prototype/host_lprof.c`, a fake clock in which a counter read costs 10 cycles, a scripted machine with `B` of 78,000–87,000 cycles and `D` of 22,000–36,000 with one line in forty at 74,000–88,000 (built with `-DSHAPE=1`; without it the same harness runs the exactness test on wide random `B` and `D`); the values mean nothing for the Pi). Lines are cut at the right with `…` here; the real lines are not. **Regenerated in revision 2** with the measured cadence (4 or 5 Paula spans, one presentation span and 1 or 2 drain spans a line: `np/n` = 4.498, `nr/n` = 1.000, `nh/n` = 1.436 in the harness's window); `host_lprof.c` is built with `-DSHAPE=1`.

```
[LP] cal n=4096 d_in=10/10/10 d_tot=20 s_in=10/10/10 s_tot=20 merge=0
[LP] begin elo=-8192 esh=7 enb=192 msh=11 mnb=64 groups=4
[LP] cal n=4096 d_in=10/10/10 d_tot=20 s_in=10/10/10 s_tot=20 merge=0
[LP] begin elo=-8192 esh=7 enb=192 msh=11 mnb=64 groups=4
... status line ... bar: A=… B=… 1=… 3=… xd=… wt=… rl=… dead=0x0 lp: A=3130/292617148/94862572/2668158/15659474/15772720/14080/3129/4496 B=0/0/0/0/0/0/0/0/0 1=0/0/0/0/0/0/0/0/0 3=0/0/0/0/0/0/0/0/0 rec=432479/1721898/239/999 ro=0 pr=3129 neg=0 bad=0 fifo_empty_drains=…
[LP] t=65s e1 n=3129 u=3058/163381917 o=0/0 b=1:1,8:1,10:1,11:1,13:1,14:3,15:1,16:1,18:1,19:1,20:2,21:1,…
[LP] t=65s e2 n=3129 u=3054/160888661 o=0/0 b=1:2,2:1,5:1,8:1,14:1,17:1,19:2,21:2,22:2,24:1,25:1,26:1,…
[LP] t=65s e3 n=3129 u=3051/145630908 o=0/0 b=22:1,33:1,36:1,37:1,40:1,41:1,43:2,49:2,56:1,57:1,58:2,59:3,…
[LP] t=65s e4 n=3129 u=3051/130298420 o=7/129539 b=53:1,58:1,61:1,73:1,74:1,77:1,78:1,85:1,86:1,88:1,89:1,92:1,…
[LP] t=65s mb n=3129 o=0 b=38:674,39:691,40:656,41:748,42:360
[LP] t=65s md n=3130 o=0 b=10:118,11:424,12:482,13:404,14:463,15:468,16:444,17:249,36:9,37:15,38:13,39:13,…
```

(The harness has no ON classes, so `B=`, `1=` and `3=` are zeros; on the board `A` and `B` carry the OFF classes and `1` and `3` the shadow's.) On the board: `[LP] cal` in cycles, a `d_tot` of some hundreds, `u` holding almost every line (`D` ≈ 30,000 against `B` ≈ 85,000 puts `e` near −55,000: G0 §0 correction 1's host shares, 26–33 %, are the only guide), and the interesting lines in the few bins near and above zero.

### 3.3 The boot after the lines, and the budget

The order is fixed: `[BAR]` run (R0536 SPEC §3.3), `[LP] cal`, `[LP] begin`, the Kickstart banner. The calibration is printed while the machine does not exist yet; the `t=` clock counts machine time and starts after it.

**Budget** [inferred]: a status line grows by ≈ 330 characters (`LPF`: 36 numbers of up to 10 digits for the four classes at 15,000 lines of 116,000 cycles a class and window, ≈ 11 characters each at most, plus the tail). The six `[LP]` lines are, per window, between ≈ 400 characters (the shape above, almost every line in one bin each) and **at most ≈ 9.5 kB** (four `e` lines of 192 bins at ≤ 10 characters, two `m` lines of 64 bins). R0535's longest status line was 740 characters (ADR-0075 Context 10), so a worst-case window is ≈ 9.5 kB of `[LP]` lines plus a status line of ≈ 1.3 kB, ≈ 0.9 s on the wire; the typical window is expected at 1–2 kB [hypothesis: the distribution of `e` on the board is unknown]. The print blocks inside `uart0_puts` until the tail fits the 4,096-byte ring, and the 32 voided fields after it (0.64 s of machine time, ≥ 0.77 s of wall) outlast the 0.36 s the tail needs to leave (§0.15). R-LPROF-PRINT carries the wire volume against R-UART-RX-DAMAGE.

---

## 4. When something goes wrong; what Gate 1 built and measured

### 4.1 The failure table

| symptom | what it means | what the sitting does |
|---|---|---|
| a K-LP boot with **no `[LP]` line** | the stage never reached `smp_bar_part_a`'s end (an earlier hang), or the code is not in the image | L7 fails; the last line printed names the position |
| `[LP] void reason=bar` and ` lp=void` on every status line | R0536's Part B is off in this boot (`[BAR] A void …` or no usable worker) | nothing to read for the profile; R0536's table (SPEC §4.1) names the cause |
| `bad` ≠ 0 on any status line | a begin without its end, an end without its begin, a span of an unknown kind, or two spans of one kind open at once: a site is unbalanced or the stamps nest | L4 fails; Gate 4 reads the first window where `bad` rose; **a finding for the object rule (LP13) and the sites** |
| `neg` ≠ 0 | a line whose `B` came out negative after the calibration: the calibration or the pairing is wrong (a line is never below its 227 colour clocks' work, ≥ 10⁴ cycles on this board) | L4 fails |
| `n + ro` ≠ the `bar:` lines of the same window (summed over the four classes) | a line was stamped twice or not at all, or the counted rule differs between the two units | L4 fails; this is the check the second counted-rule copy would have escaped (J7) |
| closure fails (L3) | the profile's bookkeeping loses time or lines | L3 fails |
| the unpaired lines `u = Σn − pr` outside `ro − 1 … ro + 1` | pairings lost beyond the reset-only records' (`u` is `ro` plus at most one at the window's entry, minus at most one at its exit: §6.5 L4) | L4 fails |
| `ro` > 0 | a RESET instruction closed a reset-only record in the window | recorded; it is a line the replay did not run |
| `[LP] cal`'s `d_in` max > 2 × min (or `s_in`) | the calibration loop was disturbed (an exception, a throttle) | L6 fails; the boot is repeated |
| `u`/`o` sums fail the arithmetic of §3.1 | a corrupted line or a counter overflow | grammar failure (L7) |
| the six `[LP]` lines missing after a status line | the print was cut (capture length, RX damage) | windows from that status line on are not used (L7) |
| `late` < `fields`, `throttled` ≠ 0 | the governor waited or the board throttled | the window is excluded (L5), as at R0536 |
| a hang after `[LP] begin` | a defect in a stamp or in a print; stamps wait for nothing and call nothing | stop; the last status line names the time |

### 4.2 What Gate 1 built and measured (all [prototype])

A scratch clone of the repository outside it (`git clone --no-hardlinks`, then the seven files of `docs/prototype/gate1_scratch.patch`), the Arm GNU 15.2.1 `aarch64-none-elf` toolchain, the recipe of §6.1 with the image name `r0536-k-bar` where an image is compared with R0536's. **Nothing in the repository's `src/`, `include/`, `tests/`, `tools/`, CMake or `docs/adr/` files was edited.**

1. **OFF identity.** Built on `main` and on the patched tree, `kernel8.img` **and** `aminds_rpi4_boot.elf` equal in every pair (the first 16 hex digits):

   | configuration (image name) | `kernel8.img` | size | `.elf` |
   |---|---|---|---|
   | plain (`r0537-identity`) | `e5954579d2006f1b` | 609,028 | `28950ee2b2b9153d` |
   | Kickstart bench | `e234e160b5a05276` | 891,956 | `09750439809a2583` |
   | K-SMP | `9662fce326429553` | 915,108 | `04027c9fb0dc43ea` |
   | K-SMP-FAULT | `559f1dca274aea06` | 915,132 | `4951579bfbb989a8` |
   | **K-BAR** (`r0536-k-bar`, *State of the Art*, §6.1's recipe) | `509263cdb185540a` | 941,220 | `ca9c257151c3a078` |

   **The K-BAR image rebuilt from `main` equals R0536's frozen sitting image**: `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`, the hash in `releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md:11`. `am_bus.c` compiled with the project's flags and `-fno-lto` is **byte-identical** (`84be3d253700d576…` on both sides, disassembly equal) and its preprocessed token stream is equal (`ba905868557a3505…`). The LTO objects of `am_bus.c` are *not* byte-identical across the two trees (they embed the source path and the added lines, 107,480 against 107,504 bytes); the image and the non-LTO object are the proofs, not the LTO object's hash. A non-LTO unit's object *is* comparable: `smp_bar.c.obj` is byte-identical between `main` and the OFF tree (`ee243361cec3…`).
2. **K-LP** (`-DAMINDS_LINE_PROFILE=ON`): `kernel8.img` **949,724 bytes** (`789f3c15efc6b1e3…`), 8,504 more than K-BAR; `.text` +8,504, `.bss` +8,136; `smp_lprof.c.obj`: `.text` 9,381 and `.bss` 8,136 bytes, undefined symbols exactly `am_pmu_rpi4_cycles_sync`, `memset`, `uart0_puts`, `uart0_tx_flush`; `memset` is `freestanding.c`'s. Compiled under `-Wall -Wextra -Werror`, no warning. The listings of §2.2, §2.4, §2.5 equal the files of the scratch tree byte for byte.
3. **The sites survive `-flto`** (revision 2 re-derives this from the K-LP ELF rebuilt from the patch on `main` at `17868778`: `kernel8.img` 949,724 bytes, `789f3c15efc6b1e3…`). `objdump -d` of the ELF, **among the functions not defined by `smp_lprof.c.obj`** (its `nm` lists them: `am_lprof_den_begin`, `am_lprof_den_end`, `am_lprof_span_begin`, `am_lprof_span_end`, `lp_line`, `lp_on_frame`, `lp_on_line`, `lp_put_cs`, `smp_lprof_after_status`, `smp_lprof_calibrate`, `smp_lprof_field`, `smp_lprof_status_field`, `smp_lprof_wrap_display`): `am_lprof_den_begin` and `am_lprof_den_end` are called only from `bus_den_process.lto_priv.0` (one `bl` each); `am_lprof_span_begin` from `bus_pa_through.lto_priv.0` (one `bl`) and `kernel_main` (one `bl`: the drain; `guest_run_kickstart` is inlined into it); `am_lprof_span_end` from `bus_pa_through.lto_priv.0` on every path out (**two `bl` and one tail `b`**) and `kernel_main` (one `bl`). **Inside `smp_lprof.c` the compiler inlines the span functions** into `lp_on_line`, `lp_on_frame` and `smp_lprof_calibrate`, so none of them is a caller of an `am_lprof_span_*` symbol, and the wrappers do not call them either; revision 1 listed those three (and "the two wrappers") as callers, which is not true of the ELF this patch builds (blind Gate 2, C2). Every span call is preceded by a constant kind — `mov w0, #0x0` (Paula) before the two Paula `bl`s and the tail `b`, `#0x2` (the drain) in `kernel_main` — and on the tail-call path three epilogue instructions (`ldp`) lie between the `mov` and the `b`, which is why LP13 scans back instead of reading the previous instruction. `am_paula_process` and `am_denise_replay` are inlined into the bracketed functions. The probe `docs/prototype/lp13_probe.py` runs LP13's text on this ELF: **holds**; with a drain kind rewritten to 3 it fails (2 findings), and with `bus_pa_through` renamed `am_bus_present` it fails (2 findings: the caller set is wrong).
4. **The existing checks.** On the scratch clone, with the K-LP build: `check_smp_release.sh` (R0535's 30 rules) **0 failed**; `check_pmu_confinement.sh`, `check_substrate_probe.sh`, `check_kbd_reset.sh`, `check_input_boundary.sh`, `check_board_hash.sh`, `check_bus_discipline.sh`, `check_denise_structure.sh`, `check_denise_process_structure.sh`, `check_hash_coverage.sh`, `check_blitter_structure.sh`, `check_drive_event_closure.sh`, `check_reference_frozen.sh` and the rest of `tests/check_*.sh` exit 0; `tools/check_rpi4_boot_image.sh` on the K-LP ELF and image: **40 PASS, 0 FAIL**. **Fail, and for a reason that is the point of this release**: `check_component_observation.sh` R16 (a) (the two wrapper invocations, §2.8) and `check_smp_barrier.sh` B1, B7, B11 (b)(c) and B12 (§2.8); B14 failed in a run that was given a K-BAR directory as its K-SMP directory (the run's mistake, not the rule's). With the amended expectations they pass [not run: the amendments are Gate 3's].
5. **The arithmetic is exact** (`docs/prototype/host_lprof.c`, `smp_lprof.c` through its seam, a fake clock with a read cost, a scripted machine of 3,130 lines with random `B`, `D` and, **in revision 2, the measured cadence** (4 or 5 Paula spans, one presentation span, 1 or 2 drain spans a line: 1.4375 on average, as 46.0 steps a line ÷ 32; revision 1 scripted two Paula spans and a drain span every 32nd line); the scripted truth `e = Y_{N−1} − B_N` binned independently): **0 mismatching bins or bin sums over 4 groupings × 3,129 pairs**; the calibration finds `d_in` = `s_in` = 10 = the scripted read cost [rerun in revision 2 with the new cadence, both builds: 0 mismatching bins over 4 × 3,129 pairs].
6. **"Only timing changes" — shown, not asserted** (`docs/prototype/det_proto.c`): the board's loop shape on the host (`am_machine_step`, the line watch, `am_machine_line_barriers`, the rebase) over *Kickstart 1.3* read in place for 150 fields; the barrier-hash stream folded (FNV-1a over each barrier's hash): **OFF** `barriers=46800 fold=a14edff66dd515c2`; **ON** (the real `smp_lprof.c` through its seam as the provider) `barriers=46800 fold=a14edff66dd515c2` — equal; the profile counted n = 46,800 lines, ro = 1, pr = 46,799, `bad` = 0. **The relation is `n` = the barriers (46,800) and `ro` = 1, not `n + ro` = the barriers** (blind Gate 2, C7): the boot's reset-only record is stamped but is not a barrier; it is closed before the watch starts (the watch's serial runs from 2 to 46,802: `Δserial` = 46,800 = `n`), and `pr` = `n` − 1 for the one unpaired first line. On the board a reset-only record inside a counted field is in R0536's `lines` (it advances the serial) and so `Σn + ro` = `Σlines` (L4). **The positive control** — the same ON build in which the clock-read seam flips one bit of the machine's `cpu.pc` at the 5,000th read after the start — reads `fold=d5002fc09074f4fe`, **different**: the comparison can see a stamp that writes the machine.
7. **The three kernels.** Built with the disk names `Capricorn One (Cydonia).adf`, `Wb13_1.adf` and `State of the Art (Spaceballs).adf` (image names `r0537-k-lp-…`): `kernel8.img` 949,724 (*Capricorn One*), 949,700 (*Workbench 1.3*) and 949,724 bytes (*State of the Art*); `.text` 633,592 bytes in all three; the bytes differ (6 and 214, address operands), the disassembly with operands masked is equal (`f48a0c4f5215…` for all three, §0.9), and `g_lp` is at the same address in all three (`0x6a9f60`).
8. **The compiler's bracketing under `-O3`:** in `bus_pa_through.lto_priv.0` the tail-duplicated exit paths each carry an `am_lprof_span_end`; no path from `am_lprof_span_begin` leaves without one (read in the disassembly, §4.2 item 3) — which is not a proof, and is why the run-time `bad` counter exists.
9. **Not done at Gate 1:** nothing was run on the board; the structural check, the unit tests and the mutation runner were designed, not written; the amendments of §2.8 were not applied; the Italian run sheet is Gate 4's.
10. **Revision 2 (after the blind Gate 2, attempt 1), all [prototype] on a fresh scratch clone of `main` at `17868778` with the regenerated patch** (a comment line of the model header changed, C5; no code): OFF images — plain `e5954579d2006f1b` (609,028), Kickstart bench `e234e160b5a05276` (891,956), K-SMP `9662fce326429553` (915,108), K-SMP-FAULT `559f1dca274aea06` (915,132) — equal to §4.2 item 1's table, and **K-BAR `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00`** (941,220); K-LP `789f3c15efc6b1e3…` (949,724), unchanged by the comment. The hash stream (`det_proto.c`, 150 fields): OFF `barriers=46800 fold=a14edff66dd515c2`; ON the same; the positive control `d5002fc09074f4fe`. The cadence: 2,154,851 steps over 46,800 lines = **46.0 steps a line**; the profile counted **np = 211,365 Paula spans = 4.52 a line** (the host run has no display wrapper and no drain, so `nr` and `nh` are 0 there; the drain count follows from `DRAIN_EVERY` = 32 steps: 46.0/32 ≈ 1.44 a line [inferred]). LP13 probe: holds (item 3). The harness (`host_lprof.c`, both builds): 0 mismatching bins over 4 × 3,129 pairs.

---

## 5. Host-side validation (Gate 3 builds, Gate 4 runs)

### 5.1 J1 — the OFF images are byte-identical

`releases/R0537_Line_Profile/tests/host/offbuild_identity.sh record|check` (the form of R0536's, `releases/R0536_Barrier_Instrument/tests/host/offbuild_identity.sh`): **records, before the first source edit of Gate 3 and on the base commit (`base_commit.txt`), the SHA-256 and size of `kernel8.img` and `aminds_rpi4_boot.elf` of five configurations built with `-DAMINDS_IMAGE_NAME=r0537-identity`** — plain, Kickstart bench, K-SMP, K-SMP-FAULT and **K-BAR** (`-DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON`, the Kickstart ones with the ROM) — and, in `check`, rebuilds the five and compares. It also (a) rebuilds **K-BAR with R0536's sitting recipe** (§6.1's, image name `r0536-k-bar`, disk *State of the Art (Spaceballs).adf*) and requires `kernel8.img` = `509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00` — R0536's frozen sitting image; (b) compiles `src/machine/am_bus.c` without and with the edit, with the project's flags and `-fno-lto`, and requires the two objects byte-identical and their `-E -P` token streams equal; (c) requires that no OFF configure's generated build files name `smp_lprof`. **Gate 1's prototype did all of it at `d30f9237` and every pair was equal** (§4.2 item 1); Gate 3 must show it again, because Gate 3's code is the Gate 3 author's, not the prototype's. Rule LP5 is the second proof (by text).

### 5.2 The structural check, `tests/check_line_profile.sh` (new file): 13 rules, 48 mutants

Source-level rules read the files with comments stripped (the helper of `tests/check_smp_barrier.sh`, which Gate 3 may copy: new tests go in the release's own files); **object-level rules read the real build's objects** — `LP_BUILD_DIR` = a K-LP build directory: `CMakeFiles/aminds_rpi4_boot.dir/smp_lprof.c.obj`, `smp_bar.c.obj`, `aminds_rpi4_boot.elf` — and, without it, the cross toolchain compiles the units itself with the project's flags (`-c -O3 -mcpu=cortex-a72 -fno-lto -ffreestanding -fno-builtin -mgeneral-regs-only -std=gnu17`, with `-DAMINDS_LINE_PROFILE=1 -DAM_LINE_PROFILE=1`). **An object part that cannot run prints a separate `[SKIP]` line, never a silent pass, and Gate 4 accepts no SKIP** (ADR-0074 D12.1's discipline). Rules that depend on `-O3` are written to survive it: the object rules look for **mnemonics, symbols and the function that contains a call**, never an instruction count or an address; the one rule that depends on what LTO inlines (LP13) fails loudly with the set it found and is re-derived, never loosened.

| rule | kind | what it asserts | mutants (each must fail the rule) |
|---|---|---|---|
| **LP1** the model header | S | `include/aminds/am_line_profile.h` includes exactly `<stdint.h>`; has one `#ifdef AM_LINE_PROFILE … #else … #endif`; in the `#else` branch exactly four `#define`s — `AM_LPROF_DEN_BEGIN()`, `AM_LPROF_DEN_END(rec)`, `AM_LPROF_PAULA_BEGIN()`, `AM_LPROF_PAULA_END()` — **each with an empty replacement**; in the `#ifdef` branch exactly four prototypes (`am_lprof_den_begin`, `am_lprof_den_end`, `am_lprof_span_begin`, `am_lprof_span_end`), none with a `*` in its parameter list, and the four macros whose expansions are those calls; the expansion of `AM_LPROF_DEN_END(rec)` names exactly `(rec)->reset_only`, `(rec)->n`, `(rec)->n_words`, `(rec)->serial` and no other member | **MS1** the `#else` branch's `AM_LPROF_PAULA_END()` defined as `(void)0;`; **MS2** a fifth function declared; **MS3** `am_lprof_den_end(const struct am_den_record *rec)`; **MS4** `#include "aminds/am_denise.h"` in the header; **MS5** `(rec)->pa_n` added to the expansion of `AM_LPROF_DEN_END` |
| **LP2** the sites in `am_bus.c` | S | In `src/machine/am_bus.c` (comments stripped) each of `AM_LPROF_DEN_BEGIN()`, `AM_LPROF_DEN_END(rec)`, `AM_LPROF_PAULA_BEGIN()`, `AM_LPROF_PAULA_END()` occurs **once**, the include once; the first two are the first and the last-but-the-flag-read statements of `bus_den_process` (`DEN_BEGIN` before the `if (rec->reset_only)`, `DEN_END(rec)` after the `else` statement and before `if (bus->denise->ring_overflow)`); `PAULA_BEGIN` is directly before `st = am_paula_process(` and `PAULA_END` directly after `if (deliver) am_bus_deliver_samples(bus);` and before `if (st != AM_OK || p->cursor.serial == s) return;` in `bus_pa_through` | **MS6** `DEN_BEGIN` after the `if`/`else`; **MS7** `PAULA_END` after the `return` line; **MS8** a third `PAULA_BEGIN` in `am_bus_deliver_samples`; **MS9** `AM_LPROF_DEN_END(&bus->den_recs[0])`; **MS10** `DEN_END(rec)` after the `ring_overflow` read |
| **LP3** nothing else in the model | S | `AM_LPROF`, `am_lprof` and `AM_LINE_PROFILE` occur under `src/machine/` only in `am_bus.c`, under `include/aminds/` only in `am_line_profile.h` | **MS11** an `#ifdef AM_LINE_PROFILE` in `am_chipset.c`; **MS12** an `am_lprof_span_begin(` call in `am_denise.c` |
| **LP4** the option and its confinement (E-PROF (c), (d)'s shape) | S+fire | `AMINDS_LINE_PROFILE` and `AM_LINE_PROFILE` are defined (`add_compile_definitions`, `-D`) **only** in `src/hal/rpi4/CMakeLists.txt`'s `if(AMINDS_LINE_PROFILE)` block, in no other CMake file under `src/`, `tools/`, the root or the tests; `smp_lprof.c` is named only in that file's `if(AMINDS_LINE_PROFILE)` block, with `-fno-lto`; `option(AMINDS_LINE_PROFILE … OFF)`; the refusal exists and **fires in a scratch configure** (without `AMINDS_SMP_BARRIER`), and the five inherited refusals fire (without `AMINDS_KICKSTART_ROM`, with the fault test, without `AMINDS_SMP`, with the board hash, with `AMINDS_ENGINE_PROFILE`); ` line-profile=on` is appended to `_img_cfg` | **MS13** default `ON`; **MS14** a define in the root `CMakeLists.txt`; **MS15** `smp_lprof.c` in an unconditional `target_sources`; **MS16** `-fno-lto` deleted from `smp_lprof.c`; **MS17** the `AMINDS_SMP_BARRIER` refusal deleted |
| **LP5** OFF equivalence by text | S | For `am_bus.c`: deleting the four invocations and the include with its two comment lines gives the base file **byte for byte**; for `guest.c` and `smp_bar.c`: deleting every `#ifdef AMINDS_LINE_PROFILE … #endif` block gives the base file byte for byte (`smp_bar.c`'s base is R0536's frozen file); `git diff <base>` of these three files has **no removed line**; for CMake every added line is a comment, a blank, the `option(…)`, a `message(STATUS "R0537 …")`, the `_img_cfg` append, or lies inside an `if(… AMINDS_LINE_PROFILE …)` block | **MS18** an ungated statement added to `guest.c`; **MS19** `bus_den_process`'s flag-read line edited; **MS20** a line removed from `smp_bar.c`; **MS21** a CMake line `add_compile_options(-DX)` outside the blocks |
| **LP6** the model's footprint | S | `git diff --name-only <base> -- src/machine include/aminds reference` is exactly `include/aminds/am_line_profile.h` and `src/machine/am_bus.c`; the diff of `am_bus.c` has exactly seven added lines and none removed, the added lines being the include, its two comment lines and the four invocations | **MS22** an edit to `am_chipset.c`; **MS23** an eighth added line (a comment) in `am_bus.c`; **MS24** a file added under `reference/` |
| **LP7** the HAL unit's closed world | S | `smp_lprof.c` includes exactly `<stdint.h>` `<stddef.h>` `"uart0.h"` `"am_pmu_rpi4.h"` `"smp_lprof.h"`; `smp_lprof.h` exactly `<stdint.h>` `"aminds/am_line_profile.h"` `"aminds/am_display_sink.h"`; neither file names a register of `check_pmu_confinement.sh`'s `PAT`, nor any of `pa` `pa_n` `pa_digest` `den_serial` `den_recs` `den_open` `bus` `fields_closed` (whole word, comments stripped; R0536's B17 list), nor `m->`; `am_pmu_rpi4_cycles_sync` is the only PMU function called | **MS25** `#include "aminds/am_machine.h"` in `smp_lprof.c`; **MS26** `mrs %0, pmccntr_el0` in `smp_lprof.c`; **MS27** `rec->pa_n` in `smp_lprof.c`; **MS28** `#include "smp_bar.h"` in `smp_lprof.c` |
| **LP8** the HAL unit's object | O | On `smp_lprof.c.obj`: no `ldxr` `ldaxr` `stxr` `stlxr` `ldadd*` `cas*` `swp*` `sev` `sevl` `wfe` `wfi` `svc` `hvc` `smc` `msr` and no `mrs` (the counter is read only through `am_pmu_rpi4_cycles_sync`); **its undefined symbols (`nm -u`) are exactly `am_pmu_rpi4_cycles_sync`, `memset`, `uart0_puts`, `uart0_tx_flush`** (no `__aarch64_*` outline atomic); its `.bss` symbols are exactly `g_lp`, `g_pend`, `g_win`, `g_lp_disp` | **MS29** `__atomic_fetch_add(&g_lp.bad, 1, __ATOMIC_SEQ_CST)`; **MS30** a call to `smp_rpi4_usable_mask`; **MS31** an inline `mrs` of `cntpct_el0`; **MS32** a fifth file-scope buffer |
| **LP9** the stamp order | S | In `smp_lprof.c`: `am_lprof_den_begin`'s **last statement** is `g_lp.tb = lp_cyc();`; `am_lprof_den_end`'s **first statement** is `const uint64_t te = lp_cyc();`; `am_lprof_span_begin`'s last statement is `g_lp.t_span[kind] = lp_cyc();`; `am_lprof_span_end`'s first statement is `const uint64_t t = lp_cyc();`; `lp_cyc()` is called nowhere else but in those four and in `smp_lprof_calibrate` | **MS33** the `lp_cyc()` read in `am_lprof_den_begin` before the `bad` bookkeeping; **MS34** `lp_line(` called before the `te` read; **MS35** a `lp_cyc()` call in `lp_line` |
| **LP10** ties of constants | S+O | `smp_lprof.h` holds `_Static_assert`s of `LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA`, of the e range (`(LP_E_NB << LP_E_SH) − LP_E_LO == 16384`) and of the marginal range; `smp_bar.c` holds, inside `#ifdef AMINDS_LINE_PROFILE`, the `_Static_assert` of `BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u`; the `[LP] begin` line is built from `LP_E_LO` `LP_E_SH` `LP_E_NB` `LP_M_SH` `LP_M_NB` `LP_NG`, no numeric literal of them; the grammar checker's `L2` carries the same numbers as the macros | **MS36** `LP_OFF_CLASSES` 3; **MS37** the `smp_bar.c` assertion deleted; **MS38** `LP_E_NB` 160 with the range assertion kept; **MS39** a literal `8192` in the `[LP] begin` line |
| **LP11** the hook sites | S | `guest.c`: `smp_lprof_wrap_display(` once, in `guest_run_kickstart`, after `smp_bar_part_a(pmu_ok);` and before the first `am_machine_attach_display_sink(`; `am_lprof_span_begin(LP_SPAN_DRAIN);` and `am_lprof_span_end(LP_SPAN_DRAIN);` once each, directly before and after the Kickstart loop's one `drain(drain_ctx);`; `smp_lprof_after_status(` once, directly after the status line's `uart0_puts("\n");` and before `next_status += KS_STATUS_CCK;`; each in its own `#ifdef AMINDS_LINE_PROFILE`. `smp_bar.c`: `smp_lprof_calibrate(` exactly twice (`0` on the void path, `g_bar.b_on` at the end of `smp_bar_part_a`), `smp_lprof_field(cls, lp_counted)` once inside `if (is_field)` after the counted block, `lp_counted = 1u;` once and only inside that block, `smp_lprof_status_field()` twice (the `bar=void` branch and the end of `smp_bar_status_field`, before `bar_window_reset();`). No other `smp_lprof_`, `am_lprof_` or `LP_` name in `guest.c`, `main.c` or `smp_bar.c` | **MS40** the wrapper after the attach; **MS41** the drain's `span_end` deleted; **MS42** `smp_lprof_after_status(` before the newline; **MS43** a second `smp_lprof_field(` call; **MS44** `lp_counted = 1u;` outside the counted block (the condition copied) |
| **LP12** the console texts agree with the grammar | S | Every string literal `smp_lprof.c` passes to `uart0_puts`, `lp_put_kv` or `lp_put_cs` is a literal piece of the grammar checker's token table (R0536's B16 pattern), so the C and the checker cannot drift | **MS45** ` lp: A=` → ` lp:A=`; **MS46** `[LP] t=` → `[LP]t=` |
| **LP13** who calls the stamps (object) | O | In the K-LP ELF (`objdump -d`), **among the functions not defined by `smp_lprof.c.obj`** (the unit's `nm` names them, so the rule holds whether the compiler inlines the span functions inside that unit — as it does — or not), the functions whose bodies branch to an entry, **by `bl` or by a tail-call `b`**, are exactly: `am_lprof_den_begin`/`_end` ← `bus_den_process*`; `am_lprof_span_begin`/`_end` ← `bus_pa_through*` and `kernel_main` (the drain; `guest_run_kickstart` is inlined into it); and every `am_lprof_span_*` branch has a constant kind: scanning back in its function **past the instructions that do not write `w0`/`x0`** (a tail call's epilogue `ldp`s, `add sp`), the nearest one that does is `mov w0, #0x0`, `#0x1` or `#0x2`. If LTO inlines `bus_den_process` or `bus_pa_through` into another symbol, or `kernel_main`'s inlining changes, the rule **fails with the set it found**; the set is then re-derived in the specification, not the rule loosened (R-LPROF-INLINE). Revision 1 listed `lp_on_line`, `lp_on_frame` and `smp_lprof_calibrate` as callers and required the `mov` to precede the call directly; both were wrong for this ELF (blind Gate 2, C2). `docs/prototype/lp13_probe.py` is the prototype | **MS47** a stamp call added in `am_bus_present` (a compiled variant of `am_bus.c`); **MS48** `AM_LPROF_SPAN_PAULA` defined as 3 (an out-of-range kind) |

Counts, from the table above and not from memory: **13 rules, 48 structural mutants (MS1–MS48)**, every rule with at least one. [prototype: LP1–LP3 and LP5–LP12 are source rules that hold on the scratch tree as it is; LP4's six scratch configures were run and each refused — R0537's own (without `AMINDS_SMP_BARRIER`) and the five inherited (without the ROM, without `AMINDS_SMP`, with the fault test, with the board hash, with `AMINDS_ENGINE_PROFILE`); LP8 and LP13 were read by hand on the K-LP object and ELF (§4.2 items 2, 3). The rules are Gate 3's to write; the prototype is not that file.]

### 5.3 The unit and live tests — `releases/R0537_Line_Profile/tests/host/`

`test_lprof.c` includes `smp_lprof.c` with `LP_HOST_SEAM` defined and supplies, before the include, `lp_cyc` over a **scripted clock** (each read returns the clock and advances it by a fixed read cost; the test advances it by the scripted work between reads), the `uart0_puts`/`uart0_tx_flush` stubs that append to a buffer, and `am_pmu_rpi4_cycles_sync` (unused). It builds with `-DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1`.

| test | what it runs | expected |
|---|---|---|
| **LT1** arithmetic | `docs/prototype/host_lprof.c`'s scripted machine: 3,130 lines with random `B`, `D`, **the measured cadence (§0.6: 4 or 5 Paula spans, one presentation span, 1 or 2 drain spans a line)**, the read cost 10, the calibration run first; the scripted `e` of each of the four groupings binned independently | **0 mismatching bins and bin sums** over 4 × 3,129 pairs; `d_in` = `s_in` = 10 |
| **LT2** bin edges | `e` = −8,193, −8,192, −8,191, −1, 0, 127, 128, 16,383, 16,384, 40,000 into one grouping; marginal values −5, 0, 2,047, 2,048, 131,071, 131,072 | −8,193 → underflow (`|e|` added to the sum); −8,192 → bin 0; 16,383 → bin 191; 16,384 and 40,000 → overflow (their sum); marginals: −5 and 0 → bin 0, 2,048 → bin 1, 131,071 → bin 63, 131,072 → the overflow bin |
| **LT3** pairing | the first line of a run; two lines with a serial gap; a reset-only record between two lines; three consecutive lines; **a reset-only record as the last record of one window and the first line after it in the next window (merge, `smp_lprof_after_status`, more lines)** | the first line is not paired; a gap voids the pairing for that line only; a reset-only record counts in `ro`, not in `n`, and voids the next pairing only; `n` + `ro` = the stamps taken; `pr` = `n` − (the voided pairings); **per window `u = n − pr` is `ro` + 1 in the window that opens after the reset-only record and `ro` − 1 in the window that closes before it** (C8: the edge cases of L4) |
| **LT4** the merge | one pending field merged as class A counted, as class 1 counted (an ON class), as class B uncounted, and an out-of-range class | A: sums and OFF histograms added; class 1: sums added, **histograms not**; uncounted: nothing added; the pending set is empty after every call; a class ≥ `LP_NCLS` adds nothing |
| **LT5** spans | a span of kind 3; an `end` without its `begin`; two `begin`s of one kind; a `den_end` while a span is open | `bad` rises by exactly 1 in each case and nothing else is accumulated from the broken span; a balanced run leaves `bad` = 0 |
| **LT6** calibration | the scripted clock; `smp_lprof_calibrate(1)`; then `smp_lprof_calibrate(0)` on a fresh state | the `[LP] cal` and `[LP] begin` lines (goldens, from LT7's table); with 0 the line `[LP] void reason=bar`, `g_lp.on` stays 0, every stamp is a no-op and `smp_lprof_status_field` prints ` lp=void` |
| **LT7** console goldens | hand-set window counters: (i) a typical window (a few bins), (ii) an empty histogram (`b=-`), (iii) all 192 `e` bins and all 64 `m` bins non-zero | the exact strings; each matches §3.1's regexes and its internal arithmetic; (iii) is the longest `[LP]` line and its length is asserted (≤ 2,100 characters) |
| **LT8** the wrapper | `smp_lprof_wrap_display` on a sink with both callbacks, one with `on_frame` NULL, and `NULL`; with the profile off | the wrapped `on_line` receives the original `ctx` and the same `line` pointer and counts one presentation span; `on_frame` NULL stays NULL; `NULL` in, `NULL` out; off: the argument returned unchanged |
| **LT9** the grammar checker | `check_log_grammar.sh` on synthetic K-LP boots built from what the C printed (a normal boot of three windows; a `void` boot) and on six malformed captures | the two pass — **the proof that R0537's checker re-implements R0536's rules with ` lp:` allowed after ` bar:`** (C1); as a control, R0536's own script is run on the normal boot and is expected to reject it on its status-tail rule (`releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh:241`) — the six fail: an `[LP]` line before `[BAR] B begin`; a status line without ` lp:`; ` lp:` before ` bar:`'s `dead=`; an `e` line whose `n` does not equal its bins plus `u` plus `o`; a window with five `[LP]` lines; an ` lp:` field in a K-BAR boot |
| **LT10** closure arithmetic | a scripted machine of 4 fields; the field boundary reads taken at scripted offsets after each field's last replay; the windows' `ΣI + ΣD'` against `Σ` of the boundary reads | the difference is the scripted offsets' difference, `δ_L − δ_0` summed over the fields (§6.5 L3), exactly |
| **LT11** the machine does not notice (live, host) | `docs/prototype/det_proto.c`'s shape: Kickstart 1.3 read in place, 150 fields, the barrier-hash stream folded, built OFF and built ON with `smp_lprof.c` as the provider; and the positive control `-DDET_CORRUPT=1` | OFF and ON: equal `barriers` and `fold` (prototype: 46,800 and `a14edff66dd515c2`); the profile's `bad` = 0, its **`n` equals the barriers it saw and `ro` = 1** (the boot's reset-only record: stamped, not a barrier; C7); **the control differs** (prototype `d5002fc09074f4fe`). SKIPped, stated, if the ROM is not present (`AMINDS_R0537_ROM`, read in place, as R0521's T7); Gate 4 accepts no SKIP |

**Unit and live mutants** (each must fail the test named; `mutate_lprof.sh` applies them to a copy of `smp_lprof.c`):

| mutant | what it changes | killed by |
|---|---|---|
| **LU1** | `bc` without `- g_lp.d_out` | LT1 |
| **LU2** | `bc` without `- (np + nr + nh) * g_lp.s_out` | LT1 |
| **LU3** | `sp_acc` not zeroed after a line | LT1 |
| **LU4** | `e2` without `- np * s_in` | LT1 |
| **LU5** | `lp_ebin` shifted by one bin | LT2 |
| **LU6** | the underflow bin adds `e` instead of `-e` | LT2, LT7 |
| **LU7** | the pairing ignores the serial contiguity | LT3 |
| **LU8** | a reset-only record counted as a line | LT3 |
| **LU9** | an uncounted field merged | LT4 |
| **LU10** | an ON class merges its histograms | LT4 |
| **LU11** | `bad` not raised for a second `begin` of one kind | LT5 |
| **LU12** | the wrapper drops `ctx` | LT8 |
| **LU13** | the clock-read seam of LT11 writes the machine (the positive control) | LT11 |

Counts: **LT1–LT11; 13 unit and live mutants (LU1–LU13); 48 + 13 = 61 mutants in all** (LU13 is killed by a live test on the host with the ROM).

### 5.4 The existing checks (run; five assertions amended, §2.8)

Run on the K-LP build and the scratch tree: `check_smp_release.sh` (R0535's 30 rules, unedited, valid on K-LP objects as on K-BAR's: **B18 of R0536 covers `smp_idle`**, which neither this release nor those rules touch); `check_pmu_confinement.sh` (unedited; `smp_lprof.c` names no PMU register); `check_substrate_probe.sh`; `check_kbd_reset.sh`; `check_input_boundary.sh`; `check_board_hash.sh`; `check_bus_discipline.sh`; `check_denise_structure.sh`; `check_denise_process_structure.sh`; `check_hash_coverage.sh`; `check_component_observation.sh` (**R16 (a) amended**, every other row unedited: R1–R3, R6, R7, R12–R15 over `am_bus.c`, including R15 (f)/(h) over `bus_pa_through`, hold with the sites in place [prototype]); `check_smp_barrier.sh` (**B1, B7, B11, B12 amended**; B2–B6, B8–B10, B13, B15–B19 hold [prototype]); the boot-image check on K-LP (40/0); `check_reference_frozen.sh`; the untouched-set intersection (the files R0537 edits, against the files other open releases touch); host `verify` in the Release configuration, as at R0536 (the Debug failure, R-DEBUG-DENISE-MEMCMP, is not this release's). **The Perceptual Oracle is not rerun**: no OFF image changes (J1), and the one model file edited expands to nothing in every build the Oracle uses; LT11 shows the ON machine's barrier-hash stream equals the OFF one's.

### 5.5 No machine-visible change — shown, not asserted

Three independent proofs, the strongest first: **(i) the OFF images are byte-identical** (§5.1: five configurations by hash, R0536's frozen image reproduced, `am_bus.c`'s non-LTO object byte-identical, its preprocessed token stream equal); **(ii) the ON machine's complete barrier-hash stream equals the OFF machine's** over 150 fields of *Kickstart 1.3* with the real accounting code as the provider (LT11, with a positive control that differs); **(iii) the structural footprint**: the model changes by seven added lines whose OFF expansion is empty (LP2, LP5, LP6), the four prototypes take no pointer (LP1), so no model object can be written through them, and the HAL unit calls nothing of the machine (LP7, LP8). **What these do not show**, stated: that a stamp does not change the machine's *timing* on the board — it does, by its calibrated cost, which is what the calibration measures, and by cache and predictor effects it cannot (R-LPROF-WARM). Timing is not the machine's state (Manifest §4.4: the quantum is the line, and nothing the machine computes depends on the host's clock); the claim is that no machine value changes.

---

## 6. The board sitting (Francesco's; the Italian run sheet is written at Gate 4)

**Never attempted, simulated or reported by the session** (CLAUDE.md's named exception). Gate 1 specifies; Francesco sits.

### 6.1 The images, and the card

**Three kernels from one source** (Francesco's Q3: *State of the Art*, *Capricorn One*, *Workbench 1.3*): K-LP (`-DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON -DAMINDS_LINE_PROFILE=ON`, Kickstart bench), built from one clean commit — the Gate 3 commit — on the host, in three build directories that differ only in the image name and the diskette name (a configure-time string; the ADF itself is read from the card at run time). The recipe is R0536's with the three names (`CMakeLists.txt:362-371` for the diskette name):

```sh
cd /home/francesco/projects/Aminds
for t in "sota|State of the Art (Spaceballs).adf" "capricorn|Capricorn One (Cydonia).adf" "wb13|Wb13_1.adf"; do
  n="${t%%|*}"; d="${t#*|}"
  cmake -B "build-r0537-k-lp-$n" -S src/hal/rpi4 \
        -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
        -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
        -DAMINDS_IMAGE_NAME="r0537-k-lp-$n" -DAMINDS_DISK_IMAGE="$d" \
        -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
        -DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON -DAMINDS_LINE_PROFILE=ON
  cmake --build "build-r0537-k-lp-$n" -j4
done
```

The banner's configuration must hold `kickstart=yes`, `smp=on`, `smp-bar=on`, `line-profile=on` and the title's `disk=` (the capture is attributed by it; the Gate 4 notes record each image's size and SHA-256). The three kernels' `.text` size is equal and the disassembly with address operands masked is equal (§0.9, Gate 3 shows it); **no figure of one kernel is used for another**: each title has its own OFF classes (`r` and `S` are read per title, R-BAR-HEAVIEST).

**The card**: `/aminds/disks/` holds, for each boot, exactly the one ADF of the title with exactly that name (the others in a folder, which the loader ignores: the arrangement of R0532's and R0536's sittings); the firmware files and `config.txt` unchanged since R0536's sitting (no `armstub*.bin`).

### 6.2 Preconditions (gestures)

The capture open **before** power (picocom 115200 8N1, as R0535's and R0536's captures; its header opens each file); **hands off**: no keyboard, no mouse, no joystick, nothing on the Pico; HDMI connected, nothing changed during the run; a cold start (power removed, then restored) for each boot; **the card holds the title's ADF alone before each boot** (the card is changed between boots, power off).

### 6.3 Steps (four boots)

| boot | image | captured to | file |
|---|---|---|---|
| 1 | `r0537-k-lp-sota` | the **`t=180s`** status line and the six `[LP] t=180s …` lines after it | `logs/r0537_sota_1.log` |
| 2 | `r0537-k-lp-sota`, a second cold start | the same | `logs/r0537_sota_2.log` |
| 3 | `r0537-k-lp-capricorn` | the **`t=205s`** status line and its six `[LP]` lines (Francesco's Q3: *Capricorn One*'s `$2000` phase is at fields 8,750–10,000, `t` = 175–200 s on the `t=` clock: R0500's `demo_reprofile.md` §0, quoted in G0 §5.2) | `logs/r0537_capricorn_1.log` |
| 4 | `r0537-k-lp-wb13` | the **`t=180s`** status line and its six `[LP]` lines | `logs/r0537_wb13_1.log` |

**The stop is keyed to the `t=` clock**, the clock R-UART-RX-DAMAGE's onset was measured on (S3 after `t=215s`, S3b after `t=235s`; `SMP_SUBSTRATE_MILESTONE_STATE.md`'s row), and the run sheet says so: R0536's deviation 1 (`gate4_board_sitting.md` §8) was a sheet that said "175 s" without saying which clock. At `ratio` ≈ 83 a `t=180s` capture is ≈ 3.6 min of machine running, a `t=205s` capture ≈ 4.1 min, plus the boot, the calibration (a few milliseconds) and the print stalls of §3.3 (≈ 1–2 s a window at most) [estimated, not measured]. Boot 3 is therefore at the edge of the onset on any reading of the clock; **R-UART-RX-DAMAGE is Francesco's** and the pass rule (L7) is written so that a damaged tail costs the windows after the first malformed line and not the sitting. Per boot: power on; leave the machine alone; stop the capture when the named `[LP] … md` line has been printed; save under the name above; read the banner's configuration line before the next boot.

### 6.4 Before anything is committed (R0534's A9 rule)

`bash releases/R0537_Line_Profile/tests/host/check_log_grammar.sh logs/r0537_<title>_<n>.log` on each original (L7); the committed copies keep the provenance header of R0536's captures (image name, size, SHA-256, source commit, date, card state as reported, the saved name, NULs and CRs removed, nothing else), **without repeating the banner's configuration in the header**. Then `python3 -I -B releases/R0537_Line_Profile/tests/host/lprof_sitting_rule.py logs/r0537_*.log` prints L1–L7 and the recorded tables (§7.1).

### 6.5 The pass rule — validity only, pre-declared, falsifiable

A **window** is a status line with its `bar:` and `lp:` fields and the six `[LP]` lines after it. Windows with **`t ≥ 30 s`** count (the first 25 s hold the boot, the disk load and the first screens; R0536's steady state was `t` = 65–120 s, and R0538 needs the heaviest phase *as measured*, so every window of the capture is recorded and the rule is evaluated over all of them). A window is **valid** (L5) when its `aw:` block has `late` equal to `fields` and its `throttled=0x00000000`. L1–L4 are evaluated over valid windows.

| rule | holds when |
|---|---|
| **L1 release** | in every boot: `smp=3/3` on every status line; no `WARNING smp:`; no `[SMP] FATAL`; the three `[SMP]` core lines `arrived` (R0536's P1) |
| **L2 the barrier instrument is sound** | R0536's P2, P3 and P4 hold unchanged in every boot: eighteen `B2` lines, `chk=0`, `to=0`; and in every valid window `to=0`, `dead=0x0`, `ms` ≤ `rd`/100 per ON class, `nf` ≥ 40 for each class, `rl` rounds > 0 |
| **L3 closure** | in every valid window and for each class `c` with `nf` > 0: `|ΣI_c + ΣD'_c − cpl_c × lines_c| ≤ 0.002 × cpl_c × lines_c`, where `ΣI_c`, `ΣD'_c` are the second and third numbers of the class's `lp:` group and `cpl_c`, `lines_c` the second and third of its `bar:` group. **The two sides are independent stamps**: `ΣI + ΣD'` is the profile's replay-to-replay and replay-length time, `cpl × lines` is R0536's boundary-to-boundary PMU difference, so a line the profile drops or counts twice makes them differ (a closure of `B + D + P + R + H = I` alone would be vacuous: `B` is a residual). *Derivation of the tolerance*: over a field of `L` lines, `Σ_{j≤L}(I_j + D_j)` runs from the previous field's last replay end to this field's last replay end, while the boundary reads run from the previous field's boundary read to this one's; the two differ by `δ_L − δ_0`, the difference of two replay-end-to-boundary-read latencies (a few hundred cycles in the ON classes, where the shadow's `X` precedes the read, a few tens in the OFF classes), over a field of ≈ 36,000,000 cycles: ≈ 10⁻⁵. 0.2 % is a hundred times that and about one line in 500 **[Superseded for the verdict, R0537 Gate 5, 2026-10-10: Francesco's ruling "L3: a" (ADR-0076 D9 annotation; `docs/gate4_board_sitting.md` §4.3-4.4).** L3 is evaluated over the **four classes summed per window**, `|Σ_c(ΣI_c + ΣD'_c) − Σ_c cpl_c × lines_c| ≤ 0.002 × Σ_c cpl_c × lines_c`, tolerance 0.2 % kept; the per-class errors are printed with **no tolerance**. The rule was changed **after the data that fails the per-class form was seen** (State of the Art, two class-windows at 0.0025, deterministic); the per-class form above was not met and is kept as written. The derivation of the tolerance above assumed a lag of a few hundred cycles per class; in State of the Art it is far larger within a class and telescopes over the four.**]** |
| **L4 coverage and bookkeeping** | in every valid window: `n_A + n_B + n_1 + n_3 + ro` equals the sum of the four classes' `lines` of the `bar:` field **exactly** (the sums: `ro` is pooled over the classes, so a class's `n` equals its `lines` only when `ro` = 0); the **unpaired lines `u = Σn − pr`** satisfy `ro − 1 ≤ u ≤ ro + 1`; `neg` = 0; and `bad` = 0 on **every** status line of the boot (it is cumulative). *Why `u` is `ro` ± 1* (C8): a line is unpaired when the record before it was reset-only (or the serials are not consecutive); a window's counted fields are contiguous, entered after dropped fields (the 32 behind a print, or the boot's first field) and left into the next print's dropped fields. A reset-only record that is the last record before the window's entry leaves its unpaired line as the window's first line (`u` = `ro` + 1 for it: the reset-only record itself was dropped); one that is the last record before the exit leaves its unpaired line in the dropped fields (`u` = `ro` − 1). Both edges together cancel. A window with `ro` ≥ 2 is read by hand (consecutive reset-only records would lower `u` further) |
| **L5 windows** | in each boot at least **20 of the windows with `t ≥ 30 s`** are valid (of 31 for a capture to `t=180s`, of 36 to `t=205s`); L1 and L2's per-boot parts are evaluated over the whole capture |
| **L6 the calibration** | each boot has exactly one `[LP] cal` and one `[LP] begin` line; `d_in` and `s_in` have `min > 0` and `max ≤ 2 × min`; `d_tot ≥ d_in`, `s_tot ≥ s_in`; `merge > 0`; `elo`, `esh`, `enb`, `msh`, `mnb`, `groups` are the specification's |
| **L7 grammar** | `check_log_grammar.sh` passes on each original before anything is committed (§6.4). **A capture damaged after its banner** (a malformed line, a missing `[LP]` line) fails L7 for the windows from the first damaged line on; the windows before it stay valid, count toward L5 and are recorded, and the damage is recorded as a finding for R-UART-RX-DAMAGE, not as a failed sitting — **a rule that can be falsified by the receive path alone would test the USB adapter**. A damage before `t=180s` in a boot of the decisive title (*State of the Art*) repeats that boot |

**Recorded, not judged** (the tables `lprof_sitting_rule.py` prints): per boot and window, the four classes' lines, `cpl`, and the profile's `D̄ = ΣD'/n`, `Ī = ΣI/n`, `P̄`, `R̄`, `H̄` (raw sums over `n`), `np/n`, `nr/n`, `nh/n`; `B̄_c = (ΣI − ΣP' − ΣR' − ΣH')/n` uncorrected, and corrected with the printed calibration; the share `ΣD'/(ΣI + ΣD')` per class; the OFF classes' `e`-histograms (the four groupings), the marginals, the used record sizes (`rec`), `ro`, `pr`; the ON-minus-OFF difference of `B̄` beside the same boot's `xsv/lines + C`; the two *State of the Art* boots' spread; the three titles' windows side by side. **No threshold on `D`, `B`, `e` or `G`**: R0532's pass rule grew thresholds and an attribution bill and needed six Gate 2 attempts; this one asks only whether the instrument measured soundly.

### 6.6 Predictions written down beforehand, and what each outcome means

Predictions (to be confirmed or falsified by the sitting; a falsified one is a **finding for Francesco**, not a failed release), all [hypothesis]:

| # | prediction | source |
|---|---|---|
| Y1 | `ΣD'/(ΣI + ΣD')` over the OFF classes, pooled over the valid windows of *State of the Art*, between **20 % and 40 %** | the Reference's host gprof shares, 26.37–32.50 % (R0500 `demo_reprofile.md:22`, `workbench_profile.md:38`, as G0 §0 correction 1 quotes them): host figures for the cycle-exact Reference, the only Denise-specific shares in the record |
| Y2 | fewer than **5 %** of the OFF lines have `e¹ + 400 > 0` — i.e. the counts in bins with index ≥ 61 (`e ≥ −384`, the nearest bin edge above −400) plus the overflow count, over `n` (the pooled `e` line's `n`) | none; it is the quantity the decision turns on (G0 §5.3) |
| Y3 | the difference of the corrected `B̄` between class `1` and the OFF classes (pooled), in *State of the Art*, is within **±300 cycles of the same boot's `X/line + C` for class `1`** — computed inside K-LP's own `bar:` data as `xsv_1/lines_1 + C_1`, with `C_1 = cpl_1 − (cpl_A + cpl_B)/2 − xsv_1/lines_1` (ADR-0075 D7.4), i.e. the whole-line difference `cpl_1 − (cpl_A + cpl_B)/2` of the same window — and the difference of `D̄` between the same classes within ±150 of 0 | R0536's measurement: the shadow's cost lands in the bus line, not in the replay (R0536 measured 731.4 and 733.0 in K-BAR, `gate4_board_sitting.md` §5.3; **nothing is compared across images**, the figure here is K-LP's own — blind Gate 2, minor note) |

| outcome | meaning |
|---|---|
| L1–L7 hold | the profile is sound on this image; the numbers go to R0538, which computes `G` from them under Francesco's Q4 rule; **no go/no-go is made here** |
| L1 or L2 fails | R0535's release or R0536's instrument has regressed with the option on: stop; those releases' step markers diagnose |
| L3 fails | the profile loses or double-counts time or lines (or the counted rule differs from R0536's): the bookkeeping is wrong; the unit tests and LP11 say where; the histograms are not used |
| L4 fails | `bad`: an unbalanced site (LP2, LP13, the sites in the disassembly); `neg`: the calibration is wrong or the pairing is; `Σn + ro` ≠ `Σlines`: a line was stamped twice or lost; `u` outside `ro ± 1`: pairings lost |
| L5 fails (fewer than 20 valid windows) | the governor waited or the board throttled: repeat the boot; the cause (`late`, `throttled`) is in the capture |
| L6 fails | the calibration loop was disturbed: repeat the boot |
| L7 fails | the capture is not committed (or its tail is not used, §6.5): the grammar or the code is wrong, or the receive path damaged it |
| a falsified prediction | recorded with the number; a finding for Francesco. **Y2 falsified is the one R0538 most needs: a large fraction of lines in which Denise would be critical** |

## 7. What R0538 takes from the captures; acceptance

### 7.1 The data, exactly

From each valid window (`t ≥ 30 s`) of each boot of each title, as printed numbers (R0538 computes; R0537 decides nothing):

1. **From `[BAR] B begin`**: `cal` (R0536's bracket, cycles). **From Part A's lines**: `rt-*`, `ping-*`, `star-*` (R0536 Gate 4 §4's table) and `xd50/xd99/xdmax`. **From the `bar:` field**: per class `nf/cpl/lines`; for the ON classes `nbv/xsv/x50/x99/xmax`; `xd=`, `wt=`, `rl=`. These give `S_raw = Σ cpl_OFF/n`, `X̄`, `C` (R0536 ADR D7.4: `C_k = cpl_k − (cpl_A + cpl_B)/2 − xsv_k/lines_k`) and `x_d`'s range.
2. **From `[LP] cal`**: `d_in`, `d_tot`, `s_in`, `s_tot`, `merge` — **the profile's own cost** (Q5 (a)): per line `κ = d_tot + ((np + nr + nh)/n) × s_tot + merge/(Σlines/Σnf)`, computed from the window's own printed `np`, `nr`, `nh` and `n` and R0536's `lines`/`nf`. It is the cost of the profile's code in a warm loop, a **lower bound** of its cost in the machine (R-LPROF-WARM). **`S = S_raw − κ`.**
3. **From the `lp:` field**: per class `n`, `ΣI`, `ΣD'`, `ΣP'`, `ΣR'`, `ΣH'`, `np`, `nr`, `nh`; `rec` (`Σn_entries/Σn_words/max/max`: the used record sizes, R-BAR-RECSIZE), `ro`, `pr`, `neg`, `bad`.
4. **From the six `[LP]` lines**: the OFF classes' `e¹…e⁴` histograms (`n`, `u`, `o`, the bins) and the marginals of `B` and `D`.

### 7.2 The formula (G0 §6, restated and made exact)

For a grouping `g ∈ {1,2,3,4}` and an `x ∈ {x_d p50, p99, max}` (R0536: ≈ 390, ≈ 1,400–1,670, ≤ 4,350 cycles in the running machine; 223–251 idle):

- `B̄ = (ΣI − ΣP' − ΣR' − ΣH')/n − d_out − ((np+nr+nh)/n)·s_out` over the OFF classes, with `d_out = d_tot − d_in` and `s_out = s_tot − s_in`;
- `Stall^g(x) = (1/n_e) · [ Σ_{bins} count_b · max(0, e_b + x − C) + (the overflow bin: Σ e + o·(x − C)) ]`, `e_b = −8192 + 128·b + 64` the bin midpoint, the underflow bin contributing 0 (exact for `x ≤ 8,192`), `n_e` = the `e` line's `n`;
- `T̄^g(x) = B̄ + X̄ + C + Stall^g(x)`, and `G^g(x) = S / T̄^g(x)`;
- the beside core's load `ρ^g = mean(Y^g)/T̄^g` with `mean(Y^g)` from the sums (`D̄`, `+P̄`, `+R̄`, `+H̄`, each less its span in-bracket cost): `ρ^g` < 1 is required for the pipeline to hold; above 1 the beside core is the bottleneck;
- with Francesco's Q4 rule (R0533): **go iff `G ≥ 100/r` and `G > 1 + δ`** on the heaviest phase of the acceptance set as measured, where `r = 100 × 96,450 / S` from the same title's OFF classes and `100/r = S/96,450`: `G ≥ 100/r` is `T̄^g ≤ 96,450`, the real-time line (G0 §6.3). `δ` collects `κ`'s lower-bound character, `cal`, `C`'s standard error and biases (R-BAR-SERIAL, R-BAR-SCHED), the boots' spread, `x_d`'s range, the write side if it matters (R-BAR-WRITESIDE, Q4: measured only if `G` lies within `δ` of the bar).

**This release makes none of the computations above a rule and none of the decision.** Two clarifications to G0 §6.2: `B̄` is the **OFF classes'**, never the ON classes' (which contain `X`); and `S` is the OFF classes' `cpl` less the profile's own cost, the unprofiled machine's serial line.

### 7.3 Acceptance (Gate 4)

- **A1** the blind Gate 2 passes and Francesco ratifies ADR-0076 (A-Q1 and A-Q2 answered).
- **A2** `tests/check_line_profile.sh`: **13 rules, 0 failed, no SKIP**, on the real K-LP build directory; `mutate_lprof.sh`: **61 of 61 killed** (LU13 on a host with the ROM).
- **A3** the unit tests LT1–LT11 pass; LT11 on a host with the ROM.
- **A4** OFF identity: the five configurations equal the base, K-BAR equals `509263cd…` (§5.1).
- **A5** R0535's 30 rules on the K-LP build; the existing checks of §5.4 with the five amended assertions; the boot-image check on K-LP.
- **A6** host `verify` rc 0 (Release); `check_reference_frozen.sh`; the untouched-set intersection empty.
- **A7** the Italian run sheet and the grammar tooling exist before the sitting; each image's size and SHA-256 are recorded; the three kernels' masked disassembly is shown equal.
- **A8** the sitting: L1–L7 hold on the decisive title's two boots and on the other two (L7 as §6.5 says); the originals are committed with provenance; the recorded tables are written; Y1–Y3 are marked.

## 8. The defect classes of R0535's and R0536's blind reviews, and where this draft closes each

(From `releases/R0536_Barrier_Instrument/docs/gate2_blind_review_1.md` and `_2.md`, and R0535's `gate2_blind_review_1.md`; a blind Gate 2 is asked to find what these did not.)

| finding class | closed here by |
|---|---|
| **a citation that does not carry its claim** (R0535 BL-1; R0536 BL-2) | every `file:line` of the ADR and of this specification was opened and its sentence read; a script (`docs/prototype/`, Gate 1's notes) checks that each cited line exists and each quoted phrase occurs in the cited file; four of Gate 0's citations were off or wrong and are corrected (§0.10, the `:1305` of the refusal, `:437` and `:362-371` of CMake, "ADR-0008 sanctioned E-PROF") |
| **a ratified sentence changed without being named** (R0535 BL-2; R0536 BL-2) | the ADR's Amends list names every text changed: ADR-0066 A1.D8 (E-LPROF beside E-PROF), ADR-0057 D6.0 (the console class), ADR-0075 D1.3 (B11's claim, Amends 5a) and D9 (a second caller of the cycle read, 5b), D10 (the `[LP]` run and ` lp:` after ` bar:`) and D11.2, ADR-0072 D10 and R16 (a), R0536's checks B1, B7, B11, B12, ADR-0074 D10 ((ii)–(iii)'s status order), the milestone file's rows; each quoted, with the annotation drafted — **the ADR's Amends list and this row name the same set** (revision 2; revision 1 named "ADR-0075 D1/D7.1" here and D10 and D11.2 there, blind Gate 2, C4) |
| **a ratification stated more broadly than given** (R0535 BL-3; R0536 BL-3) | the Status line: Francesco's five answers of 2026-10-10 are decisions on Gate 0's questions, **not** a ratification; A-Q1 asks for that |
| **counts that were not true** (R0535 C2; R0536 C2) | the counts come from one table (§5.2: 13 rules, 48 structural mutants; §5.3: 13 more); a script recounts them from the tables |
| **object rules that `-O3` could break** (R0535 C3) | §5.2's preamble: mnemonics, symbols and the containing function only; the one rule that depends on inlining (LP13) fails loudly with the set it found; the run-time `bad` counter complements the static rules (a bracket that the compiler unbalanced cannot hide) |
| **constants copied without a checked tie** (R0535 C1; R0536 C6) | the class numbering (`smp_bar.c`'s `_Static_assert`), the span kind (`smp_lprof.h`'s), the ranges (`smp_lprof.h`'s), the `[LP] begin` line (built from the macros) and the grammar's `L2` (LP10); the counted rule is **one condition** shared with R0536, not a copy (J7, MS44) |
| **an oracle that cannot see the failure it claims** (R0536 C-A) | LT11's positive control (a stamp that writes the machine: the hash differs, prototype); LT1's independent binning of the scripted truth; LU1–LU13 each name the test that kills them; L3's two sides are independent stamps (a closure by construction would be vacuous) |
| **a rule's precondition not stated** | the calibration is warm (R-LPROF-WARM); the bin-error bound holds for `x ≤ 8,192` (§0.3); `B` is a residual by design (G0 §3.2) |
| **a prediction without its source** | §6.6 gives each prediction its source or says none |
| **a wrong statement about what a check covers** (R0536 BL-3) | the five amended assertions are named with their lines; the existing checks that pass are listed with what they do not read (R0535's rules do not read `smp_idle` on K-BAR; B18 does) |
| **the Release Document stale** (R0535 C8) | updated in this Gate: the Gates table and the "Gate 1" section |

## 9. Out of scope

The go/no-go computation and decision (R0538); any machine work on a secondary; the write side (R-BAR-WRITESIDE, Q4: not in R0537, measured by R0538 only if `G` lies within `δ` of the bar); the GIC (R0539); `H^model` and the audio sample callback (§0.1, §0.7); per-colour-clock profiling (E-PROF's); Paula's used record length (§0.11, A-Q2); flipping `AMINDS_SMP`, `AMINDS_SMP_BARRIER` or `AMINDS_LINE_PROFILE` on by default (R-SMP-FLIP); lifting `-mgeneral-regs-only`; core 0's FP/SIMD (R-SMP-FP0); any change to `reference/`, to `src/machine/` beyond `am_bus.c`'s seven lines, or to `include/aminds/` beyond the one new header.
