# ADR-0054 — The deferred Denise and the quiet run: Denise's work runs at the first observation, never observably late; idle runs emit as one

- **Status:** **SHIPPED and A72-CONFIRMED 2026-09-10 — the second D5 reading: spike median `wall_ms` 28,141.0 vs base 29,681.5 = 94.81 % (5.19 % faster) against the ≤ 96.5 % bar; merged to main `5f059e84`; `releases/R0446_Denise_Deferred_Quiet_Run/docs/gate5_reading.md`.** RATIFIED by Francesco 2026-09-09 ("Ok ratifico"); D3 Amendment A1 RATIFIED by Francesco 2026-09-10 ("Ratifico" — the run emit as a second, named emit site, checks 8/11/17 re-decided, AND the one-time disposition of D5's host floor as proposed)** — the **Amendment A2 (R0580) RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)") — the quiet run's window test: the interval overlap and its "cannot degenerate" argument are replaced by an event pair (HSTART, HSTOP) and the picture-end boundary in the run's position range, O(1) in its length; see the end of this document.**
  D5 threshold (3.5 %: spike median `wall_ms` ≤ 96.5 % of base) confirmed
  as proposed and unmovable after the reading; check 18's two argued
  exclusions and the log arrays' loop reset ratified as §6.3 decisions.
  This is the clean ratified text; the Gate 2 history — four blind Opus
  reviews (FAIL / FAIL / FAIL on one paragraph / PASS WITH CONDITIONS), the
  design re-derived exact independently each time, every finding applied —
  is in `releases/R0446_Denise_Deferred_Quiet_Run/docs/adr_history.md` and
  `docs/gate2_review_attempt1..4.md`. Drafted as PROPOSED at Gate 1 the same
  day.
  **Gate 3 is additionally gated on the A72 arm reading (D5): if the spike
  arm shows no model-side gain on the target, this ADR is withdrawn before
  any implementation on the release branch, as R0439 was.** Amends
  **ADR-0037** D3/D6 (when `den_tick`'s per-clock work executes),
  **ADR-0038** D4/D5/D6/D8 and **ADR-0039** D3/D5 (the single-site and
  single-producer invariants — kept by two shared helpers, one check
  re-decided, one producer licensed), **ADR-0042** D3 (its "inside the loop"
  shape, for the quiet case only — alternative (G) adopted there with its
  objections answered one by one) and D4/D5 (how the per-clock goldens
  observe), **ADR-0053** (the quiet run runs where `den_shift_cck` is
  skipped). Every Denise convention (C-DN1…C-DN10, C-DS9, C-CX1…C-CX8) is
  unchanged; every observable value — CLXDAT at every read, the published
  line at every boundary — is bit-identical.
- **Date:** 2026-09-09.
- **Release:** R0446 (Denise deferred + quiet run). Gate 0 record:
  `releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md`
  (F-DD1…F-DD8); research: `research/Denise_Cost/findings.md` §9–§10 and
  `report.md` — **both exist only on the scratch branch
  `research/denise-s2-defer`** (head `06a666ec`, which carries the
  corrected §9/§10; the staged arm images were built at `c5449e66`, whose
  model code is byte-equivalent — the difference is an `extern`
  declaration, profile-only code and comments), not on main; that branch
  also carries the measured prototype.

## Context

RTF-3's criterion is busy + output ≥ 1.15× (Francesco's §4.5.1 decision,
2026-09-08); measured 1.18× (R0442 Boot 1); R0445 shipped ~4 % on the model
side (host, `MEASURED ON QEMU/M1`; A72 pending); the governor (R0444) is being read tonight. Denise is
~40 % of the A72 run: `den:window` 204.3 cyc/CCK (30.66 %), `den:border`
94.9 (5.84 %), `den:vclosed` 78.4 (3.63 %) (Boot 3, busy_real). The
Denise-cost research established in cycle 2 that reordering the per-period
work does not pay (−1.4 % / −2.3 % with whole-line batches — the
dispatch/locality half of the structural hypothesis is refuted), and that
the **idle** part of Denise's work — the border and the vertical blank,
37–42 % of the busy guests' clocks, 100 % of an idle display's — is
expensive only because it is done per period: three stores, a bound test,
the hold, two helper entries and the loop, ×4 per clock. R0439 tried to skip
that work per clock and lost on the A72 (`den:window` 194.0 → 218.2
cyc/CCK, the run ~5 % slower) because its predicate taxed the in-window
periods. The quiet run skips it **per run**, which needs to know the run's
extent in advance — which the deferral provides. Measured on the host
(`MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved ×4, exact on every
oracle): **busy_real +7.0 % (7.55× → 8.12×), busy +8.1 %, rulez +43 %**.
Projected busy+output on the A72: 1.18× → **~1.26× (ESTIMATED = 1.18 ×
1.07; A72 TO VERIFY)**.

## Decisions

### D1 — The deferred Denise: `den_tick`'s per-clock work executes at the first observation or input change after its clock, never observably late

`den_tick(chipset, hpos, vpos)` (its signature narrowed to what it reads —
it read nothing else from `timing`) is no longer called at its own colour
clock except at `hpos == 0`. Every other clock is appended to the **pending
run** — `den_defer_hpos0`, `den_defer_n`, `den_defer_vpos`: one contiguous
span inside one line — and the run is **flushed** (replayed in order,
`den_tick` per clock) at the first of:

1. **an input write through `am_chipset_custom_write`** to a select
   `den_tick` or its callees read: BPLCON0/1/2, DIWSTRT/DIWSTOP, COLOR00–31,
   CLXCON, BPL1DAT, SPR0POS…SPR7DATB (`den_input_select`, one predicate);
   CPU, Copper MOVE (`cop_execute`) and sprite DMA (`spr_deliver`) all
   arrive here (F-DD2);
2. **a landing overflow** — see the log below; normally a landing is logged,
   not flushed;
3. **a CLXDAT read** (`am_chipset_custom_read_effect`), the one
   CPU-readable pipeline output (F-DD1) — the flush makes the read see the
   bits "as of the end of the last completed colour clock" exactly as
   ADR-0039 C-CX3 states, because every pending clock IS a completed clock;
   every custom read, byte or word, reaches this path (`am_memory.c`'s
   `custom_read_word`), so no read sees stale `clxdat`;
4. **the line boundary** — at the `hpos == 0` tick the previous line's run
   is flushed and that clock's own `den_tick` runs immediately, so the line
   is published at the instant ADR-0037 D5 fixes and the bus's display hook
   (`am_bus.c:135-147`, after the tick) reads what it reads today;
5. **`am_chipset_denise_sync`** (D4), for observers outside the model.

**The contract, with its scope stated.** *For every Denise input written
through `am_chipset_custom_write`, by the plane-1 landing in `bpl_tick`, or
by reset — which in `src/` is every writer there is (F-DD2's sweep, now
tree-wide) — no input changes between a deferred clock and its replay,
because every such write flushes first.* A program therefore cannot
distinguish this machine from the per-clock one: every value it can read is
produced after the clocks that determine it have all been replayed. **Code
outside the model that assigns a Denise input field directly is outside the
contract and must call `am_chipset_denise_sync` first.** The sweep over
EVERY tracked source (`src`, `tests`, `tools`, `research`, `releases` —
`releases/*/tests/host` is live, CMake-enrolled code), keyed on the chipset
object (`chipset.`, `chipset->`, `am_chipset_t` operands — not on field
names alone, which would also catch `test_bitplane_dma.c`'s test-local
`bpl_setup_t.diwstrt`), finds **three files**: (i)
`tests/machine/test_interlace_timing.c:1269` — a live, ticking machine, the
COLOR01 probe cleared mid-run; it survives only because that scenario never
reads COLOR01 (BPU = 0); **routed through the file's own `chip_write` at
Gate 3**; (ii) `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c`
(`den_color[]`, `bplcon0`, `bplcon2` on its static chipsets) and (iii)
`releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c`
(`clxcon`) — both white-box harnesses that `#include "am_chipset.c"` under a
`*_SELFTEST` define and **never call `am_chipset_tick`**: a chipset that is
never ticked carries no pending run, so a direct write cannot precede any
deferred clock — **excluded by argument, and the exclusion is written into
check 18** (D3) as check 6 writes its `AM_ENGINE_PROFILE` exclusion: files
that define an `AM_*_SELFTEST` macro and contain no `am_chipset_tick(` are
outside the check's population; every other file outside
`src/machine/am_chipset.c` must assign none of the fields. Denise's
internal state between flushes is *not yet computed*; it is invisible to
every register read, and it is machine state in ADR-0042 D1's sense (two
machines fed identical inputs carry identical pending runs at every instant
— the cross-instance memcmp holds; the fields sit after `den_hist`, so
`test_timing_master_clock.c:918`'s prefix memcmp is untouched). Sync is
observationally neutral: replaying `[a,b)` then `[b,c)` is replaying
`[a,c)`, so a flush at an instant the model never flushes changes no later
observable — which is what lets the harness call it freely (D4).

**Reset drops the run, exactly.** `am_chipset_reset` zeroes every field the
discarded clocks would have written — `den_line/den_code/den_spr`,
`den_units`, `den_cur`, `den_done_*`, `den_line_vpos`, `den_sr`,
`den_sr_left`, `den_out`, `den_hist`, `den_hold`, `clxdat`, the converters,
`spr_out` — and sets both flags to 1, **and clears the pending run and the
log**: the four scalars `den_defer_n`, `den_defer_hpos0`, `den_defer_vpos`,
`den_defer_nload` on their own lines, and the two log arrays
`den_defer_load_idx[64]`/`den_defer_load_dat[64][6]` by loops over their own
indices — R0427's recorded rendering for `den_line/den_code/den_spr`, which
are equally dead once `den_units` is 0 and are reset all the same; new
D1-class state is not exempted from that rule by argument. The drop is
therefore equivalent, and checks 5/9/13/15 (every Denise field has its own
reset line) guard that equivalence — **check 5's list gains the four
scalars and the two arrays** (D3). The determinism proof rests on more than
the prefix memcmp: the **four full-struct cross-instance memcmps**
(`test_denise_sprites.c:2218`, `test_denise_playfield.c:1969`,
`test_denise_collisions.c:1309`, `test_timing_master_clock.c:212`) compare
the new fields too — and the two prefix memcmps (`test_timing_master_clock.c:918`,
`test_denise_collisions.c:1251`) stop before them — and hold because identical trajectories carry identical pending runs
AND identical log residue — which the loop reset also makes true after a
RESET instruction.

**Two couplings the contract rests on, named (§16.3).** (a) The log's index
semantics below ("the pending clock it precedes") and the same-clock
ordering argument depend on the engine order `bpl_tick` < `cop_tick` <
`spr_tick` < `den`'s slot in `am_chipset_tick` — pinned by
`check_blitter_structure.sh`'s seven-engine order and check 1/2 of the
Denise script. (b) `hpos0 + k` reconstructs each pending clock's hpos only
because `am_chipset_tick` runs exactly once per colour clock in hpos order
(ADR-0015's contract) and a run never crosses hpos 0 (the append is
strictly the `else` of the boundary branch — check 17 pins it). Both are
documented at the new fields' declarations in `am_chipset.h`, as ADR-0042 D1
documented the flags.

**The landing log (D2's precondition).** The plane-1 landing in `bpl_tick`
does not flush: it is **logged** — `den_defer_load_idx[i]` = the pending
clock it precedes (the landing runs before that clock's `den_tick` would,
and the clock's append happens after `bpl_tick` in the same tick),
`den_defer_load_dat[i][6]` = the words `bpl_dat` holds at the landing;
capacity **64**: the model's own fetch window is clamped to DDF $18…$D8
(`AM_CHIPSET_DDF_MIN/MAX`), plane 1 lands once per hires unit of 4 clocks,
so a line carries at most (220 − 24)/4 = **49** landings (lores 25) — 64 is
the next power of two and the constant is not load-bearing: on overflow the
run flushes and the landing loads directly (still exact). Whichever of the
log or the clock append first observes an empty run sets its origin
(`den_defer_hpos0/vpos`); two landings cannot both precede one appended
clock (one plane-1 landing per clock, and any two clocks are separated by an
append unless hpos 0 intervened, which flushes). The flush replays each
logged landing (`den_load_words`, the load body parameterised on its six
words — `den_load` becomes `den_load_words(chipset, chipset->bpl_dat)`)
immediately before the clock it precedes; landings logged after the last
pending clock are applied at the end of the flush, before whatever
triggered it. Each landing stays its own conversion (C-DN7): the log never
merges two, and a same-clock Copper BPL1DAT MOVE — an input write, so a
flush — replays the logged landing before applying its own load, the order
the real clock has (`bpl_tick` before `cop_tick`).

### D2 — The quiet run: a run with both quiescence flags set and no landing inside is emitted as one

Inside a flush, before replaying clock k, if `den_pf_quiet != 0 &&
den_spr_quiet != 0` and the next logged landing is at `next_load > k`,
the clocks `[k, next_load)` are emitted by **`den_quiet_run`** instead of
next_load − k calls of `den_tick`. Under the two flags every period of
those clocks is the same period, by ADR-0042 D3's two skips and ADR-0038's
quiet sprite phase: b = 0 (no serialiser data, so `den_shift_cck` is
skipped), colour COLOR00 in and out of the window, code 0, present 0,
`den_hold` = COLOR00, and the in-window collision `clxdat |= hits(0, 0)` —
an OR that is idempotent and whose operand is constant within the run
(CLXCON writes flush). `den_quiet_run` therefore: computes the window once
(D3's `den_window`), determines whether any of its 4·cnt periods falls
inside (`vertical_open && 2h < hstop && 2(h+cnt) > hstart` — exact for the
contiguous set {2h … 2(h+cnt)−1} that `p = 2·hpos + (q ≥ 2)` produces,
including odd `hstart` and a run ending on the edge; it cannot degenerate,
since `hstart ≤ 255 < 256 ≤ hstop` by construction), emits the 4·cnt periods
through D3's `den_emit` (COLOR00, 0, 0; the bound; `den_hold`), and ORs once
through `den_collide` if any period was in-window. **The flags are constant
across the run:** `den_pf_quiet` is cleared only by the load body (check 15)
and the next load bounds the run; `den_spr_quiet` is cleared only by an SPRx
write (which flushed first) and set only at the end of the `hpos == 0`
tick (never inside a run). A run's clocks may turn quiet mid-flush (the
end-of-tick re-derivation sets `den_pf_quiet` when the history drains): the
flush re-tests before every clock, so the remaining clocks go quiet — which
is exactly what the per-clock engine produces. No serialiser, history,
latch or converter state is touched — under the predicate `den_tick` would
not touch it either. *[Amendment A1 to ADR-0042 (R0553), RATIFIED 2026-11-08, the machine's Denise only: under ADR-0042 D1-A1 `den_tick` would touch `spr_sr_left` of a zero-shifter channel (a count down or a reload to 16, emitting only zeros); the run leaves it frozen, and nothing reads it (D2-A1).]* This is R0439's idle path at run granularity (F-DD5):
**one predicate per run, none per period; the in-window periods execute
exactly what they executed before.** *[Amendment A2 (R0580), RATIFIED 2026-12-04: the interval overlap and "it cannot degenerate" are replaced (D-A2.6): the per-period test is an event pair (HSTART, HSTOP) in a position range and a boundary (AM_DEN_PICTURE_END_P), with the gate; the result is exact for every run, including runs that start with the flip-flop set or clear, odd HSTART, a run ending on an edge, and HSTOP 454..511 (which never fall inside a run). See A2.2 at the end of this document.]*

### D3 — Single-site and single-producer invariants: two helpers, one check re-decided, one producer licensed, three checks added

The prototype duplicated four things ADR-0037/0038/0039 pin to one site and
produced one thing ADR-0038 D6 assigns to one producer. This ADR keeps the
sites single-spelled by extraction — ADR-0053's discipline — and decides the
rest explicitly:

- **`den_window(chipset, vpos, &hstart, &hstop, &vertical_open)`** — the one
  spelling of DIWSTRT/DIWSTOP's arithmetic and Denise's ONE caller of
  `bpl_vertical_open` (check 6 stays "defined once, two callers":
  `bpl_tick` and `den_window`; the research profiler's classifier, under
  `AM_ENGINE_PROFILE`, keeps its excluded status). `den_tick` and
  `den_quiet_run` both call it.
- **`den_emit(chipset, merged, code, present, rgb)`** — the one site of the
  three buffer stores and `den_units++` **under** the `den_units` bound
  (check 8), and of `den_hold = rgb` **outside** it, unconditional, exactly
  as `den_tick` has it today (`am_chipset.c:8293-8299`) — the hold is the
  pixel's colour, not a buffer index, and moving it under the bound would
  change behaviour on a saturated line, which check 11 (a site count) would
  not catch (check 11, ADR-0038 D4/C-DS9: the PLAYFIELD colour, never the
  merged one; the parameter is named `rgb` so the check's grep reads it). `den_tick`'s per-period tail and `den_quiet_run`'s loop both
  call it. *[Amendment A1, 2026-09-10: superseded — `den_quiet_run` calls
  `den_emit_run` instead; `den_emit` is no longer "the one site" of the
  stores or of the hold, and checks 8 and 11 are re-decided to the two
  named sites `den_emit`/`den_emit_run`. See "D3 — Amendment A1".]* Gate 4 measures whether the helper form keeps the quiet run's
  gain (D5): per period it re-introduces the bound test and two stores
  through `chipset` into the loop the quiet run exists to collapse, so the
  +5 % floor may be binding; the invariant is not traded for the number
  without Francesco's decision.
- **Check 12 re-decided:** `den_collide` is called from **exactly two named
  sites**, both inside Denise — `den_tick`'s per-period tail, after
  `den_sprites` (the ordering reason: `present` is this period's), and
  `den_quiet_run`, once per run with `present ≡ 0` by construction (no
  sprite phase runs, so the ordering reason is vacuous there). Two edits:
  the expected site list AND the check's sed function whitelist (which
  today maps only `den_tick(`) gain `den_quiet_run`. Check 14 (`clxdat` two
  writers) is **preserved**: the quiet run ORs through `den_collide`, never
  on its own.
- **ADR-0038 D6's single producer of `present`, licensed:** `den_sprites` is
  the one place that computes a period's presence — even in the quiet case,
  where its first statement writes 0. `den_quiet_run` produces `present ≡ 0`
  without it. The second producer is licensed because its value is derived
  from the very predicate (`den_spr_quiet`) that governs `den_sprites`' own
  early-out — the same fact, read once per run instead of once per period;
  ADR-0038 D6 is annotated in place.
- **Check 15 amended — two edits, not one:** the flag clear moves with the
  load body into `den_load_words`; the check's want-list AND its sed
  function whitelist (which today matches `den_load\(` only) name it. The
  reason grows stronger: the clear now sits in the one callee shared by the
  two wrapper call sites AND the replay.
- **Check 16 (R0445) amended — two edits:** `den_load` writes nothing once
  the body moves; the writer list becomes `den_load_words den_shift_cck`
  (a replacement) and the sed whitelist gains `den_load_words`.
- **Check 5 amended:** the four pending-run scalars join the list of fields
  that must have their own reset line.
- **Check 3, count and constraint:** `den_load(chipset)` still has exactly
  two call sites (the BPL1DAT case; the landing's overflow fallback). The
  constraint ADR-0037 D6 meant — the plane-1 conversion happens at a bounded,
  argued set of sites — is restated over the body: **`den_load_words` is
  called from exactly three sites in exactly two functions** (`den_load`'s
  body; `den_flush`'s in-run replay; `den_flush`'s trailing replay), so the
  new clause's own sed whitelist names **`den_load` and `den_flush`** (not
  `den_load_words`, which is the callee).
- **Check 17 (new):** `den_flush` is called from exactly the five sites D1
  names; `den_quiet_run` from exactly one, inside `den_flush`, and the
  ordered token sequence within `den_flush`'s body is `den_pf_quiet != 0u`,
  `den_spr_quiet != 0u`, `next_load > k`, `den_quiet_run(` — all three
  conjuncts, the third being what makes "no landing inside the run" true;
  the clock append is pinned as the ordered sequence `hpos == 0u`,
  `den_flush(`, `den_tick(chipset, 0u`, `else`, `den_defer_n++` in
  `am_chipset_tick`'s body (the idiom of checks 1 and 12), the first token
  anchored to the line immediately preceding `den_flush(` — `am_chipset_tick`
  already contains an earlier `hpos == 0u` (the CIA TOD block) that an
  unanchored match would take; and
  **`am_chipset_denise_sync` has no caller in `src/`** — the hook is a
  public mutating entry point in the shipped header, and "the model never
  calls it" (D4) is enforced, not remembered.
- **Check 18 (new):** over every tracked **`*.c`/`*.h`** outside
  `src/machine/am_chipset.c` (the population is source, not prose — the
  literal `chipset.den_color[1] = 0x0000u` also occurs in this release's own
  Gate 0 record and review), comment-stripped and keyed on the chipset
  object (`chipset.` / `chipset->` / `am_chipset_t` operands), no assignment
  to a Denise input field (`bplcon0/1/2`, `diwstrt/diwstop`, `den_color[]`,
  `clxcon`, `spr_pos/ctl/data/datb[]`, `bpl_dat[]`); files whose `#define`d
  macro name matches the **anchored** pattern `^AM_[A-Z0-9_]*_SELFTEST$`
  (not merely containing `_SELFTEST` — `am_keymap.h` defines
  `AM_SPECIAL_SELFTEST_BAD`) and that contain no `am_chipset_tick(`,
  `am_machine_step(` or `am_bus_elapse(` are excluded by the argument in D1
  (a never-ticked chipset carries no pending run), the exclusion written in
  the script as check 6 writes its own. Today that population is exactly
  `test_denise_hoists.c` and `test_collision_lut.c`.

### D3 — Amendment A1 (2026-09-09, Francesco's option (b) under D5's failure branch): the RUN emit is a second, named emit site

*Status: PROPOSED 2026-09-09; blind Gate 2 (Opus) 2026-09-10 PASS WITH
CONDITIONS, 0 blocking, C1–C9 and M1–M6 applied in this text
(`releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_amendment_a1_review.md`);
**RATIFIED by Francesco 2026-09-10 ("Ratifico"), including the D5 floor
disposition below.***

**Why.** Gate 4 measured the D3 form — `den_emit` called once per period
from `den_quiet_run` — at **busy_real +1.05 %** against D5's +5 % floor
(`releases/R0446_Denise_Deferred_Quiet_Run/docs/gate4_result.md` §2); on the
same host the PROTOTYPE arm measured +4.98 % and the attribution arm (the
shipped tree with only the quiet run's loop swapped for the prototype's)
+4.75 %, "essentially the whole gap" in Gate 4's words. The attribution was
then re-checked from the other side (`gate4_result.md` §5, which also
records the process defect of its own first round — variants whose edit
scripts had not applied — and how the second round was verified): the
prototype's whole `am_chipset.c` in the release tree reads +4.7 %; the
prototype's file with the release's `den_tick`/`den_quiet_run`/helpers
swapped in reads +0.2 %; the sync hook, the reset loops and `den_flush`
each read within noise of the shipped form; the release tree with the
prototype's `den_quiet_run` alone reads +4.4 %. Every other part of the
release is exact and free. The cost is structural, not incidental: a call
per period, with the `den_units` bound tested and `den_units` written back
through `chipset` on every iteration, inside the very loop the quiet run
exists to collapse into a fill. The two shapes compile differently, and
this is a fact of the disassembly, not an inference from sizes
(`tests/host/amendment_a1_den_flush_disasm.txt`): the linked `den_flush` of
the shipped form (708 bytes) carries **no SIMD store** — sixteen `strh`
and eight `strb`, the per-period loop unrolled scalar — while the run fill
of this amendment (1,688 bytes) carries two 128-bit stores for the colour
row and four `memset` calls for the code and sprite rows, and the
prototype's (1,840 bytes) eight 128-bit stores. D5's failure branch put the
choice to Francesco; he chose (b), 2026-09-09.

**The decision.** A fill of n identical periods and a per-period emit are
**two operations, not two spellings of one**, and the ADR names both:

- **`den_emit(chipset, merged, code, present, rgb)`** — one period: the
  three stores and `den_units++` under `den_units <
  AM_CHIPSET_DEN_LINE_PERIODS`, then `den_hold = rgb` outside the bound
  (unchanged; `den_tick`'s per-period tail is its only caller).
- **`den_emit_run(chipset, merged, code, present, rgb, n)`** — n identical
  periods, `n ≥ 1`: with `units = chipset->den_units` and
  `cur = chipset->den_cur` read ONCE, `room = (units <
  AM_CHIPSET_DEN_LINE_PERIODS) ? (AM_CHIPSET_DEN_LINE_PERIODS - units) : 0u`,
  `m = (n < room) ? n : room`; the three stores written for `i < m` by
  explicit index — `chipset->den_line[cur][units + i] = merged;`,
  `chipset->den_code[cur][units + i] = code;`,
  `chipset->den_spr[cur][units + i] = present;` — then
  `chipset->den_units = (uint16_t)(units + m);`, then `chipset->den_hold =
  rgb;` once. `den_quiet_run` is its only caller and passes `4u * cnt`.
  **These spellings are normative**: check 8 reads them (below).

**Equivalence (re-derived at Gate 2 independently of this text).**
`den_emit_run(…, n)` leaves the machine exactly as **n calls of `den_emit`**
with the same arguments would, for every `n ≥ 1`: the first `m` of those
calls take the guarded branch and write indices `units … units+m−1`, the
remaining `n − m` fall through, and every one of them writes `den_hold =
rgb`; the run writes the same `m` indices, the same `den_units = units + m`,
and the hold once. It is NOT equivalent to `m` calls (when `m < n`, `m`
calls — possibly none — would leave the hold unwritten; the hold outside the
bound is the point D3 argues, and the run keeps it). `n = 0` cannot occur:
`den_flush` admits the quiet run only under `next_load > k`, so `cnt ≥ 1`
and `n ≥ 4`. The bound itself is unreachable in practice — a 227-clock line
emits 4 periods at hpos 0 plus 4 × 226 replayed = 908 ≤ 912 — so `m = n`
always; the guard is defensive, as `den_emit`'s is (ADR-0015: the tick may
not fail). Caching `units` and `cur` across the loop is sound because
nothing in the loop writes them and `den_cur` flips only at hpos 0, which
coupling (b) of D1 keeps outside every run.

**The invariants, re-decided to two named sites** (ADR-0038 D4/D5 amended
in place by this amendment; the precedent is this ADR's own check 12, and
the standard is the one this ADR set for checks 12/15/16 — the want-list
AND the whitelist, stated to the letter):

- **Check 8 (re-written):** `den_spr` is assigned outside reset at **exactly
  two sites, in `den_emit` and `den_emit_run`** — a function-site list in
  the checks-12/14/16 idiom (`awk` function tracking + `sed` whitelist
  `den_emit|den_emit_run|den_tick|den_quiet_run|den_flush`, want `den_emit
  den_emit_run`), not a bare count. The existing `-A4` sub-check anchored on
  `chipset->den_units < AM_CHIPSET_DEN_LINE_PERIODS` **stays at 1 and now
  covers `den_emit` alone** (a numeric-only edit would leave the new site
  unchecked). `den_emit_run`'s bound is pinned by its spellings, over the
  comment-stripped body between `static void den_emit_run` and the closing
  brace: exactly one `unsigned units = chipset->den_units;`, one `unsigned
  cur = chipset->den_cur;`, one anchored ternary `? (AM_CHIPSET_DEN_LINE_PERIODS
  - units) : 0u;` (anchored so that an off-by-one `- units + 1` fails),
  one `unsigned m = (n < room) ? n : room;`, one `for (i = 0u; i < m; i++)
  {`, exactly three stores matching `chipset->den_(line|code|spr)[cur][units
  + i] =`, one write-back `chipset->den_units = (uint16_t)(units + m);`,
  and exactly two occurrences of `chipset->den_units` in the body (the read
  and the write-back — no other advance). What still escapes this, named:
  the greps pin spellings, not arithmetic; a mutation that keeps every
  spelling and adds a differently-spelled store elsewhere in the file is
  caught by the site list, one inside the function by the store count, one
  outside `am_chipset.c` by check 18.
- **Check 11 (re-written, and strengthened — today it is a bare count, which
  at one IS a site pin and at two is not):** `chipset->den_hold = rgb;`
  appears at **exactly two sites, in `den_emit` and `den_emit_run`**, both
  from the PLAYFIELD colour `rgb` and never from `merged` (ADR-0038 D4 /
  C-DS9 unchanged in substance) — the count of `den_hold =` is 2, the count
  of `den_hold = rgb;` is 2, AND check 11 **gains** a function-site list
  (`awk` + `sed` whitelist `den_emit|den_emit_run|den_tick|den_colour|
  den_quiet_run|den_flush`, want `den_emit den_emit_run`).
- **Check 17 gains one clause:** `den_emit_run` is called from exactly one
  site, and that site is inside `den_quiet_run` (the `nquiet`/`quiet_fns`
  idiom, whitelist `den_quiet_run|den_tick|den_flush`) — the run fill exists
  for the quiet run and nothing else.
- Checks 3, 5, 6, 9, 10, 12, 13, 14, 15, 16, 18 are unaffected (verified at
  Gate 2 by running the script on the candidate: 17 PASS, exactly 8 and 11
  FAIL as designed; check 16's whitelist does not name `den_emit_run`, so a
  shift-register write placed there would FAIL loudly — fail-safe).
- **Both re-written checks and the new clause are mutation-verified** at
  Gate 3, as `gate3_brief.md` required of every check (R0445's check 16
  precedent): at minimum `i < n` for `i < m`, a pointer alias for one
  indexed store, a third `den_spr` writer, `units` initialised from anything
  but `den_units`, the write-back dropped, an added `den_units++`, a second
  `den_hold = rgb;` in another function, `den_emit_run` called from
  `den_tick`.

**`den_emit_run`'s header is part of the decision (§16.3, §7.2):** it
states the equivalence to n calls of `den_emit` and why; why `units`/`cur`
may be cached across the loop; that the hold sits outside the bound for
`den_emit`'s node008F reason and takes `rgb`, never `merged`; and that the
indexed-store spelling and the anchored ternary are normative because
check 8 reads them.

**Measured (Gate 1 of this amendment; busy_real, interleaved ×9 in one
run, `-O3 -flto`, `MEASURED ON QEMU/M1`, A72 TO VERIFY under D5's second
reading):** shipped D3 form **+1.20 %**, this amendment's `den_emit_run`
with indexed stores **+4.77 %** (4.7608 s median), the same helper with
pointer stores +4.85 %, the prototype's own loop +4.49 % — the three run
forms are one population, the per-period form is not. Raw samples:
`releases/R0446_Denise_Deferred_Quiet_Run/tests/host/amendment_a1_timing_raw.txt`.

**D5's host floor — stated plainly, and disposed of in Francesco's hand.**
D5's host acceptance criterion, "busy_real ≥ +5 %", **is not met by this
amendment: it reads +4.77 %.** The floor's number was derived as the
research host's +7.0 % less an allowance; this host reproduces neither the
+7.0 % nor, for the prototype itself, a reading reliably above +5 % (the
prototype reads +4.2…+5.4 % across the evening's seven interleaved runs).
The structural deficit the floor was written to detect — "the helper form
gives the quiet run's gain back" — is repaired: the amendment reads within
noise of the prototype in the same interleaved run (+4.77 % against
+4.49 %), and the per-period form is a separate population (+1.20 %). A
pre-declared numeric condition may not be passed through silently; it may
be excepted once, recorded and motivated (the R0443/ADR-0051 precedent).
**Disposition, RATIFIED by Francesco 2026-09-10 as proposed:** *D5's
host floor is re-based for this amendment, as a one-time recorded
exception with the motivation above, to its structural intent — the
shipped form must read within noise of the prototype's own reading in the
same interleaved run (measured: +4.77 % against +4.49 %, job
`brfig7qut`).* The +3.5 % A72 threshold of D5's two readings is untouched
and remains the ship gate. Refusing the disposition means option (c): not
shipped.

**Alternatives considered for the run emit itself.**
- *Pointer-alias stores inside `den_emit_run`* (`line[i] = merged;` through
  `uint16_t *line = &chipset->den_line[cur][units]`, measured +4.85 % — the
  nominally fastest run form). REJECTED on principle, not on the number: the
  aliased stores are invisible to check 8's indexed-store grep, which is the
  evasion D5 named as worse than an amendment; the indexed form reads the
  same (+4.77 %) and stays checkable.
- *Keeping the per-period `den_emit` and asking the compiler to inline it*
  (`always_inline` on the helpers, V4): −12 % — the inlined `den_tick`
  bloats every caller. Rejected by measurement.
- *Option (a), ship the +1.05 % form and let the A72 decide* and *option
  (c), do not ship*: D5's other two branches; Francesco chose (b).

**On this ADR's rejected alternative (D)** ("keep the prototype's duplicated
window/emit/hold sites and re-decide checks 6/8/11") — stated honestly
rather than cleanly: this amendment **adopts (D) for the emit and the
hold** — two functions now contain the three-store-plus-bound-plus-hold
sequence, and checks 8 and 11 are re-decided — in the disciplined manner D5
pre-declared (a named function, indexed stores a check can read, checks
re-written rather than evaded); it **rejects (D) for the window** (`den_window`
stays the one spelling; check 6 is untouched and passes) and **for the
manner** (no pointer aliases). What the earlier draft of this section
called "NOT what this amendment does" was the manner, not the substance.

**§7.3, in this amendment's own words.** It pays Architectural Correctness
(one invariant goes from "one site" to "two named, checked sites") and
Maintainability (two spellings of the same store sequence must now be kept
in step by hand — a change to what a period emits is made twice, and no
structural check compares the two paths; the behavioural backstop is D5's
oracle set, whose trace goldens exercise both) for Historical Fidelity in
the form Francesco ruled on 2026-09-04: holding real Amiga speed is a
fidelity requirement, and the amendment restores the ~4-point model-side
gain the D3 form gave back. The direction is the permitted one, and the
price is the smallest the measurement allows.

**What it does to D5's instrument chain — an argument in its favour Gate 4
had already named as a gap** (`gate4_result.md` §2: "the A72 has never run
`den_emit`"): the first A72 reading (+6.81 %, the one that opened Gate 3)
was taken on a run-fill form; the D3 shipped form was, on the host, a
different population four points away. This amendment puts the shipping
code back into the population that passed the first reading. It does not
pre-empt the second reading — the merge commit and its first parent, six
`none` runs per boot, the median `wall_ms`, spike ≤ 96.5 % of base, the
validity gates and the raw capture, all unchanged and instrumentally
symmetric (no header, no struct, no HAL, `sizeof` 1,320,176 held) — it makes
the first one relevant to what will ship.

**What must be re-run, and what is superseded.** Gate 4's eighteen-row
exactness table (`gate4_result.md` §1) was taken on `c86a2b94`; its "spike
(SHIPPED)" arm is no longer the shipped form, and no oracle has yet been
run on this amendment's form — an equivalence argument, however
re-derived, is not an oracle run, and D5 says "any oracle difference → not
shipped". After ratification: **Gate 3 implements the amendment** — the
release's Gate 3 model is Opus (`gate-new-mechanism-implementation`),
decided once for the release, and the addendum re-enters it with a narrow
brief (the two hunks, `den_emit_run`'s header, checks 8/11/17, the mutation
set, the annotations) rather than re-deciding the model per Gate; **Gate 4
re-runs the full D5 oracle set** (verify, the 24 `denise_state_*` goldens
with sync, the three `test_denise_trace` goldens, the four frozen guests'
CCK, the six memcmps, 18/18 structural checks with 8/11/17 in their
re-written form and mutation-verified, no heap, `sizeof` at all three
sites, both cross builds, Release `-Werror`), and `gate4_result.md` carries
a dated pointer to this amendment. D6's bounds gain `den_emit_run` in the
`am_chipset.c` item list and checks 8 and 11 in the check delta (annotated
in place below).

**Passages of ratified text this amendment supersedes, annotated in place
(§6.5 applied to the text, not only the code):** D3's `den_emit` bullet
("the one site"); alternative (G)'s "→ `den_emit` (check 8) / (check 11)";
the Consequences' "checks 6/8/11 keep their single sites"; D6's item list
and check delta; ADR-0038 D4 ("the ONE assignment site check 11 counts")
and D5 ("which is why check 8 is unchanged rather than re-written");
`docs/gate3_brief.md`'s check delta. Each carries a dated note pointing
here.

**What does not change.** The observation contract (D1), the quiet run's
equivalence (D2 — the run emit produces the same n periods and the same
hold), D4's sync, D5's oracles and its two A72 readings with their
thresholds (the host floor's disposition is the one item above, and it is
Francesco's), and every convention.

### D4 — Observation for tests and instruments: `am_chipset_denise_sync`

`am_status_t am_chipset_denise_sync(am_chipset_t *chipset)` flushes the
pending run. **The model never calls it** — its own consumers (the CLXDAT
read, the boundary publication) flush internally. It exists for observers
outside the model that read Denise pipeline state directly. **The sweep,
with its criterion stated and alias-aware** (comment-stripped source lines
reading any of `den_out den_sr den_sr_left den_hist den_hold den_units
den_line den_code den_spr den_cur den_done_* den_line_vpos den_pf_quiet
den_spr_quiet clxdat spr_out spr_sr_a spr_sr_b spr_sr_left` — directly
through `chipset.`, through a `const am_chipset_t *c` alias (`c->`), or by
calling a helper with `&g_m.chipset`/`&m->chipset`), over `tests/` and
`releases/*/tests/host`: **`test_denise_quiescence.c` 41 lines** (8 direct
reads, 13 through the `c` alias in `format_clock_record` and the four
quiescence predicates, 20 assertion lines carrying 30 predicate-helper
calls such as `!pf_quiet(&g_m.chipset)` — under deferral the landing is
logged, not executed, so such an assertion would read the flag one flush
too early; the 4 predicate calls through the alias `c` inside `sample()`
itself are outside this criterion's count and covered by the head sync);
`test_denise_collisions.c` **35** (direct `clxdat` reads, not through the
read-and-clear path; two structurally special: the hash of the
**in-progress** buffer `den_line[den_cur]` at `:231`, precisely what the
deferral has not computed yet, and the two-instance comparison at
`:1008–1016`, which must sync **both** instances before asserting
`same_pixels && clxdat_a != clxdat_b`); `test_denise_playfield.c` 17;
`test_denise_sprites.c` 14; `test_timing_master_clock.c` 1. The other
suites' helper calls that pass `&…chipset` (serial, audio, copper, DMA
suites) read their own engines' state, not Denise's — inspected, excluded.
Gate 3: in `test_denise_quiescence.c` ONE sync at the head of `sample()`
(which every scenario — the nineteen `MODE_REGISTER` and, contrary to the
previous text, ALSO the five `MODE_PROGRAM`, whose `sample()` emits the
per-clock record too, at instruction granularity — passes through, and
which reads the four predicates before it records, so the head sync covers
the safety/liveness invariants too), a sync before each of the 20
predicate-helper assertion lines via a test-local wrapper, **and a sync
before each of the 8 direct reads** (`:1840-1854` converter state,
`:1968-2036` `clxdat`, `:2080` `den_sr_left` — several of them mid-line
after an `elapse1`; they would fail loudly as CHECKs, not corrupt an
oracle, but they are inside the count and must be covered); a sync before
each read in the other four suites. The research profiler
(`AM_ENGINE_PROFILE`) is handled by D6's instrument decision. **The
twenty-four `denise_state_*` goldens are NOT regenerated:** produced from
the per-clock engine, all twenty-four must reproduce byte for byte with the
harness syncing before each record. What that proves: every inter-tick
value the goldens fix is unchanged **as observed after a sync** — and since
a sync is observationally neutral (D1: replaying `[a,b)` then `[b,c)` is
replaying `[a,c)`), a value that reproduces after a sync is the value the
per-clock engine held at that instant.

### D5 — Exactness proof, acceptance, and the A72 gate

**Oracles (all must be bit-identical):** the twenty-four `denise_state_*`
goldens (D4); the frozen guests (busy/busy_real 134,784,170 CCK, rulez
134,782,603); the cross-instance memcmp; **the trace goldens** — the
research oracle promoted to a host test `test_denise_trace`: for busy_real,
busy and rulez, `tests/machine/frozen/denise_trace_<guest>.golden` generated
from **main before this change** (as ADR-0042's goldens were generated from
the unmodified engine): every published line's hash and, every 997 steps, a
CLXDAT read-and-clear plus the Denise/converter state hash, over
**2,000,000 steps per guest** (≈ 2.8 s of Amiga time each — the research's
8,000,000 shortened for golden size, ≈ 1.8 MB per guest against the 24 MB
`tests/machine/frozen/` holds today, and `verify` time), **with pre-declared
non-degeneracy** (from the research's 8M-step figures scaled: ≈ 44,169
lines and at most 2,006 samples at period 997): ≥ 40,000 published lines,
≥ 2,000 samples — the binding floor, it is what detects a guest that stops
early — and ≥ 312 distinct line hashes per guest (a full PAL field's line
numbers: the hash covers `vpos`, so this asserts that a full field was
published, not content variety; 313 was rulez's observed value at 8M steps
and would leave no headroom), the
actual figures recorded at Gate 3; a generation that misses them is not a
golden. Plus R0445's
`test_denise_hoists`, the eighteen structural checks, Release `-Werror`
clean, no heap, and `sizeof(am_machine_t)` — the compiler's figure, recorded
at Gate 3 and asserted at all three sites (the prototype measures 1,320,176
= 1,319,336 + 840, `am_chipset_t` 8,376 → 9,216).

**Host acceptance:** all oracles identical AND the interleaved `-O3 -flto`
timing (`MEASURED ON QEMU/M1`) shows the quiet run's gain retained through
D3's helpers: **busy_real ≥ +5 %** (the prototype's +7.0 % less an allowance
for `den_emit`'s per-period bound test and stores), busy not a regression.
**Failure branches:** any oracle difference → not shipped (a defect);
busy_real gain < 5 % with the helpers → recorded, and the choice between the
prototype's own loop and not shipping is Francesco's — with the loop's
structural price named: it writes `den_hold` at a second site (check 11
would FAIL) and stores the three buffers through pointer aliases (which
would EVADE check 8's regex rather than re-decide it); taking that branch
therefore means amending this ADR to re-decide checks 8 and 11 explicitly
and re-writing check 8 to see the aliased stores — an evaded check is worse
than an amended one. The invariant is not silently traded.

**The A72 gate — two readings, pre-declared in full, on an instrument
without asymmetry.** Attempt 2 showed the engine-profile comparator carries
a bias that is hard to bound: a quiet clock costs the per-clock arm 10
inactive wrap tests (the DEN pair plus the DENCOL pair in each of the four
periods) against ~2–4 for the deferred arm's whole run, on a real budget of
≈ 388 cyc/CCK (the Boot 3 log's parenthesised percentages are
contribution-to-run, not %ofCCK — solving the three DEN contributions for a
common budget gives 388, with 58 % of clocks in the window), i.e. 0.5–1.4 %
in the spike's favour, up to 40 % of the threshold. **So the readings use
images built WITHOUT the profile instrument**: the ordinary boot's R-PO
stage prints the model-only busy_real speed (`none`) several times per boot
with no wraps in either arm — repeated readings, zero instrumentation
asymmetry.
- *Arms for the first reading (before Gate 3), staged in
  `~/aminds-target-images/`:* **`kernel8-S2-base.img`** — the research
  branch's merge base on main (`3e5f10c5`, R0445 included; main's `src/`,
  `include/`, `tests/` and `CMakeLists.txt` are byte-identical to it today),
  default configuration, busy_real swap: 518,472 B, sha256
  `3c6d3c5b1941e274…`; **`kernel8-S2-spike.img`** — the research branch at
  `c5449e66` (model code byte-equivalent to the head `06a666ec`),
  `-DAM_RESEARCH_DENISE_DEFER`, same configuration and swap:
  522,600 B, sha256 `5eff1e00ea5fcd2c…`; they differ by the spike alone (the
  guest swap is a generated `guest_image_busy.h` not in git — the two
  sha256s above and the recorded recipe are the pin). One boot each, same
  session. **The statistic, defined:** each boot's R-PO stage runs `none`
  **six times** (n0–n3 in the thermal-control line, n4 and n5 inside the
  EFFICIENT and LUT lines) and prints for each a `[run] steps=… cck=…
  wall_ms=…` line; the compared figure is **the median of the six `wall_ms`
  values — for six values, the mean of the third and fourth in sorted
  order** (≈ 0.003 % resolution at ~30 s, against the integer ratio's 0.83 %
  per unit). **Gate 3 opens iff the spike's median `wall_ms` is ≤ 96.5 % of
  the base's (≥ 3.5 % faster)** — half of the host's whole-run +7.0 %, in
  whole-run terms (R0445's rule used a per-slot metric and its own
  arithmetic; the two are not "the same terms"). The integer `none` ratio is
  recorded as corroboration only: at a base of 115–125 the threshold is
  ≥ 5 units (4.03–4.375 units is 3.5 %, so four units never clears it).
  **Which lines:** the ordinary boot performs thirteen `guest_measure_busy`
  runs, each printing one unlabelled `[run]` line; the six `none` runs are
  the **1st, 3rd, 5th, 7th, 10th and 13th** `[run]` lines (n0 is bracketed
  by `[health before n0 (cold)]` / `[health after n0]`), and each `none`'s
  integer ratio is also printed in the thermal-control / EFFICIENT / LUT
  summary lines, which cross-checks the mapping. **Evidence:** the RAW UART
  capture of each boot — all thirteen `[run]` lines and every `[health …]`
  line — is committed under the release's `tests/target/` as the reading;
  a human summary is not the evidence (the R0441/R0442 logs kept the
  summary only and dropped the `[run]` lines this statistic needs).
  **Boot order and thermal state, recorded:** base first, then spike, each
  from a cold power-on, the `[health]` temperatures kept with the capture
  (R0441/R0442 showed the ratio flat across a 7 °C in-boot rise, so the
  residual cross-boot bias is inside the ±1-unit validity band).
  **Validity, carried from R0442's D4:** each boot's six `none` ratios flat
  within ±1 and `throttled = 0x0` throughout — a boot that fails either is
  VOID for that arm (not read; re-booted once in the same session if time
  allows, otherwise the reading is not taken and nothing is decided);
  **identical workload:** `steps` and `cck` equal across the two arms' runs
  (else the reading is void, not re-read). Below the threshold this ADR is **withdrawn** —
  recorded like R0439, the research conclusion updated ("the quiet run does
  not transfer to the A72"), no code on the release branch. **The 3.5 % is
  Francesco's number to confirm at ratification and may not move after the
  reading.** The profile arm `kernel8-S2-spike-arm.img` (`c5449e66`, D6's
  instrument applied; 530,076 B, `e2511f320e3f786c…`) stays staged as an
  OPTIONAL third boot for the class picture only (`den:quiet/RUN` with its
  clock-coverage line, against `kernel8-E-r0445-arm.img`); it decides
  nothing.
- *After Gate 4, before ship:* two images from the `--no-ff` merge commit
  and its first parent, default configuration, busy_real, same session:
  **kept iff the spike-side median `wall_ms` (same statistic, same validity
  and identical-workload checks) is ≥ 3.5 % lower**; otherwise
  reverted under a pre-declared branch identical in form to ADR-0053 D4's
  (one revert; annotations keep a dated closing note; status → REVERTED;
  the test and goldens retire with the code). This ADR does NOT ship on
  host evidence alone (new architecture, and R0439 is its per-clock cousin).

### D6 — Bounds

`include/aminds/am_chipset.h`: the pending run and the log (after
`den_hist`, with the contract and the two couplings documented at the
declarations), `am_chipset_denise_sync`. `src/machine/am_chipset.c`:
`den_tick`'s signature, `den_flush`, `den_input_select`, the log at the
landing, `den_load_words`, `den_quiet_run`, `den_window`, `den_emit`, the
tick site, the three flush hooks, reset/init; **and the profiling
instrument (`AM_ENGINE_PROFILE`, research-only code compiled into no shipped
build) — decided here, not at Gate 3: per-clock DEN accounting is
PRESERVED** — the replayed `den_tick` is wrapped inside `den_flush` with its
class computed from (hpos, vpos) (`am_ep_den_class_hv`), the quiet run is a
fourth DEN class (`quiet/RUN`, one call per run, its clock count reported
beside it), the quiet run's single `den_collide` carries the DENCOL wrap,
and `total_cck` is re-sourced from the CHIP slot (the one slot that is
exactly one call per colour clock); the quiet run's clock coverage is
counted under the profile (`am_engine_prof_quiet_clocks`, declared in
`include/aminds/am_engine_profile.h` beside the other profile globals and
cleared by `am_engine_prof_reset`, so the printed figure is PER RUN —
directly comparable with `total_cck`, which is per run — and the printed
sentence says "this run", not "over all runs") and printed beside the class
table; `check_denise_structure.sh`'s own banner ("FIFTEEN facts", stale
since R0445's sixteenth) becomes "EIGHTEEN"; the timing-taking classifier wrapper `am_ep_den_class` is deleted
with the `#else` branch it served (it would otherwise trip
`-Werror=unused-function`); the stage banner's "Fourteen" becomes "Fifteen"
(a one-word pre-existing text defect in the same research-only block, fixed
in passing and named here). **Two
qualifications, stated:** (a) the POPULATION of classes 0–2 changes — the
quiet clocks leave `vclosed`/`border` for class 3, so those two classes
measure only the non-quiet residue and pre-R0446 captures are not comparable
with post-R0446 ones (a break in the series every later Gate 4 must know);
(b) class 3's `%ofCCK` and `net_cyc/CCK` columns count RUNS, not clocks
(`k_percall` is per slot) — the printed clock-coverage line is the figure to
read, the two columns are not. With that, `den:window` keeps meaning what it
meant; the instrument the Context figures came from survives. `src/hal/rpi4/main.c`: the
`sizeof` figure AND the instrument's class table / `total_cck` source;
`mmu.h`: the `sizeof` prose. Tests: the five suites of D4 sync before
observing (`test_denise_collisions.c`'s two special sites re-argued);
`tests/machine/test_interlace_timing.c`'s COLOR01 probe clear routed through
`chip_write`; `test_denise_trace` + three goldens; `check_denise_structure.sh`
checks 3 (the `den_load_words` clause + whitelist), 5 (the four pending-run
scalars), 6 (caller named), 12 (two sites), 15 and 16 (want-list AND sed
whitelist for `den_load_words`), 17 and 18 (new) — eighteen checks in all
*[Amendment A1, 2026-09-10: plus `den_emit_run` in `am_chipset.c`, checks 8
and 11 re-written to two named sites (11 gaining a site list), check 17
gaining the `den_emit_run` call-site clause, all three mutation-verified]*.
Annotations in place: ADR-0037 D3/D6, ADR-0038 D4/D5/D6/D8, ADR-0039 D3/D5,
ADR-0042 D3 + alternative (G) + D5, ADR-0053. The release folder; the state file. **No
HAL behaviour change, no heap, no golden regenerated, no convention
touched.** Gate 3 by `gate-new-mechanism-implementation` (Opus) — new
mechanism; its brief carries the exact check delta (3, 5, 6, 12, 15, 16, 17,
18 — with the sed-whitelist edits), the single sync at the head of
`sample()` plus the predicate wrapper, check 18's object-keyed criterion and
its two argued exclusions, and the instrument decision above.

## Alternatives considered and rejected

- **(A) An event log with a shadow register file** (the S2 of the charter).
  Rejected: the flush-at-input-change form is exact with no log but the
  landings, and the research showed the batching itself has no value —
  only the quiet run does, and it needs no shadow registers.
- **(B) The quiet run without deferral** (a per-clock predicate). That is
  R0439 (ADR-0042 alternative (J)): host-neutral, A72 −5 %. The run's extent
  is what makes one predicate per run possible; it is known only in
  arrears.
- **(C) A per-line quiet path without any deferral by predicting the run**
  (e.g. "no landing until DDFSTRT"). Rejected: Copper/CPU writes are not
  predictable; exactness would rest on a speculation and a rollback.
- **(D) Keep the prototype's duplicated window/emit/hold sites and re-decide
  checks 6/8/11.** Rejected under §7.3 (Architectural Correctness above
  Performance): helpers keep the single spellings; the cost is measured, and
  the trade, if any, is Francesco's (D5).
- **(E) Regenerate the per-clock goldens from the deferred engine.**
  Rejected: they are the oracle because they came from the per-clock
  engine; D4's sync is what lets them stand.
- **(F) Ship on host evidence as R0445 did.** Rejected for this release:
  new architecture, and R0439's precedent is a per-clock cousin of exactly
  this lever; the A72 arm already exists and costs one boot.
- **(G) Make `am_chipset_display_line` itself sync.** Rejected: publication
  is immediate at the boundary already; a sync inside a `const` accessor
  would be a hidden write on the read path.
- **(H) Drop the `den` profiling classes under deferral** (the prototype's
  first form, `(void)&am_ep_den_class`). Rejected: it would retire the
  instrument that produced this ADR's own numbers and every Gate 4 Denise
  measurement since R0439, and it made the two A72 arms instrumentally
  asymmetric. Preserved per D6.
- **ADR-0042's alternative (G), adopted for the quiet case only, its
  objections answered one by one:** a second window spelling / a third
  `bpl_vertical_open` caller → `den_window` (check 6 unchanged); a fourth
  `den_spr` assignment → `den_emit` (check 8); a second `den_hold` site →
  `den_emit` (check 11) *[Amendment A1, 2026-09-10: these two answers are
  superseded — the quiet run's stores and hold now live in `den_emit_run`,
  a second named site, and checks 8 and 11 are re-decided to two sites; the
  window answer (`den_window`, check 6) stands]*; a third `clxdat` writer → none, the OR goes through
  `den_collide` (check 14 unchanged); a second producer of presence and
  collision bits → licensed by the shared predicate (ADR-0038 D6 annotated)
  and check 12 re-decided to two named sites.

## Consequences

- Denise's idle work (border, vertical blank, blank lines) costs one loop
  per run instead of four steps per period; the display window is untouched
  and remains the structural residue (~31 % of the A72 run).
- A new observation contract exists and is stated with its scope: Denise's
  work runs at the first observation after its clock; inputs change only
  through the register path, the landing and reset (check 18); tests that
  inspect Denise state call `am_chipset_denise_sync` first; programs need
  nothing.
- `am_chipset_t` grows by 840 bytes; `sizeof(am_machine_t)` is the
  compiler's figure (1,320,176 measured on the prototype).
- Checks 6/8/11 keep their single sites through `den_window`/`den_emit`
  *[Amendment A1, 2026-09-10: check 6 keeps its single site; checks 8 and
  11 name two sites, `den_emit` and `den_emit_run`, and check 11 gains a
  function-site list it never had]*;
  check 12 names two sites; checks 3/15/16 follow the load body; check 5
  covers the new state; checks 17 and 18 pin the flush sites, the quiet
  run's three-conjunct guard, the append's placement, the sync hook's
  absence from `src/` and the contract's precondition (with its two argued
  exclusions).
- The profiling instrument keeps its per-clock DEN classes and gains a
  quiet-run class.
- Projected busy+output 1.18× → ~1.26× (ESTIMATED; A72 TO VERIFY under D5's
  two readings).

## Future implications

- With the idle work collapsed, the next Denise lever can only be a leaner
  in-window period (S2″, no measured basis yet) or parallelism (S3, whose
  precondition — Denise as a separable pure function of its inputs and flush
  points — this ADR's contract establishes without deciding anything about
  cores).
- Historical Boot's real software (Kickstart 1.3's blank border, Workbench's
  vertical blank) is exactly the idle-run population; the A72 reading on
  busy_real is a lower bound of what such software would see.

