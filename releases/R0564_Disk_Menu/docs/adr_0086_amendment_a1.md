## Amendment A1 (PROPOSED 2026-11-17; not ratified) - the panel by a sink switch: `fb_on_line` left as shipped

*Draft for `docs/adr/0086-disk-menu.md`, appended at ratification. The Amends notes of A1.9 are applied in the documents they amend at ratification, dated. The code is Gate 3's.*

- **Model in force:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent at the main session's request, configured effort high (`~/.claude/settings.json`, `modelSettings."claude-opus-5-5".effortLevel`). Rule 14: this is ADR text drafted by the Gate 3 escalation, at Gate 1; it is reviewed blind before ratification, as revision 2 and 3 were.
- **Carries out his choice of 2026-11-17, as received:** *"S: scambio a pannello visibile (Recommended)"*, between the three options of `releases/R0564_Disk_Menu/docs/gate3/tid/options.txt`.
- **Evidence** (paths relative to `releases/R0564_Disk_Menu/docs/gate3/` unless stated): `gate3_record.txt` section 1; `tid/options.txt`; `tid/tid_verdict_c04efd0b.txt`, `tid/tid_verdict_experiment_b.txt`; `tid/option_s_word_diff.txt`; `tid/option_s_alignment_and_drain.txt`; `tid/option_s_prototype_patches.txt`; `tid/fb_on_line_*.txt`, `tid/fb_on_line_panel_option_*.txt`; the instrument `../tests/host/tid_compare.py`, `../tests/host/check_fb_on_line_identity.sh`. Code citations are of the base tree `a2b1e900`, whose `src/` is `main`'s (`git diff --stat a2b1e900 debbe2be -- src include` is empty), unless a commit is named.

### A1 Context

1. **T-ID failed on the ratified form.**
   - **The base counts.** The shipped recipe at `a2b1e900` rebuilds `kernel8-r0559-shipped.img` byte for byte (sha256 `a0c8f9dc…`; `gate3_record.txt` 1.1).
   - **The ON image.** R0564's F image at `c04efd0b` carries D4.1's test: one compare and one branch in `fb_on_line`, then a tail call `b fb_panel_line` into a `noinline` function holding the two variants. Its `fb_on_line` has both store loops with the same instructions and a **different register allocation**:
     - doubled loop, base: `ldrh w4,[x6]; … str w4,[x5]; str w4,[x7]; cmp x9,x5`;
     - doubled loop, ON: `ldrh w5,[x7]; … str w5,[x6]; str w5,[x8]; cmp x10,x6`;
     - the rest of the function: 89 instructions only in ON outside the permitted list, 90 only in the base (`tid/tid_verdict_c04efd0b.txt`).
   - **The instrument is sound.** `tid_compare.py --selftest` passes: the base against itself, and a one-register change is caught.
   - **Acceptance 10 holds the consequence.** "a difference returns the release to Gate 1" (`docs/adr/0086-disk-menu.md:343`).
2. **The cause, as read from the listings.** The test sits after `row` is computed. So `top`, `n`, `cols`, `first` and `line->colour` must be live in `x2`-`x6` at the branch for the tail call, and GCC allocates the whole function around those registers.
   - A second placement was tried in scratch: right after the short-grant guard, with a `(fb, line)` call. It also fails (`tid/tid_verdict_experiment_b.txt`).
   - **Both builds also moved the two loop heads:** the doubled loop from address mod 16 = 0 to 8, the woven loop from 8 to 0 (`tid/option_s_alignment_and_drain.txt`). The 28-byte doubled loop then spans three 16-byte fetch blocks instead of two. That is a layout change, not only a renaming. D4.1's sentence "so that `fb_on_line` itself gains one compare, one branch and one call, and T-ID compares its existing loops unchanged" (`0086:140`) does not hold at `-O3 -flto` for this function.
