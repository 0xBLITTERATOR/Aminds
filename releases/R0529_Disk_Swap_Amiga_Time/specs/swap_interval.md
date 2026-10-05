# R0529 — specification: the disk swap as an event in Amiga time (against ADR-0071, revision 2, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default, no escalation, decided at Gate 0; **recorded deviation, rule 14 (C12):** Gate 2 attempt 1 ran on Opus/high by the orchestrator's escalation, reason a numbered ADR that changes what the guest observes; Gate 3 stays Sonnet, as in ADR-0071's header). Gate 1, **Revision 2, 2026-10-04** (revision 1 was written on tree `4bdb5576`; this revision applies Gate 2 attempt 1's conditions C1–C12, `docs/gate2_blind_review_1.md`), written on the tree at `9aa307cf` (clean). `git diff 1a040dfa HEAD -- src include tools` is empty, so `src/`, `include/` and `tools/` are R0525's frozen `1a040dfa`. The files this specification changes, as they stand: `src/hal/rpi4/main.c` (sha256 `99b9cc800ecb2871eddbdcb537ed4ab2f6d2ae8332ccfecae5d2d180150d6be7`, git blob `b874fd70b11ce3564fa773e662e3af07d97bd5bc`), `tests/check_component_observation.sh`, `src/hal/rpi4/CMakeLists.txt`, `CMakeLists.txt`; one new unit (`include/aminds/am_disk_swap.h`, `src/hal/am_disk_swap.c`); and, **outside this release's directory and at Gate 3 only (nothing is created there at Gate 1)**, R0525's `tests/host/ref/ks_disk_swap_r0525.inc` (new) and `tests/host/extract_new_driver.sh` (a header note and the changed source of one extracted function), amended where the assertion lives (§6). **Not edited:** `src/machine/`, `include/aminds/am_disk_io.h`, `src/hal/am_disk_io.c`, `src/hal/rpi4/am_disk_select.{c,h}`, `src/hal/rpi4/am_storage_rpi4.c`, `tools/refexport/`, `reference/`.

The authority is Manifest v2.1 §17.3, then ADR-0068 with Amendment A2, then **ADR-0071 as drafted in `docs/adr_0071_draft.md`** (this file is a specification against it and takes effect only if Francesco ratifies it), then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with ADR-0071 is a defect of this file. Line references are to the tree above and were opened in this session.

**Reference implementation.** None. Gate 0's scratch programs (`docs/gate0_scratch/x1_crossing.c`, `x2_rom_poll.c`, `x3_rom_crossing.c`) are **experiments against the drive model and the ROM**, not the unit and not the driver; Gate 3 writes both from §2 and §3. No scratch differential of the new driver against R0525's was run before ratification (the precedent of R0524 and R0525 did one): **T-DIFF-Z (§6) is therefore a Gate 3 acceptance obligation, and a divergence it finds outside the intended differences listed in §6 returns the release to Gate 1 and Gate 2; it is not repaired in code.**

**Not in this release** (Smallest Correct Change, Manifest §6.5): the motor interlock (unless Q1 asks for it); the swap in the hash image and the comparison of swaps (R-0070-SWAP); the exporter's single-event insert (R-SW-EXP); the second buffer, the two-file storage unit, the sliced load (R-IC-DISKSTOP); the burst's cause (R-SW-BURST: only its instrumentation); any change to `am_disk_io`, `am_disk_select`, the storage unit or the machine.

## 1. The state machine of the swap

**Where it runs.** In `ks_field` (`main.c:2382`), on the bus thread, at each field-closing boundary, in this order — the new statement is the second:

1. (unchanged) `gov_field_paced`, `kbd_input_poll`, `am_input_port_boundary` (the keyboard model's tick, the pointing hook, the queued events, **/KBRST**, `main.c:2420`) and the halt block;
2. **new: `ks_swap_boundary(&g_machine)`** — advances the swap unit's count and, when the insert is due, makes it;
3. (unchanged) the gesture: `am_disk_select_take` (`:2445`) and, without `AMINDS_BOARD_HASH`, `ks_disk_swap` (`:2454`);
4. (unchanged) `am_disk_io_publish` and `ks_persist`, last (`:2470-2471`).

**Boundary arithmetic.** The boundary at which a gesture is taken is **B0**; the unit's boundary count at B0 is **F** (the count was incremented at step 2 of B0, before the gesture). The insert is due at the boundary whose count is **F + N** (**B0 + N**), at step 2, so a gesture taken at B0 + N finds the diskette in. Between the eject (step 3 of B0) and the insert (step 2 of B0 + N) the machine runs the steps of N field-closing boundaries: the drive is empty for N fields.

**States.**

| state | the drive | the unit | meaning |
|---|---|---|---|
| **IN** | a diskette | not pending | rest |
| **EMPTY-PENDING** | empty | pending: `name` set, `elapsed` counting | the interval |
| **EMPTY-IDLE** | empty | not pending | after a failed load, a refused arm or a refused insert (today's "left EMPTY" outcome); the next gesture recovers |

**Transitions and prints** (every existing `[R0479]` line keeps its text; `F`, `F'` and `due` are the unit's counts; the nine texts under *New lines* are exact):

| from | event, at a boundary | calls, in order | to | prints |
|---|---|---|---|---|
| any | the unit's count (step 2) | `am_disk_swap_boundary`: `fields++`; IDLE or WAIT | same | — |
| IN, EMPTY-IDLE | gesture taken | `ks_disk_swap`: busy? no → window count → `[R0479] disk change requested` → `am_disk_io_eject` | (below) | |
| " | eject refused | — | IN (EMPTY-IDLE stays) | `[R0479] eject refused - the diskette stays in` |
| " | eject ok | print F; `ks_persist`; `am_disk_io_retry_pending` | | `[R0529] eject at field F` |
| " | sectors outstanding | `am_disk_io_reinsert` | **IN** | `[R0479] WARNING: …` (today's) |
| " | load fails | — | **EMPTY-IDLE** | `[R0479] load failed - the drive is left EMPTY…` (today's) + the storage unit's own lines |
| " | load ok, arm refused | — | **EMPTY-IDLE** | `[R0529] swap interval refused - the drive is left EMPTY` |
| " | load ok, armed | `am_disk_swap_begin`; `gov_prime` | **EMPTY-PENDING** | the storage unit's `loaded … stop=…us` line, then `[R0529] the drive stays empty for N fields: NAME is inserted at field F+N` |
| EMPTY-PENDING | boundary, `elapsed < N` | WAIT | same | — |
| EMPTY-PENDING | boundary, `elapsed == N` | DUE: `am_disk_io_insert`; on ok `am_disk_select_set_current`; `gov_prime` only if the insert took ≥ 19,967 µs | **IN** | `[R0529] insert at field F+N: NAME (N fields empty) insert_us=U`, then `[R0479] inserted: NAME - DSKCHANGE stays low until the guest steps the heads (Table 8-5)` |
| " | insert refused | — | **EMPTY-IDLE** | `[R0479] insert refused`, then `[R0529] the drive stays EMPTY` |
| EMPTY-PENDING | gesture taken | `ks_disk_swap`: busy → refuse; `am_disk_select_set_current(NAME)` | same | `[R0529] disk change NOT taken at field F': the drive is empty until field F+N; requested NAME2` |
| EMPTY-PENDING | /KBRST (step 1) | none: the machine reset ejects nothing and inserts nothing (`am_drive.c:639-683`, `:646`) | same | the port's own lines |
| EMPTY-PENDING | boundary at which the insert is due **and** a gesture is taken | step 2 inserts (→ IN); step 3 takes the gesture as a new swap | IN → (as from IN) | both sequences' lines |

**New lines (exact texts, each ending `\n`; numbers are decimal, from `put_dec`, `main.c:288`).**
`[R0529] eject at field <F>` · `[R0529] the drive stays empty for <N> fields: <NAME> is inserted at field <F+N>` · `[R0529] insert at field <F+N>: <NAME> (<N> fields empty) insert_us=<U>` · `[R0529] the drive stays EMPTY` · `[R0529] swap interval refused - the drive is left EMPTY` · `\n[R0529] disk change NOT taken at field <F'>: the drive is empty until field <F+N>; requested <NAME2>`. `<NAME>` is the incoming catalogue name. `<N>` is the unit's interval, read through `am_disk_swap_interval(&g_swap)` and **never from the macro** (§3). Fields are the unit's boundary count (§2), **not** the machine's `timing.frame` and not claimed equal to the exporter's `s->field` (ADR-0071 D10).

**What the guest observes** is ADR-0071 D8's table, which this specification does not restate; the model's behaviour in each row is exercised, not assumed, by T-X (§6).

## 2. The unit `am_disk_swap`

### 2.1 Place and build

`include/aminds/am_disk_swap.h`, `src/hal/am_disk_swap.c`: a portable HAL unit, host-compilable, **no board, storage, UART, machine or `am_disk_io` header**, `stdint.h` and `stddef.h` only; no allocation, no file-scope state, no `static` inside a function; it prints nothing, calls nothing outside itself and keeps no clock. Added to the common HAL list in `src/hal/rpi4/CMakeLists.txt` beside `am_disk_io.c` (`:515`, with the comment block of `:512-514` as precedent) and to the host test targets. It is linked into both board images; the hash image never references it (§3).

### 2.2 Constants, types

```c
#define AM_DISK_SWAP_POLL_FIELDS      25u   /* Kickstart 1.3's idle poll of DF0, measured on the model for an IDLE guest: Gate 0 X2 (R-SW-POLL) */
#define AM_DISK_SWAP_WRITE_FIELDS     26u   /* the longest DMA write: ceil(16,383 words x 112 cck / 70,824 cck per PAL field) = ceil(25.91) (ADR-0071 D2(b)(ii)); tied to the machine's constants in T-U and by a _Static_assert in main.c */
#define AM_DISK_SWAP_FLOOR_FIELDS     (((AM_DISK_SWAP_POLL_FIELDS + 1u) > AM_DISK_SWAP_WRITE_FIELDS) ? (AM_DISK_SWAP_POLL_FIELDS + 1u) : AM_DISK_SWAP_WRITE_FIELDS)
                                            /* 26: the LARGER of the two bounds of ADR-0071 D2(b): an idle guest's poll plus one, the longest transfer */
#define AM_DISK_SWAP_INTERVAL_FIELDS  100u  /* C-SW1: a convention above the floor (ADR-0071 D2, Q2) */

enum { AM_DISK_SWAP_OK = 0, AM_DISK_SWAP_ERR_FLOOR = -1, AM_DISK_SWAP_ERR_BUSY = -2, AM_DISK_SWAP_ERR_ARG = -3 };
enum { AM_DISK_SWAP_IDLE = 0, AM_DISK_SWAP_WAIT = 1, AM_DISK_SWAP_DUE = 2 };

typedef struct am_disk_swap {
    uint32_t    interval;     /* [driver] N; 0 until a successful init */
    uint32_t    fields;       /* [driver] field-closing boundaries counted since init (wraps at 2^32; used for prints only) */
    uint32_t    elapsed;      /* [driver] boundaries since the eject, while pending */
    uint32_t    ejected_at;   /* [driver] `fields` at the gesture's boundary */
    const char *name;         /* [driver] the incoming diskette's catalogue name while pending, else NULL */
} am_disk_swap_t;
```

Each of the four macros carries, in its comment, the ADR clause that fixes it (No Magic, §7.2). The header comment states: what the unit is (the countdown only; it calls nothing, so the driver stays the only caller of every function of `am_disk_io`, A2.D3), the one tag `[driver]` and its meaning (written and read only by the driver's boundary-time code on the bus thread; no host-half function touches it), the floor's two derivations (the poll, for an idle guest; the longest transfer) and R-SW-POLL, that `fields` is **not** an input to the retry cadence (that stays the published `pub_frame`, A2.D4), and ADR-0071 by number.

### 2.3 The five members, their one owner

Five members, **all `[driver]`**: `interval` (written by `init`; read by `begin`, `boundary`, `due_field`, `interval`), `fields` (written by `init`, `boundary`; read by `fields`, `begin`, `due_field`), `elapsed` (written by `begin`, `boundary`), `ejected_at` (written by `begin`; read by `due_field`), `name` (written by `begin`, `boundary`; read by `busy`, `name`). Every word has writers in this unit's functions only. The check pins the set and the tag (§4, row (16)).

### 2.4 Functions (eight; the check pins the set)

- `int am_disk_swap_init(am_disk_swap_t *sw, uint32_t interval)` — `memset` the unit; if `interval < AM_DISK_SWAP_FLOOR_FIELDS` return `AM_DISK_SWAP_ERR_FLOOR` leaving `interval == 0`; else set it, return `AM_DISK_SWAP_OK`. NULL `sw`: `AM_DISK_SWAP_ERR_ARG`.
- `uint32_t am_disk_swap_interval(const am_disk_swap_t *sw)` — `interval` (0 for a zeroed unit, an unwired unit or after a refused `init`; NULL: 0). **The board prints N through it** (§3, C3): the driver's lines state the unit's own interval, so a test that initialises the unit with any N from 26 to 120 gets exact lines.
- `int am_disk_swap_busy(const am_disk_swap_t *sw)` — 1 while pending (`name != NULL`), else 0; NULL: 0.
- `uint32_t am_disk_swap_fields(const am_disk_swap_t *sw)` — `fields`.
- `uint32_t am_disk_swap_due_field(const am_disk_swap_t *sw)` — `ejected_at + interval` (mod 2^32); meaningful while pending.
- `const char *am_disk_swap_name(const am_disk_swap_t *sw)` — `name` (NULL when not pending).
- `int am_disk_swap_begin(am_disk_swap_t *sw, const char *name)` — arms: if `sw` or `name` is NULL: `AM_DISK_SWAP_ERR_ARG`; if pending: `AM_DISK_SWAP_ERR_BUSY`; if `interval < AM_DISK_SWAP_FLOOR_FIELDS` (an unwired unit): `AM_DISK_SWAP_ERR_FLOOR`; each leaves the unit unchanged. Else `elapsed = 0`, `ejected_at = fields`, `name = name`; return `AM_DISK_SWAP_OK`.
- `int am_disk_swap_boundary(am_disk_swap_t *sw, const char **name_out)` — **once per `ks_field` call, whatever the state**: `fields++`; if not pending return `AM_DISK_SWAP_IDLE`; `elapsed++`; if `elapsed < interval` return `AM_DISK_SWAP_WAIT`; otherwise (`elapsed == interval`) set `*name_out` (when non-NULL) to the name, clear `name` (not pending) and return `AM_DISK_SWAP_DUE`. NULL `sw`: `AM_DISK_SWAP_IDLE`.

The pointer `name` points into the board's catalogue (`am_disk_select_t::name`, `am_disk_select.h`), which is filled once at boot, before the run, by `ks_catalog_entry` (`main.c:1595-1618`, `am_storage_list_each` at `:1753-1754`) and never changed; the unit does not copy it, and says so in its header.

### 2.5 Invariants (T-U checks each; the check cannot)

- **U1 — pending ⇔ `name != NULL`**; `elapsed < interval` while pending.
- **U2 — `fields` moves by exactly 1 per `boundary` call**, in every state, and by nothing else.
- **U3 — the countdown is exact**: after `begin` at count F, the next `interval − 1` calls of `boundary` return WAIT and the `interval`-th returns DUE with `fields == F + interval`; the call after that returns IDLE.
- **U4 — the floor is enforced twice, and is the larger of its two bounds**: `init` refuses an interval below 26 and `begin` refuses an unwired unit; compile-time `_Static_assert`s in the header say `AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS`, `AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_POLL_FIELDS + 1u` and `AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_WRITE_FIELDS`. The header cannot include a machine header; the tie of `AM_DISK_SWAP_WRITE_FIELDS` to the machine's own constants is T-U's and `main.c`'s (§3).
- **U5 — a zeroed unit is safe** (as A2's I7): `busy` 0, `boundary` IDLE with `fields` moving, `begin` `AM_DISK_SWAP_ERR_FLOOR`, nothing dereferenced.
- **U6 — wrap**: with `fields` within N of 2^32 the countdown is still exact (it counts `elapsed`, not an absolute field), and `due_field` wraps with `fields`.

## 3. `main.c`, function by function (and the units this release does not change)

Positions are those of the tree above. The history comments of R0479 and R0525 stay where they are; the new comments cite ADR-0071 and give the reason, not the history.

| today | after | note |
|---|---|---|
| `#include "aminds/am_disk_io.h"` (`:25`) | **plus** `#include "aminds/am_disk_swap.h"` | |
| `static am_disk_io_t g_disk_io;` (`:1555`) | kept; **new**, under `#ifndef AMINDS_BOARD_HASH`: `static am_disk_swap_t g_swap;` | named only as the first argument of `am_disk_swap_*` (§4, R10 (k)) |
| `am_disk_io_init(&g_disk_io, …)` (`:1741`) | kept; **new** beside it, under the same guard: `_Static_assert(AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS, "…");`, **`_Static_assert(AM_DISK_SWAP_WRITE_FIELDS >= (16383u * AM_DRIVE_WORD_CCK + AM_TIMING_CCK_PER_FRAME_PAL - 1u) / AM_TIMING_CCK_PER_FRAME_PAL, "…");`** (16,383 is DSKLEN's 14-bit length field, AHRM node0192; `main.c` already sees `AM_DRIVE_WORD_CCK` through `am_machine.h` and `AM_TIMING_CCK_PER_FRAME_PAL` through `am_timing.h`, `:34`; the quotient is 26) and `(void)am_disk_swap_init(&g_swap, AM_DISK_SWAP_INTERVAL_FIELDS);` | the return is `OK` by the assert; a zeroed unit (the boot returns before wiring when the card does not initialise, `main.c:1715-1719`) refuses to arm (U5) and no gesture can exist without a catalogue (`am_disk_select_take` needs two entries, `am_disk_select.c:164-166`) |
| `ks_persist` (`:2257-2264`) | **unchanged** | names no swap object (§4, R10 (o)) |
| `ks_disk_swap` (`:2287-2361`, function `:2288-2360`) | **same name, signature and `#ifndef AMINDS_BOARD_HASH` guard**; body below | |
| — | **new**, under the same guard, right after it: `static void ks_swap_boundary(am_machine_t *m)` | |
| `ks_field` (`:2382`) | **one new statement**, below | |
| the take block (`:2442-2457`, with the hash image's refusal) | **unchanged** | (7) of `check_board_hash.sh` reads it |
| `ks_storage_load`, the adapters, `ks_on_status`, the boot's insert | **unchanged** | |

**`ks_disk_swap`** (the prints in the order of §1; every `[R0479]` text unchanged):

```c
static void ks_disk_swap(am_machine_t *m, const char *name)
{
    am_status_t st;
    int rc;

    if (am_disk_swap_busy(&g_swap)) {                       /* ADR-0071 D6: refused, not queued */
        uart0_puts("\n[R0529] disk change NOT taken at field ");  put_dec((uint64_t)am_disk_swap_fields(&g_swap));
        uart0_puts(": the drive is empty until field ");           put_dec((uint64_t)am_disk_swap_due_field(&g_swap));
        uart0_puts("; requested ");  uart0_puts(name);  uart0_puts("\n");
        (void)am_disk_select_set_current(kbd_input_disk_select(), am_disk_swap_name(&g_swap));  /* take advanced the index */
        return;                                              /* nothing else: no eject, no window count, no countdown change */
    }
    …window count and "[R0479] disk change requested" as today…
    st = am_disk_io_eject(&g_disk_io, m);
    if (st != AM_OK) { uart0_puts("[R0479] eject refused - the diskette stays in\n"); return; }
    uart0_puts("[R0529] eject at field ");  put_dec((uint64_t)am_disk_swap_fields(&g_swap));  uart0_puts("\n");
    ks_persist();
    if (am_disk_io_retry_pending(&g_disk_io)) { …today's WARNING and am_disk_io_reinsert; return; }
    rc = am_disk_io_load(&g_disk_io, name, ks_now_us(NULL));
    if (rc != 0) { …today's "load failed" branch; return; }
    if (am_disk_swap_begin(&g_swap, name) != AM_DISK_SWAP_OK) {
        uart0_puts("[R0529] swap interval refused - the drive is left EMPTY\n");
        return;
    }
    uart0_puts("[R0529] the drive stays empty for ");  put_dec((uint64_t)am_disk_swap_interval(&g_swap));  uart0_puts(" fields: ");
    uart0_puts(name);  uart0_puts(" is inserted at field ");  put_dec((uint64_t)am_disk_swap_due_field(&g_swap));  uart0_puts("\n");
    gov_prime();                                             /* the load's stop is far above one field: ADR-0059 D3 */
}
```

The refusal comes **before** the window count (`g_d8_window_swaps++`, `:2296`) so a refused gesture is not counted as a swap, and before every machine-facing call. The restore uses the existing `am_disk_select_set_current` (`am_disk_select.c:80-94`): `am_disk_select_take` advances `current` and clears the latch (`:152-170`), so without the restore the swap after the insert would skip one entry; **`am_disk_select` is not edited**. The pre-existing quirk that an early return after `take` (a refused eject, a refused swap, a failed load) leaves `current` advanced is **not** touched here (§6.5); the insert's `set_current` moves it to the diskette actually inserted, as today (`:2349`).

**`ks_swap_boundary`**:

```c
static void ks_swap_boundary(am_machine_t *m)
{
    const char *name = NULL;
    uint64_t t0, us;
    am_status_t st;

    if (am_disk_swap_boundary(&g_swap, &name) != AM_DISK_SWAP_DUE) { return; }
    t0 = ks_now_us(NULL);
    st = am_disk_io_insert(&g_disk_io, m);                   /* the incoming diskette: seeds the mirror, returns the buffer */
    us = ks_now_us(NULL) - t0;
    if (st != AM_OK) { uart0_puts("[R0479] insert refused\n"); uart0_puts("[R0529] the drive stays EMPTY\n"); return; }
    (void)am_disk_select_set_current(kbd_input_disk_select(), name);
    uart0_puts("[R0529] insert at field ");  put_dec((uint64_t)am_disk_swap_fields(&g_swap));
    uart0_puts(": ");  uart0_puts(name);  uart0_puts(" (");  put_dec((uint64_t)am_disk_swap_interval(&g_swap));
    uart0_puts(" fields empty) insert_us=");  put_dec(us);  uart0_puts("\n");
    uart0_puts("[R0479] inserted: ");  uart0_puts(name);
    uart0_puts(" - DSKCHANGE stays low until the guest steps the heads (Table 8-5)\n");
    if (us >= (uint64_t)AM_KS_FIELD_US) { gov_prime(); }     /* ADR-0059 A3.2 (4): one field or more re-anchors; less is absorbed */
}
```

**N is printed through `am_disk_swap_interval`, not through the macro (C2, C3).** The two prints that state N (`ks_disk_swap`'s and `ks_swap_boundary`'s) would otherwise show 100 whatever the unit was initialised with, and T-SEQ initialises the unit with every N from 26 to 120 and expects exact lines; and R10 (n) (§4.2) allows the macro in `main.c` only in the init call and the two `_Static_assert`s.

**`ks_field`**: after the halt block (`if (st != AM_OK) { … guest_request_halt(); }`) and before the comment and block `{ const char *want = NULL; … }` (`:2435-2457`):

```c
#ifndef AMINDS_BOARD_HASH
    ks_swap_boundary(&g_machine);                            /* ADR-0071 D4: the insert is due, or the count advances */
#endif
```

The position is fixed by existing guards: `check_board_hash.sh` (4) reads "the statement right after `am_input_port_boundary`" (the `model_hash` write, `#ifdef AMINDS_BOARD_HASH`), so the new statement comes **after** that block and the halt block, not between the port boundary and them.

**The hash image.** `g_swap`, `ks_disk_swap`, `ks_swap_boundary` and its call are all under `#ifndef AMINDS_BOARD_HASH`; the hash image's `ks_field` is textually and behaviourally what it was, its take block still prints the refusal (`main.c:2445-2454`'s `#ifdef` branch, ADR-0070 D1). The unit's object is linked into it and never referenced.

**`am_disk_io` and `am_disk_select`: no change, and why.** The swap needs from `am_disk_io` only what A2 gave it: `eject` (decode, publish, lend), `reinsert`, `insert`, `retry_pending` and the host half's `load`/`persist`; the interval needs no new member and no new function there, because the unit counts and the driver sequences (A2.D3). A published-frame accessor was considered for the printed field and rejected: the unit's own count answers R-SW-BURST without touching a ratified unit, and the machine's frame is rewound by /KBRST (ADR-0071 D10). `am_disk_select` already offers `set_current`, which is all the refusal needs. **`git diff 1a040dfa HEAD -- src include tools` at Gate 4 lists exactly:** `src/hal/rpi4/main.c`, `src/hal/rpi4/CMakeLists.txt`, `src/hal/am_disk_swap.c`, `include/aminds/am_disk_swap.h`.

**CMake.** `src/hal/rpi4/CMakeLists.txt`: the unit's `.c` beside `am_disk_io.c`. `CMakeLists.txt`: this release's four test executables and the `verify` entries beside R0525's (`:3425-3426`, `:3854-3856`, `:4094-4095`); R0525's own extraction step (`:2326-2331`) gains the pinned `ks_disk_swap_r0525.inc` (§6) in its `DEPENDS`, and nothing else of R0525's wiring changes.

## 4. `tests/check_component_observation.sh` — row (16), R10 amended and extended, mutants

The check keeps R0524/R0525's conventions: comment-blind, source-level (preprocessor lines dropped, both branches of an `#if` read), a stripper that produces nothing fails the row that reads the file, and the existing rules R1–R3, R6, R7 (reach, receivers, file scope, bare globals, function-local state), R4a/R4b/R4d (tags, group table, owner), R5 (named exceptions) and R10 (access to a unit by counts, enclosing function and first-occurrence order) apply **as defined in the file's header** (`:59-95`).

### 4.1 Row (16): the swap unit (`include/aminds/am_disk_swap.h`, `src/hal/am_disk_swap.c`)

- **(a) tags (R4a″):** every member of `am_disk_swap_t` carries exactly one tag, `[driver]`, as the first bracketed lower-case word of the comment on its declaration line; the set is the pinned five (`interval`, `fields`, `elapsed`, `ejected_at`, `name`).
- **(b) reach (R1 with the unit's extras, R2, R3, R6, R7):** the translation unit names no identifier of another process (`am_machine_*`, `am_chipset_*`, `am_drive_*`, …, `g_machine`), **no `am_disk_io_*`, no `am_disk_select*`, no storage, UART or board identifier** (`uart0_`, `put_dec`, `g_ks_`, `ks_`), no file-scope non-const object, no non-const function-local `static`, no bare global; every `->` or `.` receiver is `sw`.
- **(c) the function set (R4b):** the eight functions of §2.4 exist and no other function is defined; none calls another outside the unit.

### 4.2 Row (13) — R10 amended and extended (main.c)

- **R10 (f) amended:** ks_field's first-occurrence order becomes `am_input_port_boundary(`, `ks_swap_boundary(`, `am_disk_select_take(`, `am_disk_io_publish(&g_disk_io, &g_machine)`, `ks_persist(`, each once; "no statement after `ks_persist();`" stays.
- **R10 (h) amended:** `ks_disk_swap`'s call order is `am_disk_swap_busy`, `am_disk_io_eject`, `ks_persist`, `am_disk_io_retry_pending`, `am_disk_io_reinsert`, `am_disk_io_load`, `am_disk_swap_begin`, each once, and **`am_disk_io_insert(` does not occur in it**.
- **R10 (i) amended:** `am_disk_io_insert(` occurs **three** times in `main.c`: two in `ks_storage_load` (the boot's, one per branch of the option) and **one in `ks_swap_boundary`**; `am_disk_io_load(` stays two (one in `ks_storage_load`, one in `ks_disk_swap`).
- **R10 (k) new:** `g_swap` occurs only as the first argument of an `am_disk_swap_*` call, plus its definition (one) — as (a) does for `g_disk_io`.
- **R10 (l) new:** `am_disk_swap_boundary(` occurs once in `main.c`, in `ks_swap_boundary`; `ks_swap_boundary(` occurs twice (its definition and one call, in `ks_field`); `ks_swap_boundary`'s call order is `am_disk_swap_boundary`, `am_disk_io_insert`, `am_disk_select_set_current`.
- **R10 (m) new:** in `ks_disk_swap`, `am_disk_swap_busy(` precedes every other `am_disk_io_*` and `ks_persist(` call (the refusal comes before any machine-facing call), and `am_disk_swap_begin(` follows `am_disk_io_load(`.
- **R10 (n) new:** `AM_DISK_SWAP_INTERVAL_FIELDS` occurs in `main.c` only in the init call and in the `_Static_assert` that also names `AM_DISK_SWAP_FLOOR_FIELDS` — **in particular in no `put_dec(`: the two prints that state N read `am_disk_swap_interval(&g_swap)` (§3), which is what makes this rule and the driver text agree** (revision 1 allowed the macro only in those two places and printed it in two more: Gate 2 attempt 1's C2); `AM_DISK_SWAP_WRITE_FIELDS` occurs in `main.c` only in the second `_Static_assert`; no other occurrence of a numeric literal as an interval is checked (a literal cannot be searched for, §4.3 (c)).
- **R10 (o) new:** `ks_persist` names no `am_disk_swap_*` and no `g_swap` (the retry cadence's input stays the published frame: extends (j)).

### 4.3 What the check does **not** enforce (registered under R-IC-OBS-X, owner *Independent Components*, trigger each later release's Gate 0)

(a) that `am_disk_swap_boundary` increments once per call, that DUE falls on exactly the N-th call, and that the printed numbers are the unit's — T-U and T-SEQ; (b) that `ks_field` is called once per field — the loop's callback (`guest.c:954-958`), by the guard scripts that pin one run call passes it and by T-ROM; (c) that the numeric value of the interval is the ADR's: a literal replacing the macro in an arithmetic expression elsewhere is not found by a search for names — the unit has the only arithmetic on it, and T-U sweeps it; (d) the refusal's restore of `current` uses the pending name — T-SEQ; (e) that the `#ifndef AMINDS_BOARD_HASH` guards enclose every new definition and call — `check_board_hash.sh` (7) reads the one around `ks_disk_swap`'s definition and the take block; a build of the hash image is what shows the rest (Gate 4: both images build); (f) the lend protocol across fields at run time — T-SEQ; (g) the exporter and the card adapters, as before. **The claim is L1 within this list, as R0524 and R0525 claimed it.**

### 4.4 The mutation plan (`releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh`)

Each mutant is an edit of a **copy** of the tree's file; the check must fail on the **named row** (the runner asserts the row's number is among the failing lines, as R0524's M24 required), and each control must pass. **S01** a member without a tag; **S02** an extra member; **S03** a member tagged `[host]`; **S04** the unit names `am_disk_io_eject`; **S05** it names `uart0_puts`; **S06** it names `g_machine`; **S07** a file-scope non-const object; **S08** a non-const function-local `static`; **S09** a bare global; **S10** a receiver other than `sw`; **S11** a listed function removed (the runner removes `am_disk_swap_interval`); **S12** an unlisted function added; **S13** `am_disk_swap_begin` moved before the load; **S14** `am_disk_swap_begin` deleted from `ks_disk_swap`; **S15** `am_disk_io_insert` re-added to `ks_disk_swap`; **S16** the insert deleted from `ks_swap_boundary`; **S17** a second insert in `ks_field`; **S18** `g_swap` passed as a second argument; **S19** `ks_swap_boundary(` removed from `ks_field`; **S20** it moved after `am_disk_select_take(`; **S21** `am_disk_swap_boundary(` called twice; **S22** the busy test moved after `am_disk_io_eject`; **S23** the `_Static_assert` deleted; **S24** `ks_persist` names `am_disk_swap_fields`; **S25** `ks_swap_boundary`'s order changed (`set_current` before the insert); **S26** a print names the macro, `put_dec(AM_DISK_SWAP_INTERVAL_FIELDS)` in `ks_swap_boundary` (row (13) R10 (n)); **S27** the transfer-bound `_Static_assert` deleted from `main.c` (row (13) R10 (n)). **Controls:** **N1** the real tree passes; **N2** a comment that names a forbidden identifier passes (comment-blind); **N3** a one-line function in the unit ends where its braces balance. **Honest gaps**, listed so that "100 % of the runner's mutants killed" is read against them: no mutant covers (a) to (g) of §4.3, nor an edit that keeps every named count and order but changes a printed string. R0524's and R0525's runners (`mutate_component_observation.sh`, `mutate_disk_observation.sh`) are run **unedited first** against the amended check; **every mutant whose anchor text moved or whose expected row changed is listed by number in Gate 3's notes and amended in its own directory** — a result is not claimed here.

## 5. The other guard scripts

- **Read and expected to pass unedited (a reading, not a result; Gate 3 runs each and records it):** `tools/check_rpi4_boot_image.sh`'s load clause (`:384-404`) counts `am_storage_load(` (1, in `ks_card_load`) and `am_disk_io_load(` (2, one in `ks_disk_swap`) — the load stays in `ks_disk_swap`; `tests/check_board_hash.sh` (7) (`:240-246`: the take block's hash branch prints and does not call `ks_disk_swap`; `ks_disk_swap` is defined under `#ifndef AMINDS_BOARD_HASH`) and (10) (`:288`: `am_disk_io_insert(&g_disk_io, m)` counted in `ks_storage_load` only); the exporter's `L_XI`.
- **Read `ks_field`'s text and are run unedited, any failure amended where it lives with its reason (CLAUDE.md's rule):** `check_board_hash.sh` (4) (`model_hash` right after the port boundary — the reason for the new statement's position, §3), `check_input_integration.sh` (2) (the governor, the poll, the port boundary, in order) and (3) (one call passes `ks_field`), `check_input_boundary.sh` (7), `check_kbd_reset.sh` (1), `check_uart_overrun.sh` (4), `check_pointing_integration.sh` (2); `tools/check_r0463_line_spelling.sh` (the new lines are `[R0529]`, no storage spelling).
- **Amended, in this release:** `tests/check_component_observation.sh` (§4).

## 6. The tests (`releases/R0529_Disk_Swap_Amiga_Time/tests/host/`, never another release's file)

R0463's harness header (`releases/R0463_SD_Storage_Path/tests/host/storage_host_harness.h`), R0525's `make_disk_io_images.sh` outputs and R0462's drive harness are **reused by include and by path**; nothing is appended to R0525's or R0524's test files. All tests run in `verify` except T-ROM. Every hash is FNV-1a 32 per sector or over the image (the project's house hash for the synthetic media), and **no ADF or ROM byte is printed or committed**.

### T-U — the unit (`test_swap_unit.c`)

U1–U6 of §2.5 against absolute expectations: the floor (25 refused, 26 and 100 accepted, `AM_DISK_SWAP_FLOOR_FIELDS == 26`, `AM_DISK_SWAP_POLL_FIELDS == 25`, the static asserts); **the floor is the larger of its two bounds (C4): `AM_DISK_SWAP_WRITE_FIELDS == 26` and equal to ceil(16,383 × `AM_DRIVE_WORD_CCK` / `AM_TIMING_CCK_PER_FRAME_PAL`) computed in the test from the machine's own headers, and `AM_DISK_SWAP_FLOOR_FIELDS` equal to the maximum of `AM_DISK_SWAP_POLL_FIELDS + 1` and `AM_DISK_SWAP_WRITE_FIELDS`, so a change of either input that moves one bound fails here**; `am_disk_swap_interval` returning the N the unit was initialised with (26, 100, 120), 0 for a zeroed unit and after a refused `init`; **for every N from 26 to 120**: `begin` at a count F, then exactly N − 1 `WAIT`, DUE on the N-th call with `fields == F + N` and `due_field == F + N`, IDLE after; `begin` while pending → BUSY with the unit unchanged; `begin(NULL)` → ARG; a zeroed unit; `name_out == NULL`; wrap (counts within N of 2^32).

### T-X — the model, by hashes (`test_swap_crossing.c`)

X1's cases as **absolute-expectation tests against the real drive and machine layer**, over synthetic media (R0462's seed pattern; salt `0x00` for A and `0x3C` for B, the generator of `docs/gate0_scratch/x1_crossing.c` carried into this file with attribution). The expectation is computed from the media, not from the code under test: per-sector class strings (`a` outgoing's own, `b` incoming's own, `G` the guest's write) **and** the pinned whole-image values of Gate 0's log (`logs/r0529_x1_crossing.log`): untouched A `e5679ac5`, untouched B `67554845`, control with the write on A `8d4ec945`.

1. **Characterisation of today's sequence (the instrument keeps it, and it must keep failing):** eject and insert at one boundary: S1a `aaaaaaaaaaa` / `bbbbbbbGGbb` (A `e5679ac5`, B `0328cf45`); S1b A `aaaaaaaGaaa` (`910024c5`) / B untouched; S1c B `bbbbbbbbGbb` (`dcf4e145`); S2 (swap at idle, then the buffered track written) B `bbbbbbbGGbb`; S3 idle: both untouched. *If the model ever stopped crossing here the instrument would no longer reproduce the defect and the "after" rows would prove nothing.*
2. **The empty interval** — the same writes, the eject at the three offsets (1, 100 and 700 words in) and the buffered case, with the drive empty and B inserted N fields later: **B untouched (`67554845`) in every case**; A as S4a–c (`e5679ac5`, `910024c5`, `e5679ac5`: *lost, never torn*); `DSKBLK` raised with the drive empty; the sense nibble `7`, `E`, `6`, `7` (in, ejected, inserted before a step, after one step). Swept: **(i) every N from 26 to 120** at phase 0; **(ii) every word of one sector period** (`AM_DRIVE_SECTOR_WORDS` phases of the guest's write start) at N = 26 and N = 100. The buffered write is played **during** the interval (lost: B untouched) and, separately, **after** the insert (it lands on B, as on hardware: the model cannot prevent a guest that writes stale buffers without sampling the change; X3 and T-ROM show the real guest sampling).
3. **/KBRST in the interval** through the real `am_machine_reset`: the drive stays empty, `chng` set, B inserted later is untouched by the reset.
4. **The second floor (C4): the longest transfer.** A DMA write of **16,383 words** (DSKLEN's 14-bit maximum) armed on A, the eject **one word in**, N = 26: **`DSKBLK` is raised before the boundary at which the insert falls** (the margin is 6,528 colour clocks computed, ADR-0071 D2(b); the test measures it and prints it), B is untouched (`67554845`), and A is as S4a. The same at N = 27 and N = 100. A floor below 26 must fail this case (the `AM_DISK_SWAP_WRITE_FIELDS` bound is what it checks).
5. **The write that runs across the insert (C5, ADR-0071 D8).** A write armed **during** the interval at B0+N−1 and still running when the insert falls, long enough that at least one whole sector lies wholly in the words stored after the insert (Gate 3 fixes the length from the media and states it): **B gains exactly the sectors wholly inside the words stored after the insert** (a class string computed from the media and the words the harness gives, never read back from the drive), A is unchanged by it. **The same schedule with the guest sampling first** (the harness reads the sense nibble, sees `E`, and arms nothing): B untouched. The case characterises the model's own mechanism (`am_drive.c:522-537`, `:432-466`) and is registered as R-SW-INSERT-WRITE.

### T-SEQ — the board's own driver text, the real machine and a fake card (`test_swap_seq.c`, `extract_swap_driver.sh`)

The driver functions are **extracted at build time from the tree's own `main.c`** (as R0525's `extract_new_driver.sh` does: `awk` from `/^static … NAME\(/` to the first `^}`; **the build fails if a name is missing**): `ks_card_write`, `ks_card_load`, `g_ks_card`, `ks_persist`, `ks_disk_swap`, `ks_swap_boundary`; the harness supplies what `main.c` supplies (recorders for `uart0_puts` and `put_dec`, a counting `gov_prime`, a deterministic `ks_now_us` that can be told how long an insert takes, `g_sd`, `ks_sd_error`, `kbd_input_disk_select()` over a real `am_disk_select_t`, `g_d8_window_swaps`), the **real** `am_disk_io.c`, `am_disk_swap.c` and machine layer, and R0525's fake card with fault injection at the two machine-facing calls and the card's load. **What is transcribed, not extracted:** the harness's per-boundary function repeats `ks_field`'s three statements (the countdown, the gesture, publish and persist) — their order is pinned in `main.c` by row (13) (f), not shown by the test; a boundary here is a harness boundary, not a machine field (T-ROM runs real fields).

Cases, each with its absolute expectation: **(1) timing:** for every N from 26 to 120 the gesture at a boundary k (several k, including 0 and across the unit's count) → the eject at k, the drive empty at every boundary k … k+N−1 (`am_machine_medium_id == 0`, `am_drive_sense_bits` showing `chng`), the insert at **exactly** k+N (`medium_id` ≠ 0), the lines with F and F+N **and a printed N equal to the unit's interval for every N, not the macro's 100 (C3)**, one `gov_prime` at the gesture and none at the insert while `insert_us < 19,967`, **one more** when the harness makes the insert take ≥ 19,967 µs. **(2) the four outcomes** (D5): eject refused, sectors outstanding (a failing card), failed load, a zeroed unit (arm refused), insert refused at +N (a wrapped insert) — the lines, the drive's state, `busy`, `current`, the counters, the re-anchor counts; and **after a failed load a second gesture recovers** (an eject of an empty drive is OK). **(3) refusal in the interval** at j = 1, N/2 and N−1: no `am_disk_io_eject` call, the refusal line, `current` equal to its value before the gesture, `g_d8_window_swaps` unchanged, **the insert still at exactly k+N**, no swap afterwards from the consumed gesture; **at j = N** the insert comes first and the gesture is taken as a new swap. **(4) /KBRST in the interval** through the real `am_machine_reset` at several j: the machine's frame rewinds, the drive stays empty, the unit's count does not rewind, the insert is still at k+N. **(5) nothing is written while empty (G9) and the lend across fields:** at every boundary of the interval the fake card's write log is empty since the eject's persist, the incoming file equals its source, the outgoing file equals its committed state (the card as it would be after a **power cut at that boundary**); `io.lent == medium.bytes`, `pub_seq` and the mirror's hash constant (I1, I2), I3 after the load; at the insert `lent == NULL`. **(6) persistence resumes:** a commit played after the insert reaches the incoming file's LBAs by the A2 rules (G2, G5–G7), and the retry cadence still keys on the published frame across a /KBRST in the interval. **(7) the boundary at which the insert is due and a gesture arrives** (D4).

### T-DIFF-Z — R0525's frozen swap against the new one (`test_swap_diff.c`)

**The baseline** is R0525's `ks_disk_swap`, a **pinned verbatim copy** of the function text of `src/hal/rpi4/main.c` at `1a040dfa` (lines `:2288-2360`, 73 lines, sha256 **`15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d`**, which Gate 3 re-derives with `git show 1a040dfa:src/hal/rpi4/main.c | sed -n '2288,2360p' | sha256sum`) stored in **R0525's own** `releases/R0525_Disk_Image_IO/tests/host/ref/ks_disk_swap_r0525.inc` (beside its `ks_disk_head.inc`; created by Gate 3, **not** by this Gate), which **R0529 reuses by that path** — a frozen release's test never depends on a later release's directory (C7). CMake recomputes its hash at configure time and the harness refuses to start on a mismatch (R0525's precedent: `file(SHA256 …)` over `ks_disk_head.inc`, root `CMakeLists.txt:2321-2322`). The **new** side is the extracted driver of T-SEQ. Both run over the same real `am_disk_io.c`, the real storage unit and R0525's real FAT images (`make_disk_io_images.sh`: contiguous and fragmented), one side after the other on separate copies of the card, from the **same schedule** (seeds 1..400, 3,000 operations, a fixed LCG): commit, rewrite_same, edit_and_restore, revert_to_card, boundary, swap request with a failed load, a refused insert or a refused eject injected, card_fail/card_heal, /KBRST and quiet stretches. **The guest is quiet during an interval:** on **both** sides no guest operation is played between a swap request and the boundary at which the new side's insert falls due (the baseline completes its swap at once; the new side is driven for N boundaries); **no gesture is generated in that window.** Recorded per run and compared at every boundary at which any of them changes, **everything compared**: every device write (boundary, LBA, count, FNV, ok or FAIL), every load (name, status, FNV), every printed `[R0479]` and `storage:` line **after removing the `[R0529]` lines and moving the new side's `[R0479] inserted:` line to the boundary it belongs to** (the digits after `stop=` masked as R0525 did), every governor re-anchor (the harness's insert is made to take less than a field, so the new side's count equals the baseline's, except for the fifth intended difference (one more per refused-after-load insert, asserted against the injections); a second run with a slow insert expects exactly one more per completed insert), and, at the end of each swap episode, whether a diskette is inserted, the selected name, the seven counters and the card's digest over the three files' LBAs; at the end the whole card image. **Coverage counters** (completed swaps, refused swaps, failed loads, refused inserts, refused ejects, swaps with a /KBRST inside the interval, retries across an interval) must all be non-zero or the run is not a pass; they are printed.

**What T-DIFF-Z does not show, stated so that it is not read as more:** it is a comparison for schedules in which the guest is quiet during the interval and no gesture arrives in it. The **intended differences** are exactly five (the fifth added by **Erratum E1 to ADR-0071**, approved by Francesco 2026-10-05) and (1) to (4) are tested by absolute expectations, not by comparison: (1) a gesture during the interval is refused (ADR-0071 D6; T-SEQ (3)); (2) a write in flight at the eject is lost from the outgoing diskette instead of crossing (D8; T-X, T-ROM); (3) the guest sees the drive empty (D8; T-X, T-ROM); (4) the lines gain the field and the insert's line moves (D10; T-SEQ (1)); **(5) the governor is re-anchored once after every load that succeeded, also when the later insert is refused (D3 (6); Erratum E1): R0525's frozen text returned at `insert refused` before its re-anchor, so on that path — a host-side fault, unreachable on the board, invisible to the guest — the new side makes exactly one more `gov_prime` than the baseline. T-DIFF-Z discounts exactly this one re-anchor in its normalisation AND asserts it: one per refused-after-load insert, counted against the injections.** **A divergence found outside these five is not a test to fix: it returns the release to Gate 1 and Gate 2.**

**For everything outside the swap**: a run of the same harness with the swap probability set to zero (seeds 1..100) compares the two builds' persistence over the unchanged `am_disk_io.c`; and **Gate 4 shows `git diff 1a040dfa HEAD -- src/hal/am_disk_io.c include/aminds/am_disk_io.h src/hal/rpi4/am_storage_rpi4.c src/hal/rpi4/am_disk_select.c src/machine tools/refexport` empty** — the cheaper and stronger statement that nothing outside the swap moved.

### T-V — the harness's sensitivity (`mutate_swap_driver.sh`, run by Gate 4; not part of `verify`)

Seeded variants of the **driver and the unit** (edited copies of the extracted text), each of which T-SEQ and T-DIFF-Z together must **kill**; the kill table is kept: **V1** the insert one boundary early; **V2** one late; **V3** the refusal does not restore `current`; **V4** the refusal does not run before the window count; **V5** the interval counted in `timing.frame` (a /KBRST in the interval then moves the insert); **V6** the refusal queues the gesture (the latch is not consumed and fires after the insert); **V7** `am_disk_swap_begin` before the load (a failed load then leaves a pending insert); **V8** a persist or a card write during the interval; **V9** the load moved to the insert; **V10** the gesture taken before the countdown at the due boundary; **V11** the insert's stop always re-anchors; **V12** the unit's `fields` not advanced when idle. A variant that survives is a gap in the tests and is closed before Gate 4 passes. R0525's own T-V (21 variants) is run unedited after the extraction amendment below and must still kill all 21.

### T-ROM — Kickstart 1.3 as the guest, before and after, by hashes (`rom_crossing.c`, `run_rom_crossing.sh`; a Gate 4 **host instrument**, about 2–10 minutes [inferred], **not** ctest; logs under `logs/r0529_*`, kept under `docs/gate4/`)

X3 and X2 re-run through the real driver: the ROM and `Bubble Bobble.adf` are read **in place**, `Wb13_1.adf` is **copied** and written through R0462's `adf_startup_edit.py` into a scratch image whose `s/Startup-Sequence` makes the guest write four small files six seconds apart (the method of Gate 0 X3 and R0462 Gate 4); nothing under `/home/francesco/Amiga_*` is written and no byte is printed. One snapshot at field 711; each case performs the swap `k` fields later. **Before** (R0525's pinned `ks_disk_swap` followed at once by the insert): the Gate 0 numbers reproduce — B changed / byte-identical to what the guest wrote to A **9 / 8 at k = 3, 6 / 6 at k = 5, 3 / 3 at k = 8, 2 / 0 at k = 14, 3 / 0 at k = 40** (the machine is deterministic; a different number is a finding). **After** (the new driver, the gesture at the same boundaries): **0 / 0 for every N from 26 upward** — at N = 26 and N = 100 over **twenty-five consecutive values of k** (k = 3 … 27: all of them inside the guest's **write-burst state** — the snapshot is at field 711 and the first write is armed at field 712, `logs/r0529_x3_rom_interval_sweep.log:2` — so this sweeps the swap's phase against the guest's bursts and **not** against the idle poll, which X2 measured with the motor off; revision 1 said otherwise and was wrong, C6), and at N = 27, 40, 50, 75, 120 at k = 3, 5, 8, 14, 40. **The idle-phase sweep (C6; Gate 0 S4.4 (4)):** from X2's idle snapshot (field 6,000, the guest's motor off, DF0 polled every 25 fields) the swap at N = 26 is made at **twenty-five consecutive phases** (k = 0 … 24 fields after the snapshot, one per phase of the poll), and **each asserts: (i) the guest selects DF0 at least once during the interval, and (ii) a crossing of 0 for a later write** — the scratch image of this sweep is X3's, its Startup-Sequence's first write delayed by a CLI command that waits (Gate 3 picks the command and records that the scratch `Wb13_1` has it) so that the snapshot falls in the idle state and the first write is armed after the last phase's insert; B's changed sectors, by position and hash, are none. That the delay leaves trackdisk's poll as X2 measured it is [inferred] and is **asserted, not assumed**: a control run of the delayed image without a swap measures the guest's DF0 selects over 1,500 fields from the snapshot (min = max = 25), and a period other than 25 stops the sweep. **And X2's idle-poll pin re-measured on the committed tree:** DF0 selected at an interval of exactly 25 fields (min = max = 25) over 1,500 idle fields; **the harness asserts `AM_DISK_SWAP_POLL_FIELDS` equals the measured period**, so a change that moves the poll returns the floor to Gate 1. B's changed sectors are recorded by position and hash only.

### R0525's extraction, amended where it lives (`releases/R0525_Disk_Image_IO/tests/host/extract_new_driver.sh` and `…/ref/`) — C7

R0525's `disk_io_diff` takes the board's `ks_disk_swap` from the live `main.c` (`extract_new_driver.sh:14`, the pattern `'^static void ks_disk_swap\('`, inside the loop over the four functions) and compares it with the pre-A2 swap (`ref/ks_disk_head.inc`). This release changes that text **by design**, so R0525's test would fail on an intended difference (the insert moved, the lines gained the field). Per the project's rule (amending an old release's assertions because a ratified decision changed is the one thing that belongs where the assertion lives), **Gate 3 does this, and only this, in R0525's own directory**:

1. **Pin R0525's frozen `ks_disk_swap` text in R0525's `tests/host/ref/`** as `ks_disk_swap_r0525.inc`: the 73 lines `:2288-2360` of `src/hal/rpi4/main.c` at `1a040dfa`, sha256 `15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d` (re-derived by `git show 1a040dfa:src/hal/rpi4/main.c | sed -n '2288,2360p' | sha256sum`). **R0529's T-DIFF-Z reuses this one file by path**; R0529's own `tests/host/ref/` holds no copy of it. R0525's `ref/` already holds its pinned baseline (`ks_disk_head.inc`); this is the same kind of file in the same place.
2. **`extract_new_driver.sh` reads `ks_disk_swap` from that file** and the other three functions (`ks_card_write`, `ks_card_load`, `ks_persist`) and `g_ks_card` stay extracted from `main.c`; the script **verifies the pinned file's sha256 against the value above and fails the build on a mismatch**. A **header note** in the script cites ADR-0071 and says: *the live `ks_disk_swap` is no longer what R0525 froze; live coverage of the board's `ks_disk_swap` and of the swap's insert moved to R0529's T-DIFF-Z and T-SEQ*.
3. **`test_disk_io_diff.c`, the assertion file, is unchanged**; only one extracted input moves, from live text to text pinned by hash. The chain stays closed: R0525's test shows pre-A2 ≡ R0525's frozen swap; T-DIFF-Z shows R0525's frozen swap ≈ the new swap apart from the four intended differences (below).
4. The pinned text is the text R0525 froze, shown by the hash, so the amendment does not weaken R0525's claim, and the anchors of R0525's 21-variant T-V (which edit the extracted `ks_disk_swap` text, e.g. V9, `mutate_disk_io.sh:124-128`) are unchanged text; they are run and must still kill all 21 (a reading until Gate 3 runs them).

The alternative that Gate 2 attempt 1 offered — leave R0525's directory untouched and retarget at the root `CMakeLists.txt` call (`:2326`) with a pinned `1a040dfa` copy of `main.c` — was not chosen (orchestrator's choice, Gate 2 attempt 1): it would leave live coverage of the three adapters resting on T-DIFF-Z's zero-swap run alone, where the pinned-function form keeps R0525's extraction of them live. R0525's `disk_io_diff` and its 21-variant T-V must pass after the amendment; `disk_io`, `refexport_m2` and the storage suites unedited. The composition of the extracted `ks_disk_swap` and `ks_swap_boundary` inside R0525's harness was rejected: R0525's schedule plays guest operations right after a swap and its print comparison does not know the new lines, so it would become a second, weaker T-DIFF-Z.

### 6.5 What is deliberately not tested, or not changed

The pre-existing quirk of `current` after an early return of `ks_disk_swap` (a refused eject, a refused swap or a failed load leave `am_disk_select_take`'s advance in place) is unchanged and is not tested here: it is not this release's creation criterion (§28.3), and no step of the sitting depends on it. The nine-swaps-for-three-gestures burst is not investigated (R-SW-BURST); the lines are its instrument. Real-A500 timing and a write with no diskette are interpretations with hardware triggers (R-SW-POLL, R-SW-WRITE-EMPTY).

## 7. Gate 4 acceptance

All on the committed tree (no `-dirty` in any image's banner), logs under `logs/r0529_*`:

1. **`verify`**: 0 `[FAIL]`; the count recorded against R0525's; the extended check and the four new test executables inside it; **R0525's `disk_io_diff` and T-V pass after the extraction amendment**.
2. **The acceptance set at ε = 0**: `bash releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>` — the F lines identical to golden on *State of the Art*, *Capricorn One* and *Workbench 1.3*, the Oracle's verdicts PASS, the two new-machine runs identical at every barrier, all three. **Recorded as not evidence for this release** (R-IC-ORACLE): `src/machine/` is untouched and the acceptance run passes no disk event, so it cannot move and cannot see the swap.
3. **Scope shown, not argued**: `git diff 1a040dfa HEAD -- src include tools` lists exactly the four paths of §3; `git diff --exit-code -- golden/` clean; the files of T-DIFF-Z's last paragraph unchanged.
4. **The guard scripts** (§5): the "read and expected to pass unedited" set passes unedited; every amendment is in §4's check and in R0525's extraction only, each with its reason.
5. **The check and its runner**: the extended check passes on the real tree (16 rows); **every mutant of `mutate_swap_observation.sh` is killed on its named row** and N1–N3 pass; R0524's and R0525's runners run unedited with the result of §4.4 recorded; the gaps of §4.3 are in the log, not hidden.
6. **T-U, T-X, T-SEQ, T-DIFF-Z (coverage counters printed, all non-zero) pass; T-V's variants are all killed** (the kill table kept). T-DIFF-Z with no divergence outside the four intended differences is the **Gate 3 acceptance obligation**.
7. **T-ROM** (§6): the Gate 0 numbers reproduce before, **0 / 0 after** for every case of its sweeps (the write-burst sweep and the idle-phase sweep, each idle phase with at least one DF0 select in the interval), the 25-field poll equals `AM_DISK_SWAP_POLL_FIELDS`.
8. **Both board images build clean**: `r0529-bench` (`AMINDS_BOARD_HASH` OFF, **configured with `-DAMINDS_DISK_IMAGE=wbtest.adf`** — the boot diskette is the build-time name the boot loads from the card, default `Wb13_1.adf`, `src/hal/rpi4/CMakeLists.txt:246-247`, `main.c:1430-1433` and `:1755`; the sitting's card holds no `Wb13_1.adf`, and with the default the boot's load fails and the machine runs on with an empty drive, `main.c:1756-1761`; the banner carries `disk=wbtest.adf`, `src/hal/rpi4/CMakeLists.txt:254`) and `r0529-hash` (ON); `tools/check_rpi4_boot_image.sh` **40 PASS / 0 FAIL** on each; the hash image's symbol table holds no `ks_swap_boundary` and no `g_swap` (the guard's textual reading shown against the binary).
9. **Cost, as numbers, not criteria**: the added cost of an idle boundary (`am_disk_swap_boundary` returning IDLE) measured with R0524's recipe; the insert's host time on the host, against the board's `insert_us` read at the sitting.
10. **The sitting** (§8), the only evidence for the real SD card path, the real swap and a real power cycle: **R0529 does not freeze if step 3 or steps 4–5 show a persistence failure**; if the sitting is not held, R-IC-SWAPTIME and R-IC-DISKPC **stay OPEN and are carried in every summary, never closed by lapse**.

## 8. The sitting, at the level of what must be observed

**One kernel** (`r0529-bench`, the bench image; the hash image refuses swaps), **one capture**, about 12 minutes [inferred], built from one clean commit **with `-DAMINDS_DISK_IMAGE=wbtest.adf`** (§7.8: the boot diskette is a build-time name; without it the boot looks for `Wb13_1.adf`, which the card does not hold, and boots to an empty drive; the run sheet has Francesco read the banner's `disk=wbtest.adf` in the capture at the first power-on). **Gate 4's Italian run sheet states, for every precondition, the gesture that makes it true**; it restates, verbatim from the release document and `NEXT_BENCH_SITTING.md` §000000: *Pico GP0 (pin 1) → Pi GPIO15 (pin 10); common grounds Pico pin 3, Pi pin 6 and the adapter's ground; the adapter's RX wire on Pi GPIO14 (pin 8); the Pico with the normal firmware `build-rp2040/aminds_kbd.uf2` (`b7de1f53…`); the Pi from its own supply, the Pico from the Pi*; the keyboard on the Pico **before** power; the capture open **before** power (`stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0529_B.log`) and open through the power cycle; **the card's `/aminds/disks/` holds exactly two files, both copies**: `wbtest.adf` (a fresh copy of `Wb13_1.adf`, sha256 `921ccb7e…`) and `swapb.adf` (a copy of a non-DOS game image, so a crossing is unmistakable) — **no original** (R0525's card held `ORIGINAL_Wb13_1.adf`, `logs/r0525_B.log:147`); and the check that the Amiga key reaches the Pico: **the first gesture's console line is the check — if no `[R0479] disk change requested` line appears within 3 seconds, do not repeat the gesture more than once and say so** (R0525's first Part A capture never delivered the Amiga keys).

**Steps and what must be observed** (the order is fixed by R-IC-DISKPC: the power cycle first, no swap right after a write until the steps that do not need one have passed):

1. Boot `wbtest.adf`; open a Shell as in the September write sittings. *Observed:* `sd: inserted df0 generation=0`.
2. `makedir df0:A`; wait for `dsk=m0` in the status line and 10 s more; `makedir df0:B`; same wait. *Observed:* `wt_commits` rises, `wt_failures=0`.
3. **Power off, power on.** Reopen the Shell, `dir df0:`. *Observed:* **A and B are there** (R-IC-DISKPC).
4. `makedir df0:C`; wait for `dsk=m0`. **The gesture once.** *Observed, in this order, in the capture:* `[R0479] disk change requested: swapb.adf`; `[R0529] eject at field F`; the storage unit's `loaded swapb.adf … stop=…us`; `[R0529] the drive stays empty for 100 fields: swapb.adf is inserted at field F+100`; then, about two seconds later, `[R0529] insert at field F+100: swapb.adf (100 fields empty) insert_us=U` and `[R0479] inserted: swapb.adf …`. *Read:* the two field numbers differ by exactly 100; `U` against 19,967 (R-SW-INSERT-STOP); the status lines between show `chng=1` while the drive is empty if one falls inside it; **what the Shell and the screen do while the drive is empty is recorded as seen, not predicted** (R-SW-WORKBENCH: an AmigaDOS requester is a legitimate outcome, as on a real Amiga).
5. **The gesture once more** after the insert line: `wbtest.adf` returns (two files, one gesture each way). `dir df0:`. *Observed:* **A, B and C**; the same line sequence.
6. *Optional, last, on the sacrificial copies only (Q4):* `makedir df0:D` and, as soon as the prompt returns, the gesture. *Observed:* the same lines. **A requester (*You MUST replace volume …*) is the expected outcome** for a diskette removed with DOS buffers pending, and is not a failure. **The return gesture:** after the `insert at field …` line, **do the gesture once more to bring `wbtest.adf` back; do not press Cancel on the requester**; then `dir df0:`, which may or may not show D (the words after the removal reach no diskette, as on hardware: R-SW-LOSS). **A change of `swapb.adf` is attributed, not presumed a fail:** if the card's `swapb.adf` differs from its source copy, the changed sectors are listed by position (cylinder, side, sector) with their hashes and compared with `wbtest.adf`'s blocks at the same LBAs (the comparison that found the defect, ADR-0071 Context 2) — a guest that writes stale buffers after the insert writes the incoming diskette, as on hardware (ADR-0071 D8, *what the model cannot prevent*) — so a changed sector that equals what the guest wrote is **a finding to analyse, not automatically a fail**; steps 4–5, with no write in flight, carry R-IC-SWAPTIME's proof.
7. Close the capture. Copy the card's `wbtest.adf` and `swapb.adf` to the PC; **hashes only, no content in evidence**: `swapb.adf` equal to its source copy's (after step 6, attributed as step 6 says); `wbtest.adf` holding A, B and C (and D or not, by step 6).

**During the sitting (C9):** the run sheet carries the instruction — **if more `[R0479] disk change requested` lines appear than the gestures made, stop gesturing and say so.** Why: a repeat inside the interval is refused (D6), but an unexplained burst of gesture lines spaced **more than 100 fields apart** would make real swaps (R-SW-BURST). Safety, as read: no immediate swap happens before step 6, and step 6 is optional and uses copies.

**Recorded:** each swap's `stop=`, `insert_us`, `ratio`, the `wt_*` counters (`wt_failures` must be 0); **the number of gesture lines in the capture against the number of gestures Francesco made** (R-SW-BURST); the field numbers. **Failure attribution:** a keyboard that does not deliver the Amiga keys is R0525's finding about the keyboard path, not R0529's; the sitting repeats. **If step 4 or 5 shows a swap that crosses** (`swapb.adf` changed, or a file of the outgoing diskette on the incoming), R0529 does not freeze: it returns to Gate 1. **Not on the board, stated:** the refusal during the interval (D6) and a /KBRST in the interval are host-tested only (T-SEQ (3), (4)); the sitting does not exercise them (no useless steps).

## 9. Where this specification refines the Gate 0 record and the release document

Each is a decision of this Gate, carried into ADR-0071 and the release document's Gates row; none changes what the guest observes beyond the ADR.

1. **The unit counts; the driver sequences.** The release document's outline, as Gate 0 wrote it (since refined in place by this item), gave the unit "the swap's sequencing (the pending insert, its countdown in driver-counted boundaries, the cancel and refuse paths)". Sequencing in a unit that calls `am_disk_io` would be a third kind of caller beside A2's two halves and would need an A2 amendment of its own; a unit that **only counts** leaves A2.D3 untouched. **No cancel path is needed**: the countdown is armed only after a successful load, so a failure never leaves a pending insert.
2. **The printed field is the unit's own boundary count, and the lines are not claimed to be script lines.** The release document, as Gate 0 wrote it (since refined in place), said "in a form a script can copy (`F:0 disk eject`, `F+N:0 disk insert name`)": a name may contain spaces (the card holds `State of the Art (Spaceballs).adf`, `logs/r0525_B.log:138`), the exporter reads one token (`refexport.c:211-241`), and the equality of the count with the exporter's `s->field` is not established. ADR-0071 D10 states what is claimed and registers the rest under R-0070-SWAP.
3. **The insert has a stop.** Gate 0 said "the insert is due at +N, with no stop" (release document, P3, since refined in place): the insert hashes 880 KB (`am_drive.c:1042-1050`) and seeds the mirror (`am_disk_io.c:110-112`), about 5 ms on the hash image's own insert (`insert_us=4809`); it is below one field and is not re-anchored (ADR-0059 A3.2 (4)); R-SW-INSERT-STOP.
4. **The swap's order is ADR-0059 A2.3 (6)'s; the refusal is A3.2 (6)'s.** Gate 0 and the release document attributed both to A3.2 (6).
5. **The register's line in the milestone state file is `:122`**, not `:121` (R-IC-SWAPTIME; `:123` is R-IC-DISKPC): the release document's citation drifted.
6. **R0525's `disk_io_diff` extraction is amended in R0525's directory** (§6): the release document did not list it.
7. **T-DIFF-Z is bounded** (guest quiet in the interval, no gesture in it) and says so; the release document's "the **intended** difference only" is the list of four in §6.
8. **The refusal lives inside `ks_disk_swap`**, not in the take block: the block and the guards that read it stay untouched (`check_board_hash.sh` (7)); the cost is that the gesture's latch is consumed by `take` and the catalogue index restored.
9. **The new lines are `[R0529]`-tagged and additive**; every `[R0479]` text is kept (the three old captures that contain them are history, `releases/R0476…`, `R0484…`, `R0489…`, `R0496…`).
10. **ADR-0071 asks Francesco four questions**, the three of Gate 0 with their recommendations and Q4; none blocks the specification of A.
11. **Revision 2 (Gate 2 attempt 1, C1–C12), where each landed in this file:** C2, C3 — the eighth function `am_disk_swap_interval`, the prints through it, R10 (n), S26 (§1, §2.4, §3, §4); C4 — the second floor, `AM_DISK_SWAP_WRITE_FIELDS`, the floor as the maximum, the `main.c` assertion, T-U, T-X (4) (§2.2, §3, §6); C5 — T-X (5); C6 — T-ROM's burst sweep corrected and the idle-phase sweep added; C7 — the pinned `ks_disk_swap` text in R0525's `ref/`, reused by path (§6); C8, C9 — the build pin, step 6 and the burst instruction (§7.8, §8). C1, C10, C11, C12 are in ADR-0071, the release document and the Gate 0 scratch (`nodes/SHA256SUMS`, 23 nodes, `sha256sum -c` clean).
