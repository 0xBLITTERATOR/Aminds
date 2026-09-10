# R0446 — Gate 3 addendum brief: ADR-0054 Amendment A1 (RATIFIED 2026-09-10)

Model: `gate-new-mechanism-implementation` (Opus) — the release's Gate 3
model, decided once (ADR-0054 D6); this addendum re-enters it with a narrow
brief rather than re-deciding the model per Gate.

## The delta (exactly this, nothing else — §6.5)

1. `src/machine/am_chipset.c`: add `den_emit_run` (the ratified text of
   ADR-0054 "D3 — Amendment A1" gives the normative spellings; the measured
   candidate is byte-for-byte in
   `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0446-v13/src/machine/am_chipset.c`,
   functions `den_emit_run` and `den_quiet_run`), and replace
   `den_quiet_run`'s per-period loop by one call
   `den_emit_run(chipset, rgb, 0u, 0u, rgb, 4u * cnt);` (drop the unused
   `unsigned i`). `den_emit` unchanged; `den_tick` unchanged; no header
   change; `sizeof(am_machine_t)` stays 1,320,176 at all three sites.
2. `den_emit_run`'s header comment carries (Gate 2 C9): the equivalence to
   n calls of `den_emit` for n ≥ 1 and why (the hold outside the bound, the
   saturated case, n = 0 unreachable, the bound unreachable at 908 ≤ 912);
   why caching `units`/`cur` across the loop is sound (nothing in the loop
   writes them; `den_cur` flips only at hpos 0, outside every run by D1's
   coupling (b)); the hold from `rgb`, never `merged` (ADR-0038 D4 / C-DS9,
   node008F override); that the indexed-store spelling and the anchored
   ternary are NORMATIVE because check 8 reads them.
3. `tests/check_denise_structure.sh`:
   - check 8 re-written per the ADR: `den_spr` writers = a function-site
     list (awk function tracking + sed whitelist
     `den_emit|den_emit_run|den_tick|den_quiet_run|den_flush`, want
     `den_emit den_emit_run `); the existing `-A4` guarded sub-check stays
     at 1 (restated in the PASS text: it covers `den_emit` alone); the run
     body (`sed -n '/^static void den_emit_run/,/^}/p'` over the
     comment-stripped `engine`) pinned by: one `unsigned units =
     chipset->den_units;`, one `unsigned cur = chipset->den_cur;`, one
     anchored `\? \(AM_CHIPSET_DEN_LINE_PERIODS - units\) : 0u;`, one
     `unsigned m = (n < room) ? n : room;`, one `for (i = 0u; i < m; i++)
     {`, exactly three `chipset->den_(line|code|spr)\[cur\]\[units \+ i\]
     =` stores, one `chipset->den_units = (uint16_t)(units + m);`, and
     exactly two occurrences of `chipset->den_units` in the body. PASS/FAIL
     texts name what is pinned and the named blind spot (spellings, not
     arithmetic).
   - check 11 re-written: `den_hold =` count 2, `den_hold = rgb;` count 2,
     AND a new function-site list (whitelist
     `den_emit|den_emit_run|den_tick|den_colour|den_quiet_run|den_flush`,
     want `den_emit den_emit_run `).
   - check 17 gains one clause: `den_emit_run(chipset` called from exactly
     one site, whose function is `den_quiet_run` (the `nquiet`/`quiet_fns`
     idiom; whitelist `den_quiet_run|den_tick|den_flush`).
   - Banner/header text: the file's header explains checks 8/11/17's new
     shape in one paragraph each (why two sites, why the list, why the
     spellings are normative).
4. Mutation verification (record every mutation and the check that caught
   it in the notes): `i < n` for `i < m`; one indexed store replaced by a
   pointer alias; a third `den_spr` writer function; `units` initialised
   from a literal; the write-back dropped; an added `chipset->den_units++`
   after the loop; a second `chipset->den_hold = rgb;` in `den_colour`; a
   call of `den_emit_run` from `den_tick`; `- units + 1` in the ternary.
   Each must FAIL exactly the check named for it; the unmutated tree 18/18.

## Gate 4 re-run (write `docs/gate4_amendment_a1_result.md`)

The full D5 oracle set on the amended tree: `cmake --build build --target
verify` green (default configuration, as this repository runs it); the 24
`denise_state_*` goldens reproduce with the harness syncing (never
regenerated); the three `test_denise_trace` goldens reproduce (46,176 /
46,176 / 46,126 records); `busy68k`/`busyreal68k` 134,784,170 CCK and
`timed68k` 134,782,603; `test_denise_hoists` PASS; 18/18 structural checks;
no heap (`check_no_dynamic_allocation.sh`); `sizeof` 1,320,176 at all three
sites; both cross builds (`src/hal/rpi4` with the toolchain file, default
and `-DAMINDS_ENGINE_PROFILE=ON`) compile with warning sets identical to
before; Release `-O3 -flto -Werror` build of the library clean. Timing
under the RATIFIED re-based criterion: an interleaved run (≥ 9 rounds) of
base (`…/scratchpad/b-base/am68k_timed_check`), the amended tree's Release
`-O3 -flto` `am68k_timed_check`, and the prototype
(`…/scratchpad/b-s2-on/am68k_timed_check`) on `build/busyreal68k.bin`
("Amind Busy!!") — PASS iff the amended tree reads within noise of the
prototype in that run (state medians and all samples); also report busy and
rulez once each for the record. Raw samples to
`tests/host/gate4_amendment_a1_timing_raw.txt`.

## Process

Work on `release/r0446-denise-deferred-quiet-run` in
`/home/francesco/projects/Aminds` (it is checked out there). Commit in
small steps with the project's commit trailer
`Co-Authored-By: Claude Fable 5.1 <noreply@anthropic.com>`; do not merge,
do not push. Write `docs/gate3_amendment_a1_notes.md` (renderings,
deviations, the mutation table) and `docs/gate4_amendment_a1_result.md`.
Report the verdict of every oracle plainly; if anything differs, stop and
report — D5: any oracle difference → not shipped.
