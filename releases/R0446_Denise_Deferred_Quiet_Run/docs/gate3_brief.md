# R0446 — Gate 3 brief (for `gate-new-mechanism-implementation`, Opus)

**Precondition:** ADR-0054 D5's first A72 reading at or above the threshold
(spike median `wall_ms` ≤ 96.5 % of base, valid). Until then NO code on
`release/r0446-denise-deferred-quiet-run`.

**Source of truth:** ADR-0054 (ratified 2026-09-09) D1–D6. **Starting
point:** the prototype on `research/denise-s2-defer` (model code as at
`c5449e66`; head carries only instrument/doc changes). Cherry-pick or
re-apply, then restructure per D3/D4. Manifest §11.1: the ADR overrides the
prototype wherever they differ.

## The delta the ADR specifies (every item is normative)

1. **State** (`include/aminds/am_chipset.h`, after `den_hist`): `den_defer_n`,
   `den_defer_hpos0`, `den_defer_vpos`, `den_defer_nload`,
   `den_defer_load_idx[64]`, `den_defer_load_dat[64][6]`; the observation
   contract and the two couplings documented at the declarations (D1);
   capacity comment says 49 (lores 25), not 57. `am_chipset_denise_sync`
   prototype.
2. **`den_tick(chipset, hpos, vpos)`**; `den_flush` (five call sites: the
   `den_input_select` hook in `am_chipset_custom_write`, the landing
   overflow, the CLXDAT case of `am_chipset_custom_read_effect`, the
   `hpos == 0` branch of `am_chipset_tick`, `am_chipset_denise_sync`);
   `den_input_select`; the landing log at `bpl_tick`'s plane-1 landing;
   `den_load_words` + `den_load` wrapper; **reset/init:** the four scalars on
   their own lines AND the two arrays by loops over their own indices (D1,
   ratified).
3. **`den_quiet_run`** exactly as D2, called from ONE site inside `den_flush`
   under the three-conjunct guard `den_pf_quiet != 0u && den_spr_quiet != 0u
   && next_load > k`.
4. **`den_window(chipset, vpos, &hstart, &hstop, &vertical_open)`** — the one
   window spelling and Denise's ONE `bpl_vertical_open` caller; used by
   `den_tick` and `den_quiet_run`. **`den_emit(chipset, merged, code,
   present, rgb)`** — the three stores + `den_units++` UNDER the bound,
   `chipset->den_hold = rgb;` OUTSIDE it (as `am_chipset.c:8293-8299` today);
   the `den_spr[…]` store within four lines of the bound line (check 8's
   `-A4`); parameter named `rgb` (check 11's grep). Used by `den_tick`'s
   tail and `den_quiet_run`'s loop.
5. **Profiling instrument** (`AM_ENGINE_PROFILE` only): DEN classes per
   replayed clock via `am_ep_den_class_hv`; class 3 = `quiet/RUN`; DENCOL
   wrap in the quiet run; `total_cck` from CHIP; `am_engine_prof_quiet_clocks`
   declared in `am_engine_profile.h`, reset per run, printed as "this run";
   delete `am_ep_den_class` with the `#else` branch; banner "Fifteen".
6. **`tests/check_denise_structure.sh`** — the exact delta: check 3 (new
   clause: `den_load_words` called from exactly three sites in
   `den_load`/`den_flush`; whitelist `den_load`, `den_flush`); check 5 (the
   four scalars in the scalar loop, the two arrays in the array loop); check
   6 (caller named: `den_window`); check 12 (sites `den_quiet_run den_tick`,
   AND the sed whitelist gains `den_quiet_run`); check 15 (want-list AND sed
   whitelist → `den_load_words`); check 16 (want `den_load_words
   den_shift_cck`, whitelist gains `den_load_words`); check 17 new (five
   `den_flush` sites; one `den_quiet_run` site with the three-conjunct
   ordered token sequence inside `den_flush`; the append pinned as
   `hpos == 0u` (anchored to the line preceding `den_flush(`), `den_flush(`,
   `den_tick(chipset, 0u`, `else`, `den_defer_n++` in `am_chipset_tick`; no
   caller of `am_chipset_denise_sync` in `src/`); check 18 new (tracked
   `*.c`/`*.h` outside `am_chipset.c`, comment-stripped, object-keyed, no
   assignment to `bplcon0/1/2 diwstrt diwstop den_color[] clxcon
   spr_pos/ctl/data/datb[] bpl_dat[]`; excluded: files with a `#define`d
   macro matching `^AM_[A-Z0-9_]*_SELFTEST$` and no `am_chipset_tick(`,
   `am_machine_step(`, `am_bus_elapse(` — today `test_denise_hoists.c`,
   `test_collision_lut.c`); banner "FIFTEEN" → "EIGHTEEN". Every check
   mutation-verified as R0445's check 16 was. *[Amendment A1, 2026-09-10:
   this delta is superseded for checks 8, 11 and 17 — see ADR-0054 "D3 —
   Amendment A1" for the re-written specification and the mutation set; the
   addendum's own brief is `docs/gate3_amendment_a1_brief.md`.]*
7. **Tests:** `test_interlace_timing.c:1269` → `chip_write`;
   `test_denise_quiescence.c`: one sync at the head of `sample()`, a
   test-local synced wrapper for the 20 predicate-assertion lines, a sync
   before each of the 8 direct reads (`:1840, 1845, 1854, 1968, 1976, 1978,
   2036, 2080`); `test_denise_collisions.c` 35 (sync BOTH instances at
   `:1008–1016`; the in-progress-buffer hash at `:231` synced),
   `test_denise_playfield.c` 17, `test_denise_sprites.c` 14,
   `test_timing_master_clock.c` 1. **Goldens NOT regenerated** — all 24 must
   reproduce.
8. **`test_denise_trace`** + `tests/machine/frozen/denise_trace_{busyreal,
   busy,rulez}.golden` generated from **main before the change** (commit the
   goldens first, from the unmodified engine), 2,000,000 steps, floors
   ≥ 40,000 lines / ≥ 2,000 samples / ≥ 312 distinct hashes per guest,
   actual figures recorded; enrolled in `verify`.
9. **`sizeof(am_machine_t)`** — the compiler's figure at all three sites
   (prototype: 1,320,176).
10. **Annotations in place:** ADR-0037 D3/D6, ADR-0038 D4/D5/D6/D8, ADR-0039
    D3/D5, ADR-0042 D3 + alternative (G) + D5, ADR-0053.

## Gate 4 (host) — what must be true

Every oracle bit-identical (24 goldens with sync; frozen guests; memcmps;
trace goldens; `test_denise_hoists`); eighteen checks green; Release
`-Werror` clean; no heap; interleaved `-O3 -flto` timing of the SHIPPED form
vs main: busy_real ≥ +5 % (else Francesco's decision per D5), busy not a
regression; wall clock and Amiga-speed multiple recorded for both.

## Gate 5

Merge `--no-ff`; two arm images from the merge commit and its first parent
(default configuration, busy_real swap) for the second reading; the
withdrawal/revert branches per D5.
