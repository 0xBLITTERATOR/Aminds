# R0528 — specification: the presentation log, its producer and drain, the check's row (17), the tests and the Gate 4 acceptance (against ADR-0072, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy's default). Gate 1, 2026-10-06; **Revision 3, 2026-10-06**, after blind Gate 2 attempt 2 (FAIL, B1; conditions C1–C6 and notes: `docs/gate2_blind_review_2.md`); revision 2 followed attempt 1 (FAIL, B1; C1–C7: `docs/gate2_blind_review_1.md`). The specification states the board's field work in **two forms** (ADR-0072 D8; Question 7 chooses) and marks every clause that differs by form; revision 3 changes §2.2 (g) and (h), §2.3 (R17 by object), §2.4, §2.5 (6), §2.6 (P32, PN1, PQ4), §3.1 (31 / 8 / 1), §5 (T-FULL (c), T-PICT's Form H assertion), §6 and §9.

The authority is Manifest v2.1 §15.6, §16.3, §17.3, then ADR-0072 (`docs/adr_0072_draft.md`; **this file is a specification against ADR-0072 and takes effect only if Francesco ratifies it**), then the Release Document, then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with ADR-0072 or the Release Document is a defect of this file, to be repaired here, not worked around. Every quotation and `file:line` below is checked by `docs/check_citations.py` (`python3 releases/R0528_Presentation/docs/check_citations.py` from the repository root; exit 0), which also recomputes the sweeps and the figures this file states.

**Gate 3 edits** (the Release Document's list, made exact): `include/aminds/am_present.h` (new), `am_bus.h`, `am_machine.h`, `am_chipset.h`, `am_denise.h`, `am_display_sink.h`, `am_audio_sink.h`; `src/machine/am_bus.c`, `am_machine.c`, `am_denise.c`; `tools/refexport/refexport.c`; `src/hal/rpi4/main.c`, `guest.c`, `mmu.h` (comment); `tests/check_component_observation.sh`; `tests/check_input_integration.sh` (§4, found by Gate 1's sweep; the wording differs by form); `tests/machine/test_disk_drive.c`; the root `CMakeLists.txt` (the new tests and their `verify` lines); and files under `releases/R0528_Presentation/`. **New tests go in `releases/R0528_Presentation/tests/host/`** and nowhere else.

## 1. Data and function changes

### 1.1 The declarations (`include/aminds/am_present.h`)

