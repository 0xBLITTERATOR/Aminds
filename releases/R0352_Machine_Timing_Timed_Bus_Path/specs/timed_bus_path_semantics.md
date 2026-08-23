# R0352 — Technical Specification: the Timed Bus Path

Release: R0352_Machine_Timing_Timed_Bus_Path
Authority: ADR-0015 (Accepted subject to Francesco's ratification, Gate 2
union applied), under ADR-0013's binding principles. Written during the
design phase (Gate 2 union item 12 / P2-C6) so Gate 3 implements from
specification, never from recollection (Manifest Sec 31.3).

## 1. New module: `am_bus`

```c
/* include/aminds/am_bus.h — includes ONLY am_status.h / stdint.h;
 * forward-declares struct am_timing, struct am_chipset (ADR-0015 D1/E3) */
typedef enum am_bus_width {
    AM_BUS_WIDTH_BYTE = 0,
    AM_BUS_WIDTH_WORD = 1
} am_bus_width_t;

typedef struct am_bus {
    int initialized;
    struct am_timing  *timing;   /* wiring: identity, not state (D8) */
    struct am_chipset *chipset;  /* wiring: identity, not state (D8) */
    uint16_t cpu_word_cycles;    /* word bus cycles granted since the last
                                  * instruction boundary; single owner
                                  * (obligation (g)); consumer: the machine
                                  * step's boundary charge (P2-R6) */
    uint8_t  cycle_cck_debt;     /* 0 or 2: the granted cycle's own 2 CCK,
                                  * paid before the next eligibility test
                                  * or at the boundary — the deferred-
                                  * elapse form of D4's "performs its
                                  * transfer at the grant CCK and then
                                  * elapses two CCK" */
} am_bus_t;

am_status_t am_bus_init(am_bus_t *bus, struct am_timing *timing,
                        struct am_chipset *chipset);
am_status_t am_bus_reset(am_bus_t *bus);          /* bookkeeping only; wiring untouched */
am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width);
am_status_t am_bus_settle(am_bus_t *bus);          /* pay outstanding cycle debt */
am_status_t am_bus_elapse(am_bus_t *bus, uint32_t cck); /* idle CCKs through the
                                                          * per-CCK order; no arbiter test */
am_status_t am_bus_instruction_boundary(am_bus_t *bus, uint16_t published_n);
```

### 1.1 `am_bus_cpu_cycle` — the grant loop (ADR-0015 D4, normative example binding)

1. Validate arguments (`bus`, initialized). All validation completes
   before any CCK is consumed.
2. **Settle**: if `cycle_cck_debt == 2`, consume 2 CCK (each consumed CCK
   = `am_timing_tick` then `am_chipset_tick`, in that order and no
   other); debt ← 0.
3. **Eligibility loop**: while `timing->hpos` is odd (not CPU-eligible),
   consume 1 CCK (a denial costs exactly one CCK).
4. **Grant**: the access is granted at the current CCK. The caller
   (Memory) performs the 16-bit transfer immediately after return — the
   transfer is AT the grant CCK, before any other participant's next
   slot. Record: `cpu_word_cycles++`; `cycle_cck_debt = 2`.
5. Return `AM_OK`. `address`/`is_write`/`width` are recorded nowhere
   today (arbiter ignores them; carried for the trace hook, ADR-0013 D6
   vocabulary, and F-8).

