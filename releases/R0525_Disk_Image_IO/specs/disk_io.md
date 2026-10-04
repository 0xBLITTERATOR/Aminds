# R0525 — specification: disk-image I/O's host and machine halves, the exporter's insert, the observation check (against ADR-0068 Amendment A2, Revision 2, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5; Gate Model Policy default). Gate 1, **Revision 2 of 2026-10-04** (the blind Gate 2's attempt 1, conditions C1–C7 and notes N1, N2 applied; `docs/gate2_blind_review_1.md`), tree `eeb9bbe9`. `git diff 833de0eb HEAD -- src include tools` is empty, so `src/`, `include/` and `tools/` are those of R0524's frozen `833de0eb`. The files this specification changes, as they stand: `src/hal/rpi4/main.c` (sha256 `ffbaa92a9316016abbcdfbf7e3bf19cec690b47751ae1ddc331fa1ad49f3b9e3`, git blob `33a0e9528a9115892cb05fb073d31ccd7f4854db`), `tools/refexport/refexport.c` (sha256 `cac5aeabf88ce178a56792e01daee0181291414c12d0f755e8e70b3db1e8d5e4`, blob `367440d4657fc0b223d394bbfb2039b985ac024a`), `tests/check_component_observation.sh` (blob `6aa63598db5f…`), `tools/check_rpi4_boot_image.sh` (blob `cc476772526c…`), `tests/check_board_hash.sh` (blob `650f86b337f0…`). `src/hal/rpi4/am_storage_rpi4.c` (sha256 `89055e426c4b1a465d87e566ee83bf9f66df95c12e9935a6b35fc29f8dca0dbf`, blob `500dc64c6b67d1d1723569b70e0439f1f49fab25`) is **not edited**: the card side keeps its API.

The authority is Manifest v2.1 §17.3, then ADR-0068 with Amendment A2 (`docs/adr_0068_a2.md`; **this file is a specification against A2 and takes effect only if Francesco ratifies it**), then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with A2 is a defect of this file. Line references are to the tree above.

**Reference implementation.** `docs/gate0_scratch/rx_m2.patch` is the Gate 0 scratch implementation of §3 (it applies to the file above; X1–X6 ran it). **The unit of §1 has no implementation for Gate 3 to copy**: Gate 3 writes it from §1. A *scratch transcription* of §1.5 and §2 exists, `docs/gate1_scratch/disk_io_proto.inc`, and was run against HEAD's code, extracted verbatim, in a model harness before ratification (`docs/gate1_scratch/`, result in A2's Evidence: 0 divergent seeds of 400 on the real phase, 2,815,623 boundaries compared); it is **not** the unit and its result is **not** T-DIFF's — the fake card and drive of the scratch run are Gate 1's model, not the real storage unit over FAT images. T-DIFF (§6) is what shows Gate 3's code equal to today's, **as a Gate 3 acceptance obligation: a divergence it finds returns the release to Gate 1 and Gate 2 and is not repaired in code** (A2.D6).

**Not in this release** (Smallest Correct Change, Manifest §6.5): a second buffer, a two-file storage unit, a sliced load (R-IC-DISKSTOP); the write tap or any `src/machine/` change; the swap in the hash image and the comparison of swaps (R-0070-SWAP); the exporter's size check (R-IC-ADFSIZE: `load_file` is not touched); the status line's `gen=` read and the LED (`guest.c:1141-1143`, R0528); the retired periodic write-back's code and `am_storage_status` in the storage unit; `kbd_input.c`, the port, `am_disk_select` (the swap request is already a mailbox fed at the boundary and read at the boundary, `kbd_input.c:65-69`, `main.c:2600`).

## 1. The unit `am_disk_io`

### 1.1 Place and build

`include/aminds/am_disk_io.h` (types, constants, API, the tags in the member comments) and `src/hal/am_disk_io.c`. A portable HAL unit like `src/hal/am_input_port.c`: it includes `aminds/am_disk_io.h`, `aminds/am_disk_medium.h` and `aminds/am_machine.h`, and **no board header, no storage header, no `uart0`**: the card side is injected (§1.2). CMake: `src/hal/rpi4/CMakeLists.txt` gains `${AMINDS_ROOT}/src/hal/am_disk_io.c` beside `am_input_port.c` (`:511`); the host tests compile it directly. libc: `memset` and `memcpy` only, which the image supplies (`src/hal/rpi4/CMakeLists.txt:566-567`; `am_input_port.c:24`, `:36` already use `memset`); the sector comparison is a byte loop, because `memcmp` is not declared in the freestanding image (`main.c:2299-2301`). No allocation (`tests/check_no_dynamic_allocation.sh` covers `src/hal/`). Gate 3 confirms the cross build links.

### 1.2 Constants and types

```c
#define AM_DISK_IO_SECTOR_BYTES  AM_DISK_MEDIUM_SECTOR_BYTES                 /* 512 (am_disk_medium.h:60) */
#define AM_DISK_IO_SECTORS       (AM_DISK_MEDIUM_BYTES / AM_DISK_IO_SECTOR_BYTES)   /* 1,760 */
#define AM_DISK_IO_RETRY_FIELDS  50u    /* ADR-0059 A3.2 (5): "once a second" - 50 fields of 19,967 us (main.c:1462) */
enum { AM_DISK_IO_OK = 0, AM_DISK_IO_ERR_NOT_LENT = -1 };

typedef struct am_disk_io_card {                 /* the card side, injected at wiring */
    int      (*write)(void *ctx, const uint8_t *bytes, uint32_t first_sector, uint32_t count);   /* 0 = written */
    int      (*load)(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us);         /* 0 = AM_DISK_MEDIUM_BYTES bytes in dst */
    uint64_t (*now_us)(void *ctx);
    void      *ctx;
} am_disk_io_card_t;

typedef struct am_disk_io_stats {                /* the host half's counters, by value */
    uint32_t commits, sectors, failures, long_stops;
    uint64_t max_stop_us, first_stop_us, last_stop_us;
} am_disk_io_stats_t;
```

`write` is handed the mirror's base and a sector range, and writes sectors `[first_sector, first_sector + count)` of `bytes`; the board's adapter calls `am_storage_write_sectors` over a view whose `bytes` is that base (§2). `load` fills `dst` and returns the storage unit's code (`AM_STORAGE_OK` is 0, `am_storage_rpi4.h`). No other constant is introduced; 1,760, 512 and 50 are spelled once, here.

### 1.3 The members (`am_disk_io_t`), their owners, writers and readers

Every member has exactly one tag, `[host]`, `[machine]` or `[published]`, as the first bracketed lower-case word of the comment on its declaration line (a tag covers every declarator on that line). `[published]` means: **written only by the machine half, read by the host half**. **Wiring is not a tag**: it is a class of functions (§4, R4b) — `am_disk_io_init` writes every member once, before the run.

| member | tag | written by (after A2) | read by |
|---|---|---|---|
| `medium` (`am_disk_medium_t *`) | machine | wiring | `insert`, `reinsert`, `eject`, `publish` |
| `armed` (`uint8_t`) | machine | `insert` (set) | `publish` |
| `pub_mark` (`uint32_t`) | machine | `insert`, `publish` | `publish`, `published_generation` |
| `mirror[AM_DISK_MEDIUM_BYTES]` | published | `insert` (seed), `publish` | host: `persist` (the base handed to `card.write`; the comparison against `card_img`) |
| `pub_gen[AM_DISK_IO_SECTORS]` (`uint32_t`) | published | `insert` (zero), `publish` (`++`) | host: `persist` |
| `pub_seq` (`uint32_t`) | published | `publish` (`++`) | host: `persist`, `load` |
| `pub_frame` (`uint32_t`) | published | `publish` step (`= m->timing.frame`, at every call, before any early return) | host: `persist` (the retry cadence) |
| `lent` (`uint8_t *`) | published | wiring (set), `eject` (set), `insert` and `reinsert` (clear) | host: `load` (the load's destination, and the source of `card_img`'s seed) |
| `card` (`am_disk_io_card_t`) | host | wiring | `persist`, `load` |
| `long_stop_us` (`uint64_t`) | host | wiring | `persist` |
| `card_gen[AM_DISK_IO_SECTORS]` (`uint32_t`) | host | `persist` (advance; settle an equal-content candidate), `load` (zero) | `persist` |
| `card_img[AM_DISK_MEDIUM_BYTES]` (`uint8_t`) | host | `persist` (copy an accepted run from `mirror`), `load` (seed from the lent buffer) | `persist` (the comparison that decides what is written) |
| `card_seq` (`uint32_t`) | host | `persist`, `load` | `persist` |
| `retry` (`uint8_t`) | host | `persist`, `load` (clear) | `persist`, `retry_pending` |
| `commits`, `sectors`, `failures`, `long_stops` (`uint32_t`); `max_stop_us`, `first_stop_us`, `last_stop_us` (`uint64_t`) | host | `persist` | `persist`, `stats` |

Twenty-one members: **13 host** (`card`, `long_stop_us`, `card_gen`, `card_img`, `card_seq`, `retry`, `commits`, `sectors`, `failures`, `long_stops`, `max_stop_us`, `first_stop_us`, `last_stop_us`), **3 machine** (`medium`, `armed`, `pub_mark`), **5 published** (`mirror`, `pub_gen`, `pub_seq`, `pub_frame`, `lent`). The check pins these sets (§4, row (10)), so a new member or a changed tag forces a decision in two places. **No word has two writers**: `pub_gen` is written by `publish` and `insert`, both machine group; `card_gen` and `card_img` by `persist` and `load`, both host group; `lent` only by machine-group functions; every other word by one function or one group. The machine half reads no host-owned word; the host half reads published words and writes none.

A **candidate** is derived: `pub_gen[s] != card_gen[s]`; it is stored nowhere. A candidate is **to be written** only if `mirror[s]` differs from `card_img[s]` (§1.4, I8). `.bss`: the unit replaces the 901,120-byte shadow (`main.c:1598`, `AM_STORAGE_DD_BYTES`) by `mirror`, replaces the seven `g_wt_*` words, and adds `card_img` (901,120 bytes) and `2 × 1,760 × 4 = 14,080` bytes (`pub_gen`, `card_gen`) plus its scalars: **+915,200 bytes over today's image**, which the boot check's bounds and the board afford (A2.D2: 4,480,104 and 5,004,840 bytes of `.bss` against 8,388,608; `_stack_top` 5,906,784 and 6,454,816 against `0x10000000`). The header's member comments carry the tags and say, in the order of §1.4's invariants, who writes what.

### 1.4 Invariants