## Amendment A2 (R0580) — the quiet run's window test: the interval overlap and its "cannot degenerate" argument are replaced by an event pair in a position range

*Text as ratified (revision 5); the release's copy is `releases/R0580_Right_Edge/docs/gate1/adr_0054_a2.txt`. Applied here at R0580's Gate 3 (2026-12-05, Opus 5.5), headings one level down, with the in-place annotations marked "Amendment A2 (R0580)" at the Status and D2's window paragraph. The draft's title bracket was: [DRAFT, Gate 1, revision 1; revision 3 after Gate 2 round 1: B1, m-9; revision 4: B1 answered, his a; revision 5 after Gate 2 round 2: MA-3].*

**Status: RATIFIED by Francesco 2026-12-04, verbatim: "a: ratifico (Recommended)"** (the fourteen points of `releases/R0580_Right_Edge/specs/right_edge.txt` section 11, revision 5.1, and the texts of the amendments and annotations in `docs/gate1/`; record: `releases/R0580_Right_Edge/docs/gate2/risposte_ratifica.md`).

*(Before, the draft's status:)* Status: DRAFT FOR GATE 2 and for Francesco's ratification. Written by Sonnet 5.5 at Gate 1, 2026-12-04. A1 (the run emit as a second named emit site) stands. Applied at Gate 3's first step as an
amendment to D2/D3 with the in-place annotation "Amendment A2 (R0580)" at the paragraph quoted below (:184-214 of docs/adr/0054-denise-deferred-quiet-run.md). Companion of ADR-0037 A3.
Marks: [SOURCED] | [ADOPTED] | [DECIDED] | [UNSETTLED].

### A2.1 What the text says today, and why it stops being true
  D2: den_quiet_run "computes the window once (D3's den_window), determines whether any of its 4 x cnt periods falls inside (vertical_open && 2h < hstop && 2(h+cnt) > hstart - exact for the
  contiguous set {2h ... 2(h+cnt)-1} that p = 2*hpos + (q >= 2) produces, including odd hstart and a run ending on the edge; it cannot degenerate, since hstart <= 255 < 256 <= hstop by
  construction)". That argument is a statement about an INTERVAL. Under ADR-0037 A3 the window is a flip-flop with state carried across lines and a vertical state carried across the wrap, so
  whether a period of the run is in window depends on state at the run's start, not only on the registers; an interval overlap on the registers is no longer exact. The shipped quiet run
  would, left alone, give a different any_in (and so a different collision effect and, via den_hdiw not being advanced, a stale flip-flop) than the per-period engine it must equal
  (ADR-0042's equivalence; ADR-0054 D2's "exactly what the per-clock engine produces").

