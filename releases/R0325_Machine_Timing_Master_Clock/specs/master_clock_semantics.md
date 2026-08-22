# Technical Specification — The CCK Master Clock
Release: R0325_Machine_Timing_Master_Clock
Gate: 1 — Specification Approval (drafted on Fable 5 at effort Max, per
`CLAUDE.md`'s design-phase model override)
Authority: Manifest Sec 17.2/17.3 (CCK as master reference), 15.6 (state
ownership), 4.4 (determinism); ADR-0013 (Accepted 2026-08-22); Research findings
F-1, F-2, F-3 and hypothesis H-1 in
`../docs/research_machine_timing_ground_truth.md`.

## 1. Objective

Replace the R0002 placeholder `am_timing_t` with the real master clock of
the virtual Amiga: an integer CCK counter with derived beam counters for
both video standards the Amiga 500 shipped in, and redefine
`am_machine_step` as one CCK of machine time (ADR-0013, idle clause). No
CPU, DMA, or chipset participation is introduced — this Release is the
clock alone.

## 2. Ground truth this specification transcribes

| Quantity | PAL | NTSC | Source |
|---|---|---|---|
| Colour clock frequency (documentation constant) | 3,546,895 Hz | 3,579,545 Hz | AHRM "Vertical Beam Position": "One horizontal count takes one cycle of the system clock (processor is twice this)." |
| 68000 clock periods per CCK | 2 | 2 | same; cross-checked against 7.09379 / 7.15909 MHz (AHRM Ch. 1) |
| Line length in CCK | 227, every line | 227 (short) / 228 (long), alternating | AHRM "Horizontal Beam Position": "Every other line is a long line (228 color clocks, 0-$E3), with the others being 227 color clocks long. In PAL, they are all 227 long." |
| Lines per frame, non-interlaced | 312 | 262 | AHRM "Vertical Beam Position": "There are actually 262 NTSC (312 PAL) possible vertical positions." |
| CCK per frame (derived) | 312 × 227 = 70,824 | 131 × 227 + 131 × 228 = 59,605 | arithmetic on the above |

Interlaced long fields (313 / 263 lines) are Agnus state and out of scope
(Sec 8).

## 3. Interface (`include/aminds/am_timing.h`)

```c
typedef enum am_timing_standard {
    AM_TIMING_STANDARD_PAL  = 0,
    AM_TIMING_STANDARD_NTSC = 1
} am_timing_standard_t;

/* Documentation constants: never used in machine arithmetic. */
#define AM_TIMING_CCK_HZ_PAL             3546895u
#define AM_TIMING_CCK_HZ_NTSC            3579545u
#define AM_TIMING_CPU_CLOCKS_PER_CCK     2u

/* Historical line/frame structure. */
#define AM_TIMING_LINE_CCK_SHORT         227u
#define AM_TIMING_LINE_CCK_LONG          228u
#define AM_TIMING_LINES_PER_FRAME_PAL    312u
#define AM_TIMING_LINES_PER_FRAME_NTSC   262u
#define AM_TIMING_CCK_PER_FRAME_PAL      70824u
#define AM_TIMING_CCK_PER_FRAME_NTSC     59605u

typedef struct am_timing {
    int initialized;
    am_timing_standard_t standard;  /* fixed at init; survives reset */
    uint64_t cck;                   /* CCK elapsed since reset; the master clock */
    uint16_t hpos;                  /* 0 .. current line length - 1 */
    uint16_t vpos;                  /* 0 .. lines per frame - 1 */
    uint32_t frame;                 /* frames completed since reset */
} am_timing_t;

am_status_t am_timing_init(am_timing_t *timing, am_timing_standard_t standard);
am_status_t am_timing_reset(am_timing_t *timing);
am_status_t am_timing_tick(am_timing_t *timing);
am_status_t am_timing_line_length(const am_timing_t *timing, uint16_t *out_cck);
am_status_t am_timing_lines_per_frame(const am_timing_t *timing, uint16_t *out_lines);
```

Design notes:

- Plain integers only; the struct stays trivially copyable and
  `memcmp`-comparable (the skeleton suite's determinism checks rely on
  this for the whole `am_machine_t`).
- `uint64_t cck`: at 3.55 MHz a 32-bit counter wraps in ~20 minutes of
  machine time; 64 bits never wraps in practice and keeps "time since
  reset" a simple, honest number. No wrap behaviour is specified and none
  is tested.
- `hpos`/`vpos` are slot/line indices, not the hardware's VHPOSR
  encoding (which is Agnus register state — Custom Chipset milestone).
- The two query functions exist for observability (Manifest Sec 15.7) and
  so future participants (Copper, display) never re-derive the rule.

## 4. Behaviour

### 4.1 `am_timing_init(timing, standard)`

- `timing == NULL` → `AM_ERROR_INVALID_ARGUMENT`.
- `standard` not one of the two enumerators → `AM_ERROR_INVALID_ARGUMENT`
  (no default, no clamping — Sec 7.2).
- Otherwise: zero the struct, store `standard`, set `initialized = 1`,
  return `AM_OK`. The range check on `standard` precedes the zeroing, so
  on rejection the struct is genuinely untouched. Unlike `am_machine_init`, no double-init detection is
  needed or performed: the machine owns the lifecycle and calls this
  exactly once (R0002 posture, unchanged).

### 4.2 `am_timing_reset(timing)`

- `NULL` → `AM_ERROR_INVALID_ARGUMENT`; uninitialised →
  `AM_ERROR_NOT_INITIALIZED`.
- Otherwise `cck = hpos = vpos = frame = 0`, `standard` preserved,
  `AM_OK`. Idempotent.

Reset defines the origin of machine time: CCK 0 is the first colour clock
of line 0 of frame 0. No relationship between this origin and the
hardware's own power-on beam phase is claimed (none is documented).

### 4.3 `am_timing_tick(timing)` — exactly one CCK

- `NULL` → `AM_ERROR_INVALID_ARGUMENT`; uninitialised →
  `AM_ERROR_NOT_INITIALIZED`.
- Otherwise, in this order:
  1. `cck += 1`.
  2. `hpos += 1`. If `hpos == L(vpos)` — the length of the line being
     left, per 4.5 — then `hpos = 0` and `vpos += 1`.
  3. If `vpos == N` (lines per frame, per 4.6) then `vpos = 0` and
     `frame += 1`.
  4. `AM_OK`.

The counters therefore always satisfy `hpos < L(vpos)` and `vpos < N`
after every call, and `cck` equals the total number of successful ticks
since reset.

### 4.4 Queries

- `am_timing_line_length` returns `L(vpos)` for the current line;
  `am_timing_lines_per_frame` returns `N`. Both: `NULL` pointer (either
  argument) → `AM_ERROR_INVALID_ARGUMENT`; uninitialised →
  `AM_ERROR_NOT_INITIALIZED`; output unmodified on error.

### 4.5 Line length `L(vpos)`

- PAL: `L = 227` for every line.
- NTSC: `L = 228` when `vpos` is odd, `227` when even. **This phase is
  hypothesis H-1** — the AHRM states the alternation but not which line
  is long. It is a documented convention: deterministic, testable,
  isolated in one function, and flagged for verification by the Custom
  Chipset milestone's beam-counter work. Display-visible behaviour does
  not depend on it ("The display sees all these lines as 227 1/2 color
  clocks long").

### 4.6 Lines per frame `N`

- PAL 312; NTSC 262. Non-interlaced, constant. (Per-frame CCK totals:
  PAL 70,824; NTSC 131 × 227 + 131 × 228 = 59,605 — 262 is even, so the
  alternation contributes exactly 131 of each length regardless of H-1's
  phase.)

## 5. Machine integration (`am_machine.h` / `am_machine.c`)

- New machine-level constant, documented as provisional (ADR-0013,
  Decision 4):

  ```c
  /* Provisional machine-profile choice (Manifest Sec 15.2); see ADR-0013. */
  #define AM_MACHINE_VIDEO_STANDARD AM_TIMING_STANDARD_PAL
  ```

- `am_machine_init` calls `am_timing_init(&machine->timing,
  AM_MACHINE_VIDEO_STANDARD)`; every other subsystem call is unchanged.
  The `step_count = 0` assignment is removed with the field.
- `am_machine_reset` is unchanged in structure (it already cascades
  `am_timing_reset`); the `step_count = 0` assignment is removed.
- `am_machine_step`: after the existing argument/initialisation checks,
  `return am_timing_tick(&machine->timing);`. Its doc comment states
  ADR-0013's full definition (one CCK while the CPU is not executing an
  instruction; the instruction's CCK-exact duration once a CPU is wired —
  not in this Release).
- The `step_count` field and its comment are deleted from `am_machine_t`.

## 6. Zero-diff guarantees

`include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_status.h`, `src/hal/**`, and every pre-R0325 test file
except `tests/machine/test_machine_skeleton.c` are not modified.

## 7. Validation requirements (see `validation_strategy.md`)

Host-side, two suites:

- `test_machine_skeleton` (extended in place): the step test asserts
  `m.timing.cck` (0 → 1 → 3) instead of `step_count`; every other check
  unchanged and still passing — proving the lifecycle shape R0002 froze
  is intact.
- `test_timing_master_clock` (new): argument validation; init/reset
  semantics; PAL line/frame boundaries; NTSC alternation per 4.5 and
  frame boundary; exact per-frame totals for both standards; determinism
  (`memcmp` of two machines after N steps); the documentation constants'
  values; the machine-level integration (`am_machine_step` ticks exactly
  one CCK; reset returns time to the origin and keeps the standard).

Bare-Metal Target Validation: not applicable — `src/hal/rpi4/main.c` has
no connection to `aminds_machine` (verified by reading it), and this
Release changes nothing under `src/hal/`.

## 8. Explicitly out of scope (disclosed)

- CPU wiring of any kind; `am_cpu_execute_instruction` remains isolated
  (ADR-0006 posture) — R0327.
- CPU instruction timing data — R0326.
- The bus path, arbiter, even-slot rule, wait states — R0327 (ADR-0014).
- Interlace / long fields (LOF), VHPOSR encoding, beam-position
  registers — Custom Chipset milestone.
- Genlock frequency variation (±2%) — never (no such device in scope).
- Real-time pacing, HAL hardware tick — platform-layer Release.
- Any relationship between `am_machine_step` and wall-clock time (as
  R0002's `execution_lifecycle.md` already stated; now by design, not by
  deferral).
