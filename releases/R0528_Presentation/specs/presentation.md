# R0528 — specification: the presentation log, its producer and drain, the check's row (17), the tests and the Gate 4 acceptance (against ADR-0072, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy's default). Gate 1, 2026-10-06.

The authority is Manifest v2.1 §15.6, §16.3, §17.3, then ADR-0072 (`docs/adr_0072_draft.md`; **this file is a specification against ADR-0072 and takes effect only if Francesco ratifies it**), then the Release Document, then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with ADR-0072 or the Release Document is a defect of this file, to be repaired here, not worked around. Every quotation and `file:line` below is checked by `docs/check_citations.py` (`python3 releases/R0528_Presentation/docs/check_citations.py` from the repository root; exit 0), which also recomputes the sweeps and the figures this file states.

**Gate 3 edits** (the Release Document's list, made exact): `include/aminds/am_present.h` (new), `am_bus.h`, `am_machine.h`, `am_chipset.h`, `am_denise.h`, `am_display_sink.h`, `am_audio_sink.h`; `src/machine/am_bus.c`, `am_machine.c`, `am_denise.c`; `tools/refexport/refexport.c`; `src/hal/rpi4/main.c`, `guest.c`, `mmu.h` (comment); `tests/check_component_observation.sh`; `tests/check_input_integration.sh` (§4, found by this Gate's sweep); `tests/machine/test_disk_drive.c`; the root `CMakeLists.txt` (the new tests and their `verify` lines); and files under `releases/R0528_Presentation/`. **New tests go in `releases/R0528_Presentation/tests/host/`** and nowhere else.

## 1. Data and function changes

### 1.1 The declarations (`include/aminds/am_present.h`)

The block below is the contract; `check_citations.py` compiles it (`gcc -std=c11 -Wall -Werror`) and prints the sizes the ADR states.

<!-- PRESENT_H_BEGIN -->
```c
#include <stdint.h>
#ifndef AM_PRES_ROWS                      /* test-only override (T-FULL builds 64); the shipped value is 512 */
#define AM_PRES_ROWS            512u      /* a power of two: twice the acceptance set's peak of 229, rounded up (ADR-0072 D5) */
#endif
#define AM_PRES_SAMPLES        4096u      /* a power of two: the device ring's depth (am_audio_rpi4.h:54-55) */
_Static_assert((AM_PRES_ROWS & (AM_PRES_ROWS - 1u)) == 0u, "the counters are free-running: a power of two keeps the slot continuous across the 2^32 wrap");
_Static_assert((AM_PRES_SAMPLES & (AM_PRES_SAMPLES - 1u)) == 0u, "likewise");
#define AM_PRES_F_END_OF_FIELD    1u      /* the marker: HEAD's on_frame guard held at the append */
#define AM_PRES_F_RESET_LINE      2u      /* a RESET instruction executed in this line (D7) */
typedef struct am_pres_row {
    uint64_t serial;
    uint32_t frame;
    uint16_t vpos, units;
    uint8_t  lace, lof;                   /* the marker's only: the new field's flops, as they stand after the wrap tick; zero in every other row */
    uint8_t  flags, pad;
    uint16_t colour[912];
} am_pres_row_t;
typedef struct am_pres_sample { int16_t left, right; } am_pres_sample_t;
typedef struct am_present_log {
    am_pres_row_t    rows[AM_PRES_ROWS];
    am_pres_sample_t smp[AM_PRES_SAMPLES];
    uint32_t row_w, smp_w;                /* the producer's: written only by bus_pres_push_row / bus_pres_push_sample */
    uint32_t row_r, smp_r;                /* the drain's: written only by am_bus_present */
    uint32_t row_peak, smp_peak;          /* the producer's: the highest fill seen (instrument) */
    uint64_t inline_drains;               /* the producer's: bus_pres_make_room only */
    uint8_t  draining;                    /* the drain's */
    uint8_t  field_lace, field_lof;       /* the drain's: the marker's parity, set immediately before on_frame */
} am_present_log_t;
```
<!-- PRESENT_H_END -->

**Sizes (compiled by the check):** `sizeof(am_pres_row_t)` = 1,848 bytes; `sizeof(am_present_log_t)` = **962,600** bytes (512 rows, 4,096 samples, the counters).