The block below is the contract; `check_citations.py` compiles it (`gcc -std=c11 -Wall -Werror`) and prints the sizes the ADR states (with and without the `clock` member).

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
    uint64_t clock;                       /* FORM C ONLY (ADR-0072 D8, C2): the bus's colour clock as the drain starts, written by am_bus_present before any callback; Form H deletes this member */
    uint8_t  draining;                    /* the drain's */
    uint8_t  field_lace, field_lof;       /* the drain's: the marker's parity, set immediately before on_frame */
} am_present_log_t;
```
<!-- PRESENT_H_END -->

**Sizes (compiled by the check):** `sizeof(am_pres_row_t)` = 1,848 bytes; `sizeof(am_present_log_t)` = **962,608** bytes with Form C's `clock` word (512 rows, 4,096 samples, the counters) and **962,600** bytes without it (Form H deletes the member).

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
| `am_bus.c` | `am_bus_present(bus)` (new) | returns at once if `bus->pres == NULL` or `draining`; sets `draining`; **Form C only:** `clock := bus->timing->cck` (the bus's own colour clock, before any callback); **all samples** (`smp_r != smp_w`: read the slot, `smp_r++`, then `on_sample` if the audio sink and its callback are attached); **then all rows** (`row_r != row_w`: build the `am_display_line_t` from the slot with `code = sprites = NULL` and `flags = (row flags >> 1) & 1u`; `on_line` if attached; if the marker flag is set and `on_frame` is attached: `field_lace`, `field_lof` := the slot's, then `on_frame`; **then** `row_r++`); clears `draining`. The slot is the log's for the callbacks only (D4) |
| `am_bus.c` | `am_bus_display_attach`, `am_bus_display_detach`, `bus_audio_change` | each refuses (`AM_ERROR_INVALID_ARGUMENT`) while `bus->pres != NULL && bus->pres->draining`; each calls `am_bus_present(bus)` after its own synchronisation and before `bus->display`/`bus->audio` changes. **The display half's drain is not in the prototype** (the log is empty between steps, so it changes nothing observable except after a failed step) |
| `am_bus.c` | `am_bus_den_defer` | first statement: `if (bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;` (R-PRES-DEFER) |
| `am_machine.c` | `am_machine_step` | first statement, before the close counters are zeroed (`am_machine.c:317-321`): refuse (`AM_ERROR_INVALID_ARGUMENT`) while draining; **last statement before `return AM_OK`** (after the boundary's merge and delivery, `:335-342`): `am_bus_present(&machine->bus)`. A step that returns an error returns before it (D3, C-PRES-ERR) |
| `am_machine.c` | `am_machine_reset` | the refusal at `:182` becomes `paula_delivering \|\| (pres != NULL && pres->draining)`; at the end, after the capacity check and before `return AM_OK`: `am_bus_present(&machine->bus)` |
| `am_machine.c` | `am_machine_present_start(machine, log)` (new) | NULL/uninitialised machine refused; forwards to `am_bus_present_start`. **There is no public `am_machine_present`**: a harness that advances the bus without a step calls `am_bus_present(&m.bus)` (declared in `am_bus.h`) |
| `am_denise.c` | `den_apply_entry` | the `AM_DEN_KIND_RESET_INSTR` case is split from `AM_DEN_KIND_RESET_MACHINE` (they share one case body at `am_denise.c:2044-2047`): after `am_denise_reset(den)` the RESET_INSTR case sets `den->reset_instr_seen = 1u`; RESET_MACHINE does not |
| `am_denise.c` | `am_denise_replay` | at the row (`am_denise.c:2164-2170`): `row->flags = den->reset_instr_seen ? 1u : 0u`; **at the replay's end, row produced or not**: `den->reset_instr_seen = 0u` (not reset by `am_denise_reset`, by the cursor's precedent, `:2021-2023`). `am_denise_ring_peek` and `am_denise_last_row` set `out->flags` from the row (`:2226`, `:2241`) |
| `refexport.c` | `on_line` (new-machine build only, `#ifdef RX_NEW_MACHINE`) | `if (l->flags & 1u) vpos = 0u;` before the hashes (`refexport.c:145`): the Reference's stamp (ADR-0066 D3); `rx_run` calls `am_machine_present_start(&s->m, &g_plog)` after both sinks are attached (`:424-425`), `g_plog` static (`am_present_log_t` is 0.96 MB, off the stack); **no other change**: the F line, the partition and the audio hash are as HEAD's, because every step now drains at its end |
| `main.c` | the governor's per-field body and its callers (D8) | **Both forms:** `gov_field_paced`'s body becomes `static void gov_field_at(unsigned lace, unsigned lof, uint64_t cck)` — `gov_deadline(cck)`, `gov_arm_instrument(cck)`, `gov_present_and_track(lace, lof)`, the lead read, the throttle wait — and names **no machine object**; `gov_present_gated(unsigned lace, unsigned lof)`, `gov_present_and_track(unsigned lace, unsigned lof)` and `gov_arm_instrument(uint64_t cck)` take the values instead of `m`. **The spellings `check_interlace_gating.sh` pins stay**: `if (!lace \|\| lof) {` once, `am_fb_rpi4_set_field(&g_fb, lace, lof);` once, the flip inside `gov_present_gated`, the controller inside `gov_present_and_track`. `gov_field_paced(void *ctx)` keeps its signature, its definition line and its three stage call sites and is `m = ctx; gov_field_at(m->timing.lace, m->timing.lof, m->timing.cck);`; `gov_field_measure` (stage image only) passes `m->timing.lace` and `m->timing.lof` likewise (so the readers of `timing.lace`/`timing.lof` outside `src/machine` are those two functions, in the stage images). **Form H:** `ks_field`'s first statement `gov_field_paced(ctx);` (`main.c:2486`) becomes `gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);` — the log's parity, the clock read by the driver at the boundary as HEAD does; there is no `ks_on_frame` and the display sink's `on_frame` stays `fb_on_frame`. **Form C:** `ks_on_frame` (new) is `gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_pres_log.clock);`, installed as `g_fb_sink.on_frame = ks_on_frame` on the Kickstart path only (the way `null_sink.on_frame = nullfill_on_frame` is set, `main.c:3559`); `ks_field` loses its first statement. **Gate 3 reads the compiler** for a `static` function left unused in an image by either form |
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
- **(g) the board's field work, by form.** **Form H:** in `main.c`, `ks_field`'s body contains exactly one `gov_field_at(`, and it begins `gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof,`, and contains no `gov_field_paced(`; `gov_field_paced`'s body contains exactly one `gov_field_at(`; no function named `ks_on_frame` exists. **The one machine read in `ks_field`:** the call's third argument is exactly `g_machine.timing.cck`, and it is the only `timing` token in `ks_field`'s body — the driver's boundary read between steps, the read `gov_field_paced` made through `m` (R18 covers `guest_run_kickstart` and `ks_on_status`, not `ks_field`; `ks_field` names no `timing` today). **Form C:** `ks_field`'s body contains neither `gov_field_at(` nor `gov_field_paced(`; `ks_on_frame`'s body contains exactly one `gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_pres_log.clock)` and names no machine object (`g_machine`, `m->`, `timing`); the assignment `g_fb_sink.on_frame = ks_on_frame` occurs exactly once. Both: the three stage sites that pass `gov_field_paced` are unchanged.
- **(h) the governor's body names no machine object (C2).** In `main.c` the bodies of `gov_field_at`, `gov_present_gated`, `gov_present_and_track`, `gov_arm_instrument` and `gov_deadline` contain none of `g_machine`, `m->`, `am_machine_t` or a `timing` member (the token `timing` is matched **case-sensitively**, as `.timing` or `->timing`, so `AM_TIMING_CCK_HZ_PAL`, which `gov_deadline`'s body uses at `main.c:1224`, is not a hit): they read their arguments and the file-scope host objects (`g_fb`, `g_vs`, `g_gov`, `g_audio`).

### 2.3 R17 — each word of the log, and the three `flags`, have their writers by object and by function

