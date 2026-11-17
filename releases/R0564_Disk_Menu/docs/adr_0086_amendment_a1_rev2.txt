## Amendment A1 (PROPOSED 2026-11-17, revision 2; not ratified) - the panel by a sink switch: `fb_on_line` left as shipped

*Draft for `docs/adr/0086-disk-menu.md`, appended at ratification. The Amends notes of A1.10 are applied in the documents they amend at ratification, dated. The code is Gate 3's.*

- **Model in force:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent at the main session's request, configured effort high (`~/.claude/settings.json`, `modelSettings."claude-opus-5-5".effortLevel`). This is a rule-14 deviation, recorded: ADR text drafted by the Gate 3 escalation at Gate 1.
- **Review:** the blind Gate 2 of revision 1 (`c5fd218c`) returned **PASS WITH CONDITIONS** C-1..C-10 and notes N-1..N-9 (`releases/R0564_Disk_Menu/docs/gate2_a1_review.md`, committed at `50d85cf0`). This revision applies every condition and the notes that correct text; the revision log at the end gives each disposition.
- **Carries out his choice of 2026-11-17, as received:** *"S: scambio a pannello visibile (Recommended)"*, between the three options of `releases/R0564_Disk_Menu/docs/gate3/tid/options.txt`.
- **Evidence** (paths relative to `releases/R0564_Disk_Menu/docs/gate3/` unless stated):
  - `gate3_record.txt` section 1;
  - `tid/options.txt`;
  - `tid/tid_verdict_c04efd0b.txt` and `tid/tid_verdict_experiment_b.txt` (the ratified comparison);
  - `tid/identity_selftest.txt` and `tid/identity_verdict_{S3,S,S2,ratified_c04efd0b,experiment_b}.txt` (A1.7's identity form, revision 2);
  - `tid/image_compare.txt` (every function, C-3);
  - `tid/option_s_word_diff.txt`, `tid/option_s_alignment_and_drain.txt`, `tid/option_s_prototype_patches.txt`;
  - the instruments `../tests/host/tid_identity.py`, `../tests/host/check_fb_on_line_identity.sh`, `../tests/host/image_compare.py`, `../tests/host/tid_compare.py`.
  - Code citations are of the base tree `a2b1e900`, whose `src/` and `include/` are `main`'s (`git diff --stat a2b1e900 debbe2be -- src include` is empty), unless a commit is named.

### A1 Context

1. **T-ID failed on the ratified form.**
   - **The base counts.** The shipped recipe at `a2b1e900` rebuilds `kernel8-r0559-shipped.img` byte for byte (sha256 `a0c8f9dc…`; `gate3_record.txt` 1.1).
   - **The ON image.** R0564's F image at `c04efd0b` carries D4.1's test: one compare and one branch in `fb_on_line`, then a tail call into a `noinline` function holding the two variants. Its `fb_on_line` has both store loops with the same instructions and a **different register allocation**:
     - doubled loop, base: `ldrh w4,[x6]; … str w4,[x5]; str w4,[x7]; cmp x9,x5`;
     - doubled loop, ON: `ldrh w5,[x7]; … str w5,[x6]; str w5,[x8]; cmp x10,x6`;
     - the rest of the function is re-allocated too (`tid/tid_verdict_c04efd0b.txt`).
   - **The instrument is sound.** `tid_compare.py --selftest` passes.
   - **Acceptance 10 holds the consequence:** "a difference returns the release to Gate 1" (`docs/adr/0086-disk-menu.md:343`).
2. **The cause, as read from the listings.** The test sits after `row` is computed. So `top`, `n`, `cols`, `first` and `line->colour` must be live in `x2`-`x6` at the branch for the tail call, and GCC allocates the whole function around those registers.
   - A second placement was tried in scratch (right after the short-grant guard, a `(fb, line)` call); it also fails (`tid/tid_verdict_experiment_b.txt`).
   - **Both builds moved the two loop heads:** the doubled loop from address mod 16 = 0 to 8, the woven loop from 8 to 0 (`tid/option_s_alignment_and_drain.txt`). The 28-byte doubled loop then spans three 16-byte fetch blocks instead of two.
   - D4.1's sentence "so that `fb_on_line` itself gains one compare, one branch and one call, and T-ID compares its existing loops unchanged" (`0086:140`) does not hold at `-O3 -flto` for this function.
3. **Who calls the sink's `on_line`, and on which core.**
   - **The call sites.** The machine calls `bus->display->on_line` at `src/machine/am_bus.c:1624` (the in-clock path, no log), `:1730` (the started-cores drain) and `:1758` (the single-core drain).
   - **What `display` is.** A pointer: `const struct am_display_sink *display;` (`include/aminds/am_bus.h:551`). `am_bus_display_attach` stores the caller's pointer, `bus->display = sink;` (`am_bus.c:902`), "`sink` is borrowed - nothing is copied" (`am_bus.c:873`).
   - **The object it points to** is `g_fb_sink` (`src/hal/rpi4/main.c:830`), a file-scope HAL object of the board's `main.c`:
     - filled by value from `am_fb_rpi4_sink` (`main.c:4028`), which sets `on_line` to `fb_on_line`, or `fb_on_line_c0p` in probe images, and `ctx` to the driver (`am_fb_rpi4.c:1096-1102`);
     - handed by address to `guest_run_kickstart` (`main.c:4050`), which attaches it (`guest.c:915`);
     - not part of `am_machine_t`.
     - The Kickstart run never detaches it: `guest.c`'s detaches at `:440` and `:563` belong to other stages.
   - **The core.** Every caller of the three sites is the machine's step and boundary path, on the bus process, which is core 0. Core 1's worker calls only `am_cores_worker_run` (`smp_den_worker_main.c:13`), a loop over `am_cores_worker_step` (`am_cores.c:61`), whose work is `am_denise_replay` (`am_cores.c:54`). Core 2 draws nothing: "Core 0 keeps the drain, the draw, the clean and the governor" (`docs/adr/0084-flip-core.md:101`).
   - **Program order (N-1).** The guarantee is C's sequencing on one core. In `ks_cut` images the store is made inside `on_frame`, which the drain calls after row N's `on_line` returns and before it loads the sink's `on_line` for row N+1 (`am_bus.c:1730-1735`; the cut hook runs in `fb_on_frame`, `am_fb_rpi4.c:1090`). The generated code corroborates it: the drain's row loop reloads `bus->display` and `on_line` before every call (`ldr x0, [x19, #40]; … ldr x3, [x0]; … blr x3`, `tid/option_s_alignment_and_drain.txt`). So:
     - in `ks_cut` images the new function serves **the first row after the field marker**;
     - in `gov_present_gated` images, where the latch runs in `ks_field` after the step's drain, it serves **the first row the next drain delivers**.
     - Both are the ratified latch's own rule for `panel_top_x` (C-PRES-MIX's mixed frames included).