- **I1 — lent ⇔ no diskette is inserted through the unit.** `lent` is NULL exactly while the machine half holds the buffer (a diskette is in) and `medium->bytes` while the drive holds no pointer to it (before the first insert, after an eject, after a refused insert). Every insert and eject of the board's disk goes through the unit; the one exception is E-RPO (§4, row (13)), whose images do not contain the unit's callers.
- **I2 — while lent, nothing is published but the frame**: `publish` copies `pub_frame` and does nothing else, so `pub_seq`, `pub_gen` and `mirror` are constant, and the machine half never reads the buffer a load may be writing.
- **I3 — a load plus an insert leaves nothing pending.** After `load` returns 0: `card_gen[*] == 0`, `card_img` equals the loaded buffer, `card_seq == pub_seq`, `retry == 0`. After `insert` returns `AM_OK`: `pub_gen[*] == 0`, `mirror` equals `medium->bytes`, `pub_mark == medium->generation`, `armed == 1`, `lent == NULL`. The two zeroings are made by different halves in different calls; between them no function scans (`persist` finds `card_seq == pub_seq` and `retry == 0` and returns), and with the buffer lent nothing is published (I2), so no state exists in which the mirror of the outgoing diskette is compared with the card baseline of the incoming one. A load that succeeds and an insert that is then refused leave the drive empty and the buffer lent (today's outcome) and write nothing afterwards (T-U5).
- **I4 — only `persist` settles a candidate, and only on the device's acceptance or on equal content**: `card_img[k]` is copied from `mirror[k]` and `card_gen[k] = pub_gen[k]` after `card.write` returned 0 for a run containing `k`; `card_gen[k] = pub_gen[k]` alone when `mirror[k]` equals `card_img[k]` (the guest restored what the card holds); never on failure.
- **I5 — the host half reads no byte of `*medium`**: it cannot name the member (§4, row (11), R4d), and T-U6 edits the live bytes after a publication and requires the card to receive the published content.
- **I6 — the swap's two machine-facing steps bracket the host's**: `eject` publishes before it lends, and `reinsert`/`insert` clear `lent`; `reinsert` touches neither the mirror nor `pub_gen`/`pub_mark`/`armed` (the same diskette, its pending sectors still pending).
- **I7 — every function is safe on a zeroed unit** (the board's boot returns before wiring when the card does not initialise, `main.c:1764-1768`; the unit is then all zero from `.bss`): `publish` returns (`armed` is 0), `persist` returns 0 (`card_seq == pub_seq == 0`, `retry == 0`; `card` is never touched), `load` returns `AM_DISK_IO_ERR_NOT_LENT`, `eject` performs the machine's eject only and returns its status (`medium` is NULL: no lend), `insert` and `reinsert` return the machine's refusal of a NULL medium, `AM_ERROR_INVALID_ARGUMENT` (`am_drive.c:1025-1027`), with nothing changed. Today's corresponding swap prints the same lines (T-U1): eject, `[R0479] load failed - the drive is left EMPTY…`.
- **I8 — the card image decides, and it is today's predicate (C1).** Outside the window between a successful `load` and the `insert` after it (I3): for every sector `s`, `pub_gen[s] == card_gen[s]` implies `mirror[s] == card_img[s]`. By the writers: `insert` leaves `mirror == medium->bytes == card_img` (the load's seed) with zero generations; `publish` changes `mirror[s]` only together with a `pub_gen[s]` increment, which makes `s` a candidate (a 32-bit generation wraps after 2³² published changes of one sector); `persist` sets `card_gen[s] := pub_gen[s]` only after copying `mirror[s]` into `card_img[s]` on an accepted write, or on finding them equal; a refused write changes neither. **Therefore the sectors `persist` finds to be written — the candidates whose mirror and card image differ — are exactly the sectors whose published bytes differ from the card's image, and at a boundary where `publish` has run the mirror equals the live medium** (a decoded sector that changes a byte moves `generation`, `am_drive.c:454-460`, and the decoder is the only writer of the bytes between an insert and an eject, ADR-0061 D6; `publish` runs immediately before `persist` in `ks_field`, and `eject` publishes before the swap's `persist`): so the sectors, and the runs formed from them, are exactly those today's comparison finds (`ks_sector_differs`, live against shadow), **given that today's shadow equals `card_img`** — it does: both are seeded with the loaded bytes and advanced by exactly the accepted runs (`main.c:2368-2377`). T-U9 checks I8 at every boundary of a random schedule; T-DIFF is what shows the consequence.

### 1.5 The functions

**Wiring.** `void am_disk_io_init(am_disk_io_t *io, am_disk_medium_t *medium, const am_disk_io_card_t *card, uint64_t long_stop_us)`: `memset` the unit, set `medium`, `card`, `long_stop_us`, and `lent = medium->bytes` (nothing is inserted yet). Called once, before the first load, with no diskette in the drive.

**Machine half** (called by the driver between machine steps, at the boundary):