**By object, not by member name (C3).** Revision 2 read the writers by member name over all of `src/` and `tools/`; that rule could not pass on today's tree, because the members the row shares with other structures — `serial`, `frame`, `vpos`, `units`, `lace`, `lof`, `flags`, `colour` — already have writers through `->`/`.` on the Denise record, the line, the timing and the framebuffer (and the design adds more `flags` writes), and §2.5 (6) admitted the collisions without resolving them. The check therefore resolves **the receiver's object** (`parse_tu`'s declarations, per function body): the file-scope objects of type `am_present_log_t`, the parameters and locals declared `am_present_log_t *` or `struct am_present_log *` (**the log pointers**), the locals declared `am_pres_row_t *` (**the slot pointers**), and the expression `bus->pres`. A **write** is `=`, a compound assignment, `++`, `--`, `memset(` or `memcpy(` whose target is rooted at one of those names, or at the slot expression `rows[` / `smp[`. A member name that another structure also carries is not the log's unless its receiver is one of these.

| written through | only in |
|---|---|
| the slot expression `rows[...]` or a slot pointer — every member of the row (`serial`, `frame`, `vpos`, `units`, `lace`, `lof`, `flags`, `colour`) | `bus_pres_push_row` |
| the log pointer: `row_w`, `row_peak` | `bus_pres_push_row` |
| the log pointer: `smp_w`, `smp[...]`, `smp_peak` | `bus_pres_push_sample` |
| the log pointer: `inline_drains` | `bus_pres_make_room` |
| the log pointer: `row_r`, `smp_r`, `draining`, `field_lace`, `field_lof`, **`clock` (Form C)** | `am_bus_present` |
| the log as a whole (`memset(`) and `bus->pres` | `am_bus_present_start` |
| `reset_instr_seen` (receiver `am_denise_t`) | `den_apply_entry` (set), `am_denise_replay` (clear), `am_denise_init` (clear); **not** `am_denise_reset` |

**The type is named in two files only.** `am_pres_row_t` occurs only in `am_bus.c` and `am_present.h`, so no other file can hold a slot pointer.

**`flags` has three owners, each with its writers by receiver.** (1) The **log row's** `flags` (receiver: a slot pointer): `bus_pres_push_row` only. (2) The **Denise row's** `flags` (receiver: `am_den_row_t`, the replay's `row`): `am_denise_replay` only. (3) The **line's** `flags` (`am_display_line_t`; receivers `out`, `line`, `l`): `am_denise_ring_peek` and `am_denise_last_row` (`out->flags`) and `am_bus_present` (building the line it passes to `on_line`); `bus_pres_push_row` (`line->flags & 1u`) and the exporter's `on_line` only **read** it. PN1 can pass: today's writers through the shared member names belong to other objects, and none has one of these receivers.

**Reads.** `draining` is read only in `am_bus_present`, `am_machine_step`, `am_machine_reset`, `am_bus_present_start`, `am_bus_display_attach`, `am_bus_display_detach` and `bus_audio_change`; `src/hal` and `tools/` name the log's members only in `ks_on_status` (`inline_drains`, `row_peak`, `smp_peak`) and, **Form H**, in `ks_field` (`field_lace`, `field_lof`), **Form C**, in `ks_on_frame` (`field_lace`, `field_lof`, `clock`). **§14.2's reading (the note on ADR-0070 Decision (b)):** the HAL reads those words of the log and no `am_bus_t` field; `am_present.h` is the published hand-off that names them (ADR-0072 D6), so the read bypasses no layer, as ADR-0070 read the watch's documented copy of a bus word: "reading the documented copy is not bypassing the layer" (`0070-board-hash-against-host-run.md:68`).

### 2.4 R18 — the driver's reads, by class (D9)

Over `guest_run_kickstart` (`guest.c`) and `ks_on_status` (`main.c`); the classes are D9's: **(I)** UART-only instruments — including the step length (`cck0`, `max_step_cck`), which ADR-0068 left to this audit (`0068-hal-models-at-the-barrier.md:417-422`) — and **(B)** the driver's own step bookkeeping, a listing by function of the reads that set, rewind or compare against the loop's two baselines, which ADR-0068 leaves unchanged (`0068-hal-models-at-the-barrier.md:399-400`), and of the board hash's key, which ADR-0070 has `guest.c` capture (`0070-board-hash-against-host-run.md:66-67`):

- **(a) the list, by class.** Every occurrence of `m->` in `guest_run_kickstart` has its member path (up to the first token that is not an identifier, `.`, `->` or an index) in the list of §3.1, **each path at its count and each site in its class** (class (I): the site's statement is a print call, a comparison selecting a print, or an assignment to a function-local that is printed; class (B): the site is one of the loop-bookkeeping statements §3.1 names); a new path, a new site of an existing path, or a site that changes class, fails.
- **(b) read-only.** No `m->…` occurrence is the target of `=`, a compound assignment, `++` or `--`; `&m->` occurs only as the argument of `am_cia_port_a_pin(` (`&m->chipset.cia_a`, a `const am_cia_t *`, `am_cia.c:401`) and of `am_memory_load_rom(` (`&m->memory`); `m` as a bare argument occurs only in the machine-facing calls `am_machine_init`, `am_machine_reset`, `am_machine_step`, `am_machine_shutdown`, `am_machine_attach_display_sink`, `am_machine_attach_audio_sink`, `am_machine_present_start`, `am_line_attach`, `am_line_watch_init`, `am_line_watch_step`, `am_line_watch_rebase`, `am_machine_line_barriers`.
- **(c) `ks_on_status`** names no machine object (`g_machine`, `m->`); its one input from another process is `kbd_input_port()->refused` (once); it reads the log's words as in §2.3.
- **(d) the E- rows.** E-STATUS-GEN and E-REFUSED are class (I) members of (a)'s list; rows (9) and (15) keep pinning them (R8, R11).
- **(e) class (B)'s one file-scope destination.** Among the assignments in `guest_run_kickstart` whose target is a file-scope (`g_`-prefixed) object, exactly one has an `m->` expression on its right: `g_ks_key_line = m->timing.vpos;`; `g_ks_key_line` is read in exactly two places, the argument of `bh_boundary_key(` in `guest_run_kickstart` and `guest_boundary_key`, whose one caller outside `guest.c` is `kbd_input.c` (SW10 recomputes today's tree). No other value read through `m->` reaches a file-scope word, a hash or another process.

### 2.5 What none of R14, R16–R18 enforces (stated, not hidden)

1. **Execution order against source order**: a `continue`, `goto` or early return between the calls passes R14 and breaks the order (T-DIFF sees it on the paths it drives; R0526 recorded the same limit, `check_component_observation.sh`, header item (i)(3)).
2. **What a sink does with a borrowed pointer after the call** (the retention hazard, D4): no check sees it; the contract is the header's text.
3. **The destination of a class (I) read value** (R18): the check pins the paths, the counts, the classes and that nothing writes the machine; class (I)'s destinations (UART prints, comparisons, function-locals that are printed) are pinned by the statement shape in R18 (a) and by (e)'s exhaustive rule for file-scope words, and a new consumer of an existing function-local passes. *Revision 1's argument — each site is "a loop local" — was wrong for `g_ks_key_line`, which is file-scope and a hash input; it is class (B) and is pinned by (e).*
4. **Memory ordering and the cores** (R-PRES-CORES): R17 pins writers, not ordering.
5. **R16 (d) is textual**: it does not prove the in-clock branch unreachable with a log; T-NOLOG and T-DIFF exercise both branches.
6. **R17 is by object** (§2.3): a write through a `void *` or `uint8_t *` alias of the slot, or through a pointer the resolver cannot type (a log pointer received as `void *`), is not seen; the type is named only in `am_bus.c` and `am_present.h`, which keeps typed aliases out of every other file. Mutants P13–P18 and P29 are the strength of the rule.
7. **R16 (g), Form C, pins the call and the installation text, not that the sink is called at run time**: the boot check, T-PICT's wiring and the sitting see that.
8. **The expiry of E-PRES-FULL** (R16 (c)) is organisational, as stated there: the check cannot see that a second core has been started.
9. **The prototype's equalities are not these checks' evidence**: R14, R16–R18 are specified here and have not run; they are the first written structural check of the log, and until Gate 3 runs them their strength is the mutants' (§2.6).
10. **R16 (a) is by the token `->\s*on_line\s*\(`** (and the two others): a call through a sink struct held by value (`sink.on_line(`) or through a bare function pointer is not matched. None exists in `src/`, `include/` or `tools/` (SW1b recomputes it); a new one would pass R16 (a) and is caught by T-NOLOG and T-DIFF only on the paths they drive.
11. **The governor's identity with HEAD's is by measurement**: D6's equality of the marker's parity with the timing's at the step's end holds unless a LACE write falls between the wrap and the step's end (0 such wraps in 30,800: X10); no check and no test constructs one (mutant PQ5).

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
| P08 | the `continue;` removed from the log branch of `am_bus_deliver_rows` | R16 (d) **alone** (the token order is unchanged, so R14 (a) cannot see it) |
| P09 | a twelfth sink attach site (a new call in `kernel_main`) | R16 (e) |
| P10 | `am_machine_present_start(` removed from `rx_run` | R16 (e) |
| P11 | the refusal removed from `am_bus_den_defer` | R16 (f) |
| P12 | `gov_field_paced(ctx);` restored in `ks_field` | R16 (g) (both forms) |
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
| P27 | a machine read in the governor's body: `g_machine.timing.cck` read in `gov_arm_instrument` | R16 (h) |
| P28 | **(Form C)** `ks_on_frame` reads `g_machine.timing.cck` instead of the log's clock | R16 (g) |
| P29 | **(Form C)** `clock` written in `bus_pres_push_row` | R17 |
| P30 | a second assignment to `g_ks_key_line` in `guest_run_kickstart` | R18 (e) |
| P31 | an `m->` read assigned to a file-scope word: `g_ks_cck = m->timing.cck;` | R18 (e) |
| P32 | **(Form H)** `ks_field`'s call takes `g_machine.timing.lace` instead of the log's parity, or `ks_field` gains a second `timing` read | R16 (g) |
| P33 | **(Form C)** the assignment `g_fb_sink.on_frame = ks_on_frame` removed | R16 (g) |
| PN1 | **control:** the unmutated tree | none (all rows PASS; R17 by object is what lets this pass, §2.3) |
| PN2 | **control:** a comment containing every forbidden token (comment-blind) | none |
| PQ1 | **declared, not killable by a check:** the order samples-then-rows swapped in `am_bus_present` | none (§6) |
| PQ2 | **declared:** a sink that retains the borrowed pointer | none (§2.5 (2)) |
| PQ3 | **declared:** an instrument's value passed to a non-UART consumer through a local | none (§2.5 (3)) |
| PQ4 | **declared (an equivalent mutant):** the flops read at every row's append instead of the marker's only — the marker still reads them at its own append, the same value, and the other rows' bytes are never read (the drain stores `field_lace`/`field_lof` only for a row whose marker flag is set, D6) | none (nothing observable changes) |
| PQ5 | **declared:** the marker's parity read at the drain (the step's end) instead of at the append | none: equal output unless a LACE write falls between a wrap and the step's end — 0 wraps in 30,800 on the three titles (X10), and no test constructs one (§2.5 (11)) |

"100 % of the runner's mutants are killed" measures only this list; §2.5 is what the list does not cover.

## 3. The instruments' list (R18 (a))

### 3.1 The paths, counts and classes in `guest_run_kickstart` (`guest.c:806-1160`)

`check_citations.py` recomputes this table from the tree (comment- and string-blind, as the check will), **including the split of `timing.cck`'s 13 sites into 3 printed, 3 step-length and 7 baseline ones**:

| path read through `m->` | sites | class | use |
|---|---|---|---|
| `chipset.bplcon0` | 1 | I | printed (status) |
| `chipset.cia_a` | 2 | I | `am_cia_port_a_pin(&m->chipset.cia_a, 1u)`: the LED, at reset and after every step |
| `chipset.dmacon` | 1 | I | printed |
| `chipset.dsk_active` | 1 | I | printed |
| `chipset.dsk_len` | 1 | I | printed |
| `chipset.dsk_overflows` | 2 | I | printed, compared with `0xFFFFu` |
| `chipset.dsk_underruns` | 2 | I | printed, compared |
| `cpu.pc` | 3 | I | printed; the step's `pc` local (printed on a failure) |
| `denise.colour[0]` | 1 | I | printed (`colour00=`); a race on cores (R-PRES-INSTR-CORES) |
| `drive.chng` | 1 | I | printed |
| `drive.cyl` | 1 | I | printed |
| `drive.medium` | 1 | I | `!= NULL` |
| `drive.medium->generation` | 1 | I | printed (`gen=`, E-STATUS-GEN); a race on cores (R-PRES-INSTR-CORES) |
| `drive.motor` | 1 | I | printed |
| `drive.side` | 1 | I | printed |
| `drive.trk_dirty` | 1 | I | printed |
| `memory` | 1 | — | `&m->memory` into `am_memory_load_rom` at start (the one non-read use, R18 (b)) |
| `timing.cck` | 13 | 6 I + 7 B | **I (6):** three printed — the step-failure line, the boundary-halt line and the LED line (`guest.c:912, 973, 1055`) — and the **step length**, three loop-local sites (`cck0`, the `max_step_cck` compare and its assignment: `guest.c:901, 923, 924`), whose value is only ever printed (`max_step_cck`, `guest.c:1085-1086`); ADR-0068 left it to this audit: "They touch no state the boundary owns, and their placement is for *Independent Components*' audit" (`0068-hal-models-at-the-barrier.md:421-422`). **B (7):** the baseline `mark_cck` (set at start, rewound by the guard, re-based after each status line), the rewind guard's compare, the rewound threshold `next_status`, the status schedule's compare and the window's numerator `d_cck` (`guest.c:897, 1013, 1014, 1036, 1060, 1062, 1156`) — reads that set, rewind or compare against the two baselines ADR-0068 leaves unchanged: "R0475's other two baselines, `mark_cck`/`mark_t` and `next_status`, and the governor's `gov_prime`, are unchanged." (`0068-hal-models-at-the-barrier.md:399-400`) |
| `timing.frame` | 4 | I | printed |
| `timing.vpos` | 1 | B | the board hash's boundary key (`AMINDS_BOARD_HASH`): `g_ks_key_line = m->timing.vpos` (`guest.c:950`), read by `bh_boundary_key(` (`guest.c:951`) and `guest_boundary_key` (`0070-board-hash-against-host-run.md:66-67`); R18 (e) |

That is 20 paths (19 read-only paths and the one `&m->memory`) and **40 sites**: **31 class (I)** (the UART-only instruments: 28 and the step length's three), **8 class (B)** (the driver's own step bookkeeping: seven clock reads on the two baselines and the one key) and **1** ROM-load site. `ks_on_status` (`main.c:1957-2181`) has no machine path.

## 4. Guard assertions that move (quoted current, new given)

Amended where they live, each because a **ratified rule changed** (ADR-0072; CLAUDE.md's one permitted case), the amendment stated in the assertion itself. The sweep that found them: SW9 over `tests/`, `releases/*/tests/`, `tools/` and `src/` for `1485984`, `gov_field_paced`, `gov_present_gated` and `ks_field`.

| where | current | new |
|---|---|---|
| `tests/machine/test_disk_drive.c:1405` | "CHECK(sizeof(am_machine_t) == 1485984u," (`test_disk_drive.c:1405`) and its message "*** sizeof(am_machine_t) is 1,485,984 - the compiler's figure," (`test_disk_drive.c:1406`) | `1486008u`, "is 1,486,008", **the compiler's figure at Gate 3** (Gate 1's is +24, §1.1), and the history sentence gains "R0528 (ADR-0072, Gate 3): was 1,485,984" |
| `tests/machine/test_disk_drive.c:1417` | "CHECK(sizeof(am_drive_t) == 12848u && sizeof(am_machine_t) == 1485984u," (`test_disk_drive.c:1417`) | the same figure; `am_drive_t` stays 12,848 |
| `src/hal/rpi4/main.c:214` | "_Static_assert(sizeof(am_machine_t) == 1485984u," (`main.c:214`) (the comment block `:206-212` states the figure and its history; `mmu.h:22` states it again) | the Gate 3 figure in all three places |
| `tests/check_input_integration.sh` clause (2): "grep -n 'gov_field_paced(ctx)'" (`check_input_integration.sh:97`), the line that finds the governor's call in `ks_field` | "ks_field: the governor first and complete, then the poll, then the port's field-closing boundary" | **Form H:** the pattern becomes `gov_field_at(` (the call keeps its place first in `ks_field`; the clause's order test and message stand). **Form C:** the governor runs in `ks_on_frame`, inside `am_machine_step`, **before** `ks_field` runs, and `ks_field` is the poll, then the port's field-closing boundary: the clause asserts (i) `ks_field` contains no `gov_field_at(` and no `gov_field_paced(`, (ii) `ks_on_frame` contains exactly one `gov_field_at(`, (iii) the poll precedes the port boundary in `ks_field`; its header item (2) says why the order is preserved: the drain is the last statement of the step |
| `tests/check_input_integration.sh` clause (3): "grep -c '^[[:space:]]*gov_field_paced(ctx);'" (`check_input_integration.sh:121`), the line that counts `ks_field`'s own call | `N_ALL - N_DEF - N_SELF` = 3 stage calls | **Both forms:** `ks_field` no longer contains `gov_field_paced(ctx);`, so `N_SELF` is 0 and the subtraction still gives the stages' three run calls (`gov_field_paced` text remains only in its definition and the three passes); the `N_SELF` line and its comment are amended to say so (it would otherwise count something that no longer exists). **Verified, not argued:** the unamended script run against scratch copies of `main.c` carrying each form's edit passes clause (3) and fails clause (2) in both (`docs/gate0_scratch/x13_input_integration_sim.txt`) |
| `tests/check_component_observation.sh` R14 (a) | §2.1 | §2.1 |
| the HASH-EXCLUSIONS table (`am_machine.c:1039-1101`, read by `check_hash_coverage.sh`) | no `am_bus_t.pres` | ` *   am_bus_t.pres - host pointer (the presentation log, ADR-0072: output, not state)` beside `am_bus_t.paula_delivering` (`:1070`) |
| rows (9) and (15) of the check, header text | E-STATUS-GEN, E-REFUSED named "exceptions" | named "members of the instruments' list (ADR-0072 D9)"; the pins stand |
| `check_interlace_gating.sh`, `check_bus_discipline.sh` (the pinned order, `:437-439`) | — | **unchanged** (the spellings stay; no call of a new name inside `enter_one_cck`) |

## 5. The tests (`releases/R0528_Presentation/tests/host/`)

Reuse by inclusion, never by appending to an older release's file. The log is always **static storage** (0.96 MB; three machines on a stack were already the frame limit's edge, X8).