4. **The three options** (`tid/options.txt`):
   - **S**, his choice: `fb_on_line` untouched; a second function draws through it, then copies the panel over the rows just drawn; the sink's `on_line` is switched at the latch.
   - **F**: a full second line function selected by the same switch.
   - **R**: relax T-ID.
5. **S measured, in scratch builds of the shipped configuration** (`tid/option_s_word_diff.txt`, `tid/identity_verdict_*.txt`):
   - **S with a direct call.** `fb_on_line` passes A1.7's identity form: 128 instructions at the base's address `0x809d0`; 4 raw words differ, the two `adrp`/`add` pairs, which resolve to `g_xrgb_lut+0x0` in both builds. But it passes only because GCC inlined a private copy of `fb_on_line` into the new function and left the pointer-called copy alone.
   - **S2.** `__attribute__((noinline))` keeps the direct call, and `fb_on_line`'s body then changes in 88 instructions; it fails.
   - **S3.** The new function reaches the base only through a pointer saved at wiring (`blr`). It passes A1.7 with the same 4 data-address words, the same entry, the same loop heads, and no branch from any other function to the entry.
6. **The cost of S** (computed from `releases/R0564_Disk_Menu/docs/gate0/panel_cost_out.txt`; nothing measured):
   - **Menu closed:** no added instruction in `fb_on_line`. The ratified form's per-line test was about 256 a field, `:4`.
   - **Menu open, LACE clear:** the copy is *added* to Denise's span rather than replacing it: **+3,980..4,389 cycles a covered line** (the 8-bit-index row, two rows of 640 stores, `:9`). Over 128 covered lines that is **+509,440..561,792 cycles a field, i.e. +340..375 us at 1.5 GHz**.
   - **Menu open, LACE set (N-7):** one row a field per covered line, about half: +1,990..2,195 cycles a covered line, +170..187 us a field.
   - **Against the margins:** the S1 peak's headroom is 3,216 cycles a line (`:21`), so at the S1 peak the copy exceeds a covered line's headroom by 764..1,173 cycles. Over a field the S1 peak's headroom is about 3,216 x 312 = 1,003,392 cycles (669 us), and the copy takes 50.8-56.0 % of it. The worst window's rule-L margin is 2,454 us (`:20`).
   - **The worst open field (C-7):** the open's own field and the first change's field each carry the copy **plus a whole-panel render**, 340..375 us at the render's x2 rate (D4.6), so **680..750 us**: at or above the S1 peak's ~669 us field headroom.