- `am_status_t am_disk_io_insert(am_disk_io_t *io, am_machine_t *m)` — *a freshly loaded image*. Precondition (contract; not checkable here): `lent != NULL` and `load` has returned 0 since the last eject or the boot. In order: (1) `st = am_machine_disk_insert(m, io->medium)`; if `st != AM_OK` return `st` with **nothing else changed**; (2) `lent = NULL`; (3) `mirror := medium->bytes` (the seeding; today's `ks_write_through_arm` byte loop, `main.c:1621-1629`); (4) `pub_gen[*] := 0`; (5) `pub_mark := medium->generation`; (6) `armed := 1`; return `AM_OK`. `pub_seq` is not touched.
- `am_status_t am_disk_io_reinsert(am_disk_io_t *io, am_machine_t *m)` — *the diskette just ejected, bytes untouched* (the refused swap, ADR-0059 A3.2 (6)). `st = am_machine_disk_insert(m, io->medium)`; on `AM_OK`, `lent = NULL`; nothing else is written. Precondition: no load has run since the eject.
- `am_status_t am_disk_io_eject(am_disk_io_t *io, am_machine_t *m)` — `st = am_machine_disk_eject(m)` (which decodes a pending track, `am_drive.c:1056-1068`); if `st != AM_OK` return `st` with nothing else changed; then **publish** (the same step as `publish`, below), then, if `medium != NULL`, `lent = medium->bytes`; return `AM_OK`. Idempotent: ejecting an empty drive is `AM_OK` (`am_drive.c:1061-1063`), the publish does nothing when lent, and the lend repeats.
- `void am_disk_io_publish(am_disk_io_t *io, am_machine_t *m)` — once per field. **`pub_frame = m->timing.frame`, first, at every call** (today's retry test reads the frame whatever the drive holds, `main.c:2336-2337`; the eject runs the same step; so no early return below may precede it). If `!armed` or `lent != NULL`, return. `gen = medium->generation`; if `gen == pub_mark`, return. For each sector `s` ascending: if the 512 bytes of `medium->bytes` at `s × 512` differ from `mirror`'s (today's predicate, `ks_sector_differs`, `main.c:2302-2312`), copy them into `mirror` and `pub_gen[s]++`. After the loop: **`pub_seq++` — on any move of `generation`, whether or not a sector changed** (today's scan runs whenever `generation` moves, `main.c:2336`; C2); `pub_mark = gen`. Nothing else.
- `uint32_t am_disk_io_published_generation(const am_disk_io_t *io)` — returns `pub_mark` (the boot's `sd: inserted df0 generation=` line, `main.c:1852-1853`, read the live medium).

**Host half:**

- `uint64_t am_disk_io_persist(am_disk_io_t *io)` — the write-through. (1) If `card_seq == pub_seq` and not (`retry` and `pub_frame % AM_DISK_IO_RETRY_FIELDS == 0`), return 0. (2) `seq = pub_seq`. (3) For `i` from 0 to `AM_DISK_IO_SECTORS` **inclusive** (the sentinel iteration closes a run, as today's loop `main.c:2341`): a sector is **to be written** if `i < AM_DISK_IO_SECTORS`, `pub_gen[i] != card_gen[i]` (a candidate) **and** its 512 bytes in `mirror` differ from those in `card_img` (today's predicate, I8); a candidate whose bytes are equal is **settled**: `card_gen[i] = pub_gen[i]`, no write, and it ends a run as any sector that is not to be written does; maximal runs of consecutive to-be-written sectors are formed in ascending order; at a run's end, if this is the first attempt in the call, `t_start = card.now_us(card.ctx)`; then `rc = card.write(card.ctx, mirror, run_first, run_len)`: on `rc == 0`, for every `k` in the run `card_img[k]` is copied from `mirror[k]` and `card_gen[k] = pub_gen[k]`, `sectors += run_len`, a success is noted; otherwise `failures++` and a failure is noted (the run stays to be written, its `card_img` untouched). (4) `retry = (a failure was noted)`; `card_seq = seq`. (5) If any attempt was made: `stop = now_us - t_start`; `commits++`; if `commits == 1`, `first_stop_us = stop`; `last_stop_us = stop`; if `stop > max_stop_us`, `max_stop_us = stop`; if `stop >= long_stop_us`, `long_stops++`; return `stop`. Otherwise return 0. It is today's `ks_write_through` (`main.c:2314-2417`) with: the comparison of live bytes against the shadow replaced by a comparison of the mirror against `card_img` over the candidates (the same sectors, I8), the source of the bytes the mirror, the shadow's advance (`main.c:2368-2377`) made on `card_img`, the cadence's input the published frame (`pub_frame`, the machine's `timing.frame` copied by the machine half: the value today's code reads), and **`gov_prime()` left to the driver** (§2, `ks_persist`).
- `int am_disk_io_load(am_disk_io_t *io, const char *name, uint64_t stop_start_us)` — (1) if `lent == NULL`, return `AM_DISK_IO_ERR_NOT_LENT` having called nothing; (2) `rc = card.load(card.ctx, name, lent, stop_start_us)`; (3) if `rc != 0`, return `rc` with nothing else changed (the storage unit zeroed the buffer, I-SD11, `am_storage_rpi4.c:623-633`; `card_img` keeps the outgoing diskette's card content); (4) otherwise `card_img := lent` (the loaded bytes: the card's content as loaded), `card_gen[*] = 0`, `card_seq = pub_seq`, `retry = 0`, return 0.
- `int am_disk_io_retry_pending(const am_disk_io_t *io)` — returns `retry`; the swap's refusal test (`main.c:2472`).
- `void am_disk_io_stats(const am_disk_io_t *io, am_disk_io_stats_t *out)` — copies the seven counters.

**What the unit does not do**: it prints nothing, calls no governor, names no storage function, keeps no clock of its own, and never calls a function of the other half. The driver (`main.c`) sequences, and is the only caller of every function above.

**The header comment** (`am_disk_io.h`) states, in this order: the two halves and the tags; that the host half never names the medium and `persist` writes the card from the mirror, never from the live bytes; the lend/return protocol (I1–I3, I6) and the `insert`/`reinsert` distinction; the boundary order (A2.D4) and that the driver sequences; G1–G8 by reference to ADR-0068 A2.D6; and that `tests/check_component_observation.sh` checks the tags.

## 2. `main.c`, function by function

Positions are those of the tree above. History comments (R0479, R0480, R0482 and the ADR citations) move with their code into the unit's header or into `ks_persist` and `ks_disk_swap`; they are moved, not rewritten.

| today | after | note |
|---|---|---|
| `g_disk_medium` (`:1473`) | **kept** | the board's one 901,120-byte buffer; named only as the argument of `am_disk_io_init` (§4, R10 (b)) |
| `g_ks_bd`, `g_ks_env` (`:1537-1540`) | kept | |
| `ks_quiet` (`:1549-1561`) | **removed** | R-IC-QUIET: a bound callback reading the drive and controller (`am_machine_disk_writes_quiet`, `:1553`) with no caller |
| `g_ks_view` (`:1563`) | **removed** | the two views of the storage unit become locals of the adapters below |
| the R0480 comment block and `AM_WT_SECTOR_BYTES`, `AM_WT_SECTORS` (`:1565-1596`) | moved into the unit's header comment; the two defines **removed** (the unit's constants replace them) | |
| `g_disk_shadow`, `g_wt_generation`, `_commits`, `_sectors`, `_failures`, `_armed`, `_retry`, `_max_stop_us`, `_first_stop_us`, `_last_stop_us`, `_long_stops` (`:1598-1613`) | **removed** | members of the unit (the shadow becomes `mirror`, published, and `card_img`, host-owned: the card's content as last written or loaded) |
| — | **new**: `static am_disk_io_t g_disk_io;` | the driver keeps **no** field count: the cadence's input is the unit's published frame (§2.1) |
| `ks_write_through_arm` (`:1621-1629`) | **removed** | `am_disk_io_insert` seeds |
| — | **new**: `ks_card_write`, `ks_card_load` | the two adapters, below |
| `ks_storage_load` (`:1706-1855`) | **changed**, below | |
| `ks_on_status` (`:1989…`, the `wt_*` block `:2099-2115`) | **changed**, below | |
| `ks_sector_differs`, `ks_write_through` (`:2299-2417`) | **removed** | `am_disk_io_publish`, `am_disk_io_persist` |
| — | **new**: `ks_persist` | the one caller of `am_disk_io_persist` |
| `ks_disk_swap` (`:2441-2515`) | **same name, signature and `#ifndef AMINDS_BOARD_HASH` guard (`:2440`, `:2516`)**; body, below | |
| `ks_field` (`:2537-2621`) | **changed**, below | |
| `rpo_disk_drain_cb`, `g_rpo_medium`, `g_rpo_disk_pending` (`:579-589`) | **untouched** | E-RPO (§4, row (13)) |
| `guest.c:1141-1143` (`gen=`) | **untouched** | E-STATUS-GEN, owner R0528 |

**The adapters.**

```c
static int ks_card_write(void *ctx, const uint8_t *bytes, uint32_t first, uint32_t count)
{   am_storage_medium_view_t v = { (uint8_t *)bytes, NULL, NULL, NULL };  (void)ctx;
    return am_storage_write_sectors(&g_ks_bd, &v, first, count);   /* reads v.bytes only: am_storage_rpi4.c:952-953 */
}
static int ks_card_load(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us)
{   am_storage_medium_view_t v = { dst, NULL, NULL, NULL };  (void)ctx;
    return am_storage_load(&g_ks_bd, &g_ks_env, name, &v, stop_start_us);
}
```

The views are built with a **positional initialiser** in the struct's order (`bytes`, `generation`, `quiet`, `quiet_ctx`, `am_storage_rpi4.h:141-146`), so `main.c` names none of the removed fields (§4, R10 (c)). The one cast (`ks_card_write`) is because the storage unit's view type has a non-`const` `bytes`; the unit reads it only (`am_storage_rpi4.c:953`; T-STORAGE re-runs `test_write_sectors`). `generation` NULL is safe in the load (`am_storage_rpi4.c:864`); the unit's mark and `quiet` are used only by `am_storage_status` and the periodic write-back, which the board does not call (ADR-0059 A3.2 (5); `am_storage_status` has no caller in `src`, `tools` or `include`, Gate 0 S1.2). **The spellings the storage unit prints are untouched** (the adapters add no string; `tools/check_r0463_line_spelling.sh`'s counts over `main.c` do not move: Gate 3 runs it).

**`ks_persist`.**

```c
static void ks_persist(void)
{   uint64_t stop_us = am_disk_io_persist(&g_disk_io);
    if (stop_us >= (uint64_t)AM_KS_FIELD_US) { gov_prime(); }       /* ADR-0059 A3.2 (4): a stop of one field or more re-anchors */
}
```

It reproduces today's `if (stop_us >= AM_KS_FIELD_US) gov_prime();` inside the commit block (`main.c:2413-2415`); `persist` returns 0 when it attempted nothing, so no re-anchor follows a no-op.

**`ks_storage_load`** (`:1706-1855`). (1) `:1788-1791` (the view's four assignments) are replaced by `am_disk_io_init(&g_disk_io, &g_disk_medium, &card, (uint64_t)AM_KS_FIELD_US)` with `card = { ks_card_write, ks_card_load, ks_now_us, NULL }` (a `static const am_disk_io_card_t`, beside `g_ks_bd`). (2) `:1805-1806` becomes `rc = am_disk_io_load(&g_disk_io, AM_KS_DISK_IMAGE, stop_start_us);` with the same failure branch (`:1807-1813`). (3) `:1832` and `:1841` become `am_disk_io_insert(&g_disk_io, m)`, in both branches of `#ifdef AMINDS_BOARD_HASH`, and `:1843-1845` (the arm) is deleted. (4) `:1853` prints `am_disk_io_published_generation(&g_disk_io)` in place of `g_disk_medium.generation`. **The hash image's `[BM] insert_us` now spans the insert and the seeding copy** (`:1830-1833` times the call): R0522 measured 3,605 µs for the insert alone (`releases/R0522_Board_Hash/docs/gate4_board_sitting.md:51`); the copy's cost is not measured ([inferred] 1–4 ms, Gate 0 S5). `insert_us` is compared nowhere: a sweep (`grep -rn insert_us src tools include`) finds only the formatter (`src/hal/am_input_record.c:184-191`, `include/aminds/am_input_record.h:88-89`) and `main.c`'s comment (`:1825`); `tools/board_compare.sh` does not name it. The sitting reads it once and records it.

**`ks_on_status`.** The block `:2099-2115` reads the counters through `am_disk_io_stats(&g_disk_io, &wt)` into a local (declared with the function's other locals) and prints the same seven fields, **in the same order and with the same spelling** (`wt_commits=`, `wt_sectors=`, `wt_failures=`, `wt_max_stop_us=`, `wt_first_stop_us=`, `wt_last_stop_us=`, `wt_long_stops=`).

**`ks_disk_swap`** (same prints, in the same order, as today; the calls change):

```c
    st = am_disk_io_eject(&g_disk_io, m);       /* decodes the dirty track, publishes it, lends the buffer */
    if (st != AM_OK) { uart0_puts("[R0479] eject refused - the diskette stays in\n"); return; }
    ks_persist();                               /* the swap's write-back: ADR-0059 A3.2 (6) */
    if (am_disk_io_retry_pending(&g_disk_io)) {
        uart0_puts("[R0479] WARNING: …REFUSED so they are not lost; the diskette goes back in\n");
        (void)am_disk_io_reinsert(&g_disk_io, m);
        return;
    }
    rc = am_disk_io_load(&g_disk_io, name, ks_now_us(NULL));
    if (rc != 0) { uart0_puts("[R0479] load failed - the drive is left EMPTY…\n"); if (g_sd.last_error.code != AM_SD_OK) { ks_sd_error("io"); } return; }
    st = am_disk_io_insert(&g_disk_io, m);
    if (st != AM_OK) { uart0_puts("[R0479] insert refused\n"); return; }
    (void)am_disk_select_set_current(kbd_input_disk_select(), name);
    …the same prints…;  gov_prime();
```

The window count (`g_d8_window_swaps`, `:2446-2450`) and the opening prints (`:2451-2453`) stay first. The four outcomes are today's: (a) eject refused: the diskette stays; (b) refused swap: the outgoing diskette goes back in, its bytes untouched, its pending sectors still pending; (c) failed load: the drive is **left empty** and the buffer stays lent; (d) refused insert: the drive is left empty. `rc` is compared with 0 where today's code compares with `AM_STORAGE_OK` (0).

**`ks_field`** (`:2537-2621`). Everything up to and including the port boundary and the halt (`:2537-2588`) is unchanged. After it, the block `{ const char *want = NULL; … }` (`:2597-2612`) is unchanged (the hash image still refuses the gesture, `:2601-2607`); then, in place of `ks_write_through();` (`:2620`), **two statements, last in the function**: `am_disk_io_publish(&g_disk_io, &g_machine);` (`ks_disk_swap(&g_machine, want)` at `:2609` already names `g_machine` here) then `ks_persist();`. The comment above them (`:2614-2619`) keeps its sense: the swap runs first, then publish and persist, so the only thing they find is a track the guest committed in this field. `ks_boundary` (`:2525-2535`) touches no disk, as today.

### 2.1 The retry cadence, and why it keys on the published frame

Today's retry runs when `g_machine.timing.frame % 50u == 0u` (`:2336-2337`): a host function reading live machine time, which /KBRST rewinds (`guest.c:984-986`). The unit keeps the cadence **exactly** and the host half stops reading the machine: the machine half's publish step copies `m->timing.frame` into the published word `pub_frame` — **at every call, before any early return**, so that it is the value today's code would read even when nothing is held or the buffer is lent — and `persist` tests `pub_frame % AM_DISK_IO_RETRY_FIELDS`. The two calls that publish (the field's `publish`, the swap's `eject`) run with no machine step between them and today's call sites, so the value is the same at the same instants, /KBRST's rewind included: **no phase difference exists** (A2.D4). A2.D6 G3 states the cadence as "every `AM_DISK_IO_RETRY_FIELDS`-th field of the machine's own count". **`ks_persist` is pinned** (§4, R10 (j); the review's N1): it calls `am_disk_io_persist(&g_disk_io)` with no further argument and names no machine object, and `main.c` keeps no field count, so that a regression that passes or reads `g_machine.timing.frame` in the host path — nameable anywhere in `main.c` — cannot return unseen.

## 3. The exporter, `tools/refexport/refexport.c` (R-0069-M2)

**Reference text:** `docs/gate0_scratch/rx_m2.patch` (8 lines added, 6 replaced; the scratch comments are replaced by ADR-0068 A2.D7). **One source file, two builds** (`RX_NEW_MACHINE` and the Reference build; the insert case's two branches are `:259-268`), so the fix is made once and both builds take it. `load_file` (`:194-198`) is not touched.

1. `rx_state_t` (`:91-120`) gains `am_disk_medium_t *inserted;` after `medium2` (`:94`): NULL, `&medium` or `&medium2` — the buffer the machine holds. `rx_run` zeroes the state (`memset(s, 0, sizeof *s)`, `:344`), so it starts NULL.
2. `RX_EV_DISK_EJECT` (`:254`): `if (am_machine_disk_eject(&s->m) != AM_OK) return -1; s->inserted = NULL; return 0;`.
3. `RX_EV_DISK_INSERT` (`:255-268`): `spare = (s->inserted == &s->medium2) ? &s->medium : &s->medium2;` (with nothing inserted, or `medium` inserted, it is `medium2`, exactly as today); `load_file(ev->path, spare->bytes, sizeof spare->bytes, &got, sha)`; on failure or `got != AM_DISK_MEDIUM_BYTES` the same log line and `return -1` **with the machine untouched** (the spare is not held, so a partial read changes nothing the machine sees); then `(void)am_machine_disk_eject(&s->m); s->inserted = NULL;`; then `am_machine_disk_insert(&s->m, spare)`; on `AM_OK` `s->inserted = spare` — **in each of the two build branches**. The log lines are unchanged byte for byte (`disk insert <path> sha256=<hex>` and, in the new-machine build, `… medium_id=<16 hex>` / `… REFUSED`).
4. The power-on insert (`:413`): after the successful `am_machine_disk_insert(&s->m, &s->medium)`, `s->inserted = &s->medium;`. The call text stays, so `tests/check_board_hash.sh` (10)'s `L_XI` pattern (`:291`) still finds it.

**Rejected here: eject before load** (the literal reading of R0508's `export_format.md:66`): it makes a REFUSED insert change machine state (an empty drive); today's REFUSED means "nothing changed" (Gate 0 S7).

**What changes and what does not (X1–X6, Gate 0).** The three golden manifests hold 0 `E` lines and the acceptance run passes no script; the golden for SotA is reproduced byte for byte by the fixed exporter in both builds (X6, 12,800 F lines); T7(b)'s AMBAR2 `3797d441…` and manifest `ef63c0d6…` are reproduced exactly (X1; pinned at `test_board_hash.c:261-262`, the Reference build's `d89a7ae5…` at `:267`); R0520 T8 is identical (X2). Only a script with a second insert after a guest write, or a failing insert whose target is the inserted buffer, changes — to the correct behaviour — and none exists in the tree (S1.3).

## 4. `tests/check_component_observation.sh` — rows (10)–(15) and rules R9–R11 (register A-0068-AUDIT's disk part, R-IC-QUIET, C-0068-RPO)

The check keeps R0524's form (`ROOT` from its own path; `pass`/`fail`; the same embedded Perl and its `strip_all`, `drop_pp`, `parse_tu`, `classify`, `funcs`, `stripper_fail`, `r1_hits`, `receivers`, `r2_bad`, `r7_bad`, `extern_obj_decls`, `r6_hits`; the same output loop) and gains **six rows and three rules**; rows (1)–(9), rules R1–R8 and their exceptions are not edited. The final loop `for n in 1 2 3 4 5 6 7 8 9` becomes `1 … 15` (a check that fell silent fails), and the banner and header comment name R0525 and ADR-0068 A2. It stays in `verify` (CMake) where it is.

### 4.1 Parsing (every term the new rules use)

All as R0524's: comment-stripped text with string and character literals neutered to `""`/`''`; preprocessor lines dropped before every census (both branches of any `#if` are therefore read); a **column-0 statement** is parsed by `parse_tu`; a **function definition** has a body that ends at its brace balance, so a one-line definition ends on its own line and never swallows the next function; a **function's body** is `{…}` from `classify`'s `body`. New terms:

- **member expression** `io->M`: the identifier `io`, optional whitespace, `->`, optional whitespace, an identifier `M`, where the identifier `io` is not preceded by a word character, `.` or `>` (so `pio->M` is not one). After `M`, any number of balanced `[…]` subscripts belong to the expression. The receiver spelled `io` is the only spelling the unit uses (R4c fails any other name for a pointer to the unit).
- **write position** of a member expression: its remainder (after the subscripts, whitespace skipped) begins with `=` not followed by `=`, or with `+=`, `-=`, `*=`, `/=`, `%=`, `|=`, `&=`, `^=`, `<<=`, `>>=`, `++` or `--`; or the nearest preceding non-space token is `++` or `--`; or it is directly preceded by a unary `&` (an `&` not preceded by a word character, `)` or `]`); or it is the first argument of `memcpy`, `memset` or `memmove` (an optional cast in between). A comparison (`==`, `!=`, `<`, `>`) is not a write.
- **alias declaration** in a host function: a statement `T *name = E;` whose `E` contains a member expression naming a non-host member, where `T` is the identifier words before `*name`. It is a violation unless `const` is among them.
- **the group of a function** is its row in the table below; a function in no row fails (R4b), a listed function that does not exist fails.
- **enclosing function** of an occurrence in `main.c`: the `func` statement of `parse_tu` whose text contains it; an occurrence at file scope has none.
- **enclosing conditions** of a line of `main.c`: the stack of `#if`/`#ifdef`/`#ifndef`/`#elif` lines open at that line in the comment-stripped text with its preprocessor lines kept (an `#else` negates nothing: only the opening lines are listed; the check reads the stack as text).
- **first occurrence order** in a function body: the character offsets of the first match of each named pattern; "strictly increasing" compares them; a missing pattern fails.

### 4.2 The group table (`src/hal/am_disk_io.c`)

| group | functions |
|---|---|
| machine | `am_disk_io_insert`, `am_disk_io_reinsert`, `am_disk_io_eject`, `am_disk_io_publish`, `am_disk_io_published_generation`, `io_publish_step` (the static body `publish` and `eject` share) |
| host | `am_disk_io_persist`, `am_disk_io_load`, `am_disk_io_retry_pending`, `am_disk_io_stats` |
| wiring | `am_disk_io_init` |

A helper Gate 3 adds enters this table in the same commit, or R4b fails. The pinned member sets are §1.3's (13 host, 3 machine, 5 published, 21 members).

### 4.3 The rules

| rule | text | how |
|---|---|---|
| **R4a′ owner tags (the unit)** | every member of `am_disk_io_t` has exactly one tag, from `[host]`, `[machine]`, `[published]` (R0524's `port_members`, extended to array members: the declarator's `[…]` is stripped, and `am_disk_io_card_t card;` is an ordinary member); any other bracketed lower-case word fails; the tagged sets equal §1.3's; the count is 21. The header's other structs (`am_disk_io_card_t`, `am_disk_io_stats_t`) are not tagged and not read | header raw text |
| **R4d′ owners (the unit)** | in a **host** function: no member expression naming a `[machine]` member; no write position on any `[machine]` or `[published]` member; no alias declaration of a non-host member without `const`; no call of a machine-group function. In a **machine** function: no member expression naming a `[host]` member; no call of a host-group function. In either group: R4c (no declaration of `am_disk_io_t *` other than a parameter spelled `io`, `const` allowed) | member sets from R4a′; `io->M` and call names |
| **R1 (+ unit extras)** | as R1 for the host group of the unit; **in addition**, the *whole translation unit* names no `am_storage_`, `uart0_`, `ks_` or `g_ks` identifier (the card side is injected) | grep over the stripped text |
| **R9 load target** (exporter) | every call of `load_file(` in `refexport.c` other than its definition has a destination argument in the listed set: `spare->bytes` (once, inside `apply_event`'s `RX_EV_DISK_INSERT` block), `g_rom` (once, `rx_run`), `s->medium.bytes` (once, `rx_run`, **before** the first `am_machine_disk_insert(&s->m, &s->medium)`); the identifier `medium2` occurs only inside the one expression `(s->inserted == &s->medium2) ? &s->medium : &s->medium2` and in the member declaration; in the insert block the first `load_file(`, the first `am_machine_disk_eject(` and the first `am_machine_disk_insert(` are in that order; each of the two `am_machine_disk_insert(` occurrences of the block takes `spare` as its second argument and is followed, in the same block, by `s->inserted = spare`; the eject case contains `s->inserted = NULL`; and every assignment to `->inserted` in the file is one of the listed sites (the power-on insert, the insert block's `NULL` and its two `spare`, the eject case) | counts and first-occurrence order over the function bodies |
| **R10 unit access** (the board) | in `main.c`: **(a)** every occurrence of `g_disk_io` is the one definition `static am_disk_io_t g_disk_io;` or the first argument `&g_disk_io` of an `am_disk_io_*(` call; **(b)** `g_disk_medium` occurs exactly twice, its definition and the second argument of `am_disk_io_init(`; **(c)** none of `g_disk_shadow`, `g_ks_view`, `ks_quiet`, `quiet_ctx`, `g_wt_`, `ks_sector_differs`, `ks_write_through`, `AM_WT_SECTOR`, `g_ks_field_no`, `generation` occurs; **(d)** `am_storage_load(` occurs once, in `ks_card_load`; `am_storage_write_sectors(` once, in `ks_card_write`; `am_storage_writeback`, `am_storage_writeback_span`, `am_storage_status` never; `am_storage_medium_view_t` only inside those two functions; **(e)** `am_machine_disk_insert(` and `am_machine_disk_eject(` occur once in all, inside `rpo_disk_drain_cb` (**exception E-RPO**, R5), and the definitions of `rpo_disk_drain_cb` and `g_rpo_medium` have an enclosing condition containing `!defined(AMINDS_KICKSTART)`; **(f)** in `ks_field`: `am_input_port_boundary(`, `am_disk_select_take(`, `am_disk_io_publish(&g_disk_io, &g_machine)` (this exact text), `ks_persist(` each present exactly once and strictly increasing in that order, and nothing but whitespace between the end of the `ks_persist(` statement and the function's closing brace; **(g)** `am_disk_io_persist(` occurs once, in `ks_persist`; `ks_persist(` is called (its own definition aside) once in `ks_disk_swap` and once in `ks_field`; **(h)** in `ks_disk_swap`, the first occurrences of `am_disk_io_eject(`, `ks_persist(`, `am_disk_io_retry_pending(`, `am_disk_io_reinsert(`, `am_disk_io_load(`, `am_disk_io_insert(` are present exactly once each and strictly increasing; **(i)** `am_disk_io_load(` occurs twice in `main.c` (`ks_storage_load`, `ks_disk_swap`) and `am_disk_io_insert(` three times (two in `ks_storage_load`, one in `ks_disk_swap`); **(j)** *the cadence's input* (N1): the one call of `am_disk_io_persist(` in `ks_persist` has exactly the argument list `&g_disk_io` (whitespace-normalised); the identifier `g_machine` does not occur in `ks_persist`; and `am_disk_io_publish(` occurs once in `main.c`, in `ks_field` (the text of (f)) | counts, enclosing function, first-occurrence order |
| **R11 live generation reads** | in every `.c` and `.h` of `src/hal` and of `tools` (**except `tools/research/`**, which are drivers and not components, Gate 0 S1.1), the identifier `generation` (comment-stripped, strings neutered) occurs only: in `src/hal/am_disk_io.c` inside machine-group functions; anywhere in `src/hal/rpi4/am_storage_rpi4.c` and `.h` (the storage unit's own view field); and **once** in `src/hal/rpi4/guest.c` — the **named exception E-STATUS-GEN** (R5: the status line's `m->drive.medium->generation`, `guest.c:1141-1143`, owner R0528). The exception fails when it no longer matches exactly once | per-file word census; the unit's functions by name |

### 4.4 The rows

| check | row | text | rules |
|---|---|---|---|
| (10) | the unit's header | `include/aminds/am_disk_io.h`, the struct | R4a′ |
| (11) | **the disk host half** | `src/hal/am_disk_io.c`: the host group; the whole unit for R3, R6, R7, R1 extras | R1 (+ unit extras), R2 (allow-list `io out`; Gate 3 re-runs the census over the written file), R3 (no non-`const` file-scope object), R4b, R4c, R4d′ (host), R6, R7 |
| (12) | **the disk machine half** | `src/hal/am_disk_io.c`: the machine group — its reach (`am_machine_disk_insert`, `am_machine_disk_eject`) is the machine-facing steps §17.3 allows | R4b, R4c, R4d′ (machine) — **not R1/R2** |
| (13) | **the board's access to the unit; E-RPO; the cadence's input** | `src/hal/rpi4/main.c` | R10 (a)–(j), R5 |
| (14) | **the exporter's disk host half** | `tools/refexport/refexport.c`: `apply_event`'s two disk cases and `rx_run`'s power-on load | R9 |
| (15) | **live generation reads; E-STATUS-GEN** | `src/hal` and `tools` | R11, R5 |

Rows (1)–(9) are re-run unchanged. The R0524 runner (`releases/R0524_Input_Host_Halves/tests/host/mutate_component_observation.sh`) is run **unedited** against the extended check: its controls pass and its 76 mutants are still killed with the same check numbers (it copies `src/hal`, `src/machine`, `include/aminds`, `tools/refexport` and the three scripts; the new rows read only files in those directories).

### 4.5 What the check does NOT enforce

Stated, not hidden; each is registered under R-IC-OBS-X's disk entries (A2's Register) or is a limit of the same kind as R0524's:

1. **That `publish` copies the right bytes and `persist` writes the right sectors.** That is behaviour, and only T-U and T-DIFF (§6) test it. The rows check names, groups, write positions and sequences.
2. **The lend/return protocol at run time** (I1–I3, I6): the check sees only that no host function writes `lent` (R4d′ write positions) and that no machine function names a host-owned member; whether a driver calls `insert` without a successful `load`, or leaves the buffer lent, is the unit's contract and T-U2's and T-U5's test.
3. **State reached through a call.** The host half calls the injected `card.write` and `card.load`; the board's adapters (`ks_card_write`, `ks_card_load`) are **not a row**: `ks_card_write` casts `const` away for the storage unit's view type (§2), and that it only reads is established by `am_storage_rpi4.c:952-953`, `test_write_sectors` and T-DIFF, not by the check. Writes through a pointer returned by a call, through a struct copy of the unit, or through an alias made by `uintptr_t` arithmetic are invisible to R4d′ (the same blindness as R0524's R4d to a libc call on the whole port).
4. **R4d′'s alias rule sees declarations of the form `T *name = E`.** An alias assigned later (`p = io->mirror;`) is a write position only for the member itself.
5. **The exporter's row is textual** (R9): it pins the destination expression, the order and the assignment sites of the insert case. That the spare is never the held buffer in every path follows from that shape and is shown by the exporter tests (§6, T-M2), not by the check.
6. **R10 reads `main.c`'s text, not its calls at run time**: (f)'s order is the order of statements, and the same for (h); a driver that reached the unit through a function pointer would not be seen (none exists; (a) forbids `g_disk_io` outside `am_disk_io_*(&g_disk_io…` calls).
7. **E-RPO's condition test is textual** on the opening `#if` lines; a guard spelled through a macro would fail it (fail-closed), not pass it. That the Kickstart images do not contain `rpo_disk_drain_cb` is also read at Gate 4 from the built images' symbol tables (no new image).
8. **R11 covers `src/hal` and `tools` only** (minus `tools/research/`): the machine layer's own reads of `generation` (the drive, the machine) are the bus process's and are not rows; the test suites are outside every row.
9. **The research drivers** (`tools/research/run_guest_{hash,host,perf}.c`) are not components and are not rows.
10. **R10 (j) pins the text of the cadence's input, not what the published value is at run time**: that `pub_frame` equals `timing.frame` at every publish step, before any early return, is behaviour — T-U10 and T-DIFF (HEAD reads the live frame, the real phase, /KBRST's rewind included).
11. **The R0524 limits stand** (R-IC-OBS-X): L2 (what a driver's schedule hands a component) stays with each component's ADR; the consumer writing into the record and the bus reading its consumers back are R0526's and R0527's.

### 4.6 The mutation runner and its plan

`releases/R0525_Disk_Image_IO/tests/host/mutate_disk_observation.sh <repo-root>` — the conventions of R0524's runner: a scratch tree (`src/hal`, `src/machine`, `include/aminds`, `tools`, `tests` scripts and the three guard scripts; the repository is never modified; the copy is deleted on exit); **every mutant must fail, with the targeted check's number among the failing lines; the unmutated copy must pass first; an edit whose anchor is not found is an error of the runner, never a pass**; the stripper-failure path prints `[FAIL] (n) the comment stripper produced nothing (<path>) …` for each check number reading that file, so the instrument mutants can require their number. Record: `logs/r0525_disk_observation_mutations.log`. A statement "injected into F" is inserted as the first statement of F's body.

| id | target | edit |
|---|---|---|
| D01 | (10) R4a′ | a member `uint32_t r0525_extra;` added without a tag |
| D02 | (10) R4a′ | the `[host]` tag removed from `retry`'s line |
| D03 | (10) R4a′ | `retry`'s line carries `[both]` |
| D04 | (10) R4a′ | `retry`'s tag changed to `[published]` (a tag moved: the sets differ) |
| D05 | (10) R4a′ | `mirror`'s tag changed to `[host]` |
| D06 | (11) R1 | `am_disk_io_persist` gains `(void)sizeof(am_machine_t);` |
| D07 | (11) R1 extra | `am_disk_io_persist` gains a use of `am_storage_write_sectors` |
| D08 | (11) R4d′ | `am_disk_io_load` gains `(void)io->medium;` |
| D09 | (11) R4d′ | `am_disk_io_persist` gains `(void)io->pub_mark;` |
| D10 | (11) R4d′ write | `am_disk_io_persist` gains `io->mirror[0] = 0u;` |
| D11 | (11) R4d′ write | `am_disk_io_persist` gains `io->pub_seq++;` |
| D12 | (11) R4d′ write | `am_disk_io_persist` gains `memset(io->pub_gen, 0, sizeof io->pub_gen);` |
| D13 | (11) R4d′ write | `am_disk_io_load` gains `io->lent = NULL;` |
| D14 | (11) R4d′ alias | `am_disk_io_persist` gains `uint8_t *r0525_p = io->mirror;` |
| D15 | (11) R4d′ call | `am_disk_io_load` gains `am_disk_io_publish(io);` |
| D16 | (11) R3 | `static int r0525_state;` at file scope in `am_disk_io.c` |
| D17 | (11) R6 | `am_disk_io_stats` gains `(void)am_engine_prof_calls;` |
| D18 | (11) R7 | `static uint32_t r0525_n;` as the first statement of `am_disk_io_stats` |
| D19 | (11) R2 | `am_disk_io_stats` gains `(void)r0525_s->x;` |
| D20 | (11) R4b | a function `static void r0525_extra(void) {}` in no group |
| D21 | (11) R4b | `am_disk_io_stats` renamed: a listed function that does not exist |
| D22 | (11) R4c | `am_disk_io_retry_pending` gains `am_disk_io_t *r0525_alias = (am_disk_io_t *)io;` |
| D23 | (12) R4d′ | `am_disk_io_publish` gains `(void)io->card_gen[0];` |
| D24 | (12) R4d′ | `am_disk_io_insert` gains `io->retry = 0u;` |
| D25 | (12) R4d′ call | `am_disk_io_publish` gains `(void)am_disk_io_persist(io, 0u);` |
| D26 | (12) R4d′ call | `am_disk_io_eject` gains `(void)am_disk_io_load(io, "x", 0u);` |
| D27 | (12) R4c | `am_disk_io_publish` gains `am_disk_io_t *r0525_alias2 = io;` |
| D28 | (13) R10 (b) | `main.c` gains `(void)g_disk_medium.generation;` in a function |
| D29 | (13) R10 (a) | `main.c` gains `(void)g_disk_io.commits;` |
| D30 | (13) R10 (d) | a second `am_storage_write_sectors(` call in `main.c`, outside `ks_card_write` |
| D31 | (13) R10 (d) | `ks_disk_swap` gains a direct `am_storage_load(` call |
| D32 | (13) R10 (e) | `ks_disk_swap` gains `(void)am_machine_disk_eject(m);` |
| D33 | (13) R5 | the insert in `rpo_disk_drain_cb` deleted: E-RPO reported **stale** |
| D34 | (13) R10 (e) | the `!defined(AMINDS_KICKSTART)` removed from the `#if` line at `main.c:368` |
| D35 | (13) R10 (c) | `static am_storage_medium_view_t g_ks_view;` reintroduced |
| D36 | (13) R10 (c) | `static void ks_quiet(void *ctx, am_storage_quiet_t *out) {}` reintroduced |
| D37 | (13) R10 (f) | in `ks_field`, `ks_persist();` moved before `am_disk_io_publish(&g_disk_io);` |
| D38 | (13) R10 (f) | in `ks_field`, a statement after `ks_persist();` |
| D39 | (13) R10 (f) | in `ks_field`, `am_disk_io_publish(&g_disk_io, &g_machine);` becomes `am_disk_io_publish(&g_disk_io, 0);` |
| D40 | (13) R10 (h) | in `ks_disk_swap`, `ks_persist();` moved after `am_disk_io_load(` |
| D41 | (13) R10 (h) | in `ks_disk_swap`, `am_disk_io_reinsert(` deleted |
| D42 | (13) R10 (g) | a second call of `am_disk_io_persist(` in `main.c`, outside `ks_persist` |
| D43 | (13) R10 (g) | a third call of `ks_persist();` |
| D44 | (14) R9 | `load_file(ev->path, s->medium2.bytes, …)` restored (the unfixed form) |
| D45 | (14) R9 | the spare expression replaced by `&s->medium2` |
| D46 | (14) R9 | `(void)am_machine_disk_eject(&s->m);` moved after the insert in the block |
| D47 | (14) R9 | `s->inserted = NULL;` removed from the eject case |
| D48 | (14) R9 | an extra assignment `s->inserted = &s->medium;` in `apply_event` (an unlisted site) |
| D49 | (14) R9 | the power-on `load_file(opt->adf_path, s->medium.bytes, …)` moved after its insert |
| D50 | (14) R9 | a further `load_file(` call into `s->medium2.bytes` |
| D51 | (14) R9 | `s->inserted = spare` removed from the `RX_NEW_MACHINE` branch only |
| D52 | (15) R11 | `main.c` gains `(void)g_machine.drive.medium->generation;` |
| D53 | (15) R11 | `guest.c` gains a second read of `->generation` |
| D54 | (15) R5 | the `->generation` read at `guest.c:1141-1143` replaced by `0u`: E-STATUS-GEN reported **stale** |
| D55 | (15) R11 | `am_disk_io_persist` gains `(void)io->medium->generation;` |
| D56 | (11), (12) instrument | `am_disk_io.c` emptied: the check fails on "the comment stripper produced nothing", it does not pass |
| D57 | (10) instrument | the struct's typedef renamed: "no struct" fails |
| D58 | (13), (15) instrument | `main.c` emptied |
| D59 | (14) instrument | `refexport.c` emptied |
| D60 | (12) R4d′ | `am_disk_io_publish` gains `(void)io->card_img[0];` (a machine function names the new host member) |
| D61 | (13) R10 (j) | `ks_persist` gains `(void)g_machine.timing.frame;` (N1: the O3 regression, the host path reading the machine) |
| D62 | (13) R10 (c) | `static uint32_t g_ks_field_no;` reintroduced (the driver's own count, the rejected cadence input) |

Sixty-two mutants of the check. **Negative controls** (the runner reports them first): **N1** the real tree passes the three scripts and the extended check; **N2** the unmutated scratch copy passes; **N3** comment-only mentions (`/* am_machine_t */` and `/* io->card_gen */` inside host and machine functions, `/* g_machine.timing.frame */` in `ks_persist`, `/* g_disk_io.commits */` and `/* generation */` in `main.c`) still pass; **N4** a read of a published member in a host function (`(void)io->pub_seq;`), a `const` alias (`const uint8_t *r0525_q = io->mirror;`) and a comparison (`io->pub_seq == io->card_seq`) are not writes and pass; **N5** `s->inserted == &s->medium2` in the exporter is a comparison, not an assignment, and passes R9; **N6** one-line function definitions end on their own line (a parser that ran them to a column-0 `}` fails here).

**Gaps in the plan, listed:** R7 is mutated in one function (D18) and R6 in one (D17); no mutant for R2 on a function other than `am_disk_io_stats`; R10 (c)'s identifier list has two mutants (D35, D36) of its nine names; R10 (i)'s counts (`am_disk_io_load(` twice, `am_disk_io_insert(` three times) have no mutant of their own; R10 (j)'s "the definition and the two uses only" is mutated by D62 and not by an extra read; R11's allowance for `am_storage_rpi4.{c,h}` has no mutant; R9's `g_rom` destination has none; R4d′'s alias rule is mutated once (D14) and its `memcpy`/`memmove` forms not at all (D12 is `memset`).

## 5. The guard assertions: five examined, three amended, two verified unedited

Gate 0 (S1.4) listed five assertions that name the disk code. Under A2's design three change and two do not, and this section says which and why. An assertion is amended where it lives (ADR-0068 D8's rule, ADR-0066 R-DN2; R0524's precedent). Nothing else in either script changes; the scripts' header comments take the new wording.

### 5.1 `tools/check_rpi4_boot_image.sh` — the load clause (`:384-396`) — **amended**

**Current.** `NLOADCALL` is the count of `am_storage_load(` in comment-stripped `main.c`; `KSSWAP` is the text from `^static void ks_disk_swap` to `^}`; `NLOAD_SWAP` its count there. It passes only if `NLOADCALL -eq 2 && NLOAD_SWAP -eq 1`. Pass message (`:392`): *"am_storage_load is called from exactly two named places: the boot load and ks_disk_swap (R0479)"*; fail (`:394`): *"main.c calls am_storage_load ${NLOADCALL} time(s), ${NLOAD_SWAP} of them in ks_disk_swap - want 2 and 1"*.

**New.** `NLOADCALL` (count of `am_storage_load(`) must be 1 and `NLOAD_CARD` (its count in the text from `^static int ks_card_load\(` to `^}`) must be 1; **and** `NDIO_LOAD` (count of `am_disk_io_load(` in `main.c`) must be 2 with `NDIO_SWAP` (its count in `KSSWAP`) 1. Pass message: *"the card is read by exactly one call, am_storage_load inside ks_card_load, which the disk unit reaches only through am_disk_io_load, called from exactly two named places: the boot load and ks_disk_swap (R0479, ADR-0068 A2)"*; the fail message names the four counts. The clause keeps its purpose ("a THIRD still fails"): a second route to the card's read, or a third call of the unit's load, fails it. The stale comment `:384-387` takes the new wording.

### 5.2 `tools/check_rpi4_boot_image.sh` — the write clause (`:397-416`) — **amended**

**Current.** `NWB_ALL` (count of `am_storage_writeback(`), `KSWT` (the text from `^static void ks_write_through\(void\)` to `^}`), `NWS_ALL` (count of `am_storage_write_sectors(`), `NWS_WT` (its count in `KSWT`); passes only if `NWB_ALL -eq 0 && NWS_ALL -eq 1 && NWS_WT -eq 1`. Pass (`:412`): *"the card is written from exactly one place: am_storage_write_sectors inside ks_write_through (R0482); the whole-image write-back is unreached"*; fail (`:414`): *"am_storage_writeback appears ${NWB_ALL} time(s) in main.c (want 0); am_storage_write_sectors ${NWS_ALL} time(s), ${NWS_WT} of them in ks_write_through (want 1 and 1)"*. (`ks_write_through` no longer exists, so unamended this clause could not pass.)

**New.** `NWB_ALL -eq 0`; `NWS_ALL -eq 1` with `NWS_CW` (its count in the text from `^static int ks_card_write\(` to `^}`) `-eq 1`; and `NPERSIST` (count of `am_disk_io_persist(`) `-eq 1`. Pass: *"the card is written from exactly one place: am_storage_write_sectors inside ks_card_write, which the disk unit reaches only through am_disk_io_persist, called once, in ks_persist (R0482, ADR-0068 A2); the whole-image write-back is unreached"*; the fail message names the four counts. `NWB_ST` (`:400`, the `ks_on_status` count) is unused today and stays as it is. Overlap stated: §4's R10 (d) and (g) pin the same counts in the observation check; the two scripts answer to different owners (the image's boot check and the structure check) and both are kept.

### 5.3 `tests/check_board_hash.sh` (10) — `:286` — **amended (and tightened)**

**Current.** `N_INS=$(printf '%s\n' "${SL}" | grep -c 'am_machine_disk_insert(m, &g_disk_medium)' || true)   # one per branch of the option`, used as `[ "${N_INS}" -ge 1 ]` in the chain at `:298`.

**New.** `grep -c 'am_disk_io_insert(&g_disk_io, m)'` over `SL` (`ks_storage_load`), required `-eq 2` — one per branch of `#ifdef AMINDS_BOARD_HASH` (`:1832`, `:1841` today). The comment's own claim ("one per branch of the option") is thereby asserted rather than assumed: today's `-ge 1` would pass with one branch's insert deleted (QD8 is that mutation). The pass message is unchanged; the fail message's `insert in the load=${N_INS}` stays.

### 5.4 `tests/check_board_hash.sh` (7) — `:240-246` — **verified unedited**

**Current** (unchanged): `KF` is `ks_field`'s comment-stripped text; `BR` is the lines after `am_disk_select_take(` between `#ifdef AMINDS_BOARD_HASH` and `#else`; `DEFN` is 1 when `ks_disk_swap`'s definition follows an `#ifndef AMINDS_BOARD_HASH`; it passes if `BR` is non-empty, prints (`uart0_puts(`), does not call `ks_disk_swap(`, and `DEFN` is 1. **It passes as it stands under A2**: `ks_disk_swap` keeps its name, signature and `#ifndef AMINDS_BOARD_HASH` guard (`main.c:2440`), and the hash branch of `ks_field` is unchanged (`:2601-2607`). Gate 3 re-runs it unedited; no edit is made.

### 5.5 `tests/check_board_hash.sh` (10) — `:291` — **verified unedited**

**Current** (unchanged): `L_XI=$(lnum "${RUN}" 'am_machine_disk_insert\(&s->m, &s->medium\)')` in `rx_run`, required to precede the models' initialisation and the loop (`:298`). **It passes as it stands under A2**: the fix adds `s->inserted = &s->medium;` after that call and does not change the call's text (§3 item 4). Gate 3 re-runs it unedited.

**Why only three of the five change** is a finding of this Gate, recorded in A2's Consequences: Gate 0 listed the assertions that *name* the disk code; whether each must change depends on the design, and under this one `ks_disk_swap` and the exporter's power-on insert survive with their names and texts.

### 5.6 Nothing else pins this text

`grep -rIn` over `tests tools` for `ks_write_through`, `ks_disk_swap`, `g_disk_shadow`, `g_ks_view`, `ks_quiet`, `g_wt_`, `g_disk_medium`, `ks_sector_differs`, `ks_write_through_arm` finds only `main.c` itself, the two scripts above and `check_component_observation.sh`'s new rows (a sweep, 2026-10-04; `tools/check_r0463_line_spelling.sh` counts spellings in `main.c` that the adapters do not touch and Gate 3 re-runs it). The checks that read `ks_field` for the port (`check_input_integration.sh` (2) `:95-105`, `check_kbd_reset.sh` `:83-92`, `check_pointing_integration.sh` `:109-117`, `check_uart_overrun.sh` `:111-115`, `check_input_boundary.sh` (7) `:272-280`) measure statements before the disk block; **they are expected to pass unedited** [inferred from their text; Gate 3 runs each and records it].

### 5.7 Mutants of the amended assertions

Run by the same runner (§4.6) against the three scripts on the scratch tree; each must fail the named clause.

| id | target | edit |
|---|---|---|
| QD1 | boot_image load clause | a third call of `am_disk_io_load(` in `main.c` |
| QD2 | boot_image load clause | `ks_disk_swap` calls `am_storage_load(` directly |
| QD3 | boot_image load clause | `am_storage_load(` called from a second function |
| QD4 | boot_image write clause | a second `am_storage_write_sectors(` call |
| QD5 | boot_image write clause | `am_storage_write_sectors(` moved out of `ks_card_write` into another function |
| QD6 | boot_image write clause | `am_storage_writeback(` reappears in `ks_on_status` |
| QD7 | boot_image write clause | a second `am_disk_io_persist(` call |
| QD8 | board_hash (10) | `am_disk_io_insert(&g_disk_io, m)` removed from the `#else` branch of `ks_storage_load` |

## 6. The tests (`releases/R0525_Disk_Image_IO/tests/host/`)

New tests go in this release's own directory (CLAUDE.md); older releases' files are reused by inclusion or linking, never edited. **Files:** `test_disk_io.c` (T-U, T-G); `test_disk_io_diff.c`, `ref/ks_disk_head.inc`, `make_disk_io_images.sh` (T-DIFF); `test_refexport_m2.c`, `ref/refexport_head.c` (T-M2); `mutate_disk_observation.sh` (§4.6); `mutate_disk_io.sh` (T-V). CMake registers the three test executables beside `test_input_halves` (`CMakeLists.txt:2292-2297`, `add_test` `:3329`) and in `verify` (`:3753`, `:3988`); the two runners are run by the Gate 4 step and are not part of `verify`.

**Common set-up** (T-U, T-G): the real machine layer (`am_machine_init`, `am_machine_reset`, one machine per case) for insert and eject; a **fake card** (`am_disk_io_card_t`): `write` logs `(first, count, hash of the bytes)` and can be made to fail for a sector range for a number of calls; `load` copies a named synthetic image (patterns, no ROM, no ADF) into `dst` or fails; `now_us` advances by a fixed step per call. The decoder's effect is **played** by writing the medium's `bytes` and `generation` between boundaries (one `generation++` per changed sector, as `decode_run` does, `am_drive.c:454-460`); a pending track at an eject is built **through the drive** where a case says so, as `tests/machine/test_disk_drive.c:1236-1260` builds an open run (the sector vector's words written to a read buffer, DSKLEN armed in the write direction, some words stored; `m->drive.recording == 1`) — an eject, or `am_machine_reset` (`test_disk_drive.c:1267`, whose case ends in the check at `:1271`), then ends the run and decodes it, which the unit must publish.

### T-U — the unit

- **T-U1** — a zeroed unit (I7): `publish` returns; `persist` returns 0 and calls nothing; `load` returns `AM_DISK_IO_ERR_NOT_LENT` and calls nothing; `eject` returns the machine's status (`AM_OK` on an empty drive) and leaves `lent` NULL; `insert` and `reinsert` return `AM_ERROR_INVALID_ARGUMENT`.
- **T-U2** — the lend protocol (I1, I6): after `init`, `lent == medium->bytes`; `load` writes the fake image into exactly that buffer and zeroes `card_gen`; `insert` clears `lent`, seeds, arms; `load` while held returns `NOT_LENT`, calls nothing, writes no byte; `eject` lends and publishes; `reinsert` clears `lent` and changes **no** mirror, `pub_gen`, `pub_mark` or `armed` word; a second `insert` over a held medium returns the machine's refusal with nothing changed.
- **T-U3** — publication: with `generation` unmoved, a live byte edit is **not** noticed (the comparison runs only when `generation` moved: ADR-0059 A2.3 (3)); with it moved, exactly the differing sectors are copied and `pub_gen` bumped for them and `pub_seq` once; **a move with no net change leaves the mirror and `pub_gen` alone, bumps `pub_seq` once all the same** (today's scan runs on any move, `main.c:2336`; C2) and updates `pub_mark`.
- **T-U4** — persistence basics: the runs of to-be-written sectors are written ascending from the mirror; `card_gen` and `card_img` advance only for accepted runs; **a candidate whose bytes equal `card_img` is settled without a device call** and splits a run as a sector not to be written does; the counters and the returned stop are as §1.5 says; a second `persist` writes nothing and returns 0.
- **T-U5** — the reseed (I3): a swap whose load succeeds and whose insert is refused (the drive occupied by a medium put there directly) leaves the drive empty and `lent` set, and **no write follows for 120 fields**, cadence included; a later complete swap re-seeds and writes only what changed after it.
- **T-U6** — mirror isolation (I5): after a publication, flip live bytes without moving `generation`; `persist` hands the card the **published** bytes; after moving `generation` the next `publish` updates them.
- **T-U7** — lent isolation (I2): while lent, overwrite the buffer (a load's effect) and call `publish`: mirror, `pub_gen`, `pub_seq` are unchanged.
- **T-U8** — sizes: `sizeof (am_disk_io_t)` is at most `2 × AM_DISK_MEDIUM_BYTES + 2 × AM_DISK_IO_SECTORS × 4 + 256`; `AM_DISK_IO_SECTORS == 1760`; `AM_DISK_IO_SECTOR_BYTES × AM_DISK_IO_SECTORS == AM_DISK_MEDIUM_BYTES`.

- **T-U10** — the published frame: after `publish(io, m)` with `m->timing.frame = F`, `pub_frame == F` **in every state** — a zeroed unit, an armed held diskette, a lent buffer (nothing else published), and after `eject` on an empty drive (the eject's step); after a `timing.frame` rewind to 0 (as /KBRST's reset does) the next `publish` makes `pub_frame` 0; `persist` takes its cadence from `pub_frame` alone (the test changes `m->timing.frame` without a publish and sees no effect).
- **T-U9** — the card image (I8, C1): after a load `card_img` equals the lent buffer; after an accepted write it equals the mirror over the run; after a refused write it is unchanged; and over a random schedule of commits, restorations (to the card's content, to the window's start), boundaries, failures and swaps, **at every boundary** and for every sector, `pub_gen[s] == card_gen[s]` implies `mirror[s] == card_img[s]` (outside the load-to-insert window).

### T-G — the persistence guarantee, each of G1–G8 against **absolute** expectations (not only against HEAD)

| | what the test does and requires |
|---|---|
| **G1** | with a pending track built through the drive (an open run, `trk_dirty`), 200 field boundaries (publish + persist) write **nothing**; `am_machine_reset` (which ends the run and decodes it, `am_drive.c:657`) is followed by a boundary that writes exactly the decoded sector(s); and a track still open when the schedule stops (no eject, no shutdown) is **not** on the card |
| **G2** | over a 400-field schedule of commits with a healthy card, after every boundary the card's copy of the loaded file equals the medium's bytes; each commit's device write happens in the boundary of the field in which it was played |
| **G3** | a commit with the card failing for its sectors: `failures == 1`, `retry == 1`, the sectors pending; no `card.write` call at any field whose published frame is not a multiple of `AM_DISK_IO_RETRY_FIELDS` (the guest writes nothing in between; the call count is asserted); at each multiple the write is attempted (`failures` +1 while the card still fails); after healing, the next multiple writes, `retry == 0`, card equals medium; the guest writes nothing in between; **a rewind of the machine's frame count to 0 (/KBRST's reset) moves the multiples with it, as today's code does**; **and (C2)** a generation move with no net change (an edit of another sector and its restoration inside one window) at a non-multiple field **is** a scan: the pending run is attempted again at that boundary (`failures` +1 while the card still fails), as today's code does |
| **G4** | (i) a pending track at the swap's eject is decoded, published and written **before** the load (device-call order: the write precedes the load); (ii) with the card failing, `retry_pending` is 1 after the swap's persist, the driver's refusal sequence `reinsert` leaves `drive.medium == medium`, the bytes equal their value at the eject, the mirror untouched, the sectors still pending; a healed cadence field writes them; a following swap succeeds with its write ordered before its load |
| **G5** | a rewrite of identical content moves no `generation` and costs nothing (no publication, no write); an edit and its restoration inside one window moves `generation` twice and publishes nothing (the mirror and `pub_gen` unchanged, no write; **`pub_seq` moves once**, and `pub_mark` advances); **(C1)** a sector whose write failed and which the guest then restores to what the card holds is **settled without a write** at the next scan — no device call for it, `retry` clears if nothing else failed, and a swap requested while the card still fails **proceeds** |
| **G6** | in T-DIFF (the real storage unit over a FAT image): after every schedule, the card image differs from its start **only** within the loaded file's data sectors (their LBAs taken independently of the unit, with R0463's harness `fat_chain`), and every other file on the card is byte-identical |
| **G7** | sectors {5, 6, 7, 20, 21, 1759} committed in one window produce exactly the device writes (5, 3), (20, 2), (1759, 1), ascending; two commits of one sector between boundaries produce one write with the later content; commits at fields F and F+1 produce writes at F then F+1 in that order |
| **G8** | a commit after the last boundary before the schedule stops is **not** on the card (the stated limit); with a card that never recovers, 500 fields later `retry == 1`, `failures` has grown only at the cadence multiples, no other device write occurred, and the counters say so; the open track of G1 is not on the card at the stop |

### T-DIFF — the differential persistence harness against today's code (`test_disk_io_diff.c`)

**What it compares.** HEAD's disk code — the verbatim text of `ks_write_through_arm`, `ks_sector_differs`, `ks_write_through` and `ks_disk_swap` and the declarations they use (`main.c:1595-1629`, `:2299-2417`, `:2441-2515`), extracted at the pinned tree into `ref/ks_disk_head.inc` (its sha256 and the `main.c` blob above recorded in the release notes and computed again by CMake at configure time, `file(SHA256 …)`, as R0524's reference copy is; a copy whose hash differs fails the start-up) — against the **new code, whose driver functions (`ks_persist`, `ks_disk_swap`) are extracted at build time from the tree's `main.c`** with the same `awk` ranges the check scripts use (the build fails if a name is missing), so the harness exercises the board's own sequencing text, not a copy written for it. Both sides are compiled against one **prelude** that supplies what `main.c` supplies: recorders for `uart0_puts` and `ks_sd_error`, a counting `gov_prime`, `g_d8_window_*`, `am_disk_select_set_current`, `kbd_input_disk_select`, a deterministic fake `ks_now_us`, `g_sd.last_error`, `g_ks_bd`/`g_ks_env` over the real storage unit, `AM_KS_FIELD_US`, and `g_machine` for both sides (whose `timing.frame` the harness advances per boundary and rewinds at /KBRST).

**The card.** The **real storage unit** (`am_storage_rpi4.c`, FatFs, `am_sha256.c`) over R0463's file-backed block device and its generated FAT32 images (`releases/R0463_SD_Storage_Path/tests/host/storage_host_harness.h` — `g_bd` with `fail_write_lba`/`fail_read_lba`, `fat_chain`, `mcopy_extract`; `make_storage_images.sh`: `base.img` contiguous, `frag.img` fragmented). **R0463's images carry one ADF (`SYNTH1.ADF`); this release's `make_disk_io_images.sh` copies two further synthetic 901,120-byte files onto copies of both images with `mcopy`** (R0463's generator is not edited). The storage unit holds one loaded-file record, so the two sides run **one after the other** on separate copies of the card image, from the same schedule, and their **traces** are compared.

**The schedule** (seeds 1…400, 3,000 operations per seed, a fixed LCG; one schedule per seed, generated once and replayed on both sides): `commit` (1–22 changed sectors: a single sector, an eleven-sector track, scattered), `rewrite_same`, `edit_and_restore` (two edits of a sector inside one window, net no change; the restoration is to the content at the window's start), `boundary` (**the disk part of one `ks_field`**: the swap block if a request is pending, then HEAD's `ks_write_through()` / the new `am_disk_io_publish(); ks_persist();`), `swap` (a request for one of the other two images), `card_fail` / `card_heal` (`g_bd.fail_write_lba` set to a random LBA of the loaded file / cleared), `load_fail` (`fail_read_lba` on the target image's first cluster for one swap), and `stop` (the power cut: the run ends here). The decoder's effect is played between boundaries as in T-U; the pending-track-at-eject case is covered by the schedule's edits applied before a swap's eject (publish at the eject sees them identically on both sides) and by T-G4 (i) through the real drive.

**What is recorded per boundary, and compared:** (1) the ordered list of device writes `(LBA, count, sha256 of the bytes)` and device reads (loads); (2) the card image of the loaded file's data sectors (hash) and, at the end of each seed, the whole card image; (3) the lines printed (the `[R0479]…` lines and the storage unit's `storage:` lines, with the digits after `stop=` masked); (4) the swap's outcome (refused / load failed / inserted / eject refused), the `drive.medium` pointer and the name passed to `am_disk_select_set_current`; (5) the counters (`commits`, `sectors`, `failures`, `long_stops`, `max`, `first`, `last` stop) and the number of `gov_prime()` calls; (6) at `stop`, the card equals the medium as of the last boundary except for sectors pending.

**Nothing is excluded and nothing is fed** (A2's "What does not change"): the prelude's `g_machine.timing.frame` is advanced by the harness once per boundary and **rewound to 0 by the schedule's /KBRST**, as `am_machine_reset` does, and **both sides read it** (HEAD live, as today; the new side through `publish`) — the real phase, not an equalised one. Everything above is required equal, boundary by boundary, with no carve-out. Revision 1 excluded a corner from the random schedules by construction; Revision 2's schedule **includes** it: an operation `revert_to_card` restores a recently written sector to the content the card holds (the content of the loaded file at the LBA the load recorded, read by the harness independently of the unit), including while the card is failing, and `edit_and_restore` runs while a failed run is pending (the C2 corner: a generation move with no net change). **Gate 3 acceptance obligation (A2.D6): any divergence returns the release to Gate 1 and Gate 2; it is not repaired in code.** **Coverage counters must all be non-zero** or the run is not a pass: card failures; retries that wrote; refused swaps; failed loads; refused inserts; swaps with unpublished edits at the eject; `edit_and_restore`; **restorations to the card's content while a failure is outstanding**; **generation moves with no net change while a failed run is pending**; **partial failures (a call whose first device write was accepted and a later one refused)**; `frag.img` runs split across fragments; stops with sectors pending. It prints them.

**T-DIFF-C — the two corners the review found, constructed** (in `test_disk_io_diff.c`, the same two sides and card; **HEAD's own results are the expectations, and the two sides are required equal**): (1) *the revert corner (C1)*: the card is made to fail the writes of a sector S; the guest commits S (`failures == 1`); the guest restores S to exactly the content the card holds; then at the next retry field, with the card still failing, **both sides attempt nothing** (no device call, `failures` unchanged), a swap requested at that point **proceeds on both** (the eject finds nothing outstanding), and after the card heals neither writes S: the card images are identical. (2) *the retry-trigger corner (C2)*: a run is pending after a failure; the guest edits another sector and restores it inside one window (a generation move with no net change) at a field that is not a cadence multiple: **both sides attempt the pending run at that boundary** (`failures` +1 while the card still fails) and, with the card healed, write it. The test asserts both the absolute expectations and the equality of the two traces.

### T-V — the harness's sensitivity (`mutate_disk_io.sh`, run by the same Gate 4 step; not part of `verify`)

Twenty-one variants. Text edits of `src/hal/am_disk_io.c` (and, for V9–V10, of the extracted driver text) built into scratch copies of `test_disk_io` and `test_disk_io_diff`; **each variant must be killed by at least one test, and the kill table is printed** (an anchor not found is an error of the runner). An unkilled variant is a defect of the tests: they are strengthened until it is killed.

| id | variant | expected to be killed by |
|---|---|---|
| V1 | `persist` hands the card `medium->bytes` instead of `mirror` | T-U6, T-DIFF |
| V2 | `eject` publishes before `am_machine_disk_eject` (the decode misses the mirror) | T-G4 (i), T-DIFF |
| V3 | `card_gen` advanced on a failed write | T-G3, T-DIFF |
| V4 | the retry cadence removed (`retry` never rescans) | T-G3, T-DIFF |
| V5 | `reinsert` re-seeds (zeroes `pub_gen`) | T-U2, T-G4 (ii), T-DIFF |
| V6 | `insert` does not zero `pub_gen` / `load` does not zero `card_gen` | T-U5, T-DIFF |
| V7 | `load` does not check `lent` | T-U2 |
| V8 | `insert` does not clear `lent` / `eject` does not set it | T-U2 |
| V9 | the extracted `ks_disk_swap`: `ks_persist()` and `am_disk_io_eject(` exchanged | T-G4, T-DIFF |
| V10 | the extracted `ks_persist`: `gov_prime()` removed | T-DIFF (counter 5) |
| V11 | `publish` runs while lent | T-U7 |
| V12 | run grouping merges across a gap | T-G7, T-DIFF |
| V13 | `persist` writes the whole image on any pending sector | T-G5, T-G7, T-DIFF |
| V14 | `persist` passes `first_sector + 1` to the card | T-G7, T-DIFF |
| V15 | the long-stop test `>` instead of `>=` | T-DIFF (counters) |
| V16 | `publish` bumps `pub_seq` only on a net change (Revision 1's rule) | T-U3, T-G3 (C2), T-DIFF-C (2), T-DIFF |
| V17 | `persist` writes every candidate, without the comparison against `card_img` (Revision 1's rule) | T-G5 (C1), T-DIFF-C (1), T-DIFF |
| V18 | `load` does not seed `card_img` | T-U9, T-DIFF |
| V19 | `persist` does not copy an accepted run into `card_img` | T-U9, T-DIFF-C (1), T-DIFF |
| V20 | the cadence keyed on a driver count that /KBRST does not rewind (the rejected form) | T-G3 (rewind), T-DIFF |
| V21 | `pub_frame` copied only while a diskette is held and not lent (an early return before the copy) | T-U10, T-DIFF |

*The scratch run of Gate 1 (A2's Evidence) applied seeded variants of its transcription to the model harness: the rules of V16 and V17, the load's seeding of `card_img` (V18), the copy into `card_img` (V19), the cadence on a driver count (V20), the frame published only while held (V21), a re-seeding `reinsert` (V5), a failed write that advances `card_gen` (V3) and a missing cadence (V4) each diverged from HEAD (of 400 seeds: V16 378, V17 374, V18 367, V19 24, V5 397, V3 400, V4 394, V20 398, V21 243). One variant it also tried — an equal-content candidate that is not settled (`card_gen` left behind) — diverged in **no** seed (0 of 400): it is an equivalent mutant (the sector is compared again at every scan and found equal again; no write, no counter, no print follows) and so it is not in the table above, where every variant must be killable.*

### T-M2 — the exporter (`test_refexport_m2.c`, `ref/refexport_head.c`)

`ref/refexport_head.c` is a **verbatim copy of HEAD's `tools/refexport/refexport.c`** (sha256 and blob above, recorded again in the release notes; configure-time hash as for T-DIFF), built as `r0525_refexport_head_new` and `r0525_refexport_head_ref` (the two builds, as `docs/gate0_scratch/m2_experiment.sh` builds its `orig` executables) beside the fixed ones. The ROM and the ADFs are read **in place** through `AMINDS_R0521_ROM` and `AMINDS_R0521_FLOPPY_DIR` (`CMakeLists.txt:2217-2220`), as T7 does (no presence gate: a missing file fails the run check).

- **T-M2a** (both builds; ROM): power-on `--adf State of the Art`, script `10:0 disk insert Wb13_1.adf` and `20:0 disk insert <4,096-byte file>`, 600 fields (X4's `short`): with the **fixed** exporter the second insert is `REFUSED` with the `disk insert: cannot read` log line and the run's F lines equal those of the script with the first insert alone (`one`); with the **head copy** the E lines and the log are identical (the defect is silent) and the F lines **differ** (Kickstart reads the corrupted boot block; the first differing barrier is 59,701 in the new build, X4) — both facts asserted, so the test is shown capable of failing.
- **T-M2b** (both builds; ROM): script `10:0 disk insert Wb13_1.adf`, `20:0 disk insert <a second full synthetic image>` (X3's `two`): fixed and head copy give identical manifests and, in the new build, identical barriers (defect (a) is latent when nothing is pending); and both equal their pre-fix outputs for T7(b)'s script (X1).
- **T-M2c** (machine layer, new-machine build; no ROM): the test `#include`s `tools/refexport/refexport.c` under `RX_NEW_MACHINE` (R0524 includes `am_input_port.c` the same way), initialises `g_state.m` (`am_machine_init`, `am_machine_reset`), inserts `s->medium` as the exporter's power-on insert does (setting `inserted`), builds a **pending track** through the drive as above, and calls `apply_event` with a script insert of a synthetic file B. Requires: `m.drive.medium == &s->medium2`, `s->inserted == &s->medium2`; the pending sector decoded into **`s->medium`** (the outgoing buffer: bytes changed as the vector says, `generation` moved); `s->medium2.bytes` **byte-equal to B** (no decode into it); a third insert (file C) goes to `&s->medium` (ping-pong) with the same properties. The same body built against `ref/refexport_head.c` with `-DM2_EXPECT_DEFECT` asserts the **opposite** of the last two (B's buffer differs from B: the decode landed in it) — the sensitivity of the construction.
- **T-M2d** (new-machine build; machine layer): a refused read (a short file) with `inserted == &s->medium2` returns `-1` and leaves the machine untouched (`drive.medium`, `medium_id`, the inserted buffer's bytes and `s->inserted` equal their prior values); the eject case sets `inserted` NULL, and an insert after it loads into `medium2`.
- **T-M2e**: the log lines of the insert case are byte-identical to the head copy's for T7(b)'s script in both builds.
- **Unedited and passing:** T7(b)'s pins (`test_board_hash.c:261-262`, `:267`), R0520 T8 (`test_hal_boundary.c:254-276`), R0521 T6, R0508's parse tests.

### T-STORAGE and the others

`test_storage_rpi4` (R0463), `test_storage_runs` (R0466), `test_writeback_span` (R0480), `test_write_sectors` (R0482): **unedited and passing** (the storage unit is not edited). The five suites R0524 kept (`test_input_port`, `test_hal_boundary`, `test_exporter_record`, `test_board_hash`, `test_board_method`) and `test_input_halves`: unedited and passing.

## 7. Gate 4 acceptance

All on the committed tree (no `-dirty` in any image's banner), logs under `logs/r0525_*`:

1. **`verify`**: 0 `[FAIL]` lines; the count recorded against R0524's 30,359 PASS lines; the extended check and the three new test executables inside it.
2. **The acceptance set at ε = 0**: `bash releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>` — the F lines identical to golden on State of the Art, Capricorn One and Workbench 1.3, the Oracle's frames and progress verdicts PASS, and the two new-machine runs **identical at every barrier**, all three (R0524's counts were 3,993,600 / 3,744,735 / 1,872,000 barriers). The release **cannot move them** (the acceptance run passes no script, so the exporter's changed insert case is not reached and its power-on insert gains one bookkeeping assignment; `src/machine/` is untouched); they are the milestone's standing constraint, run twice, not the evidence for this change.
3. **Goldens and the exporter's pins unchanged**: `git diff --exit-code -- golden/` clean; T7(b)'s AMBAR2 `3797d441…` and manifest `ef63c0d6…` and the Reference build's `d89a7ae5…` reproduced; R0520 T8, R0521 T6, R0508's tests unedited and passing.
4. **The guard assertions**: `git diff` of `tools/check_rpi4_boot_image.sh` and `tests/check_board_hash.sh` is confined to §5.1–§5.3 and their comments; (7) and the exporter's `L_XI` pass **unedited**; the five port-side checks of §5.6 pass unedited.
5. **The check and its runner**: the extended check passes on the real tree (15 rows); **100 % of the runner's mutants are killed** (D01–D62 and QD1–QD8: 70), its log kept; R0524's runner run unedited against the extended check (76/76); the controls N1–N6 pass.
6. **T-U, T-G, T-DIFF (coverage counters printed, all non-zero), T-DIFF-C, T-M2 pass; T-V's 21 variants all killed** (the kill table kept). **T-DIFF with no divergence and nothing excluded is the Gate 3 acceptance obligation of A2.D6**: a divergence is not a test to fix but a return to Gate 1 and Gate 2.
7. **The storage suites unedited and passing** (§6).
8. **Both board images build clean**: `r0525-bench` (`AMINDS_BOARD_HASH` OFF) and `r0525-hash` (ON); `tools/check_rpi4_boot_image.sh` reports **40 PASS / 0 FAIL** on each; the Kickstart images' symbol tables hold no `rpo_disk_drain_cb` and no `g_rpo_medium` (E-RPO's textual guard read against the binary; no new image).
9. **Cost, host**: the added cost of an empty boundary (`am_disk_io_publish` with nothing moved, plus `ks_persist` returning at its first test) measured with the recipe R0524 used for its port (`releases/R0524_Input_Host_Halves/docs/gate0_scratch/bench_boundary.c`) and reported as a number, not as a pass criterion; the one-commit cost (publish + persist against a fake card) against HEAD's `ks_write_through` over the same fake, as a number; **the two 880 KB copies of a swap** (`card_img`'s seeding at the load, the mirror's at the insert) timed against the arm's byte loop they replace, as numbers.
10. **The sitting** (§8), the only evidence for the SD card, the real write path, the real swap and a real power cycle: **R0525 does not freeze if Part B shows a persistence failure**; Part A is R-0524-BOARD's (A2's Register).

## 8. The sitting (Part A: R-0524-BOARD; Part B: the disk path), at the level of what must be observed

One sitting, two kernels built from one clean commit, one capture each, as R0522's was. **Gate 4's run sheet states, for every precondition below, the gesture that makes it true** (power, grounds and wiring first: *Pico GP0 pin 1 → Pi GPIO15 pin 10; common grounds Pico pin 3, Pi pin 6 and the adapter's ground; the adapter's RX wire on Pi GPIO14 pin 8; the Pico with the normal firmware `build-rp2040/aminds_kbd.uf2` (`b7de1f53…`); the Pi from its own supply, the Pico from the Pi* — quoted from `NEXT_BENCH_SITTING.md` §00000 and Gate 0 S12; the run sheet re-reads them) and the capture command (`stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0525_<part>.txt`).

**Part A — `r0525-hash` (R-0524-BOARD).** Banner `board-hash=on id=<commit>` without `-dirty`; Bubble Bobble as `/aminds/disks/joy.adf` (sha256 `782971fe…`, `medium_id` `19ccdbd06cf7339f`, `releases/R0522_Board_Hash/docs/gate4_board_sitting.md:6-9`); the R0522 step-4 gestures, shorter: at the title press **1**; keyboard off, joystick on, play about one minute; joystick off, keyboard on, **Ctrl + Left-Windows + Right-Windows** (Ctrl-Amiga-Amiga; Menu if there is no right Windows key); press **1** again; joystick on, play about one more minute; stop the capture, power off. **Do not change disk** (the hash image refuses the swap and says so). Observed: `tools/board_compare.sh <capture> <rom> <adf>` prints `PASS over n fields` with **n ≥ 3,000** and the counters `bi`, `in_refused`, `bh_waits`, `bh_drops` as R0522 read them (all 0); the `[BM] medium_id=19ccdbd06cf7339f insert_us=<n>` line is present (the tool checks `medium_id` against `oracle fnv`; `insert_us` now includes the seeding copy, §2, and is recorded, not compared); a `[BK]` before 3,000 fields is its own finding. **A PASS here is R0524's row and is not evidence for the disk path** (Bubble Bobble writes nothing: `gen=0`); the document says so.

**Part B — `r0525-bench`, keyboard only.** *Precondition without which nothing exists:* at least **two ADFs in `/aminds/disks/`** on the card, the first an AmigaDOS diskette the guest can write (gesture: copy the files onto the boot partition, then the kernel as `kernel8.img`). The swap gesture is **Ctrl + Left-Amiga + Left-Alt** (`src/hal/rpi4/am_disk_select.h:18`; on a PC keyboard Ctrl + Left-Windows + Left-Alt, inferred from the Ctrl-Amiga-Amiga mapping) and selects the *next* diskette in the catalogue. The guest write is a Shell `makedir` as in the R0482 and R0484 sittings (`PLATFORM_INPUT_MILESTONE_STATE.md:241-242`). Sequence and what must be observed:

1. Boot diskette 1; the boot lines show `sd: inserted df0 generation=0` (the published mark). `makedir` entry **A**; wait until the status line's `wt_commits` has risen and 5 s have passed. **Observed:** `wt_commits` ≥ 1, `wt_failures=0`. **1b (N2).** `makedir` entry **C** and request the swap **at once**, within about a second of the prompt returning, before the status line has shown a `wt_commits` rise for it: this is the gesture that reaches the **eject-decode** path (A2.D6 G4 (i)) on the board — whether the track is still in the drive's buffer at that moment is the guest's (trackdisk's motor-off delay), so the capture decides: if entry **C** is on the card after the swap (step 3) and `wt_commits` did not rise between the `makedir` and the swap's lines, the eject carried it; if `wt_commits` rose first, the write-through carried it and the step proves that path instead, and says so.
2. Swap to the next diskette. **Observed:** the lines `[R0479] disk change requested: <name>`, `storage: loaded <name> … stop=…us`, `[R0479] inserted: <name>`; no `[R0479] WARNING` and no `load failed`.
3. Swap until diskette 1 is back (it is reloaded **from the card**). **Observed:** `dir` shows entries **A** and **C** — *the write-through before the swap, and (per 1b) the swap's eject-decode, reached the card.* Swap once more to the other diskette: it still boots (the swap wrote nothing into it).
4. On diskette 1 write entry **B**; wait 5 s after the last `wt_commits` change.
5. **Power off, power on with diskette 1.** **Observed:** `dir` shows **A, C and B** — *the guest's writes survive a power cycle.*

**Captured and recorded:** `wt_commits`, `wt_sectors`, `wt_failures` (**0**), `wt_max_stop_us`, `wt_first_stop_us`, `wt_last_stop_us`, `wt_long_stops`, each swap's `stop=`, `ratio`. **Cost is read from these**, not from separate runs: later commits against R0482's 2,677–2,727 µs and the first commit against its 181–333 ms (`PLATFORM_INPUT_MILESTONE_STATE.md:235`; the first commit's cost is the card's), the swap's `stop=` against R0463's 811,242 µs (`releases/R0463_SD_Storage_Path/docs/gate4_board/board_session.md:31`), `[BM]`-class diagnostics not applicable here (the bench image prints no `[BM]`). A change in `ratio` between commits is read against R0460's image-level variance and stated with it (R-DN6 is open). **Failure attribution:** a keyboard that leaves the Pico (`kbd_present`) before the writes is the R0484 sitting's finding, not R0525's; the sitting repeats. **Disclosed limit, with an owner and a trigger:** a card failure has never been exercised on the board (`wt_failures=0` in every recorded sitting), so the retry path, the swap's refusal, the equal-content settling and the partial-failure path are host-tested with injected failures only — **R-IC-DISKBOARD** (A2's Register; owner the *Independent Components* milestone; trigger: the first sitting with `wt_failures>0`).

**If Part A diverges:** R0524 is reopened by a corrective release (A1's Register, R-0524-BOARD); R0525's freeze waits only if the divergence names the disk path. **If the sitting is not held:** R-0524-BOARD stays OPEN and is carried in every summary, never closed by lapse. Length [inferred]: about 8 minutes of play in Part A and about 10 in Part B, two kernel copies and four power cycles.

## 9. Where this specification refines the Gate 0 record and the release document

Each is a decision of this Gate, carried into A2 and the release document, and none changes what the guest observes:

1. **The retry cadence's input is the machine's own `timing.frame`, published** by the machine half's publish step (Gate 0 S6.2 had a count of the unit's own; Gate 1's first form a driver count): a host function must not read the machine (O3), a count of the unit's or the driver's is not rewound by /KBRST and so moves the retry's field, and a count incremented by `publish` would be incremented twice in a swap field. Publishing the machine's count keeps today's cadence exactly.
2. **`armed` is machine-private**: the host half needs no `armed` (an unarmed unit has `card_seq == pub_seq == 0`), so it reads none.
3. **Two machine-facing inserts**, `insert` (a freshly loaded image: seeds) and `reinsert` (the refused swap: same diskette, nothing re-seeded): re-seeding on a refusal would zero `pub_gen` while `card_gen` still holds the persisted values, turning every persisted sector into a pending one.
4. **The swap is four alternating calls plus the refusal branch**, not five: the eject publishes before it lends (a publish that read the buffer while lent would break I2).
5. **Three of the five guard assertions change**, two pass unedited (§5).
6. **No difference from today's behaviour is kept.** Revision 1 had three, found by reading at Gate 1 and by the blind review: a sector restored to the card's content after a failure was written again and could refuse a swap (C1); a generation move with no net change did not retry a pending run (C2); and the retry cadence's phase (a driver count in place of the machine's rewound frame). Revision 2 designs all three away (items 10, 11 and 1) and the Gate 1 scratch run, on the real phase, found **no divergence** from HEAD in the model harness (A2's Evidence); T-DIFF-C pins the first two with HEAD's own results as the expectations.
7. **`[BM] insert_us` includes the seeding copy** in the hash image.
8. **The boot's `sd: inserted df0 generation=` read of the live medium** (`main.c:1853`, not in Gate 0's inventory) is replaced by the published mark.
9. **The ROM-based exporter tests read the files in place without a presence gate**: Gate 0's release document said they would be "gated on the files' presence as R0522's are", which is not true of R0522's tests (they have no gate); the release document is corrected.
10. **The card's image, `card_img`, is a host-owned member (C1).** It is today's shadow under its true name: the host half writes a candidate only if the mirror differs from it, which restores today's predicate exactly (I8) and removes the revert corner and the carve-out from T-DIFF. Cost: +901,120 bytes of `.bss` (+915,200 with the generations), read against R0524's two images and inside the boot check's bounds (A2.D2), and one more 880 KB copy in the swap's stop.
11. **`pub_seq` moves on any move of `generation` (C2)**, as today's scan runs whenever it moves (`main.c:2336`); T-U3, T-G3, T-G5 and V16 are adjusted, G3 and G5 restated in A2.D6 (G3 now also says a failed run is retried at every commit boundary, as today's code does).
12. **`ks_persist`'s cadence input is pinned (N1)**: row (13)'s R10 (j) (the call text `am_disk_io_persist(&g_disk_io)`, no machine object in `ks_persist`, no driver field count) and mutants D61 and D62; and Part B gains the swap straight after a write (N2, §8 step 1b).
13. **The reading of Manifest §15.6 that the lend relies on is stated and put to Francesco (C3, A2.D1, Decision 3)**; the strict reading would replace the lend protocol with a host-owned spare buffer and a copy in the insert.
14. **A scratch differential was run before ratification (C7)**: `docs/gate1_scratch/` (HEAD's functions verbatim, a transcription of §1.5 and §2, a model harness); its result is A2's Evidence and is **not** T-DIFF's; "same device writes at the same boundaries" is a Gate 3 acceptance obligation and a divergence returns the release to Gate 1 and Gate 2.
