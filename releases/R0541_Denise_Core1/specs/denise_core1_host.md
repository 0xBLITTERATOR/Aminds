# R0541 - Denise's replay on core 1, host half: specification (Gate 1), revision 2

## Revision log

| rev | date | what |
|---|---|---|
| 1 | 2026-10-11 | the specification of ADR-0080 revision 1 (R0541 Gate 1, Sonnet 5.5) |
| **2** | **2026-10-11** | **the matching revision to ADR-0080 revision 2** (Gate 1 author's role, Sonnet 5.5, after Gate 2 attempt 1: FAIL on B1; `docs/gate2_review_attempt1.md`). **T-FA and T-SINKS compare the exporter's F lines** (not only `on_frame` counts and the row chain) on run B's two-wrap step and on a single-wrap step with lines after the wrap; the wrap wait's target is the step's last close; **mutant 23**; new tests T-TEARDOWN and T-WAKE-LAT; T-RESET gains the window case; T-STALL gains the host clock (g); T-LIVE-3's recipe is four channels (measured 1,170 lines); T-MERGE gains the RESET_INSTR case (N8); `am_cores_t`'s P cell is padded (N6); the counters `mw` and `rcm`; the two host libraries and CS10; CS6 counts nine waits; CS7's base is the post-deletion commit (N9); Gate 4 (c) runs under `ulimit -s 65536` with a negative control (C4); 25 mutants. Marks `[rev 2: ...]` are in place. |

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate 0's escalation decision, confirmed by Francesco's Q6 "Opus": **Gates 2 and 3 on Opus, Gates 0, 1, 4, 5 on Sonnet**; revision 2 is written in the Gate 1 author's role, on Sonnet). The decisions are ADR-0080's (`docs/adr_0080.md`, PROPOSED revision 2, cited **D n**); this document is their implementable form, the specification of Gate 3. **Where this document and the ADR disagree, the ADR wins; where either disagrees with a ratified text, the ratified text is listed in the ADR's "Amends / Annotates".** Evidence: `docs/gate0_research.md` (**G0**), `docs/prototype/` (**PROTO**: P-FA, P-FD, P-WAKE; scratch work, non-normative, outside the repository). Nothing in `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` or the root `CMakeLists.txt` is changed by Gate 1.

Release identifiers are sequential and permanent; **this release's tests live in `releases/R0541_Denise_Core1/tests/host/`** (CLAUDE.md: a release's new tests never go into an older release's file; a harness is reused by including it, as `synth_rom.h` is reused from `releases/R0528_Presentation/tests/host/` by an `#include` path, not by copy).

## 0. What the prototypes changed in Gate 0's plan (read this first)

| # | Gate 0 said | the prototype showed | consequence here |
|---|---|---|---|
| 1 | F-A is "read from the code, not run" (G0 section 11) | **P-FA, run:** on today's code the late-replay driver delivers the same 3,744 rows (same chain `e010e31a398619ac`) but calls `on_frame` 3 of 12 times (run B) and 2 of 12 (parked), where the serial logged schedule calls it 12 times; the O1 prototype restores 12, at the same step indices, including the two-wrap step | section 3.1 (T-FA) is the committed form of this run; the ADR leans on it |
| 2 | F-D: "the unit that holds the lock is built with `-mno-outline-atomics`" | **P-FD:** under `-flto -nostdlib` the unit flag, the link flag and a `target("no-outline-atomics")` attribute **do not link**; the flag on every unit does; the flag on the caller's unit alone links by object order | D5.3: image-wide flag (R0542), and the host library built with the flag on an aarch64 host (section 2.9) |
| 3 | the monitor protocol is proved by the real assembly on the host (R0536) | **P-WAKE:** runs in user space on this host, but a lost wake is **not** shown by a hang (the kernel's event stream hides it) | mutant 7 is structural (D12.4); the host wrapper is inline assembly in the test |
| 4 | P cell = `{pub, mode, epoch}`, the worker re-based at S to P | the worker's cursor can be `replayed_serial` itself | D3.2 a: P = `{pub}`; the re-basing mutant is reworded (mutant 12) |
| 5 | the synthetic 585-line step needs a pool of 256 | the unmodified machine with a 64-record pool **fails the step** at run B (the capacity channel, as designed); a 1,024-record pool replays it | T-LIVE steps use the cores pool (256) with the wait running, not a larger pool |
| 6 [rev 2] | P-FA (3): 'waiting only for the last wrap record gives the same result' | **P-FA rev 2** (`p_fa_rev2.out`), on the exporter's F line: wrap record only 624/312 against the serial 789/147 on run B; every record closed in the step 789/147, identical, on run B and the parked loop | D7.4 waits to the step's last close; T-FA and T-SINKS compare F lines; mutant 23 |
| 7 [rev 2] | T-LIVE-3: 'rom_nasty_blit with a larger BLTSIZE' | **P-STEP** (`p_step.out`): run B already uses the largest BLTSIZE and closes 585 lines in one step; four channels (BLTCON0 0x0FCA) close **1,170** | T-LIVE-3's recipe is `rom_nasty_blit4` |

## 1. Rules of the change (one line each; each is tested in section 3 or checked in section 8)

1. With `AM_CORES` undefined, `src/machine` and `include/aminds` preprocess to the base's text, and the default board image and every host object are byte-identical (D2.1; section 7).
2. `AM_CORES` gates every new line, every layout change and every new header content (D2.1).
3. The cells are exactly the table of D3.1; each has one writer and one ordering; ordering is C11 `acquire`/`release` in `src/machine`, with no ARM barrier and no `volatile` (D4.2).
4. The pool is 256 records and the ring 512 rows, compile-time, embedded; `AM_DEN_RING >= AM_DEN_POOL + 1` is asserted (D4.1, D4.6).
5. The full-queue wait is in `bus_den_open` before the clock's chipset tick (D6.1); the wrap wait is at the end of the step before `am_bus_deliver_rows` **and waits for every record closed in the step, `den_serial - 1`, not for the wrap record alone (D7.4) [rev 2: B1]**.
6. The log's marker is the row's mark, on every schedule under `AM_CORES` (D7.3).
7. Paula runs the serial schedule's four points on core 0 (D8.1); the six gates are the table of D8.2.
8. Every core-0 wait on a worker is a spin with a per-progress deadline through the clock hook; none is reachable from inside `enter_one_cck` but the full-queue wait (D8.4, D9, D10). **There are nine [rev 2: C2]: `fq`, `merge`, `wrap`, `drain-reset`, `drain-sink`, `drain-switch`, `drain-window`, `quiesce`, `lock`.**
9. The collision lock is kept (Q4 a), holder-named, short, and never held across a wait (D5).
10. The first Gate 3 commit deletes E-LPROF and nothing else, and the default images are identical by hash (ADR-0079 D6.3; section 7.1).
11. **[rev 2: C1]** On the host, a deadline is measured on the worker's own CPU-time clock (D10.6); T-LIVE disables it, T-STALL injects the clock; a host `FATAL` is a finding, never a timing artefact; a progress watchdog classifies a run in which the worker was not scheduled as INVALID.
12. **[rev 2: C4]** Gate 4 (c) runs the whole frozen suite against the ON machine under `ulimit -s 65536` (the machine is about 5.06 MB, three to a frame); no frozen test is edited.

## 2. The edits (declared hunks; Gate 3 writes the code, these are its shape)

Every hunk is inside `#ifdef AM_CORES ... #endif` unless it is a pure addition of an unused declaration, in which case it is too (rule 1). Names are the ADR's.

### 2.1 `include/aminds/am_cores.h` (new) and `src/machine/am_cores.c` (new)

```c
#ifdef AM_CORES
#include <stdatomic.h>
#define AM_DEN_POOL 256u                       /* D4.1 */
typedef struct am_cores_clock {                /* D10.2: the HAL's, injected by the test */
    uint64_t (*now)(void *ctx); void *ctx;
    uint64_t delta, delta_lock;                /* ticks */
} am_cores_clock_t;
typedef struct am_cores_stall {                /* D10.4: core 0 only */
    uint8_t name; uint64_t awaited, replayed, pub, bus_serial, paula_serial, elapsed; uint32_t pending, lock, holder;
} am_cores_stall_t;
typedef struct am_cores {
    _Alignas(128) struct { _Atomic uint64_t pub; uint8_t pad[120]; } P;   /* cell P: alone in 128 B [rev 2: N6; the pad makes sizeof 128 so den, pool, pool_n do not share pub's line] */
    struct am_denise *den; struct am_den_record *pool; unsigned pool_n;   /* written before the first pub store */
    _Atomic uint8_t started;                                               /* [rev 2: C2] set by am_bus_cores_start, cleared by am_machine_cores_stop; core 0 only */
} am_cores_t;
unsigned am_cores_worker_run(am_cores_t *c);   /* D4.4: replays replayed_serial+1 .. pub, returns when empty, never waits */
#endif
```

**[rev 2: N6. The stall record lives in `am_bus_t` (section 2.3 and D10.4), not in `am_cores_t`; revision 1's 2.1 and ADR D4.2 disagreed with 2.3 and D10.4.]** `am_cores.c` holds `am_cores_worker_run` and the lock's two functions (`am_lock_take(cell A, me)`, `am_lock_drop`), nothing else; it includes `am_denise.h` and **not** `am_bus.h` (CS3).

### 2.2 `include/aminds/am_denise.h` and `src/machine/am_denise.c`

- `AM_DEN_RING` becomes 512 under `AM_CORES` (2 otherwise); `_Static_assert(AM_DEN_RING >= AM_DEN_POOL + 1u)` under `AM_CORES`.
- `am_denise_t` is `_Alignas(128)`; layout of D3.3 (2): private image first, padded to a multiple of 128; cell D (`replayed_serial`, `ring_w`, `ring_overflow`, atomics); cell R (`ring_r`, atomic); cell A (`lock`, `clx_due`, `due_key`, `clx_last`, `last_key`, `last_serial`); the ring. Member **names are kept** (`g_den.ring_r`, `ring_w`, `replayed_serial`) so the older tests compile (their assertions are amended, section 8.2).
- `am_den_record_t.eof` (the pad byte after `reset_only`; layout asserted unchanged: `sizeof == 6680`, `offsetof(digest) == 32`); `am_den_row_t.eof` (tail padding; `sizeof == 3680` asserted); `am_den_record_open` clears `eof`.
- `am_denise_replay`: `row->eof = rec->eof;` before `ring_w++`; `ring_w` is a `release` store; the overflow guard reads `ring_r` with `acquire`; `replayed_serial` is a `release` store, last; `den_fold` runs inside the lock (cell A), as does the accumulator clear of `am_denise_reset` and the body of `am_denise_take_merge`.
- `int am_denise_ring_mark(const am_denise_t *)`: the oldest undelivered row's `eof` (0 if none); `am_denise_ring_peek` reads `ring_w` with `acquire`.

### 2.3 `src/machine/am_bus.c` and `include/aminds/am_bus.h`

- `am_bus_t` gains `den_cores` (u8), `cores` (pointer), `wrap_pending` (u8) **[rev 2: B1. `wrap_serial` is dropped from the wait; the target is `den_serial - 1`. A debug copy `wrap_serial` may stay for the stall record and the assert `wrap_serial <= den_serial - 1`]**, the stall record, and the counters **`fqw`, `ww`, `mw`** (the full-queue, wrap and merge waits: counts and cycles, core 0 only; **`mw` is the merge-wait counter revision 1 named only here and not in the ADR; it is listed in A-Q1 (xxxvii)**) **and, host only, `rcm`** (the worker's largest per-replay CPU time, D10.6, kept in the host harness, not in `am_bus_t`): all **listed in HASH-EXCLUSIONS** (`am_machine.c:1090-1130`) with their reason.
- `am_status_t` gains `AM_ERROR_WORKER_STALLED`.
- **[rev 2: C2]** `am_bus_present_window`: after the existing `log->draining` refusal and before the `row_w != row_r` test, under `den_cores`: `am_cores_drain(bus, WAIT_WINDOW)` then `am_bus_present(bus)` (D8.4 site 8). `am_machine_cores_stop(machine)`: `quiesce` wait for `replayed_serial >= pub`, then clear `started` and `den_cores`; refused when `draining`; `AM_ERROR_WORKER_STALLED` on a stall (D8.4 site 9).
- `am_status_t am_bus_cores_start(am_bus_t *, am_cores_t *, const am_cores_clock_t *)`: refuses (`AM_ERROR_INVALID_ARGUMENT`): a bus without Denise, `den_n != AM_DEN_POOL`, no log (`pres == NULL`), `den_defer`, an already-started bus, a pending `den_n_pending`; sets the fields of 2.1.
- `bus_den_close`: store `rec->eof` after `bus_rec_close` (D7.1); set `wrap_pending` when bit 0 is set.
- `bus_den_hand_over`: the cores gate (D8.2 gate 1): Paula through, then the `release` store of `pub`.
- `bus_den_open`: the full-queue wait first (D6.1); the second caller (`am_bus_den_machine_reset_end`) asserts `awaited <= replayed_serial` in the test build.
- `bus_pres_push_row`: the mark from `am_denise_ring_mark` (D7.3).
- `am_bus_den_wait` (the merge's wait): in cores mode, the `merge` wait (D8.3).
- `am_cores_wait(bus, name, awaited)` and `am_cores_drain(bus, name)` (D6.1, D8.4): spin on `acquire`; every 64 spins read the clock hook; per-progress; on expiry fill the stall record and return `AM_ERROR_WORKER_STALLED`. Under `AM_CORES_CHECK` (a test-only definition): P1 and P2 are asserted at each wait entry and each poll, through a per-thread counter of waits and a per-thread lock-held flag.
- The drains: `am_bus_den_machine_reset_begin` (after the hand-over), `am_bus_display_attach/detach` (before `am_bus_present`), the P to S switch, **`am_bus_present_window` and `am_machine_cores_stop` [rev 2: C2]**.

### 2.4 `src/machine/am_machine.c` and `include/aminds/am_machine.h`

- `am_machine_t` is `_Alignas(128)`; `den_rec[AM_DEN_POOL]`; `am_cores_t cores` (after `denise`, `_Alignas(128)`); padding after `drive`; `am_machine_init` starts the pool (`am_bus_den_start(.., machine->den_rec, AM_DEN_POOL, ..)`).
- `am_machine_step`: gate 2 (Paula sync) and gate 3 (merge, **wrap wait to `den_serial - 1` when `wrap_pending`**, overflow read, deliver) by the table of D8.2.
- `am_machine_denise_continue`, `am_machine_last_row`: refused on a cores machine.
- **[rev 2: C2 (b)]** `am_machine_shutdown`: returns `AM_ERROR_INVALID_ARGUMENT` when `cores->started` is set (a refusal on a core-0-owned flag); `am_machine_cores_stop` is the precondition. `am_machine.h` documents that re-initialisation and a whole-struct copy of `am_machine_t` also require the stop.
- `am_machine_cores_start(machine, clock)`: wraps `am_bus_cores_start` after the log is attached; `am_machine_cores_set_class(machine, S|P)` under `AM_CORES_SWITCH` at a field boundary (a step that has just closed a field: refused otherwise), whose P to S does the `drain-switch`.

### 2.5 Nothing in `src/hal/rpi4` but the deletion (section 7.1)

The HAL's deadline hook, `FATAL` printer, assembly worker, wrappers, options and the hash image are R0542's (D15).

### 2.6 `tools/refexport/refexport.c` and a new `tools/refexport/rx_cores.c`

Under `RX_CORES` (a new target `refexport_cores`, built with `aminds_machine_cores` and `-pthread`): after `am_machine_present_start`, `rx_cores_start(&s->m, opt)` starts a pthread worker (a C wait wrapper: the monitor protocol in inline assembly on aarch64, a spin with `sched_yield` elsewhere), **[rev 2: C1. The clock hook reads the worker thread's CPU-time clock (`pthread_getcpuclockid`, `clock_gettime`; ticks = ns), `delta` = 1 s and `delta_lock` = 100 ms (D10.6); revision 1 said `CLOCK_MONOTONIC` and 100 ms, which a preempted worker could trip. The harness runs the progress watchdog of D10.6 (d) and prints the worker's `rcm` at the end; if the host offers no per-thread CPU clock the deadline is disabled and the first output line says so.]** `--cores-delay-seed N` (default: none) draws a delay before each replay for the adversarial run, **each at most 10 ms (asserted)**; at the end `am_machine_cores_stop` **[rev 2: C2]** and then `rx_cores_stop`. About 8 lines in `refexport.c`, the rest in `rx_cores.c`. The existing `refexport_new` target is unchanged.

### 2.7 Root `CMakeLists.txt`

**[rev 2: C6 (iv)]** `aminds_machine_cores` (the same source list, `AM_CORES` defined and `AM_CORES_SWITCH` **not** defined, `-mno-outline-atomics` if `CMAKE_SYSTEM_PROCESSOR` matches `aarch64|arm64` and the compiler accepts it) and `aminds_machine_cores_switch` (the same plus `AM_CORES_SWITCH`; T-SWITCH links this one only); option `AMINDS_MACHINE_CORES` (default OFF); the registrations of section 9.

### 2.8 The older assertions that must be amended (section 8.2), and the HASH-EXCLUSIONS list (2.3)

### 2.9 The host build

The cores tests link `aminds_machine_cores` (T-SWITCH links `aminds_machine_cores_switch` [rev 2]). On an aarch64 host the library is built with `-mno-outline-atomics`, so the host executes `ldaxr`/`stxr` loops, as the A72 does; every cores test prints the compile flags of the library in its first output line (a log line, so that a build without the flag is visible in the record), and T-LIVE additionally runs once on the default (outline-atomics) library to show that the proof does not depend on the form.

## 3. The tests (`releases/R0541_Denise_Core1/tests/host/`)

Shared harness `cores_harness.h`: `synth_rom.h` by include path (R0522's recipe: `rom_run_b`, `rom_parked`); static storage for machines and logs (a machine is now about 5 MB); a recording sink that tags every callback with the step index; `pin_threads()` (core 0's thread and the worker's thread on **distinct** CPUs via `pthread_setaffinity_np`; fewer than two CPUs is **INVALID**, never a pass); a seeded generator (xorshift64, seeds printed) for delays; a fake clock; the worker wrapper (inline-assembly monitor wait on aarch64, with the monitored address passed in and asserted equal to `&cores->P.pub`); **[rev 2: B1] an F-line emulator, `rx_fline_t`, that is the exporter's own accumulation (`refexport.c:142-169`, `:519-528`): `frame_hash` and `frame_lines` accumulate in `on_line`, `on_frame` only sets `field_done`, and the F line (`frame_hash`, `frame_lines`, the per-row hashes, `audio_samples`) is emitted AFTER the step; every cores test that compares a transcript compares these lines too; the harness's `rom_nasty_blit4` (four channels, section 3.8)**.

### 3.1 T-FA - the field's end (F-A) - **written first, run first**

*Input:* `rom_run_b` and `rom_parked`, 12 fields. *Drivers:* **serial-logged** (`am_machine_present_start`), and **late-replay** (`am_bus_den_defer` with a 1,024-record pool, then the log attached by hand: `memset(&LOG)`, `bus.pres = &LOG`, bypassing the R-PRES-DEFER refusal on purpose; at the end of every step `am_bus_den_wait(&bus, den_serial - 1)` then `am_bus_present`). `PROTO/fa_unit.c` is this test's prototype and is its source. *Recorded result, 2026-10-11, on today's code (HEAD `8763cebe`, host aarch64, gcc 14.2.0)* (`docs/prototype/p_fa.out`):

| ROM | schedule | rows | row chain | `on_frame` |
|---|---|---|---|---|
| run B | serial logged | 3,744 | `e010e31a398619ac` | **12** (steps 15725, 30532, 46271, 62009, 77748, 88030 twice, 94697, 108862, 123026, 137191, 151356) |
| run B | late replay | 3,744 | `e010e31a398619ac` | **3** (steps 15725, 62009, 123026: a step that happened to end at the wrap clock) |
| parked | serial logged | 3,744 | `e010e31a398619ac` | **12** |
| parked | late replay | 3,744 | `e010e31a398619ac` | **2** (steps 42483, 113307) |

**[rev 2: B1. The table above counts `on_frame`, step indices and the row chain; it does NOT see the exporter's field partition, and P-FA (3) was read as if it did.]** *Recorded result of the F-line comparison, 2026-10-11, `docs/prototype/p_fa_rev2.out`* (driver `docs/gate2_attempt1_evidence/fa_g2.c`, the O1 patch, HEAD `5f0cb498`):

| ROM | schedule | F 5 (step 88030, the two-wrap step) | F 6 | total |
|---|---|---|---|---|
| run B | serial logged | 789 lines, `865059faef2340a2` | 147 | `743b9096bde2dc90` |
| run B | late replay, **wait for every record closed in the step (rev 2 D7.4)** | 789, `865059faef2340a2` | 147 | `743b9096bde2dc90` |
| run B | late replay, wait for the wrap record only (rev 1; mutant 23) | **624**, `7029051091333c33` | **312** | **`1d8b2731da98074a`** |
| parked | all three | no multi-line wrapping step: identical | | `6453e91863bc4aed` |

*Form in Gate 3.* **Before the mechanism lands (commit 2)** the test asserts today's behaviour (`late.n_frame < serial.n_frame`, equal row chains): it documents F-A, passes on the base, and is registered. **In the commit that lands D7 it is inverted**: `late.n_frame == serial.n_frame` and the on_frame step indices equal, **and, [rev 2: B1 (d)] the emulated F lines equal line by line (`frame_hash`, `frame_lines`, per-row hashes, `audio_samples`)** on run B (the two-wrap step) **and on a second input in which a field wraps ONCE with lines closing after the wrap in the same step** (**run S**: `rom_delay(14000)`, then `rom_nasty_blit4(0x0FCA, 0x2000)`, four channels, 128 x 64 words, then park; measured in `p_fa_rev2.out` on the serial schedule: F 1 = **390** lines and F 2 = **234** (the blit's step closes the field and 78 more lines), against 312/312 under mutant 23), under the cores schedule proper (the real `am_bus_cores_start` and a pthread worker, section 3.8, with seeded delays), and a second build with mutants 9, 16 **and 23** must fail it (mutant 23 fails only on the F lines). The inversion is the evidence that the mechanism fixes the defect it was built for.

### 3.2 T-LAYOUT - ownership and lines (D3.3; mutant 22)

Walks `am_machine_t` with `offsetof`/`sizeof` of every member of cells P, D, R, A, the ring, the pool, Denise's private image, `drive`, `den_closed`, and the `am_bus_t` members; asserts (1) each cell starts on a multiple of 128 and occupies whole multiples of 128; (2) **no 64-byte line holds words of two owners** (owner table: core 0, core 1, shared-under-lock), except the declared slot boundaries of the pool and the ring (N6); (3) `_Alignof(am_machine_t) == _Alignof(am_denise_t) == 128`; (4) `sizeof(am_den_record_t) == 6680`, `sizeof(am_den_row_t) == 3680`, `offsetof(am_den_record_t, digest) == 32`; (5) the worker's translation units name no `am_bus_t` member (CS3); **(6) [rev 2: N6] `sizeof` of cell P is 128 and no other member of `am_cores_t` is in `pub`'s 64-byte line**. Mutants: a cell moved onto a neighbour's line; the struct's alignment lowered to 16.

### 3.3 T-QUEUE - the pool, the ring, the waits' position (D4, D6; mutants 3, 4, 15)

Single-threaded logic over a *scripted worker* (the test calls `am_cores_worker_run` itself, at points it chooses, so no thread timing is involved): (a) **slot return**: with the worker never run, 255 closed records fit and the 256th open waits; the wait's condition is `replayed_serial >= s + 1 - N`; (b) **ring bound**: pool and ring filled to the limits (worker run only when the pool is full, bus delivering at every hpos-0 hook): the maximum undelivered rows equals `N` and `ring_overflow` stays 0; with the ring one slot short (mutant 15) or hook delivery removed inside a step (mutant 4) the latch fires; (c) **position**: the chipset's tick count at the wait's entry equals its value before the clock (kills the wait after the tick, mutant 3); (d) **P1** holds at every wait entry; (e) **the second caller** of `bus_den_open` asserts (mutant 10 fires it); (f) the count of `fq` waits on a 585-line step with the worker never run is at least 330, and on a synthetic 1,155-line step at least 900 [computed, `arithmetic.out`].

### 3.4 T-MARK - the equivalence on which D7.3 rests (mutant 16)

On the **serial** schedule, over the first 1,500 fields of each of the three titles (R0528's `diff_titles` inputs; ROM and diskettes from `/home/francesco/Amiga_ROM` and `/home/francesco/Amiga_Floppy`, never in the repository) and over `rom_run_b`: for every row appended to the log, the row's `eof` bit 0 equals the expression the old code evaluated at the append (`timing->vpos == 0 && timing->hpos == 0`), and bits 1-2 equal `timing->lace`/`lof` at that moment. A missing ROM or diskette **fails** the test (D11 of ADR-0079's rule: a missing input is not a skip).

### 3.5 T-MERGE - the boundary merge (D8.3; mutants 17, 18)

R0520's and R0526's collision tests, run on the cores schedule with the scripted worker stopped at `S + k - 2`, at `S + k - 1`, and run only inside the merge's wait: the merged `clxdat` and `clx_merged` equal the serial schedule's in every case; the residual accumulators after the merge equal the serial schedule's after the same merge. **[rev 2: N8] and the case in which record `S + k - 1` holds a `RESET_INSTR`:** with the worker at `S + k - 1` at the merge, the `due`/`last` bits it took early carry keys below `den_last_reset_key` (set by core 0 at the append), so the bus's key filter drops them, and the residual state equals the serial schedule's (checked analytically at Gate 2 attempt 1; the test makes it a run). A differential test, not a restatement. Mutants: the merge waits for `S + k - 1`; the merge does not wait.

### 3.6 T-SINKS - Paula's points and the transcript (D8.1-D8.2, D14; mutants 1, 2, 9, 19, 23)

A recorder logs every sink callback of a serial and a cores run (cores: the pthread worker, a seeded delay generator, deadline disabled) tagged with the step index: `on_line` (serial, vpos, frame, units, a hash of the colour words, flags), `on_sample` (a hash), `on_frame`. *Compared exactly:* every `on_sample` with its step (**the delivery-point test of ADR-0079 D2.6 (c)**); every `on_frame` with the step of its field's wrap; **[rev 2: B1 (c)-(d)] for every step in which `on_frame` fires, the set and order of the rows delivered by that step's end, and the exporter's emulated F line over them (`frame_hash`, `frame_lines`, per-row hashes, `audio_samples`); the F-line sequences of the two runs are compared line by line**. *Compared in order and by field, not by step:* the rows delivered in steps that fire **no** `on_frame` (the corrected A-T (ii)). *Compared at call order inside a step* for steps of at most **511** lines [rev 2: N5; revision 1 said 400]. Inputs: the first 1,500 fields of the three titles, `rom_run_b` (the 585-line, two-wrap step), a step that wraps once with lines after the wrap, a synthetic step of at least 1,155 lines. The assumption A-T is the ADR's (D14); a failure of this test that is not a bug is a finding that returns A-T to Gate 2. **Mutant 23 (the wrap record only) must fail it, on the F lines.**

### 3.7 T-RESET - the drains (D8.4; mutants 10, 11, 19)

(a) A machine reset between barriers (R0527's reset-storm and the `/KBRST` script of R0522's `t7b_script.txt`, all eleven event kinds, ending in a key reset at field 30): the cores run's rows, samples and barrier file equal the serial run's; Denise's state and accumulators are cleared before the rest of `machine_reset` (the test reads them after the drain); `reset_end`'s open does not refuse (assert). (b) **Display sink attach and detach** between two steps with rows in flight: the rows waiting belong to the current sink; the stream equals the serial run's. (c) Audio sink attach/detach unchanged. (d) `am_machine_denise_continue` and `am_machine_last_row` return `AM_ERROR_INVALID_ARGUMENT` on a cores machine. **(e) [rev 2: C2 (a); mutant 24] `am_machine_present_window` with rows in flight:** a window is declared (say lines 40-60) and the worker delayed so that the ring and unreplayed records hold rows of lines inside and outside it at the call; a new window is then declared between two steps; the colour words of every later row, outside the old and new windows alike, equal the serial run's (the periods outside a row's window carry the slot's earlier words on both schedules, identically); the call drains first (`drain-window` counted) and the empty-log test then holds; a call from inside a sink callback is refused first by `draining`.

### 3.8 T-LIVE - the pthread liveness proof (D11; mutants 1, 5, 6, 13, 14, 20; ADR-0079 D2.6 (f) (6))

The real `src/machine` code, a worker thread running `am_cores_worker_run` between waits on `&cores->P.pub`, threads pinned to distinct CPUs, **the deadline disabled** (`delta` = 0 means never) and `AM_CORES_CHECK` on. **T-LIVE-1** the delay generator draws, before each replay, a delay from `{0, short, long, a whole step}` (seeds 1..16 printed); *State of the Art*'s and *Capricorn One*'s first 1,500 fields. **T-LIVE-2** R0522's 585-line frozen step (`rom_run_b`) with the worker delayed without bound relative to Delta: completes, **at least 330 forced `fq` waits**, P1-P3 never violated, output equal to the serial run's. **T-LIVE-3** a synthetic step of **at least 1,155 lines, a test size and not a bound**, at least 900 forced waits, the same assertions. **[rev 2: C5. Revision 1 said 'with a larger BLTSIZE'; run B already uses BLTSIZE 0x0000, 1024 x 64 words, the largest there is, with A to D (2 slots a word: 585 lines). The recipe is `rom_nasty_blit4(&a, 0x0FCA, 0x0000)`: BLTCON0 0x0FCA enables A, B, C and D (4 slots a word), pointers A 0x10000, B 0x30000, C 0x50000, D 0x20000, all modulos 0, as `docs/prototype/p_step.c` writes it. Measured by `p_step.out`: 1,170 lines closed by one step (1,263 with a bitplane's DMA added). The test asserts, before it counts anything, that the step it built closes at least 1,155 lines, and the same assertion on run B's step reads 585 (so T-LIVE-2 uses the frozen recipe unchanged).]** **T-LIVE-4** a run with every delay 0 and a run with a delay of one whole step. **T-LIVE-5** a `-fsanitize=thread` build of the C parts (the atomics model; it does not see the assembly in the wrapper). **[rev 2: N1] T-WAKE-LAT** (section 3.12). Every run prints its seed, thread CPUs, and counters (`fqw`, `ww`, `mw`, spins, longest wait). **The proof is a PASS only if all runs complete within a test watchdog (60 s each) and the output equals the serial schedule's, the F lines included [rev 2: B1]**; a watchdog expiry is a FAIL named with the wait that was active **unless the worker's CPU clock did not advance, when it is INVALID (D10.6 (d)) and the run is repeated with the host load recorded**. **[rev 2: C1] The deadline is disabled in T-LIVE (delays are unbounded by design); every T-LIVE run records `rcm` and the reading rule 'a largest replay above 100 us is a finding' applies.**

### 3.9 T-STALL - the deadline (D10; mutants 8, 21; ADR-0079 (f) (8))

With the clock injected (a counter the test advances): (a) **slow worker**, a delay below Delta with a long step of short replays (so a per-step deadline would fire): no stall, output equal (kills mutant 8); (b) **stopped worker** (the thread never resumes): the wait returns `AM_ERROR_WORKER_STALLED` with the record `{name, awaited, replayed, pub, bus_serial, paula_serial, pending, elapsed}` for each of the waits `fq`, `merge`, `wrap`, `drain-reset`, `drain-sink`, `drain-switch`, **`drain-window`, `quiesce` [rev 2: C2]**; (c) **stopped inside the critical section** (the thread stops with `lock = 2`): core 0's merge returns the stall with `name = lock`, `holder = 2`; (d) Delta_lock is used for the lock and Delta for the rest; (e) the machine step returns the stall status before the capacity status; (f) the deadline restarts on every advance of `replayed_serial` (per progress). **(g) [rev 2: C1] the host clock:** the harness's CPU-time hook is run with a scaled `delta` of 50 ms and `delta_lock` of 5 ms of worker CPU time (the production values are 1 s and 100 ms; scaled so that the test is short), (g1) the worker pinned to a CPU it shares with a competing busy thread, so that it is descheduled about half the time, over a step of at least 330 forced `fq` waits and a merge wait: **no `FATAL`**, output equal; (g2) a stub worker that spins without ever completing a replay: the named stall fires after the scaled `delta` of **its CPU time** (not before, not much after: the wall time elapsed is asserted to be at least the scaled `delta`); (g3) a worker that is not scheduled at all (stopped by the harness, no CPU consumed): no `FATAL`; the progress watchdog (scaled to 2 s) expires and classifies the run **INVALID**. Mutant 21 (no deadline) hangs (a watchdog kill is the detection).

### 3.10 T-SWITCH - the S/P class switch (`AM_CORES_SWITCH`; D8.4 sites 1-2; mutant 12)

The class table `SSPSSPSSPSSPPPPP` indexed by the field number modulo 16 over the first fields of the three titles: output (rows, samples, barrier file) equal to an all-serial and to an all-cores run; at each P to S the drain runs and is counted; at each S to P nothing is published for the S fields' records; the worker's cursor is `replayed_serial`. Mutant 12 (a private cursor in the worker) replays a record twice or skips one after an S field.

### 3.11 T-TEARDOWN - the quiesce and the shutdown refusal (D8.4 site 9; mutant 25) [rev 2: C2 (b)]

A cores machine running with records in flight: (a) `am_machine_shutdown` returns `AM_ERROR_INVALID_ARGUMENT` and the machine is unchanged (`initialized` still set); (b) `am_machine_cores_stop` waits for `replayed_serial >= pub` (counted as `quiesce`), clears `started` and `den_cores`, and returns `AM_OK`; with the worker stopped, it returns `AM_ERROR_WORKER_STALLED` with the stall record `name = quiesce` and the machine stays started; from inside a sink callback it returns `AM_ERROR_INVALID_ARGUMENT`; (c) after the stop the test `memcpy`s the whole `am_machine_t`, calls `am_machine_shutdown` (now `AM_OK`) and `am_machine_init` again, then runs a new schedule on it: under `-fsanitize=thread` no race is reported, and the worker thread, joined after the stop, never touched Denise after the stop returned (a sentinel the test writes into Denise's private image and checks unchanged). Mutant 25: the stop without its quiesce, or the shutdown without its refusal.

### 3.12 T-WAKE-LAT - the wake protocol's latency (D12.4; mutant 7's ordering variants) [rev 2: N1]

The worker wrapper (the R0536 protocol in inline assembly) and a producer that stores `pub` once per millisecond for 2,000 rounds; the harness records the latency from the store to the worker's start of a replay. On the real protocol the median is asserted below half the period of this host's event stream (50 us for the 10 kHz `evtstrm` in `/proc/cpuinfo`; the threshold is measured at Gate 3 from the real protocol and the mutants, `wake.out` showing the mutant about 8.5 x slower). It is run on the real protocol (PASS) and on the ordering variants (the monitor armed after the compare; an `ldar` that arms nothing), which must FAIL it; the structural kill of the monitored address (D12.4) stays. A host without `evtstrm` records that line and the test reports INVALID rather than PASS.

## 4. The mutants

`releases/R0541_Denise_Core1/tests/host/mutate_cores.sh` applies each of the 25 mutants of D13 as a recorded `diff` to a scratch copy of the source tree (never the working tree), builds the named test, and requires it to FAIL (or hang to the watchdog for 21), as R0526's `mutate_*.sh` and R0540's runner did (the runner prints `n/n killed`; a surviving mutant is a Gate 3 defect). Each mutant has a recipe line `mutant N: file: pattern -> replacement`; the runner's own selftest applies an identity mutant and requires the test to PASS.

## 5. The exporter's cores mode and the Oracle runs (D14 (1)-(2))

`tests/host/oracle_cores.sh` (the form of R0528's `diff_titles.sh`, which it includes by reading, not copying): builds `refexport_new` (serial) and `refexport_cores` (linked to `aminds_machine_cores`, **without `AM_CORES_SWITCH`** [rev 2: C6 (iv)]) from the same tree; runs, for *State of the Art* 12,800 fields, *Capricorn One* 12,000 and *Workbench 1.3* 6,000 (the acceptance set's lengths), `--rows --audio --barriers --barrier-groups --commit scratch`; then (1) **`cmp`** of manifest, rows, audio and barrier file with groups between the serial and the cores run (SAME on all twelve), (2) the `F` lines of both equal to `golden/<title>/manifest.txt` **line by line, including the 3,916 of *State of the Art*'s 12,800 whose `frame_lines` is not 312 or 313 [rev 2: B1]**, (3) `oracle barriers --a serial.bar --b cores.bar` prints `BARRIERS PASS identical`, (4) `oracle frames` and `oracle audio` against the Frozen Reference's outputs pass at epsilon = 0, (5) **two cores runs** (one with `--cores-delay-seed 1`, one with `--cores-delay-seed 2`) identical at every barrier, (6) the counters: `fqw` = 0 on all three titles (D11 (5)) and `ww` equal to the number of **wrapping steps** (the number of F lines, not of fields [rev 2: B1]), **and `rcm` (the worker's largest per-replay CPU time) at most 100 us, else a finding [rev 2: C1, D10.6]**; the runs use the host deadline rule of D10.6 and its watchdog (a stalled-while-running worker FAILS, an unscheduled one is INVALID and is repeated). The script exits 0 iff all hold; a missing ROM, diskette or exporter **fails** it.

## 6. Gate 4 - what the validation reads (Sonnet reads; nothing is judged by the session that Francesco must judge)

(a) `verify` with the option OFF: unchanged but for the amended assertions of 8.2 and the deleted E-LPROF tests (the count change is explained line by line); (b) `verify` with the new tests; (c) **the whole frozen suite against the ON machine**: a fresh build directory configured with `-DAMINDS_MACHINE_CORES=ON`, `ctest` all PASS (a test whose assertion is specific to the OFF layout is amended in 8.2, not skipped). **[rev 2: C4. The ON machine is about 5.06 MB and 97 frozen declarations put one on the stack, three in one frame (`test_machine_timed_bus.c:286-288`, about 15.2 MB) and two in another (`test_timing_master_clock.c:718-719`, about 10.1 MB), so the default 8 MiB stack would crash before any assertion. The run is made by the release-local script `tests/host/run_suite_cores_on.sh`, which (i) prints `ulimit -s` and the arithmetic (largest frame 3 x 5.06 MB = 15.2 MB, limit 64 MiB, 4.2 x) as its first lines; (ii) runs the two named tests under the default 8 MiB as a NEGATIVE CONTROL and requires them to crash (the expected consequence of the option's size; recorded, not a finding; if they do not crash the machine did not grow and the premise is wrong, which is a finding); (iii) runs `ctest` under `ulimit -s 65536` and requires all PASS. No frozen test is edited or skipped; no source changes; A-Q1 (xxxiv).]** (d) `oracle_cores.sh`; (e) T-LIVE under 8 repeats and one TSAN run; (f) `mutate_cores.sh` 22/22; (g) the byte-identity proofs of section 7; (h) the structural checks of section 8. **No sitting: R0541 has no board image.**

## 7. The byte-identity proofs (R0539's method, D2.1)

### 7.1 E-LPROF's deletion, the first Gate 3 commit (ADR-0079 D6.3), delete-only

The sweep at the base (`docs/sources/sweeps.out`, 14 files; the grep of the base is repeated at Gate 3's start): `CMakeLists.txt` (registration `:3623-3624`, the `verify` block `:4229-4232`), `include/aminds/am_line_profile.h`, `src/hal/rpi4/CMakeLists.txt` (option and refusals `:267-281`, `:356`, `:717-721`), `src/hal/rpi4/guest.c` (`:29-30`, `:855`, `:1104-1109`, `:1252`), `src/hal/rpi4/smp_bar.c` (nine `#ifdef` sites), `src/hal/rpi4/smp_lprof.c`, `src/hal/rpi4/smp_lprof.h`, `src/hal/rpi4/smp_rpi4.c` (`:34`: the `SMP_LONG_LINES` condition names `AMINDS_LINE_PROFILE`; after the deletion it names two options), `src/machine/am_bus.c` (`:24`, `:1223`, `:1226`, `:1619`, `:1622`), `tests/check_component_observation.sh` (R16 (a), `:2452-2459`), `tests/check_line_profile.sh` (deleted whole), `tests/check_smp_barrier.sh` (B1, B7, B11, B12 restored: `:229-230`, `:531-538`, `:746-761`, `:935-953`, `:990-1026`), `tests/check_smp_flip.sh` (`:172`, `:399-401`: the exact set of options that print the long lines), `tools/check_rpi4_driver_syntax.sh` (`:110-116`). R0537's host unit test `releases/R0537_Line_Profile/tests/host/run_unit_tests.sh` stays as history, unregistered. After the commit, `grep -rn "LINE_PROFILE\|am_lprof\|AM_LPROF" src include tests tools CMakeLists.txt` is empty. **Proof:** the default board image (plain, and Kickstart if the ROM is present) built from the base's extract and from the commit's extract, `AMINDS_IMAGE_NAME` equal, `kernel8.img` **and** the ELF `cmp`-identical (the script `tests/host/elprof_deletion_identity.sh record|check`, the form of `offbuild_identity.sh`: trees extracted outside any repository so the build identity reads `unknown-dirty` in both); the host objects of `src/machine` identical (section 7.2). The two lines that change meaning, `smp_rpi4.c:34` and `check_smp_flip.sh:399-401`, get a line each in the commit message.

### 7.2 The option OFF equals the base (D2.1)

(a) **Preprocessed identity (CS7):** for each `src/machine/*.c`, `gcc -E -P -I include` at **the post-deletion commit (Gate 3 commit 1) [rev 2: N9: removing `am_line_profile.h`'s include may change the preprocessed text by more than blank lines, so the release base is the wrong comparison]** and at the commit, with `AM_CORES` undefined, are byte-identical after removing blank lines (a script, `tests/host/off_preprocessed_identity.sh`; the headers `include/aminds/*.h` likewise through a one-line includer). (b) **Object identity:** the host objects of `src/machine` compiled `-O2 -g0 -ffile-prefix-map=...` at the base and at the commit have equal `sha256`. (c) **Board image identity:** the default plain and Kickstart images, `kernel8.img` and the ELF `cmp`-identical to the base's (R0539's `offbuild_identity.sh record` run once from the base's extract, `check` at the end; trees outside any repository; the Kickstart ROM is REQUIRED and its absence fails the script). (d) the root `CMakeLists.txt`'s default configure builds the same targets plus `aminds_machine_cores` and the new tests.

### 7.3 The option ON equals the serial schedule's output, not the OFF image's bytes

ON changes layout and adds code, so no image identity is claimed; the claim is **output equality** (section 5) and **the whole suite passing** (6 (c)).

## 8. The structural checks

### 8.1 `tests/check_cores_structure.sh` (new; with `--selftest` and mutants, as `check_smp_flip.sh` had)

- **CS1** every `_Atomic` object in `src/machine` and `include/aminds` is in the cell table (name, cell, writer function set).
- **CS2** a store to a cell word occurs only in its owner's functions (D3.1); the lock word only in `am_cores.c`.
- **CS3** the worker's translation units (`am_denise.c`, `am_cores.c`) include no `am_bus.h` and name no `am_bus_t` member; `am_cores_worker_run` calls only `am_denise_*` functions and the lock.
- **CS4** memory orders: only `acquire`, `release`, and (the lock's failure order, and the test-build counters) `relaxed` where listed; no `seq_cst`, no `atomic_thread_fence`, no `volatile` and no `__asm__` in `src/machine`; `atomic_compare_exchange_*` and `atomic_exchange*` only in `am_cores.c`.
- **CS5** no `pthread`, `sched_`, system-register or `WFE` text in `src/machine`.
- **CS6** the callers of the spin primitive are exactly the **nine** waits of D9 [rev 2: C2; seven in revision 1]; none is reachable from `am_chipset_tick`, `bus_pres_*` or `am_bus_deliver_rows`; `am_cores_wait` at `bus_den_open` precedes the call of `am_chipset_tick` in `enter_one_cck`; the position of the wrap wait precedes `am_bus_deliver_rows` in `am_machine_step`.
- **CS7** the preprocessed identity of 7.2 (a).
- **CS8** the `_Static_assert`s of 2.2 exist (a grep for each).
- **CS10 [rev 2: C6 (iv)]** the `-D` sets of the three host libraries and of the board's future images are as D2.3 says: `aminds_machine_cores` defines `AM_CORES` and not `AM_CORES_SWITCH`; `aminds_machine_cores_switch` defines both; neither defines `AM_CORES_CHECK`; the test targets that define `AM_CORES_CHECK` (T-LIVE, T-STALL) are the only ones that do; the Oracle runs, T-FA and T-SINKS link the un-instrumented library.
- **CS9** every new `am_bus_t` member is hashed or in HASH-EXCLUSIONS (`check_hash_coverage.sh` already enforces; CS9 adds the by-name list of 2.3).

### 8.2 The older assertions that move (each amended where it lives, with its reason; none is skipped)

`tests/check_component_observation.sh` R12-R14 (the ring words' reach and the hand-off: `ring_r`, `ring_w` become atomic cell words; the release function is still the only writer of `ring_r`) and R16 (a) (E-LPROF's rule, deleted with it); `tests/check_bus_discipline.sh` checks (5) and (6) (the callers of release and of sample delivery); `tests/check_denise_process_structure.sh`; `tests/check_hash_coverage.sh` (HASH-EXCLUSIONS); `tests/check_smp_flip.sh` F1 (wording; R0542 amends the refusal's wording, this release removes only the E-LPROF mentions); `tests/check_pmu_confinement.sh` (unchanged here; R0542); `tests/check_smp_barrier.sh` (the E-LPROF restorations); R0526's `test_denise_unit.c` and `test_denise_record_machine.c` (`g_den.ring_r` and `ring_w` are atomics: R-DEBUG-DENISE-MEMCMP also fires when `test_denise_unit` is touched, so the stack-struct `memcmp` of its check (2) is repaired in the same edit, or the check is replaced) and `mutate_denise_record.sh`, `mutate_denise_code.sh`, `run_controls.sh`. **The amendments are made under the ON build only where the assertion is layout-specific**; under OFF the assertions are unchanged.

## 9. Root CMake registration (R0539's pattern: `add_test` and a `verify` block with an `echo` line each)

`add_test` and `verify` entries for: `cores_fa`, `cores_layout`, `cores_queue`, `cores_mark`, `cores_merge`, `cores_sinks`, `cores_reset`, `cores_live` (T-LIVE-1..4), `cores_stall`, `cores_switch`, `cores_teardown`, `cores_wake_lat` [rev 2], `check_cores_structure.sh` (with its selftest), `mutate_cores.sh`, `oracle_cores.sh` (**not** in `verify`: it needs the ROM and diskettes, as `diff_titles.sh` was not), `run_suite_cores_on.sh` (**not** in `verify`: the ON-suite sitting of 6 (c)) [rev 2], `off_preprocessed_identity.sh` (in `verify`), `elprof_deletion_identity.sh` and `offbuild_identity.sh check` (not in `verify`: they build the board image, as R0535-R0539's identity scripts are not). The E-LPROF deletions remove R0537's `verify` block (`:4229-4232`) and its two `add_test` lines (`:3623-3624`).

## 10. The Gate 3 commit order (a Gate 3 may split further, never reorder 1-2 or merge them)

1. **Delete E-LPROF** (7.1), identity proven. 2. **T-FA in its "today" form** and the harness, registered, passing on the base. 3. Headers, types, layout and `_Static_assert`s under `AM_CORES`; T-LAYOUT; the OFF identity proofs (7.2) green. 4. Queue, waits, drains, publication, the lock, the stall record; T-QUEUE, T-MERGE, T-RESET, T-STALL. 5. The mark and the wrap wait (D7); **T-FA inverted**; T-MARK. 6. T-SINKS, T-SWITCH, T-LIVE. 7. The exporter's cores mode and the Oracle runs. 8. `check_cores_structure.sh`, the amended assertions, `mutate_cores.sh` 22/22, the root registration, the specification's status updated. Each commit leaves `verify` green.

## 11. What is not settled here (for Gate 2 to see)

1. **A-T** (the transcript assumption) is the ADR's to defend **as corrected [rev 2: B1]**; the exporter and the board's controller are the sinks that matter, and the board's controller was not re-read at this Gate (R0542 reads `guest.c` for it, and for the step granularity `[BF]` needs, D15.3).
2. **The host is not an A72**; the exclusive-pair form is shared, the microarchitecture is not (D12, Consequences).
3. **The exact `AM_CORES_CHECK` mechanism** (a per-thread counter in the test build) is the shape Gate 3 may refine; P1-P3 are the contract.
4. **`AM_ERROR_WORKER_STALLED`'s enumerator value** and the `FATAL` line's checker are R0542's grammar to finish.
5. **[rev 2: C1] The host deadline's numbers are measured on synthetic ROMs only** (`p_replaytime.out`); Gate 3 records `rcm` on the three titles and the reading rule decides.
6. **The image-size figure in `main.c`** (a documented sum, `main.c:208-250`) changes under ON; R0542 updates it.
