# R0446 — Gate 3 implementation notes

Written under `CONCURRENT_RELEASE_PROTOCOL.md` rule 14: every place where
the implementation renders something ADR-0054 leaves open, departs from
the prototype, or goes beyond the ADR's letter is recorded here rather
than left for a reader to discover from a diff.

**Model and effort, stated rather than assumed (rule 14):** this Gate ran
on the `gate-new-mechanism-implementation` subagent as the Gate Model
Policy requires for an escalated release's Gate 3. `.claude/settings.json`
in this repository carries a `permissions` block and no model pin (the
Machine Timing design-phase pin was removed at that phase's close);
`~/.claude/settings.json` forces `effortLevel: max` globally. No
session-level fallback was observable from inside the run.

**Order of work, as the brief fixed it.** The trace oracle and its three
goldens were written, generated and committed FIRST, from the unmodified
engine (commit `e7d50dbf`), and the test passed on that engine before a
line of the model changed. Everything after it is measured against those
goldens.

---

## Renderings

**R-1 — the busy and busy_real guests are FROZEN, not read out of
`build/`.** The Gate 3 brief names `build/busyreal68k.bin` and
`build/busy68k.bin` as the guests for `test_denise_trace`. Those are
build products of the m68k cross toolchain, and `CMakeLists.txt` states
at every m68k target that `verify` must run on a clean checkout with no
such toolchain. A golden is also meaningless without the exact guest
image it was taken from. Both guests (854 B each) are therefore committed
under `tests/machine/frozen/` with their `.sha256` files, by the
`tests/execution/frozen/rulez68k.bin` precedent that has stood since
R0378; rulez uses that existing frozen copy. The three binaries the
goldens were generated from are bit-identical to the current build's
output (`da85ec84…`, `abe15d52…`, `b9137c74…`).

**R-2 — the pending-run fields have reset lines and NOT init lines.** The
prototype spelled `den_defer_n/nload/hpos0/vpos = 0` in `am_chipset_init`
as well as in `am_chipset_reset`. ADR-0054 D1 names RESET only, and this
file's own convention — stated in `am_chipset_init`'s own comment since
R0406 — is that init spells a field only when its canonical value is not
zero, because init memsets the whole struct and reset may not. All six
new fields are zero at init. Reset spells all six: the four scalars on
their own lines, the two log arrays by loops over their own indices, as
D1 ratifies. Check 5 covers exactly that.

**R-3 — check 17's append sequence names `den_defer_hpos0`, one token
beyond ADR-0054 D3's list.** D3 specifies the ordered sequence
`hpos == 0u`, `den_flush(`, `den_tick(chipset, 0u`, `else`,
`den_defer_n++`. Mutation-verifying the check found a mutation that the
four-token form does NOT catch: hoisting the RUN ORIGIN
(`den_defer_hpos0`/`den_defer_vpos`) out of the `else` while leaving
`den_defer_n++` inside it. That is a real break of coupling (b) — the
origin would then be re-recorded at `hpos == 0` too — and it passed. The
token was added rather than the mutation excused. Strictly stronger than
the ADR; nothing the ADR requires is weakened. (Mutation 17c below.)

**R-4 — the PMU stage banner's enumeration is completed, not only its one
word.** ADR-0054 D6 names "Fourteen" → "Fifteen" as a one-word
pre-existing text defect (R0443 added the DENCOL slot and made
`AM_ENGINE_PROF_COUNT` fifteen without touching the sentence). The same
sentence goes on to enumerate the runs — "runs 5-13 = the nine engines" —
and that enumeration has the identical defect: it omits run 14. Fixing
the count and leaving the enumeration wrong would have left the sentence
self-contradictory, so both were corrected ("runs 5-14 = the ten engine
slots, dncol included") from `k_order`'s own tail. Research-only text,
compiled into no shipped build.

**R-5 — `am_engine_prof_quiet_clocks` is DEFINED in
`src/machine/am_engine_profile.c`.** The prototype defined it in
`am_chipset.c` under `#ifdef AM_ENGINE_PROFILE` and declared it with a
local `extern` at the print site; the Gate 2 attempt-3 fix moved the
DECLARATION into `am_engine_profile.h`. ADR-0054 D6 requires the
declaration beside the other profile globals and the reset inside
`am_engine_prof_reset`, and is silent on the definition. It is defined
beside `am_engine_prof_cycles`/`calls` in the file that owns them, and
reset with them — one owner for the whole instrument's storage.

**R-6 — the syncs are placed per OBSERVATION POINT, not literally one per
source line.** ADR-0054 D4 counts READ LINES (41 / 35 / 17 / 14 / 1), and
every one of those lines is covered. Where two or more of them belong to
one expression, or sit in a block with no machine advance between them,
ONE sync precedes the group: a second sync between two reads of the same
settled state would flush an empty run and say nothing. Where a read sits
inside a per-clock loop (`test_denise_playfield.c`'s and
`test_denise_sprites.c`'s `den_units` bound sweeps over a whole PAL
frame), the sync is inside the loop, per clock — which means those two
scenarios exercise the deferred path only one clock deep. That is
disclosed rather than hidden: the batched path is covered by
`test_denise_trace`, which observes every 997 steps precisely so that
most clocks run deferred in long runs.

`test_denise_quiescence.c` uses a `synced(&g_m)` accessor rather than a
bare call, so that each site reads `pf_quiet(synced(&g_m))` — the
expression itself says the flag is read after the replay. The other four
suites use a `den_sync(m)` helper in the shape of their own `chip_write`.

---

## Deviations

**D-1 — ADR-0054 D4's cited line numbers for `test_denise_collisions.c`
are wrong; its COUNTS are exactly right.** D4 names the two structurally
special sites as `:231` and `:1008–1016`. On the file as it stands
`:231` is `#define SCAN_HSTART` and `:1008–1016` is prose inside group
5's assertion text. The two SITES D4 describes are unambiguous and were
found by description: the hash of the **in-progress** buffer
`den_line[den_cur]` is `line_hash` at `:446` (synced at its one call
site, `:985`, which is also where the `clxdat` read beside it happens —
`line_hash` takes a `const am_machine_t *` and cannot sync itself), and
the two-instance comparison is `:1359–1367` (**both** instances synced,
so `same_pixels && clxdat_a != clxdat_b` still compares equals). The
count D4 states — 35 — is exactly the number of comment-stripped source
lines that read a Denise field on a chipset object in that file, and the
other four counts (41 / 17 / 14 / 1) and the 20-assertion / 30-call split
in `test_denise_quiescence.c` are exact as well. A wrong line number in
prose, not a wrong instruction.

**D-2 — a full-struct cross-instance memcmp forced a sync on BOTH
instances, in two places.** `test_denise_collisions.c:1328` compares
`&g_a.chipset` with `&g_b.chipset` over the WHOLE struct in the same
`CHECK` as a direct `clxdat` read, and `:1378` compares the three line
buffers. Syncing only the instance being read would have made the memcmp
compare a flushed machine with an unflushed one and FAIL — for a reason
that has nothing to do with what the assertion is about. Both instances
are synced at both sites, which is exact by D1's neutrality argument and
is what the ADR intends by "sync BOTH instances".

---

## Test-authoring bugs found and fixed (recorded, not silently corrected)

**B-1 — the `verify` echo line this release added killed `verify` with a
shell syntax error.** The line read `... every 997th step's observable
state ...`. CMake passes `${CMAKE_COMMAND} -E echo` arguments to
`/bin/sh`, and the apostrophe opened a quote that never closed:
`/bin/sh: 1: Syntax error: Unterminated quoted string`, with `verify`
failing AFTER every suite had passed — the most misleading possible
failure. Rewritten without the apostrophe. Worth recording because the
sixteen neighbouring echo lines all avoid apostrophes and not one of them
says why.

**B-2 — the trace test's first `--generate` run silently produced one
golden out of three.** `boot()` called `am_machine_init` on the shared
static machine for each guest in turn; the second call returns
`AM_ERROR_ALREADY_INITIALIZED`, and the original error path returned 0
without printing anything, so the run reported "2 CHECK(S) FAILED" with
no failure text. Fixed by clearing the struct before each boot (there is
no teardown entry point to call instead — a machine holds no resource to
release, which is the point of ADR-0016 C10) and by making the error
path print.

**B-3 — three sync insertions landed inside multi-line expressions.**
Mechanical insertion "before the line that reads the field" put
`den_sync(...)` in the middle of a `CHECK(a && b,` continuation in
`test_denise_collisions.c` (two sites) and above a section banner in
`test_denise_sprites.c` (one). Two failed to compile — loudly, which is
the good case — and the third compiled but read as if it belonged to the
previous assertion. All three moved to the head of their statement.

---

## Mutation verification of the eighteen checks

Every amended and every new check was mutation-verified, in the manner
R0445's check 16 was: the mutation was applied to the tree, the script
run, the detection recorded, and the tree restored. All ten mutations
were detected except 17c, which is why R-3 exists.

| # | mutation | detected |
|---|---|---|
| 3 | a fourth `den_load_words` call, inside `den_load` | yes — "`den_load_words` is called 4 times" |
| 5 | `den_defer_vpos` loses its reset line | yes — "these Denise fields have no reset assignment: den_defer_vpos" |
| 5b | `den_defer_load_idx[]` loses its reset loop | yes |
| 6 | `den_quiet_run` spells the window itself and calls `bpl_vertical_open` | yes — "1 definitions, 3 callers" |
| 12 | a third `den_collide` call site, in `den_load` | yes — "called 3 times" |
| 15 | `den_pf_quiet`'s clear moved back to the wrapper `den_load` | yes — "1 clear(s) … in functions: den_load" |
| 16 | `den_tick` writes `den_sr_left` | yes — "den_sr_left:[den_load_words den_shift_cck den_tick]" |
| 17a | the CLXDAT flush site removed | yes — "4 call(s)" with the missing function named |
| 17b | the `next_load > k` conjunct dropped | yes — the guard token sequence differs |
| 17c | the run ORIGIN hoisted out of the `else` (append left in place) | **no** with D3's four-token sequence → R-3 added `den_defer_hpos0`; detected after |
| 17e | the append hoisted out of the `else` entirely | yes — `else` missing from the sequence |
| 17f | the boundary test no longer on the line before `den_flush(` | yes — "anchored: 0" |
| 17d | the model calls `am_chipset_denise_sync` | yes — "callers in src/: 1" |
| 18a | `g_m.chipset.den_color[1] = 0` added to `test_denise_playfield.c` | yes |
| 18b | `test_denise_hoists.c`'s `_SELFTEST` macro renamed so the anchored pattern misses | yes — the file leaves the exclusion and its three `g_a.` assignments are caught (this is what proves the `am_chipset_t`-operand key, not just `chipset.`) |
| 18c | `test_denise_hoists.c` gains an `am_chipset_tick(` | yes — the never-ticked argument lapses and the file re-enters the population |

---

## The Gate 4 finding, in one paragraph

**ADR-0054 D5's host floor is NOT met, and the shortfall is measured and
attributed rather than argued.** With D3's `den_emit`, busy_real gains
**+0.46 %** against a fresh main baseline (interleaved ×15, `-O3 -flto`,
`MEASURED ON QEMU/M1`) against a floor of **+5 %**. A diagnostic arm —
this same tree with `den_emit` swapped for the prototype's own loop
inside `den_quiet_run`, and nothing else changed — recovers **+4.27 %**,
within noise of the prototype itself (**+4.29 %**). So the whole
shortfall is `den_emit`, exactly as D3 predicted it might be ("per period
it re-introduces the bound test and two stores through `chipset` into the
loop the quiet run exists to collapse, so the +5 % floor may be
binding"), and none of it is `den_window`, `den_load_words`, the sync
hook or the checks. One caveat that bears on the decision: **this host
does not reproduce the research host's +7.0 % for the prototype either**
— it measures the prototype at +4.3…+5.4 % on busy_real across four
independent runs — so the +5 % floor, which was derived from that +7.0 %,
is being applied on a host that never showed +7.0 %. The full numbers,
the method and every raw sample are in `docs/gate4_result.md`. **The
choice D5 reserves — the prototype's own loop (with the ADR amendment
that would require, re-deciding checks 8 and 11 explicitly and re-writing
check 8 to see the aliased stores) or not shipping — is Francesco's, and
this Gate does not take it.**
