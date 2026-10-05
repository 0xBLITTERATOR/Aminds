# R0526 — specification: the line record's lifecycle and copy discipline, Denise's row ring and cursor, the constant table, the check's rules R12–R14 (against ADR-0066 Amendment A1, PROPOSED)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gate 1, **Revision 1 of 2026-10-05**. Tree: HEAD `71beae0b`; `src/`, `include/`, `tools/` and `tests/` are those of R0529's `b0e17550` (`git diff --stat b0e17550 HEAD -- src include tools tests` printed nothing at Gate 1).

The authority is Manifest v2.1 §15.6, §16.3, §17.3, then ADR-0066 with **Amendment A1** (`docs/adr_0066_a1.md`; **this file is a specification against A1 and takes effect only if Francesco ratifies it**), then the Release Document, then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with A1 or the Release Document is a defect of this file. Line references are to the tree above and were opened and read for this document.

**Reference implementation.** `docs/gate0_scratch/p1_prototype.patch` (three files, +64 / −84 lines, `git apply --check` clean at Gate 0) is the Gate 0 scratch implementation. It is evidence for the *semantics*, and X3/X4 proved it byte-identical to HEAD on the three titles. **The final text differs from it in the places below; Gate 4's T-DIFF repeats the identity on the committed tree, which is the evidence the release carries, not the prototype's.**

| # | the final text differs from the prototype | why |
|---|---|---|
| D-1 | `am_denise_ring_pop` is **removed** (the prototype kept it as peek + release) | its body releases at the read: F2's shape for any caller (A1 Alternatives 6); R13 and `check_bus_discipline.sh` (5) are simpler without it; no caller remains (`am_bus.c:1373` was the one) |
| D-2 | a full ring **writes no row and does not advance `ring_w`** (the prototype overwrote the oldest slot and set a flag the bus did not read) | the oldest slot is the one a sink may be reading (A1.D2 (d)); unreachable on the three titles |
| D-3 | the bus **reads the flag** in `bus_den_process` and raises `den_record_overflow` (the prototype set the flag and wired nothing) | A1.D4 (3) |
| D-4 | `am_denise_ring_release` is a **no-op on an empty ring** (the prototype incremented unguarded) | `ring_w − ring_r` must never underflow into a spurious overflow |
| D-5 | `AM_DEN_RING` is asserted a power of two; the table's macros have specific names and are `#undef`ed after use | the 2³² wrap; no generic macro names (`HB_`, `H4_`) left in a 2,400-line unit |
| D-6 | the display-sink header's text (G4), `am_machine_denise_continue`'s `const` pointer, the size figures and the comments that state them, the check's header | the same change's documentation and guards |
| D-7 | a **second replay of an already replayed record** (a caller error): HEAD finds `replayed_hpos` at 226, applies nothing and produces another row; after A1 the cursor was cleared at the first replay's end (as the prototype does, and as the Release Document's P3 says: "consumed at the replay"), so the record is replayed again from its first clock | not a path the machine takes (`bus_den_process` runs once per record: `am_bus.c:1254`, `:1315`) and no test calls `am_denise_replay` twice on one record (Gate 0 S4.4); T-SPSC and T-CONT use distinct records. Stated so that nobody reads the prototype's identity as covering it |

**Not in this release** (Smallest Correct Change, Manifest §6.5): the record's depth or any queue for cores (R-DN4); Paula's open-record read and her own back-edges (R0527); the sink's behaviour, the LED and status reads (R0528); a digest of Denise's output (A1 Alternatives 4); a recovery path for the terminal capacity flag (R-DN-FLAG); any change to a row, a digest, the hash or a timing.

## 1. The data

### 1.1 `include/aminds/am_denise.h`

| item | HEAD | after |
|---|---|---|
| `am_den_record_t` | has `int16_t replayed_hpos;` and `uint16_t replayed_n;` (`am_denise.h:49-50`, with their comments) | both **deleted**. Neither name occurs in `src/` or `include/` afterwards (R12 (d)). `sizeof` stays 6,680 and `offsetof(digest)` 32 (Gate 0 compiler figures; Gate 3 re-reads) |
| `am_den_row_t` | begins `uint8_t valid;` (`:63`) | `valid` **deleted** (3,672 → 3,664 bytes) |
| `am_denise_t` | ends `am_den_row_t ring[AM_DEN_RING]; unsigned ring_w; unsigned ring_r; /* the bus's read index */ uint64_t rows_produced, rows_dropped;` (`:110-113`) | gains, after `rows_dropped`: `uint8_t ring_overflow;` — *sticky, Denise-owned, zeroed by `am_denise_init` only* — and `uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;` — *the TEST-ONLY continuation's cursor; `cont_serial == 0` means none*. `ring_w`: *the number of rows produced, written only by the replay*; `ring_r`: *the number released, written only by `am_denise_ring_release`* (comments say so) |
| `AM_DEN_RING` | `#define AM_DEN_RING 2u` (`:20`) | unchanged, followed by `_Static_assert((AM_DEN_RING & (AM_DEN_RING - 1u)) == 0u, "the free-running ring counters index ring[i % AM_DEN_RING]: a power of two keeps the slot continuous across the 2^32 wrap (ADR-0066 A1.D2)");` |
| the row ring's functions | `int am_denise_ring_pop(am_denise_t *den, am_display_line_t *out);` (`:141`) | **removed**; `int am_denise_ring_peek(const am_denise_t *den, am_display_line_t *out);` — *the oldest undelivered row's borrowed pointers; writes nothing; 0 if none* — and `void am_denise_ring_release(am_denise_t *den);` — *the only writer of `ring_r`; the slot is the sink's until this call; a no-op on an empty ring* |
| consumers' record parameters | `am_denise_replay(am_denise_t *, am_den_record_t *)` and `am_denise_continue(…, am_den_record_t *, unsigned)` (`:134-135`) | `const am_den_record_t *` in both; `am_denise_process_reset_only` already is |

Layout, Gate 0's compiler figures on the prototype (Gate 3 re-reads and asserts the compiler's, never a prediction): `am_denise_t` 15,696 → 15,704; `am_machine_t` 1,485,976 → **1,485,984 (+8)**; `am_den_closed_t` and the FIFO unchanged.

## 2. The functions

### 2.1 `src/machine/am_denise.c`

