# SPEC - R0564 *The Disk Menu*, revision 3 DELTA (the sections that change under ADR-0086 Amendment A1)

**Status:** draft, 2026-11-17, PROPOSED with Amendment A1 (`releases/R0564_Disk_Menu/docs/adr_0086_amendment_a1.txt`). It is not applied to `specs/disk_menu.md` until A1 is ratified. Revision 2 (`specs/disk_menu.md` at `debbe2be`) stands for every section not named here.
**Model in force:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent at the main session's request; configured effort high. Gate 1's default is Sonnet; this delta is written by the Gate 3 escalation because it carries Gate 3's evidence (rule 14, recorded). It is reviewed blind with A1.
**Refines:** ADR-0086 as amended by A1 (his choice *"S: scambio a pannello visibile (Recommended)"*, 2026-11-17).
**Citations:** of the base tree `a2b1e900` (= `main`'s `src/`) unless a commit is named; re-grepped by `releases/R0564_Disk_Menu/docs/verify_citations_a1.sh`.

Each block below replaces the named part of revision 2 whole. "Unchanged" names a part kept as it is.

---

## Header (replaces the Status line's first sentence)

**Status:** Gate 1, **revision 3** (2026-11-17, after T-ID's failure at Gate 3, `releases/R0564_Disk_Menu/docs/gate3/gate3_record.txt` section 1, and his choice of option S, ADR-0086 Amendment A1). Revision 2 is `specs/disk_menu.md` at `debbe2be`.

## Section 1, the table: one row added after G1-12

| # | ADR place | What Gate 1 chooses | Choice | Reason | Spec section |
|---|---|---|---|---|---|
| G1-13 | A1.1, A1.3, A1.4 | The names and the wiring of the switch | `fb_on_line_panel`, `fb_on_line_panel_c0p` (probe images only); `am_fb_rpi4_panel_attach(fb, p, sink)`; the members `panel_sink`, `panel_line_closed`, `panel_line_open`, `panel_base` (6.2) | the driver keeps every function pointer it switches; `main.c` passes the sink's address once | 6.2, 6.4 |

Row G1-11's reason column now reads: "A1.7's form (word identity, no direct call), not the loop comparison".

## 6.2 (replaced whole): `am_fb_rpi4.{c,h}`: constants, state, the panel line function, the switch

**Constants:** unchanged from revision 2, `AM_FB_PANEL_*` spelled once in `am_fb_rpi4.h`, plus `AM_FB_PANEL_SHOWN_X 0x80000000u` (already at `c04efd0b`).

**`fb_on_line` (`am_fb_rpi4.c:890`) is not edited.**
- The `#ifdef AMINDS_DISK_MENU` block that `c04efd0b` added after `row = …` is removed, and so is `fb_panel_line`.
- `fb_on_line`'s text is then `a2b1e900`'s, verified by a `diff` of the function text in T-ID's script.

**State:** members at the end of `am_fb_rpi4_t`, outside every `#ifdef` (R0550's rule; a zero struct means "no panel"):

```c
struct am_fb_panel *panel;                                   /* NULL: no panel attached; set once at wiring */
uint32_t panel_top_x;                                        /* LATCHED: 0 hidden; shown AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X */
uint32_t panel_buf;                                          /* LATCHED buffer index */
am_display_sink_t *panel_sink;                               /* [wiring] the sink whose on_line the latch switches; NULL: no switch */
am_display_line_fn panel_line_closed;                        /* [wiring] the sink's on_line as am_fb_rpi4_sink built it */
am_display_line_fn panel_line_open;                          /* [wiring] fb_on_line_panel, or fb_on_line_panel_c0p (probe images) */
am_display_line_fn panel_base;                               /* [wiring] the base the panel function draws through: fb_on_line, unbracketed */
```

**The panel line function** (`static`, under `AMINDS_DISK_MENU`, placed AFTER `fb_on_line` in the file, so that `fb_on_line`'s address and its loop heads do not move; T-ID checks the entry modulo 64):

```c
static void fb_on_line_panel(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    if (fb == NULL) return;
    fb->panel_base(ctx, line);                    /* the base, through the pointer ONLY: no direct call to fb_on_line (A1.1, T-ID (c)) */
    if (!fb->ready || line == NULL || fb->panel == NULL) return;
    /* top, as fb_on_line computes it: window row, LACE weave; return if outside the window */
    if ((top - (fb->panel_top_x ^ AM_FB_PANEL_SHOWN_X)) >= AM_FB_PANEL_H) return;   /* not a panel row */
    /* back_off and row, as fb_on_line computes them, WITHOUT the started mode's fc_rows_after_marker increment
       (the base already counted the row) */
    /* px0 = (pres_cols - AM_FB_PANEL_W) / 2; src = buf[panel_buf] + ((top - AM_FB_PANEL_TOP) >> 1) * AM_FB_PANEL_W */
    /* LACE set: row's [px0, px0 + 640) = pal[src[x]]; LACE clear: row and row + pitch, the same values (two explicit loops, no per-pixel test) */
}
```

- **The pixel rule:** the result equals revision 2's five ranges (A1.1): the base drew `[0, n)` and black `[n, min(cols, width))`; the copy overwrites `[px0, px1)`; `fits` guarantees `px1 <= width`.
- **The frame hash:** the base's first statement (`am_fb_rpi4.c:908`) runs before every panel store.
- **In probe images (`AM_CORES_C0P`):** `fb_on_line_panel_c0p(ctx, line)` = `t0 = c0p_begin(); fb_on_line_panel(ctx, line); c0p_end_inner(C0P_DRAW, t0);`, the same form as `fb_on_line_c0p` (`am_fb_rpi4.c:1044-1049`). `panel_base` is the unbracketed `fb_on_line` in every image. So `C0P_DRAW` brackets once a line, menu closed or open.
- **The R-PO stage's replica sinks** do not get the panel (unchanged; they are compiled out of the Kickstart image, `main.c:4020`).

## 6.4: what changes

**The attach becomes `void am_fb_rpi4_panel_attach(am_fb_rpi4_t *fb, am_fb_panel_t *p, am_display_sink_t *sink);`** (wiring, after `am_fb_rpi4_init` and after the sink was filled):
- It sets `fb->panel`, `p->pal`, `p->fits`, as now.
- It sets `fb->panel_sink = sink`, `fb->panel_line_closed = sink->on_line` (the function `am_fb_rpi4_sink` chose: `fb_on_line`, or `fb_on_line_c0p`), `fb->panel_line_open = fb_on_line_panel` (`_c0p` in probe images) and `fb->panel_base = fb_on_line`.
- `main.c` calls it once, `am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink);`, after `g_fb_sink = am_fb_rpi4_sink(&g_fb);` (`main.c:4028`) and before `guest_run_kickstart` (`main.c:4050`).

**The latch gains one statement, after `fb->panel_buf = …`:**

```
if (fb->panel_sink != NULL) fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;
```

- **The call points are unchanged:** `ks_cut`'s lace gate after `fc0_cut` (`main.c:2097-2098`); `gov_present_gated`'s gate after the flip or `fc_cut_publish` (`main.c:1436-1453`).
- **The exact write list (C-12, extended):**
  - the two latched words, every latch;
  - **the sink's `on_line`, every latch (a HAL object, `g_fb_sink`, `main.c:830`)**;
  - `back` and `lseq` after a completed render;
  - in the `Inserting` flow only, `latched_mark`, `carried`, `published_nf`, `row_latch_head`.
- **The dated corrections are rewritten with this list:** `ks_cut`'s comment (at `c04efd0b`) and ADR-0084's note at `0084:311` (Amends row 23a). The second was not applied at Gate 3 (an omission of the Gate 3 work at `c04efd0b`, recorded here); A1's ratification applies it.

**`am_fb_rpi4_panel_row_published` and the render's functions:** unchanged.

## 9: the option's lists

- **"Under the option"** replaces "`fb_on_line`'s per-line test and `fb_panel_line`" with "`fb_on_line_panel` (and `_c0p`), the switch in the latch".
- **"Unconditional"** gains the four `[wiring]` members of 6.2. Like every member, they are outside the `#ifdef`.

## 10.2: three rows replaced

| name | file | what it asserts | pass rule |
|---|---|---|---|
| **T-PANEL** | `test_dm_panel.c` + `run_panel_tests.sh` (the scratch copy of `am_fb_rpi4.c` through R0550's `common.sh` `build_driver`, three builds as revision 2; the base pinned as revision 2's C-9: `ref/am_fb_rpi4_base.{c,h}`, sha256 and blob as stated there) | **closed:** after every latch with the panel hidden, the sink's `on_line` equals `panel_line_closed`; the rows drawn equal the pinned base's. **open:** every row's bytes equal the base function's except `[px0, px1)` of rows 128..383, which hold the panel's palette values: at 672 and 640 wide, LACE clear and set, short lines, both parities. A grant without `fits` never switches. `on_line` and `panel_buf` change only at a latch (a render between two latches changes neither). The stale masks as revision 2 (*k* = 1, 2, up to 8; *k·c + c*, at most 16). Never half a panel in the flip builds. `am_fb_rpi4_panel_row_published`, both rules, never early | 0 failures in each build |
| **T-HASH** | `test_dm_hash.c` | the `bh_frame_row` stream identical with the menu open and closed over a field (now by construction: the tap is the base's first statement and the panel function calls the base first); `tests/check_board_hash.sh` (12) (`:333-362`) re-run | stream equality; the check passes |
| **T-ID** | `check_fb_on_line_identity.sh` with `tid_compare.py --identity` | the base build as revision 2 (byte-identical to the shipped file, else not run). Then: **(1)** `fb_on_line`'s source text equals `a2b1e900`'s; **(2)** exactly one `fb_on_line*` symbol in each ELF; **(3)** the same instruction count and, word for word, the same instructions, except data-address words (an `adrp` and the `add`/load/store immediate that completes the same symbol's address, compared by symbol); **(4)** the same entry address modulo 64; **(5)** no `bl`/`b` to `fb_on_line*` anywhere in the ON image. `--selftest` fails each of: one register changed, the entry moved by 8 bytes, one added `bl fb_on_line` | (1)-(5) hold; a failure returns the release to Gate 1 |

The evidence for this form: `releases/R0564_Disk_Menu/docs/gate3/tid/option_s_word_diff.txt` (S3: 128 instructions, 4 data-address words differ, at `0x809d0` as the base).

## 10.3: two rows changed

| check | action |
|---|---|
| `tests/check_board_hash.sh` (12), `:333-362` | **still holds, unchanged**: `fb_on_line`'s first statement is the tap, and `fb_on_line` is not edited |
| T-ID's script | `releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh` and `tid_compare.py` (at `c04efd0b`) gain the identity mode of 10.2; the spec-form mode is kept only as the record of revision 2's failure |

## 11: boots 2 and 4, the "what it shows" column

- **Boot 2** (`kernel8-r0564-f.img`, *Spooky Town*, menu never opened): the line path is the shipped `fb_on_line` (T-ID). Rule L in every window and `throttled` 0, against F1's worst of -2,546 us.
- **Boot 4** (`kernel8-r0564-p.img`, *Spooky Town*, menu opened through t = 30-45, moved, closed):
  - **`C0P_DRAW` with the menu open against closed** (one bracket a line in both, 6.2): the added copy, computed +3,980..4,389 cycles a covered line;
  - rule L in every window with the menu open (R-DM-COST, A1.8; Question A1-2);
  - his approval of the glyphs, in his words.

## 12: one row added to 12.1

11. **R-DM-COST, restated by A1.8:** the menu-open cost is an added copy, computed +340..375 us a field (A1.5). Boot 4 reads it.

## 13: revision log (revision 3)

| item | disposition | what changed, where |
|---|---|---|
| T-ID FAIL (Gate 3, `c04efd0b`) | ADR-0086 A1 (his "S") | 6.2 replaced (no edit of `fb_on_line`; `fb_on_line_panel` through a pointer; the probe's `_c0p`); 6.4 (the attach takes the sink; the latch switches `on_line`; the write list); 9; 10.2 T-PANEL, T-HASH, T-ID; 10.3; 11 boots 2 and 4; 12.1 item 11 |

---

## Not part of the delta: Gate 3's other findings, for the main session to fold or leave

These are `releases/R0564_Disk_Menu/docs/gate3/gate3_record.txt` section 4. A1 does not touch them. Listed so that revision 3 can take them in one pass if the main session wishes:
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