- **T-DIFF** (`diff_titles.sh`, `build_tree.sh`). The tree before the change (`git archive` of the Gate 3 base commit, recorded in the script) and the changed tree each build `refexport_new`; both run the three titles at the acceptance set's lengths (12,800 / 12,000 / 6,000 fields; `--rows --audio --barriers --barrier-groups --profile`, `--commit scratch`); `cmp` on the manifest, the rows file, the raw audio and the barrier file with groups. **Expect byte-identical** (X1's table). Cases: (a) the log of 512; (b) the log of **64** (`-DAM_PRES_ROWS=64u`) with `inline_drains` read from the run: **expected 11,856 on *State of the Art* and 0 on the others (X9's counts, of the prototype)** — the requirement is the byte identity, and a different count is a finding to explain, not by itself a failure; (c) a script run with a /KBRST (R0521's event script, so the end-of-reset drain and the reset's samples are exercised); (d) a deferred-schedule case is **not** run: it is refused (T-SINKRESET (e)). The HEAD exporter's F lines also `cmp`-equal the golden's (X2).
- **T-PICT** (`pict.c`, `pict_run.sh`). The real `fb_on_line` and `am_fb_rpi4_set_field` over a host framebuffer (R0488's pattern, `test_interlace_presentation.c:1-30`), the rule of `gov_present_gated` spelled literally (the prototype of this test is `docs/gate0_scratch/x11_pict_forms.c`, which builds all three wirings). **Wiring H** is HEAD's (the sink in the clock, from the tree before the change; field work after the step whose FIELD fired; parity from `timing`); the wiring under test is the **chosen form on the real code**. One hash per presented half, chained, per flip, and per-flip row hashes so that a divergence can be read row by row. **Expected values, per form and per title** (the prototype's, `docs/gate0_scratch/x11_pict_forms.txt`; Gate 3 re-derives them on the real code, and a different value is a finding):
  - **Form H (field work after the drain, once per step, the log's last marker parity, at the HAL's FIELD hook): equal to HEAD on every title, flip by flip** — *State of the Art* 12,800 flips `4be2baf2c4716c47`; *Capricorn One* 11,265 flips (LACE exercised) `864df0cdceb7dd1d`; *Workbench 1.3* 6,000 flips `94c8e9d2640d11e7`; **0 differing flips and 0 differing rows** in each. The Gate 0 trigger stands: **any difference goes to Opus or `gate-deep-investigation`** (the Release Document's trigger). **Form H's dependency, asserted (C5, §16.3):** the run's display sink counts its `on_frame` calls (a counting wrapper in the harness, `on_frame` non-NULL asserted), and at **every FIELD hook** asserts that **at least one marker has been drained since the previous FIELD hook** (every FIELD step drained a marker) and, at the run's end, that the markers drained equal `fields_closed` (12,800 / 12,000 / 6,000 on the three titles: the FIELD predicate and the marker predicate coincide, so the governor never reuses a stale parity); a failure is a finding.
  - **Form C (field work inside `on_frame`, in log order, the marker's parity, the log's clock): *Capricorn One* and *Workbench 1.3* equal to HEAD** (`864df0cdceb7dd1d`, `94c8e9d2640d11e7`); **on *State of the Art*, chain `6eae654487e52c53`, with exactly 1,029 of 12,800 flips differing from HEAD's, the first at flip 250, 72,104 differing buffer rows in all (at most 256 in one flip, 70.1 on average, all within rows 0–255)** — a *measured, expected* difference, asserted as such; the clock check (`CLOCKCHECK`) asserts **0 `on_frame` calls whose carried clock differs from `m.timing.cck`**, and equal clock chains (`6ac446f388c7d3e6`, `64e031eaf9228b0c`, `61f459bd632c0171` on the three titles). Any other chain, count or clock mismatch goes to Opus or `gate-deep-investigation`.
  - An optional fourth run on R0522's wide-step ROM shows the H/C difference of D8 (ii) under Form C and the two-wrap step (C-PRES-2WRAP) — **recorded, not asserted**.
- **T-STAMP / T-CASEA** (`stamp_case_a.sh`, `mkrom.py`). The 14-byte `RESET`-loop ROMs of Gate 0 (no title, no Kickstart): `nops` = 1 and 12, 1,200 fields. The Reference's exporter and the changed `refexport_new`: all 1,200 F lines and the `END total` equal (`b04800c6d3c5923e`, `12fd7d7beb549135`), and the case (a) counts (25 and 40) printed by a **test-only counter that is not shipped** (it lives in the test's patch, not in `src/`). The HEAD exporter must differ on all 1,200 (the control: R-0069-STAMP at ε), `docs/gate0_scratch/x6_case_a_results.txt`. **The flag is Denise's on the real code** (the prototype's was the bus's): T-STAMP is the obligation, and R-0069-STAMP reopens if it fails.
- **T-FULL** (`test_present_unit.c`, `synth_rom.h`) **and T-CLOCK (Form C only, same file)**: `log->clock` equals `m.timing.cck` read inside every `on_frame` and `on_line` of a stepped machine (the drain follows the step), including the first step after a `am_machine_reset`. (a) A step that closes more than 512 rows on a 512-row log: the machine builds its own ROM from R0522's recipe (`test_board_method.c:745-` run B, "a multi-line nasty blit, then a step across two field wraps"; a copy with its origin cited, not an include of that test's `main`): `inline_drains > 0`, the sinks' stream equals the same ROM's on a machine without a log, no `AM_ERROR_CAPACITY`. (b) The log filled by a driver that never drains (a harness calling `am_bus_elapse`): inline drains, then nothing lost. (c) The unreachable path is **declared**: "still full after the drain" cannot be driven without a callback calling back, which D4 refuses; a white-box assertion on `bus_pres_make_room`'s second branch is Gate 3's if it can be written without a test hook in `src/`; it **is** drivable through the bus's own `am_bus_paula_sync` called from inside `on_sample` (ADR-0072 D5: the one way to reach the producer while the drain runs), which must raise `den_record_overflow`, append nothing and drop nothing silently; **the harness detail (Gate 2 attempt 2's note):** the route through `am_bus_paula_sync` needs a sample ring that is full when the drain starts and taps pending in Paula's unit, so that the call reaches the producer while the drain runs. **(d) The drain's slot discipline** (replaces revision 1's claim that a reused slot is seen by a recording sink — nothing appends during a callback on one core, so it could not be): inside `on_line`, `log->row_r` equals the index of the row being delivered (`rows[log->row_r & (AM_PRES_ROWS - 1u)].serial == line->serial`, and `line->colour` aliases that slot's `colour`), and inside `on_sample`, `log->smp_r` likewise; the log is the test's own storage, so the callback can read its indices. A drain that advances `row_r` or `smp_r` before the callback fails (d).
- **T-SINKRESET** (same file). From inside each of `on_line`, `on_frame`, `on_sample`: `am_machine_step`, `am_machine_reset`, `am_machine_present_start`, both attaches, both detaches each return `AM_ERROR_INVALID_ARGUMENT` and **change nothing** (`memcmp` of the whole machine object and of the log against copies taken before the call). Case (e): `am_machine_present_start` on a deferred-schedule machine, and `am_bus_den_defer` on a logged machine, are refused.
- **T-NOLOG** (same file, plus the frozen suites). A machine without a log has `bus.pres == NULL`, calls `on_line`, `on_frame`, `on_sample` in the clock as today (counts and order against a recording sink); R0526's re-entry harness (`reentry.c`) and R0527's reset-storm test run **unedited**; `ctest` runs the ~26 frozen files that attach sinks unedited; (d) `am_machine_present_start` after a `am_bus_elapse` that left a sample pending delivers it to the sink in the clock before the log attaches.
- **Existing runners rerun on the change:** `check_component_observation.sh` (row (17)), `check_bus_discipline.sh` 19/19, `check_denise_process_structure.sh` 17/17, `check_interlace_gating.sh` 8/8 (the prototype's figures; Gate 3 re-reads them), `check_hash_coverage.sh`, `check_input_integration.sh` as amended (§4); `verify` 0 `[FAIL]`.

## 6. Code mutants (killed by tests, or declared)

| mutant | killed by |
|---|---|
| the drain order rows-then-samples | **not killed by any output**: the two sinks are independent in T-DIFF (raw audio and rows are separate files) and in T-PICT (no audio); it matters to the board's controller sample point (ADR-0056 A3.1), seen only by the sitting's `aw:` and `fifo_empty_drains` — **declared** |
| END_OF_FIELD guard evaluated at the drain instead of the append | T-DIFF (the F lines move), T-CASEA |
| the flops read at every row's append instead of the marker's only | **declared, an equivalent mutant** (PQ4): the marker reads the same value at its own append and the other rows' bytes are never read |
| the marker's parity read at the drain instead of at the append | **declared** (PQ5): equal output unless a LACE write falls between the wrap and the step's end — none on the three titles, none constructed |
| `row_r` (or `smp_r`) advanced before the callback | T-FULL (d): inside the callback the log's own index is read and must equal the delivered row's (revision 1 named a test that could not see it) |
| the in-clock branch taken with a log | T-DIFF (a second delivery) |
| the reset's drain removed | T-DIFF case (c) |
| the display attach/detach drain removed | **declared** (no title or test drives a sink swap with rows pending; unreachable between steps) |
| the RESET flag set by `RESET_MACHINE` | T-STAMP (a machine reset in case (c)'s script stamps a row) |
| the Denise latch not cleared at the replay's end | T-STAMP (the stamp spreads to the next row) |
| inline drain keeps `draining` set | T-FULL |
| **(Form H)** the FIELD hook runs on a step that drained no marker (the two predicates diverge, or `on_frame` is NULL) | T-PICT's Form H assertion (C5) |
| **(Form C)** `clock` read from the timing at the callback instead of copied by the drain | T-CLOCK, and T-PICT's clock check on a title (the two reads coincide unless the inline path drains mid-step: T-FULL (a) compares them there) |

## 7. Gate 4 acceptance (host, on the committed tree)

1. **The Oracle at ε = 0** on the three titles: `releases/R0517_Line_Loop/tests/host/acceptance.sh` — frames and progress ε = 0, the audio hash and count per F line equal to the golden's, two runs identical at every barrier.
2. T-DIFF (a)–(c) byte-identical; **T-PICT as §5 states for the chosen form** (Form H: equal chains and 0 differing flips; Form C: the measured difference on *State of the Art* and equality on the other two, the clock check clean); T-STAMP and T-CASEA equal; T-FULL (a)–(d), T-SINKRESET, T-NOLOG pass (and T-CLOCK under Form C).
3. `verify` 0 `[FAIL]`; the structural runners of §5; R0524's, R0525's, R0526's and R0527's mutation runners rerun; this release's runner kills P01–P33 (the Form-specific ones for the chosen form; PQ1–PQ5 are declared) and the controls PN1–PN2 pass.
4. `docs/check_citations.py` exit 0 after the final text.
5. **Images:** `r0528-hash` and `r0528-bench` built from the clean commit, the boot check `tools/check_rpi4_boot_image.sh` **40/0** on both.
6. **Cost on the host:** `timeit` as X3 (`docs/gate0_scratch/timeit.sh`), the stated 0–0.9 % expected; above 2 % is a finding.
7. The sitting (§9), Francesco's, for the board's evidence; the freeze (Gate 5) waits for it.

## 8. What stays untouched

Denise's ring protocol (R13's words), the line record, Paula's unit and its R15 pins (no Paula word is read by any new code), the barrier hash and its groups, `am_input_port`, `am_disk_io`, the drive and its medium, the Frozen Reference and the golden, `reference/`. `check_denise_process_structure.sh` (18) is unaffected: it polices assignments to `am_denise_t` fields outside `am_denise.c`, and the two new Denise words are written inside it.

## 9. The board sitting (Francesco's; about 30 minutes, two captures; the expectation depends on Question 7)

**Owed**, because presentation changes what the board shows and how its audio is fed, and no automated comparison sees either: the barrier hash covers machine state this release does not touch, and `tools/board_compare.sh` compares that hash (ADR-0070). Batched with `NEXT_BENCH_SITTING.md`'s R0530 repeat. The run sheet (in Italian, in that file, as every sitting's) is written at Gate 4 from this section; what must be observed and the preconditions are fixed here. **What it can read (C5):** `ratio`, R-DN6 and R-PRES-COPY's trigger need a **control: the same title, at the same moment of its run, on the kernel without this release**. `r0530-bench` boots `wbtest.adf` (`NEXT_BENCH_SITTING.md`: `r0530-bench … disk=wbtest.adf`) and R0530's repeat runs Workbench only, so Part 1 ends with a *State of the Art* run on `r0530-bench`, and the two parts compare at the same `t=`.

**Every sitting's standing preconditions, each with its gesture** (as `NEXT_BENCH_SITTING.md` states them): the **Pico's GP0 (pin 1) to the Pi's GPIO15 (pin 10)**; **common grounds** — Pico pin 3, Pi pin 6 and the adapter's ground wired together (without them the keyboard link has no reference and the console shows garbage); the **adapter's RX on the Pi's GPIO14 (pin 8)** (no console without it); the **Pi powered from its own supply and the Pico from the Pi**; the **keyboard plugged into the Pico before power** (the Pico enumerates it only at its own power-up); each capture opened **before** power-on and kept open to the end of its part, including the power-off: `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0528_P1.log` (Part 1; `r0528_P2.log` for Part 2, `r0528_P3.log` for Part 3). **The card, prepared once on the PC before Part 1:** `/aminds/disks/` holds **exactly two disks, both copies** — `wbtest.adf` (a fresh copy of `Wb13_1.adf`) and `State of the Art (Spaceballs).adf` (a copy under the name `r0528-bench` is built with, `-DAMINDS_DISK_IMAGE`); every other `.adf` is moved into a subfolder first (folders are ignored: no disk of his can be touched). With exactly two disks, one swap gesture inserts the other one (as R0529's steps 4–5 in `NEXT_BENCH_SITTING.md` swap `wbtest.adf` and `swapb.adf`).

**Part 1 — `r0530-bench`, capture `r0528_P1.log`.** **(A) R0530's write-then-reboot repeat first, exactly as `NEXT_BENCH_SITTING.md` prepares it** (8 minutes: `makedir df0:A` and `makedir df0:B` each followed by the drive light off and 10 more seconds; power off and on; `dir df0:` shows A and B). It goes first so that R-WB1-BOARD is not confounded by this release's code: images are cumulative, and a hang on `r0528-bench` would not say whose it is. **(B) The control, *State of the Art* on `r0530-bench`:** with Workbench up after (A)'s power-on, the swap gesture **Ctrl + left Windows + left Alt, once, one key press at a time** (the console prints `disk change requested` and about 2 s later `insert at field …`; if more than one such line appears, or none within 3 s, stop and say so), and **only after the `insert at field …` line** **Ctrl-Amiga-Amiga** (Ctrl + left Windows + right Windows, or Menu): the machine reboots from `State of the Art (Spaceballs).adf` (the console prints `MACHINE TIME REWOUND (reset)`: the status window restarts at machine time zero, as Part 2's does at power-on); **90 seconds** of it, with his look and listen (below); then power off and close the capture (Ctrl-C).

**Between the parts (the card, each with its gesture).** (1) Power the Pi off (its supply). (2) Take the SD card out. (3) On the PC: copy `build-r0528-bench-rpi4/kernel8.img` over `kernel8.img` on the boot partition (the Gate 4 run sheet gives the path, byte count and sha256) and **overwrite `wbtest.adf` with a fresh copy of `Wb13_1.adf`** (Part 1's `makedir`s wrote into it); confirm `/aminds/disks/` still holds exactly the two disks. (4) Card back in the Pi. (5) Open the capture `r0528_P2.log` before the supply goes on.

**Part 2 — `r0528-bench`, capture `r0528_P2.log`** (`kernel8.img` as left by the card step, the console banner `r0528-bench … disk=…` read before anything else). *State of the Art* starts by itself (the acceptance set runs it with no input script). **90 seconds** of it; then the same swap gesture and, only after `insert at field …`, **Ctrl-Amiga-Amiga**, so that the machine reboots from `wbtest.adf`; Workbench to the desktop; close the capture.
- **He looks and listens for, by answer to Question 7.** *Both:* tearing, or a band unlike R0510-A's stationary band; audio gaps or crackle; anything that moves when a long step passes (the title's 229-line steps are about one in twelve fields). **Form H (HEAD's picture):** nothing should differ between Part 1's *State of the Art* and Part 2's. HEAD's **wrap-spanning frames stay** — about four presented frames a second on this title differ, in the upper half, from the one-field-per-frame picture (host-measured: X11 and the Gate 2 reviewer's census, C2): in nearly all of them (1,011 of the 1,029 in the host run) **the top band lags by two fields**, showing the picture of two fields earlier, and in 18 the new field's top lines lie over the old picture — so their presence on `r0528-bench` is expected and is **not** a failure; he tells me whether he sees a lagging top band at all, in Part 1 and in Part 2. **Form C (one field per frame):** the same list, **plus** the one expected difference: the lagging top band he may see in Part 1 (about four frames a second) should be **gone or fewer** in Part 2; if he saw none in Part 1 there is nothing to compare, and the host's per-flip proof (1,029 of 12,800 frames differ) stands for what the eye does not catch.
- **From the capture, read by me:** `ratio`; `aw:` (`fill_min`, `lead_min_us`, `late`); `fifo_empty_drains`; `max_drain_gap_us`; `max_step_cck`; `vs:` — Part 2's *State of the Art* lines against Part 1's, **at the same `t=`** (30, 60 and 90 s) — and, Part 2 only, the two new words **`pres_inline`** (must be 0 on *State of the Art* and *Workbench*; R-PRES-FULL's trigger) and `pres_peak`.
- **Passing, by answer.** **Form H:** nothing new to see or hear (the control's own wrap-spanning frames excepted), `ratio` within one point of Part 1's at the same `t=`, `pres_inline=0`. **Form C:** no new artefact, the control's glitch not worse (gone or fewer is the expected result), `ratio` and `pres_inline` as above. A failure returns to Gate 3. If the cost is one point or more, the first remedy is the window-only copy: R-PRES-COPY is **R0528's** (its Gate 4 reads the sitting, its freeze records the figure), and the remedy is a release of its own.

**Part 3 — optional, +6 minutes, `r0528-hash`, capture `r0528_P3.log`:** `tools/board_compare.sh`, expecting `PASS over n fields`; it shows the machine's state did not move on the board and does not see presentation.

## 10. Limits, stated

- Every measurement of Gate 0 and of revision 2 (X10–X12) is of HEAD's library or of the **prototype**, not of the code that will ship; the real code differs in the places the prototype did not run: the RESET flag set by Denise, the end-of-reset and display attach/detach drains, the board's wiring of the field work (Form H at the HAL's FIELD hook with the log's parity; Form C inside `on_frame` with the log's clock), and `am_machine_present_start`'s pending synchronisation. T-DIFF, T-PICT, T-STAMP, T-CLOCK and T-NOLOG are the obligations on each.
- The **board's wiring** (`ks_field`'s call or `ks_on_frame`, the status line's new words, the storage in the BSS) is built into no host test; the boot check and the sitting are its evidence, and T-PICT models the rule.
- The **cost on the board** is [inferred] (ADR-0072, Consequences); the sitting measures it.
- The count of frozen files that attach sinks is a sweep (SW7), not a proof that none depends on in-clock timing beyond the ones named: they are untouched because they have no log.
- The harness of T-PICT replicates the governor's rule; it does not run `main.c`, the vsync deferral or the governor's wait.