- **`am_den_record_open`** (`:1970-1976`): the assignment `rec->replayed_hpos = -1; rec->replayed_n = 0u;` is deleted from `:1974` (`rec->digest = 0u;` stays).
- **The table** (`:748-800`, `:819`, `:2036`): the declarations `static uint16_t g_clx_hits_lut[64]; static int g_clx_hits_ready = 0;` (`:756-757`) and `den_collide_build_hits_lut` (`:761-800`) are replaced by `static const uint16_t g_clx_hits_lut[64]` initialised by constant expressions from ADR-0039 D3 step 4 (`0039:204-207`) with the index `(cpf1<<5)|(cpf2<<4)|sp` (`0051:65`): bit 0 = cpf1∧cpf2 (`AM_CHIPSET_CLXDAT_PF1_PF2`); for k = 0..3, `PF1_SP01 << k` if cpf1∧sp_k and `PF2_SP01 << k` if cpf2∧sp_k; the six pair bits `SP01_SP23`, `SP01_SP45`, `SP01_SP67`, `SP23_SP45`, `SP23_SP67`, `SP45_SP67` for the pairs (0,1), (0,2), (0,3), (1,2), (1,3), (2,3) of the four `sp` bits — the builder's text, not retyped values. The helper macros are named `DEN_CLX_BIT`, `DEN_CLX_PAIR`, `DEN_CLX_HITS`, `DEN_CLX_ROW4`, `DEN_CLX_ROW16` and `#undef`ed after the table. `den_collide_rebuild` loses its call at `:819`, `am_denise_reset` its call at `:2036`; the comment at `:748` ("is built once") is rewritten ("is a constant expression").
- **`am_denise_init`** (`:2044-2055`): the loop `for (i = 0u; i < AM_DEN_RING; i++) den->ring[i].valid = 0u;` is deleted (and the then-unused `i`); after `am_denise_reset(den)` it assigns `den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; den->ring_overflow = 0u;` beside `ring_w = 0u; ring_r = 0u; …` (`:2051`). The assignments are explicit although `memset` precedes them, so R13 reads the zero.
- **`den_replay_range(den, const am_den_record_t *rec, unsigned from, unsigned upto, unsigned *cursor_n)`** (`:2099-2142`): the entry index starts at `*cursor_n` instead of `rec->replayed_n`; it ends with `*cursor_n = i;`; the two stores to `rec->` (`:2140-2141`) are deleted. The body is otherwise unchanged (the E-PROF sites included).
- **`am_denise_replay(den, const am_den_record_t *rec)`** (`:2156-2180`): reset-only branch unchanged. Otherwise: `ch = -1, cn = 0`; if `den->cont_serial == rec->serial` then `ch = den->cont_hpos; cn = den->cont_n`; `from = (ch < 0) ? rec->first_hpos : ch + 1` — HEAD's expressions (`:2162`) with the cursor in place of the record's; `if (from <= 226) den_replay_range(den, rec, from, 226, &cn); else { apply entries cn.. with hpos <= 226 }` (HEAD's `:2163-2168`, with `cn` for `rec->replayed_n`); then `den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u;`. **The row:** `if (den->ring_w - den->ring_r >= AM_DEN_RING) { den->rows_dropped++; den->ring_overflow = 1u; }` **else** write the row into `ring[den->ring_w % AM_DEN_RING]` (`units`, `vpos`, `frame`, `serial` and the three `memcpy`s as at `:2172-2175`, minus `valid`) and `den->ring_w++; den->rows_produced++;` (D-2). `den_fold(den, rec->serial); den->replayed_serial = rec->serial;` and `return AM_OK;` as at `:2177-2179` **in both branches**.
- **`am_denise_continue(den, const am_den_record_t *rec, unsigned upto_hpos)`** (`:2182-2195`): `closed` still refuses (`:2185`); `ch, cn` from the cursor if `cont_serial == rec->serial`, else (−1, 0); the range or the apply-up-to-next-clock branch as at `:2186-2193` on `cn`; at the end `den->cont_serial = rec->serial; den->cont_hpos = (int16_t)ch; den->cont_n = (uint16_t)cn;` where `ch` is `upto_hpos` after a range replay and unchanged after the apply branch.
- **`am_denise_process_reset_only`** (`:2197-2201`): after `am_denise_reset(den);` it clears the cursor (`cont_serial = 0u; cont_hpos = -1; cont_n = 0u;`) and sets `replayed_serial` as at `:2200`. *Behaviour-neutral given the serial key (the stale cursor could never match a later record); it is hygiene and says so in a comment.*
- **`am_denise_reset`** (`:2024-2042`) is unchanged except the call removed above; it does **not** assign the cursor, `ring_overflow`, the ring or its counters (their exemption is by name in check (5)(9), §5.2).
- **`am_denise_ring_peek` / `am_denise_ring_release`** replace `am_denise_ring_pop` (`:2218-2229`): `peek(const am_denise_t *den, am_display_line_t *out)`: `if (den == NULL || out == NULL || den->ring_r == den->ring_w) return 0;` points `out` into `ring[den->ring_r % AM_DEN_RING]` as `:2222-2225` does, returns 1, writes nothing. `release(am_denise_t *den)`: `if (den != NULL && den->ring_r != den->ring_w) den->ring_r++;` (D-4).
- **`am_denise_last_row`** (`:2231-2239`, TEST ONLY) is unchanged (it reads `ring_w` and the slot).

### 2.2 `src/machine/am_bus.c`

- **`bus_den_process(am_bus_t *bus, const am_den_record_t *rec)`** (`:1206-1210`; the `const` is new): HEAD's two statements, then **the one read of Denise's flag**: `if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;   /* A1.D4: the one read site; the R-DN1 pattern */`. On the host schedule it is called at the line's close and at a machine reset's begin (both through `bus_den_hand_over`, `:1254`); on the deferred schedule from `am_bus_den_wait` (`:1315`), where it is raised after Paula's own check of her flag (`:1314`) and surfaces at the next step.
- **`am_bus_deliver_rows`** (`:1369-1383`) becomes:

```c
void am_bus_deliver_rows(am_bus_t *bus)
{
    am_display_line_t line;
    if (bus == NULL || bus->denise == NULL) return;
    while (am_denise_ring_peek(bus->denise, &line)) {
        int deliver = (line.units != 0u && bus->display != NULL);   /* the Reference hook's guard: no row, no on_frame */
        bus->den_rows_delivered++;
        if (deliver && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);
        am_denise_ring_release(bus->denise);   /* the slot is the sink's for the call only; released before on_frame */
        if (deliver && bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {
            bus->display->on_frame(bus->display->ctx);
        }
    }
}
```

  (the prototype's text, `p1_prototype.patch`; HEAD's `if (line.units == 0u) continue;` and nested `if (bus->display != NULL)` are the same predicate). `bus_den_open` (`:1212-1237`) is **not edited**: its two guards are A1.D3's instances and R14 (b) pins them.

### 2.3 Other files

- `src/machine/am_machine.c:1392`: `am_den_record_t *rec;` in `am_machine_denise_continue` becomes `const am_den_record_t *rec;` (the call passes it to a `const` parameter).
- `include/aminds/am_display_sink.h:50-54`: the comment's text, §4.
- Size figures: §5.1.
- `CMakeLists.txt`: the release's tests, §7, registered beside R0529's (`CMakeLists.txt:2346-2394`), and their `verify` entries beside R0529's (`:3915-3921`).

## 3. What each guard of the old text becomes — a note on `replayed_serial`

`replayed_serial` is written (`am_denise.c:2052`, `:2178`, `:2200`) and read by no code. It is **not** changed here and **not** read by the bus: the slot-return predicate's Denise half is the bus's own pending count (A1.D3). It is the counter *Components on Cores* would read (R-DN4).

## 4. The documentation changes

**G4 — the display-sink header (A1.D7).** `include/aminds/am_display_sink.h:50-54`: the comment *"One completed scan line. `line` and every pointer inside it are BORROWED under convention C-DN8: valid only until the machine's next line boundary. A sink that keeps them must COPY inside this call."* becomes: *"One completed scan line. `line` and every pointer inside it are BORROWED: valid only for the duration of this call (ADR-0066 D3, ADR-0037 D5 and C3 as amended; the slot is released when the call returns). A sink that keeps them must COPY inside this call. (The Frozen Reference's accessor keeps ADR-0037 C-DN8's one-line-time contract.)"* — comment only (G4; A1.D7).

**The size figures** and the comments that state them are in §5.1; **the check's header** in §6.5; **`am_denise.h`'s member comments** in §1.1.

## 5. The guard assertions that change

**The rule (R-DN2, `0066:230`; CLAUDE.md, *Where things live*):** frozen release tests are never edited — they are retargeted or replaced; shared suites under `tests/` are amended where their assertions live; amending an older release's assertion because a ratified rule changed is the one thing that still belongs where the assertion lives. Everything below is the second or third kind and **says so**.

### 5.1 The size figures (shared suite and driver, amended where they live)

| where | current | after |
|---|---|---|
| `src/hal/rpi4/main.c:212` | `_Static_assert(sizeof(am_machine_t) == 1485976u,` | `== 1485984u,`; the comment block above gains *"R0526 (ADR-0066 A1, Gate 3) moved it to 1,485,984 (+8): am_denise_t gains the continuation's cursor and the ring's overflow flag and the row ring loses `valid` (15,696 -> 15,704, +8); am_den_record_t loses the cursor (size unchanged); predicted from the compiler's figures for the Gate 0 prototype, re-measured at Gate 3"* after the R0521 paragraph (`:206`) |
| `src/hal/rpi4/mmu.h:22` | *"am_machine_t is 1,485,976 bytes since R0521 (ADR-0069: the medium's identity in am_drive_t and the field counter in am_bus_t, +16) - it was 1,485,960 bytes since R0520"* | *"am_machine_t is 1,485,984 bytes since R0526 (ADR-0066 A1: Denise's cursor and ring flag, +8) - it was 1,485,976 bytes since R0521 (…the sentence continues as it stands)"* |
| `tests/machine/test_disk_drive.c:1405-1406` | `CHECK(sizeof(am_machine_t) == 1485976u,` / `"*** sizeof(am_machine_t) is 1,485,976 - the compiler's figure, "` | `1485984u` and `1,485,984`; one sentence appended to the message's history |
| `tests/machine/test_disk_drive.c:1417` | `CHECK(sizeof(am_drive_t) == 12848u && sizeof(am_machine_t) == 1485976u,   /* R0521: was 12,840 and 1,485,960 (…) */` | `… == 1485984u,   /* R0526: was 1,485,976 (R0521: …) */` |

The disk-block offsets asserted in `main.c` are `am_chipset_t`'s and `am_drive_t`'s and do not move (Gate 0 S10). No other assertion pins `am_machine_t`, `am_denise_t`, `am_den_row_t` or `am_den_record_t` (grep for `1485976`, `offsetof(am_machine_t|am_denise_t`, `sizeof(am_denise_t|am_den_row_t|am_den_record_t)` over `src include tests tools releases/R05*/tests`: the assertions are the three above, `main.c:212` and `test_disk_drive.c:1405` and `:1417`; the figure is also stated in comments at `main.c:206`, `mmu.h:22` and in the message at `test_disk_drive.c:1406`).

### 5.2 `tests/check_denise_process_structure.sh` (shared, amended where it lives)

- **(5)(9), `:142`.** Current: `except=' initialized ring ring_w ring_r rows_produced rows_dropped replayed_serial clx_cpf_lut clx_sp_lut '`. New: `except=' initialized ring ring_w ring_r rows_produced rows_dropped ring_overflow cont_serial cont_hpos cont_n replayed_serial clx_cpf_lut clx_sp_lut '`. The comment above it (`:137-141`) gains: the cursor and the overflow flag are outside the reset's reach by A1.D1 (b), A1.D2 (d). The PASS text (`:150`) says "…the row ring, its indices and overflow flag, the row counters, the continuation's cursor, initialized and replayed_serial; …". The check's mechanism (a field is excepted by name or must have its reset line) is unchanged; **it cannot forbid a reset line for an excepted field** (A1 §D8 (vi)).
- **(7), `:169`.** Current: `grep -qE 'int am_denise_ring_pop\(' "$DENH" || ok7=0`. New: `grep -qE 'int am_denise_ring_peek\(' "$DENH" || ok7=0` and `grep -qE 'void am_denise_ring_release\(' "$DENH" || ok7=0` and `grep -qE 'am_denise_ring_pop' "$DENH" && ok7=0` (the pop is gone). The PASS and FAIL texts (`:175`, `:177`) and the file's header (`:21-22`: "the ring's reader") name the two functions.

### 5.3 `tests/check_bus_discipline.sh` check (5) (shared, amended where it lives)

Current (`:272-296`): the licensed caller list for `am_denise_ring_pop(` is `src/machine/` from `am_bus.c` alone (`pop_tus`), PASS text (a multi-line `echo`) saying the ring's consuming reader `am_denise_ring_pop` is called in `src/machine/` from `am_bus.c` alone. New: `am_denise_ring_peek(` and `am_denise_ring_release(` each called in `src/machine/` from `am_bus.c` alone (`peek_ring_tus`, `release_tus`, both `" am_bus.c"`), `am_denise_ring_pop` called nowhere in `src/machine/` outside its absence (`pop_tus` empty; the definition is gone), `am_bus_deliver_rows(` from `am_bus.c` and `am_machine.c` alone and `am_denise_last_row(` only inside `am_machine_last_row` unchanged; the header comment (`:270-282`) and both messages say so. Order inside `am_bus_deliver_rows` is **not** this check's: it is R14 (a).

### 5.4 One older release's frozen runner — amended where it lives, because a ratified rule changed

`releases/R0524_Input_Host_Halves/tests/host/mutate_component_observation.sh` mutant **M22** (`:160`): `fresh; perl_edit "${DEN}" 's/\bg_clx_hits_ready\b/g_clx_r0524_ready/g or die'; M "M22 (7) R5: g_clx_hits_ready renamed everywhere: F4 stale" 7`. Its premise — that `g_clx_hits_ready` exists in `am_denise.c` and that row (7) lists exception F4 — is removed by A1.D5 once ratified; run on the R0526 tree the runner stops at M22 with `ERROR (runner, not a pass)` (the anchor is not found). **Amendment, where the assertion lives:** M22's line is replaced by a comment *"M22 retired by ADR-0066 A1 (R0526): the exception F4 no longer exists; the stale-exception rule R5 is exercised for E-PROF by M43"*; the three places that hard-code the count — the header's `M01-M59` (`:7`) and the `echo "--- M01-M59 …"` (`:136`), and the final test `[ "${TOTAL}" -eq 59 ]` with its two messages (`:251-255`: *"ALL KILLED (59 + 17 = 76)"*, *"…(or the mutant count is not 59 + 17)"*) — become 58 and 75; **numbers are not reused or shifted** (M23 stays M23). R0524's specification (`specs/input_halves.md:248`, the M22 row) and its logs are frozen history and are not edited. **Every other mutant of that runner keeps its anchor** (Gate 1 swept `${DEN}` and `${PAU}` anchors: M23 `after_first_include`, M36–M37 and M42, M44, M51 inject into `den_load_words`, M43 deletes the `am_engine_prof_quiet_clocks +=` statement, all unchanged by §2). `releases/R0525_Disk_Image_IO/tests/host/mutate_disk_observation.sh` and `releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh` name no Denise, Paula or bus file (grep: 0) and run **unedited** (R0529's precedent: `logs/r0529_r0524_mutations_unedited.log`); Gate 4 runs all three runners and records the result.

