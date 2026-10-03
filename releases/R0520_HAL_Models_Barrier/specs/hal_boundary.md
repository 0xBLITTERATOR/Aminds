# R0520 — specification: the boundary in every step, the input port (against ADR-0068 revision 5, ratified 2026-10-03)

The ADR is the authority (Manifest §11.1). This file fixes the names, the
places and the tests, so that Gate 3 implements one reading of it. A clause
here that disagrees with the ADR is a defect of this file.

## 1. The machine (`src/machine`, `include/aminds`)

### 1.1 New state

| where | field | type | meaning | reset by |
|---|---|---|---|---|
| `am_bus_t` | `den_retain` | `uint8_t` | 1 while a line is attached: `bus_den_hand_over` pushes closed records to the FIFO only then (D1) | `am_line_attach`/`_detach` only; not `am_bus_reset` |
| `am_bus_t` | `step_close_first` | `uint64_t` | the first non-reset-only serial the current step closed (S) | zeroed at the start of every `am_machine_step`; not by `am_bus_reset` |
| `am_bus_t` | `step_close_k` | `uint32_t` | how many non-reset-only serials the current step closed (k) | as above |
| `am_bus_t` | `step_close_any` | `uint8_t` | the current step closed any record, reset-only included (the serial changed) | as above |
| `am_chipset_t` | `clx_merged` | `uint16_t` | the OR of the post-filter masks merged since the last barrier hashed it (D1) | `am_chipset_reset` (with `clxdat`); placed after the disk block |
| `am_machine_t` | `line_attached` | `uint8_t` | a line is attached to this machine (D1) | `am_line_attach`/`_detach` |

`bus_den_hand_over` increments `step_close_k` (setting `step_close_first`
when k was 0) for every non-reset-only record, sets `step_close_any` for
every record, and pushes to the FIFO only when `den_retain`. A refused push
into a full FIFO raises `chipset->den_record_overflow` (and keeps setting
`den_closed_overflow`), so the step returns `AM_ERROR_CAPACITY`.

### 1.2 `am_machine_step` (the public wrapper)

1. Zero `step_close_first`, `step_close_k`, `step_close_any`.
2. `machine_step` (unchanged), then Paula's sync on the host schedule (ADR-0067,
   unchanged), then the overflow checks (unchanged, now also covering a refused
   FIFO push through `den_record_overflow`).
3. **Host schedule only** (`!bus.den_defer`), if `step_close_k > 0`: with
   `upto = step_close_first + step_close_k − 2`, `am_bus_den_wait(upto)`
   (a no-op on the host), `am_denise_take_merge(upto, keys)`, the filter
   against `bus.den_last_reset_key` exactly as `am_machine_line` does today,
   `chipset.clxdat |= mask`, `chipset.clx_merged |= mask`.
4. **Host schedule only**, if `step_close_any`: `am_bus_deliver_rows`.

The merge code moves from `am_machine_line` to one static function used by
step 3 and by the deferred schedule's advance (§1.3); there is one merge
site per schedule and one implementation.

### 1.3 The line call in two phases

- `am_status_t am_machine_line_advance(am_machine_t *, am_line_t *)`:
  `AM_ERROR_INVALID_ARGUMENT` unless `line` is attached to this machine.
  Steps until `bus.den_serial` changes (as today) and reports `line->steps`.
  On the deferred schedule only, it then does what `am_machine_line` does
  today after its step loop up to the barriers: the `den_closed_overflow`
  check, Paula's sync, the ring check, k and S counted over the FIFO's
  non-reset-only entries, the wait, the merge (also ORed into `clx_merged`)
  and the row delivery.
- `am_status_t am_machine_line_barriers(am_machine_t *, am_line_t *)`: the same
  argument check; sets `line->lines_ended = 0` and runs today's barrier loop
  over the FIFO (`am_machine.c:1018-1039`), the reset-only digest handling and
  its capacity rule included. The first barrier of the call hashes
  `chipset.clx_merged` where it hashed `mask` (same position, same width) and
  clears it.
- `am_machine_line` = advance, then barriers.

### 1.4 Attach, detach

- `am_line_attach(m, line)`: refused (`AM_ERROR_INVALID_ARGUMENT`) while the
  process-wide owner `g_line_attached` is non-NULL. Otherwise as today, plus:
  `m->line_attached = 1`, `m->bus.den_retain = 1`, the FIFO emptied
  (`head = tail`), `m->n_reset_digests = 0`, `m->chipset.clx_merged = 0`.
- `am_line_detach(m, line)`: matches `line` against `g_line_attached` only (so
  it works after a `memset` of the machine); clears the taps as today, and
  `m->line_attached`, `m->bus.den_retain`.

### 1.5 The line watch (`am_machine.h`)

