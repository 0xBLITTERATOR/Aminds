# R0550 — specification: the presented area (ADR-0058 A3, Gate 1)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), Gate 1 default and Gate 0's decision for every Gate of R0550. **Date** 2026-11-02. **Revised 2026-11-02 after Gate 2 blind review 1** (`docs/gate2_blind_review_1.md`, PASS WITH CONDITIONS): C2, C3, C4 (the init ladder, its boot line and its seam, sections 1.1, 1.2, 1.4, 2), C5 (8, 9.1), C8 (1.1, request size, question D4), C9 (2, 3, 4) are discharged here; C1, C6, C7 are in `docs/adr_0058_a3.md` and the Release Document. **Normative above this file:** Manifest v2.1; ADR-0058 with Amendment A3 (`docs/adr_0058_a3.md`, PROPOSED: **Gate 3 does not start before Francesco's "R0550 A3: sì"**, Manifest §6.3); his answers of 2026-11-02, verbatim: **"R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c"**. Shape: R0549's `specs/blitter_idle.md` and R0546's `specs/flip_core.md`. Every `file:line` below was read in this worktree at `1f50b9fd`; Gate 3 re-greps (§7) before it edits.

## 0. The rule in one table

| | value | where it is spelled |
|---|---|---|
| border | 8 lores pixels = 16 periods each side (AHRM node006F) | `AM_FB_RPI4_PRES_BORDER_LORES`, `src/hal/rpi4/am_fb_rpi4.h` |
| rectangle | periods **242..913** (first 242, count **672**), lines **44..299** (44, 256) | derived in the same header from the model's `AM_CHIPSET_PAL_STD_WINDOW_*` (unchanged) |
| framebuffer | **672 x 512** XRGB8888, column = period - 242, LACE-clear rows `2*(vpos-44)`, `+1` (A2.D1 unchanged under LACE) | |
| machine data | periods 0..907 (`units` = 908): columns **0..665** | |
| no data | periods 908..913, columns **666..671**: **black** (C-PC1), the existing short-line rule | question D1 of `docs/domande_ratifica.md` (open) |
| log copy range | first 242, **670** periods (242 + 670 = 912, the slot) | |
| fallback | the standard window, 640 x 512 (margin 0), when the flip core would get fewer than five buffers | A3.D5 |
| the wide request | 672 x 512, `AM_FB_RPI4_WIDE_ROWS` virtual rows: **3,072 (recommended) or 2,560**, his answer to question D4 | A3.D5, A3.6 |

## 1. Code sites (all under `src/hal/rpi4/` unless stated; nothing under `src/machine`, `include/`, `reference/`, `golden/`, `tools/refexport`, `tools/oracle`)

### 1.1 `am_fb_rpi4.h`: the constants and the three helpers (one spelling, D6.8 as amended)

```
#define AM_FB_RPI4_PRES_BORDER_LORES   8u          /* AHRM node006F: "leaving a border of eight low resolution pixels around the display window" */
#define AM_FB_RPI4_PRES_MARGIN_PERIODS (AM_FB_RPI4_PRES_BORDER_LORES * 2u)    /* a lores pixel is two periods (am_chipset.h:1400) */
#define AM_FB_RPI4_PRES_FIRST_PERIOD   (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - AM_FB_RPI4_PRES_MARGIN_PERIODS)   /* 242 */
#define AM_FB_RPI4_PRES_PERIODS        (AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2u * AM_FB_RPI4_PRES_MARGIN_PERIODS)    /* 672 */
#define AM_FB_RPI4_REQ_WIDTH           AM_FB_RPI4_PRES_PERIODS         /* was AM_CHIPSET_PAL_STD_WINDOW_PERIODS */
#define AM_FB_RPI4_REQ_WIDTH_STD       AM_CHIPSET_PAL_STD_WINDOW_PERIODS   /* the fallback's width (A3.D5) */
#define AM_FB_RPI4_REQ_HEIGHT          (AM_CHIPSET_PAL_STD_WINDOW_LINES * 2u)   /* unchanged: Q2 (a), no vertical extension */
#define AM_FB_RPI4_WIDE_ROWS           (AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT)   /* 3,072: question D4 (a), recommended; (b) is (AM_FB_RPI4_FC_NMAX * AM_FB_RPI4_REQ_HEIGHT) = 2,560. One definition; the std fallback keeps NREQ * H either way. */
```
- The block carries the node006F citation (quoted as in A3.1) and the statement "decided, not sourced: A3.3", as `am_chipset.h:1378-1397` carries the standard window's.
- A new field **`uint32_t margin_periods`** in `am_fb_rpi4_t` (0 = the standard window). **Zero is today's rectangle**, so every hand-built `am_fb_rpi4_t` of a frozen test (R0546's `test_fb_flip_core.c`, `test_publish_nohook.c`, R0488's, R0542's) keeps meaning what it meant. `am_fb_rpi4_init` clears it and sets it (§1.2).
- **Further fields, all cleared at the top of `am_fb_rpi4_init`, all zero in a hand-built struct (so no frozen test changes meaning):** `geom_fallback` (0 none, 1 the wide request was refused, 2 the wide grant had fewer than five buffers; **set once, by the first cause, never overwritten or lowered**, C2.2), `geom_wide_w`, `geom_wide_virt_h`, `geom_wide_nbuf` (**the wide grant's own readback, saved at the moment a second request is decided and before the jump**, C2.1; zero when no wide grant was refused-or-short). The boot line (§1.4) reads these and `fc_rerequest`, `fc_virt_h`, `fc_nbuf`, `width`, `margin_periods`; it does not read the fields the second pass overwrote for anything it prints as "the wide grant".
- Three `static inline` helpers, the only places the margin is read:
  `am_fb_rpi4_margin(fb)` = `fb->margin_periods` clamped to `0..AM_FB_RPI4_PRES_MARGIN_PERIODS` (a field out of range, from a corrupt struct, can never widen the crop);
  `am_fb_rpi4_pres_first(fb)` = `AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - margin`;
  `am_fb_rpi4_pres_cols(fb)` = `AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2 * margin`.
- `am_fb_rpi4_copy_first(fb)` = `pres_first`; `am_fb_rpi4_copy_periods(fb)` = `min(pres_cols, AM_CHIPSET_DEN_LINE_PERIODS - pres_first)` (670 at margin 16, 640 at 0): what `main.c` declares to the log.
- The header comment `:35-62` is re-derived (it says "640 x 512" and "AM_CHIPSET_PAL_STD_WINDOW_*" as the request); `:158-165` gains the `geom_fallback` field's description (0 none, 1 the wide request was refused, 2 the wide grant had fewer than five buffers).
- **Pure decision functions** (declared here, defined in `am_fb_rpi4.c`, no mailbox, no state), so the host tests can call them:
  - `int am_fb_rpi4_request_next(unsigned wide, uint32_t virt_rows, int ev, unsigned *wide_out, uint32_t *rows_out)`: A3.D5's table, as a function. `ev` is `AM_FB_EV_REFUSED` or `AM_FB_EV_UNDERGRANT`. Returns 1 with the next request, or 0 when the ladder is exhausted. Cells, with `H` = `AM_FB_RPI4_REQ_HEIGHT`, `NREQ` = `AM_FB_RPI4_FC_NREQ` and `RW` = `AM_FB_RPI4_WIDE_ROWS` (the wide request's rows, D4): (wide, `RW`) + REFUSED -> (std, `NREQ*H`); (wide, `RW`) + UNDERGRANT -> (std, `NREQ*H`); (std, `NREQ*H`) + REFUSED -> (std, `2*H`) [ADR-0084 D3.8 row 1]; (std, `NREQ*H`) + UNDERGRANT -> 0 [row 2]; (std, `2*H`) + anything -> 0; (wide, any other rows) -> 0 (unreachable). **Whatever D4 answers, the standard fallback stays at `NREQ*H`.**
  - `unsigned am_fb_rpi4_margin_for_width(uint32_t granted_w)` = `granted_w >= AM_FB_RPI4_PRES_PERIODS ? AM_FB_RPI4_PRES_MARGIN_PERIODS : 0`.
  - **`uint32_t am_fb_rpi4_req_width(unsigned wide)`** = `wide ? AM_FB_RPI4_REQ_WIDTH : AM_FB_RPI4_REQ_WIDTH_STD`: the width of the request about to be made (or just made). It is used in `put_config_tags` (both width words) **and** as the default of a zero width readback (C3, §1.2), so the two can never disagree.
  - **`void am_fb_rpi4_geom_print(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t))`**: prints the boot line of §1.4 through two callbacks (`main.c` passes `uart0_puts` and its decimal printer; the host test passes capturing functions). It is the only place the `[R0550]` literals exist, which is what lets T-BOOT test the real strings. No mailbox call, no state.
  `request_next` is under `AM_CORES_FLIP`; the others are not (the fallback fields are 0 in a non-flip image, whose line has two forms: the wide form, or the narrow-width form of §1.4).

