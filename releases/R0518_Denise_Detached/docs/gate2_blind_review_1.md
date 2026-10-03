# ADR-0066 revision 1 — blind Gate 2, attempt 1 (2026-10-03): FAIL

Reviewer: a subagent (Opus), given Manifest v2.1, the ratified ADR-0063/0064/0065, ADR-0066 revision 1, the Reference's Denise code, ADR-0037/0038/0042/0043/0054/0058, the structure check, the exporter and R0517's spec. Five blocking findings, seven conditions, ten minors — all applied in revision 2 the same day.

## Dispositions (the author's, 2026-10-03) → revision 2

| finding | disposition |
|---|---|
| **B1** the order within a clock: Copper, sprite DMA and the landing precede `den_tick(h)`, the CPU's write and a reset follow it (its flush replays h first) — revision 1 applied every entry before `den_tick(h)`; the entry lacked the source ADR-0063 D2 (b) requires | accepted — entries carry a **phase** (ENGINE / CPU); ENGINE entries apply before `den_tick(h)`, CPU entries and resets after; the order key is (line, hpos, phase, sequence) |
| **B2** "two records" contradicts the barrier on step boundaries: k+2 records live across a k-line step | accepted — the replay runs at the **close of the line** (the first clock of the next, on the host: the Reference's own delivery point), so two records suffice and what a k-line step leaves is k deltas queued for their barriers; the queue depth on cores is R-DN4 |
| **B3** the reset window missed a reset executed after line N+1 ends but before the boundary | accepted — a delta bit is dropped when its key precedes the last reset the bus process executed up to the boundary, whichever record holds it |
| **B4** `bpl_dat[plane−1]` is written on every plane fetch and a `BPL1DAT` write loads the six live words: the image could not reproduce them | accepted — the `BPL1DAT` entry carries the six live words; no separate `BPL2–6DAT` entries (ADR-0063 D2 (b)'s requirement met by the six words) |
| **B5** citations: ADR-0054 D6 → D2; ADR-0043/0045 → 0039/0051/0053 | accepted and corrected |
| C1 the row must be read from the current buffer after the replay and delivered at once | accepted — D3 |
| C2 quiet runs never include hpos 0; flags re-tested per clock | accepted — D2 |
| C3 the exporter: field boundary on the bus wrap (ADR-0069), rows stamped from the record not `den_line_vpos`, audio partition and model ticks on the wrap, drain at the end, check `RESET` in titles | accepted — D3, Consequences |
| C4 the board's per-field present after the deliveries | accepted — on the host the delivery is the Reference's point; D3 |
| C5 a disposition for every check of the structure script | accepted — D7, (1)–(18) |
| C6 no live copies of `bplcon1/2`, colours, `clxcon`; name the colour field | accepted — D5, D2 (`colour[32]`) |
| C7 the barrier /KBRST reset stamped at the boundary's clock in the CPU phase | accepted — D1 (c) |
| minors | accepted (227 entries; 49 landings; the flags' real derivation; R-SK12 as the vehicle; R-SK11 closed; the release document's item 2; the LUT global; the profile instrument; PAL-only; LACE) |

---

## The report, verbatim
VERDICT: FAIL

BLOCKING FINDINGS:

B1. D1/D2: the order within one clock is wrong, and a ratified field is missing from the record. The Reference does not run "entries first, then den_tick" at a clock h:
- `enter_one_cck` (`am_bus.c` ~92–98) advances the timing and then runs `am_chipset_tick`. Inside the tick the engine order is bpl, cop, spr, then the den append (`am_chipset.c` ~10583–10601), then blt.
- The 68000's access happens after the grant (`am_bus_cpu_cycle` ~506–700), with `timing->hpos == h`. By then `den_tick(h)` is already in the pending run, so `am_chipset_custom_write`'s flush (~1414) replays h first. A CPU write stamped h therefore takes effect from h+1.
- A `RESET` instruction runs `am_chipset_reset` at the end of the step (`am_machine.c` ~504), also after `den_tick(h)`. The reset drops the pending run (~965–985), so the clock-h output and the clxdat produced at h are zeroed.
- Only the landing (`bpl_tick`), Copper writes (~4838) and sprite DMA writes (~5232) come before `den_tick(h)`.
- D2 as written moves every CPU write (colours, BPLCONx, sprite registers, BPL1DAT) and every reset one clock early. That changes rows and breaks ε = 0.
- D1's entry `{hpos, select, value}` also drops the "source" that ADR-0063 D2 (b) requires ("with its colour clock and source"). The source is exactly what is needed here.
- Fix: carry the writer class or an explicit phase on each entry. Apply engine-phase entries (landing, Copper, sprite DMA) before `den_tick(h)`. Apply CPU-phase entries and resets after `den_tick(h)`. A CPU write at clock 226 carries into the next line through the image. Use the same phase to order D4's "last production" against a reset at the same clock.

B2. D1: "two records" contradicts ADR-0063 D1 and R0517's loop. The barrier is the first step boundary at or after the line's last clock (`releases/R0517_Line_Loop/specs/line_loop.md` §1), so at barrier N+1 three records can be live at once:
- line N's, waiting for its replay;
- line N+1's, closed;
- line N+2's, already partly filled with entries stamped before the boundary.

When one step spans k line ends (ADR-0063 D1: "k barriers … at that one boundary"; a nasty blit holding the CPU can span many lines), k+2 records are live. Fix: use a per-line record queue, bounded by a stated maximum step length in lines with overflow as a status error. Alternatively, replay each record as soon as its line closes and keep only the deltas queued for their barriers.

B3. D4: the reset window is incomplete, so there is an undisclosed divergence that contradicts §17.6's "Nothing else". The rule only drops a delta bit older than a reset "in line N's or line N+1's record". A reset executed after line N+1 ends but before barrier N+1's boundary is missed: either a `RESET` instruction that straddles the line end, or any reset inside a k-line step. That reset sits in line N+2's partial record, or in later records. The live `clxdat` was zeroed by it, yet the merge ORs line N's bits back in, which the Reference's reset had cleared. Fix: drop every delta bit whose last production, ordered by (line, hpos, phase), precedes any reset the bus process executed up to this barrier's boundary.

B4. Context and D1/D2: the input-writer list is incomplete. The Context says the writers are "exactly three … the plane-1 landing in bpl_tick". In fact `bpl_tick` assigns `bpl_dat[plane-1]` on every plane fetch (`am_chipset.c` ~4231), and a CPU or Copper `BPL1DAT` write calls `den_load` on the six live words (~1583–1584). The private image cannot reproduce those words:
- D2 replays a landing "exactly as `den_load_words`", which never updates the image's `bpl_dat[]`.
- Plane 2–6 DMA landings between plane-1 landings are not recorded at all.

So a `BPL1DAT` write after DMA loads the wrong words. This contradicts §17.3's "Denise honour[s] every [Copper write] … at that position". Fix: a `BPL1DAT` register entry carries all six live `bpl_dat` words at the write, as landings already do. The `BPL2–6DAT` widening then becomes unnecessary; drop it or justify it.

B5. Citations (§6.4; Francesco's 2026-09-06 ruling makes a misattributed citation blocking):
- D2's "ADR-0054 D6's quiet runs": ADR-0054 D6 is "Bounds". The quiet run is ADR-0054 D2.
- The Scope line ("ADR-0037/0038/0042/0043/0054 — Denise's cycle-level rules") and D2 ("ADR-0037/0038/0043/0045's Denise") cite ADR-0043, which is the serial quiescence gate, and ADR-0045, which is Paula's audio output.
- The same lists omit ADR-0039 (collisions, the subject of D4), ADR-0051 (collision LUT) and ADR-0053 (hoists).
- Fix: cite ADR-0054 D2, replace 0043/0045 with 0039/0051/0053, and keep 0042.

CONDITIONS:

C1. D3, how the row is published:
- Unchanged `den_tick` publishes line N's row only at line N+1's `hpos == 0` (`den_done_*`, `den_cur ^= 1`, ~9176–9182). At the end of line N's replay the row is still in `den_line[den_cur]`, `den_units` and `den_line_vpos`.
- If `am_chipset_display_line` (~9716) is used, as D5 implies, line N−1 is delivered at barrier N+1. That is two lines of latency, and the run's last row is never delivered.
- State the accessor: read the current buffer after the replay. Deliver each row straight after its own replay, before the next replay overwrites it; this matters when k replays run at one boundary. Restate ADR-0037 C3 on that basis.

C2. D2, quiet runs:
- A quiet run must never include `hpos 0`. `den_quiet_run` (~9528) skips the line rotation and the `den_spr_quiet` derivation; in the Reference, `hpos 0` is always a full `den_tick` (~10590).
- Keep ADR-0054 D2's re-test of the flags before every clock.

C3. D3, the exporter:
- Reconcile with ADR-0063 R-SK7, which gives the field boundary to ADR-0069, keyed on the bus process's wrap.
- Do not infer the wrap from `den_done_vpos`. A reset zeroes `den_line_vpos` (~1001), so a mid-field row stamped vpos 0 would split a field under the "vpos below previous" rule. Attribute rows by the frame and line the record carries.
- In `refexport.c` (~316–338), `field_done` also closes the audio partition and triggers `am_kbd_model_tick` / `am_pointing_model_field`. State that these stay on the bus process's wrap.
- At the run's end, drain the last field's final row rather than finalising without it.
- Check whether any acceptance title executes `RESET` mid-run.

C4. D3, the board:
- `gov_present_gated` (`main.c` ~1220–1240) flips the buffer and sets field parity at the wrap. "Nothing visible changes" holds only for late rows outside the window (vpos ≥ 300).
- Fix the order: the barriers' deliveries at a boundary come before the per-field present. Or disclose that a k-line step across the wrap delays rows inside the window.

C5. D7: give a disposition for every check of `tests/check_denise_structure.sh` (1)–(18), not two. In particular:
- (1) the engine order becomes B1's phase rule;
- (3) `den_load` sites;
- (6) `bpl_vertical_open(const am_chipset_t *)` is shared by Agnus's fetch gate (~4188) and `den_window` (~9083). It must become a function of (diwstrt, diwstop, vpos), or check 6 is re-decided;
- (14) `clxdat` writers: the merge replaces `den_collide`;
- (15), (17), (18).

C6. D5:
- The live copies of `bplcon1/2`, the colours and `clxcon` are justified by "a CPU read of a readable register, where one exists". None exists on OCS (F-DD1), and nothing in the bus process reads them outside `den_*` and reset. Drop them or state the real reason.
- If the colour copy keeps the name `den_color`, ADR-0063 D2 (e)'s `den_*` exclusion removes it from the hash. Name the field.

C7. The barrier `/KBRST` reset (ADR-0063 D4 (c), "head of the next line's record"): stamp it at the boundary's actual clock in the post-den phase. Line N+2's entries before the boundary already precede it; applying the reset at hpos 0 would invert that order.

MINOR:
- D1 capacity: the 256-entry argument names only the Copper and the CPU, but sprite DMA is a third writer (F-DD2). A simpler bound holds: one chip-bus slot per colour clock, so at most 227 writes per line.
- D1 says "57 in a hires line", but the code says the DDF clamps landings to at most 49 (`am_chipset.c` ~4278). 64 holds either way.
- Context: the quiet flags are not "derived from those inputs on write". They are set by `den_tick`'s end-of-tick predicates (~9334–9355) and cleared by writes and loads (~1817, ~7645).
- R-SK12 is about the process-wide write taps; it names the `sizeof(am_machine_t)` assertion only as its owner's vehicle. Cite it as such.
- R-SK11 (stamping writes) is closed by this ADR but not mentioned.
- The release document's item 2 still lists "ADR-0054's deferred run" among what Denise executes, while D2 retires it.
- `g_clx_hits_lut` / `g_clx_hits_ready` (~8399) are a lazily initialised process global. Harmless on one core; initialise once at init before Components on Cores.
- `am_ep_den_class_hv` (~10056, `AM_ENGINE_PROFILE`) and `main.c`'s instrument class table read Denise state and must move with it.
- The 0..226 stamp is PAL-only (`am_timing.c` `long_line` exists for NTSC). Say so.
- D5 keeps `bplcon0` for BPU/HIRES. It should also name LACE (`am_chipset_interlace_enabled`, `am_bus.c` ~83).

This verdict is a recommendation; ratification is Francesco's. No repository file was modified.