```c
typedef struct { uint64_t serial; uint64_t frame; } am_line_watch_t;
#define AM_LINE_WATCH_LINE  1u   /* the step closed a line (the serial changed) */
#define AM_LINE_WATCH_FIELD 2u   /* and timing.frame changed */
void     am_line_watch_init  (am_line_watch_t *, const am_machine_t *);
unsigned am_line_watch_step  (am_line_watch_t *, const am_machine_t *);  /* updates the baseline */
void     am_line_watch_rebase(am_line_watch_t *, const am_machine_t *);
```

`frame` is stored at `timing.frame`'s own width (the implementation states the
type it reads).

## 2. The input port (`src/hal/am_input_port.c`, `include/aminds/am_input_port.h`)

Host-compilable; no board header.

```c
typedef enum { AM_INPUT_EV_KEY, AM_INPUT_EV_RESET, AM_INPUT_EV_POINTING } am_input_ev_kind_t;
typedef struct { uint8_t kind; union { am_kbd_event_t key; am_pointing_event_t ptr; } u; } am_input_ev_t;
#define AM_INPUT_PORT_CAP 4096u
typedef struct {
    am_kbd_model_t      *kbd;
    am_pointing_model_t *ptr;
    am_input_ev_t        q[AM_INPUT_PORT_CAP];
    uint32_t             head, tail, count;
    uint32_t             refused;            /* events refused, ever */
    uint8_t              recovering;         /* a refusal happened; the queue is closed */
    uint8_t              down[16];           /* raw codes whose MAKE was accepted, BREAK not */
    uint8_t              refused_make[16];   /* raw codes whose MAKE was refused */
    uint8_t              reset_pending;
    uint8_t              dev_pending[2];     /* refused DEV_STATUS per device (bit1): 0 none, else arg+1 */
    void (*observer)(void *ctx, am_kbd_event_t ev);           void *observer_ctx;
    void (*on_machine_reset)(void *ctx);                       void *reset_ctx;
} am_input_port_t;
void        am_input_port_init(am_input_port_t *, am_kbd_model_t *, am_pointing_model_t *);
bool        am_input_port_push_key     (am_input_port_t *, am_kbd_event_t);
bool        am_input_port_push_reset   (am_input_port_t *);
bool        am_input_port_push_pointing(am_input_port_t *, am_pointing_event_t);
am_status_t am_input_port_boundary(am_input_port_t *, am_machine_t *, int field_closed, uint32_t field_us);
```

**Push** (host-facing; never calls a model):
- KEY MAKE: if recovering or full, refuse (count, `recovering = 1`, set
  `refused_make`); else queue, set `down`, clear `refused_make`.
- KEY BREAK: if `refused_make` has the code, clear it and drop (returns
  true, nothing queued). Else if recovering or full, refuse (the key stays in
  `down`); else queue and clear `down`.
- KEY STATUS: clear `refused_make` if ATTACHED (code 1); queue unless
  recovering or full (a refused STATUS is lost).
- RESET: queue, or refuse and set `reset_pending`.
- POINTING: queue, or refuse; a refused DEV_STATUS sets
  `dev_pending[(arg >> 1) & 1] = arg + 1`; refused motion, BTN and SW are lost.

**Boundary** (machine-facing), in this order:
1. if `field_closed`: `am_kbd_model_tick(kbd, field_us)`, `am_pointing_model_field(ptr)`;
2. take `n = count` at entry and pop n events (take the element, advance the
   head, then call): KEY → `am_kbd_post_event`, then the observer; RESET →
   `am_kbd_post_reset`; POINTING → `am_pointing_post`;
3. if `recovering`: clear it **first** (so a refusal during the calls re-arms
   it), then a BREAK for every code in `down` in ascending order through
   `am_kbd_post_event` and the observer (clearing `down`), `am_pointing_post`
   BTN 0 and SW 0, each pending DEV_STATUS (cleared), then
   `am_kbd_post_reset` if `reset_pending` (cleared);
4. if `field_closed` and `am_kbd_reset_asserted(kbd)`: `st = am_machine_reset(m)`;
   `on_machine_reset` only if `st == AM_OK`; `am_kbd_model_reset(kbd)`; return `st`.

Return `AM_OK` otherwise.

## 3. The board (`src/hal/rpi4`)

- `kbd_input.c`: a static `am_input_port_t` bound in `kbd_input_init`/
  `kbd_input_bind_pointing`; the three sinks push; an accessor
  `kbd_input_port()`; the disk-select gesture becomes the port's observer.
  The Exec-Architecture v1.4 §10 comment is replaced.
- `guest.c` (`guest_run_kickstart` only): `am_line_watch_t`; after every step,
  `on_field` when LINE|FIELD, `on_boundary` when LINE only, then
  `am_line_watch_rebase`; then, if `guest_request_halt()` was called, the
  same return 2 as a failing step (with its own print). The signature gains
  `on_boundary`; `last_frame` is removed from this runner (kept in the
  RAM-guest runners). `guest_request_halt()` is a new function in `guest.h`.