## 6. `tests/check_component_observation.sh`

The script is amended where it lives. **Parsing basis: the script's own machinery** (`slurp`, `strip_all`, `drop_pp`, `parse_tu`, `classify`: comments neutered, preprocessor lines dropped, statements at brace depth 0, a function's `sig` and `body`, `check_component_observation.sh:161-281`; `load` and `funcs`, `:390-407`). New text rules use the comment-stripped, preprocessor-free text unless stated; E-PROF's expiry uses the comment-stripped text *with* preprocessor lines (a second loader, `load_pp`), because the facts it asserts are preprocessor facts.

### 6.1 Rows

| row | what | rules |
|---|---|---|
| **(7)** Denise and her hand-off (prior art, extended) | `src/machine/am_denise.c`; and for R13 (h)–(i) and R14, `src/machine/am_bus.c` and `src/machine/am_machine.c`; and for the E-PROF expiry the files of §6.4 | R1, R2, R3, R5, R6, R7 as today **with F4 removed** (the allowed non-`const` file-scope objects are now the empty set; the table is `const`); **R12** over `am_denise.c`; **R13** (a)–(i); **R14** (a)–(b); the **E-PROF expiry** (a)–(d) |
| **(8)** Paula's output (prior art) | `src/machine/am_paula.c` | R1, R2, R3, R6, R7 as today; **R12** over `am_paula.c` |