3. **Who calls the sink's `on_line`, and on which core.**
   - **The call sites.** The machine calls `bus->display->on_line` at `src/machine/am_bus.c:1624` (the in-clock path, no log), `:1730` (the started-cores drain) and `:1758` (the single-core drain).
   - **What `display` is.** A pointer: `const struct am_display_sink *display;` (`include/aminds/am_bus.h:551`). `am_bus_display_attach` stores the caller's pointer, `bus->display = sink;` (`am_bus.c:902`), "`sink` is borrowed - nothing is copied" (`am_bus.c:873`).
   - **The object it points to** is `g_fb_sink` (`src/hal/rpi4/main.c:830`), a file-scope HAL object of the board's `main.c`:
     - filled by value from `am_fb_rpi4_sink` (`main.c:4028`), which sets `on_line` to `fb_on_line`, or `fb_on_line_c0p` in probe images (`am_fb_rpi4.c:1096-1102`);
     - handed by address to `guest_run_kickstart` (`main.c:4050`), which attaches it (`guest.c:915`).
     - It is not part of `am_machine_t`.
   - **The core.** Every caller of the three sites is the machine's step and boundary path, on the bus process, which is core 0. Core 1's worker calls only `am_cores_worker_run` (`smp_den_worker_main.c:13`), a loop over `am_cores_worker_step` (`am_cores.c:61`), whose work is `am_denise_replay` (`am_cores.c:54`). Core 2 draws nothing: "Core 0 keeps the drain, the draw, the clean and the governor" (`docs/adr/0084-flip-core.md:101`).
   - **Program order.** In the drain's row loop the generated code reloads `bus->display` and then `on_line` for every row, immediately before the call: `ldr x0, [x19, #40]; … ldr x3, [x0]; … blr x3` (`tid/option_s_alignment_and_drain.txt`, `am_bus_present+0x424..0x444`). The previous row's `on_frame` is called in between, and the cut hook `ks_cut` runs inside it (`am_fb_rpi4.c:1090`). So a core-0 store to `g_fb_sink.on_line` at the latch takes effect at the next row: the first row after the field marker. That is the semantics of the latched word `panel_top_x` today.
4. **The three options** (`tid/options.txt`):
   - **S**, his choice: `fb_on_line` untouched; a second function draws through it, then copies the panel over the rows just drawn; the sink's `on_line` is switched at the latch.
   - **F**: a full second line function selected by the same switch.
   - **R**: relax T-ID.
5. **S measured, in scratch builds** of the shipped configuration (`tid/option_s_word_diff.txt`):
   - **S with a direct call.** `fb_on_line` is 128 instructions at the base's address `0x809d0`. It differs from the base in **4 words only**: the two `adrp`/`add` pairs that address `g_xrgb_lut` (`am_fb_rpi4.c:429`), which moved in `.bss`. But it passes only because GCC inlined a private copy of `fb_on_line` into the new function (205 instructions, no `bl`) and left the pointer-called copy alone.
   - **S2.** `__attribute__((noinline))` on `fb_on_line` keeps the direct call, and `fb_on_line`'s own body then **changes in 88 words**.
   - **S3.** The new function reaches the base only **through a pointer saved at wiring** (`blr`). `fb_on_line` again differs in the same 4 data-address words only, at the same address, with the same loop heads. Here nothing depends on an inlining decision.
6. **The cost of S** (computed from `releases/R0564_Disk_Menu/docs/gate0/panel_cost_out.txt`; nothing measured):
   - **Menu closed:** no added instruction on the line path. The ratified form's per-line test was about 256 a field, `:4`.
   - **Menu open:** the copy is *added* to Denise's span rather than replacing it, **+3,980..4,389 cycles a covered line** (the 8-bit-index row, `:9`). Over 128 covered lines that is **+509,440..561,792 cycles a field, i.e. +340..375 us at 1.5 GHz**.
   - **Against the margins:** the S1 peak's headroom is 3,216 cycles a line (`:21`), so on a covered line at the S1 peak the copy exceeds the line's headroom by 764..1,173 cycles. Over a field, the S1 peak's headroom is about 3,216 x 312 cycles, about 670 us, and the copy takes 51-56 % of it. The worst window's rule-L margin is 2,454 us (`:20`).

### A1 Decision

