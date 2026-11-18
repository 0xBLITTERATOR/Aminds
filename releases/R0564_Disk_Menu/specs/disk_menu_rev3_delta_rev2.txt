# SPEC - R0564 *The Disk Menu*, revision 3 DELTA, revision 2 (the sections that change under ADR-0086 Amendment A1)

**Status:** draft, 2026-11-17, delta revision 2. It applies the blind Gate 2 of A1 (`releases/R0564_Disk_Menu/docs/gate2_a1_review.md`, PASS WITH CONDITIONS; this delta takes C-1, C-2, C-4, C-5, C-8, C-9, C-10, and the notes that touch it). It is PROPOSED with Amendment A1 revision 2 (`releases/R0564_Disk_Menu/docs/adr_0086_amendment_a1_rev2.txt`) and is not applied to `specs/disk_menu.md` until A1 is ratified. Revision 2 of the spec (`specs/disk_menu.md` at `debbe2be`) stands for every section not named here. Delta revision 1 is `specs/disk_menu_rev3_delta.txt` at `6ce349e6`.
**Model in force:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent at the main session's request; configured effort high. This is a rule-14 deviation, recorded: Gate 1's default is Sonnet, and the delta carries Gate 3's evidence.
**Refines:** ADR-0086 as amended by A1 revision 2 (his choice *"S: scambio a pannello visibile (Recommended)"*, 2026-11-17).
**Citations:** of the base tree `a2b1e900` (= `main`'s `src/`) unless a commit is named; re-grepped by `releases/R0564_Disk_Menu/docs/verify_citations_a1.sh`.

Each block below replaces the named part of the spec's revision 2 whole.

---

## Header (replaces the Status line's first sentence)

**Status:** Gate 1, **revision 3** (2026-11-17), after T-ID's failure at Gate 3 (`releases/R0564_Disk_Menu/docs/gate3/gate3_record.txt` section 1) and his choice of option S (ADR-0086 Amendment A1). Revision 2 is `specs/disk_menu.md` at `debbe2be`.

## Section 1, the table: one row added after G1-12

| # | ADR place | What Gate 1 chooses | Choice | Reason | Spec section |
|---|---|---|---|---|---|
| G1-13 | A1.1, A1.3, A1.4, A1.6 | The names and the wiring of the switch | functions `fb_on_line_panel`, `fb_on_line_panel_c0p` (probe images only); `am_fb_rpi4_panel_attach(fb, p, sink)`; **four** `[wiring]` members `panel_sink`, `panel_line_closed`, `panel_line_open`, `panel_base` (6.2) | the driver keeps every function pointer it switches; `main.c` passes the sink's address once | 6.2, 6.4 |

Row G1-11's reason column now reads: "A1.7's identity form, not the loop comparison".

## 6.2 (replaced whole): `am_fb_rpi4.{c,h}`: constants, state, the panel line function, the switch

**Constants:** unchanged from revision 2 (`AM_FB_PANEL_*` spelled once in `am_fb_rpi4.h`), plus `AM_FB_PANEL_SHOWN_X 0x80000000u` (already at `c04efd0b`).

**`fb_on_line` (`am_fb_rpi4.c:890`) is not edited.** The `#ifdef AMINDS_DISK_MENU` block that `c04efd0b` added after `row = …` is removed, and so is `fb_panel_line`. T-ID (f) checks the text against `a2b1e900`'s.

**State:** members at the end of `am_fb_rpi4_t`, outside every `#ifdef` (R0550's rule; a zero struct means "no panel"). Three panel members, as revision 2, and **four `[wiring]` pointers** (C-9):

```c
struct am_fb_panel *panel;              /* NULL: no panel attached; set once at wiring */
uint32_t panel_top_x;                   /* LATCHED: 0 hidden; shown AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X */
uint32_t panel_buf;                     /* LATCHED buffer index */
am_display_sink_t *panel_sink;          /* [wiring] the sink whose on_line member the latch switches; NULL: no switch */
am_display_line_fn panel_line_closed;   /* [wiring] the sink's on_line as am_fb_rpi4_sink built it (fb_on_line, or fb_on_line_c0p) */
am_display_line_fn panel_line_open;     /* [wiring] fb_on_line_panel, or fb_on_line_panel_c0p (probe images) */
am_display_line_fn panel_base;          /* [wiring] the base the panel function draws through: fb_on_line, unbracketed */
```

**The panel line function** (`static`, under `AMINDS_DISK_MENU`, placed after `fb_on_line` in the file; T-ID (d) checks the entry modulo 64, which LTO's placement decides, N-2):

```c
static void fb_on_line_panel(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    if (fb == NULL) return;        /* UNREACHABLE (N-4): the sink's ctx is the driver (am_fb_rpi4_sink, s.ctx = fb), and the latch installs
                                      this function on that sink only; it is the one path that would skip the base's frame-hash tap */
    fb->panel_base(ctx, line);     /* the base, through the pointer ONLY: no direct call to fb_on_line (A1.1; T-ID (e)) */
    if (!fb->ready || line == NULL || fb->panel == NULL) return;
    /* top, as fb_on_line computes it (window row, LACE weave); return outside the window */
    if ((top - (fb->panel_top_x ^ AM_FB_PANEL_SHOWN_X)) >= AM_FB_PANEL_H) return;   /* not a panel row */
    /* back_off and row, as fb_on_line computes them (started mode: fc.d; not started and double-buffered: back_parity's half;
       single-buffered: 0), WITHOUT fc_rows_after_marker's increment (the base already counted the row); T-PANEL pins both (C-8) */
    /* px0 = (pres_cols - AM_FB_PANEL_W) / 2; src = buf[panel_buf] + ((top - AM_FB_PANEL_TOP) >> 1) * AM_FB_PANEL_W */
    /* LACE set: row's [px0, px0 + 640) = pal[src[x]]; LACE clear: row and row + pitch with the same values (two explicit loops, no
       per-pixel test) */
}
```

- **The pixel rule** equals revision 2's five ranges (A1.1).
- **The frame hash:** the base's first statement (`am_fb_rpi4.c:908`) runs before every panel store.
- **Probe images (`AM_CORES_C0P`):** `fb_on_line_panel_c0p(ctx, line)` = `t0 = c0p_begin(); fb_on_line_panel(ctx, line); c0p_end_inner(C0P_DRAW, t0);`, the form of `fb_on_line_c0p` (`am_fb_rpi4.c:1044-1049`). `panel_base` is the unbracketed `fb_on_line` in every image, so `C0P_DRAW` brackets once a line, menu closed or open.
- **The R-PO stage's replica sinks** do not get the panel (unchanged).

## 6.4: what changes

- **The attach becomes `void am_fb_rpi4_panel_attach(am_fb_rpi4_t *fb, am_fb_panel_t *p, am_display_sink_t *sink);`** (wiring, after `am_fb_rpi4_init` and after the sink was filled).
  - It sets `fb->panel`, `p->pal` and `p->fits`, as now.
  - It sets `fb->panel_sink = sink`, `fb->panel_line_closed = sink->on_line`, `fb->panel_line_open = fb_on_line_panel` (`_c0p` in probe images) and `fb->panel_base = fb_on_line`.
  - `main.c` calls it once, `am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink);`, after `g_fb_sink = am_fb_rpi4_sink(&g_fb);` (`main.c:4028`) and before `guest_run_kickstart` (`main.c:4050`).
- **The latch gains one statement, after `fb->panel_buf = …`:**

  ```
  if (fb->panel_sink != NULL) fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;
  ```

  - It writes the `on_line` member only, never `on_frame` or `ctx`, and never NULL (the two values are set at wiring).
  - The call points are unchanged: `ks_cut`'s lace gate after `fc0_cut` (`main.c:2097-2098`), and `gov_present_gated`'s gate after the flip or `fc_cut_publish` (`main.c:1436-1453`).
- **The exact write list (C-12, extended):**
  - the two latched words, every latch;
  - **the sink's `on_line` member, every latch (a HAL object, `g_fb_sink`, `main.c:830`)**;
  - `back` and `lseq` after a completed render;
  - in the `Inserting` flow only, `latched_mark`, `carried`, `published_nf` and `row_latch_head`.
- **The dated corrections, rewritten with this list:** `ks_cut`'s comment (as `c04efd0b` wrote it) and ADR-0084's note at `0084:311` (Amends row 23a). The second was not applied at Gate 3, an omission of `c04efd0b` recorded here; A1's ratification applies it.
- **Unchanged:** `am_fb_rpi4_panel_row_published` and the render's functions.

## 9: the option's lists

- **"Under the option"** replaces "`fb_on_line`'s per-line test and `fb_panel_line`" with "`fb_on_line_panel` (and `_c0p`), the switch in the latch".
- **"Unconditional"** gains the four `[wiring]` members of 6.2; like every member they are outside the `#ifdef`.
- **The option's help text** (`src/hal/rpi4/CMakeLists.txt`, the `AMINDS_DISK_MENU` option) replaces "the per-line test" with "the sink switch" (N-6).

## 10.2: three rows replaced

**T-PANEL**
- **File:** `test_dm_panel.c` + `run_panel_tests.sh`: the scratch copy of `am_fb_rpi4.c` through R0550's `common.sh` `build_driver`, three builds as revision 2, with the base pinned as revision 2's C-9 (`ref/am_fb_rpi4_base.{c,h}`, sha256 and blob as stated there).
- **Closed:** after every latch with the panel hidden, the sink's `on_line` equals `panel_line_closed`, and the rows drawn equal the pinned base's.
- **Open:** every row's bytes equal the base function's except `[px0, px1)` of rows 128..383, which hold the panel's palette values: at 672 and 640 wide, LACE clear and set, short lines, both parities.
- **The copy's re-derived facts (C-8), in each of the three builds:**
  - the panel bytes land in the buffer the base drew into (started mode: `fc.d`; not started and double-buffered: `back_parity`'s half; single-buffered: buffer 0), and no other buffer's bytes change;
  - `fc_rows_after_marker[fc.d]` rises by exactly 1 per window row, menu open or closed.
- **The switch:** `on_line` changes only at a latch (a render between two latches changes neither it nor `panel_buf`), `on_frame` and `ctx` never change, and a grant without `fits` never switches.
- **Also:** the stale masks as revision 2 (*k* = 1, 2, up to 8; *k·c + c*, at most 16); never half a panel in the flip builds; `am_fb_rpi4_panel_row_published`, both rules, never early.
- **Pass rule:** 0 failures in each build.

**T-HASH**
- **File:** `test_dm_hash.c`.
- **Asserts:** the `bh_frame_row` stream is identical with the menu open and closed over a field. That is now by construction: the tap is the base's first statement and the panel function calls the base first; its `ctx == NULL` return is unreachable (6.2). Also `tests/check_board_hash.sh` (12) (`:333-362`) is re-run.
- **Pass rule:** stream equality; the check passes.

**T-ID**
- **File:** `check_fb_on_line_identity.sh --identity BASE_ELF BASE_IMG ON_ELF ON_SRC`, with `tid_identity.py` (both at the commit of this delta).
- **Asserts:** A1.7 (a)-(f):
  - (a) the base `kernel8.img` byte-identical to the shipped file, else not run;
  - (b) exactly one symbol `^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$` in each ELF's symbol table;
  - (c) the same instruction count, every word equal raw except data-address words, which must give the same masked word and the same symbol+offset through each ELF's symbol table;
  - (d) the same entry modulo 64;
  - (e) no branch of any kind from another function to the entry;
  - (f) `fb_on_line`'s source text equal to `a2b1e900`'s.
- **The selftest** (`--selftest-identity`) passes the base and fails nine mutants: one register; the entry moved by 8; a `bl` and a `b` to the entry from another function; the clones `.isra.0` and `.cold.0`; the data pair re-pointed to another `.bss` symbol and at +4; one added instruction.
- **Pass rule:** (a)-(f) hold; a failure returns the release to Gate 1. Gate 3 runs it as soon as the switch is coded (N-3).

The evidence for this form: `releases/R0564_Disk_Menu/docs/gate3/tid/identity_selftest.txt` and `identity_verdict_S3.txt` (PASS: 128 instructions, 4 data-address words resolving to `g_xrgb_lut+0x0` in both builds, entry `0x809d0` in both).

## 10.3: rows changed or added

| check | action |
|---|---|
| `tests/check_board_hash.sh` (12), `:333-362` | **still holds, unchanged**: `fb_on_line`'s first statement is the tap, and `fb_on_line` is not edited |
| T-ID's scripts | `releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh` (`--identity`, `--selftest-identity`) and `tid_identity.py`; `tid_compare.py` and the script's loop mode are kept only as the record of the ratified form's failure; registered in ctest with the R0564 tests (the identity selftest in `verify`; the identity comparison by name, since it needs the two board ELFs, as R0559's image checks do) |
| **`tests/check_component_observation.sh` R16 (g), a new rule (iii)** (C-5; ADR-0086 A1 Amends 23c) | (iii) in `am_fb_rpi4.c`, the only assignment to a sink's `on_line` member through `panel_sink` is in `am_fb_rpi4_panel_latch`, and its value is `panel_line_open` or `panel_line_closed`; no assignment to `panel_sink->on_frame` or `panel_sink->ctx` anywhere; `panel_line_open`, `panel_line_closed`, `panel_base` and `panel_sink` assigned only in `am_fb_rpi4_panel_attach`; and R16 (g) (ii)'s rules unchanged. **Mutation-tested like R16's others**, each mutant must fail: a write of `panel_sink->on_frame`; a second writer of `->on_line` (in `fb_on_line_panel`); a third value written (`panel_sink->on_line = fb_on_line`); `panel_sink` assigned outside the attach |
| R0559's `tests/target/check_audio_loop_split.sh` (ctest `r0559_audio_loop_split`, `CMakeLists.txt:4067`) | **re-run on every R0564 image**: the guard of Context 7's class for the audio loop |
| `releases/R0564_Disk_Menu/tests/host/image_compare.py` | **evidence, not a gate**: re-run on the images of the sitting, the output committed beside the run sheet (A1.8's boot 2 failure rule uses it) |

## 11: boots 2 and 4

- **Boot 2**, `kernel8-r0564-f.img`, *Spooky Town*, menu never opened.
  - **What it shows:** `fb_on_line` is the shipped one (T-ID); the rest of core 0's code is not (A1 Context 7). Rule L in every window and `throttled` 0, against F1's worst of -2,546 us.
  - **The failure rule (C-4):** a window below -5,000 us with the menu closed, T-ID having passed, puts the cost outside `fb_on_line`, in the code generation of unedited functions. Back to Gate 1 with `image_compare.py` re-made for the sat image.
- **Boot 4**, `kernel8-r0564-p.img`, *Spooky Town*, menu opened through t = 30-45, moved, closed.
  - **What it shows:**
    - `C0P_DRAW` with the menu open against closed (one bracket a line in both): the added copy, computed +3,980..4,389 cycles a covered line with LACE clear;
    - rule L in every window with the menu open, including the open's and the first change's fields (computed 680..750 us);
    - his approval of the glyphs, in his words.
  - **The failure rule:** as Question A1-2 decides. Under (a), a rule-L failure with the menu open returns to Gate 1, where F is the recorded alternative.

## 12: 12.1 gains two items

11. **R-DM-COST, restated by A1.8:** the menu-open cost is an added copy, computed +340..375 us a field with LACE clear (+170..187 under LACE), and 680..750 us in the open's and the first change's fields. Boot 4 reads it.
12. **R-DM-SINGLEBUF, restated by A1.9:** on a single-buffered grant each covered row holds Denise's pixels between the base's stores and the copy, every field; scan-out can show them as a speckle inside the panel. Flip images are unaffected.

## 13: revision log (revision 3)

| item | disposition | what changed, where |
|---|---|---|
| T-ID FAIL (Gate 3, `c04efd0b`) | ADR-0086 A1 (his "S") | 6.2 replaced; 6.4; 9; 10.2 T-PANEL, T-HASH, T-ID; 10.3; 11 boots 2 and 4; 12.1 items 11-12 |
| delta revision 2 | the blind Gate 2 of A1 | C-1, C-2 (10.2 T-ID: the identity form, the instrument and its nine mutants); C-4 (11 boot 2); C-5 (10.3 R16 (g) (iii) and its four mutants; 6.4 "the `on_line` member only"); C-8 (10.2 T-PANEL: the buffer, the count); C-9 (G1-13, 6.2: four members); C-10 (12.1 item 12); N-2 (6.2 placement), N-3 (10.2 T-ID), N-4 (6.2's `fb == NULL`), N-6 (9) |

---

## Not part of the delta: Gate 3's other findings, for the main session to fold or leave

These are `releases/R0564_Disk_Menu/docs/gate3/gate3_record.txt` section 4. A1 does not touch them:
- the menu unit's include of `aminds/am_packet.h`;
- `set_row`'s changed mark, held in both stale masks;
- `mark_seq`'s writer;
- the OPEN state with a new outcome (consume only);
- the `answered` override showing an old refusal after a reopen;
- the row texts at cell 0;
- the help row is 59 cells as spelled;
- `0/0` with an empty catalogue;
- the field count of the open/close prints;
- the sources joining the build by `target_sources` under the option.