7. **Adding the menu changes LTO's decisions in unedited core-0 code, whatever the panel's form (C-3).** `tid/image_compare.txt` compares every function of the image, normalised (immediates and addresses masked, registers kept):
   - **base against S3:** 1,344 functions in common, 1,309 identical, **35 differ**.
   - **base against the ratified form:** **34 differ**.
   - Besides the functions R0564 edits (`ks_field`, `ks_on_status`, `ks_storage_load`, `ks_catalog_entry`, …), the differences include **unedited functions whose inlining changed**:
     - in S3, seven 68000 handlers on core 0: `handle_dbls` 184 -> 64 instructions, with the read of the base inlined there now a call; `handle_clr_w_ix`, `handle_add_l_pcix_dn`, `handle_sub_w_pcix_dn`, `handle_cmpa_w_pcix`, `handle_cmpa_l_pcix`, `handle_eori_w_pd`;
     - in the ratified form, five others: `handle_adda_w_di`, `handle_adda_l_di`, `handle_suba_w_di`, `handle_suba_l_di`, `handle_eori_w_pd`;
     - in both, `am_sd_rpi4_init` 1,040 -> 60 instructions.
   - **The drain moved too.** `am_bus_present` is normalised-identical but its entry moved from mod 64 = 0 to 48 (mod 16 still 0); `am_bus_deliver_rows` moved from mod 64 = 16 to 0.
   - **This is the F1 class:** a compiler heuristic that no behaviour test sees. **T-ID guards `fb_on_line` only.** Boot 2 (rule L with the menu closed) is the guard for the rest, beside R0559's `check_audio_loop_split.sh`, which is in ctest (`CMakeLists.txt:4067`) and reads the image built with the option ON by default.

### A1 Decision