R12 runs in row (8) as well because the record is shared and the six writers are in two files; the Release Document names row (7) and R12–R14 ("row (7) loses F4 (its own staleness rule forces it), gains R12–R14, names the merge, restates E-PROF", "What this release will do", item 4) — the row (8) addition is declared here, and the merge is named in row (7)'s PASS text (the writers of the accumulators are pinned by `check_denise_process_structure.sh` (14), which this release does not change). Row numbers (1)–(6), (9)–(16) are untouched; `verify` is unchanged except for the new tests.

### 6.2 Rules

**R12 — the record is `const` to its consumers.** Applies to a unit's functions (`funcs`). *Parameter census:* for every function, take `sig`, the text between the first `(` after the function's name and the last `)`, split at top-level commas; a parameter **has a record** if it contains the word `am_den_record_t`; it is **const** if the word `const` occurs before that word within the parameter. W (the writers, by name): in `am_denise.c` — `am_den_record_open`, `am_den_record_append`, `am_den_record_close`; in `am_paula.c` — `am_pa_record_append`, `am_pa_record_close`, `am_paula_test_append`. (a) every function with a record parameter that is **not** in W has it const. (b) every member of W **exists** in its file and its record parameter is **not** const (a stale list fails, reported as STALE, with the instruction to remove the entry). (c) outside W's bodies, no cast to a non-const record pointer — the regex `\(\s*(?:struct\s+)?am_den_record(?:_t)?\s*\*\s*\)` — and no `memset`/`memcpy`/`memmove` whose first argument begins with `rec`, `&rec`, `(void *)rec`, `(uint8_t *)rec` or `(char *)rec` (after optional whitespace). (d) the identifiers `replayed_n` and `replayed_hpos` occur nowhere in `src/machine/*.c`, `src/hal/**/*.c`, `include/aminds/*.h` (code, comments stripped; F3's regression pin). **Closes R-IC-OBS-X (b) for the consumers' units.**

**R13 — the ring's words have one writer each, and the bus's one read.**
*Assignment* of a member `M` means: the member name preceded by `->` or `.` and followed by optional `[…]` subscripts and an assignment operator (`=` not part of `==`, `<=`, `>=`, `!=`; `++`; `--`; a compound `op=`), or preceded by `++` / `--`. *Occurrence* means the identifier with a word boundary (so `paula_ring_r` is not `ring_r`).
In `am_denise.c`: (a) `ring_w` is assigned exactly once in `am_denise_replay` (the `++`) and once in `am_denise_init` (`= 0u`), nowhere else, and occurs only in `am_denise_init`, `am_denise_replay`, `am_denise_ring_peek`, `am_denise_ring_release`, `am_denise_last_row`; (b) `ring_r` is assigned exactly once in `am_denise_ring_release` and once in `am_denise_init`, and occurs only in those two, `am_denise_replay` and `am_denise_ring_peek`; (c) the identifier `valid` occurs nowhere in `am_denise.c` or in `am_denise.h`'s `am_den_row_t`; (d) `am_denise_ring_peek`'s first parameter is `const am_denise_t *`; (e) in `am_denise_replay`, `ring_r` occurs exactly once, inside an `if (` condition that also contains `ring_w` and `AM_DEN_RING` (the guard); (f) `ring_overflow` is assigned exactly once in `am_denise_replay` (`= 1u`) and once in `am_denise_init` (`= 0u`), nowhere else, and occurs in no other function; (g) `cont_serial`, `cont_hpos` and `cont_n` are assigned only in `am_denise_init`, `am_denise_replay`, `am_denise_continue`, `am_denise_process_reset_only` and occur in no other function.
In `am_bus.c` and `am_machine.c` (together): (h) every occurrence of `ring_overflow` has an immediate receiver (`X->ring_overflow` or `X.ring_overflow`) whose identifier is `paula` or `denise`; the `denise` ones number **exactly one** and are in `bus_den_process` (an alias — `d->ring_overflow` — fails: receivers are not guessed); (i) the identifiers `ring_w`, `ring_r`, `cont_serial`, `cont_hpos`, `cont_n` and `valid` do not occur (Denise's counters are reached only through her functions). **R13 restates R-IC-OBS-X (c) for Denise.**

**R14 — the bus's side of the hand-off.** (a) In `am_bus_deliver_rows` (`am_bus.c`), the call tokens `am_denise_ring_peek(`, `on_line(`, `am_denise_ring_release(`, `on_frame(` each occur exactly once in the function's body and in this source order (an ordered-occurrence rule like R10's); no other function **body** of `am_bus.c`, `am_machine.c` or `am_denise.c` contains `am_denise_ring_release(` or `am_denise_ring_peek(` (`am_denise.c` defines them; a definition's own signature is not a body). (b) In `bus_den_open` (`am_bus.c`) each of the two slot-return guards occurs exactly once, with whitespace collapsed: `bus->den_n_pending != 0u && next == bus->den_pending` and `bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u`, each as the whole condition of an `if (` whose `{…}` block (found by brace balance) contains `bus->chipset->den_record_overflow = 1u` and `return;`. **R14 (a) is the only mechanical guard of the release order on one core; (b) pins A1.D3's two instances so that removing one fails.**

**E-PROF's structural expiry** (under R5): (a) in `include/aminds/am_engine_profile.h` (raw text), between the `#else` of the `#ifdef AM_ENGINE_PROFILE` that opens the profile declarations and its closing `#endif`, `AM_ENGINE_PROF_BEGIN(id, cls_expr)` and `AM_ENGINE_PROF_END(id)` are each `#define`d with an empty replacement (regex `^\s*#\s*define\s+AM_ENGINE_PROF_BEGIN\s*\(\s*id\s*,\s*cls_expr\s*\)\s*$` and the END analogue); (b) in `am_denise.c` (raw text), the statement `am_engine_prof_quiet_clocks +=` is enclosed by `#ifdef AM_ENGINE_PROFILE` and the next `#endif` (the nearest preceding directive and the nearest following directive); (c) the text `am_engine_profile.c` occurs, among the `CMakeLists.txt` and `*.cmake` files under `src/` and `tools/` and the root `CMakeLists.txt` **when present**, only in `src/hal/rpi4/CMakeLists.txt`, in a statement whose nearest preceding column-0 `if(`/`else(`/`endif(` line is `if(AMINDS_ENGINE_PROFILE)`; (d) the word `AM_ENGINE_PROFILE` (word boundary, so not the option's `AMINDS_ENGINE_PROFILE`) occurs as a definition (`add_compile_definitions`, `target_compile_definitions`, `-D`) only in that file, inside that block. **The root `CMakeLists.txt` is read when present**: the three mutation runners' scratch trees do not copy it, and R0529 ran R0524's and R0525's runners unedited against its extended check; the real tree always has it, and R0526's own runner copies it (control JN5). If any of (a)–(d) fails the exception is reported **expired**, and the check fails. E-PROF's listed sites (R6's `want` table) are unchanged.