### A2.2 The decisions  [DECIDED; the semantics are ADR-0037 A3's, not a new hypothesis]
  D-A2.1 The run advances the flip-flop by the at most two equalities that can fall inside its positions {2h .. 2(h+cnt) - 1} (a run never contains hpos 0, am_denise.c:2232, so c = p on every
         position of a run): c == HSTART sets den_hdiw, c == HSTOP clears it, applied in position order (HSTART and HSTOP cannot coincide).
  D-A2.2 any_in is true iff some position of the run has vert && den_hdiw, with vert = (p < AM_DEN_PICTURE_END_P) ? den_vprev : vertical_open, the same rule as step 4. The run is split at the
         at most three points where this can change (the HSTART equality, the HSTOP equality, the picture-end position) and each of the at most four segments is constant: O(1) in cnt.
  D-A2.2b REVISION 3 (B1, ADR-0037 A3 D-A3.9): the window also carries the gate den_pgate. Inside a run it can change only at two positions: it is CLEARED where p reaches
         AM_DEN_PICTURE_END_P and SET at the HSTART equality; it is never set by a load inside a run (a landing bounds the run, ADR-0054 D2). any_in uses vert && den_hdiw && den_pgate.
         The split points are therefore at most three (HSTART, HSTOP, B; the gate's clear coincides with B), so at most four constant segments: still O(1) in cnt. (REVISION 4: his answer a to B1,
         docs/gate2/risposte_b1.md, settles this text; option b's wording is in docs/gate2/domanda_b1.md.) T-QUIET-EQ's grid
         carries den_pgate in {0, 1} and runs that straddle B (spec 7.2).
  D-A2.3 den_vlast := vertical_open at the run's end (the run lies within one line, so one value holds for its whole length).
  D-A2.4 The rest is unchanged: den_emit_run for the 4 x cnt periods (COLOR00, 0, 0), one den_collide(0, 0, 1) if any_in, no serializer, history, latch or converter state touched, the flags
         constant across the run, the flush re-testing before every clock.
  D-A2.5 O(1) IS A REQUIREMENT, not an optimisation: the quiet run exists to make idle stretches cost one predicate instead of one tick per clock (D2, F-DD5); a per-position loop inside the run
         (Gate 0's scratch candidate, exact by construction and used there only to prove the Oracle's feasibility) would give that gain back. It is kept as the TEST'S ORACLE (T-QUIET-EQ).
  D-A2.6 The "cannot degenerate" sentence is replaced by: "the per-period test is an event pair (HSTART, HSTOP) in a position range and a boundary; the result is exact for every run, including
         runs that start with the flip-flop set or clear, odd HSTART, a run ending on an edge, and HSTOP 454..511 (which never fall inside a run)."

### A2.3 D3's single-site and single-producer invariants (checks 8, 11, 12, 17 of tests/check_denise_structure.sh)
  den_window keeps its one spelling and its two callers (bpl_tick, den_window's own callers named by check 12 as of R0446); no new den_collide call site (check 14 untouched).
  REVISION 3 (m-9): the O(1) requirement is checked STRUCTURALLY (tests/host/check_right_edge_text.sh: no loop in den_quiet_run outside the den_emit_run call, in either tree), not by an
  instruction counter that would need a hook in production code. Gate 3 runs the
  structure checks and amends by name any list that names the old overlap expression. The Reference carries the same change (the patch of the ninth correction).

### A2.4 Alternatives (7.5)
  (a) Per-position loop inside the run: exact, simple, O(cnt); gives back ADR-0054's gain; rejected as the implementation, kept as the oracle.
  (b) Do not use the quiet run when a window event can fall inside it (fall back to per-clock replay): exact, but the events are exactly the clocks the run exists to skip on a window-heavy line
      (State of the Art writes DIWSTOP at line ends on 3.76 M lines); rejected for cost.
  (c) Keep the interval overlap and correct it after the run: two spellings of the window; rejected (ADR-0037 D8's one-spelling rule).

### A2.5 Acceptance and tests
  T-QUIET-EQ (specs 7.2): the closed form against the per-period loop over the exhaustive grid of RE-7.3 for B in {15, 30, 36}; mutants RM25-RM30 killed. T-WIN W1..W7 cover the same rule through
  whole lines. The O(1) requirement (D-A2.5) is checked structurally (A2.3: no loop in den_quiet_run outside the den_emit_run call, either tree); Gate 3 prints the
  Denise replay's callgrind instruction count (Ir), base and R0580, for information, never as a gate (specs RE-L.2b); the cost that decides is the board's, read at the sitting (REVISION 5, MA-3:
  was "Gate 3 measures the run's cost on the host (instruction-count proxy, then busy_real) against the base and prints it (RE-L.2)"). Quiet-run flags (ADR-0042 D3, ADR-0053 predicates) are
  unchanged: they do not mention the window (read at Gate 0 4.4; Gate 2 re-checks).

### A2.6 Frame dependency (R0579 B1; specs section 1)
  The run uses AM_DEN_PICTURE_END_P exactly as step 4 does (one constant, two consumers, RE-3.4). The playfield-tail periods are in window for every candidate value; the value is not decided here.

### A2.7 The section 2.3.1 reading: as ADR-0037 A3.7 (no new hypothesis; the run's result equals the per-period engine's, which is the Reference's own).