**A1.1 - D4.1 replaced: the composition point.**
- **`fb_on_line` is not edited.** Its text and its generated code are the shipped image's (A1.7).
- **A second line function, `fb_on_line_panel(ctx, line)`**, in `am_fb_rpi4.c`, under `AMINDS_DISK_MENU`, does three things in order:
  1. calls the base line function **only through a function pointer saved at wiring**, never by name, so that `fb_on_line` keeps no direct caller and stays only address-taken, as on the base;
  2. returns unless the line is under the panel, by the same unsigned compare D4.1 states (`(top - (panel_top_x ^ 0x80000000)) < 256`, `top` the row the base just drew);
  3. **overwrites columns `[px0, px1)` of the row or rows the base function just drew** with the panel's index row `(top - TOP) >> 1` through the panel's palette: one row under LACE, two rows with LACE clear (the base's own row rule).
- The panel is still never a per-pixel predicate, and its columns are still `[px0, px1)` whatever `n` is.
- **The result is pixel-identical to D4.1's five ranges.** The base function has already drawn Denise's columns `[0, n)` and black over `[n, min(cols, width))` (`am_fb_rpi4.c:1015`, `:1036`). With `px1 <= width` (the panel's `fits` rule), the overwrite leaves exactly D4.1's ranges.
- **The frame hash stays ahead of every panel pixel by construction.** It is the base's first statement (`am_fb_rpi4.c:908`), and the base runs before the copy.
  - The one path that skips the base is `ctx == NULL` (the function cannot reach its pointer without the driver). It is **unreachable**: the sink's `ctx` is the driver, `am_fb_rpi4_sink`'s `s.ctx = fb` (`am_fb_rpi4.c:1096-1105`), and the latch installs the function only on that sink (N-4).
- The R-PO stage's replica sinks still do not get the panel.

**A1.2 - D4.2 restated, and the two ratified rejections (C-7).**
- **The publication burst stays rejected on its placement:** a burst on the field boundary's critical path, in flip images only (`0086:141`, `:288`). Its per-field size, 340-375 us, is now about S's own per-field total (A1.5), so the rejection no longer rests on the per-field cost.
- **The blended panel stays rejected on its upper range** (`0086:290`: 4.1-9.4 k cycles a line, up to about three times the 3,216-cycle headroom) and on its per-pixel arithmetic. S's copy (3,980-4,389 cycles a covered line) lies in the blend's lower band; his choice of S took that knowingly, and A1-2 decides how the board judges it.
- The phrase "the copy replaces the stores it skips" (`0086:141`) no longer describes the design: under A1.1 the copy is *added*, on the covered lines only.

**A1.3 - D4.3 amended: the switch is the visibility latch.**
- **The points are the same as today's latch:** `ks_cut` inside its `!lace || lof` gate, after `fc0_cut` (`main.c:2097-2098`); and `gov_present_gated` inside the same gate, after the flip or `fc_cut_publish` (`main.c:1436`, `:1446`, `:1453`).
- **What the latch writes:** the two latched words (`panel_top_x`, `panel_buf`), as now, and **one more store, to the sink's `on_line` member only**: `fb_on_line_panel` (`_c0p` in probe images) when the panel is shown (`panel_top_x != 0`, i.e. `want && fits`), else the function `am_fb_rpi4_sink` installed. It never writes NULL, `on_frame` or `ctx`. The sink is attached to the panel once at wiring (`am_fb_rpi4_panel_attach` takes the sink's address).
- **What that store is not:** a store to a machine object. It goes to `g_fb_sink` (`main.c:830`), a HAL object; the machine's `bus->display`, the pointer, is never written. It adds no load of a core-2 cell, no clean, no mailbox, no UART and no wait.
- **When it takes effect:** Context 3. Every row of a presentation unit is drawn with one function, as every row is drawn today with one value of `panel_top_x`.
- "A published frame never holds half a panel" stays claimed for images with a flip only (R-DM-SINGLEBUF, restated in A1.9).

**A1.4 - The probe image (`AMINDS_CORE0_PROBE`).**
- Today the sink's `on_line` is `fb_on_line_c0p`, which brackets the base draw as `C0P_DRAW` (`am_fb_rpi4.c:1044-1049`, `:1100`).
- In the probe image the latch switches between `fb_on_line_c0p` and **`fb_on_line_panel_c0p`**, which brackets the whole of `fb_on_line_panel` as `C0P_DRAW`. The pointer `fb_on_line_panel` calls through is the **unbracketed** `fb_on_line`.
- So `C0P_DRAW` counts one bracket a line in both states, and with the menu open it holds the base draw plus the copy: the measure boot 4 needs.
- In every other image the saved pointer is `fb_on_line`, and the closed state's `on_line` is what `am_fb_rpi4_sink` returned.

**A1.5 - D4.6 replaced: the cost** (computed, not measured; R-DM-COST):
- **Menu closed:** **no added instruction in `fb_on_line`** (A1.7 proves it word for word). The latch adds one store per presentation unit. **The rest of core 0's code is not covered by that statement** (Context 7): adding the menu moved LTO's inlining in unedited functions in every menu build measured. Boot 2 measures the whole.
- **Menu open:**
  - +3,980..4,389 cycles a covered line, **+340..375 us a field** with LACE clear;
  - about half under LACE, +170..187 us a field (Context 6);
  - on top of Denise's draw.
  - At the S1 peak this exceeds a covered line's headroom and takes about half the field's.
  - **The open's own field and the first change's field: 680..750 us** (the copy plus a whole render at x2), at or above the S1 peak's ~669 us field headroom; rule L's 2,454 us margin absorbs a few such fields (computed).
- **The render** (into the back panel, at `ks_field`) is unchanged: D4.6's bounds stand.

**A1.6 - D4.5, the buffers, and the driver's state.**
- **Unchanged:** the storage (8-bit indices, 640 x 128 a buffer, double-buffered, the 16-entry palette), the stale-row masks, the render and its bound *k·c + c*, and the swap at the latch.
- D4.5's assumption ("its per-column cost equals Denise's") now prices an added copy; boot 4 measures it.
- **`am_fb_rpi4_t` gains four `[wiring]` pointers** beside the three panel members (C-9): `panel_sink`, `panel_line_closed`, `panel_line_open`, `panel_base`.

**A1.7 - Acceptance 10 (T-ID) replaced: the identity form** (C-1, C-2; instrument `tests/host/tid_identity.py` through `check_fb_on_line_identity.sh --identity`):
- **(a) The base:** as ratified (the shipped recipe at `a2b1e900`, counted only if its `kernel8.img` is byte-identical to the shipped file).
- **(b) The symbol:** in each ELF's symbol table, exactly one symbol whose name matches `^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$` (`fb_on_line`, `fb_on_line.lto_priv.0` and a clone such as `fb_on_line.isra.0` match; `fb_on_line_panel` does not).
- **(c) The words:** the same number of instructions, and **every instruction word equal raw** (read from `objdump -d` with the raw words), except data-address words:
  - an `adrp xN`, and each later `add xM, xN, #imm` or load/store `[xN, #imm]` that completes it inside the function before `xN` is written again;
  - for those, the word with its address field masked (`adrp`: immlo and immhi; `add` and load/store: imm12) must be equal, **and page + lo12 resolved through the ELF's symbol table to symbol+offset must be the same in both builds**;
  - an `adrp` with no completion found is compared raw;
  - a branch out of the function (none today: it is a leaf) is compared by its masked word and its target's symbol+offset.
- **(d) The layout:** the same entry address modulo 64.
- **(e) The reach:** in the ON image, **no branch of any kind (`b`, `bl`, `b.cond`, `cbz`/`cbnz`, `tbz`/`tbnz`) in any function other than `fb_on_line` itself has `fb_on_line`'s entry as its target**. `fb_on_line`'s internal branches and every other function's internal branches are not matched. Taking its address is allowed.
- **(f) The source:** `fb_on_line`'s text equals `a2b1e900`'s.
- **(g) A failure** of (a)-(f) returns the release to Gate 1, as ratified.
- **The selftest** (`tid/identity_selftest.txt`) passes the base against itself, whose only branches to the entry are internal, and fails each of:
  - one register changed;
  - the entry moved by 8 bytes;
  - a `bl` to the entry from another function;
  - a `b` to the entry from another function;
  - a clone `fb_on_line.isra.0` beside it;
  - a clone `fb_on_line.cold.0` beside it;
  - the data pair re-pointed to another `.bss` symbol;
  - the pair at the same symbol +4;
  - one added instruction.
- **(d) is a check, not a construction (N-2).** The entry's position rests on LTO's partition placement (the symbol changed from local `t fb_on_line` to global `T fb_on_line.lto_priv.0` between the base and every menu build). A1.1's pointer makes the *reach* a construction and A1.7 *checks* the layout. Gate 3 runs T-ID as soon as the switch is coded, on the real build, because the scratch prototype's wiring differs in form from A1's (N-3).

**A1.8 - Acceptance 8 (T-PANEL), Acceptance 9 (T-HASH), R-DM-COST, boot 2.**
- **T-PANEL:**
  - **menu closed:** after every latch with the panel hidden, the sink's `on_line` is `panel_line_closed`.
  - **menu open:** every row's bytes equal the base function's, except columns `[px0, px1)` of rows 128..383, which hold the panel: at 672 and 640 wide, LACE clear and set, short lines, both parities.
  - **The copy's re-derived facts (C-8), in each of the three builds:**
    - the panel bytes land in the buffer the base drew into (started mode: `fc.d`; not started and double-buffered: `back_parity`'s half; single-buffered: buffer 0), and no other buffer changes;
    - `fc_rows_after_marker[fc.d]` rises by exactly 1 per window row, menu open or closed.
  - **The switch** changes `on_line` only at a latch, never between two latches, and never `on_frame` or `ctx`. A grant without `fits` never switches.
  - The stale-mask cases are as ratified.
- **T-HASH:** holds by construction (A1.1; the `ctx == NULL` path is unreachable). The test of the stream with the menu open and closed is kept.
- **R-DM-COST, restated:**

  | what | owner | trigger |
  |---|---|---|
  | the panel's cost with the menu open is an **added** copy, computed +340..375 us a field with LACE clear (+170..187 under LACE), 680..750 us in the open's and the first change's fields (A1.5), under D4.5's assumption | R0564's sitting (boot 4, the probe image) | boot 4's reading: rule L with the menu open through *Spooky Town*'s t = 30-45 windows, and `C0P_DRAW` with the menu open against closed; the consequence of a failure is Question A1-2's |

- **Boot 2's failure rule (`0086:358`) replaced (C-4):** "a window below -5,000 us with the menu closed, T-ID having passed: the cost is outside `fb_on_line` (Context 7's code generation of unedited functions); back to Gate 1 with `tid/image_compare.txt` re-made for the sat image".

**A1.9 - R-DM-SINGLEBUF restated (C-10)** (`0086:372`; `DISK_MENU_MILESTONE_STATE.md:72`). The what reads: "a single-buffered framebuffer can show a panel change half drawn for one field (D4.3); **and, under A1, each covered row holds Denise's pixels between the base's stores and the copy, every field, which scan-out can show as a speckle inside the panel**". Flip images are unaffected: buffer D is never shown (ADR-0084 D4.3), and in the not-started double-buffered mode the back half is not shown. Owner and trigger are unchanged.

**A1.10 - Amends, changed by A1** (the ratified rows' notes are re-annotated in place, dated):

| # | text | kind | change |
|---|---|---|---|
| 18 | ADR-0058 A2's placement sentence (`0058:693-697`; ADR-0086's note at `0058:712`) | **withdrawn** | A2's "ONE test per line, at the top of `fb_on_line`" stands **unamended**: `fb_on_line` gains no test; the panel is selected per presentation unit by the sink's function (A1.1, A1.3) |
| 19 | ADR-0058 A3.D4 cost table (`0058:1187-1199`; the note at `0058:1205`) | annotation **rewritten** | the panel's row: menu closed, nothing in the line function; menu open, the span's copy **added** on the 128 covered lines, computed +340..375 us a field (half under LACE) (A1.5) |
| 22 | ADR-0081 D8.4 (`0081:144`; the note at `0081:146`) | annotation **rewritten** | the panel's stores follow the frame-hash tap **by construction**: the base line function, whose first statement is the tap, runs before the copy (A1.1) |
| 23a | ADR-0084 D14.3's last sentences (`0084:309`; the note at `0084:311`) and `ks_cut`'s contract comment (`main.c:2081-2087`) | annotation **rewritten** | `ks_cut` writes, inside its lace gate and after `fc0_cut`: the two latched words; **the sink's `on_line` member (one store to a HAL object, `g_fb_sink`; no machine object)**; `back` and `lseq` after a completed render; and, in the `Inserting` flow only, `latched_mark`, `carried`, `published_nf` and `row_latch_head` (one load of core 0's own `fc.head`). No further load of a core-2 cell, no clean, no mailbox, no UART, no wait |
| 23b **(A1)** | ADR-0072 D4 (`0072:38`): "both sinks' attach and detach return `AM_ERROR_INVALID_ARGUMENT`" inside a callback; `am_bus_display_attach`'s rule that the rows waiting in the log "belong to the CURRENT sink" (`am_bus.c:886`) | annotation | the board's display sink changes **one member, `on_line`**, at the presentation unit's start, from `ks_cut` inside `on_frame` or from `gov_present_gated`. This is not an attach or detach: **the sink's address, its `ctx` and its `on_frame` are untouched, only its `on_line` member is written**, and the machine's `bus->display` and the log are untouched. The rows delivered after the change belong to the new presentation unit and go to the new function, exactly as the rows after the field marker take the latched word today (Context 3) (C-5) |
| 23c **(A1)** | ADR-0072 D8 (`0072:42`) and `tests/check_component_observation.sh` R16 (g) (ii) (`:2687-2693`): the Kickstart sink's `on_frame` must stay `am_fb_rpi4_sink`'s non-NULL one | annotation | **the Kickstart sink's `on_line` is written only by `am_fb_rpi4_panel_latch`, to `panel_line_open` or `panel_line_closed`; its `on_frame` and `ctx` are written only by `am_fb_rpi4_sink`'s return.** R16 (g) gains a rule (iii) that pins it, mutation-tested (spec revision 3, 10.3) (C-5) |
| 23d **(A1)** | ADR-0084 D14.3's first sentence (`0084:309`: R-PRES-FULL "says only `fb_on_line`, `fb_on_frame` (a no-op) and the audio sink run inside the clock") and the register row R-PRES-FULL (`SIMD_PATHS_MILESTONE_STATE.md:141`) | annotation | **an inline drain (E-PRES-FULL) also runs `fb_on_line_panel` (and `fb_on_line_panel_c0p` in probe images) with the menu open, its copy included; nothing else is added** (C-6) |
| 17, 20, 21, 23 | | unchanged | |
| ADR-0044 D2 | "The bus owns the call site" (`0044:113`) | **no annotation (N-5)** | the platform owns the implementation of its sink's callbacks, and choosing which of its own functions serves `on_line` is that implementation; the call site, its order and its contract are the bus's and do not change |

