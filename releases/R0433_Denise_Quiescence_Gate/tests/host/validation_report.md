# R0433 — Gate 4 validation report (host)

**Date:** 2026-09-04. **Branch:** `release/r0433-denise-quiescence-gate`
at f6f11f8 (four commits on main 026a8d8: e0cfef8 the suite and 23
goldens from the unmodified engine, d9381e4 the gate, 87c39ec scenario
(iv-b′) and its golden — also pre-change, generated from a worktree at
026a8d8 in the same run that re-derived the other 23 byte-identically —
f6f11f8 mutations/sweep/annotations/notes). **Gate 4 performed by:** the
orchestrating session, independently. **Model in force, read from the
settings files:** project `.claude/settings.json` — `permissions` only;
`~/.claude/settings.json` — `"model": "opus"`.

## Independent verification

```
cmake --build build --target verify        (Debug tree)
verify exit 0
28462 [PASS]   0 [FAIL]
```

Baseline at main 026a8d8: 28,324 / 0. Delta +138 = `test_denise_quiescence`'s
136 checks plus the structural script's two new lines; no frozen suite
moved (the R0427, R0428, R0429, R0431 suites unmodified and green).
`check_denise_structure.sh`: fourteen unchanged and passing, plus check
(15). Cross build green; `sizeof(am_machine_t)` unchanged at 1,319,000
(`offsetof(den_cur)` 8,048 in an 8,056-byte struct — the two flags land
in tail padding), so the HAL files were correctly left untouched and
erratum 3b's trigger does not fire (deviation D-2).

## The goldens (ADR-0042 D4, obligation 1)

24 files under `tests/machine/frozen/denise_state_*.golden`, 90,624
records; the 23 of commit e0cfef8 have parent 026a8d8 (the last commit
before any engine edit — main had advanced by one documentation-only
commit past the 86c01be the Gate 3 brief named; `src/`, `include/`,
`tests/` byte-identical); the 24th, scenario (iv-b′), was generated from
a worktree at 026a8d8 (deviation D-5). Generated twice, identical;
reproduced byte for byte by the post-gate build.

## Obligations 1–10

| obligation | checked |
|---|---|
| 1 goldens | as above |
| 2 invariant per flag | soundness for both at every inter-tick instant; liveness for `den_pf_quiet` at every instant; liveness for `den_spr_quiet` after the `hpos == 0` tick; the placement contract (flag stays 0 to the line's end after the last converter finishes) — G3 |
| 3 structure and suites | fourteen + one; the Denise and interlace suites green; both flags 1 directly after `am_chipset_reset` — G4 |
| 4 CLXDAT | $0001 from reset, re-set on the period after each read; the 4,096-combination CLXCON sweep (G5) — after the test-authoring bug the notes §5 record (the sweep first ran on the reset window, which is open only to lores 255) |
| 5 resume from DMA | scenario (iii-b), identical |
| 6 resume from the CPU | scenario (iii), both stretches |
| 7 sprites | scenarios (iv), (iv-b), (iv-b′), presence included |
| 8 host figure | Gate 3: 7.668 → 3.255 s (56.89 → 24.15 ns/CCK, −57.5%, 4.94× → 11.64×), 77.6% of the `NO_DENISE` ceiling — a finding for RTF-3 as D5 says (the per-clock window test is the follow-on). Gate 4 re-run, this session, Release, three runs: 3.233 / 3.228 / 3.264 s → median 3.233 s (24.0 ns/CCK, 11.76×). The R0362 guest writes no custom register at all (confirmed from `tests/execution/rulez.c`) |
| 9 target figure | owed to RTF-3's campaign — Francesco's alone; not attempted |
| 10 mutations | eleven applied, all caught (notes §6); M3 (the `spr_out` term) and M8 (top-of-tick re-derivation) survived every scenario of D4's list and are caught only by the added (iv-b′) — the ADR's own witness prediction was wrong and the suite was strengthened, recorded as D-5; M7 caught only by the placement contract; M5a only by the CLXCON sweep |

## Bounds audit (Manifest §6.5)

35 files: the two engine files, the structural script (check 15),
`CMakeLists.txt`, the new suite, 24 goldens, ADR-0037/0038/0039 (dated
annotations), ADR-0042 (Gate 3 block), the release folder. Every file
in D5's list. Deviations D-1 (init lines; three setting functions in
check 15 — R0432's ratified precedent), D-2 (HAL untouched by
measurement), D-3 (state files to Gate 5; the ADR-0039 annotation done
in the ADR), D-4 (goldens' home `frozen/` — R0432's Gate 5 froze it),
D-5 (the added scenario) accepted. The core diff was read: `den_load`'s
first line, the SPRx case's clear, the two 1u pairs (reset, init), the
`den_sprites` skip returning `rgb`, the closed form with the named
macros inside `den_collide` with the single store kept, the loop's
`den_pf_quiet` guards, the end-of-tick re-derivations (playfield every
clock while 0; sprites at `hpos == 0` while 0).

## Verdict

**Gate 4 PASS.** The release proceeds to merge and Gate 5.