- `main.c`: `ks_boundary` = `am_input_port_boundary(port, m, 0, 0)`;
  `ks_field` = `gov_field_paced`, `kbd_input_poll()`,
  `am_input_port_boundary(port, m, 1, AM_KS_FIELD_US)` with `gov_prime` as
  `on_machine_reset`, on failure print
  `[R0520 KS] [FAIL] /KBRST am_machine_reset -> status N` and
  `guest_request_halt()`; then the disk change and the write-through as
  today. The status line prints `in_refused=` beside `uart_rx_overruns=`. The
  size assertion and offset assertions re-measured. Image name for Gate 4:
  `r0520-bench`.

## 4. The exporter (`tools/refexport/refexport.c`, `RX_NEW_MACHINE`)

- The line block (memset, `on_barrier`, the AMBAR1 header, `am_line_attach`)
  moves between `am_memory_load_rom` and `am_machine_reset`; every early
  return after it detaches first.
- In the loop: after the events block (and its SKIPPED `continue`, which goes
  back to the events block as today), `if (pending) barriers` with the same
  ERROR path; then `am_machine_line_advance` sets `pending = 1`; after the
  loop, `if (pending && no ERROR break) barriers`.
- The Reference build is untouched.

## 5. Structure checks

- New `tests/check_input_boundary.sh`, checks (1)–(7) of ADR-0068 D8,
  mutation-tested (each check shown to fail on a seeded violation; the
  mutations recorded in Gate 3's notes).
- Amended where their assertions live: `check_input_integration.sh` ((2) and
  (3)), `check_pointing_integration.sh`, `check_uart_overrun.sh`,
  `check_kbd_reset.sh`, `check_denise_process_structure.sh` ((13), (14)).

## 6. Tests (`releases/R0520_HAL_Models_Barrier/tests/host/`)

`test_hal_boundary.c` (machine side) and `test_input_port.c` (the port),
registered in CMake and in `verify`:

| | what | pass condition |
|---|---|---|
| T1 | sprites 0 and 2 overlapping on every line, 40 lines; a step-only machine and a line-loop machine | `CLXDAT` equal after every boundary, bit 9 set |
| T2 | 20,000 lines step-only; then a line attached and the FIFO forced full | `AM_OK` and FIFO empty throughout; `AM_ERROR_CAPACITY` at the refused push's step, Denise's and Paula's cursors past the record; the three line calls refuse an unattached line |
| T3 | a key queued before a field-closing boundary; a RESET queued at it | CIA-A sees the key's bits after the tick and the hook; the machine reset taken at that boundary, before the model's reset |
| T4 | /KBRST through the port on two machines, one after the other, line attached | identical barrier hash streams |
| T5 | refusals: a held key's BREAK; a MAKE then its BREAK; a RESET; then a boundary; >10 key events at one boundary; a refused MAKE, STATUS ATTACHED, then MAKE and BREAK | the models get the held key's BREAK and not the refused-MAKE key's; BTN 0, SW 0, the RESET; the queue reopens; the type-ahead behaves as today; the last BREAK reaches the model |
| T6 | a second attach while a line holds the taps | refused |
| T7 | the line watch over 1,000 steps; a reset inside the field callback, then rebase | LINE exactly at serial changes; no spurious boundary after the rebase |
| T8 | the new-machine exporter against the Reference exporter, one script: an event at 0:0, at a field's line 0, a SKIPPED-late, a disk insert, a type-ahead overflow, an event due at `(fields, 0)`, a late event pending at the end | identical E and F lines and E-line counts |
| T9 | direct steps between line calls with a line attached | the mask OR-accumulates; a reset clears it |
| T10 | a reset before attach; a reset after; a detach between the phases, then re-attach | no record for the first case; hashed for the second; the FIFO emptied for the third |
| T11 | a push from a port callback during recovery; a refused DEV_STATUS; a refused RESET at a field-closing boundary | recovery re-armed; DEV_STATUS applied; the reset taken at that boundary |
| T12 | a k-line step across the wrap | exactly one FIELD from the watch |
| T13 | the port with a failing machine reset (a machine whose reset fails, e.g. not initialised) | `on_machine_reset` not called; the model reset; the status returned |

## 7. Acceptance (Gate 4)

- R0517's `acceptance.sh`: the three titles at ε = 0 against golden; Oracle
  `frames` and `progress --epsilon 0`; two runs identical at every barrier.
- **Each title's AMBAR1 stream byte-identical to R0519's**: sha256 recorded
  before Gate 3 from R0519's exporter (`docs/gate4_r0519_ambar_sha256.txt`).
- R0518's and R0519's frozen suites unchanged; `ctest`; `verify`.
- Cost, solo, Capricorn One, two pairs, against R0519's exporter.
- Board image `r0520-bench` built, image check 40/0; its board sitting is
  Francesco's (R-DN6).