Deferred-elapse equivalence (why this implements D4's normative text):
by the time anything can observe the machine — the next eligibility
test, an idle elapse, or the boundary — the granted cycle's 2 CCK have
been consumed through the same (1)-(2) order; and the transfer happened
at the grant CCK. The worked reset trace below is the binding check.

### 1.2 `am_bus_instruction_boundary(bus, n)` — the charge (ADR-0015 D5)

1. Settle outstanding debt.
2. If `n` is odd → return error (never a silent floor in `n/2`); the
   status code is `AM_ERROR_INVALID_ARGUMENT` (an odd `n` can only be a
   corrupted publication — no documented 68000 total is odd, asserted
   exhaustively at Gate 4).
3. `remainder = n/2 − 2·cpu_word_cycles`. If `remainder ≥ 0`: elapse it.
   If `remainder < 0`: **X-C6** — charge nothing further; the total
   stands at the time actually granted (possible only for
   Group-0-consumed executions with deep effective addresses; the
   invariant `4·(r+w) ≤ n` over all published cells plus the
   trapped-only-overrun fact, both Gate-4-asserted, guarantee the branch
   cannot absorb a non-trapped divergence).
4. `cpu_word_cycles = 0`. Return `AM_OK`.

The `UNAVAILABLE`/`NONE` refuse-to-charge check (D5(i)) lives in
`am_machine_step`, which is the component that reads
`last_instruction_timing` — the bus never reads CPU state.

## 2. `am_memory` changes

```c
struct am_bus;                    /* forward declaration ONLY (E3) */
typedef struct am_memory {
    int initialized;
    struct am_bus *bus;           /* NULL = bench posture (zero-init) */
    unsigned char data[AM_MEMORY_INTERIM_SIZE];
} am_memory_t;
am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus);
```

### 2.1 The six existing accessors — the CPU's bus-cycle path

Contract, stated in `am_memory.h` (ADR-0015 D2, obligation (b)):
**`const am_memory_t *` promises the storage is not modified; it has
never promised that machine time stands still.**

Each accessor, with a bus attached:
1. ALL existing validation first (null, initialized, range). A rejected
   access consumes no machine time (atomicity — no bus call has happened
   yet).
2. Per 16-bit bus cycle: `am_bus_cpu_cycle(bus, cycle_address,
   is_write, width)`; **if it returns non-`AM_OK`, propagate
   immediately and perform NO storage transfer** (P2-C6's named case);
   otherwise perform that cycle's own 16-bit (or 8-bit) storage
   transfer immediately.
3. Cycle decomposition: `read8`/`write8` → one BYTE cycle at `address`;
   `read16`/`write16` → one WORD cycle at `address`; `read32`/`write32`
   → **two WORD cycles, low address (high-order word) first**, each with
   its own grant and its own 16-bit transfer (ADR-0015 D2, Alt C2 — no
   invented atomicity).

With `bus == NULL`: byte-identical to today's behaviour, single storage
operation, no timing. Every existing bench suite runs unchanged.

### 2.2 The storage sextet — the untimed path

`am_memory_storage_read8/16/32`, `am_memory_storage_write8/16/32`:
byte-identical to the bench behaviour of the six accessors; NEVER
consult the bus (this is what breaks the call cycle, E3). Users: DMA
participants (their slot was granted by the arbiter that scheduled
them), composed-machine test seeding, observation (Sec 15.7).
**`am_cpu.c` contains zero calls to this sextet** — structural check,
ADR-0015 D13(i), enforced by `tests/check_bus_discipline.sh`.

## 3. `am_machine` changes

```c
typedef struct am_machine {
    am_cpu_t cpu;
    am_memory_t memory;
    am_timing_t timing;
    am_chipset_t chipset;
    am_bus_t bus;
    int initialized;
} am_machine_t;
```

- `am_machine_init`: subsystem inits, then `am_bus_init(&m->bus,
  &m->timing, &m->chipset)`, then `am_memory_attach_bus(&m->memory,
  &m->bus)`. All wiring here and nowhere else (E3). Obligation (f):
  asserted by test.
- `am_machine_reset` (ADR-0015 D9): `am_timing_reset` →
  `am_chipset_reset` → `am_memory_reset` (preserves contents AND the
  attachment) → `am_bus_reset` (bookkeeping zeroed; wiring untouched) →
  `am_cpu_reset` (its two vector `read32`s are timed: 4 word cycles,
  grants at hpos 0/2/4/6) → settle → elapse to the RESET row's 20 CCK
  (`40(6/0)`, Table 8-14). **Normative end state: `timing.cck == 20`.**
  The documented-vs-real read gap (6 vs 4: the handler-prefetch pair,
  S-1) is registered as **X-P15**.
- `am_machine_step` (clause (iii), R0352 scope):
  1. (Boundary poll: vacuous until R0353 — no interrupt source exists.)
  2. `st = am_cpu_execute_instruction(&m->cpu, &m->memory)`; on
     non-`AM_OK`: settle, return `st` (D6: granted cycles stay charged;
     no remainder; deterministic retry; non-historical timeline —
     stated in `am_machine.h`).
  3. Kind check (D5(i)): `UNAVAILABLE` or `NONE` → settle, return
     `AM_ERROR_INVALID_ARGUMENT`-family error (refuse-to-charge,
     disclosed; structurally unreachable while every row publishes).
  4. `return am_bus_instruction_boundary(&m->bus,
     m->cpu.last_instruction_timing.n)`.
  - Interim disclosure: STOP executes without halting until R0353
    (ADR-0015 D10/D11); an initialized-but-never-reset machine executes
    deterministically from the init-state CPU; historical operation
    begins at `am_machine_reset` (pass 1 R1 — stated in `am_machine.h`).

## 4. `am_chipset` change

`am_status_t am_chipset_tick(am_chipset_t *chipset,
const struct am_timing *timing)` — no-op placeholder; introduced now so
the per-CCK participant order is structural code (ADR-0015 D4; union
item 10). No other chipset change in R0352.

## 5. Worked examples (binding traces)

- **Reset**: bus zeroed; fetch SSP: cycles at hpos 0 (grant, debt 2) and
  hpos 2 (settle consumes 0,1; grant at 2, debt 2); fetch PC: grants at
  4 and 6; after cpu_reset: cck = 6, debt = 2, count = 4. Settle → cck 8.
  Remainder 20 − 2·4 = 12 → elapse → **cck 20**.
- **NOP at even boundary**: fetch grant at the boundary slot; count 1;
  boundary: settle (2 CCK), remainder 4/2 − 2 = 0 → step = exactly 2 CCK.
- **Mis-phased fetch**: boundary lands at odd hpos (e.g. after BSR.B's
  9-CCK step: 3 cycles = 6 CCK + remainder 3): next fetch pays 1 denial
  CCK, then grants — the parity wait F-6 describes, on top of the
  documented `n` (ADR-0013 clause (iii): "bus waits included").
- **X-C6**: `MOVE.L (xxx).L,(xxx).L` with an odd destination: pre-fault
  word cycles + the entry's granted cycles exceed X-C2's published
  50(4/7) = 25 CCK; boundary charges nothing further; total = granted
  time. Exact expected `cck` is pinned by the test, not prose.

## 6. Error contract

Unchanged severity model: all failures are host-level
(`AM_ERROR_INVALID_ARGUMENT`, `AM_ERROR_NOT_INITIALIZED`); no new status
code is introduced (the refuse-to-charge and odd-`n` branches reuse
`AM_ERROR_INVALID_ARGUMENT` — Gate 1's naming choice per P2-C4, recorded
here). A failed step leaves the machine deterministic but
non-historical (ADR-0015 D6).

## 7. Out of scope (disclosed)

R0353's half (poll, clause (ii), STOP state, X-C7, level-7 edge,
priority arbitration); the trace hook; regions; DMA participants; TAS
lock (S-2 stands, D12).