**A1.1 - D4.1 replaced: the composition point.**
- **`fb_on_line` is not edited.** Its text and its generated code are the shipped image's (A1.6).
- **A second line function, `fb_on_line_panel(ctx, line)`**, in `am_fb_rpi4.c`, under `AMINDS_DISK_MENU`, does three things in order:
  1. calls the base line function **only through a function pointer saved at wiring** (never by name, so that `fb_on_line` keeps no direct caller and stays only address-taken, as on the base);
  2. returns unless the line is under the panel, by the same unsigned compare D4.1 states (`(top - (panel_top_x ^ 0x80000000)) < 256`, `top` the row the base just drew);
  3. **overwrites columns `[px0, px1)` of the row or rows the base function just drew** with the panel's index row `(top - TOP) >> 1` through the panel's palette: one row under LACE, two rows with LACE clear (the base's own row rule).
- **The panel is still never a per-pixel predicate**, and the panel's columns are still `[px0, px1)` whatever `n` is.
- **The result is pixel-identical to D4.1's five ranges.** The base function has already drawn Denise's columns `[0, n)` and black over `[n, min(cols, width))` (`am_fb_rpi4.c:1015`, `:1036`). With `px1 <= width` (the panel's `fits` rule, D4.3), the overwrite leaves exactly: Denise's columns left of the panel, black left of it on a short line, the panel, Denise's columns right of it, and the black tail.
- **The frame hash stays ahead of every panel pixel by construction.** It is the base function's first statement (`am_fb_rpi4.c:908`), and the base function runs before the copy.
- The R-PO stage's replica sinks still do not get the panel (unchanged).

**A1.2 - D4.2 restated.** The publication burst is still rejected, for its place on the field boundary's critical path. The phrase "the copy replaces the stores it skips" no longer describes the design: under A1.1 the copy is *added* to the stores it covers, on the covered lines only (A1.5).

**A1.3 - D4.3 amended: the switch is the visibility latch.**
- **At the same points as today's latch:**
  - in `ks_cut` inside its `!lace || lof` gate, after `fc0_cut` (`main.c:2097-2098`);
  - in `gov_present_gated` inside the same gate, after the flip or `fc_cut_publish` (`main.c:1436`, `:1446`, `:1453`).
- **What the latch writes:** the two latched words (`panel_top_x`, `panel_buf`), as now, and **one more store, the sink's `on_line`**: `fb_on_line_panel` when the panel is shown (`panel_top_x != 0`, i.e. `want && fits`), else the base function. The sink is attached to the panel once at wiring (`am_fb_rpi4_panel_attach` takes the sink's address).
- **What that store is not:** it is a store to `g_fb_sink` (`main.c:830`), a HAL object. It is not to a machine object: the machine's `bus->display`, the pointer, is never written by it (Context 3). It adds no load of a core-2 cell, no clean, no mailbox, no UART and no wait.
- **When it takes effect:** at the next row the drain delivers (Context 3). So every row of a presentation unit is drawn with one function, as every row is drawn today with one value of `panel_top_x`.
- **"A published frame never holds half a panel"** is unchanged, and is still claimed for images with a flip only (R-DM-SINGLEBUF).

**A1.4 - The probe image (`AMINDS_CORE0_PROBE`).**
- Today the sink's `on_line` is `fb_on_line_c0p`, which brackets the base draw as `C0P_DRAW` (`am_fb_rpi4.c:1044-1049`, `:1100`). In the probe image:
  - the latch switches between `fb_on_line_c0p` and **`fb_on_line_panel_c0p`**, which brackets the whole of `fb_on_line_panel` as `C0P_DRAW`;
  - the pointer `fb_on_line_panel` calls through is the **unbracketed** `fb_on_line`.
- So `C0P_DRAW` counts one bracket a line in both states, and with the menu open it holds the base draw plus the copy: the measure boot 4 needs (R-DM-COST).
- In every other image the saved pointer is `fb_on_line`, and the closed state's `on_line` is what `am_fb_rpi4_sink` returned.

**A1.5 - D4.6 replaced: the cost** (computed, not measured; R-DM-COST):
- **menu closed:** **no added instruction on the line path**. The function the drain calls is the shipped one (A1.6). The latch adds one store per presentation unit.
- **menu open:** **+3,980..4,389 cycles a covered line, +340..375 us a field** (Context 6), on top of Denise's draw. At the S1 peak this exceeds the covered line's headroom and takes about half the field's.
- **the render** (into the back panel, at `ks_field`) is unchanged: D4.6's bounds stand (the open and the first change 170-375 us; a cursor move 44-92 us, 66-138 us under LACE; any render at most the whole panel).
- Several keys in one field still make one render.

**A1.6 - D4.5 and the buffers.** The storage is unchanged: 8-bit indices, 640 x 128 a buffer, double-buffered, the 16-entry palette. So are the stale-row masks, the render and its bound *k·c + c* (D4.6), and the swap at the latch. D4.5's assumption ("its per-column cost equals Denise's") now prices an added copy, and the board measures it (A1.8).

**A1.7 - Acceptance 10 (T-ID) replaced, stronger:**
- **(a) the base:** as ratified (the shipped recipe at `a2b1e900`, counted only if its `kernel8.img` is byte-identical to the shipped file).
- **(b) the identity:** `fb_on_line` of R0564's F image is **word for word identical** to the base's, except words that encode data addresses: each `adrp` and the `add` / load / store immediate that completes the same symbol's address. Normalised as T-ID's instrument does, both name the same symbol.
  - Same instruction count.
  - **Same entry address modulo 64**, so every instruction keeps its cache-line and fetch-block position, the loop heads included.
  - Exactly one symbol matching `fb_on_line` or `fb_on_line.*`.
- **(c) the reach:** **no `bl` or `b` whose target is `fb_on_line*` anywhere in the image's disassembly.** The function is only address-taken.
- **(d) a failure** of (a), (b) or (c) returns the release to Gate 1, as ratified.
- **The instrument:** `tid_compare.py` gains an identity mode for (b) and (c); its `--selftest` must also fail a copy with one register changed, a copy with the entry moved by 8 bytes, and a listing with one added `bl fb_on_line`.

**A1.8 - Acceptance 8 (T-PANEL), Acceptance 9 (T-HASH), R-DM-COST:**
- **T-PANEL:**
  - **menu closed:** the sink's `on_line` is the base function (pointer equality after every latch with the panel hidden).
  - **menu open:** every row's bytes equal the base function's, except columns `[px0, px1)` of rows 128..383, which hold the panel:
    - at 672 and 640 wide;
    - with LACE clear and set;
    - on short lines and on both parities.
  - **The switch** changes only at a latch, never between two latches (a render between two latches changes neither `panel_buf` nor `on_line`). A grant without `fits` never switches.
  - The stale-mask cases are as ratified.
- **T-HASH:** holds by construction (the tap is the base function's first statement), and the test of the stream with the menu open and closed is kept.
- **R-DM-COST, restated:**

  | what | owner | trigger |
  |---|---|---|
  | the panel's cost with the menu open is an **added** copy, computed +340..375 us a field (A1.5) under D4.5's assumption | R0564's sitting (boot 4, the probe image) | boot 4's reading: rule L with the menu open through *Spooky Town*'s t = 30-45 windows, and `C0P_DRAW` with the menu open against closed; a rule-L failure with the menu open returns the release to Gate 1 (Question A1-2) |

**A1.9 - Amends, changed by A1** (the ratified rows' notes are re-annotated in place, dated):

| # | text | kind | change |
|---|---|---|---|
| 18 | ADR-0058 A2's placement sentence (`0058:693-697`; ADR-0086's note at `0058:712`) | **withdrawn** | A2's "ONE test per line, at the top of `fb_on_line`" stands **unamended**: `fb_on_line` gains no test. The panel is selected per presentation unit, by the sink's function (A1.1, A1.3) |
| 19 | ADR-0058 A3.D4 cost table (`0058:1187-1199`; the note at `0058:1205`) | annotation **rewritten** | the panel's row: menu closed, nothing; menu open, the span's copy **added** on the 128 covered lines, computed +340..375 us a field (A1.5) |
| 22 | ADR-0081 D8.4 (`0081:144`; the note at `0081:146`) | annotation **rewritten** | the panel's stores follow the frame-hash tap **by construction**: the base line function, whose first statement is the tap, runs before the copy (A1.1) |
| 23a | ADR-0084 D14.3 (`0084:309`; the note at `0084:311`) and `ks_cut`'s contract comment (`main.c:2081-2087`) | annotation **rewritten** | `ks_cut` writes, inside its lace gate and after `fc0_cut`: the two latched words; **the sink's `on_line` (one store to a HAL object, `g_fb_sink`; no machine object)**; `back` and `lseq` after a completed render; and, in the `Inserting` flow only, `latched_mark`, `carried`, `published_nf` and `row_latch_head` (one load of core 0's own `fc.head`). No further load of a core-2 cell, no clean, no mailbox, no UART, no wait (spec C-12's exact count, extended) |
| 23b **(A1, new)** | ADR-0072 D4 (`0072:38`): "both sinks' attach and detach return `AM_ERROR_INVALID_ARGUMENT`" inside a callback; `am_bus_display_attach`'s rule that the rows waiting in the log "belong to the CURRENT sink" (`am_bus.c:886`) | annotation | the board's display sink changes **its own function** at the presentation unit's start, from `ks_cut` inside `on_frame` or from `gov_present_gated`. This is not an attach or detach: the sink object, the machine's `bus->display` and the log are untouched. The rows delivered after the change go to the new function, exactly as the rows after the field marker take the latched word today (Context 3) |
| 17, 20, 21, 23 | | unchanged | |

**A1.10 - What does not change.** D4.4 (the geometry), D4.7 (memory, plus two pointers), D4.8 (the constants spelled once in `am_fb_rpi4.h`), D5-D9 and every other Amends row. Also unchanged: core 0 draws, core 2 writes no pixel, the clean precedes the publication, and core 0 never waits for core 2 (ADR-0084 D1.1, D4.3, D4.7, D15.1).

### A1 Alternatives considered

- **The ratified form (one test in `fb_on_line`, a `noinline` tail call).** Fails T-ID: registers and loop layout (Context 1, 2).
- **The test placed earlier, with a `(fb, line)` call.** Fails T-ID too: closer, but the loops still move, and the tail call is lost (`tid/tid_verdict_experiment_b.txt`).
- **F: a full second line function selected by the same switch**, drawing D4.1's five ranges itself without calling the base.
  - Same T-ID proof as S (`fb_on_line` only address-taken).
  - Menu closed: 0. Menu open: about 0 net (the copy replaces the span, D4.5's assumption).
  - Price: a second copy of the line logic (geometry, the flip-core buffer index and its `fc_rows_after_marker` count, two bodies, two tails) and of the frame-hash tap, which T-PANEL and T-HASH would have to keep equal to `fb_on_line`'s.
  - Not chosen.
- **R: relax T-ID** to "the same instruction sequence under a consistent register bijection". The ratified code would stay: one test a line closed, about 0 open.
  - To keep the F1 protection (Context 11: a loop split cost rule L, -33,025 us at t = 10), R would have to pin:
    - the isomorphism;
    - the loop-head layout (mod 16 or mod 64);
    - the absence of loop transformations (R0559's `tests/target/check_audio_loop_split.sh` extended to `fb_on_line`);
    - boot 2's and the probe's board readings.
  - **The measured build already fails the layout pin** (Context 2), so R would accept a codegen change on the line path that only the board could judge. Not chosen.
- **S with a direct call.** Passes on this compiler only because GCC inlined a copy (Context 5). With `noinline` it fails (88 words). Rejected for A1.1's pointer-only reach.

### A1 Consequences

- **Core 0 with the menu closed** runs the shipped line function: T-ID proves it word for word (A1.7). The closed path's only addition is one store a presentation unit.
- **Core 0 with the menu open** carries an added +340..375 us a field (computed). The machine keeps running while the menu is open (his Q4 a), so this is real time. Boot 4 measures it; a rule-L failure there is R-DM-COST's trigger.
- **One sink function changes at the latch.** ADR-0072 D4's contract is unchanged in substance and annotated (23b).
- **No per-line test is added to `fb_on_line`.** ADR-0058 A2's sentence stands unamended.
- **The release's code at `c04efd0b` changes in `am_fb_rpi4.{c,h}` and `main.c` only**, in the parts spec revision 3 lists: the per-line test and `fb_panel_line` removed; `fb_on_line_panel` (and `_c0p`); the attach and the latch; `am_fb_rpi4_t`'s new members.

### A1 Questions for Francesco

1. **Ratify Amendment A1** (the sink switch, the stronger T-ID, the restated cost and the Amends rows above).
   - (a) **Ratify as written.** It is the form of his choice "S", in its pointer-only shape, which is the one that makes the identity a construction rather than a compiler's decision.
   - (b) Ratify with S's direct call instead of the pointer. It is simpler, but the identity then rests on GCC's inlining choice on each build; T-ID (b) and (c) would still catch a change.
2. **The menu-open cost, now an added +340..375 us a field (computed).**
   - (a) **Keep R-DM-COST's rule as ratified:** rule L with the menu open, in every window of boot 4, `lead_min_us >= -5000`; a failure returns the release to Gate 1. The machine runs while the menu is open (Q4 a), so its time must keep pace then too.
   - (b) Accept rule L failing while the menu is open, and require it only with the menu closed. The guest's time would then slip while you are in the menu. That is a change of the meaning of Q4 (a) and of rule L, which is yours.