### 6.3 The merge, named

Row (7)'s PASS text names `am_denise_take_merge` as the one function outside the replay that writes Denise's collision accumulators, ordered by the barrier (ADR-0066 D4; `am_machine.c:302`); the writers themselves stay pinned by `check_denise_process_structure.sh` (14).

### 6.4 The files row (7) reads

`src/machine/am_denise.c`, `src/machine/am_bus.c`, `src/machine/am_machine.c`, `include/aminds/am_denise.h`, `include/aminds/am_engine_profile.h`, `src/hal/rpi4/CMakeLists.txt`, every `CMakeLists.txt` and `*.cmake` under `src/` and `tools/`, and the root `CMakeLists.txt` if present. A file that cannot be read **fails** the row, with its number (the stripper rule of the script: a stripper that produces nothing fails the check that reads that file).

### 6.5 The header, and what is not enforced

The script's header comment is rewritten: row (7) and (8) lines; R12–R14 and the expiry in the RULES block; the named exceptions list loses F4; the "WHAT IT DOES NOT ENFORCE" list is **re-lettered to the register's** (it enumerates (c) "the consumer writing into the record … and the bus reading its consumers back", which are the register's (b) and (c)) and gains the register's new (i). Stated plainly, as A1.D8 does: the check reads names, groups, write positions and the **textual** order of statements; it does **not** see (i) a store into a closed record by the producer outside `am_denise.c`/`am_paula.c` (Gate 1's sweep: the one direct store in `am_bus.c`, `:1357`, before the close; `am_bus_den_defer`'s copy of the *open* record, `:1295-1297`), (ii) that `release` follows a successful `peek`, (iii) execution order against source order (a `continue`, `goto` or early return between the calls passes R14), (iv) a sink's retention of a borrowed pointer, (v) memory ordering across cores, (vi) the cursor's exemption from `am_denise_reset` and its clearing at reset-only processing, which are behaviour-neutral given the serial key (equivalent mutants JT10, JT11), (vii) that the ring's capacity flag is read at the right *time* (the clock of the close) — T-FULL's.

### 6.6 Mutants of the check, and controls

The runner is `releases/R0526_Denise_Record/tests/host/mutate_denise_record.sh <repo-root>`, **built on R0524's runner's pattern** (a scratch tree: `src/hal`, `src/machine`, `include/aminds`, `tools/refexport`, the root `CMakeLists.txt` and the scripts copied; one edit at a time; an anchor not found or not unique is a runner **ERROR, never a pass**; the repository is never modified; the unmutated copy must pass FIRST; every mutant must be KILLED **with the targeted row's number among the failing lines**). It re-implements the small helper functions (`fresh`, `edit`, `inject`, `perl_edit`) in its own file: R0524's runner is a script and not a library, and new tests live in the new release's directory.

**J — 41 mutants of `check_component_observation.sh`: J01–J39 and JE1, JE2** (each must fail the named row):

| # | edit (to the scratch tree) | row, rule |
|---|---|---|
| J01 | `am_denise_replay`'s record parameter loses `const` | (7) R12 (a) |
| J02 | `am_denise_continue`'s loses `const` | (7) R12 (a) |
| J03 | `den_replay_range`'s loses `const` | (7) R12 (a) |
| J04 | `den_apply_entry`'s loses `const` | (7) R12 (a) |
| J05 | `am_denise_process_reset_only`'s loses `const` | (7) R12 (a) |
| J06 | `am_den_record_close` made `const` (a listed writer without a writable record) | (7) R12 (b) |
| J07 | `am_den_record_open` renamed (the list's entry has no function) | (7) R12 (b) |
| J08 | `(am_den_record_t *)rec` cast inserted in `den_apply_entry` | (7) R12 (c) |
| J09 | `memset(&rec->digest, 0, 8);` inserted in `am_denise_replay` | (7) R12 (c) |
| J10 | a new function `static void den_x(am_den_record_t *rec) { (void)rec; }` in `am_denise.c` | (7) R12 (a) |
| J11 | the member `replayed_n` reintroduced in `am_den_record_t` | (7) R12 (d) |
| J12 | `am_paula_process`'s loses `const` | (8) R12 (a) |
| J13 | `am_pa_record_close` made `const` | (8) R12 (b) |
| J14 | `memset(rec, 0, 1);` inserted in `am_paula_process` | (8) R12 (c) |
| J15 | a new non-const record function in `am_paula.c` | (8) R12 (a) |
| J16 | `am_paula_test_append` deleted | (8) R12 (b) |
| J17 | a file-scope `static int r0526_second;` added to `am_denise.c` | (7) R3 |
| J18 | `const` removed from `g_clx_hits_lut` | (7) R3 |
| J19 | a function-local `static int r0526_ready;` added to `den_collide_rebuild` | (7) R7 |
| J20 | `ring_w++` added to `am_denise_ring_release` | (7) R13 (a) |
| J21 | `den->ring_r++;` added to `am_denise_replay` | (7) R13 (b) |
| J22 | `row->valid = 0u;` added to `am_denise_ring_release` (and the member to the struct) | (7) R13 (c) |
| J23 | `am_denise_ring_peek`'s `den` loses `const` | (7) R13 (d) |
| J24 | a second `den->ring_r` read added to `am_denise_replay` | (7) R13 (e) |
| J25 | `den->ring_overflow = 1u;` added to `am_denise_ring_release` | (7) R13 (f) |
| J26 | `den->cont_n = 0u;` added to `den_fold` | (7) R13 (g) |
| J27 | `bus_den_process` no longer reads the flag; `am_bus_deliver_rows` does | (7) R13 (h) |
| J28 | `am_machine_step` reads `machine->denise.ring_overflow` as well | (7) R13 (h) |
| J29 | the flag read through an alias (`am_denise_t *d = bus->denise; … d->ring_overflow`) in `bus_den_process` | (7) R13 (h) |
| J30 | `bus->denise->ring_w` named in `am_bus.c` | (7) R13 (i) |
| J31 | `am_denise_ring_release` called before `on_line` | (7) R14 (a) |
| J32 | `am_denise_ring_release` called after `on_frame` | (7) R14 (a) |
| J33 | a second `am_denise_ring_release` call in `am_bus_deliver_rows` | (7) R14 (a) |
| J34 | `am_denise_ring_peek` called after `on_line` (an extra call before it kept) | (7) R14 (a) |
| J35 | Denise's slot guard deleted from `bus_den_open` | (7) R14 (b) |
| J36 | Paula's slot guard deleted from `bus_den_open` | (7) R14 (b) |
| J37 | the guard's block no longer raises `den_record_overflow` | (7) R14 (b) |
| J38 | `#ifdef AM_ENGINE_PROFILE` / `#endif` around the `am_engine_prof_quiet_clocks +=` statement deleted | (7) E-PROF (b) |
| J39 | the header's `AM_ENGINE_PROF_BEGIN` made non-empty in the non-profile branch | (7) E-PROF (a) |

**JE1** — `am_engine_profile.c` added to a `target_sources` outside the option's block in `src/hal/rpi4/CMakeLists.txt` → (7) E-PROF (c). **JE2** — `add_compile_definitions(AM_ENGINE_PROFILE)` added to the root `CMakeLists.txt` → (7) E-PROF (d). (The table has 39 + 2 = 41 rows.)

**Controls:** **JN1** the real tree passes the check; **JN2** the unmutated scratch copy passes; **JN3** comment-only mentions pass (`am_denise_ring_release(` inside a comment before `on_line(`; `replayed_n`, `valid` and `ring_overflow` in comments); **JN4** legitimate edits pass (a second *const* record function in `am_denise.c`; a renamed local; whitespace inside the guard conditions of `bus_den_open`, which R14 (b) collapses); **JN5** the check run on a scratch tree **without** the root `CMakeLists.txt` passes.

**JQ — 8 mutants of the amended assertions:** **JQ1** `ring_overflow` removed from check (5)(9)'s `except` list (a field without a reset line) → (5)(9) fails; **JQ2** `cont_serial` removed → (5)(9); **JQ3** the `am_denise_ring_release` declaration removed from `am_denise.h` → (7) of `check_denise_process_structure.sh`; **JQ4** the `am_denise_ring_peek` declaration removed → (7); **JQ5** `am_denise_ring_release(` called in `am_machine.c` → `check_bus_discipline.sh` (5); **JQ6** `am_denise_ring_peek(` called in `am_machine.c` → (5); **JQ7** a call to `am_denise_ring_pop(` reintroduced in `am_bus.c` → (5); **JQ8** a member added to `am_denise_t` → `main.c:212`'s `_Static_assert` and `test_disk_drive.c:1405` fail (a build-time and a run-time kill).

**Gate 4 states "all the runner's mutants killed" (R0524's review, C5, warned that a percentage of a list measures only the list) as exactly this:** the 41 + 8 listed, nothing more. What the runner cannot kill is §6.5's list.

## 7. The tests (`releases/R0526_Denise_Record/tests/host/`)

New tests live **in this directory** and are never appended to another release's file. Another release's scenario is reused by *including a header or by re-implementing it here*, not by including a file that defines `main` (R0518's `denise_scenario.c` and `test_denise_process.c` do): the programmes below are re-implemented from R0518's T5 (`test_denise_process.c:136-157`: a Copper list writing COLOR00/01, sprites 0 and 2 armed, one bitplane, a `RESET` instruction at barrier 300) and `nasty` scenario, with the setup of `setup()` (`test_denise_process.c:102-113`: no ROM; `BRA.S *` at `$0F00`).

| test | file | what it asserts | in `verify`? |
|---|---|---|---|
| **T-IMM** | `test_denise_record_machine.c` | on the **deferred schedule** (`am_bus_den_defer`, pools of 64 and of 8 as R0518's and R0519's T5 use, `test_denise_process.c:144`, `test_paula_output.c:213`, `:363`): at every step boundary each newly closed record is snapshotted — the bytes of `[0, offsetof(am_den_record_t, e))`, of `e[0..n)`, `words[0..n_words)` and `pa[0..pa_n)` — **before** either consumer has passed it (the replay is held to the wait; Paula processes at the wait); `am_bus_den_wait(&m.bus, den_serial − 1)` runs both consumers; after it, every snapshotted record still in the pool is **byte-equal** to its snapshot. The header region is taken by `offsetof`, so the same test compiled against HEAD includes `replayed_n`/`replayed_hpos`: **control C-IMM: against HEAD (built from `git archive b0e17550` with `-DR0526_AGAINST_HEAD`, which compiles T-IMM and T-SLOT only — the other tests name members HEAD does not have) it must FAIL on those bytes** — F3 demonstrated, the test's power. Also: the TEST-ONLY continuation on the *open* record (`am_machine_denise_continue`) writes nothing — the open record's defined region is equal before and after the call. **Stated limit:** on the host schedule the replay runs inside the closing clock, so a snapshot before it cannot be taken; the function that runs there is the same `am_denise_replay`, and its record is `const` (R12) | yes |
| **T-SLOT** | same | (a) the **Denise half**: on the deferred schedule over a **4-record pool**, driven without waiting (`am_bus_elapse`, as R0519's T6 (d) drives, `test_paula_output.c:462`), the clock at which the open would take a pending record's slot returns `AM_ERROR_CAPACITY`, `den_closed_overflow` is set, and every pending record is byte-equal to its snapshot (never overwritten). (b) the **Paula half** is R0519's frozen T6 (d), unedited (`test_paula_output.c:462-482`: "the run continued until the bus refused to open a slot over Paula's unfinished record: that record is still resident, its unprocessed entries intact"); **T-SLOT runs against HEAD too and must PASS there** (a pin of existing behaviour, not a control) | yes |
| **T-SPSC** | `test_denise_unit.c` (single translation unit: `#include "am_denise.c"`, which depends only on `memcpy`/`memset`, so the static functions and `am_denise_t` are reachable and nothing links `aminds_machine`) | (1) `peek` on an empty ring returns 0 and the whole `am_denise_t` is byte-equal before and after; (2) after one replay `ring_w − ring_r == 1`, `peek` returns pointers into slot `ring_r % AM_DEN_RING` with the record's `serial`, twice identically, and the struct is byte-equal after each peek; (3) `release` changes `ring_r` and nothing else (struct equal but for `ring_r`); (4) **full ring:** two replays without release give `ring_w − ring_r == 2`, `ring_overflow == 0`; a third replay sets `ring_overflow`, increments `rows_dropped`, leaves `ring_w` and **the bytes of the slot at `ring_r % AM_DEN_RING` unchanged**, and still folds the collision delta and sets `replayed_serial`; (5) `release` on an empty ring changes nothing; (6) **wrap:** with `ring_w = ring_r = UINT_MAX − 1` (white-box), four replay/peek/release rounds give serials in order from slots 0, 1, 0, 1 across the 2³² wrap; (7) `ring_overflow` is not cleared by `release`, by further replays or by `am_denise_reset`, and is cleared by `am_denise_init` only; (8) `am_denise_ring_peek` accepts a `const am_denise_t *` (compile-time) | yes |
| **T-FULL** | `test_denise_record_machine.c` | through the bus: with `m.denise.ring_w = m.denise.ring_r + AM_DEN_RING` set white-box before a line close, the closing clock returns `AM_ERROR_CAPACITY` (the bus read the flag at `bus_den_process` and raised `den_record_overflow`, `am_bus.c:121-123`), no row is delivered for that line, and **every later step also returns `AM_ERROR_CAPACITY`** — the permanence A1.D6 states, pinned as a characterisation (R-DN-FLAG); `am_machine_reset` returns it too (`am_machine.c:259`) | yes |
| **T-CONT** | `test_denise_unit.c` (cursor, on records built with `am_den_record_open/append/close`), `test_denise_record_machine.c`, and `reentry.c` scenario C | (a) for **every split point k = −1…226** (−1: none), the record built in clock order — every entry stamped before k and the ENGINE entries stamped k appended, `am_denise_continue(den, rec, k)` called, then the CPU entries stamped k and the rest appended (a write made from outside a step after k's tick), the record closed, `am_denise_replay` — gives a row, a `colour` image and collision accumulators **equal to a fresh replay of the identical record**, and the record is byte-equal before and after both calls. *Gate 1 ran this experiment at HEAD in a scratch file (a throwaway in the session's scratch directory, not committed): 228 split points, 0 differing — so the assertion is a pin of existing behaviour and not a new claim; entries appended out of clock order are not a use the machine makes and are excluded (a write stamped 100 appended after the continuation passed 100 is applied late, as HEAD does);* (b) a cursor of **another serial** (`cont_serial = S+1, cont_hpos = 100, cont_n = 5`) is ignored: the replay of S starts at `first_hpos` and its row equals the fresh one; (c) `process_reset_only` leaves no cursor; (d) `am_denise_reset` leaves the cursor as it was; (e) on the machine: scenario C of `reentry.c` calls `am_machine_denise_continue` every 7 and every 64 clocks of a run: rows, barrier hashes and field count **equal HEAD's pinned output** (T-REENTRY's mechanism; no equivalence with the run without continuation is claimed here); (f) **the six existing suites that call `am_machine_denise_continue` (nine call sites) run unedited**: `tests/machine/test_denise_sprites.c:126`, `:239`; `test_sprite_dma.c:98`; `test_bitplane_dma.c:93`; `test_timing_master_clock.c:105`, `:930`; `test_interlace_timing.c:82`; `test_denise_playfield.c:138`, `:272` (re-counted at Gate 1: nine lines, six files) | yes |
| **T-LUT** | `test_denise_unit.c` | the table `g_clx_hits_lut` equals the **original builder's** output on all 64 entries. The builder is the Reference's text, **extracted** from `reference/src/machine/am_chipset.c` between `static void den_collide_build_hits_lut(void)` (`:8404`) and its first column-0 `}` by the script `extract_lut_builder.sh` at build time (as R0525's `extract_new_driver.sh` extracts), its sha256 recorded in the test and checked — the Reference is frozen (tag `frozen-reference`), so the text cannot drift; Gate 0's X5 (`docs/gate0_scratch/x5_luttest.c`) is the instance, a transcription, not the evidence. The `clxcon`-dependent tables `clx_cpf_lut` and `clx_sp_lut` are unchanged code and are not re-tested here; the table's `const`ness is R3's. | yes |
| **T-REENTRY** | `reentry.c` (public API only: it compiles against **either** tree), `run_reentry.sh`, `ref/reentry_head.txt` | the T5 programme run with (A) a sink whose `on_frame` resets the machine at field 2 (the admitted path, `0067:212-213`), (B) a sink whose `on_line` resets it at line 400 (not admitted by the text; A1.D2 (c)'s sweep found no delivery reachable through a reset) and (C) the continuation every 7 and every 64 clocks (T-CONT (e)): rows (hashed in the sink), barrier hashes and the final field count are printed per scenario; *if scenario B cannot run to completion on HEAD (a crash or an assertion), it is dropped, the fact recorded, and A1.D2 (c)'s claim then rests on the sweep alone*; the output **equals `ref/reentry_head.txt`, generated once from HEAD** (`git archive b0e17550`) by `make_reentry_ref.sh` and pinned (sha256 recorded in the script, as R0525's `ref/` pins its baselines). R-PA5 (a nested reset while a step settles bus-cycle debt) affects both trees identically and is in the pinned output | yes |
| **T-POISON** | `poison_exporter.sh` | **supporting evidence, never the audit**: builds a scratch copy of the exporter with (a) every borrowed row buffer overwritten with `0xA5` as `on_line` returns, (b) every closed record slot but the open one overwritten with `0xA5` after each `am_machine_line_advance` — Gate 0's `x4_poison_exporter.patch`, applied by anchors (an anchor not found is an error) to a copy of `tools/refexport/refexport.c`; runs the three titles at full length; rows and barriers must be **byte-identical** to the unpoisoned run. **Control:** poisoning the open record as well must end the run at once with `ERROR machine line failed`. It cannot tell release-before-call from after, nor a store into a closed record from none (one core); its power is against retention | no (Gate 4 instrument, like `acceptance.sh`) |
| **T-DIFF** | `diff_titles.sh` | **build to build**: the baseline exporter built from `git archive b0e17550` and the candidate from the committed tree, same flags (`-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror`, Gate 0 S6); on *State of the Art* (12,800 fields), *Capricorn One* (12,000), *Workbench 1.3* (6,000): `--rows` and `--barriers` of the two **`cmp`-equal** (expected: 31,330,840 / 30,029,888 / 15,012,008 bytes and 3,993,601 / 3,744,736 / 1,872,001 barrier records, Gate 0 X3). A run that raised the flag would have stopped, so equality also shows `ring_overflow` never rose | no (Gate 4) |
| **cost** | `cost.sh` | the Gate 0 X2 figure on the committed tree: *Capricorn One*, the first 1,500 fields, four interleaved runs per variant, control = the baseline built with the same flags; report means, spreads and the per-line figure | no (Gate 4) |

CMake: `test_denise_unit` (links nothing but libc), `test_denise_record_machine` (links `aminds_machine`), `reentry` and `reentry_head` (the latter built from the HEAD archive by `make_reentry_ref.sh`, not by CMake), registered with `add_test` and `verify` echo lines beside R0529's (`CMakeLists.txt:2346-2394`, `:3915-3921`). The extraction scripts' outputs go in `${CMAKE_BINARY_DIR}` (`logs/` for logs: Francesco's standing instruction).

**Code mutants (killed by tests, or declared equivalent, or killed at build):**

| # | edit to the code | killed by |
|---|---|---|
| JT01 | `am_denise_replay` stores `digest ^= 1u` into the closed record through a cast (the parameter made non-`const`) | T-IMM; R12 (c) |
| JT02 | release before `on_line` | **R14 (a) only** (T-POISON, T-DIFF and the Oracle pass: one core) |
| JT03 | release after `on_frame` | **R14 (a) only** (not observable on one core) |
| JT04 | one bit of `g_clx_hits_lut` edited | T-LUT. (The Oracle and T-DIFF see it only if a title produces a collision bit: **not established**, so not claimed) |
| JT05 | the full-ring guard removed (a full ring overwrites) | T-SPSC (4) |
| JT06 | `am_denise_ring_peek` releases | T-SPSC (2), (3); R13 (b) |
| JT07 | the cursor's key test dropped (`cont_serial == rec->serial`) | T-CONT (b) |
| JT08 | `bus_den_process` does not read the flag | T-FULL |
| JT09 | `am_denise_reset` clears `ring_overflow` | T-SPSC (7) |
| JT10 | `am_denise_reset` clears the cursor | **equivalent** (the cursor is written after the range returns): survives |
| JT11 | `am_denise_process_reset_only` does not clear the cursor | **equivalent** (the key makes a stale cursor harmless): survives |
| JT12 | Denise's slot guard removed from `bus_den_open` | T-SLOT (a); R14 (b) |
| JT13 | Paula's slot guard removed | R0519's T6 (d) unedited; R14 (b) |
| JT14 | `release` unguarded on an empty ring | T-SPSC (5) |
| JT15 | `AM_DEN_RING` set to 3 | the `_Static_assert` (build) |
| JT16 | `rows_dropped` not incremented | **equivalent** (no code reads it): survives |

16 code mutants: **11 killed by a test or the build** (JT01, JT04, JT05, JT06, JT07, JT08, JT09, JT12, JT13, JT14, JT15), **2 killed by R14 (a) alone** (JT02, JT03), **3 equivalent and surviving by design** (JT10, JT11, JT16). The orchestrator's four mutations at Gate 4 (the Release Document's evidence plan) are **JT01, JT02, JT04, JT05**, each killed by a different instrument — with the correction that JT04 is T-LUT's, not the Oracle's, until a title is shown to produce a collision.

## 8. Gate 4 acceptance (host, on the committed tree)

1. **`verify` 0 `[FAIL]`**, run as R0529's Gate 4 did (`logs/r0529_gate4_verify.log`), with the `[PASS]` count recorded.
2. **R0517's `acceptance.sh`** (`releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>`): the F lines equal to the golden, the Oracle's verdicts PASS at ε = 0, and the two new-machine runs identical at every barrier, on *State of the Art*, *Capricorn One* and *Workbench 1.3*. **Recorded as not evidence for this release's lifecycle rules** (the Oracle sees rows and barriers only), as R0529 recorded it for its own.
3. **T-DIFF**: rows and barriers `cmp`-equal to the baseline's on the three titles (§7).
4. **The new tests** pass, **T-IMM fails against HEAD** (control C-IMM) and T-SLOT passes there; the six existing suites run unedited (T-CONT (f)); **T-POISON** identical on the three titles and its control ends the run at once.
5. **The mutation runners**: R0526's (41 + 8 killed, controls JN1–JN5 as required), R0524's amended runner (58 + 17 = 75 killed, controls), R0525's and R0529's **unedited** (all killed), logs in `logs/r0526_*`.
6. **The code mutants** JT01, JT02, JT04, JT05 (the orchestrator's) killed by the instruments §7 names; the table's other rows as stated.
7. **Images**: `bench` and `hash` rebuilt clean from the committed tree, **boot check 40/0 each** (`tools/check_rpi4_boot_image.sh`), as `logs/r0529_gate4_bootcheck_*` did; the boot line prints the image's name on the UART (Francesco's standing instruction).
8. **Cost** (the Release Document's evidence plan; the standing rule `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:60-61`): the host figure of Gate 0's X2 repeated on the committed tree and reported with its spread; the Gate 0 figure is +0.1 % with a spread under 0.5 % and a drift between sessions of 0.6 %, so **a result outside ±1 % of the control halts the freeze for an investigation** (a finding recorded, not a correctness criterion). The board's cost is R-DN6's and is not claimed.
9. `check_component_observation.sh`, `check_denise_process_structure.sh`, `check_bus_discipline.sh`, `check_hash_coverage.sh` PASS on the committed tree.

The freeze records, per the Release Document: A-0067-BACKEDGE (Denise), F4 and R-IC-OBS-X (b) closed; R-DN1, R-0068-FIFO restated and OPEN; E-PROF restated; R-DN-RING closed; R-DN-FLAG opened.

## 9. The optional board step (Q2: none now; decided at Gate 0)

Both images change and owe the 40/0 boot check (§8.7). **No board comparison is owed** by the standing rule (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:57-59`: the board computes nothing different, by the host evidence). *If* Francesco's batched sitting has room, R0526's `hash` image joins R0529's pending sitting as a second capture (one more kernel, about six minutes, Gate 0 S10 [inferred]): `tools/board_compare.sh` against the host run of the same fields, expecting `PASS over n fields`; a `FAIL` reopens R0526 by a corrective release under §28.3, since the host evidence would then not have predicted the board. Otherwise none, and R0528's comparison (images are cumulative) covers this code. The sitting is Francesco's alone (CLAUDE.md): this document never simulates it.

## 10. Limits, stated

- The final code differs from the prototype in D-1…D-7; T-DIFF at Gate 4 is the identity evidence, the prototype's X3/X4 are the pre-ratification instance.
- Nothing here establishes the 190-entry in-grid bound against the model's own cycle charging (A1.D6, Gate 0 S13); the safety of the design does not depend on it (256 and the permanent failure).
- T-IMM cannot snapshot before the replay on the host schedule; T-POISON's record poison falls between line calls, not inside a line.
- The ring's occupancy was measured on 2,000 fields of *Workbench 1.3* (`logs/r0526_gate0_measurements.log:8`); the claim that it never exceeds one rests on the derivation (Gate 0 S5.2) and on T-DIFF's runs completing (a raised flag would stop them), not on that measurement alone.
- Gate 3 reads the compiler's `sizeof` figures; this document's are Gate 0's.