Words added elsewhere: `am_display_line_t.flags` (`uint8_t`, appended after `serial`; bit 0 = a `RESET` instruction executed in this line); `am_den_row_t.flags` (the same bit, written by the replay); `am_denise_t.reset_instr_seen` (the replay's latch); `am_bus_t.pres` (`struct am_present_log *`, appended after `fields_closed`). **Gate 1's compiler figures** (a scratch copy of the headers with exactly these four members added; `check_citations.py` recomputes them): `sizeof(am_machine_t)` 1,485,984 → **1,486,008** (+24: `am_bus_t` 192 → 200, `am_denise_t` 15,704 → 15,720, `am_den_row_t` 3,664 → 3,672, `am_display_line_t` 40 → 48). Gate 3 re-reads them from the real change.

### 1.2 What each function does

| where | function | change |
|---|---|---|
| `am_bus.c` | `am_bus_present_start(bus, log)` (new) | refuses (`AM_ERROR_INVALID_ARGUMENT`) a NULL bus or log, a bus not initialised, a log already attached (`bus->pres != NULL`: this also refuses the call from inside a logged machine's callback) and a deferred schedule (`bus->den_defer`); otherwise first runs the synchronisation an audio-sink attach runs (`am_bus_paula_sync`, as `bus_audio_change`, `am_bus.c:909`, so nothing produced earlier is delivered after the start), then `memset(log, 0, sizeof *log)` and `bus->pres = log`. **The pending case is not exercised by the prototype** (it started the log with nothing pending); a unit assertion covers it (T-NOLOG, case (d)) |
| `am_bus.c` | `bus_pres_make_room(bus)` (new, static) | when the row ring (`row_w - row_r >= AM_PRES_ROWS`) or the sample ring is full: `inline_drains++`, `am_bus_present(bus)` — **the one call of a sink inside `enter_one_cck`'s reach, E-PRES-FULL**; if still full afterwards (unreachable: D4) `bus->chipset->den_record_overflow = 1u` and the caller appends nothing |
| `am_bus.c` | `bus_pres_push_row(bus, line)` (new, static) | `bus_pres_make_room`; then the slot `rows[row_w & (AM_PRES_ROWS - 1u)]`: `serial`, `frame`, `vpos`, `units` (clamped to 912), `colour[0..units)` copied, `lace`/`lof` from `bus->timing` **only when the END_OF_FIELD flag is set** (else 0), `flags` = END_OF_FIELD (the guard below) \| RESET_LINE (`line->flags & 1u`); `row_w++`; `row_peak` = max(`row_peak`, `row_w - row_r`) |
| `am_bus.c` | `bus_pres_push_sample(bus, left, right)` (new, static) | `bus_pres_make_room`; `smp[smp_w & (AM_PRES_SAMPLES - 1u)]` = `(left, right)`; `smp_w++`; `smp_peak` as above |
| `am_bus.c` | `am_bus_deliver_rows` | before the in-clock branch: `if (bus->pres != NULL) { if (deliver) bus_pres_push_row(bus, &line); am_denise_ring_release(bus->denise); continue; }` with HEAD's own `deliver` (`units != 0u && bus->display != NULL`, `am_bus.c:1381`); the marker flag is HEAD's `on_frame` guard evaluated at the append: `bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL` (`am_bus.c:1385`). `bus->den_rows_delivered++` stays. The in-clock branch is unchanged |
| `am_bus.c` | `am_bus_deliver_samples` | `if (bus->pres != NULL) bus_pres_push_sample(bus, s.left, s.right); else bus->audio->on_sample(...)`, inside HEAD's `bus->audio != NULL && bus->audio->on_sample != NULL` guard (`am_bus.c:1484`); `paula_ring_r++` stays before the append |
| `am_bus.c` | `am_bus_present(bus)` (new) | returns at once if `bus->pres == NULL` or `draining`; sets `draining`; **all samples** (`smp_r != smp_w`: read the slot, `smp_r++`, then `on_sample` if the audio sink and its callback are attached); **then all rows** (`row_r != row_w`: build the `am_display_line_t` from the slot with `code = sprites = NULL` and `flags = (row flags >> 1) & 1u`; `on_line` if attached; if the marker flag is set and `on_frame` is attached: `field_lace`, `field_lof` := the slot's, then `on_frame`; **then** `row_r++`); clears `draining`. The slot is the log's for the callbacks only (D4) |
| `am_bus.c` | `am_bus_display_attach`, `am_bus_display_detach`, `bus_audio_change` | each refuses (`AM_ERROR_INVALID_ARGUMENT`) while `bus->pres != NULL && bus->pres->draining`; each calls `am_bus_present(bus)` after its own synchronisation and before `bus->display`/`bus->audio` changes. **The display half's drain is not in the prototype** (the log is empty between steps, so it changes nothing observable except after a failed step) |
| `am_bus.c` | `am_bus_den_defer` | first statement: `if (bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;` (R-PRES-DEFER) |
| `am_machine.c` | `am_machine_step` | first statement, before the close counters are zeroed (`am_machine.c:317-321`): refuse (`AM_ERROR_INVALID_ARGUMENT`) while draining; **last statement before `return AM_OK`** (after the boundary's merge and delivery, `:335-342`): `am_bus_present(&machine->bus)`. A step that returns an error returns before it (D3, C-PRES-ERR) |
| `am_machine.c` | `am_machine_reset` | the refusal at `:182` becomes `paula_delivering \|\| (pres != NULL && pres->draining)`; at the end, after the capacity check and before `return AM_OK`: `am_bus_present(&machine->bus)` |
| `am_machine.c` | `am_machine_present_start(machine, log)` (new) | NULL/uninitialised machine refused; forwards to `am_bus_present_start`. **There is no public `am_machine_present`**: a harness that advances the bus without a step calls `am_bus_present(&m.bus)` (declared in `am_bus.h`) |
| `am_denise.c` | `den_apply_entry` | the `AM_DEN_KIND_RESET_INSTR` case is split from `AM_DEN_KIND_RESET_MACHINE` (they share one case body at `am_denise.c:2044-2047`): after `am_denise_reset(den)` the RESET_INSTR case sets `den->reset_instr_seen = 1u`; RESET_MACHINE does not |
| `am_denise.c` | `am_denise_replay` | at the row (`am_denise.c:2164-2170`): `row->flags = den->reset_instr_seen ? 1u : 0u`; **at the replay's end, row produced or not**: `den->reset_instr_seen = 0u` (not reset by `am_denise_reset`, by the cursor's precedent, `:2021-2023`). `am_denise_ring_peek` and `am_denise_last_row` set `out->flags` from the row (`:2226`, `:2241`) |
| `refexport.c` | `on_line` (new-machine build only, `#ifdef RX_NEW_MACHINE`) | `if (l->flags & 1u) vpos = 0u;` before the hashes (`refexport.c:145`): the Reference's stamp (ADR-0066 D3); `rx_run` calls `am_machine_present_start(&s->m, &g_plog)` after both sinks are attached (`:424-425`), `g_plog` static (`am_present_log_t` is 0.96 MB, off the stack); **no other change**: the F line, the partition and the audio hash are as HEAD's, because every step now drains at its end |
| `main.c` | `ks_on_frame` (new) and the Kickstart image's sink | `g_fb_sink.on_frame = ks_on_frame` on the Kickstart path only (the way `null_sink.on_frame = nullfill_on_frame` is set, `main.c:3559`); `ks_on_frame` runs the governor's per-field work (`gov_field_paced`'s body: instrument arm, `gov_present_and_track`, the lead read) with the **log's** `field_lace`/`field_lof`; `ks_field` loses its first statement (`gov_field_paced(ctx)`, `main.c:2486`); the governor's per-field function takes the parity as an argument (the stages with no log pass `m->timing.lace`/`lof`: `main.c:1252-1253` stays the one pair of timing reads for in-clock paths). **The spellings `check_interlace_gating.sh` pins stay**: `if (!lace \|\| lof) {` once, `am_fb_rpi4_set_field(&g_fb, lace, lof);` once, the flip inside `gov_present_gated`, the controller inside `gov_present_and_track` |
| `main.c`, `guest.c` | the log's storage and attachment | `static am_present_log_t g_pres_log;` in `main.c`; the Kickstart path attaches it with `am_machine_present_start` after the sinks are attached (`guest.c:883-886`), through whichever of a parameter or a setter keeps `guest_run_kickstart`'s other call sites untouched (Gate 3 chooses; `main.c:2187-2196` records why a new parameter was avoided in R0470) |
| `main.c` | `ks_on_status` | prints `pres_inline=<inline_drains> pres_peak=<row_peak>/<smp_peak>` from `g_pres_log` in the same physical line (ADR-0059 D3); reads no machine object |
| headers | `am_display_sink.h:50-57`, `:60-72`; `am_audio_sink.h:77-85`; `am_display_line_t`'s comment (`am_chipset.h:2859-2878`) | contract text: when each callback is called for a logged machine, the borrowed lifetime, `code`/`sprites` NULL, the refusals, `flags` |

## 2. Row (17) of `tests/check_component_observation.sh`, and R14 amended

**Parsing basis: the script's own machinery**, as R12–R15 use it: `slurp`, `strip_all`, `drop_pp`, `parse_tu`, `classify`, `funcs`, `by_unit`, `balanced`, `find_files`, `asg_re`, `stripper_fail` (comments neutered, preprocessor lines dropped, both branches of any `#if` read, statements at brace depth 0, a function's `sig` and `body`). A stripper that yields nothing fails the check that reads that file, with its number. All counts below are over function bodies.

### 2.1 R14 (a), amended where it lives (row (7))

Current (the check's header text for R14, with its comment leaders removed, as `check_citations.py` verifies; the code is `sub r14`): am_bus_deliver_rows calls peek, on_line, release, on_frame once each, in that source order. New: in `am_bus_deliver_rows` the tokens occur exactly as **`am_denise_ring_peek(` ×1, `bus_pres_push_row(` ×1, `am_denise_ring_release(` ×2, `->on_line(` ×1, `->on_frame(` ×1**, in this source order: peek, push, release (the first), `on_line`, release (the second), `on_frame`; **and** `am_bus_present` calls `->on_line(` ×1 then `->on_frame(` ×1 in that order. "No other function calls peek or release" stands. (The prototype's run of the old R14 gave one FAIL — `am_denise_ring_release(` occurs 2 times — which this amendment makes the pinned count: `gate0_research.md` S3.7.)

### 2.2 R16 — where a sink is called, and from where the drain is called

Over every `.c` and `.h` under `src/`, `include/` and `tools/` (`find_files`):

- **(a) the sink invocations are closed-world.** The tokens `->\s*on_line\s*\(`, `->\s*on_frame\s*\(`, `->\s*on_sample\s*\(` occur exactly in: `am_bus_deliver_rows` (`on_line` ×1, `on_frame` ×1), `am_bus_deliver_samples` (`on_sample` ×1) and `am_bus_present` (each ×1); nowhere else (SW1 recomputes today's three hits).
- **(b) the drain's call sites are closed-world.** The token `am_bus_present\s*\(` occurs exactly in `am_bus_display_attach`, `am_bus_display_detach`, `bus_audio_change`, `bus_pres_make_room` (`am_bus.c`) and `am_machine_step`, `am_machine_reset` (`am_machine.c`), once each, and in no function of any other file of `src/` or `tools/`.
- **(c) the inline call has one source.** `bus_pres_make_room\s*\(` is called by `bus_pres_push_row` and `bus_pres_push_sample` once each and by nothing else. **E-PRES-FULL** is the named exception this pin states: the one call in (b) that is reachable from inside `enter_one_cck`; its **expiry is the register row's** (R-PRES-FULL, owner *Components on Cores*): this pin holds the call at one so that nothing else can grow beside it, and the check has **no mechanical trigger for "a second core exists"** (§2.5 item 9).
- **(d) the in-clock branches are guarded, in source order.** In `am_bus_deliver_rows` the first `->on_line(` follows a block beginning `if (bus->pres != NULL)` that contains `continue;`; in `am_bus_deliver_samples` the `->on_sample(` call lies in the `else` of `if (bus->pres != NULL)`.
- **(e) the closed list of sink attach sites** (SW8 recomputes it): `am_machine_attach_display_sink(`, `am_machine_attach_audio_sink(`, `am_bus_display_attach(`, `am_bus_audio_attach(` outside `src/machine` occur exactly at: `guest_run_kickstart` ×2, `rx_run` ×2, `guest_measure_busy` ×2, `guest_measure_pacing` ×2, `guest_play_image` ×1, `kernel_main` ×2 (11 calls). **In `guest_run_kickstart` and `rx_run` each function also contains one `am_machine_present_start(`**; the other four functions are the **named in-clock population**, and a twelfth site, or a missing `am_machine_present_start(`, fails.
- **(f) the refusals exist.** `am_bus_den_defer`'s body begins with `if (bus->pres != NULL)` returning `AM_ERROR_INVALID_ARGUMENT`; `am_bus_present_start`'s body refuses `den_defer` and a non-NULL `pres`.
- **(g) the board's field work.** In `main.c`, `ks_field`'s body contains no `gov_field_paced(`; `ks_on_frame`'s body contains exactly one.

### 2.3 R17 — each word of the log, and Denise's two, has its writers by function

Receiver-agnostic assignments by member name (`=`, compound assignment, `++`, `--`, `memset(` over the log) in every `.c` of `src/` and `tools/`, as R13 does for the ring:

| member | written only in |
|---|---|
| `row_w`, `rows[...]` and the row's members (`serial`, `frame`, `vpos`, `units`, `lace`, `lof`, `flags`, `colour`), `row_peak` | `bus_pres_push_row` |
| `smp_w`, `smp[...]`, `smp_peak` | `bus_pres_push_sample` |
| `inline_drains` | `bus_pres_make_room` |
| `row_r`, `smp_r`, `draining`, `field_lace`, `field_lof` | `am_bus_present` |
| the log as a whole (`memset(`) and `bus->pres` | `am_bus_present_start` |
| `reset_instr_seen` | `den_apply_entry` (set), `am_denise_replay` (clear), `am_denise_init` (clear); **not** `am_denise_reset` |
| the Denise row's `flags` | `am_denise_replay` |

**Reads.** `draining` is read only in `am_bus_present`, `am_machine_step`, `am_machine_reset`, `am_bus_present_start`, `am_bus_display_attach`, `am_bus_display_detach` and `bus_audio_change`; `src/hal` and `tools/` name the log's members only in `ks_on_status` (`inline_drains`, `row_peak`, `smp_peak`) and in `ks_on_frame` (`field_lace`, `field_lof`).

### 2.4 R18 — the driver instruments

Over `guest_run_kickstart` (`guest.c`) and `ks_on_status` (`main.c`):

- **(a) the list.** Every occurrence of `m->` in `guest_run_kickstart` has its member path (up to the first token that is not an identifier, `.`, `->` or an index) in the list of §3.1, **each path at its count**; a new path, or a new site of an existing path, fails.
- **(b) read-only.** No `m->…` occurrence is the target of `=`, a compound assignment, `++` or `--`; `&m->` occurs only as the argument of `am_cia_port_a_pin(` (`&m->chipset.cia_a`, a `const am_cia_t *`, `am_cia.c:401`) and of `am_memory_load_rom(` (`&m->memory`); `m` as a bare argument occurs only in the machine-facing calls `am_machine_init`, `am_machine_reset`, `am_machine_step`, `am_machine_shutdown`, `am_machine_attach_display_sink`, `am_machine_attach_audio_sink`, `am_machine_present_start`, `am_line_attach`, `am_line_watch_init`, `am_line_watch_step`, `am_line_watch_rebase`, `am_machine_line_barriers`.
- **(c) `ks_on_status`** names no machine object (`g_machine`, `m->`); its one input from another process is `kbd_input_port()->refused` (once); it reads the log's words as in §2.3.
- **(d) the E- rows.** E-STATUS-GEN and E-REFUSED are members of (a)'s list; rows (9) and (15) keep pinning them (R8, R11).

### 2.5 What none of R14, R16–R18 enforces (stated, not hidden)

1. **Execution order against source order**: a `continue`, `goto` or early return between the calls passes R14 and breaks the order (T-DIFF sees it on the paths it drives; R0526 recorded the same limit, `check_component_observation.sh`, header item (i)(3)).
2. **What a sink does with a borrowed pointer after the call** (the retention hazard, D4): no check sees it; the contract is the header's text.
3. **The destination of an instrument's read value** (R18): the check pins the paths, the counts and that nothing writes the machine; where a read value is then used is argued from §3.1 (each site is an argument of `put_dec_width`/`ks_put_hex`, a comparison, or the right side of an assignment to a loop local), and a new consumer of an existing local passes.
4. **Memory ordering and the cores** (R-PRES-CORES): R17 pins writers, not ordering.
5. **R16 (d) is textual**: it does not prove the in-clock branch unreachable with a log; T-NOLOG and T-DIFF exercise both branches.
6. **R17 is by member name**, not by object: another structure that reuses a name is read as the log's.
7. **R16 (g) pins that the call sits in `ks_on_frame`, not that `ks_on_frame` is installed** on the sink: the boot check, T-PICT's wiring and the sitting see that.
8. **The expiry of E-PRES-FULL** (R16 (c)) is organisational, as stated there: the check cannot see that a second core has been started.
9. **The prototype's equalities are not these checks' evidence**: R14, R16–R18 are specified here and have not run; they are the first written structural check of the log, and until Gate 3 runs them their strength is the mutants' (§2.6).

### 2.6 Mutants of the check, and controls

The runner is `releases/R0528_Presentation/tests/host/mutate_presentation_check.sh`, as R0524–R0527's are: each mutant is a one-edit scratch copy of the tree after Gate 3, the check must FAIL with the **named rule letter in the message**, and the unmutated tree is the control. Planned (Gate 3 writes the edits; a mutant that cannot be written is declared, not dropped):

| mutant | edit | must fail |
|---|---|---|
| P01 | a sink call back in the clock: `bus->display->on_line(bus->display->ctx, &line);` added in `enter_one_cck` | R16 (a) |
| P02 | `bus->audio->on_sample(bus->audio->ctx, 0, 0);` added in `am_machine_reset` | R16 (a) |
| P03 | `am_bus_present(bus);` added in `enter_one_cck` | R16 (b) |
| P04 | `am_bus_present(` added in `am_machine_line_barriers` | R16 (b) |
| P05 | the drain call removed from `am_machine_step` | R16 (b) |
| P06 | a third caller of `bus_pres_make_room(` (in `am_bus_deliver_samples`) | R16 (c) |
| P07 | the `else` removed in `am_bus_deliver_samples` (both branches call) | R16 (d) |
| P08 | the `continue;` removed from the log branch of `am_bus_deliver_rows` | R16 (d), R14 (a) |
| P09 | a twelfth sink attach site (a new call in `kernel_main`) | R16 (e) |
| P10 | `am_machine_present_start(` removed from `rx_run` | R16 (e) |
| P11 | the refusal removed from `am_bus_den_defer` | R16 (f) |
| P12 | `gov_field_paced(ctx);` restored in `ks_field` | R16 (g) |
| P13 | a second writer of `row_r`: `p->row_r = 0u;` in `bus_pres_push_row` | R17 |
| P14 | `smp_w` written in `am_bus_present` | R17 |
| P15 | `inline_drains++` in `am_bus_present` | R17 |
| P16 | `reset_instr_seen = 0u;` added in `am_denise_reset` | R17 |
| P17 | `row->flags` written in the bus | R17 |
| P18 | `draining` read in `am_bus_deliver_rows` | R17 |
| P19 | an instrument writes: `m->timing.cck = 0u;` in the status block | R18 (b) |
| P20 | a new live read: `m->cpu.stopped` printed in the status block | R18 (a) |
| P21 | a second site of an existing path (`m->timing.cck` read once more) | R18 (a) |
| P22 | `&m->drive` passed to a function in the status block | R18 (b) |
| P23 | `ks_on_status` reads `g_machine.timing.cck` | R18 (c) |
| P24 | peek/push order swapped in `am_bus_deliver_rows` | R14 (a) |
| P25 | the second `am_denise_ring_release(` removed | R14 (a) |
| P26 | `am_bus_present` calls `on_frame` before `on_line` | R14 (a) |
| PN1 | **control:** the unmutated tree | none (all rows PASS) |
| PN2 | **control:** a comment containing every forbidden token (comment-blind) | none |
| PQ1 | **declared, not killable by a check:** the order samples-then-rows swapped in `am_bus_present` | none (§6) |
| PQ2 | **declared:** a sink that retains the borrowed pointer | none (§2.5 (2)) |
| PQ3 | **declared:** an instrument's value passed to a non-UART consumer through a local | none (§2.5 (3)) |

"100 % of the runner's mutants are killed" measures only this list; §2.5 is what the list does not cover.

## 3. The instruments' list (R18 (a))

### 3.1 The paths and counts in `guest_run_kickstart` (`guest.c:806-1160`)

`check_citations.py` recomputes this table from the tree (comment- and string-blind, as the check will):

| path read through `m->` | sites | use |
|---|---|---|
| `chipset.bplcon0` | 1 | printed (status) |
| `chipset.cia_a` | 2 | `am_cia_port_a_pin(&m->chipset.cia_a, 1u)`: the LED, at reset and after every step |
| `chipset.dmacon` | 1 | printed |
| `chipset.dsk_active` | 1 | printed |
| `chipset.dsk_len` | 1 | printed |
| `chipset.dsk_overflows` | 2 | printed, compared with `0xFFFFu` |
| `chipset.dsk_underruns` | 2 | printed, compared |
| `cpu.pc` | 3 | printed; the step's `pc` local |
| `denise.colour[0]` | 1 | printed (`colour00=`) |
| `drive.chng` | 1 | printed |
| `drive.cyl` | 1 | printed |
| `drive.medium` | 1 | `!= NULL` |
| `drive.medium->generation` | 1 | printed (`gen=`, E-STATUS-GEN) |
| `drive.motor` | 1 | printed |
| `drive.side` | 1 | printed |
| `drive.trk_dirty` | 1 | printed |
| `memory` | 1 | `&m->memory` into `am_memory_load_rom` (the one non-read use, (b)) |
| `timing.cck` | 13 | printed; the step length; the window; the status threshold; the rewind guard |
| `timing.frame` | 4 | printed |
| `timing.vpos` | 1 | the board-hash key (`AMINDS_BOARD_HASH`, `g_ks_key_line`) |

That is 20 paths (19 read-only paths and the one `&m->memory`) and **40 sites**. `ks_on_status` (`main.c:1957-2181`) has no machine path.

## 4. Guard assertions that move (quoted current, new given)

Amended where they live, each because a **ratified rule changed** (ADR-0072; CLAUDE.md's one permitted case), the amendment stated in the assertion itself. The sweep that found them: SW9 over `tests/`, `releases/*/tests/`, `tools/` and `src/` for `1485984`, `gov_field_paced`, `gov_present_gated` and `ks_field`.

| where | current | new |
|---|---|---|
| `tests/machine/test_disk_drive.c:1405` | "CHECK(sizeof(am_machine_t) == 1485984u," (`test_disk_drive.c:1405`) and its message "*** sizeof(am_machine_t) is 1,485,984 - the compiler's figure," (`test_disk_drive.c:1406`) | `1486008u`, "is 1,486,008", **the compiler's figure at Gate 3** (Gate 1's is +24, §1.1), and the history sentence gains "R0528 (ADR-0072, Gate 3): was 1,485,984" |
| `tests/machine/test_disk_drive.c:1417` | "CHECK(sizeof(am_drive_t) == 12848u && sizeof(am_machine_t) == 1485984u," (`test_disk_drive.c:1417`) | the same figure; `am_drive_t` stays 12,848 |
| `src/hal/rpi4/main.c:214` | "_Static_assert(sizeof(am_machine_t) == 1485984u," (`main.c:214`) (the comment block `:206-212` states the figure and its history; `mmu.h:22` states it again) | the Gate 3 figure in all three places |
| `tests/check_input_integration.sh` clause (2): "grep -n 'gov_field_paced(ctx)'" (`check_input_integration.sh:97`), the line that finds the governor's call in `ks_field` | "ks_field: the governor first and complete, then the poll, then the port's field-closing boundary" | the governor runs in `ks_on_frame`, inside `am_machine_step`, **before** `ks_field` runs, and `ks_field` is the poll, then the port's field-closing boundary: the clause asserts (i) `ks_field` contains no `gov_field_paced(`, (ii) `ks_on_frame` contains exactly one, (iii) the poll precedes the port boundary in `ks_field`. The text of its header item (2) says why: the order is preserved because the drain is the last statement of the step |
| `tests/check_input_integration.sh` clause (3): "grep -c '^[[:space:]]*gov_field_paced(ctx);'" (`check_input_integration.sh:121`), the line that counts `ks_field`'s own call | `N_ALL - N_DEF - N_SELF` = 3 stage calls | `N_SELF` counts the one call in `ks_on_frame` in whatever spelling Gate 3 gives it; the stages' three run calls stay 3 |
| `tests/check_component_observation.sh` R14 (a) | §2.1 | §2.1 |
| the HASH-EXCLUSIONS table (`am_machine.c:1039-1101`, read by `check_hash_coverage.sh`) | no `am_bus_t.pres` | ` *   am_bus_t.pres - host pointer (the presentation log, ADR-0072: output, not state)` beside `am_bus_t.paula_delivering` (`:1070`) |
| rows (9) and (15) of the check, header text | E-STATUS-GEN, E-REFUSED named "exceptions" | named "members of the instruments' list (ADR-0072 D9)"; the pins stand |
| `check_interlace_gating.sh`, `check_bus_discipline.sh` (the pinned order, `:437-439`) | — | **unchanged** (the spellings stay; no call of a new name inside `enter_one_cck`) |

## 5. The tests (`releases/R0528_Presentation/tests/host/`)

Reuse by inclusion, never by appending to an older release's file. The log is always **static storage** (0.96 MB; three machines on a stack were already the frame limit's edge, X8).

- **T-DIFF** (`diff_titles.sh`, `build_tree.sh`). The tree before the change (`git archive` of the Gate 3 base commit, recorded in the script) and the changed tree each build `refexport_new`; both run the three titles at the acceptance set's lengths (12,800 / 12,000 / 6,000 fields; `--rows --audio --barriers --barrier-groups --profile`, `--commit scratch`); `cmp` on the manifest, the rows file, the raw audio and the barrier file with groups. **Expect byte-identical** (X1's table). Cases: (a) the log of 512; (b) the log of **64** (`-DAM_PRES_ROWS=64u`) with `inline_drains` read from the run: **expected 11,856 on *State of the Art* and 0 on the others (X9's counts, of the prototype)** — the requirement is the byte identity, and a different count is a finding to explain, not by itself a failure; (c) a script run with a /KBRST (R0521's event script, so the end-of-reset drain and the reset's samples are exercised); (d) a deferred-schedule case is **not** run: it is refused (T-SINKRESET (e)). The HEAD exporter's F lines also `cmp`-equal the golden's (X2).
- **T-PICT** (`pict.c`, `pict_run.sh`). The real `fb_on_line` and `am_fb_rpi4_set_field` over a host framebuffer (R0488's pattern, `test_interlace_presentation.c:1-30`), the rule of `gov_present_gated` spelled literally; **two wirings**: H (the sink in the clock; field work after the step whose FIELD fired; parity from `timing`) and **N in its real form: the field work runs inside `on_frame`, in log order, with `field_lace`/`field_lof`** (Gate 0's harness ran it after the drain with the last marker's parity; this is the correction). One hash per presented half, chained, per flip. **Expect equal chains** on the three titles: the Gate 0 values are 12,800 flips `4be2baf2c4716c47`, 11,265 flips `864df0cdceb7dd1d` (LACE exercised), 6,000 flips `94c8e9d2640d11e7` (`docs/gate0_scratch/x4_pict_full.log`). **A divergence goes to Opus or `gate-deep-investigation`** (the Release Document's trigger). An optional fourth run on R0522's wide-step ROM shows the H/N difference of D8 (ii) — **recorded, not asserted** (no ratified expectation for H there).
- **T-STAMP / T-CASEA** (`stamp_case_a.sh`, `mkrom.py`). The 14-byte `RESET`-loop ROMs of Gate 0 (no title, no Kickstart): `nops` = 1 and 12, 1,200 fields. The Reference's exporter and the changed `refexport_new`: all 1,200 F lines and the `END total` equal (`b04800c6d3c5923e`, `12fd7d7beb549135`), and the case (a) counts (25 and 40) printed by a **test-only counter that is not shipped** (it lives in the test's patch, not in `src/`). The HEAD exporter must differ on all 1,200 (the control: R-0069-STAMP at ε), `docs/gate0_scratch/x6_case_a_results.txt`. **The flag is Denise's on the real code** (the prototype's was the bus's): T-STAMP is the obligation, and R-0069-STAMP reopens if it fails.
- **T-FULL** (`test_present_unit.c`, `synth_rom.h`). (a) A step that closes more than 512 rows on a 512-row log: the machine builds its own ROM from R0522's recipe (`test_board_method.c:745-` run B, "a multi-line nasty blit, then a step across two field wraps"; a copy with its origin cited, not an include of that test's `main`): `inline_drains > 0`, the sinks' stream equals the same ROM's on a machine without a log, no `AM_ERROR_CAPACITY`. (b) The log filled by a driver that never drains (a harness calling `am_bus_elapse`): inline drains, then nothing lost. (c) The unreachable path is **declared**: "still full after the drain" cannot be driven without a callback calling back, which D4 refuses; a white-box assertion on `bus_pres_make_room`'s second branch is Gate 3's if it can be written without a test hook in `src/`.
- **T-SINKRESET** (same file). From inside each of `on_line`, `on_frame`, `on_sample`: `am_machine_step`, `am_machine_reset`, `am_machine_present_start`, both attaches, both detaches each return `AM_ERROR_INVALID_ARGUMENT` and **change nothing** (`memcmp` of the whole machine object and of the log against copies taken before the call). Case (e): `am_machine_present_start` on a deferred-schedule machine, and `am_bus_den_defer` on a logged machine, are refused.
- **T-NOLOG** (same file, plus the frozen suites). A machine without a log has `bus.pres == NULL`, calls `on_line`, `on_frame`, `on_sample` in the clock as today (counts and order against a recording sink); R0526's re-entry harness (`reentry.c`) and R0527's reset-storm test run **unedited**; `ctest` runs the ~26 frozen files that attach sinks unedited; (d) `am_machine_present_start` after a `am_bus_elapse` that left a sample pending delivers it to the sink in the clock before the log attaches.
- **Existing runners rerun on the change:** `check_component_observation.sh` (row (17)), `check_bus_discipline.sh` 19/19, `check_denise_process_structure.sh` 17/17, `check_interlace_gating.sh` 8/8 (the prototype's figures; Gate 3 re-reads them), `check_hash_coverage.sh`, `check_input_integration.sh` as amended (§4); `verify` 0 `[FAIL]`.

## 6. Code mutants (killed by tests, or declared)

| mutant | killed by |
|---|---|
| the drain order rows-then-samples | **not killed by any output**: the two sinks are independent in T-DIFF (raw audio and rows are separate files) and in T-PICT (no audio); it matters to the board's controller sample point (ADR-0056 A3.1), seen only by the sitting's `aw:` and `fifo_empty_drains` — **declared** |
| END_OF_FIELD guard evaluated at the drain instead of the append | T-DIFF (the F lines move), T-CASEA |
| the marker's parity read from every row's append | T-PICT (the last row of a field carries the flipped `lof`) |
| `row_r` advanced before the callback | T-FULL (the slot is reused inside the callback; a recording sink compares the row it was given) |
| the in-clock branch taken with a log | T-DIFF (a second delivery) |
| the reset's drain removed | T-DIFF case (c) |
| the display attach/detach drain removed | **declared** (no title or test drives a sink swap with rows pending; unreachable between steps) |
| the RESET flag set by `RESET_MACHINE` | T-STAMP (a machine reset in case (c)'s script stamps a row) |
| the Denise latch not cleared at the replay's end | T-STAMP (the stamp spreads to the next row) |
| inline drain keeps `draining` set | T-FULL |

## 7. Gate 4 acceptance (host, on the committed tree)

1. **The Oracle at ε = 0** on the three titles: `releases/R0517_Line_Loop/tests/host/acceptance.sh` — frames and progress ε = 0, the audio hash and count per F line equal to the golden's, two runs identical at every barrier.
2. T-DIFF (a)–(c) byte-identical; T-PICT equal chains; T-STAMP and T-CASEA equal; T-FULL, T-SINKRESET, T-NOLOG pass.
3. `verify` 0 `[FAIL]`; the structural runners of §5; R0524's, R0525's, R0526's and R0527's mutation runners rerun; this release's runner kills P01–P26 and the controls PN1–PN2 pass.
4. `docs/check_citations.py` exit 0 after the final text.
5. **Images:** `r0528-hash` and `r0528-bench` built from the clean commit, the boot check `tools/check_rpi4_boot_image.sh` **40/0** on both.
6. **Cost on the host:** `timeit` as X3 (`docs/gate0_scratch/timeit.sh`), the stated 0–0.9 % expected; above 2 % is a finding.
7. The sitting (§9), Francesco's, for the board's evidence; the freeze (Gate 5) waits for it.

## 8. What stays untouched

Denise's ring protocol (R13's words), the line record, Paula's unit and its R15 pins (no Paula word is read by any new code), the barrier hash and its groups, `am_input_port`, `am_disk_io`, the drive and its medium, the Frozen Reference and the golden, `reference/`. `check_denise_process_structure.sh` (18) is unaffected: it polices assignments to `am_denise_t` fields outside `am_denise.c`, and the two new Denise words are written inside it.

## 9. The board sitting (Francesco's; about 20 minutes, one capture)

**Owed**, because presentation changes what the board shows and how its audio is fed, and no automated comparison sees either: the barrier hash covers machine state this release does not touch, and `tools/board_compare.sh` compares that hash (ADR-0070). Batched with `NEXT_BENCH_SITTING.md`'s R0530 repeat. The run sheet (in Italian, in that file, as every sitting's) is written at Gate 4 from this section; what must be observed and the preconditions are fixed here.

**Every sitting's standing preconditions, each with its gesture** (as `NEXT_BENCH_SITTING.md` states them): the **Pico's GP0 (pin 1) to the Pi's GPIO15 (pin 10)**; **common grounds** — Pico pin 3, Pi pin 6 and the adapter's ground wired together (without them the keyboard link has no reference and the console shows garbage); the **adapter's RX on the Pi's GPIO14 (pin 8)** (no console without it); the **Pi powered from its own supply and the Pico from the Pi**; the **keyboard plugged into the Pico before power** (the Pico enumerates it only at its own power-up); the capture opened **before** power-on and kept open to the end, including the power-off: `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0528_B.log`.

**Part 1 — R0530's write-then-reboot repeat first, on `r0530-bench`, exactly as `NEXT_BENCH_SITTING.md` prepares it** (8 minutes: `Wb13_1.adf` copied to the card as `wbtest.adf`; `makedir df0:A` and `makedir df0:B` each followed by the drive light off and 10 more seconds; power off and on; `dir df0:` shows A and B). It goes first so that R-WB1-BOARD is not confounded by this release's code: images are cumulative, and a hang on `r0528-bench` would not say whose it is.

**Part 2 — `r0528-bench`** (one kernel, `kernel8.img` on the boot partition, the console banner `r0528-bench … disk=…` read before anything else). The card's `/aminds/disks/` holds **exactly two disks, both copies**: the bench's own title, *State of the Art (Spaceballs).adf* under the name the image was built with (`-DAMINDS_DISK_IMAGE`), and `wbtest.adf` (a fresh copy of `Wb13_1.adf`); every other `.adf` is moved into a subfolder first (folders are ignored: no disk of his can be touched). *State of the Art* starts by itself (the acceptance set runs it with no input script). **90 seconds** of it; then the swap gesture **Ctrl + left Windows + left Alt, once, one key press at a time** (the console prints `disk change requested`, and about 2 s later `insert at field …`: if more than one such line appears, or none within 3 s, stop and say so), and **only after the `insert at field …` line** **Ctrl-Amiga-Amiga** (Ctrl + left Windows + right Windows, or Menu) so the machine reboots from `wbtest.adf`; Workbench to the desktop.
- **He looks and listens for:** tearing, or a band unlike R0510-A's stationary band; audio gaps or crackle; anything that moves when a long step passes (the title's 229-line steps are about one in twelve fields).
- **From the capture, read by me:** `ratio`; `aw:` (`fill_min`, `lead_min_us`, `late`); `fifo_empty_drains`; `max_drain_gap_us`; `max_step_cck`; `vs:` — each against `r0530-bench`'s capture of the same title at the same sitting — and the two new words **`pres_inline`** (must be 0 on *State of the Art* and *Workbench*; R-PRES-FULL's trigger) and `pres_peak`.
- **Passing:** nothing new to see or hear, `ratio` within a point of the control, `pres_inline=0`. A failure returns to Gate 3 under §28.3. If the cost is one point or more, the first remedy is the window-only copy (R-PRES-COPY).

**Part 3 — optional, +6 minutes, `r0528-hash`:** `tools/board_compare.sh`, expecting `PASS over n fields`; it shows the machine's state did not move on the board and does not see presentation.

## 10. Limits, stated

- Every measurement of Gate 0 is of the **prototype**; the real code differs in four places the prototype did not run: the RESET flag set by Denise, the end-of-reset and display attach/detach drains, the field work inside `on_frame`, and `am_machine_present_start`'s pending synchronisation. T-DIFF, T-PICT, T-STAMP and T-NOLOG are the obligations on each.
- The **board's wiring** (`ks_on_frame`, `ks_field` without the governor, the status line's new words, the storage in the BSS) is built into no host test; the boot check and the sitting are its evidence, and T-PICT models the rule.
- The **cost on the board** is [inferred] (ADR-0072, Consequences); the sitting measures it.
- The count of frozen files that attach sinks is a sweep (SW7), not a proof that none depends on in-clock timing beyond the ones named: they are untouched because they have no log.
- The harness of T-PICT replicates the governor's rule; it does not run `main.c`, the vsync deferral or the governor's wait.