**A1.11 - What does not change.**
- D4.4 (the geometry), D4.7 (memory, plus A1.6's four pointers), D4.8 (the constants spelled once in `am_fb_rpi4.h`), D5-D9 and every other Amends row.
- Core 0 draws, core 2 writes no pixel, the clean precedes the publication, and core 0 never waits for core 2 (ADR-0084 D1.1, D4.3, D4.7, D15.1).
- The CMake option's help text (`src/hal/rpi4/CMakeLists.txt`, the `AMINDS_DISK_MENU` option) is updated at Gate 3 to name the switch instead of "the per-line test" (N-6).

### A1 Alternatives considered

- **The ratified form (one test in `fb_on_line`, a `noinline` tail call).** Fails T-ID: registers and loop layout (Context 1, 2); fails A1.7 too (`tid/identity_verdict_ratified_c04efd0b.txt`: 136 against 128 instructions).
- **The test placed earlier, with a `(fb, line)` call.** Fails both forms (`tid/tid_verdict_experiment_b.txt`, `tid/identity_verdict_experiment_b.txt`).
- **F: a full second line function selected by the same switch**, drawing D4.1's five ranges itself without calling the base.
  - Same T-ID proof as S.
  - Menu closed: 0. Menu open: about 0 net (the copy replaces the span, D4.5's assumption), so no 680-750 us field.
  - Price: a second copy of the line logic (geometry, the flip-core buffer index and its `fc_rows_after_marker` count, two bodies, two tails) and of the frame-hash tap, which T-PANEL and T-HASH would keep equal to `fb_on_line`'s.
  - Not chosen. **It is the recorded alternative if boot 4 fails under Question A1-2 (a).**
- **R: relax T-ID** to "the same instruction sequence under a consistent register bijection". The ratified code would stay: one test a line closed, about 0 open.
  - To keep the F1 protection (Context 11: a loop split cost rule L, -33,025 us at t = 10), R would need:
    - the isomorphism;
    - the loop-head layout;
    - no loop transformation (R0559's `check_audio_loop_split.sh` extended to `fb_on_line`);
    - boot 2.
  - **The measured build already fails the layout pin** (Context 2). Not chosen.
- **S with a direct call.** Passes on this compiler only because GCC inlined a private copy (Context 5); with `noinline` it fails. Rejected for A1.1's pointer-only reach.
- **The two ratified rejections** (the publication burst, the blended panel) stand on placement and on the upper range (A1.2).

### A1 Consequences

- **`fb_on_line` with the menu closed** is the shipped function: T-ID proves it word for word (A1.7).
- **The rest of core 0's code is not guarded by T-ID.** In every menu build measured, LTO changed inlining in unedited functions (Context 7: S3, seven 68000 handlers, e.g. `handle_dbls` 184 -> 64 instructions; the ratified form, five others; `am_bus_present`'s entry moved mod 64). Boot 2's rule L and R0559's `check_audio_loop_split.sh` are the guards. **This holds for any form of the panel**, so it is not a cost of S: it is the price of adding the menu to the shipped image at all.
- **Core 0 with the menu open** carries an added +340..375 us a field (computed), and 680..750 us in the open's and the first change's fields. The machine keeps running while the menu is open (his Q4 a), so this is real time; boot 4 measures it (A1-2).
- **One sink member changes at the latch** (23b, pinned by 23c).
- **No per-line test is added to `fb_on_line`;** ADR-0058 A2's sentence stands unamended.
- **The release's code at `c04efd0b` changes** in `am_fb_rpi4.{c,h}`, `main.c`, `tests/check_component_observation.sh` (R16 (g) (iii)) and the CMake option's help text, in the parts spec revision 3 lists.

### A1 Questions for Francesco

1. **Ratify Amendment A1, revision 2** (the sink switch, the identity form of T-ID, the restated cost, the Amends rows above).
   - (a) **Ratify as written:** the form of your choice "S", in its pointer-only shape, which makes the reach of `fb_on_line` a construction (only the layout remains a check).
   - (b) Ratify with S's direct call instead of the pointer. Simpler, but the identity then rests on GCC's inlining choice on each build (S2's evidence: with `noinline` the function changed in 88 instructions); T-ID would still catch a change.
2. **The menu-open cost.** It is now an added +340..375 us a field (computed), and 680..750 us in the open's and the first change's fields, at or above the S1 peak's ~669 us field headroom.
   - (a) **Keep R-DM-COST's rule as ratified:** rule L with the menu open, in every window of boot 4, `lead_min_us >= -5000`. **A failure returns the release to Gate 1, where F (about 0 net with the menu open) is the recorded alternative.** The machine runs while the menu is open (Q4 a), so its time must keep pace then too.
   - (b) Require rule L only with the menu closed, accepting that the guest's time slips while you are in the menu. That changes the meaning of Q4 (a) and of rule L, which are yours.

*In plain words, for both questions:* adding the menu to the shipped image changes how the compiler arranges some other core-0 code, whatever the panel's form. T-ID proves the line function is unchanged; boot 2, with the menu never opened, is what proves the rest still keeps time.

### A1 Revision log

| item | disposition | where |
|---|---|---|
| **C-1** | applied | A1.7 (b) symbol rule is the instrument's FN_RE; (e) reach: no branch from another function to the entry; selftest gains clone symbols and a `b` from another function; `tid_identity.py` |
| **C-2** | applied | A1.7 (c): raw words, `adrp` pairs resolved through the symbol table to symbol+offset; selftest gains the re-pointed pair (and +4) |
| **C-3** | applied | Context 7 (the comparison, `tid/image_compare.txt`); A1.5's closed statement and Consequences restated, the overclaim removed; the "construction" sentence narrowed (A1.7, N-2) |
| **C-4** | applied | A1.8: boot 2's failure rule replaced |
| **C-5** | applied | 23b reworded; 23c new (ADR-0072 D8, R16 (g) (iii)); A1.3 "the `on_line` member only" |
| **C-6** | applied | 23d new (R-PRES-FULL, ADR-0084 D14.3's first sentence) |
| **C-7** | applied | A1.2 (the rejections stand on placement and the upper range); Context 6 and A1.5 (680-750 us); A1-2 (a): Gate 1 with F |
| **C-8** | applied | A1.8 T-PANEL: the buffer the bytes land in; `fc_rows_after_marker` +1 a row |
| **C-9** | applied | A1.6, A1.11: four pointers |
| **C-10** | applied | A1.9: R-DM-SINGLEBUF restated |
| N-1 | applied | Context 3: C's sequencing; the `gov_present_gated` case |
| N-2 | applied | A1.7: "a construction for the reach, a check for the layout" |
| N-3 | applied | A1.7: Gate 3 runs T-ID as soon as the switch is coded |
| N-4 | applied | A1.1: the `ctx == NULL` path stated unreachable |
| N-5 | applied | A1.10: ADR-0044 D2, why no annotation |
| N-6 | applied | A1.11: the option's help text at Gate 3 |
| N-7 | applied | Context 6, A1.5: LACE figures |
| N-8 | no change | A1-1's recommendation stands, with S2's evidence named |
| N-9 | no change | the reviewer's confirmation |