### 1.2 `am_fb_rpi4.c`

| site | change |
|---|---|
| `:141` `g_fc_virt_req` and the new `static unsigned g_req_wide` | the initial request is (wide = 1, `WIDE_ROWS`) in a flip image; **every request's width word comes from `g_req_wide`** (`put_config_tags`, `:292` physical W, `:298` virtual W): `am_fb_rpi4_req_width(g_req_wide)`. A non-flip image requests the wide width and `2*H` virtual rows, once (`:309`), no ladder. |
| `:466-480` (init's top) | `fb->margin_periods = 0; fb->geom_fallback = 0; fb->geom_wide_w = 0; fb->geom_wide_virt_h = 0; fb->geom_wide_nbuf = 0;` beside the other fields; **`g_req_wide = 1` and `g_fc_virt_req = WIDE_ROWS` together, at the top, so a second `am_fb_rpi4_init` in the same boot (the bring-up images call it more than once, `main.c:3368, 3730, 3822`) starts wide again, not where the last one stopped** (MA21). |
| `:530-541` (both shapes refused, `fc_request:`) | replaces R0546's single `if (g_fc_virt_req != 2*H) {... goto fc_request;}` by `am_fb_rpi4_request_next(g_req_wide, g_fc_virt_req, AM_FB_EV_REFUSED, &g_req_wide, &g_fc_virt_req)`: on 1, `if (fb->geom_fallback == 0u) { fb->geom_fallback = 1u; }` (**the first cause is kept; a later refusal never rewrites it**, C2.2; the later refusal is shown by `fc_rerequest` and the line's tail) and `fb->fc_rerequest = (g_fc_virt_req == 2*H); goto fc_request;` (R0546's field keeps its meaning: it is 1 exactly when the 1,024-row request was made). On 0, `return 2` as today. |
| `:560-561` (granted W, H) | `fb->width = (granted_w != 0u) ? granted_w : am_fb_rpi4_req_width(g_req_wide);` (**C3: the default of a zero readback is the width of the request just made**, not `REQ_WIDTH`, which is 672 whatever the ladder did); then `fb->margin_periods = am_fb_rpi4_margin_for_width(fb->width);` (taken from the **granted** width, A3.D5; a grant below 672 gives 0 and the line's fourth form, §1.4). |
| `:595-605` (N from the grant) | unchanged arithmetic. **New, after `fb->fc_nbuf` is set:** if `fb->fc_nbuf < FC_NMIN` and `am_fb_rpi4_request_next(g_req_wide, g_fc_virt_req, AM_FB_EV_UNDERGRANT, ...)` returns 1: **first saving the wide grant**: `fb->geom_wide_w = fb->width; fb->geom_wide_virt_h = fb->fc_virt_h; fb->geom_wide_nbuf = n;` (the local `n` of the N computation, widened to function scope for this; **not** `fc_nbuf`, which is 0 below `FC_NMIN`, and a line saying "0 buffers" for a grant of four would be false); (**only when `g_req_wide` was 1**: the (std, `NREQ*H`) UNDERGRANT cell returns 0 and no jump is made); then `fb->attempt = 0;` and the response/base/pitch diagnostic words cleared (as the top of `am_fb_rpi4_init` clears them), `if (fb->geom_fallback == 0u) { fb->geom_fallback = 2u; } goto fc_request;` (a second request after a granted one; at most once, since the next state is the standard width and (std, `NREQ*H`) + UNDERGRANT gives 0). |
| `:619-638` (boot clear), `:972`, `:1222-1230` (cleans) | **no edit**: they use `fc_nbuf * height * pitch` and `height * pitch` from the grant. T-FLIP5W proves the arithmetic at 672. |
| `fb_on_line` `:737-775` | see §1.3. |
| `am_fb_rpi4_flip`, `am_fb_rpi4_fc_*`, `fc0_cut`, the publish and the cut (`fc_rows_after_marker`) | **no edit**: offsets are `index * height` rows; the counters count rows. |

### 1.3 `fb_on_line` and the two replicas: the same crop, the same helpers

In `fb_on_line` (`am_fb_rpi4.c:737-775`, bodies `:808-843`):
- at the top, after the `ready` test: `first = am_fb_rpi4_pres_first(fb); cols = am_fb_rpi4_pres_cols(fb);` (two locals; **not** a per-pixel computation; A2's "ONE test per line" discipline stands).
- `n`: `if (line->units > first) n = line->units - first; if (n > cols) n = cols; if (n > fb->width) n = fb->width;` (the three lines at `:766-775` with `first`/`cols` for `FIRST_PERIOD`/`PERIODS`).
- the woven body (`:813`) and the LACE-clear body (`:832`): `line->colour[x + first]` (was `x + AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD`), **both sites**.
- the two black-fill loops (`:817-818`, `:837-840`): `for (; x < cols && x < fb->width; x++)` (was `< AM_CHIPSET_PAL_STD_WINDOW_PERIODS`). **This is where columns 666..671 become black.** (If Francesco answers D1 (b) or (c) the fill loop is the one site that changes; §4's mutants MA6/MA7 pin the choice.)
- the line guards (`vpos < FIRST_LINE`, `win_row >= LINES`, `top + ... >= fb->height`) and the row rule are **untouched** (Q2 (a)).
- The statement "the clamp is the contract for a short line" (`:757-764`) is re-derived: every PAL line is now short by 6 columns, by design.

In `main.c` the two replicas `efficient_on_line` (`:434-500`) and `lut_on_line` (`:518-580`) get **the same four statements**, byte for byte where the code allows: `first`/`cols` from the helpers, `n` as above, `colour[x + first]`, `x < cols` in the fill. They keep the progressive mapping (A2). **Their header comment `:405-425` ("640 periods x 2 rows") is re-derived.** ADR-0058 D4: a replica presenting a different rectangle yields a VOID reading; T-REPLICA (§2) pins it by byte equality, not by reading.

### 1.4 `main.c`: the declaration, the asserts, the boot line

- `:3972-3979`: the asserts become `_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD < AM_CHIPSET_DEN_LINE_PERIODS)`, `_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS - AM_CHIPSET_DEN_LINE_PERIODS == 2u, "the rectangle's end exceeds the log slot by 2 periods: the copy range is clipped")` and `_Static_assert(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES <= 313u)`; a fourth, `_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS - 4u * AM_TIMING_LINE_CCK_SHORT == 6u, "6 columns have no machine data on a PAL line")` documents the black columns (include `am_timing.h` if main.c does not already; if it does not, the constant 908 is written as `4u * AM_TIMING_LINE_CCK_SHORT`, never as a literal).
- the call (still `#ifndef AM_CORES_FRAME_HASH`): `guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_LINES, am_fb_rpi4_copy_first(&g_fb), am_fb_rpi4_copy_periods(&g_fb));` It is made **after** `am_fb_rpi4_init` (the existing order, `:3966` then `:3978`), so the fallback is already decided.
- the boot line, printed in the Kickstart stage block right before that call, in every Kickstart image (flip on or off) and nowhere else, **by `am_fb_rpi4_geom_print(&g_fb, uart0_puts, <decimal printer>)`** (§1.1); `main.c` holds **no** `[R0550]` literal. The line is `[R0550] presented area: ` + the **rectangle** + (for margin 0) the **reason** + the **tail**, selected from the fields the ladder recorded, **not from `geom_fallback` alone** (C2.3). Four forms:
  - **wide** (`margin_periods` = 16): `[R0550] presented area: 672 x 512 (periods 242..913, lines 44..299; AHRM node006F: the standard window and 8 lores pixels each side; machine data to period 907, columns 666..671 black)`
  - **fallback after a short grant** (margin 0, `geom_fallback` = 2): `[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): the firmware granted virt_h=<geom_wide_virt_h> for 672 x 512, <geom_wide_nbuf> buffers; 640 x 512 requested again` + tail
  - **fallback after a refusal** (margin 0, `geom_fallback` = 1): `[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): the 672 x 512 request was refused; 640 x 512 requested again` + tail
  - **narrow wide grant** (margin 0, `geom_fallback` = 0, i.e. no second request was made because the buffer count was enough but the granted width was below 672): `[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): the firmware granted width=<fb->width> for the 672 x 512 request`
  - **tail** (the two fallback forms, flip images only), each part present only if true: `; the 640 x 512, <NREQ*H>-row request was also refused, 1,024 rows requested` (when `fc_rerequest` = 1: **the request that was refused is named**, C2.2) and `; in force: virt_h=<fb->fc_virt_h>, <fb->fc_nbuf> buffers` (**the grant actually in force after the fallback**, from the second pass's fields; `fc_nbuf` is 0 when the flip core is not started, and the line says `0 buffers`, which is true of the flip core).
  - Digits: **the wide grant's digits come from `geom_wide_*`, saved before the jump; the in-force digits come from `fc_virt_h`/`fc_nbuf`; neither is ever the other's** (C2.1). A fallback that ended with a narrow std grant prints the fallback form (the cause that came first); the narrow width is in `width` for the test, not in the line.
  - If init fails (return 2, 3 or 4) no line is printed and the existing failure text stands (ratification question D3).
  - No new mailbox call; the strings are constants of the one function.
- The R-PO stages (`!AMINDS_KICKSTART`) print the granted geometry as they do now; nothing else changes.
- `:2058-2067` (`fc_start`'s grant line): unchanged. `:3441-3452`, `:3515` (bands stage comments "640x512 unless the firmware granted"): comments re-derived.

### 1.5 The cut, the flip core, the worker, the calibration image

No code change. `fc0_cut` / `ks_cut` count rows; the worker posts `index * ctl.height` with `ctl.height`, `ctl.pitch_bytes` from the grant. `flip_cal.c` (the calibration image, a frozen instrument) keeps its 640-wide patterns: in a 672-wide buffer they occupy columns 0..639 and the rest stays as the boot clear left it (zero); its comments `:7`, `:210` are annotated, and it is **not rebuilt for the sitting** (it is built at Gate 4 only to prove it still compiles under `-Wall -Wextra -Werror`).

### 1.6 What is deliberately NOT changed

`AM_CHIPSET_PAL_STD_WINDOW_*`; `AM_FB_RPI4_FC_NREQ/NMAX/NMIN`; the cut (`AMINDS_FLIP_CUT`) and the options; `src/machine/*`; `include/aminds/*`; `reference/*`; `board_hash.[ch]`; the log grammar checkers' source (they ignore the new prefix, proved by T-GRAM); `fb_clean_lines*`.

## 2. The tests (new, in `releases/R0550_Presented_Area/tests/host/`; written first, run red against the unchanged tree, then green)

`run_presented_area_tests.sh` builds with `gcc -std=c17 -O2 -Wall -Wextra -Werror -I include -I src/hal/rpi4` against the **real** `src/hal/rpi4/am_fb_rpi4.c` in a scratch copy with R0546's one substitution (`mrs %0, cntpct_el0` -> `cntvct_el0`, asserted to apply exactly once), twice: with `-DAM_CORES_FLIP` and without. `test_presented_area.c` reaches no mailbox call. **The init ladder is exercised by `test_init_ladder.c` (T-INIT, below) through a mailbox seam** (Gate 2 C4, option (a)), built by `run_init_tests.sh`. Both runners are registered in ctest and `verify`.

`test_presented_area.c` (a hand-built `am_fb_rpi4_t`, `ready = 1`, buffers filled with 0xAA beforehand; a line has `colour[u] = ((u * 7u) + 1u) & 0x0FFF` — distinct for u < 4096, so a wrong column is a wrong value — and stale **sentinel** 0x0FED in `colour[908..911]`, as `am_chipset.h:2656` says those entries are stale):

| case | what it asserts |
|---|---|
| **T-GEOM** | Compile-time and runtime: `PRES_MARGIN_PERIODS` = 16 = 2 x `PRES_BORDER_LORES`; `PRES_FIRST_PERIOD` = 242; `PRES_PERIODS` = 672; the rectangle is centred (`first + cols / 2` = 578 = `STD_FIRST + STD_PERIODS / 2`); `REQ_WIDTH` = 672, `REQ_HEIGHT` = 512; `672 * 512 * 4` = 1,376,256, a multiple of 64 and of 65,536; the standard constants are still 258, 640, 44, 256; `copy_first` = 242, `copy_periods` = 670 at margin 16 and (258, 640) at 0; `margin_for_width(672) = 16`, `(640) = 0`, `(704) = 16`, `(0) = 0`; the helper clamps `margin_periods = 99` to 16. |
| **T-WIDE** | margin 16, width 672, height 512, pitch 2688, LACE clear. A line `vpos` 44, `units` 908: for every column `x` in 0..665 both rows 0 and 1 hold `lut(colour[242 + x])`; **columns 666..671 are 0 in both rows**; nothing is written in column 672 or beyond (a canary region); the sentinel never appears. Line 299: rows 510, 511. Line 43 and line 300: no row changes (the buffer still reads 0xAA). A line with `units` 908 and `colour[241]` / `colour[914 - 6]`: period 241 appears nowhere. |
| **T-STD** | margin 0, width 640 (the fallback and every frozen hand-built case): periods 258..897 at columns 0..639, exactly today's output; this reproduces R0461/R0488/R0546's expectations. |
| **T-LACE** | margin 16, LACE set, both parities: the line goes to the ONE row `2*(vpos-44) + parity`; columns 0..665 as T-WIDE; 666..671 black **in that row only** (the other parity's row keeps what it had); short grant `height = 511` still refuses the parity-1 row of line 299. |
| **T-SHORT** | `units` 700: columns `700 - 242 = 458 ..671` black in both bodies; `units` 242 and `units` 100: the whole row black; `units` 912 (an NTSC long line, not in scope but defined): columns 0..669 from the machine, 670, 671 black — `n` is capped by `cols` and by `units - first`. |
| **T-GRANTW** | `fb->width` = 660 with margin 16: `n` is capped at 660 and no byte beyond column 659 of the row is written (canary); `fb->width` = 640 with margin 0 as T-STD. |
| **T-LADDER** | `am_fb_rpi4_request_next`: the six cells of §1.1 by table; plus the termination property: from (wide, `WIDE_ROWS`), any sequence of events gives at most **three** requests in all and then 0, and the same with `WIDE_ROWS` = 2,560 (question D4 (b)): the test runs both values. `margin_for_width`: the table above. `req_width(1)` = 672, `req_width(0)` = 640 (C3). These are the pure functions only; **init's use of them is T-INIT's**. |
| **T-FLIP5W** | `-DAM_CORES_FLIP`: five buffers of 512 rows x 2,688 bytes; `fc_start`, `fc0_cut`, publish, draw into D: the offsets `index * 512`, the draw lands in D and in no other buffer, rows after the marker count as before (R0546's DRAW/CUT/PUB cases at the new pitch). `am_fb_rpi4_fc_shown` accepts `y = k * 512` for k < 5 and gives 0 for `y = 5 * 512`. |
| **T-BOOT** | `am_fb_rpi4_geom_print` called on hand-built structs with capturing callbacks: **each of the four forms of §1.4 byte for byte** (wide; short grant with the digits of `geom_wide_*` while `fc_virt_h`/`fc_nbuf` hold other numbers; refusal; narrow wide grant), **each tail** (the also-refused request named; the grant in force), and the case the review found: `geom_fallback` = 2 with `fc_rerequest` = 1 prints the short form with the second refusal in the tail and never the refusal form; a struct with margin 0, `geom_fallback` = 0, `width` = 660 prints the narrow form and never the wide one. The reading script (`presented_area_reading.py`) imports the same strings from this function's test fixtures, so the sitting's reading and the program cannot drift. `main.c` is checked by P5 (it holds no `[R0550]` literal and calls the function). |
| **T-INIT** | **the init ladder, run for real** (`test_init_ladder.c`, built by `run_init_tests.sh` against the **real** `am_fb_rpi4.c` in a scratch copy with **three** substitutions, each asserted to apply exactly once: R0546's `cntpct_el0` -> `cntvct_el0`, and the mailbox seam: the line `static int mbox_call(void)` becomes `static int mbox_call_hw(void) __attribute__((unused)); static int mbox_call(void) { extern int am_test_mbox(volatile uint32_t *); return am_test_mbox(g_mbox); } static int mbox_call_hw(void)`; the production file is not edited and carries no `#ifdef` for it, exactly as R0546's one substitution). `am_test_mbox` is the fake firmware: it reads the request tags out of `g_mbox` (physical and virtual width, virtual height, tag order), **records each request as (physical W, virtual W, virtual H)**, and answers from a script, one entry per request (a request is the combined message, plus the two split messages if the combined one fails; the fake advances on a combined message): `REFUSE` (response code not success, in both shapes), or `GRANT(w, h, virt_h)` with a base inside a block the test `mmap`s at 0x20000000 (`MAP_FIXED_NOREPLACE`; a host that refuses the address makes T-INIT **fail**, not skip, and Gate 3 chooses another low address and says so) and bus alias bits 0b11, pitch `4 * w`; it also answers `fb_post_virt_offset`'s message. Cases (flip build, then the non-flip build for I1, I5, I6, which make one request): **I1** wide granted whole (672, 512, 3,072 rows -> N = 5): requests = [(672, 672, `WIDE_ROWS`)], margin 16, width 672, `geom_fallback` 0, line = the wide form; **I2** wide granted short (virt_h 2,438 -> n = 4) then the 640 request granted (2,560 -> 5): requests = [(672, 672, `WIDE_ROWS`), (640, 640, 3,072)], margin 0, width 640, `geom_fallback` 2, `geom_wide_virt_h` 2,438, `geom_wide_nbuf` 4, **the printed line carries 2,438 and 4 buffers and the in-force 2,560 and 5, never the other way round** (C2.1); **I3** wide refused, 640 granted: requests as I2, `geom_fallback` 1, refusal line; **I4** wide granted short, 640 request refused, 1,024 re-request granted: requests = [(672, 672, `WIDE_ROWS`), (640, 640, 3,072), (640, 640, 1,024)], **`geom_fallback` still 2** (C2.2), `fc_rerequest` 1, the line names the refused 3,072-row request; **I5** wide granted with width 660 and virt_h 2,560: **margin 0, `geom_fallback` 0, width 660, line = the narrow form** (C2.3; kills MA14); **I6** zero width readback: (i) after a wide request -> width 672, margin 16; (ii) wide refused, 640 granted with width 0 -> **width 640, margin 0** (C3; kills MA17), and a canary shows the sink writes no column beyond 639 of the row; **I7** `am_fb_rpi4_init` called twice in one process, the first ending in I2's state: the second starts with the wide request (requests[0] is (672, 672, `WIDE_ROWS`)) and all of `geom_*` reset (MA21); **I8** wide short, 640 short too (N = 4): requests = two, init returns 0 with `fc_nbuf` 0 (ADR-0084 D3.8 row 2), `geom_fallback` 2; **I9** every request refused: requests = three (the bound), init returns 2; **I10** wide granted with virt_h readback 0: treated as short (the table's "including a readback of 0"), requests as I2. The suite runs with `WIDE_ROWS` as defined (3,072) and, by a substitution of the one `#define AM_FB_RPI4_WIDE_ROWS` line in the scratch copy of `am_fb_rpi4.h` (asserted to apply exactly once), with 2,560 for D4 (b): the same cases with the request word changed and nothing else. |

`test_replicas.c` — **T-REPLICA** (the VOID rule as a test). `run_replica_test.sh` extracts, with `awk` from `src/hal/rpi4/main.c`, the text of `efficient_on_line` and `lut_on_line` (from `^static void <name>(` to the first `^}`), together with `g_rpo_lut` and `fill_rpo_lut`, into a scratch file that includes `am_fb_rpi4.h`, and builds it with the real `am_fb_rpi4.c`. **The extraction is asserted, not trusted (C9):** for each function the extracted text (i) ends with a line that is exactly `}` at column 0 and contains **exactly one** column-0 `}` line (measured at `1f50b9fd`: `efficient_on_line` `main.c:434-494`, `lut_on_line` `:518-573`, `{` and `}` each at column 0 once; K&R brace placement, so the first `^}` is the end), (ii) has balanced `{`/`}` counts with comments stripped, (iii) is longer than 30 lines (a body cut short fails), and (iv) contains the helper names `am_fb_rpi4_pres_first(` and `am_fb_rpi4_pres_cols(` (the margin helper is reached through them); and `g_rpo_lut`/`fill_rpo_lut` are extracted the same way (one column-0 `}` each). A replica whose body gained a column-0 `}` fails (i) loudly instead of being compared half-extracted; the mutant MA9 is run with such a body. It draws the same 20 pseudo-random lines (fixed seed; vpos 40..303; `units` 908, 700, 242, 100; all through the `fb_on_line` sink via `am_fb_rpi4_sink`, through `efficient_on_line` and through `lut_on_line`) into three buffers at margin 16 and at margin 0 and asserts **the three buffers are byte-equal**. A replica presenting another rectangle fails here, not in the board reading.

`run_copy_range.sh` — **T-COPY** (R0532's mechanism, reused by `-D` override, not edited): builds R0532's `pict_window.c` with `-DW_P0=242 -DW_NP=670` and the same program without a window; the hash chains of the delivered rows over the sink's window must be equal; and a direct call `am_bus_present_window(first 242, periods 672)` is **refused** (`242 + 672 > 912`), `(242, 670)` accepted (the reason for the clip is recorded as an assertion).

`test_hash_unchanged.c` — **T-HASH**: the real `am_fb_rpi4.c` built with `-DAM_CORES_FRAME_HASH` and the real `board_hash.c`; the same 20 lines through the sink at margin 16 and at margin 0 give the **same** `bh_frame_row` fold (the hash is taken before the crop, `am_fb_rpi4.c:715-721`). If `board_hash.c` needs a symbol the host build lacks, the test uses R0542's `test_bf_e2e.c` harness instead (it applies the window, `:108-109`, `:178`) and must say so.

`check_presented_area.sh` — structural, `--selftest` and mutants, pins what a test cannot: (P1) the five `AM_FB_RPI4_PRES_*` / `REQ_WIDTH*` constants are `#define`d once each, in `src/hal/rpi4/am_fb_rpi4.h`, and the block carries `node006F`; (P2) no bare literal `242`, `672`, `913`, `914`, `666` in `src` and `include` (comment-blind, as `check_display_window_spelling.sh` (3) is); (P3) `fb_on_line`, `efficient_on_line`, `lut_on_line` each name `am_fb_rpi4_pres_first` and `am_fb_rpi4_pres_cols`; `colour[x + first]` is the only `colour[` form in them; (P4) the copy call names `am_fb_rpi4_copy_first` and `am_fb_rpi4_copy_periods`; (P5) the four boot-line forms' literals exist once each, **in `am_fb_rpi4.c`'s `am_fb_rpi4_geom_print` only**; `main.c` holds none and calls the function once; (P6) `margin_periods` is read only in the three helpers and written only in `am_fb_rpi4_init` (the clear and the one `margin_for_width(fb->width)` assignment). **The structural backstop for what T-INIT proves by running (option (b), in addition to (a), with its own mutants in `mutate_presented_area.sh`): (P7) the margin is assigned from the granted width, `am_fb_rpi4_margin_for_width(fb->width)` exactly once, and `g_req_wide` is not an argument of it; (P8) in `am_fb_rpi4_init` the UNDERGRANT jump (`goto fc_request`) follows the statement that sets `fc_nbuf` and precedes the boot clear (`zero_len`), and `geom_wide_virt_h` is assigned before that jump; (P9) `g_req_wide = 1` and `g_fc_virt_req = ` the wide rows are assigned at the top of `am_fb_rpi4_init`, before the label `fc_request:`; (P10) every assignment of `geom_fallback` outside the top clear is guarded by `geom_fallback == 0u` (the first cause is kept); (P11) the zero-readback default for `fb->width` names `am_fb_rpi4_req_width(` and not `AM_FB_RPI4_REQ_WIDTH`.**

`mutate_presented_area.sh` builds each mutant from a scratch copy of `src/` and `include/` (R0531's `build_variant.sh` pattern); M0 (no edit) must pass; every other mutant must die (**MA1-MA23, each with the test or check named in its row actually running its target: MA14 and MA17-MA23 die only because T-INIT runs `am_fb_rpi4_init`**):

| mutant | edit | killed by |
|---|---|---|
| MA1 | the margin ignored (`first` = 258, 640 columns) while the request is 672 | T-GEOM, T-WIDE |
| MA2 | margin on the left only (`first` 242, `cols` 656) | T-WIDE (columns 656..665 absent) |
| MA3 | `first` = 243, or `cols` = 671 | T-WIDE |
| MA4 | the border in lores, not periods (margin 8) | T-GEOM, T-WIDE |
| MA5 | the black fill removed (columns 666..671 keep 0xAA) | T-WIDE, T-SHORT, T-LACE |
| MA6 | the fill replicates the last published colour (ratification D1 (b)) | T-WIDE (this is the **ratified alternative**: if he answers D1 (b), M0 and MA6 swap roles) |
| MA7 | `n` not capped by `units` (reads `colour[908..911]`) | T-WIDE, T-SHORT (sentinel) |
| MA8 | the woven body ignores the margin | T-LACE |
| MA9 | `lut_on_line` keeps the standard crop | T-REPLICA |
| MA10 | `efficient_on_line` fills `x < STD_PERIODS` | T-REPLICA |
| MA11 | the copy range (242, 672) | T-COPY, T-GEOM |
| MA12 | `request_next`: (wide, `NREQ*H`) + REFUSED goes to (wide, `2*H`) | T-LADDER |
| MA13 | `request_next`: UNDERGRANT at (std, `NREQ*H`) retries | T-LADDER (termination) |
| MA14 | margin taken from the request, not the granted width (`g_req_wide ? 16 : 0` at the call site in `am_fb_rpi4_init`) | **T-INIT I5** (the call site is run: a 660-wide grant must give margin 0, the mutant gives 16), P7. *(The blind review found that the earlier "T-GEOM" could not kill it: T-GEOM calls `margin_for_width` directly and never reaches init.)* |
| MA15 | a boot line literal edited | T-BOOT, P5 |
| MA16 | a vertical change (`LINES` + 1 in the rectangle) | T-WIDE (line 300 written) |
| MA17 | the zero width readback defaults to `AM_FB_RPI4_REQ_WIDTH` (672) after a fallback request (C3) | T-INIT I6 (ii), P11 |
| MA18 | `geom_fallback` assigned on every refused leg (`= (g_req_wide ? 0 : 1)`), overwriting the first cause (C2.2) | T-INIT I4, T-BOOT, P10 |
| MA19 | the wide grant's digits not saved: the line prints `fc_virt_h`/`fc_nbuf` of the second pass (C2.1) | T-INIT I2, T-BOOT |
| MA20 | the line selected from `geom_fallback` alone: a narrow grant prints the wide form (C2.3) | T-INIT I5, T-BOOT |
| MA21 | `g_req_wide` / `g_fc_virt_req` not reset at the top of init | T-INIT I7, P9 |
| MA22 | the UNDERGRANT jump placed after the boot clear, or before `fc_nbuf` is set | P8 (structure), T-INIT I2 (requests and the final zeroed extent) |
| MA23 | the 1,024-row re-request issued from the wide state (ladder bypass), or a fourth request allowed | T-INIT I4, I9 (request lists and the bound of three) |

## 3. Re-derived where they live (§6.5; each annotated "R0550 / ADR-0058 A3", in the commit that changes the shape)

Found by grepping the terms of A3.6 in `tests/`, `tools/`, `releases/*/tests`; Gate 3 re-greps and records dispositions (the first column is the file as read at `1f50b9fd`).

| file | what pins the crop | change |
|---|---|---|
| `tests/check_display_window_spelling.sh` | (1) one definition of each STD name in `am_chipset.h`; (2) AHRM citation; (3) `BANNED='258\|897\|299\|640'` over `src` and `include`; (4) the sinks name the four STD constants; `NCROP >= 4` references to `FIRST_LINE` in `main.c` | **kept as written** (the model's window is unchanged and the sinks still name the four constants: `first`/`cols` are built from them). Added: (1b) `AM_FB_RPI4_PRES_BORDER_LORES`, `_MARGIN_PERIODS`, `_FIRST_PERIOD`, `_PERIODS` each defined once, in `src/hal/rpi4/am_fb_rpi4.h`; (2b) the `node006F` citation attached to that block; (3b) `BANNED2='242\|672\|913\|914'` over `src` and `include`, the new definitions excluded by name; (4b) `am_fb_rpi4.c` and `main.c` name `am_fb_rpi4_pres_first` and `_pres_cols`. **The `640` ban needs a check:** the fallback's `REQ_WIDTH_STD` is spelled from `AM_CHIPSET_PAL_STD_WINDOW_PERIODS`, so no literal 640 is introduced. |
| `tests/check_component_observation.sh` R17 (e) (2)-(3), `:2843-2856`, `:2997` | `guest_set_present_window(` with the four STD identifiers in order; `colour[x + AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD]` twice in `fb_on_line`; the two guards | (2) the first two identifiers stay `AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE`, `_LINES`; the last two become the calls `am_fb_rpi4_copy_first(&g_fb)`, `am_fb_rpi4_copy_periods(&g_fb)`; (3) the `colour[` index must be exactly `x + first`, twice, in `fb_on_line`, and `fb_on_line`'s body must define `first` from `am_fb_rpi4_pres_first(`; the two guards unchanged. The declared `row17_declared` entries (H and W skip the call) are unchanged in meaning; their text is re-read after the edit. |
| `releases/R0532_Window_Copy/tests/host/mutate_window_check.sh` P38, P39 | P38 edits `guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE,`; P39 rewrites `line->colour[x + AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD]` | P38 unchanged. **P39's regex and anchor are re-pointed** to `line->colour[x + first]` -> `[x + 241u]`, so it still kills (an older release's assertion amended in place because a ratified rule changed, stated in the assertion). |
| `releases/R0532_Window_Copy/tests/host/{pict_window.c, measure_di_assumptions.c}` | the copy range from the four STD constants; assumption (2) "units >= 898" | unchanged (mechanism tests, overridable by `-D`); a comment records that production now declares (242, 670) and that Gate 0 measured 908 `units` on every row. |
| `releases/R0461_Display_Fidelity_Mapping/tests/host/test_display_window.c` `:93-115` | the **model's** open periods are 258..897 and lines 44..299 | unchanged and still true (it pins the model's standard window); a one-line comment annotation that the presented rectangle is wider since A3. |
| `releases/R0546_Flip_Core/tests/host/test_fb_flip_core.c` `:30-35`, `test_publish_nohook.c` `:29-33` | hand-built 512 x 2,560 buffers, `fb.width = 640u` | **unchanged**: with `margin_periods` = 0 they exercise the fallback geometry. Annotated: "R0550: margin 0 is the standard window (the fallback's state)". New cases are in R0550's own files (T-FLIP5W). |
| `releases/R0546_Flip_Core/tests/host/flip_cut_pict.c` `:23, :69` ("512 x 640") | hash over a 512 x 640 buffer | unchanged (margin 0). |
| `releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c` | row rule at 640 wide | unchanged (margin 0); one annotation. |
| `releases/R0542_Denise_Core1_Board/tests/host/test_bf_e2e.c` `:108-109, :178`, `mutate_bf.sh` E3 | applies the window; the hash is whole-row | unchanged; run. |
| `tests/check_board_hash.sh` (12), `tests/check_interlace_gating.sh` (`:39`), `tests/check_flip_mbox.sh`, `tools/check_rpi4_boot_image.sh` | read `am_fb_rpi4.c`: `fb_on_line`'s first statement is the hash tap; one `lace` test per line; the mailbox; the image's sections | **Gate 4 acceptance rows (§4, items 7a-7c), not only a Gate 3 run:** each must print its PASS lines with the result "unchanged" on the commit that is frozen, so that a hunk that moves an anchor is found at Gate 4 and not at the freeze; amended only if they fail, with the amendment named in the Gate 4 record; the tap is not touched and the added statements are `first`/`cols` assignments, not a `lace` test. |
| `releases/R0546_Flip_Core/tests/host/mutate_interlace_gating_r0546.sh`, `check_publish_clean.sh` | text anchors in `fb_on_line` / the clean | run; any anchor on a line that moves is re-pointed. |
| `tests/check_flip_log_grammar.sh`, `check_cores_log_grammar.sh` | the boot lines | **T-GRAM** (below); **already established by running them on 2026-11-02** (below). |
| The DISABLED identity scripts: `flip_identity`, `cores_offbuild_identity`, `cores_elprof_deletion_identity`, `cores_default_identity`, `r0546_off_identity` | image bytes against historical baselines | **not re-run**: every image that links `am_fb_rpi4.c` changes by design (A3.6). The ctest registrations stay DISABLED; a comment at each is not required. The new identity row is §6. |

**T-GRAM** (`tests/` of this release, `run_grammar_check.sh`): the boot lines of §1.4 (all four forms, with and without the tail) inserted into a synthetic Kickstart capture (R0546's `old_grammars_on_flip.sh` method: a real committed capture, `releases/R0543_Cores_Default_Flip/tests/target/r0543_2_f_sota.log`, with the line inserted before the first status line) are accepted by `check_flip_log_grammar.sh`, `check_cores_log_grammar.sh` and R0543's old grammars; a line `[R0550] presented area:` with extra fields is also accepted (the prefix is the contract). **Established by running, not by reading (C9), 2026-11-02, in `/home/francesco/aminds-build/r0550-gate2/`:** (1) the four forms (the wide, the short, the refused and the narrow line, as in §1.4 without a tail) were written into the flip synthetic of `check_flip_log_grammar.sh --selftest`'s shape, once before the three `[R0546]` lines and once between `grant ok` and `started`: **all eight captures PASS FG1-FG8**; (2) the same four lines were inserted into `r0543_2_f_sota.log` and `old_grammars_on_flip.sh` was run on each: **R0535's, R0539's, R0542's, R0543's and R0546's checkers all give the same verdict on the original and on the flip-core twin, for every form**, and the same verdicts as the run with no `[R0550]` line (R0535's checker returns rc 1 with "the core lines are []" on this capture with or without the line, a pre-existing reading of an R0543-era capture that `old_grammars_on_flip.sh` itself treats as the expected verdict). **Not yet run:** the lines with the tail, and the lines produced by the real `am_fb_rpi4_geom_print` (Gate 3 runs both; the tail appends text after the prefix and the checkers read the prefix, but that is a reading until T-GRAM runs).

## 4. Acceptance on the host (what Gate 4 reads before Francesco sits)

1. `verify` green on a clean clone; the new tests registered; every amended frozen check green; the mutants of §2 each die (M0 passes).
2. **The machine diff is empty**: `git diff <base> <commit> -- src/machine include reference third_party tools golden` has no hunk. (`tools/` is included: R0549's own recipe lists `tools` as changing only by its declared files; R0550 declares none.) `check_reference_frozen.sh` unchanged, with its three patches.
3. **The host Oracle at epsilon = 0**, unchanged: `oracle_cores.sh` 233/233, and the 3,200-field export of each title `cmp`-equal to the base's (R0546 13.8). The machine objects did not change, so this proves the build, not a behaviour.
4. **T-HASH** (§2): the board Oracle's compared quantity is independent of the rectangle.
5. The calibration image, the H, W and K images and every flip variant build under `-Wall -Wextra -Werror` (`build_r0550_images.sh`, §7).
6. The identity row of §6.
7. **The frozen checks, as acceptance rows with the expected result "unchanged" (C9):** (7a) `tests/check_flip_mbox.sh`; (7b) `tests/check_board_hash.sh` (check 12: `fb_on_line`'s first statement is the hash tap); (7c) `tests/check_interlace_gating.sh` (one `lace` test per line). Each is run on the frozen commit; an amended anchor is a declared finding of Gate 4, not a surprise of the freeze. With `check_display_window_spelling.sh`, `check_component_observation.sh` R17 and R0532's `mutate_window_check.sh` (§3) they are Gate 4's "every amended or kept frozen check" row.

## 5. Spelling and guard (the summary of §3's first rows)

5.1 `check_display_window_spelling.sh` has the checks (1b), (2b), (3b), (4b) and passes; its mutants (a literal `242u` in a sink, the citation removed, a second definition of `AM_FB_RPI4_PRES_PERIODS`, a sink losing `am_fb_rpi4_pres_first`) are added to its test (the script's own selftest if it has one, else `check_presented_area.sh`'s).
5.2 No code outside `src/hal/rpi4` names `AM_FB_RPI4_PRES_*`.

## 6. Identity (which images change, and the method)

- **Byte-identical, proved:** every object file of `src/machine` (`cmp` of the members of `libaminds_machine.a` built from the base and from the commit, in fresh directories); `include/`, `reference/`, `golden/`, `tools/refexport`, `tools/oracle` (empty diff); the host Oracle's tools and outputs; `board_hash.o`, `kbd_input.o`, `am_audio_rpi4.o`, `am_sd_rpi4.o`, `smp_*.o`, `uart0.o`, `guest.o` (no edit: `cmp`-equal as objects).
- **Change, by design:** `am_fb_rpi4.o` (`fb_on_line`, `am_fb_rpi4_init`, the new functions), `main.o` (the two replicas where compiled, the Kickstart block's call and boot line, the asserts, the comments' strings), and therefore **every linked image**: the shipped Kickstart image (flip core and cut ON, cores ON), the H and W hash images, K, S, M, G, the bench variants and the calibration image. `.bss` may shift by the new field (the images differ in addresses): the comparison is therefore **by object, with relocations kept** (`objdump -dr` per function), never by image.
- **The method (R0549's "only the intended hunks differ", at object level):** `identity_objects.sh <base> <commit>` builds both in fresh directories outside every work tree under the same image name, lists the functions whose `objdump -dr` text differs, and requires them to be a subset of the declared list `tests/target/declared_functions_r0550.txt`: in `am_fb_rpi4.o`: `fb_on_line`, `am_fb_rpi4_init`, `put_config_tags`, `am_fb_rpi4_request_next`, `am_fb_rpi4_margin_for_width` (and their inlined users); in `main.o`: `efficient_on_line`, `lut_on_line`, the function holding the Kickstart block (`kernel_main` or its callee), `fc_start`'s caller **only if** the compiler inlined the new helpers into it. Gate 3 prints the actual list; one function outside the list stops Gate 3 and says so.
- **The H image recipe (R0544's):** built at the base and at the commit under R0544's name and the same diskette, with the 40-hex id replaced on both sides; the set of differing functions must be the same list, and `board_hash.o` and `smp_den_*` `cmp`-equal. This is the proof that the board Oracle's half cannot move (§4.4 proves it by test).
- `declared_hal_files_r0550.txt` (this release's list, the shape of R0546's): `src/hal/rpi4/am_fb_rpi4.h`, `am_fb_rpi4.c`, `main.c`, and, annotation only, `flip_cal.c`. The rule script's machine check refuses a `src/machine` hunk and a `src/hal` file outside the list.

## 7. The image recipe (`tests/target/build_r0550_images.sh <commit> <out-dir> [declared-machine-files]`)

R0549's `build_r0549_images.sh` is the pattern, unchanged in discipline: a clean `git clone` at the commit outside every work tree, fresh named build directories, ROM and diskettes read in place (`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`; diskette names, never copied), `tools/check_rpi4_boot_image.sh` on every image, names of equal length (13 characters), sizes and sha256 to `tests/target/r0550_images.txt`.

| arm | name | options | disk | build dir |
|---|---|---|---|---|
| **P** | `r0550-bench-p` | the default Kickstart image: the ROM alone (flip core and cut ON, cores ON by the computed defaults; **no research option**) | *State of the Art*, *Capricorn One*, *Workbench 1.3* (three images) | `build-r0550-p-<title>` |
| **K** | (the same image as P for *State of the Art*) | the keyboard boot on the new image uses P's *State of the Art* kernel | | |
| **C** | `/home/francesco/aminds-target-images/kernel8-r0549-shipped.img` | the control: not built; its sha256 (`2390fd8dd6268cc636d7c5849a006efd34071741bf781d79c90b5e67b6c4092f`) is checked against `SHA256SUMS` | *State of the Art* | |

Checks, each a PASS/FAIL line: the configure witness (`R0546 flip: ON, cut: ON, cal: OFF`, `R0542 cores: ON`), the banner (name, `disk=`), the boot line literals present in the image (`grep -a`), `tools/check_rpi4_boot_image.sh`, the machine diff against the base (**empty**; if the sitting is joint with R0551 the optional third argument is R0551's declared machine-file list, and the diff must equal it exactly, as `build_r0549_images.sh` does for R0549's six files), the object-level identity row of §6, and the image `-Wall -Wextra -Werror`. **H images are not built for the sitting** (Q6 (a): no board Oracle boot; §4.4 and §6 prove it on the host); they are built at Gate 4 for the identity row only.

## 8. The reading rule, declared BEFORE any capture

**The sitting is Francesco's alone; the session writes the run sheet and stops** (CLAUDE.md, the one named exception). Nothing in this specification simulates it. **Five boots (his Q6 (a)):**

| # | image | title | stop | note |
|---|---|---|---|---|
| **P1** | P | *State of the Art* | `t=260` | the picture; the music; the finale |
| **P2** | P | *Capricorn One* | `t=250` | the orange scene at about 225-235 s (fields 11,198-11,795); the earlier scene at about 177-197 s is **not** expected to change (vertical, Q2 (a)) |
| **P3** | P | *Workbench 1.3* | `t=200` | the standard screen, centred |
| **P4** | P | *State of the Art*, RP2040 connected, **keyboard boot** | `t=180` | the mouse moved during the music (R-KBD-SOTA) |
| **P5** | C | *State of the Art*, RP2040 connected, **control** | `t=180` | the same script as P4 on R0549's shipped image |

The write test is **not** part of it, as at R0549 (he declined it; no kernel is built for it). No H boot.

**Reads, in this order; the first row that applies decides. A row "applies" only when one of its deciding bullets fires (a STOP, a PARTIAL or a NOT WIDENED); a row whose bullets are all non-deciding (row 6's "pre-exists" and "both all 0", row 7's `right_strip: none|thin`) does not apply, and reading continues to the next row and to the PASS test** (the style of R0546 11.4 / ADR-0084 D12.4). Valid captures: complete to the stop, banner `r0550-bench-p` with `flip-core=on flip-cut=on` (P) or `r0549-bench-f` (C), no `cores:` research block, `disk=` as listed, an invalid boot (an `ejected` disk, a wrong disk, a power cut) is repeated **once**; a second invalid capture is a STOP.

1. **Hard stop (STOP, send the capture, do not repeat): any `FATAL`/`WARNING` line; `throttled` other than `0x00000000` on any status line of P1-P3; ` flip: refused` or ` flip: torn`; on P1-P3 the last status line's `fstall`, `fmis`, `mix` not all 0; `ratio` below 100 on any status line after `t=30`.** (The first violating line is printed.)
2. **The grant (read from the first lines, before the picture):** the boot line `[R0550] presented area: 672 x 512 ...` and ` flip: on n=5` on the first status line -> continue. The boot line `... 640 x 512 (the standard window only) ...` or `n` other than 5 -> **NOT WIDENED**: the fallback of A3.D5 worked or the grant failed; R0550 delivered no wider picture; **the session reports to Francesco; no picture judgement is made**; the sitting's other boots are still run if the picture is the old one and tearing is gone (they are R0549's reading, repeated). A missing boot line is an invalid image (repeat once). An init failure (no picture, `R-PA-REGRANT`) is a STOP.
3. **No statement** (`statement.txt` absent or a key missing) -> not a pass. Silence is not consent.
4. **Tearing** not `gone` on any of P1-P3 -> STOP (R0546's closed result is the bar: "sparito").
5. **Picture or sound not as usual**, stutter or flashing, `firmware_same: no` -> STOP / not read (as R0546 11.4 rows 2, 5, 9).
6. **The keyboard comparison (P4 against P5).** Validity: on each, `kbd_present=true` and `kbd_packets` strictly increasing in at least **8 of the status windows between `t=20` and `t=170`** (a validity floor, not a threshold: the sheet asks for movement in about half of every 20 s, which makes at least a quarter of the 30 windows carry traffic; a boot that fails it is repeated once). Then, on the last line of each, the loss counters `uart_rx_overruns`, `kbd_seq_gaps`, `kbd_bad_sync`, `kbd_bad_frame`, `in_refused`:
   - P5 all 0 and P4 any > 0 -> **STOP**. **Attribution depends on the image P4 ran on (C5):** if P4 ran on the **R0550-alone image** (`r0550-bench-p`, which differs from the control P5 by R0550 alone), the finding reads "**R0550 introduced the loss**" (R-KBD-SOTA becomes a finding about the geometry; returned to Francesco); if P4 ran on the **integrated image** (R0551 + R0550, §9.1), it differs from P5 by both changes and the finding reads "**this image introduced the loss**": the session reports it **without naming R0550 or R0551**, and says which of the two can be separated by the other boots (R0551's own keyboard boot on the Denise-only image, if its part has one: a loss there and not on P5 names R0551; a loss on P4 only names the combination or R0550). The comparison is read on a pair where only one change differs from the control, or the row says both.
   - P5 > 0 and P4 <= P5 on every counter -> the loss **pre-exists**; R-KBD-SOTA confirmed, owner R-HOOK-L2; R0550 is not blamed;
   - P5 > 0 and P4 > P5 on some counter -> **PARTIAL** (reported, not accepted by the session);
   - both all 0 -> "no loss seen in one boot each with the mouse moved" (never "proved absent").
7. **The picture, by his statement** (fixed keys, §9.3): `capricorn_p_whole: no`, or `wb13_centred: no`, or `sota_more_border: no` -> **PARTIAL** (the area is not what A3 says; returned). `right_strip: obvious` -> **PARTIAL** (ratification D1's (a) judged wrong: (b) or (c) is then Francesco's decision). `right_strip: none|thin` is as designed.
8. **PASS**: rows 1-7 do not apply and the keys read `capricorn_p_whole: yes`, `wb13_centred: yes`, `sota_more_border: yes`, `right_strip: none|thin`, tearing `gone` on all three, `picture_sound_usual: yes`, `stutter_or_flashing_seen: no`, `lag_noticed: no`, `firmware_same: yes`; the speed bar held (`ratio=100`, `throttled=0` on every line of P1-P3). **PASS closes R-CAPRI-LEFTCOL's horizontal half and D6.2 horizontally, and records R-KBD-SOTA's reading (row 6).** A `lag_noticed: yes` beside it is "PASS, reopened" and waits for his word.

**8.K1 Amendment K1 to row 6 (2026-11-07, written before P4's repeat and P5 were captured; the session's correction of its own rule, recorded, not a change made after reading P5).** Two defects of row 6 as first written, found on the joint visit's first P4 (`int_p4_kbd_sota.log`, 2026-11-06):
- **Validity read `kbd_present=true`, which a mouse alone never gives.** The RP2040 sends STATUS attached only from the keyboard branch of `tuh_hid_mount_cb` (`firmware/rp2040/src/main.c`); a mouse sends a pointer status that the status line does not print. Francesco has one USB port (his words, 2026-11-06: "al momento ho solo un aporta USB e posso collegare solo un dispositivo alla volta") and the measurement R-KBD-SOTA asks for is the mouse's (the register row: "the mouse moved during the music"), so the boots carry the mouse alone and no key. And `kbd_packets` rises in every window at rest (the RP2040's traffic: 629..640 packets per 5 s on both P4 captures), so "strictly increasing" proved no movement. **Now:** `kbd_present` is not read; the rest level is the highest of the three 5 s windows ending at t=10, 15, 20 (before the sheet's movement starts; the window ending at t=5 counts from the boot); a window ending at t=25..170 carries movement when its rise exceeds the rest level by more than 10 % (integers: 10 x rise > 11 x rest). 10 % is about six times the rest windows' spread (1.7 %) and below the smallest movement window read (739 against 630, 17 %). The floor stays 8 windows. A capture without the three rest windows, without the line at t=20 or ending before t=170 is invalid.
- **The loss was read on the last line, so a byte lost at the boot decided.** The first P4 lost one byte before t=5 (`uart_rx_overruns=1` from its first status line, before any movement). **Now:** each loss counter is read as its rise from the line at t=20 to the last line at or before t=170 (the music with the mouse moved); the count at t=20 is printed as the boot's, never deciding. Row 6's four cases are unchanged on these rises.
Both readers carry K1 independently (`presented_area_reading.py`, `presented_area_reading_2.sh`); ten self-test cases and six mutants are added, the mutant "the keyboard windows counted from t=5" became equivalent under K1 and was replaced by "the rest windows moved to end at 15, 20, 25" (40 mutants, every one killed; 79 cases, both readers agree). Under K1 the first P4 is invalid (4 movement windows, floor 8) and was repeated (`int_p4b_kbd_sota.log`, 2026-11-07: 24 movement windows, no loss at boot or in the music).

**8.B1 Amendment B1 to rows 7 and 8 (2026-11-07), Francesco's decision R0550 Q-BORDO, AFTER the captures and his statement, recorded as such.** His answer on *State of the Art*'s border was "non si distingue" (2026-11-06), which is not one of `sota_more_border`'s words; the session did not map it and put the question to him. Its reason: the Amiga's border is COLOR00, and on *State of the Art* COLOR00 is black on 20 of P1's 50 status lines (24 of 54 on the repeat `int_p1b_sota.log`) and near-black on 14 more (`$0001`, `$0006`, `$0102`, `$0104`), so 8 black lores pixels beside the black surround cannot be told; the question asked of that title a proof it cannot give (the session wrote it). The proof it sought, the 8 lores pixels each side, he saw elsewhere: on *Workbench 1.3* the title bar stops short of the edge on both sides, the bands equal and blue (COLOR00 `$005A` on P3), which the old 640-wide crop never showed (his words, 2026-11-06: "Mi correggo: sul workbench la barra bianca in alto non copre tutta la lunghezza", then "1. SI; 2. SI; 3: blu" to: both sides? equal? which colour?), and *Capricorn One*'s "p" whole. **His decision, verbatim (2026-11-07, the text of option a):** "ggiungo alla regola la risposta «non si distingue». Vale solo quando il bordo ha lo stesso colore del contorno: su State of the Art il fondo è nero in 20 delle 50 letture di P1 e quasi nero in altre 14, quindi 8 punti neri accanto al nero non si possono vedere. Come prova del bordo in più conto quello che hai visto tu: le fasce blu uguali ai due lati su Workbench, che col riquadro di prima non c'erano, e la «p» intera su Capricorn One. Con questo l'insieme 2 si legge PASS." **Now:** `sota_more_border` takes a third word, `indistinct`; a new optional key `wb13_border_bands: yes|no` (the border's bands on *Workbench 1.3*, equal on both sides); `indistinct` does not fire row 7 only beside `wb13_border_bands: yes` and `capricorn_p_whole: yes` (row 7 already fires on `capricorn_p_whole: no`); without the bands it is row 7, PARTIAL, as `no` is. Row 8's PASS reads `sota_more_border: yes`, or `indistinct` with the bands. The colour condition ("vale solo quando il bordo ha lo stesso colore del contorno") is carried by this record and the counts above, not computed by the readers: no perceptual threshold on COLOR00 is sourced, and inventing one would be magic (§7.2). Both readers carry B1 independently; six cases and three mutants are added (85 cases; 43 mutants, every one killed).

PARTIAL and NOT WIDENED are reported to Francesco and never accepted by the session. The reading script is `tests/target/presented_area_reading.py` (with a Perl second reader `presented_area_reading_2.sh`; both with `--selftest`; the two agree to the digit on every committed synthetic case; mutants in `mutate_presented_reading.sh`: a threshold moved, row order swapped, a key ignored, P4 and P5 swapped). It imports R0543's capture strip and grammar checkers by path, without editing them (as R0546's `flip_sitting_rule.py` does). **It reads words, not prose**: if his words fit no key the session asks which key he means; it never maps them (R0546 11.5).

## 9. The board run sheet: the draft (Italian; the final is `tests/target/run_sheet.md`, written at Gate 3 after ratification)

### 9.1 How the sections merge with R0551's sheet (his R0551 Q7 (a): one visit, two image sets)

Everything below is written as a **self-contained block labelled "Parte P"**; its boots are **P1-P5** and its images `r0550-bench-p`. R0551's block is labelled "Parte R", its boots R1-Rn. A joint sheet is the concatenation: first the preamble (once), then "Parte R" (R0551's Denise correction alone), then "Parte P" on the integrated image. **Rules that keep the merge mechanical:** (i) no boot number is shared; (ii) each part names its own images, sha256 and capture names; (iii) P's reading reads only status-line counters and his answers about the picture, which do not depend on the machine's behaviour, so P1-P3 can be run on the **integrated image** (R0551 + R0550) without changing a rule; the sheet then states, once, that "the immagine P è quella integrata"; (iv) P5 always uses R0549's shipped image as the control, whatever P1-P4 use; (v) the preamble (kernels, firmware, `config.txt`, cattura) is the same text in both and appears once. **What the joint sitting costs (C5):** on his R0551 Q7 (a) one visit has two image sets, the Denise correction alone first and then the integrated image. P1-P3 read the picture and status counters, which do not depend on which of the two changed. **P4 does:** run on the integrated image it can no longer say "R0550" if it finds a loss (row 6), and the keyboard comparison is cleanest when P4 uses the R0550-alone image (`r0550-bench-p`) against the control P5 (one change apart). If the visit has only the Denise-only and the integrated sets, P4 is read as "this image" and the sheet says so once, beside the statement "l'immagine P è quella integrata".

### 9.2 Bozza della Parte P

```
# Parte P: l'area mostrata (R0550), circa 40 minuti

Che cos'è. È la prova sulla scheda dell'area che hai deciso il 2 novembre
("R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c"): la finestra standard più 8 punti
di bordo per lato, come dice il manuale (AHRM, node006F). Dovresti vedere la "p"
della schermata arancione di Capricorn One intera.

La seduta è tua e solo tua. Io non la faccio e non la simulo. Se qualcosa si
ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.

Firmware e scheda: come al 1 novembre (start4.elf del 6 ottobre, lo stesso
config.txt, nessun armstub*.bin). I dischi in /aminds/disks/ sono copie.

I kernel (da copiare come kernel8.img; controllali con sha256sum -c SHA256SUMS):
 P1 kernel8-r0550-p1-sota.img      State of the Art       fermati a t=260
 P2 kernel8-r0550-p2-capricorn.img Capricorn One          fermati a t=250
 P3 kernel8-r0550-p3-wb13.img      Workbench 1.3          fermati a t=200
 P4 kernel8-r0550-p1-sota.img      State of the Art + tastiera   fermati a t=180
 P5 kernel8-r0549-shipped.img      State of the Art + tastiera (riferimento)  t=180
Nel banner (prima riga della cattura): r0550-bench-p, con flip-core=on flip-cut=on
(P5: r0549-bench-f).

PRIMO MINUTO di ogni avvio da P1 a P4: guarda la cattura. Deve esserci la riga
  [R0550] presented area: 672 x 512 ...
e, sulla prima riga di stato, "flip: on n=5". Se leggi "640 x 512 (the standard
window only)" o "n=" diverso da 5, l'immagine è tornata da sola all'area di prima
(Q4 a): non è un errore, è il risultato. Lascia andare l'avvio e dimmelo.

Che cosa guardare
 P1 State of the Art: i bordi sinistro e destro hanno 8 punti in più di prima
    (confronta con P5, che è la stessa scena sull'immagine di prima). In alto e
    in basso NON cambia niente (Q2 a). A destra, in fondo, può esserci una
    striscia nera sottilissima (circa 8 pixel sul pannello): è prevista.
 P2 Capricorn One, la schermata arancione intorno a t=225-235: la "p" della
    scritta è intera? Il logo e il riquadro restano tagliati a sinistra (di 16 e
    24 punti): è previsto, è come su un monitor regolato. Nota: la "p" ha solo
    2 punti di margine, quindi è il controllo più sensibile.
 P3 Workbench 1.3: la schermata è centrata, con il blu intorno? Una striscia
    nera sottile a destra è prevista.
 P4/P5: dal secondo 20 muovi il mouse a lungo (movimenti ampi e veloci) per 10
    secondi, fermati 10 secondi, ripeti fino a t=170; ogni tanto premi un tasto.
    Stessa cosa in tutte e due. Non devi guardare niente: leggo i contatori.
 Tutti: tearing (era sparito), scatti o lampi, immagine in ritardo.

Che cosa ferma la seduta (non ripetere, mandami la cattura): un blocco o una
riga FATAL o WARNING; "throttled" diverso da 0x00000000; "flip: refused";
un'immagine o un suono molto diversi dal solito.

Le tue risposte (dopo P3), con parole tue; io leggo questi punti:
 - Capricorn One: la "p" è intera: sì / no.
 - State of the Art: vedo più bordo a sinistra e a destra di prima: sì / no.
 - Workbench 1.3: la schermata è centrata: sì / no.
 - La striscia nera a destra: nessuna / sottile / evidente.
 - Il tearing, su ciascuno dei tre: sparito / meno / come prima / peggio.
 - Immagine e suono come al solito: sì / no. Scatti o lampi: sì / no.
   Immagine in ritardo: sì / no. Firmware ancora quello del 6 ottobre: sì / no.
```
(The final sheet adds the sha256, the capture commands and the pause "aspetti il mio messaggio" only if boot P1's first minute shows the fallback.)

### 9.3 `statement.txt` (fixed keys; the session copies his words in `note` verbatim, in Italian)

`capricorn_p_whole: yes|no`, `sota_more_border: yes|no`, `wb13_centred: yes|no`, `right_strip: none|thin|obvious`, `sota_tearing: gone|less|as-before|worse`, `capricorn_tearing: ...`, `wb13_tearing: ...` (the worst decides, in the order gone, less, as-before, worse), `picture_sound_usual: yes|no`, `stutter_or_flashing_seen: yes|no`, `lag_noticed: yes|no`, `firmware_same: yes|no`, `note: <free text>`.

## 10. Gate 4 and what is unsettled

**Gate 4 (host):** §4. **Gate 4 (board): Francesco alone.** Gate 5 (the freeze): registers (R-CAPRI-LEFTCOL, R-KBD-SOTA, the A3.8 rows), `CLAUDE.md` item 1, the delivery directory (the P images; the previous image removed as the substitute rule says), the tag if any is his.

**Unsettled, named, not decided:**
- **The firmware's cap** (rows or bytes) at 672 x 512: if bytes, the grant is 4 buffers and the fallback fires; the release then delivers nothing and Francesco decides the next idea (e.g. a different pixel format, R0441, rejected for exactness). Only the board says.
- **The init ladder on the board** (A3.D5): the host runs `am_fb_rpi4_init` against a fake firmware (T-INIT) and pins the call sites structurally (P7-P11); what the real firmware answers is the board's. **The request size** (3,072 or 2,560 rows) is question D4; the specification is written for both values.
- **The second request after a granted one** (A3.D5, R-PA-REGRANT): untestable on the host against the real firmware; exercised on the board only if the fallback fires.
- **The scale at 1280 x 720** (945 x 720 expected); read from the photograph.
- **The cost on core 0** (+5 % of the draw, +0.4 capacity point projected): read by `ratio` and `fstall`.
- **Whether `board_hash.c` links in the host test** (T-HASH): Gate 3 settles it and says which harness ran.
- **The object-level identity method** (§6) has not been run: Gate 3 derives the declared function list by running it.

**What Gate 2 should attack:** (1) A3.3's items 1-2 (the PAL reading of an NTSC figure; the 368 reconciliation), the places the amendment is least sourced; (2) the six-column rule against D3's "adds nothing" and against C-PC1; (3) `request_next`'s table against ADR-0084 D3.8 (the ordering: std 3,072 rows before the 1,024-row re-request), and the termination argument; **(3b, for the second attempt) T-INIT's fake firmware against the real init (does the fake advance on the right messages; is each of I1-I10 reachable; does MA14 now die);** (4) the claim that no frozen test changes meaning (margin 0), and the P39 re-point; (5) T-REPLICA's extraction against a replica with a differently named local; (6) the reading rule's rows, especially row 6's validity floor and the order of rows 2 and 4; (7) the merge rules of 9.1 against R0551's actual sheet once it exists; (8) A3.6's byte-cap arithmetic (2,438 rows) and the copy-range clip (242 + 670).
